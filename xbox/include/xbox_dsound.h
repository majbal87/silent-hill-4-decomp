/* Microsoft's sound library of the Xbox (the program's section DSOUND; the system library's functions come from xbox_xapi.h), as far as the game's sound
   layer (pc/sound) calls it. The declarations are ours: nothing here is copied from Microsoft's kit.

   How each thing is known:
   - A function's place is the Xbox program's and stands behind it. Its name, and the names of its parameters where they are spelled as
     Microsoft does (pThis, dwApply ...), were found with open signature sets and the program's own list
     of library numbers: likely, not proven. tools/xbox/libnames.txt has the names that the game's source uses; the whole result,
     work/xbox/libnames.tsv, is not there after a build: docs/xbox/library-names.md says what makes it. The count and size of the parameters
     are what the game's calls push.
   - A number or a field with one of Microsoft's names has a public source that says so: the PC's DirectSound header of the compiler
     (toolchain/msvc7.0/Include/DSOUND.H), or a page named in docs/xbox/sound.md. The comment at each says which.
   - Everything else has a name of ours, and the comment says "ours". No public source was found for Microsoft's name of it. What it means
     is read from what the game does with it, or from the library's own instructions where the comment says so.
   - A structure has the fields the game fills, at the places where it fills them; what the game only clears is `unused_...`.

   The library's functions are plain ones that take the object first (IDirectSoundBuffer_PlayEx(buffer, ...)). For C++ each object is
   declared here as a class whose members hand on to them, so that the game's code can say buffer->PlayEx(...). That the game's source was
   written so is a conclusion from its instructions: it works out the object before the other arguments, which a plain call does not do
   (SoundPack::start, 0x17210, loads the buffer once in front of its two PlayEx calls and matches only so). The third object, a voice that
   is fed while it plays (IDirectSoundStream), is called through its table of methods as well. */
#ifndef XBOX_DSOUND_H
#define XBOX_DSOUND_H
#ifndef _KERNEL32_
#define _KERNEL32_              /* the Xbox has the system's functions inside the program (QueryPerformanceCounter at 0x1722b0, CreateFileA at
                                   0x1729db): with this, windows.h declares them as plain functions and not as imports from a DLL */
#endif
#include <windows.h>
#include <mmsystem.h>           /* WAVEFORMATEX */
#include "xbox_xapi.h"          /* the system library's own: XGetDiskSectorSizeA, XGetAudioFlags, XPhysicalAlloc, XPhysicalFree */

#ifdef __cplusplus
struct IDirectSound;                    /* the one sound device; it also is the listener of 3D sound */
struct IDirectSoundBuffer;              /* a voice that plays sound lying in memory */
struct IDirectSoundStream;              /* a voice that is fed packets of sound while it plays */
extern "C" {
#else
typedef struct IDirectSound IDirectSound;
typedef struct IDirectSoundBuffer IDirectSoundBuffer;
typedef struct IDirectSoundStream IDirectSoundStream;
#endif

/* ---------------------------------------------------------------- numbers */
/* The outputs ("mixbins") a voice can be sent to. 0 to 5, the six speakers, and 10, the echo, have Microsoft's names: an open emulator's
   header and the source of another Xbox game give them these numbers (sound.md, section 3, links 6, 14 and 22). 6 to 9 are the four inputs of
   the 3D sound by several public descriptions that agree (the same section); their names are ours. */
#define DSMIXBIN_FRONT_LEFT    0
#define DSMIXBIN_FRONT_RIGHT   1
#define DSMIXBIN_FRONT_CENTER  2
#define DSMIXBIN_LOW_FREQUENCY 3
#define DSMIXBIN_BACK_LEFT     4
#define DSMIXBIN_BACK_RIGHT    5
#define MIXBIN_3D_FRONT_LEFT   6        /* ours */
#define MIXBIN_3D_FRONT_RIGHT  7        /* ours */
#define MIXBIN_3D_BACK_LEFT    8        /* ours */
#define MIXBIN_3D_BACK_RIGHT   9        /* ours */
#define DSMIXBIN_I3DL2         10

/* The flags of IDirectSoundBuffer_PlayEx. */
#define DSBPLAY_LOOPING 1               /* the PC's header: begin again at the end of the loop region */
#define PLAY_FROM_START 2               /* ours. Without it the library's Play (0x1b8cea) goes on where the voice was stopped. The game always passes it */
#define PLAY_WAITS_FOR_SYNCH 4          /* ours. The voice does not begin until IDirectSound_SynchPlayback: Play sets a bit of the voice's state for it */

/* What IDirectSoundBuffer_GetStatus gives, as SoundPack::state asks it. */
#define DSBSTATUS_PLAYING 1             /* the PC's header */
#define BUFFER_STATUS_PAUSED 2          /* ours. The library (0x1b889e) gives 2 in the place of 1 while one of three bits of the voice's state is set, the
                                           bits that make a stream's status STREAM_STATUS_PAUSED; the PC's header has another meaning for 2 */
#define DSBSTATUS_LOOPING 4             /* the PC's header */

/* What IDirectSoundStream's GetStatus gives; the names are ours, the meaning is read from the library (0x1b5aa4). */
#define STREAM_STATUS_PLAYING 0x10000   /* the stream sounds and is not held: SoundStreams::close waits for this bit to go out */
#define STREAM_STATUS_PAUSED  0x20000
#define STREAM_STATUS_STARVED 0x40000   /* given together with PAUSED while one more bit of the stream's state is set. A guess from what the game does
                                           with it (SoundStreams::sendBlocks): the stream has played all the packets it was given */

#define DS3D_IMMEDIATE 0                /* the PC's header. The last parameter of the 3D settings: at once, */
#define DS3D_DEFERRED  1                /* or with the next IDirectSound_CommitDeferredSettings */

/* The flags of a voice's description. */
#define DSBCAPS_CTRL3D 0x10             /* the PC's header: the voice has a place. The game gives it to voices 50 to 99 */
#define BUFFER_FLAG_40000 0x40000       /* ours. The game gives it to the same voices; what it does on the Xbox has not been read */

/* ---------------------------------------------------------------- structures */
/* A list of outputs, each with a volume in hundredths of a decibel, 0 the loudest. Names ours. */
typedef struct { DWORD bin; LONG volume; } DsMixBinVolume;
typedef struct { DWORD count; const DsMixBinVolume *pairs; } DsMixBins;

typedef struct {                        /* the description of a voice for DirectSoundCreateBuffer, 0x18 bytes. Names ours */
    DWORD unused_00;                    /* 00 */
    DWORD flags;                        /* 04  DSBCAPS_CTRL3D ... */
    DWORD bytes;                        /* 08  the game sets 0 and gives the sound later (IDirectSoundBuffer_SetBufferData) */
    WAVEFORMATEX *format;               /* 0c */
    const DsMixBins *bins;              /* 10  NULL: the library's own choice */
    DWORD unused_14;                    /* 14 */
} DsBufferDesc;

typedef struct {                        /* the description of a stream for DirectSoundCreateStream, 0x18 bytes. Names ours */
    DWORD flags;                        /* 00  the game sets 0 */
    DWORD max_packets;                  /* 04  the game sets 9; a guess: how many packets the stream can hold at once */
    WAVEFORMATEX *format;               /* 08 */
    DWORD unused_0c[2];                 /* 0c */
    const DsMixBins *bins;              /* 14 */
} DsStreamDesc;

/* A piece of sound for a stream, 0x18 bytes: what IDirectSoundStream::Process takes. Names ours; SoundStreams::sendBlocks fills it. */
typedef struct DsPacket {
    void *data;                         /* 00 */
    DWORD bytes;                        /* 04 */
    DWORD unused_08;                    /* 08 */
    DWORD *status;                      /* 0c  the library writes here what became of the packet */
    DWORD unused_10[2];                 /* 10 */
} DsPacket;
#define PACKET_STATUS_PENDING 0x8000000a        /* ours. The one value the game asks for (SoundStreams::checkBlock): while it stands in a packet's
                                                   status the game takes the packet as not played yet. The number is that of E_PENDING */

/* The twelve values of an echo setting (I3DL2), 0x30 bytes. The structure's name is ours, after the function that takes it. The fields are
   the twelve of the PC's header (DSFXI3DL2Reverb there) in the same order, which is the standard's (sound.md, section 1). */
typedef struct {
    LONG lRoom;
    LONG lRoomHF;
    float flRoomRolloffFactor;
    float flDecayTime;
    float flDecayHFRatio;
    LONG lReflections;
    float flReflectionsDelay;
    LONG lReverb;
    float flReverbDelay;
    float flDiffusion;
    float flDensity;
    float flHFReference;
} DsI3DL2Listener;

/* Two numbers of effects in the effects file, for XAudioDownloadEffectsImage. Names ours. The game passes 3 and 4. That the first names the
   echo is a guess: effect 3 of dsstdfx.bin is by far the largest and the only one with much delay memory (sound.md, section 2). What the
   second one names is not known. */
typedef struct { DWORD echo_effect; DWORD other_effect; } DsEffectsImageLoc;


/* ---------------------------------------------------------------- the device */
HRESULT WINAPI DirectSoundCreate(void *pguidDeviceId, IDirectSound **ppDirectSound, void *pUnused3);   /* 0x1b3b82 */
void WINAPI DirectSoundUseFullHRTF(void);               /* 0x1b0ead */
void WINAPI DirectSoundDoWork(void);                    /* 0x1b1e5e  once a frame, at the end of SoundEngine::exec */
HRESULT WINAPI XAudioDownloadEffectsImage(const char *pszImageName, const DsEffectsImageLoc *pImageLoc, DWORD dwFlags, void **ppImageDesc);   /* 0x1b1e87 */
HRESULT WINAPI IDirectSound_SynchPlayback(IDirectSound *pThis);                                /* 0x1b1d2f */
HRESULT WINAPI IDirectSound_CommitDeferredSettings(IDirectSound *pThis);                       /* 0x1b3427 */
HRESULT WINAPI IDirectSound_SetDopplerFactor(IDirectSound *pThis, float fDopplerFactor, DWORD dwApply);        /* 0x1b38c0 */
HRESULT WINAPI IDirectSound_SetRolloffFactor(IDirectSound *pThis, float fRolloffFactor, DWORD dwApply);        /* 0x1b3963 */
HRESULT WINAPI IDirectSound_SetOrientation(IDirectSound *pThis, float xFront, float yFront, float zFront,
                                           float xTop, float yTop, float zTop, DWORD dwApply);         /* 0x1b38e4 */
HRESULT WINAPI IDirectSound_SetPosition(IDirectSound *pThis, float x, float y, float z, DWORD dwApply);        /* 0x1b392e */
HRESULT WINAPI IDirectSound_SetVelocity(IDirectSound *pThis, float x, float y, float z, DWORD dwApply);        /* 0x1b3987 */
HRESULT WINAPI IDirectSound_SetI3DL2Listener(IDirectSound *pThis, const DsI3DL2Listener *pds3dl, DWORD dwApply);       /* 0x1b39bc */

/* ---------------------------------------------------------------- a voice for sound in memory */
HRESULT WINAPI DirectSoundCreateBuffer(const DsBufferDesc *pdsbd, IDirectSoundBuffer **ppBuffer);      /* 0x1b3bc9 */
ULONG WINAPI IDirectSoundBuffer_Release(IDirectSoundBuffer *pThis);                            /* 0x1b0e97 */
HRESULT WINAPI IDirectSoundBuffer_SetBufferData(IDirectSoundBuffer *pThis, void *pvBufferData, DWORD dwBufferBytes);   /* 0x1b2f30 */
HRESULT WINAPI IDirectSoundBuffer_SetFormat(IDirectSoundBuffer *pThis, const WAVEFORMATEX *pwfxFormat);        /* 0x1b2f14 */
HRESULT WINAPI IDirectSoundBuffer_SetPlayRegion(IDirectSoundBuffer *pThis, DWORD dwPlayStart, DWORD dwPlayLength);     /* 0x1b2927 */
HRESULT WINAPI IDirectSoundBuffer_SetLoopRegion(IDirectSoundBuffer *pThis, DWORD dwLoopStart, DWORD dwLoopLength);     /* 0x1b1dfb */
HRESULT WINAPI IDirectSoundBuffer_PlayEx(IDirectSoundBuffer *pThis, LONGLONG rtTimeStamp, DWORD dwFlags);      /* 0x1b1da3 */
HRESULT WINAPI IDirectSoundBuffer_Stop(IDirectSoundBuffer *pThis);                             /* 0x1b1dc7 */
HRESULT WINAPI IDirectSoundBuffer_Pause(IDirectSoundBuffer *pThis, DWORD dwPause);             /* 0x1b1ddf */
HRESULT WINAPI IDirectSoundBuffer_GetStatus(IDirectSoundBuffer *pThis, DWORD *pdwStatus);      /* 0x1b1e1b */
HRESULT WINAPI IDirectSoundBuffer_SetVolume(IDirectSoundBuffer *pThis, LONG lVolume);          /* 0x1b1d47 */
HRESULT WINAPI IDirectSoundBuffer_SetMixBins(IDirectSoundBuffer *pThis, const DsMixBins *mixBins);     /* 0x1b2811 */
HRESULT WINAPI IDirectSoundBuffer_SetMixBinVolumes(IDirectSoundBuffer *pThis, const DsMixBins *pMixBins);      /* 0x1b1d63 */
HRESULT WINAPI IDirectSoundBuffer_SetPosition(IDirectSoundBuffer *pThis, float x, float y, float z, DWORD dwApply);    /* 0x1b2875 */
HRESULT WINAPI IDirectSoundBuffer_SetVelocity(IDirectSoundBuffer *pThis, float x, float y, float z, DWORD dwApply);    /* 0x1b28aa */
HRESULT WINAPI IDirectSoundBuffer_SetMinDistance(IDirectSoundBuffer *pThis, float flMinDistance, DWORD dwApply);       /* 0x1b2851 */
HRESULT WINAPI IDirectSoundBuffer_SetMaxDistance(IDirectSoundBuffer *pThis, float flMaxDistance, DWORD dwApply);       /* 0x1b282d */
HRESULT WINAPI IDirectSoundBuffer_SetRolloffFactor(IDirectSoundBuffer *pThis, float flRolloffFactor, DWORD dwApply);   /* 0x1b2903 */
HRESULT WINAPI IDirectSoundBuffer_SetDopplerFactor(IDirectSoundBuffer *pThis, float flDopplerFactor, DWORD dwApply);   /* 0x1b28df */

/* ---------------------------------------------------------------- a voice that is fed while it plays */
HRESULT WINAPI DirectSoundCreateStream(const DsStreamDesc *pdssd, IDirectSoundStream **ppStream);      /* 0x1b3c20 */
/* Fills in the description of plain sound (PCM) with this many channels, samples a second and bits a sample. */
void WINAPI XAudioCreatePcmFormat(WORD nChannels, DWORD nSamplesPerSec, WORD wBitsPerSample, WAVEFORMATEX *pwfx);      /* 0x1b0f16 */
HRESULT WINAPI IDirectSoundStream_SetVolume(IDirectSoundStream *pThis, LONG lVolume);          /* 0x1b1e37 */
HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(IDirectSoundStream *pThis, const DsMixBins *pMixBins);      /* 0x1b1e3c */
HRESULT WINAPI IDirectSoundStream_Pause(IDirectSoundStream *pThis, DWORD dwPause);             /* 0x1b1e41 */
HRESULT WINAPI IDirectSoundStream_FlushEx(IDirectSoundStream *pThis, LONGLONG rtTimeStamp, DWORD dwFlags);     /* 0x1b1e46 */

#ifdef __cplusplus
}

/* ---------------------------------------------------------------- the objects for C++: see the head of this file */
struct IDirectSound {
    HRESULT SynchPlayback() { return IDirectSound_SynchPlayback(this); }
    HRESULT CommitDeferredSettings() { return IDirectSound_CommitDeferredSettings(this); }
    HRESULT SetDopplerFactor(float fDopplerFactor, DWORD dwApply) { return IDirectSound_SetDopplerFactor(this, fDopplerFactor, dwApply); }
    HRESULT SetRolloffFactor(float fRolloffFactor, DWORD dwApply) { return IDirectSound_SetRolloffFactor(this, fRolloffFactor, dwApply); }
    HRESULT SetOrientation(float xFront, float yFront, float zFront, float xTop, float yTop, float zTop, DWORD dwApply)
        { return IDirectSound_SetOrientation(this, xFront, yFront, zFront, xTop, yTop, zTop, dwApply); }
    HRESULT SetPosition(float x, float y, float z, DWORD dwApply) { return IDirectSound_SetPosition(this, x, y, z, dwApply); }
    HRESULT SetVelocity(float x, float y, float z, DWORD dwApply) { return IDirectSound_SetVelocity(this, x, y, z, dwApply); }
    HRESULT SetI3DL2Listener(const DsI3DL2Listener *pds3dl, DWORD dwApply) { return IDirectSound_SetI3DL2Listener(this, pds3dl, dwApply); }
};

struct IDirectSoundBuffer {
    ULONG Release() { return IDirectSoundBuffer_Release(this); }
    HRESULT SetBufferData(void *pvBufferData, DWORD dwBufferBytes) { return IDirectSoundBuffer_SetBufferData(this, pvBufferData, dwBufferBytes); }
    HRESULT SetFormat(const WAVEFORMATEX *pwfxFormat) { return IDirectSoundBuffer_SetFormat(this, pwfxFormat); }
    HRESULT SetPlayRegion(DWORD dwPlayStart, DWORD dwPlayLength) { return IDirectSoundBuffer_SetPlayRegion(this, dwPlayStart, dwPlayLength); }
    HRESULT SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength) { return IDirectSoundBuffer_SetLoopRegion(this, dwLoopStart, dwLoopLength); }
    HRESULT PlayEx(LONGLONG rtTimeStamp, DWORD dwFlags) { return IDirectSoundBuffer_PlayEx(this, rtTimeStamp, dwFlags); }
    HRESULT Stop() { return IDirectSoundBuffer_Stop(this); }
    HRESULT Pause(DWORD dwPause) { return IDirectSoundBuffer_Pause(this, dwPause); }
    HRESULT GetStatus(DWORD *pdwStatus) { return IDirectSoundBuffer_GetStatus(this, pdwStatus); }
    HRESULT SetVolume(LONG lVolume) { return IDirectSoundBuffer_SetVolume(this, lVolume); }
    HRESULT SetMixBins(const DsMixBins *mixBins) { return IDirectSoundBuffer_SetMixBins(this, mixBins); }
    HRESULT SetMixBinVolumes(const DsMixBins *pMixBins) { return IDirectSoundBuffer_SetMixBinVolumes(this, pMixBins); }
    HRESULT SetPosition(float x, float y, float z, DWORD dwApply) { return IDirectSoundBuffer_SetPosition(this, x, y, z, dwApply); }
    HRESULT SetVelocity(float x, float y, float z, DWORD dwApply) { return IDirectSoundBuffer_SetVelocity(this, x, y, z, dwApply); }
    HRESULT SetMinDistance(float flMinDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMinDistance(this, flMinDistance, dwApply); }
    HRESULT SetMaxDistance(float flMaxDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMaxDistance(this, flMaxDistance, dwApply); }
    HRESULT SetRolloffFactor(float flRolloffFactor, DWORD dwApply) { return IDirectSoundBuffer_SetRolloffFactor(this, flRolloffFactor, dwApply); }
    HRESULT SetDopplerFactor(float flDopplerFactor, DWORD dwApply) { return IDirectSoundBuffer_SetDopplerFactor(this, flDopplerFactor, dwApply); }
};

/* The seven methods of the table and their order are those of the object's table in the program (0x20f1cc: 0x1b1597, 0x1b15de, 0x1b162c,
   0x1b172b, 0x1b177c, 0x1b1693, 0x1b16e0), with the names libnames.tsv gives those seven places (CDirectSoundStream_AddRef ...). */
struct IDirectSoundStream {
    virtual ULONG __stdcall AddRef() = 0;                       /* 00 */
    virtual ULONG __stdcall Release() = 0;                      /* 04 */
    virtual HRESULT __stdcall GetInfo(void *pInfo) = 0;         /* 08  the game does not call it; what pInfo points to has not been read */
    virtual HRESULT __stdcall GetStatus(DWORD *pdwStatus) = 0;  /* 0c  STREAM_STATUS_... */
    virtual HRESULT __stdcall Process(const DsPacket *pInputBuffer, const DsPacket *pOutputBuffer) = 0;         /* 10  hands over a packet */
    virtual HRESULT __stdcall Discontinuity() = 0;              /* 14 */
    virtual HRESULT __stdcall Flush() = 0;                      /* 18 */
    HRESULT SetVolume(LONG lVolume) { return IDirectSoundStream_SetVolume(this, lVolume); }
    HRESULT SetMixBinVolumes(const DsMixBins *pMixBins) { return IDirectSoundStream_SetMixBinVolumes(this, pMixBins); }
    HRESULT Pause(DWORD dwPause) { return IDirectSoundStream_Pause(this, dwPause); }
    HRESULT FlushEx(LONGLONG rtTimeStamp, DWORD dwFlags) { return IDirectSoundStream_FlushEx(this, rtTimeStamp, dwFlags); }
};
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
