/* sh4/sys/raster/sf_filter_illustrate.c: the picture as if drawn (sfFilterIllustrate in sf_filter.c). XBOX: on the PC the function is empty. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* The picture minus its four neighbors, plus itself, minus the four at the corners: only the edges are left. They are taken away twice (FIX 0xff)
   from one color, which gives dark lines on it.
   rgbaq: that color; depth: how much of the result is seen, 0..128 */
// XBOX 0x00162fe0
void sfFilterIllustrateColor(u64 rgbaq, int depth)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    u32 col;

    pcPrimTexAlphaOff();
    screenGetSize(0, &w, &h);
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(1.0f, 0.0f, w + 1.0f, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(-1.0f, 0.0f, w - 1.0f, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(0.0f, 1.0f, w, h + 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(0.0f, -1.0f, w, h - 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x20), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(1.0f, 1.0f, w + 1.0f, h + 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(1.0f, -1.0f, w + 1.0f, h - 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(-1.0f, 1.0f, w - 1.0f, h + 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimRect(-1.0f, -1.0f, w - 1.0f, h - 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x20), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, 1.0f, 1.0f, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(ALPHA_INVERT_FIX | ALPHA_FIX(0xff), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(0);
    screenSetTargetScreen();
    col = depth << 24 | 0xffffff;
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, col, col);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
