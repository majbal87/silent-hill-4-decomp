/* sh4/game/event/water0/ev_water0_etc.c: what Henry can do in the water prison: jump into a hole, turn a floor at a valve, look through a peephole
   into a cell, and type the number at the lock in scene 38.

   How the prison is built: each of its three floors has a round corridor on the outside (scenes 1, 11, 21), eight cells with their doors to it (2 and
   4 to 10, 12 and 14 to 20, 22 and 24 to 30), and a room in the middle (3, 13, 23), which only ladders lead to and which has a peephole for each cell.
   The valves in the middle rooms of the second and the third floor turn the cells and the water pipes of their floor by one place; the doors in the
   corridor then lead into other cells. Some cells have a hole in the floor: Henry can jump through it, and the light comes down through it. The
   lock can be read only if the water wheel turns and the holes of the two floors that turn stand above scene 38. Which cell is where, and where
   water and light get through, is worked out in gamemain/game_water.c. */
#include "ev_water0.h"
#include "eileen.h"
#include "sf_2d.h"
#include "sg_emrender.h"
#include "sys_apps.h"
#include "sys_sound.h"
#include "game_misc_map.h"

/* ---------------------------------------------------------------- a hole in a cell's floor: "Jump in?" */

// XBOX 0x000eb540 PC 0x004e84c0
static int ev_hole_end()
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) {
        EventDriverWakeUpEvent(&ev_water0_mz_jump, 0);
        PlayerUIMotionStop();
    }
    return 1;
}
_EventDriver ev_water0_hole = { 0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_hole_end, 0, { (int)MsgWater0_hole } };

/* ---------------------------------------------------------------- a valve, scenes 13 and 23

   It asks where to turn it and turns the floor; then a demo shows that. Only in the first half of the game; in the second it is rusted over
   (ev_water0_valve_not_move in ev_water0_text.c). */

typedef struct { int dir; } ValveWork;          /* -1: left, 1: right, 0: no */
#define VALVE_STEP_ASK 0                        /* sfObj.step */
#define VALVE_STEP_ANSWER 1
#define VALVE_ANSWER_LEFT 0                     /* "Turn left", then "Forget it", then "Turn right" */
#define VALVE_ANSWER_RIGHT 2

// XBOX 0x000eb570 PC 0x004e84f0
static int ev_valve_trgchk(sfObj *obj)
{
    if (!StageInfoIsLatterHalf() && ev_cmn_trgchk_mcd(obj)) return 1;
    return 0;
}

// XBOX 0x000eb5a0 PC 0x004e8520
static int ev_valve_init(sfObj *obj)
{
    ev_cmn_init_mcd_val0(obj);
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(ValveWork));
    return 1;
}

// XBOX 0x000eb5d0 PC 0x004e8550
static int ev_valve_exec(sfObj *obj)
{
    int rtv;
    ValveWork *result;

    result = (ValveWork *)obj->work_pt0;
    rtv = 0;
    if (result) {
        switch (obj->step) {
        case VALVE_STEP_ASK:
            if (ev_cmn_exec_mcd(obj)) {
                result->dir = 0;
                obj->step++;
            }
            break;
        case VALVE_STEP_ANSWER:
            if (MessageCtrlDtSelectedAtLast() == VALVE_ANSWER_LEFT) result->dir = -1;
            else if (MessageCtrlDtSelectedAtLast() == VALVE_ANSWER_RIGHT) result->dir = 1;
            rtv = 1;
            break;
        }
    }
    return rtv;
}

// XBOX 0x000eb650 PC 0x004e85d0
static int ev_valve_end(sfObj *obj)
{
    ValveWork *result;
    int floor;
    int scene;

    result = (ValveWork *)obj->work_pt0;
    if (result && result->dir) {
        scene = gamew.scene;
        floor = GameWaterPrisonSceneToFloor(scene);
        GameWaterRotateFloor(floor, result->dir);
        if (result->dir == -1) {
            if (scene == SCENE_MZ23_MIDDLE_3F) EventDriverWakeUpEvent(&ev_water0_valve_demo_at_3f_l, 0);
            else EventDriverWakeUpEvent(&ev_water0_valve_demo_l, 0);
            PlayerUIMotionStop();
        } else if (result->dir == 1) {
            if (scene == SCENE_MZ23_MIDDLE_3F) EventDriverWakeUpEvent(&ev_water0_valve_demo_at_3f_r, 0);
            else EventDriverWakeUpEvent(&ev_water0_valve_demo_r, 0);
            PlayerUIMotionStop();
        }
    }
    return 1;
}
_EventDriver ev_water0_valve = { 0, ev_valve_trgchk, ev_valve_init, ev_valve_exec, 0, ev_valve_end, 0, { (int)MsgWater0_101 } };

/* 3096: ends at once. It is there only for its event flag: Henry has been in scene 3. Event 33 waits for it (ev_water0_demo.c). */
// XBOX 0x000eb6d0 PC 0x004e8670
static int ev_water0_mz03_trgchk() { return !EVENT_FLAG_CHECK(EVENT_MZ03_SEEN); }
static int ev_water0_mz03_exec() { return 1; }
_EventDriver ev_water0_mz03_arrived = { 3096, ev_water0_mz03_trgchk, 0, ev_water0_mz03_exec };

/* ---------------------------------------------------------------- the peepholes: from a middle room into one of the eight cells around it

   The scene stays the same. Instead of its map the cell's model is loaded and drawn, the enemies of the cell are made, and Eileen or Andrew if they
   are there; Henry is put 5 m under the floor, out of sight. obj->kind (KIND in the scene's list) is the peephole's place, 0 to 7. The cell's model
   stands where the cell was before its floor was turned, so the camera goes to that place and not to the one where Henry is. Two more objects draw
   the cell (peep_room) and the picture of the hole in front of it (peep_hole). */

typedef struct {                                /* the camera at one of the eight places */
    sgVec4 pos;                                 /* 00 */
    sgVec4 target;                              /* 10 */
    sgVec4 view_vec;                            /* 20 where it looks now */
} PeepCam;                                      /* 0x30 bytes */
typedef struct {
    unsigned int id;                            /* 0 the archive */
    unsigned int emb_dark;                      /* 4 the model without light */
    unsigned int emb_bright;                    /* 8 */
    unsigned int tex;                           /* c */
} PeepFile;                                     /* 0x10 bytes */
typedef struct {
    sgVec4 pre_cam_pos;                         /* 00 the camera before. The first two, pre_radius and pre_viewangle are never read */
    sgVec4 pre_cam_target;                      /* 10 */
    sgVec4 pre_player_pos;                      /* 20 where Henry is put back to */
    float pre_radius;                           /* 30 */
    float pre_viewangle;                        /* 34 */
    PeepFile *file;                             /* 38 */
    int scene;                                  /* 3c the cell */
    int floor;                                  /* 40 MZ_FLOOR_1F to MZ_FLOOR_3F */
    sf2dQuad img;                               /* 48 not used */
    sfObj *peep_hole_img;                       /* c0 */
    sfObj *peep_room;                           /* c4 */
} PeepWork;                                     /* 0xc8 bytes */
/* the parts of the archive f: 0 the model with light, 1 the one without, 2 the texture */
#define PEEP_FILES(f) { f, ARC(f, 1), f, ARC(f, 2) }
#define PEEP_HOLE_TEX FILE_MZ_PEEP              /* black with a hole */
#define PEEP_MARGIN 96.0f                       /* the picture of the hole is larger than the screen */
#define PEEP_LOOK_MAX RAD(25.0f)                /* how far the player can look to a side, up or down */
#define ANDREW_SCENE 2                          /* Andrew's cell */
#define PEEP_OBJ_STEP_INIT 0                    /* sfObj.step of peep_hole and peep_room: after it they have nothing more to do */
#define PEEP_STEP_BEGIN 0                       /* that of the event */
#define PEEP_STEP_LIGHT 1
#define PEEP_STEP_LOOK 2
#define PEEP_STEP_END 3

static PeepCam param[8] = {
    { { 240.0f, -560.0f, -580.0f, 1.0f }, { 540.0f, -300.0f, -1320.0f, 1.0f } },
    { { 580.0f, -560.0f, -240.0f, 1.0f }, { 1320.0f, -300.0f, -540.0f, 1.0f } },
    { { 580.0f, -560.0f, 240.0f, 1.0f }, { 1320.0f, -300.0f, 540.0f, 1.0f } },
    { { 240.0f, -560.0f, 580.0f, 1.0f }, { 540.0f, -300.0f, 1320.0f, 1.0f } },
    { { -240.0f, -560.0f, 580.0f, 1.0f }, { -540.0f, -300.0f, 1320.0f, 1.0f } },
    { { -580.0f, -560.0f, 240.0f, 1.0f }, { -1320.0f, -300.0f, 540.0f, 1.0f } },
    { { -580.0f, -560.0f, -240.0f, 1.0f }, { -1320.0f, -300.0f, -540.0f, 1.0f } },
    { { -240.0f, -560.0f, -580.0f, 1.0f }, { -540.0f, -300.0f, -1320.0f, 1.0f } }
};
static PeepFile file_mz_1f[8] = {               /* the cells of each floor as they stood at first: here scenes 7 to 10, 2, 4 to 6 */
    PEEP_FILES(FILE_MZ07), PEEP_FILES(FILE_MZ08), PEEP_FILES(FILE_MZ09), PEEP_FILES(FILE_MZ10),
    PEEP_FILES(FILE_MZ02), PEEP_FILES(FILE_MZ04), PEEP_FILES(FILE_MZ05), PEEP_FILES(FILE_MZ06)
};
static PeepFile file_mz_2f[8] = {
    PEEP_FILES(FILE_MZ17), PEEP_FILES(FILE_MZ18), PEEP_FILES(FILE_MZ19), PEEP_FILES(FILE_MZ20),
    PEEP_FILES(FILE_MZ12), PEEP_FILES(FILE_MZ14), PEEP_FILES(FILE_MZ15), PEEP_FILES(FILE_MZ16)
};
static PeepFile file_mz_3f[8] = {
    PEEP_FILES(FILE_MZ27), PEEP_FILES(FILE_MZ28), PEEP_FILES(FILE_MZ29), PEEP_FILES(FILE_MZ30),
    PEEP_FILES(FILE_MZ22), PEEP_FILES(FILE_MZ24), PEEP_FILES(FILE_MZ25), PEEP_FILES(FILE_MZ26)
};
static unsigned int ev_water0_peep_file[] = { FILE_MZ07, PEEP_HOLE_TEX, ANDREW_FILE(0), EVENT_FILE_END };   /* the first is changed: see file_set */
/* what peep_room and peep_hole need to know, whose objects do not have the PeepWork */
static int g_peep_floor = 0;
static int g_peep_pos_no = 0;
static unsigned int g_model_id = 0;
static unsigned int g_tex_id = 0;

// XBOX 0x000eb6e0 PC 0x004e8680
static PeepFile *get_arc_ptr(int floor, int pos_no)
{
    PeepFile *rtv = 0;
    int rot;

    rot = GameWaterGetFloorRot(floor);
    switch (floor) {
    case MZ_FLOOR_1F:
        rtv = &file_mz_1f[(rot + pos_no) % 8];
        break;
    case MZ_FLOOR_2F:
        rtv = &file_mz_2f[(rot + pos_no) % 8];
        break;
    case MZ_FLOOR_3F:
        rtv = &file_mz_3f[(rot + pos_no) % 8];
        break;
    }
    return rtv;
}

static void file_set(sfObj *obj, PeepFile *file)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    ev_water0_peep_file[0] = file->id;
    EventInstSetFileList(inst, ev_water0_peep_file);
}

// XBOX 0x000eb750 PC 0x004e86f0
static void peep_cam_set(sfObj *obj)
{
    PeepWork *wk;
    short kind;
    int rot;
    int index;
    PeepCam *p;

    wk = (PeepWork *)obj->work_pt0;
    kind = obj->kind;
    rot = GameWaterGetFloorRot(wk->floor);
    index = (rot + kind) % 8;
    p = &param[index];
    sgVectorSub(p->view_vec, p->target, p->pos);
    sgVectorNormalize(p->view_vec, p->view_vec);
}

/* The right stick turns the view. With is_active 0 it goes back to the middle. */
// XBOX 0x000eb7a0 PC 0x004e8760
static void peep_cam_handle(sfObj *obj, int is_active)
{
    static float arg[3] = { RAD(540.0f), RAD(500.0f), 100.0f };     /* top speed, acceleration, brake: see FilterCameraMove_ViewSmooth */
    static sgVec4 ViewOmegaVec = { 0 };
    PeepWork *wk;
    short kind;
    int rot;
    int index;
    PeepCam *p;
    float side_ang;
    float up_ang;
    sgVec4 target;

    wk = (PeepWork *)obj->work_pt0;
    kind = obj->kind;
    rot = GameWaterGetFloorRot(wk->floor);
    index = (rot + kind) % 8;
    p = &param[index];
    side_ang = 0.0f;
    up_ang = 0.0f;

    if (is_active) {
        float x = GamePadGetAnalogRX(0) * PEEP_LOOK_MAX;
        float y = GamePadGetAnalogRY(0) * -PEEP_LOOK_MAX;
        side_ang = x;
        up_ang = y;
    }

    FilterCameraMove_SearchView(target, p->target, p->pos, side_ang, up_ang);
    FilterCameraMove_ViewSmooth(p->view_vec, ViewOmegaVec, target, p->pos, arg[0], arg[1], arg[2]);
    sgVector3Add(target, p->pos, p->view_vec);
    CameraEngine_SetBypassCamera(p->pos, target, 1.434f);
}

/* Is Andrew in the cell that Henry looks into? */
// XBOX 0x000eb880 PC 0x004e8920
static int ev_water0_peep_andrew_trg(sfObj *obj)
{
    PeepWork *wk;

    wk = (PeepWork *)obj->work_pt0;
    if (ev_water0_andrew_trg() && wk->scene == ANDREW_SCENE) return 1;
    return 0;
}

/* The hole stays over the point that the camera looked at first. */
// XBOX 0x000eb8b0 PC 0x004e8950
static void peep_hole_draw(sfObj *obj)
{
    sf2dQuad *img;
    int pos_no;
    PeepCam *cp;
    sgTexData *tex;
    unsigned int cbp;
    sgMat4 wvm;
    sgVec4 pos;
    float dx;
    float dy;
    float ratio;
    float len;
    sgVec4 target;

    img = (sf2dQuad *)obj->work_pt0;
    if (img) {
        pos_no = g_peep_pos_no;
        tex = sf2dGetTex(PEEP_HOLE_TEX, 0);
        cbp = sf2dGetCBP(PEEP_HOLE_TEX, 0);
        cp = &param[(GameWaterGetFloorRot(g_peep_floor) + pos_no) % 8];

        sgVector3Sub(target, cp->target, cp->pos);
        len = sgVector3Length(target);
        sfCameraGetWorldViewMatrix(wvm);
        sgMatrixRotTransPers(pos, wvm, cp->target);
        ratio = sfCameraNearZ() / len;
        dx = pos[0] * ratio;
        dy = pos[1] * ratio;

        sf2dQuadSetXY(img, sfSysEnvDrawBufferWidth() * 0.5f + dx, sfSysEnvDrawBufferHeight() * 0.5f + dy);
        sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
        sf2dDraw(img, SF_2D_QUAD);
    }
}

// XBOX 0x000eba00 PC 0x004e8a90
static void peep_hole_init(sfObj *obj)
{
    float w;
    float h;
    float aspect;
    sf2dQuad *img;

    if (obj) {
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sf2dQuad));
        img = (sf2dQuad *)obj->work_pt0;
        if (img) {
            /* the aspect ratio without the factor of SCR_PIXEL_ASPECT (sys_env.h) */
            aspect = sfSysEnvDrawBufferWidth() * 3.0f / (sfSysEnvDrawBufferHeight() * 4.0f);
            w = (sfSysEnvDrawBufferWidth() + PEEP_MARGIN) * aspect;
            h = sfSysEnvDrawBufferHeight() + PEEP_MARGIN;
            sf2dConstruct(img, SF_2D_QUAD);
            sf2dQuadSetOffsetXY(img, w * 0.5f, h * 0.5f);
            sf2dQuadSetXYWH(img, sfSysEnvDrawBufferWidth() * 0.5f, sfSysEnvDrawBufferHeight() * 0.5f, w, h);
            sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
            sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
            sf2dQuadSetUV(img, 0, 0, 256, 256);
            sf2dQuadSetScaleX(img, 1.4f);
            sf2dQuadSetScaleY(img, 1.4f);
            sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
            sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
            sf2dSetZ(img, SF_2D_QUAD, 0xffff);
            sf2dSetTest(img, SF_2D_QUAD, 0x4000d);              /* only pixels whose alpha is over 0 */
            GameObjSetRenderFunc(obj, peep_hole_draw);
        }
    }
}

// XBOX 0x000ebbb0 PC 0x004e8c10
static void peep_hole_exec(sfObj *obj)
{
    switch (obj->step) {
    case PEEP_OBJ_STEP_INIT:
        peep_hole_init(obj);
        obj->step++;
        break;
    }
}

// XBOX 0x000ebbd0 PC 0x004e8c30
static void peep_room_draw(sfObj *obj)
{
    sgEMModel *mdl;

    if (pcNoEffects) return;
    mdl = (sgEMModel *)obj->work_pt0;
    if (mdl) sgEMRenderDraw(mdl);
}

// XBOX 0x000ebc00 PC 0x004e8c50
static void peep_room_init(sfObj *obj)
{
    sgEMModel *mdl;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sgEMModel));
    mdl = (sgEMModel *)obj->work_pt0;
    if (mdl) {
        sgEMModelConstruct(mdl);
        sgEMModelSetModelData(mdl, sfFileArcGetAddress(g_model_id));
        sgEMModelSetTexture(mdl, sfFileArcGetAddress(g_tex_id));
        sgEMModelSetGlobalTexture(mdl, sfFileArcGetAddress(MZ_GLOBAL_TEX));
        GameObjSetRenderFunc(obj, peep_room_draw);
    }
}

// XBOX 0x000ebc70 PC 0x004e8cc0
static void peep_room_exec(sfObj *obj)
{
    switch (obj->step) {
    case PEEP_OBJ_STEP_INIT:
        peep_room_init(obj);
        obj->step++;
        break;
    }
}

// XBOX 0x000ebc90 PC 0x004e8ce0
static int ev_water0_peep_init(sfObj *obj)
{
    int peep_scene;
    int floor;
    int pos_no;
    PeepWork *wk;
    _EventInst *evinst;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PeepWork));
    wk = (PeepWork *)obj->work_pt0;
    if (wk) {
        pos_no = (short)obj->kind;
        evinst = EventObjEventinst(obj);
        switch (gamew.scene) {
        case SCENE_MZ03_MIDDLE_1F:
            floor = MZ_FLOOR_1F;
            break;
        case SCENE_MZ13_MIDDLE_2F:
            floor = MZ_FLOOR_2F;
            break;
        case SCENE_MZ23_MIDDLE_3F:
            floor = MZ_FLOOR_3F;
            break;
        }

        peep_scene = GameWaterPosToScene(floor, pos_no);
        wk->scene = peep_scene;
        wk->floor = floor;
        wk->file = get_arc_ptr(floor, pos_no);
        CameraEngine_GetCameraPosition(wk->pre_cam_pos);
        CameraEngine_GetCameraTargetPosition(wk->pre_cam_target);
        wk->pre_radius = CameraEngine_GetCameraHitRadius();
        wk->pre_viewangle = CameraEngine_GetViewAngle();

        /* the cell's files, with or without light */
        file_set(obj, wk->file);
        if (GameWaterIsBright(peep_scene)) g_model_id = wk->file->emb_bright;
        else g_model_id = wk->file->emb_dark;
        g_tex_id = wk->file->tex;
        g_peep_pos_no = pos_no;
        g_peep_floor = floor;

        EventInstSetFadeflag(evinst, 1);
        PlayerUIMotionStop();
        miscMapMzPeepRec(peep_scene);           /* the map shows from now on that Henry has looked into it */

        /* who is in the cell */
        EnemyEventClear(ENEMY_EVENT_PEEP_END);
        GameObjSetSceneOnlyEnemy(peep_scene);
        if (ev_water0_peep_andrew_trg(obj)) ev_water0_andrew_init();
        EileenEventMZPeepStandSet(peep_scene);

        GameGuiDispOff();
    }
    return 1;
}

// XBOX 0x000ebdf0 PC 0x004e8e40
static int ev_water0_peep_exec(sfObj *obj)
{
    int rtv;
    PeepWork *wk;
    _EventInst *inst;                           /* never read */
    sgVec4 player_pos;

    wk = (PeepWork *)obj->work_pt0;
    rtv = 0;
    if (wk) {
        inst = EventObjEventinst(obj);
        switch (obj->step) {
        case PEEP_STEP_BEGIN:
            GameCommonMapDrawOff();
            PlayerGetPos(wk->pre_player_pos, PLAYER_HENRY);
            sgVectorCopy(player_pos, wk->pre_player_pos);
            player_pos[1] += METER(5.0f);
            PlayerSetLocalPos(player_pos, PLAYER_HENRY);
            GameWaterPeepingFlagOn();           /* the ladder's shadow goes too (ev_mz_ladder_shadow_exec) */

            wk->peep_room = sfObjAllocate();
            if (wk->peep_room) {
                sfObjConstruct(wk->peep_room, peep_room_exec);
                GameObjConstruct(wk->peep_room, GAME_OBJ_TYPE_FIGURE);
            }
            wk->peep_hole_img = sfObjAllocate();
            if (wk->peep_hole_img) {
                sfObjConstruct(wk->peep_hole_img, peep_hole_exec);
                GameObjConstruct(wk->peep_hole_img, GAME_OBJ_TYPE_EFFECT);
            }
            obj->step++;
            break;

        case PEEP_STEP_LIGHT:                   /* the picture comes back in half a second */
            peep_cam_set(obj);
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
            obj->step++;
            break;

        case PEEP_STEP_LOOK:                    /* Henry looks, until the player breaks off */
            peep_cam_handle(obj, 1);
            if (GamePadChkTrg(0, KEY_CANCEL)) {
                sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
                obj->step++;
            }
            if (ev_water0_peep_andrew_trg(obj)) {
                ev_water0_andrew_exec();
                if (DemoPlayFlag()) {           /* always the same here, whatever the distance */
                    DemoSetSoundVolume(0.4f);
                    DemoSetMessageAlpha(0x40);
                }
            }
            break;

        case PEEP_STEP_END:                     /* until it is dark */
            peep_cam_handle(obj, 0);
            if (sfFilterAutoFadeCheckEnd()) rtv = 1;
            break;
        }
    }
    return rtv;
}

// MATCH: nothing uses wk here. But this one mention of obj->work_pt0 more makes compiler 7.1 read the field twice, as the program does; without it the
// value is read once and the code is another. The prototype has two lines without code at this place (843, 844), room for the declaration.
// XBOX 0x000ebfb0 PC 0x004e9030
static int ev_water0_peep_draw(sfObj *obj)
{
    if (obj->work_pt0) {
        PeepWork *wk = (PeepWork *)obj->work_pt0;

        if (ev_water0_peep_andrew_trg(obj)) ev_water0_andrew_draw();
    }
    return 1;
}

// XBOX 0x000ebfe0 PC 0x004e9060
static int ev_water0_peep_end(sfObj *obj)
{
    PeepWork *wk;

    wk = (PeepWork *)obj->work_pt0;
    if (wk) {
        sfFilterAutoFadeSetCurrent(0x80);
        GameCommonMapDrawOn();
        PlayerSetLocalPos(wk->pre_player_pos, PLAYER_HENRY);
        EnemyEventHappen(ENEMY_EVENT_PEEP_END); /* the enemies of the cell remove themselves */
        if (ev_water0_peep_andrew_trg(obj)) ev_water0_andrew_end();
        EileenEventMZPeepStandEnd();
        GameWaterPeepingFlagOff();
        if (wk->peep_room) GameObjDestruct(wk->peep_room);
        if (wk->peep_hole_img) GameObjDestruct(wk->peep_hole_img);
        GameGuiDispOn();
    }
    return 1;
}
_EventDriver ev_water0_peep = { 0, 0, ev_water0_peep_init, ev_water0_peep_exec, ev_water0_peep_draw, ev_water0_peep_end, ev_water0_peep_file };

/* 3097, in scenes 23 and 33, once the water runs and the note with the number has been taken: a ghost was to appear in the water. But what
   EnemyEventHappen calls for it is empty (water_ghost_appear in en_event.c), and nobody else asks for it: nothing happens. */
// XBOX 0x000ec070 PC 0x004e90f0
static int ev_water0_ghost_appear_exec()
{
    EnemyEventHappen(ENEMY_EVENT_WATERGHOSTAPPEAR);
    return 1;
}
_EventDriver ev_water0_ghost_appear = { 3097, 0, 0, ev_water0_ghost_appear_exec };

/* ---------------------------------------------------------------- 225: the lock with numbers in scene 38

   0302 opens it. The event starts only when the plate of surveillance, which hangs there, has been taken
   (EVENT_PLATE_OF_SURVEILLANCE_TAKEN). Without light in the scene there is only a message. With light the game stands still: the picture goes dark,
   then pausefunc_ev_panel_main runs in its place until it sets is_panel_func_end. The building world has the same lock with other numbers
   (ev_building0_etc.c). What was pressed is kept by ev_panel.c. */

#define PANEL_FILE ARC(FILE_MZ38, 7)            /* its picture */
#define SE_PANEL_BUTTON 50603
#define SE_PANEL_RIGHT 50604
#define SE_PANEL_WRONG 50605
typedef struct {
    EvPanel panel;                              /* 000 */
    sf2dQuad img;                               /* 040 the whole panel */
    sf2dQuad button_img;                        /* 0b8 one button; drawn again for each */
    sf2dQuad asterisk;                          /* 130 stands on the panel's display for a figure */
    sf2dQuad cursor;                            /* 1a8 */
    unsigned char btn_timer;                    /* 220 frames for which the button still looks pressed */
    char pushed_btn;                            /* 221 -1: none */
    unsigned char is_panel_ok;                  /* 222 the answer was right */
    unsigned char step;                         /* 223 PANEL_STEP_... */
    unsigned char step_s;                       /* 224 never read */
    unsigned char is_panel_func_end;            /* 225 */
    unsigned char wait;                         /* 226 frames in PANEL_STEP_RESULT */
} EvPanelWork;                                  /* 0x228 bytes */
enum { PANEL_STEP_BEGIN, PANEL_STEP_FADE_IN, PANEL_STEP_MAIN, PANEL_STEP_RESULT, PANEL_STEP_END = 100 };
#define PASSWORD_STEP_BEGIN 0                   /* sfObj.step of the event around the panel */
#define PASSWORD_STEP_FADE_OUT 1
#define PASSWORD_STEP_PANEL 2
#define PASSWORD_STEP_FADE_IN 3

static EvPanelButton button_atari[PANEL_KEY_MAX] = {            /* "atari": where a button can be hit */
    { 250, 247, 18, 18 }, { 227, 224, 18, 18 }, { 250, 224, 18, 18 }, { 273, 224, 18, 18 }, { 227, 200, 18, 18 }, { 250, 200, 18, 18 },
    { 273, 200, 18, 18 }, { 227, 177, 18, 18 }, { 250, 177, 18, 18 }, { 273, 177, 18, 18 }, { 227, 247, 18, 18 }, { 273, 247, 18, 18 }
};
static const char answer[PANEL_FIGURES] = { 0, 3, 0, 2 };
static EvPanelWork ev_panel_work;

// XBOX 0x000ec080 PC 0x004dc600
static void bg_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 512.0f, 448.0f);
    sf2dQuadSetColor(img, 0x80606060, 0x80606060, 0x80606060, 0x80606060);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 448);
}

// XBOX 0x000ec0e0 PC 0x004dc660
static void button_img_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 24.0f, 24.0f);
    sf2dQuadSetColor(img, 0x80606060, 0x80606060, 0x80606060, 0x80606060);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 24, 24);
}

// XBOX 0x000ec140 PC 0x004dc6c0
static void asterisk_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 24.0f, 24.0f);
    sf2dQuadSetColor(img, 0x80404040, 0x80404040, 0x80404040, 0x80404040);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 24, 24);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
}

// XBOX 0x000ec1c0 PC 0x004e9100
static void cursor_init(sf2dQuad *img, float x, float y)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, x, y, 32.0f, 32.0f);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 480, 448, 512, 480);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
}

static void bg_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(img, SF_2D_QUAD);
}

/* The twelve buttons. Their pictures stand side by side in the file, first the two that cannot be pressed; the pressed ones are below. */
// XBOX 0x000ec250 PC 0x004e9190
static void button_img_draw(sf2dQuad *img, int pushed_number)
{
    sgTexData *tex;
    unsigned int cbp;
    int i;
    EvPanelButton *b;
    float u, v;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    b = button_atari;
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    for (i = 0; i < sizeof(button_atari) / sizeof(button_atari[0]); b++, i++) {
        v = 448.0f;
        sf2dQuadSetXYWH(img, b->x, b->y, 24.0f, 24.0f);
        if (i == pushed_number) v = 472.0f;
        if (i < 10) u = (i + 2) * 24.0f;
        else u = (i - 10) * 24.0f;
        sf2dQuadSetUV(img, (int)u, (int)v, (int)(u + 24.0f), (int)(v + 24.0f));
        sf2dDraw(img, SF_2D_QUAD);
    }
}

// XBOX 0x000ec370 PC 0x004e9260
static void asterisk_draw(sf2dQuad *img, int ast_num)
{
    sgTexData *tex;
    unsigned int cbp;
    int i;

    if (ast_num) {
        tex = sf2dGetTex(PANEL_FILE, 0);
        cbp = sf2dGetCBP(PANEL_FILE, 0);
        sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
        for (i = 0; i < ast_num; i++) {
            sf2dQuadSetXYWH(img, i * 15.0f + 231.0f, 139.0f, 14.0f, 14.0f);
            sf2dQuadSetUV(img, 288, 448, 302, 462);
            sf2dDraw(img, SF_2D_QUAD);
        }
    }
}

static void cursor_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PANEL_FILE, 0);
    cbp = sf2dGetCBP(PANEL_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(img, SF_2D_QUAD);
}

static void cursor_set_xy(sf2dQuad *img, float x, float y) { sf2dQuadSetXYWH(img, x, y, 32.0f, 32.0f); }

/* Without light: "It's dark and I can't see the buttons." The event has just set its flag, EVENT_MZ_LOCK_SOLVED (EventObjDestruct sets the flags
   before it calls the end function), so the end function takes it back. */
// XBOX 0x000ec420 PC 0x004e9310
static int ev_water0_password_dark_exec(sfObj *obj) { return ev_cmn_exec_mcd(obj); }
static int ev_water0_password_dark_draw() { return 1; }

// XBOX 0x000ec430 PC 0x004e9320
static int ev_water0_password_dark_end()
{
    EVENT_FLAG_OFF(EVENT_MZ_LOCK_SOLVED);
    return 1;
}

// XBOX 0x000ec440 PC 0x004e9330
static void pausefunc_ev_panel_init(void)
{
    memset(&ev_panel_work, 0, sizeof(ev_panel_work));
    ev_panel_init(&ev_panel_work.panel, button_atari, PANEL_BUTTON_MAX, PANEL_FIGURES);
    ev_panel_set_cursor_pos(&ev_panel_work.panel, 256.0f, 224.0f);
    ev_panel_work.btn_timer = 0;
    ev_panel_work.pushed_btn = -1;
    ev_panel_work.is_panel_ok = 0;

    bg_init(&ev_panel_work.img);
    button_img_init(&ev_panel_work.button_img);
    asterisk_init(&ev_panel_work.asterisk);
    cursor_init(&ev_panel_work.cursor, 256.0f, 224.0f);
}

/* Returns whether the figures pressed so far are shown; 0 if there is no pnl. The name is ours: the prototype has no such function.
   MATCH: the check for pnl, which cannot fail here (the one caller hands in the address of a static structure). Certain: the Xbox program
   widens the byte and tests the whole word in pausefunc_ev_panel_draw (movzx eax, test eax, eax). Tried there: the field read in place, with
   and without `val`, and this function without the check: 16 bytes differ each time. With the check the bytes are the program's, in this
   wording (the one ev_panel.c's functions have), with an early return, and with `?:`. Each of the three files with a panel
   (ev_3ldk0_etc.c, ev_building0_etc.c, ev_water0_etc.c) has its own copy; whether the developers had one function for all is not known. */
static __inline int ev_panel_is_number_disp(EvPanel *pnl)
{
    int rtv = 0;
    if (pnl) rtv = pnl->number_disp_ok;
    return rtv;
}

/* The panel, the buttons, below it the figures pressed so far as text, and on the panel's display an asterisk for each. */
// XBOX 0x000ec4d0 PC 0x004e93c0
static void pausefunc_ev_panel_draw(void)
{
    static char buf[16];
    int ast_num = 0;
    EvPanelWork *wk = &ev_panel_work;
    int i, val, mes_id;

    bg_draw(&wk->img);
    button_img_draw(&wk->button_img, wk->pushed_btn);
    memset(buf, -1, sizeof(buf));
    ev_panel_get_result(&wk->panel, buf);

    val = ev_panel_is_number_disp(&wk->panel);
    if (val) {
        for (i = 0; i < sizeof(answer); i++) {
            if (buf[i] == -1) continue;
            val = buf[i];
            if (val >= 0 && val <= 9) mes_id = val + MES_DIGIT_0;
            else if (val == 10) mes_id = MES_KEY_STAR;                    /* this and the next are never reached: these two cannot be pressed */
            else if (val == 11) mes_id = MES_KEY_SHARP;
            else mes_id = -1;
            if (mes_id != -1) MessagePut(MES_PACK_COMMON, mes_id, 192 + i * 20, 384);
        }
    }

    for (i = 0; i < PANEL_FIGURES; i++) {
        if (buf[i] != -1) ast_num++;
    }
    asterisk_draw(&wk->asterisk, ast_num);
    cursor_draw(&wk->cursor);
}

/* One frame of the lock, instead of the game (EventPauseFuncSet). */
// XBOX 0x000ec660 PC 0x004e9550
static void pausefunc_ev_panel_main(void)
{
    int f_rtv;
    float x, y;
    EvPanelWork *wk = &ev_panel_work;
    int id;

    sfPadGet(0);
    x = 0.0f;
    y = 0.0f;

    switch (wk->step) {
    case PANEL_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS());
        GameGuiDispOff();
        wk->step++;
        wk->step_s = 0;
    /* fall through */
    case PANEL_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_MAIN:                       /* the player presses buttons */
        ev_panel_get_cursor_pos(&wk->panel, &x, &y);
        cursor_set_xy(&wk->cursor, x, y);
        if (GamePadChkTrg(0, KEY_ACTION)) {
            id = ev_panel_get_id(&wk->panel);
            if (id != -1) {
                sfSeCallEx(SE_PANEL_BUTTON, 1.0f, 0.0f, 0, 1);
                wk->btn_timer = 4;
                wk->pushed_btn = id;
            }
        }

        f_rtv = ev_panel_exec(&wk->panel);
        if (f_rtv != PANEL_GOES_ON) {
            if (f_rtv == PANEL_FULL) {          /* four figures; otherwise the player breaks off */
                if (ev_panel_check_answer(&wk->panel, (char *)answer)) {
                    sfSeCallEx(SE_PANEL_RIGHT, 1.0f, 0.0f, 0, 1);
                    wk->is_panel_ok = 1;
                } else {
                    sfSeCallEx(SE_PANEL_WRONG, 1.0f, 0.0f, 0, 1);
                }
            }
            wk->wait = 0;
            wk->step++;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_RESULT:                     /* half a second, or until a button is pressed */
        if (GamePadChkTrg(0, KEY_ACTION) || GamePadChkTrg(0, KEY_CANCEL) || ++wk->wait > sfSysEnvFPS() / 2) {
            wk->panel.number_disp_ok = 0;
            sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS());
            wk->step = PANEL_STEP_END;
            wk->step_s = 0;
        }
        break;

    case PANEL_STEP_END:                        /* until it is dark; then the game goes on */
        if (sfFilterAutoFadeCheckEnd()) {
            EventPauseFuncEnd();
            GameGuiDispOn();
            wk->is_panel_func_end = 1;
        }
        break;
    }

    if (wk->btn_timer) {
        wk->btn_timer--;
        if (wk->btn_timer == 0) {
            wk->pushed_btn = -1;
            wk->btn_timer = 0;
        }
    }

    pausefunc_ev_panel_draw();
}

// XBOX 0x000ec900 PC 0x004e9810
static int ev_water0_password_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (!GameWaterIsBright(SCENE_MZ38_CELLAR_LOCK)) {
        EventInstSetExecFunc(inst, ev_water0_password_dark_exec);
        EventInstSetDrawFunc(inst, ev_water0_password_dark_draw);
        EventInstSetEndFunc(inst, ev_water0_password_dark_end);
        ev_cmn_init_mcd_val0(obj);
    } else {
        pausefunc_ev_panel_init();
        EventInstSetPlayerStopMatchless(inst, 1);
    }
    return 1;
}

// XBOX 0x000ec970 PC 0x004e9880
static int ev_water0_password_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case PASSWORD_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        obj->step++;
    /* fall through */
    case PASSWORD_STEP_FADE_OUT:                /* when it is dark the game stops and the lock takes over */
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step++;
            EventPauseSet();
            EventPauseFuncSet(pausefunc_ev_panel_main);
        }
        break;

    case PASSWORD_STEP_PANEL:                   /* the lock is done: right, it stays dark for the next scene; wrong, the picture comes back */
        if (ev_panel_work.is_panel_func_end) {
            EventPauseReset();
            if (!ev_panel_work.is_panel_ok) {
                sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
                obj->step++;
            } else {
                rtv = 1;
            }
        }
        break;

    case PASSWORD_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) rtv = 1;
        break;
    }
    return rtv;
}

static int ev_water0_password_draw() { return 1; }

/* The right number: through door 12 to scene 39. Otherwise the event's flag, which has just been set, is taken back: with it the door would be open
   (doorfunc_mz.c). */
// XBOX 0x000eca40 PC 0x004e9950
static int ev_water0_password_end()
{
    EvPanelWork *wk = &ev_panel_work;

    if (wk->is_panel_ok) {
        EVENT_FLAG_ON(EVENT_MZ_LOCK_SOLVED);
        GameSetNextSceneDoor(SCENE_MZ39_CELLAR_LAST, 12);
        DoorSeCallOpenInstantly(DOOR_MAT_STEEL);
        DoorSeCallCloseReserve(DOOR_MAT_STEEL);
    } else {
        EVENT_FLAG_OFF(EVENT_MZ_LOCK_SOLVED);
    }
    ev_panel_end(&wk->panel);
    return 1;
}
_EventDriver ev_water0_password = {
    225, 0, ev_water0_password_init, ev_water0_password_exec, ev_water0_password_draw, ev_water0_password_end, 0, { (int)MsgWater0_281_01 }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
