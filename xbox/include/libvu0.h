/* pc/libvu0.c: Sony's vector library (libvu0) as the Xbox version has it: plain C functions, called directly. (The PC version has each twice,
   with SSE and in plain C, and calls them through pointers that sceVu0InitPointers fills; the Xbox program has neither the SSE versions nor the
   pointers.) sg_matrix.c, the renderer of characters and the library "kt" use these; the game itself calls sg_math.h.
   The Xbox program's linker made functions with equal bytes one, and dropped those nothing calls. So CopyVector, AddVector, SubVector, MulVector
   and ScaleVector stand at the place of sg_math.h's sgVectorCopy, sgVectorAdd and so on, and
   several of the PC's are not in the program at all: libvu0.c says which. */
#ifndef LIBVU0_H
#define LIBVU0_H

void sceVu0ApplyMatrix(float *dst, float m[4][4], float *v);
void sceVu0MulMatrix(float dst[4][4], float a[4][4], float b[4][4]);
void sceVu0OuterProduct(float *dst, float *a, float *b);
float sceVu0InnerProduct(float *a, float *b);
void sceVu0Normalize(float *dst, float *v);
void sceVu0TransposeMatrix(float dst[4][4], float src[4][4]);
void sceVu0InversMatrix(float dst[4][4], float src[4][4]);
void sceVu0AddVector(float *dst, float *a, float *b);
void sceVu0SubVector(float *dst, float *a, float *b);
void sceVu0MulVector(float *dst, float *a, float *b);
void sceVu0ScaleVector(float *dst, float *v, float s);
void sceVu0CopyVector(float *dst, float *src);
void sceVu0CopyMatrix(float dst[4][4], float src[4][4]);
void sceVu0FTOI0Vector(int *dst, float *src);
void sceVu0RotMatrixZ(float dst[4][4], float m[4][4], float rz);
void sceVu0RotMatrixX(float dst[4][4], float m[4][4], float rx);
void sceVu0RotMatrixY(float dst[4][4], float m[4][4], float ry);
void sceVu0RotMatrix(float dst[4][4], float m[4][4], float *rot);                    /* z, then y, then x */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
