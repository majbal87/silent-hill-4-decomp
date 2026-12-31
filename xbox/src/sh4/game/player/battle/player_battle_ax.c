/* sh4/game/player/battle/player_battle_ax.c: Henry's attacks with the rusty hatchet. The normal one is the same as with the pick
   (player_battle_pick.c); the strong one carries him forward. */
#include "player_battle.h"

/* the strong attack: how far it carries him forward in 1/30 of a second, one number for each fifth of a second of the motion */
static float move_data[16] = { 0.0f, 0.1f, 5.6f, 7.6f, 1.7f, 5.6f, 7.5f, 9.2f, 6.0f, 3.3f, 0.7f, -1.6f, -0.4f, -1.9f, 0.0f, 0.0f };

/* Returns how far he moves in this frame, taken from the table between its two nearest numbers. */
// XBOX 0x00137f10 PC 0x00539520
static float time_to_mov(float ftime)
{
    float ret = 0.0f;
    int icount = ftoi(ftime * 5.0);
    float fcount = itof(icount);
    float f0, f1, ftt;

    if (icount < 15) {
        f0 = move_data[icount];
        f1 = move_data[icount + 1];
        ftt = 5.0f * (ftime - 0.2f * fcount);
        if (ftt > 1.0f) ftt = 1.0f;
        ret = f0 * (1.0f - ftt) + f1 * ftt;
    }
    return ret / itof(sfSysEnvFPS()) * 30.0f;
}

// XBOX 0x00137fe0 PC 0x005395c0
int PlayerBattleAxNormalAttack(void) { return PlayerBattlePickNormalAttack(); }

/* One frame of the strong attack. Until the weapon can hit no more, nothing can hurt him. After the cancel time the player may walk on, attack again
   or jump away before the motion is over. */
// XBOX 0x00137ff0 PC 0x005395d0
int PlayerBattleAxStrongAttack(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();
    float ftime;

    PlayerAnimeSetNext(p, PLAYER_ANIME_ATTACK_STRONG);
    if (PlayerWeaponAfterHitTime(p, ATTACK_STRONG)) PlayerStopGotmode();
    else PlayerSetGotmode();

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

    /* forward, however near the target is: the limits are 5 mm and 1 cm */
    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (ftime < 2.8f) {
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
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
