/* pc/kt_intersect.c: ray and box tests of Konami's own library "kt", remade for the PC in plain C.
   On the PS2 these functions use vector unit 0. There is no prototype source for this file; the names are the developers', from the
   prototype's symbol table, where the functions stand in the same order.
   The structures around them: include/sg_intersect.h. */
#define NO_PC_FLOATS                    /* see sh4.h: of this file and kt_vu0.c only one has the numbers. That it is this one that lacks them is a guess */
#include "sg_math.h"
#include "libvu0.h"
#include "sg_intersect.h"

#define KT_EPSILON 0.00001f
#define KT_FAR 1.0e38f

/* Does the ray from `start` in direction `dir` hit the triangle? The method is Moller and Trumbore's (1997). u and v tell where in the
   triangle: the point is p0 + u * (p1 - p0) + v * (p2 - p0) = start + t * dir. u, v and t may be 0 if not wanted.
   Writes 0 into the w of start and the corners. */
// PC 0x00573a20
int ktRayTriIntersect(float *start, float *dir, float *p0, float *p1, float *p2, float *u, float *v, float *t)
{
    sgVec4 e1, e2, pvec, tvec, qvec;
    float det, inv, uu, vv, tt;

    start[3] = 0.0f;
    p2[3] = 0.0f;
    p1[3] = 0.0f;
    p0[3] = 0.0f;
    sceVu0SubVector(e1, p1, p0);
    sceVu0SubVector(e2, p2, p0);
    sceVu0OuterProduct(pvec, dir, e2);
    det = sceVu0InnerProduct(e1, pvec);
    if (sgMathAbsF(det) < KT_EPSILON) return 0;      /* the ray runs along the triangle's plane */
    inv = 1.0f / det;
    sceVu0SubVector(tvec, start, p0);
    uu = sceVu0InnerProduct(tvec, pvec) * inv;
    if (uu < 0.0f || uu > 1.0f) return 0;
    sceVu0OuterProduct(qvec, tvec, e1);
    vv = sceVu0InnerProduct(dir, qvec) * inv;
    if (vv < 0.0f || uu + vv > 1.0f) return 0;
    if (u) *u = uu;
    if (v) *v = vv;
    tt = sceVu0InnerProduct(e2, qvec) * inv;
    if (t) *t = tt;
    if (tt >= 0.0f) return 1;
    return 0;
}

/* Does the ray hit the box along the axes? *t: how far, in lengths of dir; from inside the box, the way out. */
// PC 0x00573bc0
int ktRayAABBIntersect(float *start, float *dir, float *bmin, float *bmax, float *t)
{
    float tmin = -KT_FAR, tmax = KT_FAR;
    float t1, t2, d;
    int i;

    for (i = 0; i < 3; i++) {
        d = dir[i];
        if (sgMathAbsF(d) > KT_EPSILON) {
            d = 1.0f / d;
            t1 = (bmax[i] - start[i]) * d;
            t2 = (bmin[i] - start[i]) * d;
            if (t1 < t2) {
                if (t1 > tmin) tmin = t1;
                if (t2 < tmax) tmax = t2;
            } else {
                if (t2 > tmin) tmin = t2;
                if (t1 < tmax) tmax = t1;
            }
            if (tmin > tmax) return 0;
            if (tmax < 0.0f) return 0;
        } else {                                /* the ray runs parallel to these two sides: is it between them? */
            if (start[i] < bmin[i]) return 0;
            if (bmax[i] < start[i]) return 0;
        }
    }
    if (tmin > 0.0f) *t = tmin; else *t = tmax;
    return 1;
}

/* the same for a turned box; t may be 0 */
// PC 0x00573d20
int ktRayOBBIntersect(float *start, float *dir, float mat[4][4], float *half_w, float *t)
{
    sgVec4 p;
    float tmin = -KT_FAR, tmax = KT_FAR;
    float t1, t2, e, f;
    int i;

    sceVu0SubVector(p, mat[3], start);
    for (i = 0; i < 3; i++) {
        e = sceVu0InnerProduct(mat[i], p);
        f = sceVu0InnerProduct(mat[i], dir);
        if (sgMathAbsF(f) > KT_EPSILON) {
            f = 1.0f / f;
            t1 = (e + half_w[i]) * f;
            t2 = (e - half_w[i]) * f;
            if (t1 < t2) {
                if (t1 > tmin) tmin = t1;
                if (t2 < tmax) tmax = t2;
            } else {
                if (t2 > tmin) tmin = t2;
                if (t1 < tmax) tmax = t1;
            }
            if (tmin > tmax) return 0;
            if (tmax < 0.0f) return 0;
        } else {
            if (sgMathAbsF(e) > half_w[i]) return 0;
        }
    }
    if (t) {
        if (tmin > 0.0f) *t = tmin; else *t = tmax;
    }
    return 1;
}

/* Do two boxes along the axes touch? sgAABBCollideAABB asks. */
// PC 0x00573ec0
int ktAABBIntersect(float *min_a, float *max_a, float *min_b, float *max_b)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (min_a[i] > max_b[i]) return 0;
        if (min_b[i] > max_a[i]) return 0;
    }
    return 1;
}

/* Do two turned boxes touch? Looks for an axis on which their shadows are apart: the three of a, the three of b, and the nine at right
   angles to one of each (Gottschalk's separating axis test). m is box b as seen from box a. */
// PC 0x00573f20
int ktOBBIntersect(float mat_a[4][4], float *half_w_a, float mat_b[4][4], float *half_w_b)
{
    sgMat4 m, inv;
    int i, j, i1, i2, j1, j2;
    float d, ra, rb;

    sceVu0InversMatrix(inv, mat_a);
    sceVu0MulMatrix(m, inv, mat_b);
    for (i = 0; i < 3; i++) {
        ra = half_w_a[i];
        rb = sgMathAbsF(m[0][i]) * half_w_b[0] + sgMathAbsF(m[1][i]) * half_w_b[1] + sgMathAbsF(m[2][i]) * half_w_b[2];
        d = sgMathAbsF(m[3][i]);
        if (ra + rb < d) return 0;
    }
    for (i = 0; i < 3; i++) {
        d = m[i][0] * m[3][0] + m[i][1] * m[3][1] + m[i][2] * m[3][2];
        d = sgMathAbsF(d);
        /* the brackets round the third product are in the game's bytes (docs/stand-ins.md) */
        ra = sgMathAbsF(m[i][0]) * half_w_a[0] + sgMathAbsF(m[i][1]) * half_w_a[1] + (sgMathAbsF(m[i][2]) * half_w_a[2]);
        rb = half_w_b[i];
        if (ra + rb < d) return 0;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            i1 = i < 2 ? i + 1 : 0;
            i2 = i == 0 ? 2 : i - 1;
            j1 = j < 2 ? j + 1 : 0;
            j2 = j == 0 ? 2 : j - 1;
            d = m[3][i2] * m[j][i1] - m[3][i1] * m[j][i2];
            d = sgMathAbsF(d);
            ra = half_w_a[i1] * sgMathAbsF(m[j][i2]) + half_w_a[i2] * sgMathAbsF(m[j][i1]);
            rb = half_w_b[j1] * sgMathAbsF(m[j2][i]) + half_w_b[j2] * sgMathAbsF(m[j1][i]);
            if (ra + rb < d) return 0;
        }
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
