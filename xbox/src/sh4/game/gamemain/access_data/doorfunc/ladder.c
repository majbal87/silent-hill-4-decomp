/* sh4/game/gamemain/access_data/doorfunc/ladder.c: ladders. The player is asked whether to go up or down.

   A ladder that leads to another scene counts as a door: the tables below say where it leads, and the check functions of the doors (LadderCheckFunc
   and its neighbors) start the question. At two of them in the subway a demo shows once that Eileen stays behind. The ladders in scenes 31 and 40
   of the water prison ("MZ") lead to another place of the same scene: they are text events (mz31_ladder_up and so on, in
   scene_obj_data_water.c), and Henry is moved while the picture is dark. */
#include "gamemain.h"
#include "ev_subway0.h"

typedef struct {
    unsigned char scene_no;                     /* 0 0 ends a table */
    unsigned char cur_door_no;                  /* 1 */
    unsigned char upstairs_scene;               /* 2 NO_WAY: the ladder does not go up */
    unsigned char upstairs_door_no;             /* 3 */
    unsigned char downstairs_scene;             /* 4 */
    unsigned char downstairs_door_no;           /* 5 */
    unsigned char pad[2];
} LadderData;
#define NO_WAY 0xff

/* the steps of the ladders within a scene (sfObj.step) */
#define LADDER_STEP_ASK       0
#define LADDER_STEP_ANSWER    1
#define LADDER_STEP_MOVE      2                 /* of a ladder that leads both ways: he goes up */
#define LADDER_STEP_MOVE_DOWN 3
#define LADDER_STEP_END       100

/* the steps of ladder_move (sfObj.step_s) */
#define LADDER_MOVE_DARKEN    0
#define LADDER_MOVE_DARK      1                 /* until it is dark; then Henry is put there */
#define LADDER_MOVE_BRIGHTEN  2
#define LADDER_MOVE_BRIGHT    3

/* the answers at a ladder that leads both ways (MsgCommon_LadderUpDown) */
#define LADDER_ANSWER_UP      0
#define LADDER_ANSWER_NEITHER 1
#define LADDER_ANSWER_DOWN    2

static int LadderConstruct(sfObj *obj);
static int LadderUpDestruct(sfObj *obj);
static int LadderDownDestruct(sfObj *obj);
static int LadderUpDownDestruct(sfObj *obj);
static int sb10door31_down_end(sfObj *obj);
static int sb11door33_down_end(sfObj *obj);
static int mz_ladder_construct(sfObj *obj);
static int mz_ladder_destruct(sfObj *obj);
static int ev_mz31_ladder_up_exec(sfObj *obj);
static int ev_mz31_ladder_down_exec(sfObj *obj);
static int ev_mz31_ladder_updown_exec(sfObj *obj);
static int ev_mz40_ladder_up_exec(sfObj *obj);
static int ev_mz40_ladder_down_exec(sfObj *obj);

static _EventDriver ladder_up = { 0, 0, LadderConstruct, ev_cmn_exec_mcd, 0, LadderUpDestruct, 0, { (int)MsgCommon_LadderUp } };
static _EventDriver ladder_down = { 0, 0, LadderConstruct, ev_cmn_exec_mcd, 0, LadderDownDestruct, 0, { (int)MsgCommon_LadderDown } };
static _EventDriver ladder_updown = { 0, 0, LadderConstruct, ev_cmn_exec_mcd, 0, LadderUpDownDestruct, 0, { (int)MsgCommon_LadderUpDown } };

/* scene, door, then where the ladder leads: scene and door above, scene and door below. One table for each stage */
static const LadderData ladder_sb[5] = {                       /* subway */
    { SCENE_SB10_LADDER, 31, NO_WAY, NO_WAY, SCENE_SB12_UNDER_LADDERS, 31 },
    { SCENE_SB11_LADDER, 33, NO_WAY, NO_WAY, SCENE_SB12_UNDER_LADDERS, 33 },
    { SCENE_SB12_UNDER_LADDERS, 31, SCENE_SB10_LADDER, 31, NO_WAY, NO_WAY },
    { SCENE_SB12_UNDER_LADDERS, 33, SCENE_SB11_LADDER, 33, NO_WAY, NO_WAY },
    { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY },
};
static const LadderData ladder_fr[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_mz[5] = {                       /* water prison */
    { SCENE_MZ35_CELLAR_MIDDLE, 23, SCENE_MZ03_MIDDLE_1F, 23, NO_WAY, NO_WAY },
    { SCENE_MZ03_MIDDLE_1F, 23, SCENE_MZ13_MIDDLE_2F, 41, SCENE_MZ35_CELLAR_MIDDLE, 23 },
    { SCENE_MZ13_MIDDLE_2F, 41, SCENE_MZ23_MIDDLE_3F, 24, SCENE_MZ03_MIDDLE_1F, 23 },
    { SCENE_MZ23_MIDDLE_3F, 24, NO_WAY, NO_WAY, SCENE_MZ13_MIDDLE_2F, 41 },
    { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY },
};
static const LadderData ladder_bd[7] = {                       /* building */
    { 11, 22, SCENE_BD12_LIFTS, 22, NO_WAY, NO_WAY },
    { 11, 26, SCENE_BD12_LIFTS, 26, NO_WAY, NO_WAY },
    { SCENE_BD12_LIFTS, 22, NO_WAY, NO_WAY, 11, 22 },
    { SCENE_BD12_LIFTS, 26, NO_WAY, NO_WAY, 11, 26 },
    { 11, 27, 4, 27, NO_WAY, NO_WAY },
    { 4, 27, NO_WAY, NO_WAY, 11, 27 },
    { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY },
};
static const LadderData ladder_ie[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_hs[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_cm[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_ls[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_gt[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_sp[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData ladder_dummy[1] = { { 0, 0, NO_WAY, NO_WAY, NO_WAY, NO_WAY } };
static const LadderData *ladder_tbl[GAME_STAGE_MAX] = {
    ladder_dummy, ladder_dummy, ladder_sb, ladder_fr, ladder_mz, ladder_bd, ladder_ie, ladder_hs, ladder_cm, ladder_ls, ladder_gt, ladder_sp,
    ladder_dummy
};
static LadderData ladder_work;                  /* the ladder the question is about */

// XBOX 0x000ff3b0 PC 0x004fd060
static const LadderData *GetLadderData(int stage, int scene, int door_no)
{
    const LadderData *rtv = 0;
    const LadderData *wk;

    if (stage >= GAME_STAGE_3LDK && stage < GAME_STAGE_MAX) {
        for (wk = ladder_tbl[stage]; wk->scene_no && wk->cur_door_no; wk++) {
            if (wk->scene_no == scene && wk->cur_door_no == door_no) {
                rtv = wk;
                break;
            }
        }
    }
    return rtv;
}

/* The event keeps a copy of ladder_work, for its end. */
// XBOX 0x000ff400 PC 0x004fd0b0
static int LadderConstruct(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(LadderData));
    if (obj->work_pt0) *(LadderData *)obj->work_pt0 = ladder_work;
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

/* The ladders that lead one way only, to another scene. As in the prototype, whose names these two have; the PC has
   LadderUpExec and LadderDownExec instead, which do the same from the events' exec. */
// XBOX 0x000ff440
static int LadderUpDestruct(sfObj *obj)
{
    LadderData *wk = (LadderData *)obj->work_pt0;

    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        GameSetNextSceneDoor(wk->upstairs_scene, wk->upstairs_door_no);
        EileenSetAlone();
    }
    return 1;
}

// XBOX 0x000ff480
static int LadderDownDestruct(sfObj *obj)
{
    LadderData *wk = (LadderData *)obj->work_pt0;

    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        GameSetNextSceneDoor(wk->downstairs_scene, wk->downstairs_door_no);
        EileenSetAlone();
    }
    return 1;
}

/* The answer at a ladder that leads both ways. Eileen does not follow him on a ladder. */
// XBOX 0x000ff4c0 PC 0x004fd0f0
static int LadderUpDownDestruct(sfObj *obj)
{
    LadderData *wk = (LadderData *)obj->work_pt0;
    int result = MessageCtrlDtSelectedAtLast();

    if (result == LADDER_ANSWER_UP) {
        GameSetNextSceneDoor(wk->upstairs_scene, wk->upstairs_door_no);
        EileenSetAlone();
    } else if (result == LADDER_ANSWER_DOWN) {
        GameSetNextSceneDoor(wk->downstairs_scene, wk->downstairs_door_no);
        EileenSetAlone();
    }
    return 1;
}

/* Is the door touched a ladder? Then asks the player. Returns -1 in any case: if the answer is yes, the event sets the next scene. */
// XBOX 0x000ff520 PC 0x004fd150
int LadderCheckFunc(int scene_no)
{
    int stage = gamew.stage;
    const LadderData *src = GetLadderData(stage, scene_no, gamew.player_touch_door_no);

    ladder_work.scene_no = 0;
    ladder_work.cur_door_no = 0;
    ladder_work.upstairs_scene = NO_WAY;
    ladder_work.upstairs_door_no = NO_WAY;
    ladder_work.downstairs_scene = NO_WAY;
    ladder_work.downstairs_door_no = NO_WAY;
    if (src) {
        ladder_work = *src;
        if (ladder_work.upstairs_scene != NO_WAY && ladder_work.downstairs_scene != NO_WAY) {
            EventDriverWakeUpEventText(&ladder_updown, 0);
        } else if (ladder_work.upstairs_scene == NO_WAY && ladder_work.downstairs_scene != NO_WAY) {
            EventDriverWakeUpEventText(&ladder_down, 0);
        } else if (ladder_work.upstairs_scene != NO_WAY && ladder_work.downstairs_scene == NO_WAY) {
            EventDriverWakeUpEventText(&ladder_up, 0);
        }
    }
    return -1;
}

static _EventDriver ladder_sb10door31_down = {
    0, 0, LadderConstruct, ev_cmn_exec_mcd, 0, sb10door31_down_end, 0, { (int)MsgCommon_LadderDown }
};
static _EventDriver ladder_sb11door33_down = {
    0, 0, LadderConstruct, ev_cmn_exec_mcd, 0, sb11door33_down_end, 0, { (int)MsgCommon_LadderDown }
};

static int is_eileen_near(void) { return EileenIsWithHenry(); }

/* Is it time for the demo in which Eileen stays behind at the ladder? Only once, at whichever of the two ladders he comes to first in the second half
   of the game, and only if she is within 4 m of him. */
static int IsEv046AtSb10Door31(int scene_no)
{
    return StageInfoIsLatterHalf() && scene_no == SCENE_SB10_LADDER && !EVENT_FLAG_CHECK(EVENT_SB10_LADDER_DEMO_OVER)
        && !EVENT_FLAG_CHECK(EVENT_SB11_LADDER_DEMO_OVER) && is_eileen_near();
}

static int IsEv046AtSb11Door33(int scene_no)
{
    return StageInfoIsLatterHalf() && scene_no == SCENE_SB11_LADDER && !EVENT_FLAG_CHECK(EVENT_SB10_LADDER_DEMO_OVER)
        && !EVENT_FLAG_CHECK(EVENT_SB11_LADDER_DEMO_OVER) && is_eileen_near();
}

/* The end of the question at door 31 in scene 10. After the demo, the demo's own end takes Henry down. */
// XBOX 0x000ff5d0 PC 0x004fd200
static int sb10door31_down_end(sfObj *obj)
{
    int rtv = 0;
    LadderData *lwk;

    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        lwk = (LadderData *)obj->work_pt0;
        if (IsEv046AtSb10Door31(lwk->scene_no)) {
            EventDriverWakeUpEvent(&ev_subway0_sb10_046, 0);
        } else {
            EileenSetAlone();
            GameSetNextSceneDoor(lwk->downstairs_scene, lwk->downstairs_door_no);
        }
        rtv = 1;
    }
    return rtv;
}

/* the same for door 33 in scene 11 */
// XBOX 0x000ff650 PC 0x004fd280
static int sb11door33_down_end(sfObj *obj)
{
    int rtv = 0;
    LadderData *lwk;

    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        lwk = (LadderData *)obj->work_pt0;
        if (IsEv046AtSb11Door33(lwk->scene_no)) {
            EventDriverWakeUpEvent(&ev_subway0_sb11_046, 0);
        } else {
            EileenSetAlone();
            GameSetNextSceneDoor(lwk->downstairs_scene, lwk->downstairs_door_no);
        }
        rtv = 1;
    }
    return rtv;
}

/* LadderCheckFunc for door 31: from scene 10 with the demo, from scene 12 upwards as everywhere */
// XBOX 0x000ff6d0 PC 0x004fd300
int DoorCheckAtSb10Door31(int scene_no)
{
    const LadderData *src = GetLadderData(GAME_STAGE_SUBWAY, scene_no, 31);

    ladder_work.scene_no = 0;
    ladder_work.cur_door_no = 0;
    ladder_work.upstairs_scene = NO_WAY;
    ladder_work.upstairs_door_no = NO_WAY;
    ladder_work.downstairs_scene = NO_WAY;
    ladder_work.downstairs_door_no = NO_WAY;
    if (src) {
        ladder_work = *src;
        if (ladder_work.upstairs_scene == NO_WAY && ladder_work.downstairs_scene != NO_WAY) {
            EventDriverWakeUpEventText(&ladder_sb10door31_down, 0);
        } else if (ladder_work.upstairs_scene != NO_WAY && ladder_work.downstairs_scene == NO_WAY) {
            EventDriverWakeUpEventText(&ladder_up, 0);
        }
    }
    return -1;
}

/* the same for door 33, between scenes 11 and 12 */
// XBOX 0x000ff780 PC 0x004fd3b0
int DoorCheckAtSb11Door33(int scene_no)
{
    const LadderData *src = GetLadderData(GAME_STAGE_SUBWAY, scene_no, 33);

    ladder_work.scene_no = 0;
    ladder_work.cur_door_no = 0;
    ladder_work.upstairs_scene = NO_WAY;
    ladder_work.upstairs_door_no = NO_WAY;
    ladder_work.downstairs_scene = NO_WAY;
    ladder_work.downstairs_door_no = NO_WAY;
    if (src) {
        ladder_work = *src;
        if (ladder_work.upstairs_scene == NO_WAY && ladder_work.downstairs_scene != NO_WAY) {
            EventDriverWakeUpEventText(&ladder_sb11door33_down, 0);
        } else if (ladder_work.upstairs_scene != NO_WAY && ladder_work.downstairs_scene == NO_WAY) {
            EventDriverWakeUpEventText(&ladder_up, 0);
        }
    }
    return -1;
}

/* ---------------------------------------------------------------- ladders of the water prison that lead to another place of the same scene */

/* where Henry stands afterwards. sfObj.kind, set in the object list, chooses the row; of mz31_updown_dst the first is up, the second down */
static const float mz31_up_dst[3][4] = {
    { -355.0f, 490.0f, 170.0f, 0.0f },
    { 80.0f, -20.0f, 110.0f, 0.0f },
    { 390.0f, -1270.0f, 10.0f, 0.0f },
};
static const float mz31_down_dst[3][4] = {
    { -700.0f, 1220.0f, 30.0f, 0.0f },
    { 50.0f, 490.0f, 370.0f, 0.0f },
    { 390.0f, -1270.0f, 10.0f, 0.0f },
};
static const float mz31_updown_dst[2][4] = {
    { 390.0f, -2550.0f, 10.0f, 0.0f },
    { 390.0f, -20.0f, 10.0f, 0.0f },
};
static const float mz40_up_dst[2][4] = {
    { -1050.0f, -120.0f, -19.0f, 0.0f },
    { 740.0f, -1240.0f, -150.0f, 0.0f },
};
static const float mz40_down_dst[2][4] = {
    { -1050.0f, 1160.0f, -220.0f, 0.0f },
    { 700.0f, 35.0f, -150.0f, 0.0f },
};

_EventDriver mz31_ladder_up = { 0, 0, mz_ladder_construct, ev_mz31_ladder_up_exec, 0, mz_ladder_destruct, 0, { (int)MsgCommon_LadderUp } };
_EventDriver mz31_ladder_down = { 0, 0, mz_ladder_construct, ev_mz31_ladder_down_exec, 0, mz_ladder_destruct, 0, { (int)MsgCommon_LadderDown } };
_EventDriver mz31_ladder_updown = {
    0, 0, mz_ladder_construct, ev_mz31_ladder_updown_exec, 0, mz_ladder_destruct, 0, { (int)MsgCommon_LadderUpDown }
};
_EventDriver mz40_ladder_up = { 0, 0, mz_ladder_construct, ev_mz40_ladder_up_exec, 0, mz_ladder_destruct, 0, { (int)MsgCommon_LadderUp } };
_EventDriver mz40_ladder_down = { 0, 0, mz_ladder_construct, ev_mz40_ladder_down_exec, 0, mz_ladder_destruct, 0, { (int)MsgCommon_LadderDown } };

// XBOX 0x000ff830 PC 0x004fd460
static void ladder_ui_init(void)                /* no button moves Henry and nothing hurts him meanwhile */
{
    PlayerUIMotionStop();
    PlayerSetInvincible();
    GameGuiDispOff();
    GamePauseDisable();
}

static void ladder_ui_end(void)
{
    PlayerUIMotionStart();
    PlayerStopGotmode();
    PlayerStopInvincible();
    GameGuiDispOn();
    GamePauseEnable();
}

/* Darkens the picture, moves Henry to dst and brightens it again. Returns 1 when that is done. rot is not used. */
// XBOX 0x000ff850 PC 0x004fd480
static int ladder_move(sfObj *obj, const float *dst, float rot)
{
    int rtv = 0;
    _PLAYER_WORK *pwk = PlayerGetCurrentWork();

    switch (obj->step_s) {
    case LADDER_MOVE_DARKEN:
        sfFilterAutoFadeSetTarget(FADE_MAX, 4);
        obj->step_s++;
        /* fall through */
    case LADDER_MOVE_DARK:
        if (sfFilterAutoFadeCheckEnd()) {
            sgVectorCopy(pwk->pos, dst);
            obj->step_s++;
        }
        break;
    case LADDER_MOVE_BRIGHTEN:
        sfFilterAutoFadeSetTarget(0, 4);
        obj->step_s++;
        /* fall through */
    case LADDER_MOVE_BRIGHT:
        if (sfFilterAutoFadeCheckEnd()) rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000ff8e0 PC 0x004fd520
static int ev_mz_ladder_exec(sfObj *obj, const float *dst, float rot)
{
    int rtv = 0;

    switch (obj->step) {
    case LADDER_STEP_ASK:
        if (ev_cmn_exec_mcd(obj)) obj->step++;
        break;
    case LADDER_STEP_ANSWER:
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
            ladder_ui_init();
            obj->step++;
        } else {
            obj->step = LADDER_STEP_END;
        }
        break;
    case LADDER_STEP_MOVE:
        if (ladder_move(obj, dst, rot)) obj->step = LADDER_STEP_END;
        break;
    case LADDER_STEP_END:
        ladder_ui_end();
        rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000ffa10 PC 0x004fd650
static int ev_mz31_ladder_up_exec(sfObj *obj)
{
    short no = obj->kind;
    return ev_mz_ladder_exec(obj, mz31_up_dst[no], 0.0f);
}

// XBOX 0x000ffa40 PC 0x004fd680
static int ev_mz31_ladder_down_exec(sfObj *obj)
{
    short no = obj->kind;
    return ev_mz_ladder_exec(obj, mz31_down_dst[no], 0.0f);
}

// XBOX 0x000ffa70 PC 0x004fd6b0
static int ev_mz31_ladder_updown_exec(sfObj *obj)
{
    int rtv = 0;
    int last;

    switch (obj->step) {
    case LADDER_STEP_ASK:
        if (ev_cmn_exec_mcd(obj)) obj->step++;
        break;
    case LADDER_STEP_ANSWER:
        last = MessageCtrlDtSelectedAtLast();
        if (last == LADDER_ANSWER_NEITHER) {
            obj->step = LADDER_STEP_END;
            break;
        }
        ladder_ui_init();
        if (last == LADDER_ANSWER_UP) obj->step = LADDER_STEP_MOVE;
        else if (last == LADDER_ANSWER_DOWN) obj->step = LADDER_STEP_MOVE_DOWN;
        break;
    case LADDER_STEP_MOVE:
        if (ladder_move(obj, mz31_updown_dst[0], 0.0f)) obj->step = LADDER_STEP_END;
        break;
    case LADDER_STEP_MOVE_DOWN:
        if (ladder_move(obj, mz31_updown_dst[1], 0.0f)) obj->step = LADDER_STEP_END;
        break;
    case LADDER_STEP_END:
        ladder_ui_end();
        rtv = 1;
        break;
    }
    return rtv;
}

/* In the program these two are one function: the end sets up the question once more, as the start did. */
// XBOX 0x000ffbc0 PC 0x004fd820
static int mz_ladder_construct(sfObj *obj) { return ev_cmn_init_mcd_val0(obj); }
// XBOX 0x000ffbc0 PC 0x004fd820
static int mz_ladder_destruct(sfObj *obj) { return ev_cmn_init_mcd_val0(obj); }

// XBOX 0x000ffbd0 PC 0x004fd830
static int ev_mz40_ladder_up_exec(sfObj *obj)
{
    short no = obj->kind;
    return ev_mz_ladder_exec(obj, mz40_up_dst[no], 0.0f);
}

// XBOX 0x000ffc00 PC 0x004fd860
static int ev_mz40_ladder_down_exec(sfObj *obj)
{
    short no = obj->kind;
    return ev_mz_ladder_exec(obj, mz40_down_dst[no], 0.0f);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
