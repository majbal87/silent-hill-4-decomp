/* sglib/math: numbers, vectors, matrices, quaternions. Everything in sglib and much of the game is built on this.
   The order below: numbers, random numbers, vectors (all inline), then the functions of the .c files: matrices, quaternions.

   Conventions
   - A vector is float[4]: x, y, z, w. Functions named ...Vector3 calculate x, y, z and copy w from their (first) input (Cross writes 0);
     those with XYZ in the name, sgVector3Set, sgVector3Copy and sgVector3AddTo leave w as it is.
   - A matrix is float[4][4], stored as the game's PS2 library does: m[0], m[1], m[2] are the x, y, z axes, m[3] is the movement.
     A vector v becomes m[0]*v.x + m[1]*v.y + m[2]*v.z + m[3].
   - A quaternion is float[4]: x, y, z, w (w is the cosine of half the angle). (0, 0, 0, 1) turns nothing; it is sg_vector_unit_w.
   - Angles are radians. The first parameter is where the result goes; it may be the same as an input.
   - The PC developers declared most vectors and matrices aligned to 16 bytes, for SSE: use sgVec4 and sgMat4 for variables. It shows in the
     machine code (`and esp, -10h`). Where a function lacks that line although it has a vector, theirs was a plain float[4].
     The compiler refuses aligned parameters, so parameters are `float *` and `float m[4][4]`. */
#ifndef SG_MATH_H
#define SG_MATH_H
#include "sh4.h"
#include "ktvu0.h"

typedef __declspec(align(16)) float sgVec4[4];
typedef __declspec(align(16)) float sgMat4[4][4];

/* numbers */
#define PI 3.1415927f
#define PI2 6.2831855f                                          /* a full turn */
#define RAD(deg) ((deg) * 3.1415927f / 180.0f)
#define COS15 0.9659258f
#define COS30 0.8660254f
#define COS45 0.70710677f
#define COS60 0.5f
#define COS75 0.25881904f
#define EPSILON (1.0f / 65536.0f)                               /* "as good as nothing" */
#define METER(m) ((m) / 0.005f)                                 /* lengths: one unit is 5 mm. The odd last digits (0.3 m is 60.000004) show the division */

/* beyond which sides of the view a point lies, as the PS2's vector unit gives it (sg_emrender_sub.c, model3_sub.c) */
#define CLIP_X_MAX 1
#define CLIP_X_MIN 2
#define CLIP_Y_MAX 4
#define CLIP_Y_MIN 8
#define CLIP_Z_MAX 0x10
#define CLIP_Z_MIN 0x20
#define CLIP_SIDES 0x3f                                         /* all of them */

/* sg_vector.c */
extern sgVec4 sg_vector_zero, sg_vector_unit_x, sg_vector_unit_y, sg_vector_unit_z, sg_vector_unit_w;
/* sg_matrix.c */
extern sgMat4 sg_matrix_zero, sg_matrix_unit;

/* ---------------------------------------------------------------- small functions the compiler puts straight into the caller
   The prototype has sgMathSinF, CosF, Atan2F, AcosF as functions of sg_math_custom.c; on the PC they are inline and use the processor's own
   instructions. The other names are ours, and so is `__forceinline` (without it the compiler makes a call where the game has none).
   sgMathSqrtF is what the game normally uses: 0 for anything not above 0. sgSqrt (sh4.h) is the bare square root inside it. */
static __inline float sgMathSinF(float r) { float s; __asm { fld r } __asm { fsin } __asm { fstp s } return s; }
static __inline float sgMathCosF(float r) { float c; __asm { fld r } __asm { fcos } __asm { fstp c } return c; }
static __inline float sgMathAtan2F(float y, float x) { float r; __asm { fld y } __asm { fld x } __asm { fpatan } __asm { fstp r } return r; }
static __inline float sgMathTanF(float r) { float t, one; __asm { fld r } __asm { fptan } __asm { fstp one } __asm { fstp t } return t; }   /* fptan also gives a 1 */
static __forceinline float sgMathAbsF(float f) { return f >= 0.0f ? f : -f; }
static __forceinline float sgMathSqrtF(float f) { if (f > 0.0f) return sgSqrt(f); return 0.0f; }
static __inline float sgSquareSum2(float x, float y) { return x * x + y * y; }
static __inline float sgSquareSum3(float x, float y, float z) { return x * x + y * y + z * z; }
static __inline float sgSquareSum4(float x, float y, float z, float w) { return x * x + y * y + z * z + w * w; }
static __forceinline float sgMathAcosF(float c) { return sgMathAtan2F(sgMathSqrtF(1.0f - c * c), c); }
static __forceinline float sgMathAsinF(float s) { return sgMathAtan2F(s, sgMathSqrtF(1.0f - s * s)); }
static __inline float sgMathAtanV(float *v) { return sgMathAtan2F(v[0], v[2]); }        /* the direction of a vector, seen from above; the prototype's name */
static __forceinline float sgLength2(float x, float y) { return sgMathSqrtF(x * x + y * y); }           /* forced: see FilterCameraMove_CameraSmooth */

/* n / sqrt(d), one instruction (rsqrt) on the PS2. The tests keep a d below 0 away, but not 0 itself. */
static __forceinline float sgMathDivSqrtF(float n, float d)
{
    if (d >= 0.0f) {
        float s = sgMathSqrtF(d);
        if (s >= 0.0f) return n / s;
    }
    return 0.0f;
}

static __inline int sgMathClampI(int i, int min, int max) { return i < min ? min : i > max ? max : i; }

/* keeps f between min and max. The copy the linker kept is proven in sg_camera.c */
__inline float sgMathClampF(float f, float min, float max)
{
    if (f < min) f = min;
    if (f > max) f = max;
    return f;
}

/* ---------------------------------------------------------------- the random number
   The C library's rand() gives 15 bits; the PC version stretches them: the same number again fills the high bits. The prototype has mt_rand
   (Mersenne Twister) and sgMathRandI as functions of sg_math_custom.c. That sgMathRandI is a macro here is ours: as a function it stays a call
   where the game has none (PhenomDollSub). phenom_shadow.c, partly built without optimization, shows the formula. */
#ifdef __cplusplus
extern "C"
#endif
int __cdecl rand(void);                                         /* as in <stdlib.h>, whose macros min and max would be in the way here */
static __forceinline unsigned int mt_rand(void) { unsigned int r = rand(); return r << 17 | r; }        /* 32 bits, sign included */
/* From 0 up. Careful with `% n`: if n can be divided by 3, the remainders 2, 5, 8 ... never come, and the others come more often: `% 3 == 0` is true in
   half of the cases. The sequence is the same after each start of the game, because nobody seeds rand(). */
#define sgMathRandI() ((int)(mt_rand() >> 1))

/* ---------------------------------------------------------------- vectors
   Inline functions without `static`: where the compiler does not put one into the caller, it makes a copy in that source file, and the
   linker keeps the first copy of the whole program. Those copies are proven in the file they came from (see the end of sg_ik2bsolver.c).
   sgVectorCopy and sgQuatCopy are one function in the program, because their bytes are the same. */
__inline void sgVectorCopy(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }

__inline void sgVectorAdd(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3] + b[3];
}

__inline void sgVector3Add(float *dst, float *a, float *b)
{
    dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; dst[3] = a[3];
}

__inline void sgVector3Sub(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3];
}

__inline void sgVectorScale(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3] * s;
}

__inline void sgVector3Scale(float *dst, float *v, float s)
{
    dst[0] = v[0] * s; dst[1] = v[1] * s; dst[2] = v[2] * s; dst[3] = v[3];
}

__inline void sgVector3Lerp(float *dst, float *a, float *b, float t)
{
    dst[0] = a[0] + (b[0] - a[0]) * t; dst[1] = a[1] + (b[1] - a[1]) * t; dst[2] = a[2] + (b[2] - a[2]) * t; dst[3] = a[3];
}

__inline void sgVector3Cross(float *dst, float *a, float *b)
{
    sgVec4 c;
    c[0] = a[1] * b[2] - a[2] * b[1];
    c[1] = a[2] * b[0] - a[0] * b[2];
    c[2] = a[0] * b[1] - a[1] * b[0];
    dst[0] = c[0]; dst[1] = c[1]; dst[2] = c[2]; dst[3] = 0.0f;
}

__inline float sgVector3Dot(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
__inline float sgVector3Length(float *v) { return sgMathSqrtF(sgVector3Dot(v, v)); }

/* a vector of length 0 stays 0 */
__inline void sgVector3Normalize(float *dst, float *src)
{
    float len = sgMathSqrtF(sgSquareSum3(src[0], src[1], src[2]));
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    dst[0] = src[0] * inv; dst[1] = src[1] * inv; dst[2] = src[2] * inv; dst[3] = src[3];
}

/* the same for all four numbers */
__inline void sgVectorNormalize(float *dst, float *src)
{
    float len = sgMathSqrtF(sgSquareSum4(src[0], src[1], src[2], src[3]));
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    dst[0] = src[0] * inv; dst[1] = src[1] * inv; dst[2] = src[2] * inv; dst[3] = src[3] * inv;
}

__inline float sgVectorLength(float *v) { return sgMathSqrtF(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]); }

/* sgVector3Normalize that returns the length too */
__inline float sgVector3NormalizeLen(float *dst, float *src)
{
    float len = sgMathSqrtF(sgSquareSum3(src[0], src[1], src[2]));
    float inv;
    if (len == 0.0f) inv = 0.0f; else inv = 1.0f / len;
    dst[0] = src[0] * inv; dst[1] = src[1] * inv; dst[2] = src[2] * inv; dst[3] = src[3];
    return len;
}

__inline void sgVector3Mul(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3];
}

__inline float sgMathMaxF(float a, float b) { return a > b ? a : b; }
__inline float sgMathMinF(float a, float b) { return a < b ? a : b; }
__inline int sgMathIsZeroF(float f) { return f < 1.0f / 65536.0f; }                      /* also 1 for everything below 0: for lengths */
__inline int sgMathEqualF(float a, float b) { return sgMathAbsF(a - b) < 1.0f / 65536.0f; }

__inline void sgVector3Abs(float *dst, float *v)
{
    dst[0] = sgMathAbsF(v[0]); dst[1] = sgMathAbsF(v[1]); dst[2] = sgMathAbsF(v[2]); dst[3] = v[3];
}

__inline int sgMathIsNearZeroF(float f) { return sgMathAbsF(f) < 1.0f / 65536.0f; }

__inline void sgVectorAbs(float *dst, float *v)
{
    dst[0] = sgMathAbsF(v[0]); dst[1] = sgMathAbsF(v[1]); dst[2] = sgMathAbsF(v[2]); dst[3] = sgMathAbsF(v[3]);
}

/* These are always put into the caller. That they stood in the same header, and their names, are ours. */
static __inline void sgVectorSet(float *dst, float x, float y, float z, float w) { dst[0] = x; dst[1] = y; dst[2] = z; dst[3] = w; }
static __inline void sgVectorClear(float *v) { v[0] = 0.0f; v[1] = 0.0f; v[2] = 0.0f; v[3] = 0.0f; }

static __inline void sgVectorSub(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3] - b[3];
}

/* MATCH: sgVectorSub without `static`, for the places where the game makes a call of it */
__inline void sgVector4Sub(float *dst, float *a, float *b)
{
    dst[0] = a[0] - b[0]; dst[1] = a[1] - b[1]; dst[2] = a[2] - b[2]; dst[3] = a[3] - b[3];
}

static __inline void sgVectorMul(float *dst, float *a, float *b)
{
    dst[0] = a[0] * b[0]; dst[1] = a[1] * b[1]; dst[2] = a[2] * b[2]; dst[3] = a[3] * b[3];
}

static __inline void sgVectorLerp(float *dst, float *a, float *b, float t)
{
    dst[0] = a[0] + (b[0] - a[0]) * t; dst[1] = a[1] + (b[1] - a[1]) * t; dst[2] = a[2] + (b[2] - a[2]) * t; dst[3] = a[3] + (b[3] - a[3]) * t;
}

static __inline float sgVectorDot(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3]; }

/* MATCH: sgVector3Dot with its result in a local: five functions of the enemies need it for the order of their factors (docs/stand-ins.md) */
static __inline float sgVector3DotLocal(float *a, float *b) { float d; d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; return d; }
static __inline void sgVector3Neg(float *dst, float *v) { dst[0] = -v[0]; dst[1] = -v[1]; dst[2] = -v[2]; dst[3] = v[3]; }
static __inline void sgVector3Set(float *dst, float x, float y, float z) { dst[0] = x; dst[1] = y; dst[2] = z; }

/* MATCH: two ways to copy three numbers, which give other code: read all, then write; and one after the other */
static __inline void sgVector3Copy(float *dst, float *src) { float x = src[0], y = src[1], z = src[2]; dst[0] = x; dst[1] = y; dst[2] = z; }
static __inline void sgVector3CopyXYZ(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; }
static __inline void sgVector3CopyW0(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = 0.0f; }
static __inline void sgVector3AddXYZ(float *dst, float *a, float *b) { dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; }
static __inline void sgVector3AddTo(float *dst, float *v) { dst[0] += v[0]; dst[1] += v[1]; dst[2] += v[2]; }

/* ---------------------------------------------------------------- sg_math_custom.c */

float sgMathAngleRegulateF(float a);                            /* the same angle between -pi and pi */
void sgMathAngleRegulateV(float *dst, float *src);              /* four at once */
void sgMathSrand(unsigned int seed);                            /* no effect on the PC */
float sgMathRandF(void);                                        /* at random, 0 to 0.99 */
float sgMathRandFs(void);                                       /* -0.99 to 0.99 */
float sgMathNoise1fSub(float limit, float rate);                /* a step from 0 to limit, more often a small one */
/* one step of a value that trembles around `normal`; *p_add is its speed */
float sgMathNoise1f(float *p_base, float *p_add, float normal, float limit, float rate, float t_rate, float a_rate);

/* ---------------------------------------------------------------- sg_matrix.c
   Rot: only turns, for directions; RotTrans: moves too, for places; Pers: divides by w too, which gives the place on the screen. */

void sgMatrixCopy(float dst[4][4], float src[4][4]);
void sgMatrixTranspose(float dst[4][4], float src[4][4]);
void sgMatrixMul(float dst[4][4], float a[4][4], float b[4][4]);
void sgMatrixMulVector(float *dst, float m[4][4], float *v);
void sgMatrixRotVector3(float *dst, float m[4][4], float *v);
void sgMatrixRotTransVector3(float *dst, float m[4][4], float *v);
void sgMatrixRotTransPers(float *dst, float m[4][4], float *v);
void sgMatrixInverse(float dst[4][4], float src[4][4]);
void sgMatrixFromEulerZYX(float dst[4][4], float *rot);         /* rot: x, y, z; turns about z first, then y, then x */
void sgMatrixScale3(float dst[4][4], float m[4][4], float *s);  /* right only for a matrix that does not turn */
void sgMatrixRotX(float dst[4][4], float src[4][4], float rx);
void sgMatrixRotY(float dst[4][4], float src[4][4], float ry);
void sgMatrixRotZ(float dst[4][4], float src[4][4], float rz);

/* ---------------------------------------------------------------- sg_quat.c */

void sgQuatLerp(float *dst, float *a, float *b, float t);
void sgQuatCopy(float *dst, float *src);
void sgQuatMul(float *ab, float *a, float *b);
void sgQuatConjugate(float *dst, float *src);
void sgQuatMulVector(float *dst, float *q, float *src);
void sgQuatMulMatrix(float dst[4][4], float *q, float src[4][4]);
void sgQuatNormalize(float *dst, float *src);
float sgQuatDot(float *a, float *b);
void sgQuatFromMatrix(float *q, float m[4][4]);
void sgMatrixFromQuat(float m[4][4], float *q);
void sgQuatFromAxisAngle(float *q, float *axis, float angle);
void sgQuatFromEulerZYX(float *q, float *rot);
void sgQuatFromEulerZXY(float *q, float *rot);
void sgQuatFromVertices(float *q, float *src, float *dst);
void sgQuatSlerp(float *ab, float *a, float *b, float t);
void sgQuatSquad(float *ab, float *a, float *a_out, float *b_in, float *b, float t);

/* ---------------------------------------------------------------- sg_quattrans.c: a rotation and a movement in one, as a bone has them */

void sgQuatTransFromMatrix(sgQuatTrans *qt, float m[4][4]);
void sgQuatTransMul(sgQuatTrans *ab, sgQuatTrans *a, sgQuatTrans *b);
void sgQuatTransMulVector(float *dst, sgQuatTrans *qt, float *src);
void sgQuatTransRotTransVector3(float *dst, sgQuatTrans *qt, float *src);
void sgQuatTransInverse(sgQuatTrans *dst, sgQuatTrans *src);

/* ---------------------------------------------------------------- sg_vu0_micro.c */

void sgVu0SendMicroCode(void);                                  /* these two do nothing on the PC */
void sgVu0VoidMicroCode(void);
float sgVu0Atan(float *vec);                                    /* the direction of vec, seen from above: 0 along z, PI / 2 along x */
void sgVu0SinCos(float *vec, float a);                          /* the reverse: a vector of length 1 */
/* Stands somebody who is turned by q upright on a plane. He looks where he looked, laid down onto the plane. */
void sgVu0QuatAdjustToNormal(float *dst, float *q, float *normal);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
