/* sh4/game/enemy/en_math.c: directions, angles, distances.
   Angles are about the y axis unless said otherwise: 0 is +z, a quarter turn is +x. The y axis points down. */
#include "enemy.h"

const float en_vector_unit_y_minus[4] = { 0.0f, -1.0f, 0.0f, 0.0f };
const float en_quat_rot_y_30[4] = { 0.0f, 0.25881904f, 0.0f, 0.9659258f };
const float en_quat_rot_y_60[4] = { 0.0f, 0.5f, 0.0f, 0.8660254f };
const float en_quat_rot_y_90[4] = { 0.0f, 0.70710677f, 0.0f, 0.70710677f };
const float en_quat_rot_y_150[4] = { 0.0f, 0.9659258f, 0.0f, 0.25881904f };
const float en_quat_rot_y_270[4] = { 0.0f, -0.70710677f, 0.0f, 0.70710677f };
const float en_quat_rot_y_300[4] = { 0.0f, -0.5f, 0.0f, 0.8660254f };
const float en_quat_rot_y_330[4] = { 0.0f, -0.25881904f, 0.0f, 0.9659258f };
const float en_quat_rot_x_45[4] = { 0.38268343f, 0.0f, 0.0f, 0.9238795f };
const float en_quat_rot_x_90[4] = { 0.70710677f, 0.0f, 0.0f, 0.70710677f };
const float en_quat_rot_x_270[4] = { -0.70710677f, 0.0f, 0.0f, 0.70710677f };
const float en_quat_rot_x_300[4] = { -0.5f, 0.0f, 0.0f, 0.8660254f };
const float en_quat_rot_z_90[4] = { 0.0f, 0.0f, 0.70710677f, 0.70710677f };

/* ---------------------------------------------------------------- sine and cosine from a table: a circle is 48 steps */

/* the sine of 0 to 12 steps; sincos_table[12 - n] is the cosine */
static const float sincos_table[13] = {
    0.0f, 0.13052619f, 0.25881904f, 0.38268343f, 0.5f, 0.6087614f, 0.70710677f,
    0.7933533f, 0.8660254f, 0.9238795f, 0.9659258f, 0.9914449f, 1.0f
};

/* the direction n / div of a circle */
// XBOX 0x00069480 PC 0x00465490
void EnemySinCosEasy(float *vec, int n, int div)
{
    int sf;
    float s, c;

    if (n > div || n < -div) n %= div;
    if (n < 0) n += div;
    switch (div) {                          /* n becomes that many 48ths of a circle, for the table; other divisions are calculated */
    case 1: n = 0; break;
    case 2: n *= 24; break;
    case 3: n *= 16; break;
    case 4: n *= 12; break;
    case 6: n *= 8; break;
    case 8: n *= 6; break;
    case 12: n *= 4; break;
    case 16: n *= 3; break;
    case 24: n *= 2; break;
    case 48: break;
    default:
        sgVu0SinCos(vec, itof(n) / itof(div) * PI2);
        return;
    }
    if (n < 24) {
        sf = 0;
    } else {
        sf = 1;
        n -= 24;
    }
    if (n < 12) {
        s = sincos_table[n];
        c = sincos_table[12 - n];
    } else {
        s = sincos_table[24 - n];
        c = -sincos_table[n - 12];
    }
    if (sf) {
        s = -s;
        c = -c;
    }
    vec[0] = s;
    vec[1] = 0.0f;
    vec[2] = c;
    vec[3] = 0.0f;
}

// XBOX 0x00069610 PC 0x004655e0
float EnemyCosEasy(float angle)
{
    float d;
    int n;

    d = angle * (48.0f / PI2);
    if (d < 0.0f) d -= 0.5f;
    else d += 0.5f;
    n = ftoi(d);
    if (n > 48 || n < -48) n %= 48;
    if (n < 0) n += 48;
    if (n < 12) d = sincos_table[12 - n];
    else if (n < 24) d = -sincos_table[n - 12];
    else if (n < 36) d = -sincos_table[36 - n];
    else d = sincos_table[n - 36];
    return d;
}

/* ---------------------------------------------------------------- angles */

// XBOX 0x000696e0 PC 0x00465680
float EnemyAddAngle(float r, float a)
{
    r = sgMathAngleRegulateF(r + a);
    return r;
}

/* base, moved toward target by at most limit */
// XBOX 0x00069700 PC 0x004656a0
float EnemyCloseToTarget(float base, float target, float limit)
{
    float d = target - base;
    if (d < -limit) base -= limit;
    else if (d > limit) base += limit;
    else base = target;
    return base;
}

// XBOX 0x00069760 PC 0x004656e0
float EnemyCloseToTargetAngle(float base, float target, float limit)
{
    float d = sgMathAngleRegulateF(target - base);
    if (d < -limit) target = base - limit;
    else if (d > limit) target = base + limit;
    target = sgMathAngleRegulateF(target);
    return target;
}

// XBOX 0x000697e0 PC 0x00465750
void EnemyAngleToVector(float *vec, float angle) { sgVu0SinCos(vec, angle); }
// XBOX 0x000697f0 PC 0x00465760
float EnemyVectorToAngle(float *vec) { return sgVu0Atan(vec); }

/* the angle as something turned by rot sees it */
// XBOX 0x00069800 PC 0x00465770
float EnemyVectorToAngleWithRot(float *vec, float *rot)
{
    sgVec4 tvec, trot;

    sgQuatConjugate(trot, rot);
    sgQuatMulVector(tvec, trot, vec);
    return sgVu0Atan(tvec);
}

// XBOX 0x00069840 PC 0x004657b0
void EnemyQuatToVectorZ(float *vec, float *rot) { sgQuatMulVector(vec, rot, sg_vector_unit_z); }
// XBOX 0x00069860 PC 0x004657d0
void EnemyQuatToVectorY(float *vec, float *rot) { sgQuatMulVector(vec, rot, sg_vector_unit_y); }
// XBOX 0x00069880 PC 0x004657f0
void EnemyQuatToVectorX(float *vec, float *rot) { sgQuatMulVector(vec, rot, sg_vector_unit_x); }

// XBOX 0x000698a0 PC 0x00465810
float EnemyQuatToAngle(float *rot)
{
    sgVec4 vec;

    EnemyQuatToVectorZ(vec, rot);
    return sgVu0Atan(vec);
}

/* a rotation as three angles */
// XBOX 0x000698d0 PC 0x00465840
void EnemyQuatToAngleZXY(float *rotv, float *rot)
{
    sgVec4 vec, trot;

    rotv[3] = 0.0f;
    EnemyQuatToVectorZ(vec, rot);
    rotv[1] = sgVu0Atan(vec);
    EnemyQuatToVectorY(vec, rot);
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, -rotv[1]);
    sgQuatMulVector(vec, trot, vec);
    rotv[0] = sgMathAtan2F(vec[2], vec[1]);
    sgQuatFromAxisAngle(trot, sg_vector_unit_x, -rotv[0]);
    sgQuatMulVector(vec, trot, vec);
    rotv[2] = sgMathAtan2F(-vec[0], vec[1]);
}

// XBOX 0x000699c0 PC 0x00465920
void EnemyQuatToAngleZYX(float *rotv, float *rot)
{
    sgVec4 vec, trot;

    rotv[3] = 0.0f;
    EnemyQuatToVectorX(vec, rot);
    rotv[1] = sgMathAngleRegulateF(sgVu0Atan(vec) - (PI / 2.0f));
    EnemyQuatToVectorY(vec, rot);
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, -rotv[1]);
    sgQuatMulVector(vec, trot, vec);
    rotv[0] = sgMathAtan2F(vec[2], vec[1]);
    sgQuatFromAxisAngle(trot, sg_vector_unit_x, -rotv[0]);
    sgQuatMulVector(vec, trot, vec);
    rotv[2] = sgMathAtan2F(-vec[0], vec[1]);
}

/* something that hangs head down is turned half a circle about its z axis */
// XBOX 0x00069ac0 PC 0x00465a10
void EnemyQuatCompensateByRotZ(float *dst, float *src)
{
    float q0, q1, q2, q3;

    q1 = src[1];
    q3 = src[3];
    if (q1 * q1 + q3 * q3 < 0.5f) {
        q0 = src[0];
        q2 = src[2];
        dst[0] = q1;
        dst[1] = -q0;
        dst[2] = q3;
        dst[3] = -q2;
    } else {
        sgVectorCopy(dst, src);
    }
}

/* ---------------------------------------------------------------- rotations and directions that belong to a direction */

/* the rotation that makes z point along vec */
// XBOX 0x00069b30 PC 0x00465a80
void EnemyCalcRotFrontVector(float *rot, float *vec)
{
    sgVec4 vec2;

    sgVector3Normalize(vec2, vec);
    if (vec2[2] < -0.996194f) sgQuatCopy(rot, sg_vector_unit_y);      /* less than 5 degrees from straight back: half a turn */
    else sgQuatFromVertices(rot, sg_vector_unit_z, vec2);
}

// XBOX 0x00069b90 PC 0x00465ae0
void EnemyCalcRotFrontHorizontalVector(float *rot, float *vec) { sgQuatFromAxisAngle(rot, sg_vector_unit_y, sgVu0Atan(vec)); }

/* the rotation that makes "up" (-y) point along vec */
// XBOX 0x00069bb0 PC 0x00465b10
void EnemyCalcRotUpperVector(float *rot, float *vec)
{
    sgVec4 vec2;

    sgVector3Normalize(vec2, vec);
    sgQuatFromVertices(rot, (float *)en_vector_unit_y_minus, vec2);
}

// XBOX 0x00069be0 PC 0x00465b50
void EnemyCalcRotLowerVector(float *rot, float *vec)
{
    sgVec4 vec2;

    sgVector3Normalize(vec2, vec);
    sgQuatFromVertices(rot, sg_vector_unit_y, vec2);
}

/* how a ball of that radius turns when it rolls by `move` over a plane */
// XBOX 0x00069c10 PC 0x00465b90
void EnemyCalcTrackBallMove(float *rot, float *move, float radius, float *normal)
{
    sgVec4 cross, nmove;
    float d;

    d = sgVector3Dot(move, normal);
    sgVector3Scale(nmove, normal, d);
    sgVector3Sub(nmove, move, nmove);
    d = sgVector3Length(nmove);
    if (!(d < EPSILON)) {
        sgVector3Scale(nmove, nmove, 1.0f / d);
        sgVector3Cross(cross, normal, nmove);
        sgQuatFromAxisAngle(rot, cross, d / radius);
    } else {
        sgQuatCopy(rot, sg_vector_unit_w);
    }
}

/* each of the color's four parts multiplied by one of cv */
// XBOX 0x00069ce0 PC 0x00465cc0
u32 EnemyCalcColor(float *cv, u32 color)
{
    int i;
    u32 ncolor = 0;
    float t;

    for (i = 0; i < 4; i++) {
        t = cv[i] * itof((color >> (i * 8)) & 0xff);
        t = sgMathClampF(t, 0.0f, 255.0f);
        ncolor |= ftoi(t) << (i * 8);
    }
    return ncolor;
}

/* a direction at right angles to normal, as nearly "up" (-y) as it can be. If normal is 0, vec is not written: the last copy goes to the
   wrong variable, in the prototype too */
// XBOX 0x00069d90 PC 0x00465d40
void EnemyCalcVerticalVector(float *vec, float *normal)
{
    sgVec4 tvec;

    sgVector3Cross(tvec, normal, sg_vector_unit_y);
    if (sgVector3DotZYX(tvec, tvec) < EPSILON) sgVectorCopy(tvec, sg_vector_unit_x);
    sgVector3Cross(tvec, normal, tvec);
    if (sgVector3DotZYX(tvec, tvec) < EPSILON) sgVectorCopy(tvec, (float *)en_vector_unit_y_minus);
    else sgVector3Normalize(vec, tvec);
}

/* a horizontal direction at right angles to normal */
// XBOX 0x00069e80 PC 0x00465e60
void EnemyCalcVerticalHorizontalVector(float *vec, float *normal)
{
    if (normal[0] * normal[0] + normal[2] * normal[2] < EPSILON) {
        sgVectorCopy(vec, sg_vector_unit_x);
    } else {
        vec[0] = normal[2];
        vec[2] = -normal[0];
        vec[1] = 0.0f;
        vec[3] = 0.0f;
        sgVector3Normalize(vec, vec);
    }
}

/* wraps a flat picture round a standing cylinder: src is a point beside `point`, which touches the cylinder around `center` */
// XBOX 0x00069ef0 PC 0x00465ed0
void EnemyCalcCylinderCurvePoint(float *dst, float *normal, float *src, float *point, float *center)
{
    float r, d;
    sgVec4 vec, vec2;

    sgVector3Sub(vec, src, point);
    r = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
    sgVector3Sub(vec2, point, center);
    d = sgMathSqrtF(sgSquareSum2(vec2[0], vec2[2]));
    r = r / d;
    if (vec[0] * vec2[2] - vec[2] * vec2[0] < 0.0f) r = -r;
    r += sgVu0Atan(vec2);
    sgVu0SinCos(normal, r);
    sgVector3Scale(vec, normal, d);
    r = src[1];
    sgVector3Add(dst, center, vec);
    dst[1] = r;
}

/* the same round a cylinder that lies along dir */
// XBOX 0x0006a050 PC 0x00466040
void EnemyCalcDrumCurvePoint(float *dst, float *normal, float *src, float *point, float *center, float *dir)
{
    sgVec4 rot, tsrc, tpoint, tcenter;

    sgQuatFromVertices(rot, dir, sg_vector_unit_y);
    sgQuatMulVector(tsrc, rot, src);
    sgQuatMulVector(tpoint, rot, point);
    sgQuatMulVector(tcenter, rot, center);
    EnemyCalcCylinderCurvePoint(dst, normal, tsrc, tpoint, tcenter);
    sgQuatConjugate(rot, rot);
    sgQuatMulVector(dst, rot, dst);
    sgQuatMulVector(normal, rot, normal);
}

/* how far vec lies in the direction rot looks: 1 the same, -1 the opposite */
// XBOX 0x0006a100 PC 0x004660f0
float EnemyCalcDirDiff(float *vec, float *rot)
{
    sgVec4 vec2, vec3;

    sgVector3Normalize(vec2, vec);
    EnemyQuatToVectorZ(vec3, rot);
    return sgVector3Dot(vec2, vec3);
}

/* ---------------------------------------------------------------- distances */

/* the angle from pos to target */
// XBOX 0x0006a140 PC 0x00466140
float EnemyMeasureTargetDir(float *target, float *pos)
{
    sgVec4 vec;

    sgVector3Sub(vec, target, pos);
    return sgVu0Atan(vec);
}

// XBOX 0x0006a170 PC 0x00466190
float EnemyMeasureTargetDist(float *target, float *pos)
{
    float x = target[0] - pos[0], y = target[1] - pos[1], z = target[2] - pos[2];
    return sgMathSqrtF(x * x + y * y + z * z);
}

/* Sq: the square of the distance */
// XBOX 0x0006a1f0 PC 0x004661f0
float EnemyMeasureTargetDistSq(float *target, float *pos)
{
    float x = target[0] - pos[0], y = target[1] - pos[1], z = target[2] - pos[2];
    return x * x + y * y + z * z;
}

/* XZ: without the height */
// XBOX 0x0006a220 PC 0x00466220
float EnemyMeasureTargetDistXZ(float *target, float *pos)
{
    float x = target[0] - pos[0], z = target[2] - pos[2];
    return sgMathSqrtF(x * x + z * z);
}

// XBOX 0x0006a280 PC 0x00466270
float EnemyMeasureTargetDistXZSq(float *target, float *pos)
{
    float x = target[0] - pos[0], z = target[2] - pos[2];
    return x * x + z * z;
}

/* the point of the line from sp to ep that is nearest to pos (intersection may be 0), and the square of its distance */
// XBOX 0x0006a2b0 PC 0x004662a0
float EnemyCalcIntersectionLineAndPerpendicular(float *intersection, float *sp, float *ep, float *pos)
{
    sgVec4 vec, near_p;                     /* the prototype's version is written in the PS2's vector instructions */
    float d, l;

    sgVector3Sub(vec, ep, sp);
    sgVector3Sub(near_p, pos, sp);
    d = sgVector3Dot(vec, near_p);
    l = sgVector3Dot(vec, vec);
    if (sgMathAbsF(d) < EPSILON || l < EPSILON) {
        d = 0.0f;
    } else {
        d = sgMathClampF(d / l, 0.0f, 1.0f);    /* from here on the place on the line: 0 is sp, 1 is ep */
    }
    sgVector3Lerp(near_p, sp, ep, d);
    sgVector3Sub(vec, near_p, pos);
    if (intersection) sgVectorCopy(intersection, near_p);
    return sgVector3Dot(vec, vec);
}

/* the same question as a test for en_eventdrive.c */
// XBOX 0x0006a3e0 PC 0x00466400
int EnemyEDMeasureTargetNearXZ(void *data)
{
    EnemyMeasureTargetData *pm = data;
    float d = EnemyMeasureTargetDistXZSq(pm->target, pm->pos);
    return d <= pm->dist * pm->dist;
}

/* ---------------------------------------------------------------- limits. All give 1 if there was something to shorten */

// XBOX 0x0006a430 PC 0x00466440
int EnemyLimitVector(float *vec, float limit)
{
    float d;
    int f;

    d = sgVector3Dot(vec, vec);
    f = 0;
    if (limit * limit < d) {
        sgVector3Scale(vec, vec, sgMathDivSqrtF(limit, d));
        f = 1;
    }
    return f;
}

/* a rotation by at most limit */
// XBOX 0x0006a4b0 PC 0x00466500
int EnemyQuatLimitAngle(float *dst, float *src, float limit)
{
    sgVec4 vec;
    float d, dv, cl;
    int f, r;

    d = src[3];
    if (d < 0.0f) {
        f = 1;
        d = -d;
    } else {
        f = 0;
    }
    cl = sgMathCosF(limit * 0.5f);
    if (d < cl) {
        dv = sgSquareSum3(src[0], src[1], src[2]);
        d = sgMathSqrtF(1.0f - cl * cl);
        if (f) d = -d;
        sgVector3Scale(vec, src, sgMathDivSqrtF(d, dv));
        sgQuatCopy(dst, vec);
        dst[3] = cl;
        r = 1;
    } else {
        sgQuatCopy(dst, src);
        r = 0;
    }
    sgQuatNormalize(dst, dst);
    return r;
}

/* from src toward target by at most limit */
// XBOX 0x0006a600 PC 0x004666a0
int EnemyQuatLerpLimitAngle(float *dst, float *src, float *target, float limit)
{
    sgVec4 quat, vec;
    float d, dv, cl;
    int f, r;

    d = sgQuatDot(src, target);
    if (d < 0.0f) {
        f = 1;
        d = -d;
    } else {
        f = 0;
    }
    cl = sgMathCosF(limit * 0.5f);
    if (d < cl - 0.0003f) {
        sgQuatConjugate(quat, src);
        sgQuatMul(quat, quat, target);
        dv = sgSquareSum3(quat[0], quat[1], quat[2]);
        d = sgMathSqrtF(1.0f - cl * cl);
        if (f) d = -d;
        sgVector3Scale(vec, quat, sgMathDivSqrtF(d, dv));
        sgQuatCopy(quat, vec);
        quat[3] = cl;
        sgQuatMul(dst, src, quat);
        r = 1;
    } else {
        sgQuatCopy(dst, target);
        r = 0;
    }
    sgQuatNormalize(dst, dst);
    return r;
}

/* the target's rotation, but looking up or down by at most limit more than src does */
// XBOX 0x0006a7b0 PC 0x00466880
int EnemyQuatLerpLimitAngleV(float *dst, float *src, float *target, float limit)
{
    sgVec4 trot, trot2, vec;
    float d;
    int r = 0;

    sgQuatConjugate(trot, src);
    sgQuatMul(trot, trot, target);
    EnemyQuatToVectorZ(vec, trot);
    d = sgMathAtan2F(-vec[1], vec[2]);
    if (d < -limit) {
        d = -limit - d;
        r = 1;
    } else if (d > limit) {
        d = limit - d;
        r = 1;
    }
    if (r) {
        sgQuatFromAxisAngle(trot2, sg_vector_unit_x, d);
        sgQuatMul(trot, trot, trot2);
        sgQuatMul(dst, src, trot);
    } else {
        sgQuatCopy(dst, target);
    }
    return r;
}

/* on which side of the direction rot looks does vec lie? 1: right, -1: left, 0: straight ahead or behind */
// XBOX 0x0006a8a0 PC 0x00466970
int EnemyWhichRightOrLeft(float *vec, float *rot)
{
    sgVec4 vec2;

    EnemyQuatToVectorZ(vec2, rot);
    sgVector3Cross(vec2, vec2, vec);
    if (sgMathAbsF(vec2[1]) < EPSILON) return 0;
    if (vec2[1] > 0.0f) return 1;
    return -1;
}

/* ---------------------------------------------------------------- chance */

// XBOX 0x0006a910 PC 0x004669f0
void EnemyRandomVector(float *vec)
{
    vec[0] = sgMathRandFs();
    vec[1] = sgMathRandFs();
    vec[2] = sgMathRandFs();
    vec[3] = 0.0f;
}

/* a random vector that lies in the plane */
// XBOX 0x0006a940 PC 0x00466a20
void EnemyRandomVectorWithPlane(float *vec, float *normal)
{
    sgVec4 vec2;

    vec[0] = sgMathRandFs();
    vec[1] = sgMathRandFs();
    vec[2] = sgMathRandFs();
    vec[3] = 0.0f;
    sgVector3Scale(vec2, normal, sgVector3Dot(vec, normal));
    sgVector3Sub(vec, vec, vec2);
}

/* the same, not longer than 1 */
// XBOX 0x0006a9a0 PC 0x00466aa0
void EnemyRandomVectorInCircleWithPlane(float *vec, float *normal)
{
    sgVec4 rot;

    EnemyCalcVerticalVector(vec, normal);
    sgQuatFromAxisAngle(rot, normal, PI * sgMathRandFs());
    sgQuatMulVector(vec, rot, vec);
    sgVector3Scale(vec, vec, sgMathRandFs());
}

/* ---------------------------------------------------------------- turning toward something */

// XBOX 0x0006aa00 PC 0x00466b10
void EnemyTurnToTargetHorizontal(float *rot, float *pos, float *target, float rate)
{
    sgVec4 vec, quat;

    sgVector3Sub(vec, target, pos);
    vec[1] = 0.0f;
    EnemyCalcRotFrontVector(quat, vec);
    sgQuatSlerp(rot, rot, quat, rate);
}

// XBOX 0x0006aa90 PC 0x00466b70
void EnemyTurnToTargetHorizontalLimitAngle(float *rot, float *pos, float *target, float angle)
{
    sgVec4 vec, quat;
    float r;

    sgVector3Sub(vec, target, pos);
    sgQuatConjugate(quat, rot);
    sgQuatMulVector(vec, quat, vec);
    r = sgVu0Atan(vec);
    if (r < -angle) r = -angle;
    else if (r > angle) r = angle;
    sgQuatFromAxisAngle(quat, sg_vector_unit_y, r);
    sgQuatMul(rot, quat, rot);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
