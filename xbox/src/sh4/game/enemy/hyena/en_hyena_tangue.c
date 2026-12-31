/* sh4/game/enemy/hyena/en_hyena_tangue.c ("tangue": the developers' spelling): the dog's tongue, a chain of eight points that hang from each
   other. Every frame each point falls, keeps its distance from the one before it, does not go through walls or the floor, and does not bend
   too sharply; then the tongue's bones are turned after the points. */
#include "en_hyena.h"
#include <math.h>

#define HYENA_BONE_NECK_UPPER 0xe
#define HYENA_BONE_TONGUE 0x1a              /* the first of eight */

enum {                                      /* bits of HyenaTonguePoint.stat */
    TONGUE_FREE = 1, TONGUE_HIT = 2,        /* it touches nothing; it touches something */
    TONGUE_LIE = 4,                         /* ... which the point before it does not */
    TONGUE_BEND = 8                         /* bent too far */
};

/* the circle in which the sphere cuts the plane, about the point cl; radius 0 if they do not meet, 2 if the plane is more than 5 m away */
// XBOX 0x00096010 PC 0x00492d70
static void calc_hitcircle_sphere_plane(sgSphere *circle, sgSphere *sphere, sgPlane *plane, float *cl)
{
    sgLine line;
    sgVec4 pos;
    sgVec4 nv;
    float a;
    float b;
    float c;

    sgVector3Copy(circle->center, cl);
    sgVector3Copy(nv, plane->abcd);
    sgVector3Normalize(nv, nv);
    sgVector3Scale(nv, nv, 1000.0f);
    sgVector3Add(line.start, sphere->center, nv);
    sgVector3Scale(nv, nv, -1.0f);
    sgVector3Add(line.end, sphere->center, nv);
    if (!sgLineIntersectPlane(&line, plane, pos)) {
        circle->radius = 2.0f;
    } else {
        a = pos[0] - sphere->center[0];
        b = pos[1] - sphere->center[1];
        c = pos[2] - sphere->center[2];
        circle->radius = sgMathSqrtF(sphere->radius * sphere->radius - (a * a + b * b + c * c));
    }
}

/* dir: v0 turned (seen from above) by bend_limit to the side where v1 is */
// XBOX 0x00096110 PC 0x00492ed0
static void calc_dir_vector_zx_bendlimit(float *dir, float *v0, float *v1, float bend_limit)
{
    sgVec4 w0;
    sgVec4 w1;
    float rad0;
    float rad1;                                 /* set, but not used */
    float rad2;
    char lr;
    float cra;
    float crb;
    float crc;
    float cr;

    sgVector3Normalize(w0, v0);
    sgVector3Normalize(w1, v1);
    w0[1] = w1[1] = 0.0f;
    rad0 = (float)atan2(v0[0], v0[2]);
    rad1 = (float)atan2(v1[0], v1[2]);
    cra = v0[1] * v1[2] - v0[2] * v1[1];
    crb = v0[2] * v1[0] - v0[0] * v1[2];
    crc = v0[0] * v1[1] - v0[1] * v1[0];
    cr = cra;
    cr += crc;
    cr += crb;
    if (cr >= 0.0f) {
        lr = 'l';
    } else {
        lr = 'r';
    }
    if (lr == 'r') {
        rad2 = sgMathAngleRegulateF(rad0 - bend_limit);
    } else {
        rad2 = sgMathAngleRegulateF(rad0 + bend_limit);
    }
    CalcDirvectorXZ_Radian(dir, rad2, 1.0f);
}

/* 1: the angle between v0 and v1 is more than limit_rad; form_rad, if there is one, gets the angle */
static int is_this_angle_over(float *form_rad, float *v0, float *v1, float limit_rad)
{
    float vec_rad;

    vec_rad = Calc2VectorsFormRadian(v0, v1);
    if (form_rad) *form_rad = vec_rad;
    limit_rad = sgMathAngleRegulateF(limit_rad);
    if (vec_rad > limit_rad) return 1;
    return 0;
}

/* makes a polygon of three corners that stand one after the other */
static sgPolygon *set_polygon_vertex3(float v[3][4])
{
    sgPolygon *poly = (sgPolygon *)v;
    SG_POLYGON_TAG(poly).next_offset = 3;
    return poly;
}

// XBOX 0x000961e0 PC 0x00492fa0
HyenaTonguePoint *EnemyHyenaTongueGetWork(sfObj *obj, int num)
{
    return sfMemorySmallAlloc(num * sizeof(HyenaTonguePoint));
}

// XBOX 0x00096200 PC 0x00492fc0
void EnemyHyenaTongueDeleteWork(HyenaTonguePoint *ton)
{
    sfMemorySmallFree(ton);
}

// XBOX 0x00096d70 PC 0x00493e20
void EnemyHyenaTongueInit(sfObj *obj, HyenaTonguePoint *ton, int num, float rot_y)
{
    int i;
    sgVec4 rev_rot;
    sgVec4 rev_quat;

    for (i = 0; i < num; i++) {
        ton[i].stat = 0;
        ton[i].old_stat = ton[i].stat;
        ton[i].bone = EnemyObjGetCharaBone(obj, HYENA_BONE_TONGUE + i);
        sgBoneGetAbsTrans(ton[i].bone, ton[i].v);
        sgVector3Copy(ton[i].old_v, ton[i].v);
        sgVectorClear(ton[i].mv);
        ton[i].weight = 5.0f;
        sgBoneGetAbsRot(ton[i].bone, ton[i].bk_quat);
        rev_rot[0] = 0.0f;
        rev_rot[1] = -rot_y;
        rev_rot[2] = 0.0f;
        rev_rot[3] = 0.0f;
        sgQuatFromEulerZYX(rev_quat, rev_rot);
        sgQuatMul(ton[i].bk_quat, ton[i].bk_quat, rev_quat);
    }
    for (i = 0; i < num - 1; i++) {
        ton[i].length = EnemyMeasureTargetDist(ton[i].v, ton[i + 1].v);
    }
    EnemyHyenaTongueBendlimitSetDefault(obj, ton, num);
}

/* gives each point its own bend limit; obj is not used */
// XBOX 0x00096210
void EnemyHyenaTongueBendlimitSet(sfObj *obj, HyenaTonguePoint *ton, int num, float *bend)
{
    int i;
    for (i = 0; i < num; i++) ton[i].bend_limit = bend[i];
}

/* how far each point may bend. Both functions have the same numbers, so the linker made them one */
// XBOX 0x00096290 PC 0x00492fd0
void EnemyHyenaTongueBendlimitSetDefault(sfObj *obj, HyenaTonguePoint *ton, int num)
{
    float bend_limit[HYENA_TONGUE_NUM] = {
        RAD(7.5f), RAD(40.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f)
    };
    EnemyHyenaTongueBendlimitSet(obj, ton, num, bend_limit);
}

// XBOX 0x00096290 PC 0x00492fd0
void EnemyHyenaTongueBendlimitSetSoft(sfObj *obj, HyenaTonguePoint *ton, int num)
{
    float bend_limit[HYENA_TONGUE_NUM] = {
        RAD(7.5f), RAD(40.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f), RAD(60.0f)
    };
    EnemyHyenaTongueBendlimitSet(obj, ton, num, bend_limit);
}

/* bf0, bf1: the point before tp and the one before that. 1: tp hangs free and is bent too far */
// XBOX 0x00096300 PC 0x00493040
static int EnemyHyenaTongueUpdataBendLimitCheckOver2(HyenaTonguePoint *tp, float *bf0, float *bf1)
{
    sgVec4 v0;
    sgVec4 v1;
    int ok;

    ok = 0;
    if (tp->stat & TONGUE_FREE) ok = 1;
    if (ok) {
        sgVector3Sub(v0, bf0, bf1);
        sgVector3Sub(v1, tp->v, bf0);
        if (is_this_angle_over(0, v0, v1, tp->bend_limit)) return 1;
    }
    return 0;
}

/* bends tp back to its limit, in the plane in which the three points lie */
// XBOX 0x00096370 PC 0x004930e0
static void EnemyHyenaTongueUpdataBendLimit(HyenaTonguePoint *tp, float *bf0, float *bf1)
{
    sgVec4 v0;
    sgVec4 v1;
    sgVec4 dir;
    sgVec4 nv;
    sgVec4 quat;
    sgVec4 pv[3];
    sgPlane plane;

    sgVector3Sub(v0, bf0, bf1);
    sgVector3Sub(v1, tp->v, bf0);
    sgVectorClear(pv[0]);
    sgVector3Copy(pv[1], v0);
    sgVector3Copy(pv[2], v1);
    sgPolygonGetPlane(set_polygon_vertex3(pv), &plane);
    sgVector3Copy(nv, plane.abcd);
    sgVector3Normalize(nv, nv);
    sgQuatFromVertices(quat, nv, sg_vector_unit_y);
    sgQuatMulVector(v0, quat, v0);
    sgQuatMulVector(v1, quat, v1);
    calc_dir_vector_zx_bendlimit(dir, v0, v1, tp->bend_limit);
    sgVector3Scale(dir, dir, tp[-1].length);
    sgQuatFromVertices(quat, sg_vector_unit_y, nv);
    sgQuatMulVector(dir, quat, dir);
    sgVector3Add(tp->v, dir, tp[-1].v);
}

/* keeps tp out of the walls and off the floor. Where it hits something, it goes on to where the thing's surface cuts the sphere it can reach
   from the point before it; nest: how often it may try again */
// XBOX 0x000964b0 PC 0x004932b0
static void EnemyHyenaTongueHitCheck(HyenaTonguePoint *tp, int nest)
{
    sgLine line;
    sgPolygon *poly;
    sgPolygon *near_poly;
    sgVec4 cl;
    sgVec4 near_cl;
    float dist;
    float near_dist;
    int hit_num;
    sgPlane plane;
    sgSphere circle;
    sgSphere sphere;
    sgVec4 nv;
    sgVec4 quat;
    sgVec4 v0;
    sgVec4 v1;
    sgVec4 dir;
    float a;
    float b;
    float c;
    float rad;

    if (nest < 0) return;
    sgVector3Copy(line.start, tp[-1].v);
    sgVector3Copy(line.end, tp->v);
    if (line.start[1] <= line.end[1]) {
        line.start[1] -= 12.5f;
        line.end[1] += 12.5f;
    } else {
        line.start[1] += 12.5f;
        line.end[1] -= 12.5f;
    }
    sgVector3Copy(line.end, tp->v);
    hit_num = sfMaphitTestLine(&line);
    tp->stat &= ~(TONGUE_FREE | TONGUE_HIT | TONGUE_LIE);
    if (hit_num > 0) {
        tp->stat |= TONGUE_HIT;
        if (tp[-1].stat & TONGUE_FREE) tp->stat |= TONGUE_LIE;
    } else {
        tp->stat |= TONGUE_FREE;
    }
    if (tp->stat & TONGUE_HIT) {
        near_dist = 3.4028235e+38f;
        for (hit_num--; hit_num >= 0; hit_num--) {
            poly = sfMaphitTestResultPolygon(hit_num);
            if (sgPolygonIntersectLine(poly, &line, cl) == 1) {
                a = tp[-1].v[0] - cl[0];
                b = tp[-1].v[1] - cl[1];
                c = tp[-1].v[2] - cl[2];
                dist = sgMathSqrtF(a * a + b * b + c * c);
                if (dist < near_dist) {
                    near_dist = dist;
                    near_poly = poly;
                    sgVector3Copy(near_cl, cl);
                }
            }
        }
        if (tp->stat & TONGUE_LIE) {
            sgVector3Copy(sphere.center, tp[-1].v);
            sphere.radius = tp[-1].length;
            sgPolygonGetPlane(near_poly, &plane);
            sgVector3Copy(nv, plane.abcd);
            sgVector3Normalize(nv, nv);
            calc_hitcircle_sphere_plane(&circle, &sphere, &plane, near_cl);
            sgQuatFromVertices(quat, nv, sg_vector_unit_y);
            sgQuatMulVector(v0, quat, tp->v);
            sgQuatMulVector(v1, quat, tp[-1].v);
            sgVector3Sub(dir, v0, v1);
            dir[1] = 0.0f;
            if (dir[0] == 0.0f && dir[2] == 0.0f && (tp->old_stat & TONGUE_FREE)) {
                dir[0] = 0.01f * (rand() % 201 - 100);
                dir[2] = 0.01f * (rand() % 201 - 100);
            }
            sgVector3Normalize(dir, dir);
            sgVector3Scale(dir, dir, circle.radius);
            sgQuatFromVertices(quat, sg_vector_unit_y, nv);
            sgQuatMulVector(dir, quat, dir);
            tp->v[0] = circle.center[0] + dir[0];
            tp->v[1] = circle.center[1] + dir[1] - 5.0f;
            tp->v[2] = circle.center[2] + dir[2];
        } else {
            v0[0] = near_cl[0];
            v0[1] = near_cl[1] - 5.0f;
            v0[2] = near_cl[2];
            sgVector3Sub(dir, v0, tp[-1].v);
            sgVector3Normalize(dir, dir);
            sgVector3Scale(dir, dir, tp[-1].length);
            tp->v[0] = tp[-1].v[0] + dir[0];
            tp->v[1] = tp[-1].v[1] + dir[1];
            tp->v[2] = tp[-1].v[2] + dir[2];
        }
        sgPolygonGetPlane(near_poly, &plane);
        sgVector3Copy(nv, plane.abcd);
        sgVector3Normalize(nv, nv);
        v0[0] = 0.0f;
        v0[1] = -1.0f;
        v0[2] = 0.0f;
        rad = Calc2VectorsFormRadian(nv, v0);
        if (rad >= RAD(90.0f)) EnemyHyenaTongueHitCheck(tp, nest - 1);      /* a wall, not a floor */
    }
}

/* puts the bones back as they were when the dog was made */
static void EnemyHyenaTongueRecoveryRot(HyenaTonguePoint *ton, int num)
{
    int i;
    for (i = 0; i < num; i++) sgBoneSetAbsRot(ton[i].bone, ton[i].bk_quat);
}

/* a little more or less, by up to three tenths */
#define TONGUE_SHAKE(len) ((len) * (1.0f + 0.01f * (30 - rand() % 61)))

// XBOX 0x00096950 PC 0x004937a0
void EnemyHyenaTongueUpdate(sfObj *obj, HyenaTonguePoint *ton, int num)
{
    sgVec4 sub;
    sgVec4 dir;
    sgVec4 pos;
    int i;
    float *mv;                              /* MATCH: certain is that the address of ton[i].mv is worked out up here and kept for the one call below.
                                               The prototype lists no such local. Tried: ton[i].mv in the call, mv in the other branch too, mv
                                               set first in the loop, a pointer to ton[i], a small function around the call */
    sgVec4 tanroot_pos;

    EnemyObjGetCharaBonePos(obj, HYENA_BONE_NECK_UPPER, tanroot_pos);
    EnemyObjGetCharaBonePos(obj, HYENA_BONE_TONGUE, pos);
    sgVectorCopy(ton[0].v, pos);
    for (i = 1; i < num; i++) {
        ton[i].old_stat = ton[i].stat;
        sgVector3Copy(ton[i].old_v, ton[i].v);
        mv = ton[i].mv;
        ton[i].v[1] += 19.6f * ton[i].weight;
        sgVector3Sub(sub, ton[i].v, ton[i - 1].v);
        sgVector3Normalize(dir, sub);
        if (ton[i].old_stat & TONGUE_FREE) {
            dir[0] = TONGUE_SHAKE(dir[0]);
            dir[1] = TONGUE_SHAKE(dir[1]);
            dir[2] = TONGUE_SHAKE(dir[2]);
            sgVector3Normalize(dir, dir);
        }
        sgVector3Scale(dir, dir, ton[i - 1].length);
        sgVector3Add(ton[i].v, dir, ton[i - 1].v);
        EnemyHyenaTongueHitCheck(&ton[i], 1);
        ton[i].stat &= ~TONGUE_BEND;
        if (i >= 2) {
            if (EnemyHyenaTongueUpdataBendLimitCheckOver2(&ton[i], ton[i - 1].v, ton[i - 2].v)) ton[i].stat |= TONGUE_BEND;
            if (ton[i].stat & TONGUE_BEND) EnemyHyenaTongueUpdataBendLimit(&ton[i], ton[i - 1].v, ton[i - 2].v);
        } else if (i == 1) {
            if (EnemyHyenaTongueUpdataBendLimitCheckOver2(&ton[1], ton[0].v, tanroot_pos)) ton[i].stat |= TONGUE_BEND;
            if (ton[i].stat & TONGUE_BEND) EnemyHyenaTongueUpdataBendLimit(&ton[1], ton[0].v, tanroot_pos);
        }
        if ((ton[i].stat & TONGUE_HIT) || (ton[i].old_stat & TONGUE_HIT)) {
            sgVectorClear(mv);
        } else {
            sgVector3Sub(sub, ton[i].old_v, ton[i - 1].v);
            ton[i].mv[0] = -sub[0];
            ton[i].mv[1] = 0.0f;
            ton[i].mv[2] = -sub[2];
        }
    }
}

/* holds it out straight, for drinking */
// XBOX 0x00096bc0 PC 0x00493a70
void EnemyHyenaTongueStraight(sfObj *obj, HyenaTonguePoint *ton, int num, float rot_x, float rot_y)
{
    sgVec4 rot;
    sgVec4 rot_quat;
    sgVec4 pos0;
    sgVec4 pos1;
    int i;

    sgVectorClear(rot);
    rot[0] = rot_x;
    rot[1] = rot_y;
    sgQuatFromEulerZXY(rot_quat, rot);
    sgQuatMulVector(pos0, rot_quat, sg_vector_unit_z);
    for (i = 1; i < num; i++) {
        sgVectorScale(pos1, pos0, ton[i].length);
        sgVectorAdd(ton[i].v, pos1, ton[i - 1].v);
    }
}

/* turns the bones after the points */
// XBOX 0x00096c60 PC 0x00493cd0
void EnemyHyenaTongueReflectionRot(sfObj *obj, HyenaTonguePoint *ton, int num)
{
    sgVec4 sub0;
    sgVec4 sub1;
    sgVec4 pos0;
    sgVec4 pos1;
    sgVec4 quat0;
    sgVec4 quat1;
    sgVec4 quat;
    int i;

    EnemyHyenaTongueRecoveryRot(ton, HYENA_TONGUE_NUM);
    for (i = 0; i < num - 1; i++) {
        sgBoneGetAbsRot(ton[i].bone, quat0);
        sgBoneGetAbsTrans(ton[i].bone, pos0);
        sgBoneGetAbsTrans(ton[i + 1].bone, pos1);
        sgVector3Sub(sub0, pos1, pos0);
        sgVector3Normalize(sub0, sub0);
        sgVector3Sub(sub1, ton[i + 1].v, ton[i].v);
        sgVector3Normalize(sub1, sub1);
        sgQuatFromVertices(quat1, sub0, sub1);
        sgQuatMul(quat, quat0, quat1);
        sgBoneSetAbsRot(EnemyObjGetCharaBone(obj, HYENA_BONE_TONGUE + i), quat);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
