/* sh4/sys/raster/sf_filter_contrast.c: draws the contrast filter (sfFilterContrast in sf_filter.c). XBOX: on the PC the function is empty. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"

/* Four times, once for each side: the picture moved by one pixel is taken away from the copy, and the picture itself is added again. So what is
   brighter than its neighbors gets brighter still, and what is darker gets darker.
   rgbaq: the color the result is multiplied with (128: unchanged); its alpha says how much of it is seen, 0..128 */
// XBOX 0x00161d40
void sfFilterContrastUp(u64 rgbaq)
{
    float w, h;
    float tex_w, tex_h;
    IDirect3DTexture8 *tex;

    screenGetSize(0, &w, &h);
    pcPrimTexAlphaOff();
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(1.0f, 0.0f, w + 1.0f, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(-1.0f, 0.0f, w - 1.0f, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 1.0f, w, h + 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, -1.0f, w, h - 1.0f, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_SUB_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, tex_w, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_ADD_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    screenSetTargetScreen();
    tex = screenGetTargetTexture(0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, w, h, (u32)rgbaq, (u32)rgbaq);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
