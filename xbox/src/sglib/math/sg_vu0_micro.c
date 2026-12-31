/* sglib/math/sg_vu0_micro.c: headings and one rotation, mostly for the enemies. On the PS2 these were small programs sent to vector unit 0; the Xbox
   has no such unit, and plain functions are left. */
#include "sg_math.h"

static int send_flag;                           /* set and cleared here, and read by nothing else */

/* On the PS2: sends the programs if they are not in the unit, and says that they have been overwritten. Without effect here. */
// XBOX 0x00028eb0 PC 0x00421f90
void sgVu0SendMicroCode(void) { if (!send_flag) send_flag = 1; }
// XBOX 0x00028ed0 PC 0x00421fb0
void sgVu0VoidMicroCode(void) { send_flag = 0; }

/* the heading of vec, seen from above: 0 along z, a quarter turn along x */
// XBOX 0x00028ee0 PC 0x00421fc0
float sgVu0Atan(float *vec) { return sgMathAtan2F(vec[0], vec[2]); }

/* the reverse: vec = (sin a, 0, cos a, 0) */
// XBOX 0x00028f10 PC 0x00421ff0
void sgVu0SinCos(float *vec, float a)
{
    vec[0] = sgMathSinF(a);
    vec[1] = 0.0f;
    vec[2] = sgMathCosF(a);
    vec[3] = 0.0f;
}

#define EPS 0.00001f

/* Stands somebody with the rotation src upright on a plane; dst is his new rotation. His y axis (down) then points straight into the plane, and he
   looks where he looked before, laid down onto the plane. Seen from above that can be another direction: on a slope of 30 degrees, somebody who
   looks 45 degrees to the side of it turns by 8. normal has the length 1; for a level floor it is (0, -1, 0).

   How: a half turn about the axis in the middle between the normal and straight up makes one into the other. After it the plane is level, and his
   heading can be measured. dst is a turn about y by that heading, and then the same half turn back.

   MATCH: the order of the statements and the three gotos are those of the PS2's program (docs/evidence.md). With `if (!small0) { } else if (small1)
   { copy b, return }` in their place 512 of the Xbox's 944 bytes differ. The variables are the PS2's registers, so each stands for several
   things one after the other.
   Other than the PC version: d gets a fourth number, so that it can be copied whole into a, and that number is the -1 the last line scales by. */
// XBOX 0x00028f50 PC 0x00422020
void sgVu0QuatAdjustToNormal(float *dst, float *src, float *normal)
{
    sgVec4 e, t, d, c, b, a;
    float inv, s, s1, acc, f;
    int minus, minus2, small0, small1;

    /* e: the axis of the half turn, the normal plus straight up. As a rotation the half turn is (axis, 0): a, and with the other sign d. Until it
       is known both are a half turn about z */
    sgVectorCopy(a, src);
    sgVectorCopy(c, normal);
    e[1] = c[1] - 1.0f;
    t[0] = c[0] * c[0]; t[2] = c[2] * c[2];
    d[0] = d[1] = d[3] = 0.0f;
    e[0] = c[0]; e[2] = c[2];
    d[2] = 1.0f;
    sgVectorCopy(c, a);
    t[1] = e[1] * e[1];
    sgVectorCopy(b, a);
    acc = t[0] + t[2];
    a[0] = a[1] = a[3] = 0.0f;
    a[2] = -1.0f;
    t[0] = acc + t[1];
    f = c[0] + 1.0f;                        /* c is src by now. Below 0 only if src is longer than 1, so minus is always 0 for a rotation */
    t[1] = sgMathAbsF(c[1]);
    s = t[0] - EPS;
    if (f < 0.0f) minus = 1; else minus = 0;
    s1 = t[1] - EPS;
    if (s < 0.0f) small0 = 1; else small0 = 0;
    if (s1 < 0.0f) small1 = 1; else small1 = 0;
    if (small0) goto vertical;

    /* the axis gets the length 1 */
    d[0] = -e[0]; d[1] = -e[1]; d[2] = -e[2];
    f = c[0] + 1.0f;                        /* the same again */
    inv = t[0] == 0.0f ? 0.0f : 1.0f / sgMathSqrtF(t[0]);
    if (f < 0.0f) minus = 1; else minus = 0;
    a[0] = e[0] * inv; a[1] = e[1] * inv; a[2] = e[2] * inv;
    d[0] = d[0] * inv; d[1] = d[1] * inv; d[2] = d[2] * inv;
    goto turn;

vertical:                                   /* the plane faces straight down, a ceiling: the half turn about z will do */
    if (small1) goto end;                   /* but if src has no y either, it is given back unchanged */

turn:
    /* s: the heading of src after the half turn */
    sgQuatMul(b, a, c);
    sgVectorCopy(a, b);
    c[0] = c[1] = c[3] = 0.0f; c[2] = 1.0f;
    sgQuatMulVector(b, a, c);
    sgVectorCopy(a, b);
    s = sgMathAtan2F(a[0], a[2]);
    b[0] = s;
    c[0] = s;

    /* c: a turn about y by s; b: then the half turn back */
    a[1] = 1.0f; a[0] = a[2] = a[3] = 0.0f;
    if (s < 0.0f) minus2 = 1; else minus2 = 0;
    sgQuatFromAxisAngle(b, a, s);
    sgVectorCopy(c, b);
    sgVectorCopy(a, d);
    sgQuatMul(b, a, c);

    d[3] = -1.0f;
    if (minus2 + minus & 2) {               /* both; never so for a rotation of length 1 */
end:
        sgVectorCopy(dst, b);
    } else {                                /* all signs turned round: the same rotation */
        sgVectorScale(dst, b, d[3]);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
