/* sh4/game/event/pasthome0/ev_pasthome0_demo.c: the demos of the past's apartments world, and the child in scene 24, the twin of the one
   in the apartments of today (ev_home0_ie24_2281 in ev_home0_demo.c).

   Most events only name a demo or a film (val[0]) and say where Henry and Eileen find themselves afterwards; the rest is done by the functions of
   ev_cmn_demo.c. Two of them, 58 and 55, exist three times, each with another demo: how far Eileen's curse has gone decides which one is played.
   For each, game_pasthome.c sets one of three event flags in every frame, and the scenes' tables ask for them. */
#include "ev_pasthome0.h"
#include "sf_geometry.h"
#include "sg_terender.h"
#include "eileen.h"
#include "game_misc.h"
#include "game_demo.h"
#include "game_misc_map.h"

/* 201, once the front door of room 302 is open (EVENT_FRONT_DOOR_OPEN): demo 25, when Henry comes through it into the corridor of scene 24. From
   here on Eileen is with him again. */
static unsigned int ev_pasthome0_cm24_201_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_CM24_DOOR, EVENT_FILE_END };

// XBOX 0x000e7fa0 PC 0x004e4e40
static int ev_pasthome0_cm24_201_exec(sfObj *obj) { return ev_demo_exec_nfade(obj, 1.0f, 0.5f); }

// XBOX 0x000e7fc0 PC 0x004e4e60
static int ev_pasthome0_cm24_201_end(sfObj *obj)
{
    static sgVec4 e_pos = { -5.96f, 0.0f, 4411.082f, 0.0f };
    sgVec4 r;

    miscMapDoorSetHistory(GAME_STAGE_PAST_HOME, 21, DOOR_HISTORY_UNLOCKED);             /* 21: the front door of room 302 */
    miscMapDoorSetHistory(GAME_STAGE_PAST_HOME, 21, DOOR_HISTORY_PASSED);
    sgQuatFromAxisAngle(r, sg_vector_unit_y, -PI);
    EileenCall();
    EileenWarp(GAME_STAGE_PAST_HOME, SCENE_CM24_HALLWAY, e_pos, r);
    ev_demo_end(obj);
    GameSetContinue();
    return 1;
}
_EventDriver ev_pasthome0_cm24_201 = {
    201, ev_demo_trgchk, ev_demo_init, ev_pasthome0_cm24_201_exec, ev_demo_draw, ev_pasthome0_cm24_201_end, ev_pasthome0_cm24_201_file, { 25 }
};

/* ---------------------------------------------------------------- 58: Henry takes the umbilical cord in scene 9, room 105. One of three demos; if he
   can carry no more, only a text that says so, and the event stays open. After it Eileen is gone, and so are the ghosts and the killer of this
   world. The cord itself is given by ev_pasthome0_cm09_58_Item. */

#define CM09_EVENT       58                     /* the event's number; the two that follow are only in the names of the developers */
#define CM09_EVENT_59    59
#define CM09_EVENT_60    60
#define CM09_DEMO_WELL    22                    /* which demo: named as the flags EVENT_CM09_DEMO_... that decide it */
#define CM09_DEMO_CURSED  23
#define CM09_DEMO_SERIOUS 24
static unsigned int ev_pasthome0_cm09_58_file[] = {
    DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_DI22, FILE_CM09_DOOR, FILE_DEMO022_FLASH, EVENT_FILE_END
};
static unsigned int ev_pasthome0_cm09_59_file[] = {
    DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_DI22, FILE_CM09_DOOR, FILE_DEMO022_FLASH, EVENT_FILE_END
};
static unsigned int ev_pasthome0_cm09_60_file[] = {
    DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_DI22, FILE_CM09_DOOR, FILE_DEMO022_FLASH, EVENT_FILE_END
};

// XBOX 0x000e8020 PC 0x004e4ed0
static int ev_pasthome0_cm09_58_trgchk(sfObj *obj)
{
    _EventDriver *ed;

    ed = EventDriverSelfAtTrgchk();
    if (GameItemCheckPossessionFull()) {
        ed->file = 0;
        return 1;
    }
    if (ev_demo_trgchk(obj)) {
        switch (ed->evnum) {                    /* all three drivers have the number CM09_EVENT, so 59 and 60 are never reached; the lists are equal */
        case CM09_EVENT:
        default:
            ed->file = ev_pasthome0_cm09_58_file;
            break;
        case CM09_EVENT_60:
            ed->file = ev_pasthome0_cm09_60_file;
            break;
        case CM09_EVENT_59:
            ed->file = ev_pasthome0_cm09_59_file;
            break;
        }
        return 1;
    }
    return 0;
}

// XBOX 0x000e8090 PC 0x004e4f40
static int ev_pasthome0_cm09_58_init(sfObj *obj)
{
    _EventInst *inst;

    if (GameItemCheckPossessionFull()) {
        inst = EventObjEventinst(obj);
        MessageCtrlDtInit((McdData *)MsgCommon_ItemFull);
        EventInstSetDisableFlagSetFinish(inst, 1);
        return 1;
    }
    return ev_demo_init(obj);
}

/* Plays the demo, and at the right moment the sound of the door falling shut (door 3 of scene 9). */
// XBOX 0x000e80d0 PC 0x004e4f80
static int ev_pasthome0_cm09_58_exec(sfObj *obj)
{
    _EventInst *evinst;
    int demo_num;
    int door_frame;

    evinst = EventObjEventinst(obj);
    demo_num = EventInstVal(evinst, 0).si;
    if (GameItemCheckPossessionFull()) return ev_cmn_exec_mcd(obj);
    switch (demo_num) {
    default:                                    /* CM09_DEMO_WELL */
        door_frame = 1970;
        break;
    case CM09_DEMO_SERIOUS:
        door_frame = 2530;
        break;
    case CM09_DEMO_CURSED:
        door_frame = 2500;
        break;
    }
    if (DemoEventJustTime(door_frame)) DoorSeCallClose(9, 3);
    return ev_demo_exec(obj);
}

// XBOX 0x000e8140 PC 0x004e4ff0
static int ev_pasthome0_cm09_58_draw(sfObj *obj)
{
    if (GameItemCheckPossessionFull()) return 1;
    return ev_demo_draw(obj);
}

// XBOX 0x000e8160 PC 0x004e5010
static int ev_pasthome0_cm09_58_end(sfObj *obj)
{
    if (!GameItemCheckPossessionFull()) {
        EileenDelete();
        ev_demo_end(obj);
        EnemyManageStageGhostDestroy(GAME_STAGE_PAST_HOME);
    }
    return 1;
}
#define EV_CM09_58(file, demo) { CM09_EVENT, ev_pasthome0_cm09_58_trgchk, ev_pasthome0_cm09_58_init, ev_pasthome0_cm09_58_exec, \
    ev_pasthome0_cm09_58_draw, ev_pasthome0_cm09_58_end, file, { demo } }
_EventDriver ev_pasthome0_cm09_58 = EV_CM09_58(ev_pasthome0_cm09_58_file, CM09_DEMO_WELL);
_EventDriver ev_pasthome0_cm09_59 = EV_CM09_58(ev_pasthome0_cm09_59_file, CM09_DEMO_CURSED);
_EventDriver ev_pasthome0_cm09_60 = EV_CM09_58(ev_pasthome0_cm09_60_file, CM09_DEMO_SERIOUS);

/* 55, scene 1, after Henry has touched the first of the six figures (ev_pasthome0_etc.c): again one of three demos. */
static unsigned int ev_pasthome0_cm01_55_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_DI26, FILE_ST_SPI00, EVENT_FILE_END };

// XBOX 0x000e8190 PC 0x004e5040
static int ev_pasthome0_cm01_55_end(sfObj *obj)
{
    static sgVec4 e_pos = { -18.0f, 0.0f, 545.0f, 0.0f };
    static sgVec4 h_pos = { 210.0f, 0.0f, 700.0f, 0.0f };
    sgVec4 r;

    ev_demo_end(obj);
    sgQuatFromAxisAngle(r, sg_vector_unit_y, -PI);
    EileenWarp(GAME_STAGE_PAST_HOME, SCENE_CM01_SKETCHBOOK, e_pos, r);
    PlayerSetLocalPos(h_pos, 0);
    return 1;
}
_EventDriver ev_pasthome0_cm01_55 = {
    55, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_pasthome0_cm01_55_end, ev_pasthome0_cm01_55_file, { 26 }
};
_EventDriver ev_pasthome0_cm01_56 = {
    55, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_pasthome0_cm01_55_end, ev_pasthome0_cm01_55_file, { 27 }
};
_EventDriver ev_pasthome0_cm01_57 = {
    55, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_pasthome0_cm01_55_end, ev_pasthome0_cm01_55_file, { 28 }
};

/* ---------------------------------------------------------------- 2282: a child in scene 24, who fades away when the player comes within 2.5 m. It is
   a half demo: the player can walk about, and the child's voice gets louder as he comes nearer. The driver has the number 0, not 2282, so no event
   flag is asked or set: the child is there again on each visit. */

typedef struct {                                /* the child's own */
    sfCharacter chara;                          /* 00 */
    float child_alpha;                          /* f0 */
} Cm24ChildWork;                                /* 0x100 bytes */
typedef struct {
    sfObj *child_obj;                           /* 0 */
    int half_demo_start;                        /* 4 1: the demo's data has been read and it plays */
    int child_delete_flag;                      /* 8 1: it fades away */
    int demo_id;                                /* c not used */
} Cm24Work;                                     /* 0x10 bytes */
#define CM24_NEAR METER(2.5f)
#define CM24_DEMO 328
#define CM24_STEP_BEGIN 0
#define CM24_STEP_RUN   1
#define CM24_STEP_GONE  2                       /* it has faded away: nothing any more */
#define CM24_STEP_NONE  3                       /* the player was near from the start: no child, and no memory for it */

// XBOX 0x000e81e0 PC 0x004e50a0
static void cm24_set_transparency(sfObj *obj)
{
    Cm24ChildWork *wk;
    int a;

    wk = (Cm24ChildWork *)obj->work_pt0;
    a = ftoi(128.0f * wk->child_alpha);
    a = (int)sgMathClampF(0.0f, 128.0f, (float)a);     /* 0 is clamped between 128 and a: that gives a, at most 128; an a below 0 stays below 0 */
    sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR);
}

static void cm24_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

static int ev_home0_cm24_2282_trg(sfObj *obj) { return 1; }

// XBOX 0x000e8270 PC 0x004e5160
static int ev_home0_cm24_2282_init(sfObj *obj)
{
    Cm24Work *wk;
    sgVec4 childpos = { -291.0f, -100.0f, 3827.0f, 1.0f };
    sgVec4 base_pos;
    sgVec4 pos;
    float length;

    PlayerGetPos(base_pos, PlayerGetCurrentType());
    sgVector3Sub(pos, childpos, base_pos);
    length = sgVectorLength(pos);
    if (length < CM24_NEAR) {
        obj->step = CM24_STEP_NONE;
        return 1;
    }
    wk = (Cm24Work *)sfObjWorkAllocateAlign16(obj, sizeof(Cm24Work));
    obj->work_pt0 = (sfWork *)wk;
    wk->child_obj = sfObjAllocate();
    sfObjConstruct(wk->child_obj, sfObjFuncDummy);
    wk->child_obj->work_pt0 = sfObjWorkAllocateAlign16(wk->child_obj, sizeof(Cm24ChildWork));
    return 1;
}

// XBOX 0x000e8350 PC 0x004e5230
static int ev_home0_cm24_2282_exec(sfObj *obj)
{
    Cm24Work *wk;
    sfObj *child_obj;
    Cm24ChildWork *child_wk;
    sfCharacter *chara;
    sgVec4 childpos = { -291.0f, -100.0f, 3827.0f, 1.0f };

    if (obj->step != CM24_STEP_NONE) {
        wk = (Cm24Work *)obj->work_pt0;
        child_obj = wk->child_obj;
        child_wk = (Cm24ChildWork *)child_obj->work_pt0;
        chara = &child_wk->chara;
    }

    switch (obj->step) {
    case CM24_STEP_BEGIN:
        DemoSet(CM24_DEMO);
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
    case CM24_STEP_RUN: {
        sgVec4 base_pos, pos;
        float length, vol;

        if (DemoMain()) {                       /* it is over: again from the start */
            DemoSet(CM24_DEMO);
            DemoSetHalfDemo(1);
            DemoCharacterAddHalfDemo(chara, DEMO_CHARA_CHILD);
        }
        if (DemoPlayFlag()) wk->half_demo_start = 1;

        PlayerGetPos(base_pos, PlayerGetCurrentType());
        sgVector3Sub(pos, childpos, base_pos);
        length = sgVectorLength(pos);
        if (length < CM24_NEAR && wk->half_demo_start) wk->child_delete_flag = 1;
        if (child_wk->child_alpha <= 0.0f) {
            GameObjEntryCharacter(child_obj, 0);
            obj->step++;                        /* CM24_STEP_GONE */
        }
        if (wk->child_delete_flag && child_wk->child_alpha > 0.0f) {
            child_wk->child_alpha -= sfSysEnvFPS() * 0.00125f;          /* gone within a second */
            if (child_wk->child_alpha < 0.0f) child_wk->child_alpha = 0.0f;
            GameObjSetPreRenderFunc(child_obj, cm24_set_transparency);
            GameObjSetPostRenderFunc(child_obj, cm24_reset_transparency);
        }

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

// XBOX 0x000e85b0 PC 0x004e54b0
static int ev_home0_cm24_2282_end(sfObj *obj)
{
    Cm24ChildWork *child_wk;

    if (obj->step != CM24_STEP_NONE) {
        child_wk = (Cm24ChildWork *)((Cm24Work *)obj->work_pt0)->child_obj->work_pt0;
        DemoSetHalfDemo(1);
        DemoDestroy();
        sfCharacterDestruct(&child_wk->chara);
    }
    return 1;
}
_EventDriver ev_home0_cm24_2282 = {
    0, ev_home0_cm24_2282_trg, ev_home0_cm24_2282_init, ev_home0_cm24_2282_exec, 0, ev_home0_cm24_2282_end, 0,
    { 327 }                                     /* nobody asks for it: 327 is the demo of the twin */
};

/* 49: demo 65 in scene 21, once Henry has the two books that lie there and three pages of the red diary */
static unsigned int ev_pasthome0_cm21_49_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN_2, FILE_JOS, EVENT_FILE_END };

// XBOX 0x000e85f0 PC 0x004e54f0
static int ev_pasthome0_cm21_49_exec(sfObj *obj) { return ev_demo_exec_nfade(obj, 1.0f, 2.0f); }

// XBOX 0x000e8610 PC 0x004e5510
static int ev_pasthome0_cm21_49_end(sfObj *obj)
{
    ev_demo_end(obj);
    return 1;
}
_EventDriver ev_pasthome0_cm21_49 = {
    49, ev_demo_trgchk, ev_demo_init, ev_pasthome0_cm21_49_exec, ev_demo_draw, ev_pasthome0_cm21_49_end, ev_pasthome0_cm21_49_file, { 65 }
};

/* 61: film 12, before the door of scene 3, after event 58. From then on a telephone rings (ev_psthome0_curse_ringing). */
_EventDriver ev_pasthome0_cm15_61 = { 61, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_movie_end, 0, { MOVIE_ENLAST } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
