/* sh4/sys/raster/sf_filter_fade.c: one color over the whole picture. */
#include "sf_filter.h"
#include "sys_apps.h"
#include "pc_d3d.h"
#include "sys_env.h"            /* sfSysEnvDrawBufferWidth and Height */

typedef struct { float x, y, z, rhw; D3DCOLOR col; } FadeVertex;
#define FVF_FADE (D3DFVF_XYZRHW | D3DFVF_DIFFUSE)
#define SET_POINT(p, px, py, c) ((p).x = (px), (p).y = (py), (p).z = 0.0f, (p).rhw = 1.0f, (p).col = (c))

/* alpha: how it is mixed with the picture (ALPHA_ADD and so on) */
// PC 0x005661b0
void sfFilterFadeColor(u64 alpha, u64 rgbaq)
{
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight(), 1.0f, 1.0f, 1.0f, 1.0f, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(alpha, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_PS2);
}

/* The same straight through Direct3D: blend holds its states, color is a color of its kind (255: full). "Belt": on the PS2 the picture was
   covered in strips. */
// PC 0x00566240
void sfFilterFadeColorWithBelt(pcBlend *blend, u32 color)
{
    static FadeVertex v[4];                 /* 137f998 */

    IDirect3DDevice8_SetVertexShader(d3d_device, FVF_FADE);
    SET_RS(D3DRS_ALPHABLENDENABLE, blend->enable);
    SET_RS(D3DRS_BLENDOP, blend->op);
    SET_RS(D3DRS_SRCBLEND, blend->src);
    SET_RS(D3DRS_DESTBLEND, blend->dst);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, FALSE);
    SET_RS(D3DRS_CULLMODE, D3DCULL_NONE);
    SET_RS(D3DRS_COLORWRITEENABLE, 0xf);
    SET_TSS(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
    SET_TSS(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    SET_TSS(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    SET_TSS(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    SET_TSS(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    SET_TSS(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_POINT(v[0], 0.0f, 0.0f, color);
    SET_POINT(v[1], (float)d3d_width, 0.0f, color);
    SET_POINT(v[2], 0.0f, (float)d3d_height, color);
    SET_POINT(v[3], (float)d3d_width, (float)d3d_height, color);
    IDirect3DDevice8_DrawPrimitiveUP(d3d_device, D3DPT_TRIANGLESTRIP, 2, v, sizeof(FadeVertex));
    shaderSetVertex(-1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
