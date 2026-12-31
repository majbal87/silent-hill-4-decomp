/* pc/kt_vu0.c: the quaternion part of Konami's own library "kt", remade for the PC in plain C.
   On the PS2 most of these functions use vector unit 0. There is no prototype source for this file; the names are the developers', from the
   prototype's symbol table, where the functions stand in the same order. Only those the PC game uses are here.
   ktVu0ApplyQuat and ktVu0QuatVectorRotTrans follow the unit's instructions one by one.
   sg_quat.c and sg_quattrans.c hand the game's calls on to them. Conventions: include/sg_math.h. */
#include "sg_math.h"
#include "libvu0.h"

/* a macro: with sgVectorCopy, a function, the local variables would stand elsewhere on the stack. */
#define KT_COPY(dst, src) ((dst)[0] = (src)[0], (dst)[1] = (src)[1], (dst)[2] = (src)[2], (dst)[3] = (src)[3])

/* ab = a * b: first b turns, then a */
// PC 0x005741d0
void ktVu0MulQuat(float *ab, float *a, float *b)
{
    sgVec4 qa, qb, r, c, s;

    KT_COPY(qa, a);
    KT_COPY(qb, b);
    r[0] = qa[0] * qb[0];
    r[1] = qa[1] * qb[1];
    r[2] = qa[2] * qb[2];
    r[3] = qa[3] * qb[3];
    r[3] = r[3] - r[0] - r[1] - r[2];
    c[0] = qa[1] * qb[2] - qa[2] * qb[1];
    c[1] = qa[2] * qb[0] - qa[0] * qb[2];
    c[2] = qa[0] * qb[1] - qa[1] * qb[0];
    s[0] = qa[0] * qb[3];
    s[1] = qa[1] * qb[3];
    s[2] = qa[2] * qb[3];
    s[0] += qb[0] * qa[3];
    s[1] += qb[1] * qa[3];
    s[2] += qb[2] * qa[3];
    r[0] = s[0] + c[0];
    r[1] = s[1] + c[1];
    r[2] = s[2] + c[2];
    KT_COPY(ab, r);
}

/* turns the vector v by q: 2 * (v * w * w + q * (q . v) + (q x v) * w) - v.
   Written as the vector unit worked, one statement for each of its thirteen instructions: qq, vv, s, w, c, r are its registers vf4, vf5,
   vf7, vf8, vf9, vf10, acc its accumulator and `one` the 1 of its constant register vf0, by which it multiplies to copy or to add. */
// PC 0x00574300
void ktVu0ApplyQuat(float *dst, float *q, float *v)
{
    sgVec4 qq, vv, s, w, c, r, acc;
    float one = 1.0f;

    KT_COPY(qq, q);
    KT_COPY(vv, v);
    s[0] = qq[0] * vv[0];
    s[1] = qq[1] * vv[1];
    s[2] = qq[2] * vv[2];
    w[3] = qq[3] * qq[3];
    c[0] = vv[1] * qq[2] - vv[2] * qq[1];
    c[1] = vv[2] * qq[0] - vv[0] * qq[2];
    c[2] = vv[0] * qq[1] - vv[1] * qq[0];
    acc[3] = one * s[0];                /* q . v */
    acc[3] += one * s[1];
    s[3] = acc[3] + one * s[2];
    acc[0] = vv[0] * w[3];
    acc[1] = vv[1] * w[3];
    acc[2] = vv[2] * w[3];
    acc[0] += qq[0] * s[3];
    acc[1] += qq[1] * s[3];
    acc[2] += qq[2] * s[3];
    r[0] = acc[0] - c[0] * qq[3];
    r[1] = acc[1] - c[1] * qq[3];
    r[2] = acc[2] - c[2] * qq[3];
    acc[0] = r[0] + r[0];
    acc[1] = r[1] + r[1];
    acc[2] = r[2] + r[2];
    r[0] = acc[0] - vv[0] * one;
    r[1] = acc[1] - vv[1] * one;
    r[2] = acc[2] - vv[2] * one;
    r[3] = vv[3] * one;
    KT_COPY(dst, r);
}

/* dst = src at length 1. A quaternion shorter than about 0.003 becomes (0, 0, 0.1, 0): odd, but that is what the program does. */
// PC 0x00574470
void ktVu0QuatNormalize(float *dst, float *src)
{
    float sum = src[0] * src[0] + src[1] * src[1] + src[2] * src[2] + src[3] * src[3];

    if (sum >= 0.00001f) {
        float len = sgMathSqrtF(sum);
        float inv;
        if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
        dst[0] = src[0] * inv;
        dst[1] = src[1] * inv;
        dst[2] = src[2] * inv;
        dst[3] = src[3] * inv;
    } else {
        dst[0] = 0.0f;
        dst[1] = 0.0f;
        dst[2] = 0.1f;
        dst[3] = 0.0f;
    }
}

// PC 0x00574530
void ktVu0QuatToMat(float m[4][4], float *q)
{
    float x2 = q[0] + q[0], y2 = q[1] + q[1], z2 = q[2] + q[2];
    float wx = x2 * q[3], wy = y2 * q[3], wz = z2 * q[3];
    float xx = x2 * q[0], xy = y2 * q[0], xz = z2 * q[0];
    float yy = y2 * q[1], yz = z2 * q[1], zz = z2 * q[2];

    m[0][0] = 1.0f - (yy + zz);
    m[1][0] = xy - wz;
    m[2][0] = xz + wy;
    m[3][0] = 0.0f;
    m[0][1] = xy + wz;
    m[1][1] = 1.0f - (xx + zz);
    m[2][1] = yz - wx;
    m[3][1] = 0.0f;
    m[0][2] = xz - wy;
    m[1][2] = yz + wx;
    m[2][2] = 1.0f - (xx + yy);
    m[3][2] = 0.0f;
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
    m[3][3] = 1.0f;
}

/* w comes first, from the diagonal, unless it is below about 0.16: then the largest of x, y and z. The others follow from it. */
// PC 0x00574620
void ktVu0MatToQuat(float *q, float m[4][4])
{
    float s;
    float sum = m[0][0] + m[1][1] + m[2][2] + 1.0f;
    int i;

    if (sum > 0.1f) {
        s = sgMathSqrtF(sum);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (m[1][2] - m[2][1]) * s;
        q[1] = (m[2][0] - m[0][2]) * s;
        q[2] = (m[0][1] - m[1][0]) * s;
        return;
    }
    i = 0;
    if (m[0][0] < m[1][1]) i = 1;
    if (m[i][i] < m[2][2]) i = 2;
    switch (i) {
    case 0:                                     /* x is the largest */
        s = sgMathSqrtF(m[0][0] - m[1][1] - m[2][2] + 1.0f);
        q[0] = s * 0.5f;
        if (s != 0.0f) s = 0.5f / s;
        q[1] = (m[0][1] + m[1][0]) * s;
        q[2] = (m[0][2] + m[2][0]) * s;
        q[3] = (m[1][2] - m[2][1]) * s;
        break;
    case 1:                                     /* y */
        s = sgMathSqrtF(m[1][1] - m[2][2] - m[0][0] + 1.0f);
        q[1] = s * 0.5f;
        if (s != 0.0f) s = 0.5f / s;
        q[0] = (m[0][1] + m[1][0]) * s;
        q[2] = (m[1][2] + m[2][1]) * s;
        q[3] = (m[2][0] - m[0][2]) * s;
        break;
    case 2:                                     /* z */
        s = sgMathSqrtF(m[2][2] - m[0][0] - m[1][1] + 1.0f);
        q[2] = s * 0.5f;
        if (s != 0.0f) s = 0.5f / s;
        q[0] = (m[0][2] + m[2][0]) * s;
        q[1] = (m[1][2] + m[2][1]) * s;
        q[3] = (m[0][1] - m[1][0]) * s;
        break;
    }
}

/* the turn made of three: first around z by rot[2], then around y by rot[1], then around x by rot[0] */
// PC 0x00574860
void ktVu0RotQuatZYX(float *q, float *rot)
{
    float sx = sgMathSinF(rot[0] * 0.5f), cx = sgMathCosF(rot[0] * 0.5f);
    float sy = sgMathSinF(rot[1] * 0.5f), cy = sgMathCosF(rot[1] * 0.5f);
    float sz = sgMathSinF(rot[2] * 0.5f), cz = sgMathCosF(rot[2] * 0.5f);

    q[0] = cz * cy * sx + sz * sy * cx;
    q[1] = cz * sy * cx - sz * cy * sx;
    q[2] = sz * cy * cx + cz * sy * sx;
    q[3] = cz * cy * cx - sz * sy * sx;
}

// PC 0x00574960
void ktVu0RotQuatZXY(float *q, float *rot)
{
    float sx = sgMathSinF(rot[0] * 0.5f), cx = sgMathCosF(rot[0] * 0.5f);
    float sy = sgMathSinF(rot[1] * 0.5f), cy = sgMathCosF(rot[1] * 0.5f);
    float sz = sgMathSinF(rot[2] * 0.5f), cz = sgMathCosF(rot[2] * 0.5f);

    q[0] = cz * cy * sx + sz * sy * cx;
    q[1] = cz * sy * cx - sz * cy * sx;
    q[2] = sz * cy * cx - cz * sy * sx;
    q[3] = cz * cy * cx + sz * sy * sx;
}

/* between a (t = 0) and b (t = 1), at an even speed and the short way round */
// PC 0x00421d70
void ktVu0QuatSlerp(float *ab, float *a, float *b, float t)
{
    int flip;
    float omega, cosom, sinom, s0, s1;

    cosom = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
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

/* the same without choosing the short way */
// PC 0x00574a60
void ktVu0QuatSlerp2(float *ab, float *a, float *b, float t)
{
    float omega, cosom, sinom, s0, s1;

    cosom = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
    if (1.0f - cosom > 0.00001f) {
        omega = sgMathAcosF(cosom);
        sinom = sgMathSinF(omega);
        s0 = sgMathSinF((1.0f - t) * omega) / sinom;
        s1 = sgMathSinF(t * omega) / sinom;
    } else {
        s0 = 1.0f - t;
        s1 = t;
    }
    ab[0] = s0 * a[0] + s1 * b[0];
    ab[1] = s0 * a[1] + s1 * b[1];
    ab[2] = s0 * a[2] + s1 * b[2];
    ab[3] = s0 * a[3] + s1 * b[3];
}

/* a smooth curve from a to b; a_out and b_in give its direction */
// PC 0x00574bb0
void ktVu0QuatSquad(float *ab, float *a, float *a_out, float *b_in, float *b, float t)
{
    float outer[4], inner[4];
    ktVu0QuatSlerp2(outer, a, b, t);
    ktVu0QuatSlerp(inner, a_out, b_in, t);
    ktVu0QuatSlerp2(ab, outer, inner, 2.0f * t * (1.0f - t));
}

/* ---- a rotation and a movement together ---- */
// PC 0x00574c20
void ktVu0MatToQuatVector(sgQuatTrans *qt, float m[4][4])
{
    ktVu0MatToQuat(qt->q, m);
    sceVu0CopyVector(qt->t, m[3]);
}

/* ab = a * b: first b moves, then a */
// PC 0x00574c50
void ktVu0CompQuatVector(sgQuatTrans *ab, sgQuatTrans *a, sgQuatTrans *b)
{
    sgVec4 t;
    ktVu0ApplyQuat(t, a->q, b->t);
    sgVector3Add(ab->t, t, a->t);
    ktVu0MulQuat(ab->q, a->q, b->q);
}

/* turns v, then moves it v[3] times (so with v[3] = 0 it only turns). As the vector unit did it: the turned vector is fetched from the
   stack into a register (r), multiplied by one into the accumulator, and the movement times r[3] added. */
// PC 0x00574cb0
void ktVu0QuatVectorRotTrans(float *dst, sgQuatTrans *qt, float *v)
{
    sgVec4 tmp, r, t, acc;
    float one = 1.0f;

    ktVu0ApplyQuat(tmp, qt->q, v);
    KT_COPY(r, tmp);
    KT_COPY(t, qt->t);
    acc[0] = r[0] * one;
    acc[1] = r[1] * one;
    acc[2] = r[2] * one;
    r[0] = acc[0] + t[0] * r[3];
    r[1] = acc[1] + t[1] * r[3];
    r[2] = acc[2] + t[2] * r[3];
    KT_COPY(dst, r);
}

// PC 0x00574d30
void ktVu0InverseQuatVector(sgQuatTrans *dst, sgQuatTrans *src)
{
    sgVec4 t;

    dst->q[0] = -src->q[0];
    dst->q[1] = -src->q[1];
    dst->q[2] = -src->q[2];
    dst->q[3] = src->q[3];
    t[0] = -src->t[0];
    t[1] = -src->t[1];
    t[2] = -src->t[2];
    t[3] = src->t[3];
    ktVu0ApplyQuat(dst->t, dst->q, t);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
