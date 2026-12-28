/* sh4/game/event/pasthome0/ev_pasthome0_etc.c: what stands, hangs and moves in the past's apartments world: six dark figures on chains that speak
   when Henry touches them, the six chains before a door that go away with them, things that only lie there or hang there, a child's voice, a
   telephone that rings, and the walls of flesh.

   The riddle of this world runs through this file. Each figure has an event, 204 to 209, and an event flag, FATHER_FLAG_..., that is set when Henry
   touches it. The flag also takes one chain from door 3 (room 105) in scene 3. When all six are set, event 213 lets him through, if Eileen is
   with him.

   Most of it is functions for FIGURE objects: an init, exec, draw and end for each thing. scene_obj_data_pasthome.c says in which scenes they stand.
   PAST_FILE(0xef + n, ...) is a file of scene n, up to scene 21; the archive of scene 24 is 0x106. */
#include "ev_pasthome0.h"
#include "sf_geometry.h"
#include "sf_collision.h"
#include "sg_terender.h"
#include "sg_anime.h"
#include "eileen.h"
#include "game_demo.h"
#include "game_misc.h"

/* ---------------------------------------------------------------- a thing and a figure in the scene, behind sfObj.work_pt1. They do what
   ev_cmn_bg_obj_... and ev_cmn_bg_char_... (ev_cmn_func.c) do, but take the place as a parameter, not from the scene's table */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
} _evBgObj;                                     /* 0x90 bytes */

// XBOX 0x000e8630 PC 0x004e5530
static int ev_pasthome_bg_obj_init(sfObj *obj, int model_id, int emt_id, float *pos, float *rot)
{
    _evBgObj *wk;

    wk = (_evBgObj *)sfObjWorkAllocateAlign16(obj, sizeof(_evBgObj));
    obj->work_pt1 = (sfWork *)wk;
    if (wk) {
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(model_id));
        sgEMModelSetTexture(&wk->emmodel, sfFileArcGetAddress(emt_id));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(PAST_FILE(0xef, 0)));
        sgBoneConstruct(&wk->bone);
        wk->emmodel.parent_bone = &wk->bone;
        sgBoneSetLocalTrans(&wk->bone, pos);
        sgBoneSetLocalRot(&wk->bone, rot);
    }
    return 1;
}

static int ev_pasthome_bg_obj_exec(sfObj *obj) { return 1; }

static int ev_pasthome_bg_obj_draw(sfObj *obj)
{
    _evBgObj *wk = (_evBgObj *)obj->work_pt1;
    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

static int ev_pasthome_bg_obj_end(sfObj *obj)
{
    _evBgObj *wk = (_evBgObj *)obj->work_pt1;
    if (wk) sgBoneDestruct(&wk->bone);
    return 1;
}

typedef struct {
    sfCharacter chara;                          /* 000 */
    sfAnimeControl *anime;                      /* 0f0 0: none */
    sfCldObject cld_obj;                        /* 100 not used */
} _evBgchar;                                    /* 0x140 bytes */

static int ev_pasthome_bg_char_init(sfObj *obj, int model_id, int emt_id, int kage_id, int anim_id, float *pos, float *rot)
{
    _evBgchar *wk;

    wk = (_evBgchar *)sfObjWorkAllocateAlign16(obj, sizeof(_evBgchar));
    obj->work_pt1 = (sfWork *)wk;
    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(model_id), sfFileArcGetAddress(emt_id));
        sfCharacterSetTrans(&wk->chara, pos);
        sfCharacterSetRot(&wk->chara, rot);
        if (kage_id) sfCharacterSetShadowModel(&wk->chara, sfFileArcGetAddress(kage_id));
        GameObjEntryCharacter(obj, &wk->chara);
        if (anim_id) wk->anime = sfAnimeControlAllocate(&wk->chara, sfFileArcGetAddress(anim_id));
        else wk->anime = 0;
    }
    return 1;
}

static int ev_pasthome_bg_char_exec(sfObj *obj) { return 1; }
static int ev_pasthome_bg_char_draw(sfObj *obj) { return 1; }

static int ev_pasthome_bg_char_end(sfObj *obj)
{
    _evBgchar *wk = (_evBgchar *)obj->work_pt1;
    if (wk->anime) sfAnimeControlDestruct(wk->anime);
    sfCharacterDestruct(&wk->chara);
    return 1;
}

/* ---------------------------------------------------------------- the way back into the flat */

/* Door 21 in the corridor, the front door of room 302: from here into the flat's scene 1. Eileen does not come along. After event 49, as long as
   EVENT_FRONT_DOOR_OPEN is not set, she leaves the game; otherwise she stays where she is. */
// XBOX 0x000e86c0 PC 0x004e55c0
static int ev_pasthome_cm24_to_3ldk_end(sfObj *obj)
{
    sgVec4 pos = { 500.0f, -10.426f, 700.0f };

    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM);
    PlayerSetNextStartPos(pos, 3.14f);
    if (EVENT_FLAG_CHECK(EVENT_CM21_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) EileenDelete();
    else EileenSetAlone();
    DoorSeCallOpenInstantly(DOOR_MAT_WOOD);
    DoorSeCallCloseReserve(DOOR_MAT_WOOD);
    return 1;
}
_EventDriver ev_pasthome_cm24_to_3ldk = { 0, 0, 0, 0, 0, ev_pasthome_cm24_to_3ldk_end };

/* ---------------------------------------------------------------- "ch00", scene 16: a naked doll like a baby, on its back, half a meter above the
   floor */

// XBOX 0x000e8750 PC 0x004e5640
int ev_pasthome_cm16_ch00_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0xff, 6), PAST_FILE(0xff, 7), 0, 0 };
    sgVec4 pos = { 65.27417f, -100.05072f, -431.50488f };
    sgVec4 rot = { 0.0f, 0.687176f, 0.0f, 0.726491f };

    ev_cmn_bg_char_init(obj, &dat);
    ev_cmn_bg_char_SetPos(obj, pos);
    ev_cmn_bg_char_SetRot(obj, rot);
    return 1;
}

// XBOX 0x000e8800 PC 0x004e56d0
int ev_pasthome_cm16_ch00_exec(sfObj *obj)
{
    ev_cmn_bg_char_exec(obj);
    return 1;
}

// XBOX 0x000e7ed0 PC 0x004e56f0
int ev_pasthome_cm16_ch00_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

// XBOX 0x000dede0 PC 0x004e5710
int ev_pasthome_cm16_ch00_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- 204 to 209: six dark figures, each hanging on a chain ("father" is the
   developers' word). One moans every 10 seconds until Henry touches it. Then it speaks, with subtitles, and fades away while it does: what is heard
   is a quarrel about a baby, and the way its parents left. The event is over as soon as it is touched, and sets the event flag; all that follows is
   done by the figure's object. If Henry leaves the scene meanwhile, the figure is gone when he comes back. */

typedef struct {
    int model_id;                               /* 00 */
    int emt_id;                                 /* 04 */
    sgVec4 pos;                                 /* 08 */
    sgVec4 rot;                                 /* 18 */
    int se_id;                                  /* 28 the stream with what it says; 0: nothing */
    _SubtitleMessageData *subtitle;             /* 2c */
    int flag;                                   /* 30 FATHER_FLAG_... */
} FatherData;                                   /* 0x34 bytes */
typedef struct {
    sgVec4 *hitpoly;                            /* 00 the round wall about it: wk_hitpoly_father */
    int maphit_id;                              /* 04 */
    float alpha;                                /* 08 1 to 0: how much is still to be seen */
    float counter;                              /* 0c seconds since it last moaned */
    int draw_flag;                              /* 10 0: it is not to be seen any more, and not in the way */
    int subtitle_flag;                          /* 14 not used */
    int slot;                                   /* 18 of the moan; -1: none */
} _sfEvFather;                                  /* 0x1c bytes */
enum {                                          /* sfObj.step */
    FATHER_STEP_INIT, FATHER_STEP_WAIT, FATHER_STEP_TOUCHED, FATHER_STEP_LOAD, FATHER_STEP_SPEAK, FATHER_STEP_END, FATHER_STEP_GONE
};
#define FATHER_MAX 6
#define FATHER_SE 0xccb5                        /* the moan */
#define FATHER_VERTEX 8                         /* the faces of the round wall */

/* "Oh, shut the hell up! You can't blame it all on me!" "I told you we shouldn't have a baby, didn't I?!" "Anyway, let's get outta here... I can't
   stand it anymore..." "Stupid little crybaby..." "If that super hears him, we're in trouble. There's something about that guy..." "I just don't
   like the look of him..." "Hurry up -- get packed!" */
static _SubtitleMessageData ev_204_mes[] = { { MES_PACK_PAST_HOME, 166, 4.0f }, { -2, -1 } };
static _SubtitleMessageData ev_205_mes[] = { { MES_PACK_PAST_HOME, 167, 3.5f }, { -2, -1 } };
static _SubtitleMessageData ev_206_mes[] = { { MES_PACK_PAST_HOME, 168, 4.0f }, { -2, -1 } };
static _SubtitleMessageData ev_207_mes[] = { { MES_PACK_PAST_HOME, 169, 2.0f }, { -2, -1 } };
static _SubtitleMessageData ev_208_mes[] = { { MES_PACK_PAST_HOME, 170, 5.0f }, { MES_PACK_PAST_HOME, 171, 2.5f }, { -2, -1 } };
static _SubtitleMessageData ev_209_mes[] = { { MES_PACK_PAST_HOME, 172, 2.7f }, { -2, -1 } };
/* by sfObj.kind. Kinds 0 and 3 hang in scene 2, 1 in scene 10, 2 in scene 4, 4 in scene 5, 5 in scene 6 */
static FatherData father_data[FATHER_MAX] = {
    { PAST_FILE(0xf1, 5), PAST_FILE(0xf1, 6), { 220.0f, -180.0f, -202.07324f, 0.0f },
      { 0.0f, -0.382684f, 0.0f, 0.92388f }, 0x762b, ev_204_mes, FATHER_FLAG_204 },
    { PAST_FILE(0xf9, 5), PAST_FILE(0xf9, 6), { -1440.0f, -80.0f, 720.0f, 0.0f },
      { 0.0f, 0.980785f, 0.0f, 0.19509f }, 0x762c, ev_205_mes, FATHER_FLAG_205 },
    { PAST_FILE(0xf3, 5), PAST_FILE(0xf3, 6), { -220.323f, -130.0f, -8.817139f, 0.0f },
      { 0.0f, 0.555571f, 0.0f, 0.831469f }, 0x762d, ev_206_mes, FATHER_FLAG_206 },
    { PAST_FILE(0xf1, 5), PAST_FILE(0xf1, 6), { 60.0f, -180.0f, 8460.0f, 0.0f },
      { 0.0f, 0.980785f, 0.0f, -0.19509f }, 0x762e, ev_207_mes, FATHER_FLAG_207 },
    { PAST_FILE(0xf4, 5), PAST_FILE(0xf4, 6), { -525.0f, -100.0f, -60.0f, 0.0f },
      { 0.0f, 0.83147f, 0.0f, 0.55557f }, 0x762f, ev_208_mes, FATHER_FLAG_208 },
    { PAST_FILE(0xf5, 5), PAST_FILE(0xf5, 6), { 400.0f, -80.0f, -1040.0f, 0.0f },
      { 0.0f, -0.555571f, 0.0f, 0.831469f }, 0x7630, ev_209_mes, FATHER_FLAG_209 }
};
static sgVec4 wk_hitpoly_father[FATHER_MAX][FATHER_VERTEX * 2 * 4];             /* each face twice, for both sides; four corners */
static sfObj *obj_father[FATHER_MAX];           /* the figures of this scene, for the event of the touch */

// XBOX 0x000e8820 PC 0x004e5730
int ev_pasthome_cm_father_init(sfObj *obj)
{
    static float r = 60.0f;
    FatherData *fd;
    _sfEvFather *wk;
    sgPolygon *pol;

    fd = &father_data[obj->kind];
    wk = (_sfEvFather *)sfObjWorkAllocateAlign16(obj, sizeof(_sfEvFather));
    obj->work_pt0 = (sfWork *)wk;
    wk->hitpoly = wk_hitpoly_father[obj->kind];
    pol = (sgPolygon *)wk->hitpoly;
    wk->alpha = 1.0f;
    ev_pasthome_bg_char_init(obj, fd->model_id, fd->emt_id, 0, 0, fd->pos, fd->rot);
    sfMaphitMovesCreateCylinder(pol, fd->pos, r, -METER(3.0f), 0.0f, FATHER_VERTEX, MH_MATERIAL_NIKU);
    wk->maphit_id = sfMaphitMovesEntry(pol, FATHER_VERTEX * 2);
    obj_father[obj->kind] = obj;
    return 1;
}

// XBOX 0x000e8930 PC 0x004e5830
static void ev_pasthome_cm_father_set_transparency(sfObj *obj)
{
    _sfEvFather *wk;
    int a;

    wk = (_sfEvFather *)obj->work_pt0;
    a = ftoi(128.0f * wk->alpha);
    sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
}

static void ev_pasthome_cm_father_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

// XBOX 0x000e8970 PC 0x004e58b0
int ev_pasthome_cm_father_exec(sfObj *obj)
{
    _sfEvFather *wk;
    FatherData *fd;

    wk = (_sfEvFather *)obj->work_pt0;
    fd = &father_data[obj->kind];
    switch (obj->step) {
    case FATHER_STEP_INIT:
        wk->alpha = 1.0f;
        if (EVENT_FLAG_CHECK(fd->flag)) {
            wk->draw_flag = 0;
            obj->step = FATHER_STEP_GONE;
            break;
        }
        wk->counter = 8.0f;                     /* the first moan after 2 seconds */
        wk->slot = -1;
        obj->step++;
    /* fall through */
    case FATHER_STEP_WAIT:
        wk->draw_flag = 1;
        wk->counter += sfSysEnvSPF();
        if (wk->counter > 10.0f) {
            wk->slot = sfSePosCallEx(FATHER_SE, 1.1f, fd->pos, 0, 0, SE_RANGE, 1);
            wk->counter = 0.0f;
        }
        if (wk->slot != -1) sfSePosChangeEx(FATHER_SE, 1.0f, fd->pos, 0, 0, SE_RANGE, wk->slot);
        break;
    case FATHER_STEP_TOUCHED:                   /* set by ev_pasthome_cm_father_touch_end */
        if (fd->se_id) StreamReady(fd->se_id, SD_TRACK_AUTO);
        if (fd->subtitle) {
            PlayableSubtitleHandlerInit();
            PlayableSubtitleMessageDataInit(fd->subtitle);
        }
        EVENT_FLAG_ON(EVENT_CM_FATHER_TOUCHED);
        obj->step = FATHER_STEP_LOAD;
    /* fall through */
    case FATHER_STEP_LOAD:
        if (StreamReadyOK()) obj->step = FATHER_STEP_SPEAK;
        break;
    case FATHER_STEP_SPEAK:
        StreamPlay();
        wk->alpha -= 0.025f;                    /* gone after 40 frames; the voice goes on */
        if (wk->alpha < 0.0f) {
            wk->draw_flag = 0;
            wk->alpha = 0.0f;
        }
        if (PlayableSubtitleCall() && StreamIsPlayEnd(fd->se_id)) obj->step = FATHER_STEP_END;
        break;
    case FATHER_STEP_END:
        obj->step = FATHER_STEP_GONE;
        PlayableSubtitleEnd();
        break;
    case FATHER_STEP_GONE:
        GameObjEntryCharacter(obj, 0);
        break;
    }

    if (wk->draw_flag) {
        GameObjSetPreRenderFunc(obj, ev_pasthome_cm_father_set_transparency);
        GameObjSetPostRenderFunc(obj, ev_pasthome_cm_father_reset_transparency);
    }

    /* the round wall, 0.3 m about the chain and 3 m high; under the floor when the figure is gone */
    {
        sgVec4 pos;
        sgVectorCopy(pos, fd->pos);
        pos[1] += METER(1.0f);
        if (!wk->draw_flag) pos[1] += METER(4.0f);
        sfMaphitMovesCreateCylinder((sgPolygon *)wk->hitpoly, pos, 60.0f, -METER(3.0f), 0.0f, FATHER_VERTEX, MH_MATERIAL_NIKU);
    }
    return 1;
}

int ev_pasthome_cm_father_draw(sfObj *obj)
{
    ev_pasthome_bg_char_draw(obj);
    return 1;
}

// XBOX 0x000e8be0 PC 0x004e5b10
int ev_pasthome_cm_father_end(sfObj *obj)
{
    FatherData *fd;
    _sfEvFather *wk;

    fd = &father_data[obj->kind];
    wk = (_sfEvFather *)obj->work_pt0;
    ev_pasthome_bg_char_end(obj);
    sfSdStop(fd->se_id, SD_FADE_0_5_SEC);
    sfMaphitMovesRemove(wk->maphit_id);
    PlayableSubtitleEnd();
    return 1;
}

/* Henry has touched it: this comes when the event ends, and that is at once, for it has no exec. The event flag is set just before. */
// XBOX 0x000e8c50 PC 0x004e5b80
static int ev_pasthome_cm_father_touch_end(sfObj *obj)
{
    obj_father[obj->kind]->step = FATHER_STEP_TOUCHED;
    return 1;
}

#define EV_FATHER(no) { no, ev_cmn_trgchk_mcd, 0, 0, 0, ev_pasthome_cm_father_touch_end }
_EventDriver ev_pasthome_cm02_204 = EV_FATHER(204);
_EventDriver ev_pasthome_cm02_205 = EV_FATHER(205);
_EventDriver ev_pasthome_cm02_206 = EV_FATHER(206);
_EventDriver ev_pasthome_cm02_207 = EV_FATHER(207);
_EventDriver ev_pasthome_cm02_208 = EV_FATHER(208);
_EventDriver ev_pasthome_cm02_209 = EV_FATHER(209);

/* ---------------------------------------------------------------- the six chains before door 3 in scene 3, one for each figure; sfObj.kind says
   which. ev_pasthome0_cm03_212 (ev_pasthome0_text.c) counts the same flags for its text */

typedef struct {
    int model;                                  /* 00 */
    int emt;                                    /* 04 */
    int flag;                                   /* 08 FATHER_FLAG_... of its figure: the chain is gone */
    sgVec4 pos;                                 /* 0c */
} ChainData;                                    /* 0x1c bytes */
static ChainData chain_data[FATHER_MAX] = {
    { PAST_FILE(0xf2, 5), PAST_FILE(0xf2, 11), FATHER_FLAG_204, { 555.8845f, -645.9142f, -276.5708f, 0.0f } },
    { PAST_FILE(0xf2, 6), PAST_FILE(0xf2, 12), FATHER_FLAG_205, { 508.65283f, -546.3808f, -292.4331f, 0.0f } },
    { PAST_FILE(0xf2, 7), PAST_FILE(0xf2, 13), FATHER_FLAG_206, { 479.8335f, -523.10956f, -261.35742f, 0.0f } },
    { PAST_FILE(0xf2, 8), PAST_FILE(0xf2, 14), FATHER_FLAG_207, { 439.47974f, -587.3921f, -280.0293f, 0.0f } },
    { PAST_FILE(0xf2, 9), PAST_FILE(0xf2, 15), FATHER_FLAG_208, { 430.82373f, -613.6006f, -285.23584f, 0.0f } },
    { PAST_FILE(0xf2, 10), PAST_FILE(0xf2, 16), FATHER_FLAG_209, { 459.95557f, -470.135f, -259.1089f, 0.0f } }
};

// XBOX 0x000e8c80 PC 0x004e5bb0
int ev_pasthome_cm03_chain_init(sfObj *obj)
{
    ChainData *cd;
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    cd = &chain_data[obj->kind];
    ev_pasthome_bg_obj_init(obj, cd->model, cd->emt, cd->pos, rot);
    return 1;
}

int ev_pasthome_cm03_chain_exec(sfObj *obj)
{
    ChainData *cd = &chain_data[obj->kind];
    if (!EVENT_FLAG_CHECK(cd->flag)) ev_pasthome_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000e8ce0 PC 0x004e5c10
int ev_pasthome_cm03_chain_draw(sfObj *obj)
{
    ChainData *cd;
    cd = &chain_data[obj->kind];
    if (!EVENT_FLAG_CHECK(cd->flag)) ev_pasthome_bg_obj_draw(obj);
    return 1;
}

int ev_pasthome_cm03_chain_end(sfObj *obj)
{
    ev_pasthome_bg_obj_end(obj);
    return 1;
}

/* 213 may begin when all six chains are gone (event_flag_table_pasthome.c), and starts again and again while Henry is near door 3, on either side of
   it. It lets him through the door as long as Eileen is with him; without her the text of ev_pasthome0_cm03_213 comes ("I can't just leave Eileen all
   alone..."). Once he has the umbilical cord she is gone, and the door stays open. */
// XBOX 0x000e8d40 PC 0x004e5c70
static int ev_pasthome0_cm03_213_check_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_CM_CORD_TAKEN)) {
        EVENT_FLAG_ON(EVENT_CM_DOOR3_OPEN);
    } else {
        if (EileenIsWithHenry()) EVENT_FLAG_ON(EVENT_CM_DOOR3_OPEN);
        else EVENT_FLAG_OFF(EVENT_CM_DOOR3_OPEN);
    }
    return 1;
}
_EventDriver ev_pasthome0_cm03_213_check = { 213, 0, 0, ev_pasthome0_cm03_213_check_exec };

/* ---------------------------------------------------------------- things that only stand or lie there */

/* the door of flat 105 in scene 9 */
// XBOX 0x000e8d80 PC 0x004e5cb0
int ev_pasthome_cm09_bdoor_init(sfObj *obj)
{
    sgVec4 pos = { 260.0f, 0.0f, 1040.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    ev_pasthome_bg_obj_init(obj, PAST_FILE(0xf8, 5), PAST_FILE(0xf8, 6), pos, rot);
    return 1;
}

int ev_pasthome_cm09_bdoor_exec(sfObj *obj)
{
    ev_pasthome_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000d11d0 PC 0x004e5d30
int ev_pasthome_cm09_bdoor_draw(sfObj *obj)
{
    ev_pasthome_bg_obj_draw(obj);
    return 1;
}

// XBOX 0x000e8e00 PC 0x004e5d50
int ev_pasthome_cm09_bdoor_end(sfObj *obj)
{
    ev_pasthome_bg_obj_end(obj);
    return 1;
}

/* the door of room 302 in the corridor of scene 24 */
// XBOX 0x000e8e20 PC 0x004e5d70
int ev_pasthome_cm24_bdoor_init(sfObj *obj)
{
    sgVec4 pos = { -344.0f, 0.0f, 3924.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    ev_pasthome_bg_obj_init(obj, PAST_FILE(0x106, 5), PAST_FILE(0x106, 9), pos, rot);
    return 1;
}

int ev_pasthome_cm24_bdoor_exec(sfObj *obj)
{
    ev_pasthome_bg_obj_exec(obj);
    return 1;
}

int ev_pasthome_cm24_bdoor_draw(sfObj *obj)
{
    ev_pasthome_bg_obj_draw(obj);
    return 1;
}

int ev_pasthome_cm24_bdoor_end(sfObj *obj)
{
    ev_pasthome_bg_obj_end(obj);
    return 1;
}

/* the sketchbook on the floor of scene 1, until event 55 is over. ev_pasthome0_cm01_202 is its text: "Walter's...father...?" */
// XBOX 0x000e8ea0 PC 0x004e5df0
int ev_pasthome_cm01_skbook_init(sfObj *obj)
{
    sgVec4 pos = { 86.0f, -2.0f, 200.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    ev_pasthome_bg_obj_init(obj, PAST_FILE(0xf0, 8), PAST_FILE(0xf0, 6), pos, rot);
    return 1;
}

int ev_pasthome_cm01_skbook_exec(sfObj *obj)
{
    ev_pasthome_bg_obj_exec(obj);
    return 1;
}

// XBOX 0x000e8f20 PC 0x004e5e70
int ev_pasthome_cm01_skbook_draw(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_CM01_DEMO_OVER)) ev_pasthome_bg_obj_draw(obj);
    return 1;
}

int ev_pasthome_cm01_skbook_end(sfObj *obj)
{
    ev_pasthome_bg_obj_end(obj);
    return 1;
}

/* the door of one of the tenants' lockers in scene 1 */
// XBOX 0x000e8f50 PC 0x004e5ea0
int ev_pasthome_cm01_cls_init(sfObj *obj)
{
    _evCmnBgObjData dat = { PAST_FILE(0xf0, 9), PAST_FILE(0xf0, 7), 0 };
    ev_cmn_bg_obj_init(obj, &dat);
    return 1;
}

/* ---------------------------------------------------------------- th, wm and ob in the long scenes 11, 12 and 24: what hangs or lies in the
   corridor. Each scene has two sets, one on each side of a line across the corridor, and a set is only shown while the player is on the other side
   of the line. Why it was made so is not known.
     scene 11: th before the line: bundles wrapped in cloth, on ropes; wm behind it: red bundles on the floor
     scene 12: th before the line: six wrapped bundles on ropes; ob behind it: cages of wire mesh
     scene 24: wm before the line, twice: red bundles on the floor; th behind it: cages of wire mesh
   One more thing stands between them because the scenes' order has it there: hiseki, scene 3. */

#define CM_LINE_Z METER(13.5f)                  /* where the line is in scenes 11 and 24 */
#define CM12_LINE_Z METER(14.25f)               /* and in scene 12 */

// XBOX 0x000e8f90 PC 0x004e5ee0
int ev_pasthome_cm11_th_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0xfa, 5), PAST_FILE(0xfa, 8), 0, PAST_FILE(0xfa, 7) };
    ev_cmn_bg_char_init(obj, &dat);
    return 1;
}

// XBOX 0x000e8fd0 PC 0x004e5f20
int ev_pasthome_cm11_th_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] > CM_LINE_Z ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm11_th_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm11_th_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

// XBOX 0x000e9020 PC 0x004e5f70
int ev_pasthome_cm11_wm_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0xfa, 6), PAST_FILE(0xfa, 9), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

int ev_pasthome_cm11_wm_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] < CM_LINE_Z ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm11_wm_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm11_wm_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* "hiseki", scene 3: a sheet of paper with a drawn figure, on the floor from film 12 on. ev_pasthome0_cm15_215 is its text: "This woman... Is this
   Eileen...?" The scene's table gives it ev_cmn_bg_obj_exec in the place of an end function, so the bone is never taken down; it hangs on no other
   bone, and nothing comes of it. */
// XBOX 0x000e90a0 PC 0x004e5fa0
int ev_pasthome_cm15_hiseki_init(sfObj *obj)
{
    _evCmnBgObjData dat = { PAST_FILE(0xf2, 26), PAST_FILE(0xf2, 27), 0 };
    ev_cmn_bg_obj_init(obj, &dat);
    return 1;
}

// XBOX 0x000e90e0 PC 0x004e5fe0
int ev_pasthome_cm15_hiseki_draw(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_CM_FILM_OVER)) ev_cmn_bg_obj_draw(obj);
    return 1;
}

// XBOX 0x000e9100 PC 0x004e6000
int ev_pasthome_cm12_th_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0xfb, 18), PAST_FILE(0xfb, 9), 0, 0 };
    ev_cmn_bg_char_init(obj, &dat);
    return 1;
}

// XBOX 0x000e9140 PC 0x004e6040
int ev_pasthome_cm12_th_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] > CM12_LINE_Z ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm12_th_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm12_th_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

// XBOX 0x000e9190 PC 0x004e6090
int ev_pasthome_cm12_ob_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0xfb, 16), PAST_FILE(0xfb, 8), 0, PAST_FILE(0xfb, 17) };
    sgVec4 rot = { 0.0f, 1.0f, 0.0f, 0.0f };
    ev_cmn_bg_char_init(obj, &dat);
    ev_cmn_bg_char_SetRot(obj, rot);
    return 1;
}

// XBOX 0x000e9200 PC 0x004e6100
int ev_pasthome_cm12_ob_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] < CM12_LINE_Z ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm12_ob_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm12_ob_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

// XBOX 0x000e9250 PC 0x004e6150
int ev_pasthome_cm24_th_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0x106, 8), PAST_FILE(0x106, 11), 0, PAST_FILE(0x106, 7) };
    sgVec4 rot = { 0.0f, 0.996839f, 0.0f, 0.079444f };
    ev_cmn_bg_char_init(obj, &dat);
    ev_cmn_bg_char_SetRot(obj, rot);
    return 1;
}

// XBOX 0x000e9050 PC 0x004e61c0
int ev_pasthome_cm24_th_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] < CM_LINE_Z ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm24_th_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm24_th_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

// XBOX 0x000e92d0 PC 0x004e6210
int ev_pasthome_cm24_wm_init(sfObj *obj)
{
    _evBgCharData dat = { PAST_FILE(0x106, 6), PAST_FILE(0x106, 10), 0, 0 };
    return ev_cmn_bg_char_init(obj, &dat);
}

// XBOX 0x000e9300 PC 0x004e6240
int ev_pasthome_cm24_wm_exec(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    ev_cmn_bg_char_DispSwitch(obj, pos[2] > CM_LINE_Z && !EVENT_FLAG_CHECK(EVENT_CM_CORD_TAKEN) ? 1 : 0);
    ev_cmn_bg_char_exec(obj);
    return 1;
}

int ev_pasthome_cm24_wm_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_pasthome_cm24_wm_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* ---------------------------------------------------------------- 203: a child that calls for his father, and a telephone ("psthome" is the
   developers') */

#define EVENT_CM_CHILD_HEARD 1134               /* event 203 has run once */

/* "Dad... Dad... Where's Dad...?" "Dad... I can't see your face..." */
static _SubtitleMessageData ev_203_mes[] = { { MES_PACK_PAST_HOME, 162, 6.0f }, { MES_PACK_PAST_HOME, 163, 4.0f }, { -2, -1 } };
static int f_Childscry;                         /* 1: the voice with its words, 0: CHILDSCRY_BGM */
#define CHILDSCRY_STREAM 0x7631
#define CHILDSCRY_BGM 0x4e8f                    /* what it sounds like is not known */

/* 203, in scenes 1, 3, 7 and 8, until Henry has the umbilical cord. Not between the first touch of a figure and the demo of scene 1, and not
   where Henry is more than 3 m up. It runs until the scene ends, and only then is its flag set: so the words are heard in the first of these scenes,
   and later only CHILDSCRY_BGM. */

// XBOX 0x000e9360 PC 0x004e62a0
static int ev_psthome0_203_trgchk(sfObj *obj)
{
    sgVec4 pos;
    PlayerGetPos(pos, 0);
    if (EVENT_FLAG_CHECK(EVENT_CM_FATHER_TOUCHED) && !EVENT_FLAG_CHECK(EVENT_CM01_DEMO_OVER)) return 0;
    if (pos[1] > -METER(3.0f)) return 1;
    return 0;
}

// XBOX 0x000e93b0 PC 0x004e62f0
static int ev_psthome0_203_init(sfObj *obj)
{
    f_Childscry = 0;
    if (!EVENT_FLAG_CHECK(EVENT_CM_CHILD_HEARD)) {
        PlayableSubtitleHandlerInit();
        PlayableSubtitleMessageDataInit(ev_203_mes);
        f_Childscry = 1;
        StreamReady(CHILDSCRY_STREAM, SD_TRACK_AUTO);
    } else {
        sfSdCallEx(CHILDSCRY_BGM, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
    }
    return 1;
}

// XBOX 0x000e9420 PC 0x004e6360
static int ev_psthome0_203_exec(sfObj *obj)
{
    if (f_Childscry) {
        PlayableSubtitleCall();
        if (StreamReadyOK()) StreamPlay();
    }
    return 0;
}

// XBOX 0x000e9440 PC 0x004e6380
static int ev_psthome0_203_end(sfObj *obj)
{
    if (f_Childscry) {
        PlayableSubtitleEnd();
        sfSdStop(CHILDSCRY_STREAM, SD_FADE_0_5_SEC);
    } else {
        sfSdStop(CHILDSCRY_BGM, SD_FADE_0_5_SEC);
    }
    return 1;
}

#define RINGING_STEP_BEGIN 0
#define RINGING_STEP_RINGS 1

/* A telephone rings somewhere, in nearly every scene of this world, from film 12 on. It never ends by itself. */
// XBOX 0x000e9480 PC 0x004e63c0
static int ev_psthome0_curse_ringing_exec(sfObj *obj)
{
    static int slot_id;

    switch (obj->step) {
    case RINGING_STEP_BEGIN:                    /* until the film is over */
        slot_id = -1;
        if (EVENT_FLAG_CHECK(EVENT_CM_FILM_OVER)) {
            slot_id = sfSeCallEx(SE_PHONE_RINGS, 1.0f, 0.0f, 0, 1);
            obj->step++;
        }
        break;
    case RINGING_STEP_RINGS:
        sfSeChangeEx(SE_PHONE_RINGS, 1.0f, 0.0f, 0, slot_id);
        break;
    }
    return 0;
}
_EventDriver ev_psthome0_203 = {
    203, ev_psthome0_203_trgchk, ev_psthome0_203_init, ev_psthome0_203_exec, 0, ev_psthome0_203_end
};
_EventDriver ev_psthome0_curse_ringing = { 0, 0, 0, ev_psthome0_curse_ringing_exec };

/* ---------------------------------------------------------------- the walls: red flesh that lies over the scene's own walls and floors, half
   transparent and moving. CmXXWallConstructN makes piece N of scene XX, with its place in pos_cmXX and its files in w_cmXX. Piece 4 of scene 1 has
   both, but no function. All are run, drawn and taken down by CmWallExec, CmWallDraw and CmWallDestruct */

static sgVec4 b_wall_hitpoly[4] = {             /* nothing uses it */
    { 72.0f, 0.000122f, 589.99994f, 0.0f },
    { 390.0f, 0.000122f, 589.99994f, 0.0f },
    { 390.0f, -360.00012f, 589.99994f, 0.0f },
    { 72.0f, -360.00012f, 589.99994f, 0.0f }
};
typedef struct { unsigned int model, emt, anm; } WallData;      /* files: model, texture, animation */
typedef struct { sfCharacter chara; } CmWallWork;               /* 0xf0 bytes */

static const WallData w_cm01[5] = {
    { PAST_FILE(0xf0, 15), PAST_FILE(0xf0, 10), PAST_FILE(0xf0, 16) },
    { PAST_FILE(0xf0, 17), PAST_FILE(0xf0, 11), PAST_FILE(0xf0, 18) },
    { PAST_FILE(0xf0, 19), PAST_FILE(0xf0, 12), PAST_FILE(0xf0, 20) },
    { PAST_FILE(0xf0, 21), PAST_FILE(0xf0, 13), PAST_FILE(0xf0, 22) },
    { PAST_FILE(0xf0, 23), PAST_FILE(0xf0, 14), PAST_FILE(0xf0, 24) }
};
static const sgVec4 pos_cm01[5] = {
    { -2.858246f, -866.42487f, 1300.2378f, 0.0f },
    { -1079.9519f, -866.42487f, -97.85254f, 0.0f },
    { 890.16345f, -723.65314f, -187.1128f, 0.0f },
    { 568.5706f, -209.85199f, 241.05371f, 0.0f },
    { 665.42377f, -1777.2009f, 1300.2378f, 0.0f }
};

// XBOX 0x000e94f0 PC 0x004e6430
static void wall_construct_cm01(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm01[index].model), sfFileArcGetAddress(w_cm01[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm01[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm01[index]);
    }
}

// XBOX 0x000e9560 PC 0x004e64a0
void Cm01WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm01(wk, 0);
    }
}

// XBOX 0x000e9590 PC 0x004e64d0
void Cm01WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm01(wk, 1);
    }
}

// XBOX 0x000e95d0 PC 0x004e6510
void Cm01WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm01(wk, 2);
    }
}

// XBOX 0x000e9610 PC 0x004e6550
void Cm01WallConstruct5(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm01(wk, 4);
    }
}

static const WallData w_cm02[4] = {
    { PAST_FILE(0xf1, 11), PAST_FILE(0xf1, 7), PAST_FILE(0xf1, 12) },
    { PAST_FILE(0xf1, 13), PAST_FILE(0xf1, 8), PAST_FILE(0xf1, 14) },
    { PAST_FILE(0xf1, 15), PAST_FILE(0xf1, 9), PAST_FILE(0xf1, 16) },
    { PAST_FILE(0xf1, 17), PAST_FILE(0xf1, 10), PAST_FILE(0xf1, 18) }
};
static const sgVec4 pos_cm02[4] = {
    { 0.0f, 0.0f, 1138.417f, 0.0f },
    { 0.0f, 0.0f, 3837.8003f, 0.0f },
    { 0.0f, 0.0f, 7712.4277f, 0.0f },
    { -2108.27f, 0.0f, -5.146484f, 0.0f }
};

// XBOX 0x000e9650 PC 0x004e6590
static void wall_construct_cm02(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm02[index].model), sfFileArcGetAddress(w_cm02[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm02[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm02[index]);
    }
}

// XBOX 0x000e96c0 PC 0x004e6600
void Cm02WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm02(wk, 0);
    }
}

// XBOX 0x000e96f0 PC 0x004e6630
void Cm02WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm02(wk, 1);
    }
}

// XBOX 0x000e9730 PC 0x004e6670
void Cm02WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm02(wk, 2);
    }
}

// XBOX 0x000e9770 PC 0x004e66b0
void Cm02WallConstruct4(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm02(wk, 3);
    }
}

static const WallData w_cm03[3] = {
    { PAST_FILE(0xf2, 20), PAST_FILE(0xf2, 17), PAST_FILE(0xf2, 21) },
    { PAST_FILE(0xf2, 22), PAST_FILE(0xf2, 18), PAST_FILE(0xf2, 23) },
    { PAST_FILE(0xf2, 24), PAST_FILE(0xf2, 19), PAST_FILE(0xf2, 25) }
};
static const sgVec4 pos_cm03[3] = {
    { 0.0f, 0.0f, 1819.374f, 0.0f },
    { 0.0f, 0.0f, 3837.8003f, 0.0f },
    { 1598.0311f, 0.0f, -5.146484f, 0.0f }
};

// XBOX 0x000e97b0 PC 0x004e66f0
static void wall_construct_cm03(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm03[index].model), sfFileArcGetAddress(w_cm03[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm03[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm03[index]);
    }
}

// XBOX 0x000e9820 PC 0x004e6760
void Cm03WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm03(wk, 0);
    }
}

// XBOX 0x000e9850 PC 0x004e6790
void Cm03WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm03(wk, 1);
    }
}

// XBOX 0x000e9890 PC 0x004e67d0
void Cm03WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm03(wk, 2);
    }
}

static const WallData w_cm11[4] = {
    { PAST_FILE(0xfa, 14), PAST_FILE(0xfa, 10), PAST_FILE(0xfa, 15) },
    { PAST_FILE(0xfa, 16), PAST_FILE(0xfa, 11), PAST_FILE(0xfa, 17) },
    { PAST_FILE(0xfa, 18), PAST_FILE(0xfa, 12), PAST_FILE(0xfa, 19) },
    { PAST_FILE(0xfa, 20), PAST_FILE(0xfa, 13), PAST_FILE(0xfa, 21) }
};
static const sgVec4 pos_cm11[4] = {
    { 0.0f, 0.0f, 1138.417f, 0.0f },
    { 0.0f, 0.0f, 3837.8003f, 0.0f },
    { 0.0f, 0.0f, 7712.4277f, 0.0f },
    { -2108.27f, 0.0f, -5.146484f, 0.0f }
};

// XBOX 0x000e98d0 PC 0x004e6810
static void wall_construct_cm11(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm11[index].model), sfFileArcGetAddress(w_cm11[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm11[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm11[index]);
    }
}

// XBOX 0x000e9940 PC 0x004e6880
void Cm11WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm11(wk, 0);
    }
}

// XBOX 0x000e9970 PC 0x004e68b0
void Cm11WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm11(wk, 1);
    }
}

// XBOX 0x000e99b0 PC 0x004e68f0
void Cm11WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm11(wk, 2);
    }
}

// XBOX 0x000e99f0 PC 0x004e6930
void Cm11WallConstruct4(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm11(wk, 3);
    }
}

static const WallData w_cm12[3] = {
    { PAST_FILE(0xfb, 10), PAST_FILE(0xfb, 5), PAST_FILE(0xfb, 11) },
    { PAST_FILE(0xfb, 12), PAST_FILE(0xfb, 6), PAST_FILE(0xfb, 13) },
    { PAST_FILE(0xfb, 14), PAST_FILE(0xfb, 7), PAST_FILE(0xfb, 15) }
};
static const sgVec4 pos_cm12[3] = {
    { 0.0f, 0.0f, 1138.417f, 0.0f },
    { 0.0f, 0.0f, 3837.8003f, 0.0f },
    { 684.2937f, -8.576904f, -36.7041f, 0.0f }
};

// XBOX 0x000e9a30 PC 0x004e6970
static void wall_construct_cm12(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm12[index].model), sfFileArcGetAddress(w_cm12[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm12[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm12[index]);
    }
}

// XBOX 0x000e9aa0 PC 0x004e69e0
void Cm12WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm12(wk, 0);
    }
}

// XBOX 0x000e9ad0 PC 0x004e6a10
void Cm12WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm12(wk, 1);
    }
}

// XBOX 0x000e9b10 PC 0x004e6a50
void Cm12WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm12(wk, 2);
    }
}

static const WallData w_cm24[4] = {
    { PAST_FILE(0x106, 16), PAST_FILE(0x106, 12), PAST_FILE(0x106, 17) },
    { PAST_FILE(0x106, 18), PAST_FILE(0x106, 13), PAST_FILE(0x106, 19) },
    { PAST_FILE(0x106, 20), PAST_FILE(0x106, 14), PAST_FILE(0x106, 21) },
    { PAST_FILE(0x106, 22), PAST_FILE(0x106, 15), PAST_FILE(0x106, 23) }
};
static const sgVec4 pos_cm24[4] = {
    { 0.0f, 0.0f, 1138.417f, 0.0f },
    { 0.0f, 0.0f, 3837.8003f, 0.0f },
    { 0.0f, 0.0f, 7712.4277f, 0.0f },
    { -2108.27f, 0.0f, -5.146484f, 0.0f }
};

// XBOX 0x000e9b50 PC 0x004e6a90
static void wall_construct_cm24(CmWallWork *wk, int index)
{
    sgAnime *anm;

    if (wk) {
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(w_cm24[index].model), sfFileArcGetAddress(w_cm24[index].emt));
        anm = sfCharacterAnime(&wk->chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(w_cm24[index].anm));
        sfCharacterSetTrans(&wk->chara, (float *)pos_cm24[index]);
    }
}

// XBOX 0x000e9bc0 PC 0x004e6b00
void Cm24WallConstruct1(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm24(wk, 0);
    }
}

// XBOX 0x000e9bf0 PC 0x004e6b30
void Cm24WallConstruct2(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm24(wk, 1);
    }
}

// XBOX 0x000e9c30 PC 0x004e6b70
void Cm24WallConstruct3(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm24(wk, 2);
    }
}

// XBOX 0x000e9c70 PC 0x004e6bb0
void Cm24WallConstruct4(sfObj *obj)
{
    CmWallWork *wk;

    if (obj) {
        wk = (CmWallWork *)sfObjWorkAllocateAlign16(obj, sizeof(CmWallWork));
        obj->work_pt0 = (sfWork *)wk;
        if (wk) wall_construct_cm24(wk, 3);
    }
}

// XBOX 0x000e9cb0 PC 0x004e6bf0
void CmWallExec(sfObj *obj)
{
    sgAnime *anm;
    if (obj) {
        anm = sfCharacterAnime(&((CmWallWork *)obj->work_pt0)->chara);
        sgAnimeProcess(anm);
    }
}

// XBOX 0x000e9ce0 PC 0x004e6c20
void CmWallDestruct(sfObj *obj)
{
    if (obj) sfCharacterDestruct(&((CmWallWork *)obj->work_pt0)->chara);
}

// XBOX 0x000e9d00 PC 0x004e6c40
void CmWallDraw(sfObj *obj)
{
    CmWallWork *wk;
    int a;

    if (obj) {
        wk = (CmWallWork *)obj->work_pt0;
        a = ftoi(128.0f * 0.65f);               /* 128 would hide what is behind */
        sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
        sfCharacterDraw(&wk->chara);
        sgTERenderStateResetGS_ALPHA();
        sgTERenderStateResetGS_TEST();
    }
}
