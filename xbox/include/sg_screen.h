/* sglib/camera/sg_screen.c: where on the display a picture appears: the last step from the camera's projection (sg_camera.h, -1 to 1) to pixels.
   The fields' names are the developers' (prototype); the structure's name is ours.
   Different from the PC: the Xbox screen has one matrix, psm. The PC's second one for Direct3D (psm_d3d) is not in the Xbox program: its functions
   read screen_zmax at 0x40 and dirty at 0x5c (sgScreenSetZRange, 0x23e40), and where the PC source asks for psm_d3d the Xbox calls the function
   that gives psm (0x23e60). */
#ifndef SG_SCREEN_H
#define SG_SCREEN_H
#include "sg_math.h"
#include "sg_camera.h"

typedef struct sgScreen {
    sgMat4 psm;                  /* 00  projection to screen, as on the PS2: pixels and the PS2's depth numbers */
    int screen_zmax;             /* 40 */
    int screen_zmin;             /* 44 */
    float screen_cx;             /* 48 */
    float screen_cy;             /* 4c */
    int screen_width;            /* 50 */
    int screen_height;           /* 54 */
    float pixel_aspect;          /* 58  height / width of a pixel, for sgScreenWindowAspect */
    u32 dirty;                   /* 5c  2: something was set, the matrix must be calculated again */
} sgScreen;                      /* 0x60 bytes */

void sgScreenConstruct(sgScreen *scr);
void sgScreenSetSize(sgScreen *scr, int w, int h);
void sgScreenSetCenter(sgScreen *scr, int cx, int cy);
void sgScreenSetZRange(sgScreen *scr, int zmin, int zmax);
sgMatrixPtr sgScreenProjectionScreenMatrix(sgScreen *scr);                                  /* psm */
void sgScreenGetProjectionScreenMatrixZoom(sgScreen *scr, float psm[4][4], float zoom);     /* like psm, zoom times as large; calculated at once */
int sgScreenWidth(sgScreen *scr);
int sgScreenHeight(sgScreen *scr);
int sgScreenZMin(sgScreen *scr);
int sgScreenZMax(sgScreen *scr);
void sgScreenSetPixelAspect(sgScreen *scr, float aspect);
float sgScreenWindowAspect(sgScreen *scr);                                                  /* height / width as seen */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
