/* sh4/game/event/last0/ev_last0_demo.c: the demos of the last level and the ending of the game. */
#include "ev_last0.h"
#include "player_battle.h"
#include "game_effect.h"
#include "game_filter.h"
#include "sys_sound.h"

/* 218: demo 68, in scene 1 */
static int ev_last0_ls01_218_end(sfObj *obj);
static unsigned int ev_last0_ls01_218_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_last0_ls01_218 = {
    218, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_last0_ls01_218_end, ev_last0_ls01_218_file, { 68 }
};

// XBOX 0x000e79b0 PC 0x004e4890
static int ev_last0_ls01_218_end(sfObj *obj)
{
    sgVec4 ppos = { -10.0f, -17.0f, 560.0f, 0.0f };
    PlayerSetLocalPos(ppos, PLAYER_HENRY);
    PlayerSetAngleY(0.0f, PLAYER_HENRY);
    return ev_demo_end(obj);
}

/* 50: demo 69, in scene 2, the ritual chamber */
static int ev_last0_ls02_050_end(sfObj *obj);
static int ev_last0_ls02_050_draw(sfObj *obj);
static unsigned int ev_last0_ls02_050_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_KL1LK, FILE_KL2HK, EVENT_FILE_END };
_EventDriver ev_last0_ls02_050 = {
    50, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_last0_ls02_050_draw, ev_last0_ls02_050_end, ev_last0_ls02_050_file, { 69 }
};

// XBOX 0x000e7a10 PC 0x004e48e0
static int ev_last0_ls02_050_end(sfObj *obj)
{
    sgVec4 ppos = { -1470.0f, 18.0f, 840.0f, 0.0f };
    PlayerSetLocalPos(ppos, PLAYER_HENRY);
    PlayerSetAngleY(0.838f, PLAYER_HENRY);
    return ev_demo_end(obj);
}

// XBOX 0x000e7a70
static int ev_last0_ls02_050_draw(sfObj *obj) { return ev_demo_draw(obj); }

/* 2327: demo 31: Henry uses the umbilical cord, and it is gone */
static int ev_last0_ls02_2327_init(sfObj *obj);
static int ev_last0_ls02_2327_exec(sfObj *obj);
static int ev_last0_ls02_2327_draw(sfObj *obj);
static unsigned int ev_last0_ls02_2327_file[] = { EVENT_FILE_END };
_EventDriver ev_last0_ls02_2327 = {
    2327, ev_demo_trgchk, ev_last0_ls02_2327_init, ev_last0_ls02_2327_exec, ev_last0_ls02_2327_draw, ev_demo_end,
    ev_last0_ls02_2327_file, { 31 }
};

// XBOX 0x000e7a80 PC 0x004e4940
static int ev_last0_ls02_2327_init(sfObj *obj)
{
    TexFog_Last02_NavelStringDemoStart();
    return ev_demo_init(obj);
}

// XBOX 0x000e7a90 PC 0x004e4950
static int ev_last0_ls02_2327_exec(sfObj *obj)
{
    int ret;
    ret = ev_demo_exec(obj);
    if (ret) miscItemmenuEraseItemByKind(ITEM_NAVEL_STRING);
    return ret;
}

// XBOX 0x000e7ac0 PC 0x004e4980
static int ev_last0_ls02_2327_draw(sfObj *obj)
{
    PlayerSpearDraw();
    return ev_demo_draw(obj);
}

/* 219: out of the chamber, to scene 1, where the ending begins */
static int ev_last0_ls02_219_init(sfObj *obj);
static int ev_last0_ls02_219_exec();            /* takes nothing: so without (void) */
_EventDriver ev_last0_ls02_219 = { 219, 0, ev_last0_ls02_219_init, ev_last0_ls02_219_exec };

// XBOX 0x000e7ad0 PC 0x004e4990
static int ev_last0_ls02_219_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    EventInstSetFadeflag(evinst, 1);
    miscItemmenuHandleLock();
    PlayerUIMotionStop();
    sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
    return 1;
}

// XBOX 0x000e7b10 PC 0x004e49d0
static int ev_last0_ls02_219_exec()
{
    if (sfFilterAutoFadeCheckEnd()) {
        GameSetNextSceneDoor(SCENE_LS01_ARRIVAL, 0);
        return 1;
    }
    return 0;
}

/* the ending (once EVENT_WALTER_KNOCKED_DOWN is set): the film of the ending reached, then the staff roll */
#define ENDING_STEP_BEGIN 0                     /* sfObj.step: the sounds are to stop, ... */
#define ENDING_STEP_SILENCE 1                   /* ... and it waits until they have */
#define ENDING_STEP_FILMS 2
#define ENDING_STEP_CLEAR 3                     /* the game is finished */
#define ENDING_STEP_END 4
static int ev_last0_ls01_ending_trg();
static int ev_last0_ls01_ending_init();
static int ev_last0_ls01_ending_exec(sfObj *obj);
static int ev_last0_ls01_ending_draw(sfObj *obj);
_EventDriver ev_last0_ls01_ending = {
    0, ev_last0_ls01_ending_trg, ev_last0_ls01_ending_init, ev_last0_ls01_ending_exec, ev_last0_ls01_ending_draw
};

// XBOX 0x000e7b30 PC 0x004e49f0
static int ev_last0_ls01_ending_trg() { return EVENT_FLAG_CHECK(EVENT_WALTER_KNOCKED_DOWN) != 0; }

// XBOX 0x000e7b40 PC 0x004e4a00
static int ev_last0_ls01_ending_init()
{
    PlayerUIMotionStop();
    sfFilterAutoFadeSetCurrent(0x80);
    GameGuiDispOff();
    return 1;
}

// XBOX 0x000e7b60 PC 0x004e4a20
static int ev_last0_ls01_ending_exec(sfObj *obj) { return obj->step == ENDING_STEP_END; }

// XBOX 0x000e7b80 PC 0x004e4a40
static int ev_last0_ls01_ending_draw(sfObj *obj)
{
    int epi;

    switch (obj->step) {
    case ENDING_STEP_BEGIN:
        sfSdPause(SD_PAUSE_MOVIE);
        sfFilterAutoFadeSetCurrent(0x80);
        obj->step++;
        break;
    case ENDING_STEP_SILENCE:
        if (adxSoundStopWait()) obj->step++;
        sfFilterAutoFadeSetCurrent(0x80);
        break;
    case ENDING_STEP_FILMS:
        epi = EventEpilogueID();
        switch (epi) {
        case EPILOGUE_MOTHER:
            MoviePlay(MOVIE_ENDING_MOTHER);
            break;
        case EPILOGUE_EILEEN:
            MoviePlay(MOVIE_ENDING_EILEEN);
            break;
        case EPILOGUE_SACRAMENTS:
            MoviePlay(MOVIE_ENDING_SACRAMENTS);
            break;
        default:
            MoviePlay(MOVIE_ENDING_ESCAPE);
            break;
        }
        MoviePlay(MOVIE_STAFF_ROLL);
        obj->step++;
        break;
    case ENDING_STEP_CLEAR:
        sfSdPause(SD_PAUSE_END);
        sfFilterAutoFadeSetCurrent(0x80);
        GameSetGameClear();
        obj->step++;
        break;
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
