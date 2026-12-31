/* sh4/game/event/subway0/ev_subway0_demo.c: the demos and films of the subway world, and where the player finds himself after them.
   ev_subway0_sb01_008_end stands in the program only once, with an equal function of another level (0xe41e0). */
#include "ev_subway0.h"
#include "sg_renderer.h"
#include "en_hyena.h"
#include "en_hit_effect.h"
#include "game_demo.h"
#include "sys_storage_mc.h"

static int ev_subway0_sb01_008_end(sfObj *obj)
{
    GameSetContinue();
    return ev_demo_end(obj);
}
static unsigned int ev_subway0_sb01_008_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_subway0_sb01_008 = {
    8, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_subway0_sb01_008_end, ev_subway0_sb01_008_file, { 1 }
};
static unsigned int ev_subway0_sb01_009_file[] = { DEMO_FILE_HENRY, FILE_CYNHK, EVENT_FILE_END };
_EventDriver ev_subway0_sb01_009 = {
    9, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_demo_end, ev_subway0_sb01_009_file, { DEMO_SB01_CYNTHIA }
};

/* ---- 010, in scene 2, by the doors of the toilets: demo 3, then demo 4, in which a pool of blood appears */

static unsigned int ev_subway0_sb02_010_file[] = { DEMO_FILE_HENRY, FILE_CYNHK, EVENT_FILE_END };
static char blood_set;
#define TWO_DEMOS_STEP_BEGIN 0                  /* sfObj.step */
#define TWO_DEMOS_STEP_FIRST 1
#define TWO_DEMOS_STEP_SECOND 2

// XBOX 0x000f0e30 PC 0x004edfc0
static void ev_subway0_sb02_010_demo_bloodset(void)
{
    sgVec4 pos = { -9.848839f, 0.0f, -1582.292f };
    EnemyEffectSetBloodPool_Demo(pos, 200.0f);
}

// XBOX 0x000f0e80 PC 0x004ee000
static int ev_subway0_sb02_010_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case TWO_DEMOS_STEP_BEGIN:
        blood_set = 0;
        DemoModeEnter();
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        obj->step++;
        break;
    case TWO_DEMOS_STEP_FIRST:
        if (DemoMain()) {
            DemoSet(4);
            sfFilterAutoFadeSetCurrent(0x80);
            obj->step++;
        }
        DemoAutoFade();
        break;
    case TWO_DEMOS_STEP_SECOND:
        rtv = DemoMain();
        if (DemoIsAbleToFadeIn()) sfFilterAutoFadeSetTarget(0, (int)(128.0f / (float)sfSysEnvFPS() * 0.25f));
        if (DemoIsAbleToFadeOut(1.0f)) sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        if (DemoPlayFlag()) {
            if (DemoEventJustTime(1000)) {
                ev_subway0_sb02_010_demo_bloodset();
                blood_set = 1;
            }
        }
        break;
    }
    return rtv;
}

// XBOX 0x000f0f90 PC 0x004ee110
static int ev_subway0_sb02_010_end(sfObj *obj)
{
    sgVec4 ppos = { 410.0f, 0.0f, -1825.0f };
    ev_demo_end(obj);
    PlayerSetLocalPos(ppos, PLAYER_HENRY);
    PlayerSetAngleY(-1.57f, PLAYER_HENRY);
    return 1;
}
_EventDriver ev_subway0_sb02_010 = {
    10, ev_demo_trgchk, ev_demo_init, ev_subway0_sb02_010_exec, ev_demo_draw, ev_subway0_sb02_010_end, ev_subway0_sb02_010_file, { 3 }
};

/* ---- 015: in scene 9, until the button in scene 15 opens the train (event 85): Cynthia is shut in there and calls for help. One of three half demos
   after another (300 to 302), never the same twice running; the player can move */

typedef struct {
    sfCharacter chara;                          /* 00 */
    int half_demo_start;                        /* f0 1: she can be drawn */
    int demo_id;                                /* f4 */
} TrappedCynthiaWork;                           /* 0x100 bytes */
#define CHARA_CYNTHIA 316                       /* her model of the game, as the demos number it; the other demos have 301 and 314 */
#define TRAPPED_DEMO_FIRST 300                  /* her three demos */
#define TRAPPED_DEMO_LAST 302
#define TRAPPED_STEP_BEGIN 0                    /* sfObj.step */
#define TRAPPED_STEP_DEMOS 1

// XBOX 0x000f0ff0 PC 0x004ee170
static int ev_subway0_sb09_015_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(TrappedCynthiaWork));
    return 1;
}

// XBOX 0x000f1010 PC 0x004ee190
static int ev_subway0_sb09_015_exec(sfObj *obj)
{
    TrappedCynthiaWork *wk = (TrappedCynthiaWork *)obj->work_pt0;
    sgVec4 pos = { 597.0f, 0.0f, -2993.0f, 1.0f };

    switch (obj->step) {
    case TRAPPED_STEP_BEGIN:
        wk->demo_id = TRAPPED_DEMO_FIRST + sgMathRandI() % 3;
        DemoSet(wk->demo_id);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara, CHARA_CYNTHIA);
        if (McGetCynthiaDress()) {
            sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(ARC(FILE_CYBL, 1)), sfFileArcGetAddress(ARC(FILE_CYBL, 0)));
            sfCharacterSetShadowModel(&wk->chara, sfFileArcGetAddress(ARC(FILE_CYBL, 2)));
            sfCharacterSetTrans(&wk->chara, pos);
        } else {
            sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(ARC(FILE_CYNL, 1)), sfFileArcGetAddress(ARC(FILE_CYNL, 0)));
            sfCharacterSetShadowModel(&wk->chara, sfFileArcGetAddress(ARC(FILE_CYNL, 2)));
            sfCharacterSetTrans(&wk->chara, pos);
        }
        obj->step++;
        break;
    case TRAPPED_STEP_DEMOS:
        if (DemoMain()) {
            wk->demo_id += 1 + sgMathRandI() % 2;
            if (wk->demo_id > TRAPPED_DEMO_LAST) wk->demo_id -= 3;
            DemoSet(wk->demo_id);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara, CHARA_CYNTHIA);
        }
        if (DemoPlayFlag()) {
            wk->half_demo_start = 1;
            DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, pos);
        }
        break;
    }
    return 0;
}

// XBOX 0x000f11d0 PC 0x004ee360
static int ev_subway0_sb09_015_draw(sfObj *obj)
{
    TrappedCynthiaWork *wk = (TrappedCynthiaWork *)obj->work_pt0;

    if (wk->half_demo_start) {
        sfCharacterDraw(&wk->chara);
        sgSVRenderStateSetVolumePushIn(2.0f);
        sfShadowSetDensity(DemoGetShadowPow());
        sfShadowSetDrawEnv(1);
        sfCharacterShadowDraw(&wk->chara);
        sfShadowReflectResultDistAlphaRefer(0.8f);
    }
    return 1;
}

// XBOX 0x000f1230 PC 0x004ee3c0
static int ev_subway0_sb09_015_end(sfObj *obj)
{
    TrappedCynthiaWork *wk = (TrappedCynthiaWork *)obj->work_pt0;
    DemoSetHalfDemo(1);
    DemoDestroy();
    sfCharacterDestruct(&wk->chara);
    return 1;
}
_EventDriver ev_subway0_sb09_015 = {
    15, ev_demo_trgchk, ev_subway0_sb09_015_init, ev_subway0_sb09_015_exec, ev_subway0_sb09_015_draw, ev_subway0_sb09_015_end, 0, { TRAPPED_DEMO_FIRST }
};

// XBOX 0x000f1260 PC 0x004ee3f0
static int ev_subway0_sb10_2226_end(sfObj *obj) { return ev_demo_end(obj); }
_EventDriver ev_subway0_sb10_2226 = {
    2226, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_subway0_sb10_2226_end, ev_subway0_sb01_008_file, { 14 }
};

/* The last demo of the first visit: back to the flat, scene 2. The enemies of the subway are forgotten, but not the ghosts: those stay, or
   wait in no scene (en_manage.c). */
// XBOX 0x000f1270 PC 0x004ee400
static int ev_subway0_sb24_017_end(sfObj *obj)
{
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    EnemyManageStageEnemyDestroy(GAME_STAGE_SUBWAY);
    return ev_demo_end(obj);
}
static unsigned int ev_subway0_sb24_017_file[] = { FILE_SB24, DEMO_FILE_HENRY, FILE_CYNH_ZK, EVENT_FILE_END };
_EventDriver ev_subway0_sb24_017 = {
    17, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_subway0_sb24_017_end, ev_subway0_sb24_017_file, { 6 }
};

/* ---- 172, second half of the game: when the picture is dark, Eileen is turned to where the demo needs her to look, and stays to be seen in it */

typedef struct { int is_eileen_stand_ok; } EileenStandWork;

// XBOX 0x000f1290 PC 0x004ee420
static int ev_subway0_sb20_172_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EileenStandWork));
    if (obj->work_pt0) ((EileenStandWork *)obj->work_pt0)->is_eileen_stand_ok = 0;
    return ev_demo_init(obj);
}

// XBOX 0x000f12c0 PC 0x004ee450
static int ev_subway0_sb20_172_exec(sfObj *obj)
{
    EileenStandWork *wk = (EileenStandWork *)obj->work_pt0;

    if (wk) {
        if (sfFilterAutoFadeCheckFadeMax() == 1) {
            if (!wk->is_eileen_stand_ok) {
                if (EileenExistence() == EILEEN_IS_HERE) EileenEventSBStandStart();
                wk->is_eileen_stand_ok = 1;
            }
        }
    }
    return ev_demo_exec(obj);
}

// XBOX 0x000f1300 PC 0x004ee490
static int ev_subway0_sb20_172_end(sfObj *obj)
{
    sgVec4 pos0 = { 472.0f, 0.0f, 513.0f };
    PlayerSetLocalPos(pos0, PLAYER_HENRY);
    PlayerSetAngleY(-0.8f, PLAYER_HENRY);
    EileenEventSBStandEnd();
    return ev_demo_end(obj);
}
static unsigned int ev_subway0_sb20_172_file[] = { DEMO_FILE_HENRY, FILE_ENEMY_MODEL_CYO, EVENT_FILE_END };
_EventDriver ev_subway0_sb20_172 = {
    172, ev_demo_trgchk, ev_subway0_sb20_172_init, ev_subway0_sb20_172_exec, ev_demo_draw, ev_subway0_sb20_172_end, ev_subway0_sb20_172_file, { 7 }
};

/* ---- 046 and 3081: demos that end in scene 12, at another door for each. Eileen stays behind */

static unsigned int ev_subway0_046_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, EVENT_FILE_END };

// XBOX 0x000f1360 PC 0x004ee4f0
static int ev_sb10_046_destruct(sfObj *obj)
{
    ev_demo_end(obj);
    EileenSetAlone();
    GameSetNextSceneDoor(SCENE_SB12_UNDER_LADDERS, 31);
    return 1;
}
_EventDriver ev_subway0_sb10_046 = {
    46, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_sb10_046_destruct, ev_subway0_046_file, { 8 }
};

// XBOX 0x000f1390 PC 0x004ee520
static int ev_sb11_046_destruct(sfObj *obj)
{
    ev_demo_end(obj);
    EileenSetAlone();
    GameSetNextSceneDoor(SCENE_SB12_UNDER_LADDERS, 33);
    return 1;
}
_EventDriver ev_subway0_sb11_046 = {
    3081, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_sb11_046_destruct, ev_subway0_046_file, { 5 }
};

/* ---- the films */

_EventDriver ev_subway0_sb07_2700 = { 2700, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_movie_end, 0, { MOVIE_EN01 } };

// XBOX 0x000f13c0 PC 0x004ee550
static int ev_subway0_sb23_2701_end(sfObj *obj)
{
    sgVec4 pos0 = { 0.0f, 0.0f, -1555.0f };
    sgVec4 pos1 = { 130.0f, 0.0f, -1300.0f };
    sgVec4 rot;
    sgVec4 euler;

    PlayerSetLocalPos(pos0, PLAYER_HENRY);
    sgVectorSet(euler, 0.0f, 3.14f, 0.0f, 0.0f);
    sgQuatFromEulerZYX(rot, euler);
    EileenWarp(GAME_STAGE_SUBWAY, SCENE_SB23_WALTER, pos1, rot);
    return ev_movie_end(obj);
}
_EventDriver ev_subway0_sb23_2701 = { 2701, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_subway0_sb23_2701_end, 0, { MOVIE_ENFAST } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
