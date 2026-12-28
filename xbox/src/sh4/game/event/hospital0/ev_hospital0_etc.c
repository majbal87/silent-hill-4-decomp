/* sh4/game/event/hospital0/ev_hospital0_etc.c: what moves or changes in the hospital world: Eileen before she comes along, the huge head of
   scene 20, a ceiling with spikes, a cage, sliding doors, things that hang on chains and swing, a lift's door.

   Most of it is functions for FIGURE objects: each thing has an init, exec, draw and end, and scene_obj_data_hospital.c says in which scene it
   stands. What a thing needs lies behind sfObj.work_pt0. Beside the thing it belongs to stand a few events, such as the cage's door.
   HOSPITAL_FILE(0x146 + n, ...) is a file of scene n. */
#include "ev_hospital0.h"
#include "sf_geometry.h"
#include "sf_collision.h"
#include "sg_renderer.h"
#include "sg_terender.h"
#include "sf_filter.h"
#include "sys_storage.h"
#include "game_demo.h"
#include "game_misc.h"
#include "game_misc_map.h"
#include "sys_storage_mc.h"


/* ---------------------------------------------------------------- Eileen */

/* Eileen herself in scene 10, before she comes with Henry: her own model, one for each of her dresses. Of the two parts that change, the one for
   empty hands is shown (eileen.c). Why the developers call this "medal" is not known. */
// XBOX 0x000e5c90 PC 0x004e2c80
int ev_hospital0_eil_medal_init(sfObj *obj)
{
    sfCharacter *chara;

    if (McGetEileenDress()) {
        _evBgCharData dat = { HOSPITAL_FILE(0x59, 1), HOSPITAL_FILE(0x59, 0), HOSPITAL_FILE(0x59, 2), HOSPITAL_FILE(0x150, 5) };
        ev_cmn_bg_char_init(obj, &dat);
    } else {
        _evBgCharData dat = { HOSPITAL_FILE(0x58, 1), HOSPITAL_FILE(0x58, 0), HOSPITAL_FILE(0x58, 2), HOSPITAL_FILE(0x150, 5) };
        ev_cmn_bg_char_init(obj, &dat);
    }
    chara = ev_cmn_bg_char_GetInst(obj);
    sgTEModelSetPartUnHide(&chara->model_work, EIL_PART_NO_WEAPON);
    sgTEModelSetPartHide(&chara->model_work, EIL_PART_WEAPON);
    return 1;
}

/* After event 44 she is gone from here: from then on she is the companion of eileen.c. */
// XBOX 0x000e5d20 PC 0x004e2d10
int ev_hospital0_eil_medal_exec(sfObj *obj)
{
    ev_cmn_bg_char_DispSwitch(obj, !EVENT_FLAG_CHECK(EVENT_WHEELS_GONE));
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_hospital0_eil_medal_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_hospital0_eil_medal_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- the huge head of scene 20: two objects for the eyes, one for the hair */

/* One eye. It is drawn twice, the second time a little larger, half transparent and one frame behind in its turning. */
typedef struct {
    sfCharacter chara;                          /* 000 */
    sfCharacter chara_a;                        /* 0f0 the second one ("a" for alpha, probably) */
    sgVec4 p;                                   /* 1e0 not used */
    sgVec4 qrot;                                /* 1f0 how chara is turned; chara_a gets it a frame later */
} _EilWork;                                     /* 0x200 bytes */

// XBOX 0x000e5d50 PC 0x004e2d40
int ev_hospital0_eil_eye_init(sfObj *obj)
{
    sgVec4 pos;
    GameObjFigureData *objfg;
    _EilWork *wk;

    objfg = GameObjGetWorkFigure(obj);
    wk = (_EilWork *)sfObjWorkAllocateAlign16(obj, sizeof(_EilWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 7)), sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 5)));
        sfCharacterConstruct(&wk->chara_a, sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 7)), sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 5)));
        pos[0] = objfg->x;
        pos[1] = objfg->y;
        pos[2] = objfg->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->chara, pos);
        sfCharacterSetTrans(&wk->chara_a, pos);
        {
            sgVec4 scale = { 1.1f, 1.1f, 1.1f, 0.0f };
            sgBoneSetLocalScale(sfCharacterBone(&wk->chara_a, 0), scale);
        }
    }
    return 1;
}

/* XBOX: no place of its own (PC 0x004e2e40): the Xbox program has its instructions inside ev_hospital0_eil_eye_draw, the only caller. */
static void ev_hospital0_eil_eye_set_transparency(sfObj *obj)
{
    int a;
    a = ftoi(128.0f * 0.5f);
    sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
}

static void ev_hospital0_eil_eye_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

/* The eye looks at the player, at a point 0.8 m above his feet, and trembles: in one frame of four, at random, more than in the others. */
// XBOX 0x000e5e60 PC 0x004e2eb0
int ev_hospital0_eil_eye_exec(sfObj *obj)
{
    sgVec4 pos_d;
    sgVec4 rot;
    sgVec4 pos;
    _EilWork *wk = (_EilWork *)obj->work_pt0;       /* MATCH: in front of rand_base, which then takes the parameter's place on the stack */
    float rand_base = 0.2f;
    GameObjFigureData *objfg;
    float a;

    objfg = GameObjGetWorkFigure(obj);
    pos[0] = objfg->x;
    pos[1] = objfg->y;
    pos[2] = objfg->z;
    PlayerGetPos(pos_d, PLAYER_HENRY);
    pos_d[1] -= METER(0.825f);
    pos_d[0] = -(pos_d[0] - pos[0]);
    pos_d[1] = pos_d[1] - pos[1];
    pos_d[2] = pos_d[2] - pos[2];
    if (sgMathRandI() % 4 == 0) rand_base = sgMathRandF() * 0.6f + 0.2f;
    sfCharacterSetRot(&wk->chara_a, wk->qrot);
    a = sgMathAtan2F(pos_d[2], pos_d[0]);
    rot[1] = sgMathRandF() * rand_base - rand_base * 0.5f + a;
    rot[0] = 0.0f;
    a = sgMathAtan2F(-pos_d[1], pos_d[0]);
    rot[2] = sgMathRandF() * rand_base - rand_base * 0.5f + a;
    rot[3] = 0.0f;
    sgQuatFromEulerZXY(wk->qrot, rot);
    sfCharacterSetRot(&wk->chara, wk->qrot);
    return 1;
}

// XBOX 0x000e5fd0 PC 0x004e3000
int ev_hospital0_eil_eye_draw(sfObj *obj)
{
    _EilWork *wk;

    wk = (_EilWork *)obj->work_pt0;
    sfCharacterDraw(&wk->chara);
    ev_hospital0_eil_eye_set_transparency(obj);
    sfCharacterDraw(&wk->chara_a);
    ev_hospital0_eil_eye_reset_transparency(obj);
    return 1;
}

// XBOX 0x000e6040 PC 0x004e3040
int ev_hospital0_eil_eye_end(sfObj *obj)
{
    _EilWork *wk;
    wk = (_EilWork *)obj->work_pt0;
    sfCharacterDestruct(&wk->chara);
    sfCharacterDestruct(&wk->chara_a);
    return 1;
}

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    int se_slot;                                /* 90 */
} _hs20_eilwig;                                 /* 0xa0 bytes */
#define EIL_SE 0xc931                           /* the sound that comes from the head */
#define EIL_WIG_STEP_BEGIN 0                    /* sfObj.step: the sound has not begun yet */

/* The hair, and the sound of the head. */
// XBOX 0x000e6070 PC 0x004e3070
int ev_hospital0_eil_wig_init(sfObj *obj)
{
    _hs20_eilwig *wk;

    wk = (_hs20_eilwig *)sfObjWorkAllocateAlign16(obj, sizeof(_hs20_eilwig));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 8)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x15a, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        wk->se_slot = -1;
    }
    return 1;
}

// XBOX 0x000e60f0 PC 0x004e30f0
int ev_hospital0_eil_wig_exec(sfObj *obj)
{
    static sgVec4 postbl = { 1027.4177f, -639.463f, 40.86963f, 0.0f };
    sgVec4 eil_pos = { 785.895f, -80.787964f, 5.5522466f };

    if (obj->step == EIL_WIG_STEP_BEGIN) {
        _hs20_eilwig *wk = (_hs20_eilwig *)obj->work_pt0;
        wk->se_slot = sfSePosCallEx(EIL_SE, 1.0f, eil_pos, 0, 0, SE_RANGE, 1);
        obj->step++;
    }
    {
        _hs20_eilwig *wk = (_hs20_eilwig *)obj->work_pt0;
        if (wk) {
            sgBoneSetLocalTrans(&wk->bone, postbl);
            sfSePosChangeEx(EIL_SE, 1.0f, eil_pos, 0, 0, SE_RANGE, wk->se_slot);
        }
    }
    return 1;
}

// XBOX 0x000e61c0
int ev_hospital0_eil_wig_draw(sfObj *obj)
{
    _hs20_eilwig *wk = (_hs20_eilwig *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000e61e0 PC 0x004e31b0
int ev_hospital0_eil_wig_end(sfObj *obj)
{
    _hs20_eilwig *wk;

    wk = (_hs20_eilwig *)obj->work_pt0;
    if (wk) {
        sgBoneDestruct(&wk->bone);
        sfSeStop(EIL_SE, wk->se_slot);
    }
    return 1;
}

/* ---------------------------------------------------------------- the photo of Eileen in scene 9: first on the wall with the others, after
   EVENT_HS09_PHOTO_DOWN on the floor */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
} _hs09_photoWork;                              /* 0x90 bytes */

// XBOX 0x000e6220 PC 0x004e31f0
int ev_hospital0_hs09_photo_init(sfObj *obj)
{
    _hs09_photoWork *wk;

    wk = (_hs09_photoWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs09_photoWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x14f, 6)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x14f, 5)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
    }
    return 1;
}

// XBOX 0x000e6290 PC 0x004e3260
int ev_hospital0_hs09_photo_exec(sfObj *obj)
{
    static sgVec4 postbl[2] = { { -381.30835f, -241.37578f, -8.330444f, 0.0f }, { -316.77148f, -10.0f, -84.40051f, 0.0f } };
    static sgVec4 rottbl[2] = { { 0.0f, 0.0f, 0.707107f, 0.707107f }, { 0.0f, 0.879836f, 0.0f, 0.475277f } };
    _hs09_photoWork *wk;
    int i;

    wk = (_hs09_photoWork *)obj->work_pt0;
    if (wk) {
        i = EVENT_FLAG_CHECK(EVENT_HS09_PHOTO_DOWN) != 0;
        sgBoneSetLocalRot(&wk->bone, rottbl[i]);
        sgBoneSetLocalTrans(&wk->bone, postbl[i]);
    }
    return 1;
}

int ev_hospital0_hs09_photo_draw(sfObj *obj)
{
    _hs09_photoWork *wk = (_hs09_photoWork *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000e62e0
int ev_hospital0_hs09_photo_end(sfObj *obj)
{
    _hs09_photoWork *wk = (_hs09_photoWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* ---------------------------------------------------------------- the ceiling of scene 13, a frame full of spikes. When Henry comes in for the
   first time it falls after a second, stops with the spikes 1.75 m above the floor, stays there for a second and goes up slowly. Meanwhile a camera
   of its own looks at it, and shakes when it stops. It is only a shock: nothing here asks where Henry stands. */

#define FALL_ACCEL 1960.0f                      /* 9.8 m, for a second squared */
#define QUAKE_SWING METER(0.25f)                /* how far the point the camera looks at jumps up and down at first */
#define SE_CEILING_STOP 0xc546
#define SE_CEILING_UP 0xc92f                    /* until it is up again */
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    sgVec4 pos;                                 /* 90 */
    float rate_ceiling;                         /* a0 its speed */
    float wait;                                 /* a4 seconds */
    int se_slot;                                /* a8 */
} _hs13_ceilingWork;                            /* 0xb0 bytes */
enum {                                          /* sfObj.step */
    CEILING_STEP_INIT, CEILING_STEP_WAIT, CEILING_STEP_FALL, CEILING_STEP_QUAKE, CEILING_STEP_UP, CEILING_STEP_AGAIN
};
#define CEIL_CAM_VIEW_ANGLE RAD(76.1f)

// XBOX 0x000e6300 PC 0x004e32b0
int ev_hospital0_hs13_ceiling_fall_init(sfObj *obj)
{
    _hs13_ceilingWork *wk;

    wk = (_hs13_ceilingWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs13_ceilingWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x153, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x153, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        wk->se_slot = -1;
    }
    return 1;
}

// XBOX 0x000e6380 PC 0x004e3330
int ev_hospital0_hs13_ceiling_fall_exec(sfObj *obj)
{
    /* up, and down */
    static sgVec4 postbl[2] = { { -92.58203f, -1119.464f, 39.93994f, 0.0f }, { -92.58203f, -519.464f, 39.93994f, 0.0f } };
    static sgVec4 ceilCamPos = { 471.0f, -66.0f, 230.0f, 0.0f };
    static sgVec4 ceilTargetPos = { -306.117f, -799.324f, -298.952f, 0.0f };
    _hs13_ceilingWork *wk;

    wk = (_hs13_ceilingWork *)obj->work_pt0;
    switch (obj->step) {
    case CEILING_STEP_INIT:
        sgVectorCopy(wk->pos, postbl[0]);
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        wk->wait = 0.0f;
        if (EVENT_FLAG_CHECK(EVENT_HS13_CEILING_FELL)) break;           /* it stays up there */
        EVENT_FLAG_ON(EVENT_HS13_CEILING_FELL);
        obj->step++;
    /* fall through */
    case CEILING_STEP_WAIT:
        wk->wait += sfSysEnvSPF();
        if (wk->wait < 1.0f) break;
        wk->rate_ceiling = 0.0f;
        wk->wait = 0.0f;
        obj->step++;
    /* fall through */
    case CEILING_STEP_FALL:
        wk->rate_ceiling += sfSysEnvSPF() * FALL_ACCEL;
        wk->pos[1] += sfSysEnvSPF() * wk->rate_ceiling;
        if (wk->pos[1] > postbl[1][1]) {
            wk->pos[1] = postbl[1][1];
            obj->step++;
            sfSeCallEx(SE_CEILING_STOP, 1.0f, 0.0f, 0, 1);
        }
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    case CEILING_STEP_QUAKE:
        wk->wait += sfSysEnvSPF();
        if (wk->wait < 1.0f) break;
        wk->se_slot = sfSeCallEx(SE_CEILING_UP, 1.0f, 0.0f, 0, 1);
        obj->step++;
    /* fall through */
    case CEILING_STEP_UP:
        wk->pos[1] -= sfSysEnvSPF() * METER(0.5f);
        if (wk->pos[1] < postbl[0][1]) {
            wk->pos[1] = postbl[0][1];
            obj->step++;
            sfSeStop(SE_CEILING_UP, wk->se_slot);
            wk->se_slot = -1;
        }
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    case CEILING_STEP_AGAIN:
        obj->step = CEILING_STEP_INIT;          /* where the flag keeps it now */
        break;
    }

    /* ORDER: the braces of this `if` count: where bQuake below lies in memory depends on them */
    if (obj->step >= CEILING_STEP_WAIT) {
        CameraEngine_SetBypassCamera(ceilCamPos, ceilTargetPos, CEIL_CAM_VIEW_ANGLE);
    }
    if (obj->step == CEILING_STEP_QUAKE) {      /* up and down from frame to frame, less and less within the second */
        static int bQuake;
        sgVec4 pos;
        float swing_v;

        bQuake = !bQuake;
        swing_v = bQuake ? -1.0f : 1.0f;
        sgVectorCopy(pos, ceilCamPos);                /* without effect: the next line but one overwrites pos, and the camera gets ceilCamPos itself */
        pos[1] += (1.0f - wk->wait) * swing_v * QUAKE_SWING;
        sgVectorCopy(pos, ceilTargetPos);
        pos[1] += (1.0f - wk->wait) * swing_v * QUAKE_SWING;
        CameraEngine_SetBypassCamera(ceilCamPos, pos, CEIL_CAM_VIEW_ANGLE);
    }
    return 1;
}

int ev_hospital0_hs13_ceiling_fall_draw(sfObj *obj)
{
    _hs13_ceilingWork *wk = (_hs13_ceilingWork *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000e6670 PC 0x004e35f0
int ev_hospital0_hs13_ceiling_fall_end(sfObj *obj)
{
    _hs13_ceilingWork *wk;

    wk = (_hs13_ceilingWork *)obj->work_pt0;
    if (wk) {
        sgBoneDestruct(&wk->bone);
        if (wk->se_slot != -1) {
            sfSeStop(SE_CEILING_UP, wk->se_slot);
            wk->se_slot = -1;
        }
    }
    return 1;
}

/* ---------------------------------------------------------------- the cage of scene 14: once Henry has taken the key that is there
   (ev_hospital0_item.c) it falls over him. The key opens the cage's door; from then on he goes in and out through it. A round wall keeps him in, or
   out. */

#define CAGE_VERTEX 32                          /* the faces of the round wall */
#define CAGE_CAM_VIEW_ANGLE RAD(63)
#define SE_CAGE_FALL 0xc545                     /* until it is down */
#define SE_CAGE_DOWN 0xc544
#define SE_CAGE_UNLOCK 0xc54b
#define SE_CAGE_DOOR 0xc54c
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    sgVec4 pos;                                 /* 90 */
    float *hitpoly;                             /* a0 the round wall: wk_hitpoly */
    float rate_cage;                            /* a4 its speed */
    float wait;                                 /* a8 seconds */
    int maphit_id;                              /* ac of the round wall; 0 until the cage falls */
    int se_slot;                                /* b0 */
} _hs14_cageWork;                               /* 0xc0 bytes */
enum { CAGE_STEP_WAIT, CAGE_STEP_START, CAGE_STEP_FALL, CAGE_STEP_QUAKE, CAGE_STEP_DOWN };      /* sfObj.step */
static sgVec4 wk_hitpoly[CAGE_VERTEX * 2 * 4];  /* each face twice, for the inside and the outside; four corners */
static sfObj *g_cageobj;

/* Puts the round wall where the cage is, 2 m high from the floor on, also while the cage is still in the air. */
// XBOX 0x000e66c0 PC 0x004e3640
static int ev_hospital0_hs14_cage_fall_maphit_exec(sfObj *obj)
{
    static float r = 212.0f;
    static float rot = 0.0f;                    /* ORDER: written with its 0, though it would be 0 anyway */
    sgVec4 pos;
    _hs14_cageWork *wk;
    sgPolygon *pol;

    wk = (_hs14_cageWork *)obj->work_pt0;
    pol = (sgPolygon *)wk->hitpoly;
    sgVectorCopy(pos, wk->pos);
    pos[1] = -METER(2.0f);
    sfMaphitMovesCreateCylinder(pol, pos, r, METER(2.0f), rot, CAGE_VERTEX, MH_MATERIAL_TETU);
    return 1;
}

// XBOX 0x000e6720 PC 0x004e36c0
static int ev_hospital0_hs14_cage_fall_maphit_init(sfObj *obj)
{
    _hs14_cageWork *wk;
    sgPolygon *pol;

    wk = (_hs14_cageWork *)obj->work_pt0;
    pol = (sgPolygon *)wk->hitpoly;
    ev_hospital0_hs14_cage_fall_maphit_exec(obj);
    wk->maphit_id = sfMaphitMovesEntry(pol, CAGE_VERTEX * 2);
    return 1;
}

/* If the cage never fell, maphit_id is still 0, and this takes away wall 0, whosever it is. It does no harm: the scene is over. */
static int ev_hospital0_hs14_cage_fall_maphit_end(sfObj *obj)
{
    _hs14_cageWork *wk;
    wk = (_hs14_cageWork *)obj->work_pt0;
    sfMaphitMovesRemove(wk->maphit_id);
    return 1;
}

// XBOX 0x000e6750 PC 0x004e36f0
int ev_hospital0_hs14_cage_fall_init(sfObj *obj)
{
    _hs14_cageWork *wk;

    wk = (_hs14_cageWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs14_cageWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        wk->hitpoly = wk_hitpoly[0];
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x154, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x154, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
    }
    return 1;
}

/* Henry has the key: the cage falls. obj is the key's event, not the cage. */
// XBOX 0x000e67d0 PC 0x004e3770
int ev_hospital0_hs14_cage_fall_start(sfObj *obj)
{
    if (g_cageobj) g_cageobj->step = CAGE_STEP_START;
    return 1;
}

// XBOX 0x000e67f0 PC 0x004e3790
int ev_hospital0_hs14_cage_fall_exec(sfObj *obj)
{
    /* up, and down */
    static sgVec4 postbl[2] = { { 49.98633f, -1599.463f, -54.38434f, 0.0f }, { 49.98633f, -720.70154f, -54.38434f, 0.0f } };
    static sgVec4 cageCamPos = { 348.97f, -39.325f, 192.917f, 0.0f };
    static sgVec4 cageTargetPos = { -306.117f, -799.324f, -298.952f, 0.0f };
    _hs14_cageWork *wk;

    wk = (_hs14_cageWork *)obj->work_pt0;
    switch (obj->step) {
    case CAGE_STEP_WAIT:
        g_cageobj = obj;
        sgVectorCopy(wk->pos, postbl[0]);
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        wk->wait = 0.0f;
        if (EVENT_FLAG_CHECK(EVENT_HS14_CAGE_FELL)) {                   /* on an earlier visit */
            obj->step = CAGE_STEP_DOWN;
            wk->pos[1] = postbl[1][1];
            ev_hospital0_hs14_cage_fall_maphit_init(obj);
            sgBoneSetLocalTrans(&wk->bone, wk->pos);
            EVENT_FLAG_ON(EVENT_HS14_CAGE_FELL);
        }
        break;
    case CAGE_STEP_START:
        EVENT_FLAG_ON(EVENT_HS14_CAGE_FELL);
        ev_hospital0_hs14_cage_fall_maphit_init(obj);
        wk->se_slot = sfSeCallEx(SE_CAGE_FALL, 1.0f, 0.0f, 0, 1);
        wk->rate_cage = 2222.2f;
        wk->wait = 0.0f;
        obj->step++;
    /* fall through */
    case CAGE_STEP_FALL:
        wk->rate_cage += sfSysEnvSPF() * FALL_ACCEL;
        wk->pos[1] += sfSysEnvSPF() * wk->rate_cage;
        if (wk->pos[1] > postbl[1][1]) {
            wk->pos[1] = postbl[1][1];
            obj->step++;
            sfSeStop(SE_CAGE_FALL, wk->se_slot);
            sfSeCallEx(SE_CAGE_DOWN, 1.0f, 0.0f, 0, 1);
        }
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    case CAGE_STEP_QUAKE:
        wk->wait += sfSysEnvSPF();
        if (wk->wait < 1.0f) break;
        obj->step++;
        GamePauseForceItemInfoSet(GameItemSearchItem(ITEM_KEY_OF_SICKROOM));            /* shows what the key is */
    /* fall through */
    case CAGE_STEP_DOWN:
        wk->pos[1] = postbl[1][1];
        ev_hospital0_hs14_cage_fall_maphit_exec(obj);
        sgBoneSetLocalTrans(&wk->bone, wk->pos);
        break;
    }
    if (obj->step == CAGE_STEP_DOWN) return 1;

    /* a camera of its own while it falls, and for a second afterwards, when it shakes as in scene 13 */
    if (obj->step == CAGE_STEP_QUAKE) {
        static int bQuake;
        sgVec4 pos;
        float swing_v;

        bQuake = !bQuake;
        swing_v = bQuake ? -1.0f : 1.0f;
        sgVectorCopy(pos, cageCamPos);                /* without effect: the next line but one overwrites pos, and the camera gets cageCamPos itself */
        pos[1] += (1.0f - wk->wait) * swing_v * QUAKE_SWING;
        sgVectorCopy(pos, cageTargetPos);
        pos[1] += (1.0f - wk->wait) * swing_v * QUAKE_SWING;
        CameraEngine_SetBypassCamera(cageCamPos, pos, CAGE_CAM_VIEW_ANGLE);
    } else if (obj->step >= CAGE_STEP_START) {
        CameraEngine_SetBypassCamera(cageCamPos, cageTargetPos, CAGE_CAM_VIEW_ANGLE);
        ev_hospital0_hs14_cage_fall_maphit_exec(obj);
    }
    return 1;
}

int ev_hospital0_hs14_cage_fall_draw(sfObj *obj)
{
    _hs14_cageWork *wk = (_hs14_cageWork *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000e6af0 PC 0x004e3a50
int ev_hospital0_hs14_cage_fall_end(sfObj *obj)
{
    _hs14_cageWork *wk;
    ev_hospital0_hs14_cage_fall_maphit_end(obj);
    wk = (_hs14_cageWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* Through the unlocked door, while the picture is dark. sfObj.kind 0: Henry goes out of the cage, 1: into it. */
#define CAGE_DOOR_STEP_BEGIN 0                  /* sfObj.step */
#define CAGE_DOOR_STEP_FADE_OUT 1
#define CAGE_DOOR_STEP_FADE_IN 2

// XBOX 0x000e6b30 PC 0x004e3a90
static int ev_hospital0_hs14_cage_door_exec(sfObj *obj)
{
    int ret = 0;
    sgVec4 pos[2] = { { -231.387f, -0.45f, -34.986f }, { -91.221f, -0.45f, -58.99f } };
    float rot[2] = { -1.536f, 1.536f };

    switch (obj->step) {
    case CAGE_DOOR_STEP_BEGIN:                  /* the picture goes dark, in a second */
        sfFilterAutoFadeSetTarget(128, (int)(128.0f / (float)sfSysEnvFPS()));
        sfSeCallEx(SE_CAGE_DOOR, 1.0f, 0.0f, 0, 1);
        PlayerUIMotionStop();
        PlayerSetGotmode();
        obj->step++;
        break;
    case CAGE_DOOR_STEP_FADE_OUT:               /* it is dark: he stands on the other side */
        if (!sfFilterAutoFadeCheckEnd()) break;
        PlayerSetLocalPos(pos[obj->kind], PLAYER_HENRY);
        PlayerSetAngleY(rot[obj->kind], PLAYER_HENRY);
        PlayerUIMotionStart();
        PlayerStopGotmode();
        obj->step++;
    /* fall through */
    case CAGE_DOOR_STEP_FADE_IN:                /* and light again */
        sfFilterAutoFadeSetTarget(0, (int)(128.0f / (float)sfSysEnvFPS()));
        ret = 1;
        break;
    }
    return ret;
}

/* the door while it is locked: the key opens it (_open), without the key there is only a text (_access) */
// XBOX 0x000e6ca0 PC 0x004e3bd0
static int ev_hospital0_hs14_cage_door_open_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_HS14_CAGE_OPEN)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000e6cc0 PC 0x004e3bf0
static int ev_hospital0_hs14_cage_door_open_init(sfObj *obj)
{
    sfSeCallEx(SE_CAGE_UNLOCK, 1.0f, 0.0f, 0, 1);
    return ev_cmn_init_mcd_val0(obj);
}

// XBOX 0x000e6ce0 PC 0x004e3c10
static int ev_hospital0_hs14_cage_door_open_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_HS14_CAGE_OPEN);
    return 1;
}

static int ev_hospital0_hs14_cage_door_access_init(sfObj *obj)
{
    sfSeCallEx(SE_STEEL_DOOR_LOCKED, 1.0f, 0.0f, 0, 1);
    return ev_cmn_init_mcd_val0(obj);
}

_EventDriver ev_hospital0_hs14_cage_door = { 0, 0, 0, ev_hospital0_hs14_cage_door_exec };
_EventDriver ev_hospital0_hs14_cage_door_open = {
    0, ev_hospital0_hs14_cage_door_open_trgchk, ev_hospital0_hs14_cage_door_open_init, ev_cmn_exec_mcd, 0,
    ev_hospital0_hs14_cage_door_open_end, 0, { (int)MsgHospital0_161e2 }
};
_EventDriver ev_hospital0_hs14_cage_door_access = {
    0, ev_hospital0_hs14_cage_door_open_trgchk, ev_hospital0_hs14_cage_door_access_init, ev_cmn_exec_mcd, 0, 0, 0,
    { (int)MsgCommon_LockedKey }
};

/* ---------------------------------------------------------------- the 22 sliding doors along the corridor of scene 32. They are opened and closed
   for the enemies, by number (en_stage_hospital.c); the number is sfObj.kind. Kinds 0 to 10 are on one side of the corridor, turned round, and slide
   the other way. */

#define DOOR_TURNED_MAX 11
#define DOOR_WIDTH 215.0f                       /* how far it slides: 1.075 m */
#define DOOR_SPEED METER(0.2f)                  /* in a frame */
enum { HS32_DOOR_CLOSE, HS32_DOOR_OPENING, HS32_DOOR_OPEN, HS32_DOOR_CLOSING };
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    int mode;                                   /* 90 HS32_DOOR_... */
} _hs32_doorWork;                               /* 0xa0 bytes */

// XBOX 0x000e6cf0 PC 0x004e3c20
int ev_hospital0_hs32_door_init(sfObj *obj)
{
    GameObjFigureData *sw;
    _hs32_doorWork *wk;

    sw = GameObjGetWorkFigure(obj);
    if (!sw) return 1;
    wk = (_hs32_doorWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs32_doorWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgBone *bone;
        sgVec4 qrot;
        sgVec4 pos;

        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x166, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x166, 7)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));

        bone = &wk->bone;
        pos[0] = sw->x;
        pos[1] = sw->y;
        pos[2] = sw->z;
        pos[3] = 0.0f;
        sgBoneConstruct(bone);
        wk->emmodel.parent_bone = bone;
        sgBoneSetAbsTrans(bone, pos);
        if (obj->kind < DOOR_TURNED_MAX) {
            sgQuatFromAxisAngle(qrot, sg_vector_unit_y, PI);
            sgBoneSetLocalRot(bone, qrot);
        }
        wk->mode = HS32_DOOR_CLOSE;
    }
    return 1;
}

// XBOX 0x000e6df0 PC 0x004e3d20
int ev_hospital0_hs32_door_exec(sfObj *obj)
{
    _hs32_doorWork *wk;
    GameObjFigureData *sw;
    sgVec4 pos;
    float t;

    wk = (_hs32_doorWork *)obj->work_pt0;
    if (wk) {
        sw = GameObjGetWorkFigure(obj);
        sgBoneGetAbsTrans(&wk->bone, pos);
        t = pos[2] - sw->z;                     /* how far it is open */
        if (obj->kind < DOOR_TURNED_MAX) t = -t;
        switch (wk->mode) {
        case HS32_DOOR_OPENING:
            t += DOOR_SPEED;
            if (t >= DOOR_WIDTH) {
                t = DOOR_WIDTH;
                wk->mode = HS32_DOOR_OPEN;
            }
            break;
        case HS32_DOOR_OPEN:
            t = DOOR_WIDTH;
            break;
        case HS32_DOOR_CLOSING:
            t -= DOOR_SPEED;
            if (t <= 0.0f) {
                wk->mode = HS32_DOOR_CLOSE;
                t = 0.0f;
            }
            break;
        case HS32_DOOR_CLOSE:
            t = 0.0f;
            break;
        }
        if (obj->kind < DOOR_TURNED_MAX) t = -t;
        pos[2] = t + sw->z;
        sgBoneSetAbsTrans(&wk->bone, pos);
    }
    return 1;
}

int ev_hospital0_hs32_door_draw(sfObj *obj)
{
    _hs32_doorWork *wk = (_hs32_doorWork *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

int ev_hospital0_hs32_door_end(sfObj *obj)
{
    _hs32_doorWork *wk = (_hs32_doorWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* The door with this number, or 0. It looks at the kind of every FIGURE object, so it only makes sense in scene 32. */
// XBOX 0x000e6ef0 PC 0x004e3e20
sfObj *ev_hospital0_hs32_door_get_obj(int door_num)
{
    int i, n;
    sfObj *obj;

    n = GameObjGetTypeN(GAME_OBJ_TYPE_FIGURE);
    for (i = 0; i < n; i++) {
        obj = GameObjGetTypeObj(GAME_OBJ_TYPE_FIGURE, i);
        if (obj->kind == door_num) return obj;
    }
    return 0;
}

// XBOX 0x000e6f40 PC 0x004e3e70
void ev_hospital0_hs32_door_open(sfObj *obj)
{
    _hs32_doorWork *wk;
    sgVec4 pos;

    if (obj) {
        wk = (_hs32_doorWork *)obj->work_pt0;
        if (wk) {
            wk->mode = HS32_DOOR_OPENING;
            sgBoneGetAbsTrans(&wk->bone, pos);
            sfSePosCallEx(SE_STEEL_DOOR_OPEN, 1.0f, pos, 0, 0, SE_RANGE, 1);
        }
    }
}

// XBOX 0x000e6fa0 PC 0x004e3ed0
void ev_hospital0_hs32_door_close(sfObj *obj)
{
    _hs32_doorWork *wk;
    sgVec4 pos;

    if (obj) {
        wk = (_hs32_doorWork *)obj->work_pt0;
        if (wk) {
            wk->mode = HS32_DOOR_CLOSING;
            sgBoneGetAbsTrans(&wk->bone, pos);
            sfSePosCallEx(SE_STEEL_DOOR_CLOSE, 1.0f, pos, 0, 0, SE_RANGE, 1);
        }
    }
}

/* Without a door these two say: closed. */
// XBOX 0x000e7000 PC 0x004e3f30
int ev_hospital0_hs32_is_door_open(sfObj *obj)
{
    _hs32_doorWork *wk;

    if (obj) {
        wk = (_hs32_doorWork *)obj->work_pt0;
        if (wk) return wk->mode == HS32_DOOR_OPEN;
    }
    return 0;
}

// XBOX 0x000e7030 PC 0x004e3f60
int ev_hospital0_hs32_is_door_close(sfObj *obj)
{
    _hs32_doorWork *wk;

    if (obj) {
        wk = (_hs32_doorWork *)obj->work_pt0;
        if (wk) return wk->mode == HS32_DOOR_CLOSE;
    }
    return 1;
}

/* ---------------------------------------------------------------- a tray of wire mesh that hangs on a chain and swings, once round in 40 seconds.
   Both have pieces of bodies on them, that of scene 1 also bloody cloths */

#define CHAIN_KIND_HS21 0                       /* sfObj.kind: the scene in which it hangs */
#define CHAIN_KIND_HS01 1
#define SWING_R 30.0f                           /* how far it swings: 15 cm */
#define SWING_LEN METER(2.0f)                   /* for the tilt: half the swing on 2 m of height */
typedef struct {
    sgEMModel emmodel;                          /* 000 the tray */
    sgEMModel emmodel2;                         /* 014 the chain above it */
    sgBone bone;                                /* 030 */
    sgBone bone2;                               /* 0a0 */
    float counter;                              /* 110 0 to 1: once round */
} _hs21_chainWork;                              /* 0x120 bytes */

// XBOX 0x000e7060 PC 0x004e3f90
int ev_hospital0_hs21_chain_init(sfObj *obj)
{
    static sgVec4 postbl[2] = { { -158.375f, -325.36108f, -124.099365f, 0.0f }, { -158.375f, -335.56616f, -124.099365f, 0.0f } };
    _hs21_chainWork *wk;
    unsigned int model, model2, tex, tex2;

    wk = (_hs21_chainWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs21_chainWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        if (obj->kind == CHAIN_KIND_HS21) {
            model = HOSPITAL_FILE(0x15b, 5);
            tex = HOSPITAL_FILE(0x15b, 7);
            model2 = HOSPITAL_FILE(0x15b, 6);
            tex2 = HOSPITAL_FILE(0x15b, 7);
        } else if (obj->kind == CHAIN_KIND_HS01) {
            model = HOSPITAL_FILE(0x147, 5);
            tex = HOSPITAL_FILE(0x147, 7);
            model2 = HOSPITAL_FILE(0x147, 6);
            tex2 = HOSPITAL_FILE(0x147, 7);
        } else {                                /* the same as CHAIN_KIND_HS21 */
            model = HOSPITAL_FILE(0x15b, 5);
            tex = HOSPITAL_FILE(0x15b, 7);
            model2 = HOSPITAL_FILE(0x15b, 6);
            tex2 = HOSPITAL_FILE(0x15b, 7);
        }
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(model));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(tex));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        sgBoneSetLocalTrans(&wk->bone, postbl[0]);
        sgEMModelSetModelData(&wk->emmodel2, sfFileArcGetAddress(model2));
        sgEMModelSetTexture(&wk->emmodel2, sfFileArcGetAddress(tex2));
        sgEMModelSetGlobalTexture(&wk->emmodel2, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone2);
        wk->emmodel2.parent_bone = &wk->bone2;
        /* BUG (original): bone2 was meant. Nobody sees it: exec puts both in their places, in every frame */
        sgBoneSetLocalTrans(&wk->bone, postbl[1]);
        wk->counter = 0.0f;
    }
    return 1;
}

// XBOX 0x000e7170 PC 0x004e40a0
int ev_hospital0_hs21_chain_exec(sfObj *obj)
{
    static sgVec4 postbl_st[2][2] = {           /* for each kind: the tray, the chain */
        { { -158.375f, -325.36108f, -124.099365f, 0.0f }, { -158.375f, -335.56616f, -124.099365f, 0.0f } },
        { { 337.8189f, -389.13165f, 363.37653f, 0.0f }, { 337.8189f, -389.13165f, 363.37653f, 0.0f } }
    };
    static sgVec4 *postbl;
    sgVec4 pos;
    sgVec4 rot;
    sgVec4 qrot;
    sgVec4 d;
    float v0;
    _hs21_chainWork *wk;

    wk = (_hs21_chainWork *)obj->work_pt0;
    postbl = postbl_st[obj->kind];
    wk->counter += sfSysEnvSPF() * 0.025f;
    if (wk->counter > 1.0f) wk->counter -= 1.0f;
    v0 = sgMathAngleRegulateF((wk->counter * 360.0f - 180.0f) * (PI / 180.0f));
    d[0] = sgMathSinF(v0) * SWING_R;
    d[2] = sgMathCosF(v0) * SWING_R;

    pos[0] = d[0] + postbl[0][0];
    pos[1] = postbl[0][1];
    pos[2] = d[2] + postbl[0][2];
    sgBoneSetLocalTrans(&wk->bone, pos);
    pos[0] = d[0] + postbl[1][0];
    pos[1] = postbl[1][1];
    pos[2] = d[2] + postbl[1][2];
    sgBoneSetLocalTrans(&wk->bone2, pos);

    /* tray and chain tilt against each other */
    rot[0] = -sgMathAtan2F(d[2] * 0.5f, SWING_LEN);
    rot[1] = 0.0f;
    rot[2] = sgMathAtan2F(d[0] * 0.5f, SWING_LEN);
    rot[3] = 0.0f;
    sgQuatFromEulerZXY(qrot, rot);
    sgBoneSetLocalRot(&wk->bone, qrot);
    rot[0] = sgMathAtan2F(d[2] * 0.5f, SWING_LEN);
    rot[1] = 0.0f;
    rot[2] = -sgMathAtan2F(d[0] * 0.5f, SWING_LEN);
    rot[3] = 0.0f;
    sgQuatFromEulerZXY(qrot, rot);
    sgBoneSetLocalRot(&wk->bone2, qrot);
    return 1;
}

// XBOX 0x000e7410 PC 0x004e42d0
int ev_hospital0_hs21_chain_draw(sfObj *obj)
{
    _hs21_chainWork *wk;

    wk = (_hs21_chainWork *)obj->work_pt0;
    if (wk) {
        sgEMRenderDraw(&wk->emmodel);
        sgEMRenderDraw(&wk->emmodel2);
    }
    return 1;
}

// XBOX 0x000e7440 PC 0x004e4300
int ev_hospital0_hs21_chain_end(sfObj *obj)
{
    _hs21_chainWork *wk;

    wk = (_hs21_chainWork *)obj->work_pt0;
    if (wk) {
        sgBoneDestruct(&wk->bone);
        sgBoneDestruct(&wk->bone2);
    }
    return 1;
}

/* ---------------------------------------------------------------- the lift's door in scene 4: gone once EVENT_HS04_LIFT_OPEN is set, and its wall
   with it. Demo 38 uses it too */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    float counter;                              /* 90 not used */
    sgVec4 *hitpoly;                            /* 94 the wall in its place: elv_door_coll */
    int maphit_id;                              /* 98 */
} _hs04_elvdoorWork;                            /* 0xa0 bytes */
static sgVec4 elv_door_coll[4] = {
    { -500.0f, -420.0f, 3090.0f, 0.0f }, { -500.0f, 0.0f, 3090.0f, 0.0f }, { -150.0f, 0.0f, 3090.0f, 0.0f }, { -150.0f, -420.0f, 3090.0f, 0.0f }
};

// XBOX 0x000e7470 PC 0x004e4330
int ev_hospital0_hs04_elvdoor_init(sfObj *obj)
{
    sgPolygon *pol;
    _hs04_elvdoorWork *wk;

    wk = (_hs04_elvdoorWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs04_elvdoorWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x14a, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x14a, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        wk->hitpoly = elv_door_coll;
        pol = (sgPolygon *)elv_door_coll;
        pol->vertex[0].data[3].next_offset = 4;
        pol->vertex[3].data[3].flags = 0;
        sfMaphitPolygonSetMaterial(pol, MH_MATERIAL_TETU);
        wk->maphit_id = sfMaphitMovesEntry(pol, 1);
    }
    return 1;
}

// XBOX 0x000e7520 PC 0x004e43e0
int ev_hospital0_hs04_elvdoor_exec(sfObj *obj)
{
    static sgVec4 postbl[2] = { { -324.26343f, -219.40364f, 3105.7075f, 0.0f }, { -324.26343f, 9999.0f, 3105.7075f, 0.0f } };
    static sgVec4 rottbl[2] = { { 0.0f, 0.0f, 0.707107f, 0.707107f }, { 0.0f, 0.879836f, 0.0f, 0.475277f } };   /* not used: the photo's of scene 9 */
    _hs04_elvdoorWork *wk;
    int i;

    wk = (_hs04_elvdoorWork *)obj->work_pt0;
    if (wk) {
        i = EVENT_FLAG_CHECK(EVENT_HS04_LIFT_OPEN) != 0;
        sgBoneSetLocalTrans(&wk->bone, postbl[i]);
        if (i) {                                /* under the floor, out of the way */
            wk->hitpoly[0][1] = 50.0f;
            wk->hitpoly[1][1] = 500.0f;
            wk->hitpoly[2][1] = 500.0f;
            wk->hitpoly[3][1] = 50.0f;
        } else {
            wk->hitpoly[0][1] = -420.0f;
            wk->hitpoly[1][1] = 0.0f;
            wk->hitpoly[2][1] = 0.0f;
            wk->hitpoly[3][1] = -420.0f;
        }
    }
    return 1;
}

// XBOX 0x000e75f0 PC 0x004e44a0
int ev_hospital0_hs04_elvdoor_draw(sfObj *obj)
{
    _hs04_elvdoorWork *wk;

    if (!pcNoEffects) {
        wk = (_hs04_elvdoorWork *)obj->work_pt0;
        if (wk) sgEMRenderDraw(&wk->emmodel);
    }
    return 1;
}

// XBOX 0x000e7620 PC 0x004e44d0
int ev_hospital0_hs04_elvdoor_end(sfObj *obj)
{
    _hs04_elvdoorWork *wk;

    wk = (_hs04_elvdoorWork *)obj->work_pt0;
    if (wk) {
        sgBoneDestruct(&wk->bone);
        sfMaphitMovesRemove(wk->maphit_id);
    }
    return 1;
}

/* ---------------------------------------------------------------- the button that calls the lift, a corpse, rain, the way through the lift's door */

/* 3077, in scene 32: "It's probably for calling the elevator. Should I press the button?" If the answer is yes, a sound follows, for which it waits
   1.8 seconds; then EVENT_HS04_LIFT_OPEN is set. With no the flag stays as it is (EventObjDestruct). The driver below, _2, has the same number but
   nothing to do: it sets the flag as soon as Henry is in scene 33. */
#define LIFT_CALL_STEP_ASK 0                    /* sfObj.step */
#define LIFT_CALL_STEP_SOUND 1
#define LIFT_CALL_STEP_WAIT 2

// XBOX 0x000e7650 PC 0x004e4500
static int ev_hospital0_fr32_159_5_exec(sfObj *obj)
{
    static float counter;
    int ret = 0;

    switch (obj->step) {
    case LIFT_CALL_STEP_ASK:
        if (!MessageCtrlDtMain()) break;
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_NO) {
            ret = 1;
            break;
        }
        obj->step++;
    /* fall through */
    case LIFT_CALL_STEP_SOUND:
        sfSeCallEx(SE_ELEVATOR_CALLED, 1.0f, 0.0f, 0, 1);
        obj->step++;
        counter = 0.0f;
    /* fall through */
    case LIFT_CALL_STEP_WAIT:
        counter += sfSysEnvSPF();
        if (counter < 1.8f) break;
        obj->step++;
        ret = 1;
        break;
    }
    return ret;
}
_EventDriver ev_hospital0_fr32_159_5 = {
    3077, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_hospital0_fr32_159_5_exec, 0, 0, 0, { (int)MsgHospital0_1202_02 }
};
_EventDriver ev_hospital0_fr32_159_5_2 = { 3077 };

/* The corpse of scene 28: it hangs under a cloth, only the feet can be seen, and swings like the trays, once round in 10 seconds. */
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
    float counter;                              /* 90 */
} _hs21_corpseWork;                             /* 0xa0 bytes */

// XBOX 0x000e76e0 PC 0x004e4590
int ev_hospital0_hs28_corpse_init(sfObj *obj)
{
    static sgVec4 postbl[2] = { { -963.6328f, -799.463f, 55.123047f, 0.0f } };
    _hs21_corpseWork *wk;

    wk = (_hs21_corpseWork *)sfObjWorkAllocateAlign16(obj, sizeof(_hs21_corpseWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) {
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x162, 5)));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_FILE(0x162, 6)));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(HOSPITAL_GLOBAL_EMT));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        sgBoneSetLocalTrans(&wk->bone, postbl[0]);
        wk->counter = 0.0f;
    }
    return 1;
}

// XBOX 0x000e7760 PC 0x004e4620
int ev_hospital0_hs28_corpse_exec(sfObj *obj)
{
    static sgVec4 postbl_st[2][2] = { { { -963.6328f, -799.463f, 55.123047f, 0.0f } } };
    static sgVec4 *postbl;
    sgVec4 rot;
    sgVec4 qrot;
    sgVec4 d;
    float v0;
    _hs21_corpseWork *wk;

    wk = (_hs21_corpseWork *)obj->work_pt0;
    postbl = postbl_st[0];                      /* not used: it stays where init has put it, and only turns */
    wk->counter += sfSysEnvSPF() * 0.1f;
    if (wk->counter > 1.0f) wk->counter -= 1.0f;
    v0 = sgMathAngleRegulateF((wk->counter * 360.0f - 180.0f) * (PI / 180.0f));
    d[0] = sgMathSinF(v0) * SWING_R;
    d[2] = sgMathCosF(v0) * SWING_R;
    rot[0] = sgMathAtan2F(d[2] * 0.5f, SWING_LEN);
    rot[1] = 0.0f;
    rot[2] = -sgMathAtan2F(d[0] * 0.5f, SWING_LEN);
    rot[3] = 0.0f;
    sgQuatFromEulerZXY(qrot, rot);
    sgBoneSetLocalRot(&wk->bone, qrot);
    return 1;
}

// XBOX 0x000e61c0 PC 0x004e4760
int ev_hospital0_hs28_corpse_draw(sfObj *obj)
{
    _hs21_corpseWork *wk = (_hs21_corpseWork *)obj->work_pt0;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000e62e0 PC 0x004e4780
int ev_hospital0_hs28_corpse_end(sfObj *obj)
{
    _hs21_corpseWork *wk = (_hs21_corpseWork *)obj->work_pt0;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

/* the rain in scene 11, eight times over so that it is dense */
// XBOX 0x000e78c0 PC 0x004e47a0
int ev_hospital0_hs11_rain_construct(sfObj *obj)
{
    GameObjFigureData *fig;
    sgVec4 pos;
    int i;

    fig = GameObjGetWorkFigure(obj);
    pos[0] = fig->x;
    pos[1] = fig->y;
    pos[2] = fig->z;
    pos[3] = 0.0f;
    for (i = 0; i < 8; i++) DropLiquid_RainWater(pos);
    return 1;
}

/* Henry goes up to the lift in scene 4 when its door is open: the map shows the door as passed. */
// XBOX 0x000e7920 PC 0x004e4800
static int ev_hospital0_hs04_elv_pass_end(sfObj *obj)
{
    miscMapDoorSetHistory(gamew.stage, HS_MAP_DOOR_LIFT, DOOR_HISTORY_PASSED);
    return 1;
}
/* The table asks for event flag 2081 before it starts this again, but it sets 2131, for which nothing asks: so it runs again and again while Henry
   is there, without harm. */
_EventDriver ev_hospital0_hs04_elv_pass = { 0, 0, 0, ev_cmn_flagset_val0, 0, ev_hospital0_hs04_elv_pass_end, 0, { 2131 } };
