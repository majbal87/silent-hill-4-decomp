/* sh4/game/event/water0/ev_water0_demo.c: the scenes of the story in the water prison, and what else is shown there as a demo: the jump through a
   hole, a floor that turns.

   In the order of the file: Henry's arrival; Andrew DeSalvo, who cries in his cell to be let out, until he escapes; the jump; the valves, and the
   escape, which follows the first turn of the third floor; Andrew's talk with Henry in scene 35; the gate of scene 33; the end of the first visit;
   and from the second visit the lift of scene 33 and a film.

   A number at the head of an event is that of its _EventDriver. Which event flags it waits for and which it sets: flags/event_flag_table_water.c. The
   jump, the valves, the escape and the gate's demo are started by a call from here or from ev_water0_etc.c, all others by the scenes' objects
   (objs/scene_obj_data_water.c). How the prison is built: see the head of ev_water0_etc.c. */
#include "ev_water0.h"
#include "eileen.h"
#include "sg_emrender.h"
#include "sys_apps.h"
#include "game_demo.h"
#include "game_misc_map.h"

/* 31: demo 30, the arrival. From here the game can be continued (GameSetContinue). */
static int ev_water0_mz01_031_end(sfObj *obj);
static unsigned int ev_water0_mz01_031_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_water0_mz01_031 = {
    31, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_water0_mz01_031_end, ev_water0_mz01_031_file, { 30 }
};

// XBOX 0x000eac60 PC 0x004e7bc0
static int ev_water0_mz01_031_end(sfObj *obj)
{
    GameSetContinue();
    ev_demo_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- Andrew in his cell, scene 2

   The next five functions are used twice: by event 32 below, where Henry is in the corridor (scene 1), and by the peephole, where he is in the
   middle room (scene 3; ev_water0_etc.c). Andrew is moved and voiced by "half demos": the game goes on beside them, with its own camera. */

typedef struct {                                /* behind and_obj->work_pt0 */
    sfCharacter chara;                          /* 00 */
    int half_demo_start;                        /* f0 1: the first demo has begun; before that he is not drawn */
    int demo_id;                                /* f4 not used */
} AndrewWork;                                   /* 0x100 bytes */
#define ANDREW_POS { -521.0f, -357.0f, 1250.0f }
#define DEMO_ANDREW_CRIES 323                   /* he wants to be let out; 324: he says that Walter will kill him */
#define DEMO_CHARA_ANDREW 306                   /* his number in the demos' files (demo_chara_list in game_demo.c) */
#define ANDREW_STEP_BEGIN 0                     /* sfObj.step of and_obj */
#define ANDREW_STEP_DEMOS 1
sfObj *and_obj;

/* Returns 1 until he has escaped. */
// XBOX 0x000eac80 PC 0x004e7e20
int ev_water0_andrew_trg(void) { return !EVENT_FLAG_CHECK(EVENT_ANDREW_ESCAPED); }

/* The picture stays dark until his first demo has begun. In scene 1 Henry cannot move either until then; for the peephole its own event sees to
   that. */
// XBOX 0x000eac90 PC 0x004e7be0
void ev_water0_andrew_init(void)
{
    and_obj = sfObjAllocate();
    sfObjConstruct(and_obj, sfObjFuncDummy);
    sfObjSetThread(and_obj, GAME_THREAD_ETC);
    and_obj->work_pt0 = sfObjWorkAllocateAlign16(and_obj, sizeof(AndrewWork));

    sfFilterAutoFadeSetCurrent(0x80);
    if (gamew.scene != SCENE_MZ03_MIDDLE_1F) PlayerUIMotionStop();
}

/* Plays one of his two demos, chosen at random, and when it is over again one of the two, for as long as this is called. */
// XBOX 0x000eacf0 PC 0x004e7c40
void ev_water0_andrew_exec(void)
{
    AndrewWork *wk = (AndrewWork *)and_obj->work_pt0;
    sgVec4 pos = ANDREW_POS;

    switch (and_obj->step) {
    case ANDREW_STEP_BEGIN:
        DemoSet(sgMathRandI() % 2 + DEMO_ANDREW_CRIES);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara, DEMO_CHARA_ANDREW);
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(ANDREW_FILE(0)), sfFileArcGetAddress(ANDREW_FILE(2)));
        sfCharacterSetTrans(&wk->chara, pos);
        and_obj->step++;
        break;

    case ANDREW_STEP_DEMOS:
        if (DemoMain()) {                       /* it is over: the next */
            DemoSet(sgMathRandI() % 2 + DEMO_ANDREW_CRIES);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara, DEMO_CHARA_ANDREW);
        }

        /* the first one begins: the picture comes back in half a second */
        if (DemoPlayFlag()) {
            if (wk->half_demo_start) break;
            wk->half_demo_start = 1;
            if (gamew.scene != SCENE_MZ03_MIDDLE_1F) PlayerUIMotionStart();
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        break;
    }
}

// XBOX 0x000eae60 PC 0x004e7dd0
void ev_water0_andrew_draw(void)
{
    AndrewWork *wk;

    wk = (AndrewWork *)and_obj->work_pt0;
    if (wk->half_demo_start) sfCharacterDraw(&wk->chara);
}

// XBOX 0x000eae80 PC 0x004e7df0
void ev_water0_andrew_end(void)
{
    AndrewWork *wk;

    wk = (AndrewWork *)and_obj->work_pt0;
    DemoSetHalfDemo(1);
    DemoDestroy();
    sfCharacterDestruct(&wk->chara);
}

/* 32: Andrew, while Henry is in scene 1. Henry turns his head to him if he is near enough. His words are full to 1.5 m and gone from 10 m on: the
   subtitles by Henry's distance, the voice by the camera's. The event does not end by itself, only with the scene. */
static int ev_water0_mz01_032_trgchk() { return ev_water0_andrew_trg(); }

// XBOX 0x000eaeb0 PC 0x004e7e30
static int ev_water0_mz01_032_init()
{
    ev_water0_andrew_init();
    return 1;
}

// XBOX 0x000eaec0 PC 0x004e7e40
static int ev_water0_mz01_032_exec()
{
    sgVec4 pos = ANDREW_POS;

    PlayerMoveNeckSetTarget(pos);
    ev_water0_andrew_exec();
    if (DemoPlayFlag()) DemoSetMessageAlphaAndVolume(METER(1.5f), METER(10.0f), pos);
    return 0;
}

// XBOX 0x000eaf30 PC 0x004e7eb0
static int ev_water0_mz01_032_draw()
{
    ev_water0_andrew_draw();
    return 1;
}

// XBOX 0x000eaf60 PC 0x004e7ee0
static int ev_water0_mz01_032_end()
{
    ev_water0_andrew_end();
    return 1;
}
_EventDriver ev_water0_mz01_032 = {
    32, ev_water0_mz01_032_trgchk, ev_water0_mz01_032_init, ev_water0_mz01_032_exec, ev_water0_mz01_032_draw, ev_water0_mz01_032_end
};

/* ---------------------------------------------------------------- demo 10: Henry jumps through the hole in a cell's floor

   Started by ev_hole_end (ev_water0_etc.c). One demo serves for the cells of all floors: DemoEventInitMZ010 (demo_event_mz.c) turns and moves it. */

typedef struct { int is_eileen_stand_ok; } JumpWork;    /* 1: Eileen has been put into her place */
static unsigned char jump_land_complete_flag;           /* set to 0 at the end, and never read */
static sfWork jump_demo_bright = { 10 };                /* the demo for a cell with light and for one without: the same, 10 */
static sfWork jump_demo_dark = { 10 };
static int ev_water0_mz_jump_init(sfObj *obj);
static int ev_water0_mz_jump_exec(sfObj *obj);
static int ev_water0_mz_jump_end(sfObj *obj);
_EventDriver ev_water0_mz_jump = {
    0, 0, ev_water0_mz_jump_init, ev_water0_mz_jump_exec, ev_demo_draw, ev_water0_mz_jump_end, 0, { 10 }
};

// XBOX 0x000eaf90 PC 0x004e7f10
static int ev_water0_mz_jump_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    int scene = gamew.scene;
    JumpWork *wk;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(JumpWork));
    wk = (JumpWork *)obj->work_pt0;
    if (wk) wk->is_eileen_stand_ok = 0;

    if (GameWaterIsBright(scene)) EventInstSetValAddr(inst, 0, jump_demo_bright.pt);
    else EventInstSetValAddr(inst, 0, jump_demo_dark.pt);

    ev_demo_init(obj);
    DemoSetLightUsePlayableLight(1);
    return 1;
}

/* If Eileen is with him, she is put beside the hole while the picture is still dark, to stay behind. */
// XBOX 0x000eb000 PC 0x004e7f80
static int ev_water0_mz_jump_exec(sfObj *obj)
{
    JumpWork *wk;

    wk = (JumpWork *)obj->work_pt0;
    if (wk) {
        if (sfFilterAutoFadeCheckFadeMax() == 1 && !wk->is_eileen_stand_ok) {
            if (EileenExistence() == EILEEN_IS_HERE) EileenEventMZHoleStand();
            wk->is_eileen_stand_ok = 1;
        }
    }
    return ev_demo_exec_nfade(obj, 0.5f, 0.5f);
}

/* Henry comes to the scene below: a cell of the next floor, at its door, or one of the rooms under the prison. Eileen does not come with him. */
// XBOX 0x000eb050 PC 0x004e7fd0
static int ev_water0_mz_jump_end(sfObj *obj)
{
    static const sgVec4 dst[4] = {              /* where he lands in the scenes 36 to 39; no hole leads to 39 */
        { -140.0f, 0.0f, 80.0f, 0.0f }, { -120.0f, 0.0f, 0.0f, 0.0f }, { 700.0f, 0.0f, -330.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }
    };
    int scene;
    int next_scene;
    int floor;                                  /* never read */
    int door_index;
    int index;
    _PLAYER_WORK *wk;                           /* never read */
    sgVec4 player_pos;

    scene = gamew.scene;
    next_scene = GameWaterGetNextSceneUnderHole(scene);
    if (next_scene) {
        floor = GameWaterPrisonSceneToFloor(next_scene);
        wk = PlayerGetCurrentWork();
        EileenSetAlone();

        if (next_scene == SCENE_MZ36_CELLAR || next_scene == SCENE_MZ37_CELLAR || next_scene == SCENE_MZ38_CELLAR_LOCK
            || next_scene == SCENE_MZ39_CELLAR_LAST) {
            switch (next_scene) {
            case SCENE_MZ36_CELLAR:
                index = 0;
                break;
            case SCENE_MZ37_CELLAR:
                index = 1;
                break;
            case SCENE_MZ38_CELLAR_LOCK:
                index = 2;
                break;
            case SCENE_MZ39_CELLAR_LAST:
                index = 3;
                break;
            }
            GameSetNextScene(next_scene);
            sgVectorCopy(player_pos, (float *)dst[index]);
            PlayerSetNextStartPos(player_pos, 0.0f);
        } else {
            door_index = GameWaterSceneToDoor(next_scene);
            GameSetNextSceneDoor(next_scene, door_index);
        }
    }
    EileenEventMZHoleStandEnd();
    ev_demo_end(obj);
    jump_land_complete_flag = 0;
    return 1;
}

/* ---------------------------------------------------------------- a valve turns a floor: demos 15 (to the right) and 16 (to the left)

   Started by ev_valve_end (ev_water0_etc.c), which has already turned the floor. "at_3f" is the third floor, scene 23, the others are for scene 13. */

static int ev_water_valve_demo_init(sfObj *obj);
static int ev_water_valve_demo_exec(sfObj *obj);
static int ev_water_valve_demo_draw(sfObj *obj);
static int ev_water_valve_demo_end(sfObj *obj);
static int ev_water_valve_demo_at_3f_end(sfObj *obj);
_EventDriver ev_water0_valve_demo_r = {
    0, 0, ev_water_valve_demo_init, ev_water_valve_demo_exec, ev_water_valve_demo_draw, ev_water_valve_demo_end, 0, { DEMO_MZ_FLOOR_RIGHT }
};
_EventDriver ev_water0_valve_demo_l = {
    0, 0, ev_water_valve_demo_init, ev_water_valve_demo_exec, ev_water_valve_demo_draw, ev_water_valve_demo_end, 0, { DEMO_MZ_FLOOR_LEFT }
};
_EventDriver ev_water0_valve_demo_at_3f_r = {
    0, 0, ev_water_valve_demo_init, ev_water_valve_demo_exec, ev_water_valve_demo_draw, ev_water_valve_demo_at_3f_end, 0, { DEMO_MZ_FLOOR_RIGHT }
};
_EventDriver ev_water0_valve_demo_at_3f_l = {
    0, 0, ev_water_valve_demo_init, ev_water_valve_demo_exec, ev_water_valve_demo_draw, ev_water_valve_demo_at_3f_end, 0, { DEMO_MZ_FLOOR_LEFT }
};

/* While a demo plays the scene's own objects are not drawn. In scene 13 the ladder would be missing, so this event makes one of its own.
   BUG (original): ladder_init (ev_water0_okimono.c) takes the place from the data of the object, but an event that is started by a call has been given
   no place: EventObjCreate leaves x, y and z of its GameObjSetData without a value. Where the ladder then stands is not known. */
// XBOX 0x000eb130 PC 0x004e80d0
static int ev_water_valve_demo_init(sfObj *obj)
{
    if (gamew.scene == SCENE_MZ13_MIDDLE_2F) ev_mz13_ladder_init(obj);
    return ev_demo_init(obj);
}

// XBOX 0x000eb160 PC 0x004e8100
static int ev_water_valve_demo_exec(sfObj *obj)
{
    ev_mz_ladder_exec(obj);
    return ev_demo_exec(obj);
}

// XBOX 0x000eb180 PC 0x004e8120
static int ev_water_valve_demo_draw(sfObj *obj)
{
    ev_mz_ladder_draw(obj);
    return ev_demo_draw(obj);
}

// XBOX 0x000eb1a0 PC 0x004e8140
static int ev_water_valve_demo_end(sfObj *obj)
{
    ev_mz_ladder_end(obj);
    return ev_demo_end(obj);
}

/* The first time the third floor is turned, Andrew escapes. */
// XBOX 0x000eb1c0 PC 0x004e8160
static int ev_water_valve_demo_at_3f_end(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_ANDREW_ESCAPED)) EventDriverWakeUpEvent(&ev_water0_escape_andrew, 0);
    ev_mz_ladder_end(obj);
    return ev_demo_end(obj);
}

/* ---------------------------------------------------------------- 2300: demo 13, Andrew's escape

   It shows scene 1 while Henry is in scene 23, two floors higher. So the event brings the model of scene 1 with it, and moves the demo up to it. */

typedef struct {
    sgEMModel model;                            /* 00 scene 1 */
    int draw_flag;                              /* 14 1: the model is ready */
} EscapeWork;                                   /* 0x18 bytes */
#define ESCAPE_STEP_BEGIN 0                     /* sfObj.step */
#define ESCAPE_STEP_DEMO 1
static int ev_water0_escape_andrew_init(sfObj *obj);
static int ev_water0_escape_andrew_exec(sfObj *obj);
static int ev_water0_escape_andrew_draw(sfObj *obj);
static int ev_water0_escape_andrew_end();
static unsigned int ev_water0_escape_andrew_file[] = { ANDREW_FILE(0), FILE_MZ01_DOOR, MZ01_FILE(0), EVENT_FILE_END };
_EventDriver ev_water0_escape_andrew = {
    2300, 0, ev_water0_escape_andrew_init, ev_water0_escape_andrew_exec, ev_water0_escape_andrew_draw, ev_water0_escape_andrew_end,
    ev_water0_escape_andrew_file, { 13 }
};

// XBOX 0x000eb1f0 PC 0x004e8190
static int ev_water0_escape_andrew_init(sfObj *obj)
{
    _EventInst *evinst;
    EscapeWork *d;

    if (obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EscapeWork))) {
        evinst = EventObjEventinst(obj);
        d = (EscapeWork *)obj->work_pt0;
        sgEMModelConstruct(&d->model);
        d->draw_flag = 0;

        EventInstSetFadeflag(evinst, 1);
        EventInstSetPlayerStop(evinst, 1);
        gamew.door_move_disable = 1;
        SetDemoDefViewAngle();
    }
    return ev_demo_init(obj);
}

// XBOX 0x000eb260 PC 0x004e8200
static int ev_water0_escape_andrew_exec(sfObj *obj)
{
    int rtv;
    EscapeWork *d;

    rtv = 0;
    d = (EscapeWork *)obj->work_pt0;
    if (d) {
        switch (obj->step) {
        case ESCAPE_STEP_BEGIN:
            GameGuiDispOff();
            GameCommonMapDrawOff();             /* scene 23 disappears */
            DemoModeEnter();
            sfObjSetThread(obj, GAME_THREAD_DEMO);

            sgEMModelSetModelData(&d->model, sfFileArcGetAddress(MZ01_FILE(0)));
            sgEMModelSetTexture(&d->model, sfFileArcGetAddress(MZ01_FILE(1)));
            sgEMModelSetGlobalTexture(&d->model, sfFileArcGetAddress(MZ_GLOBAL_TEX));

            DemoSet(13);
            DemoSetOffsetFlag(1);
            {                                   /* no turn, and two floors of 1280 up (up, though y points down: see DemoEventInitMZ015) */
                sgQuatTrans qt;
                sgVec4 place;
                sgVec4 up;
                sgVectorSet(qt.q, 0.0f, 0.0f, 0.0f, -1.0f);
                sgVectorSet(place, 0.0f, 0.0f, 0.0f, 1.0f);
                sgVectorSet(up, 0.0f, -2560.0f, 0.0f, 1.0f);
                sgVector3Sub(qt.t, place, up);
                DemoSetOffset(qt);
            }
            obj->step++;
            break;

        case ESCAPE_STEP_DEMO:
            d->draw_flag = 1;
            if (DemoMain()) rtv = 1;
            DemoAutoFade();
            break;
        }
    }
    return rtv;
}

// XBOX 0x000eb3b0 PC 0x004e8320
static int ev_water0_escape_andrew_draw(sfObj *obj)
{
    EscapeWork *d;

    d = (EscapeWork *)obj->work_pt0;
    if (d && d->draw_flag) sgEMRenderDraw(&d->model);
    return ev_demo_draw(obj);
}

// XBOX 0x000eb3e0 PC 0x004e8350
static int ev_water0_escape_andrew_end()
{
    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    gamew.door_move_disable = 0;
    DemoModeExit();
    GameDataSetFogData();
    return 1;
}

/* ---------------------------------------------------------------- 33: demo 32, Henry talks with Andrew in scene 35

   It waits until Henry has been in the middle room of the first floor (event 3096 in ev_water0_etc.c) and Andrew has escaped.
   Door 8, from here to scene 40, is unlocked and heard to open in it. Then the MUSH of this scene grow (EVENT_MUSH_GROW, the flag of this event). */

#define MZ35_DOOR 8
static int ev_water0_mz35_033_trgchk();
static int ev_water0_mz35_033_exec(sfObj *obj);
static int ev_water0_mz35_033_end(sfObj *obj);
static unsigned int ev_water0_mz35_033_file[] = { DEMO_FILE_HENRY, DEMO_FILE_CHILD, ANDREW_FILE(0), EVENT_FILE_END };
_EventDriver ev_water0_mz35_033 = {
    33, ev_water0_mz35_033_trgchk, ev_demo_init, ev_water0_mz35_033_exec, ev_demo_draw, ev_water0_mz35_033_end, ev_water0_mz35_033_file, { 32 }
};

// XBOX 0x000eb420 PC 0x004e8390
static int ev_water0_mz35_033_trgchk()
{
    int ret = 0;

    if (EVENT_FLAG_CHECK(EVENT_MZ03_SEEN) && !EVENT_FLAG_CHECK(EVENT_MUSH_GROW)) ret = 1;
    return ret;
}

// XBOX 0x000eb440 PC 0x004e83b0
static int ev_water0_mz35_033_exec(sfObj *obj)
{
    if (DemoEventJustTime(900)) {
        if (!EVENT_FLAG_CHECK(EVENT_MZ35_DOOR_UNLOCKED)) {
            miscMapDoorSetHistory(GAME_STAGE_WATER, MZ35_DOOR, DOOR_HISTORY_UNLOCKED);
            DoorSeCallKeyUnLock(SCENE_MZ35_CELLAR_MIDDLE, MZ35_DOOR);
        }
    }
    if (DemoEventJustTime(930)) DoorSeCallOpen(SCENE_MZ35_CELLAR_MIDDLE, MZ35_DOOR);
    return ev_demo_exec(obj);
}

// XBOX 0x000eb4a0 PC 0x004e8410
static int ev_water0_mz35_033_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_MZ35_DOOR_UNLOCKED);
    return ev_demo_end(obj);
}

/* ---------------------------------------------------------------- 224: the handle in scene 33

   "Will you turn it?" With yes the gate opens in demo 67 and the water runs down into the prison: EVENT_MZ_WATER_ON, which this event sets, is asked
   for by game_water.c. With no it sets nothing and can be asked again (EventObjDestruct). */

static int ev_water0_mz33_224_demo_end(sfObj *obj);
static unsigned int ev_water0_mz33_224_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_water0_mz33_224_demo = {
    0, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_water0_mz33_224_demo_end, ev_water0_mz33_224_file, { DEMO_MZ33_GATE }
};

// XBOX 0x000eb4b0 PC 0x004e8420
static int ev_water0_mz33_224_demo_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_MZ_GATE_OPEN);
    return ev_demo_end(obj);
}

// XBOX 0x000eb4c0 PC 0x004e8430
static int ev_water0_gate_end()
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EventDriverWakeUpEvent(&ev_water0_mz33_224_demo, 0);
    return 1;
}
_EventDriver ev_water0_mz33_224 = { 224, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_water0_gate_end, 0, { (int)MsgWater0_224 } };

/* 105: demo 33, the end of the first visit, when Henry comes into scene 39. Then he is in the bedroom of the flat, and what is left of the prison's
   enemies is forgotten. */
static int ev_water0_mz39_105_end(sfObj *obj);
static unsigned int ev_water0_mz39_105_file[] = { DEMO_FILE_HENRY, FILE_AND_Z, EVENT_FILE_END };
_EventDriver ev_water0_mz39_105 = {
    105, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_water0_mz39_105_end, ev_water0_mz39_105_file, { 33 }
};

// XBOX 0x000eb4e0 PC 0x004e8450
static int ev_water0_mz39_105_end(sfObj *obj)
{
    ev_demo_end(obj);
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    EnemyManageStageEnemyDestroy(GAME_STAGE_WATER);
    return 1;
}

/* 186: demo 88, with the lift of scene 33; then Henry stands in scene 43. It begins the second visit. */
static int ev_water0_mz33_186_end(sfObj *obj);
static unsigned int ev_water0_mz33_186_file[] = { DEMO_FILE_HENRY, FILE_MZ33_ELEVATER, EVENT_FILE_END };
_EventDriver ev_water0_mz33_186 = {
    186, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_water0_mz33_186_end, ev_water0_mz33_186_file, { 88 }
};

// XBOX 0x000eb510 PC 0x004e8480
static int ev_water0_mz33_186_end(sfObj *obj)
{
    ev_demo_end(obj);
    St03GotoMz43SetPlayerPos();
    mz33_set_continue = 1;                      /* the game can be continued from scene 43 (GameWaterSceneInit) */
    return 1;
}

/* 2706: film 10, when Henry comes to scene 40 after he has used the prisoner's shirt in the flat (event 2217; en_fat.c asks for its flag too). From
   then on the FAT is also in scenes 32, 37 and 38 (EVENT_FAT_FILM in their lists). */
// XBOX 0x000eb530 PC 0x004e84b0
static int ev_water0_mz40_2706_trgchk()
{
    if (EVENT_FLAG_CHECK(EVENT_PRISONERS_SHIRT_USED)) return 1;
    return 0;
}
_EventDriver ev_water0_mz40_2706 = {
    2706, ev_water0_mz40_2706_trgchk, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_movie_end, 0, { MOVIE_ENFAT }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
