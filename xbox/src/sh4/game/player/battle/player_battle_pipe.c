/* sh4/game/player/battle/player_battle_pipe.c: attacks with everything that is swung like a club: iron pipe, metal bat, golf clubs, wooden club.
   (Which weapons these are: motion_is_pipe in player_battle_general.c.) Each function is one frame of such an attack; it always returns 0.

   While the weapon swings, his hands move up or down (PlayerHandSetTarget), so that it meets the target at its height. */
#include "player_battle.h"

/* The first two attacks of a combo always go high and the third low, whatever the height of the target. With the wooden club all three go high. */
// XBOX 0x0013f070 PC 0x00540c00
int PlayerBattlePipeNormalAttack(void)
{
    float a_time;
    int num;
    float ftime;

    if (player_battle_work.cancel_count < 2) playerw[0].target_mode = TARGET_MODE_HIGH;
    if (playerw[0].weapon_kind == ITEM_CLUB) playerw[0].target_mode = TARGET_MODE_HIGH;
    switch (playerw[0].target_mode) {
    case TARGET_MODE_HIGH:
    default:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK);
        break;
    case TARGET_MODE_LOW:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK_LOW);
        break;
    }

    /* each attack of a combo is slower than the one before */
    if (player_battle_work.cancel_count == 1) playerw[0].anim_speed = 0.9f * PlayerWeaponGetAnimSpeed(playerw[0].weapon_kind);
    else if (player_battle_work.cancel_count == 2) playerw[0].anim_speed = 0.75f * PlayerWeaponGetAnimSpeed(playerw[0].weapon_kind);
    else playerw[0].anim_speed = PlayerWeaponGetAnimSpeed(playerw[0].weapon_kind);

    /* for a target higher than 1.1 m above his feet he raises his hands, by 25 cm at most */
    a_time = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    if (a_time > 0.033f && a_time < 0.8f && player_battle_work.cancel_count < 2) {
        if (playerw[0].target) {
            sgVec4 pos_e;
            float dif;                          /* below 0: up */
            float adif;

            EnemyObjGetTargetPos(playerw[0].target, pos_e);
            dif = 220.0f + (pos_e[1] - playerw[0].pos[1]);          /* 220: 1.1 m; METER(1.1f) has another last digit */
            adif = sgMathAbsF(dif);
            if (dif > 0.0f) dif = 0.0f;
            else if (dif < METER(-0.25f)) dif = METER(-0.25f);
            if (adif > METER(0.05f)) {
                sgVec4 target;

                sgVectorCopy(target, sg_vector_zero);
                target[1] = dif;
                PlayerHandSetTarget(target, target);
            }
        }
    }

    if (PlayerAnimeGetEnd(&playerw[0])) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }

    /* What may follow. "shoot" before the cancel time is the next attack of the combo, of which there are three at most. After the cancel time he
       may walk, begin a new combo or jump away. */
    num = playerw[0].target_mode == TARGET_MODE_LOW;            /* ATTACK_LOW or ATTACK_NORMAL */
    ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    if (ftime > 0.4f && player_battle_work.cancel_count < 2 && !PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->shoot) {
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->move > 0.0f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->shoot) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;               /* so that SetAttack counts from 0 */
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        return 0;
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
    }

    PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_NORMAL);
    if (PlayerWeaponChargable(playerw[0].weapon_kind) && PlayerUIGet()->power) {
        playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
    } else {
        PlayerBattlePowerAttackReduce(&playerw[0]);
    }
    return 0;
}

/* Nothing can hurt him until the weapon has done its part. */
// XBOX 0x0013f3a0 PC 0x00540f50
int PlayerBattlePipeStrongAttack(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();
    float a_time;

    PlayerAnimeSetNext(p, PLAYER_ANIME_ATTACK_STRONG);
    if (PlayerWeaponAfterHitTime(p, ATTACK_STRONG)) PlayerStopGotmode();
    else PlayerSetGotmode();
    p->anim_speed = PlayerWeaponGetAnimSpeed(p->weapon_kind);

    /* his hands follow the target, by 25 cm up or down at most */
    a_time = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (a_time > 0.2f && a_time < 0.8f) {
        if (p->target) {
            sgVec4 pos_e;
            sgBone *bone;
            sgVec4 pos_wp;
            float dif;
            float adif;

            EnemyObjGetTargetPos(p->target, pos_e);
            bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
            sgBoneGetAbsTrans(bone, pos_wp);
            dif = pos_e[1] - pos_wp[1];
            adif = sgMathAbsF(dif);
            if (dif > METER(0.25f)) dif = METER(0.25f);
            else if (dif < METER(-0.25f)) dif = METER(-0.25f);
            if (adif > METER(0.05f)) {
                sgVec4 target;

                sgVectorCopy(target, sg_vector_zero);
                target[1] = dif;
                PlayerHandSetTarget(target, target);
            }
        }
    }

    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->move > 0.0f) {
        p->battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->shoot) {
        PlayerBattleGeneralSetAttack(p);
        p->anime_process = 0;
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(p, ui_work);
    }

    if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NEUTRAL;
    else PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_STRONG);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
