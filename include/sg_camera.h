/* sglib/camera/sg_camera.c: a camera: where it stands, how wide it sees, and the matrices made from that. The game has one, in sf_camera.c, and sets it
   through sf_geometry.h (sfCamera...). sg_screen.h does the last step, to pixels.
   The fields' names are the developers' (prototype), those marked "PC only" are ours. */
#ifndef SG_CAMERA_H
#define SG_CAMERA_H
#include "sg_math.h"

typedef enum sgFrustumPlaneNo {
    SG_VIEW_PLANE_NEAR_NO, SG_VIEW_PLANE_FAR_NO, SG_VIEW_PLANE_LEFT_NO, SG_VIEW_PLANE_RIGHT_NO, SG_VIEW_PLANE_UP_NO, SG_VIEW_PLANE_DOWN_NO
} sgFrustumPlaneNo;
/* the space the camera sees, in the world. Calculated, but nobody reads it; zoom_factor is left out. The structure's name is ours */
typedef struct sgViewFrustum {
    sgVec4 v[8];                 /* 00  the corners: 0 to 3 near, 4 to 7 far; each four go round the picture */
    sgVec4 plane[6];             /* 80  by sgFrustumPlaneNo; x, y, z: direction, w: minus its distance from 0 */
} sgViewFrustum;

typedef struct sgCamera {
    sgMat4 view_world;           /* 00  the camera's place: z is where it looks */
    float view_angle;            /* 40  from the left edge to the right, in radians */
    float zoom_factor;           /* 44  1: none; larger: things look larger */
    float aspect;                /* 48  height / width of what is seen */
    float near_z;                /* 4c */
    float far_z;                 /* 50 */
    sgMat4 vpm;                  /* 60  view to projection, depth -1 (near) to 1 (far) as on the PS2 */
    sgMat4 vpm_d3d;              /* a0  PC only: depth 1 (near) to 0 (far) */
    sgMat4 wvm;                  /* e0  world to view */
    sgViewFrustum view_frustum;  /* 120 */
    sgMat4 wpm;                  /* 200  world to projection */
    sgMat4 wpm_d3d;              /* 240  PC only: the same with vpm_d3d */
    u32 dirty;                   /* 280  1: something was set, the matrices must be calculated again (done when one is asked for) */
} sgCamera;                      /* 0x290 bytes */
typedef char sgCamera_size_check[sizeof(sgCamera) == 0x290 ? 1 : -1];

typedef float (*sgMatrixPtr)[4];                /* a float[4][4] as a function's result */

/* the matrices are calculated when one is asked for */
void sgCameraConstruct(sgCamera *cam);
sgMatrixPtr sgCameraWorldViewMatrix(sgCamera *cam);
void sgCameraGetWorldViewMatrix(sgCamera *cam, float wvm[4][4]);
void sgCameraSetViewWorldMatrix(sgCamera *cam, float vwm[4][4]);
void sgCameraGetViewWorldMatrix(sgCamera *cam, float vwm[4][4]);
void sgCameraSetViewAngle(sgCamera *cam, float angle);
float sgCameraViewAngle(sgCamera *cam);
void sgCameraSetNearZ(sgCamera *cam, float near_z);
float sgCameraNearZ(sgCamera *cam);
void sgCameraSetFarZ(sgCamera *cam, float far_z);
float sgCameraFarZ(sgCamera *cam);
sgMatrixPtr sgCameraViewProjectionMatrix(sgCamera *cam);                                    /* vpm_d3d */
void sgCameraGetViewProjectionMatrix(sgCamera *cam, float vpm[4][4]);                       /* vpm */
void sgCameraGetViewProjectionMatrix_XYClipRatio(sgCamera *cam, float vpm[4][4], float xy_clip_ratio); /* like vpm_d3d, for a picture this much larger */
void sgCameraGetWorldProjectionMatrix(sgCamera *cam, float wpm[4][4]);                      /* wpm */
void sgCameraGetWorldProjectionMatrixD3D(sgCamera *cam, float wpm[4][4]);                   /* wpm_d3d */
void sgCameraSetAspect(sgCamera *cam, float ratio);
float sgCameraAspect(sgCamera *cam);
void sgCameraSetZoomRatio(sgCamera *cam, float ratio);
float sgCameraZoomRatio(sgCamera *cam);
float *sgCameraPos(sgCamera *cam);
float *sgCameraDirZ(sgCamera *cam);
void sgCameraGetPos(sgCamera *cam, float *pos);
void sgCameraGetDirY(sgCamera *cam, float *v);
void sgCameraGetDirZ(sgCamera *cam, float *v);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
