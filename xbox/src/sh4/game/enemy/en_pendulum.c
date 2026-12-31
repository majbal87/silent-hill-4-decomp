/* sh4/game/enemy/en_pendulum.c: the feet of a floating ghost; see en_pendulum.h.
   The y axis points down. One unit of length is 5 mm. */
#include "en_pendulum.h"
#include "player.h"

#define GRAVITY (9.8f * 200.0f)             /* 9.8 meters, in units */

// XBOX 0x0006e150 PC 0x00469ee0
EnemyFeet *EnemyFeetWorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyFeet)); }

// XBOX 0x0006e170 PC 0x00469f00
void EnemyFeetConstruct(EnemyFeet *pef, EnemyFeetParameter *fparam)
{
    if (pef) {
        pef->fparam = fparam;
        pef->swing_mode = 1;
        pef->reset = 2;                     /* the same as 1 */
        pef->mode = ENEMY_FEET_MODE_FIX;
        pef->scale = 1.0f;
    }
}

// XBOX 0x0006e1c0 PC 0x00469f40
void EnemyFeetResetPos(EnemyFeet *pef, float (*heel_pos)[4], float (*foot_rot)[4])
{
    if (pef) {
        sgVectorCopy(pef->heel_pos[0], heel_pos[0]);
        sgVectorCopy(pef->heel_pos[1], heel_pos[1]);
        sgQuatCopy(pef->foot_rot[0], foot_rot[0]);
        sgQuatCopy(pef->foot_rot[1], foot_rot[1]);
        pef->reset = 1;
    }
}

// XBOX 0x0006e220 PC 0x00469fb0
void EnemyFeetSetMode(EnemyFeet *pef, EnemyFeetMode mode)
{
    if (pef) pef->mode = mode;
}

// XBOX 0x0006e240 PC 0x00469fd0
EnemyFeetMode EnemyFeetGetMode(EnemyFeet *pef)
{
    if (!pef) return ENEMY_FEET_MODE_NORMAL;
    return pef->mode;
}

// XBOX 0x0006e250 PC 0x00469fe0
void EnemyFeetSetSwingMode(EnemyFeet *pef, int mode)
{
    if (pef) pef->swing_mode = mode;
}

// XBOX 0x0006e270 PC 0x0046a000
void EnemyFeetSetScale(EnemyFeet *pef, float scale)
{
    if (pef) pef->scale = scale;
}

// XBOX 0x0006e290 PC 0x0046a020
static void reset_pos(EnemyFeet *pef)
{
    int i;
    sgVec4 vec;
    float s;

    s = pef->fparam->foot_size;
    for (i = 0; i < 2; i++) {
        sgVectorCopy(pef->hit_pos[i], pef->heel_pos[i]);
        EnemyQuatToVectorZ(vec, pef->foot_rot[i]);
        sgVector3Scale(vec, vec, s);
        sgVector3Add(pef->toe_pos[i], pef->heel_pos[i], vec);
        sgVectorClear(pef->move[i]);
        pef->angle_v[i] = 1.7014118e+38f;
        pef->friction[i] = 0.0f;
        pef->friction_limit[i] = 0.0f;
    }
    pef->reset = 0;
    pef->swing = 0.0f;
    pef->swing_add = 0.0f;
}

/* does a ball of that size, on its way from base_pos to pos, meet something? Then pos is put where it stops */
// XBOX 0x0006e350 PC 0x0046a110
static int check_hit(float *pos, float *base_pos, float size, EnemyFeetMode mode)
{
    sgVec4 tpos, vec;
    int m;

    switch (mode) {
    default:
        m = EN_CL_POLY_EXISTENCE;
        break;
    case ENEMY_FEET_MODE_ONLY_FLOOR:
        m = EN_CL_POLY_EXISTENCE | EN_CL_POLY_FLOOR;
        break;
    case ENEMY_FEET_MODE_NOCHECK_ALL:
    case ENEMY_FEET_MODE_CLOSE:
    case ENEMY_FEET_MODE_FIX:
        return 0;
    }
    sgVector3Sub(vec, pos, base_pos);
    sgVectorCopy(tpos, base_pos);
    switch (EnemyClCheckRepelWall(tpos, size, vec, m)) {
    case EN_CL_REPEL_WALL:
    case EN_CL_REPEL_FLOOR:
        sgVectorCopy(pos, tpos);
        return 1;
    }
    return 0;
}

/* ENEMY_FEET_MODE_CLOSE: both heels straight to their targets */
// XBOX 0x0006e3e0 PC 0x0046a1e0
static void move_close(EnemyFeet *pef)
{
    sgVec4 vec;
    float d, s, dt;
    int i, f;

    dt = EnemySecondPerFrame();
    s = pef->fparam->approach_speed * pef->scale;       /* dt is forgotten: the feet go as far in a frame as they should in a second */
    f = 0;
    for (i = 0; i < 2; i++) {
        sgVector3Sub(vec, pef->target_pos[i], pef->heel_pos[i]);
        d = sgVector3NormalizeLen(vec, vec);
        if (d < s) {
            sgVectorCopy(pef->heel_pos[i], pef->target_pos[i]);
            f++;
        } else {
            sgVector3Scale(vec, vec, s);
            sgVector3Add(pef->heel_pos[i], pef->heel_pos[i], vec);
        }
    }
    if (f >= 2) pef->mode = ENEMY_FEET_MODE_FIX;
    pef->reset = 1;
}

// XBOX 0x0006e4a0 PC 0x0046a2f0
void EnemyFeetMove(EnemyFeet *pef, float (*crotch_pos)[4], float *waist_rot, float (*calf_rot)[4])
{
    sgVec4 tpos, bpos, tswing, tcross, vec, dir, npos[2], trot, nrot;
    EnemyFeetParameter *fparam;
    int i;
    float dt, d, ll, dp, tn, wr, ml, scale;

    if (!pef || pef->mode >= ENEMY_FEET_MODE_CLOSE_PRE) return;
    if (pef->mode == ENEMY_FEET_MODE_CLOSE) {
        move_close(pef);
        return;
    }
    if (pef->reset) {
        reset_pos(pef);
        sgVectorCopy(pef->old_crotch_pos[0], crotch_pos[0]);
        sgVectorCopy(pef->old_crotch_pos[1], crotch_pos[1]);
    }
    dt = EnemySecondPerFrame();
    fparam = pef->fparam;
    scale = pef->scale;
    ll = fparam->leg_length * scale;
    EnemyQuatToVectorX(tcross, waist_rot);
    if (pef->swing_mode) {
        sgMathNoise1f(&pef->swing, &pef->swing_add, 0.0f, ll * 0.03f, ll * 0.001f, 0.05f, 0.9f);
    } else {
        pef->swing_add = (pef->swing_add - pef->swing * 0.05f) * 0.9f;
        pef->swing += pef->swing_add;
    }
    sgVector3Scale(tswing, tcross, pef->swing_add);
    wr = EnemyQuatToAngle(waist_rot);
    tn = fparam->foot_thickness * scale;
    ml = fparam->approach_speed * scale * dt;

    for (i = 0; i < 2; i++) {
        sgVectorCopy(bpos, pef->hit_pos[i]);
        /* it falls, never faster than a leg's length in a second, and swings. MATCH: the parentheses turn the two sides of the sum */
        pef->move[i][1] = sgMathMinF(pef->move[i][1] + (dt * GRAVITY), ll);
        sgVector3Scale(vec, pef->move[i], dt);
        sgVector3Add(vec, vec, tswing);
        sgVector3Add(tpos, bpos, vec);
        if (check_hit(tpos, crotch_pos[i], tn, pef->mode)) {
            sgVector3Scale(pef->move[i], pef->move[i], 1.0f - fparam->attenuation);
            pef->friction[i] += dt;
            if (pef->friction[i] > pef->friction_limit[i]) {
                pef->friction[i] = 0.0f;
                pef->friction_limit[i] = sgMathRandF() + 0.5f;
            }
        } else {
            sgVector3Scale(pef->move[i], pef->move[i], 1.0f - fparam->attenuation_air);
            pef->friction[i] *= 0.5f;
        }
        /* a foot that does not cling goes along with the body */
        d = 0.5f - pef->friction[i];
        if (d > 0.0f) {
            sgVector3Sub(vec, crotch_pos[i], pef->old_crotch_pos[i]);
            sgVector3Scale(vec, vec, 0.7f);
            sgVector3Add(tpos, tpos, vec);
            sgVector3Add(bpos, bpos, vec);
            check_hit(tpos, crotch_pos[i], tn, pef->mode);
        }
        sgVectorCopy(pef->old_crotch_pos[i], crotch_pos[i]);

        /* not farther from the hips than the leg is long, and not nearer than the least */
        sgVector3Sub(dir, tpos, crotch_pos[i]);
        d = sgVector3Length(dir);
        if (d > ll) {
            sgVector3Scale(vec, dir, (ll - d) / d);
            sgVector3Add(dir, dir, vec);
            sgVector3Add(pef->move[i], pef->move[i], vec);
        }
        dp = fparam->leg_minimum * scale;
        if (d < dp) {
            sgVector3Scale(vec, dir, (dp - d) / d);
            sgVector3Add(dir, dir, vec);
            sgVector3Add(pef->move[i], pef->move[i], vec);
            if (dir[1] < 0.0f) dir[1] = -dir[1];
        }
        /* the same on the plan */
        d = sgMathSqrtF(sgSquareSum2(dir[0], dir[2]));
        dp = fparam->move_limit_maximum * scale;
        if (d > dp) {
            sgVector3Scale(vec, dir, (dp - d) / d);
            vec[1] = 0.0f;
            sgVector3Add(dir, dir, vec);
            sgVector3Add(pef->move[i], pef->move[i], vec);
        }
        if (pef->mode < ENEMY_FEET_MODE_CIRCLELIMIT) {
            dp = fparam->move_limit_minimum * scale;
            if (d < dp) {
                sgVector3Scale(vec, dir, (dp - d) / d);
                vec[1] = 0.0f;
                sgVector3Add(dir, dir, vec);
                sgVector3Add(pef->move[i], pef->move[i], vec);
            }
        }
        /* the legs trail behind the body, up to angle_limit_h to either side */
        if (pef->mode < ENEMY_FEET_MODE_CIRCLELIMIT) {
            d = sgMathAngleRegulateF(sgMathAtan2F(-dir[0], -dir[2]) - wr);
            dp = fparam->angle_limit_h;
            if (d < -dp) {
                sgQuatFromAxisAngle(trot, sg_vector_unit_y, -dp - d);
                sgQuatMulVector(dir, trot, dir);
            } else if (d > dp) {
                sgQuatFromAxisAngle(trot, sg_vector_unit_y, dp - d);
                sgQuatMulVector(dir, trot, dir);
            }
        }
        sgVector3Add(tpos, crotch_pos[i], dir);
        check_hit(tpos, crotch_pos[i], tn, pef->mode);

        /* the feet keep a foot's length between them, sideways */
        sgVector3Neg(tcross, tcross);
        sgVector3Sub(dir, pef->hit_pos[i ^ 1], tpos);
        d = sgVector3Dot(dir, tcross) + fparam->foot_size * scale;
        if (d > 0.0f) {
            sgVector3Scale(vec, tcross, d);
            sgVector3Add(tpos, tpos, vec);
            check_hit(tpos, crotch_pos[i], tn, pef->mode);
        }

        /* no faster than approach_speed, on the plan and upwards */
        sgVector3Sub(vec, tpos, bpos);
        vec[1] = 0.0f;
        d = sgVector3Length(vec);
        if (d > ml) {
            sgVector3Scale(vec, vec, (ml - d) / d);
            sgVector3Add(tpos, tpos, vec);
        }
        if (tpos[1] < bpos[1] - ml) tpos[1] = bpos[1] - ml;
        sgVectorCopy(npos[i], tpos);
    }

    ml = dt * (2.0f * PI);
    for (i = 0; i < 2; i++) {
        sgVectorCopy(pef->hit_pos[i], npos[i]);
        /* from the heel to where the toes were: the toes trail */
        EnemyQuatToVectorZ(vec, pef->foot_rot[i]);
        dp = fparam->foot_size * scale;
        sgVector3Scale(vec, vec, dp);
        sgVector3Sub(tpos, npos[i], vec);
        sgVector3Sub(dir, pef->toe_pos[i], tpos);
        dir[1] += tn;
        d = sgVector3Length(dir);
        if (d < EPSILON) sgVector3Scale(dir, sg_vector_unit_y, dp);
        else sgVector3Scale(dir, dir, dp / d);
        /* as the calf sees it, within the ankle's limits: first up and down, then sideways */
        sgQuatConjugate(trot, calf_rot[i]);
        sgQuatMulVector(dir, trot, dir);
        d = sgMathClampF(sgMathAtan2F(dir[2], dir[1]), fparam->angle_limit_fvl, fparam->angle_limit_fvh);
        if (pef->angle_v[i] < PI) d = EnemyCloseToTarget(pef->angle_v[i], d, ml);
        pef->angle_v[i] = d;
        sgQuatFromAxisAngle(nrot, sg_vector_unit_x, d - PI / 2.0f);
        sgQuatConjugate(trot, nrot);
        sgQuatMulVector(dir, trot, dir);
        d = sgVu0Atan(dir);
        dp = fparam->angle_limit_fh;
        d = sgMathClampF(d, -dp, dp);
        sgQuatFromAxisAngle(trot, sg_vector_unit_y, d);
        sgQuatMul(nrot, nrot, trot);
        sgQuatMul(pef->foot_rot[i], calf_rot[i], nrot);
        EnemyQuatToVectorZ(dir, pef->foot_rot[i]);
        sgVectorCopy(pef->hit_pos[i], npos[i]);
        dp = fparam->foot_size * scale;
        sgVector3Scale(dir, dir, dp);
        sgVectorCopy(pef->toe_pos[i], npos[i]);
        sgVector3Sub(pef->heel_pos[i], npos[i], dir);
    }
}

/* where ENEMY_FEET_MODE_CLOSE takes the heels */
// XBOX 0x0006efd0 PC 0x0046b110
void EnemyFeetSetTarget(EnemyFeet *pef, float (*target_pos)[4])
{
    int i;

    if (pef) {
        for (i = 0; i < 2; i++) sgVectorCopy(pef->target_pos[i], target_pos[i]);
    }
}

// XBOX 0x0006f010 PC 0x0046b170
void EnemyFeetGetPosAndRot(EnemyFeet *pef, float (*heel_pos)[4], float (*foot_rot)[4])
{
    sgVectorCopy(heel_pos[0], pef->heel_pos[0]);
    sgVectorCopy(heel_pos[1], pef->heel_pos[1]);
    sgQuatCopy(foot_rot[0], pef->foot_rot[0]);
    sgQuatCopy(foot_rot[1], pef->foot_rot[1]);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
