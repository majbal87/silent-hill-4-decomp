/* sglib/camera/sg_screen.c: where on the display a picture appears: the last step from the camera's projection (sg_camera.h, -1 to 1) to pixels. On the
   PC psm only tells the game where a thing is on the screen; Direct3D draws with psm_d3d.
   The fields' names are the developers' (prototype), except those marked "PC only"; the structure's name is ours. */
#ifndef SG_SCREEN_H
#define SG_SCREEN_H
#include "sg_math.h"
#include "sg_camera.h"

typedef struct sgScreen {
    sgMat4 psm;                  /* 00  projection to screen, as on the PS2: pixels and the PS2's depth numbers */
    sgMat4 psm_d3d;              /* 40  PC only: only turns y round, as Direct3D does the rest */
    int screen_zmax;             /* 80 */
    int screen_zmin;             /* 84 */
    float screen_cx;             /* 88 */
    float screen_cy;             /* 8c */
    int screen_width;            /* 90 */
    int screen_height;           /* 94 */
    float pixel_aspect;          /* 98  height / width of a pixel, for sgScreenWindowAspect */
    u32 dirty;                   /* 9c  2: something was set, the matrices must be calculated again */
} sgScreen;                      /* 0xa0 bytes */
typedef char sgScreen_size_check[sizeof(sgScreen) == 0xa0 ? 1 : -1];

void sgScreenConstruct(sgScreen *scr);
void sgScreenSetSize(sgScreen *scr, int w, int h);
void sgScreenSetCenter(sgScreen *scr, int cx, int cy);
void sgScreenSetZRange(sgScreen *scr, int zmin, int zmax);
sgMatrixPtr sgScreenProjectionScreenMatrix(sgScreen *scr);                                  /* psm */
sgMatrixPtr sgScreenProjectionScreenMatrixD3D(sgScreen *scr);                               /* psm_d3d */
void sgScreenGetProjectionScreenMatrixZoom(sgScreen *scr, float psm[4][4], float zoom);     /* like psm_d3d, larger */
int sgScreenWidth(sgScreen *scr);
int sgScreenHeight(sgScreen *scr);
int sgScreenZMin(sgScreen *scr);
int sgScreenZMax(sgScreen *scr);
void sgScreenSetPixelAspect(sgScreen *scr, float aspect);
float sgScreenWindowAspect(sgScreen *scr);                                                  /* height / width as seen */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
