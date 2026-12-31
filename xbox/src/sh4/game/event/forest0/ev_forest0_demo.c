/* sh4/game/event/forest0/ev_forest0_demo.c: the demos of the forest world, above all those with Jasper Gein.
   Jasper is a "half demo": a demo plays round and round while the player can walk about. When Henry comes near him or presses the button
   there (024 and 025: only the button), he says something (another demo), then the first goes on. Two lines work together: ev_..._jasper runs
   every frame in which Henry is near and notes it in jasper_event_flag; ev_..._020, 022, 024, 025, 026, one for each stage of the story,
   show him and look at that note. In 020, 024 and 025 the first demo runs to its end at high speed before he speaks, in 022 and 026 it is cut off.

   The story: scene 6, Jasper at his stone (020). Henry finds the door of scene 9 locked, and Jasper talks about the building (022). Demo 023: he meets
   the child. Then he is near that door and thirsty (024), gets the chocolate milk and gives a spade for it (025). With the spade Henry digs up the
   key to the door (095, 026). Behind the door Jasper walks about in scene 20 (ev_forest0_etc.c). */
#include "ev_forest0.h"
#include "game_demo.h"
#include "sg_renderer.h"
#include "sg_light.h"

typedef struct {
    int demo_id;                                /* 000 */
    int speeching;                              /* 004 1: he says something, louder the nearer the camera is */
    int half_demo_start;                        /* 008 1: he can be drawn */
    int next_speech;                            /* 00c 1: he shall say something when this demo is over */
    int pause_enable;                           /* 010 1: the player can walk again when the picture is back */
    sfCharacter chara[3];                       /* 020 Jasper, the bottle of chocolate milk; the third is not used */
} JasperWork;                                   /* 0x2f0 bytes */
#define CHARA_JASPER 308                        /* their numbers in the demos */
#define CHARA_CHOCOLATE 511
/* sfObj.step of 020, 022, 024, 025 and 026; the last four only of 025 */
#define JASPER_STEP_BEGIN 0
#define JASPER_STEP_HALF_DEMO 1
#define JASPER_STEP_GIVE 2                      /* Henry gives him the milk: the half demo ends, the picture goes dark, ... */
#define JASPER_STEP_FADE_OUT 3
#define JASPER_STEP_DRINK 4                     /* ... the full demo plays, ... */
#define JASPER_STEP_AGAIN 5                     /* ... and the half demo goes on, now with the bottle */

/* Jasper's demos. ..._WAIT plays round and round, in the others he speaks: */
#define JASPER_DEMO_STONE_WAIT    303
#define JASPER_DEMO_STONE_TALK    304           /* "S-So y-you c-came...t-to investigate th-this...this stone t-too..." */
#define JASPER_DEMO_STONE_AGAIN   305           /* this or 306, at random */
#define JASPER_DEMO_HOUSE_WAIT    307
#define JASPER_DEMO_HOUSE_TALK    308           /* "Th-That, that b-building... d-d-did you s-see it?" */
#define JASPER_DEMO_HOUSE_AGAIN   309
#define JASPER_DEMO_THIRSTY_WAIT  310
#define JASPER_DEMO_THIRSTY_OFFER 311           /* somebody has given him something really good, but he will not let Henry have it for free */
#define JASPER_DEMO_THIRSTY_MILK  312           /* "I...I j-just gotta have some chocolate milk..." */
#define JASPER_DEMO_THIRSTY_AGAIN 313           /* he dreams of it, and Henry thinks of his fridge */
#define JASPER_DEMO_THIRSTY_BRING 314           /* Henry has the milk with him: "I'm really thirsty..." */
#define JASPER_DEMO_DRINK         315           /* a full demo: he drinks, and offers Henry the spade */
#define JASPER_DEMO_DRUNK_WAIT    316           /* the bottle stands there */
#define JASPER_DEMO_DRUNK_TALK    317           /* "You found it, huh?" */

enum {                                          /* jasper_event_flag */
    JASPER_NEAR = 1,                            /* Henry is near him in this frame */
    JASPER_NEAR_LAST = 2,                       /* he was in the last one */
    JASPER_COME = 4,                            /* he has just come near */
    JASPER_BUTTON = 8,                          /* and the button was pressed */
    JASPER_ACTION = 0x10                        /* Henry gives him the chocolate milk */
};
static unsigned short jasper_choco_flag;        /* not used */

/* STAND-IN: never called; it only keeps the variable above in the program */
static void unused_jasper_choco_flag(void) { jasper_choco_flag = 0; }
static unsigned short jasper_event_flag;
static int cant_hear_speech;                    /* 1: Henry is too far away to hear JASPER_DEMO_THIRSTY_AGAIN, so his own thought in it is not shown */

/* 90: the world's first demo */
static int ev_forest0_fr01_090_end(sfObj *obj)
{
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameSetContinue();
    return ev_demo_end(obj);
}
static unsigned int ev_forest0_fr01_090_file[] = { DEMO_FILE_HENRY, FILE_ENEMY_BUZZ, EVENT_FILE_END };
_EventDriver ev_forest0_fr01_090 = {
    90, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_forest0_fr01_090_end, ev_forest0_fr01_090_file, { DEMO_FR01_ARRIVAL }
};

/* at the end of a frame: this one becomes the last, and the rest is forgotten */
static void ev_forest0_fr06_jasper_update(void)
{
    if (jasper_event_flag & JASPER_NEAR) jasper_event_flag = JASPER_NEAR_LAST;
    else jasper_event_flag = 0;
}

// XBOX 0x000e1140 PC 0x004dea60
static int ev_forest0_fr06_jasper_init(sfObj *obj)
{
    EventObjEventinst(obj);
    jasper_event_flag |= JASPER_NEAR;
    if (!(jasper_event_flag & JASPER_NEAR_LAST)) jasper_event_flag |= JASPER_COME;
    if (GamePadChkTrg(0, KEY_ACTION)) jasper_event_flag |= JASPER_BUTTON;
    return 1;
}
_EventDriver ev_forest0_fr06_jasper = { 0, ev_demo_trgchk, ev_forest0_fr06_jasper_init };

/* ---- 020: scene 6, Jasper at his stone, until Henry has been at the locked door */

// XBOX 0x000e1190 PC 0x004de120
static int ev_forest0_fr06_020_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR09_DOOR_LOCKED) || EVENT_FLAG_CHECK(EVENT_FR19_DEMO_OVER)) return 0;
    return ev_demo_trgchk(obj);
}

// XBOX 0x000e11b0 PC 0x004de140
static int ev_forest0_fr06_020_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(JasperWork));
    sfFilterAutoFadeSetCurrent(0x80);
    PlayerUIMotionStop();
    return 1;
}

// XBOX 0x000e11e0 PC 0x004de170
static int ev_forest0_fr06_020_exec(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;
    sgVec4 hitpos = { 1541.0f, -100.0f, 71.0f, 1.0f };

    PlayerMoveNeckSetTarget(hitpos);
    switch (obj->step) {
    case JASPER_STEP_BEGIN:
        wk->demo_id = JASPER_DEMO_STONE_WAIT;
        DemoSet(JASPER_DEMO_STONE_WAIT);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        ev_demo_set_hit(hitpos, 80.0f, 0.0f);
        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 0)), sfFileArcGetAddress(ARC(FILE_GEIK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 2)));
        sfCharacterSetTrans(&wk->chara[0], hitpos);
        obj->step++;
        break;
    case JASPER_STEP_HALF_DEMO:
        if (jasper_event_flag & (JASPER_COME | JASPER_BUTTON) && !wk->speeching) {
            wk->next_speech = 1;
            DemoSetPlayHighSpeed(1);
        }
        if (DemoMain()) {
            if (wk->next_speech) {
                if (!EVENT_FLAG_CHECK(EVENT_JASPER_STONE_TALK)) {
                    wk->speeching = 1;
                    DemoSet(JASPER_DEMO_STONE_TALK);
                    DemoSetHalfDemo(1);
                    DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                    EVENT_FLAG_ON(EVENT_JASPER_STONE_TALK);
                } else {
                    if (!wk->speeching) {
                        wk->demo_id = JASPER_DEMO_STONE_AGAIN + sgMathRandI() % 2;
                        wk->speeching = 1;
                        DemoSet(wk->demo_id);
                        DemoSetHalfDemo(1);
                        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                    }
                }
                wk->next_speech = 0;
            } else {
                DemoSet(JASPER_DEMO_STONE_WAIT);
                DemoSetHalfDemo(1);
                DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                wk->speeching = 0;
            }
        }
        if (DemoPlayFlag()) {
            if (!wk->half_demo_start) {
                wk->half_demo_start = 1;
                PlayerUIMotionStart();
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            }
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        break;
    }
    if (wk->speeching) DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, hitpos);
    ev_forest0_fr06_jasper_update();
    return 0;
}

// XBOX 0x000e1430 PC 0x004de3d0
static int ev_forest0_fr06_020_draw(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;

    if (wk->half_demo_start) {
        sfCharacterDraw(&wk->chara[0]);
        sgSVRenderStateSetVolumePushIn(2.0f);
        sfShadowSetDensity(DemoGetShadowPow());
        sfShadowSetDrawEnv(1);
        sfCharacterShadowDraw(&wk->chara[0]);
        sfShadowReflectResultDistAlphaRefer(0.8f);
    }
    return 1;
}

// XBOX 0x000e1490 PC 0x004de430
static int ev_forest0_fr06_020_end(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;

    DemoSetHalfDemo(1);
    DemoDestroy();
    ev_demo_remove_hit();
    DemoSetMessageAlphaDefault();
    sfCharacterDestruct(&wk->chara[0]);
    return 1;
}
static unsigned int ev_forest0_fr06_020_file[] = { EVENT_FILE_END };    /* nothing uses it, nor its two neighbors below */
_EventDriver ev_forest0_fr06_020 = {
    0, ev_forest0_fr06_020_trg_chk, ev_forest0_fr06_020_init, ev_forest0_fr06_020_exec, ev_forest0_fr06_020_draw, ev_forest0_fr06_020_end
};

/* ---- 022: scene 6, once Henry has been at the locked door, until demo 023 */

// XBOX 0x000e14d0 PC 0x004de470
static int ev_forest0_fr06_022_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR09_DOOR_LOCKED) && !EVENT_FLAG_CHECK(EVENT_FR19_DEMO_OVER)) return 1;
    return 0;
}

// XBOX 0x000e14f0 PC 0x004de490
static int ev_forest0_fr06_022_exec(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;
    sgVec4 hitpos = { 1541.0f, -100.0f, 71.0f, 1.0f };

    PlayerMoveNeckSetTarget(hitpos);
    switch (obj->step) {
    case JASPER_STEP_BEGIN:
        DemoSet(JASPER_DEMO_HOUSE_WAIT);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        ev_demo_set_hit(hitpos, 80.0f, 0.0f);
        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 0)), sfFileArcGetAddress(ARC(FILE_GEIK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 2)));
        sfCharacterSetTrans(&wk->chara[0], hitpos);
        obj->step++;
        break;
    case JASPER_STEP_HALF_DEMO:
        if (jasper_event_flag & (JASPER_COME | JASPER_BUTTON)) {
            if (!EVENT_FLAG_CHECK(EVENT_JASPER_HOUSE_TALK)) {
                wk->speeching = 1;
                DemoDestroy();
                DemoSet(JASPER_DEMO_HOUSE_TALK);
                DemoSetHalfDemo(1);
                DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                EVENT_FLAG_ON(EVENT_JASPER_HOUSE_TALK);
            } else if (!wk->speeching) {
                wk->speeching = 1;
                DemoDestroy();
                DemoSet(JASPER_DEMO_HOUSE_AGAIN);
                DemoSetHalfDemo(1);
                DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
            }
        }
        if (DemoMain()) {
            DemoSet(JASPER_DEMO_HOUSE_WAIT);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
            wk->speeching = 0;
        }
        if (DemoPlayFlag()) {
            if (!wk->half_demo_start) {
                wk->half_demo_start = 1;
                PlayerUIMotionStart();
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            }
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        break;
    }
    if (wk->speeching) DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, hitpos);
    ev_forest0_fr06_jasper_update();
    return 0;
}
_EventDriver ev_forest0_fr06_022 = {
    0, ev_forest0_fr06_022_trg_chk, ev_forest0_fr06_020_init, ev_forest0_fr06_022_exec, ev_forest0_fr06_020_draw, ev_forest0_fr06_020_end
};

/* ---- 023: scene 19: Jasper meets the child: "F-Finally...the Th-Third Revelation..." */

// XBOX 0x000e1720 PC 0x004de6b0
static int ev_forest0_fr19_023_init(sfObj *obj)
{
    DemoSetHalfDemo(1);
    DemoDestroy();
    return ev_demo_init(obj);
}

// XBOX 0x000e1740 PC 0x004de6d0
static int ev_forest0_fr19_023_end(sfObj *obj)
{
    sgVec4 pos = { 25.0f, 0.0f, -154.0f };
    PlayerSetLocalPos(pos, PLAYER_HENRY);
    PlayerSetAngleY(2.9f, PLAYER_HENRY);
    return ev_demo_end(obj);
}
static unsigned int ev_forest0_fr19_023_file[] = { DEMO_FILE_HENRY, FILE_GEIK, EVENT_FILE_END };
_EventDriver ev_forest0_fr19_023 = {
    23, ev_demo_trgchk, ev_forest0_fr19_023_init, ev_demo_exec, ev_demo_draw, ev_forest0_fr19_023_end, ev_forest0_fr19_023_file, { 12 }
};

/* ---- 024: scene 9, thirsty: Henry has no chocolate milk */

// XBOX 0x000e17a0 PC 0x004de730
static int ev_forest0_fr09_024_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR19_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK) && !EVENT_FLAG_CHECK(EVENT_FR09_DOOR_OPEN)) {
        if (!GameItemPossessionNumberSum(ITEM_CHOCOLATE_MILK)) return 1;
    }
    return 0;
}

// XBOX 0x000e17d0 PC 0x004de760
static int ev_forest0_fr09_024_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(JasperWork));
    sfFilterAutoFadeSetCurrent(0x80);
    PlayerUIMotionStop();
    cant_hear_speech = 0;
    return 1;
}

// XBOX 0x000e1810 PC 0x004de7a0
static int ev_forest0_fr09_024_exec(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;
    sgVec4 hitpos = { 1481.0f, -200.0f, 1910.0f, 1.0f };
    sgVec4 neck_pos = { 1453.0f, -460.0f, 2010.0f, 0.0f };      /* where Henry looks */

    PlayerMoveNeckSetTarget(neck_pos);
    switch (obj->step) {
    case JASPER_STEP_BEGIN:
        DemoSet(JASPER_DEMO_THIRSTY_WAIT);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        ev_demo_set_hit(hitpos, 120.0f, 1.2f);
        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 0)), sfFileArcGetAddress(ARC(FILE_GEIK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 2)));
        sfCharacterSetTrans(&wk->chara[0], hitpos);
        obj->step++;
        break;
    case JASPER_STEP_HALF_DEMO:
        if (jasper_event_flag & JASPER_BUTTON && !wk->speeching) {
            wk->next_speech = 1;
            DemoSetPlayHighSpeed(1);
        }
        if (DemoMain()) {
            if (wk->next_speech) {
                if (!EVENT_FLAG_CHECK(EVENT_JASPER_OFFERED)) {
                    wk->demo_id = JASPER_DEMO_THIRSTY_OFFER;
                    EVENT_FLAG_ON(EVENT_JASPER_OFFERED);
                } else if (!EVENT_FLAG_CHECK(EVENT_JASPER_WANTS_MILK)) {
                    wk->demo_id = JASPER_DEMO_THIRSTY_MILK;
                    EVENT_FLAG_ON(EVENT_JASPER_WANTS_MILK);
                } else {
                    wk->demo_id = JASPER_DEMO_THIRSTY_AGAIN;
                    EVENT_FLAG_ON(EVENT_JASPER_DREAMED);
                }
                wk->speeching = 1;
            } else {
                wk->demo_id = JASPER_DEMO_THIRSTY_WAIT;
                wk->speeching = 0;
            }
            wk->next_speech = 0;
            cant_hear_speech = 0;
            DemoSet(wk->demo_id);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        }
        if (DemoPlayFlag()) {
            if (!wk->half_demo_start) {
                wk->half_demo_start = 1;
                PlayerUIMotionStart();
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            }
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        if (wk->demo_id == JASPER_DEMO_THIRSTY_AGAIN) {         /* just before Henry's thought: has he heard Jasper at all? */
            if (DemoEventJustTime(475)) {
                if (DemoGetMessageAlpha() <= 48) cant_hear_speech = 1;
            }
        }
        break;
    }
    if (wk->speeching) {                        /* Henry's thought does not grow weaker with the distance */
        if (wk->demo_id == JASPER_DEMO_THIRSTY_AGAIN && DemoEventDuringTime(480, 700)) {
            if (cant_hear_speech) DemoSetMessageAlpha(0);
            else DemoSetMessageAlpha(0x80);
        } else {
            DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, hitpos);
        }
    }
    ev_forest0_fr06_jasper_update();
    return 0;
}
_EventDriver ev_forest0_fr09_024 = {
    0, ev_forest0_fr09_024_trg_chk, ev_forest0_fr09_024_init, ev_forest0_fr09_024_exec, ev_forest0_fr06_020_draw, ev_forest0_fr06_020_end
};

// XBOX 0x000e1af0 PC 0x004dea40
static int ev_forest0_fr09_jasper_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR17_DEMO_OVER)) return 0;
    return 1;
}

// XBOX 0x000e1140 PC 0x004dea60
static int ev_forest0_fr09_jasper_init(sfObj *obj)
{
    EventObjEventinst(obj);
    jasper_event_flag |= JASPER_NEAR;
    if (!(jasper_event_flag & JASPER_NEAR_LAST)) jasper_event_flag |= JASPER_COME;
    if (GamePadChkTrg(0, KEY_ACTION)) jasper_event_flag |= JASPER_BUTTON;
    return 1;
}
_EventDriver ev_forest0_fr09_jasper = { 0, ev_forest0_fr09_jasper_trgchk, ev_forest0_fr09_jasper_init };

/* ---- 025: Henry has the chocolate milk: he gives it (demo 315). From then on (EVENT_JASPER_HAS_MILK) the bottle stands there too */

// XBOX 0x000e1b10 PC 0x004deab0
static int ev_forest0_fr09_025_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR19_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_FR09_DOOR_OPEN)) {
        if (!GameItemPossessionNumberSum(ITEM_RUSTY_BLOODY_KEY)) {
            if (GameItemPossessionNumberSum(ITEM_CHOCOLATE_MILK) || EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) return 1;
        }
    }
    return 0;
}

// XBOX 0x000e1b50 PC 0x004deaf0
static int ev_forest0_fr09_025_exec(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;
    _EventInst *evinst = EventObjEventinst(obj);
    sgVec4 hitpos = { 1481.0f, -200.0f, 1910.0f, 1.0f };
    sgVec4 neck_pos = { 1453.0f, -460.0f, 2010.0f, 0.0f };      /* where Henry looks */

    PlayerMoveNeckSetTarget(neck_pos);
    switch (obj->step) {
    case JASPER_STEP_BEGIN:
        if (EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) {
            DemoSet(JASPER_DEMO_DRUNK_WAIT);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
            DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
        } else {
            DemoSet(JASPER_DEMO_THIRSTY_WAIT);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        }
        DemoSetHalfDemo(1);
        ev_demo_set_hit(hitpos, 150.0f, 1.0f);
        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 0)), sfFileArcGetAddress(ARC(FILE_GEIK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 2)));
        sfCharacterSetTrans(&wk->chara[0], hitpos);
        sfCharacterConstruct(&wk->chara[1], sfFileArcGetAddress(ARC(FILE_DI14, 0)), sfFileArcGetAddress(ARC(FILE_DI14, 1)));
        obj->step++;
        break;
    case JASPER_STEP_HALF_DEMO:
        if (jasper_event_flag & JASPER_ACTION) {
            PlayerUIMotionStop();
            obj->step++;
            break;
        }

        if (jasper_event_flag & JASPER_BUTTON && !wk->speeching) {
            if (!EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) {
                wk->next_speech = 1;
                DemoSetPlayHighSpeed(1);
            }
        }

        if (EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) {          /* just after the full demo */
            if (wk->pause_enable == 1) {
                if (sfFilterAutoFadeCheckEnd()) {
                    PlayerUIMotionStart();
                    wk->pause_enable = 0;
                }
            }
        }

        if (DemoMain()) {                       /* the demo is over: the next one */
            if (wk->next_speech) {
                if (!EVENT_FLAG_CHECK(EVENT_JASPER_OFFERED)) {
                    EVENT_FLAG_ON(EVENT_JASPER_OFFERED);
                    DemoSet(JASPER_DEMO_THIRSTY_OFFER);
                } else {
                    DemoSet(JASPER_DEMO_THIRSTY_BRING);
                }
                DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                wk->speeching = 1;
            } else {
                if (EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) {
                    DemoSet(JASPER_DEMO_DRUNK_WAIT);
                    DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                    DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
                    wk->speeching = 0;              /* MATCH: in both branches; once behind them other registers through the whole function */
                } else {
                    DemoSet(JASPER_DEMO_THIRSTY_WAIT);
                    DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
                    wk->speeching = 0;
                }
            }
            DemoSetHalfDemo(1);
            wk->next_speech = 0;
        }

        if (DemoPlayFlag()) {                   /* the picture stays dark until he can be seen */
            if (!wk->half_demo_start) {
                wk->half_demo_start = 1;
                PlayerUIMotionStart();
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            }
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        break;

    case JASPER_STEP_GIVE:
        DemoDestroy();
        wk->speeching = 0;
        wk->next_speech = 0;
        EventInstSetFadeflag(evinst, 1);
        obj->step++;
        break;

    case JASPER_STEP_FADE_OUT:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        if (sfFilterAutoFadeCheckEnd()) {
            DemoSet(JASPER_DEMO_DRINK);
            DemoSetLightEffectPow(1);
            DemoModeEnter();
            sfObjSetThread(obj, GAME_THREAD_DEMO);
            wk->half_demo_start = 0;
            obj->step++;
        }
        break;

    case JASPER_STEP_DRINK:
        GameGuiDispOff();
        if (DemoMain()) {
            sgVec4 pos = { 945.0f, 0.0f, 2220.0f };     /* XBOX: three numbers; the program fills the fourth with a whole 0 */
            PlayerSetLocalPos(pos, PLAYER_HENRY);
            PlayerSetAngleY(1.85f, PLAYER_HENRY);
            sfFilterAutoFadeSetCurrent(0x80);
            sfObjSetThread(obj, GAME_THREAD_ETC);
            DemoModeExit();
            EVENT_FLAG_ON(EVENT_JASPER_OFFERED);
            EVENT_FLAG_ON(EVENT_JASPER_WANTS_MILK);
            EVENT_FLAG_ON(EVENT_JASPER_DREAMED);
            EVENT_FLAG_ON(512);                 /* that of event 3029, which does not exist; nobody asks for it */
            EVENT_FLAG_ON(EVENT_JASPER_HAS_MILK);
            wk->half_demo_start = 1;
            miscItemmenuEraseItemByKind(ITEM_CHOCOLATE_MILK);
            obj->step++;
        }
        DemoAutoFade();
        break;

    case JASPER_STEP_AGAIN:
        DemoSet(JASPER_DEMO_DRUNK_WAIT);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
        EventInstSetFadeflag(evinst, 0);
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        obj->step = JASPER_STEP_HALF_DEMO;
        wk->pause_enable = 1;
        break;
    }
    if (wk->speeching) DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, hitpos);
    ev_forest0_fr06_jasper_update();
    return 0;
}

// XBOX 0x000e2020 PC 0x004defa0
static int ev_forest0_fr09_025_draw(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;

    if (wk->half_demo_start) {
        sfCharacterDraw(&wk->chara[0]);
        sgSVRenderStateSetVolumePushIn(2.0f);
        sfShadowSetDensity(DemoGetShadowPow());
        sfShadowSetDrawEnv(1);
        sfCharacterShadowDraw(&wk->chara[0]);
        sfShadowReflectResultDistAlphaRefer(0.8f);
        if (EVENT_FLAG_CHECK(EVENT_JASPER_HAS_MILK)) sfCharacterDraw(&wk->chara[1]);
    }
    return 1;
}

// XBOX 0x000e2090 PC 0x004df010
static int ev_forest0_fr09_025_end(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;

    DemoSetHalfDemo(1);
    DemoDestroy();
    ev_demo_remove_hit();
    DemoSetMessageAlphaDefault();
    sfCharacterDestruct(&wk->chara[0]);
    sfCharacterDestruct(&wk->chara[1]);
    return 1;
}
static unsigned int ev_forest0_fr09_025_file[] = { EVENT_FILE_END };
_EventDriver ev_forest0_fr09_025 = {
    0, ev_forest0_fr09_025_trg_chk, ev_forest0_fr09_024_init, ev_forest0_fr09_025_exec, ev_forest0_fr09_025_draw, ev_forest0_fr09_025_end
};

/* the item was used at his place */
// XBOX 0x000e20d0 PC 0x004df050
static int ev_forest0_fr09_025_action_exec(sfObj *obj)
{
    jasper_event_flag |= JASPER_ACTION;
    return 1;
}
_EventDriver ev_forest0_fr09_025_action = { 0, ev_forest0_fr09_025_trg_chk, 0, ev_forest0_fr09_025_action_exec, 0, 0, blank_loadfiles };

/* ---- 026: Henry has the key */

// XBOX 0x000e20e0 PC 0x004df060
static int ev_forest0_fr09_026_trg_chk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_FR09_DOOR_OPEN)) {
        if (GameItemPossessionNumberSum(ITEM_RUSTY_BLOODY_KEY)) return 1;
    }
    return 0;
}

// XBOX 0x000e2100 PC 0x004df080
static int ev_forest0_fr09_026_exec(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;
    sgVec4 hitpos = { 1481.0f, -200.0f, 1910.0f, 1.0f };
    sgVec4 neck_pos = { 1453.0f, -460.0f, 2010.0f };      /* where Henry looks */

    PlayerMoveNeckSetTarget(neck_pos);
    switch (obj->step) {
    case JASPER_STEP_BEGIN:
        DemoSet(JASPER_DEMO_DRUNK_WAIT);
        DemoSetHalfDemo(1);
        ev_demo_set_hit(hitpos, 120.0f, 1.2f);
        DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
        DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 0)), sfFileArcGetAddress(ARC(FILE_GEIK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_GEIK, 2)));
        sfCharacterSetTrans(&wk->chara[0], hitpos);
        sfCharacterConstruct(&wk->chara[1], sfFileArcGetAddress(ARC(FILE_DI14, 0)), sfFileArcGetAddress(ARC(FILE_DI14, 1)));
        obj->step++;
        break;
    case JASPER_STEP_HALF_DEMO:
        if (jasper_event_flag & (JASPER_COME | JASPER_BUTTON) && !wk->speeching) {
            wk->speeching = 1;
            DemoDestroy();
            DemoSet(JASPER_DEMO_DRUNK_TALK);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
            DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
            EVENT_FLAG_ON(EVENT_JASPER_DRUNK_TALK);
        }
        if (DemoMain()) {
            DemoSet(JASPER_DEMO_DRUNK_WAIT);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(&wk->chara[0], CHARA_JASPER);
            DemoCharacterAddHalfDemo(&wk->chara[1], CHARA_CHOCOLATE);
            wk->speeching = 0;
        }
        if (DemoPlayFlag()) {
            if (!wk->half_demo_start) {
                wk->half_demo_start = 1;
                PlayerUIMotionStart();
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            }
        }
        if (!wk->half_demo_start) sfFilterAutoFadeSetCurrent(0x80);
        break;
    }
    if (wk->speeching) DemoSetMessageAlphaAndVolume(300.0f, 2000.0f, hitpos);
    ev_forest0_fr06_jasper_update();
    return 0;
}

// XBOX 0x000e2380 PC 0x004df2e0
static int ev_forest0_fr06_026_draw(sfObj *obj)
{
    JasperWork *wk = (JasperWork *)obj->work_pt0;

    if (wk->half_demo_start) {
        sfCharacterDraw(&wk->chara[0]);
        sgSVRenderStateSetVolumePushIn(2.0f);
        sfShadowSetDensity(DemoGetShadowPow());
        sfShadowSetDrawEnv(1);
        sfCharacterShadowDraw(&wk->chara[0]);
        sfShadowReflectResultDistAlphaRefer(0.8f);
        sfCharacterDraw(&wk->chara[1]);
    }
    return 1;
}
static unsigned int ev_forest0_fr09_026_file[] = { EVENT_FILE_END };
_EventDriver ev_forest0_fr09_026 = {
    0, ev_forest0_fr09_026_trg_chk, ev_forest0_fr09_024_init, ev_forest0_fr09_026_exec, ev_forest0_fr06_026_draw, ev_forest0_fr09_025_end
};

/* From EVENT_FR17_DEMO_OVER on the two halves of ..._jasper_init stand at two places: a wide one for coming near, a small one for the button. */
// XBOX 0x000e23e0 PC 0x004df340
static int ev_forest0_fr09_jasper2_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FR17_DEMO_OVER)) return 1;
    return 0;
}

// XBOX 0x000e23f0 PC 0x004df350
static int ev_forest0_fr09_jasper2a_init(sfObj *obj)
{
    EventObjEventinst(obj);
    jasper_event_flag |= JASPER_NEAR;
    if (!(jasper_event_flag & JASPER_NEAR_LAST)) jasper_event_flag |= JASPER_COME;
    return 1;
}
_EventDriver ev_forest0_fr09_jasper2a = { 0, ev_forest0_fr09_jasper2_trgchk, ev_forest0_fr09_jasper2a_init };

// XBOX 0x000e2420 PC 0x004df380
static int ev_forest0_fr09_jasper2b_init(sfObj *obj)
{
    EventObjEventinst(obj);
    if (GamePadChkTrg(0, KEY_ACTION)) jasper_event_flag |= JASPER_BUTTON;
    return 1;
}
_EventDriver ev_forest0_fr09_jasper2b = { 0, ev_forest0_fr09_jasper2_trgchk, ev_forest0_fr09_jasper2b_init };

/* ---- 28: the last demo of the first visit: back to the flat, scene 2. The enemies of the forest are forgotten, but not the ghosts (en_manage.c) */

// XBOX 0x000e2450 PC 0x004df3c0
static int ev_forest0_fr21_028_end(sfObj *obj)
{
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    WakedemoSetNextPlayerPositionRot();
    EnemyManageStageEnemyDestroy(GAME_STAGE_FOREST);
    return 1;
}
static unsigned int ev_forest0_fr21_028_file[] = { DEMO_FILE_HENRY, FILE_GEI_ZK, FILE_DI17, FILE_FR21_DOOR, EVENT_FILE_END };
_EventDriver ev_forest0_fr21_028 = {
    28, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_forest0_fr21_028_end, ev_forest0_fr21_028_file, { 17 }
};

/* 95: Henry digs at the place in scene 17. The spade is gone after it, and event 3109 gives him the rusty bloody key. */
// XBOX 0x000e2490 PC 0x004df400
static int ev_forest0_fr17_095_exec(sfObj *obj)
{
    int ret;
    ret = ev_demo_exec(obj);
    if (ret) miscItemmenuEraseItemByKind(ITEM_SHOVEL_WITH_BLOOD_CHARACTER);
    return ret;
}
static unsigned int ev_forest0_fr17_095_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_forest0_fr17_095 = {
    95, ev_demo_trgchk, ev_demo_init, ev_forest0_fr17_095_exec, ev_demo_draw, ev_demo_end, ev_forest0_fr17_095_file, { 20 }
};
_EventDriver ev_forest0_fr17_095_2 = { 3109, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgForest0_095 } };

/* 2269: the doll is complete: a demo with it and the wheelchair */
// XBOX 0x000e24c0 PC 0x004df430
static int ev_forest0_fr23_2269_end(sfObj *obj)
{
    PlayerStickSetScene();
    return ev_demo_end(obj);
}
static unsigned int ev_forest0_fr23_2269_file[] = { DEMO_FILE_HENRY, FILE_PRIK, FILE_WHPK, EVENT_FILE_END };
_EventDriver ev_forest0_fr23_2269 = {
    2269, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_forest0_fr23_2269_end, ev_forest0_fr23_2269_file, { 11 }
};

/* 47: Henry talks to the child at the lake. After the demo a light is made that is the same as that of the candle stand in this scene
   (ev_forest0_CandleLight_init). */
// XBOX 0x000e24d0 PC 0x004df440
static int ev_forest0_fr16_047_end(sfObj *obj)
{
    sgVec4 hen_pos = { 539.0f, 0.0f, 1251.0f };
    sgVec4 color = { 0.89f, 0.67f, 0.542f, 1.0f };
    sgVec4 pos = { -239.28516f, -313.9359f, -678.0801f };
    unsigned int id;
    static sgLight light;

    sgLightConstruct(&light);
    sgLightSetSpecularOff(&light);
    sgLightSetType(&light, SG_LIGHT_POINT);
    sgLightSetColor(&light, color);
    sgLightSetFalloff(&light, 200.0f, 1000.0f);
    sgLightSetPosition(&light, pos);
    id = sfLightAdd(&light);
    sfLightAddForShadow(&light);
    sfLightActivateForBg(id);
    PlayerStickSetScene();
    PlayerSetLocalPos(hen_pos, PLAYER_HENRY);
    PlayerSetAngleY(-3.1f, PLAYER_HENRY);
    return ev_demo_end(obj);
}

// XBOX 0x000e2610 PC 0x004df550
static int ev_forest0_fr16_exec(sfObj *obj) { return ev_demo_exec(obj); }
static unsigned int ev_forest0_fr16_047_file[] = { DEMO_FILE_HENRY, DEMO_FILE_CHILD, FILE_DI501, EVENT_FILE_END };
_EventDriver ev_forest0_fr16_047 = {
    47, ev_demo_trgchk, ev_demo_init, ev_forest0_fr16_exec, ev_demo_draw, ev_forest0_fr16_047_end, ev_forest0_fr16_047_file, { 18 }
};

/* a film, on the second visit */
_EventDriver ev_forest0_fr06_2702 = { 2702, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_movie_end, 0, { MOVIE_ENFLA } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
