/* sglib/renderer/TErender/kt_vu0.c: Konami's library "kt": a matrix times a place (XYZ1) or a direction (XYZ0). In the prototype three small
   functions for vector unit 0 (these two and ktVu0FTOI4VectorXYZ, which nothing calls). On the PC the two are inline functions of a header
   (sg_renderer.h); on the Xbox they are real functions again, and stand here, between 3d.c and light.c.

   BUG (original): the last row of ktVu0ApplyMatrixXYZ1 adds m[3][2], where the PS2's code has m[3][3]. So the w it gives is wrong wherever
   the two differ. The function has two callers on the Xbox:
   - Model3BoxClip (model3_sub.c): no difference there. It hands over skeleton_matrices[0], which Model3UpdateMatrices multiplies out of a
     matrix whose fourth column is a copy of its third, so in every row the fourth number equals the third.
   - UpdateViewParams (light.c), for each light's place in the view (vpos): the w is wrong. MakeData (model3_vu1.c) copies vpos, w and all,
     into the data for drawing, and it goes to the vertex shaders with the light's place. They (pc/shaders/vs_skin1.h to vs_skin3.h) subtract
     that vector from the point's but use only x, y, z of the result: nothing reads the w. */
#include "sg_renderer.h"

/* MATCH: the result is built in a vector that lies at a multiple of 16 bytes: both functions set up their frame for that (and esp, -16), as few
   functions of the Xbox program do. */
// XBOX 0x0002c8a0 PC 0x00425ee0
void ktVu0ApplyMatrixXYZ1(float *dst, float m[4][4], float *v)
{
    __declspec(align(16)) sgVec4 t;

    t[0] = m[0][0] * v[0] + m[1][0] * v[1] + m[2][0] * v[2] + m[3][0];
    t[1] = m[0][1] * v[0] + m[1][1] * v[1] + m[2][1] * v[2] + m[3][1];
    t[2] = m[0][2] * v[0] + m[1][2] * v[1] + m[2][2] * v[2] + m[3][2];
    t[3] = m[0][3] * v[0] + m[1][3] * v[1] + m[2][3] * v[2] + m[3][2];
    sceVu0CopyVector(dst, t);
}

// XBOX 0x0002c990 PC 0x00425f80
void ktVu0ApplyMatrixXYZ0(float *dst, float m[4][4], float *v)
{
    __declspec(align(16)) sgVec4 t;

    t[0] = m[0][0] * v[0] + m[1][0] * v[1] + m[2][0] * v[2];
    t[1] = m[0][1] * v[0] + m[1][1] * v[1] + m[2][1] * v[2];
    t[2] = m[0][2] * v[0] + m[1][2] * v[1] + m[2][2] * v[2];
    t[3] = m[0][3] * v[0] + m[1][3] * v[1] + m[2][3] * v[2];
    sceVu0CopyVector(dst, t);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
