/* sh4/sys/geometry/sf_camera.c: the camera that all three renderers use (see sf_geometry.h).
   sfCameraInit was changed by hand in the finished program: at 0x55bdb1 a jump to 0x5a9360 stands in place of,
   probably, `push 1.0f`, the zoom ratio; the code there pushes 0.75 for a wide display. See docs/hand-edits.md. */
#include <string.h>
#include "sf_geometry.h"
#include "sg_terender.h"
#include "sys_env.h"
#ifdef GOG_EDITS
#include "game_misc.h"                  /* miscOptionGetPtr */
#endif

static struct {                                              /* unnamed in the prototype */
    sgCamera camera;                                         /* 000 */
    sgScreen scr;                                            /* 290 */
    sgCamera *current;                                       /* 330 */
    int flag;                                                /* 334 CAMERA_CHANGED. Nobody asks for it */
} camera_work;
#define CAMERA_CHANGED 1                                     /* something was set since the last update */

// PC-EDITED 0x0055bd10
void sfCameraInit(void)
{
    memset(&camera_work, 0, sizeof(camera_work));
    sgScreenConstruct(&camera_work.scr);
    sgScreenSetSize(&camera_work.scr, sfSysEnvDrawBufferWidth(), sfSysEnvDrawBufferHeight());
    sgScreenSetCenter(&camera_work.scr, 2048, 2048);
    sgScreenSetZRange(&camera_work.scr, 64, 0xffffff);
    sgScreenSetPixelAspect(&camera_work.scr, sfSysEnvPixelAspect());
    sgCameraConstruct(&camera_work.camera);
    sgCameraSetViewAngle(&camera_work.camera, 0.61086524f);   /* 35 degrees */
    sgCameraSetAspect(&camera_work.camera, sgScreenWindowAspect(&camera_work.scr));
#ifdef GOG_EDITS                        /* together with the aspect: a wide picture shows as much from top to bottom as the others, and a third more from side to side */
    sgCameraSetZoomRatio(&camera_work.camera, miscOptionGetPtr()->resolution >= 2 ? 0.75f : 1.0f);
#else
    sgCameraSetZoomRatio(&camera_work.camera, 1.0f);
#endif
    sgCameraSetNearZ(&camera_work.camera, 50.0f);
    sgCameraSetFarZ(&camera_work.camera, 40000.0f);
    camera_work.current = &camera_work.camera;
}

// PC 0x0055bdf0
void sfCameraUpdate(void)
{
    sgTERenderStateSetScreen(&camera_work.scr);
    sgTERenderStateSetCamera(camera_work.current);
    sgEMRenderStateSetScreen(&camera_work.scr);
    sgEMRenderStateSetCamera(camera_work.current);
    sgSVRenderStateSetScreen(&camera_work.scr);
    sgSVRenderStateSetCamera(camera_work.current);
    camera_work.flag &= ~CAMERA_CHANGED;
}

// PC 0x0055be50
void sfCameraSetViewAngle(float view_angle)
{
    sgCameraSetViewAngle(camera_work.current, view_angle);
    camera_work.flag |= CAMERA_CHANGED;
}

// PC 0x0055be80
float sfCameraViewAngle(void) { return sgCameraViewAngle(camera_work.current); }

// PC 0x0055be90
void sfCameraSetViewWorldMatrix(float view_world[4][4])
{
    sgCameraSetViewWorldMatrix(camera_work.current, view_world);
    camera_work.flag |= CAMERA_CHANGED;
}

// PC 0x0055bec0
void sfCameraGetViewWorldMatrix(float view_world[4][4]) { sgCameraGetViewWorldMatrix(camera_work.current, view_world); }
// PC 0x0055bee0
void sfCameraGetWorldViewMatrix(float world_view[4][4]) { sgCameraGetWorldViewMatrix(camera_work.current, world_view); }
// PC 0x0055bf00
sgMatrixPtr sfCameraWorldViewMatrix(void) { return sgCameraWorldViewMatrix(camera_work.current); }

// PC 0x0055bf10
void sfCameraGetViewScreenMatrix(float view_screen[4][4])
{
    sgMat4 vpm;
    sgCameraGetViewProjectionMatrix(camera_work.current, vpm);
    sgMatrixMul(view_screen, sgScreenProjectionScreenMatrix(&camera_work.scr), vpm);
}

// PC 0x0055bf50
void sfCameraGetWorldScreenMatrix(float world_screen[4][4])
{
    sgMat4 wpm;
    sgCameraGetWorldProjectionMatrix(camera_work.current, wpm);
    sgMatrixMul(world_screen, sgScreenProjectionScreenMatrix(&camera_work.scr), wpm);
}

// PC 0x0055bf90
void sfCameraGetPos(float *pos) { sgCameraGetPos(camera_work.current, pos); }
// PC 0x0055bfb0
float *sfCameraPos(void) { return sgCameraPos(camera_work.current); }
// PC 0x0055bfc0
void sfCameraGetDirZ(float *v) { sgCameraGetDirZ(camera_work.current, v); }
// PC 0x0055bfe0
float *sfCameraDirZ(void) { return sgCameraDirZ(camera_work.current); }
// PC 0x0055bff0
void sfCameraGetDirY(float *v) { sgCameraGetDirY(camera_work.current, v); }
// PC 0x0055c010
void sfCameraSetNearZ(float z) { sgCameraSetNearZ(camera_work.current, z); }
// PC 0x0055c030
void sfCameraSetFarZ(float z) { sgCameraSetFarZ(camera_work.current, z); }
// PC 0x0055c050
float sfCameraNearZ(void) { return sgCameraNearZ(camera_work.current); }
// PC 0x0055c060
float sfCameraFarZ(void) { return sgCameraFarZ(camera_work.current); }
// PC 0x0055c070
int sfCameraScreenZMin(void) { return sgScreenZMin(&camera_work.scr); }
// PC 0x0055c080
int sfCameraScreenZMax(void) { return sgScreenZMax(&camera_work.scr); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
