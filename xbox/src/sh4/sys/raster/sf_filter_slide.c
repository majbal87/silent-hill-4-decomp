/* sh4/sys/raster/sf_filter_slide.c: the picture slides like a film that does not run well: in every frame 0 to 3 lines are cut
   off at the top and the rest is stretched to full height again; now and then, for one to four frames, 128 lines at the top and 16 at the
   bottom. Drawn in ten strips side by side. */
#include "sf_filter.h"
#include "sf_2d.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "sys_env.h"
#include <stdlib.h>

#define SLIDE_RAND(n) (rand() % 0xffff % (n))

/* XBOX: the frame first goes into target 0, and from there onto the screen; the PC draws the copy of the screen at once. */
// XBOX 0x00163fa0 PC 0x00568080
void sfFilterSlide(void)
{
    static int hcount;                      /* frames of the big jump that are left */
    float w, h, tex_w, tex_h;
    float x, u;
    IDirect3DTexture8 *tex;
    int t;

    pcPrimTexAlphaOff();
    t = SLIDE_RAND(4);
    if (hcount == 0) {
        if (SLIDE_RAND(128) == 0) hcount = SLIDE_RAND(4) + 1;
    }
    screenGetSize(0, &w, &h);
    tex = pcScreenCapture(&tex_w, &tex_h);
    screenSetTarget(0);
    pcPrimClear();
    for (u = 0.0f, x = 0.0f; u < tex_w; u += tex_w * 0.1f, x += w * 0.1f) 
        pcPrimRect(x, 0.0f, x + w * 0.1f, h, u, 0.0f, u + tex_w * 0.1f, tex_h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    screenSetTargetScreen();
    tex = screenGetTargetTexture(0);
    pcPrimClear();
    if (hcount == 0) {
        for (u = 0.0f, x = 0.0f; u < w; u += w * 0.1f, x += 64.0f) {
            int y = sfSysEnvDrawBufferHeight();
            int v = sfSysEnvDrawBufferHeight();
            pcPrimRect(x, PIC_Y(0), x + 64.0f, PIC_Y(y), u, TEX_V(t), u + w * 0.1f, TEX_V(v), 0x80808080, 0x80808080);
        }
    } else {
        for (u = 0.0f, x = 0.0f; u < w; u += w * 0.1f, x += 64.0f) {
            int y = sfSysEnvDrawBufferHeight();
            int v = sfSysEnvDrawBufferHeight() - 16;
            pcPrimRect(x, PIC_Y(0), x + 64.0f, PIC_Y(y), u, TEX_V(128), u + w * 0.1f, TEX_V(v), 0x80808080, 0x80808080);
        }
        hcount--;
    }
    pcPrimDraw(ALPHA_COPY_FIX | ALPHA_FIX(0x80), PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, tex, 1.0f, 1.0f, NULL, 0.0f, 0, PC_SPACE_640);
    pcPrimTexAlphaOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
