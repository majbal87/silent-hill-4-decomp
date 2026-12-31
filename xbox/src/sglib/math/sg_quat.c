/* sglib/math/sg_quat.c: quaternions (x, y, z, w).
   The PC version's sgQuatCopy and sgQuatLerp are not functions of this file here: see sg_math.h. */
#include "sg_math.h"

/* ab = a * b: first b turns, then a */
// XBOX 0x00027e90 PC 0x00421a30
void sgQuatMul(float *ab, float *a, float *b) { ktVu0MulQuat(ab, a, b); }

/* the opposite turn */
// XBOX 0x00027ea0 PC 0x00421a40
void sgQuatConjugate(float *dst, float *src) { dst[0] = -src[0]; dst[1] = -src[1]; dst[2] = -src[2]; dst[3] = src[3]; }

/* turns the vector src by q */
// XBOX 0x00027ee0 PC 0x00421a70
void sgQuatMulVector(float *dst, float *q, float *src) { ktVu0ApplyQuat(dst, q, src); }

/* turns the three axes of a matrix; its movement stays */
// XBOX 0x00027ef0 PC 0x00421a80
void sgQuatMulMatrix(float dst[4][4], float *q, float src[4][4])
{
    int i;
    for (i = 0; i < 3; i++) sgQuatMulVector(dst[i], q, src[i]);
    sgQuatCopy(dst[3], src[3]);
}

// XBOX 0x00027f40 PC 0x00421ad0
void sgQuatNormalize(float *dst, float *src) { ktVu0QuatNormalize(dst, src); }
// XBOX 0x00027f50 PC 0x00421ae0
float sgQuatDot(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]; }
// XBOX 0x00027f80 PC 0x00421b10
void sgQuatFromMatrix(float *q, float m[4][4]) { ktVu0MatToQuat(q, m); }
// XBOX 0x00027f90 PC 0x00421b20
void sgMatrixFromQuat(float m[4][4], float *q) { ktVu0QuatToMat(m, q); }

/* a turn by `angle` around `axis` */
// XBOX 0x00027fa0 PC 0x00421b30
void sgQuatFromAxisAngle(float *q, float *axis, float angle)
{
    float sr, cr;

    angle *= 0.5f;
    cr = sgMathCosF(angle);
    sr = sgMathSinF(angle);
    sgVectorScale(q, axis, sr);
    q[3] = cr;
    sgQuatNormalize(q, q);
}

// XBOX 0x00028000 PC 0x00421b90
void sgQuatFromEulerZYX(float *q, float *rot) { ktVu0RotQuatZYX(q, rot); }
// XBOX 0x00028010 PC 0x00421ba0
void sgQuatFromEulerZXY(float *q, float *rot) { ktVu0RotQuatZXY(q, rot); }

/* the shortest turn that takes direction src to direction dst (both of length 1) */
// XBOX 0x00028020 PC 0x00421bb0
void sgQuatFromVertices(float *q, float *src, float *dst)
{
    float cost;
    float ss;
    sgVec4 v2;

    cost = sgVector3Dot(src, dst);
    if (cost > 0.99999f) {                  /* same direction: no turn */
        sgQuatCopy(q, sg_vector_unit_w);
        return;
    }
    if (cost < -0.99999f) {                 /* opposite: half a turn around any axis at a right angle to src */
        v2[0] = 0.0f; v2[1] = src[2]; v2[2] = -src[1];
        if (sgVector3Length(v2) < 0.00001f) {
            v2[0] = -src[2]; v2[1] = 0.0f; v2[2] = src[0];
        }
        sgVector3Normalize(v2, v2);
        v2[3] = 0.0f;
        sgQuatCopy(q, v2);
        return;
    }
    sgVector3Cross(v2, src, dst);
    sgVector3Normalize(v2, v2);
    ss = sgMathSqrtF((1.0f - cost) * 0.5f);     /* sine and cosine of half the angle */
    sgVector3Scale(v2, v2, ss);
    v2[3] = sgMathSqrtF((1.0f + cost) * 0.5f);
    sgQuatCopy(q, v2);
}

/* between a (t = 0) and b (t = 1), at an even speed and the short way round */
// XBOX 0x000281d0 PC 0x00421d70
void sgQuatSlerp(float *ab, float *a, float *b, float t)
{
    int flip;
    float omega, cosom, sinom, s0, s1;

    cosom = sgQuatDot(a, b);
    if (cosom < 0.0f) { cosom = -cosom; flip = 1; } else flip = 0;
    if (1.0f - cosom > 0.00001f) {
        omega = sgMathAcosF(cosom);
        sinom = sgMathSinF(omega);
        s0 = sgMathSinF((1.0f - t) * omega) / sinom;
        s1 = sgMathSinF(t * omega) / sinom;
    } else {                                /* too close together: a straight line does */
        s0 = 1.0f - t;
        s1 = t;
    }
    if (flip) s1 = -s1;
    ab[0] = s0 * a[0] + s1 * b[0];
    ab[1] = s0 * a[1] + s1 * b[1];
    ab[2] = s0 * a[2] + s1 * b[2];
    ab[3] = s0 * a[3] + s1 * b[3];
}

/* a smooth curve from a to b; a_out and b_in give its direction */
// XBOX 0x00028370 PC 0x00421ef0
void sgQuatSquad(float *ab, float *a, float *a_out, float *b_in, float *b, float t) { ktVu0QuatSquad(ab, a, a_out, b_in, b, t); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
