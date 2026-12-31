/* sh4/game/player/player_another_ui.c: what the player asks of Henry: the buttons and the sticks become a PlayerUIWork once a frame. In
   "another world" PlayerUISet does it, in the flat and the tunnel PlayerAnotherGetUI; there p3ldk_ui_work has the rest (player_3ldk_ui.c).

   How far and where he moves is smoothed here. Attacks, moving floors and whoever stands in his way push him from here too, with the
   functions at the end.
   The other half: what the item in the menu does when it is used (PlayerUIItemORShoot). */
#include "player.h"
#include "game_misc.h"
#include "game_camera.h"
#include "camera_funcs.h"
#include "game_event.h"
#include "player_battle.h"
#include "sys_sound.h"
#include <string.h>

#define PAD_RETARGET 0x80                       /* the button that chooses the target again: the same as KEY_3LDK_CAM_RESET's. On the PC 0x200 */

#define SE_ITEM_USED 0xa476                     /* he takes something that heals */

/* "It cannot be used here." */
static _EventDriver message_cant_use_item = { 0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_CantUse } };

/* ORDER: the variables. push_...: see PlayerUISetPushTarget. over_...: PlayerUIMoveOver. force_...: PlayerUIMoveByForce */
static sgVec4 push_current;
static float camera_pow;                        /* how level the camera looks: 0 straight down, 1 level. The cameras of another world give 1, and less
                                                   only while they turn fast or just after they have jumped (SetAnalogPadForwordVector) */
static int motion_stop;                         /* 1: the player has no control of him (demo, event, text) */
static float camera_rot;                        /* where the camera looks, about y */
static struct {                                 /* what the last frame gave: the next goes on from it */
    float move_c;                               /* ui_work.move */
    float run_c;                                /* ui_work.run */
    float rot_c;                                /* ui_work.rot */
} lwork;
static float over_dir;
static float force_dir;
static int shoot;                               /* set by PlayerUIItemORShoot; nobody asks */
static sgVec4 push_force;                       /* all pushes of this frame, added up */
static int analog_cut;                          /* frames for which the left stick does not count */
static float over_move;
static float force_move;
static int pad_reverse;                         /* 1: the stick works the other way round (PlayerUIStickSetReverse) */
static sgVec4 push_target;
static GameItem curse;                          /* this and finisher: what the item in the menu asks for, as in PlayerUIWork */
static int itemget_anim;                        /* the motion for PB_STAT_ITEM_DOWN and ITEM_UP: PLAYER_ANIME_TAKE_ITEM or _CROUCH */
static int finisher;
static PlayerUIWork ui_work;
static int over_flag;

// XBOX 0x0012e540
static int sfFrame30(int f);                    /* sys_env.h; this file's copy */

/* From the camera of another world: which way is "forward" for the stick. */
// XBOX 0x0012e5b0 PC 0x0052ece0
void PlayerUISetCameraZ(float *camera_Z)
{
    camera_pow = sgMathSqrtF(camera_Z[2] * camera_Z[2] + camera_Z[0] * camera_Z[0]);
    if (camera_pow > 0.0f) camera_rot = sgMathAtan2F(camera_Z[0], camera_Z[2]);
    else camera_rot = 0.0f;
}

// XBOX 0x0012e640 PC 0x0052ed80
void PlayerUIInitLWork(void)
{
    sgVec4 c_Z;

    lwork.move_c = 0.0f;
    lwork.run_c = 0.0f;
    lwork.rot_c = playerw[0].rot[1];
    sfCameraGetDirZ(c_Z);
    PlayerUISetCameraZ(c_Z);
    over_dir = 0.0f;
    over_move = 0.0f;
    over_flag = 0;
    force_dir = 0.0f;
    force_move = 0.0f;
    sgVectorCopy(push_force, sg_vector_zero);
    sgVectorCopy(push_target, sg_vector_zero);
    sgVectorCopy(push_current, sg_vector_zero);
    pad_reverse = 0;
}

// XBOX 0x0012e760 PC 0x0052ee80
void PlayerUIClearLWork(void)
{
    lwork.move_c = 0.0f;
    lwork.run_c = 0.0f;
    lwork.rot_c = playerw[0].rot[1];
}

// XBOX 0x0012e790 PC 0x0052eea0
void PlayerUISetDefaultCameraZ(void)
{
    sgVec4 c_Z;
    sfCameraGetDirZ(c_Z);
    if (camera_pow == 0.0f) PlayerUISetCameraZ(c_Z);
}

/* run_c goes toward ui_work.run, by a thirtieth each time: in another world, where this is done once a frame, all the way in a second. In room 302
   PlayerAnotherGetUI is called up to four times in a frame (player_3ldk.c, game_camera_3ldk.c), and there it is faster.
   MATCH: abs_func: the Xbox program calls sgMathAbsF's copy here in PlayerAnotherGetUI and has the calculation in place in PlayerUISet,
   where this compiler left to itself would call too: there sgMathAbsFInline is written, here and at seven other places of that function */
#define RUN_FOLLOW(perf, abs_func) \
    perf = sfSysEnvSPF(); \
    if (abs_func(lwork.run_c - ui_work.run) < perf) lwork.run_c = ui_work.run; \
    else if (lwork.run_c < ui_work.run) lwork.run_c += perf; \
    else lwork.run_c -= perf; \
    if (lwork.run_c > 1.0f) lwork.run_c = 1.0f; \
    else if (lwork.run_c < 0.0f) lwork.run_c = 0.0f; \
    ui_work.run = lwork.run_c

/* What the player asks for in the flat and the tunnel. mode: always 0. While an event holds the camera only the action button counts. */
// XBOX 0x0012e7d0 PC 0x0052eee0
PlayerUIWork *PlayerAnotherGetUI(int mode)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float perf;

    if (mode) return 0;
    memset(&ui_work, 0, sizeof(ui_work));
    if (motion_stop) return &ui_work;
    if (gamew.gameover || p->battle_stat >= PB_STAT_DEAD) return &ui_work;

    if (Camera3ldkEventIsActive()) {
        if (GamePadChkTrg(0, KEY_ACTION)) ui_work.access = 1;
        return &ui_work;
    }

    /* the left stick: forward and back; to the side he turns, or walks sideways if the option says so. Backwards he only walks */
    ui_work.move = -1.0f * GamePadGetAnalogLY(0);
    if (miscOptionGetPtr()->move_parallel) ui_work.side = GamePadGetAnalogLX(0) * 0.8f;
    else ui_work.rot = GamePadGetAnalogLX(0);
    if (miscOptionGetPtr()->is_walk) {
        if (!GamePadChk(0, KEY_CANCEL)) {
            if (ui_work.move > 0.4f) ui_work.run = 1.0f;
        }
    } else {
        if (GamePadChk(0, KEY_CANCEL)) {
            if (ui_work.move > 0.4f) ui_work.run = 1.0f;
        }
    }
    if (ui_work.move < 0.0f) {
        if (ui_work.move < -0.8f) ui_work.move = -0.8f;
        ui_work.run = 0.0f;
    }

    if (GamePadChk(0, KEY_PARALLEL_L)) {        /* the two buttons for sideways */
        if (!GamePadChk(0, KEY_PARALLEL_R)) ui_work.side = -0.8f;
    } else if (GamePadChk(0, KEY_PARALLEL_R)) {
        ui_work.side = 0.8f;
    }

    if (GamePadChkTrg(0, KEY_ACTION)) {
        ui_work.item = 1;
        ui_work.shoot = 1;
    }
    if (GamePadChk(0, KEY_ACTION)) ui_work.power = 1;
    if (curse) ui_work.curse = curse;
    if (GamePadChk(0, KEY_FIGHTING_POSE)) ui_work.battle = 1;
    if (GamePadChkTrg(0, KEY_ACTION)) ui_work.access = 1;
    RUN_FOLLOW(perf, sgMathAbsF);

    if (ui_work.silent == 1) ui_work.speed = 10.5f * 0.3f * ui_work.move * itof(sfSysEnvFPS());          /* never: nothing sets silent */
    else ui_work.speed = 13.0f * ui_work.move * itof(sfSysEnvFPS());
    if (GamePadChk(0, KEY_SEARCHVIEW)) {
        ui_work.search_view = 1;
        ui_work.camera_x = 2.0f * GamePadGetAnalogRX(0);
        ui_work.camera_y = 2.0f * GamePadGetAnalogRY(0);
    }
    ui_work.move = 30.0f * ui_work.move * sfSysEnvSPF();        /* the steps are counted for 30 frames a second */
    ui_work.side = 30.0f * ui_work.side * sfSysEnvSPF();
    return &ui_work;
}

/* What the player asks for in another world: once a frame, before he moves. A direction, a force or a push asked for by other code counts for one
   frame. */
// XBOX 0x0012eb20 PC 0x0052f260
PlayerUIWork *PlayerUISet(void)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float pad_x;
    float pad_z;
    float pad_rot;
    float t_rot;
    int battle_last = ui_work.battle;
    int rstick_last = ui_work.rstick;
    int shoot_last = ui_work.power;
    int run_key;
    sgVec4 push_nom;
    float push_len;
    float push_thres;
    MiscOption *opt;

    memset(&ui_work, 0, sizeof(ui_work));

    /* run_key 1: he should run. By an option he runs unless the button is held, but not while the weapon is up */
    run_key = 0;
    opt = miscOptionGetPtr();
    if (opt->is_walk) {
        if (!GamePadChk(0, KEY_CANCEL) && !GamePadChk(0, KEY_FIGHTING_POSE)) run_key = 1;
    } else {
        if (GamePadChk(0, KEY_CANCEL)) run_key = 1;
    }

    /* a scene has just begun, and the left stick does not count yet. If the player is holding it with the button for running, Henry comes in at a
       run */
    if (analog_cut) {
        analog_cut--;
        if (analog_cut <= 0) {
            analog_cut = 0;
            if (run_key) {
                float ax = sgMathAbsFInline(GamePadGetAnalogLX(0));
                float ay = sgMathAbsFInline(GamePadGetAnalogLY(0));
                if (ax * ax + ay * ay > 0.8f) lwork.run_c = 0.6f;
            }
        }
    }

    /* nothing pushes him farther than 12.5 cm in a frame, or 2.5 cm while he is held */
    push_len = sgVector3NormalizeLen(push_nom, push_force);
    push_thres = p->hold ? 5.0f : 25.0f;
    if (push_len > push_thres) sgVector3Scale(push_force, push_nom, push_thres);

    /* an event moves him, or he is dead: the player has no say, but escalators go on, and the dead can still be pushed */
    if (motion_stop) {
        ui_work.rot = p->rot[1];
        if (p->battle_stat != PB_STAT_ITEM_UP && p->battle_stat != PB_STAT_ITEM_DOWN) {
            ui_work.f_move = force_move;
            ui_work.f_dir = force_dir;
            sgVectorCopy(ui_work.f_push, sg_vector_zero);
            sgVectorCopy(push_current, sg_vector_zero);
            force_move = 0.0f;
            force_dir = 0.0f;
            sgVectorCopy(push_force, sg_vector_zero);
        } else {
            ui_work.f_move = 0.0f;
            ui_work.f_dir = 0.0f;
            sgVectorCopy(ui_work.f_push, sg_vector_zero);
            force_move = 0.0f;
            force_dir = 0.0f;
            sgVectorCopy(push_force, sg_vector_zero);
        }
        return &ui_work;
    }
    if (gamew.gameover || p->battle_stat >= PB_STAT_DEAD) {
        ui_work.rot = p->rot[1];
        ui_work.f_move = force_move;
        ui_work.f_dir = force_dir;
        sgVectorCopy(ui_work.f_push, push_force);
        force_move = 0.0f;
        force_dir = 0.0f;
        sgVectorCopy(push_force, sg_vector_zero);
        return &ui_work;
    }
    if (p->sword_stat) sgVectorCopy(push_force, sg_vector_zero);

    /* where the stick points in the world, and how far it is pushed: at least 0.4 as soon as it is pushed at all */
    if (!over_flag) {
        if (analog_cut) {
            pad_x = pad_z = 0.0f;
        } else if (!pad_reverse) {
            pad_z = -GamePadGetAnalogLY(0);
            pad_x = GamePadGetAnalogLX(0);
        } else {
            pad_z = GamePadGetAnalogLY(0);
            pad_x = -GamePadGetAnalogLX(0);
        }
        if (pad_z != 0.0f || pad_x != 0.0f) {
            pad_rot = sgMathAtan2F(pad_x, pad_z);
            pad_rot += camera_rot;
            pad_rot = sgMathAngleRegulateF(pad_rot);
            t_rot = pad_rot;
            ui_work.stick_rot = pad_rot;
            ui_work.move = sgMathSqrtF(pad_z * pad_z + pad_x * pad_x);
            if (ui_work.move > 0.0f) {
                if (ui_work.move < 0.4f) ui_work.move = 0.4f;
            } else {                            /* never: it is the length of the stick's way */
                if (ui_work.move > -0.4f) ui_work.move = -0.4f;
            }
        } else {
            ui_work.move = 0.0f;
            ui_work.rot = p->rot[1];
            ui_work.stick_rot = p->rot[1];
        }
        ui_work.move *= camera_pow;
    } else {
        ui_work.move = over_move;
        ui_work.rot = over_dir;
        ui_work.stick_rot = ui_work.rot;
    }

    if (!over_flag) {
        if (run_key && ui_work.move > 0.4f) ui_work.run = 1.0f;
    } else if (over_move > 0.5f) {
        ui_work.run = lwork.run_c = (lwork.run_c + 15.0f) / 16.0f;
        ui_work.move = lwork.move_c = (over_move * 15.0f + lwork.move_c) / 16.0f;
    } else {
        ui_work.run = 0.0f;
        lwork.run_c = 0.0f;
        lwork.move_c = over_move;
    }
    if (ui_work.move < 0.0f) {                  /* never: neither the stick nor over_move is below 0 */
        if (ui_work.move < -0.6f) ui_work.move = -0.6f;
        ui_work.run = 0.0f;
    }

    /* what other code has asked for in this frame */
    ui_work.f_move = force_move;
    ui_work.f_dir = force_dir;
    if (motion_stop) {                          /* never: that has returned above */
        sgVectorCopy(ui_work.f_push, sg_vector_zero);
        sgVectorCopy(push_current, sg_vector_zero);
    } else {
        sgVectorCopy(ui_work.f_push, push_force);
    }
    force_move = 0.0f;
    force_dir = 0.0f;
    sgVectorCopy(push_force, sg_vector_zero);
    over_dir = 0.0f;
    over_move = 0.0f;
    if (over_flag) {
        over_flag = 0;
        return &ui_work;
    }

    /* where he turns to: where the stick points; but just after the camera has jumped or turned fast (camera_pow below 0.95) only by less than
       0.24 radians in a frame, so that he does not turn round at once when "forward" becomes another direction */
    if (ui_work.move == 0.0f) {
        ui_work.rot = p->rot[1];
    } else if (sgMathAbsFInline(camera_pow) > 0.95f) {
        ui_work.rot = t_rot;
    } else if (camera_pow == 0.0f) {
        ui_work.rot = p->rot[1];
    } else {
        float rot = sgMathAngleRegulateF(t_rot - p->rot[1]);
        float sf = sgMathAbsFInline(camera_pow / 5.0f);
        if (sgMathAbsFInline(rot) < sf + 0.05f) ui_work.rot = t_rot;
        else if (rot > 0.0f) ui_work.rot = sgMathAngleRegulateF(sf + p->rot[1]);
        else ui_work.rot = sgMathAngleRegulateF(p->rot[1] - sf);
    }

    /* the floor of flesh in the hospital: he cannot run, and each step holds him back (hit_reduce, set to 20 by PlayerSESetFoot). While that is above
       4 he cannot turn either */
    if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == SCENE_HS12_FLESH_FLOOR) {
        float thrs;
        ui_work.run = 0.0f;
        if (p->hit_reduce > 2.0f) thrs = 0.4f / (p->hit_reduce / 2.0f);
        else thrs = 0.4f;
        if (ui_work.move > thrs) ui_work.move = thrs;
        if (p->hit_reduce > 4.0f) ui_work.rot = lwork.rot_c;
    }

    /* The buttons. An attack begins when the attack button is let go: the time it was held charges a strong one */
    if (GamePadChk(0, KEY_ACTION)) ui_work.power = 1;
    else if (shoot_last == 1 && GamePadChk(0, KEY_FIGHTING_POSE)) ui_work.shoot = 1;
    else if (shoot_last == 1 && p->battle_stat == PB_STAT_STOP) ui_work.shoot = 1;
    ui_work.power_last = shoot_last;
    if (curse) ui_work.curse = curse;
    if (finisher) ui_work.finisher = finisher;

    if (GamePadChk(0, KEY_FIGHTING_POSE)) {
        p->autolock = 0;
        ui_work.battle = 1;
    } else if (GamePadChk(0, KEY_ACTION) && p->autolock) {       /* never: autolock is always 0 */
        ui_work.battle = 1;
    }
    if (ui_work.battle && !battle_last) ui_work.retarget = 1;
    if (ui_work.battle && (sfPadGetTrigger(0) & PAD_RETARGET)) ui_work.retarget = 1;
    if (!ui_work.retarget && !rstick_last) {
        if (sgMathAbsF(GamePadGetAnalogRX(0)) > 0.8f) ui_work.rstick = 1;
    }
    if (GamePadChkTrg(0, KEY_AVOIDANCE) || GamePadChk(0, KEY_CANCEL)) ui_work.backstep = 1;
    if (GamePadChkTrg(0, KEY_ACTION)) ui_work.access = 1;

    {
        int fps = sfSysEnvFPS();
        ui_work.speed = 13.0f * (ui_work.move * (1.0f + ui_work.run)) * itof(fps);
    }
    if (GamePadChk(0, KEY_SEARCHVIEW)) {
        ui_work.search_view = 1;
        ui_work.camera_x = 2.0f * GamePadGetAnalogRX(0);
        ui_work.camera_y = 2.0f * GamePadGetAnalogRY(0);
    }

    /* No running while he fights, is hurt or puts down a candle, and `move` is 0.5 at most, but for PB_STAT_NEUTRAL. He does not walk then; he
       sets off from it afterwards. */
    if (p->battle_stat > PB_STAT_NONE || p->damage || p->holy_stat) {
        ui_work.run = 0.0f;
        lwork.run_c = 0.0f;
        if (p->battle_stat != PB_STAT_NEUTRAL && ui_work.move > 0.5f) {
            ui_work.move = 0.5f;
            lwork.rot_c = p->v_rot[1];
        }
    }

    /* how fast his walk is played */
    {
        float ratio;
        if (ui_work.move < 0.6f) ratio = 0.6f;
        else if (ui_work.move > 1.0f) ratio = 1.0f;
        else ratio = ui_work.move;
        ui_work.anim_speed = ratio;
    }

    /* The way he turns is smoothed: the faster he goes the slower, 3 turns in a second when he starts, one when he walks, half a turn when he runs.
       As long as he has not turned all the way he runs at 0.6 at most. */
    if (ui_work.move > 0.0f) {
        float sf = 18.849556f - (18.849556f - (PI2 - ui_work.run * PI)) * lwork.move_c;
        float rot_per_sec = sf * sfSysEnvSPF();
        float dis;
        dis = sgMathAngleRegulateF(lwork.rot_c - ui_work.rot);
        if (sgMathAbsF(dis) < rot_per_sec) {
            lwork.rot_c = ui_work.rot;
        } else {
            if (dis > 0.0f) lwork.rot_c -= rot_per_sec;
            else lwork.rot_c += rot_per_sec;
            if (ui_work.run > 0.6f) ui_work.run = 0.6f;
        }
        ui_work.rot = lwork.rot_c;
    } else {
        ui_work.rot = p->v_rot[1];
    }

    /* on stairs, where his height changes by more than 60 cm in a second, he runs at 0.55 at most */
    {
        float dis = sgMathAbsFInline(p->v_pos[1] - p->prev_pos[1]);
        if (sfSysEnvSPF() * 120.0f < dis && ui_work.run > 0.55f) ui_work.run = 0.55f;
    }
    {
        float perf;
        RUN_FOLLOW(perf, sgMathAbsFInline);
    }

    /* how fast he goes is smoothed too: from standing to full speed in two thirds of a second. Not while the weapon is raised */
    {
        float perf = 1.5f * sfSysEnvSPF();
        if (p->battle_stat == PB_STAT_NONE) {
            if (ui_work.move == 0.0f && lwork.move_c > 0.0f) ui_work.stopping = 1;
        }
        if (p->battle_stat == PB_STAT_NEUTRAL) lwork.move_c = ui_work.move;
        if (sgMathAbsFInline(lwork.move_c - ui_work.move) < perf) lwork.move_c = ui_work.move;
        else if (lwork.move_c < ui_work.move) lwork.move_c += perf;
        else lwork.move_c -= perf;
        ui_work.move = lwork.move_c;
    }

    ui_work.move = 30.0f * ui_work.move * sfSysEnvSPF();        /* the steps are counted for 30 frames a second */
    ui_work.side = 30.0f * ui_work.side * sfSysEnvSPF();
    return &ui_work;
}

// XBOX 0x0012f780 PC 0x00530030
PlayerUIWork *PlayerUIGet(void) { return &ui_work; }
// XBOX 0x0012f790 PC 0x00530040
int PlayerUIMotion(void) { return motion_stop; }

/* in the flat he holds no weapon, but one in the menu can be loaded: the one these bullets are for; ITEM_EMPTY: he has none */
// XBOX 0x0012f7a0 PC 0x00530050
static GameItem get_weapon_at_3ldk(GameItem bullet)
{
    GameItem weapon = ITEM_EMPTY;

    if (gamew.stage == GAME_STAGE_3LDK) {
        weapon = ITEM_EMPTY;
        if (bullet == ITEM_SMALL_BULLET || bullet == ITEM_SILVER_BULLET) weapon = ITEM_HANDGUN;
        else if (bullet == ITEM_LARGE_BULLET) weapon = ITEM_REVOLVER;
        if (!GameItemPossessionNumberSum(weapon)) weapon = ITEM_EMPTY;
    }
    return weapon;
}

/* Returns 1 if these bullets go into this gun now. */
// XBOX 0x0012f7e0 PC 0x00530090
static int is_weapon_ok(GameItem weapon, GameItem bullet)
{
    int rtv = 0;
    int item_no = GameItemSearchItem(weapon);
    int rest = GameItemPossessionNumber(item_no);

    GameItemGetDefaultNum(bullet);
    if (weapon == ITEM_HANDGUN && (bullet == ITEM_SMALL_BULLET || bullet == ITEM_SILVER_BULLET)) {
        if (gamew.stage == GAME_STAGE_3LDK) {
            if (rest == 0 || GameItemHandgunAmmoKind() == bullet) rtv = 1;
        } else {
            if (GameItemIsReloadable(weapon, bullet)) rtv = 1;
        }
    } else if (weapon == ITEM_REVOLVER && bullet == ITEM_LARGE_BULLET) {
        if (GameItemIsReloadable(weapon, bullet)) rtv = 1;
    }
    return rtv;
}

/* Once a frame, at its end: if the button for it was pressed and he is free to do something new, the item at the menu's cursor is used. What it means
   for the fight (curse, finisher) is handed on by PlayerUISet in the next frame. */
// XBOX 0x0012f860 PC 0x00530130
void PlayerUIItemORShoot(void)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    GameItem item_id = GameItemPossessionKind(miscItemmenuGetMenuId());
    int menu_id = miscItemmenuGetMenuId();
    GameItem weapon;
    EileenArmsTypeNo arms;
    int rest;
    int silver_def_num;

    shoot = 0;
    curse = ITEM_EMPTY;
    finisher = 0;
    if (PlayerUIMotion()) return;
    if (p->battle_stat >= PB_STAT_DEAD) return;
    if (PlayerBattleIsDisable()) return;
    if (!PlayerInfoAccessReady() && p->battle_stat != PB_STAT_STOP) return;

    if (GamePadChkTrg(0, KEY_USEITEM)) {
        if (miscItemmenuIsHidden()) return;
        if (EventTriggerCheckItemUse(miscItemmenuGetItemKind())) return;        /* an event wants it here */
        switch (GameItemUseItem(menu_id)) {

        case ITEM_RESULT_USE:                   /* bullets into the gun; a holy item; something that heals */
            if (item_id == ITEM_SMALL_BULLET || item_id == ITEM_SILVER_BULLET || item_id == ITEM_LARGE_BULLET) {
                weapon = p->weapon_kind;
                if (gamew.stage == GAME_STAGE_3LDK) weapon = get_weapon_at_3ldk(item_id);
                if (is_weapon_ok(weapon, item_id) && PlayerBattleReload()) {
                    if (gamew.stage != GAME_STAGE_3LDK) p->battle_stat = PB_STAT_RELOAD;
                    miscItemmenuReload(weapon, menu_id);
                }
            } else if (GameItemGetAttr(item_id) == ITEM_ATTR_JOREI) {
                if (item_id == ITEM_FINISHER) {
                    finisher = 1;
                } else if (item_id == ITEM_SAINT_MEDALLION) {
                    miscItemmenuEquipSaintMedallion(menu_id);
                    PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
                } else {
                    curse = item_id;
                }
            } else {
                if (GameItemGetAttr(item_id) == ITEM_ATTR_RECOVERY) {
                    if (item_id == ITEM_AMPLE) {
                        PlayerRecoverByAmpule(PLAYER_HENRY);
                    } else if (item_id == ITEM_FIRST_AID_KIT) {
                        PlayerRecoverByAidKit(PLAYER_HENRY);
                    } else if (item_id == ITEM_HEALTH_DRINK) {
                        if (GameGetGameLevel() <= ACTION_LEVEL_EASY) PlayerRecover(PLAYER_HENRY, 40.0f);
                        else if (GameGetGameLevel() >= ACTION_LEVEL_HARD) PlayerRecover(PLAYER_HENRY, 22.0f);
                        else PlayerRecover(PLAYER_HENRY, 28.0f);
                    } else {
                        PlayerRecover(PLAYER_HENRY, GameItemGetRecoveryValue(item_id));
                    }
                }
                miscItemmenuEraseItem(menu_id);
                sfSeCallEx(SE_ITEM_USED, 1.0f, 0.0f, 0, 1);
            }
            break;

        case ITEM_RESULT_EILEENS_WEAPON:        /* she takes it, or puts it away if she has it already */
            if (EileenIsWithHenry()) {
                arms = EIL_ARMS_NONE;
                switch (item_id) {
                case ITEM_HANDBAG: arms = EIL_ARMS_HANDBAG; break;
                case ITEM_SUBMACHINEGUN: arms = EIL_ARMS_GUN; break;
                case ITEM_BLACKJACK: arms = EIL_ARMS_CLUB; break;
                case ITEM_HORSEWHIP: arms = EIL_ARMS_ROD; break;
                case ITEM_CHAIN: arms = EIL_ARMS_CHAIN; break;
                }
                if (EileenCurrentEquipArms() == arms) {
                    EileenCommandEquipArms(EIL_ARMS_NONE);
                    miscItemmenuUnequipEileenWeapon();
                    PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
                } else {
                    EileenCommandEquipArms(arms);
                    miscItemmenuEquipEileenWeapon(item_id);
                    PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
                }
            } else {
                EventDriverWakeUpEventText(&message_cant_use_item, 0);
            }
            break;

        case ITEM_RESULT_KEY:                   /* only of use somewhere else, but for the spears of the last fight */
            if (item_id == ITEM_ALESSAS_SPEAR) {
                if (PlayerSpearCanStab()) {
                    if (!PlayerSpearStabCheck()) EventDriverWakeUpEventText(&message_cant_use_item, 0);
                }
            } else if (p->battle_stat != PB_STAT_STOP) {
                EventDriverWakeUpEventText(&message_cant_use_item, 0);
            }
            break;

        case ITEM_RESULT_WEAPONCHG:             /* a weapon to take into his hand; not one that is broken */
            if ((p->battle_stat == PB_STAT_NONE || p->battle_stat == PB_STAT_STOP) && gameInAnotherWorld() == 1
                && !p->damage && !p->holy_stat && !p->hold && !p->sword_stat && !PlayerWeaponDurabilityCheck(item_id)) {
                PlayerWeaponRelease(p->type);
                PlayerWeaponSet(p->type, item_id);
                p->battle_stat = PB_STAT_EQUIP;
                p->target = 0;
                p->target_mode = TARGET_MODE_NONE;
                miscItemmenuEquipWeapon(menu_id);
            }
            break;

        case ITEM_RESULT_ATTACK:                /* the weapon he holds already: a gun he loads, unless it is full of silver bullets */
            if (item_id == ITEM_HANDGUN || item_id == ITEM_REVOLVER) {
                if (item_id == ITEM_HANDGUN && GameItemHandgunAmmoKind() == ITEM_SILVER_BULLET) {
                    rest = GameItemPossessionNumber(menu_id);
                    silver_def_num = GameItemGetDefaultNum(ITEM_SILVER_BULLET);
                    if (rest >= silver_def_num) break;
                }
                if (PlayerBattleGunReload(p, item_id)) p->battle_stat = PB_STAT_RELOAD;
            }
            break;
        }
    } else if (GamePadChkTrg(0, KEY_ACTION)) {
        shoot = 1;
    }
}

/* from here on he does only what a demo or an event makes him do */
// XBOX 0x0012fc80 PC 0x00530580
void PlayerUIMotionStop(void)
{
    motion_stop = 1;
    PlayerUIClearLWork();
    PlayerSEStopDamageLoop();
    PlayerSEStopBattleLoop();
    PlayerSEStopAttackLoop();
    PlayerSEStopDareaLoop();
    if (playerw[0].battle_stat < PB_STAT_DEAD) {
        playerw[0].battle_stat = PB_STAT_NONE;
        playerw[0].target = 0;
        playerw[0].target_mode = TARGET_MODE_NONE;
    } else {
        playerw[0].target = 0;
        playerw[0].target_mode = TARGET_MODE_NONE;
    }
    GamePauseDisable();
}

/* the player has him again */
// XBOX 0x0012fd00 PC 0x005305f0
void PlayerUIMotionStart(void)
{
    motion_stop = 0;
    GamePauseEnable();
}

/* The left stick counts as at rest for so many frames. */
// XBOX 0x0012fd10 PC 0x00530600
void PlayerUIAnalogCut(int frame) { analog_cut = frame; }

// XBOX 0x0012fd20 PC 0x00530610
float PlayerUIGetAnalogLX(int port)
{
    if (analog_cut) return 0.0f;
    return GamePadGetAnalogLX(port);
}

// XBOX 0x0012fd40 PC 0x00530630
float PlayerUIGetAnalogLY(int port)
{
    if (analog_cut) return 0.0f;
    return GamePadGetAnalogLY(port);
}

/* He bends down and takes something. PlayerUIItemMotionGetStatus says how far he is, and he stays down until PlayerUISetItemMotionEnd. In the flat,
   where he has no body, nothing happens. */
// XBOX 0x0012fd60 PC 0x00530650
void PlayerUISetItemMotionStart(void)
{
    if (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL) return;
    playerw[0].battle_stat = PB_STAT_ITEM_DOWN;
    itemget_anim = PLAYER_ANIME_TAKE_ITEM;
}

/* the same, but he crouches */
// XBOX 0x0012fd90 PC 0x00530680
void PlayerUISetCrouchMotionStart(void)
{
    if (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL) return;
    playerw[0].battle_stat = PB_STAT_ITEM_DOWN;
    itemget_anim = PLAYER_ANIME_CROUCH;
}

// XBOX 0x0012fdc0 PC 0x005306b0
int PlayerUIGetItemGetMotion(void) { return itemget_anim; }

/* Returns 1 if he was down, and gets up now. */
// XBOX 0x0012fdd0 PC 0x005306c0
int PlayerUISetItemMotionEnd(void)
{
    if (playerw[0].battle_stat == PB_STAT_ITEM_DOWN) {
        playerw[0].battle_stat = PB_STAT_ITEM_UP;
        return 1;
    }
    return 0;
}

// XBOX 0x0012fdf0 PC 0x005306e0
PlayerUIItemMotionStatus PlayerUIItemMotionGetStatus(void)
{
    _PLAYER_WORK *p = &playerw[0];
    PlayerUIItemMotionStatus ret;

    if (p->battle_stat == PB_STAT_ITEM_UP) {
        ret = ITEM_MOTION_STAT_UP;
    } else if (p->battle_stat == PB_STAT_ITEM_DOWN) {
        /* frame 28: where battle_anotherworld stops the motion */
        if (sgAnimeCurrentFrame(p->anim_frame) >= sfFrame30(28)) ret = ITEM_MOTION_STAT_GETTING;
        else ret = ITEM_MOTION_STAT_DOWN;
    } else {
        ret = ITEM_MOTION_STAT_NONE;
    }
    return ret;
}

/* The left stick works the other way round until PlayerUIInitLWork, at the latest in the next scene: the building's scene 24 stands on its head. */
// XBOX 0x0012fe30 PC 0x00530760
void PlayerUIStickSetReverse(void) { pad_reverse = 1; }

/* He goes where this says, whatever the stick says, in this frame. dir: radians; move: 0 to 1, above 0.5 he runs. */
// XBOX 0x0012fe40 PC 0x00530770
void PlayerUIMoveOver(float dir, float move)
{
    over_dir = dir;
    over_move = move;
    over_flag = 1;
}

/* Something carries him along in this frame, by per_sec units a second. The last one who asks counts. */
// XBOX 0x0012fe70 PC 0x00530790
void PlayerUIMoveByForce(float dir, float per_sec)
{
    force_dir = dir;
    force_move = per_sec;
}

/* Two ways to push him in this frame, by a vector in units. This one pushes at once ... */
// XBOX 0x0012fe90 PC 0x005307b0
void PlayerUIMoveByPush(float *push_vec) { sgVector3Add(push_force, push_force, push_vec); }
/* ... and this one gently, by PlayerUISetPushCurrent */
// XBOX 0x0012feb0 PC 0x005307f0
void PlayerUISetPushTarget(float *target) { sgVector3Add(push_target, push_target, target); }

/* Once a frame: push_current goes toward push_target, by 40% of the way if that is longer, or else by 20%, and becomes a push like any other. */
// XBOX 0x0012fed0 PC 0x00530830
void PlayerUISetPushCurrent(void)
{
    float len_target = sgVector3Length(push_target);
    float len_current = sgVector3Length(push_current);
    float ratio;

    if (len_target < 0.1f && len_current < 0.1f) {
        sgVectorCopy(push_target, sg_vector_zero);
        sgVectorCopy(push_current, sg_vector_zero);
        return;
    }
    if (len_target > len_current) ratio = 0.4f;
    else ratio = 0.2f;
    ratio = sfSysEnvSPF() * ratio * 30.0f;
    sgVector3Lerp(push_current, push_current, push_target, ratio);
    PlayerUIMoveByPush(push_current);
    sgVectorCopy(push_target, sg_vector_zero);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
