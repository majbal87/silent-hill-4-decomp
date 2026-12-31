/* sglib/renderer/EMrender/sg_emrender_sub.c: two tests for a block before it is drawn: is it in the picture, and which point lights reach it.
   sg_emrender_vu0.c and sg_emrender_vu1.c ask both for every block that has a box around it. */
#include "sg_emrender.h"
#include "sg_intersect.h"

/* On the PS2 this was written in the vector unit's own instructions. Here they are kept one by one: variables stand for the unit's
   registers and small functions for its instructions; the names are Sony's. In place of register 0 (0, 0, 0, 1), of which only the last number is
   used, there are four ones (vu0_ones). */
u8 side_order[6] = { 0, 2, 3, 4, 5, 1 };        /* not used by anything. Perhaps the order in which the six sides were tested: a guess */
static float vu0_ones[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
static sgVec4 vf8;
static sgVec4 vf10;
static sgVec4 vf24;
static sgVec4 vf25;
static sgVec4 vf26;
static sgVec4 vf27;
static sgVec4 ACC;                            /* the accumulator: sums are built up here. ORDER: the name */
/* ORDER, STAND-IN: 48 bytes that nothing uses. That they were these three registers is a guess (docs/evidence.md) */
static sgVec4 vf11;
static sgVec4 vf16;
static sgVec4 vf18;

/* STAND-IN: nobody calls it; it only mentions the three, so that they get their place (docs/stand-ins.md) */
static void unused_registers(void) { vf11[0] = vf16[0] = vf18[0] = 0.0f; }

static u32 clip_flags = 0;                        /* CLIP_..., 6 bits per vclipw, the newest lowest */

/* These four together multiply a matrix by a vector: ACC = x axis * v.x, + y axis * v.y, + z axis * v.z, and fd = ACC + movement * v.w. */
static __inline void vmulax(float *fs, float *ft)
{
    ACC[0] = fs[0] * ft[0]; ACC[1] = fs[1] * ft[0]; ACC[2] = fs[2] * ft[0]; ACC[3] = fs[3] * ft[0];
}

static __inline void vmadday(float *fs, float *ft)
{
    ACC[0] += fs[0] * ft[1]; ACC[1] += fs[1] * ft[1]; ACC[2] += fs[2] * ft[1]; ACC[3] += fs[3] * ft[1];
}

static __inline void vmaddaz(float *fs, float *ft)
{
    ACC[0] += fs[0] * ft[2]; ACC[1] += fs[1] * ft[2]; ACC[2] += fs[2] * ft[2]; ACC[3] += fs[3] * ft[2];
}

static __inline void vmaddw(float *fd, float *fs, float *ft)
{
    fd[0] = ACC[0] + fs[0] * ft[3]; fd[1] = ACC[1] + fs[1] * ft[3]; fd[2] = ACC[2] + fs[2] * ft[3]; fd[3] = ACC[3] + fs[3] * ft[3];
}

/* on which sides of the view fs lies outside: compares x, y and z with the size of ft's w. MATCH: forced inline; with plain __inline the compiler
   calls it, and 167 bytes of ClipCorner differ. A macro gives the same bytes */
static __forceinline void vclipw(float *fs, float *ft)
{
    clip_flags <<= 6;
    if (fs[0] > sgMathAbsF(ft[3])) clip_flags |= CLIP_X_MAX;
    if (fs[0] < -sgMathAbsF(ft[3])) clip_flags |= CLIP_X_MIN;
    if (fs[1] > sgMathAbsF(ft[3])) clip_flags |= CLIP_Y_MAX;
    if (fs[1] < -sgMathAbsF(ft[3])) clip_flags |= CLIP_Y_MIN;
    if (fs[2] > sgMathAbsF(ft[3])) clip_flags |= CLIP_Z_MAX;
    if (fs[2] < -sgMathAbsF(ft[3])) clip_flags |= CLIP_Z_MIN;
}

/* Only the Xbox has this as a function of its own (the name is ours); on the PC its lines stand in sgEMRenderViewClipAABB. Takes one corner of the
   box into the view's space and returns clip_flags: in the lowest 6 bits the sides of the view beyond which the corner lies. */
// XBOX 0x00029cd0
u32 ClipCorner(float *s)
{
    /* MATCH: the copy is written out. With sgVectorCopyInline (sg_math.h), which is the same four stores, the first product of the y row and
       of the z row loads its two factors the other way round (2 pairs of instructions). Most likely because the order of two factors depends
       on how many variables the compiler has numbered before them, and an inline function brings its two parameters. The four stores match,
       also through a local pointer; a loop over the four does not (578 bytes for 581). */
    vf8[0] = s[0]; vf8[1] = s[1]; vf8[2] = s[2]; vf8[3] = s[3];
    vmulax(vf24, vf8);
    vmadday(vf25, vf8);
    vmaddaz(vf26, vf8);
    vmaddw(vf10, vf27, vu0_ones);
    vclipw(vf10, vf10);
    return clip_flags;
}

/* Returns 1 if nothing of the box can be seen: all eight corners lie beyond the same side of the view (left, right, top, bottom, near or far).
   The box is in the model's own space. */
// XBOX 0x00029f20 PC 0x00422e40
int sgEMRenderViewClipAABB(float *bmin, float *bmax)
{
    int n;
    u32 fc_and = 0xfff;
    sgVec4 s;
    sgVec4 v;

    sgVectorCopyInline(vf24, em_render_work.aabb_clip_local_projection[0]);
    sgVectorCopyInline(vf25, em_render_work.aabb_clip_local_projection[1]);
    sgVectorCopyInline(vf26, em_render_work.aabb_clip_local_projection[2]);
    sgVectorCopyInline(vf27, em_render_work.aabb_clip_local_projection[3]);
    sgVectorSub(v, bmax, bmin);
    for (n = 0; n < 8; n++) {
        /* corner n: bit 0 of n chooses the side in x, bit 1 in y, bit 2 in z */
        sgVectorCopy(s, sg_vector_unit_w);
        if (n & 1) s[0] = v[0];
        if (n & 2) s[1] = v[1];
        if (n & 4) s[2] = v[2];
        sgVector3Add(s, s, bmin);
        fc_and &= ClipCorner(s);
    }
    if (fc_and & CLIP_SIDES) return 1;
    return 0;
}

/* Finds the point lights that reach the box and puts them into stat. If there are more than 4, the first 4 of the list count, not the strongest.
   With the lighting off there are none. */
// XBOX 0x0002a0d0 PC 0x00423210
void sgEMRenderCheckValidPointLight(sgEMBlockLights *stat, sgEMDrawBlockBBox *bbox)
{
    int i;
    int n_point_lights;
    int n_valid = 0;
    sgEMRenderWork *work = &em_render_work;
    sgSphere ball;
    sgAABB *aabb = (sgAABB *)bbox;
    sgEMPointLight *pdata;

    if (em_render_work.light_mode == SG_EM_LIGHTING_OFF) {
        stat->n_valid_points = 0;
        return;
    }

    n_point_lights = work->n_point_lights;
    for (i = 0; i < n_point_lights; i++) {
        pdata = &work->point_lights[i];
        sgVectorCopy(ball.center, pdata->light_pos);
        ball.radius = pdata->radius;
        if (sgSphereCollideAABB(&ball, aabb)) {
            stat->valid_points[n_valid] = pdata;
            n_valid++;
            if (n_valid >= 4) break;
        }
    }
    stat->n_valid_points = n_valid;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
