/* sh4/game/event/hospital0/ev_hospital0_demo.c: the demos of the hospital world, where Henry finds Eileen: 155 the arrival, 2290 at the lift,
   156 the photo in scene 9, 44 she is found and comes along, 163 the two go to the hole of scene 6, which she cannot see, 45 he comes back to her with
   the letter.
   Each has its list of files (characters and things of the demo) and a line, the _EventDriver, with the demo's number at its end. */
#include "ev_hospital0.h"
#include "sf_filter.h"
#include "eileen.h"

#define HS01_DOOR 1

/* 155: the world's first demo, then on through door 1 of the scene. Only there the place for a "continue" is saved: hs01_set_continue
   (game_hospital.c). */
static int ev_hospital0_hs01_155_exec(sfObj *obj);
static int ev_hospital0_hs01_155_end(sfObj *obj);
static unsigned int ev_hospital0_hs01_155_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x26b, 0), HOSPITAL_FILE(0x261, 0), EVENT_FILE_END };
_EventDriver ev_hospital0_hs01_155 = {
    155, ev_demo_trgchk, ev_demo_init, ev_hospital0_hs01_155_exec, ev_demo_draw, ev_hospital0_hs01_155_end, ev_hospital0_hs01_155_file, { 40 }
};

static int ev_hospital0_hs01_155_exec(sfObj *obj) { return ev_demo_exec_nfade(obj, 1.0f, 0.5f); }

// XBOX 0x000e5ae0 PC 0x004e2ac0
static int ev_hospital0_hs01_155_end(sfObj *obj)
{
    int *door;
    int next_scene;

    DemoModeExit();
    sfFilterAutoFadeSetCurrent(128);
    GameCommonMapDrawOn();
    door = GameSceneLinkGetDoor(gamew.scene, HS01_DOOR);
    if (!door) return ev_demo_end(obj);
    gamew.player_touch_door_no = HS01_DOOR;
    next_scene = GameSceneLinkDoorNextSceneNo(door);
    GameSetNextSceneDoor(next_scene, HS01_DOOR);
    hs01_set_continue = 1;
    DoorSeCallOpen(SCENE_HS01_ARRIVAL, HS01_DOOR);
    DoorSeCallCloseReserve(DOOR_MAT_STEEL);
    return ev_demo_end(obj);
}

/* 44: Eileen is found, and from here on she comes along. The photo of scene 9 now lies on the floor, as after event 156. */
static const unsigned int ev_hospital0_hs10_044_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x254, 0), EVENT_FILE_END };

// XBOX 0x000e5b50 PC 0x004e2b30
static int ev_hospital0_hs10_044_end(sfObj *obj)
{
    static sgVec4 e_pos = { 238.577f, 0.0f, -216.183f, 0.0f };
    sgVec4 r;

    sgQuatFromAxisAngle(r, sg_vector_unit_y, 0.0f);
    EileenCall();
    EileenWarp(GAME_STAGE_HOSPITAL, SCENE_HS10_EILEEN, e_pos, r);
    EVENT_FLAG_ON(EVENT_HS09_PHOTO_DOWN);
    return ev_demo_end(obj);
}

_EventDriver ev_hospital0_hs10_044 = {
    44, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_hospital0_hs10_044_end, (unsigned int *)ev_hospital0_hs10_044_file, { 42 }
};

/* 156: "Eileen... Are you still alive...?" */
static unsigned int ev_hospital0_hs10_156_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x270, 0), HOSPITAL_FILE(0x28e, 0), EVENT_FILE_END };
_EventDriver ev_hospital0_hs10_156 = {
    156, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_demo_end, ev_hospital0_hs10_156_file, { 41 }
};

/* ---------------------------------------------------------------- 163: Eileen at the hole of scene 6. After the demo Henry goes in alone */

static int ev_hospital0_hs06_163_end(sfObj *obj);
static unsigned int ev_hospital0_hs06_163_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x254, 0), EVENT_FILE_END };
_EventDriver ev_hospital0_hs06_163 = {
    163, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_hospital0_hs06_163_end, ev_hospital0_hs06_163_file, { 43 }
};

// XBOX 0x000e5ba0 PC 0x004e2b90
static int ev_hospital0_hs06_163_end(sfObj *obj)
{
    HoleAnotherToHole();
    return ev_demo_end(obj);
}

/* "go into the hole?": with yes the demo follows */
// XBOX 0x000e5bb0 PC 0x004e2ba0
static int ev_hospital0_hs06_163_msg_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EventDriverWakeUpEvent(&ev_hospital0_hs06_163, 0);
    return 1;
}
_EventDriver ev_hospital0_hs06_163_msg = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_hospital0_hs06_163_msg_end, 0, { (int)MsgCommon_QustionEnterHole }
};
_EventDriver ev_hospital0_hs06_163_not_near = EV_TEXT(0, MsgCommon_EileenCantPlaced);

/* The hole itself. From the moment Eileen is found (EVENT_WHEELS_GONE) until demo 163 is over (EVENT_FLAT_HAUNTED) he can go in only with her near
   him, and the demo is played. Before and after that it is a hole like all others. */
// XBOX 0x000e5bd0 PC 0x004e2bc0
static int ev_hole_hospital0_hs06_exec(sfObj *obj)
{
    int bNearEileen;

    bNearEileen = EileenIsWithHenry();
    if (EVENT_FLAG_CHECK(EVENT_WHEELS_GONE) && !EVENT_FLAG_CHECK(EVENT_FLAT_HAUNTED)) {
        if (!bNearEileen) {
            EventDriverWakeUpEventText(&ev_hospital0_hs06_163_not_near, 0);
            return 1;
        }
        EventDriverWakeUpEventText(&ev_hospital0_hs06_163_msg, 0);
        return 1;
    }
    EventDriverWakeUpEventText(&ev_hole_allpurpose, 0);
    return 1;
}
_EventDriver ev_hole_hospital0_hs06 = { 0, ev_cmn_trgchk_mcd, 0, ev_hole_hospital0_hs06_exec };

/* 45: Henry is back, with the letter from the flat (EVENT_SMALL_KEY_TAKEN): "I might know a way to save you..." */
static int ev_hospital0_hs06_045_end(sfObj *obj);
static unsigned int ev_hospital0_hs06_45_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x254, 0), EVENT_FILE_END };
_EventDriver ev_hospital0_hs06_045 = {
    45, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_hospital0_hs06_045_end, ev_hospital0_hs06_45_file, { 44 }
};

static int ev_hospital0_hs06_045_end(sfObj *obj)
{
    GameSetContinue();
    return ev_demo_end(obj);
}

/* 2290: at the lift of scene 4 (its door in the demo: demo_event_hs.c) */
static int ev_hospital0_hs04_2290_end(sfObj *obj);
static unsigned int ev_hospital0_hs04_2290_file[] = { HOSPITAL_FILE(0x24e, 0), HOSPITAL_FILE(0x284, 0), EVENT_FILE_END };
_EventDriver ev_hospital0_hs04_2290 = {
    2290, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_hospital0_hs04_2290_end, ev_hospital0_hs04_2290_file, { 38 }
};

// XBOX 0x000e5c30 PC 0x004e2c20
static int ev_hospital0_hs04_2290_end(sfObj *obj)
{
    sgVec4 pos = { -233.0f, 0.0f, 1930.0f };
    PlayerSetLocalPos(pos, PLAYER_HENRY);
    PlayerSetAngleY(-0.89f, PLAYER_HENRY);
    return ev_demo_end(obj);
}
