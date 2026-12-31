/* sh4/sys/raster/sf_filter_edge.c: colored light along the edges of things. The picture minus a small, soft copy of itself leaves only the
   edges; they are added to the picture in the wanted color. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "pc_d3d.h"

/* rgbaq: the color; its alpha is the strength. 128 is full strength for one drawing, so what lies above it is drawn a second time */
// PC 0x00565f70
void sfFilterEdgeBLLow(u64 rgbaq)
{
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    u32 col, col2, alpha;

    pcPrimTexAlphaOff();
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(1);                     /* the small copy */
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 320.0f, 240.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ONLY, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 1, PC_SPACE_640);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ONLY, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(1);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, tex_w * 0.5f, tex_h * 0.5f, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_DIFF, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 0, PC_SPACE_640);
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
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, col, col);
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, col2, col2);
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
