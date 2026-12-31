/* A Direct3D 8 that draws nothing: it lets the game go on without a picture. Here a real drawing layer has to come; include/d3d8.h is the list of what it must answer.
   The game's calls that begin, end and show a frame are left out of the main loop too: start.c names them.
   Textures, buffers and surfaces can be made, written and read back; the states are kept, because the game asks for them again. All else is only counted. */
#include <d3d8.h>
#include <d3dx8math.h>
#include <stdio.h>
#include "trial.h"

typedef struct { const struct SurfaceTable *lpVtbl; UINT w, h, size; D3DFORMAT format; BYTE *data; } Object;           /* any of the four kinds */
struct IDirect3DDevice8 { DWORD render[256], stage[8][32]; };

static long picture_calls, picture_draws, picture_textures, picture_buffers;
static IDirect3DDevice8 device;
static DWORD release(IDirect3DSurface8 *surface) { return 0; }          /* nothing is given back */
static const struct SurfaceTable surface_table = { release };

static Object *make(UINT w, UINT h, UINT size, D3DFORMAT format)
{
    Object *o = window_memory(sizeof(Object));

    o->lpVtbl = &surface_table; o->w = w; o->h = h; o->format = format;
    o->size = size ? size : (w ? w : 1) * (h ? h : 1) * 4 * 2;          /* a texture's smaller copies too: together less than one more of the first */
    return o;
}
static BYTE *data(Object *o) { if (!o->data) o->data = window_memory(o->size + 64); return o->data; }          /* only for those that are written or read */

void picture_report(void) { printf("the picture: %ld calls, %ld of them would draw; %ld textures, %ld buffers\n", picture_calls, picture_draws, picture_textures, picture_buffers); }
IDirect3DDevice8 *picture_start(void) { return &device; }
IDirect3DSurface8 *picture_surface(UINT w, UINT h) { return (IDirect3DSurface8 *)make(w, h, 0, D3DFMT_X8R8G8B8); }

/* ---------------------------------------------------------------- in the place of src/pc/resource_cache.cpp, which makes these and remembers them */
HRESULT cacheCreateTexture(IDirect3DDevice8 *dev, UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **tex, int keep)
{
    picture_textures++; *tex = (IDirect3DTexture8 *)make(w, h, 0, format); return D3D_OK;
}
HRESULT cacheCreateVertexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer8 **vb, int keep)
{
    picture_buffers++; *vb = (IDirect3DVertexBuffer8 *)make(0, 0, size, 0); return D3D_OK;
}
HRESULT cacheCreateIndexBuffer(IDirect3DDevice8 *dev, UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer8 **ib, int keep)
{
    picture_buffers++; *ib = (IDirect3DIndexBuffer8 *)make(0, 0, size, 0); return D3D_OK;
}
int cacheReleaseTexture(IDirect3DTexture8 *tex) { return 0; }
int cacheReleaseVertexBuffer(IDirect3DVertexBuffer8 *vb) { return 0; }
int cacheReleaseIndexBuffer(IDirect3DIndexBuffer8 *ib) { return 0; }
void pcTextureMoved(void *to, void *from, unsigned int size) {}
void pcTextureDelete(void *from, void *to) {}
void pcTextureFlush(void *from) {}
void pcTextureMove(void *from, void *to, int move_offset) {}

/* ---------------------------------------------------------------- objects */
HRESULT IDirect3DTexture8_GetLevelDesc(IDirect3DTexture8 *tex, UINT level, D3DSURFACE_DESC *d)
{
    Object *o = (Object *)tex;

    picture_calls++; memset(d, 0, sizeof(*d)); d->Format = o->format;
    d->Width = o->w >> level ? o->w >> level : 1; d->Height = o->h >> level ? o->h >> level : 1; d->Size = d->Width * d->Height * 4;
    return D3D_OK;
}
HRESULT IDirect3DTexture8_GetSurfaceLevel(IDirect3DTexture8 *tex, UINT level, IDirect3DSurface8 **surface) { Object *o = (Object *)tex; picture_calls++; *surface = (IDirect3DSurface8 *)make(o->w >> level, o->h >> level, 0, o->format); return D3D_OK; }
HRESULT IDirect3DTexture8_LockRect(IDirect3DTexture8 *tex, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags)
{
    Object *o = (Object *)tex;

    picture_calls++; locked->Pitch = (o->w >> level ? o->w >> level : 1) * 4; locked->pBits = data(o);          /* every level the same memory: nobody looks at it */
    return D3D_OK;
}
HRESULT IDirect3DTexture8_UnlockRect(IDirect3DTexture8 *tex, UINT level) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DVertexBuffer8_Lock(IDirect3DVertexBuffer8 *vb, UINT offset, UINT size, BYTE **to, DWORD flags) { Object *o = (Object *)vb; picture_calls++; *to = data(o) + (offset < o->size ? offset : 0); return D3D_OK; }
HRESULT IDirect3DVertexBuffer8_Unlock(IDirect3DVertexBuffer8 *vb) { picture_calls++; return D3D_OK; }
DWORD IDirect3DSurface8_Release(IDirect3DSurface8 *surface) { picture_calls++; return 0; }
HRESULT IDirect3DDevice8_CreateImageSurface(IDirect3DDevice8 *dev, UINT w, UINT h, D3DFORMAT format, IDirect3DSurface8 **surface) { picture_calls++; *surface = (IDirect3DSurface8 *)make(w, h, 0, format); return D3D_OK; }

/* ---------------------------------------------------------------- states */
HRESULT IDirect3DDevice8_SetRenderState(IDirect3DDevice8 *dev, D3DRENDERSTATETYPE state, DWORD value) { picture_calls++; dev->render[state & 255] = value; return D3D_OK; }
HRESULT IDirect3DDevice8_GetRenderState(IDirect3DDevice8 *dev, D3DRENDERSTATETYPE state, DWORD *value) { picture_calls++; *value = dev->render[state & 255]; return D3D_OK; }
HRESULT IDirect3DDevice8_SetTextureStageState(IDirect3DDevice8 *dev, DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value) { picture_calls++; dev->stage[stage & 7][state & 31] = value; return D3D_OK; }
HRESULT IDirect3DDevice8_GetTextureStageState(IDirect3DDevice8 *dev, DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD *value) { picture_calls++; *value = dev->stage[stage & 7][state & 31]; return D3D_OK; }

/* ---------------------------------------------------------------- only counted */
static DWORD n_shaders;
HRESULT IDirect3DDevice8_CreateVertexShader(IDirect3DDevice8 *dev, const DWORD *points, const DWORD *code, DWORD *shader, DWORD usage) { picture_calls++; *shader = ++n_shaders; return D3D_OK; }
HRESULT IDirect3DDevice8_CreatePixelShader(IDirect3DDevice8 *dev, const DWORD *code, DWORD *shader) { picture_calls++; *shader = ++n_shaders; return D3D_OK; }
HRESULT IDirect3DDevice8_DeleteVertexShader(IDirect3DDevice8 *dev, DWORD shader) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetVertexShader(IDirect3DDevice8 *dev, DWORD shader) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetVertexShaderConstant(IDirect3DDevice8 *dev, DWORD first, const void *values, DWORD n) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetPixelShader(IDirect3DDevice8 *dev, DWORD shader) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetPixelShaderConstant(IDirect3DDevice8 *dev, DWORD first, const void *values, DWORD n) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetTexture(IDirect3DDevice8 *dev, DWORD stage, IDirect3DBaseTexture8 *tex) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetStreamSource(IDirect3DDevice8 *dev, UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetIndices(IDirect3DDevice8 *dev, IDirect3DIndexBuffer8 *ib, UINT base) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_DrawPrimitive(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT first, UINT n) { picture_calls++; picture_draws++; return D3D_OK; }
HRESULT IDirect3DDevice8_DrawIndexedPrimitive(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT lowest, UINT n_points, UINT first, UINT n) { picture_calls++; picture_draws++; return D3D_OK; }
HRESULT IDirect3DDevice8_DrawPrimitiveUP(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT n, const void *points, UINT stride) { picture_calls++; picture_draws++; return D3D_OK; }
HRESULT IDirect3DDevice8_DrawIndexedPrimitiveUP(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT lowest, UINT n_points, UINT n, const void *indices, D3DFORMAT format, const void *points, UINT stride) { picture_calls++; picture_draws++; return D3D_OK; }
HRESULT IDirect3DDevice8_Clear(IDirect3DDevice8 *dev, DWORD n_rects, const void *rects, DWORD what, D3DCOLOR color, float z, DWORD stencil) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_SetRenderTarget(IDirect3DDevice8 *dev, IDirect3DSurface8 *target, IDirect3DSurface8 *depth) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_CopyRects(IDirect3DDevice8 *dev, IDirect3DSurface8 *from, const RECT *rects, UINT n, IDirect3DSurface8 *to, const POINT *points) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_EndScene(IDirect3DDevice8 *dev) { picture_calls++; return D3D_OK; }
HRESULT IDirect3DDevice8_Present(IDirect3DDevice8 *dev, const RECT *from, const RECT *to, HWND window, const void *region) { picture_calls++; return D3D_OK; }
void IDirect3DDevice8_SetGammaRamp(IDirect3DDevice8 *dev, DWORD flags, const D3DGAMMARAMP *ramp) { picture_calls++; }

D3DXMATRIX *D3DXMatrixTranspose(D3DXMATRIX *to, const D3DXMATRIX *from)
{
    D3DXMATRIX m = *from; int i, j;

    for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) to->m[i][j] = m.m[j][i];
    return to;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
