/* sglib/math: numbers, vectors, matrices, quaternions. Everything in sglib and much of the game is built on this.
   The order below: numbers, random numbers, vectors (functions of sg_vector.c on the Xbox, and what stays inline), then the functions of the
   other .c files: matrices, quaternions.

   Conventions
   - A vector is float[4]: x, y, z, w. Functions named ...Vector3 calculate x, y, z and copy w from their (first) input (Cross writes 0);
     those with XYZ in the name, sgVector3Set and sgVector3Copy leave w as it is.
   - A matrix is float[4][4], stored as the game's PS2 library does: m[0], m[1], m[2] are the x, y, z axes, m[3] is the movement.
     A vector v becomes m[0]*v.x + m[1]*v.y + m[2]*v.z + m[3].
   - A quaternion is float[4]: x, y, z, w (w is the cosine of half the angle). (0, 0, 0, 1) turns nothing; it is sg_vector_unit_w.
   - Angles are radians. The first parameter is where the result goes; it may be the same as an input.
   - sgVec4 and sgMat4 are plain float arrays here, not aligned to 16 bytes as on the PC. The few structures and locals that are aligned say so
     themselves (docs/xbox/alignment.md). Parameters are `float *` and `float m[4][4]`. */
#ifndef SG_MATH_H
#define SG_MATH_H
#include "sh4.h"
#include "ktvu0.h"
#include "libvu0.h"

typedef float sgVec4[4];
typedef float sgMat4[4][4];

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
   The prototype has sgMathSinF, CosF, Atan2F, AcosF as functions of sg_math_custom.c; here, as on the PC, they are inline and use the processor's
   own instructions. The other names are ours. None is forced into the caller: left to itself the Xbox's compiler puts them in, or calls the one
   copy, where the program does (the PC's needs `__forceinline`; tried on the whole tree).
   sgMathSqrtF is what the game normally uses: 0 for anything not above 0. sgSqrt (sh4.h) is the bare square root inside it.
   XBOX: sgMathSqrtF is a plain inline function here, not forced into the caller as in the PC header: the Xbox program has a copy that
   stands alone at 0x11020 (after those of sine and cosine at 0x11000 and 0x11010, in front of libvu0.c's functions), and some functions
   call it. Left to itself this compiler makes the call in the same places: four more functions matched and none was lost. */
/* XBOX: sine and cosine are not `static` here, like sgMathSqrtF below: the Xbox program has one copy of each for all files, at 0x11000 and
   0x11010 in front of the first file's functions, and every file that does not put them into the caller calls that copy. The place lines
   of the three copies stand in pc/ps2_sys.c. */
__inline float sgMathSinF(float r) { float s; __asm { fld r } __asm { fsin } __asm { fstp s } return s; }
__inline float sgMathCosF(float r) { float c; __asm { fld r } __asm { fcos } __asm { fstp c } return c; }
static __inline float sgMathAtan2F(float y, float x) { float r; __asm { fld y } __asm { fld x } __asm { fpatan } __asm { fstp r } return r; }
static __inline float sgMathTanF(float r) { float t, one; __asm { fld r } __asm { fptan } __asm { fstp one } __asm { fstp t } return t; }   /* fptan also gives a 1 */
/* XBOX: the size of a number without its sign. Not static and not forced into the caller as in the PC header: the Xbox program has a copy that
   stands alone at 0x22360 (its place line is in sg_ik2bsolver.c), and 14 functions call it. Left to itself this compiler makes the call in
   most of the same places. Written with two returns: only so does the copy have the program's 27 bytes (`f >= 0.0f ? f : -f`, the PC's
   wording, gives 40), and only so can ktOBBIntersect get the program's order of instructions.
   MATCH: sgMathAbsFInline is the same but `static`, for the places where the Xbox program has the calculation in the caller: this compiler puts a
   static function in where it calls the copy of the other. The name is ours. */
__inline float sgMathAbsF(float f) { if (f >= 0.0f) return f; return -f; }
static __inline float sgMathAbsFInline(float f) { if (f >= 0.0f) return f; return -f; }
__inline float sgMathSqrtF(float f) { if (f > 0.0f) return sgSqrt(f); return 0.0f; }
static __inline float sgSquareSum2(float x, float y) { return x * x + y * y; }
static __inline float sgSquareSum3(float x, float y, float z) { return x * x + y * y + z * z; }
static __inline float sgMathAcosF(float c) { return sgMathAtan2F(sgMathSqrtF(1.0f - c * c), c); }
static __inline float sgMathAsinF(float s) { return sgMathAtan2F(s, sgMathSqrtF(1.0f - s * s)); }
static __inline float sgMathAtanV(float *v) { return sgMathAtan2F(v[0], v[2]); }        /* the direction of a vector, seen from above; the prototype's name */
static __inline float sgLength2(float x, float y) { return sgMathSqrtF(x * x + y * y); }

/* n / sqrt(d), one instruction (rsqrt) on the PS2.
   XBOX: one instruction here too: the processor's quick reciprocal root (rsqrtss), which is approximate (about 12 bits) and has no test for 0,
   where the PC version divides by an exact root and gives 0 for a d of 0 or below. Known from the copy that stands alone at 0x56dd0 (its
   place line is in en_collision.c) and from the callers: the game's code has rsqrtss at 16 places, each between these loads and this
   multiplication. Not static and not forced: left to itself the compiler calls the copy where the Xbox program does. Written as assembly
   because C has no word for the instruction, and the compiler's own _mm_rsqrt_ss gives other bytes: it sets up a frame aligned to 16 bytes
   and stores the whole register (tried in two wordings). */
__inline float sgMathDivSqrtF(float n, float d)
{
    float r;
    __asm { movss xmm0, n } __asm { movss xmm1, d } __asm { rsqrtss xmm1, xmm1 } __asm { mulss xmm0, xmm1 } __asm { movss r, xmm0 }
    return r;
}

/* A whole number as a float, by the processor's SSE instruction. The Xbox program has these instructions, with the number stored and read
   back around them, at more than 400 places; the name is ours (the PC version lets the compiler convert). It belongs beside ftoi in sh4.h. */
static __inline float itof(int i) { float f; __asm { mov eax, i } __asm { cvtsi2ss xmm0, eax } __asm { movss f, xmm0 } return f; }

/* XBOX: a float as a whole number of sixteenths, rounded as the processor is set (to the nearest): what the PS2's vector unit does in one
   instruction, ftoi4. The Xbox program multiplies by a 16.0 it has stored on the stack and converts with cvtss2si, at four places:
   MakeSortPacket (0x2ab46) and three in the enemies' code (0x86a48, 0x86b29 and EnemyGhostCommonSearchAppearPoint). The PC version writes
   (int)(f * 16.0f), which cuts off. The name is ours.
   MATCH: assembly, and no `return`: the result is what the last instruction leaves in eax, as in a small function written in assembly that
   this compiler lays into its caller (the developers' own ftoi in sh4.h is such a one). Other forms, each built on MakeSortPacket: plain C
   (113 bytes differ), the compiler's own _mm_cvtss_si32 and _mm_mul_ss (120), the same assembly with the result stored in a local and
   returned (74: it is stored and read back). */
static __inline int ftoi4(float f)
{
    float sixteen = 16.0f;
    __asm { movss xmm0, f } __asm { mulss xmm0, sixteen } __asm { cvtss2si eax, xmm0 }
}

static __inline int sgMathClampI(int i, int min, int max) { return i < min ? min : i > max ? max : i; }

/* keeps f between min and max.
   XBOX: with the processor's own maximum and minimum (maxss, minss), where the PC version compares and jumps. Seen in the callers: each stores
   max, min and f on the stack, loads f, runs `maxss xmm0, min` and `minss xmm0, max` on the stored values and stores the result before it is
   used (TurnToTarget, 0x4d570). That is how this compiler lays an inline function with `__asm` into its caller; neither plain C (`? :`, `if`)
   nor the compiler's own _mm_max_ss and _mm_min_ss gave these bytes (tried on eileen.c and eil_sub.c), so it is written as assembly, like
   sine and cosine above. With it the callers match (tools/xbox/match.py). The Xbox program has no
   copy of it that stands alone. If a caller shows compares after all, the PC's form (include/sg_math.h) is the twin to add. */
static __inline float sgMathClampF(float f, float min, float max)
{
    float r;
    __asm { movss xmm0, f } __asm { maxss xmm0, min } __asm { minss xmm0, max } __asm { movss r, xmm0 }
    return r;
}

/* ---------------------------------------------------------------- the random number
   The Xbox program has the prototype's generator (Mersenne Twister, mt_rand in sg_math_custom.c), and sgMathRandI is a function of that file.
   The PC version put the C library's rand() in their place. */
int sgMathRandI(void);                                          /* 0 to 0x7fffffff */
#ifdef __cplusplus
extern "C"
#endif
int __cdecl rand(void);         /* the C library's (0x178d86), as in <stdlib.h>: 0 to 0x7fff, which is 15 bits. 38 functions call it, at 71 places. It is
                                   another generator than sgMathRandI's, and the program has no srand: it starts from 1 every time */

/* ---------------------------------------------------------------- vectors: sg_vector.c
   On the Xbox these are functions of a file of their own, in this order, and nearly every user calls them. The PC version has most of them
   as inline functions of this header and no such file. Names: those of the PC header are kept; sgVectorSwap, sgVectorNeg, sgVector3Max and
   sgVectorFromS4, S12, S15 are ours, the PC version has nothing like them.
   A function ...3... calculates x, y, z and copies w from its (first) input; sgVector3Cross writes 0; sgVector3Copy and sgVector3AddXYZ
   leave w as it is. */
void sgVectorClear(float *v);
void sgVectorCopy(float *dst, float *src);
void sgVector3Copy(float *dst, float *src);
void sgVectorSwap(float *a, float *b);
void sgVectorNeg(float *dst, float *v);
void sgVector3Abs(float *dst, float *v);
void sgVector3Max(float *dst, float *a, float *b);
void sgVectorAdd(float *dst, float *a, float *b);
void sgVector3Add(float *dst, float *a, float *b);
void sgVector3AddXYZ(float *dst, float *a, float *b);
void sgVectorSub(float *dst, float *a, float *b);
void sgVector3Sub(float *dst, float *a, float *b);
void sgVectorMul(float *dst, float *a, float *b);
void sgVector3Mul(float *dst, float *a, float *b);
void sgVectorScale(float *dst, float *v, float s);
void sgVector3Scale(float *dst, float *v, float s);
void sgVector3Cross(float *dst, float *a, float *b);
float sgVectorLength(float *v);
float sgVector3Length(float *v);
void sgVectorNormalize(float *dst, float *src);                 /* a vector of length 0 stays 0 */
void sgVector3Normalize(float *dst, float *src);
float sgVector3NormalizeLen(float *dst, float *src);            /* sgVector3Normalize that returns the length too */
void sgVectorLerp(float *dst, float *a, float *b, float t);
void sgVector3Lerp(float *dst, float *a, float *b, float t);
void sgVectorFromS4(float *dst, short *src);                    /* four 16-bit numbers with 4, 12, 15 bits behind the point: animation data */
void sgVectorFromS12(float *dst, short *src);
void sgVectorFromS15(float *dst, short *src);
#define sgVector4Sub sgVectorSub                                /* the PC header's name for the form of sgVectorSub that is called */

/* The dot product of x, y, z is Sony's function on the Xbox (libvu0.c), a call. The PC version calculates it in place; where the Xbox program
   does that too, sgVector3DotInline is the PC's form. */
#define sgVector3Dot sceVu0InnerProduct

/* The same turned round in x, y, z is what sgQuatConjugate (sg_quat.c) does, and where the PC source has sgVector3Neg the Xbox program calls
   the function at sgQuatConjugate's place. Whether the Xbox source had a function of its own in sg_vector.c, which the linker made one with
   sgQuatConjugate, or used that name, cannot be told. */
#define sgVector3Neg sgQuatConjugate

/* The dot product of all four numbers. On the Xbox every user calls the function of four products at 0x27f50, which is sgQuatDot's place
   (sg_quat.c); the PC version calculates it in the caller. As with sgVector3Neg, whether the Xbox source had a function of its own that the
   linker made one with sgQuatDot, or used that name, cannot be told. No function of the tree has it in place any more. */
#define sgVectorDot sgQuatDot

/* MATCH: inline forms of functions that are calls on the Xbox, for the places where the Xbox program has the calculation in the caller and no
   call. They are the minority. The names with Inline are ours. */
static __inline void sgVectorCopyInline(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = src[3]; }
static __inline float sgVector3DotInline(float *a, float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
/* MATCH: the same with the products added from z to x. EnemyCalcLightColor and EnemyCalcVerticalVector, which ask whether a vector is as good as
   0 (v . v < EPSILON), have the Xbox program's instructions only so; with x first two instructions differ. Writing sgVector3DotInline itself
   this way gives the same two and loses no function of the tree (tools/xbox/match.py): the program cannot tell which of the two
   the others use. The order x, z, y gives the same bytes in both. The name is ours. */
static __inline float sgVector3DotZYX(float *a, float *b) { return a[2] * b[2] + a[1] * b[1] + a[0] * b[0]; }
static __inline void sgVector3AddXYZInline(float *dst, float *a, float *b) { dst[0] = a[0] + b[0]; dst[1] = a[1] + b[1]; dst[2] = a[2] + b[2]; }   /* EnemyClAddMoveDirect, collide_nearest_chara, EnemyClFreeFall, EnemyClLanding, move_line_target */
/* XBOX: the larger and the smaller of two with maxss and minss, as sgMathClampF above (EnemyPickgirlControlChase, EnemyBattleAddHPDT and
   EnemyCellControl match only so; no function was lost by it). The PC version compares: `a > b ? a : b`. */
static __inline float sgMathMaxF(float a, float b) { float r; __asm { movss xmm0, a } __asm { movss xmm1, b } __asm { maxss xmm0, xmm1 } __asm { movss r, xmm0 } return r; }
static __inline float sgMathMinF(float a, float b) { float r; __asm { movss xmm0, a } __asm { movss xmm1, b } __asm { minss xmm0, xmm1 } __asm { movss r, xmm0 } return r; }
__inline int sgMathIsZeroF(float f) { return f < 1.0f / 65536.0f; }                      /* also 1 for everything below 0: for lengths */
__inline int sgMathEqualF(float a, float b) { return sgMathAbsF(a - b) < 1.0f / 65536.0f; }
__inline int sgMathIsNearZeroF(float f) { return sgMathAbsF(f) < 1.0f / 65536.0f; }

__inline void sgVectorAbs(float *dst, float *v)
{
    dst[0] = sgMathAbsF(v[0]); dst[1] = sgMathAbsF(v[1]); dst[2] = sgMathAbsF(v[2]); dst[3] = sgMathAbsF(v[3]);
}

/* These are always put into the caller. That they stood in the same header, and their names, are ours. */
static __inline void sgVectorSet(float *dst, float x, float y, float z, float w) { dst[0] = x; dst[1] = y; dst[2] = z; dst[3] = w; }


static __inline void sgVector3Set(float *dst, float x, float y, float z) { dst[0] = x; dst[1] = y; dst[2] = z; }

/* MATCH: two ways to copy three numbers in the caller, where the Xbox program has no call of sgVector3Copy */
static __inline void sgVector3CopyXYZ(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; }
static __inline void sgVector3CopyW0(float *dst, float *src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = 0.0f; }

/* ---------------------------------------------------------------- sg_math_custom.c */

float sgMathAngleRegulateF(float a);                            /* the same angle between -pi and pi */
void sgMathAngleRegulateV(float *dst, float *src);              /* four at once */
void sgMathSrand(unsigned int seed);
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

/* On the PC these two are functions of sg_quat.c. The Xbox program has one function where sgVectorLerp and sgQuatLerp would be, and one for
   sgVectorCopy and sgQuatCopy, both among the functions of sg_vector.c; and sg_quat.c's own functions call the copy, which the compiler would
   not do if sgQuatCopy stood in that file. So here they are other names for the two of sg_vector.c. That the Xbox source did it so is a guess. */
#define sgQuatLerp sgVectorLerp
#define sgQuatCopy sgVectorCopy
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

void sgVu0SendMicroCode(void);                                  /* these two have no effect */
void sgVu0VoidMicroCode(void);
float sgVu0Atan(float *vec);                                    /* the direction of vec, seen from above: 0 along z, PI / 2 along x */
void sgVu0SinCos(float *vec, float a);                          /* the reverse: a vector of length 1 */
/* Stands somebody who is turned by q upright on a plane. He looks where he looked, laid down onto the plane. */
void sgVu0QuatAdjustToNormal(float *dst, float *q, float *normal);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
