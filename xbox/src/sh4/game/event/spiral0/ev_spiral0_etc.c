/* sh4/game/event/spiral0/ev_spiral0_etc.c: the doors of the spiral stairs. st_next_stage joins each door with the place in another world, or in
   another scene of the stairs, to which it leads. The events here go out through the doors; EvGotoSpiral comes in from the other side. At the end
   the superintendent's diary, and the seal on the door of scene 7. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_spiral0.h"
#include "sys_sound.h"
#include "game_misc_map.h"

typedef struct {
    int stage;                                  /* 00 the place in the other world */
    int scene;                                  /* 04 */
    sgVec4 pos;                                 /* 08 where the player stands there */
    float rot_y;                                /* 18 */
    int spiral_scene;                           /* 1c the stairs' scene */
    sgVec4 spiral_pos;                          /* 20 */
    float spiral_rot_y;                         /* 30 */
    DOOR_MAT door_mat;                          /* 34 for the sounds; 0: none */
    int flag;                                   /* 38 two event flags to set, in both directions; 0: none */
    int flag2;                                  /* 3c */
} _StNextStage;                                 /* 0x40 bytes */

/* The object that carries a door's event says in its kind which line is meant, from 0 on. By the stairs' scenes: 0 and 1 are the doors of scene 1,
   2 and 3 of scene 2, 4 and 5 of scene 3, 6 and 7 of scene 6, 8 and 9 of scene 4, 10 and 11 of scene 7, 12 and 13 of scene 5. This is also the way
   down. The flags, ..._SECOND_VISIT, say that he has come to that world from the stairs; for the past home they are 917 and
   1173, for which nobody asks. */
static _StNextStage st_next_stage[] = {
    { GAME_STAGE_HOSPITAL, 34, { 0.0f, 2619.0f, 5858.0f, 0.0f }, PI,
      SCENE_ST01_UNDER_HOSPITAL, { -55.0f, -1.052f, 0.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_SUBWAY, 19, { -400.0f, -2.849f, -1890.0f, 0.0f }, 0.0f,
      SCENE_ST01_UNDER_HOSPITAL, { -55.0f, 3811.0f, 0.0f, 0.0f }, PI, DOOR_MAT_STEEL, EVENT_SB_SECOND_VISIT, 0 },
    { GAME_STAGE_SUBWAY, SCENE_SB23_WALTER, { 48.0f, 0.0f, -2922.0f, 0.0f }, 0.0f,
      SCENE_ST02_UNDER_SUBWAY, { -55.0f, -1.052f, 0.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_FOREST, 19, { 239.0f, 0.0f, 2725.0f, 0.0f }, PI,
      SCENE_ST02_UNDER_SUBWAY, { -55.0f, 3811.0f, 0.0f, 0.0f }, PI, DOOR_MAT_STEEL, EVENT_FR_SECOND_VISIT, EVENT_FR_SECOND_VISIT_B },
    { GAME_STAGE_FOREST, 22, { -171.0f, 0.0f, 390.0f, 0.0f }, 2.531f,
      SCENE_ST03_UNDER_FOREST, { -55.0f, -1.052f, 0.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_SPIRAL, 6, { -326.0f, 0.0f, 8.0f, 0.0f }, 1.57f,
      SCENE_ST03_UNDER_FOREST, { -55.0f, 3811.0f, 0.0f, 0.0f }, PI, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_SPIRAL, SCENE_ST03_UNDER_FOREST, { -55.0f, 3811.0f, 0.0f, 0.0f }, PI,
      6, { -326.0f, 0.0f, 8.0f, 0.0f }, 1.57f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_WATER, SCENE_MZ43_SECOND_START, { 75.0f, 0.0f, -350.0f, 0.0f }, PI,
      6, { -406.675f, 0.0f, 2.144f, 0.0f }, -1.57f, DOOR_MAT_NONE, 0, 0 },
    { GAME_STAGE_WATER, 42, { -4278.0f, 0.0f, -4280.0f, 0.0f }, 0.768f,
      SCENE_ST04_UNDER_WATER, { -55.0f, -1.052f, 0.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_BUILDING, SCENE_BD03_SCRATCH, { -2250.0f, 1600.0f, 1627.0f, 0.0f }, 1.57f,
      SCENE_ST04_UNDER_WATER, { -55.0f, 3811.0f, 0.0f, 0.0f }, PI, DOOR_MAT_STEEL, EVENT_BD_SECOND_VISIT, 0 },
    { GAME_STAGE_BUILDING, 27, { 141.0f, 6400.0f, 0.0f, 0.0f }, 1.57f,
      SCENE_ST07_WALL_MEN, { 79.0f, 0.0f, -755.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_SPIRAL, SCENE_ST05_UNDER_BUILDING, { -52.0f, -8.219f, 0.0f, 0.0f }, 0.0f,
      SCENE_ST07_WALL_MEN, { 73.0f, 0.0f, 1705.0f, 0.0f }, PI, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_SPIRAL, SCENE_ST07_WALL_MEN, { 73.0f, 0.0f, 1705.0f, 0.0f }, PI,
      SCENE_ST05_UNDER_BUILDING, { -52.0f, -8.219f, 0.0f, 0.0f }, 0.0f, DOOR_MAT_STEEL, 0, 0 },
    { GAME_STAGE_PAST_HOME, SCENE_CM21_OLD_ROOM_302, { 649.0f, 0.0f, 411.0f, 0.0f }, -1.57f,
      SCENE_ST05_UNDER_BUILDING, { -1094.0f, 6287.474f, 863.0f, 0.0f }, PI, DOOR_MAT_WOOD, 917, 1173 }
};

#define SPDOOR_TO_WATER 7                       /* the line above that has a rule of its own: sfObj.kind of its door */

/* the door's sounds: it opens now, and closes when the next scene is there */
static void EvSpiralDoorSeOpenClose(DOOR_MAT mat)
{
    if (mat) {
        DoorSeCallOpenInstantly(mat);
        DoorSeCallCloseReserve(mat);
    }
}

/* sfObj.step of the doors' events; in SPDOOR_STEP_GO sfObj.step_s says what comes first */
#define SPDOOR_STEP_GO 0
#define SPDOOR_STEP_REFUSED 1                   /* only a text */
#define SPDOOR_SUB_LEAVE 0
#define SPDOOR_SUB_ASK 100                      /* a question before */

/* Eileen must be near, or the text says that Henry cannot leave her behind. */
int ev_spiral0_door_init(sfObj *obj)
{
    _EventInst *evinst;

    if (EileenIsWithHenry()) {
        evinst = EventObjEventinst(obj);
        EventInstSetGuiDispOn(evinst, 1);
        EileenSetWithHenry();
        obj->step = SPDOOR_STEP_GO;
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_EileenCantPlaced);
        obj->step = SPDOOR_STEP_REFUSED;
    }
    return 1;
}

/* Out through the door of line obj->kind. */
// XBOX 0x000e9eb0 PC 0x004e6e00
static int ev_spiral0_door_exec(sfObj *obj)
{
    _StNextStage *next;
    int i;
    int ret = 0;

    switch (obj->step) {
    case SPDOOR_STEP_GO:
        switch (obj->step_s) {
        case SPDOOR_SUB_ASK:                    /* never reached: only ev_spiral0_elevator asks */
            if (ev_cmn_exec_mcd(obj)) {
                if (MessageCtrlDtSelectedAtLast() != MES_ANSWER_YES) ret = 1;
                else obj->step_s = SPDOOR_SUB_LEAVE;
            }
            break;

        case SPDOOR_SUB_LEAVE:
            i = (short)obj->kind;
            if (i >= sizeof(st_next_stage) / sizeof(st_next_stage[0])) i = 0;
            next = &st_next_stage[i];

            /* To the water prison. The first time after Henry has left the forest with Eileen, scene 33 comes first, where event 186
               plays its demo; after that he goes straight to scene 43. */
            if ((short)obj->kind == SPDOOR_TO_WATER) {
                if (!EVENT_FLAG_CHECK(EVENT_MZ33_DEMO_OVER) && EVENT_FLAG_CHECK(EVENT_FR_LEFT_WITH_EILEEN))
                    GameSetNextStage(GAME_STAGE_WATER, SCENE_MZ33_TOWER_TOP);
                else St03GotoMz43SetPlayerPos();
            } else {
                if (gamew.stage == next->stage) GameSetNextScene(next->scene);
                else GameSetNextStage(next->stage, next->scene);
                PlayerSetNextStartPos(next->pos, next->rot_y);
                EvSpiralDoorSeOpenClose(next->door_mat);
            }

            if (next->flag) EVENT_FLAG_ON(next->flag);
            if (next->flag2) EVENT_FLAG_ON(next->flag2);
            ret = 1;
            break;
        }
        break;

    case SPDOOR_STEP_REFUSED:
        if (ev_cmn_exec_mcd(obj)) ret = 1;
        break;
    }
    return ret;
}
_EventDriver ev_spiral0_door = { 0, ev_cmn_trgchk_mcd, ev_spiral0_door_init, ev_spiral0_door_exec };

/* The door out of scene 7, where the Wall Men hang. Until it is open (event 3167, at the end of this file) there is only a
   text: "There's a message carved into the door." */
// XBOX 0x000ea000 PC 0x004e6f60
static int ev_spiral0_door_boss_init(sfObj *obj)
{
    _EventInst *evinst;

    if (!EVENT_FLAG_CHECK(EVENT_ST07_DOOR_OPEN)) {
        MessageCtrlDtInit((McdData *)MsgSpiral0_st07_SealDoor);
        obj->step = SPDOOR_STEP_REFUSED;
    } else if (EileenIsWithHenry()) {
        evinst = EventObjEventinst(obj);
        EventInstSetGuiDispOn(evinst, 1);
        EileenSetWithHenry();
        obj->step = SPDOOR_STEP_GO;
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_EileenCantPlaced);
        obj->step = SPDOOR_STEP_REFUSED;
    }
    return 1;
}
_EventDriver ev_spiral0_door_boss = { 0, ev_cmn_trgchk_mcd, ev_spiral0_door_boss_init, ev_spiral0_door_exec };

/* A lift: as a door, but it asks first, with the hole's "Enter the hole?". No scene has it. In scene 6 stands ev_spiral0_elevator_non_eileen below: it
   goes as soon as Henry is on the spot, asks nothing, and does not look whether Eileen is near. */
// XBOX 0x000ea080 PC 0x004e6fe0
static int ev_spiral0_elevator_init(sfObj *obj)
{
    _EventInst *evinst;

    if (EileenIsWithHenry()) {
        evinst = EventObjEventinst(obj);
        EventInstSetGuiDispOn(evinst, 1);
        EileenSetWithHenry();
        MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
        obj->step = SPDOOR_STEP_GO;
        obj->step_s = SPDOOR_SUB_ASK;
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_EileenCantPlaced);
        obj->step = SPDOOR_STEP_REFUSED;
    }
    return 1;
}
_EventDriver ev_spiral0_elevator = { 0, ev_cmn_trgchk_mcd, ev_spiral0_elevator_init, ev_spiral0_door_exec };
_EventDriver ev_spiral0_elevator_non_eileen = { 0, 0, 0, ev_spiral0_door_exec };

/* The second door of scene 2, to the forest. The first time Henry only unlocks it (3120, which sets EVENT_ST02_DOOR_UNLOCKED), from then on he goes
   through (3121). The door in the forest waits for the same flag (ev_forest0_text.c). */
#define UNLOCK_STEP_BEGIN 0                     /* sfObj.step */
#define UNLOCK_STEP_TEXT 1

// XBOX 0x000ea0f0 PC 0x004e7050
static int ev_spiral0_st02_under_unlock_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case UNLOCK_STEP_BEGIN:
        sfSeCallEx(SE_STEEL_DOOR_UNLOCK, 1.0f, 0.0f, 0, 1);
        obj->step++;
    /* fall through */
    case UNLOCK_STEP_TEXT:
        if (MessageCtrlDtMain()) ret = 1;
        break;
    }
    return ret;
}
_EventDriver ev_spiral0_st02_under_unlock = {
    3120, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_spiral0_st02_under_unlock_exec, 0, 0, 0, { (int)MsgCommon_OpenKey }
};
_EventDriver ev_spiral0_st02_under_door = { 3121, ev_cmn_trgchk_mcd, ev_spiral0_door_init, ev_spiral0_door_exec };

#define MAP_DOOR_TO_STAIRS 0x81                 /* the number that this way has on the maps */

/* From another world into the stairs: by the line for the scene Henry is in now. On the maps of three worlds the way
   is marked as passed. */
// XBOX 0x000ea140 PC 0x004e70a0
void EvGotoSpiral(void)
{
    int i;
    _StNextStage *next;

    for (i = 0; i < sizeof(st_next_stage) / sizeof(st_next_stage[0]); i++) {
        next = &st_next_stage[i];
        if (next->stage == gamew.stage && next->scene == gamew.scene) {
            if (gamew.stage == GAME_STAGE_SPIRAL) GameSetNextScene(next->spiral_scene);
            else GameSetNextStage(GAME_STAGE_SPIRAL, next->spiral_scene);
            PlayerSetNextStartPos(next->spiral_pos, next->spiral_rot_y);
            EvSpiralDoorSeOpenClose(next->door_mat);
            if (next->flag) EVENT_FLAG_ON(next->flag);
            if (next->flag2) EVENT_FLAG_ON(next->flag2);

            switch (gamew.stage) {
            case GAME_STAGE_SUBWAY:
                miscMapDoorSetHistory(GAME_STAGE_SUBWAY, MAP_DOOR_TO_STAIRS, DOOR_HISTORY_PASSED);
                break;
            case GAME_STAGE_BUILDING:
                miscMapDoorSetHistory(GAME_STAGE_BUILDING, MAP_DOOR_TO_STAIRS, DOOR_HISTORY_PASSED);
                break;
            case GAME_STAGE_HOSPITAL:
                miscMapDoorSetHistory(GAME_STAGE_HOSPITAL, MAP_DOOR_TO_STAIRS, DOOR_HISTORY_PASSED);
                break;
            }
            break;
        }
    }
}

/* the superintendent's diary in scene 5 */
_EventDriver ev_spiral0_1400 = { 1400, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSpiral0_1400 } };

#define ST07_CAM_ANG_X (-25.8f)
#define ST07_OPEN_STEP_BEGIN 0                  /* sfObj.step */
#define ST07_OPEN_STEP_TEXT 1

/* 3167, once the bodies of the Wall Men have come down (EVENT_KABEBOSS_FALLEN): the door of scene 7 opens. A camera of its own looks at it while the
   text is shown.
   BUG (original): the angle is meant in degrees, as in the scenes' tables, but the function takes radians. So the camera looks down by 38 degrees
   and not by 26. */
// XBOX 0x000ea260 PC 0x004e71c0
static int ev_spiral0_st07_door_open_exec(sfObj *obj)
{
    float view_angle;
    sgVec4 cam_pos = { 75.0f, -900.0f, 894.0f, 1.0f };
    int ret = 0;

    switch (obj->step) {
    case ST07_OPEN_STEP_BEGIN:
        view_angle = CameraEngine_GetViewAngle();
        CameraEngine_SetBypassCameraByAngle(cam_pos, ST07_CAM_ANG_X, 0.0f, view_angle);
        obj->step++;
        break;
    case ST07_OPEN_STEP_TEXT:
        view_angle = CameraEngine_GetViewAngle();
        CameraEngine_SetBypassCameraByAngle(cam_pos, ST07_CAM_ANG_X, 0.0f, view_angle);
        if (ev_cmn_exec_mcd(obj)) {
            obj->step++;
            ret = 1;
        }
        break;
    }
    return ret;
}
_EventDriver ev_spiral0_st07_door_open = {
    3167, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_spiral0_st07_door_open_exec, 0, 0, 0, { (int)MsgSpiral0_st07_OpenKey }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
