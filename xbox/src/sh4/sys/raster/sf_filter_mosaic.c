/* sh4/sys/raster/sf_filter_mosaic.c: the picture made small and big again: big squares, or with mode 1 a soft blur. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* size: 1..16, how many times smaller; 4 counts as 2. rgbaq: color (128: unchanged) and, in alpha, how much of the result is seen (0..128).
   mode 1: smoothed, 0: squares */
// XBOX 0x00163470 PC 0x00566b10
void sfFilterMosaicPlus(int size, u64 rgbaq, int mode)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;
    u8 filter;

    pcPrimTexAlphaOff();
    if (size < 1) size = 1;
    else if (size > 16) size = 16;
    else if (size == 4) size = 2;
    filter = mode != 0;
    screenGetSize(0, &w, &h);
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w * (1.0f / size), h * (1.0f / size), 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, filter, PC_SPACE_640);
    tex = screenGetTargetTexture(0);
    screenSetTargetScreen();
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w * (1.0f / size) - 1.0f, h * (1.0f / size) - 1.0f, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, filter, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
