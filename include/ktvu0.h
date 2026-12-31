/* Konami's own library "kt", its quaternion part, as the PC version has it (src/pc/kt_vu0.c). The game calls them through
   sgQuat... and sgQuatTrans... in sg_math.h, which includes this file. The names are the developers'. */
#ifndef KTVU0_H
#define KTVU0_H

typedef struct { float q[4]; float t[4]; } sgQuatTrans;      /* a rotation and a movement; the developers' fields */

void ktVu0MulQuat(float *ab, float *a, float *b);
void ktVu0ApplyQuat(float *dst, float *q, float *v);
void ktVu0QuatNormalize(float *dst, float *src);
void ktVu0QuatToMat(float m[4][4], float *q);
void ktVu0MatToQuat(float *q, float m[4][4]);
void ktVu0RotQuatZYX(float *q, float *rot);
void ktVu0RotQuatZXY(float *q, float *rot);
void ktVu0QuatSquad(float *ab, float *a, float *a_out, float *b_in, float *b, float t);
void ktVu0MatToQuatVector(sgQuatTrans *qt, float m[4][4]);
void ktVu0CompQuatVector(sgQuatTrans *ab, sgQuatTrans *a, sgQuatTrans *b);
void ktVu0QuatVectorRotTrans(float *dst, sgQuatTrans *qt, float *v);
void ktVu0InverseQuatVector(sgQuatTrans *dst, sgQuatTrans *src);
void ktVu0QuatSlerp(float *dst, float *q0, float *q1, float t);     /* merged with sgQuatSlerp */
void ktVu0QuatSlerp2(float *dst, float *q0, float *q1, float t);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
