/* sglib/math/sg_matrix.c: 4x4 matrices.
   The first seven functions are inline (vector unit code) in the prototype, so their names are ours. */
#include "sg_math.h"
#include "libvu0.h"

sgMat4 sg_matrix_zero = { 0 };                  /* Xbox: written with `= 0`: it stands in this file's own block of variables, not behind all files' */
sgMat4 sg_matrix_unit = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

// XBOX 0x00027ad0 PC 0x00421710
void sgMatrixCopy(float dst[4][4], float src[4][4]) { sceVu0CopyMatrix(dst, src); }
// XBOX 0x00027ae0 PC 0x00421720
void sgMatrixTranspose(float dst[4][4], float src[4][4]) { sceVu0TransposeMatrix(dst, src); }

/* dst = a * b: first b is applied, then a */
// XBOX 0x00027af0 PC 0x00421730
void sgMatrixMul(float dst[4][4], float a[4][4], float b[4][4]) { sceVu0MulMatrix(dst, a, b); }

/* all four components take part */
// XBOX 0x00027b00 PC 0x00421740
void sgMatrixMulVector(float *dst, float m[4][4], float *v) { sceVu0ApplyMatrix(dst, m, v); }

/* turns v, without moving it */
// XBOX 0x00027b10 PC 0x00421750
void sgMatrixRotVector3(float *dst, float m[4][4], float *v)
{
    sgVec4 t;

    sgVectorCopy(t, v);
    dst[0] = m[0][0] * t[0] + m[1][0] * t[1] + m[2][0] * t[2];
    dst[1] = m[0][1] * t[0] + m[1][1] * t[1] + m[2][1] * t[2];
    dst[2] = m[0][2] * t[0] + m[1][2] * t[1] + m[2][2] * t[2];
    dst[3] = v[3];
}

/* turns and moves v */
// XBOX 0x00027bd0 PC 0x004217b0
void sgMatrixRotTransVector3(float *dst, float m[4][4], float *v)
{
    sgVec4 t;

    t[0] = v[0]; t[1] = v[1]; t[2] = v[2];
    dst[0] = m[0][0] * t[0] + m[1][0] * t[1] + m[2][0] * t[2] + m[3][0];
    dst[1] = m[0][1] * t[0] + m[1][1] * t[1] + m[2][1] * t[2] + m[3][1];
    dst[2] = m[0][2] * t[0] + m[1][2] * t[1] + m[2][2] * t[2] + m[3][2];
    dst[3] = v[3];
}

/* turns, moves and projects v onto the screen: x, y, z are divided by w. With w (nearly) 0 the result is 0, 0, 0. */
// XBOX 0x00027c80 PC 0x00421820
void sgMatrixRotTransPers(float *dst, float m[4][4], float *v)
{
    sgVec4 t;

    t[0] = v[0]; t[1] = v[1]; t[2] = v[2];
    dst[0] = m[0][0] * t[0] + m[1][0] * t[1] + m[2][0] * t[2] + m[3][0];
    dst[1] = m[0][1] * t[0] + m[1][1] * t[1] + m[2][1] * t[2] + m[3][1];
    dst[2] = m[0][2] * t[0] + m[1][2] * t[1] + m[2][2] * t[2] + m[3][2];
    dst[3] = m[0][3] * t[0] + m[1][3] * t[1] + m[2][3] * t[2] + m[3][3];
    if (sgMathAbsF(dst[3]) > 1.52587891e-05f) {
        dst[0] /= dst[3];
        dst[1] /= dst[3];
        dst[2] /= dst[3];
    } else {
        dst[0] = 0.0f;
        dst[1] = 0.0f;
        dst[2] = 0.0f;
    }
}

// XBOX 0x00027db0 PC 0x004218f0
void sgMatrixInverse(float dst[4][4], float src[4][4]) { sceVu0InversMatrix(dst, src); }
// XBOX 0x00027dc0 PC 0x00421900
void sgMatrixFromEulerZYX(float dst[4][4], float *rot) { sceVu0RotMatrix(dst, sg_matrix_unit, rot); }

/* Multiplies the diagonal only: right for a matrix that does not turn. */
// XBOX 0x00027de0 PC 0x00421920
void sgMatrixScale3(float dst[4][4], float m[4][4], float *s)
{
    sgMatrixCopy(dst, m);
    dst[0][0] *= s[0];
    dst[1][1] *= s[1];
    dst[2][2] *= s[2];
}

// XBOX 0x00027e30 PC 0x00421960
void sgMatrixRotX(float dst[4][4], float src[4][4], float rx) { sceVu0RotMatrixX(dst, src, sgMathAngleRegulateF(rx)); }
// XBOX 0x00027e50 PC 0x00421980
void sgMatrixRotY(float dst[4][4], float src[4][4], float ry) { sceVu0RotMatrixY(dst, src, sgMathAngleRegulateF(ry)); }
// XBOX 0x00027e70 PC 0x004219a0
void sgMatrixRotZ(float dst[4][4], float src[4][4], float rz) { sceVu0RotMatrixZ(dst, src, sgMathAngleRegulateF(rz)); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
