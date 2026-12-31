/* sglib/camera/sg_screen.c: where on the display a picture appears (see sg_screen.h): its size, its center and the range of its depth numbers.

   There are two matrices for points that the camera's projection has brought to the range -1 to 1. psm is made from these numbers and gives pixels
   and depth as on the PS2; the game uses it to find the place of a thing on the screen (sf_camera.c). psm_d3d does not depend on them: it only turns
   y round, because Direct3D does the rest. The model renderer draws with it, the room renderer with the same matrix enlarged
   (sgScreenGetProjectionScreenMatrixZoom). psm and psm_d3d are calculated when somebody asks for one of them after a change. */
#include "sg_screen.h"
#ifdef GOG_EDITS
#include "game_misc.h"                  /* miscOptionGetPtr */
#endif

#define SCREEN_DIRTY_MATRICES 2                 /* the only bit of sgScreen.dirty that is used */

// PC 0x0041d3a0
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

/* PC only: the matrix for Direct3D. Size, center and depth do not count here. */
static __inline void sgScreenMakeZoomProjectionScreenD3D(float psm[4][4], float zoom)
{
    sgMatrixCopy(psm, sg_matrix_unit);
    psm[0][0] = zoom;
    psm[1][1] = -zoom;
}

static void sgScreenUpdateProjectionScreen(sgScreen *scr)
{
    sgScreenMakeZoomProjectionScreen(scr, scr->psm, 1.0f);
    sgScreenMakeZoomProjectionScreenD3D(scr->psm_d3d, 1.0f);
}

static void UpdateScreenForce(sgScreen *scr)
{
    sgScreenUpdateProjectionScreen(scr);
    scr->dirty &= ~SCREEN_DIRTY_MATRICES;
}

static void UpdateScreen(sgScreen *scr) { if (scr->dirty & SCREEN_DIRTY_MATRICES) UpdateScreenForce(scr); }

// PC 0x0041d620
void sgScreenConstruct(sgScreen *scr)
{
    sgScreenSetSize(scr, 512, 448);
    sgScreenSetCenter(scr, 2048, 2048);
    sgScreenSetZRange(scr, 64, 0xffffff);
}

// PC 0x0041d430
void sgScreenSetSize(sgScreen *scr, int w, int h) { scr->screen_width = w; scr->screen_height = h; scr->dirty |= SCREEN_DIRTY_MATRICES; }
// PC 0x0041d460
void sgScreenSetCenter(sgScreen *scr, int cx, int cy) { scr->screen_cx = cx; scr->screen_cy = cy; scr->dirty |= SCREEN_DIRTY_MATRICES; }
// PC 0x0041d490
void sgScreenSetZRange(sgScreen *scr, int zmin, int zmax)
{
    scr->screen_zmin = zmin;
    scr->screen_zmax = zmax;
    scr->dirty |= SCREEN_DIRTY_MATRICES;
}

// PC 0x0041d4c0
sgMatrixPtr sgScreenProjectionScreenMatrix(sgScreen *scr) { UpdateScreen(scr); return scr->psm; }
// PC 0x0041d510
sgMatrixPtr sgScreenProjectionScreenMatrixD3D(sgScreen *scr) { UpdateScreen(scr); return scr->psm_d3d; }

/* psm_d3d, but zoom times as large. The screen itself is not looked at. */
// PC 0x0041d570
void sgScreenGetProjectionScreenMatrixZoom(sgScreen *scr, float psm[4][4], float zoom) { sgScreenMakeZoomProjectionScreenD3D(psm, zoom); }
// PC 0x0041d5a0
int sgScreenWidth(sgScreen *scr) { return scr->screen_width; }
// PC 0x0041d5b0
int sgScreenHeight(sgScreen *scr) { return scr->screen_height; }
// PC 0x0041d5c0
int sgScreenZMin(sgScreen *scr) { return scr->screen_zmin; }
// PC 0x0041d5d0
int sgScreenZMax(sgScreen *scr) { return scr->screen_zmax; }
// PC 0x0041d5e0
void sgScreenSetPixelAspect(sgScreen *scr, float aspect) { scr->dirty |= SCREEN_DIRTY_MATRICES; scr->pixel_aspect = aspect; }

/* Height divided by width of the picture as one sees it. The GOG build does not do this: somebody changed the function there by hand, so that it
   returns 0.78125, or 0.5825 for a wide display (docs/hand-edits.md). */
// PC-EDITED 0x0041d600
float sgScreenWindowAspect(sgScreen *scr)
{
#ifdef GOG_EDITS                        /* two fixed numbers, for the wide sizes of the picture (2 to 5: screenSizeApply) and for the others */
    return miscOptionGetPtr()->resolution >= 2 ? 0.5825f : 0.78125f;
#else
    float window_aspect = (float)sgScreenHeight(scr) / sgScreenWidth(scr);
    return window_aspect * scr->pixel_aspect;
#endif
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
