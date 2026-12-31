/* The films. The game calls moviePlay (misc_movie.c); it sees only the first two functions.
   movie.cpp plays a film as a loop of its own: the game stands still meanwhile. movie_graph.cpp is the player it uses.

   XBOX: the PC's films are MPEG-1 files played through DirectShow (include/pc_movie.h: MovieGraph and the movieGraph... functions). None of
   that is in the Xbox program. Here the films are .xmv files, decoded by Microsoft's XMV library (xbox_xmv.h) into textures, and the player
   is one object of a class. The class, its members and their names are ours; there is no prototype for either file. */
#ifndef PC_MOVIE_H
#define PC_MOVIE_H

/* ---------------------------------------------------------------- movie.cpp */
#ifdef __cplusplus
extern "C" {
#endif
void moviePlay(int no);                         /* 0 to 13; comes back when the film is over or the player has skipped it. XBOX: returns
                                                   nothing (the PC's always returns 0; MoviePlay does not look at it) */
void movieSetVolume(int volume);                /* in tenths of a decibel, 0 and below */
#ifdef __cplusplus
}

/* ---------------------------------------------------------------- movie_graph.cpp (a C++ file must have xbox_dsound.h, xbox_d3d.h and
   xbox_xmv.h before this header) */

/* What the decoder's two packet functions work with: two buffers, each large enough for the film's largest packet, and the file. While the
   decoder works on one packet (`ready`), the next one is read into the other buffer in the background (`loading`). getPacket moves them
   on: ready becomes previous, loading becomes ready; releasePacket then reads the next packet into the buffer of `previous`. */
struct XmvPackets {
    DWORD buffer_size;                  /* 00 the size of the film's largest packet */
    BYTE *previous;                     /* 04 the packet the decoder had before; NULL once its buffer is being read into again */
    BYTE *ready;                        /* 08 the packet that was read last: after getPacket the one the decoder has now */
    BYTE *loading;                      /* 0c where the next one is being read to; NULL: nothing is being read */
    HANDLE file;                        /* 10 INVALID_HANDLE_VALUE: none */
    OVERLAPPED overlapped;              /* 14 the read that is under way */
    void *unused_28;                    /* 28 close() frees it; nothing sets it */
    DWORD unused_2c[3];                 /* 2c only ever cleared */
};                                      /* 0x38 bytes */

class XmvPlayer {
public:
    XMVDecoder *decoder;                /* 00 */
    XmvVideoDesc video;                 /* 04 */
    XmvAudioDesc audio;                 /* 14 of the last sound track; not read */
    IDirectSoundStream *stream;         /* 28 the voice of the last sound track */
    IDirect3DTexture8 *textures[2];     /* 2c the two that frames are decoded into in turn: target_tex[1] and screen_copy_tex (screen_tex.c) */
    int decode_index;                   /* 34 which of the two `decoding` is: start() sets 0 although it is textures[1] then (see frame()) */
    IDirect3DTexture8 *shown;           /* 38 holds the newest whole frame */
    IDirect3DTexture8 *decoding;        /* 3c the next frame goes here */
    int unused_40;                      /* 40 start() sets 0; not read */
    int frame_no;                       /* 44 frames decoded so far, less one; -1: none yet */
    int playing;                        /* 48 0: the film is over, or none is open */
    int overlay;                        /* 4c not 0: close() switches Direct3D's overlay off. Nothing sets it */
    int unused_50;                      /* 50 not touched */
    XmvPackets packets;                 /* 54 */
    void *packet_memory;                /* 8c both buffers in one piece */

    XmvPlayer();
    ~XmvPlayer();
    static HRESULT __stdcall getPacket(DWORD context, void **packet, DWORD *size);
    static HRESULT __stdcall releasePacket(DWORD context, LONGLONG next_offset, DWORD next_size);
    HRESULT close();
    HRESULT start(D3DFORMAT format, IDirect3DDevice8 *device, BOOL unused);
    HRESULT open(const char *path, D3DFORMAT format, IDirect3DDevice8 *device, BOOL unused);
    IDirect3DTexture8 *frame(IDirect3DDevice8 *device);
    void setVolume(LONG volume);
};                                      /* 0x90 bytes */
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
