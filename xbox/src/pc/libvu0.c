/* pc/libvu0.c: Sony's vector library "libvu0" as the Xbox program has it. On the PS2 most of its functions use vector unit 0; the names are Sony's, and so
   is the order of the functions here (the PC source's). How vectors and matrices are stored: include/sg_math.h.

   Against the PC version (src/pc/libvu0.c):
   - The PC has most functions twice, `..._sse` and `..._c`, and calls them through pointers that sceVu0InitPointers fills. The Xbox program has only the
     plain C versions and calls them directly. Taken out here: the 19 `_sse` functions, the 19 pointers, sceVu0InitPointers. What the PC source calls
     sceVu0X_c is sceVu0X here; whether Konami's Xbox source kept the `_c` is not known.
   - In the program the functions stand in another order than here: OuterProduct, InnerProduct, Normalize, InversMatrix, CopyMatrix, FTOI0Vector,
     ApplyMatrix, MulMatrix, TransposeMatrix, RotMatrixZ, X, Y, RotMatrix (0x11050 to 0x12254). Before them stand three functions of sg_math.h that
     were not put into their callers everywhere: sine at 0x11000, cosine at 0x11010, sgMathSqrtF at 0x11020.
   - CopyVector, AddVector, SubVector, MulVector and ScaleVector stand in the range of the vector functions (0x28440 to 0x287e0): their bytes are those of
     sgVectorCopy, sgVectorAdd and so on, and the Xbox program's linker made functions with equal bytes one. Which of the two names a caller used cannot
     be told from the program. sceVu0InnerProduct at 0x110c0 is the same for sgVector3Dot: 206 calls from 133 functions lead there
     (tools/xbox/calls.py --to 0x110c0; the functions counted by the places the judge gives).
   - Not in the Xbox program, so taken out here: DivVector (PC 0x00401d50), DivVectorXYZ (0x00401dc0), InterVector (0x00401e20), TransMatrix (0x00401fa0),
     InterVectorXYZ (0x00402350), ScaleVectorXYZ (0x004023d0). Nothing in xbox/src calls them, their bytes, built with the Xbox compiler, are nowhere in
     the program file, and no function between those of this file is unaccounted for. UnitMatrix has no copy of its own either: the compiler put it
     into the three RotMatrix functions.
   - `__declspec(align(16))` on the locals of ApplyMatrix and RotMatrixZ, X, Y is proven by the bytes (`and esp, -10h`); MulMatrix and
     TransposeMatrix have plain float arrays, as on the PC. */
#include "sg_math.h"
#include "libvu0.h"
#include "pc_settings.h"

/* XBOX: a unit matrix is the first of the game's variables (0x20ff10), behind the first set of the three numbers of sh4.h (0x20ff00) and in
   front of disc_error.c's set (0x20ff50). No instruction of the program names it (tools/xbox/refs.py). So it is the first file's that has the
   numbers: this one, or ps2_sys.c in front of it; that it is this file's is a guess. The game's last file, d3d_state_names.c, has the same
   matrix once more, as the PC's does. The name is ours. */
static float unit_matrix[4][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };

/* dst = m * v, all four components */
// XBOX 0x00011a50 PC 0x00401070
void sceVu0ApplyMatrix(float *dst, float m[4][4], float *v)
{
    __declspec(align(16)) sgVec4 t;

    t[0] = m[0][0] * v[0] + m[1][0] * v[1] + m[2][0] * v[2] + m[3][0] * v[3];
    t[1] = m[0][1] * v[0] + m[1][1] * v[1] + m[2][1] * v[2] + m[3][1] * v[3];
    t[2] = m[0][2] * v[0] + m[1][2] * v[1] + m[2][2] * v[2] + m[3][2] * v[3];
    t[3] = m[0][3] * v[0] + m[1][3] * v[1] + m[2][3] * v[2] + m[3][3] * v[3];
    sceVu0CopyVector(dst, t);
}

/* dst = a * b: each column vector of b goes through a. */
// XBOX 0x00011b50 PC 0x00401220
void sceVu0MulMatrix(float dst[4][4], float a[4][4], float b[4][4])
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

/* dst = a x b (x, y, z); dst[3] becomes 0. dst must not be one of the inputs. */
// XBOX 0x00011050 PC 0x00401570
void sceVu0OuterProduct(float *dst, float *a, float *b)
{
    dst[0] = a[1] * b[2] - a[2] * b[1];
    dst[1] = a[2] * b[0] - a[0] * b[2];
    dst[2] = a[0] * b[1] - a[1] * b[0];
    dst[3] = 0.0f;
}

// XBOX 0x000110c0 PC 0x0041abc0
float sceVu0InnerProduct(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/* dst = v at length 1; w becomes 0. A vector of length 0 stays 0 */
// XBOX 0x000110e0 PC 0x00401650
void sceVu0Normalize(float *dst, float *v)
{
    float len = sgMathSqrtF(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);       /* written out: with sgSquareSum3, as the PC source has it, two products come out the other way round */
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

// XBOX 0x00011f30 PC 0x00401760
void sceVu0TransposeMatrix(float dst[4][4], float src[4][4])
{
    float t[4][4];

    t[0][0] = src[0][0]; t[0][1] = src[1][0]; t[0][2] = src[2][0]; t[0][3] = src[3][0];
    t[1][0] = src[0][1]; t[1][1] = src[1][1]; t[1][2] = src[2][1]; t[1][3] = src[3][1];
    t[2][0] = src[0][2]; t[2][1] = src[1][2]; t[2][2] = src[2][2]; t[2][3] = src[3][2];
    t[3][0] = src[0][3]; t[3][1] = src[1][3]; t[3][2] = src[2][3]; t[3][3] = src[3][3];
    sceVu0CopyMatrix(dst, t);
}

/* dst = the inverse of src, by Cramer's rule: each number of the result is a small determinant. The fourth
   numbers of the first three rows of src count as 0. */
// XBOX 0x000111a0 PC 0x004017f0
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
    m[12] = m[13] = m[14] = 0.0f;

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

// XBOX 0x000285f0 PC 0x0041ab40
void sceVu0AddVector(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3] + b[3];
}

/* dst = a - b */
// XBOX 0x000286c0 PC 0x00401ec0
void sceVu0SubVector(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3] - b[3];
}

// XBOX 0x00028750 PC 0x00401f10
void sceVu0MulVector(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3] * b[3];
}

// XBOX 0x000287e0 PC 0x0041b560
void sceVu0ScaleVector(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3] * s;
}

// XBOX 0x00028440 PC 0x00421a10
void sceVu0CopyVector(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }

// XBOX 0x000119b0 PC 0x00402060
void sceVu0CopyMatrix(float dst[4][4], float src[4][4])
{
    dst[0][0] = src[0][0]; dst[0][1] = src[0][1]; dst[0][2] = src[0][2]; dst[0][3] = src[0][3];
    dst[1][0] = src[1][0]; dst[1][1] = src[1][1]; dst[1][2] = src[1][2]; dst[1][3] = src[1][3];
    dst[2][0] = src[2][0]; dst[2][1] = src[2][1]; dst[2][2] = src[2][2]; dst[2][3] = src[2][3];
    dst[3][0] = src[3][0]; dst[3][1] = src[3][1]; dst[3][2] = src[3][2]; dst[3][3] = src[3][3];
}

/* STAND-IN: the next function, and sceVu0ITOF4Vector and sceVu0DropShadowMatrix further down, are not in the Xbox program (nor in the PC's): nothing
   calls them, and they have no place line. They are written because the Xbox program too has their three numbers, 16, 1/16 and -1 (0x1fcab0 to
   0x1fcab8), in Sony's order of the three functions, right behind this file's 1.0 (0x1fcaac) and in front of 30.0 (0x1fcabc), which
   d3d_device.c reads first (0x12540). The first functions of the program that read them stand far behind this file (-1 at 0x14926, 1/16 at
   0x28cc2, 16 at 0x2ab4a), so code that the linker dropped mentioned them before those. That it was these three functions is a likely guess: a
   dropped function of disc_error.c or place_mark.c, which lie between this file and d3d_device.c, could have held the numbers as well
   (docs/stand-ins.md has the PC's side). */

/* whole numbers with four bits behind the point (sixteenths), as the PS2's graphics chip takes its coordinates */
void sceVu0FTOI4Vector(int *dst, float *src)
{
    dst[0] = (int)(src[0] * 16.0f);
    dst[1] = (int)(src[1] * 16.0f);
    dst[2] = (int)(src[2] * 16.0f);
    dst[3] = (int)(src[3] * 16.0f);
}

/* whole numbers, cut off toward 0 */
// XBOX 0x00011a20 PC 0x004020d0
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

/* On the Xbox it exists only inside the three functions below (PC 0x00402140): the program has no copy that stands alone. `static __inline` is our
   form for that. The PC source has it as an ordinary function; whether the Xbox source had it so too, and the linker dropped the copy that
   nothing calls, cannot be told from the program. */
static __inline void sceVu0UnitMatrix(float dst[4][4])
{
    dst[0][0] = 1.0f; dst[0][1] = 0.0f; dst[0][2] = 0.0f; dst[0][3] = 0.0f;
    dst[1][0] = 0.0f; dst[1][1] = 1.0f; dst[1][2] = 0.0f; dst[1][3] = 0.0f;
    dst[2][0] = 0.0f; dst[2][1] = 0.0f; dst[2][2] = 1.0f; dst[2][3] = 0.0f;
    dst[3][0] = 0.0f; dst[3][1] = 0.0f; dst[3][2] = 0.0f; dst[3][3] = 1.0f;
}

/* dst = m, then turned around the z axis; the next two do the same for x and y */
// XBOX 0x00012000 PC 0x00402180
void sceVu0RotMatrixZ(float dst[4][4], float m[4][4], float rz)
{
    __declspec(align(16)) sgMat4 r;

    sceVu0UnitMatrix(r);
    r[0][0] = r[1][1] = sgMathCosF(rz);
    r[0][1] = sgMathSinF(rz);
    r[1][0] = -r[0][1];
    sceVu0MulMatrix(dst, r, m);
}

// XBOX 0x000120b0 PC 0x004021f0
void sceVu0RotMatrixX(float dst[4][4], float m[4][4], float rx)
{
    __declspec(align(16)) sgMat4 r;

    sceVu0UnitMatrix(r);
    r[1][1] = r[2][2] = sgMathCosF(rx);
    r[1][2] = sgMathSinF(rx);
    r[2][1] = -r[1][2];
    sceVu0MulMatrix(dst, r, m);
}

// XBOX 0x00012160 PC 0x00402260
void sceVu0RotMatrixY(float dst[4][4], float m[4][4], float ry)
{
    __declspec(align(16)) sgMat4 r;

    sceVu0UnitMatrix(r);
    r[0][0] = r[2][2] = sgMathCosF(ry);
    r[0][2] = -sgMathSinF(ry);
    r[2][0] = -r[0][2];
    sceVu0MulMatrix(dst, r, m);
}

/* dst = m, turned around z, then y, then x */
// XBOX 0x00012220 PC 0x004022d0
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

/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
