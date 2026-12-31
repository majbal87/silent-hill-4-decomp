/* sh4/game/room/room_outside.c: looking out of the flat's windows. An event (ev_room_outside: the window of the living room, ev_room_outside2: that
   of the bedroom) loads the street as it is at that time of day, moves the camera there and lets the player look round. The street has cars, people,
   lamps and rare sights (the other room_outside_*.c files). If the story has a scene to show there (room_outside_demomob.c), the camera looks at that
   instead. With the action button Henry knocks on the window. */
#include "game_room.h"
#include "sf_2d.h"
#include "sf_filter.h"
#include "sf_geometry.h"
#include "sg_animedata.h"
#include "sg_emrender.h"
#include "sg_intersect.h"
#include "sg_texture.h"
#include "pc_input.h"
#include "ev_3ldk0.h"
#include <stdlib.h>

#define NOON_FILE(n) (FILE_TW00 + ((n) << 16))          /* the street by day, in the evening, at night */
#define EVENING_FILE(n) (FILE_TW01 + ((n) << 16))
#define NIGHT_FILE(n) (FILE_TX00 + ((n) << 16))
#define SE_KNOCK 50712
#define RADIAN(deg) ((deg) * 0.017453292f)
#define EVENT_FILM_1_OVER 1505                          /* event 68, the film between the prologue and Henry's waking up */

/* the event's sfObj.kind: bit 0 the window (stand_position), bits 4 to 7 the time of day (GAME_3LDK_TIME_...) */
#define KIND_WINDOW  1
#define KIND_EVENING 0x10
#define KIND_NIGHT   0x20
#define KIND_TIME    0xf0
/* the steps of RoomOutSideWindow */
#define OUTSIDE_STEP_INIT       0               /* out of the flat */
#define OUTSIDE_STEP_SET_UP     1               /* the street, the camera's place, light and fog, and all that moves */
#define OUTSIDE_STEP_LIGHTEN    2               /* two lights more, and the picture grows light */
#define OUTSIDE_STEP_LOOK       3               /* he looks out */
#define OUTSIDE_STEP_LEAVE      0xff            /* back into the flat, once the picture is dark */
/* and those inside OUTSIDE_STEP_LEAVE (step_s) */
#define LEAVE_STEP_DARKEN       0
#define LEAVE_STEP_WAIT         1
#define LEAVE_STEP_END          2

/* These structures are unnamed in the prototype */
typedef struct {
    sgVec4 position;                            /* 00 the camera */
    sgVec4 view_direction;                      /* 10 */
    float rl_angle;                             /* 20 -1 to 1: how far it looks to the side, */
    float ud_angle;                             /* 24 and up or down */
    int stand_position;                         /* 28 0: the window of the bedroom, 1: of the living room */
    int time;                                   /* 2c GAME_3LDK_TIME_... */
    sgEMModel em_model;                         /* 30 the street */
    void *model_data;                           /* 44 */
    sgTexArc *global_texture;                   /* 48 */
    sgTexArc *local_texture;                    /* 4c */
    sgTexArc *window_texture;                   /* 50 the frame of the window */
    int debug_flag;                             /* 54 always 0 */
    sfObj *demo_mob;                            /* 58 the tenants opposite; 0 while a scene runs */
    sfObj *demo_mob_event;                      /* 5c the scene, or what an earlier one has left behind */
    sfObj *cars_control;                        /* 60 */
    sfObj *mobs_control;                        /* 64 passers-by */
    sfObj *mobetc_control;                      /* 68 the rare sights */
    sfObj *out_lights;                          /* 6c the lamps */
    float pre_view_angle;                       /* 70 not used, the static variable is; pre_...: how it was in the flat */
    int pre_fog_enable;                         /* 74 */
    u8 pre_fog_color[4];                        /* 78 */
    sfFogParams pre_fog_params;                 /* 7c */
} OutSideWork;                                  /* 0x90 bytes */
typedef struct {                                /* a file with the fog */
    float near_;                                /* 0 */
    float far_;                                 /* 4 */
    u8 col[4];                                  /* 8 */
    u8 near_pow;                                /* c */
    u8 far_pow;                                 /* d */
} OutSideFog;
typedef struct { int model_no, texture_no, global_texture_no, lights_no, fog_no; } OutSideModel;        /* files */

int RoomOutSideWindowTrg(void);
int RoomOutSideWindowInit(sfObj *obj);
int RoomOutSideWindow(sfObj *obj);
int RoomOutSideWindowDraw(sfObj *obj);
int RoomOutSideWindowEnd(sfObj *obj);
static void RoomOutSideWindow_FrameDraw(sfObj *obj);

static unsigned int room_outside_load_files_noon[4] = { NOON_FILE(0), CAR_FILE(0), MOB_FILE(0), EVENT_FILE_END };
static unsigned int room_outside_load_files_evening[4] = { EVENING_FILE(0), CAR_FILE(0), MOB_FILE(0), EVENT_FILE_END };
static unsigned int room_outside_load_files_night[4] = { NIGHT_FILE(0), CAR_FILE(0), MOB_FILE(0), EVENT_FILE_END };
_EventDriver ev_room_outside = {
    0, RoomOutSideWindowTrg, RoomOutSideWindowInit, RoomOutSideWindow, RoomOutSideWindowDraw, RoomOutSideWindowEnd, blank_loadfiles
};
_EventDriver ev_room_outside2 = {
    0, RoomOutSideWindowTrg, RoomOutSideWindowInit, RoomOutSideWindow, RoomOutSideWindowDraw, RoomOutSideWindowEnd, blank_loadfiles
};
static sgVec4 stand_positions[2] = { { 0.0f, -1640.0f, -1000.0f, 1.0f }, { 0.0f, -1640.0f, 0.0f, 1.0f } };
static sgVec4 view_direction[2] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f } };
static float initial_value[2][2] = { { -0.00434f, 0.996445f }, { -0.00434f, 0.996445f } };      /* rl_angle, ud_angle */
static OutSideModel tw_models[3] = {
    { NOON_FILE(2), NOON_FILE(0), NOON_FILE(1), NOON_FILE(3), NOON_FILE(4) },
    { EVENING_FILE(2), EVENING_FILE(0), EVENING_FILE(1), EVENING_FILE(3), EVENING_FILE(4) },
    { NIGHT_FILE(3), NIGHT_FILE(0), NIGHT_FILE(1), NIGHT_FILE(4), NIGHT_FILE(5) },
};
static int knock_window;                        /* 1: Henry knocks in this frame; the window is drawn about 2 pixels lower */
static sgMat4 pre_camera;                       /* kept, but never set back */
static float pre_far_z;
static float pre_view_angle;
static void *data_load_addr;                    /* the files are loaded above here */

static void SetMobCharacters(OutSideWork *work)
{
    sfObj *optr = sfObjAllocate();
    sfObjConstruct(optr, RoomOutSideDemoMobControl);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    work->demo_mob = optr;
}

/* Makes the objects for all that moves outside. If the story has a scene to show, that comes in place of the tenants. */
// PC 0x0054b9e0
static void SetCharacters(OutSideWork *work)
{
    sfObj *optr;

    if (RoomOutSideMobEventCanStartCheck()) {
        RoomOutSideEventMovingFlagSet(1);
        optr = sfObjAllocate();
        sfObjConstruct(optr, RoomOutSideDemoMobEventControl);
        sfObjSetThread(optr, GAME_THREAD_DEMO);
        work->demo_mob_event = optr;
    } else {
        RoomOutSideEventMovingFlagSet(0);
        optr = sfObjAllocate();
        sfObjConstruct(optr, RoomOutSideDemoMobControl);
        sfObjSetThread(optr, GAME_THREAD_DEMO);
        work->demo_mob = optr;
        optr = sfObjAllocate();
        sfObjConstruct(optr, RoomOutSideDemoMobEventAgainControl);
        sfObjSetThread(optr, GAME_THREAD_DEMO);
        work->demo_mob_event = optr;
    }

    optr = sfObjAllocate();
    sfObjConstruct(optr, RoomOutSideCarsControl);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    work->cars_control = optr;
    optr->func(optr);                           /* at once: a scene may want its ambulance */

    optr = sfObjAllocate();
    sfObjConstruct(optr, RoomOutSideMobControl);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    work->mobs_control = optr;

    RoomOutSideKubiSetRand();
    optr = sfObjAllocate();
    sfObjConstruct(optr, RoomOutSideEtcControl);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    work->mobetc_control = optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, OutSideLights);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    work->out_lights = optr;
}

static void DeleteCharacters(OutSideWork *work)
{
    sfObjDestruct(work->demo_mob);
    sfObjDestruct(work->demo_mob_event);
    sfObjDestruct(work->cars_control);
    sfObjDestruct(work->mobs_control);
    sfObjDestruct(work->mobetc_control);
    sfObjDestruct(work->out_lights);
}

/* Turns the view with the right stick or the mouse, up to 47.5 degrees to each side and 17.5 up and down; or to where a scene is to be seen. */
// PC 0x0054bae0
static void MoveView(OutSideWork *work)
{
    float x;
    float y;
    float dx;
    float dy;
    sgVec4 vx;
    sgVec4 vy;
    sgVec4 vz;
    float a;
    float len;                                  /* STAND-IN: pad_x and pad_y are never read */
    float pad_x, pad_y;

    if (RoomOutSideEventMovingCheck()) {
        GetMobEventViewDirection(work->stand_position, &work->rl_angle, &work->ud_angle);
    } else {
        dx = 0.02f * 30.0f / sfSysEnvFPS();
        dy = 0.05f * 30.0f / sfSysEnvFPS();
        x = GamePadGetAnalogRX(0);
        y = GamePadGetAnalogRY(0);
        pad_x = x;
        pad_y = y;
        /* The mouse goes before the stick. BUG (original): x and y are meant to stay within -1 to 1, but abs is the one for whole numbers: up to 2
           gets through, and the view can turn twice as fast as with the stick (the same in player_3ldk_ui.c). */
        if (mouseMovedX()) {
            x = mouseDX() * (1.0f / 24.0f);
            len = abs(x);
            if (1.0f < len) x /= len;
        }
        if (mouseMovedY()) {
            y = mouseDY() * (1.0f / 24.0f);
            len = abs(y);
            if (1.0f < len) y /= len;
        }

        dx = dx * x;
        dy = dy * y;
        work->rl_angle += dx;
        work->ud_angle += dy;
        if (work->rl_angle > 1.0f) work->rl_angle = 1.0f;
        if (work->rl_angle < -1.0f) work->rl_angle = -1.0f;
        if (work->ud_angle > 1.0f) work->ud_angle = 1.0f;
        if (work->ud_angle < -1.0f) work->ud_angle = -1.0f;
    }

    /* first up or down about vx, then to the side about vy */
    sgVectorCopy(vz, view_direction[work->stand_position]);
    sgVector3Cross(vx, sg_vector_unit_y, vz);
    sgVector3Normalize(vx, vx);
    a = work->ud_angle * RADIAN(17.5f);
    {
        sgVec4 qx;
        sgVec4 qy;
        sgVec4 q;
        sgVec4 v;

        sgQuatFromAxisAngle(qx, vx, -a);
        sgQuatMulVector(vz, qx, vz);
        sgVector3Cross(vy, vz, vx);
        sgVector3Normalize(vy, vy);
        a = work->rl_angle * RADIAN(47.5f);
        sgQuatFromAxisAngle(qy, vy, a);
        sgQuatMul(q, qy, qx);
        sgQuatMulVector(v, q, view_direction[work->stand_position]);
        sgVectorCopy(work->view_direction, v);
    }
}

// PC 0x0054be40
static void UpdataCamera(OutSideWork *work)
{
    sgMat4 m;
    sgVec4 vz;
    sgVec4 vx;
    sgVec4 vy;

    sgVectorCopy(vz, work->view_direction);
    sgVector3Cross(vx, sg_vector_unit_y, vz);
    sgVector3Cross(vy, vz, vx);
    sgVector3Normalize(vx, vx);
    sgVector3Normalize(vy, vy);
    sgVector3Normalize(vz, vz);
    sgVectorCopy(m[0], vx);
    sgVectorCopy(m[1], vy);
    sgVectorCopy(m[2], vz);
    sgVectorCopy(m[3], work->position);
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
    m[3][3] = 1.0f;

    sfCameraSetViewWorldMatrix(m);
    if (RoomOutSideEventMovingCheck()) sfCameraSetViewAngle(RADIAN(GetMobEventViewAngle()));
    else sfCameraSetViewAngle(RADIAN(45.0f));
    sfCameraSetFarZ(50000.0f);
    sfCameraUpdate();
}

/* ---------------------------------------------------------------- the event's functions */

/* Not at the window of the living room while it is haunted, and at neither window in the prologue. */
// PC 0x0054c030
int RoomOutSideWindowTrg(void)
{
    if (!ev_3ldk0_rl00_window_trgchk()) return 0;
    return EVENT_FLAG_CHECK(EVENT_FILM_1_OVER) != 0;
}

// PC 0x0054c050
int RoomOutSideWindowInit(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    int time = GameGet3LDKTime();

    data_load_addr = sfMemoryStackAlloc(0);
    obj->kind &= 0xf;                           /* the lists give the window in KIND(n), and other bits that go here */
    if (time == GAME_3LDK_TIME_EVENING) obj->kind |= KIND_EVENING;
    if (time == GAME_3LDK_TIME_NIGHT) obj->kind |= KIND_NIGHT;
    sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS() * 4);
    PlayerUIMotionStop();
    switch (obj->kind & KIND_TIME) {
    default:
        EventInstSetFileList(inst, room_outside_load_files_noon);
        break;
    case KIND_EVENING:
        EventInstSetFileList(inst, room_outside_load_files_evening);
        break;
    case KIND_NIGHT:
        EventInstSetFileList(inst, room_outside_load_files_night);
        break;
    }

    pre_view_angle = sfCameraViewAngle();
    pre_far_z = sfCameraFarZ();
    sgMatrixCopy(pre_camera, gamew.current_camera_mtx);
    knock_window = 0;
    ev_radio_end_reserved();
    return 1;
}

// PC 0x0054c140
static void RoomOutSideWindowDestruct(sfObj *obj) { DeleteCharacters((OutSideWork *)obj->work_pt0); }

// PC 0x0054c190
int RoomOutSideWindow(sfObj *obj)
{
    static sgVec4 ambi_color = { 0.5f, 0.5f, 0.5f, 0.0f };
    static sgVec4 lit_dirction = { 0.0f, 1.0f, 1.0f, 0.0f };
    static sgVec4 lit_color = { 0.5f, 0.5f, 0.5f, 0.0f };
    OutSideWork *work = (OutSideWork *)obj->work_pt0;
    sgEMModel *em_model;
    OutSideFog *fog_param;
    sgVec4 v;
    sgLight light;

    switch (obj->step) {
    case OUTSIDE_STEP_INIT:
        DemoModeEnter();
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        GameCommonMapDrawOff();
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(OutSideWork));
        sfObjSetDestructor(obj, RoomOutSideWindowDestruct);
        obj->step++;
        /* fall through */
    case OUTSIDE_STEP_SET_UP:
        work = (OutSideWork *)obj->work_pt0;
        work->stand_position = obj->kind & KIND_WINDOW;
        work->time = (obj->kind & KIND_TIME) >> 4;
        work->model_data = sfFileArcGetAddress(tw_models[work->time].model_no);
        work->global_texture = sfFileArcGetAddress(tw_models[work->time].global_texture_no);
        work->local_texture = sfFileArcGetAddress(tw_models[work->time].texture_no);
        work->window_texture = sfFileArcGetAddress(CAR_FILE(4));

        em_model = &work->em_model;
        sgEMModelConstruct(em_model);
        sgEMModelSetModelData(em_model, work->model_data);
        sgEMModelSetGlobalTexture(em_model, work->global_texture);
        sgEMModelSetTexture(em_model, work->local_texture);
        sgVectorCopy(work->position, stand_positions[work->stand_position]);
        work->rl_angle = initial_value[work->stand_position][0];
        work->ud_angle = initial_value[work->stand_position][1];

        sfLightRemoveAll();
        GameDataSetLightData(sfFileArcGetAddress(tw_models[work->time].lights_no));
        work->pre_fog_enable = sfSceneFogIsEnable();
        sfSceneGetFogColor(work->pre_fog_color);
        sfSceneGetFogParams(&work->pre_fog_params);
        fog_param = sfFileArcGetAddress(tw_models[work->time].fog_no);
        if (fog_param) {
            sfSceneSetFogPower(fog_param->near_, fog_param->near_pow, fog_param->far_, fog_param->far_pow);
            sfSceneSetFogColor(fog_param->col);
        }
        sfSceneSetFogEnable(1);

        if (!EVENT_FLAG_CHECK(EVENT_FILM_1_OVER)) {             /* an empty street. Never: RoomOutSideWindowTrg lets nobody look out before that */
            RoomOutSideMobSetMax(0);
            RoomOutSideCarsSetMax(0);
        } else {
            sfSdCallEx(SD_STREET, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
            RoomOutSideMobSetMax(40);
            RoomOutSideCarsSetMax(10);
        }
        SetCharacters(work);
        obj->step++;
        break;
    case OUTSIDE_STEP_LIGHTEN:
        sgLightConstruct(&light);
        sgLightSetType(&light, SG_LIGHT_AMBIENT);
        sgLightSetColor(&light, ambi_color);
        sfLightAdd(&light);
        sgLightSetType(&light, SG_LIGHT_DIRECTIONAL);
        sgVectorCopy(v, lit_dirction);
        sgVectorNormalize(v, v);
        sgLightSetDirection(&light, v);
        sgLightSetColor(&light, lit_color);
        sfLightAdd(&light);
        sfLightReflectSceneLight();
        sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS() * 4);
        obj->step++;
        break;
    case OUTSIDE_STEP_LOOK:                     /* while a scene runs he can only wait for its end */
        if (work->demo_mob == 0 && !RoomOutSideEventMovingCheck()) SetMobCharacters(work);      /* a scene is over: now the tenants */
        if (work->debug_flag == 0) {
            MoveView(work);
            UpdataCamera(work);
        }
        if (!RoomOutSideEventMovingCheck()) {
            gamew.game_in_action = 1;           /* this frame counts as play time */
            if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
                obj->step_s = LEAVE_STEP_DARKEN;
                obj->step = OUTSIDE_STEP_LEAVE;
            }
            if (mouseLeftPressed() || GamePadChkTrg(0, KEY_ACTION)) {
                knock_window = 1;
                sfSeCallEx(SE_KNOCK, 1.0f, 0.0f, 0, 1);
            } else {
                knock_window = 0;
            }
        }
        break;
    case OUTSIDE_STEP_LEAVE:
        switch (obj->step_s) {
        case LEAVE_STEP_DARKEN:
            sfFilterAutoFadeSetTarget(128, 128 / sfSysEnvFPS() * 4);
            sfSdStop(SD_STREET, SD_FADE_0_5_SEC2);
            obj->step_s++;
            /* fall through */
        case LEAVE_STEP_WAIT:
            UpdataCamera(work);
            if (sfFilterAutoFadeCheckEnd()) {
                sfSdStop(SD_STREET, SD_FADE_0_5_SEC2);
                obj->step_s++;
            }
            break;
        case LEAVE_STEP_END:
            return 1;
        }
        break;
    }
    return 0;
}

// PC 0x0054cc10
int RoomOutSideWindowDraw(sfObj *obj)
{
    OutSideWork *work = (OutSideWork *)obj->work_pt0;

    if (obj->step < OUTSIDE_STEP_LOOK) return 1;
    RoomOutSideDemoMobControlDraw();
    sgEMRenderDraw(&work->em_model);
    RoomOutSideMobControlDraw();
    RoomOutSideCarsControlDraw();
    if (work->time == GAME_3LDK_TIME_NIGHT) OutSideLightsDraw(work->out_lights);
    if (work->debug_flag == 0) RoomOutSideWindow_FrameDraw(obj);
    if (RoomOutSideEventMovingCheck()) pcDrawBeltRequest = 1;   /* the PS2 called GameGuiDrawBelt here */
    return 1;
}

/* Brings back what the flat had, and notes the scene that has been seen. */
// PC 0x0054c5f0
int RoomOutSideWindowEnd(sfObj *obj)
{
    OutSideWork *work = (OutSideWork *)obj->work_pt0;

    sfMemoryStackSaveFree(data_load_addr);
    PlayerUIMotionStart();
    GameCommonMapDrawOn();
    if (!work) return 1;

    sfSceneSetFogEnable(work->pre_fog_enable);
    sfSceneSetFogColor(work->pre_fog_color);
    sfSceneSetFogParams(&work->pre_fog_params);
    sfCameraSetViewAngle(pre_view_angle);
    sfCameraSetFarZ(pre_far_z);
    sfFilterAutoFadeSetTarget(0, 128 / sfSysEnvFPS() * 4);
    RoomOutSideEventFlagSet();
    DemoModeExit();
    sfLightRemoveAll();
    GameDataSetSceneLightData();
    return 1;
}

/* ---------------------------------------------------------------- the window's frame */

/* draws what pcPrimRect or pcPrimPointFan has gathered, without writing its depth */
#define WINDOW_DRAW(prim_tex, prim, size) \
    pcPrimNoZWrite = 1; \
    pcPrimDraw(ALPHA_MIX, prim, TEST_ALL_PASS, 1, prim_tex, size, size, 0, 1.0f, 1, PC_SPACE_PS2); \
    pcPrimNoZWrite = 0
#define WINDOW_X(x) ((x) * (1.0f / 16.0f) - 2048.0f + sfSysEnvDrawBufferWidth() / 2)      /* the PS2's units: 1/16 pixel, 2048 is the middle */
#define WINDOW_Y(y) ((y) * (1.0f / 16.0f) - 2048.0f + sfSysEnvDrawBufferHeight() / 2)

/* Draws the window's frame over the street. It is larger than the screen and moves against the view, as far as it reaches over the edge. */
// PC 0x0054c690
static void RoomOutSideWindow_FrameDraw(sfObj *obj)
{
    OutSideWork *work = (OutSideWork *)obj->work_pt0;
    sgTexArc *tex_arc = work->window_texture;

    if (tex_arc) {
        float win_x0 = 1536.0f;
        float win_y0 = 1536.0f;
        float move_w = (float)(512 - sfSysEnvDrawBufferWidth() / 2);
        float move_h = (float)(512 - sfSysEnvDrawBufferHeight() / 2);
        float x0, y0, x1, y1;
        void *tex_data;
        sgClutData *clut_data;

        move_w = -move_w * work->rl_angle;
        move_h = -move_h * work->ud_angle;
        win_x0 += move_w;
        win_y0 += move_h;
        x0 = win_x0 * 16.0f - 8.0f;
        x1 = (win_x0 + 1024.0f) * 16.0f - 8.0f;
        y0 = win_y0 * 16.0f - 8.0f;
        y1 = (win_y0 + 1024.0f) * 16.0f - 8.0f;
        y0 += knock_window * 30.0f;
        y1 += knock_window * 30.0f;

        /* the first texture, 1024 x 1024 */
        tex_data = sgAnmDataNth((void *)tex_arc, 1);
        clut_data = sgTexArcGetClut(tex_arc, 1);
        pcTexSet(tex_data, 0);
        pcTexSetClut((u32)clut_data, 0, 0);
        pcPrimClear();
        x0 = WINDOW_X(x0);
        y0 = WINDOW_Y(y0);
        x1 = WINDOW_X(x1);
        y1 = WINDOW_Y(y1);
        pcPrimRect(x0, y0, x1, y1, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, 0x80808080);
        WINDOW_DRAW(tex_data, PRIM_RECT_TEX, 1.0f);

        /* the second, in four parts of 128 x 512: down the left edge and down the right one, upper and lower half */
        tex_data = sgAnmDataNth((void *)tex_arc, 2);
        clut_data = sgTexArcGetClut(tex_arc, 2);
        pcTexSet(tex_data, 0);
        pcTexSetClut((u32)clut_data, 0, 0);
        pcPrimClear();
        pcPrimPointFan(x0, y0, 1.0f, 255.0f, 0.0f, 0x80808080);
        pcPrimPointFan(x0, y0 + 512.0f, 1.0f, 0.0f, 0.0f, 0x80808080);
        pcPrimPointFan(x0 + 128.0f, y0 + 512.0f, 1.0f, 0.0f, 63.0f, 0x80808080);
        pcPrimPointFan(x0 + 128.0f, y0, 1.0f, 256.0f, 63.0f, 0x80808080);
        WINDOW_DRAW(tex_data, PRIM_UV | PRIM_BLEND | PRIM_TEXTURE | PRIM_TRIANGLE_FAN, -1.0f);

        pcPrimClear();
        pcPrimPointFan(x0, y1, 1.0f, 0.0f, 64.0f, 0x80808080);
        pcPrimPointFan(x0, y1 - 512.0f, 1.0f, 255.0f, 64.0f, 0x80808080);
        pcPrimPointFan(x0 + 128.0f, y1 - 512.0f, 1.0f, 255.0f, 127.0f, 0x80808080);
        pcPrimPointFan(x0 + 128.0f, y1, 1.0f, 0.0f, 127.0f, 0x80808080);
        WINDOW_DRAW(tex_data, PRIM_UV | PRIM_BLEND | PRIM_TEXTURE | PRIM_TRIANGLE_FAN, -1.0f);

        pcPrimClear();
        pcPrimPointFan(x1, y0, 1.0f, 255.0f, 0.0f, 0x80808080);
        pcPrimPointFan(x1, y0 + 512.0f, 1.0f, 0.0f, 0.0f, 0x80808080);
        pcPrimPointFan(x1 - 128.0f, y0 + 512.0f, 1.0f, 0.0f, 63.0f, 0x80808080);
        pcPrimPointFan(x1 - 128.0f, y0, 1.0f, 256.0f, 63.0f, 0x80808080);
        WINDOW_DRAW(tex_data, PRIM_UV | PRIM_BLEND | PRIM_TEXTURE | PRIM_TRIANGLE_FAN, -1.0f);

        pcPrimClear();
        pcPrimPointFan(x1, y1, 1.0f, 0.0f, 64.0f, 0x80808080);
        pcPrimPointFan(x1, y1 - 512.0f, 1.0f, 255.0f, 64.0f, 0x80808080);
        pcPrimPointFan(x1 - 128.0f, y1 - 512.0f, 1.0f, 255.0f, 127.0f, 0x80808080);
        pcPrimPointFan(x1 - 128.0f, y1, 1.0f, 0.0f, 127.0f, 0x80808080);
        WINDOW_DRAW(tex_data, PRIM_UV | PRIM_BLEND | PRIM_TEXTURE | PRIM_TRIANGLE_FAN, -1.0f);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
