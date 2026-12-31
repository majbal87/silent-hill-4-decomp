/* sglib/camera/sg_camera.c: a camera and its matrices (see sg_camera.h).
   The PC version keeps every projection twice: as on the PS2, and with the depth range it gives to Direct3D. The Xbox version keeps the PS2's alone:
   sgCameraMakeZoomProjectionMatrixD3D (PC 0x0041cb60) and sgCameraGetWorldProjectionMatrixD3D (PC 0x0041d2a0) are not in the Xbox program. Every
   caller of the first here calls the function at 0x235f0, which writes the PS2's depth range; where the PC calls the second, the Xbox calls
   sgCameraGetWorldProjectionMatrix (0x23ca0).
   No address of their own: sgCameraAspect, sgCameraZoomRatio. */
#include <string.h>
#include "sg_camera.h"

static __inline int IsZero(float f) { if (sgMathAbsF(f) >= 0.00001f) return 0; return 1; }

/* the plane through three points, given clockwise or not as its direction needs; 0 if they lie on one line */
// XBOX 0x000233a0 PC 0x0041c7d0
static int GetPlaneFromVertices(float *plane, float *v0, float *v1, float *v2)
{
    sgVec4 dv;
    sgVec4 dv0;
    sgVec4 dv1;

    sgVectorSub(dv0, v0, v1);
    sgVectorSub(dv1, v2, v1);
    sgVector3Cross(dv, dv1, dv0);
    if (IsZero(dv[0]) && IsZero(dv[1]) && IsZero(dv[2])) return 0;
    sgVector3Normalize(plane, dv);
    plane[3] = 0.0f;
    if (sgVector3Dot(plane, plane) < 0.00001f) return 0;
    plane[3] = -sgVector3Dot(plane, v0);
    return 1;
}

/* View to projection; depth -1 (near) to 1 (far). */
// XBOX 0x000235f0 PC 0x0041ca90
static void sgCameraMakeZoomProjectionMatrix(sgCamera *cam, float cm[4][4], float zoom)
{
    float r = 0.0f;             /* MATCH: a starting value that nobody reads (here or as a line behind the declarations); without it other registers.
                                   0.0f for all eight gives the same bytes */
    float l;
    float t;
    float b;
    float n;
    float f;
    float as;
    float angle;

    as = sgCameraAspect(cam);
    angle = sgCameraViewAngle(cam) * 0.5f;
    n = sgCameraNearZ(cam);
    f = sgCameraFarZ(cam);
    r = n * sgMathTanF(angle);
    l = -r;
    t = as * r;
    b = -t;
    zoom *= sgCameraZoomRatio(cam);
    if (zoom == 0.0f) zoom = 1.0f;
    sgMatrixCopy(cm, sg_matrix_unit);
    cm[0][0] = zoom * (2.0f * n / (r - l));
    cm[1][1] = zoom * (2.0f * n / (t - b));
    cm[3][3] = 0.0f;
    cm[2][3] = 1.0f;
    cm[2][2] = (f + n) / (f - n);
    cm[3][2] = -2.0f * f * n / (f - n);
}

static void sgCameraUpdateViewProjectionMatrix(sgCamera *cam)
{
    sgCameraMakeZoomProjectionMatrix(cam, cam->vpm, 1.0f);
}

/* the corners and planes of what the camera sees (zoom_factor is left out) */
// XBOX 0x00023730 PC 0x0041cc30
static void sgCameraUpdateViewFrustum(sgCamera *cam)
{
    float r;
    float t;
    float n;
    float as;
    float angle;
    sgVec4 pos;
    sgVec4 x_dir;
    sgVec4 y_dir;
    sgVec4 z_dir;
    sgVec4 *vp;
    sgVec4 *plane;

    n = sgCameraNearZ(cam);
    as = sgCameraAspect(cam);
    angle = sgCameraViewAngle(cam) * 0.5f;
    r = n * sgMathTanF(angle);
    t = as * r;
    sgVectorCopy(x_dir, cam->view_world[0]);
    sgVectorCopy(y_dir, cam->view_world[1]);
    sgVectorCopy(z_dir, cam->view_world[2]);
    sgVectorCopy(pos, cam->view_world[3]);
    vp = cam->view_frustum.v;
    {
        sgVec4 center;
        sgVec4 v;
        sgVec4 dx;
        sgVec4 dy;
        float near_z = sgCameraNearZ(cam);
        sgVector3Scale(v, z_dir, near_z);
        sgVector3Add(center, pos, v);
        sgVector3Scale(dx, x_dir, r);
        sgVector3Scale(dy, y_dir, t);
        sgVector3Sub(v, center, dx);
        sgVector3Sub(vp[0], v, dy);
        sgVector3Add(v, center, dx);
        sgVector3Sub(vp[1], v, dy);
        sgVector3Add(v, center, dx);
        sgVector3Add(vp[2], v, dy);
        sgVector3Sub(v, center, dx);
        sgVector3Add(vp[3], v, dy);
    }
    {
        sgVec4 center;
        sgVec4 v;
        sgVec4 dx;
        sgVec4 dy;
        float far_z = sgCameraFarZ(cam);
        sgVector3Scale(v, z_dir, far_z);
        sgVector3Add(center, pos, v);
        r = r * sgCameraFarZ(cam) / sgCameraNearZ(cam);
        t = t * sgCameraFarZ(cam) / sgCameraNearZ(cam);
        sgVector3Scale(dx, x_dir, r);
        sgVector3Scale(dy, y_dir, t);
        sgVector3Sub(v, center, dx);
        sgVector3Sub(vp[4], v, dy);
        sgVector3Add(v, center, dx);
        sgVector3Sub(vp[5], v, dy);
        sgVector3Add(v, center, dx);
        sgVector3Add(vp[6], v, dy);
        sgVector3Sub(v, center, dx);
        sgVector3Add(vp[7], v, dy);
    }
    plane = cam->view_frustum.plane;
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_NEAR_NO], vp[0], vp[1], vp[3]);
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_FAR_NO], vp[5], vp[4], vp[6]);
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_LEFT_NO], vp[4], vp[0], vp[7]);
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_RIGHT_NO], vp[5], vp[6], vp[1]);
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_UP_NO], vp[4], vp[5], vp[0]);
    GetPlaneFromVertices(plane[SG_VIEW_PLANE_DOWN_NO], vp[6], vp[7], vp[2]);
}

static void UpdateViewForce(sgCamera *cam)
{
    sgMatrixInverse(cam->wvm, cam->view_world);
    sgCameraUpdateViewProjectionMatrix(cam);
    sgCameraUpdateViewFrustum(cam);
    cam->dirty &= ~1;
}

static void UpdateCommonForce(sgCamera *cam)
{
    sgMatrixMul(cam->wpm, cam->vpm, cam->wvm);
}

// XBOX 0x00023ab0 PC 0x0041d0d0
static void UpdateView(sgCamera *cam)
{
    if (cam->dirty & 1) {
        UpdateViewForce(cam);
        UpdateCommonForce(cam);
    }
}

// XBOX 0x00023b10 PC 0x0041d150
void sgCameraConstruct(sgCamera *cam)
{
    memset(cam, 0, sizeof *cam);
    sgCameraSetViewWorldMatrix(cam, sg_matrix_unit);
    sgCameraSetViewAngle(cam, 0.5012359f);               /* 28.7 degrees: the tangent of its half is 0.256 */
    sgCameraSetAspect(cam, 7.0f / 6.0f);
    sgCameraSetZoomRatio(cam, 1.0f);
    sgCameraSetNearZ(cam, 50.0f);
    sgCameraSetFarZ(cam, 10000.0f);
}

// XBOX 0x00023be0 PC 0x0041d1b0
sgMatrixPtr sgCameraWorldViewMatrix(sgCamera *cam) { UpdateView(cam); return cam->wvm; }
// XBOX 0x00023c00 PC 0x0041d1d0
void sgCameraGetWorldViewMatrix(sgCamera *cam, float wvm[4][4]) { UpdateView(cam); sgMatrixCopy(wvm, cam->wvm); }
// XBOX 0x00023480 PC 0x0041c940
void sgCameraSetViewWorldMatrix(sgCamera *cam, float vwm[4][4]) { sgMatrixCopy(cam->view_world, vwm); cam->dirty |= 1; }
// XBOX 0x000234b0 PC 0x0041c970
void sgCameraGetViewWorldMatrix(sgCamera *cam, float vwm[4][4]) { sgMatrixCopy(vwm, cam->view_world); }

/* kept a little away from 0 and from 180 degrees */
// XBOX 0x000234d0 PC 0x0041c990
void sgCameraSetViewAngle(sgCamera *cam, float angle) { cam->view_angle = sgMathClampF(angle, 0.01f, PI - 0.01f); cam->dirty |= 1; }
// XBOX 0x00023540 PC 0x0041c9e0
float sgCameraViewAngle(sgCamera *cam) { return cam->view_angle; }
// XBOX 0x00023550 PC 0x0041c9f0
void sgCameraSetNearZ(sgCamera *cam, float near_z) { cam->near_z = near_z; cam->dirty |= 1; }
// XBOX 0x00023570 PC 0x0041ca10
float sgCameraNearZ(sgCamera *cam) { return cam->near_z; }
// XBOX 0x00023580 PC 0x0041ca20
void sgCameraSetFarZ(sgCamera *cam, float far_z) { cam->far_z = far_z; cam->dirty |= 1; }
// XBOX 0x000235a0 PC 0x0041ca40
float sgCameraFarZ(sgCamera *cam) { return cam->far_z; }
// XBOX 0x00023c30 PC 0x0041d200
sgMatrixPtr sgCameraViewProjectionMatrix(sgCamera *cam) { UpdateView(cam); return cam->vpm; }
// XBOX 0x00023c50 PC 0x0041d220
void sgCameraGetViewProjectionMatrix(sgCamera *cam, float vpm[4][4]) { UpdateView(cam); sgMatrixCopy(vpm, cam->vpm); }

// XBOX 0x00023c70 PC 0x0041d240
void sgCameraGetViewProjectionMatrix_XYClipRatio(sgCamera *cam, float vpm[4][4], float xy_clip_ratio)
{
    sgCameraMakeZoomProjectionMatrix(cam, vpm, 1.0f / xy_clip_ratio);
}

// XBOX 0x00023ca0 PC 0x0041d270
void sgCameraGetWorldProjectionMatrix(sgCamera *cam, float wpm[4][4]) { UpdateView(cam); sgMatrixCopy(wpm, cam->wpm); }
// XBOX 0x000235b0 PC 0x0041ca50
void sgCameraSetAspect(sgCamera *cam, float ratio) { cam->aspect = ratio; cam->dirty |= 1; }
float sgCameraAspect(sgCamera *cam) { return cam->aspect; }
// XBOX 0x000235d0 PC 0x0041ca70
void sgCameraSetZoomRatio(sgCamera *cam, float ratio) { cam->zoom_factor = ratio; cam->dirty |= 1; }
float sgCameraZoomRatio(sgCamera *cam) { return cam->zoom_factor; }
// XBOX 0x00023cd0 PC 0x0041d2d0
float *sgCameraPos(sgCamera *cam) { UpdateView(cam); return cam->view_world[3]; }
// XBOX 0x00023cf0 PC 0x0041d2f0
float *sgCameraDirZ(sgCamera *cam) { UpdateView(cam); return cam->view_world[2]; }
// XBOX 0x00023d10 PC 0x0041d310
void sgCameraGetPos(sgCamera *cam, float *pos) { UpdateView(cam); sgVectorCopy(pos, cam->view_world[3]); }
// XBOX 0x00023d30 PC 0x0041d340
void sgCameraGetDirY(sgCamera *cam, float *v) { UpdateView(cam); sgVectorCopy(v, cam->view_world[1]); }
// XBOX 0x00023d50 PC 0x0041d370
void sgCameraGetDirZ(sgCamera *cam, float *v) { UpdateView(cam); sgVectorCopy(v, cam->view_world[2]); }

/* The PC program has a copy of sgMathClampF (sg_math.h) as a function behind this file's functions (PC 0x0041c7a0). The Xbox program has none:
   its clamp is two SSE instructions at each place of use (sgMathClampF), and no function of the game is made of them alone (searched from
   0x11050 to 0x172250). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
