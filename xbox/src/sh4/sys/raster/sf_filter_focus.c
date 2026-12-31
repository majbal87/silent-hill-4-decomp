/* sh4/sys/raster/sf_filter_focus.c: depth of field: things nearer or farther than the focus are blurred, in up to two steps on each side.
   Only demos use it: DemoDraw (game_demo.c) sets the values in every frame of a demo, from the demo's camera, and GameExecPostdrawOt (game.c)
   calls sfFilterFocus.
   It draws the finished picture over itself, a little to the left and right (first step) and up and down (second), and lets the
   depth test keep it to what lies behind or before a given depth. */
#include "sys_apps.h"
#include "sf_filter.h"
#include "sg_math.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "sf_geometry.h"

typedef struct {
    int zbuf_far[2];                        /* 00 where the far steps begin, as in the depth buffer; read as zbuf[-2] and zbuf[-1] (the first step) */
    int zbuf[3];                            /* 08 where the near steps begin: [0] the first, [1] the second; [2] is not used */
    float view_depth_far[2];                /* 14 the same as distances from the camera: view_depth[-2] and [-1] ... */
    float view_depth[3];                    /* 1c ... [0] is the focus itself, [1] and [2] are the near steps */
    int level;                              /* 28 */
    float range;                            /* 2c the steps begin 1 and 3 ranges from the focus; 0: 100 (50 cm) */
    float intensity;                        /* 30 how far the pictures are moved */
    sfFilterFocusType type;                 /* 34 */
} FocusWork;

static FocusWork focus_work;

/* Turns the five distances into depths of the depth buffer. zbuf has no place for the focus itself: what i = 0 writes, i = 1 overwrites. */
// XBOX 0x001628b0 PC 0x005664a0
static void FocusZBufFromView(FocusWork *work)
{
    int z_min = sfCameraScreenZMin();
    int z_max = sfCameraScreenZMax();
    int i;
    sgMat4 vsm;
    sgVec4 v;
    int zi;

    sfCameraGetViewScreenMatrix(vsm);
    for (i = -2; i <= 2; i++) {
        sgVector3Scale(v, sg_vector_unit_z, work->view_depth[i]);
        sgMatrixRotTransPers(v, vsm, v);
        zi = i;
        if (zi > 0) zi = i - 1;
        work->zbuf[zi] = ftoi(v[2]);
        work->zbuf[zi] = z_max < work->zbuf[zi] ? z_max : work->zbuf[zi];
        work->zbuf[zi] = z_min > work->zbuf[zi] ? z_min : work->zbuf[zi];
    }
}

/* The picture once more, moved by (x, y), mixed in at alpha / 128. XBOX: that number stands in ALPHA (FIX); on the PC it is the color's alpha. */
#define BLUR_DRAW(x, y, test, alpha) \
    pcPrimClear(); \
    pcPrimRect(x, y, x + 640.0f, y + 480.0f, 0.0f, 0.0f, tex_w, tex_h, 0x10ffffff, 0x10ffffff); \
    pcPrimDraw(ALPHA_FIX(alpha) | ALPHA_MIX_FIX, PRIM_RECT_TEX_GOURAUD, test, 0, tex, 1.0f, 1.0f, 0, z, 0, PC_SPACE_640);
/* In the depth buffer nearer is greater. TEST_NEAR draws only where the picture is farther than z, this one where it is nearer. */
#define TEST_PICTURE_NEARER 0x90002         /* not a PS2 value: the PS2 has no such test */

// XBOX 0x00162950 PC 0x00566570
static void sfFilterFocusExec(void)
{
    FocusWork *work = &focus_work;
    int z_min = sfCameraScreenZMin();       /* never read, nor is the next */
    int z_max = sfCameraScreenZMax();
    float intensity = work->intensity;
    int far_level = -work->level;
    int near_level = work->level;
    IDirect3DTexture8 *tex;
    float tex_w, tex_h, z, d;

    if (!(work->type & GRADATE_NEAR)) near_level = 0;
    if (!(work->type & GRADATE_FAR)) far_level = 0;

    tex = pcScreenCapture(&tex_w, &tex_h);
    if (far_level <= -1) {
        z = work->zbuf[-1];
        pcPrimNoZWrite = 1;
        d = intensity * -3.0f;
        BLUR_DRAW(d, 0.0f, TEST_NEAR, 0x55)
        d = -d;
        BLUR_DRAW(d, 0.0f, TEST_NEAR, 0x33)
        pcPrimNoZWrite = 0;
    }
    if (far_level <= -2) {
        z = work->zbuf[-2];
        pcPrimNoZWrite = 1;
        d = intensity * -2.0f;
        BLUR_DRAW(0.0f, d, TEST_NEAR, 0x20)
        d = -d;
        BLUR_DRAW(0.0f, d, TEST_NEAR, 0x19)
        pcPrimNoZWrite = 0;
    }
    if (near_level >= 1) {
        z = work->zbuf[0];
        pcPrimNoZWrite = 1;
        d = intensity * -4.0f;
        BLUR_DRAW(d, 0.0f, TEST_PICTURE_NEARER, 0x36)
        d = -d;
        BLUR_DRAW(d, 0.0f, TEST_PICTURE_NEARER, 0x26)
        pcPrimNoZWrite = 0;
    }
    if (near_level >= 2) {
        z = work->zbuf[1];
        pcPrimNoZWrite = 1;
        d = intensity * -6.0f;
        BLUR_DRAW(0.0f, d, TEST_PICTURE_NEARER, 0x2a)
        d = -d;
        BLUR_DRAW(0.0f, d, TEST_PICTURE_NEARER, 0x20)
        pcPrimNoZWrite = 0;
    }
}

// XBOX 0x00162e20 PC 0x005669d0
void sfFilterFocusSetType(sfFilterFocusType type) { focus_work.type = type; }

// XBOX 0x00162e30 PC 0x005669e0
void sfFilterFocusSetLevel(unsigned int level)
{
    FocusWork *work = &focus_work;

    if (level > 2) level = 2;
    work->level = level;
}

// XBOX 0x00162e50 PC 0x00566a00
void sfFilterFocusSetFocusRange(float r) { focus_work.range = r; }

/* d: the distance of the focus from the camera */
// XBOX 0x00162e60 PC 0x00566a10
void sfFilterFocusSetDepth(float d)
{
    FocusWork *work = &focus_work;
    float near_z = sfCameraNearZ();
    float far_z = sfCameraFarZ();
    float r = work->range;
    int i;
    float view_z;
    int dd;

    if (r == 0.0f) r = METER(0.5f);
    for (i = -2; i <= 2; i++) {
        dd = i;
        if ((i & 3) == 2) {                 /* the outer steps lie 3 ranges away, not 2 */
            if (i < 0) dd = i - 1;
            if (dd > 0) dd++;
        }
        view_z = d - r * dd;
        if (near_z > view_z) view_z = near_z;
        if (far_z < view_z) view_z = far_z;
        work->view_depth[i] = view_z;
    }
    FocusZBufFromView(work);
}

// XBOX 0x00162f10 PC 0x00566ad0
void sfFilterFocusSetIntensity(float intensity) { focus_work.intensity = intensity; }

/* Draws the blur. Returns 0 if it is off, otherwise 1. */
// XBOX 0x00162f20 PC 0x00566ae0
u64 sfFilterFocus(void)
{
    FocusWork *work = &focus_work;

    if (work->type == GRADATE_NONE) return 0;
    if (work->level == 0) return 0;
    sfFilterFocusExec();
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
