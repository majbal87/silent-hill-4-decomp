/* sh4/sys/raster/sf_filter_edge.c: colored light along the edges of things. The picture minus a small, soft copy of itself leaves only the
   edges; they are added to the picture in the wanted color. XBOX: drawn in strips side by side, as on the PS2; the PC draws the whole width at once. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "sys_env.h"

/* rgbaq: the color; its alpha is the strength. 128 is full strength for one drawing, so what lies above it is drawn a second time */
// XBOX 0x001621b0 PC 0x00565f70
void sfFilterEdgeBLLow(u64 rgbaq)
{
    float w, h;
    float tex_w, tex_h;
    float x, u;
    IDirect3DTexture8 *tex;
    u32 col, col2, alpha;

    screenGetSize(0, &w, &h);
    pcPrimTexAlphaOff();
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(2);                     /* the small copy */
    pcPrimClear();
    for (u = 0.0f, x = 0.0f; u < tex_w; u += tex_w * 0.05f, x += w * 0.025f) 
        pcPrimRect(x, 0.0f, x + w * 0.025f, h * 0.5f, u, 0.0f, u + tex_w * 0.05f, tex_h, 0x80ffffff, 0x80ffffff);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    screenSetTarget(0);
    pcPrimClear();
    for (u = 0.0f, x = 0.0f; u < tex_w; u += tex_w * 0.1f, x += w * 0.1f) 
        pcPrimRect(x, 0.0f, x + w * 0.1f, h, u, 0.0f, u + tex_w * 0.1f, tex_h, 0x80ffffff, 0x80ffffff);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(2);
    pcPrimClear();
    for (u = 0.0f, x = 0.0f; u < w; u += w * 0.025f, x += w * 0.05f) 
        pcPrimRect(x, 0.0f, x + w * 0.05f, h, u, 0.0f, u + w * 0.025f, h * 0.5f, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_DIFF_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(0);
    screenSetTargetScreen();
    alpha = (u32)rgbaq >> 24;
    if (alpha > 128) {
        col = 128 << 24 | (u32)rgbaq & 0xffffff;
        col2 = (alpha - 128) << 24 | (u32)rgbaq & 0xffffff;
    } else {
        col = (u32)rgbaq;
        col2 = 0;
    }
    pcPrimClear();
    for (u = 0.0f, x = 0.0f; u < w; u += w * 0.1f, x += 64.0f) {
        int y = sfSysEnvDrawBufferHeight();
        int v = sfSysEnvDrawBufferHeight();
        pcPrimRect(x, PIC_Y(0), x + 64.0f, PIC_Y(y), u, TEX_V(0), u + w * 0.1f, TEX_V(v), col, col);
    }
    for (u = 0.0f, x = 0.0f; u < w; u += w * 0.1f, x += 64.0f) {
        int y = sfSysEnvDrawBufferHeight();
        int v = sfSysEnvDrawBufferHeight();
        pcPrimRect(x, PIC_Y(0), x + 64.0f, PIC_Y(y), u, TEX_V(0), u + w * 0.1f, TEX_V(v), col2, col2);
    }
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
