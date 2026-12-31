/* sglib/math/sg_vector.c: vectors of four floats (x, y, z, w).
   The Xbox program has this file's functions between those of sg_quattrans.c and sg_vu0_micro.c, and nearly every user calls them. The PC
   version has no such file: there most of them are inline functions of sg_math.h, and only the copies the compiler did not put into a caller
   are in the program. The order is the Xbox program's. Names: see sg_math.h. */
#include "sg_math.h"

sgVec4 sg_vector_zero = { 0 };                  /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c) */
sgVec4 sg_vector_unit_x = { 1.0f, 0.0f, 0.0f, 0.0f };
sgVec4 sg_vector_unit_y = { 0.0f, 1.0f, 0.0f, 0.0f };
sgVec4 sg_vector_unit_z = { 0.0f, 0.0f, 1.0f, 0.0f };
sgVec4 sg_vector_unit_w = { 0.0f, 0.0f, 0.0f, 1.0f };        /* also the quaternion that turns nothing */

// XBOX 0x00028420
void sgVectorClear(float *v) { v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; v[3] = 0.0f; }

/* sgQuatCopy (sg_quat.c) has the same bytes and is the same function in the program */
// XBOX 0x00028440
void sgVectorCopy(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }

/* x, y, z; all read before the first is written */
// XBOX 0x00028460
void sgVector3Copy(float *dst, float *src) { float x = src[0], y = src[1], z = src[2]; dst[0] = x; dst[1] = y; dst[2] = z; }

// XBOX 0x00028490
void sgVectorSwap(float *a, float *b)
{
    float t;
    t = a[0]; a[0] = b[0]; b[0] = t;
    t = a[1]; a[1] = b[1]; b[1] = t;
    t = a[2]; a[2] = b[2]; b[2] = t;
    t = a[3]; a[3] = b[3]; b[3] = t;
}

// XBOX 0x000284e0
void sgVectorNeg(float *dst, float *v) { dst[0] = -v[0]; dst[1] = -v[1]; dst[2] = -v[2]; dst[3] = -v[3]; }

// XBOX 0x00028520
void sgVector3Abs(float *dst, float *v)
{
    dst[0] = sgMathAbsF(v[0]); dst[1] = sgMathAbsF(v[1]); dst[2] = sgMathAbsF(v[2]); dst[3] = v[3];
}

/* the larger of each pair */
// XBOX 0x00028590
void sgVector3Max(float *dst, float *a, float *b)
{
    dst[0] = a[0] > b[0] ? a[0] : b[0]; dst[1] = a[1] > b[1] ? a[1] : b[1]; dst[2] = a[2] > b[2] ? a[2] : b[2]; dst[3] = a[3];
}

// XBOX 0x000285f0
void sgVectorAdd(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3] + b[3];
}

// XBOX 0x00028640
void sgVector3Add(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3];
}

// XBOX 0x00028680
void sgVector3AddXYZ(float *dst, float *a, float *b) { dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; }

// XBOX 0x000286c0
void sgVectorSub(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3] - b[3];
}

// XBOX 0x00028710
void sgVector3Sub(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3];
}

// XBOX 0x00028750
void sgVectorMul(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3] * b[3];
}

// XBOX 0x000287a0
void sgVector3Mul(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3];
}

// XBOX 0x000287e0
void sgVectorScale(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3] * s;
}

// XBOX 0x00028830
void sgVector3Scale(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3];
}

/* dst may be a or b */
// XBOX 0x00028870
void sgVector3Cross(float *dst, float *a, float *b)
{
    sgVec4 c;
    c[0] = a[1] * b[2] - a[2] * b[1];
    c[1] = a[2] * b[0] - a[0] * b[2];
    c[2] = a[0] * b[1] - a[1] * b[0];
    dst[0] = c[0]; dst[1] = c[1]; dst[2] = c[2]; dst[3] = 0.0f;
}

// XBOX 0x000288e0
float sgVectorLength(float *v) { return sgMathSqrtF(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]); }
// XBOX 0x00028960
float sgVector3Length(float *v) { return sgMathSqrtF(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

/* a vector of length 0 stays 0 */
// XBOX 0x000289d0
void sgVectorNormalize(float *dst, float *src)
{
    float len = sgVectorLength(src);
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    sgVectorScale(dst, src, inv);
}

// XBOX 0x00028a80
void sgVector3Normalize(float *dst, float *src)
{
    float len = sgVector3Length(src);
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    sgVector3Scale(dst, src, inv);
}

/* the same, and returns the length */
// XBOX 0x00028b20
float sgVector3NormalizeLen(float *dst, float *src)
{
    float len = sgVector3Length(src);
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    sgVector3Scale(dst, src, inv);
    return len;
}

/* between a (t = 0) and b (t = 1). sgQuatLerp (sg_quat.c) has the same bytes and is the same function in the program */
// XBOX 0x00028bd0
void sgVectorLerp(float *dst, float *a, float *b, float t)
{
    dst[0] = a[0] + (b[0] - a[0]) * t; dst[1] = a[1] + (b[1] - a[1]) * t; dst[2] = a[2] + (b[2] - a[2]) * t; dst[3] = a[3] + (b[3] - a[3]) * t;
}

// XBOX 0x00028c40
void sgVector3Lerp(float *dst, float *a, float *b, float t)
{
    dst[0] = a[0] + (b[0] - a[0]) * t; dst[1] = a[1] + (b[1] - a[1]) * t; dst[2] = a[2] + (b[2] - a[2]) * t; dst[3] = a[3];
}

/* Animation data keeps places and turns as 16-bit numbers; these make floats of four of them. */
// XBOX 0x00028ca0
void sgVectorFromS4(float *dst, short *src)
{
    dst[0] = itof(src[0]) * (1.0f / 16.0f); dst[1] = itof(src[1]) * (1.0f / 16.0f); dst[2] = itof(src[2]) * (1.0f / 16.0f); dst[3] = itof(src[3]) * (1.0f / 16.0f);
}

// XBOX 0x00028d50
void sgVectorFromS12(float *dst, short *src)
{
    dst[0] = itof(src[0]) * (1.0f / 4096.0f); dst[1] = itof(src[1]) * (1.0f / 4096.0f); dst[2] = itof(src[2]) * (1.0f / 4096.0f); dst[3] = itof(src[3]) * (1.0f / 4096.0f);
}

// XBOX 0x00028e00
void sgVectorFromS15(float *dst, short *src)
{
    dst[0] = itof(src[0]) * (1.0f / 32768.0f); dst[1] = itof(src[1]) * (1.0f / 32768.0f); dst[2] = itof(src[2]) * (1.0f / 32768.0f); dst[3] = itof(src[3]) * (1.0f / 32768.0f);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
