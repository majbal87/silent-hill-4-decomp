/* sh4/sys/raster/sf_filter_fade.c: one color over the whole picture. */
#include "sf_filter.h"
#include "sys_apps.h"
#include "pc_d3d.h"
#include "sys_env.h"            /* sfSysEnvDrawBufferWidth and Height */

/* alpha: how it is mixed with the picture (ALPHA_ADD and so on). The picture is covered in strips 64 pixels wide, as on the PS2.
   The PC's sfFilterFadeColorWithBelt (PC 0x566240), which draws the same straight through Direct3D for sfFilterFlash, is not in the Xbox
   program: this function fills the place up to FocusZBufFromView (0x1628b0), and the Xbox's sfFilterFlash (0x1617b0) calls this one. */
// XBOX 0x001627f0 PC 0x005661b0
void sfFilterFadeColor(u64 alpha, u64 rgbaq)
{
    int i;

    pcPrimClear();
    for (i = 0; i < sfSysEnvDrawBufferWidth() / 64; i++) {
        pcPrimRect((float)(i * 64), 0.0f, (float)(i * 64 + 64), (float)sfSysEnvDrawBufferHeight(), 1.0f, 1.0f, 1.0f, 1.0f, (u32)rgbaq, (u32)rgbaq);
    }
    pcPrimDraw(alpha, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_PS2);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
