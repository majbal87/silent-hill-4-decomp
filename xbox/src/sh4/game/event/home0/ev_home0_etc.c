/* sh4/game/event/home0/ev_home0_etc.c: what moves in the apartments world, and events with functions of their own: the red papers that Henry puts
   into the crack of a door in scene 24, the sounds there, the locker of scene 1, the refrigerator of scene 5, the killer in scene 17, the footmarks
   in scene 24.

   The red papers are pages for room 302. Door 21 of scene 24 is its door in this world; what Henry puts into its crack lies inside room 302 when he is
   back there, and he can read it (ev_3ldk0_item.c: events 142 and 3069 to 3073). ev_cmn_redpaper_is_disp_ok (ev_cmn_func.c) decides for both sides:
   a paper is seen from the moment its event flag is set until he has taken the page in the flat. */
#include "ev_home0.h"
#include "sf_geometry.h"
#include "sf_collision.h"
#include "sg_terender.h"
#include "sg_anime.h"
#include "sf_filter.h"
#include "enemy.h"
#include "game_misc.h"
#include "game_misc_item.h"

/* sounds */
#define SE_FRIDGE_OPEN 0xc4e0
#define SE_LOCKER_OPEN 0xc4e3
#define SE_DOOR20_WITH_KEY 0xc4e4
#define SD_DOOR20 0x4efc                        /* a stream */

/* ---------------------------------------------------------------- a red paper is put into the crack of door 21 in scene 24. One event for each of
   the five that Henry finds; the first one is there from the beginning */

typedef struct {
    unsigned int timer;                         /* 0 counts to 1 */
    int fade_depth;                             /* 4 set to 0, never read */
    GameItem kind;                              /* 8 the paper */
} RedPaperSetWork;                              /* 0xc bytes */
#define PAPER_STEP_BEGIN  0
#define PAPER_STEP_CROUCH 1
#define PAPER_STEP_2      2
#define PAPER_STEP_PUT    3
#define PAPER_STEP_4      4
#define PAPER_STEP_TEXT   5
#define PAPER_STEP_GET_UP 6

// XBOX 0x000e4a10 PC 0x004e1930
static int ev_home0_ie24_141_init(sfObj *obj)
{
    RedPaperSetWork *wk;

    wk = (RedPaperSetWork *)sfObjWorkAllocateAlign16(obj, sizeof(RedPaperSetWork));
    obj->work_pt0 = (sfWork *)wk;
    if (wk) wk->fade_depth = 0;
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

/* He crouches, puts the paper there (flag: from now on it is seen), the message comes, he loses the item and gets up. */
// XBOX 0x000e4a50 PC 0x004e1970
static int ev_home0_ie24_141_exec_base(sfObj *obj, GameItem kind, unsigned short flag)
{
    int rtv = 0;
    RedPaperSetWork *wk;

    wk = (RedPaperSetWork *)obj->work_pt0;
    if (wk) {
        switch (obj->step) {
        case PAPER_STEP_BEGIN:
            PlayerUISetCrouchMotionStart();
            wk->kind = kind;
            obj->step++;
            break;
        case PAPER_STEP_CROUCH:                 /* until he is down */
            if (PlayerUIItemMotionGetStatus() == ITEM_MOTION_STAT_GETTING) obj->step++;
            break;
        case PAPER_STEP_2:                      /* this and PAPER_STEP_4 only pass a frame */
            obj->step++;
            break;
        case PAPER_STEP_PUT:
            if (++wk->timer > 0) {              /* at once */
                EVENT_FLAG_ON(flag);
                wk->timer = 0;
                obj->step++;
            }
            break;
        case PAPER_STEP_4:
            obj->step++;
            break;
        case PAPER_STEP_TEXT:
            if (ev_cmn_exec_mcd(obj)) {
                miscItemmenuEraseItemByKind(wk->kind);
                obj->step++;
            }
            break;
        case PAPER_STEP_GET_UP:
            if (PlayerUISetItemMotionEnd() == 1) rtv = 1;
            break;
        }
    }
    return rtv;
}

// XBOX 0x000e4b40 PC 0x004e1a60
static int ev_home0_ie24_141_2_exec(sfObj *obj) { return ev_home0_ie24_141_exec_base(obj, ITEM_RED_PAPER_2, EVENT_PAPER_2_IN_DOOR); }
// XBOX 0x000e4b60 PC 0x004e1a80
static int ev_home0_ie24_141_3_exec(sfObj *obj) { return ev_home0_ie24_141_exec_base(obj, ITEM_RED_PAPER_3, EVENT_PAPER_3_IN_DOOR); }
// XBOX 0x000e4b80 PC 0x004e1aa0
static int ev_home0_ie24_141_4_exec(sfObj *obj) { return ev_home0_ie24_141_exec_base(obj, ITEM_TORN_RED_PAPER_1, EVENT_PAPER_4_IN_DOOR); }
// XBOX 0x000e4ba0 PC 0x004e1ac0
static int ev_home0_ie24_141_5_exec(sfObj *obj) { return ev_home0_ie24_141_exec_base(obj, ITEM_TORN_RED_PAPER_2, EVENT_PAPER_5_IN_DOOR); }
// XBOX 0x000e4bc0 PC 0x004e1ae0
static int ev_home0_ie24_141_6_exec(sfObj *obj) { return ev_home0_ie24_141_exec_base(obj, ITEM_TORN_RED_PAPER_MISS, EVENT_PAPER_6_IN_DOOR); }
static int ev_home0_ie24_141_end(sfObj *obj) { return 1; }

/* The first number is the event flag, where the event's number (3065 to 3068, 3098) should stand. The flag tables do not know such events, so they
   may always begin, and the flag is set by the code above. */
#define EV_RED_PAPER(no, exec, msg) { no, 0, ev_home0_ie24_141_init, exec, 0, ev_home0_ie24_141_end, 0, { (int)(msg) } }
_EventDriver ev_home0_ie24_141_2 = EV_RED_PAPER(EVENT_PAPER_2_IN_DOOR, ev_home0_ie24_141_2_exec, MsgHome0_141a);
_EventDriver ev_home0_ie24_141_3 = EV_RED_PAPER(EVENT_PAPER_3_IN_DOOR, ev_home0_ie24_141_3_exec, MsgHome0_141a);
_EventDriver ev_home0_ie24_141_4 = EV_RED_PAPER(EVENT_PAPER_4_IN_DOOR, ev_home0_ie24_141_4_exec, MsgHome0_141b);
_EventDriver ev_home0_ie24_141_5 = EV_RED_PAPER(EVENT_PAPER_5_IN_DOOR, ev_home0_ie24_141_5_exec, MsgHome0_141b);
_EventDriver ev_home0_ie24_141_6 = EV_RED_PAPER(EVENT_PAPER_6_IN_DOOR, ev_home0_ie24_141_6_exec, MsgHome0_141b);

/* the papers in the crack of the door, all six of them */
typedef struct {
    sfCharacter chara;                          /* 00 */
    int kind;                                   /* f0 which one, RED_PAPER_...: ev_cmn_redpaper_is_disp_ok */
} RedPaperObj;                                  /* 0x100 bytes */
typedef struct { unsigned int model_id, tex_id; } RedPaperTbl;
static const RedPaperTbl tbl[RED_PAPER_NUM] = {             /* three whole ones, three torn ones */
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11) }, { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11) },
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11) }, { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13) },
    { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13) }, { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13) }
};

// XBOX 0x000e4be0 PC 0x004e1b00
static int ev_home0_ie24_redpaper_base_init(sfObj *obj, int kind)
{
    RedPaperObj *dst;
    const RedPaperTbl *src;
    GameObjFigureData *fig;
    sgVec4 pos;
    sgVec4 r;
    float rot;

    dst = (RedPaperObj *)sfObjWorkAllocateAlign16(obj, sizeof(RedPaperObj));
    obj->work_pt0 = (sfWork *)dst;
    if (kind >= 0 && kind <= sizeof(tbl) / sizeof(tbl[0]) && dst) {       /* lets RED_PAPER_NUM through, but nobody passes it */
        src = &tbl[kind];
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(&dst->chara, sfFileArcGetAddress(src->model_id), sfFileArcGetAddress(src->tex_id));
        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&dst->chara, pos);
        rot = fig->rot;
        sgQuatFromAxisAngle(r, sg_vector_unit_y, rot);
        sfCharacterSetRot(&dst->chara, r);
        dst->kind = kind;
    }
    return 1;
}

/* From the first visit on the first page can be found in the flat (event 142 waits for this flag). */
// XBOX 0x000e4cb0 PC 0x004e1bd0
int ev_home0_ie24_redpaper_init_0(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_1);
    EVENT_FLAG_ON(EVENT_PAPER_1_IN_DOOR);
    return 1;
}

// XBOX 0x000e4cd0 PC 0x004e1bf0
int ev_home0_ie24_redpaper_init_1(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_2);
    return 1;
}

// XBOX 0x000e4cf0 PC 0x004e1c10
int ev_home0_ie24_redpaper_init_2(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_3);
    return 1;
}

// XBOX 0x000e4d10 PC 0x004e1c30
int ev_home0_ie24_redpaper_init_3(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_4);
    return 1;
}

// XBOX 0x000e4d30 PC 0x004e1c50
int ev_home0_ie24_redpaper_init_4(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_5);
    return 1;
}

// XBOX 0x000e4d50 PC 0x004e1c70
int ev_home0_ie24_redpaper_init_5(sfObj *obj)
{
    ev_home0_ie24_redpaper_base_init(obj, RED_PAPER_6);
    return 1;
}

int ev_home0_ie24_redpaper_exec(sfObj *obj) { return 1; }

// XBOX 0x000e4d70 PC 0x004e1c90
int ev_home0_ie24_redpaper_draw(sfObj *obj)
{
    RedPaperObj *r_obj;
    r_obj = (RedPaperObj *)obj->work_pt0;
    if (r_obj && ev_cmn_redpaper_is_disp_ok(r_obj->kind)) sfCharacterDraw(&r_obj->chara);
    return 1;
}

// XBOX 0x000e4db0 PC 0x004e1cd0
int ev_home0_ie24_redpaper_end(sfObj *obj)
{
    RedPaperObj *r_obj;
    r_obj = (RedPaperObj *)obj->work_pt0;
    if (r_obj) sfCharacterDestruct(&r_obj->chara);
    return 1;
}

/* ---------------------------------------------------------------- scene 24: sounds at the doors. The events begin when the player comes near; the
   first two end when he is 5 m away */

/* At door 21. It makes no sound, and having no number it sets no flag: it does nothing. */
// XBOX 0x000e4dd0 PC 0x004e1cf0
static int ev_home0_ie24_118_se_exec(sfObj *obj)
{
    int rtv = 0;
    sgVec4 src, pos;

    switch (obj->step) {
    case 0:                                     /* the first frame */
        obj->step++;
        break;
    default:
        GameObjGetPos(obj, src);
        PlayerGetPos(pos, 0);
        sgVector3Sub(pos, pos, src);
        if (sgVector3Length(pos) > METER(5.0f)) rtv = 1;
        break;
    }
    return rtv;
}

/* 2280: at door 20, once Henry has the paper from the refrigerator, but not while he has the key with the doll. When he goes away the sound is over for
   good (EVENT_DOOR20_SOUND_OVER), and with it the man in scene 1 and the killer in scene 17 are gone. */
// XBOX 0x000e4e50 PC 0x004e1d80
static int ev_home0_ie24_2280_trgchk(sfObj *obj)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_DOLL_KEY_FOUND) && miscItemmenuHaveAnItem(ITEM_KEY_WITH_DOLL)) rtv = 0;
    else if (EVENT_FLAG_CHECK(EVENT_PAPER_5_FOUND)) rtv = 1;
    return rtv;
}

// XBOX 0x000e4e80 PC 0x004e1db0
static int ev_home0_ie24_2280_exec(sfObj *obj)
{
    int rtv = 0;
    sgVec4 src, pos;

    if (obj->step) {
        GameObjGetPos(obj, src);
        PlayerGetPos(pos, 0);
        sgVector3Sub(pos, pos, src);
        if (sgVector3Length(pos) > METER(5.0f)) {
            sfSdStop(SD_DOOR20, SD_FADE_0_5_SEC);
            rtv = 1;
        }
    } else {
        sfSdCallEx(SD_DOOR20, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        EVENT_FLAG_ON(EVENT_NO_LOOK_AT_WALTER);
        obj->step++;
    }
    return rtv;
}

/* 3035: at the same door when he comes with the key: another sound, once. The event ends only with the scene. */
// XBOX 0x000e4f30 PC 0x004e1e70
static int ev_home0_ie24_144b_trgchk(sfObj *obj)
{
    int rtv = 0;

    if (!EVENT_FLAG_CHECK(EVENT_DOOR20_KEY_SOUND) && EVENT_FLAG_CHECK(EVENT_DOLL_KEY_FOUND) && miscItemmenuHaveAnItem(ITEM_KEY_WITH_DOLL)) {
        EVENT_FLAG_ON(EVENT_NO_LOOK_AT_WALTER);
        rtv = 1;
    }
    return rtv;
}

static int ev_home0_ie24_144b_init(sfObj *obj) { return 1; }

// XBOX 0x000e4f70 PC 0x004e1eb0
static int ev_home0_ie24_144b_exec(sfObj *obj)
{
    if (obj->step == 0) {
        sfSeCallEx(SE_DOOR20_WITH_KEY, 1.0f, 0.0f, 0, 1);
        obj->step++;
    }
    return 0;
}
_EventDriver ev_home0_ie24_118_se = { 0, 0, 0, ev_home0_ie24_118_se_exec };
_EventDriver ev_home0_ie24_2280 = { 2280, ev_home0_ie24_2280_trgchk, 0, ev_home0_ie24_2280_exec };
_EventDriver ev_home0_ie24_144b = { 3035, ev_home0_ie24_144b_trgchk, ev_home0_ie24_144b_init, ev_home0_ie24_144b_exec };

/* ---------------------------------------------------------------- the locker and the refrigerator: when their event flag is set the picture goes
   dark, the model with the open door takes the place of the other, and the picture comes back */

typedef struct {                                /* a box that stops the player, made as PipeHit in ev_water0_okimono.c */
    sfCldPart cld_part;                         /* 000 */
    sgBone bone;                                /* 0c0 */
    sgPolyPool pool;                            /* 130 */
    float poly[24][4];    /* 138 */
    int map_hit_id;                             /* 2b8 -1: none */
} RefrigeratorCld;                              /* 0x2c0 bytes */

typedef struct {                                /* also for the footmarks at the end of this file */
    sgEMModel model;                            /* 000 */
    RefrigeratorCld cld;                        /* 020 only the refrigerator has it */
    unsigned int timer;                         /* 2e0 nobody asks for it */
    unsigned char draw_flag;                    /* 2e4 1: it is drawn; only the footmarks ask for it */
} HomeModelWork;                                /* 0x2f0 bytes */

enum {                                          /* sfObj.step of both */
    DOOR_STEP_INIT, DOOR_STEP_WAIT, DOOR_STEP_DARK, DOOR_STEP_OPEN, DOOR_STEP_LIGHT,
    DOOR_STEP_END = 100                         /* it is open */
};

#define LOCKER_OPEN_MODEL   ARC(FILE_IE01, 5)
#define LOCKER_CLOSED_MODEL ARC(FILE_IE01, 6)
#define FRIDGE_OPEN_MODEL   ARC(FILE_IE05, 5)
#define FRIDGE_CLOSED_MODEL ARC(FILE_IE05, 6)

// XBOX 0x000e4fb0 PC 0x004e1ef0
int ev_ie01_rocker_init(sfObj *obj)
{
    HomeModelWork *mdl;

    mdl = (HomeModelWork *)sfObjWorkAllocateAlign16(obj, sizeof(HomeModelWork));
    obj->work_pt0 = (sfWork *)mdl;
    if (mdl) {
        sgEMModelConstruct(&mdl->model);
        if (EVENT_FLAG_CHECK(EVENT_LOCKER_OPEN)) sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(LOCKER_OPEN_MODEL));
        else sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(LOCKER_CLOSED_MODEL));
        sgEMModelSetTexture(&mdl->model, sfFileArcGetAddress(ARC(FILE_IE01, 1)));
        sgEMModelSetGlobalTexture(&mdl->model, sfFileArcGetAddress(HOME_GLOBAL_EMT));
        mdl->draw_flag = 1;
    }
    return 1;
}

// XBOX 0x000e5040 PC 0x004e1f80
int ev_ie01_rocker_exec(sfObj *obj)
{
    HomeModelWork *mdl;

    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl) {
        switch (obj->step) {
        case DOOR_STEP_INIT:
            if (EVENT_FLAG_CHECK(EVENT_LOCKER_OPEN)) obj->step = DOOR_STEP_END;
            else obj->step++;
            break;

        case DOOR_STEP_WAIT:
            if (EVENT_FLAG_CHECK(EVENT_LOCKER_OPEN)) {
                sfFilterAutoFadeSetTarget(128, 8);
                obj->step++;
            }
            break;

        case DOOR_STEP_DARK:
            if (sfFilterAutoFadeCheckEnd()) {
                sfSeCallEx(SE_LOCKER_OPEN, 1.0f, 0.0f, 0, 1);
                mdl->timer = 0;
                obj->step++;
            }
            break;

        case DOOR_STEP_OPEN:
            mdl->timer = 0;
            sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(LOCKER_OPEN_MODEL));
            sfFilterAutoFadeSetTarget(0, 8);
            obj->step++;
            break;

        case DOOR_STEP_LIGHT:
            if (sfFilterAutoFadeCheckEnd()) obj->step = DOOR_STEP_END;
            break;
        }
    }
    return 1;
}

int ev_ie01_rocker_draw(sfObj *obj)
{
    HomeModelWork *mdl;
    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl) sgEMRenderDraw(&mdl->model);
    return 1;
}

int ev_ie01_rocker_end(sfObj *obj) { return 1; }

/* The open door of the refrigerator stands in the way: these three make its box, put it into the map's walls, and take it away. */
// XBOX 0x000e5160 PC 0x004e20a0
static void ev_ie05_refrigerator_cld_init(RefrigeratorCld *cld)
{
    static const sgVec4 obb_xyz = { 77.0f, 110.0f, 85.0f, 0.0f };
    sfCldBody *body;
    sgPolyPool *pool;

    sfCldPartConstruct(&cld->cld_part);
    sfCldPartSetType(&cld->cld_part, SF_CLD_TYPE_OBB);
    sfCldPartSetParent(&cld->cld_part, &cld->bone);
    body = sfCldPartLocalBody(&cld->cld_part);
    if (body) {
        sgMatrixCopy(body->obb.mat, sg_matrix_unit);
        sgVectorCopy(body->obb.half_w, (float *)obb_xyz);
    }
    pool = &cld->pool;
    pool->n_polygons = 0;
    pool->polygons_offset = (char *)cld->poly - (char *)pool;
}

// XBOX 0x000ed8e0 PC 0x004ea8a0
static void ev_ie05_refrigerator_cld_pos(RefrigeratorCld *cld, float *pos, float rot)
{
    sgVec4 r;
    sfCldBody *body;
    sgPolyPool *pool;
    int num;

    sgBoneSetLocalTrans(&cld->bone, pos);
    sgQuatFromAxisAngle(r, sg_vector_unit_y, rot);
    sgBoneSetLocalRot(&cld->bone, r);
    sfCldPartUpdate(&cld->cld_part);
    body = sfCldPartWorldBody(&cld->cld_part);
    if (body) {
        pool = &cld->pool;
        sgPolyPoolMakePolygonsFromOBB(pool, &body->obb);
        num = pool->n_polygons;
        cld->map_hit_id = sfMaphitMovesEntry((sgPolygon *)((char *)pool + pool->polygons_offset), num);
    }
}

static void ev_ie05_refrigerator_cld_end(RefrigeratorCld *cld)
{
    if (cld->map_hit_id >= 0) sfMaphitMovesRemove(cld->map_hit_id);
}

// XBOX 0x000e51d0 PC 0x004e2120
int ev_ie05_refrigerator_init(sfObj *obj)
{
    static const sgVec4 pos = { 678.0f, -95.0f, -322.0f, 0.0f };        /* the open door */
    HomeModelWork *mdl;
    RefrigeratorCld *cld;

    mdl = (HomeModelWork *)sfObjWorkAllocateAlign16(obj, sizeof(HomeModelWork));
    obj->work_pt0 = (sfWork *)mdl;
    if (mdl) {
        cld = &mdl->cld;
        sgEMModelConstruct(&mdl->model);
        cld->map_hit_id = -1;

        if (EVENT_FLAG_CHECK(EVENT_FRIDGE_OPEN)) {
            sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(FRIDGE_OPEN_MODEL));
            ev_ie05_refrigerator_cld_init(cld);
            ev_ie05_refrigerator_cld_pos(cld, (float *)pos, -0.803f);
        } else {
            sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(FRIDGE_CLOSED_MODEL));
        }

        sgEMModelSetTexture(&mdl->model, sfFileArcGetAddress(ARC(FILE_IE05, 1)));
        sgEMModelSetGlobalTexture(&mdl->model, sfFileArcGetAddress(HOME_GLOBAL_EMT));
        mdl->draw_flag = 1;
    }
    return 1;
}

// XBOX 0x000e5290 PC 0x004e21f0
int ev_ie05_refrigerator_exec(sfObj *obj)
{
    static sgVec4 player_pos = { 515.0f, 0.0f, -215.0f, 0.0f };         /* out of the way of the door */
    static const sgVec4 pos = { 678.0f, -95.0f, -322.0f, 0.0f };
    HomeModelWork *mdl;
    RefrigeratorCld *cld;

    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl) {
        switch (obj->step) {
        case DOOR_STEP_INIT:
            if (EVENT_FLAG_CHECK(EVENT_FRIDGE_OPEN)) obj->step = DOOR_STEP_END;
            else obj->step++;
            break;

        case DOOR_STEP_WAIT:
            if (EVENT_FLAG_CHECK(EVENT_FRIDGE_OPEN)) {
                sfFilterAutoFadeSetTarget(128, 8);
                obj->step++;
            }
            break;

        case DOOR_STEP_DARK:
            if (sfFilterAutoFadeCheckEnd()) {
                sfSeCallEx(SE_FRIDGE_OPEN, 1.0f, 0.0f, 0, 1);
                mdl->timer = 0;
                obj->step++;
            }
            break;

        case DOOR_STEP_OPEN:
            mdl->timer++;
            cld = &mdl->cld;
            sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(FRIDGE_OPEN_MODEL));
            ev_ie05_refrigerator_cld_init(cld);
            ev_ie05_refrigerator_cld_pos(cld, (float *)pos, -0.803f);

            PlayerSetLocalPos(player_pos, 0);
            PlayerSetAngleY(PI, 0);
            mdl->timer = 0;
            sfFilterAutoFadeSetTarget(0, 8);
            obj->step++;
            break;

        case DOOR_STEP_LIGHT:
            if (sfFilterAutoFadeCheckEnd()) obj->step = DOOR_STEP_END;
            break;
        }
    }
    return 1;
}

// XBOX 0x000e53f0 PC 0x004e2350
int ev_ie05_refrigerator_draw(sfObj *obj)
{
    HomeModelWork *mdl;

    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl) {
        if (!pcNoEffects) sgEMRenderDraw(&mdl->model);
    }
    return 1;
}

// XBOX 0x000e5420 PC 0x004e2390
int ev_ie05_refrigerator_end(sfObj *obj)
{
    HomeModelWork *mdl;
    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl) ev_ie05_refrigerator_cld_end(&mdl->cld);
    return 1;
}

/* ---------------------------------------------------------------- the killer in scene 17: when Henry comes within 1.5 m of him (event 135) he fades
   away in a second. Beside the place where he stood one can see Eileen (ev_home0_ie17_135b). "Killer" is Walter Sullivan in the developers' names. */

typedef struct {
    sfCharacter chara;                          /* 000 */
    sfCldObject cld_obj;                        /* 0f0 */
    sfCldPart cld_part;                         /* 130 */
    float alpha;                                /* 1f0 1 to 0: how much of him is still seen */
    unsigned int timer;                         /* 1f4 frames since he began to fade */
    unsigned char draw_flag;                    /* 1f8 0: he is gone */
} KillerWork;                                   /* 0x200 bytes */

#define KILLER_STEP_STAND 0
#define KILLER_STEP_FADE  1                     /* after it nothing more */

/* these two are called just before and just after he is drawn */
// XBOX 0x000e5450 PC 0x004e23c0
static void set_transparency(sfObj *obj)
{
    KillerWork *kl;
    int a;

    kl = (KillerWork *)obj->work_pt0;
    if (kl) {
        a = ftoi(128.0f * kl->alpha);
        a = (int)sgMathClampF(0.0f, 128.0f, (float)a);     /* 0 is clamped between 128 and a: that gives a, at most 128; an a below 0 stays below 0 */
        sgTERenderStateSetGS_ALPHA((u64)a << 32 | ALPHA_MIX_FIX);
        sgTERenderStateSetGS_TEST(TEST_NEAR);
    }
}

static void reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

/* If he has been seen already, or event 2280 is over, his object is taken away at once, and Henry no longer turns his head to the place where one
   can see Eileen (SEARCH in the scene's table). */
// XBOX 0x000e54e0 PC 0x004e2490
void ev_home0_killer_init(sfObj *obj)
{
    static const sgVec4 pos = { 630.0f, 0.0f, -236.0f, 0.0f };
    static const float rot = PI / 2.0f;
    sgVec4 r;
    sgAnime *anm;
    KillerWork *kl;

    if (EVENT_FLAG_CHECK(EVENT_KILLER_GOES) || EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER)) {
        EVENT_FLAG_ON(EVENT_NO_LOOK_AT_KILLER);
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    kl = (KillerWork *)sfObjWorkAllocateAlign16(obj, sizeof(KillerWork));
    obj->work_pt0 = (sfWork *)kl;
    if (kl) {
        kl->timer = 0;
        kl->alpha = 1.0f;
        sfCharacterConstruct(&kl->chara, sfFileArcGetAddress(ARC(FILE_EV_KILLER, 1)), sfFileArcGetAddress(ARC(FILE_EV_KILLER, 0)));
        sgQuatFromAxisAngle(r, sg_vector_unit_y, rot);
        sfCharacterSetRot(&kl->chara, r);
        sfCharacterSetTrans(&kl->chara, (float *)pos);
        anm = sfCharacterAnime(&kl->chara);
        if (anm) sgAnimeSetPlayData(anm, sfFileArcGetAddress(ARC(FILE_EV_KILLER, 2)));
        GameObjEntryCharacter(obj, &kl->chara);
        sfCldObjectConstruct(&kl->cld_obj);
        sfCharacterCldObjectCreate(&kl->chara, &kl->cld_obj);
        sfCldEntryObject(&kl->cld_obj);
        kl->draw_flag = 1;
    }
}

/* Returns how much of max frames cnt is, as 0 to 1, growing fast at first, then more slowly. */
// XBOX 0x00115470 PC 0x004e25c0
static float get_ratio(int cnt, int max)
{
    float r;
    if (cnt <= 0) return 0.0f;
    if (cnt >= max) return 1.0f;
    r = itof(cnt) / itof(max) - 1.0f;
    return 1.0f - r * r;
}

// XBOX 0x000e5610 PC 0x004e2600
void ev_home0_killer_exec(sfObj *obj)
{
    KillerWork *kl;
    sgAnime *anm;

    kl = (KillerWork *)obj->work_pt0;
    if (kl) {
        anm = sfCharacterAnime(&kl->chara);
        switch (obj->step) {
        case KILLER_STEP_STAND:
            if (EVENT_FLAG_CHECK(EVENT_KILLER_GOES)) obj->step++;
            break;
        case KILLER_STEP_FADE:
            kl->alpha = 1.0f - get_ratio(kl->timer, sfSysEnvFPS());
            kl->timer++;
            if (kl->timer > sfSysEnvFPS()) {
                kl->draw_flag = 0;
                GameObjEntryCharacter(obj, 0);
                obj->step++;
            }
            break;
        }

        if (kl->draw_flag) {
            sgAnimeProcess(anm);
            GameObjSetPreRenderFunc(obj, set_transparency);
            GameObjSetPostRenderFunc(obj, reset_transparency);
        }
    }
}

void ev_home0_killer_draw(sfObj *obj) {}        /* the scene draws him: GameObjEntryCharacter */

// XBOX 0x000e56e0 PC 0x004e26d0
void ev_home0_killer_end(sfObj *obj)
{
    KillerWork *kl;

    kl = (KillerWork *)obj->work_pt0;
    if (kl) {
        sfCldRemoveObject(&kl->cld_obj);
        sfCldObjectDestruct(&kl->cld_obj);
        sfCharacterDestruct(&kl->chara);
    }
}

/* for the cameras that show the man in scene 1 and the killer in scene 17: until event 2280 is over, for then both are gone */
// XBOX 0x000e5710 PC 0x004e2700
int ev_cam_ie01_man_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER); }
int ev_cam_ie17_man_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER); }

_EventDriver ev_home0_ie17_135 = { 135 };       /* only sets its flag, EVENT_KILLER_GOES */

/* ---------------------------------------------------------------- the footmarks of scene 24: seen when Henry comes with the key with the doll. Event
   144 (EVENT_IE24_FOOTMARKS) should keep them there without it, but it never happens: it has no driver */

// XBOX 0x000e5720 PC 0x004e2710
int ev_ie24_footmark_init(sfObj *obj)
{
    int rtv = 0;
    HomeModelWork *mdl;

    mdl = (HomeModelWork *)sfObjWorkAllocateAlign16(obj, sizeof(HomeModelWork));
    obj->work_pt0 = (sfWork *)mdl;
    if (mdl) {
        if (EVENT_FLAG_CHECK(EVENT_IE24_FOOTMARKS) || (EVENT_FLAG_CHECK(EVENT_DOLL_KEY_FOUND) && miscItemmenuHaveAnItem(ITEM_KEY_WITH_DOLL))) {
            sgEMModelConstruct(&mdl->model);
            sgEMModelSetModelData(&mdl->model, sfFileArcGetAddress(ARC(FILE_IE24, 6)));
            sgEMModelSetTexture(&mdl->model, sfFileArcGetAddress(ARC(FILE_IE24, 2)));
            sgEMModelSetGlobalTexture(&mdl->model, sfFileArcGetAddress(HOME_GLOBAL_EMT));
            mdl->draw_flag = 1;
            rtv = 1;
        } else {
            mdl->draw_flag = 0;
        }
    }
    return rtv;
}

int ev_ie24_footmark_exec(sfObj *obj) { return 1; }

// XBOX 0x000e57c0 PC 0x004e27b0
int ev_ie24_footmark_draw(sfObj *obj)
{
    HomeModelWork *mdl;
    mdl = (HomeModelWork *)obj->work_pt0;
    if (mdl && mdl->draw_flag) sgEMRenderDraw(&mdl->model);
    return 1;
}

int ev_ie24_footmark_end(sfObj *obj) { return 1; }

/* for the camera at a place in scene 9: until he has taken the red paper (event 3048) and the keys to all flats (127) */
// XBOX 0x000e57f0 PC 0x004e27e0
int ev_cam_126_127_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_IE_RED_PAPER_TAKEN) && EVENT_FLAG_CHECK(EVENT_IE_ALL_KEYS_TAKEN)) return 0;
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
