/* sh4/game/gamemain/game_gi_func.c: small geometry on the floor (x and z): directions from angles, and angles from directions. An angle of 0 looks
   along +z, one of 90 degrees along +x, as the rotation of a character does. The hyena's files use most of it; the last function is for Henry
   turning to the thing he looks at or picks up. */
#define NO_PC_FLOATS                    /* XBOX: of the files game_get_item.c, game_gi_func.c the Xbox program has the three numbers of sh4.h for 1
                                           only. Which ones cannot be told from the program; that game_get_item.c has them is a guess */
#include "gamemain.h"
#include "player.h"
#include <math.h>

/* The direction of an angle, 1 long. */
// XBOX 0x000f6f10 PC 0x004f42f0
void CalcDirvectorUnitXZ_Radian(float *dir, float rad)
{
    sgVec4 v;
    sgMat4 m;

    v[1] = rad;
    v[0] = v[2] = 0.0f;
    sgMatrixFromEulerZYX(m, v);
    sgMatrixMulVector(dir, m, sg_vector_unit_z);
}

/* The same, length long. */
// XBOX 0x000f6f60 PC 0x004f4340
void CalcDirvectorXZ_Radian(float *dir, float rad, float length)
{
    sgVec4 v;
    sgMat4 m;

    v[1] = rad;
    v[0] = v[2] = 0.0f;
    sgMatrixFromEulerZYX(m, v);
    sgMatrixMulVector(dir, m, sg_vector_unit_z);
    sgVector3Scale(dir, dir, length);
}

/* The direction from from_v to to_v, 1 long. */
// XBOX 0x000f6fc0 PC 0x004f43b0
void CalcDirvectorUnitXZ_V2V(float *dir, float *to_v, float *from_v)
{
    sgVec4 w_to_v;
    sgVec4 w_from_v;

    sgVectorCopy(w_to_v, to_v);
    sgVectorCopy(w_from_v, from_v);
    w_to_v[1] = w_from_v[1] = 0.0f;
    sgVector3Sub(dir, w_to_v, w_from_v);
    sgVector3Normalize(dir, dir);
}

/* The angle of the direction from v1 to v0: the target comes first. */
// XBOX 0x000f7020 PC 0x004f4400
float CalcRadianXZ_V2V(float *v0, float *v1)
{
    sgVec4 sub;
    sgVec4 w_v0;
    sgVec4 w_v1;

    sgVectorCopy(w_v0, v0);
    sgVectorCopy(w_v1, v1);
    w_v0[1] = w_v1[1] = 0.0f;
    sgVector3Sub(sub, w_v0, w_v1);
    return sgMathAtan2F(sub[0], sub[2]);
}

/* MATCH: the dot product written out; with sgVector3Dot 48 bytes of its user differ, with sgVector3DotInline 5. */
static __inline float calc_inner_cos(float *v0, float *v1)
{
    return (v0[0] * v1[0] + v0[1] * v1[1] + v0[2] * v1[2]) / (sgVector3Length(v0) * sgVector3Length(v1));
}

/* The angle between two directions, 0 to 180 degrees. Unlike the others it takes the height into account. */
// XBOX 0x000f7080 PC 0x004f4460
float Calc2VectorsFormRadian(float *v0, float *v1)
{
    sgVu0SendMicroCode();
    return sgMathAngleRegulateF(acos(calc_inner_cos(v0, v1)));
}

/* Gives the angle the player looks at now, and the one at which he looks at trg. Both are for turning from the first to the second: if they have
   different signs and that way is shorter, trg_rot is moved by a whole turn. So it can lie beyond +-180 degrees. */
// XBOX 0x000f70e0 PC 0x004f44c0
void GetPlayerRotationToTargetXZ(float *trg, float *now_rot, float *trg_rot)
{
    sgVec4 ppos;
    sgVec4 sub;
    _PLAYER_WORK *p = PlayerGetCurrentWork();
    float trg_a;
    float trg_b;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVectorSub(sub, trg, ppos);
    sgVector3Normalize(sub, sub);
    *now_rot = p->rot[1];
    *trg_rot = sgMathAtan2F(sub[0], sub[2]);

    if (*now_rot < 0.0f && *trg_rot > 0.0f) {
        trg_a = *trg_rot;
        trg_b = -PI - (PI - trg_a);
        if (sgMathAbsF(*now_rot - trg_a) < sgMathAbsF(*now_rot - trg_b)) *trg_rot = trg_a;
        else *trg_rot = trg_b;
    } else if (*now_rot > 0.0f && *trg_rot < 0.0f) {
        trg_a = *trg_rot;
        trg_b = PI + (PI + trg_a);
        if (sgMathAbsF(*now_rot - trg_a) < sgMathAbsF(*now_rot - trg_b)) *trg_rot = trg_a;
        else *trg_rot = trg_b;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
