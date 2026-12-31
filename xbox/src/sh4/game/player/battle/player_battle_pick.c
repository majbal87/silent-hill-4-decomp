/* sh4/game/player/battle/player_battle_pick.c: Henry's attacks with the scoop, the pick of despair and the chainsaw, and the normal attack with
   the hatchet. Also the shaking of the chainsaw in his hands. */
#include "player_battle.h"
#include "sg_ikhandle.h"

static float vib_h;                             /* how far it shakes in this frame */
static float vib_f;                             /* 1 or -1: down or up, in turns (y points down) */

/* Shakes the chainsaw: moves his hands by up to 5 mm, and bone 8 half as far the other way. */
// XBOX 0x0013ec20 PC 0x005407d0
static void chain_vibration(void)
{
    float c_vib;
    sgIKHandle *h_r;
    sgIKHandle *h_l;

    vib_h = 0.5f * (1.0f + sgMathRandF());
    if (vib_f > 0.0f) vib_f = -1.0f;
    else vib_f = 1.0f;
    c_vib = vib_h * vib_f;
    h_r = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_HAND_R);
    h_l = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_HAND_L);
    {
        sgBone *bone_r;
        sgBone *bone_l;
        sgVec4 pos_r;
        sgVec4 pos_l;
        bone_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_HAND_R);
        bone_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_HAND_L);
        sgBoneGetAbsTrans(bone_r, pos_r);
        sgBoneGetAbsTrans(bone_l, pos_l);
        pos_r[1] += c_vib;
        pos_l[1] += c_vib;
        sgIKHandleSetGoalPosition(h_r, pos_r);
        sgIKHandleSetGoalPosition(h_l, pos_l);
    }
    {
        sgBone *bone;
        sgVec4 pos;
        bone = sfCharacterBone(playerw[0].obj, 8);          /* somewhere in his body; which part is not known */
        sgBoneGetAbsTrans(bone, pos);
        pos[1] -= 0.5f * c_vib;
        sgBoneSetAbsTrans(bone, pos);
    }
    sgIKHandleSolve(h_r);
    sgIKHandleSolve(h_l);
}

// XBOX 0x0013ed80 PC 0x00540920
void PlayerBattleChainVibration(void) { chain_vibration(); }

/* One frame of the normal attack. These weapons have no combo: another attack begins only after the cancel time, and from NEUTRAL, so cancel_count
   stays 0 and the two slower speeds below are never used. */
// XBOX 0x0013ed90 PC 0x00540930
int PlayerBattlePickNormalAttack(void)
{
    switch (playerw[0].target_mode) {
    case TARGET_MODE_HIGH:
    default:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK);
        break;
    case TARGET_MODE_LOW:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK_LOW);
        break;
    }

    if (player_battle_work.cancel_count == 1) playerw[0].anim_speed = 0.9f;
    else if (player_battle_work.cancel_count == 2) playerw[0].anim_speed = 0.75f;
    if (PlayerAnimeGetEnd(&playerw[0])) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->move > 0.0f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->shoot) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
        return 0;
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
    }

    PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_NORMAL);
    if (PlayerWeaponChargable(playerw[0].weapon_kind) && PlayerUIGet()->power)
        playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
    else PlayerBattlePowerAttackReduce(&playerw[0]);
    return 0;
}

/* One frame of the strong attack. Until the weapon can hit no more, nothing can hurt him. */
// XBOX 0x0013ef50 PC 0x00540ae0
int PlayerBattlePickStrongAttack(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();

    PlayerAnimeSetNext(p, PLAYER_ANIME_ATTACK_STRONG);
    if (PlayerWeaponAfterHitTime(p, ATTACK_STRONG)) PlayerStopGotmode();
    else PlayerSetGotmode();

    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->move > 0.0f) {
        p->battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->shoot) {
        PlayerBattleGeneralSetAttack(p);
        p->anime_process = 0;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(p, ATTACK_STRONG) && ui_work->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(p, ui_work);
    }
    if (PlayerAnimeGetEnd(p)) {
        p->battle_stat = PB_STAT_NEUTRAL;
        if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
    } else {
        PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_STRONG);
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
