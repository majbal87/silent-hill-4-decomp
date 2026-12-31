/* CheckSpec.dll, Konami's small library that looks at the computer: what its functions fill in. Only checkSpec (src/pc/main.c) uses it, and in the
   GOG build that gives up before it asks (docs/hand-edits.md).
   The structures are worked out from the library's code. Each begins with its own size, which the library checks. */
#ifndef PC_CHECKSPEC_H
#define PC_CHECKSPEC_H
#include <d3d8.h>

typedef struct {
    DWORD size;                         /* 00 */
    DWORD mhz;                          /* 04 speed of the processor */
    char rest[0xac];                    /* 08 its maker, 28 its name; a8, ac not 0: it has MMX, SSE; b0 1: an SSE instruction works */
} CheckCpu;                             /* 0xb4 bytes */
typedef struct { DWORD size; DWORD total, free; } CheckMemory;          /* 0x0c bytes; the computer's memory in bytes. The game does not use the answer */
typedef struct {
    DWORD size;                         /* 00 */
    DWORD version, revision;            /* 04 as dsetup.dll's DirectXSetupGetVersion gives them: version 0x00040008 is DirectX 8 (the upper half is always 4),
                                              the upper half of revision is the number after the point, its lower half the build. Both 0: not known */
    DWORD rest[8];                      /* 0c the version as a text, from the registry */
    DWORD failed;                       /* 2c 1: dsetup.dll, which is asked for the version, could not be loaded */
} CheckDirectX;                         /* 0x30 bytes */
typedef struct {
    DWORD size;                         /* 000 */
    char name[0x80];                    /* 004 the card's */
    DWORD whql;                         /* 084 Direct3D's WHQLLevel: whether Microsoft has tested the driver */
    WORD vertex_shader;                 /* 088 version: high byte major, low byte minor */
    WORD pixel_shader;                  /* 08a */
    int has_stencil;                    /* 08c */
    int has_dxt1, has_dxt2, has_dxt3, has_dxt4, has_dxt5;       /* 090 ways of packing textures */
    char text[0x100];                   /* 0a4 the library never fills it */
    D3DCAPS8 caps;                      /* 1a4 */
    DWORD memory;                       /* 278 bytes */
    DWORD memory_free;                  /* 27c DirectDraw's dwVidMemFree */
} CheckVideo;                           /* 0x280 bytes */
typedef struct { DWORD size; int found; } CheckSound;   /* 8 bytes */

typedef void (*CheckFunc)(void *what);                  /* CheckCPU, CheckMemory, CheckDirectX, CheckVideoAccelerator, CheckSoundDevice */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
