/* pc/movie_graph.cpp (folder and file name ours): the film player, 0x1f330 to 0x1f924. No prototype.

   XBOX: all of this file is the Xbox's own. The PC's file of this name builds a chain of DirectShow filters for an MPEG-1 file. Its 19
   functions (PC 0x413090 to 0x413ba9) are not in the Xbox program: movieGraphRun, movieGraphStop, movieGraphGetEvent, movieGraphIsOver,
   movieGraphSetVolume, movieGraphGetTime, movieGraphGetPicture, movieGraphSetPictures, movieGraphNew, movieGraphDelete, movieGraphOpen,
   connectFilters, GetPin, GetPinByName, and CTextureRenderer's constructor, destructor, CheckMediaType, SetMediaType and DoRenderSample.
   How that is known: from moviePlay's end to sg_anime.c's first function, 0x1f930, the program has the nine functions below and nothing
   else. Here a film is an .xmv file, and Microsoft's XMV library decodes it (xbox_xmv.h).
   How it works: open() reads the file's first 0x1000 bytes, hands them to the library and gets a decoder; the library then asks for the film
   packet by packet through getPacket and releasePacket, which read the file in the background, always one packet ahead. start() makes a voice
   for each sound track. Then movie.cpp calls frame() again and again: the library decodes the next frame into a texture when its time has
   come, and frame() gives back the texture with the newest whole frame.
   The class, its members and all names here are ours (pc_movie.h). */
#include "xbox_dsound.h"
#include "xbox_d3d.h"
#include "xbox_xmv.h"
#include <stdlib.h>
extern "C" {
#include "ps2_sys.h"
#include "pc_d3d.h"                     /* target_tex, screen_copy_tex */
}
#include "pc_movie.h"

#define FILM_HEAD_SIZE 0x1000           /* what open() reads first */

/* The beginning of an .xmv file, as far as open() reads it (names ours). */
struct XmvFileHead {
    DWORD unused_0;
    DWORD first_packet_size;            /* 04 */
    DWORD max_packet_size;              /* 08 */
};

// XBOX 0x0001f330
XmvPlayer::XmvPlayer()
{
    decoder = NULL;
    memset(&video, 0, sizeof video);
    memset(&audio, 0, sizeof audio);
    stream = NULL;
    for (int i = 0; i < 2; i++) textures[i] = NULL;
    frame_no = -1;
    playing = 0;
    overlay = 0;
    packets.file = INVALID_HANDLE_VALUE;
    packets.unused_28 = NULL;
    packet_memory = NULL;
}

/* For the decoder: gives it the packet that was being read, if the read is done; if not, two zeros. The packet it had until now becomes
   `previous`. `context` is the player's XmvPackets. A read that failed ends in sysError, which never returns. */
// XBOX 0x0001f380
HRESULT __stdcall XmvPlayer::getPacket(DWORD context, void **packet, DWORD *size)
{
    XmvPackets *p = (XmvPackets *)context;
    DWORD n_read;

    if (p == NULL) return E_FAIL;
    if (GetOverlappedResult(p->file, &p->overlapped, &n_read, FALSE)) {
        p->previous = p->ready;
        p->ready = p->loading;
        p->loading = NULL;
        *size = n_read;
        *packet = p->ready;
    } else {
        DWORD error = GetLastError();
        if (error != ERROR_IO_INCOMPLETE) {
            sysError();
            return HRESULT_FROM_WIN32(error);
        }
        *packet = NULL;
        *size = 0;
    }
    return S_OK;
}

/* For the decoder: it is done with the packet before the one it has now (`previous`), so the next packet is read into that buffer, from
   `next_offset` of the file. */
// XBOX 0x0001f420
HRESULT __stdcall XmvPlayer::releasePacket(DWORD context, LONGLONG next_offset, DWORD next_size)
{
    XmvPackets *p = (XmvPackets *)context;

    if (p == NULL) return E_FAIL;
    if (next_size != 0) {
        p->overlapped.Offset = (DWORD)(next_offset & 0xffffffff);
        p->overlapped.OffsetHigh = (DWORD)(next_offset >> 32);
        if (next_size > p->buffer_size) {
            sysError();
            return E_FAIL;
        }
        p->loading = p->previous;
        p->previous = NULL;
        if (!ReadFile(p->file, p->loading, next_size, NULL, &p->overlapped) && GetLastError() != ERROR_IO_PENDING) {
            sysError();
            return HRESULT_FROM_WIN32(GetLastError());
        }
    }
    return S_OK;
}

/* Ends the film: stops and releases the voice, closes the decoder and the file, frees the buffers. Always returns 0. */
// XBOX 0x0001f4c0
HRESULT XmvPlayer::close()
{
    DWORD status;

    if (stream) {
        IDirectSoundStream_FlushEx(stream, 0, 1);
        do {
            stream->GetStatus(&status);
        } while (status & STREAM_STATUS_PLAYING);
        stream->Release();
        stream = NULL;
    }
    if (overlay) {
        D3DDevice_EnableOverlay(FALSE);
        overlay = 0;
    }
    if (decoder) {
        decoder->CloseDecoder();
        decoder = NULL;
    }
    memset(&video, 0, sizeof video);
    memset(&audio, 0, sizeof audio);
    textures[0] = NULL;
    textures[1] = NULL;
    frame_no = -1;
    playing = 0;
    if (packets.file != INVALID_HANDLE_VALUE) {
        GetOverlappedResult(packets.file, &packets.overlapped, &status, TRUE);      /* waits for the read that is under way */
        CloseHandle(packets.file);
        packets.file = INVALID_HANDLE_VALUE;
    }
    if (packets.unused_28) {
        free(packets.unused_28);
        packets.unused_28 = NULL;
    }
    if (packet_memory) {
        XPhysicalFree(packet_memory);
        packet_memory = NULL;
    }
    return S_OK;
}

/* The last step of open(), its only caller: makes a voice for every sound track of the film and takes the two textures. With the console set to surround sound the
   film's sound goes to all six speakers, the centre 14 decibels down, the bass and the two rear ones 20; else to the front two.
   The three parameters are not used. */
// XBOX 0x0001f5b0
HRESULT XmvPlayer::start(D3DFORMAT format, IDirect3DDevice8 *device, BOOL unused)
{
    HRESULT hr = S_OK;

    decoder->GetVideoDescriptor(&video);

    DWORD flags = XGetAudioFlags();
    DsMixBinVolume surround[6] = {
        { DSMIXBIN_FRONT_LEFT, 0 }, { DSMIXBIN_FRONT_RIGHT, 0 }, { DSMIXBIN_FRONT_CENTER, 0 }, { DSMIXBIN_LOW_FREQUENCY, 0 },
        { DSMIXBIN_BACK_LEFT, 0 }, { DSMIXBIN_BACK_RIGHT, 0 }
    };
    DsMixBinVolume stereo[2] = { { DSMIXBIN_FRONT_LEFT, 0 }, { DSMIXBIN_FRONT_RIGHT, 0 } };
    DsMixBins bins;

    if (flags & AUDIO_FLAG_SURROUND) {
        bins.count = 6;
        surround[2].volume = -1400;
        surround[3].volume = -2000;
        surround[4].volume = -2000;
        surround[5].volume = -2000;
        bins.pairs = surround;
    } else {
        bins.count = 2;
        bins.pairs = stereo;
    }
    for (DWORD i = 0; i < video.audio_streams; i++) {
        decoder->GetAudioDescriptor(i, &audio);
        hr = decoder->EnableAudioStream(i, 0, &bins, &stream);
        if (FAILED(hr)) {
            close();
            sysError();
            return hr;
        }
    }
    textures[1] = screen_copy_tex;
    textures[0] = target_tex[1];
    decode_index = 0;
    shown = textures[0];
    unused_40 = 0;
    decoding = textures[1];
    playing = TRUE;
    return hr;
}

/* Opens a film and gets it ready to play. Whatever fails ends in sysError, which never returns. */
// MATCH: the two tests of the head's reading each have their own failure block; joined by || the compiler keeps another of the equal blocks and the
// function gets 12 bytes longer.
// XBOX 0x0001f6f0
HRESULT XmvPlayer::open(const char *path, D3DFORMAT format, IDirect3DDevice8 *device, BOOL unused)
{
    BYTE head[FILM_HEAD_SIZE];
    DWORD n_read;
    DWORD first_size, max_size;
    BYTE *memory;

    memset(&packets, 0, sizeof packets);
    packets.file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING | FILE_ATTRIBUTE_NORMAL, NULL);
    if (packets.file == INVALID_HANDLE_VALUE) {
        close();
        sysError();
        return E_INVALIDARG;
    }
    packets.overlapped.Offset = 0;
    packets.overlapped.OffsetHigh = 0;
    if (!ReadFile(packets.file, head, FILM_HEAD_SIZE, NULL, &packets.overlapped) && GetLastError() != ERROR_IO_PENDING) {
        close();
        sysError();
        return E_FAIL;
    }
    if (!GetOverlappedResult(packets.file, &packets.overlapped, &n_read, TRUE)) {
        close();
        sysError();
        return E_FAIL;
    } else if (n_read != FILM_HEAD_SIZE) {
        close();
        sysError();
        return E_FAIL;
    }
    if (FAILED(XMVDecoder_CreateDecoderForPackets(XMV_SYNC_TO_REFRESH, head, (DWORD)&packets, getPacket, releasePacket, &decoder))) {
        close();
        sysError();
        return E_FAIL;
    }
    first_size = ((XmvFileHead *)head)->first_packet_size;
    max_size = ((XmvFileHead *)head)->max_packet_size;
    if (first_size > max_size) {
        close();
        sysError();
        return E_FAIL;
    }

    /* two buffers in one piece; the first packet is read into the first of them */
    memory = (BYTE *)XPhysicalAlloc(max_size * 2, XPHYS_ANY_ADDRESS, 0, PAGE_READWRITE);
    packets.ready = memory + max_size;
    packet_memory = memory;
    packets.loading = memory;
    packets.buffer_size = max_size;
    packets.overlapped.Offset = 0;
    packets.overlapped.OffsetHigh = 0;
    if (!ReadFile(packets.file, memory, first_size, NULL, &packets.overlapped) && GetLastError() != ERROR_IO_PENDING) {
        close();
        sysError();
        return E_FAIL;
    }
    return start(format, device, unused);
}

/* Lets the decoder go on. Returns the texture with the newest whole frame; NULL if no frame is there yet or nothing new came this time.
   When the film is over, `playing` becomes 0. The parameter is not used.
   BUG (original): start() sets decode_index to 0 while `decoding` is textures[1]. So after the first new frame `decoding` is textures[1]
   again, the texture that has just become `shown`, and the film's second frame is decoded into the texture that is on the screen. From the
   third frame on the two take turns. Read from the code (0x1f69b to 0x1f6be, 0x1f8a1 to 0x1f8bc); whether it can be seen is not known. */
// XBOX 0x0001f860
IDirect3DTexture8 *XmvPlayer::frame(IDirect3DDevice8 *device)
{
    bool nothing_new = false;
    IDirect3DSurface8 *surface;
    DWORD result;

    IDirect3DTexture8_GetSurfaceLevel(decoding, 0, &surface);
    result = XMV_FRAME_NONE;
    decoder->GetNextFrame(surface, &result, NULL);
    switch (result) {
    case XMV_FRAME_NONE:
        nothing_new = true;
        break;
    case XMV_FRAME_NEW:
        frame_no++;
        shown = decoding;
        decode_index = (decode_index - 1) & 1;
        decoding = textures[decode_index];
        break;
    case XMV_FRAME_END:
    case XMV_FRAME_FAIL:
        playing = 0;
        break;
    }
    if (surface) IDirect3DSurface8_Release(surface);
    if (frame_no < 0) return NULL;
    if (nothing_new) return NULL;
    return shown;
}

/* in hundredths of a decibel, 0 and below */
// XBOX 0x0001f900
void XmvPlayer::setVolume(LONG volume)
{
    if (stream) IDirectSoundStream_SetVolume(stream, volume);
}

// XBOX 0x0001f920
XmvPlayer::~XmvPlayer() { close(); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
