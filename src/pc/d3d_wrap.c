/* pc/d3d_wrap.c: the Direct3D 8 calls for textures and buffers as ordinary functions. They only pass their parameters on. The drawing code uses
   these, or directly Microsoft's macros (IDirect3DDevice8_...), which do the same. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "sh4.h"
#include "pc_d3d.h"

// PC 0x00415e10
HRESULT d3dSetIndices(IDirect3DDevice8 *dev, IDirect3DIndexBuffer8 *ib, UINT base) { return IDirect3DDevice8_SetIndices(dev, ib, base); }
// PC 0x00415e30
HRESULT d3dSetStreamSource(IDirect3DDevice8 *dev, UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride) { return IDirect3DDevice8_SetStreamSource(dev, stream, vb, stride); }
// PC 0x00415e50
HRESULT d3dSetTexture(IDirect3DDevice8 *dev, DWORD stage, IDirect3DTexture8 *tex) { return IDirect3DDevice8_SetTexture(dev, stage, (IDirect3DBaseTexture8 *)tex); }
// PC 0x00415e70
HRESULT d3dTextureLock(IDirect3DTexture8 *tex, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags) { return IDirect3DTexture8_LockRect(tex, level, locked, rect, flags); }
// PC 0x00415e90
HRESULT d3dTextureUnlock(IDirect3DTexture8 *tex, UINT level) { return IDirect3DTexture8_UnlockRect(tex, level); }
// PC 0x00415ea0
HRESULT d3dTextureGetSurface(IDirect3DTexture8 *tex, UINT level, IDirect3DSurface8 **surface) { return IDirect3DTexture8_GetSurfaceLevel(tex, level, surface); }
// PC 0x00415ec0
HRESULT d3dTextureGetDesc(IDirect3DTexture8 *tex, UINT level, D3DSURFACE_DESC *desc) { return IDirect3DTexture8_GetLevelDesc(tex, level, desc); }

/* These two serve index buffers too, with a cast: both kinds of buffer have Lock and Unlock at the same place in their function table. */
// PC 0x00415ee0
HRESULT d3dBufferUnlock(IDirect3DVertexBuffer8 *vb) { return IDirect3DVertexBuffer8_Unlock(vb); }
// PC 0x00415ef0
HRESULT d3dBufferLock(IDirect3DVertexBuffer8 *vb, UINT offset, UINT size, BYTE **data, DWORD flags) { return IDirect3DVertexBuffer8_Lock(vb, offset, size, data, flags); }

/* Returns 1 if the pointer is not NULL. */
// PC 0x00415f10
int d3dExists(void *resource) { return resource != NULL; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
