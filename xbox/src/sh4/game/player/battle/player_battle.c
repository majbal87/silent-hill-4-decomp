/* sh4/game/player/battle/player_battle.c: how Henry fights. battle_stat (PB_STAT_...) is what he is doing right now, mostly with his weapon;
   battle_anotherworld carries that out for one frame and decides what may come next and which enemy he turns to.

   PlayerBattleMain is called in every frame, in room 302 too. There he cannot fight, and only the curse, candles and his death matter.
   200 units are a meter, and y points down. */
#include "player_battle.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"     /* ORDER: brings an unused cam3_work, 108 bytes in front of this file's variables */
#include "game_effect.h"
#include "game_filter.h"
#include "game_misc.h"

/* the direction of a jump, counted from where he looks; the index is JUMP_BACK, JUMP_LEFT or JUMP_RIGHT */
static float backwalk_angle_tbl[4] = { RAD(180.0f), RAD(-90.0f), RAD(90.0f) };
PlayerBattleWork player_battle_work;

// XBOX 0x001363c0 PC 0x00537950
void PlayerBattleInitWork(void)
{
    sgVectorCopy(player_battle_work.foot_r, sg_vector_zero);
    sgVectorCopy(player_battle_work.foot_l, sg_vector_zero);
    sgVectorCopy(player_battle_work.pos_ui, sg_vector_zero);
    player_battle_work.retarget_time = 0.0f;
    player_battle_work.special_obj = 0;
    player_battle_work.special_time = 0.0f;
    player_battle_work.bullet = ITEM_EMPTY;
    player_battle_work.spot_time = 0.0f;
    player_battle_work.cancel = 0;
    player_battle_work.spray = 0;
    player_battle_work.finish_time = 0.0f;
    PlayerBattleHitInitLWork();
}

// XBOX 0x00136430 PC 0x00537a10
void PlayerBattleEnable(void) { player_battle_work.battle_disable = 0; }

// XBOX 0x00136440 PC 0x00537a20
void PlayerBattleDisable(void)
{
    player_battle_work.battle_disable = 1;
    playerw[0].battle_stat = PB_STAT_NONE;
    playerw[0].target = 0;
    playerw[0].target_mode = TARGET_MODE_NONE;
    playerw[0].sword_stat = SWORD_STAT_NONE;
    playerw[0].holy_stat = HOLY_STAT_NONE;
    playerw[0].holy_kind = ITEM_EMPTY;
}

// XBOX 0x00136470 PC 0x00537a50
int PlayerBattleIsDisable(void) { return player_battle_work.battle_disable; }
// XBOX 0x00136480 PC 0x00537a60
void PlayerBattleSetUIMove(float *pos_after) { sgVector3Sub(player_battle_work.pos_ui, pos_after, playerw[0].pos); }

// XBOX 0x001364a0
static int sfFrame30(int f);                    /* sys_env.h; this file's copy */

/* Returns TARGET_MODE_...: does he have to aim high or low? */
// XBOX 0x00136510 PC 0x00537aa0
int PlayerBattleSetTargetMode(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    sgVec4 pos_e;
    int ret;

    if (!obj) return TARGET_MODE_NONE;
    EnemyObjGetTargetPos(obj, pos_e);
    if (p->pos[1] - pos_e[1] > METER(0.75f)) ret = TARGET_MODE_HIGH;
    else ret = TARGET_MODE_LOW;
    return ret;
}

/* Prevents the idle motions: near enemies, in the whole last stage and in three other scenes. Near enemies it also keeps tire below 60, where
   he would start to pant. */
// XBOX 0x00136560 PC 0x00537af0
static void expect_dull_motion(void)
{
    if (playerw[0].enemy_near) {
        playerw[0].dull_count = 0;
        if (playerw[0].tire > 59.9f) playerw[0].tire = 59.9f;
    }
    if (gamew.stage == GAME_STAGE_LAST) {
        playerw[0].dull_count = 0;
    } else if (gamew.stage == GAME_STAGE_SUBWAY) {
        if (gamew.scene == SCENE_SB13_ESCALATOR) playerw[0].dull_count = 0;
    } else if (gamew.stage == GAME_STAGE_SPIRAL) {
        if (gamew.scene == SCENE_ST07_WALL_MEN) playerw[0].dull_count = 0;
    } else if (gamew.stage == GAME_STAGE_WATER) {
        if (gamew.scene == SCENE_MZ40_FAT && StageInfoIsLatterHalf()) playerw[0].dull_count = 0;
    }
}

/* Which way he jumps: back if the stick is at rest or points backwards (within 45 degrees), otherwise to the side it points to. */
// XBOX 0x001365f0 PC 0x00537b80
static int get_stepangle(void)
{
    int ret;
    float f;
    float a;

    if (PlayerUIGet()->move < 0.2f) return JUMP_BACK;
    f = sgMathAngleRegulateF(PlayerUIGet()->stick_rot - playerw[0].v_rot[1]);
    a = sgMathAbsF(f);
    if (a > RAD(135.0f)) ret = JUMP_BACK;
    else if (f > 0.0f) ret = JUMP_RIGHT;
    else ret = JUMP_LEFT;
    return ret;
}

// XBOX 0x00136670 PC 0x00537bf0
void PlayerBattlePowerAttackReduce(_PLAYER_WORK *p)
{
    p->power_attack -= 25.0f * sfSysEnvSPF();
    if (p->power_attack < 0.0f) p->power_attack = 0.0f;
}

/* One frame of fighting, in all stages but room 302 and the tunnel to it. The switch does what battle_stat asks for, and most states also set
   the next one. After it comes what does not belong to one state: another target, the strength gauge, the pause between two jumps, his
   breath, the spray and the stun gun. */
// XBOX 0x001366b0 PC 0x00537c30
static void battle_anotherworld(void)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    PlayerUIWork *ui_work = PlayerUIGet();
    int sub;
    int t_flag;                                 /* he pants: tired or out of breath */
    float mult;

    if (p->battle_stat != PB_STAT_NONE || (DemoPlayFlag() && DemoHalfDemo())) {
        p->dull_count = 0;
        p->dull_motion = 0;
    }

    /* Drop the target if it is gone, or if he can no longer aim at it: also if it is more than 3 m away and more than 60 degrees to a side. The
       searches at the end choose from all sides: their choice can be dropped here in the next frame, before he has turned to it. */
    if (p->target) {
        if (GameObjGetType(p->target) != GAME_OBJ_TYPE_ENEMY) p->target = 0;
        else if (!PlayerBattleCheckTarget(p->target, TARGET_ANY)) p->target = 0;
    }

    t_flag = 0;
    switch (p->battle_stat) {
    default:
    case PB_STAT_NONE:
        /* sub: how he holds himself. In pain when the curse or a Buzz (special_obj) hurts him, unless he runs */
        if ((PlayerBattleHitRangeGetTotal(PLAYER_HENRY) != 0.0f || PlayerCurseGetDamageTotal() != 0.0f) && ui_work->run == 0.0f)
            sub = PLAYER_ANIME_SUFFER;
        else if (player_battle_work.special_obj && ui_work->run == 0.0f) sub = PLAYER_ANIME_SUFFER;
        else sub = PLAYER_ANIME_STAND;
        p->autolock = 0;
        expect_dull_motion();

        if (ui_work->move != 0.0f || p->damage || sub != PLAYER_ANIME_STAND) {      /* he moves or suffers, and gets tired */
            p->tire += sfSysEnvSPF();
            if (p->tire > 74.0f) p->tire = 74.0f;
            p->dull_count = 0;
            if (sub != PLAYER_ANIME_STAND) {
                if (ui_work->move != 0.0f) {
                    PlayerAnimeSetNextSub(p, sub, PLAYER_ANIME_LEGS_FORWARD);
                } else {
                    PlayerAnimeSetNextSub(p, sub, PLAYER_ANIME_STAND);
                    PlayerFootControlSlip();
                }
            } else if (ui_work->move > 0.0f) {
                float ratio;
                if (ui_work->run > 0.0f) {
                    ratio = ui_work->run * 1.4f;
                    if (ratio > 1.0f) ratio = 1.0f;
                } else {
                    ratio = 0.0f;
                }
                PlayerAnimeSetNextLinkMode(p, PlayerAnimeGetNextMotion(ui_work), PlayerAnimeGetNextRunMotion(ui_work), ratio);
                p->anim_speed = ui_work->anim_speed;
            } else {
                PlayerAnimeSetNext(p, PlayerAnimeGetNextMotion(ui_work));
            }
        } else {                                /* he rests */
            p->tire -= 1.5f * sfSysEnvSPF();
            if (p->tire < 0.0f) p->tire = 0.0f;
            if (p->tire < 60.0f) p->tire *= 0.998f;
            if (p->tire > 66.0f) {
                PlayerAnimeSetNext(p, PLAYER_ANIME_OUT_OF_BREATH);
                p->dull_count = 0;
                p->dull_motion = 0;
                t_flag = 1;
            } else if (p->tire > 60.0f) {
                PlayerAnimeSetNext(p, PLAYER_ANIME_TIRED);
                p->dull_count = 0;
                p->dull_motion = 0;
                t_flag = 1;
            } else {
                p->dull_count++;
                if (p->dull_count > 540) {      /* he has stood still for a while: an idle motion, from his weapon's list of eight */
                    if (PlayerBattleHitRangeGetTotal(PLAYER_HENRY) != 0.0f && PlayerCurseGetDamageTotal() != 0.0f) {
                        PlayerAnimeSetNextSub(p, PLAYER_ANIME_STAND, PLAYER_ANIME_SUFFER);
                    } else {
                        PlayerAnimeSetNext(p, PlayerAnimeGetDullMotion(p));
                    }
                    if (PlayerAnimeGetEnd(p)) {
                        p->dull_count = 0;
                        p->dull_motion = 0;
                        p->dulls = (p->dulls + 1) % 8;
                    }
                } else {
                    PlayerAnimeSetNext(p, PlayerAnimeGetNextMotion(ui_work));
                    PlayerFootControlSlip();
                    p->dull_motion = 0;
                    if (sgMathRandI() % 27 == 0) p->dulls = (p->dulls + 1) % 8;
                }
            }
        }

        /* what the player asks for: a holy item, the weapon, a finishing attack, a sword for a ghost */
        if (ui_work->curse) {
            p->holy_stat = HOLY_STAT_BEGIN;
            p->holy_kind = ui_work->curse;
            p->battle_stat = PB_STAT_NONE;
        } else if (ui_work->battle) {
            if (p->weapon_kind != ITEM_EMPTY && !PlayerWeaponDurabilityCheck(p->weapon_kind) && ui_work->run < 0.2f) {
                p->battle_stat = PB_STAT_START;
                player_battle_work.gun_lastshot = -1;
                p->target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING);
                if (!p->target) p->target = PlayerBattleSearchEnemyNear(TARGET_ANY);
                p->target_mode = PlayerBattleSetTargetMode(p->target);
                PlayerSESetWeapon(WEAPON_SE_READY, p);
                break;
            }
        } else if (ui_work->power) {            /* the finishing attack, without raising the weapon first, if the nearest enemy lies within 1 m */
            sfObj *near_target = PlayerBattleSearchEnemyNear(TARGET_ANY);
            if (near_target) {
                sgVec4 e_pos;
                EnemyObjGetTargetPos(near_target, e_pos);
                if (p->pos[1] - e_pos[1] < METER(0.75f) && EnemyIsDying(near_target) && PlayerBattleCheckTargetInDist(near_target, METER(1.0f))) {
                    if (EnemyBattleHP(near_target) > 0.0f || (ui_work->power_last && player_battle_work.finish_time == 0.0f)) {
                        p->target = near_target;
                        p->target_mode = PlayerBattleSetTargetMode(p->target);
                        p->battle_stat = PB_STAT_FINISH_FROM_NONE;
                        player_battle_work.finish_time = 1.5f;
                    }
                    break;
                }
            }
        } else if (ui_work->finisher) {
            sfObj *g_obj = PlayerSwordCheckGhostFinish();
            if (g_obj) {
                int fh = EnemyGhostFinish(g_obj);
                switch (fh) {
                case EN_GHOST_FINISH_YES:       /* it stays down: he pins it to the floor */
                    p->sword_stat = SWORD_STAT_DRAW;
                    p->battle_stat = PB_STAT_NONE;
                    PlayerSwordSetTarget(g_obj);
                    PlayerSetGotmode();
                    break;
                case EN_GHOST_FINISH_LATE:      /* It is getting up already, and he would miss. Never happens:
                                                   PlayerSwordCheckGhostFinish returns only ghosts that still lie there */
                    p->sword_stat = SWORD_STAT_MISS_DRAW;
                    p->battle_stat = PB_STAT_NONE;
                    PlayerSwordSetTarget(g_obj);
                    PlayerSetGotmode();
                    break;
                }
            }
        } else {
            p->holy_stat = HOLY_STAT_NONE;
            p->battle_stat = PB_STAT_NONE;
        }

        PlayerBattlePowerAttackReduce(p);
        if (ui_work->run < 0.2f) PlayerFootAboveFloor();
        if (player_battle_work.finish_time != 0.0f) {
            player_battle_work.finish_time -= sfSysEnvSPF();
            if (player_battle_work.finish_time < 0.0f) player_battle_work.finish_time = 0.0f;
        }
        p->target = 0;
        break;

    case PB_STAT_START:
        PlayerBattleGeneralStart();
        PlayerFootAboveFloor();
        break;
    case PB_STAT_NEUTRAL:
        PlayerBattleGeneralNeutral();
        PlayerFootAboveFloor();
        break;
    case PB_STAT_NORMAL_ATTACK:
        PlayerBattleGeneralNormalAttack();
        PlayerFootAboveFloor();
        break;
    case PB_STAT_STRONG_ATTACK:
        PlayerBattleGeneralStrongAttack();
        PlayerFootAboveFloor();
        break;
    case PB_STAT_FINISH:
        PlayerBattleGeneralFinish();
        PlayerFootAboveFloor();
        break;
    case PB_STAT_FINISH_FROM_NONE:
        PlayerBattleGeneralFinish();
        PlayerFootAboveFloor();
        break;

    case PB_STAT_EMPTY:
        PlayerSESetBattleGeneral(PLAYER_SE_GUN_EMPTY, p);
        switch (p->target_mode) {
        case TARGET_MODE_HIGH:
        default:
            PlayerAnimeSetNext(p, PLAYER_ANIME_EMPTY);
            break;
        case TARGET_MODE_LOW:
            PlayerAnimeSetNext(p, PLAYER_ANIME_EMPTY_LOW);
            break;
        }
        PlayerFootAboveFloor();
        if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NEUTRAL;
        break;

    case PB_STAT_STEP_START:
        player_battle_work.backwalk_time = 0.0f;
        player_battle_work.backwalk_angle = get_stepangle();
        PlayerSetGotmode();
        p->battle_stat = PB_STAT_STEP;
        /* fall through */
    case PB_STAT_STEP: {
        float god_time;
        switch (player_battle_work.backwalk_angle) {
        default:
            PlayerAnimeSetNextSub(p, PLAYER_ANIME_READY_MOVE, PLAYER_ANIME_LEGS_JUMP_BACK);
            break;
        case JUMP_LEFT:
            PlayerAnimeSetNext(p, PlayerWeaponGetSidestepAnim(SIDESTEP_LEFT));
            break;
        case JUMP_RIGHT:
            PlayerAnimeSetNext(p, PlayerWeaponGetSidestepAnim(SIDESTEP_RIGHT));
            break;
        }
        sgVectorCopy(p->rot, p->v_rot);

        /* Nothing can hurt him in the first part of the jump. Only after the button for it: STEP_START switches that on, but the jumps by
           the white button (to the left) and the black one (to the right) begin at STEP. */
        if (GameGetGameLevel() <= ACTION_LEVEL_NORMAL) {
            if (player_battle_work.backwalk_angle != JUMP_BACK) god_time = 0.35f;
            else god_time = 0.5f;
        } else {
            if (player_battle_work.backwalk_angle != JUMP_BACK) god_time = 0.35f;
            else god_time = 0.45f;
        }
        if (player_battle_work.backwalk_time > god_time) PlayerStopGotmode();

        /* hospital, scene 12: the floor of flesh holds him back (hit_reduce, set here when the jump begins), and the jump gets shorter and slower */
        mult = 1.0f;
        if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == SCENE_HS12_FLESH_FLOOR) {
            if (player_battle_work.backwalk_time < 0.04f) p->hit_reduce = 10.0f;
            else if (player_battle_work.backwalk_time < 0.6f) mult = 0.5f;
            if (p->hit_reduce > 2.0f) mult = 1.0f / p->hit_reduce;
        }

        /* His speed. Back: the same all the way. To a side: fast, then slow, then none, and the foot on that side is kept in place. */
        if ((player_battle_work.backwalk_angle == JUMP_BACK && player_battle_work.backwalk_time < 0.6f)
            || (player_battle_work.backwalk_angle == JUMP_LEFT && player_battle_work.backwalk_time < 0.7f && player_battle_work.backwalk_time > 0.066f)
            || (player_battle_work.backwalk_angle == JUMP_RIGHT && player_battle_work.backwalk_time < 0.7f && player_battle_work.backwalk_time > 0.066f)) {
            float n_rot = p->v_rot[1] + backwalk_angle_tbl[player_battle_work.backwalk_angle];
            sgVec4 tmp;
            if (player_battle_work.backwalk_angle != JUMP_BACK) {
                if (player_battle_work.backwalk_time < 0.233f) {
                    mult *= METER(4.25f) * sfSysEnvSPF();
                } else if (player_battle_work.backwalk_time < 0.3f) {
                    mult *= METER(1.0f) * sfSysEnvSPF();
                } else {
                    mult = 0.0f;
                    if (player_battle_work.backwalk_angle == JUMP_LEFT) PlayerFootControlBattleSlip(SLIP_FOOT_LEFT);
                    else PlayerFootControlBattleSlip(SLIP_FOOT_RIGHT);
                }
            } else {
                mult *= METER(3.75f) * sfSysEnvSPF();
            }
            tmp[0] = mult * sgMathSinF(n_rot);
            tmp[1] = 0.0f;
            tmp[2] = mult * sgMathCosF(n_rot);
            tmp[3] = 0.0f;
            PlayerUISetPushTarget(tmp);
        }

        if (p->hit_reduce > 2.0f) player_battle_work.backwalk_time += sfSysEnvSPF() / p->hit_reduce;
        else player_battle_work.backwalk_time += sfSysEnvSPF();
        if ((player_battle_work.backwalk_angle == JUMP_BACK && player_battle_work.backwalk_time > 0.8f)
            || (player_battle_work.backwalk_angle != JUMP_BACK && player_battle_work.backwalk_time > 0.933f)) {      /* the jump is over */
            p->battle_stat = PB_STAT_NEUTRAL;
            PlayerStopGotmode();
            player_battle_work.backwalk_time = 0.0f;
            player_battle_work.backwalk_count = 0.5f;
            PlayerUIClearLWork();
        }
        if ((player_battle_work.backwalk_angle == JUMP_BACK && player_battle_work.backwalk_time > 0.6f)
            || (player_battle_work.backwalk_angle != JUMP_BACK && player_battle_work.backwalk_time > 0.5f)) {        /* from here on he may attack */
            if (ui_work->shoot) {
                PlayerStopGotmode();
                player_battle_work.backwalk_time = 0.0f;
                player_battle_work.backwalk_count = 0.5f;
                PlayerUIClearLWork();
                PlayerBattleGeneralSetAttack(p);
            }
        }
        break;
    }

    case PB_STAT_ITEM_UP:
        PlayerAnimeSetNext(p, PlayerUIGetItemGetMotion());
        if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NONE;
        break;
    case PB_STAT_ITEM_DOWN:                     /* stops at frame 28 and stays down until PlayerUISetItemMotionEnd */
        PlayerAnimeSetNext(p, PlayerUIGetItemGetMotion());
        p->target = 0;
        p->target_mode = TARGET_MODE_NONE;
        if (sgAnimeCurrentFrame(p->anim_frame) >= sfFrame30(28)) sgAnimeSetCurrentFrame(p->anim_frame, sfFrame30(28));
        break;

    case PB_STAT_RELOAD: {
        float ftime;
        PlayerAnimeSetNext(p, PLAYER_ANIME_RELOAD);
        ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
        if (ftime > 1.0f) PlayerSESetBattleGeneral(PLAYER_SE_RELOAD, p);
        if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NEUTRAL;
        if (p->weapon_kind == ITEM_REVOLVER) p->anim_speed = 1.2f;
        else p->anim_speed = 1.5f;
        break;
    }
    case PB_STAT_RELOAD_FROM_NONE: {
        float ftime;
        PlayerAnimeSetNext(p, PLAYER_ANIME_RELOAD);
        ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
        if (ftime > 1.0f) PlayerSESetBattleGeneral(PLAYER_SE_RELOAD, p);
        if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NONE;
        if (p->weapon_kind == ITEM_REVOLVER) p->anim_speed = 0.7f;
        break;
    }

    case PB_STAT_REEQUIP:
        if (p->weapon_kind == ITEM_CHAIN_SAW) PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_CHAIN_START);
        else PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE);
        if (PlayerAnimeGetEnd(p)) {
            if (p->weapon_kind == ITEM_CHAIN_SAW || p->weapon_kind == ITEM_SCOOP || p->weapon_kind == ITEM_PICK_OF_DESPAIR) {
                p->battle_stat = PB_STAT_EQUIP_HEAVY;
            } else {
                p->battle_stat = PB_STAT_NONE;
            }
        }
        break;
    case PB_STAT_EQUIP_HEAVY:
        switch (p->weapon_kind) {
        case ITEM_SCOOP:
            PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_SCOOP);
            break;
        case ITEM_PICK_OF_DESPAIR:
            PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_PICK);
            break;
        case ITEM_CHAIN_SAW:
            PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_CHAIN);
            break;
        default:
            PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_CHAIN);
            break;
        }
        if (PlayerAnimeGetEnd(p)) p->battle_stat = PB_STAT_NONE;
        break;
    case PB_STAT_EQUIP:
        if (p->weapon_kind == ITEM_CHAIN_SAW) PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE_CHAIN_START);
        else PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE);
        PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
        if (PlayerAnimeGetEnd(p)) {
            if (p->weapon_kind == ITEM_CHAIN_SAW || p->weapon_kind == ITEM_SCOOP || p->weapon_kind == ITEM_PICK_OF_DESPAIR) {
                p->battle_stat = PB_STAT_EQUIP_HEAVY;
            } else {
                p->battle_stat = PB_STAT_NONE;
            }
        }
        break;
    case PB_STAT_STOP:
        if (player_battle_work.cancel) PlayerBattleGeneralStopNoCancel();
        else PlayerBattleGeneralStop();
        p->autolock = 0;
        break;

    case PB_STAT_DEAD: {
        float h;
        float ftime;
        PlayerAnimeSetNext(p, PLAYER_ANIME_DIE);
        PlayerSEStopDamageLoop();
        PlayerSEStopBattleLoop();
        PlayerSEStopAttackLoop();
        PlayerWeaponRemoveCldEntry(p);
        p->target = 0;
        h = PlayerGetFloorHeight(50.0f, 100.0f);
        if (h > -100000.0f) p->pos[1] = h;
        PlayerFootControlBattleSlip(SLIP_FOOT_RIGHT);
        ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
        if (ftime < 1.533f) {                   /* nothing in the first two parts of the motion */
        } else if (ftime < 4.433f) {
        } else if (ftime < 5.9f) {
            PlayerSESetDie();
        } else {
            PlayerBattleDamageSetAngleForDeath();
        }
        GameFilterNoiseSetTarget(0x80, 0x80, 0x60, 1, 0x80);
        if (PlayerAnimeOverByRatio(p, 0.92f)) {
            GameSetGameOver();
            p->battle_stat = PB_STAT_GAMEOVER;
        }
        break;
    }
    case PB_STAT_GAMEOVER:
        PlayerAnimeSetNext(p, PLAYER_ANIME_DIE);
        GameFilterNoiseSetTarget(0x80, 0x80, 0x60, 1, 0x80);
        break;
    }

    /* Another target, once a second at most, while the weapon is raised. If ui_work->retarget is set: the nearest enemy
       that can still fight, or else a leech or one on the floor. By the right stick: the next one on that side, or else one on the other. */
    if (ui_work->retarget && p->battle_stat > PB_STAT_NONE && p->battle_stat < PB_STAT_FINISH && player_battle_work.retarget_time == 0.0f) {
        sfObj *r_target = PlayerBattleSearchEnemyNear(TARGET_FIGHTING_AROUND);
        if (r_target) {
            p->target = r_target;
            player_battle_work.retarget_time = 1.0f;
            if (p->battle_stat < PB_STAT_NORMAL_ATTACK) p->target_mode = PlayerBattleSetTargetMode(p->target);
        } else {
            r_target = PlayerBattleSearchEnemyNear(TARGET_ANY_AROUND);
            if (r_target) {
                p->target = r_target;
                player_battle_work.retarget_time = 1.0f;
                if (p->battle_stat < PB_STAT_NORMAL_ATTACK) p->target_mode = PlayerBattleSetTargetMode(p->target);
            }
        }
    } else if (ui_work->rstick && p->battle_stat > PB_STAT_NONE && p->battle_stat < PB_STAT_FINISH && player_battle_work.retarget_time == 0.0f) {
        sfObj *r_target = PlayerBattleSearchNextEnemyByStick();
        if (r_target) {
            p->target = r_target;
            player_battle_work.retarget_time = 1.0f;
            if (p->battle_stat < PB_STAT_NORMAL_ATTACK) p->target_mode = PlayerBattleSetTargetMode(p->target);
        }
    }

    /* how far a strong attack is charged */
    if (p->power_attack > 1.0f) {
        if (p->power_attack > 100.0f) p->power_attack = 100.0f;
        miscGaugeChargeValSet(p->power_attack);
    } else {
        miscGaugeChargeValSet(0.0f);
    }
    if (p->battle_stat >= PB_STAT_DEAD || p->power_attack < 0.0f) {
        miscGaugeChargeValSet(0.0f);
        p->power_attack = 0.0f;
    }

    if (p->battle_stat < PB_STAT_NORMAL_ATTACK && p->cld_entry) PlayerWeaponRemoveCldEntry(p);      /* not attacking: the weapon hurts nobody */

    /* the time until he may jump again */
    if (player_battle_work.backwalk_count > 0.0f) {
        player_battle_work.backwalk_count -= sfSysEnvSPF();
        if (player_battle_work.backwalk_count < 0.0f) player_battle_work.backwalk_count = 0.0f;
    } else {
        player_battle_work.backwalk_count = 0.0f;
    }

    if (t_flag) PlayerSESetTire();
    else PlayerSEResetTire();

    /* the mist of the spray, for as long as the attack can hit */
    if (p->weapon_kind == ITEM_SPRAY) {
        if (p->battle_stat == PB_STAT_NORMAL_ATTACK) {
            float ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
            if (ftime > 0.1f + PlayerWeaponGetStartTime(p->weapon_kind, ATTACK_NORMAL) && ftime < PlayerWeaponGetEndTime(p->weapon_kind, ATTACK_NORMAL)
                && (p->anime_process == PLAYER_ANIME_ATTACK || p->anime_process == PLAYER_ANIME_ATTACK_LOW)) {
                sgBone *bone;
                sgVec4 pos;
                sgVec4 rot;
                sgVec4 speed;
                sgMat4 m;
                sgVec4 local_pos = { 35.0f, 15.0f, 12.0f, 1.0f };       /* where the mist begins, measured from the hand */
                sgVec4 q;

                bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
                sgBoneGetAbsMatrix(bone, m);
                sgMatrixRotTransVector3(pos, m, local_pos);
                sgBoneGetAbsRot(bone, rot);
                sgQuatFromAxisAngle(q, sg_vector_unit_z, RAD(45.0f));
                sgQuatMul(rot, rot, q);
                sgQuatMulVector(speed, rot, sg_vector_unit_x);
                sgVector3Normalize(speed, speed);
                sgVector3Scale(speed, speed, METER(7.0f));
                PlayerSplay_PosAndSpeedSet(pos, speed, 0);
                if (!player_battle_work.spray) {
                    player_battle_work.spray = 1;
                    PlayerSplay_Start(0);
                }
            } else if (player_battle_work.spray) {
                player_battle_work.spray = 0;
                PlayerSplay_Stop(0);
            }
        } else if (player_battle_work.spray) {
            player_battle_work.spray = 0;
            PlayerSplay_Stop(0);
        }
    }

    if (p->weapon_kind == ITEM_STUN_GUN && p->battle_stat != PB_STAT_NORMAL_ATTACK) PlayerGeneralLightOff();
}

/* Henry dies in room 302, seen through his own eyes: the view tilts a little toward level and sinks a little. After four seconds the game is
   over. */
// XBOX 0x00137860 PC 0x00538e90
static void gameover_3ldk(void)
{
    static float count;                         /* seconds until the game is over */
    static float acc;                           /* the speed of the fall */
    _PLAYER_WORK *p = &playerw[0];

    p->eyerot[0] = 0.0f;
    if (p->battle_stat == PB_STAT_DEAD) {
        count = 4.0f;
        acc = 0.0f;
        p->battle_stat = PB_STAT_GAMEOVER;
        PlayerUIMotionStart();
        return;
    }

    GameFilterNoiseSetTarget(0x80, 0x80, 0x60, 1, 0x80);
    PlayerSESetPan();
    PlayerSESetDie();
    if (count < 3.25f && count > 2.9f) {
        float acc_frame;
        acc += METER(2.0f) * sfSysEnvSPF();
        if (acc > METER(0.75f)) acc = METER(0.75f);
        acc_frame = acc * sfSysEnvSPF();
        p->pos[1] += acc_frame;
        p->v_pos[1] += acc_frame;
    }
    if (count > 3.1f) {
        sgVec4 cam_z;
        float crt;
        sfCameraGetDirZ(cam_z);
        crt = sgMathAsinF(-1.0f * cam_z[1]);
        p->eyerot[0] = crt * 0.99f + 0.00031415926f - crt;      /* 1% nearer to level in each frame */
    }
    count -= sfSysEnvSPF();
    if (count < 0.0f) GameSetGameOver();
}

/* One frame of everything about Henry's fighting. First the spears of the last fight, then what hurts him: hits and the curse (for a Buzz that
   sucks his blood, only the splashes are made here). Then, unless a spear keeps him busy, one of these: the sword, a hit he has taken, a holy
   item, or the fight itself. */
// XBOX 0x00137a20 PC 0x00539030
void PlayerBattleMain(void)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    PlayerUIWork *ui_work = PlayerUIGet();
    int spear_stat;
    float tot;
    float tot_back;

    if (PlayerBattleIsDisable()) return;

    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS02_CHAMBER && p->holy_stat == HOLY_STAT_NONE && p->battle_stat == PB_STAT_NONE)
        spear_stat = PlayerSpearMain();
    else spear_stat = 0;
    PlayerWeaponHitClear();
    PlayerBattleHitSearchAttack();

    if (player_battle_work.special_obj && gameInAnotherWorld() == 1) {
        if (EnemyObjCondition(player_battle_work.special_obj) != ENEMY_CONDITION_BATTLE) player_battle_work.special_obj = 0;
        else PlayerBattleDamageBuzzBloodsuck();
    }

    /* the curse: near ghosts and haunted places he is hurt every five seconds, unless he wears the medallion (see player_battle_curse.c) */
    tot_back = PlayerCurseGetDamageTotal();
    tot = PlayerCurseDamageSpotProc(p);
    if (tot > 0.0f) GamePadVibKindSet(PAD_VIB_CURSE);
    if (tot == 0.0f || tot < 0.0f) PlayerSEStopDareaLoop();
    if (tot > 0.0f && p->gotmode == 0 && spear_stat == 0 && !GameItemIsEquipSaintMedallion()) {
        player_battle_work.spot_time += sfSysEnvSPF();
        if (player_battle_work.spot_time > 5.0f) {
            float c_dam;
            player_battle_work.spot_time = 0.0f;
            c_dam = 5.0f * tot * itof(sfSysEnvFPS());
            if (c_dam > 50.0f) c_dam = 50.0f;

            /* both ways do the same, but for how red the picture gets */
            if (gameInAnotherWorld() == 1) {
                if (PlayerDamage(PLAYER_HENRY, c_dam)) p->battle_stat = PB_STAT_DEAD;
                GamePadVibKindSet(PAD_VIB_HURT);
                PlayerCurseSet2DCurrent(128.0f);
            } else {
                if (PlayerDamage(PLAYER_HENRY, c_dam)) p->battle_stat = PB_STAT_DEAD;
                GamePadVibKindSet(PAD_VIB_HURT);
                PlayerCurseSet2DCurrent(228.0f);
            }
        }
        PlayerCurseSetNoiseFilter();
        if (tot_back == 0.0f) PlayerSESetDamageArea(PLAYER_SE_CURSE, p);
    } else if (player_battle_work.spot_time > 0.0f) {
        player_battle_work.spot_time -= 0.6f * sfSysEnvSPF();
        if (player_battle_work.spot_time < 0.0f) player_battle_work.spot_time = 0.0f;
    }
    PlayerCurseSet2DEffect();
    PlayerBattleHitDecreseNoHitTime();

    {                                           /* Places that do damage. The game never sets one, so tot is always 0 here */
        float tot = PlayerBattleHitRangeProc(PLAYER_HENRY);
        if (tot > 0.0f && p->gotmode == 0) {
            if (PlayerDamage(PLAYER_HENRY, tot)) {
                if (gameInAnotherWorld() == 1) p->battle_stat = PB_STAT_DEAD;
                else p->battle_stat = PB_STAT_DEAD;             /* the same */
            }
            GameFilterNoiseSetTarget(0x80, 0x80, 0x18, 0, 0);           /* never reached, as tot is always 0 */
        } else {
            PlayerBattleHitRangeInit();
        }
    }
    PlayerBattleHitRangeClear();

    if (spear_stat == 0) {
        if (p->sword_stat) {
            PlayerSwordStatMain();
        } else if (p->damage && p->battle_stat < PB_STAT_DEAD) {
            PlayerBattleDamageProc();
        } else if (gameInAnotherWorld() == 1) {
            if (p->holy_stat) PlayerBattleHolyItemMain(p);
            else battle_anotherworld();
        } else if (gamew.stage == GAME_STAGE_3LDK) {
            if (p->battle_stat >= PB_STAT_DEAD) {
                gameover_3ldk();
            } else if (p->holy_stat == HOLY_STAT_NONE) {
                if (ui_work->curse) {
                    p->holy_stat = HOLY_STAT_BEGIN;
                    p->holy_kind = ui_work->curse;
                    p->battle_stat = PB_STAT_NONE;
                }
            } else {
                PlayerBattleHolyItemMain3LDK(p);
            }
        }
    }

    PlayerCurseSetHolyAll();
    PlayerBattleHolyItemProceedBG();
    if (p->weapon_kind == ITEM_SPRAY && (p->damage || p->hold || p->battle_stat != PB_STAT_NORMAL_ATTACK)) {
        if (player_battle_work.spray) {
            player_battle_work.spray = 0;
            PlayerSplay_Stop(0);
        }
    }
    if (p->weapon_kind == ITEM_STUN_GUN && p->battle_stat != PB_STAT_NORMAL_ATTACK) PlayerGeneralLightOff();

    PlayerSEPostBattleGeneral();
    PlayerSoundSetPage();
    if (p->weapon_kind == ITEM_CHAIN_SAW) {
        if (p->battle_stat == PB_STAT_NONE && p->anime_process == PLAYER_ANIME_DULL_CHAIN) {       /* the idle motion in which he starts the chainsaw */
            float ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
            if (ftime < 5.0f) PlayerSESetWeapon(WEAPON_SE_READY, p);
            else PlayerSESetWeapon(WEAPON_SE_END, p);
            if (ftime > 1.1f && ftime < 3.6f) PlayerSESetBattleGeneral(PLAYER_SE_CHAINSAW, p);
            else PlayerSEStopAttackLoop();
            PlayerSECheckChainsawVib();
        } else {
            PlayerSECheckWeapon(p);
        }
    } else {
        PlayerSECheckWeapon(p);
    }
    if (p->weapon_kind == ITEM_CHAIN_SAW
        && ((p->battle_stat > PB_STAT_NONE && p->battle_stat < PB_STAT_FINISH_FROM_NONE) || p->battle_stat == PB_STAT_STEP
            || p->anime_process == PLAYER_ANIME_DULL_CHAIN)) {
        PlayerBattleChainVibration();
    }
}

/* May he reload now? Returns 0 if he is busy with something else. In room 302 and the tunnel always 1. The state set here never lasts: the only
   caller puts PB_STAT_RELOAD in its place at once. */
// XBOX 0x00137ee0 PC 0x005394f0
int PlayerBattleReload(void)
{
    _PLAYER_WORK *p = &playerw[0];

    if (!gameInAnotherWorld()) return 1;
    if (p->battle_stat == PB_STAT_NONE) {
        p->battle_stat = PB_STAT_RELOAD_FROM_NONE;
        return 1;
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
