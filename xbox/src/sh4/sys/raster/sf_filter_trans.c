/* sh4/sys/raster/sf_filter_trans.c: what sfFilterGrayscaleLow8 does before and after it changes the pixels. The names are the prototype's: this file
   has them in this order there, and the two functions stand in its place in the Xbox program, between sf_filter_slide.c and sf_frame.c. The third
   of the prototype's file, sfFilterLoadClut, is not there. The PC has none of the three. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* The picture into target 0, each color multiplied so that the sum of the three is the pixel's brightness, 0 to 255.
   BUG (original): the usual shares are 38 of 128 for red, 75 for green and 15 for blue. Here red has 15 and blue 38. */
// XBOX 0x00164410
void sfFilterNormalize(void)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;

    screenGetSize(0, &w, &h);
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80264b0f, 0x80264b0f);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
}

/* Target 0 over the screen. depth: how much of it is seen, 0..128 */
// XBOX 0x001644b0
void sfFilterTexTrans8(int depth)
{
    float w, h;
    IDirect3DTexture8 *tex;
    u32 col;

    screenGetSize(0, &w, &h);
    screenSetTargetScreen();
    tex = screenGetTargetTexture(0);
    col = depth << 24 | 0x808080;
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, col, col);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
