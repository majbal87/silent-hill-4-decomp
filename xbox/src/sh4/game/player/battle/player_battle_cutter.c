/* sh4/game/player/battle/player_battle_cutter.c: attacks with the cutter knife and with a wine bottle, whole or broken.

   They are aimed by mixing two motions, one for low and one for high targets, in the ratio get_blend_ratio gives. For these weapons the time since
   the attack began is counted here (lwork.time) and not read from the animation; PlayerWeaponAttack asks for it with PlayerBattleCutterGetTime.
   Each attack function is one frame and always returns 0. */
#include "player_battle.h"

/* How far the strong motion carries him forward: units in 1/30 of a second, one number for each tenth of a second. Below 0: back */
static float move_data[20] = { 0.0f, 6.5f, 12.8f, 0.7f, 2.7f, 2.4f, 3.0f, 3.2f, -1.4f, -7.0f, -11.4f, 3.0f, -10.0f, -4.4f };
static struct {
    float time;                                 /* 0 seconds since the attack began. anim_speed slows it down like the motion, hit_reduce does not */
    float angl;                                 /* 4 the angle up to the target, from between his shoulders */
} lwork;

/* Units he moves in this frame: move_data at that time, with the numbers in between interpolated. */
// XBOX 0x001392b0 PC 0x0053acc0
static float time_to_mov(float ftime)
{
    float ret = 0.0f;
    int icount = ftoi(ftime * 10.0);
    float fcount = itof(icount);
    float f0, f1, ftt;

    if (icount < 15) {
        f0 = move_data[icount];
        f1 = move_data[icount + 1];
        ftt = 10.0f * (ftime - 0.1f * fcount);
        if (ftt > 1.0f) ftt = 1.0f;
        ret = f0 * (1.0f - ftt) + f1 * ftt;
    }
    return ret / itof(sfSysEnvFPS()) * 30.0f;
}

/* Carries him forward during the strong motion. The two limits below are units, 5 mm and 1 cm, so in practice he is never slowed down in front of
   his target. */
// XBOX 0x001397c0 PC 0x0053b1e0
static void anim_mov(void)
{
    float ftime = PlayerBattleCutterGetTime();

    if (ftime < 1.5f) {
        float mult = 1.0f;
        sgVec4 pos_e;
        sgVec4 push_vec;

        if (playerw[0].target) {
            float x;
            float z;
            float dist;

            EnemyObjGetTargetPos(playerw[0].target, pos_e);
            x = pos_e[0] - playerw[0].v_pos[0];
            z = pos_e[2] - playerw[0].v_pos[2];
            dist = sgMathSqrtF(x * x + z * z);
            if (dist < 1.0f) mult = 0.0f;
            else if (dist < 2.0f) mult = dist - 1.0f;
        }
        push_vec[0] = sgMathSinF(playerw[0].v_rot[1]);
        push_vec[1] = 0.0f;
        push_vec[2] = sgMathCosF(playerw[0].v_rot[1]);
        push_vec[3] = 0.0f;
        if (mult > 0.0f) {
            sgVector3Scale(push_vec, push_vec, mult * time_to_mov(ftime));
            PlayerUIMoveByPush(push_vec);
        }
    }
}

static void clear_lwork(void)
{
    lwork.time = 0.0f;
    lwork.angl = 0.0f;
}

// XBOX 0x00139380 PC 0x0053ad60
static void add_time(void)
{
    float mult;

    if (playerw[0].anim_speed > 0.0f) mult = PlayerAnimeGetSpeed(playerw[0].anime_process) * playerw[0].anim_speed * sfSysEnvSPF();
    else mult = PlayerAnimeGetSpeed(playerw[0].anime_process) * sfSysEnvSPF();
    lwork.time += mult;
}

// XBOX 0x001393f0 PC 0x0053ade0
float PlayerBattleCutterGetTime(void) { return lwork.time; }

/* Returns how the two motions are mixed: 0 is only the low one, 1 only the high one. The higher the target, the more. mode: WEAPON_MODE_NORMAL for
   the normal motions, WEAPON_MODE_STRONG for the strong ones. Without a target the angle of the last frame counts. */
// XBOX 0x00139400 PC 0x0053adf0
static float get_blend_ratio(int mode)
{
    sgVec4 s_point;                             /* between his shoulders */
    float angl;
    float ratio;

    {
        sgBone *sr_bone;
        sgBone *sl_bone;
        sgVec4 tmp1;
        sgVec4 tmp2;

        sr_bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_SHOULDER_R);
        sl_bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_SHOULDER_L);
        sgBoneGetAbsTrans(sr_bone, tmp1);
        sgBoneGetAbsTrans(sl_bone, tmp2);
        sgVector3Add(s_point, tmp1, tmp2);
        sgVector3Scale(s_point, s_point, 0.5f);
    }
    if (playerw[0].target) {
        float dist_xz;
        float height_sub;
        sgVec4 tmp1;

        EnemyObjGetTargetPos(playerw[0].target, tmp1);
        sgVector3Sub(tmp1, tmp1, s_point);
        dist_xz = sgMathSqrtF(tmp1[0] * tmp1[0] + tmp1[2] * tmp1[2]);
        height_sub = -tmp1[1];
        angl = sgMathAtan2F(height_sub, dist_xz);
    } else {
        angl = lwork.angl;
    }

    if (mode == WEAPON_MODE_NORMAL) {           /* 0 at 67.5 degrees down, 1 at 22.5 degrees up */
        float r = 2.0f * angl / PI;
        ratio = 0.75f + r;
        if (ratio > 1.0f) ratio = 1.0f;
        else if (ratio < 0.0f) ratio = 0.0f;
    } else {                                    /* 0 at 36 degrees down, 1 at 24 degrees up */
        float r = 3.0f * angl / PI;
        ratio = 0.6f + r;
        if (ratio > 1.0f) ratio = 1.0f;
        else if (ratio < 0.0f) ratio = 0.0f;
    }
    lwork.angl = angl;
    return ratio;
}

/* the cutter knife and the whole bottle */
// XBOX 0x00139570 PC 0x0053af90
int PlayerBattleCutterNormalAttack(void)
{
    float ratio;
    int num;

    if (playerw[0].anime_process != PLAYER_ANIME_ATTACK && playerw[0].anime_process != PLAYER_ANIME_ATTACK_LOW) clear_lwork();
    ratio = get_blend_ratio(WEAPON_MODE_NORMAL);
    PlayerAnimeSetNextLinkMode(&playerw[0], PLAYER_ANIME_ATTACK_LOW, PLAYER_ANIME_ATTACK, ratio);
    if (player_battle_work.cancel_count == 1) playerw[0].anim_speed = 0.9f;
    else if (player_battle_work.cancel_count == 2) playerw[0].anim_speed = 0.75f;
    if (lwork.time > 0.999f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }

    /* "shoot" after the hit is the next attack of the combo, of which there are three at most. The three branches after it, for the time behind
       the cancel time, are never reached: that is 1.0 for these weapons, and at 0.999 the attack is over. */
    num = playerw[0].target_mode == TARGET_MODE_LOW;            /* ATTACK_LOW or ATTACK_NORMAL */
    if (lwork.time > PlayerWeaponGetEndTime(playerw[0].weapon_kind, num) && player_battle_work.cancel_count < 2
        && lwork.time < PlayerWeaponGetCancelTime(playerw[0].weapon_kind, num) && PlayerUIGet()->shoot) {
        PlayerBattleGeneralSetAttack(&playerw[0]);
        clear_lwork();
        playerw[0].anime_process = 0;
        return 0;
    }
    if (lwork.time > PlayerWeaponGetCancelTime(playerw[0].weapon_kind, num) && PlayerUIGet()->move > 0.0f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
    } else if (lwork.time > PlayerWeaponGetCancelTime(playerw[0].weapon_kind, num) && PlayerUIGet()->shoot) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        PlayerBattleGeneralSetAttack(&playerw[0]);
        clear_lwork();
        playerw[0].anime_process = 0;
        return 0;
    } else if (lwork.time > PlayerWeaponGetCancelTime(playerw[0].weapon_kind, num) && PlayerUIGet()->battle
               && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
    }

    PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_NORMAL);
    if (PlayerWeaponChargable(playerw[0].weapon_kind) && PlayerUIGet()->power) {
        playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
    } else {
        PlayerBattlePowerAttackReduce(&playerw[0]);
    }
    add_time();
    return 0;
}

/* Only the cutter knife has a strong attack. Nothing can hurt him until the knife has done its part. */
// XBOX 0x00139900 PC 0x0053b330
int PlayerBattleCutterStrongAttack(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();
    float ratio;

    if (playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG && playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW
        && playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG_CUTTER) clear_lwork();
    ratio = get_blend_ratio(WEAPON_MODE_STRONG);
    PlayerAnimeSetNextLinkMode(&playerw[0], PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW, PLAYER_ANIME_ATTACK_STRONG_CUTTER, sgMathAbsF(ratio));
    if (lwork.time > PlayerWeaponGetEndTime(p->weapon_kind, ATTACK_STRONG)) PlayerStopGotmode();
    else PlayerSetGotmode();

    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_STRONG) && ui_work->move > 0.0f) {
        p->battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }
    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_STRONG) && ui_work->shoot) {
        PlayerBattleGeneralSetAttack(p);
        clear_lwork();
        p->anime_process = 0;
        return 0;
    }
    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_STRONG) && ui_work->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(p, ui_work);
    }

    if (lwork.time > 1.399f) p->battle_stat = PB_STAT_NEUTRAL;
    else PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_STRONG);
    anim_mov();
    add_time();
    return 0;
}

/* The broken bottle: a normal attack that uses the strong motion of the cutter knife. */
// XBOX 0x00139ac0 PC 0x0053b4f0
int PlayerBattleBrokenBottleAttack(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();
    float ratio;

    if (playerw[0].anime_process != PLAYER_ANIME_ATTACK && playerw[0].anime_process != PLAYER_ANIME_ATTACK_LOW
        && playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG && playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW
        && playerw[0].anime_process != PLAYER_ANIME_ATTACK_STRONG_CUTTER) clear_lwork();
    ratio = get_blend_ratio(WEAPON_MODE_STRONG);
    PlayerAnimeSetNextLinkMode(&playerw[0], PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW, PLAYER_ANIME_ATTACK_STRONG_CUTTER, sgMathAbsF(ratio));

    /* There is no combo. These three branches are never reached: the cancel time is 1.5, and at 1.399 the attack is over. */
    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_NORMAL) && ui_work->move > 0.0f) {
        p->battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }
    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_NORMAL) && ui_work->shoot) {
        PlayerBattleGeneralSetAttack(p);
        clear_lwork();
        p->anime_process = 0;
        return 0;
    }
    if (lwork.time > PlayerWeaponGetCancelTime(p->weapon_kind, ATTACK_NORMAL) && ui_work->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(p, ui_work);
    }

    if (lwork.time > 1.399f) p->battle_stat = PB_STAT_NEUTRAL;
    else PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_NORMAL);
    anim_mov();
    add_time();
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
