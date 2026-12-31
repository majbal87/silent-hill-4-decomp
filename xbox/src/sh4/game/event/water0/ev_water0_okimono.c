/* sh4/game/event/water0/ev_water0_okimono.c: things that stand in the scenes of the water prison ("okimono"): the water pipes in the round
   corridors, the water wheel and the axle of the generator, the valve and the cover of the gate in scene 33, the ladders of the middle rooms, the door
   of Andrew's cell.

   They are objects of the kind FIGURE in objs/scene_obj_data_water.c, where each line names four functions from here: init, exec, draw and end. Where
   the draw function does nothing, the thing is a character that GameObjEntryCharacter has made known to the object; the game draws it by itself.
   How the prison is built: see the head of ev_water0_etc.c. */
#include "ev_water0.h"
#include "sys_apps.h"
#include "sys_sound.h"
#include "sg_emrender.h"
#include "sg_math.h"

/* file n of the archive of scene 3, and so on; MZ01_FILE is in ev_water0.h */
#define MZ03_FILE(n) (FILE_MZ03 + ((n) << 16))
#define MZ11_FILE(n) (FILE_MZ11 + ((n) << 16))
#define MZ13_FILE(n) (FILE_MZ13 + ((n) << 16))
#define MZ21_FILE(n) (FILE_MZ21 + ((n) << 16))
#define MZ32_FILE(n) (FILE_MZ32 + ((n) << 16))
#define MZ33_FILE(n) (FILE_MZ33 + ((n) << 16))
#define MZ41_FILE(n) (FILE_MZ41 + ((n) << 16))
#define MZ42_FILE(n) (FILE_MZ42 + ((n) << 16))
#define SD_TURBINE 20127                                /* looping sounds */
#define SD_AXIS 20126
#define AXIS_SOUND_DISTANCE METER(20.0f)                /* from here on it is silent */

/* where a thing's place in the scene says it stands */
#define FIGURE_POS(pos, fig) (pos[0] = fig->x, pos[1] = fig->y, pos[2] = fig->z, pos[3] = 0.0f)

/* ---------------------------------------------------------------- the pipes in the round corridors, scenes 1, 11 and 21

   One model for all pipes of a floor; it turns with the floor. Henry cannot walk through a whole pipe: each has a box, 30 cm wide and 1.6 m
   high. A broken one has none (is_exist in game_water.c). */

typedef struct {
    sfCldPart cld_part;                         /* 000 */
    sgBone bone;                                /* 0c0 */
    sgPolyPool pool;                            /* 130 */
    float poly[24][4];    /* 138 */
    int map_hit_id;                             /* 2b8 -1: none */
} PipeHit;                                      /* 0x2c0 bytes */
typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgVec4 rot_q;                               /* 14 not used */
    sgBone bone;                                /* 30 */
    float rot_y;                                /* a0 */
} PipeWork;                                     /* 0xb0 bytes */
#define PIPE_HIT_MAX 4
static PipeHit pipe_hit_wk[PIPE_HIT_MAX];

// XBOX 0x000ed860 PC 0x004ea810
static void pipe_hit_construct(PipeHit *phit)
{
    static const sgVec4 obb_xyz = { 30.0f, 160.0f, 30.0f, 0.0f };
    sfCldBody *body;
    sgPolyPool *pool;

    memset(phit, 0, sizeof(PipeHit));
    phit->map_hit_id = -1;
    sfCldPartConstruct(&phit->cld_part);
    sfCldPartSetType(&phit->cld_part, SF_CLD_TYPE_OBB);
    sfCldPartSetParent(&phit->cld_part, &phit->bone);
    body = sfCldPartLocalBody(&phit->cld_part);
    if (body) {
        sgMatrixCopy(body->obb.mat, sg_matrix_unit);
        sgVectorCopy(body->obb.half_w, (float *)obb_xyz);
    }
    pool = &phit->pool;
    pool->n_polygons = 0;
    pool->polygons_offset = (char *)phit->poly - (char *)pool;
}

// XBOX 0x000ed8e0 PC 0x004ea8a0
static void pipe_hit_pos_set(PipeHit *phit, float *pos, float rot)
{
    sgVec4 r;
    sfCldBody *body;
    sgPolyPool *pool;
    int num;

    /* the box to its place, then its six sides into the list of the walls that can move */
    sgBoneSetLocalTrans(&phit->bone, pos);
    sgQuatFromAxisAngle(r, sg_vector_unit_y, rot);
    sgBoneSetLocalRot(&phit->bone, r);
    sfCldPartUpdate(&phit->cld_part);
    body = sfCldPartWorldBody(&phit->cld_part);
    if (body) {
        pool = &phit->pool;
        sgPolyPoolMakePolygonsFromOBB(pool, &body->obb);
        num = pool->n_polygons;
        phit->map_hit_id = sfMaphitMovesEntry((sgPolygon *)((char *)pool + pool->polygons_offset), num);
    }
}

static void pipe_hit_destruct(PipeHit *phit)
{
    if (phit->map_hit_id >= 0) sfMaphitMovesRemove(phit->map_hit_id);
}

static void PipeHitWorkClear(PipeHit *wk, int num)
{
    int i;

    for (i = 0; i < num; i++) {
        memset(wk, 0, sizeof(PipeHit));
        wk->map_hit_id = -1;
        wk++;
    }
}

/* floor: MZ_FLOOR_1F to MZ_FLOOR_3F. */
// XBOX 0x000ed950 PC 0x004ea910
static void pipe_init(sfObj *obj, int floor)
{
    static const unsigned int pipe_emb[3] = { MZ01_FILE(5), MZ11_FILE(5), MZ21_FILE(5) };
    int index;
    int rot_n;
    int i;
    int cnt;
    PipeWork *wk;
    sgVec4 r;
    unsigned int emb;
    sgVec4 pipe_pos;

    switch (floor) {
    case MZ_FLOOR_2F:
        index = 1;
        break;
    case MZ_FLOOR_3F:
        index = 2;
        break;
    default:
        index = 0;
        break;
    }

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PipeWork));
    wk = (PipeWork *)obj->work_pt0;
    if (wk) {
        emb = pipe_emb[index];
        sgEMModelConstruct(&wk->emmodel);
        sgEMModelSetModelData(&wk->emmodel, sfFileArcGetAddress(emb));
        sgEMModelSetGlobalTexture(&wk->emmodel, sfFileArcGetAddress(MZ_GLOBAL_TEX));

        if (floor == MZ_FLOOR_1F) {             /* the first floor does not turn */
            wk->rot_y = 0.0f;
        } else {
            rot_n = GameWaterGetFloorRot(floor);
            wk->rot_y = rot_n * RAD(45.0f);
        }
        sgQuatFromAxisAngle(r, sg_vector_unit_y, wk->rot_y);
        sgBoneConstruct(&wk->bone);
        sgBoneSetLocalRot(&wk->bone, r);
        wk->emmodel.parent_bone = &wk->bone;

        /* the boxes: only for the places where a whole pipe is now */
        PipeHitWorkClear(pipe_hit_wk, PIPE_HIT_MAX);
        cnt = 0;
        for (i = 0; i < 8; i++) {
            if (GameWaterIsExistPipe(floor, i) && cnt < PIPE_HIT_MAX) {
                pipe_hit_construct(&pipe_hit_wk[cnt]);
                GameWaterGetPipePos(pipe_pos, i);
                pipe_hit_pos_set(&pipe_hit_wk[cnt], pipe_pos, RAD(90.0f));
                cnt++;
            }
        }
    }
}

int ev_mz_pipe_exec() { return 1; }

int ev_mz_pipe_draw(sfObj *obj)
{
    PipeWork *wk = (PipeWork *)obj->work_pt0;

    if (wk) sgEMRenderDraw(&wk->emmodel);
    return 1;
}

// XBOX 0x000edaa0 PC 0x004eaa70
int ev_mz_pipe_end(sfObj *obj)
{
    int i;
    PipeHit *phit;
    PipeWork *wk = (PipeWork *)obj->work_pt0;

    if (wk) {
        sgBoneDestruct(&wk->bone);
        phit = pipe_hit_wk;
        for (i = 0; i < PIPE_HIT_MAX; i++) {
            pipe_hit_destruct(phit);
            phit++;
        }
    }
    return 1;
}

// XBOX 0x000edaf0 PC 0x004eaac0
int ev_mz01_pipe_init(sfObj *obj)
{
    pipe_init(obj, MZ_FLOOR_1F);
    return 1;
}

// XBOX 0x000edb10 PC 0x004eaae0
int ev_mz11_pipe_init(sfObj *obj)
{
    pipe_init(obj, MZ_FLOOR_2F);
    return 1;
}

// XBOX 0x000edb30 PC 0x004eab00
int ev_mz21_pipe_init(sfObj *obj)
{
    pipe_init(obj, MZ_FLOOR_3F);
    return 1;
}

/* ---------------------------------------------------------------- the water wheel in scene 32, and the axle of the generator in scenes 41 and 42

   Both are heard only while the wheel turns (GameWaterIsWaterTurbineOk). */

typedef struct {                                /* also for the valve and the cover of scene 33 */
    sfCharacter chara;                          /* 00 */
    unsigned int timer;                         /* f0 only set to 0 */
} MzCharaWork;                                  /* 0x100 bytes */

/* How far the wheel turns in this frame, in radians: the water comes down at place 0, or at place 2 and turns it the other way; at both, it only
   trembles. The exec functions below turn by about 0.7 of this, because their axis (0.5, 0, 0.5) is shorter than 1. */
// XBOX 0x000edb50 PC 0x004eab20
static float get_rot_speed(void)
{
    float rot_s = 0.0f;
    int is_pos0_flow;
    int is_pos2_flow;

    is_pos0_flow = GameWaterIsWaterFlow(MZ_FLOOR_B1, 0);
    is_pos2_flow = GameWaterIsWaterFlow(MZ_FLOOR_B1, 2);
    if (is_pos0_flow == 1 && is_pos2_flow == 0) rot_s = PI / 64.0f;
    else if (is_pos0_flow == 1 && is_pos2_flow == 1) rot_s = sgMathNoise1fSub(-PI / 512.0f, 1.5f);
    else if (is_pos0_flow == 0 && is_pos2_flow == 1) rot_s = -PI / 64.0f;
    return rot_s;
}

// XBOX 0x000edbd0 PC 0x004eab90
int ev_mz32_water_turbine_init(sfObj *obj)
{
    GameObjFigureData *fig;
    MzCharaWork *tb;
    sgVec4 pos;
    float ang;

    if (obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MzCharaWork))) {
        fig = GameObjGetWorkFigure(obj);
        tb = (MzCharaWork *)obj->work_pt0;
        sfCharacterConstruct(&tb->chara, sfFileArcGetAddress(MZ32_FILE(6)), sfFileArcGetAddress(MZ32_FILE(5)));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(&tb->chara, pos);
        tb->timer = 0;
        if (GameWaterIsWaterTurbineOk()) {
            ang = MzEvGetSoundAngle(pos);
            sfSdCallEx(SD_TURBINE, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
            sfSdSetAngle(SD_TURBINE, ang);
        }
    }
    return 1;
}

// XBOX 0x000edcc0 PC 0x004eac70
int ev_mz32_water_turbine_exec(sfObj *obj)
{
    MzCharaWork *tb;

    tb = (MzCharaWork *)obj->work_pt0;
    if (tb) {
        sgVec4 axis = { 0.5f, 0.0f, 0.5f, 0.0f };
        sgVec4 r;
        sgVec4 rot;
        float speed;
        GameObjFigureData *fig;
        sgVec4 pos;
        float ang;

        speed = get_rot_speed();
        sfCharacterGetRot(&tb->chara, rot);
        sgQuatFromAxisAngle(r, axis, speed);
        sgQuatMul(rot, rot, r);
        sgQuatNormalize(rot, rot);
        sfCharacterSetRot(&tb->chara, rot);

        fig = GameObjGetWorkFigure(obj);
        FIGURE_POS(pos, fig);
        ang = MzEvGetSoundAngle(pos);
        sfSdSetAngle(SD_TURBINE, ang);
    }
    return 1;
}

// XBOX 0x000ee140 PC 0x004ead50
int ev_mz32_water_turbine_draw(sfObj *obj)
{
    MzCharaWork *tb = (MzCharaWork *)obj->work_pt0;

    if (tb) sfCharacterDraw(&tb->chara);
    return 1;
}

// XBOX 0x000eddb0 PC 0x004ead70
int ev_mz32_water_turbine_end(sfObj *obj)
{
    MzCharaWork *tb = (MzCharaWork *)obj->work_pt0;

    if (tb) {
        sfCharacterDestruct(&tb->chara);
        if (GameWaterIsWaterTurbineOk()) sfSdStop(SD_TURBINE, SD_FADE_0_5_SEC);
    }
    return 1;
}

/* anm_id is not used. */
// XBOX 0x000eddf0 PC 0x004eadb0
static void axis_init(sfObj *obj, unsigned int mdl_id, unsigned int emt_id, unsigned int anm_id)
{
    GameObjFigureData *fig;
    MzCharaWork *ra;
    sgVec4 pos;

    if (obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MzCharaWork))) {
        fig = GameObjGetWorkFigure(obj);
        ra = (MzCharaWork *)obj->work_pt0;
        sfCharacterConstruct(&ra->chara, sfFileArcGetAddress(mdl_id), sfFileArcGetAddress(emt_id));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(&ra->chara, pos);
        ra->timer = 0;
    }
}

// XBOX 0x000ede90 PC 0x004eae40
int ev_mz41_axis_init(sfObj *obj)
{
    axis_init(obj, MZ41_FILE(6), MZ41_FILE(5), 0);
    if (GameWaterIsWaterTurbineOk()) {
        float ang;
        float vol;
        GameObjFigureData *fig;
        sgVec4 pos;

        fig = GameObjGetWorkFigure(obj);
        sfSdCallEx(SD_AXIS, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        FIGURE_POS(pos, fig);
        ang = MzEvGetSoundAngle(pos);
        vol = MzEvGetSoundVolume(pos, AXIS_SOUND_DISTANCE);
        sfSdSetAngle(SD_AXIS, ang);
        sfSdSetVolume(SD_AXIS, vol);
    }
    return 1;
}

// XBOX 0x000edf50 PC 0x004eaf00
int ev_mz42_axis_init(sfObj *obj)
{
    axis_init(obj, MZ42_FILE(6), MZ42_FILE(5), 0);
    if (GameWaterIsWaterTurbineOk()) {
        float ang;
        float vol;
        GameObjFigureData *fig;
        sgVec4 pos;

        fig = GameObjGetWorkFigure(obj);
        sfSdCallEx(SD_AXIS, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        FIGURE_POS(pos, fig);
        ang = MzEvGetSoundAngle(pos);
        vol = MzEvGetSoundVolume(pos, AXIS_SOUND_DISTANCE);
        sfSdSetAngle(SD_AXIS, ang);
        sfSdSetVolume(SD_AXIS, vol);
    }
    return 1;
}

/* About 22 times as fast as the wheel. When the wheel only trembles, the axle stands still. */
// XBOX 0x000ee010 PC 0x004eafc0
int ev_mz_axis_exec(sfObj *obj)
{
    MzCharaWork *ra;

    ra = (MzCharaWork *)obj->work_pt0;
    if (ra) {
        sgVec4 axis = { 0.5f, 0.0f, 0.5f, 0.0f };
        sgVec4 r;
        sgVec4 rot;
        float speed = 0.0f;
        GameObjFigureData *fig;
        sgVec4 pos;
        float ang;
        float vol;

        if (GameWaterIsWaterTurbineOk()) speed = get_rot_speed() * 22.0f;
        sfCharacterGetRot(&ra->chara, rot);
        sgQuatFromAxisAngle(r, axis, speed);
        sgQuatMul(rot, rot, r);
        sgQuatNormalize(rot, rot);
        sfCharacterSetRot(&ra->chara, rot);

        fig = GameObjGetWorkFigure(obj);
        FIGURE_POS(pos, fig);
        ang = MzEvGetSoundAngle(pos);
        vol = MzEvGetSoundVolume(pos, AXIS_SOUND_DISTANCE);
        sfSdSetAngle(SD_AXIS, ang);
        sfSdSetVolume(SD_AXIS, vol);
    }
    return 1;
}

// XBOX 0x000ee140
int ev_mz_axis_draw(sfObj *obj)
{
    MzCharaWork *ra = (MzCharaWork *)obj->work_pt0;

    if (ra) sfCharacterDraw(&ra->chara);
    return 1;
}

// XBOX 0x000ee160 PC 0x004eb0e0
int ev_mz_axis_end(sfObj *obj)
{
    MzCharaWork *ra = (MzCharaWork *)obj->work_pt0;

    if (ra) {
        sfCharacterDestruct(&ra->chara);
        if (GameWaterIsWaterTurbineOk()) sfSdStop(SD_AXIS, SD_FADE_0_5_SEC);
    }
    return 1;
}

/* ---------------------------------------------------------------- scene 33: the valve and the cover of the gate

   Once the gate is open the cover stands 30 cm higher. The valve does not change. */

#define GATE_STEP_CLOSED 0                      /* sfObj.step: until EVENT_MZ_GATE_OPEN is set; after it there is nothing more to do */

// XBOX 0x000ee1a0 PC 0x004eb120
int ev_mz33_valve_init(sfObj *obj)
{
    MzCharaWork *wk;
    GameObjFigureData *fig;
    sgVec4 pos;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MzCharaWork));
    wk = (MzCharaWork *)obj->work_pt0;
    if (wk) {
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(MZ33_FILE(6)), sfFileArcGetAddress(MZ33_FILE(5)));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(&wk->chara, pos);
        GameObjEntryCharacter(obj, &wk->chara);
    }
    return 1;
}

// XBOX 0x000ee240 PC 0x004eb1c0
int ev_mz33_cover_init(sfObj *obj)
{
    MzCharaWork *wk;
    GameObjFigureData *fig;
    sgVec4 pos;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MzCharaWork));
    wk = (MzCharaWork *)obj->work_pt0;
    if (wk) {
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(MZ33_FILE(10)), sfFileArcGetAddress(MZ33_FILE(9)));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(&wk->chara, pos);
        GameObjEntryCharacter(obj, &wk->chara);
    }
    return 1;
}

// XBOX 0x000ee2e0 PC 0x004eb260
int ev_mz33_cover_exec(sfObj *obj)
{
    MzCharaWork *wk;
    sgVec4 pos;

    wk = (MzCharaWork *)obj->work_pt0;
    if (wk) {
        switch (obj->step) {
        case GATE_STEP_CLOSED:
            if (EVENT_FLAG_CHECK(EVENT_MZ_GATE_OPEN)) {
                sfCharacterGetTrans(&wk->chara, pos);
                pos[1] -= 60.0f;
                sfCharacterSetTrans(&wk->chara, pos);
                obj->step++;
            }
            break;
        }
    }
    return 1;
}

/* Puts the valve to where it is already: it looks as if something was to be done with its place here. */
// XBOX 0x000ee350 PC 0x004eb2d0
int ev_mz33_valve_exec(sfObj *obj)
{
    MzCharaWork *wk;
    sgVec4 pos;

    wk = (MzCharaWork *)obj->work_pt0;
    if (wk) {
        switch (obj->step) {
        case GATE_STEP_CLOSED:
            if (EVENT_FLAG_CHECK(EVENT_MZ_GATE_OPEN)) {
                sfCharacterGetTrans(&wk->chara, pos);
                sfCharacterSetTrans(&wk->chara, pos);
                obj->step++;
            }
            break;
        }
    }
    return 1;
}

int ev_mz33_draw() { return 1; }

// XBOX 0x000ee610 PC 0x004eb570
int ev_mz33_end(sfObj *obj)
{
    MzCharaWork *wk = (MzCharaWork *)obj->work_pt0;

    if (wk) {
        sfCharacterDestruct(&wk->chara);
        GameObjEntryCharacter(obj, 0);
    }
    return 1;
}

/* ---------------------------------------------------------------- the ladders in the middle rooms of the first and the second floor, scenes 3 and 13

   Each is two objects: the ladder as it is seen, and a character with a shadow model that gives its shadow. */

typedef struct {
    sgEMModel emmodel;                          /* 00 */
    sgBone bone;                                /* 20 */
} LadderWork;                                   /* 0x90 bytes */
typedef struct { sfCharacter chara; } LadderShadowWork;         /* 0xf0 bytes */

/* Also called by an event, for the demo of the valve in scene 13 (ev_water_valve_demo_init). */
// XBOX 0x000ee3b0 PC 0x004eb330
static void ladder_init(sfObj *obj, unsigned int mdl_id, unsigned int emt_id)
{
    GameObjFigureData *fig;
    LadderWork *lw;
    sgVec4 pos;

    if (obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(LadderWork))) {
        fig = GameObjGetWorkFigure(obj);
        lw = (LadderWork *)obj->work_pt0;
        sgEMModelConstruct(&lw->emmodel);
        sgEMModelSetModelData(&lw->emmodel, sfFileArcGetAddress(mdl_id));
        sgEMModelSetGlobalTexture(&lw->emmodel, sfFileArcGetAddress(emt_id));
        sgBoneConstruct(&lw->bone);
        FIGURE_POS(pos, fig);
        sgBoneSetLocalTrans(&lw->bone, pos);
        lw->emmodel.parent_bone = &lw->bone;
    }
}

// XBOX 0x000ee460 PC 0x004eb3d0
int ev_mz03_ladder_init(sfObj *obj)
{
    ladder_init(obj, MZ03_FILE(5), MZ_GLOBAL_TEX);
    return 1;
}

// XBOX 0x000ee480 PC 0x004eb3f0
int ev_mz13_ladder_init(sfObj *obj)
{
    ladder_init(obj, MZ13_FILE(5), MZ_GLOBAL_TEX);
    return 1;
}

// XBOX 0x000f1bd0
int ev_mz_ladder_exec() { return 1; }

int ev_mz_ladder_draw(sfObj *obj)
{
    LadderWork *lw = (LadderWork *)obj->work_pt0;

    if (lw) sgEMRenderDraw(&lw->emmodel);
    return 1;
}

int ev_mz_ladder_end(sfObj *obj)
{
    LadderWork *lw = (LadderWork *)obj->work_pt0;

    if (lw) sgBoneDestruct(&lw->bone);
    return 1;
}

/* BUG (original): asks for the size of a LadderWork, 0x90 bytes, and uses it as a LadderShadowWork, which has 0xf0. Nobody notices: an object has
   0x400 bytes of its own, and this one asks for no more after that. */
// XBOX 0x000ee4a0 PC 0x004eb410
static void ladder_shadow_init(sfObj *obj, unsigned int mdl_id, unsigned int svm_id)
{
    GameObjFigureData *fig;
    LadderShadowWork *ls;
    sgVec4 pos;

    if (obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(LadderWork))) {
        fig = GameObjGetWorkFigure(obj);
        ls = (LadderShadowWork *)obj->work_pt0;
        sfCharacterConstruct(&ls->chara, sfFileArcGetAddress(mdl_id), sfFileArcGetAddress(MZ_GLOBAL_TEX));
        sfCharacterSetShadowModel(&ls->chara, sfFileArcGetAddress(svm_id));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(&ls->chara, pos);
        GameObjEntryCharacter(obj, &ls->chara);
    }
}

// XBOX 0x000ee550 PC 0x004eb4b0
int ev_mz03_ladder_shadow_init(sfObj *obj)
{
    ladder_shadow_init(obj, MZ03_FILE(6), MZ03_FILE(7));
    return 1;
}

// XBOX 0x000ee570 PC 0x004eb4d0
int ev_mz13_ladder_shadow_init(sfObj *obj)
{
    ladder_shadow_init(obj, MZ13_FILE(6), MZ13_FILE(7));
    return 1;
}

/* While Henry looks through a peephole the shadow is put 10 m lower, out of sight. */
// XBOX 0x000ee590 PC 0x004eb4f0
int ev_mz_ladder_shadow_exec(sfObj *obj)
{
    LadderShadowWork *ls;
    GameObjFigureData *fig;
    sgVec4 pos;

    ls = (LadderShadowWork *)obj->work_pt0;
    if (ls) {
        fig = GameObjGetWorkFigure(obj);
        if (GameWaterIsPeeping()) {
            pos[0] = fig->x;
            pos[1] = fig->y + METER(10.0f);
            pos[2] = fig->z;
            pos[3] = 0.0f;
        } else {
            FIGURE_POS(pos, fig);
        }
        sfCharacterSetTrans(&ls->chara, pos);
    }
    return 1;
}

int ev_mz_ladder_shadow_draw() { return 1; }

// XBOX 0x000ee610 PC 0x004eb570
int ev_mz_ladder_shadow_end(sfObj *obj)
{
    LadderShadowWork *ls = (LadderShadowWork *)obj->work_pt0;

    if (ls) {
        sfCharacterDestruct(&ls->chara);
        GameObjEntryCharacter(obj, 0);
    }
    return 1;
}

/* ---------------------------------------------------------------- scene 1: the door of Andrew's cell */

// XBOX 0x000ee640 PC 0x004eb5a0
void mz01_door_init(sfObj *obj)
{
    sfCharacter *chara;
    GameObjFigureData *fig;
    sgVec4 pos;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sfCharacter));
    chara = (sfCharacter *)obj->work_pt0;
    if (chara) {
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(chara, sfFileArcGetAddress(MZ01_FILE(6)), sfFileArcGetAddress(MZ01_FILE(7)));
        FIGURE_POS(pos, fig);
        sfCharacterSetTrans(chara, pos);
        GameObjEntryCharacter(obj, chara);
    }
}

void mz01_door_exec() { }
void mz01_door_draw() { }

// XBOX 0x000ee6e0 PC 0x004eb630
void mz01_door_end(sfObj *obj)
{
    sfCharacter *chara = (sfCharacter *)obj->work_pt0;

    if (chara) {
        sfCharacterDestruct(chara);
        GameObjEntryCharacter(obj, 0);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
