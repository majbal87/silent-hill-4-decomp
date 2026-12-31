/* sh4/game/player/player_info.c: player_ext_info, what the enemies and the camera may know about Henry: where he is, where he looks, how he is.
   PlayerInfoSetHenry writes it once a frame, after he has moved and fought. Eileen writes her own part (eileen.c). */
#define NO_PC_FLOATS                    /* XBOX: of the files player_equip.c, player_foot.c, player_hand.c, player_info.c the Xbox program has the
                                           three numbers of sh4.h for 3 only. Which ones cannot be told from the program; that
                                           player_equip.c, player_foot.c and player_hand.c have them is a guess */
#include "player.h"
#include "enemy.h"
#include "player_battle.h"
#include <string.h>

static sgVec4 last_wp_pos;                      /* where his weapon was in the last frame; 0, 0, 0: not known */
PlayerExtInfo player_ext_info[PLAYER_MAX];

// XBOX 0x001315b0 PC 0x005325b0
void PlayerInfoAllClear(void)
{
    memset(player_ext_info, 0, sizeof(player_ext_info));
    sgVectorCopy(last_wp_pos, sg_vector_zero);
}

// XBOX 0x001315e0 PC 0x005325f0
void PlayerInfoHenrySetScene(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerExtInfo *info = &player_ext_info[0];
    EnemyMeasureResult mres;

    sgVectorCopy(info->pos, p->v_pos);
    info->dir = p->rot[1];
    info->move_dir = p->rot[1];
    sgQuatFromAxisAngle(info->rot, sg_vector_unit_y, p->rot[1]);
    sgQuatFromAxisAngle(info->move_rot, sg_vector_unit_y, p->rot[1]);
    info->eye_pos[0] = p->pos[0];
    info->eye_pos[1] = p->pos[1] - METER(1.5f);
    info->eye_pos[2] = p->pos[2];
    info->eye_pos[3] = p->pos[3];
    info->target_obj = 0;
    {
        sgVec4 vec;
        vec[0] = sgMathSinF(info->dir);
        vec[1] = 0.0f;
        vec[2] = sgMathCosF(info->dir);
        vec[3] = 0.0f;
        sgVector3Scale(vec, vec, METER(3.0f));
        sgVector3Add(info->target_pos, info->eye_pos, vec);
    }
    {
        sgVec4 vec;
        sgVector3Sub(vec, info->target_pos, info->eye_pos);
        sgVector3Normalize(info->eye_dir, vec);
    }
    if (p->life_max > 0.0f) info->hp_rate = p->life / p->life_max * 100.0f;
    else info->hp_rate = 0.0f;
    sgVectorCopy(info->weapon_pos, sg_vector_zero);
    if (EnemyMeasureFloor(&mres, info->eye_pos)) {
        sgVectorCopy(info->floor_normal, mres.normal);
        info->floor_height = mres.pos[1];
    }
    info->status = PLAYER_STAT_ABSENT;
    info->move_speed = 0.0f;
    sgVectorCopy(info->moved_speed, sg_vector_zero);
    info->weapon_kind = p->weapon_kind;
    sgVectorCopy(last_wp_pos, sg_vector_zero);
    sgVectorCopy(info->weapon_move, sg_vector_zero);
    info->weapon_speed = 0.0f;
}

/* Returns 1 if he is free to do something new: the weapon is down, nothing hurts or holds him, and he uses neither a holy item nor the sword. */
// XBOX 0x00131800 PC 0x005328c0
int PlayerInfoAccessReady(void)
{
    _PLAYER_WORK *p = &playerw[0];
    int ret = 0;
    if (p->battle_stat == PB_STAT_NONE && p->damage == PLAYER_DAMAGE_NONE && p->hold == HOLD_NONE && p->holy_stat == HOLY_STAT_NONE
        && p->sword_stat == SWORD_STAT_NONE) ret = 1;
    return ret;
}

// XBOX 0x00131840 PC 0x00532900
int PlayerInfoIsHenryRun(void)
{
    int ret = 0;
    PlayerUIWork *ui = PlayerUIGet();
    if (PlayerInfoAccessReady() && !PlayerSpearIsActive() && ui->run > 0.5f) ret = 1;
    return ret;
}

/* The enemy he turns to; 0: none, or its object is something else by now. */
// XBOX 0x001318a0 PC 0x00532960
sfObj *PlayerInfoGetTargetEnemyObj(int num)
{
    sfObj *obj = player_ext_info[num].target_obj;
    if (obj && GameObjGetType(obj) == GAME_OBJ_TYPE_ENEMY) return obj;
    return 0;
}

// XBOX 0x001318d0 PC 0x00532990
void PlayerInfoSetHenry(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui = PlayerUIGet();
    PlayerExtInfo *info = &player_ext_info[0];
    EnemyMeasureResult mres;

    /* where he is and where he looks */
    memset(info, 0, sizeof(PlayerExtInfo));
    sgVectorCopy(info->pos, p->pos);
    sgQuatFromAxisAngle(info->rot, sg_vector_unit_y, p->v_rot[1]);
    sgQuatFromAxisAngle(info->move_rot, sg_vector_unit_y, p->rot[1]);
    if (gamew.stage == GAME_STAGE_3LDK || !p->obj) {
        info->eye_pos[0] = p->pos[0];
        info->eye_pos[1] = p->pos[1] - METER(1.5f);
        info->eye_pos[2] = p->pos[2];
        info->eye_pos[3] = p->pos[3];
    } else {
        sgBone *bone = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
        sgBoneGetAbsTrans(bone, info->eye_pos);
    }
    info->dir = sgMathAngleRegulateF(p->v_rot[1]);
    info->move_dir = sgMathAngleRegulateF(p->rot[1]);
    info->target_obj = p->target;
    if (p->target) {
        EnemyObjGetCharaCenterPos(p->target, info->target_pos);
    } else {
        sgVec4 vec;
        vec[0] = sgMathSinF(info->dir);
        vec[1] = 0.0f;
        vec[2] = sgMathCosF(info->dir);
        vec[3] = 0.0f;
        sgVector3Scale(vec, vec, METER(3.0f));
        sgVector3Add(info->target_pos, info->eye_pos, vec);
    }
    {
        sgVec4 vec;
        sgVector3Sub(vec, info->target_pos, info->eye_pos);
        sgVector3Normalize(info->eye_dir, vec);
    }
    if (p->life_max > 0.0f) info->hp_rate = p->life / p->life_max * 100.0f;
    else info->hp_rate = 0.0f;
    if (p->wp_cld) sgVectorCopy(info->weapon_pos, p->wp_cld->tree_object.bounding_ball.center);
    else sgVectorCopy(info->weapon_pos, sg_vector_zero);
    if (EnemyMeasureFloor(&mres, info->eye_pos)) {
        sgVectorCopy(info->floor_normal, mres.normal);
        info->floor_height = mres.pos[1];
    }

    /* What he is doing: the first that fits. Whoever has no life left is dead from here on, however he lost it. */
    info->status = PLAYER_STAT_ABSENT;
    if (p->life == 0.0f || p->battle_stat > PB_STAT_STOP || gamew.gameover) {
        info->status = PLAYER_STAT_DEAD;
        if (p->battle_stat < PB_STAT_DEAD) p->battle_stat = PB_STAT_DEAD;
    } else if (PlayerUIMotion()) {
        info->status = PLAYER_STAT_EVENT;
    } else if (p->sword_stat) {
        info->status = PLAYER_STAT_SWORD;
    } else if (p->damage) {
        info->status = PLAYER_STAT_DAMAGE;
    } else if (p->gotmode || p->invincible) {
        info->status = PLAYER_STAT_GODMODE;
    } else if (p->battle_stat > PB_STAT_NONE && p->battle_stat < PB_STAT_FIGHT_END) {
        switch (p->battle_stat) {
        default:
            info->status = PLAYER_STAT_ABSENT;
            break;
        case PB_STAT_START:
        case PB_STAT_NEUTRAL:
            if (p->target) info->status = PLAYER_STAT_LOCK;
            else info->status = PLAYER_STAT_READY;
            break;
        case PB_STAT_NORMAL_ATTACK:
        case PB_STAT_STRONG_ATTACK:
        case PB_STAT_FINISH:
        case PB_STAT_FINISH_FROM_NONE:
            info->status = PLAYER_STAT_ATTACK;
            break;
        }
    } else if (ui->move != 0.0f || ui->side != 0.0f) {
        if (ui->silent) info->status = PLAYER_STAT_SILENT;      /* never: nothing sets silent */
        else info->status = PLAYER_STAT_MOVE;
    }

    /* how fast he and his weapon move */
    info->move_speed = ui->speed;
    info->moved_speed[0] = (p->pos[0] - p->prev_pos[0]) / sfSysEnvSPF();
    info->moved_speed[1] = (p->pos[1] - p->prev_pos[1]) / sfSysEnvSPF();
    info->moved_speed[2] = (p->pos[2] - p->prev_pos[2]) / sfSysEnvSPF();
    info->moved_speed[3] = 0.0f;
    info->weapon_kind = p->weapon_kind;
    if (p->wp_chr && p->battle_stat > PB_STAT_START) {
        sgBone *wp_bone = sgAnimeRoot(sfCharacterAnime(p->wp_chr));
        sgVec4 c_pos;
        sgBoneGetAbsTrans(wp_bone, c_pos);
        if (last_wp_pos[0] == 0.0f && last_wp_pos[1] == 0.0f && last_wp_pos[2] == 0.0f) {
            sgVectorCopy(info->weapon_move, sg_vector_zero);
            info->weapon_speed = 0.0f;
        } else {
            sgVec4 dif;
            sgVector3Sub(dif, c_pos, last_wp_pos);
            dif[3] = 0.0f;
            info->weapon_speed = sgMathSqrtF(dif[0] * dif[0] + dif[1] * dif[1] + dif[2] * dif[2]) * sfSysEnvFPS();
            sgVector3Normalize(info->weapon_move, dif);
        }
        sgVectorCopy(last_wp_pos, c_pos);
    } else {
        sgVectorCopy(last_wp_pos, sg_vector_zero);
        sgVectorCopy(info->weapon_move, sg_vector_zero);
        info->weapon_speed = 0.0f;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
