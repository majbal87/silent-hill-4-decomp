/* sh4/sys/raster/sf_filter_sharp.c: a sharper picture: twice the picture minus a small, soft copy of itself (PIXEL_SHADER_SHARP)
   gives bigger differences at the edges. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "pc_d3d.h"
#include "gamemain.h"
#include "ps2_sys.h"

typedef struct { float x, y, z, rhw; D3DCOLOR col; float u, v; } SmallVertex;
typedef struct { float x, y, z, rhw; D3DCOLOR col; float u0, v0, u1, v1; } SharpVertex; /* the same place in two textures */
#define FVF_SMALL (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)
#define FVF_SHARP (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2)
#define SET_SMALL(p, px, py, pu, pv) \
    ((p).x = (px), (p).y = (py), (p).z = 0.0f, (p).rhw = 1.0f, (p).col = 0xffffffff, (p).u = (pu), (p).v = (pv))
#define SET_SHARP(p, px, py, pu, pv) \
    ((p).x = (px), (p).y = (py), (p).z = 0.0f, (p).rhw = 1.0f, (p).col = col, (p).u0 = (pu), (p).v0 = (pv), (p).u1 = (pu), (p).v1 = (pv))

static SmallVertex small_v[4];              /* 13c5bb8 */
static SharpVertex sharp_v[4];              /* 13c5c28 */

/* rgbaq: the color (128: unchanged); its alpha says how much of the sharper picture is seen, 0..128 */
// PC 0x00567a30
void sfFilterSharpLow(u64 rgbaq)
{
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    u32 col;

    if (DemoPlayFlag() && GetDemoID() == DEMO_PROLOGUE_GHOST) return;        /* this one is shown without it */
    tex = pcScreenCapture(&tex_w, &tex_h);
    /* the picture made small */
    screenSetTargetWork256();
    pcEmpty();
    SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_ONE);
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_ZERO);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_SPECULARENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_RS(D3DRS_COLORWRITEENABLE, 0xf);
    d3dSetTexture(d3d_device, 0, tex);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_MIPFILTER, D3DTEXF_NONE);
    SET_SMALL(small_v[0], 0.0f, 0.0f, 0.0f, 0.0f);
    SET_SMALL(small_v[1], 255.5f, 0.0f, 1.0f, 0.0f);
    SET_SMALL(small_v[2], 0.0f, 255.5f, 0.0f, 1.0f);
    SET_SMALL(small_v[3], 255.5f, 255.5f, 1.0f, 1.0f);
    shaderSetPixel(PIXEL_SHADER_NONE);
    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_SMALL);
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, small_v, sizeof(SmallVertex));
    shaderSetVertex(-1);
    /* both together, through PIXEL_SHADER_SHARP */
    screenSetTargetScreen();
    pcEmpty();
    SET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
    SET_RS(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    SET_RS(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    SET_RS(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_COLORWRITEENABLE, 0xf);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    SET_TSS(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    SET_TSS(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    SET_TSS(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    SET_TSS(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    SET_TSS(1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    SET_TSS(1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    d3dSetTexture(d3d_device, 0, tex);
    d3dSetTexture(d3d_device, 1, work_tex_256);
    col = pcGsColor((u32)rgbaq);
    SET_SHARP(sharp_v[0], 0.0f, 0.0f, 0.0f, 0.0f);
    SET_SHARP(sharp_v[1], (float)d3d_width, 0.0f, 1.0f, 0.0f);
    SET_SHARP(sharp_v[2], 0.0f, (float)d3d_height, 0.0f, 1.0f);
    SET_SHARP(sharp_v[3], (float)d3d_width, (float)d3d_height, 1.0f, 1.0f);
    shaderSetPixel(PIXEL_SHADER_SHARP);
    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_SHARP);
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, sharp_v, sizeof(SharpVertex));
    shaderSetPixel(PIXEL_SHADER_NONE);
    shaderSetVertex(-1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
