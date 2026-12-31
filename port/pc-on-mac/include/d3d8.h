/* Stand-in for Direct3D 8: the types, numbers and calls that the game's portable files use, and nothing else. Written for this trial from the calls in src/ and include/.
   On Windows each call goes through a table of the object's functions. Here each is a plain function; the list below is what a drawing layer has to answer. picture.c answers all of them by drawing nothing.
   The numbers are Direct3D's: the shaders' tables and the game's files hold them too. */
#ifndef STANDIN_D3D8_H
#define STANDIN_D3D8_H
#include <windows.h>
#define D3D_OK 0

/* ---------------------------------------------------------------- objects: what they hold is the layer's own matter */
typedef struct IDirect3DDevice8 IDirect3DDevice8;
typedef struct IDirect3DSurface8 IDirect3DSurface8;
struct IDirect3DSurface8 { const struct SurfaceTable { DWORD (*Release)(IDirect3DSurface8 *surface); } *lpVtbl; };          /* RELEASE in pc_d3d.h goes through a table; the layer's own data stands behind this */
typedef struct IDirect3DTexture8 IDirect3DTexture8;
typedef struct IDirect3DVertexBuffer8 IDirect3DVertexBuffer8;
typedef struct IDirect3DIndexBuffer8 IDirect3DIndexBuffer8;
typedef void IDirect3DBaseTexture8;             /* any kind of texture; the game has one kind only */

/* ---------------------------------------------------------------- formats and pieces of data */
typedef DWORD D3DCOLOR;                         /* 0xaarrggbb */
#define D3DCOLOR_ARGB(a, r, g, b) ((D3DCOLOR)(((a) & 255) << 24 | ((r) & 255) << 16 | ((g) & 255) << 8 | ((b) & 255)))
typedef enum { D3DFMT_A8R8G8B8 = 21, D3DFMT_X8R8G8B8 = 22, D3DFMT_INDEX16 = 101 } D3DFORMAT;          /* the files also bring DXT1 and DXT3, as the four letters */
typedef enum { D3DPOOL_DEFAULT = 0, D3DPOOL_MANAGED = 1 } D3DPOOL;
#define D3DUSAGE_RENDERTARGET 1
#define D3DLOCK_NOSYSLOCK 0x800
typedef struct { int Pitch; void *pBits; } D3DLOCKED_RECT;
typedef struct { D3DFORMAT Format; int Type; DWORD Usage; D3DPOOL Pool; UINT Size; int MultiSampleType; UINT Width, Height; } D3DSURFACE_DESC;
typedef struct { WORD red[256], green[256], blue[256]; } D3DGAMMARAMP;
typedef struct { DWORD unused; } D3DCAPS8;      /* only named, in pc_checkspec.h */
#define D3DFVF_XYZRHW 0x004                     /* a point given in pixels, with 1 / w */
#define D3DFVF_DIFFUSE 0x040
#define D3DFVF_TEX1 0x100
#define D3DFVF_TEX2 0x200
/* the description of a point for a vertex shader, in shaders/ and d3d_vshader.c */
#define D3DVSD_STREAM(n) (0x20000000u | (n))
#define D3DVSD_REG(reg, type) (0x40000000u | (type) << 16 | (reg))
#define D3DVSD_END() 0xffffffffu
#define D3DVSDT_FLOAT2 1
#define D3DVSDT_FLOAT3 2
#define D3DVSDT_FLOAT4 3
#define D3DVSDT_D3DCOLOR 4

/* ---------------------------------------------------------------- drawing */
typedef enum { D3DPT_POINTLIST = 1, D3DPT_LINELIST, D3DPT_LINESTRIP, D3DPT_TRIANGLELIST, D3DPT_TRIANGLESTRIP, D3DPT_TRIANGLEFAN, D3DPT_FORCE_DWORD = 0x7fffffff } D3DPRIMITIVETYPE;
#define D3DCLEAR_TARGET 1
#define D3DCLEAR_ZBUFFER 2
#define D3DCLEAR_STENCIL 4

typedef enum {
    D3DRS_ZENABLE = 7, D3DRS_FILLMODE = 8, D3DRS_SHADEMODE = 9, D3DRS_LINEPATTERN = 10, D3DRS_ZWRITEENABLE = 14, D3DRS_ALPHATESTENABLE = 15, D3DRS_LASTPIXEL = 16, D3DRS_SRCBLEND = 19, D3DRS_DESTBLEND = 20,
    D3DRS_CULLMODE = 22, D3DRS_ZFUNC = 23, D3DRS_ALPHAREF = 24, D3DRS_ALPHAFUNC = 25, D3DRS_DITHERENABLE = 26, D3DRS_ALPHABLENDENABLE = 27, D3DRS_FOGENABLE = 28, D3DRS_SPECULARENABLE = 29, D3DRS_ZVISIBLE = 30,
    D3DRS_FOGCOLOR = 34, D3DRS_FOGTABLEMODE = 35, D3DRS_FOGSTART = 36, D3DRS_FOGEND = 37, D3DRS_FOGDENSITY = 38, D3DRS_EDGEANTIALIAS = 40, D3DRS_ZBIAS = 47, D3DRS_RANGEFOGENABLE = 48,
    D3DRS_STENCILENABLE = 52, D3DRS_STENCILFAIL = 53, D3DRS_STENCILZFAIL = 54, D3DRS_STENCILPASS = 55, D3DRS_STENCILFUNC = 56, D3DRS_STENCILREF = 57, D3DRS_STENCILMASK = 58, D3DRS_STENCILWRITEMASK = 59,
    D3DRS_TEXTUREFACTOR = 60, D3DRS_WRAP0 = 128, D3DRS_WRAP1, D3DRS_WRAP2, D3DRS_WRAP3, D3DRS_WRAP4, D3DRS_WRAP5, D3DRS_WRAP6, D3DRS_WRAP7,
    D3DRS_CLIPPING = 136, D3DRS_LIGHTING = 137, D3DRS_AMBIENT = 139, D3DRS_FOGVERTEXMODE = 140, D3DRS_COLORVERTEX = 141, D3DRS_LOCALVIEWER = 142, D3DRS_NORMALIZENORMALS = 143,
    D3DRS_DIFFUSEMATERIALSOURCE = 145, D3DRS_SPECULARMATERIALSOURCE = 146, D3DRS_AMBIENTMATERIALSOURCE = 147, D3DRS_EMISSIVEMATERIALSOURCE = 148, D3DRS_VERTEXBLEND = 151, D3DRS_CLIPPLANEENABLE = 152,
    D3DRS_SOFTWAREVERTEXPROCESSING = 153, D3DRS_POINTSIZE = 154, D3DRS_POINTSIZE_MIN = 155, D3DRS_POINTSPRITEENABLE = 156, D3DRS_POINTSCALEENABLE = 157, D3DRS_POINTSCALE_A = 158, D3DRS_POINTSCALE_B = 159,
    D3DRS_POINTSCALE_C = 160, D3DRS_MULTISAMPLEANTIALIAS = 161, D3DRS_MULTISAMPLEMASK = 162, D3DRS_PATCHEDGESTYLE = 163, D3DRS_PATCHSEGMENTS = 164, D3DRS_DEBUGMONITORTOKEN = 165, D3DRS_POINTSIZE_MAX = 166,
    D3DRS_INDEXEDVERTEXBLENDENABLE = 167, D3DRS_COLORWRITEENABLE = 168, D3DRS_TWEENFACTOR = 170, D3DRS_BLENDOP = 171
} D3DRENDERSTATETYPE;
enum { D3DZB_FALSE, D3DZB_TRUE };
enum { D3DFILL_SOLID = 3 };
enum { D3DSHADE_FLAT = 1, D3DSHADE_GOURAUD = 2 };
enum { D3DCULL_NONE = 1, D3DCULL_CW, D3DCULL_CCW };
enum { D3DFOG_NONE };
enum { D3DCMP_NEVER = 1, D3DCMP_LESS, D3DCMP_EQUAL, D3DCMP_LESSEQUAL, D3DCMP_GREATER, D3DCMP_NOTEQUAL, D3DCMP_GREATEREQUAL, D3DCMP_ALWAYS };
enum { D3DBLEND_ZERO = 1, D3DBLEND_ONE = 2, D3DBLEND_SRCALPHA = 5, D3DBLEND_INVSRCALPHA = 6, D3DBLEND_DESTALPHA = 7, D3DBLEND_INVDESTALPHA = 8 };
enum { D3DBLENDOP_ADD = 1, D3DBLENDOP_SUBTRACT = 2, D3DBLENDOP_REVSUBTRACT = 3 };
enum { D3DSTENCILOP_KEEP = 1, D3DSTENCILOP_INCR = 7, D3DSTENCILOP_DECR = 8 };          /* these two go round at the ends */
enum { D3DCOLORWRITEENABLE_RED = 1, D3DCOLORWRITEENABLE_GREEN = 2, D3DCOLORWRITEENABLE_BLUE = 4, D3DCOLORWRITEENABLE_ALPHA = 8 };

typedef enum {
    D3DTSS_COLOROP = 1, D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_ALPHAOP, D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2, D3DTSS_BUMPENVMAT00, D3DTSS_BUMPENVMAT01, D3DTSS_BUMPENVMAT10, D3DTSS_BUMPENVMAT11, D3DTSS_TEXCOORDINDEX,
    D3DTSS_ADDRESSU = 13, D3DTSS_ADDRESSV, D3DTSS_BORDERCOLOR, D3DTSS_MAGFILTER, D3DTSS_MINFILTER, D3DTSS_MIPFILTER, D3DTSS_MIPMAPLODBIAS, D3DTSS_MAXMIPLEVEL, D3DTSS_MAXANISOTROPY, D3DTSS_BUMPENVLSCALE,
    D3DTSS_BUMPENVLOFFSET, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTSS_ADDRESSW, D3DTSS_COLORARG0, D3DTSS_ALPHAARG0, D3DTSS_RESULTARG
} D3DTEXTURESTAGESTATETYPE;
enum { D3DTOP_DISABLE = 1, D3DTOP_SELECTARG1 = 2, D3DTOP_SELECTARG2 = 3, D3DTOP_MODULATE = 4, D3DTOP_ADD = 7, D3DTOP_MODULATECOLOR_ADDALPHA = 19, D3DTOP_MULTIPLYADD = 25 };
enum { D3DTA_DIFFUSE, D3DTA_CURRENT, D3DTA_TEXTURE, D3DTA_TFACTOR };
enum { D3DTADDRESS_WRAP = 1, D3DTADDRESS_CLAMP = 3 };
enum { D3DTEXF_NONE, D3DTEXF_POINT, D3DTEXF_LINEAR };

/* ---------------------------------------------------------------- the calls */
#ifdef __cplusplus
extern "C" {
#endif
HRESULT IDirect3DDevice8_SetRenderState(IDirect3DDevice8 *dev, D3DRENDERSTATETYPE state, DWORD value);
HRESULT IDirect3DDevice8_GetRenderState(IDirect3DDevice8 *dev, D3DRENDERSTATETYPE state, DWORD *value);
HRESULT IDirect3DDevice8_SetTextureStageState(IDirect3DDevice8 *dev, DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value);
HRESULT IDirect3DDevice8_GetTextureStageState(IDirect3DDevice8 *dev, DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD *value);
HRESULT IDirect3DDevice8_CreateVertexShader(IDirect3DDevice8 *dev, const DWORD *points, const DWORD *code, DWORD *shader, DWORD usage);
HRESULT IDirect3DDevice8_DeleteVertexShader(IDirect3DDevice8 *dev, DWORD shader);
HRESULT IDirect3DDevice8_SetVertexShader(IDirect3DDevice8 *dev, DWORD shader);
HRESULT IDirect3DDevice8_SetVertexShaderConstant(IDirect3DDevice8 *dev, DWORD first, const void *values, DWORD n);
HRESULT IDirect3DDevice8_CreatePixelShader(IDirect3DDevice8 *dev, const DWORD *code, DWORD *shader);
HRESULT IDirect3DDevice8_SetPixelShader(IDirect3DDevice8 *dev, DWORD shader);
HRESULT IDirect3DDevice8_SetPixelShaderConstant(IDirect3DDevice8 *dev, DWORD first, const void *values, DWORD n);
HRESULT IDirect3DDevice8_SetTexture(IDirect3DDevice8 *dev, DWORD stage, IDirect3DBaseTexture8 *tex);
HRESULT IDirect3DDevice8_SetStreamSource(IDirect3DDevice8 *dev, UINT stream, IDirect3DVertexBuffer8 *vb, UINT stride);
HRESULT IDirect3DDevice8_SetIndices(IDirect3DDevice8 *dev, IDirect3DIndexBuffer8 *ib, UINT base);
HRESULT IDirect3DDevice8_DrawPrimitive(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT first, UINT n);
HRESULT IDirect3DDevice8_DrawIndexedPrimitive(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT lowest, UINT n_points, UINT first, UINT n);
HRESULT IDirect3DDevice8_DrawPrimitiveUP(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT n, const void *points, UINT stride);
HRESULT IDirect3DDevice8_DrawIndexedPrimitiveUP(IDirect3DDevice8 *dev, D3DPRIMITIVETYPE type, UINT lowest, UINT n_points, UINT n, const void *indices, D3DFORMAT format, const void *points, UINT stride);
HRESULT IDirect3DDevice8_Clear(IDirect3DDevice8 *dev, DWORD n_rects, const void *rects, DWORD what, D3DCOLOR color, float z, DWORD stencil);
HRESULT IDirect3DDevice8_SetRenderTarget(IDirect3DDevice8 *dev, IDirect3DSurface8 *target, IDirect3DSurface8 *depth);
HRESULT IDirect3DDevice8_CopyRects(IDirect3DDevice8 *dev, IDirect3DSurface8 *from, const RECT *rects, UINT n, IDirect3DSurface8 *to, const POINT *points);
HRESULT IDirect3DDevice8_CreateImageSurface(IDirect3DDevice8 *dev, UINT w, UINT h, D3DFORMAT format, IDirect3DSurface8 **surface);
HRESULT IDirect3DDevice8_EndScene(IDirect3DDevice8 *dev);
HRESULT IDirect3DDevice8_Present(IDirect3DDevice8 *dev, const RECT *from, const RECT *to, HWND window, const void *region);
void IDirect3DDevice8_SetGammaRamp(IDirect3DDevice8 *dev, DWORD flags, const D3DGAMMARAMP *ramp);
DWORD IDirect3DSurface8_Release(IDirect3DSurface8 *surface);
HRESULT IDirect3DTexture8_GetLevelDesc(IDirect3DTexture8 *tex, UINT level, D3DSURFACE_DESC *desc);
HRESULT IDirect3DTexture8_GetSurfaceLevel(IDirect3DTexture8 *tex, UINT level, IDirect3DSurface8 **surface);
HRESULT IDirect3DTexture8_LockRect(IDirect3DTexture8 *tex, UINT level, D3DLOCKED_RECT *locked, const RECT *rect, DWORD flags);
HRESULT IDirect3DTexture8_UnlockRect(IDirect3DTexture8 *tex, UINT level);
HRESULT IDirect3DVertexBuffer8_Lock(IDirect3DVertexBuffer8 *vb, UINT offset, UINT size, BYTE **data, DWORD flags);          /* index buffers too: d3d_wrap.c casts them */
HRESULT IDirect3DVertexBuffer8_Unlock(IDirect3DVertexBuffer8 *vb);
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
