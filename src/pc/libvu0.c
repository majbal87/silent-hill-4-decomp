/* pc/libvu0.c: Sony's vector library "libvu0", remade for the PC. On the PS2 most of its functions use vector unit 0; the names are Sony's, and so is
   the order of the functions. How vectors and matrices are stored: include/sg_math.h.

   Most functions exist twice: `..._sse` for processors with SSE and `..._c` for the others. The game calls them through the pointers below;
   sceVu0InitPointers chooses. SSE versions with `movaps` need vectors aligned to 16 bytes. Eight of the nineteen pointers are never used:
   MulVector, ScaleVector, ScaleVectorXYZ, DivVector, DivVectorXYZ, InterVector, InterVectorXYZ and TransMatrix.

   The two versions do not always do the same:
   - sceVu0Normalize: SSE uses the processor's quick estimate of 1 / square root (about 12 bits right). It makes four NaNs of a vector of length 0
     (0 times infinity), which stays 0 in plain C.
   - sceVu0Normalize, sceVu0OuterProduct and sceVu0TransMatrix: SSE overwrites the w of its input with 0.
   - sceVu0OuterProduct: dst may be the same as an input only with SSE.
   - BUG (original): sceVu0InterVector and sceVu0InterVectorXYZ. Sony's give a * t + b * (1 - t), and so does plain C; SSE gives a + (b - a) * t, so a
     and b change places. Without effect, as nothing calls them.
   - BUG (original): sceVu0TransMatrix. Sony's adds the movement to m[3], and so does SSE; plain C adds it to what is already in dst[3], which is the
     same only when dst is m. Without effect too. */
#include "sg_math.h"
#include "libvu0.h"
#include "pc_settings.h"

void (*pfn_sceVu0MulVector)(float *dst, float *a, float *b);
void (*pfn_sceVu0ApplyMatrix)(float *dst, float m[4][4], float *v);
void (*pfn_sceVu0TransMatrix)(float dst[4][4], float m[4][4], float *trans);
void (*pfn_sceVu0InterVectorXYZ)(float *dst, float *a, float *b, float t);
void (*pfn_sceVu0DivVector)(float *dst, float *v, float d);
void (*pfn_sceVu0CopyMatrix)(float dst[4][4], float src[4][4]);
void (*pfn_sceVu0CopyVector)(float *dst, float *src);
void (*pfn_sceVu0UnitMatrix)(float dst[4][4]);
void (*pfn_sceVu0Normalize)(float *dst, float *v);
void (*pfn_sceVu0ScaleVector)(float *dst, float *v, float s);
void (*pfn_sceVu0AddVector)(float *dst, float *a, float *b);
void (*pfn_sceVu0SubVector)(float *dst, float *a, float *b);
void (*pfn_sceVu0ScaleVectorXYZ)(float *dst, float *v, float s);
void (*pfn_sceVu0InterVector)(float *dst, float *a, float *b, float t);
void (*pfn_sceVu0OuterProduct)(float *dst, float *a, float *b);
float (*pfn_sceVu0InnerProduct)(float *a, float *b);
void (*pfn_sceVu0MulMatrix)(float dst[4][4], float a[4][4], float b[4][4]);
void (*pfn_sceVu0DivVectorXYZ)(float *dst, float *v, float d);
void (*pfn_sceVu0TransposeMatrix)(float dst[4][4], float src[4][4]);

/* dst = m * v, all four components */
// PC 0x00401020
void sceVu0ApplyMatrix_sse(float *dst, float m[4][4], float *v)
{
    __asm {
        mov     eax, v
        movups  xmm2, [eax]
        mov     eax, m
        movaps  xmm1, xmm2
        shufps  xmm2, xmm2, 0x00
        mulps   xmm2, [eax]
        movaps  xmm3, xmm1
        shufps  xmm1, xmm1, 0x55
        mulps   xmm1, [eax + 0x10]
        movaps  xmm4, xmm3
        shufps  xmm3, xmm3, 0xaa
        mulps   xmm3, [eax + 0x20]
        shufps  xmm4, xmm4, 0xff
        mulps   xmm4, [eax + 0x30]
        mov     eax, dst
        addps   xmm2, xmm1
        addps   xmm2, xmm3
        addps   xmm2, xmm4
        movups  [eax], xmm2
    }
}

// PC 0x00401070
void sceVu0ApplyMatrix_c(float *dst, float m[4][4], float *v)
{
    sgVec4 t;

    t[0] = m[0][0] * v[0] + m[1][0] * v[1] + m[2][0] * v[2] + m[3][0] * v[3];
    t[1] = m[0][1] * v[0] + m[1][1] * v[1] + m[2][1] * v[2] + m[3][1] * v[3];
    t[2] = m[0][2] * v[0] + m[1][2] * v[1] + m[2][2] * v[2] + m[3][2] * v[3];
    t[3] = m[0][3] * v[0] + m[1][3] * v[1] + m[2][3] * v[2] + m[3][3] * v[3];
    sceVu0CopyVector(dst, t);
}

/* dst = a * b: each column vector of b goes through a. */
// PC 0x00401120
void sceVu0MulMatrix_sse(float dst[4][4], float a[4][4], float b[4][4])
{
    __asm {
        mov     eax, b
        mov     ecx, a

        movaps  xmm2, [eax]
        shufps  xmm2, xmm2, 0x00
        mulps   xmm2, [ecx]
        movaps  xmm1, [eax]
        shufps  xmm1, xmm1, 0x55
        mulps   xmm1, [ecx + 0x10]
        movaps  xmm0, [eax]
        shufps  xmm0, xmm0, 0xaa
        mulps   xmm0, [ecx + 0x20]
        addps   xmm2, xmm1
        movaps  xmm1, [eax]
        shufps  xmm1, xmm1, 0xff
        mulps   xmm1, [ecx + 0x30]
        addps   xmm2, xmm0

        movaps  xmm3, [eax + 0x10]
        shufps  xmm3, xmm3, 0x00
        addps   xmm2, xmm1
        mulps   xmm3, [ecx]
        movaps  xmm1, [eax + 0x10]
        shufps  xmm1, xmm1, 0x55
        mulps   xmm1, [ecx + 0x10]
        movaps  xmm0, [eax + 0x10]
        shufps  xmm0, xmm0, 0xaa
        mulps   xmm0, [ecx + 0x20]
        addps   xmm3, xmm1
        movaps  xmm1, [eax + 0x10]
        shufps  xmm1, xmm1, 0xff
        mulps   xmm1, [ecx + 0x30]
        addps   xmm3, xmm0

        movaps  xmm4, [eax + 0x20]
        shufps  xmm4, xmm4, 0x00
        addps   xmm3, xmm1
        mulps   xmm4, [ecx]
        movaps  xmm1, [eax + 0x20]
        shufps  xmm1, xmm1, 0x55
        mulps   xmm1, [ecx + 0x10]
        movaps  xmm0, [eax + 0x20]
        shufps  xmm0, xmm0, 0xaa
        mulps   xmm0, [ecx + 0x20]
        addps   xmm4, xmm1
        movaps  xmm1, [eax + 0x20]
        shufps  xmm1, xmm1, 0xff
        mulps   xmm1, [ecx + 0x30]
        addps   xmm4, xmm0

        movaps  xmm5, [eax + 0x30]
        shufps  xmm5, xmm5, 0x00
        addps   xmm4, xmm1
        mulps   xmm5, [ecx]
        movaps  xmm1, [eax + 0x30]
        shufps  xmm1, xmm1, 0x55
        mulps   xmm1, [ecx + 0x10]
        movaps  xmm0, [eax + 0x30]
        shufps  xmm0, xmm0, 0xaa
        mulps   xmm0, [ecx + 0x20]
        addps   xmm5, xmm1
        movaps  xmm1, [eax + 0x30]
        shufps  xmm1, xmm1, 0xff
        mulps   xmm1, [ecx + 0x30]
        mov     ecx, dst
        addps   xmm5, xmm0
        addps   xmm5, xmm1

        movaps  [ecx], xmm2
        movaps  [ecx + 0x10], xmm3
        movaps  [ecx + 0x20], xmm4
        movaps  [ecx + 0x30], xmm5
    }
}

// PC 0x00401220
void sceVu0MulMatrix_c(float dst[4][4], float a[4][4], float b[4][4])
{
    float ma[4][4], mb[4][4];

    sceVu0CopyMatrix(ma, a);
    sceVu0CopyMatrix(mb, b);
    dst[0][0] = mb[0][0] * ma[0][0] + mb[0][1] * ma[1][0] + mb[0][2] * ma[2][0] + mb[0][3] * ma[3][0];
    dst[0][1] = mb[0][0] * ma[0][1] + mb[0][1] * ma[1][1] + mb[0][2] * ma[2][1] + mb[0][3] * ma[3][1];
    dst[0][2] = mb[0][0] * ma[0][2] + mb[0][1] * ma[1][2] + mb[0][2] * ma[2][2] + mb[0][3] * ma[3][2];
    dst[0][3] = mb[0][0] * ma[0][3] + mb[0][1] * ma[1][3] + mb[0][2] * ma[2][3] + mb[0][3] * ma[3][3];
    dst[1][0] = mb[1][0] * ma[0][0] + mb[1][1] * ma[1][0] + mb[1][2] * ma[2][0] + mb[1][3] * ma[3][0];
    dst[1][1] = mb[1][0] * ma[0][1] + mb[1][1] * ma[1][1] + mb[1][2] * ma[2][1] + mb[1][3] * ma[3][1];
    dst[1][2] = mb[1][0] * ma[0][2] + mb[1][1] * ma[1][2] + mb[1][2] * ma[2][2] + mb[1][3] * ma[3][2];
    dst[1][3] = mb[1][0] * ma[0][3] + mb[1][1] * ma[1][3] + mb[1][2] * ma[2][3] + mb[1][3] * ma[3][3];
    dst[2][0] = mb[2][0] * ma[0][0] + mb[2][1] * ma[1][0] + mb[2][2] * ma[2][0] + mb[2][3] * ma[3][0];
    dst[2][1] = mb[2][0] * ma[0][1] + mb[2][1] * ma[1][1] + mb[2][2] * ma[2][1] + mb[2][3] * ma[3][1];
    dst[2][2] = mb[2][0] * ma[0][2] + mb[2][1] * ma[1][2] + mb[2][2] * ma[2][2] + mb[2][3] * ma[3][2];
    dst[2][3] = mb[2][0] * ma[0][3] + mb[2][1] * ma[1][3] + mb[2][2] * ma[2][3] + mb[2][3] * ma[3][3];
    dst[3][0] = mb[3][0] * ma[0][0] + mb[3][1] * ma[1][0] + mb[3][2] * ma[2][0] + mb[3][3] * ma[3][0];
    dst[3][1] = mb[3][0] * ma[0][1] + mb[3][1] * ma[1][1] + mb[3][2] * ma[2][1] + mb[3][3] * ma[3][1];
    dst[3][2] = mb[3][0] * ma[0][2] + mb[3][1] * ma[1][2] + mb[3][2] * ma[2][2] + mb[3][3] * ma[3][2];
    dst[3][3] = mb[3][0] * ma[0][3] + mb[3][1] * ma[1][3] + mb[3][2] * ma[2][3] + mb[3][3] * ma[3][3];
}

/* dst = a x b (x, y, z). The SSE version writes 0 into the w of both inputs. */
// PC 0x00401520
void sceVu0OuterProduct_sse(float *dst, float *a, float *b)
{
    a[3] = 0.0f;
    b[3] = 0.0f;
    __asm {
        mov     ecx, a
        mov     edx, b
        movaps  xmm0, [ecx]
        movaps  xmm1, [edx]
        movaps  xmm2, xmm0
        movaps  xmm3, xmm1
        shufps  xmm0, xmm0, 0xc9    /* y z x w */
        shufps  xmm1, xmm1, 0xd2    /* z x y w */
        shufps  xmm2, xmm2, 0xd2
        shufps  xmm3, xmm3, 0xc9
        mulps   xmm0, xmm1
        mulps   xmm2, xmm3
        mov     ecx, dst
        subps   xmm0, xmm2
        movaps  [ecx], xmm0
    }
}

// PC 0x00401570
void sceVu0OuterProduct_c(float *dst, float *a, float *b)
{
    dst[0] = a[1] * b[2] - a[2] * b[1];
    dst[1] = a[2] * b[0] - a[0] * b[2];
    dst[2] = a[0] * b[1] - a[1] * b[0];
    dst[3] = 0.0f;
}

/* Returns a . b (x, y, z). movss and movhps load x into place 0 of the register and y, z into places 2 and 3; w is not read. */
// PC 0x004015c0
float sceVu0InnerProduct_sse(float *a, float *b)
{
    float r;

    __asm {
        mov     edx, a
        movss   xmm1, [edx]
        movhps  xmm1, [edx + 4]
        mov     edx, b
        movss   xmm2, [edx]
        movhps  xmm2, [edx + 4]
        mulps   xmm1, xmm2
        movaps  xmm0, xmm1
        shufps  xmm0, xmm0, 0x32
        addps   xmm1, xmm0
        shufps  xmm0, xmm0, 0x32
        addps   xmm1, xmm0
        movss   r, xmm1
    }
    return r;
}

// PC 0x0041abc0
float sceVu0InnerProduct_c(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/* dst = v at length 1; w becomes 0, in v too. If v has no length: four NaNs. */
// PC 0x00401600
void sceVu0Normalize_sse(float *dst, float *v)
{
    v[3] = 0.0f;
    __asm {
        mov     edx, v
        mov     ecx, dst
        movss   xmm1, [edx]
        movhps  xmm1, [edx + 4]
        movaps  xmm2, xmm1
        mulps   xmm1, xmm2
        movaps  xmm0, xmm1
        shufps  xmm0, xmm0, 0x32
        addps   xmm1, xmm0
        shufps  xmm0, xmm0, 0x32
        addps   xmm1, xmm0
        movaps  xmm2, [edx]
        rsqrtss xmm1, xmm1
        shufps  xmm1, xmm1, 0x00
        mulps   xmm1, xmm2
        movaps  [ecx], xmm1
    }
}

/* a vector of length 0 stays 0 */
// PC 0x00401650
void sceVu0Normalize_c(float *dst, float *v)
{
    float len = sgMathSqrtF(sgSquareSum3(v[0], v[1], v[2]));
    float inv;

    if (len <= 0.0f) inv = 0.0f; else inv = 1.0f / len;
    if (dst == v) {
        float t[4];
        t[0] = v[0] * inv;
        t[1] = v[1] * inv;
        t[2] = v[2] * inv;
        dst[0] = t[0];
        dst[1] = t[1];
        dst[2] = t[2];
        dst[3] = 0.0f;
    } else {
        dst[0] = v[0] * inv;
        dst[1] = v[1] * inv;
        dst[2] = v[2] * inv;
        dst[3] = 0.0f;
    }
}

// PC 0x00401710
void sceVu0TransposeMatrix_sse(float dst[4][4], float src[4][4])
{
    __asm {
        mov      ecx, src
        mov      eax, dst
        movaps   xmm0, [ecx]
        movaps   xmm2, [ecx + 0x10]
        movaps   xmm3, [ecx + 0x20]
        movaps   xmm5, [ecx + 0x30]
        movaps   xmm1, xmm0
        movaps   xmm4, xmm3
        unpcklps xmm0, xmm2
        unpckhps xmm1, xmm2
        unpcklps xmm3, xmm5
        unpckhps xmm4, xmm5
        movlps   [eax], xmm0
        movlps   [eax + 0x08], xmm3
        movhps   [eax + 0x10], xmm0
        movhps   [eax + 0x18], xmm3
        movlps   [eax + 0x20], xmm1
        movlps   [eax + 0x28], xmm4
        movhps   [eax + 0x30], xmm1
        movhps   [eax + 0x38], xmm4
    }
}

// PC 0x00401760
void sceVu0TransposeMatrix_c(float dst[4][4], float src[4][4])
{
    float t[4][4];

    t[0][0] = src[0][0]; t[0][1] = src[1][0]; t[0][2] = src[2][0]; t[0][3] = src[3][0];
    t[1][0] = src[0][1]; t[1][1] = src[1][1]; t[1][2] = src[2][1]; t[1][3] = src[3][1];
    t[2][0] = src[0][2]; t[2][1] = src[1][2]; t[2][2] = src[2][2]; t[2][3] = src[3][2];
    t[3][0] = src[0][3]; t[3][1] = src[1][3]; t[3][2] = src[2][3]; t[3][3] = src[3][3];
    sceVu0CopyMatrix(dst, t);
}

/* dst = the inverse of src, by Cramer's rule: each number of the result is a small determinant. There is no SSE version. The fourth
   numbers of the first three rows of src count as 0. */
// PC 0x004017f0
void sceVu0InversMatrix(float dst_[4][4], float src[4][4])
{
    float *dst = (float *)dst_, *mat = (float *)src;
    float tmp[12];                          /* products of two that are needed more than once */
    float m[16];                            /* src transposed */
    float det;
    int i;

    for (i = 0; i < 4; i++) {
        m[i] = mat[i * 4];
        m[i + 4] = mat[i * 4 + 1];
        m[i + 8] = mat[i * 4 + 2];
        m[i + 12] = mat[i * 4 + 3];
    }
    m[14] = 0.0f;
    m[13] = 0.0f;
    m[12] = 0.0f;

    tmp[0] = m[10] * m[15];
    tmp[1] = m[11] * m[14];
    tmp[2] = m[9] * m[15];
    tmp[3] = m[11] * m[13];
    tmp[4] = m[9] * m[14];
    tmp[5] = m[10] * m[13];
    tmp[6] = m[8] * m[15];
    tmp[7] = m[11] * m[12];
    tmp[8] = m[8] * m[14];
    tmp[9] = m[10] * m[12];
    tmp[10] = m[8] * m[13];
    tmp[11] = m[9] * m[12];
    dst[0] = tmp[0] * m[5] + tmp[3] * m[6] + tmp[4] * m[7];
    dst[0] -= tmp[1] * m[5] + tmp[2] * m[6] + tmp[5] * m[7];
    dst[1] = tmp[1] * m[4] + tmp[6] * m[6] + tmp[9] * m[7];
    dst[1] -= tmp[0] * m[4] + tmp[7] * m[6] + tmp[8] * m[7];
    dst[2] = tmp[2] * m[4] + tmp[7] * m[5] + tmp[10] * m[7];
    dst[2] -= tmp[3] * m[4] + tmp[6] * m[5] + tmp[11] * m[7];
    dst[3] = tmp[5] * m[4] + tmp[8] * m[5] + tmp[11] * m[6];
    dst[3] -= tmp[4] * m[4] + tmp[9] * m[5] + tmp[10] * m[6];
    dst[4] = tmp[1] * m[1] + tmp[2] * m[2] + tmp[5] * m[3];
    dst[4] -= tmp[0] * m[1] + tmp[3] * m[2] + tmp[4] * m[3];
    dst[5] = tmp[0] * m[0] + tmp[7] * m[2] + tmp[8] * m[3];
    dst[5] -= tmp[1] * m[0] + tmp[6] * m[2] + tmp[9] * m[3];
    dst[6] = tmp[3] * m[0] + tmp[6] * m[1] + tmp[11] * m[3];
    dst[6] -= tmp[2] * m[0] + tmp[7] * m[1] + tmp[10] * m[3];
    dst[7] = tmp[4] * m[0] + tmp[9] * m[1] + tmp[10] * m[2];
    dst[7] -= tmp[5] * m[0] + tmp[8] * m[1] + tmp[11] * m[2];

    tmp[0] = m[2] * m[7];
    tmp[1] = m[3] * m[6];
    tmp[2] = m[1] * m[7];
    tmp[3] = m[3] * m[5];
    tmp[4] = m[1] * m[6];
    tmp[5] = m[2] * m[5];
    tmp[6] = m[0] * m[7];
    tmp[7] = m[3] * m[4];
    tmp[8] = m[0] * m[6];
    tmp[9] = m[2] * m[4];
    tmp[10] = m[0] * m[5];
    tmp[11] = m[1] * m[4];
    dst[8] = tmp[0] * m[13] + tmp[3] * m[14] + tmp[4] * m[15];
    dst[8] -= tmp[1] * m[13] + tmp[2] * m[14] + tmp[5] * m[15];
    dst[9] = tmp[1] * m[12] + tmp[6] * m[14] + tmp[9] * m[15];
    dst[9] -= tmp[0] * m[12] + tmp[7] * m[14] + tmp[8] * m[15];
    dst[10] = tmp[2] * m[12] + tmp[7] * m[13] + tmp[10] * m[15];
    dst[10] -= tmp[3] * m[12] + tmp[6] * m[13] + tmp[11] * m[15];
    dst[11] = tmp[5] * m[12] + tmp[8] * m[13] + tmp[11] * m[14];
    dst[11] -= tmp[4] * m[12] + tmp[9] * m[13] + tmp[10] * m[14];
    dst[12] = tmp[2] * m[10] + tmp[5] * m[11] + tmp[1] * m[9];
    dst[12] -= tmp[4] * m[11] + tmp[0] * m[9] + tmp[3] * m[10];
    dst[13] = tmp[8] * m[11] + tmp[0] * m[8] + tmp[7] * m[10];
    dst[13] -= tmp[6] * m[10] + tmp[9] * m[11] + tmp[1] * m[8];
    dst[14] = tmp[6] * m[9] + tmp[11] * m[11] + tmp[3] * m[8];
    dst[14] -= tmp[10] * m[11] + tmp[2] * m[8] + tmp[7] * m[9];
    dst[15] = tmp[10] * m[10] + tmp[4] * m[8] + tmp[9] * m[9];
    dst[15] -= tmp[8] * m[9] + tmp[11] * m[10] + tmp[5] * m[8];

    det = m[0] * dst[0] + m[1] * dst[1] + m[2] * dst[2] + m[3] * dst[3];
    det = 1.0f / det;
    for (i = 0; i < 16; i++) dst[i] *= det;
}

/* dst = v / d */
// PC 0x00401d20
void sceVu0DivVector_sse(float *dst, float *v, float d)
{
    d = 1.0f / d;
    __asm {
        movss   xmm0, d
        shufps  xmm0, xmm0, 0x00
        mov     ecx, v
        movups  xmm1, [ecx]
        mulps   xmm0, xmm1
        mov     eax, dst
        movups  [eax], xmm0
    }
}

// PC 0x00401d50
void sceVu0DivVector_c(float *dst, float *v, float d)
{
    dst[0] = v[0] / d;
    dst[1] = v[1] / d;
    dst[2] = v[2] / d;
    dst[3] = v[3] / d;
}

/* dst[3] keeps its value */
// PC 0x00401d80
void sceVu0DivVectorXYZ_sse(float *dst, float *v, float d)
{
    d = 1.0f / d;
    __asm {
        movss   xmm0, d
        shufps  xmm0, xmm0, 0x00
        mov     edx, v
        movss   xmm1, [edx]
        movhps  xmm1, [edx + 4]
        mulps   xmm0, xmm1
        mov     eax, dst
        movss   [eax], xmm0
        movhps  [eax + 4], xmm0
    }
}

// PC 0x00401dc0
void sceVu0DivVectorXYZ_c(float *dst, float *v, float d)
{
    dst[0] = v[0] / d;
    dst[1] = v[1] / d;
    dst[2] = v[2] / d;
}

/* A point between a and b: a + (b - a) * t. BUG (original): a and b have changed places, see the C version. */
// PC 0x00401df0
void sceVu0InterVector_sse(float *dst, float *a, float *b, float t)
{
    __asm {
        movss   xmm0, t
        shufps  xmm0, xmm0, 0x00
        mov     ecx, a
        movups  xmm1, [ecx]
        mov     edx, b
        movups  xmm2, [edx]
        subps   xmm2, xmm1
        mulps   xmm0, xmm2
        addps   xmm0, xmm1
        mov     eax, dst
        movups  [eax], xmm0
    }
}

/* a * t + b * (1 - t), as Sony's */
// PC 0x00401e20
void sceVu0InterVector_c(float *dst, float *a, float *b, float t)
{
    float u = 1.0f - t;

    dst[0] = a[0] * t + b[0] * u;
    dst[1] = a[1] * t + b[1] * u;
    dst[2] = a[2] * t + b[2] * u;
    dst[3] = a[3] * t + b[3] * u;
}

// PC 0x00401e80
void sceVu0AddVector_sse(float *dst, float *a, float *b)
{
    __asm {
        mov     edx, a
        movups  xmm1, [edx]
        mov     ecx, b
        movups  xmm2, [ecx]
        addps   xmm1, xmm2
        mov     eax, dst
        movups  [eax], xmm1
    }
}

// PC 0x0041ab40
void sceVu0AddVector_c(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3] + b[3];
}

/* dst = a - b */
// PC 0x00401ea0
void sceVu0SubVector_sse(float *dst, float *a, float *b)
{
    __asm {
        mov     eax, dst
        mov     edx, a
        movups  xmm1, [edx]
        mov     ecx, b
        movups  xmm2, [ecx]
        subps   xmm1, xmm2
        movups  [eax], xmm1
    }
}

// PC 0x00401ec0
void sceVu0SubVector_c(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3] - b[3];
}

// PC 0x00401ef0
void sceVu0MulVector_sse(float *dst, float *a, float *b)
{
    __asm {
        mov     edx, a
        movups  xmm1, [edx]
        mov     ecx, b
        movups  xmm2, [ecx]
        mulps   xmm1, xmm2
        mov     eax, dst
        movups  [eax], xmm1
    }
}

// PC 0x00401f10
void sceVu0MulVector_c(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3] * b[3];
}

// PC 0x00401f40
void sceVu0ScaleVector_sse(float *dst, float *v, float s)
{
    __asm {
        movss   xmm0, s
        shufps  xmm0, xmm0, 0x00
        mov     ecx, v
        movups  xmm1, [ecx]
        mulps   xmm0, xmm1
        mov     eax, dst
        movups  [eax], xmm0
    }
}

// PC 0x0041b560
void sceVu0ScaleVector_c(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3] * s;
}

/* dst = m, moved by trans. Writes 0 into trans[3]. */
// PC 0x00401f60
void sceVu0TransMatrix_sse(float dst[4][4], float m[4][4], float *trans)
{
    trans[3] = 0.0f;
    __asm {
        mov     ecx, trans
        mov     edx, m
        movaps  xmm0, [ecx]
        movaps  xmm1, [edx]
        movaps  xmm2, [edx + 0x10]
        movaps  xmm3, [edx + 0x20]
        movaps  xmm4, [edx + 0x30]
        addps   xmm4, xmm0
        mov     ecx, dst
        movaps  [ecx], xmm1
        movaps  [ecx + 0x10], xmm2
        movaps  [ecx + 0x20], xmm3
        movaps  [ecx + 0x30], xmm4
    }
}

/* BUG (original): adds to dst[3] and does not read m[3], but for its w. Right only when dst is m. */
// PC 0x00401fa0
void sceVu0TransMatrix_c(float dst[4][4], float m[4][4], float *trans)
{
    dst[0][0] = m[0][0]; dst[0][1] = m[0][1]; dst[0][2] = m[0][2]; dst[0][3] = m[0][3];
    dst[1][0] = m[1][0]; dst[1][1] = m[1][1]; dst[1][2] = m[1][2]; dst[1][3] = m[1][3];
    dst[2][0] = m[2][0]; dst[2][1] = m[2][1]; dst[2][2] = m[2][2]; dst[2][3] = m[2][3];
    dst[3][0] += trans[0];
    dst[3][1] += trans[1];
    dst[3][2] += trans[2];
    dst[3][3] = m[3][3];
}

// PC 0x00402020
void sceVu0CopyVector_sse(float *dst, float *src)
{
    __asm {
        mov     ecx, src
        mov     edx, dst
        movaps  xmm0, [ecx]
        movaps  [edx], xmm0
    }
}

// PC 0x00421a10
void sceVu0CopyVector_c(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }

// PC 0x00402030
void sceVu0CopyMatrix_sse(float dst[4][4], float src[4][4])
{
    __asm {
        mov     ecx, src
        mov     edx, dst
        movaps  xmm0, [ecx]
        movaps  xmm1, [ecx + 0x10]
        movaps  xmm2, [ecx + 0x20]
        movaps  xmm3, [ecx + 0x30]
        movaps  [edx], xmm0
        movaps  [edx + 0x10], xmm1
        movaps  [edx + 0x20], xmm2
        movaps  [edx + 0x30], xmm3
    }
}

// PC 0x00402060
void sceVu0CopyMatrix_c(float dst[4][4], float src[4][4])
{
    dst[0][0] = src[0][0]; dst[0][1] = src[0][1]; dst[0][2] = src[0][2]; dst[0][3] = src[0][3];
    dst[1][0] = src[1][0]; dst[1][1] = src[1][1]; dst[1][2] = src[1][2]; dst[1][3] = src[1][3];
    dst[2][0] = src[2][0]; dst[2][1] = src[2][1]; dst[2][2] = src[2][2]; dst[2][3] = src[2][3];
    dst[3][0] = src[3][0]; dst[3][1] = src[3][1]; dst[3][2] = src[3][2]; dst[3][3] = src[3][3];
}

/* STAND-IN: the next function, and sceVu0ITOF4Vector and sceVu0DropShadowMatrix further down, are not in the PC program: nothing calls them. Only
   three numbers are left, 16, 1/16 and -1, which most likely were theirs (docs/stand-ins.md). */

/* whole numbers with four bits behind the point (sixteenths), as the PS2's graphics chip takes its coordinates */
void sceVu0FTOI4Vector(int *dst, float *src)
{
    dst[0] = (int)(src[0] * 16.0f);
    dst[1] = (int)(src[1] * 16.0f);
    dst[2] = (int)(src[2] * 16.0f);
    dst[3] = (int)(src[3] * 16.0f);
}

/* whole numbers, cut off toward 0 */
// PC 0x004020d0
void sceVu0FTOI0Vector(int *dst, float *src)
{
    dst[0] = (int)src[0];
    dst[1] = (int)src[1];
    dst[2] = (int)src[2];
    dst[3] = (int)src[3];
}

/* and back from sixteenths. STAND-IN: see sceVu0FTOI4Vector */
void sceVu0ITOF4Vector(float *dst, int *src)
{
    dst[0] = (float)src[0] * 0.0625f;
    dst[1] = (float)src[1] * 0.0625f;
    dst[2] = (float)src[2] * 0.0625f;
    dst[3] = (float)src[3] * 0.0625f;
}

static sgMat4 unit_matrix = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};

// PC 0x00402110
void sceVu0UnitMatrix_sse(float dst[4][4])
{
    __asm {
        lea     ecx, unit_matrix
        mov     edx, dst
        movaps  xmm0, [ecx]
        movaps  xmm1, [ecx + 0x10]
        movaps  xmm2, [ecx + 0x20]
        movaps  xmm3, [ecx + 0x30]
        movaps  [edx], xmm0
        movaps  [edx + 0x10], xmm1
        movaps  [edx + 0x20], xmm2
        movaps  [edx + 0x30], xmm3
    }
}

// PC 0x00402140
void sceVu0UnitMatrix_c(float dst[4][4])
{
    dst[0][0] = 1.0f; dst[0][1] = 0.0f; dst[0][2] = 0.0f; dst[0][3] = 0.0f;
    dst[1][0] = 0.0f; dst[1][1] = 1.0f; dst[1][2] = 0.0f; dst[1][3] = 0.0f;
    dst[2][0] = 0.0f; dst[2][1] = 0.0f; dst[2][2] = 1.0f; dst[2][3] = 0.0f;
    dst[3][0] = 0.0f; dst[3][1] = 0.0f; dst[3][2] = 0.0f; dst[3][3] = 1.0f;
}

/* dst = m, then turned around the z axis; the next two do the same for x and y */
// PC 0x00402180
void sceVu0RotMatrixZ(float dst[4][4], float m[4][4], float rz)
{
    sgMat4 r;

    sceVu0UnitMatrix(r);
    r[0][0] = r[1][1] = sgMathCosF(rz);
    r[0][1] = sgMathSinF(rz);
    r[1][0] = -r[0][1];
    sceVu0MulMatrix(dst, r, m);
}

// PC 0x004021f0
void sceVu0RotMatrixX(float dst[4][4], float m[4][4], float rx)
{
    sgMat4 r;

    sceVu0UnitMatrix(r);
    r[1][1] = r[2][2] = sgMathCosF(rx);
    r[1][2] = sgMathSinF(rx);
    r[2][1] = -r[1][2];
    sceVu0MulMatrix(dst, r, m);
}

// PC 0x00402260
void sceVu0RotMatrixY(float dst[4][4], float m[4][4], float ry)
{
    sgMat4 r;

    sceVu0UnitMatrix(r);
    r[0][0] = r[2][2] = sgMathCosF(ry);
    r[0][2] = -sgMathSinF(ry);
    r[2][0] = -r[0][2];
    sceVu0MulMatrix(dst, r, m);
}

/* dst = m, turned around z, then y, then x */
// PC 0x004022d0
void sceVu0RotMatrix(float dst[4][4], float m[4][4], float *rot)
{
    sceVu0RotMatrixZ(dst, m, rot[2]);
    sceVu0RotMatrixY(dst, dst, rot[1]);
    sceVu0RotMatrixX(dst, dst, rot[0]);
}

/* Sony's: the matrix that drops a point onto the plane a x + b y + c z = 1, away from a light at lp (mode not 0) or along the
   direction lp (mode 0). STAND-IN: see sceVu0FTOI4Vector. */
void sceVu0DropShadowMatrix(float m[4][4], float *lp, float a, float b, float c, int mode)
{
    if (mode) {
        float x = lp[0], y = lp[1], z = lp[2];
        float d = 1.0f - (a * x + b * y + c * z);

        m[0][0] = a * x + d; m[1][0] = b * x;     m[2][0] = c * x;     m[3][0] = -x;
        m[0][1] = a * y;     m[1][1] = b * y + d; m[2][1] = c * y;     m[3][1] = -y;
        m[0][2] = a * z;     m[1][2] = b * z;     m[2][2] = c * z + d; m[3][2] = -z;
        m[0][3] = a;         m[1][3] = b;         m[2][3] = c;         m[3][3] = d - 1.0f;
    } else {
        float p = lp[0], q = lp[1], r = lp[2];
        float n = a * p + b * q + c * r;
        float nr = -1.0f / n;

        m[0][0] = nr * (a * p - n); m[1][0] = nr * (b * p);     m[2][0] = nr * (c * p);     m[3][0] = nr * (-p);
        m[0][1] = nr * (a * q);     m[1][1] = nr * (b * q - n); m[2][1] = nr * (c * q);     m[3][1] = nr * (-q);
        m[0][2] = nr * (a * r);     m[1][2] = nr * (b * r);     m[2][2] = nr * (c * r - n); m[3][2] = nr * (-r);
        m[0][3] = 0.0f;             m[1][3] = 0.0f;             m[2][3] = 0.0f;             m[3][3] = nr * (-n);
    }
}

/* As sceVu0InterVector, with the same BUG (original) in this version; dst[3] keeps its value. */
// PC 0x00402310
void sceVu0InterVectorXYZ_sse(float *dst, float *a, float *b, float t)
{
    __asm {
        mov     ecx, a
        movss   xmm1, [ecx]
        movhps  xmm1, [ecx + 4]
        mov     edx, b
        movss   xmm2, [edx]
        movhps  xmm2, [edx + 4]
        subps   xmm2, xmm1
        movss   xmm0, t
        shufps  xmm0, xmm0, 0x00
        mulps   xmm0, xmm2
        addps   xmm0, xmm1
        mov     eax, dst
        movss   [eax], xmm0
        movhps  [eax + 4], xmm0
    }
}

// PC 0x00402350
void sceVu0InterVectorXYZ_c(float *dst, float *a, float *b, float t)
{
    float u = 1.0f - t;

    dst[0] = a[0] * t + b[0] * u;
    dst[1] = a[1] * t + b[1] * u;
    dst[2] = a[2] * t + b[2] * u;
}

/* dst[3] keeps its value */
// PC 0x004023a0
void sceVu0ScaleVectorXYZ_sse(float *dst, float *v, float s)
{
    __asm {
        movss   xmm0, s
        shufps  xmm0, xmm0, 0x00
        mov     edx, v
        movss   xmm1, [edx]
        movhps  xmm1, [edx + 4]
        mulps   xmm0, xmm1
        mov     eax, dst
        movss   [eax], xmm0
        movhps  [eax + 4], xmm0
    }
}

// PC 0x004023d0
void sceVu0ScaleVectorXYZ_c(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s;
}

/* Chooses between the two versions. WinMain calls it once, at the very start. */
// PC 0x00402400
void sceVu0InitPointers(void)
{
    if (cpu_has_sse) {
        pfn_sceVu0ApplyMatrix = sceVu0ApplyMatrix_sse;
        pfn_sceVu0MulMatrix = sceVu0MulMatrix_sse;
        pfn_sceVu0OuterProduct = sceVu0OuterProduct_sse;
        pfn_sceVu0Normalize = sceVu0Normalize_sse;
        pfn_sceVu0TransposeMatrix = sceVu0TransposeMatrix_sse;
        pfn_sceVu0CopyMatrix = sceVu0CopyMatrix_sse;
        pfn_sceVu0InnerProduct = sceVu0InnerProduct_sse;
        pfn_sceVu0AddVector = sceVu0AddVector_sse;
        pfn_sceVu0SubVector = sceVu0SubVector_sse;
        pfn_sceVu0MulVector = sceVu0MulVector_sse;
        pfn_sceVu0TransMatrix = sceVu0TransMatrix_sse;
        pfn_sceVu0CopyVector = sceVu0CopyVector_sse;
        pfn_sceVu0UnitMatrix = sceVu0UnitMatrix_sse;
        pfn_sceVu0InterVectorXYZ = sceVu0InterVectorXYZ_sse;
        pfn_sceVu0ScaleVectorXYZ = sceVu0ScaleVectorXYZ_sse;
        pfn_sceVu0DivVector = sceVu0DivVector_sse;
        pfn_sceVu0DivVectorXYZ = sceVu0DivVectorXYZ_sse;
        pfn_sceVu0InterVector = sceVu0InterVector_sse;
        pfn_sceVu0ScaleVector = sceVu0ScaleVector_sse;
    } else {
        pfn_sceVu0ApplyMatrix = sceVu0ApplyMatrix_c;
        pfn_sceVu0MulMatrix = sceVu0MulMatrix_c;
        pfn_sceVu0OuterProduct = sceVu0OuterProduct_c;
        pfn_sceVu0Normalize = sceVu0Normalize_c;
        pfn_sceVu0TransposeMatrix = sceVu0TransposeMatrix_c;
        pfn_sceVu0CopyMatrix = sceVu0CopyMatrix_c;
        pfn_sceVu0InnerProduct = sceVu0InnerProduct_c;
        pfn_sceVu0AddVector = sceVu0AddVector_c;
        pfn_sceVu0SubVector = sceVu0SubVector_c;
        pfn_sceVu0MulVector = sceVu0MulVector_c;
        pfn_sceVu0TransMatrix = sceVu0TransMatrix_c;
        pfn_sceVu0CopyVector = sceVu0CopyVector_c;
        pfn_sceVu0UnitMatrix = sceVu0UnitMatrix_c;
        pfn_sceVu0InterVectorXYZ = sceVu0InterVectorXYZ_c;
        pfn_sceVu0ScaleVectorXYZ = sceVu0ScaleVectorXYZ_c;
        pfn_sceVu0DivVector = sceVu0DivVector_c;
        pfn_sceVu0DivVectorXYZ = sceVu0DivVectorXYZ_c;
        pfn_sceVu0InterVector = sceVu0InterVector_c;
        pfn_sceVu0ScaleVector = sceVu0ScaleVector_c;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
