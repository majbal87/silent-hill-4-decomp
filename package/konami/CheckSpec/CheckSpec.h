/* CheckSpec.dll: what its functions fill in. Two programs ask it: the game (checkSpec in src/pc/main.c, which has a shorter copy of these structures in
   include/pc_checkspec.h) and sh4check.exe.

   Every function returns nothing and takes one structure. The caller writes the structure's size into its first field and zeros into the rest; if the
   size is not the one expected, the function does nothing. What cannot be found out stays as the caller left it. */
#pragma once
#include <d3d8.h>

typedef struct {
    DWORD size;                         /* 00 */
    DWORD mhz;                          /* 04 speed, measured */
    char maker[0x20];                   /* 08 "GenuineIntel", "AuthenticAMD" ...: cpuid gives 12 letters, the zero behind them is the caller's */
    char name[0x80];                    /* 28 up to 48 letters, added to what stands there */
    DWORD mmx;                          /* a8 not 0: the processor has MMX */
    DWORD sse;                          /* ac not 0: it has SSE */
    DWORD sse_works;                    /* b0 1: an SSE instruction ran without an exception */
} CheckCpuResult;                       /* 0xb4 bytes */

typedef struct {
    DWORD size;                         /* 00 */
    DWORD total, free;                  /* 04 the computer's memory in bytes */
} CheckMemoryResult;                    /* 0x0c bytes */

typedef struct {
    DWORD size;                         /* 00 */
    int keyboard;                       /* 04 1: at least one is connected */
    int pad;                            /* 08 the same for game controllers */
} CheckCtrlResult;                      /* 0x0c bytes */

typedef struct {
    DWORD size;                         /* 00 */
    int found;                          /* 04 1: there is a device that plays sound */
} CheckSoundResult;                     /* 0x08 bytes */

typedef struct {
    DWORD size;                         /* 00 */
    DWORD version, revision;            /* 04 the two numbers of DirectXSetupGetVersion, as they come. sh4check.exe takes the lower half of the
                                           first as major number and the upper half of the second as minor number. The game takes both whole */
    char text[0x20];                    /* 0c the version as the registry names it */
    int no_dsetup;                      /* 2c 1: dsetup.dll could not be loaded */
} CheckDirectXResult;                   /* 0x30 bytes */

typedef struct {
    DWORD size;                         /* 00 */
    char name[0x80];                    /* 04 "Microsoft Windows XP" ..., from the registry */
    int nt;                             /* 84 1: Windows NT, 2000, XP; 0: 95, 98, ME */
    DWORD version;                      /* 88 10 times the major number and the minor one: 51 is Windows XP */
} CheckOSResult;                        /* 0x8c bytes */

typedef struct {
    DWORD size;                         /* 000 */
    char name[0x80];                    /* 004 the card's */
    DWORD whql;                         /* 084 Direct3D's WHQLLevel: whether Microsoft has tested the driver */
    WORD vertex_shader;                 /* 088 version: high byte major, low byte minor */
    WORD pixel_shader;                  /* 08a */
    int has_stencil;                    /* 08c 1: a depth buffer with 24 bits and 8 bits of stencil */
    int has_dxt1, has_dxt2, has_dxt3, has_dxt4, has_dxt5;       /* 090 1: textures packed in this way */
    char text[0x100];                   /* 0a4 never filled */
    D3DCAPS8 caps;                      /* 1a4 everything Direct3D says about the card */
    DWORD memory;                       /* 278 the card's memory in bytes, as DirectDraw counts it */
    DWORD memory_free;                  /* 27c */
} CheckVideoResult;                     /* 0x280 bytes */

#ifdef CHECKSPEC_EXPORTS
#define CHECKSPEC_API extern "C" __declspec(dllexport)
#else
#define CHECKSPEC_API extern "C"
#endif
CHECKSPEC_API void CheckCPU(CheckCpuResult *cpu);
CHECKSPEC_API void CheckMemory(CheckMemoryResult *memory);
CHECKSPEC_API void CheckCtrl(CheckCtrlResult *control);
CHECKSPEC_API void CheckSoundDevice(CheckSoundResult *sound);
CHECKSPEC_API void CheckDirectX(CheckDirectXResult *directx);
CHECKSPEC_API void CheckOS(CheckOSResult *os);
CHECKSPEC_API void CheckVideoAccelerator(CheckVideoResult *video);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
