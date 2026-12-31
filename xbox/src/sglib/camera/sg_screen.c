/* sglib/camera/sg_screen.c: where on the display a picture appears (see sg_screen.h): its size, its center and the range of its depth numbers.

   psm is the matrix for points that the camera's projection has brought to the range -1 to 1: it gives pixels and depth as on the PS2. It is
   calculated when somebody asks for it after a change. sgScreenGetProjectionScreenMatrixZoom gives the same matrix enlarged, calculated at once.
   Not in the Xbox program: the PC's matrix for Direct3D with its two functions (sgScreenMakeZoomProjectionScreenD3D, inline on the PC, and
   sgScreenProjectionScreenMatrixD3D, PC 0x0041d510; what calls the second on the PC calls sgScreenProjectionScreenMatrix here), and a copy of
   sgScreenMakeZoomProjectionScreen as a function of its own (PC 0x0041d3a0): its two users here hold it inline. */
#include "sg_screen.h"

#define SCREEN_DIRTY_MATRICES 2                 /* the only bit of sgScreen.dirty that is used */

static void sgScreenMakeZoomProjectionScreen(sgScreen *scr, float psm[4][4], float zoom)
{
    sgMatrixCopy(psm, sg_matrix_unit);
    psm[0][0] = scr->screen_width / 2 * zoom;
    psm[3][0] = scr->screen_cx;
    psm[1][1] = scr->screen_height / 2 * zoom;
    psm[3][1] = scr->screen_cy;
    psm[2][2] = -(float)(scr->screen_zmax - scr->screen_zmin) / 2.0f;
    psm[3][2] = (scr->screen_zmax + scr->screen_zmin) / 2.0f;
}

static void sgScreenUpdateProjectionScreen(sgScreen *scr) { sgScreenMakeZoomProjectionScreen(scr, scr->psm, 1.0f); }

// XBOX 0x00023d70
static void UpdateScreenForce(sgScreen *scr)
{
    sgScreenUpdateProjectionScreen(scr);
    scr->dirty &= ~SCREEN_DIRTY_MATRICES;
}

static void UpdateScreen(sgScreen *scr) { if (scr->dirty & SCREEN_DIRTY_MATRICES) UpdateScreenForce(scr); }

// XBOX 0x00023f80 PC 0x0041d620
void sgScreenConstruct(sgScreen *scr)
{
    sgScreenSetSize(scr, 512, 448);
    sgScreenSetCenter(scr, 2048, 2048);
    sgScreenSetZRange(scr, 64, 0xffffff);
}

// XBOX 0x00023df0 PC 0x0041d430
void sgScreenSetSize(sgScreen *scr, int w, int h) { scr->screen_width = w; scr->screen_height = h; scr->dirty |= SCREEN_DIRTY_MATRICES; }
// XBOX 0x00023e10 PC 0x0041d460
void sgScreenSetCenter(sgScreen *scr, int cx, int cy) { scr->screen_cx = cx; scr->screen_cy = cy; scr->dirty |= SCREEN_DIRTY_MATRICES; }
// XBOX 0x00023e40 PC 0x0041d490
void sgScreenSetZRange(sgScreen *scr, int zmin, int zmax)
{
    scr->screen_zmin = zmin;
    scr->screen_zmax = zmax;
    scr->dirty |= SCREEN_DIRTY_MATRICES;
}

// XBOX 0x00023e60 PC 0x0041d4c0
sgMatrixPtr sgScreenProjectionScreenMatrix(sgScreen *scr) { UpdateScreen(scr); return scr->psm; }

/* psm, but zoom times as large */
// XBOX 0x00023e80 PC 0x0041d570
void sgScreenGetProjectionScreenMatrixZoom(sgScreen *scr, float psm[4][4], float zoom) { sgScreenMakeZoomProjectionScreen(scr, psm, zoom); }
// XBOX 0x00023f10 PC 0x0041d5a0
int sgScreenWidth(sgScreen *scr) { return scr->screen_width; }
// XBOX 0x00023f20 PC 0x0041d5b0
int sgScreenHeight(sgScreen *scr) { return scr->screen_height; }
// XBOX 0x00023f30 PC 0x0041d5c0
int sgScreenZMin(sgScreen *scr) { return scr->screen_zmin; }
// XBOX 0x00023f40 PC 0x0041d5d0
int sgScreenZMax(sgScreen *scr) { return scr->screen_zmax; }
// XBOX 0x00023f50 PC 0x0041d5e0
void sgScreenSetPixelAspect(sgScreen *scr, float aspect) { scr->dirty |= SCREEN_DIRTY_MATRICES; scr->pixel_aspect = aspect; }

/* Height divided by width of the picture as one sees it. */
// XBOX 0x00023f70 PC 0x0041d600
float sgScreenWindowAspect(sgScreen *scr)
{
    float window_aspect = (float)sgScreenHeight(scr) / sgScreenWidth(scr);
    return window_aspect * scr->pixel_aspect;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
