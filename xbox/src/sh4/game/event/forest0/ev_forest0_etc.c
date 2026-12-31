/* sh4/game/event/forest0/ev_forest0_etc.c: things and people of the forest world that move by themselves: the door of scene 20, the thing
   that falls, the child, the wheelchair and the doll, Jasper in scene 20, the candles. For most of them there are four functions, init, exec, draw
   and end, which stand in the scene's table of objects (scene_obj_data_forest.c). */
#include "ev_forest0.h"
#include "game_filter.h"
#include "game_demo.h"
#include "sg_light.h"

/* ---- 098: door 19 of scene 20. It opens at EVENT_JASPER_OVER; from then on a sound comes from it, and smoke rises. If the flag is set already when
   the scene begins, it starts with FR20_DOOR_STEP_SOUND: no sound of opening, but the rest. */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    float rot_y;                                /* 90 not used */
    int se_slot;                                /* 94 the sound; -1: none */
} _DoorWork;                                    /* 0xa0 bytes */
#define SE_DOOR 0xc79e                          /* the sound that comes from the open door */
#define FR20_DOOR_STEP_LOCKED 0                 /* sfObj.step */
#define FR20_DOOR_STEP_SOUND 1                  /* its sound begins */
#define FR20_DOOR_STEP_OPEN 2                   /* it stands open, and the smoke begins */
#define FR20_DOOR_STEP_DONE 3

// XBOX 0x000e2620 PC 0x004df560
int ev_forest0_fr20_098_init(sfObj *obj)
{
    _DoorWork *wk;
    GameObjFigureData *objfg;
    sgVec4 pos;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_DoorWork));
    wk = (_DoorWork *)obj->work_pt0;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR20, 6)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR20, 5)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FRGB, 0)));
        objfg = GameObjGetWorkFigure(obj);
        pos[0] = objfg->x;
        pos[1] = objfg->y;
        pos[2] = objfg->z;
        pos[3] = 0.0f;
        sgBoneConstruct(&wk->bone);
        sgBoneSetLocalTrans(&wk->bone, pos);
        wk->emmodel.parent_bone = &wk->bone;
        if (EVENT_FLAG_CHECK(EVENT_JASPER_OVER)) obj->step = FR20_DOOR_STEP_SOUND;
        wk->se_slot = -1;
    }
    return 1;
}

// XBOX 0x000e2700 PC 0x004df640
int ev_forest0_fr20_098_exec(sfObj *obj)
{
    _DoorWork *wk = (_DoorWork *)obj->work_pt0;
    sgVec4 pos_a = { 1188.0f, -220.0f, -125.0f };
    sgVec4 r;

    switch (obj->step) {
    case FR20_DOOR_STEP_LOCKED:
        if (EVENT_FLAG_CHECK(EVENT_JASPER_OVER)) {
            obj->step++;
            DoorSeCallKeyUnLock(SCENE_FR20_HOUSE, FR20_DOOR);
            DoorSeCallOpen(SCENE_FR20_HOUSE, FR20_DOOR);
        }
        break;
    case FR20_DOOR_STEP_SOUND:
        wk->se_slot = sfSePosCallEx(SE_DOOR, 1.0f, pos_a, 0, 0, 4000.0f, 1);
        obj->step++;
        break;
    case FR20_DOOR_STEP_OPEN:
        if (EVENT_FLAG_CHECK(EVENT_JASPER_OVER)) {
            sgVec4 jas_pos = { 1015.0f, -360.0f, 333.0f };
            sgQuatFromAxisAngle(r, sg_vector_unit_y, 0.25f);
            sgBoneSetLocalRot(&wk->bone, r);
            SmokeRising_FromSpaceDoor(jas_pos, jas_pos, -650.0f);
            EVENT_FLAG_ON(EVENT_FR20_DOOR_OPEN);                 /* no text "it's locked" any more (ev_forest0_fr20_098_msg) */
            obj->step++;
        }
    /* fall through */
    case FR20_DOOR_STEP_DONE:
        sfSePosChangeEx(SE_DOOR, 1.0f, pos_a, 0, 0, 4000.0f, wk->se_slot);
        break;
    }
    return 1;
}

int ev_forest0_fr20_098_draw(sfObj *obj)
{
    if (obj->work_pt0) sgEMRenderDraw(&((_DoorWork *)obj->work_pt0)->emmodel);
    return 1;
}

// XBOX 0x000e28a0 PC 0x004df7c0
int ev_forest0_fr20_098_end(sfObj *obj)
{
    _DoorWork *wk = (_DoorWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    if (wk->se_slot != -1) sfSeStop(SE_DOOR, wk->se_slot);
    return 1;
}

/* ---- the medal in its place in scene 22. dmy[8] of its data (IF_FLAG in the scene's table) is the event flag that must be set for it to be seen;
   0: none */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    float rot_y;                                /* 90 not used */
} _MedalWork;                                   /* 0xa0 bytes */

// XBOX 0x000e28e0 PC 0x004df800
int ev_forest0_fr22_medal_init(sfObj *obj)
{
    _MedalWork *wk;
    GameObjFigureData *objfg;
    sgVec4 pos, r;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_MedalWork));
    wk = (_MedalWork *)obj->work_pt0;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR22, 6)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR22, 5)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FRGB, 0)));
        objfg = GameObjGetWorkFigure(obj);
        pos[0] = objfg->x;
        pos[1] = objfg->y;
        pos[2] = objfg->z;
        pos[3] = 0.0f;
        sgBoneConstruct(&wk->bone);
        sgQuatFromAxisAngle(r, sg_vector_unit_y, objfg->rot);
        sgBoneSetLocalRot(&wk->bone, r);
        sgBoneSetLocalTrans(&wk->bone, pos);
        wk->emmodel.parent_bone = &wk->bone;
    }
    return 1;
}

int ev_forest0_fr22_medal_exec(sfObj *obj) { return 1; }

// XBOX 0x000e29c0 PC 0x004df8e0
int ev_forest0_fr22_medal_draw(sfObj *obj)
{
    GameObjEventData *objfg = GameObjGetWorkEvent(obj);
    if (objfg->dmy[OBJ_DMY_FLAG_CHECK].si == 0 || EVENT_FLAG_CHECK(objfg->dmy[OBJ_DMY_FLAG_CHECK].si)) {
        if (obj->work_pt0) sgEMRenderDraw(&((_MedalWork *)obj->work_pt0)->emmodel);
    }
    return 1;
}

int ev_forest0_fr22_medal_end(sfObj *obj)
{
    _MedalWork *wk = (_MedalWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* ---- the thing that falls from above in scene 7, and the picture shakes. EVENT_FOREST_THING_FALLEN: it has fallen */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    sgVec4 pos;                                 /* 90 */
    int hitpoly;                                /* a0 not used; four floats in the prototype */
    float rate_thing;                           /* a4 how fast it falls: units in a second */
    float wait;                                 /* a8 how long it has lain there: seconds */
    int maphit_id;                              /* ac not used */
    int slot;                                   /* b0 the sound */
} _fr07_ThingWork;                              /* 0xc0 bytes */
#define QUAKE_TIME 0.45f                        /* so long the picture shakes */
#define SE_THING_DOWN 50100                     /* it hits the ground */
#define THING_STEP_WAIT 0                       /* sfObj.step: it hangs above, or lies there since an earlier visit */
#define THING_STEP_START 1                      /* set by ev_forest0_fr07_thing_fall_start: it falls, faster and faster */
#define THING_STEP_FALL 2
#define THING_STEP_QUAKE 3                      /* it is down; the picture shakes for QUAKE_TIME (at the end of the function) */
#define THING_STEP_DOWN 4
static sfObj *g_thingobj;

// XBOX 0x000e2a10 PC 0x004df930
int ev_forest0_fr07_thing_fall_init(sfObj *obj)
{
    _fr07_ThingWork *wk;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_fr07_ThingWork));
    wk = (_fr07_ThingWork *)obj->work_pt0;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR07, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_FR07, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(ARC(FILE_HSGB, 0)));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
    }
    return 1;
}

// XBOX 0x000e2a80 PC 0x004df9a0
int ev_forest0_fr07_thing_fall_start(sfObj *obj)
{
    if (g_thingobj) g_thingobj->step = THING_STEP_START;
    return 1;
}

// XBOX 0x000e2aa0 PC 0x004df9c0
int ev_forest0_fr07_thing_fall_exec(sfObj *obj)
{
    static sgVec4 postbl[2] = { { 1256.3906f, -605.65f, 2019.1028f, 0.0f }, { 1256.3906f, 150.75f, 2019.1028f, 0.0f } };
    _fr07_ThingWork *wk = (_fr07_ThingWork *)obj->work_pt0;
    float swing_v;

    switch (obj->step) {
    case THING_STEP_WAIT:
        g_thingobj = obj;
        sgVectorCopy(wk->pos, postbl[0]);
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        wk->wait = 0.0f;
        if (EVENT_FLAG_CHECK(EVENT_FOREST_THING_FALLEN)) {
            EVENT_FLAG_ON(EVENT_FOREST_THING_FALLEN);
            obj->step = THING_STEP_DOWN;
            wk->pos[1] = postbl[1][1];
            sgBoneSetLocalTrans(&wk->bone, wk->pos);
        }
        break;
    case THING_STEP_START:
        EVENT_FLAG_ON(EVENT_FOREST_THING_FALLEN);
        wk->rate_thing = 0.0f;
        wk->wait = 0.0f;
        obj->step++;
        wk->rate_thing = 2222.2f;
    /* fall through */
    case THING_STEP_FALL:
        wk->rate_thing += 1960.0f * sfSysEnvSPF();
        wk->pos[1] += wk->rate_thing * sfSysEnvSPF();
        if (wk->pos[1] > postbl[1][1]) {
            wk->pos[1] = postbl[1][1];
            wk->slot = sfSePosCallEx(SE_THING_DOWN, 1.0f, wk->pos, 0, 0, 4000.0f, 1);
            obj->step++;
        }
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    case THING_STEP_QUAKE:
        wk->wait += sfSysEnvSPF();
        if (wk->wait < QUAKE_TIME) break;
        obj->step++;
    /* fall through */
    case THING_STEP_DOWN:
        wk->pos[1] = postbl[1][1];
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    }
    if (obj->step == THING_STEP_DOWN) return 1;
    if (obj->step == THING_STEP_QUAKE) {
        static int bQuake;
        sgVec4 pos, campos, v0;
        bQuake = !bQuake;
        swing_v = bQuake ? -1.0f : 1.0f;
        CameraEngine_GetCameraPosition(campos);
        CameraEngine_GetViewVector(v0);
        sgVectorAdd(pos, v0, campos);
        pos[1] += (QUAKE_TIME - wk->wait) * swing_v * 0.15f;
        CameraEngine_SetWatchPosition(pos, 0);
        CameraEngine_SetRollAngle((QUAKE_TIME - wk->wait) * swing_v * 0.08f, 0);
    }
    return 1;
}

int ev_forest0_fr07_thing_fall_draw(sfObj *obj)
{
    if (obj->work_pt0) sgEMRenderDraw(&((_fr07_ThingWork *)obj->work_pt0)->emmodel);
    return 1;
}

int ev_forest0_fr07_thing_fall_end(sfObj *obj)
{
    _fr07_ThingWork *wk = (_fr07_ThingWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* ---- the child: in scene 19 until event 23, and in the second half of the game in scene 16 until demo 047 */

// XBOX 0x000e2d20 PC 0x004dfc40
int ev_forest0_fr_child_init(sfObj *obj)
{
    _evBgCharData dat = { DEMO_FILE_CHILD, ARC(FILE_CHIK, 1), ARC(FILE_CHIK, 2), ARC(FILE_FRCHI, 0) };
    ev_cmn_bg_char_init(obj, &dat);
    return 1;
}

// XBOX 0x000e2d60 PC 0x004dfc80
int ev_forest0_fr_child_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) ev_cmn_bg_char_DispSwitch(obj, !EVENT_FLAG_CHECK(EVENT_FR16_DEMO_OVER));
    else ev_cmn_bg_char_DispSwitch(obj, !EVENT_FLAG_CHECK(EVENT_FR19_DEMO_OVER));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_forest0_fr_child_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_forest0_fr_child_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* ---- 095b: Henry touches door 14 of scene 13 while EVENT_FOREST_LOOP is set, and comes through door 13 into scene 13 again. As long as the flag is
   set the picture swims there. It is set while he carries the rusty bloody key (GameForestSceneExec). */

#define FR13_DOOR_BACK 13                       /* the door he comes through */
#define LOOP_STEP_CLEAR 0                       /* sfObj.step of the effect: as always, or ... */
#define LOOP_STEP_SWIMS 1                       /* ... the picture swims */

// XBOX 0x000e2db0 PC 0x004dfcd0
static int ev_forest0_fr17_095b_end(sfObj *obj)
{
    sfFilterAutoFadeSetCurrent(0x80);
    gamew.player_touch_door_no = FR13_DOOR_BACK;
    GameSetNextSceneDoor(SCENE_FR13_LOOP, FR13_DOOR_BACK);
    DoorSeCallOpenInstantly(DOOR_MAT_KOSHI);
    DoorSeCallCloseReserve(DOOR_MAT_KOSHI);
    return 1;
}

static int ev_forest0_fr17_095b_exec(sfObj *obj) { return 1; }
_EventDriver ev_forest0_fr17_095b = { 3161, 0, 0, ev_forest0_fr17_095b_exec, 0, ev_forest0_fr17_095b_end };

// XBOX 0x000e2df0 PC 0x004dfd10
int ev_forest0_fr13_095b_efc_exec(sfObj *obj)
{
    switch (obj->step) {
    case LOOP_STEP_CLEAR:
        if (EVENT_FLAG_CHECK(EVENT_FOREST_LOOP)) {
            GameFilterNoiseInit();
            obj->step = LOOP_STEP_SWIMS;
        }
        break;
    case LOOP_STEP_SWIMS:
        if (!EVENT_FLAG_CHECK(EVENT_FOREST_LOOP)) {
            GameFilterNoiseInit();
            obj->step = LOOP_STEP_CLEAR;
        }
        break;
    }
    return 1;
}

// XBOX 0x000e2e40 PC 0x004dfd60
int ev_forest0_fr13_095b_efc_draw(sfObj *obj)
{
    switch (obj->step) {
    case LOOP_STEP_SWIMS:
        sceGsSyncPath(0, 0);
        sfFilterBlurBL(5, 50);
        sceGsSyncPath(0, 0);
        sfFilterBlur(64);
        sceGsSyncPath(0, 0);
        GameFilterNoiseSetTarget(50, 42, 32, 0, 0);     /* XBOX: the PC program has 32, 32, 32 */
        break;
    }
    return 1;
}

/* ---- scene 23: the wheelchair, the doll, and the doll's parts. Until demo 2269 the body lies in the chair, and what Henry has brought of
   the other parts. After it (EVENT_WHEELCHAIR_DOLL) they are gone, the chair stands elsewhere, and the doll, which has fallen off it, is seen. */

// XBOX 0x000e2ea0 PC 0x004dfdc0
int ev_forest0_fr_wheelchair_init(sfObj *obj)
{
    _evBgCharData dat = { ARC(FILE_WHPK, 0), ARC(FILE_WHPK, 1), ARC(FILE_WHPK, 2), 0 };
    ev_cmn_bg_char_init(obj, &dat);
    return 1;
}

// XBOX 0x000e2ee0 PC 0x004dfe00
int ev_forest0_fr_wheelchair_exec(sfObj *obj)
{
    sgVec4 pos[2] = { { 3355.164f, -164.294f, 1494.488f }, { 3232.5742f, -84.848f, 910.416f } };

    if (EVENT_FLAG_CHECK(EVENT_WHEELCHAIR_DOLL)) {
        ev_cmn_bg_char_SetAnim(obj, ARC(FILE_FR23, 12));
        ev_cmn_bg_char_SetPos(obj, pos[1]);
    } else {
        ev_cmn_bg_char_SetAnim(obj, 0);
        ev_cmn_bg_char_SetPos(obj, pos[0]);
    }
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_forest0_fr_wheelchair_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_forest0_fr_wheelchair_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

// XBOX 0x000e2f90 PC 0x004dfe90
int ev_forest0_fr_dool_init(sfObj *obj)
{
    sgVec4 pos = { 3276.1133f, 176.314f, 602.2859f };
    _evBgCharData dat = { ARC(FILE_PRIK, 0), ARC(FILE_PRIK, 1), ARC(FILE_PRIK, 2), ARC(FILE_FR23, 11) };
    ev_cmn_bg_char_init(obj, &dat);
    ev_cmn_bg_char_SetPos(obj, pos);
    return 1;
}

// XBOX 0x000e3010 PC 0x004dff00
int ev_forest0_fr_dool_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_CHECK(EVENT_WHEELCHAIR_DOLL) != 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_forest0_fr_dool_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_forest0_fr_dool_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

typedef struct {
    _evBgCharData objdat;                       /* 00 */
    int flag;                                   /* 10 the event flag from which on it is there; 0: always */
} DoolPartData;                                 /* 0x14 bytes */
static DoolPartData dool_data[6] = {            /* by obj->kind: the body, then head, arms and legs */
    { { ARC(FILE_FR23, 7), ARC(FILE_FR23, 15), 0, 0 }, 0 }, { { ARC(FILE_FR23, 10), ARC(FILE_FR23, 18), 0, 0 }, EVENT_DOLLS_HEAD_LAID },
    { { ARC(FILE_FR23, 6), ARC(FILE_FR23, 14), 0, 0 }, EVENT_DOLLS_RIGHT_ARM_LAID },
    { { ARC(FILE_FR23, 5), ARC(FILE_FR23, 13), 0, 0 }, EVENT_DOLLS_LEFT_ARM_LAID },
    { { ARC(FILE_FR23, 9), ARC(FILE_FR23, 17), 0, 0 }, EVENT_DOLLS_RIGHT_LEG_LAID },
    { { ARC(FILE_FR23, 8), ARC(FILE_FR23, 16), 0, 0 }, EVENT_DOLLS_LEFT_LEG_LAID }
};

// XBOX 0x000e3040 PC 0x004dff30
int ev_forest0_fr_doolparts_init(sfObj *obj)
{
    ev_cmn_bg_char_init(obj, &dool_data[obj->kind].objdat);
    return 1;
}

// XBOX 0x000e3070 PC 0x004dff60
int ev_forest0_fr_doolparts_draw(sfObj *obj)
{
    DoolPartData *dt = &dool_data[obj->kind];

    if (EVENT_FLAG_CHECK(EVENT_WHEELCHAIR_DOLL)) {
        ev_cmn_bg_char_DispSwitch(obj, 0);
        return 1;
    }
    if (dt->flag) ev_cmn_bg_char_DispSwitch(obj, EVENT_FLAG_CHECK(dt->flag) != 0);
    else ev_cmn_bg_char_DispSwitch(obj, 1);
    ev_cmn_bg_char_draw(obj);
    return 1;
}

/* ---- Jasper in scene 20: he walks from place to place and stops for a while; at event 027 he speaks. All is over
   with EVENT_JASPER_OVER */

typedef struct {
    int old_root;                               /* 00 the place he comes from: a line of root_data ("root": route) */
    int now_root;                               /* 04 */
    int next_root;                              /* 08 */
    int stat;                                   /* 0c what he goes back to when he has spoken: JAS_STAT_... */
    int counter;                                /* 10 how long he still waits */
    sgVec4 pos;                                 /* 14 his way in one frame */
    float rot;                                  /* 24 the way he faces */
    float crot;                                 /* 28 how far he had to turn when he set off */
    int f_foot_se_ok;                           /* 2c 1: the sound of this step was made */
} WalkJasperWork;                               /* 0x30 bytes */
enum {                                          /* obj->step: places in jas_func */
    JAS_WAIT_INIT, JAS_WAIT, JAS_WALK_INIT, JAS_WALK_ROTATE, JAS_WALK, JAS_TALK_INIT, JAS_TALK_STREAM_READY, JAS_TALK, JAS_TALK_END, JAS_FINISH
};
#define JAS_STAT_WAIT 0
#define JAS_STAT_WALK 1
typedef struct {                                /* a place to which he walks */
    sgVec4 pos;                                 /* 00 */
    int root[4];                                /* 10 where he may go from here */
} WalkJasperRoot;                               /* 0x20 bytes */
static WalkJasperRoot root_data[8] = {
    { { 152.075f, 0.0f, 866.651f, 0.0f }, { 1, 1, 2, 2 } }, { { 9.858f, 0.0f, 155.154f, 0.0f }, { 0, 2, 3, 3 } },
    { { 570.858f, 0.0f, 286.85f, 0.0f }, { 0, 1, 5, 6 } }, { { 208.353f, 0.0f, -373.794f, 0.0f }, { 1, 4, 5, 6 } },
    { { -575.961f, 0.0f, -566.544f, 0.0f }, { 2, 3, 5, 6 } }, { { -726.834f, 0.0f, 99.719f, 0.0f }, { 2, 3, 4, 6 } },
    { { -203.898f, 0.0f, -311.049f, 0.0f }, { 2, 3, 4, 5 } }, { { -889.998f, 0.0f, -137.39f, 0.0f }, { 2, 3, 4, 5 } }
};
#define JAS_ANIME_WAIT ARC(FILE_FR20, 7)
#define JAS_ANIME_TALK ARC(FILE_FR20, 8)
#define JAS_ANIME_WALK ARC(FILE_FR20, 9)
#define VOICE_027 0x7606                        /* the stream */
#define SE_FOOTSTEP 40016
static unsigned char jasper_touch_memo;         /* 1: Henry has read the memo: Jasper is silent */
static sfObj *jasper_evchar_obj;                /* he himself */
static sfObj *jasper_evhit_obj;                 /* the place of event 027, which goes with him */

// XBOX 0x000e3110 PC 0x004e0000
int ev_forest0_fr20_walk_jasper_init(sfObj *obj)
{
    WalkJasperWork *wk;
    sgVec4 pos;
    GameObjFigureData *objfg;
    _evBgCharData dat = { ARC(FILE_GEIK, 0), ARC(FILE_GEIK, 1), ARC(FILE_GEIK, 2), JAS_ANIME_WAIT };

    ev_cmn_bg_char_init(obj, &dat);
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(WalkJasperWork));
    wk = (WalkJasperWork *)obj->work_pt0;
    wk->next_root = 0;
    wk->now_root = 7;
    wk->old_root = 7;
    sgVectorCopy(pos, root_data[7].pos);
    ev_cmn_bg_char_SetPos(obj, pos);
    objfg = GameObjGetWorkFigure(obj);
    objfg->x = pos[0];
    objfg->y = pos[1];
    objfg->z = pos[2];
    jasper_evchar_obj = obj;
    jasper_touch_memo = 0;
    return 1;
}

/* the place of the event goes with him */
static int ev_forest0_fr20_walk_jasper_moveevhit(sfObj *obj)
{
    GameObjTEventData *objte;
    GameObjFigureData *objfg;
    _ObjHitData *hitdt;

    objfg = GameObjGetWorkFigure(obj);
    objte = (GameObjTEventData *)GameObjGetWorkEvent(jasper_evhit_obj);
    hitdt = (_ObjHitData *)jasper_evhit_obj->objhit_work;
    if (hitdt) {
        hitdt->pos[0] = objte->x = objfg->x;
        hitdt->pos[1] = objte->y = objfg->y;
        hitdt->pos[2] = objte->z = objfg->z;
    }
    return 1;
}

/* The steps. One that returns 0 is followed by the next function of jas_func in the same frame; 1 ends the frame. */
// XBOX 0x000e31c0 PC 0x004e00d0
static int jas_wait_init(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;

    wk->stat = JAS_STAT_WAIT;
    ev_cmn_bg_char_SetAnimDelay(obj, JAS_ANIME_WAIT, 0.6f);
    wk->counter = (int)(150.0f * (sgMathRandF() + 1.0f));       /* 5 to 10 seconds */
    obj->step = JAS_WAIT;
    return 0;
}

// XBOX 0x000e3210 PC 0x004e0120
static int jas_wait(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;
    if (wk->counter-- < 0) obj->step = JAS_WALK_INIT;
    return 1;
}

/* He goes to any of the places that root_data gives for this one, but not back to the one he comes from. */
// XBOX 0x000e3240 PC 0x004e0150
static int jas_walk_init(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;
    sgVec4 pos;
    GameObjFigureData *objfg;
    int next_root;
    float *way;

    wk->stat = JAS_STAT_WALK;
    ev_cmn_bg_char_SetAnimDelay(obj, JAS_ANIME_WALK, 0.5f);
    objfg = GameObjGetWorkFigure(obj);
    pos[0] = objfg->x;
    pos[1] = objfg->y;
    pos[2] = objfg->z;
    pos[3] = 0.0f;
    do {
        next_root = root_data[wk->next_root].root[sgMathRandI() % 4];
    } while (next_root == wk->old_root);
    wk->next_root = next_root;
    sgVectorSub(pos, root_data[next_root].pos, pos);
    sgVectorNormalize(pos, pos);
    /* MATCH: through a pointer. Certain: the Xbox program reads the z of the step through the register that holds the address handed to
       sgVectorScale ([edi + 8]); with wk->pos written out each time ours reads it from wk ([esi + 0x1c], 2 bytes). The prototype's list of
       locals has no such pointer. */
    way = wk->pos;
    sgVectorScale(way, pos, 2.5f);
    wk->crot = sgMathAngleRegulateF(sgMathAtan2F(way[0], way[2]) - wk->rot);
    wk->f_foot_se_ok = 0;
    obj->step = JAS_WALK_ROTATE;
    return 0;
}

/* he walks already, but still turns */
// XBOX 0x000e3360 PC 0x004e02a0
static int jas_walk_rotate(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;
    sgVec4 r;

    wk->rot += wk->crot * 0.05f;
    sgQuatFromAxisAngle(r, sg_vector_unit_y, wk->rot);
    ev_cmn_bg_char_SetRot(obj, r);
    if (sgMathAbsF(sgMathAngleRegulateF(sgMathAtan2F(wk->pos[0], wk->pos[2]) - wk->rot)) < 0.05f) {
        wk->rot = sgMathAtan2F(wk->pos[0], wk->pos[2]);
        sgQuatFromAxisAngle(r, sg_vector_unit_y, wk->rot);
        ev_cmn_bg_char_SetRot(obj, r);
        obj->step = JAS_WALK;
    }
    return 0;
}

// XBOX 0x000e3480 PC 0x004e0390
static int jas_walk(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;
    sgVec4 pos;
    GameObjFigureData *objfg = GameObjGetWorkFigure(obj);
    float fr;

    pos[0] = objfg->x;
    pos[1] = objfg->y;
    pos[2] = objfg->z;
    pos[3] = 0.0f;
    sgVectorAdd(pos, pos, wk->pos);
    ev_cmn_bg_char_SetPos(obj, pos);
    objfg->x = pos[0];
    objfg->y = pos[1];
    objfg->z = pos[2];
    sgVectorSub(pos, root_data[wk->next_root].pos, pos);
    if (sgVectorLength(pos) < 1.25f) {          /* he is there */
        sgVectorCopy(pos, root_data[wk->next_root].pos);
        ev_cmn_bg_char_SetPos(obj, pos);
        objfg->x = pos[0];
        objfg->y = pos[1];
        objfg->z = pos[2];
        wk->old_root = wk->now_root;
        wk->now_root = wk->next_root;
        obj->step = JAS_WAIT_INIT;
    }
    if (!wk->f_foot_se_ok) {                    /* the two frames of the animation in which a foot comes down */
        fr = ev_cmn_bg_char_GetAnimFrame(obj);
        if (fr >= 16.0f && fr < 17.25f) wk->f_foot_se_ok = 1;
        if (fr >= 48.0f && fr < 49.25f) wk->f_foot_se_ok = 1;
        if (wk->f_foot_se_ok) sfSePosCallEx(SE_FOOTSTEP, 1.0f, pos, 0, 0, 4000.0f, 1);
    } else {
        wk->f_foot_se_ok = 0;
    }
    return 1;
}

/* "I...I...I w-w-wonder what they did here...?" */
static _SubtitleMessageData ev_027_mes[] = { { MES_PACK_FOREST, 49, 4.0f }, { -2, -1, 0.0f } };

// XBOX 0x000e3630 PC 0x004e0560
static int jas_talk_init(sfObj *obj)
{
    StreamReady(VOICE_027, SD_TRACK_AUTO);
    PlayableSubtitleHandlerInit();
    PlayableSubtitleMessageDataInit(ev_027_mes);
    ev_cmn_bg_char_SetAnimDelay(obj, JAS_ANIME_TALK, 0.5f);
    obj->step = JAS_TALK_STREAM_READY;
    return 0;
}

// XBOX 0x000e3670 PC 0x004e05a0
static int jas_talk_stream_ready(sfObj *obj)
{
    if (!StreamReadyOK()) return 1;
    obj->step = JAS_TALK;
    return 0;
}

// XBOX 0x000e3690 PC 0x004e05c0
void walk_jasper_touch_memo(void) { jasper_touch_memo = 1; }

/* he speaks to the end; from the moment Henry reads the memo he says nothing and stays in this step until EVENT_JASPER_OVER */
// XBOX 0x000e36a0 PC 0x004e05d0
static int jas_talk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_JASPER_OVER) && !jasper_touch_memo) {
        StreamPlay();
        if (PlayableSubtitleCall()) {
            if (StreamIsPlayEnd(VOICE_027)) {
                PlayableSubtitleEnd();
                obj->step = JAS_TALK_END;
                return 0;
            }
        }
    }
    return 1;
}

// XBOX 0x000e36f0 PC 0x004e0620
static int jas_talk_end(sfObj *obj)
{
    WalkJasperWork *wk = (WalkJasperWork *)obj->work_pt0;

    if (wk->stat == JAS_STAT_WALK) {
        ev_cmn_bg_char_SetAnimDelay(obj, JAS_ANIME_WALK, 0.5f);
        obj->step = JAS_WALK;
    } else {
        ev_cmn_bg_char_SetAnimDelay(obj, JAS_ANIME_WAIT, 0.6f);
        obj->step = JAS_WAIT;
    }
    return 1;
}

static int jas_finish(sfObj *obj) { return 1; }

static int (*jas_func[10])(sfObj *) = {
    jas_wait_init, jas_wait, jas_walk_init, jas_walk_rotate, jas_walk, jas_talk_init, jas_talk_stream_ready, jas_talk, jas_talk_end, jas_finish
};

/* Runs his steps, and lets the place of event 027 go with him. At EVENT_JASPER_OVER he disappears. Henry cannot walk through him: nearer than 60 cm
   Henry is pushed away. */
// XBOX 0x000e3750 PC 0x004e0680
int ev_forest0_fr20_walk_jasper_exec(sfObj *obj)
{
    sgVec4 v, pl_dir;
    float r;
    sgVec4 pos;
    GameObjFigureData *objfg;
    PlayerExtInfo *info;
    int step;

    step = obj->step;
    objfg = GameObjGetWorkFigure(obj);
    while (!jas_func[step](obj)) step++;
    ev_forest0_fr20_walk_jasper_moveevhit(obj);
    pos[0] = objfg->x;
    pos[1] = objfg->y;
    pos[2] = objfg->z;
    pos[3] = 0.0f;
    if (EVENT_FLAG_CHECK(EVENT_JASPER_OVER)) {
        ev_cmn_bg_char_DispSwitch(obj, 0);
        obj->step = JAS_FINISH;
        return 1;
    }
    info = &player_ext_info[PLAYER_HENRY];
    sgVector3Sub(v, info->pos, pos);
    r = sgVector3Length(v);
    sgVector3NormalizeLen(pl_dir, v);
    r = METER(0.6f) - r;
    if (r > 0.0f) {
        r *= 1.9f;
        sgVector3Scale(v, pl_dir, r);
        PlayerUIMoveByPush(v);
    }
    return ev_cmn_bg_char_exec(obj);
}

// XBOX 0x000e38c0 PC 0x004e0810
void ev_forest0_fr20_walk_jasper_evhit_init(sfObj *obj)
{
    jasper_evhit_obj = obj;
    EventHitConstruct(obj);
}

// XBOX 0x000e38e0 PC 0x004e0830
static int ev_forest0_027_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_JASPER_OVER)) return 0;
    return jasper_evchar_obj->step < JAS_TALK_INIT;
}

// XBOX 0x000e3900 PC 0x004e0850
static int ev_forest0_027_exec(sfObj *obj)
{
    jasper_evchar_obj->step = JAS_TALK_INIT;
    return 1;
}
_EventDriver ev_forest0_027 = { 27, ev_forest0_027_trgchk, 0, ev_forest0_027_exec };

/* ---- the light and the flame of a candle. The shadows come from a second light, one half meter above */

// XBOX 0x000e3920 PC 0x004e0870
int ev_forest0_CandleLight_init(sfObj *obj)
{
    sgLight *wk;
    unsigned int *wk_id;
    int shadow_id;
    sgVec4 pos;
    sgVec4 color = { 0.89f, 0.67f, 0.542f, 1.0f };
    sgVec4 shadow_pos;
    GameObjFigureData *objfg;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sgLight));
    obj->work_pt1 = sfObjWorkAllocateAlign16(obj, 4);
    wk = (sgLight *)obj->work_pt0;
    wk_id = (unsigned int *)obj->work_pt1;
    sgLightConstruct(wk);
    sgLightSetSpecularOff(wk);
    sgLightSetType(wk, SG_LIGHT_POINT);
    sgLightSetColor(wk, color);
    sgLightSetFalloff(wk, 200.0f, 1000.0f);
    objfg = GameObjGetWorkFigure(obj);
    pos[0] = objfg->x;
    pos[1] = objfg->y;
    pos[2] = objfg->z;
    pos[3] = 0.0f;
    sgLightSetPosition(wk, pos);
    *wk_id = sfLightAdd(wk);
    sfLightActivateForBg(*wk_id);
    color[0] = 0.1875f;
    sgLightSetColor(wk, color);
    sgVector3Copy(shadow_pos, pos);
    shadow_pos[1] -= METER(0.5f);
    sgLightSetPosition(wk, shadow_pos);
    sgLightSetFalloff(wk, 200.0f, 600.0f);
    shadow_id = sfLightAddForShadow(wk);
    sfLightSetShadowLength(shadow_id, 3000.0f);
    CandlestickFire_Generate(obj->kind, pos, 200.0f, 40.0f, 0);
    return 1;
}

/* the lid in scene 3; only its init is special */
// XBOX 0x000e3aa0 PC 0x004e09c0
int ev_forest0_fr03_futa_init(sfObj *obj)
{
    _evCmnBgObjData dat = { ARC(FILE_FR03, 5), ARC(FILE_FR03, 6), ARC(FILE_FRGB, 0) };
    return ev_cmn_bg_obj_init(obj, &dat);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
