/* sglib/math/sg_quattrans.c: a rotation (quaternion) together with a movement. */
#include "sg_math.h"

// XBOX 0x00028380 PC 0x00421f00
void sgQuatTransFromMatrix(sgQuatTrans *qt, float m[4][4]) { ktVu0MatToQuatVector(qt, m); }

/* ab = a * b: first b, then a */
// XBOX 0x00028390 PC 0x00421f10
void sgQuatTransMul(sgQuatTrans *ab, sgQuatTrans *a, sgQuatTrans *b) { ktVu0CompQuatVector(ab, a, b); }

/* turns src and moves it by the movement times src's w */
// XBOX 0x000283a0 PC 0x00421f20
void sgQuatTransMulVector(float *dst, sgQuatTrans *qt, float *src) { ktVu0QuatVectorRotTrans(dst, qt, src); }

/* turns and moves src */
// XBOX 0x000283b0 PC 0x00421f30
void sgQuatTransRotTransVector3(float *dst, sgQuatTrans *qt, float *src)
{
    sgVec4 v;

    ktVu0ApplyQuat(v, qt->q, src);
    dst[0] = v[0] + qt->t[0];
    dst[1] = v[1] + qt->t[1];
    dst[2] = v[2] + qt->t[2];
    dst[3] = v[3];
}

// XBOX 0x00028410 PC 0x00421f80
void sgQuatTransInverse(sgQuatTrans *dst, sgQuatTrans *src) { ktVu0InverseQuatVector(dst, src); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
