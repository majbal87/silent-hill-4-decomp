/* sh4/sys/raster/sf_filter_blur.c: the whole picture blurred: it is drawn over itself, moved by 2 pixels of a 640 x 480 screen to the
   left, right, up and down, and the result is mixed into the picture. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "pc_d3d.h"

static float blur_offsets[4][2] = { { 2.0f, 0.0f }, { -2.0f, 0.0f }, { 0.0f, 2.0f }, { 0.0f, -2.0f } };       /* not used: they are written out below. */

/* rgbaq: the color the blurred picture is multiplied with (128: unchanged); its alpha says how much of it is seen, 0..128 */
// PC 0x00565d70
void sfFilterBlurPlus(u64 rgbaq)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;

    screenGetSize(0, &w, &h);
    pcPrimTexAlphaOff();
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, 0x40808080, 0x40808080);
    pcPrimDraw(ALPHA_ONLY, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(2.0f, 0.0f, 642.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, 0x10606060, 0x10606060);
    pcPrimRect(-2.0f, 0.0f, 638.0f, 480.0f, 0.0f, 0.0f, tex_w, tex_h, 0x10606060, 0x10606060);
    pcPrimRect(0.0f, 2.0f, 640.0f, 482.0f, 0.0f, 0.0f, tex_w, tex_h, 0x10606060, 0x10606060);
    pcPrimRect(0.0f, -2.0f, 640.0f, 478.0f, 0.0f, 0.0f, tex_w, tex_h, 0x10606060, 0x10606060);
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, tex_w, tex_h, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(0);
    screenSetTargetScreen();
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, w, h, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
