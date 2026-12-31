/* src/pc/libvu0.c: Sony's vector library (libvu0) as the PC version has it. Most functions exist twice, with SSE and in plain C. sceVu0InitPointers fills
   the pointers below by cpu_has_sse, and the macros under them let the code call them by Sony's names. The two versions do not always do the same:
   see the top of libvu0.c. sg_matrix.c, the renderer of characters and the library "kt" use these; the game itself calls sg_math.h.
   ORDER: the pointers' names, with pfn_, are the developers'. */
#ifndef LIBVU0_H
#define LIBVU0_H

extern void (*pfn_sceVu0MulVector)(float *dst, float *a, float *b);                      /* nothing calls it */
extern void (*pfn_sceVu0ApplyMatrix)(float *dst, float m[4][4], float *v);
extern void (*pfn_sceVu0TransMatrix)(float dst[4][4], float m[4][4], float *trans);      /* nothing calls it */
extern void (*pfn_sceVu0InterVectorXYZ)(float *dst, float *a, float *b, float t);        /* nothing calls it */
extern void (*pfn_sceVu0DivVector)(float *dst, float *v, float d);                       /* nothing calls it */
extern void (*pfn_sceVu0CopyMatrix)(float dst[4][4], float src[4][4]);
extern void (*pfn_sceVu0CopyVector)(float *dst, float *src);
extern void (*pfn_sceVu0UnitMatrix)(float dst[4][4]);
extern void (*pfn_sceVu0Normalize)(float *dst, float *v);
extern void (*pfn_sceVu0ScaleVector)(float *dst, float *v, float s);                     /* nothing calls it */
extern void (*pfn_sceVu0AddVector)(float *dst, float *a, float *b);
extern void (*pfn_sceVu0SubVector)(float *dst, float *a, float *b);
extern void (*pfn_sceVu0ScaleVectorXYZ)(float *dst, float *v, float s);                  /* nothing calls it */
extern void (*pfn_sceVu0InterVector)(float *dst, float *a, float *b, float t);           /* nothing calls it */
extern void (*pfn_sceVu0OuterProduct)(float *dst, float *a, float *b);
extern float (*pfn_sceVu0InnerProduct)(float *a, float *b);
extern void (*pfn_sceVu0MulMatrix)(float dst[4][4], float a[4][4], float b[4][4]);
extern void (*pfn_sceVu0DivVectorXYZ)(float *dst, float *v, float d);                    /* nothing calls it */
extern void (*pfn_sceVu0TransposeMatrix)(float dst[4][4], float src[4][4]);

#define sceVu0MulVector pfn_sceVu0MulVector
#define sceVu0ApplyMatrix pfn_sceVu0ApplyMatrix
#define sceVu0TransMatrix pfn_sceVu0TransMatrix
#define sceVu0InterVectorXYZ pfn_sceVu0InterVectorXYZ
#define sceVu0DivVector pfn_sceVu0DivVector
#define sceVu0CopyMatrix pfn_sceVu0CopyMatrix
#define sceVu0CopyVector pfn_sceVu0CopyVector
#define sceVu0UnitMatrix pfn_sceVu0UnitMatrix
#define sceVu0Normalize pfn_sceVu0Normalize
#define sceVu0ScaleVector pfn_sceVu0ScaleVector
#define sceVu0AddVector pfn_sceVu0AddVector
#define sceVu0SubVector pfn_sceVu0SubVector
#define sceVu0ScaleVectorXYZ pfn_sceVu0ScaleVectorXYZ
#define sceVu0InterVector pfn_sceVu0InterVector
#define sceVu0OuterProduct pfn_sceVu0OuterProduct
#define sceVu0InnerProduct pfn_sceVu0InnerProduct
#define sceVu0MulMatrix pfn_sceVu0MulMatrix
#define sceVu0DivVectorXYZ pfn_sceVu0DivVectorXYZ
#define sceVu0TransposeMatrix pfn_sceVu0TransposeMatrix

void sceVu0InversMatrix(float dst[4][4], float src[4][4]);
void sceVu0RotMatrixZ(float dst[4][4], float m[4][4], float rz);
void sceVu0RotMatrixX(float dst[4][4], float m[4][4], float rx);
void sceVu0RotMatrixY(float dst[4][4], float m[4][4], float ry);
void sceVu0RotMatrix(float dst[4][4], float m[4][4], float *rot);                    /* z, then y, then x */
void sceVu0InitPointers(void);                          /* fills the pointers, SSE or C */
void sceVu0FTOI0Vector(int *dst, float *src);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
