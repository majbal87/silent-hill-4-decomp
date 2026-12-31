/* Microsoft's film decoder of the Xbox (the program's section XMV), as far as the game's film player (pc/movie_graph.cpp) calls it: six
   functions. The declarations are ours: nothing here is copied from Microsoft's kit.

   How each thing is known:
   - The functions' places are the Xbox program's, and their names those that a public table gives to the program's own list of library
     numbers: likely, not proven. tools/xbox/libnames.txt has the names that the game's source uses; the whole result, work/xbox/libnames.tsv, is
     not there after a build: docs/xbox/library-names.md says what makes it.
   - The parameters are what the game's calls push (each function takes its own parameters off the stack); their meaning is what the game
     does with them. Their names are ours.
   - No public source was found for the fields of the two descriptions or for the numbers a frame's result can have, so those names are ours
     too, and a part the game does not touch is only its size.
   Include xbox_dsound.h and xbox_d3d.h first. */
#ifndef XBOX_XMV_H
#define XBOX_XMV_H
#ifdef __cplusplus
extern "C" {
#endif

typedef struct XMVDecoder XMVDecoder;   /* a film that is open; only pointers to it are used */
typedef struct XmvVideoDesc XmvVideoDesc;
typedef struct XmvAudioDesc XmvAudioDesc;

struct XmvVideoDesc {                   /* what the film's pictures are like, 0x10 bytes (names ours) */
    DWORD width;                        /* 00 pixels */
    DWORD height;                       /* 04 */
    DWORD unused_08;                    /* 08 not read by the game */
    DWORD audio_streams;                /* 0c how many sound tracks the film has */
};
struct XmvAudioDesc { DWORD unused[5]; };       /* what a sound track is like, 0x14 bytes; the game reads none of it */

/* The decoder does not read the file itself. It asks for the next packet of the film, and says when it is done with the one before and
   where and how large the following one is, so that the caller can read ahead.
   XmvGetPacket: puts the address and the size of the next packet into *packet and *size, or two zeros if it is not there yet.
   XmvReleasePacket: `next_offset` is the place in the file, `next_size` the size of the packet to read now; 0: there is none. */
typedef HRESULT (__stdcall *XmvGetPacket)(DWORD context, void **packet, DWORD *size);
typedef HRESULT (__stdcall *XmvReleasePacket)(DWORD context, LONGLONG next_offset, DWORD next_size);

#define XMV_SYNC_TO_REFRESH 4           /* XMVDecoder_CreateDecoderForPackets: the game passes 4. What it means was not followed into the library;
                                           the name is a guess of ours */
/* what XMVDecoder_GetNextFrame says, as the game's film player tells them apart (names ours) */
#define XMV_FRAME_NONE  0               /* nothing new: it is not yet time for the next frame */
#define XMV_FRAME_NEW   1               /* a frame was put into the surface */
#define XMV_FRAME_END   2               /* 2 and 3 both end the film; which is the end of the file and which a fault is not shown by the game */
#define XMV_FRAME_FAIL  3

/* `first_packet`: the first 0x1000 bytes of the file. `context` is handed to the two functions as it is. */
HRESULT __stdcall XMVDecoder_CreateDecoderForPackets(DWORD flags, void *first_packet, DWORD context, XmvGetPacket get, XmvReleasePacket release,
    XMVDecoder **decoder);                                                                                              /* 0x1ce960 */
void __stdcall XMVDecoder_CloseDecoder(XMVDecoder *decoder);                                                            /* 0x1cec77 */
void __stdcall XMVDecoder_GetVideoDescriptor(XMVDecoder *decoder, XmvVideoDesc *desc);                                  /* 0x1ced5b */
void __stdcall XMVDecoder_GetAudioDescriptor(XMVDecoder *decoder, DWORD track, XmvAudioDesc *desc);                     /* 0x1ced77 */
/* Makes the voice that plays a sound track, sent to the outputs in `bins`. `flags`: the game passes 0. */
HRESULT __stdcall XMVDecoder_EnableAudioStream(XMVDecoder *decoder, DWORD track, DWORD flags, DsMixBins *bins, IDirectSoundStream **stream);   /* 0x1cee0f */
/* Decodes the next frame into `surface` when its time has come; *result: XMV_FRAME_... The last parameter: the game passes NULL. */
HRESULT __stdcall XMVDecoder_GetNextFrame(XMVDecoder *decoder, IDirect3DSurface8 *surface, DWORD *result, void *unused);    /* 0x1cef8e */

#ifdef __cplusplus
}

/* For C++ the decoder is an object whose methods are the functions above. MATCH: XmvPlayer::start matches only so: the game fetches the
   decoder before it works out a call's other parameters, which a plain call of the functions above does not do (with plain calls 91 of
   its 101 instructions are the same). That the game's source called them as methods is a conclusion from that, not shown. frame() gives
   the same bytes either way. The methods are written here by us, each after the function it calls. */
struct XMVDecoder {
    void CloseDecoder() { XMVDecoder_CloseDecoder(this); }
    void GetVideoDescriptor(XmvVideoDesc *desc) { XMVDecoder_GetVideoDescriptor(this, desc); }
    void GetAudioDescriptor(DWORD track, XmvAudioDesc *desc) { XMVDecoder_GetAudioDescriptor(this, track, desc); }
    HRESULT EnableAudioStream(DWORD track, DWORD flags, DsMixBins *bins, IDirectSoundStream **stream)
        { return XMVDecoder_EnableAudioStream(this, track, flags, bins, stream); }
    HRESULT GetNextFrame(IDirect3DSurface8 *surface, DWORD *result, void *unused) { return XMVDecoder_GetNextFrame(this, surface, result, unused); }
};
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
