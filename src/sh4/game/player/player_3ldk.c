/* sh4/game/player/player_3ldk.c: Henry where the game is seen through his eyes: in his flat and in the tunnel behind the bathroom wall.
   He has no body there. The camera's own file (game_camera_3ldk.c) turns the view by what is found here.

   Player3ldkNormalObj is the frame: PlayerUIWork says how he walks (move_normal), p3ldk_ui_work where he looks (Player3ldkSetEyerot). To the side he
   turns altogether (rot[1]); up and down only his eyes move, and eyerot[0] says how far in this frame. The camera adds up what it is given. In the
   tunnel he only goes forward and does not look around. */
#include "player.h"
#include "game_camera.h"
#include "camera_funcs.h"
#include "game_misc.h"
#include "game_room.h"
#include "player_battle.h"
#include <string.h>

/* How fast he crawls through the tunnel, for each half second: he pulls himself forward in jerks. tunnel_time ends at 2.2 seconds, so the last two
   are never used. */
static float move_data[8] = { 1.0f, 1.0f, 1.0f, 0.8f, 0.2f, 0.1f, 1.0f, 1.0f };

static float tunnel_time;                       /* seconds since the last pull began */
static int pc_focus_on;                         /* ORDER: this and pc_event_on, the PC's own; see pcPlayer3ldkIsFocus in player.h */
static int force_rotate;                        /* 1: in this frame the game turns him, not the player; the camera sets it back */
static int pc_event_on;
static int eye_reset;                           /* 1: his eyes go back to the middle */

/* The flat heals him by 1 in a second, until it is haunted. What is taken off here never matters: it comes from hauntings (PhenomGetCurseLevel: how
   many came to their end by themselves), and they begin only with the event flag that ends the healing. */
// PC 0x0052d400
void Player3ldkRecoverLife(void)
{
    float rhp;

    if (EVENT_FLAG_CHECK(EVENT_FLAT_HAUNTED)) return;
    if (gamew.stage != GAME_STAGE_3LDK) return;
    rhp = 1.0f - 0.02f * PhenomGetCurseLevel() - 0.2f * PlayerCurseGetPowerNoDistTotal();
    if (rhp < 0.1f) rhp = 0.1f;
    rhp *= sfSysEnvSPF();
    PlayerRecover(PLAYER_HENRY, rhp);
}

/* Returns how fast he crawls at this time: move_data, with straight lines in between. */
// PC 0x0052d480
float time_to_mov(float ftime)
{
    float ret = 0.0f;
    int icount = ftoi(ftime / 0.5f);
    float fcount = icount;
    float f0, f1, ftt;

    if (icount < 8) {
        f0 = move_data[icount];
        f1 = move_data[icount + 1];
        ftt = 2.0f * (ftime - 0.5f * fcount);
        if (ftt > 1.0f) ftt = 1.0f;
        ret = f0 * (1.0f - ftt) + f1 * ftt;
    }
    return ret;
}

/* pos becomes the place where he wants to be. In room 302 he walks 10.5 units in a frame, 1.6 m in a second, and 1.3 times as fast when he runs. If
   an event moves him pos stays without a value; then this is not called. */
// PC 0x0052d710
static void move_normal(PlayerUIWork *ui_work, float *pos)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float move;
    float mult;

    if (Player3ldkGetAdvanceOnlyFlag() == 1) {  /* the tunnel */
        if (ui_work->move <= 0.0f) {
            sgVectorCopy(pos, p->pos);
            tunnel_time = 0.0f;
        } else {
            mult = sgMathRandF() * 0.2f + 0.9f;
            mult *= 1.0f + 0.5f * ui_work->run;
            tunnel_time += mult * sfSysEnvSPF();
            if (tunnel_time > 2.2f) tunnel_time = 0.0f;
            mult = time_to_mov(tunnel_time);
            move = 16.0f * ui_work->move * (1.0f + 0.29999995f * ui_work->run) * mult;
            pos[0] = p->pos[0] + move * sgMathSinF(p->rot[1]);
            pos[2] = p->pos[2] + move * sgMathCosF(p->rot[1]);
            pos[1] = p->pos[1];
            if (tunnel_time > 0.5f) PlayerSESetBattleGeneral(PLAYER_SE_CRAWL, p);
        }
    } else if (!PlayerUIMotion()) {
        if (gamew.control == CONTROL_FLAT) p->rot[1] += ui_work->rot / 15.0f;      /* always */
        else p->rot[1] = ui_work->rot;
        move = 10.5f * ui_work->move * (1.0f + 0.29999995f * ui_work->run);
        pos[0] = p->pos[0] + move * sgMathSinF(p->rot[1]);
        pos[2] = p->pos[2] + move * sgMathCosF(p->rot[1]);
        if (ui_work->silent == 1) move = 10.5f * ui_work->side * 0.3f;       /* never: nothing sets silent */
        else move = 10.5f * ui_work->side;
        pos[0] += move * sgMathSinF(p->rot[1] + RAD(90.0f));
        pos[2] += move * sgMathCosF(p->rot[1] + RAD(90.0f));
        pos[1] = p->pos[1];
    }
}

/* his body for the walls of the flat: 20 cm to each side, half a meter above the floor */
static __inline void make_sphere(sgSphere *sph, float *pos)
{
    sph->center[0] = pos[0];
    sph->center[1] = pos[1] - 90.0f;
    sph->center[2] = pos[2];
    sph->radius = 40.0f;
}

// PC 0x0052d940
void Player3ldkNormalObjConstruct(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;

    /* Only the first time does the player crawl through the tunnel (GT_MAP_FIRST_TIME, see GameMapsetGetFileID). Later each way is a demo, without
       him. */
    if (gamew.stage == GAME_STAGE_TUNNEL && gamew.real_scene != GT_MAP_FIRST_TIME) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }

    /* his place: where the door leads or the saved game had him, or the beginning of the tunnel. Then 7.5 cm above the floor. */
    if (p->pos_f) {
        PlayerSetLocalPos(p->pos_bak, PLAYER_HENRY);
        sgVectorCopy(p->rot, p->rot_bak);
        sgVectorCopy(p->v_rot, p->rot_bak);
        if (gamew.stage == GAME_STAGE_3LDK && gamew.scene == SCENE_RL04_HIDDEN_ROOM) p->rot[1] = p->v_rot[1] = PI;
    }
    if (gamew.stage == GAME_STAGE_TUNNEL) {
        p->pos[0] = 0.0f;
        p->pos[1] = 170.0f;
        p->pos[2] = -400.0f;
        p->rot[1] = p->v_rot[1] = PI;
    }
    p->pos_f = 0;
    PlayerInfoHenrySetScene();
    {
        int hit;
        __declspec(align(16)) sgPlane plane;
        __declspec(align(16)) sgLine line;
        sgVec4 tmp;
        sgVectorCopy(line.start, p->pos);
        sgVectorCopy(line.end, p->pos);
        line.start[1] -= 20.0f;
        line.end[1] += 200.0f;
        hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
        if (hit) {
            sgLineIntersectPlane(&line, &plane, tmp);
            p->pos[1] = tmp[1] - 15.0f;
        } else {
            p->pos[1] = -15.0f;
        }
    }
    sgVectorCopy(p->v_pos, p->pos);

    /* everything of a fight begins again; he holds no weapon here */
    sgVectorCopy(p->eyerot, sg_vector_zero);
    p->speed = 0.0f;
    PlayerBattleHolySetScene();
    PlayerStickRemoveFire();
    p->battle_stat = PB_STAT_NONE;
    p->holy_stat = HOLY_STAT_NONE;
    p->power_attack = 0.0f;
    p->target = 0;
    p->damage = PLAYER_DAMAGE_NONE;
    p->gotmode = 0;
    p->hold = HOLD_NONE;
    p->weapon_kind = ITEM_EMPTY;
    PlayerBattleHitRangeInit();
    PlayerCurseSpotClear();
    PlayerCurseHolyClear();
    PlayerBattleInitWork();
    PlayerBattleEnable();
    p->tire = 0.0f;
    p->dull_count = 0;
    p->dulls = 0;
    p->dull_motion = 0;
    PlayerUIInitLWork();
    PlayerCurseInitScene();
    PlayerSEInit();
    tunnel_time = 0.0f;
    miscGaugeChargeValSet(0.0f);
    PlayerUIAnalogCut(0);
    if (gamew.stage == GAME_STAGE_TUNNEL) Player3ldkSetAdvanceOnlyFlag(1);
    else Player3ldkSetAdvanceOnlyFlag(0);
    eye_reset = 0;
    force_rotate = 0;
    pc_focus_on = 0;
}

/* dst: how far his eyes turn in this frame, [0] up (above 0) and [1] to the side. They look at most 25 degrees up and 50 down. While eye_reset is set
   they go a tenth of the way to 12.68 degrees down in each frame, and when they are there it is cleared. What this writes to player->eyerot its
   caller writes over. */
// PC 0x0052dbd0
static void Player3ldkGetEyeRot(float *dst, int reset)
{
    _PLAYER_WORK *player = PLAYER_NOW;
    _player3ldkUiWork *ui = Player3ldkGetUIWork();
    PlayerUIWork *a_ui = PlayerAnotherGetUI(0);
    sgVec4 tv;
    float tfx;
    float tfy;

    sgVectorClear(dst);
    sgVectorCopy(tv, Camera3ldkGetRot());
    if (eye_reset == 1 || Player3ldkGetAdvanceOnlyFlag() == 1) {
        dst[0] = (RAD(-12.68f) - tv[0]) * 0.1f;
        if (RAD(-12.68f - 0.8f) <= tv[0] && RAD(-12.68f + 1.0f) >= tv[0]) eye_reset = 0;
        return;
    }

    tfx = 0.1f;
    if (0.0f != a_ui->run) {                    /* at a full run a fifth faster up and down, but slower while he only begins to run, or stops */
        tfy = 1.2f * a_ui->run;
        tfx *= tfy;
    }
    if (0.0f == ui->rot[1]) dst[1] = ui->eye[1] / 15.0f;
    else dst[1] = 0.0f;
    dst[0] = ui->eye[0];                        /* squared, with its sign kept: a stick pushed a little turns slowly */
    if (0.0f > dst[0]) tfx *= -1.0f;
    dst[0] = dst[0] * dst[0];
    dst[0] *= tfx;
    sgVector3Add(player->eyerot, player->eyerot, dst);

    /* at a limit only the way back is open */
    if (RAD(25.0f) < tv[0]) {
        player->eyerot[0] = RAD(25.0f);
        if (0.0f > ui->eye[0]) dst[0] = -1.0f * ui->eye[0] * ui->eye[0] * 0.1f;
        else dst[0] = 0.0f;
    } else if (RAD(-50.0f) > tv[0]) {
        player->eyerot[0] = RAD(-50.0f);
        if (0.0f < ui->eye[0]) dst[0] = ui->eye[0] * ui->eye[0] * 0.1f;
        else dst[0] = 0.0f;
    }
}

/* Turns his eyes. The camera button sends them back to the middle, until the player looks somewhere else. */
// PC 0x0052dda0
static void Player3ldkSetEyerot(_PLAYER_WORK *player, _player3ldkUiWork *ui)
{
    sgVec4 dst;

    if (ui->eye_reset == 1 || eye_reset == 1) eye_reset = 1;
    if (ui->eye_move == 1) eye_reset = 0;
    Player3ldkGetEyeRot(dst, eye_reset);
    sgVectorCopy(player->eyerot, dst);
    player->rot[1] += player->eyerot[1];
    player->eyerot[2] = 0.0f;
    player->eyerot[3] = 1.0f;
}

// PC 0x0052d500
int Player3ldkGetEyerotResetFlag(void) { return eye_reset; }

// PC 0x0052d510
void Player3ldkClearEyerot(void)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    sgVectorClear(p->eyerot);
}

/* One frame of Henry in the flat or the tunnel. */
// PC 0x0052de20
void Player3ldkNormalObj(sfObj *obj)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    PlayerUIWork *ui_work = PlayerAnotherGetUI(0);
    _player3ldkUiWork *p3ldk_ui_work = Player3ldkGetUIWork();
    sgVec4 pos;

    /* the ampoule still heals him, by 1 in a second */
    if (p->ampule_time > 0.0f) {
        if (p->battle_stat >= PB_STAT_DEAD || gamew.gameover) {
            p->ampule_time = 0.0f;
        } else {
            PlayerRecover(PLAYER_HENRY, sfSysEnvSPF());
            p->ampule_time -= sfSysEnvSPF();
            if (p->ampule_time < 0.0f) p->ampule_time = 0.0f;
        }
    }

    sgVectorCopy(p->prev_pos, p->pos);
    if (pcCamera3ldkRotTaken) {
        sgVectorCopy(p->prev_rot, p->rot);
        pcCamera3ldkRotTaken = 0;
    }
    p->rot[0] = 0.0f;
    p->rot[2] = 0.0f;
    p->prev_rot[0] = 0.0f;
    p->prev_rot[2] = 0.0f;

    /* where he goes and where he looks, unless the player has no control of him or he is dead */
    if (p->damage == PLAYER_DAMAGE_NONE && !PlayerUIMotion() && p->battle_stat < PB_STAT_DEAD) move_normal(ui_work, pos);
    else sgVectorCopy(pos, p->pos);
    if (!PlayerUIMotion() && gamew.stage != GAME_STAGE_TUNNEL && p->battle_stat < PB_STAT_DEAD) Player3ldkSetEyerot(p, p3ldk_ui_work);

    /* as far as the walls let him. In the flat his height stays as it is */
    if (gamew.stage == GAME_STAGE_TUNNEL) {
        sgVec4 pos_r;
        PlayerMaphitSetPos(p->pos, pos, pos_r);
        sgVectorCopy(p->pos, pos_r);
    } else if (p->battle_stat < PB_STAT_DEAD && !gamew.gameover) {
        sgVec4 pos_z;
        __declspec(align(16)) sgSphere sph;
        sgVectorCopy(pos_z, p->pos);
        make_sphere(&sph, pos);
        pos_z[1] -= 90.001f;
        sfMaphitSphereSlipOffFromLastPosition(&sph, pos_z);
        p->pos[0] = sph.center[0];
        p->pos[2] = sph.center[2];
    }
    sgVectorCopy(p->v_pos, p->pos);
    sgVectorCopy(p->v_rot, p->rot);

    PlayerBattleMain();
    obj->step++;
    if (obj->step > sfSysEnvFPS() * 2) PlayerCurseSetMessageEvent();        /* he has been here for two seconds */
    PlayerInfoSetHenry();
}

// PC 0x0052d530
void Player3ldkNormalObjDestruct(sfObj *obj) { PlayerSEStopDareaLoop(); }
// PC 0x00401000
void Player3ldkNormalObjDraw(sfObj *obj) {}
// PC 0x0052d540
void Player3ldkSetAdvanceOnlyFlag(int flag) { PLAYER_NOW->advance_only = flag; }
int Player3ldkGetAdvanceOnlyFlag(void) { return PLAYER_NOW->advance_only; }

/* The camera turns him to a thing it has found (cam3AFLookAtItem). */
// PC 0x0052d560
void Player3ldkAddRotation(float *rot)
{
    _PLAYER_WORK *player = PLAYER_NOW;
    sgVectorCopy(player->prev_rot, player->rot);
    sgVector3Add(player->rot, player->rot, rot);
    force_rotate = 1;
}

/* An event makes him look at a place, at once. */
// PC 0x0052d5e0
void Player3ldkForceLookAt(float *pos)
{
    _PLAYER_WORK *player = PLAYER_NOW;
    sgVec4 camRot;

    Camera3ldkLookAt(pos);
    sgVectorCopy(camRot, Camera3ldkGetRot());
    player->rot[1] = camRot[1];
    player->rot[2] = 0.0f;
    sgVectorCopy(player->prev_rot, player->rot);
    force_rotate = 1;
}

// PC 0x0052d660
int Player3ldkIsForceRotate(void) { return force_rotate; }
// PC 0x0052d670
void Player3ldkForceRotateFlagClear(void) { force_rotate = 0; }
// PC 0x0052d680
void pcPlayer3ldkFocusEnd(void) { pc_focus_on = 0; }
// PC 0x0052d690
int pcPlayer3ldkIsFocus(void) { return pc_focus_on; }
// PC 0x0052d6a0
void pcPlayer3ldkFocusStart(void) { pc_focus_on = 1; }
// PC 0x0052d6b0
void pcPlayer3ldkEventStart(void) { pc_event_on = 1; }
// PC 0x0052d6c0
int pcPlayer3ldkIsEvent(void) { return pc_event_on; }
// PC 0x0052d6d0
void pcPlayer3ldkEventEnd(void) { pc_event_on = 0; }

/* Only for the flat: its floor is at 0, and his eyes are 1.5 m above it. */
// PC 0x0052d6e0
void Player3ldkGetEyePos(float *dst)
{
    _PLAYER_WORK *player = PlayerGetCurrentWork();
    sgVectorCopy(dst, player->pos);
    dst[1] = METER(-1.5f);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
