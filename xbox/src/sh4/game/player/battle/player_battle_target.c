/* sh4/game/player/battle/player_battle_target.c: which enemies Henry can aim at, and which of them he takes: the nearest one, or the next one to
   the side the right stick points to. _check_target holds the rules. The rest of the file answers questions about the enemies around him: who
   has taken hold of him, how many are near.

   All distances but ghost_dist are measured on the floor, without the height, and compared squared. 600.0f * 600.0f is 3 m, squared: METER()
   would give another last digit there. */
#include "player_battle.h"

/* the nearest ghost and its distance. Only PlayerBattleSearchNearEnemies uses them, while it looks for that ghost; nobody asks for the result */
static float ghost_dist;
static sfObj *ghost_obj;
static float dist_s;                            /* squared distance of the enemy that _check_target or _check_near_enemy looked at last */

/* Returns 1 if the enemy is there and can fight: neither on the floor nor dead or hidden. */
// XBOX 0x0013f5c0 PC 0x00541190
static int _enemy_exist(sfObj *obj)
{
    int ret = 0;
    EnemyCondition cond;

    if (!GameObjGetExistence(obj)) return 0;
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_NORMAL || cond == ENEMY_CONDITION_CAUTION || cond == ENEMY_CONDITION_CHASE || cond == ENEMY_CONDITION_ESCAPE
        || cond == ENEMY_CONDITION_BATTLE || cond == ENEMY_CONDITION_SEIZE || cond == ENEMY_CONDITION_INVINCIBLE
        || cond == ENEMY_CONDITION_RISE || cond == ENEMY_CONDITION_DAMAGE || cond == ENEMY_CONDITION_SPECIAL) ret = 1;
    return ret;
}

/* Returns 1 if a wall is in the way. Polygons that can be shot through (PERMEATE) and those of the material MUON do not count. */
// XBOX 0x0013f620 PC 0x005411f0
static int line_hit_spec(sgLine *line)
{
    int i;
    int num;
    sgPolygon *pol;
    sfMaphitSpecType spec;
    sfMaphitMaterialType matel;

    num = sfMaphitTestLine(line);
    if (!num) return 0;
    for (i = 0; i < num; i++) {
        pol = sfMaphitTestResultPolygon(i);
        spec = sfMaphitPolygonSpec(pol);
        matel = sfMaphitPolygonMaterial(pol);
        if (spec != MH_SPEC_PERMEATE && matel != MH_MATERIAL_MUON) return 1;
    }
    return 0;
}

/* Returns 1 if he can aim at this enemy. dist: the longest distance, squared; mode: TARGET_ANY, TARGET_FIGHTING, TARGET_ANY_AROUND or
   TARGET_FIGHTING_AROUND. Leaves the distance in dist_s if it gets as far as to measure it. */
// XBOX 0x0013f680 PC 0x00541250
static int _check_target(sfObj *o, float dist, int mode)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    sgVec4 pos_e;
    sgVec4 pos_d;
    sgVec4 rot_e;
    sgVec4 rot_p;
    float ht;

    /* the kind of enemy and its condition */
    if (mode == TARGET_ANY || mode == TARGET_ANY_AROUND) {
        if (!_enemy_exist(o) && !EnemyIsDying(o)) return 0;
    } else {
        if (!_enemy_exist(o)) return 0;
    }
    if (EnemyObjKind(o) == ENEMY_KIND_CELL) return 0;
    if (EnemyObjKind(o) == ENEMY_KIND_HIL && mode == TARGET_FIGHTING_AROUND) return 0;
    if (EnemyObjKind(o) == ENEMY_KIND_BUZZ && player_battle_work.special_obj) {         /* not the Buzz that is sucking his blood */
        if (o == player_battle_work.special_obj) return 0;
    }

    /* near enough, and no more than 3 m higher or lower; in two scenes 5 m */
    EnemyObjGetTargetPos(o, pos_e);
    sgVector3Sub(pos_d, pos_e, p->pos);
    dist_s = pos_d[0] * pos_d[0] + pos_d[2] * pos_d[2];
    if (dist_s > dist) return 0;
    if (gamew.stage == GAME_STAGE_SUBWAY && gamew.scene == SCENE_SB13_ESCALATOR) ht = 1000.0f * 1000.0f;
    else if (gamew.stage == GAME_STAGE_SPIRAL && gamew.scene == SCENE_ST07_WALL_MEN) ht = 1000.0f * 1000.0f;
    else ht = 600.0f * 600.0f;
    if (pos_d[1] * pos_d[1] > ht) return 0;

    /* no wall between a point 1.5 m above his feet and the enemy; the last 15 cm are left out. In one scene walls do not count */
    if (!(gamew.stage == GAME_STAGE_SPIRAL && gamew.scene == SCENE_ST07_WALL_MEN)) {
        sgVec4 peye;
        sgVec4 psub;
        sgLine line;
        float len;
        sgVec4 nom;

        sgVectorCopy(peye, p->pos);
        peye[1] -= METER(1.5f);
        sgVectorCopy(line.start, peye);
        sgVector3Sub(psub, pos_e, peye);
        len = sgVector3NormalizeLen(nom, psub);
        if (len > 31.0f) len -= 30.0f;
        else len = 1.0f;
        sgVector3Scale(psub, nom, len);
        sgVector3Add(line.end, peye, psub);
        if (line_hit_spec(&line)) return 0;
    }

    /* farther away than 3 m it must also be in front of him, at most 60 degrees to a side */
    if (dist_s < 600.0f * 600.0f || mode == TARGET_ANY_AROUND || mode == TARGET_FIGHTING_AROUND) return 1;
    rot_p[0] = sgMathSinF(p->v_rot[1]);
    rot_p[1] = 0.0f;
    rot_p[2] = sgMathCosF(p->v_rot[1]);
    rot_p[3] = 0.0f;
    pos_d[1] = 0.0f;
    pos_d[3] = 0.0f;
    sgVector3Normalize(rot_e, pos_d);
    sgVector3Normalize(rot_p, rot_p);
    if (sgVector3Dot(rot_e, rot_p) < sgMathCosF(RAD(60.0f))) return 0;
    return 1;
}

/* The same, up to 8 m away with a gun and 4 m with any other weapon. */
// XBOX 0x0013f980 PC 0x00541580
int PlayerBattleCheckTarget(sfObj *o, int mode)
{
    float dist;

    if (playerw[0].weapon_kind == ITEM_HANDGUN || playerw[0].weapon_kind == ITEM_REVOLVER) dist = METER(8.0f) * METER(8.0f);
    else dist = METER(4.0f) * METER(4.0f);
    return _check_target(o, dist, mode);
}

/* The same, with a distance of the caller's. An enemy on the floor counts too. */
// XBOX 0x0013f9c0 PC 0x005415c0
int PlayerBattleCheckTargetInDist(sfObj *o, float dist) { return _check_target(o, dist * dist, TARGET_ANY); }

/* Returns the nearest enemy he can aim at, or 0. A leech only if there is nothing else. */
// XBOX 0x0013f9f0 PC 0x005415e0
sfObj *PlayerBattleSearchEnemyNear(int mode)
{
    _PLAYER_WORK *p = &playerw[0];              /* not used. The PC program's bytes show that it was there; the Xbox's do not need it */
    float dist_s_max = 10000000.0f;             /* the smallest so far, in spite of the name; o_max is that enemy */
    sfObj *o = 0;
    sfObj *o_max = 0;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (PlayerBattleCheckTarget(o, mode)) {                 /* it also sets dist_s */
            if (EnemyObjKind(o) == ENEMY_KIND_HIL && o_max) {
                if (EnemyObjKind(o_max) != ENEMY_KIND_HIL) continue;
            }
            if (o_max && EnemyObjKind(o_max) == ENEMY_KIND_HIL && EnemyObjKind(o) != ENEMY_KIND_HIL) {
                dist_s_max = dist_s;
                o_max = o;
            } else {
                if (dist_s > dist_s_max) continue;
                dist_s_max = dist_s;
                o_max = o;
            }
        }
    }
    if (dist_s_max > 9999999.0f) return 0;
    return o_max;
}

/* Returns another target for the right stick: on the side the stick points to, the enemy with the smallest angle between it and the present
   target (or, without a target, the way he looks). If there is none on that side, one on the other. 0: there is no other enemy. */
// XBOX 0x0013faf0 PC 0x005416e0
sfObj *PlayerBattleSearchNextEnemyByStick(void)
{
    float dig_min = RAD(180.0f);
    sfObj *o = 0;
    sfObj *o_target = 0;
    sfObj *o_resv = 0;                          /* one on the wrong side */
    sgVec4 pos_e;
    sgVec4 dir_c;
    sgVec4 dir_e;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (PlayerBattleCheckTarget(o, TARGET_FIGHTING_AROUND) && o != playerw[0].target) {
            sgVec4 pos_ce;
            sgVec4 pl_center;                   /* 1.5 m above his feet */
            float lr;                           /* 1: it is to the left of the target, 0: to the right */

            EnemyObjGetTargetPos(o, pos_e);
            sgVectorCopy(pl_center, playerw[0].pos);
            pl_center[1] -= METER(1.5f);
            if (playerw[0].target) {
                /* BUG (original): this pl_center hides the one above and is never set. The direction to the present target is measured from
                   whatever lies on the stack, so left and right can be wrong and the stick can choose the wrong enemy. */
                sgVec4 pl_center;

                EnemyObjGetTargetPos(playerw[0].target, pos_ce);
                sgVector3Sub(dir_c, pos_ce, pl_center);
                sgVector3Normalize(dir_c, dir_c);
            } else {
                dir_c[0] = sgMathSinF(playerw[0].rot[1]);
                dir_c[1] = 0.0f;
                dir_c[2] = sgMathCosF(playerw[0].rot[1]);
                dir_c[3] = 0.0f;
            }
            sgVector3Sub(dir_e, pos_e, pl_center);
            sgVectorNormalize(dir_e, dir_e);
            {
                float dig_e = sgMathAtan2F(dir_e[0], dir_e[2]);
                float dig_p = sgMathAtan2F(dir_c[0], dir_c[2]);
                float dig = sgMathAngleRegulateF(dig_e - dig_p);

                if (dig > 0.0f) lr = 0.0f;
                else lr = 1.0f;
            }
            if (GamePadGetAnalogRX(0) > 0.0f && lr == 1.0f) {
                o_resv = o;
            } else if (GamePadGetAnalogRX(0) < 0.0f && lr == 0.0f) {
                o_resv = o;
            } else {
                float dot_e = sgVector3Dot(dir_c, dir_e);
                float dig_e = sgMathAcosF(dot_e);

                if (dig_e < dig_min) {
                    dig_min = dig_e;
                    o_target = o;
                }
            }
        }
    }
    if (!o_target && o_resv) o_target = o_resv;
    return o_target;
}

static int _check_battle_target(sfObj *o) { return _enemy_exist(o) != 0; }

/* Returns the nearest enemy that can fight, within 16 m, walls or not, or 0. PlayerBattleHitHoldSet takes it for the one that has just taken hold of
   him. */
// XBOX 0x0013fff0 PC 0x00541c90
sfObj *PlayerBattleSearchBattleEnemyNear(void)
{
    _PLAYER_WORK *p = &playerw[0];
    float dist_s_max = 10000000.0f;
    float dist;
    sfObj *o = 0;
    sfObj *o_max = 0;
    sgVec4 pos_e;
    sgVec4 pos_d;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (_check_battle_target(o)) {
            EnemyObjGetTargetPos(o, pos_e);
            sgVector3Sub(pos_d, pos_e, p->pos);
            dist = pos_d[0] * pos_d[0] + pos_d[2] * pos_d[2];
            if (dist > dist_s_max) continue;
            dist_s_max = dist;
            o_max = o;
        }
    }
    if (dist_s_max > 9999999.0f) return 0;
    return o_max;
}

/* Returns 1 if a ghost of the kind PICKGIRL is attacking (condition BATTLE), wherever it is. PlayerBattleHitHoldSet, which asks, takes it for the
   one that holds him. */
// XBOX 0x001400f0 PC 0x00541d80
int PlayerBattleSearchPickgirlAttack(void)
{
    sfObj *o = 0;
    int ret = 0;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (EnemyObjKind(o) == ENEMY_KIND_PICKGIRL && EnemyObjCondition(o) == ENEMY_CONDITION_BATTLE) ret = 1;
    }
    return ret;
}

/* Returns 1 if this enemy can fight, is up to 8 m away and no more than 3 m higher or lower. Walls do not count. */
// PC 0x00541dd0. The Xbox program has it only inside PlayerBattleSearchNearEnemies, its one caller.
static int _check_near_enemy(sfObj *o)
{
    _PLAYER_WORK *p = &playerw[0];
    sgVec4 pos_e;
    sgVec4 pos_d;
    float dist = METER(8.0f) * METER(8.0f);

    if (!_enemy_exist(o)) return 0;
    EnemyObjGetTargetPos(o, pos_e);
    sgVector3Sub(pos_d, pos_e, p->pos);
    dist_s = pos_d[0] * pos_d[0] + pos_d[2] * pos_d[2];
    if (dist_s > dist) return 0;
    if (pos_d[1] * pos_d[1] > 600.0f * 600.0f) return 0;
    return 1;
}

/* Returns how many enemies are near, and offers all but those of the kind CELL as something he can turn his head to. PlayerSoundSetPage calls it
   in every frame and keeps the answer in enemy_near. */
// XBOX 0x00140140 PC 0x00541e60
int PlayerBattleSearchNearEnemies(void)
{
    _PLAYER_WORK *p = &playerw[0];
    sfObj *o = 0;
    int ret = 0;
    EnemyKind enkind;

    ghost_obj = 0;
    ghost_dist = 999999.9f;
    while ((o = EnemyControlSearchObj(o)) != 0) {
        enkind = EnemyObjKind(o);
        if (enkind == ENEMY_KIND_MULTI || enkind == ENEMY_KIND_PICKGIRL || enkind == ENEMY_KIND_FLAMES
            || enkind == ENEMY_KIND_FAT || enkind == ENEMY_KIND_SCRATCH) {
            sgVec4 pos_e;
            sgVec4 sb;
            float dist;

            EnemyObjGetTargetPos(o, pos_e);
            sgVectorSub(sb, pos_e, p->pos);
            dist = sgMathSqrtF(sb[0] * sb[0] + sb[1] * sb[1] + sb[2] * sb[2]);
            if (dist < ghost_dist) {
                ghost_obj = o;
                ghost_dist = dist;
            }
        }
        if (_check_near_enemy(o) == 1) {
            ret++;
            if (EnemyObjKind(o) != ENEMY_KIND_CELL) {
                sgVec4 pos_e;

                EnemyObjGetTargetPos(o, pos_e);
                PlayerViewPointSetTarget(pos_e, pos_e, VIEW_PRIO_ENEMY);
            }
        }
    }
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
