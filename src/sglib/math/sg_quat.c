/* sglib/math/sg_quat.c: quaternions (x, y, z, w). */
#include "sg_math.h"

/* A straight line between a (t = 0) and b (t = 1), all four parts. Not in the prototype. Only EnemyCellDraw uses it. */
// PC 0x004219c0
void sgQuatLerp(float *dst, float *a, float *b, float t)
{
    dst[0] = a[0] + (b[0] - a[0]) * t;
    dst[1] = a[1] + (b[1] - a[1]) * t;
    dst[2] = a[2] + (b[2] - a[2]) * t;
    dst[3] = a[3] + (b[3] - a[3]) * t;
}

// PC 0x00421a10
void sgQuatCopy(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }

/* ab = a * b: first b turns, then a */
// PC 0x00421a30
void sgQuatMul(float *ab, float *a, float *b) { ktVu0MulQuat(ab, a, b); }

/* the opposite turn */
// PC 0x00421a40
void sgQuatConjugate(float *dst, float *src) { dst[0] = -src[0]; dst[1] = -src[1]; dst[2] = -src[2]; dst[3] = src[3]; }

/* turns the vector src by q */
// PC 0x00421a70
void sgQuatMulVector(float *dst, float *q, float *src) { ktVu0ApplyQuat(dst, q, src); }

/* turns the three axes of a matrix; its movement stays */
// PC 0x00421a80
void sgQuatMulMatrix(float dst[4][4], float *q, float src[4][4])
{
    int i;
    for (i = 0; i < 3; i++) sgQuatMulVector(dst[i], q, src[i]);
    sgQuatCopy(dst[3], src[3]);
}

// PC 0x00421ad0
void sgQuatNormalize(float *dst, float *src) { ktVu0QuatNormalize(dst, src); }
// PC 0x00421ae0
float sgQuatDot(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]; }
// PC 0x00421b10
void sgQuatFromMatrix(float *q, float m[4][4]) { ktVu0MatToQuat(q, m); }
// PC 0x00421b20
void sgMatrixFromQuat(float m[4][4], float *q) { ktVu0QuatToMat(m, q); }

/* a turn by `angle` around `axis` */
// PC 0x00421b30
void sgQuatFromAxisAngle(float *q, float *axis, float angle)
{
    float sr, cr;

    angle *= 0.5f;
    cr = sgMathCosF(angle);
    sr = sgMathSinF(angle);
    q[0] = sr * axis[0];
    q[1] = sr * axis[1];
    q[2] = sr * axis[2];
    q[3] = cr;
    sgQuatNormalize(q, q);
}

// PC 0x00421b90
void sgQuatFromEulerZYX(float *q, float *rot) { ktVu0RotQuatZYX(q, rot); }
// PC 0x00421ba0
void sgQuatFromEulerZXY(float *q, float *rot) { ktVu0RotQuatZXY(q, rot); }

/* the shortest turn that takes direction src to direction dst (both of length 1) */
// PC 0x00421bb0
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
        q[0] = v2[0]; q[1] = v2[1]; q[2] = v2[2]; q[3] = 0.0f;
        return;
    }
    sgVector3Cross(v2, src, dst);
    sgVector3Normalize(v2, v2);
    ss = sgMathSqrtF((1.0f - cost) * 0.5f);     /* sine and cosine of half the angle */
    v2[0] *= ss; v2[1] *= ss; v2[2] *= ss;
    ss = sgMathSqrtF((1.0f + cost) * 0.5f);
    q[0] = v2[0]; q[1] = v2[1]; q[2] = v2[2]; q[3] = ss;
}

/* between a (t = 0) and b (t = 1), at an even speed and the short way round */
// PC 0x00421d70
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
// PC 0x00421ef0
void sgQuatSquad(float *ab, float *a, float *a_out, float *b_in, float *b, float t) { ktVu0QuatSquad(ab, a, a_out, b_in, b, t); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
