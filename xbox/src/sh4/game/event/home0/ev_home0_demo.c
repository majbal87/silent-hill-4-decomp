/* sh4/game/event/home0/ev_home0_demo.c: the demos of the apartments world: 40, the arrival in scene 24, and 42, the end in scene 20.

   Between them two half demos, that is demos that play in the scene while the player walks about: Walter Sullivan with a doll in the
   staircase (scene 1), who speaks to Henry (41), and a child in scene 24 (2281). The event sets a demo with DemoSet and gives it its characters
   (DemoCharacterAddHalfDemo), runs it with DemoMain in every frame, and sets the next one when DemoMain returns 1. It never ends by itself; its end
   function is called when the scene ends. */
#include "ev_home0.h"
#include "sf_geometry.h"
#include "sg_renderer.h"
#include "sg_terender.h"
#include "enemy.h"
#include "xbox_d3d_sg.h"

/* ---------------------------------------------------------------- 40: the arrival, in scene 24: "It looks like my apartment..." */

static int ev_home0_ie24_040_end(sfObj *obj);
static unsigned int ev_home0_ie24_040_file[] = { FILE_HENHK, FILE_KL1HK, FILE_EISK, FILE_DI19, EVENT_FILE_END };
_EventDriver ev_home0_ie24_040 = {
    40, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_home0_ie24_040_end, ev_home0_ie24_040_file, { DEMO_IE24_ARRIVAL }
};

// XBOX 0x000e41e0 PC 0x004e10e0
static int ev_home0_ie24_040_end(sfObj *obj)
{
    GameSetContinue();
    return ev_demo_end(obj);
}

/* ---------------------------------------------------------------- 41: Walter ("the killer") in the staircase, scene 1

   At first he has the doll in his hands (demo 318). When the player presses the button in front of him he tells where he has it from and puts it
   down (319); then it is an item that Henry can take. He stays, without it (321). Once Henry has taken it, he says two more sentences each time the
   button is pressed (320). If he has spoken, he is not there on the next visit.
   Two lines work together, as with Jasper in the forest: ev_home0_ie01_killer runs when the button is pressed and notes it in KILLER_EVENT_flag,
   ev_home0_ie01_041 shows him and looks at that note. */

#define WALTER_DEMO_WAIT       318
#define WALTER_DEMO_TALK       319              /* "I got this from Miss Galvin a long, long time ago..." */
#define WALTER_DEMO_AGAIN      320              /* "She was so young then, so happy with life..." */
#define WALTER_DEMO_WAIT_AFTER 321              /* without the doll */

static unsigned short KILLER_EVENT_flag;        /* KILLER_...; cleared at the end of each frame */
enum {
    KILLER_NEAR = 1,                            /* never asked for */
    KILLER_NEVER_SET = 2,
    KILLER_NEVER_READ = 4,                      /* set if the one before is not: so always */
    KILLER_BUTTON = 8                           /* the player has pressed the button in front of him */
};

static void ev_home0_ie01_killer_update(void) { KILLER_EVENT_flag = 0; }

/* The button need not be asked for here: the event only starts with it (HIT_ATTR in the scene's table). */
// XBOX 0x000e41f0 PC 0x004e10f0
static int ev_home0_ie01_killer_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    KILLER_EVENT_flag |= KILLER_NEAR;
    if (!(KILLER_EVENT_flag & KILLER_NEVER_SET)) KILLER_EVENT_flag |= KILLER_NEVER_READ;
    KILLER_EVENT_flag |= KILLER_BUTTON;
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    return 1;
}
_EventDriver ev_home0_ie01_killer = { 0, ev_demo_trgchk, ev_home0_ie01_killer_init };

typedef struct {
    sfCharacter chara[2];                       /* 000 Walter, and the doll */
    int half_demo_start;                        /* 1e0 1: the first demo plays, he can be drawn */
    int speeching;                              /* 1e4 1: he speaks; louder the nearer the camera is */
    int demo_id;                                /* 1e8 not used */
} Ie01Work;                                     /* 0x1f0 bytes */
#define IE01_WALTER 318                         /* the characters' numbers in the demos */
#define IE01_DOLL   513
#define IE01_STEP_BEGIN 0
#define IE01_STEP_RUN   1

/* is he there? */
// XBOX 0x000e4230 PC 0x004e1130
static int ev_home0_ie01_041_trg_chk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER) || EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN)) return 0;
    return ev_demo_trgchk(obj);
}

// XBOX 0x000e4250 PC 0x004e1150
static int ev_home0_ie01_041_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(Ie01Work));
    return 1;
}

// XBOX 0x000e4270 PC 0x004e1170
static int ev_home0_ie01_041_exec(sfObj *obj)
{
    Ie01Work *wk;
    sgVec4 hitpos = { 1030.0f, -1730.0f, 635.0f, 1.0f };

    wk = (Ie01Work *)obj->work_pt0;
    switch (obj->step) {
    case IE01_STEP_BEGIN:                       /* he and the doll are made, and the first demo begins. Henry cannot walk through him */
        DemoSet(WALTER_DEMO_WAIT);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(&wk->chara[0], IE01_WALTER);
        DemoCharacterAddHalfDemo(&wk->chara[1], IE01_DOLL);
        ev_demo_set_hit(hitpos, 85.0f, 0.0f);

        sfCharacterConstruct(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_KL1LK, 0)), sfFileArcGetAddress(ARC(FILE_KL1LK, 1)));
        sfCharacterSetShadowModel(&wk->chara[0], sfFileArcGetAddress(ARC(FILE_KL1LK, 2)));
        sgTEModelSetPartHide(&wk->chara[0].model_work, 1);
        sfCharacterSetTrans(&wk->chara[0], hitpos);

        sfCharacterConstruct(&wk->chara[1], sfFileArcGetAddress(ARC(FILE_EVENT_IE, 0)), sfFileArcGetAddress(ARC(FILE_EVENT_IE, 1)));
        sfCharacterSetTrans(&wk->chara[1], hitpos);
        obj->step++;
        break;

    case IE01_STEP_RUN:
        /* the button: he breaks off what he does, and speaks */
        if ((KILLER_EVENT_flag & KILLER_BUTTON) && !wk->speeching) {
            if (!EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN)) {
                wk->speeching = 1;
                DemoDestroy();
                DemoSet(WALTER_DEMO_TALK);
                DemoSetHalfDemo(1);
                DemoCharacterAddHalfDemo(&wk->chara[0], IE01_WALTER);
                DemoCharacterAddHalfDemo(&wk->chara[1], IE01_DOLL);
                EVENT_FLAG_ON(EVENT_WALTER_HAS_SPOKEN);
            } else if (EVENT_FLAG_CHECK(EVENT_DOLL_TAKEN)) {
                wk->speeching = 1;
                DemoDestroy();
                DemoSet(WALTER_DEMO_AGAIN);
                DemoSetHalfDemo(1);
                DemoCharacterAddHalfDemo(&wk->chara[0], IE01_WALTER);
                DemoCharacterAddHalfDemo(&wk->chara[1], IE01_DOLL);
            }
        }

        /* the demo is over: the next one. After he has spoken the doll lies there */
        if (DemoMain()) {
            if (!EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN)) {
                DemoSet(WALTER_DEMO_WAIT);
                DemoCharacterAddHalfDemo(&wk->chara[0], IE01_WALTER);
                DemoCharacterAddHalfDemo(&wk->chara[1], IE01_DOLL);
            } else {
                DemoSet(WALTER_DEMO_WAIT_AFTER);
                DemoCharacterAddHalfDemo(&wk->chara[0], IE01_WALTER);
                EVENT_FLAG_ON(EVENT_DOLL_OFFERED);
                EVENT_FLAG_ON(EVENT_NO_LOOK_AT_WALTER);
            }
            DemoSetHalfDemo(1);
            wk->speeching = 0;
        }

        if (DemoPlayFlag()) wk->half_demo_start = 1;
        break;
    }

    if (wk->speeching) DemoSetMessageAlphaAndVolume(METER(1.5f), METER(10.0f), hitpos);
    ev_home0_ie01_killer_update();
    return 0;
}

/* he with his shadow, and the doll as long as it is in his hands */
// XBOX 0x000e4520 PC 0x004e1410
static int ev_home0_ie01_041_draw(sfObj *obj)
{
    Ie01Work *wk;

    wk = (Ie01Work *)obj->work_pt0;
    if (wk->half_demo_start) {
        sfCharacterDraw(&wk->chara[0]);
        sgSVRenderStateSetVolumePushIn(2.0f);
        sfShadowSetDensity(DemoGetShadowPow());
        sfShadowSetDrawEnv(1);
        sfCharacterShadowDraw(&wk->chara[0]);
        sfShadowReflectResultDistAlphaRefer(0.8f);
        if (!EVENT_FLAG_CHECK(EVENT_DOLL_OFFERED)) sfCharacterDraw(&wk->chara[1]);
    }
    return 1;
}

/* If Henry leaves while he still speaks for the first time, it counts as told: the doll will lie there the next time. */
// XBOX 0x000e4590 PC 0x004e1480
static int ev_home0_ie01_041_end(sfObj *obj)
{
    Ie01Work *wk;

    wk = (Ie01Work *)obj->work_pt0;
    DemoSetHalfDemo(1);
    DemoDestroy();
    if (EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN)) {
        EVENT_FLAG_ON(1146);                    /* nothing asks for it */
        EVENT_FLAG_ON(EVENT_DOLL_OFFERED);
        EVENT_FLAG_ON(EVENT_NO_LOOK_AT_WALTER);
    }
    ev_demo_remove_hit();
    sfCharacterDestruct(&wk->chara[0]);
    sfCharacterDestruct(&wk->chara[1]);
    return 1;
}
_EventDriver ev_home0_ie01_041 = {
    0, ev_home0_ie01_041_trg_chk, ev_home0_ie01_041_init, ev_home0_ie01_041_exec, ev_home0_ie01_041_draw, ev_home0_ie01_041_end
};

/* ---------------------------------------------------------------- the bell: never runs, no scene has this event. The telephone of flat 202, whose
   flags it asks for, rings without it (game_home.c). */

// XBOX 0x000e45f0 PC 0x004e14e0
static int ev_home0_bell_trgchk(sfObj *obj)
{
    int rtv = 0;

    if (EVENT_FLAG_CHECK(EVENT_FLAT202_RINGS) && !EVENT_FLAG_CHECK(EVENT_FLAT202_ANSWERED)) {
        EVENT_FLAG_ON(EVENT_FLAT202_BELL);
        rtv = 1;
    }
    return rtv;
}

// XBOX 0x000e4610 PC 0x004e1500
static int ev_home0_bell_init(sfObj *obj)
{
    float *wk;                                  /* not used after this */

    wk = (float *)sfObjWorkAllocateAlign16(obj, 12);
    obj->work_pt0 = (sfWork *)wk;
    if (wk) wk[0] = 0.5f;
    return 1;
}

static int ev_home0_bell_exec(sfObj *obj) { return 0; }
static int ev_home0_bell_end(sfObj *obj) { return 1; }
_EventDriver ev_home0_bell = { 0, ev_home0_bell_trgchk, ev_home0_bell_init, ev_home0_bell_exec, 0, ev_home0_bell_end };

/* ---------------------------------------------------------------- 42: the last demo of the world, in scene 20; then back to the flat, scene 2. The
   world's enemies are forgotten; its ghosts, but for one, wait in no scene (en_manage.c) */

static int ev_home0_ie20_042_end(sfObj *obj);
static unsigned int ev_home0_ie20_042_file[] = { FILE_EIS_ZK, FILE_CHIK, EVENT_FILE_END };
_EventDriver ev_home0_ie20_042 = {
    42, 0, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_home0_ie20_042_end, ev_home0_ie20_042_file, { 21 }
};

// XBOX 0x000e4640 PC 0x004e1530
static int ev_home0_ie20_042_end(sfObj *obj)
{
    ev_demo_end(obj);
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    EnemyManageStageEnemyDestroy(GAME_STAGE_HOME);
    return 1;
}

/* ---------------------------------------------------------------- 2281: a child in scene 24, at the door with the red papers. It plays the same
   demo round and round, and fades away when the player comes within 2.5 m. It is there until Walter has spoken or Henry has the paper from the
   refrigerator (3127), and comes again on each visit until then: the event's number is only in the names, its line has 0. The past home has the same
   once more (ev_pasthome0_demo.c, 2282). */

typedef struct {
    sfObj *child_obj;                           /* 0 the child has an object of its own, with functions that make it transparent */
    int half_demo_start;                        /* 4 1: the demo plays */
    int child_delete_flag;                      /* 8 1: it fades away */
    int demo_id;                                /* c not used */
} Ie24Work;                                     /* 0x10 bytes */

typedef struct {                                /* work_pt0 of the child's object */
    sfCharacter chara;                          /* 00 */
    float child_alpha;                          /* f0 1 to 0: how much of it is still seen */
} Ie24ChildWork;                                /* 0x100 bytes */

#define IE24_DEMO 327
#define IE24_STEP_BEGIN 0
#define IE24_STEP_RUN   1                       /* until the child is gone; then nothing more */

/* these two are called just before and just after the child is drawn */
// XBOX 0x000e4670 PC 0x004e1560
static void ie24_set_transparency(sfObj *obj)
{
    Ie24ChildWork *wk;
    int a;

    wk = (Ie24ChildWork *)obj->work_pt0;
    a = ftoi(128.0f * wk->child_alpha);
    a = (int)sgMathClampF(0.0f, 128.0f, (float)a);     /* 0 is clamped between 128 and a: that gives a, at most 128; an a below 0 stays below 0 */
    sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR);
    XSET_RS(D3DRS_ALPHABLENDENABLE, TRUE);
}

static void ie24_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

// XBOX 0x000e4720 PC 0x004e1620
static int ev_home0_ie24_2281_trg(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN) && !EVENT_FLAG_CHECK(EVENT_PAPER_5_FOUND) && EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) return 1;
    return 0;
}

// XBOX 0x000e4750 PC 0x004e1650
static int ev_home0_ie24_2281_init(sfObj *obj)
{
    Ie24Work *wk;

    wk = (Ie24Work *)sfObjWorkAllocateAlign16(obj, sizeof(Ie24Work));
    obj->work_pt0 = (sfWork *)wk;
    wk->child_obj = sfObjAllocate();
    sfObjConstruct(wk->child_obj, sfObjFuncDummy);
    wk->child_obj->work_pt0 = sfObjWorkAllocateAlign16(wk->child_obj, sizeof(Ie24ChildWork));
    return 1;
}

// XBOX 0x000e47a0 PC 0x004e16a0
static int ev_home0_ie24_2281_exec(sfObj *obj)
{
    Ie24Work *wk = (Ie24Work *)obj->work_pt0;
    sfObj *child_obj = wk->child_obj;
    Ie24ChildWork *child_wk = (Ie24ChildWork *)child_obj->work_pt0;
    sfCharacter *chara = &child_wk->chara;
    sgVec4 childpos = { -291.0f, -100.0f, 3827.0f, 1.0f };

    switch (obj->step) {
    case IE24_STEP_BEGIN:
        DemoSet(IE24_DEMO);
        DemoSetHalfDemo(1);
        DemoCharacterAddHalfDemo(chara, DEMO_CHARA_CHILD);
        sfCharacterConstruct(chara, sfFileArcGetAddress(ARC(FILE_CHIK, 0)), sfFileArcGetAddress(ARC(FILE_CHIK, 1)));
        sfCharacterSetTrans(chara, childpos);
        GameObjConstruct(child_obj, GAME_OBJ_TYPE_NONE);
        GameObjConstruct(child_obj, GAME_OBJ_TYPE_EFFECT);
        GameObjEntryCharacter(child_obj, chara);
        child_wk->child_alpha = 1.0f;
        obj->step++;
        break;

    case IE24_STEP_RUN: {
        sgVec4 base_pos, pos;
        float length, vol;

        /* round and round */
        if (DemoMain()) {
            DemoSet(IE24_DEMO);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(chara, DEMO_CHARA_CHILD);
        }
        if (DemoPlayFlag()) wk->half_demo_start = 1;

        /* near enough? */
        PlayerGetPos(base_pos, PlayerGetCurrentType());
        sgVector3Sub(pos, childpos, base_pos);
        length = sgVectorLength(pos);           /* x, y, z and w: w is childpos's 1 here, too little to matter */
        if (length < METER(2.5f) && wk->half_demo_start) wk->child_delete_flag = 1;

        if (child_wk->child_alpha <= 0.0f) {    /* it is gone: from the next frame on this event does nothing more */
            GameObjEntryCharacter(child_obj, 0);
            obj->step++;
        }
        if (wk->child_delete_flag && child_wk->child_alpha > 0.0f) {
            child_wk->child_alpha -= sfSysEnvFPS() * 0.00125f;          /* gone in 27 frames */
            if (child_wk->child_alpha < 0.0f) child_wk->child_alpha = 0.0f;
            GameObjSetPreRenderFunc(child_obj, ie24_set_transparency);
            GameObjSetPostRenderFunc(child_obj, ie24_reset_transparency);
        }

        /* its sound: weaker with the distance, and while it fades */
        if (wk->half_demo_start) {
            DemoSetMessageAlphaAndVolume(METER(1.5f), METER(10.0f), childpos);
            vol = DemoGetSoundVolume() * child_wk->child_alpha;
            DemoSetSoundVolume(vol);
        }
        break;
    }
    }
    return 0;
}

// XBOX 0x000e49e0 PC 0x004e1900
static int ev_home0_ie24_2281_end(sfObj *obj)
{
    Ie24ChildWork *child_wk;

    child_wk = (Ie24ChildWork *)((Ie24Work *)obj->work_pt0)->child_obj->work_pt0;
    DemoSetHalfDemo(1);
    DemoDestroy();
    sfCharacterDestruct(&child_wk->chara);
    return 1;
}
_EventDriver ev_home0_ie24_2281 = {
    0, ev_home0_ie24_2281_trg, ev_home0_ie24_2281_init, ev_home0_ie24_2281_exec, 0, ev_home0_ie24_2281_end, 0, { IE24_DEMO }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
