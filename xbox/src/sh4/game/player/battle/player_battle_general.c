/* sh4/game/player/battle/player_battle_general.c: the parts of a fight that all weapons share. Henry raises the weapon (Start), stands ready
   (Neutral), attacks (NormalAttack, StrongAttack), attacks an enemy on the floor (Finish) and lowers the weapon again (Stop).

   battle_anotherworld (player_battle.c) calls one of these functions in each frame, by battle_stat (PB_STAT_...). They play the motion and set
   the next battle_stat; what they return is always 0. The attacks of most weapons are in files of their own; only the stun gun and the spray use
   the ones here.

   What the player asks for is in PlayerUIWork: battle, he holds the button that keeps the weapon up; power, he holds the attack button, which
   charges a strong attack; shoot, he has let that button go, which starts the attack. The jumps by the white button (to the left) and the black
   one (to the right), for which sfPadGetTrigger is asked here, begin as the button goes down. */
#include "player_battle.h"
#include "game_effect.h"

static int stun_effect_set;                     /* 1: the stun gun gives off its spark in this frame */

static int motion_is_pipe(void);

/* Returns 1 during a low attack with a weapon that is swung like the pipe. The dog (en_hyena.c) chooses a motion by it when it is hit. */
// XBOX 0x0013c210 PC 0x0053dc70
int PlayerBattleGeneralDownBlow(void)
{
    int ret = 0;
    if (motion_is_pipe() && playerw[0].battle_stat == PB_STAT_NORMAL_ATTACK && playerw[0].anime_process == PLAYER_ANIME_ATTACK_LOW) ret = 1;
    return ret;
}

/* Returns how his legs move while the weapon is up: one of PLAYER_ANIME_LEGS_..., by the angle between the stick and the way he looks, or
   PLAYER_ANIME_STAND. With a target he goes forward or back only within 27 degrees instead of 45, and otherwise steps to the side. */
// XBOX 0x0013af60 PC 0x0053c9e0
int PlayerBattleGeneralGetSubAnim(_PLAYER_WORK *p, PlayerUIWork *ui_work)
{
    static int prev;                            /* never read */
    float thres;
    int ret;

    prev = p->anime_sub;
    if (!p->target) thres = RAD(45.0f);
    else thres = PI * 0.15f;           /* 27 degrees */

    if (ui_work->move < 0.9f) {                 /* he stands, or turns to his target on the spot */
        if (p->target) {
            sgVec4 pos_e;
            float rotdif;

            EnemyObjGetTargetPos(p->target, pos_e);
            sgVectorSub(pos_e, pos_e, p->pos);
            rotdif = sgMathAbsF(sgMathAngleRegulateF(sgMathAtan2F(pos_e[0], pos_e[2]) - p->v_rot[1]));
            if (rotdif > RAD(45.0f) * sfSysEnvSPF()) ret = PLAYER_ANIME_LEGS_TURN;
            else ret = PLAYER_ANIME_STAND;
        } else {
            ret = PLAYER_ANIME_STAND;
        }
    } else {
        float f = sgMathAngleRegulateF(ui_work->stick_rot - p->v_rot[1]);
        float a = sgMathAbsF(f);

        if (a < thres) ret = PLAYER_ANIME_LEGS_FORWARD;
        else if (a > PI - thres) ret = PLAYER_ANIME_LEGS_BACK;
        else if (f > 0.0f) ret = PLAYER_ANIME_LEGS_RIGHT;
        else ret = PLAYER_ANIME_LEGS_LEFT;
    }
    return ret;
}

/* The player has let go of the attack button: decides which attack it is, and sets battle_stat and target_mode for it. Fully charged, it is the
   strong attack; if the target lies on the floor within 1 m, the finishing one; otherwise the normal one. Called in the middle of a normal
   attack, it is the next of the same combo; so whoever wants a new combo sets PB_STAT_NEUTRAL first. */
// XBOX 0x0013b0e0 PC 0x0053cb50
void PlayerBattleGeneralSetAttack(_PLAYER_WORK *p)
{
    if (p->battle_stat == PB_STAT_NORMAL_ATTACK) player_battle_work.cancel_count++;
    else player_battle_work.cancel_count = 0;
    p->battle_stat = PB_STAT_NORMAL_ATTACK;
    player_battle_work.gun_lastshot = -1;
    PlayerSEResetWall();

    if (p->power_attack >= 100.0f && PlayerWeaponChargable(p->weapon_kind)) {
        p->battle_stat = PB_STAT_STRONG_ATTACK;
        PlayerSEResetWall();
        PlayerSetGotmode();
        p->power_attack = 0.0f;
    } else if (p->target) {
        if (PlayerBattleCheckTargetInDist(p->target, METER(1.0f))) {
            sgVec4 e_pos;

            EnemyObjGetTargetPos(p->target, e_pos);
            if (p->pos[1] - e_pos[1] < METER(0.75f) && EnemyIsDying(p->target)) {
                p->battle_stat = PB_STAT_FINISH;
                return;
            }
        }
    }

    if (PlayerWeaponIsShoot(p->weapon_kind)) PlayerBattleGunSetAttack(&playerw[0]);     /* may turn it into RELOAD or EMPTY */
    else player_battle_work.bullet = ITEM_EMPTY;
    p->target_mode = PlayerBattleSetTargetMode(p->target);
    if (player_battle_work.cancel_count == 2) p->target_mode = TARGET_MODE_LOW;     /* the third of a combo; only pipe, bat and golf clubs show it */
    if (p->power_attack > 50.0f) p->power_attack *= 0.9f;
    p->hit_reduce = 0.0f;
}

/* Begins a jump back or to a side if the player asks for one. After the button for it, STEP_START chooses the direction by the stick; the white
   button (to the left) and the black one (to the right) go straight to STEP. */
// XBOX 0x0013b260 PC 0x0053ccc0
void PlayerBattleGeneralCheckBackstep(_PLAYER_WORK *p, PlayerUIWork *ui_work)
{
    if (player_battle_work.backwalk_count == 0.0f) {
        if (ui_work->backstep == 1) {
            p->battle_stat = PB_STAT_STEP_START;
        } else if (sfPadGetTrigger(0) & SF_PAD_L1) {
            p->battle_stat = PB_STAT_STEP;
            player_battle_work.backwalk_time = 0.0f;
            player_battle_work.backwalk_angle = JUMP_LEFT;
        } else if (sfPadGetTrigger(0) & SF_PAD_R1) {
            p->battle_stat = PB_STAT_STEP;
            player_battle_work.backwalk_time = 0.0f;
            player_battle_work.backwalk_angle = JUMP_RIGHT;
        }
    }
    if (p->battle_stat == PB_STAT_STEP_START || p->battle_stat == PB_STAT_STEP) {
        if (p->weapon_kind == ITEM_CHAIN_SAW) PlayerSEStopAttackLoop();
    }
}

/* Returns 1 if his weapon is swung like the iron pipe: that one, the bat, the golf clubs and the wooden club. */
// XBOX 0x0013b310 PC 0x0053cd70
static int motion_is_pipe(void)
{
    int ret = 0;
    if (playerw[0].weapon_kind == ITEM_IRON_PIPE) ret = 1;
    else if (playerw[0].weapon_kind >= ITEM_METAL_BAT && playerw[0].weapon_kind <= ITEM_PUTTER) ret = 1;
    else if (playerw[0].weapon_kind == ITEM_CLUB) ret = 1;
    return ret;
}

/* He raises the weapon. The player can already attack or jump away before it is up, and charge a strong attack. */
// XBOX 0x0013b340 PC 0x0053cda0
int PlayerBattleGeneralStart(void)
{
    if (!playerw[0].target) {
        sfObj *target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
        if (target) {
            playerw[0].target = target;
            playerw[0].target_mode = PlayerBattleSetTargetMode(playerw[0].target);
        }
    }

    if (PlayerWeaponIsShoot(playerw[0].weapon_kind)) {
        PlayerBattleGunSetMotion();
    } else {
        switch (playerw[0].target_mode) {
        case TARGET_MODE_HIGH:
        default:
            PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_WEAPON_UP);
            break;
        case TARGET_MODE_LOW:
            PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_WEAPON_UP_LOW);
            break;
        }
    }

    if (PlayerUIGet()->shoot) {
        PlayerBattleGeneralSetAttack(&playerw[0]);
    } else if (PlayerAnimeGetEnd(&playerw[0])) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
    } else if (!PlayerUIGet()->battle) {
        playerw[0].battle_stat = PB_STAT_STOP;
    } else if (player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
    }

    if (PlayerWeaponChargable(playerw[0].weapon_kind)) {
        if (PlayerUIGet()->power) playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
        else PlayerBattlePowerAttackReduce(&playerw[0]);
    }
    return 0;
}

/* The motion in which he stands or walks with the weapon raised, for all weapons but the guns. Only the motion: move_battle in player_normal.c moves
   him, at one speed for all weapons. */
// XBOX 0x0013b470 PC 0x0053ced0
static int neutral_all(void)
{
    int sanim;

    PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_WEAPON);
    playerw[0].hit_reduce = 0.0f;
    sanim = PlayerBattleGeneralGetSubAnim(&playerw[0], PlayerUIGet());
    if (PlayerUIGet()->move == 0.0f || sanim == PLAYER_ANIME_STAND) {
        switch (playerw[0].target_mode) {
        case TARGET_MODE_HIGH:
        default:
            PlayerAnimeSetNextSub(&playerw[0], PLAYER_ANIME_READY, PLAYER_ANIME_STAND);
            break;
        case TARGET_MODE_LOW:
            PlayerAnimeSetNextSub(&playerw[0], PLAYER_ANIME_READY_LOW, PLAYER_ANIME_STAND);
            break;
        }
    } else {
        PlayerAnimeSetNextSub(&playerw[0], PLAYER_ANIME_READY_MOVE, sanim);
    }
    return 0;
}

/* He stands or walks with the weapon raised. Looks after his target, then starts what the player asks for. */
// XBOX 0x0013b500 PC 0x0053cf60
int PlayerBattleGeneralNeutral(void)
{
    if (PlayerWeaponIsShoot(playerw[0].weapon_kind)) PlayerBattleGunNeutral();
    else neutral_all();

    if (playerw[0].target_mode == TARGET_MODE_NONE) {           /* no target yet: one that can fight, or else one on the floor */
        sfObj *target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
        if (target) {
            playerw[0].target = target;
            playerw[0].target_mode = PlayerBattleSetTargetMode(playerw[0].target);
        } else {
            target = PlayerBattleSearchEnemyNear(TARGET_ANY);
            if (target) {
                playerw[0].target = target;
                playerw[0].target_mode = PlayerBattleSetTargetMode(playerw[0].target);
            }
        }
    } else {
        /* from a leech to another enemy that can fight */
        if (playerw[0].target && EnemyObjKind(playerw[0].target) == ENEMY_KIND_HIL) {
            sfObj *next_target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
            if (next_target && EnemyObjKind(next_target) != ENEMY_KIND_HIL) {
                playerw[0].target = next_target;
                playerw[0].target_mode = PlayerBattleSetTargetMode(playerw[0].target);
            }
        }
        /* drop a target he cannot aim at any more; from one on the floor to one that can fight */
        if (!playerw[0].target) {
            playerw[0].target_mode = TARGET_MODE_NONE;
        } else if (!PlayerBattleCheckTarget(playerw[0].target, TARGET_ANY_AROUND)) {
            playerw[0].target = 0;
            playerw[0].target_mode = TARGET_MODE_NONE;
        } else if (EnemyIsDying(playerw[0].target)) {
            sfObj *next_target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
            if (next_target) {
                playerw[0].target = next_target;
                playerw[0].target_mode = PlayerBattleSetTargetMode(playerw[0].target);
            }
        }
    }

    if (PlayerUIGet()->shoot) {
        PlayerBattleGeneralSetAttack(&playerw[0]);
    } else if (!PlayerUIGet()->battle) {
        playerw[0].battle_stat = PB_STAT_STOP;
    } else if (PlayerUIGet()->backstep == 1 && player_battle_work.backwalk_count == 0.0f) {     /* as in CheckBackstep */
        playerw[0].battle_stat = PB_STAT_STEP_START;
    } else if ((sfPadGetTrigger(0) & SF_PAD_L1) && player_battle_work.backwalk_count == 0.0f) {
        playerw[0].battle_stat = PB_STAT_STEP;
        player_battle_work.backwalk_time = 0.0f;
        player_battle_work.backwalk_angle = JUMP_LEFT;
    } else if ((sfPadGetTrigger(0) & SF_PAD_R1) && player_battle_work.backwalk_count == 0.0f) {
        playerw[0].battle_stat = PB_STAT_STEP;
        player_battle_work.backwalk_time = 0.0f;
        player_battle_work.backwalk_angle = JUMP_RIGHT;
    }

    if (PlayerUIGet()->move > 0.9f) playerw[0].anim_speed = 1.0f;
    if (PlayerWeaponChargable(playerw[0].weapon_kind)) {
        if (PlayerUIGet()->power) playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
        else PlayerBattlePowerAttackReduce(&playerw[0]);
    }
    return 0;
}

/* One frame of a normal attack with a weapon that has no function of its own. That is only the stun gun and the spray: the broken putter would
   come here too, but broken clubs cannot be raised. */
// XBOX 0x0013b730 PC 0x0053d190
static int normal_attack_all(void)
{
    float a_time;
    int num;

    switch (playerw[0].target_mode) {
    case TARGET_MODE_HIGH:
    default:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK);
        break;
    case TARGET_MODE_LOW:
        PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_ATTACK_LOW);
        break;
    }
    stun_effect_set = 0;
    if (player_battle_work.cancel_count == 1) playerw[0].anim_speed = 0.9f;
    else if (player_battle_work.cancel_count == 2) playerw[0].anim_speed = 0.75f;

    if (playerw[0].weapon_kind == ITEM_STUN_GUN) {
        a_time = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
        if (a_time > 0.3f && a_time < 1.4f && playerw[0].target) {      /* his hands go to the height of the target: up 20 cm or down 10 */
            sgVec4 pos_e;
            sgBone *bone;
            sgVec4 pos_wp;
            float dif;                          /* below 0: up */
            float adif;

            EnemyObjGetTargetPos(playerw[0].target, pos_e);
            bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
            sgBoneGetAbsTrans(bone, pos_wp);
            dif = pos_e[1] - pos_wp[1];
            adif = sgMathAbsF(dif);
            if (dif > METER(0.1f)) dif = METER(0.1f);
            else if (dif < METER(-0.2f)) dif = METER(-0.2f);
            if (adif > METER(0.05f)) {
                sgVec4 target;

                sgVectorCopy(target, sg_vector_zero);
                target[1] = dif;
                PlayerHandSetTarget(target, target);
            }
        }
        if (a_time > 0.8f && a_time < 0.9f) {   /* the spark, and its bluish light on everything around */
            sgBone *bone;
            sgVec4 pos_wp;
            sgVec4 col = { 0.7f, 0.85f, 1.0f, 1.0f };

            bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
            sgBoneGetAbsTrans(bone, pos_wp);
            if (!PlayerGeneralLightSet(pos_wp, col, METER(1.0f), METER(2.0f))) PlayerGeneralLightUpdatePos(pos_wp);
            stun_effect_set = 1;
        } else {
            PlayerGeneralLightOff();
        }
    }

    /* What may follow, as with the pipe: between the hit and the cancel time the next attack of the combo (not with the spray),
       after the cancel time he may walk, begin a new combo or jump away. */
    if (PlayerAnimeGetEnd(&playerw[0])) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);
        return 0;
    }
    num = playerw[0].target_mode == TARGET_MODE_LOW ? ATTACK_LOW : ATTACK_NORMAL;
    if (PlayerWeaponAfterHitTime(&playerw[0], num) && player_battle_work.cancel_count < 2 && playerw[0].weapon_kind != ITEM_SPRAY
        && !PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->shoot) {
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);        /* never: it is not the spray here */
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->move > 0.0f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->shoot) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], num) && PlayerUIGet()->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);
        return 0;
    }

    PlayerWeaponAttack(PLAYER_HENRY, WEAPON_MODE_NORMAL);
    if (PlayerWeaponChargable(playerw[0].weapon_kind) && PlayerUIGet()->power) {
        playerw[0].power_attack += PlayerWeaponChargePerFrame(playerw[0].weapon_kind);
    } else {
        PlayerBattlePowerAttackReduce(&playerw[0]);
    }
    if (PlayerWeaponAfterHitTime(&playerw[0], ATTACK_NORMAL)) {
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);
    }
    return 0;
}

/* One frame of a normal attack: calls the function for the weapon he holds. */
// XBOX 0x0013bb10 PC 0x0053d570
int PlayerBattleGeneralNormalAttack(void)
{
    if (PlayerWeaponIsShoot(playerw[0].weapon_kind)) {
        return PlayerBattleGunNormalAttack();
    } else if (playerw[0].weapon_kind == ITEM_CUTTER_KNIFE || playerw[0].weapon_kind == ITEM_WINE_BOTTLE) {
        return PlayerBattleCutterNormalAttack();
    } else if (playerw[0].weapon_kind == ITEM_WINE_BOTTLE_BROKEN) {
        return PlayerBattleBrokenBottleAttack();
    } else if (playerw[0].weapon_kind == ITEM_PICK_OF_DESPAIR || playerw[0].weapon_kind == ITEM_SCOOP
               || playerw[0].weapon_kind == ITEM_CHAIN_SAW) {
        return PlayerBattlePickNormalAttack();
    } else if (playerw[0].weapon_kind == ITEM_RUSTY_HATCHET) {
        return PlayerBattleAxNormalAttack();
    } else if (motion_is_pipe()) {
        return PlayerBattlePipeNormalAttack();
    } else {
        return normal_attack_all();
    }
}

/* One frame of a strong attack with a weapon that has no function of its own. It never runs: all weapons that can be charged
   have one. */
// XBOX 0x0013bb80 PC 0x0053d5e0
static int strong_attack_all(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();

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
    return 0;
}

/* One frame of a strong attack: calls the function for the weapon he holds. */
// XBOX 0x0013bc90 PC 0x0053d6f0
int PlayerBattleGeneralStrongAttack(void)
{
    if (playerw[0].weapon_kind == ITEM_CUTTER_KNIFE) {
        return PlayerBattleCutterStrongAttack();
    } else if (playerw[0].weapon_kind == ITEM_PICK_OF_DESPAIR || playerw[0].weapon_kind == ITEM_SCOOP
               || playerw[0].weapon_kind == ITEM_CHAIN_SAW) {
        return PlayerBattlePickStrongAttack();
    } else if (playerw[0].weapon_kind == ITEM_RUSTY_HATCHET) {
        return PlayerBattleAxStrongAttack();
    } else if (motion_is_pipe()) {
        return PlayerBattlePipeStrongAttack();
    } else {
        return strong_attack_all();
    }
}

/* He lowers the weapon. The player can interrupt it: by raising it again at any time, and when a fifth of the motion is over by walking or by
   attacking an enemy that lies on the floor. */
// XBOX 0x0013bcd0 PC 0x0053d730
int PlayerBattleGeneralStop(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();

    PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_WEAPON);
    if (PlayerWeaponIsShoot(playerw[0].weapon_kind)) {
        PlayerBattleGunSetMotion();
    } else {
        switch (p->target_mode) {
        case TARGET_MODE_HIGH:
        default:
            PlayerAnimeSetNext(p, PLAYER_ANIME_WEAPON_DOWN);
            break;
        case TARGET_MODE_LOW:
            PlayerAnimeSetNext(p, PLAYER_ANIME_WEAPON_DOWN_LOW);
            break;
        }
    }

    if (ui_work->battle) {
        p->battle_stat = PB_STAT_START;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    } else if (ui_work->move != 0.0f && PlayerAnimeOverByRatio(p, 0.2f)) {
        PlayerSESetWeapon(WEAPON_SE_END, p);
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    } else if (ui_work->shoot && !ui_work->battle && PlayerAnimeOverByRatio(p, 0.2f)) {
        sfObj *near_target = PlayerBattleSearchEnemyNear(TARGET_ANY);
        if (near_target && EnemyIsDying(near_target) && PlayerBattleCheckTargetInDist(near_target, METER(1.0f))) {
            p->target = near_target;
            p->target_mode = PlayerBattleSetTargetMode(p->target);
            p->battle_stat = PB_STAT_FINISH_FROM_NONE;
        }
    } else if (PlayerAnimeGetEnd(p)) {
        PlayerSESetWeapon(WEAPON_SE_END, p);
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    }

    PlayerBattlePowerAttackReduce(p);
    PlayerStopGotmode();
    return 0;
}

/* The same after his weapon broke (player_battle_work.cancel). Only walking interrupts it. */
// XBOX 0x0013be10 PC 0x0053d870
int PlayerBattleGeneralStopNoCancel(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();

    PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_WEAPON);
    if (PlayerWeaponIsShoot(playerw[0].weapon_kind)) {
        PlayerBattleGunSetMotion();
    } else {
        switch (p->target_mode) {
        case TARGET_MODE_HIGH:
        default:
            PlayerAnimeSetNext(p, PLAYER_ANIME_WEAPON_DOWN);
            break;
        case TARGET_MODE_LOW:
            PlayerAnimeSetNext(p, PLAYER_ANIME_WEAPON_DOWN_LOW);
            break;
        }
    }

    PlayerSESetWeapon(WEAPON_SE_END, p);
    if (ui_work->move != 0.0f && PlayerAnimeOverByRatio(p, 0.2f)) {
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
        player_battle_work.cancel = 0;
    } else if (PlayerAnimeGetEnd(p)) {
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
        player_battle_work.cancel = 0;
    }

    PlayerBattlePowerAttackReduce(p);
    PlayerStopGotmode();
    return 0;
}

/* The finishing attack at an enemy on the floor. The first half is for PB_STAT_FINISH, begun with the weapon raised: it stays raised. The second
   is for PB_STAT_FINISH_FROM_NONE: afterwards the weapon is down again, unless the player holds the button for raising it. Both can be cut short
   after 60% of the motion. */
// XBOX 0x0013bed0 PC 0x0053d930
int PlayerBattleGeneralFinish(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIWork *ui_work = PlayerUIGet();
    float ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();

    if (playerw[0].weapon_kind == ITEM_SCOOP) {
        PlayerAnimeSetNext(p, PLAYER_ANIME_FINISH_SCOOP);
    } else if (p->weapon_kind == ITEM_PICK_OF_DESPAIR) {
        PlayerAnimeSetNext(p, PLAYER_ANIME_FINISH_PICK);
    } else if (p->weapon_kind == ITEM_CHAIN_SAW) {
        PlayerAnimeSetNext(p, PLAYER_ANIME_FINISH_CHAIN);
        if (ftime > 0.75f && ftime < 1.95f) PlayerSESetBattleGeneral(PLAYER_SE_CHAINSAW, p);
        else PlayerSEStopAttackLoop();
    } else {
        PlayerAnimeSetNext(p, PLAYER_ANIME_FINISH);
    }

    PlayerWeaponAttackFinish(PLAYER_HENRY);
    if (p->target && !EnemyIsDying(p->target)) {                /* it is dead now, or gets up */
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    }

    if (p->battle_stat == PB_STAT_FINISH) {
        if (PlayerAnimeGetEnd(p)) {
            p->battle_stat = PB_STAT_NEUTRAL;
        } else if (PlayerAnimeOverByRatio(p, 0.6f)) {
            if (ui_work->shoot) {
                sfObj *near_target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
                if (near_target) {
                    p->target = near_target;
                    p->target_mode = PlayerBattleSetTargetMode(p->target);
                }
                PlayerBattleGeneralSetAttack(p);
                return 0;
            } else if (ui_work->move > 0.0f) {
                p->battle_stat = PB_STAT_NEUTRAL;
                player_battle_work.gun_lastshot = -1;
            }
        }
        return 0;
    }

    if (PlayerAnimeGetEnd(p)) {
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    } else if (PlayerAnimeOverByRatio(p, 0.6f) && ui_work->battle) {
        if (p->weapon_kind != ITEM_EMPTY && !PlayerWeaponDurabilityCheck(p->weapon_kind)) {
            sfObj *near_target;

            p->battle_stat = PB_STAT_START;
            player_battle_work.gun_lastshot = -1;
            near_target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
            if (near_target) p->target = near_target;
            else p->target = PlayerBattleSearchEnemyNear(TARGET_ANY);
            p->target_mode = PlayerBattleSetTargetMode(p->target);
            PlayerSESetWeapon(WEAPON_SE_READY, p);
        }
    } else if (PlayerAnimeOverByRatio(p, 0.6f) && ui_work->move > 0.0f) {
        p->battle_stat = PB_STAT_NONE;
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
    }

    if (p->weapon_kind == ITEM_CHAIN_SAW) {
        if (p->battle_stat == PB_STAT_NONE) PlayerSESetWeapon(WEAPON_SE_END, p);
        else PlayerSESetWeapon(WEAPON_SE_READY, p);
    }
    return 0;
}

/* Draws the stun gun's spark between its two poles, 3.7 cm apart. normal_attack_all has said whether there is one in this frame. Called after
   his hands have been moved to their place. */
// XBOX 0x0013c130 PC 0x0053dba0
void PlayerBattleStungunEffectSet(void)
{
    _PLAYER_WORK *p = &playerw[0];
    sgVec4 local_l = { -3.7f, 0.0f, 30.0f, 1.0f };              /* in the stun gun's own space */
    sgVec4 local_r = { 3.7f, 0.0f, 30.0f, 1.0f };

    if (playerw[0].weapon_kind == ITEM_STUN_GUN && playerw[0].battle_stat == PB_STAT_NORMAL_ATTACK && stun_effect_set) {
        sgBone *bone;
        StungunSparkLine line;
        sgMat4 m;

        bone = sfCharacterBone(p->wp_chr, 0);
        sgBoneGetAbsMatrix(bone, m);
        sgMatrixRotTransVector3(line.start, m, local_l);
        sgMatrixRotTransVector3(line.end, m, local_r);
        Stungun_SparkSet(0, line);
    }
}

/* 16 unused bytes in memory (0xcb6bb4; the number in the name is the PC's place); not known what they were (docs/evidence.md) */
static int unused_10a3340[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
