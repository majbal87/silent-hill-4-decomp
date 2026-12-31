/* sh4/sys/raster/sf_filter_sharp.c: a sharper picture: twice the picture minus a small, soft copy of itself gives bigger differences at the edges.
   XBOX: drawn in steps with sf_2d.c, as on the PS2; the PC has a pixel shader for it. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "gamemain.h"

/* Works in target 0: the picture, plus a gray of 32 (128 is white), minus the small copy, plus the picture, minus the gray. The gray keeps what is
   darker than the copy from being cut off at 0 in between.
   rgbaq: the color (128: unchanged); its alpha says how much of the sharper picture is seen, 0..128 */
// XBOX 0x00163c30 PC 0x00567a30
void sfFilterSharpLow(u64 rgbaq)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex, *small_tex;

    if (DemoPlayFlag() && GetDemoID() == DEMO_PROLOGUE_GHOST) return;        /* this one is shown without it */
    screenGetSize(0, &w, &h);
    pcPrimTexAlphaOff();
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(2);                     /* the small copy */
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w * 0.25f, h * 0.25f, 0.0f, 0.0f, tex_w, tex_h, 0x80ffffff, 0x80ffffff);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80ffffff, 0x80ffffff);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0x80202020, 0x80202020);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    small_tex = screenGetTargetTexture(2);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, w * 0.25f, h * 0.25f, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_DIFF_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, small_tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0x80202020, 0x80202020);
    pcPrimDraw(ALPHA_DIFF_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    tex = screenGetTargetTexture(0);
    screenSetTargetScreen();
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
