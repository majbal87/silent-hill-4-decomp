/* pc/d3d_wrap.c: on the PC, the Direct3D 8 calls for textures and buffers as ordinary functions that only pass their parameters on.

   XBOX: none of the ten is in the Xbox program: d3dSetIndices, d3dSetStreamSource, d3dSetTexture, d3dTextureLock, d3dTextureUnlock,
   d3dTextureGetSurface, d3dTextureGetDesc, d3dBufferUnlock, d3dBufferLock and d3dExists (PC 0x415e10 to 0x415f10).
   How that is known: each of the first nine would be the one place in the game that calls its function of the library. The game's functions
   call the library themselves: D3DDevice_SetIndices (0x181120) and D3DDevice_SetStreamSource (0x1841e0) from nine functions each,
   D3DDevice_SetTexture (0x180ee0) from thirteen, D3DTexture_LockRect (0x183350) from three, D3DTexture_GetSurfaceLevel2 (0x183300) from
   five, D3DVertexBuffer_Lock2 (0x184ea0) from five, D3DTexture_GetLevelDesc (0x1832f0) from one (0x156ef0, which also locks the texture and is
   no wrapper); `python3 -I tools/xbox/calls.py --to <address>` lists them. Unlocking is nothing on the Xbox. For d3dExists, which only
   compares a pointer with NULL, the game's code was searched for the forms such a function compiles to; none is there. That search can miss a
   form, so this one is likely, not proven.
   Nothing in this tree names them any more, and pc_d3d.h does not declare them. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "sh4.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
