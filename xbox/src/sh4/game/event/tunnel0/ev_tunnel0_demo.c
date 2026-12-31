/* sh4/game/event/tunnel0/ev_tunnel0_demo.c: the demos of Henry crawling through the tunnel: one to each side for every scene. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b9d3c, without the three numbers of sh4.h in front of them */
#include "ev_tunnel0.h"

static int to_3ldk;                             /* 1: he comes from another stage and goes back to the flat */

/* Not once he is on his way out: the end of the event (GameSetNextStage) makes the tunnel gamew.prev_stage, so that it does not begin again. */
// XBOX 0x000ea6d0 PC 0x004e7640
static int ev_tunnel0_trgchk_common(sfObj *obj)
{
    if (gamew.prev_stage == GAME_STAGE_TUNNEL) return 0;
    return ev_demo_trgchk(obj);
}

// XBOX 0x000ea6f0 PC 0x004e7660
static int ev_tunnel0_init_common(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    sfWork val;
    int demo_no[12][2] = {                      /* a line for each scene: to the other stage, to the flat; -1: none */

        { -1, -1 }, { 201, 200 }, { 202, 203 }, { 204, 205 }, { 206, 207 }, { 208, 209 }, { 210, 211 }, { 212, 213 }, { 214, 215 },
        { 216, 217 }, { 218, 219 }, { 220, 221 }
    };
    if (gamew.prev_stage == GAME_STAGE_3LDK) {
        to_3ldk = 0;
    } else {
        to_3ldk = 1;
        EVENT_FLAG_ON(EVENT_CAME_THROUGH_HOLE);
    }
    val.si = demo_no[gamew.scene][to_3ldk];
    EventInstSetValAddr(inst, 0, val.pt);
    if (val.si != -1) return ev_demo_init(obj);
    return 1;
}

// XBOX 0x000ea830 PC 0x004e77a0
static int ev_tunnel0_exec_common(sfObj *obj)
{
    sfWork val;
    val = EventInstVal(EventObjEventinst(obj), 0);
    if (val.si != -1) return ev_demo_exec(obj);
    return ev_cmn_exec_dummy(obj);
}

// XBOX 0x000ea870 PC 0x004e77e0
static int ev_tunnel0_draw_common(sfObj *obj)
{
    sfWork val;
    val = EventInstVal(EventObjEventinst(obj), 0);
    if (val.si != -1) return ev_demo_draw(obj);
    return 1;
}

static void ev_tunnel0_set_player_pos(void)
{
    if (!to_3ldk) HoleSetAnotherPlayerPositionRot();
    else WakedemoSetNextPlayerPositionRot();
}

// XBOX 0x000ea8a0 PC 0x004e7810
static int ev_tunnel0_end_common(sfObj *obj)
{
    GameSetNextStage(HoleStageToGo(), HoleSceneToGo());
    ev_tunnel0_set_player_pos();
    return ev_demo_end(obj);
}

/* 73: only after the first exit (ev_tunnel0_etc.c), and when Henry has gone into the hole in scene 3 of the subway */
// XBOX 0x000ea8e0 PC 0x004e7850
static int ev_tunnel0_gt01_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_TUNNEL_PASSED) && EVENT_FLAG_CHECK(EVENT_SB03_HOLE_USED)) return ev_tunnel0_trgchk_common(obj);
    return 0;
}
_EventDriver ev_tunnel0_gt01_camera_demo = {
    73, ev_tunnel0_gt01_trgchk, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};

/* scenes 2 to 5: until an event of the world behind has happened, he comes out at another place than the hole's */
static int ev_tunnel0_gt02_end(sfObj *obj);
_EventDriver ev_tunnel0_gt02_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_gt02_end, blank_loadfiles
};

// XBOX 0x000ea910 PC 0x004e7880
static int ev_tunnel0_gt02_end(sfObj *obj)
{
    GameSetNextStage(HoleStageToGo(), HoleSceneToGo());
    if (!EVENT_FLAG_CHECK(EVENT_FR_FIRST_DEMO_OVER) && !to_3ldk) {
        sgVec4 start_pos = { -788.667f, -1.893f, 2160.194f };
        PlayerSetNextStartPos(start_pos, 2.932f);
    } else {
        ev_tunnel0_set_player_pos();
    }
    return ev_demo_end(obj);
}
static int ev_tunnel0_gt03_end(sfObj *obj);
_EventDriver ev_tunnel0_gt03_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_gt03_end, blank_loadfiles
};

// XBOX 0x000ea9c0 PC 0x004e7920
static int ev_tunnel0_gt03_end(sfObj *obj)
{
    GameSetNextStage(HoleStageToGo(), HoleSceneToGo());
    if (!EVENT_FLAG_CHECK(EVENT_MZ_FIRST_DEMO_OVER) && !to_3ldk) {
        sgVec4 start_pos = { 150.0f, 0.0f, -1800.0f, 0.0f };
        PlayerSetNextStartPos(start_pos, -(PI / 2.0f));
    } else {
        ev_tunnel0_set_player_pos();
    }
    return ev_demo_end(obj);
}
static int ev_tunnel0_gt04_end(sfObj *obj);
_EventDriver ev_tunnel0_gt04_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_gt04_end, blank_loadfiles
};

// XBOX 0x000eaa60 PC 0x004e79c0
static int ev_tunnel0_gt04_end(sfObj *obj)
{
    GameSetNextStage(HoleStageToGo(), HoleSceneToGo());
    if (!EVENT_FLAG_CHECK(EVENT_BD_FIRST_DEMO_OVER) && !to_3ldk) {
        sgVec4 start_pos = { -5800.0f, 0.0f, 0.0f };
        PlayerSetNextStartPos(start_pos, 1.518f);
    } else {
        ev_tunnel0_set_player_pos();
    }
    return ev_demo_end(obj);
}
static int ev_tunnel0_gt05_end(sfObj *obj);
_EventDriver ev_tunnel0_gt05_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_gt05_end, blank_loadfiles
};

// XBOX 0x000eab00 PC 0x004e7a60
static int ev_tunnel0_gt05_end(sfObj *obj)
{
    GameSetNextStage(HoleStageToGo(), HoleSceneToGo());
    if (!EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER) && !to_3ldk) {
        sgVec4 start_pos = { 0.0f, 0.0f, 7600.0f };
        PlayerSetNextStartPos(start_pos, PI);
    } else {
        ev_tunnel0_set_player_pos();
    }
    return ev_demo_end(obj);
}
_EventDriver ev_tunnel0_gt06_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
_EventDriver ev_tunnel0_gt07_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
_EventDriver ev_tunnel0_gt08_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
_EventDriver ev_tunnel0_gt09_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
_EventDriver ev_tunnel0_gt10_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
_EventDriver ev_tunnel0_gt11_camera_demo = {
    0, ev_tunnel0_trgchk_common, ev_tunnel0_init_common, ev_tunnel0_exec_common, ev_tunnel0_draw_common, ev_tunnel0_end_common, blank_loadfiles
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
