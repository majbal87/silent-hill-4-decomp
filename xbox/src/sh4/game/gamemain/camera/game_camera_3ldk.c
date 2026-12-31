/* sh4/game/gamemain/camera/game_camera_3ldk.c: the camera in Henry's flat ("3LDK") and in the tunnel that leads out of it: his own eyes.

   Camera3ldkMain runs once a frame. It turns the camera's matrix by as much as Henry has turned since the last frame (player_3ldk.c turns him),
   puts it at the height of his eyes, moves it up and down as he walks, and hands it to the game.

   Autofocus ("AF"): if something he can look at is near and in the middle of the view, a mark appears. When the player presses the action button the
   camera turns to the thing by itself (cam3_afwork.lock). Once it is there, finish is set for that frame, and the thing's event begins
   (oh_hitcheck_focus in game_objhit.c). The list of things is built in every frame: event/afobj_entry.c gives them to Camera3ldkAFSearch before
   the objects run, and takes them off with Camera3ldkAFEjectItem after that. focusItem goes with them; what the next frame still knows is lock.

   Camera3ldkEventMain (game_camera_3ldk_evnt.c), called from here, can start all this without the player. */
#include "game_camera.h"
#include "game_misc.h"
#include "sys_sound.h"

#define CAM3_FOV RAD(55.0f)
#define CAM3_EYE_HEIGHT METER(1.5f)             /* over the floor of the flat, which is at y 0 */
#define CAM3_LOOK_AT_HEIGHT 209.99998f          /* 1.05 m */
#define CAM3_AF_ITEM_MAX 128                    /* length of _cam3ldkAF.items */
#define SE_FOOTSTEP_3LDK 0x9c51

_cam3Work cam3_work = { 0 };              /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c) */
static float cam_height = 0;                    /* y of the camera, with the up and down of his steps */
_cam3ldkAF cam3_afwork;
static _cam3ldkAF *p_cam3af = &cam3_afwork;

static void cam3RotFromTargetPos(float *target);
static void cam3SetRotFromZ(void);
static void cam3ldkGetDispPos(float *dst, float *pos);
static void cam3InitState(void);
static void cam3InitRuntime(void);
static void cam3AFSetPreTarget(void);
static void cam3FinalizeRuntime(void);
static void cam3DecidePosition(void);
static void cam3Move(float *pos);
static void cam3Rotate(float cm[4][4], float *rot);
static float cam3GetShakeHeight(void);
static void cam3SetLookAt(float *pos);
static int cam3AFCheckNearCenter(float *src);
static int cam3AFLookAtItem(float *tv);
static void cam3AFRegistFocusItem(_cam3AFItem *item);
static void cam3AFEjectFocusItem(void);
static int cam3AFCheckInput(void);
static int cam3AFCheck(void);
static void cam3ldkAFInitItemList(void);
static _cam3AFItem *cam3AFSetFocusItem(void);
static float cam3ldkAFGetDotItem2Cam(float *item);
static int cam3AFSearchItem(sfObj *obj, int eject);
static int cam3ldkAFEjectItem(int objID);

// XBOX 0x001028c0 PC 0x00500b60
void Camera3ldkInit(void)
{
    memset(&cam3_work, 0, sizeof cam3_work);
    cambw.fov = CAM3_FOV;
    cambw.focalLength = METER(2.0f);
    cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
    sfCameraSetViewAngle(cambw.fov);
    GameCameraViewAngleSet(cambw.fov);
    cam3_afwork.cancel = 0;
    if (gamew.stage == GAME_STAGE_TUNNEL) {
        Player3ldkClearEyerot();
        Player3ldkSetAdvanceOnlyFlag(1);
    } else {
        cam3ldkAFInitItemList();
        Camera3ldkEventInit();
    }
    cam3InitState();
    pcCamera3ldkRotTaken = 0;
}

/* One frame. While the player has no control of Henry (PlayerUIMotion) nothing is done, unless something has just turned him by force. */
// XBOX 0x00102980 PC 0x00500c10
void Camera3ldkMain(sfObj *obj)
{
    _GAME_WORK *gameW;
    _PLAYER_WORK *player;
    sgVec4 tv;

    gameW = &gamew;
    player = gameW->player;

    if (((cambw.run == 1 && !PlayerUIMotion()) || Player3ldkIsForceRotate() == 1) && player->battle_stat < PB_STAT_DEAD) {
        cam3InitRuntime();
        switch (cam3_work.step) {
        case CAM3_STEP_NORMAL:
            if (Player3ldkIsForceRotate() == 1) break;          /* Camera3ldkLookAt has turned the matrix already */
            sgVector3Sub(tv, player->rot, player->prev_rot);
            tv[0] += player->eyerot[0];
            pcCamera3ldkRotTaken = 1;
            cam3Rotate(cam3_work.mtx, tv);
            break;
        case CAM3_STEP_AUTOFOCUS:
            cam3AFLookAtItem(tv);                               /* turns Henry; what follows takes the camera along */
            sgVector3Sub(tv, player->rot, player->prev_rot);
            tv[0] += player->eyerot[0];
            cam3Rotate(cam3_work.mtx, tv);
            break;
        }
        cam3DecidePosition();
        cam3FinalizeRuntime();
        return;
    }

    /* he is dead: eyerot is how far his view tilts in this frame (gameover_3ldk in player_battle.c) */
    if (player->battle_stat >= PB_STAT_DEAD) {
        cam3Rotate(cam3_work.mtx, player->eyerot);
        cam3DecidePosition();
        cam3FinalizeRuntime();
        sgVectorCopy(player->eyerot, sg_vector_zero);
    }
}

/* puts the camera at pos until cam3DecidePosition puts it back over Henry */
// XBOX 0x00101910 PC 0x004ff940
void Camera3ldkForcePos(float *pos)
{
    _cam3Work *cam3work;
    cam3work = &cam3_work;
    cam3work->forceRotate = 1;
    sgVectorCopy(cam3work->mtx[3], pos);
}

// XBOX 0x00101930 PC 0x004ff980
float Camera3ldkGetHeight(void) { return cam_height; }
// XBOX 0x00101940 PC 0x004ff990
float *Camera3ldkGetRot(void) { return cam3_work.rot; }

/* sets cam3_work.rot to the direction from the camera to target */
// XBOX 0x00101950 PC 0x004ff9a0
static void cam3RotFromTargetPos(float *target)
{
    sgVec4 subVec;
    sgVec4 rot;
    float dist;

    sgVectorSub(subVec, target, cam3_work.mtx[3]);
    rot[1] = sgMathAngleRegulateF(sgMathAtan2F(subVec[0], subVec[2]));
    dist = sgMathSqrtF(subVec[0] * subVec[0] + subVec[2] * subVec[2]);
    rot[0] = -1.0f * sgMathAtan2F(subVec[1], dist);
    rot[2] = 0.0f;
    sgVectorCopy(cam3_work.rot, rot);
}

/* The camera looks at tgt at once. Player3ldkForceLookAt turns Henry to match. */
// XBOX 0x00102440 PC 0x005005e0
void Camera3ldkLookAt(float *tgt)
{
    _PLAYER_WORK *player;                       /* never read */
    _cam3Work *cam_work;
    sgVec4 eye;
    sgVec4 tv;

    player = PlayerGetCurrentWork();
    cam_work = &cam3_work;

    sgVectorCopy(eye, cam_work->mtx[3]);
    sgVectorSub(tv, tgt, eye);
    sgVector3Normalize(cam_work->mtx[2], tv);
    sgVector3Cross(tv, cam_work->mtx[2], CAM_BASE_UP);
    sgVector3Normalize(cam_work->mtx[0], tv);
    sgVector3Cross(tv, cam_work->mtx[2], cam_work->mtx[0]);
    sgVector3Normalize(cam_work->mtx[1], tv);
    sgVectorCopy(cam_work->mtx[3], eye);
    cam_work->mtx[3][3] = 1.0f;
    GameCameraMatrixSet(cam_work->mtx);
    cam3SetLookAt(tgt);
    cam3RotFromTargetPos(tgt);
}

/* sets cam3_work.rot to the direction in which the camera of the last frame looks */
// XBOX 0x00101a00 PC 0x004ffa80
static void cam3SetRotFromZ(void)
{
    _cam3Work *cam3work;
    sgVec4 camZ;

    cam3work = &cam3_work;
    sgVectorCopy(camZ, sfCameraDirZ());
    cam3work->rot[0] = sgMathAsinF(-1.0f * camZ[1]);
    cam3work->rot[1] = sgMathAtan2F(camZ[0], camZ[2]);
    cam3work->rot[2] = 0.0f;
}

/* The place of a point on the screen, in sixteenths of a pixel; the middle is at 0x8000, 0x8000. */
/* (No copy of its own in the Xbox program; the PC has it at 0x004ffb30: Camera3ldkAFCheckItemInSight holds its instructions.) */
static void cam3ldkGetDispPos(float *dst, float *pos)
{
    sgMat4 wsm;
    sgVec4 pp;
    sfCameraGetWorldScreenMatrix(wsm);
    sgMatrixRotTransPers(pp, wsm, pos);
    sgVector3Scale(dst, pp, 16.0f);
}

// XBOX 0x00102510 PC 0x005007b0
static void cam3InitState(void)
{
    _PLAYER_WORK *player;
    sgVec4 lookAt;
    _cam3Work *camWork;

    player = gamew.player;
    cambw.run = 1;
    cam_height = 0.0f;
    switch (gamew.scene) {                      /* all branches are the same */
    case SCENE_RL00_LIVING_ROOM:
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
        break;
    case SCENE_RL01_BEDROOM:
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
        break;
    case SCENE_RL02_BATHROOM:
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
        break;
    case SCENE_RL03_STORE_ROOM:
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
        break;
    default:
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = CAM3_LOOK_AT_HEIGHT;
        break;
    }
    if (gamew.stage == GAME_STAGE_TUNNEL) {
        cambw.fov = CAM3_FOV;
        cambw.lookAtHeight = METER(1.375f);
    }
    sfCameraSetViewAngle(cambw.fov);
    GameCameraViewAngleSet(cambw.fov);

    /* Looks ahead and a little down, in the flat 12.7 degrees. lookAt is counted from Henry, but cam3RotFromTargetPos takes it for a place in the
       world: right only because he still stands at 0, 0, 0 when a stage begins (PlayerInitStage). */
    camWork = &cam3_work;
    sgVectorCopy(camWork->mtx[3], player->pos);
    camWork->mtx[3][1] -= CAM3_EYE_HEIGHT;
    camBaseMakeLookAt(lookAt, player->eyerot, cambw.focalLength);
    lookAt[1] -= cambw.lookAtHeight;
    sgVector3Add(cam3_work.lookat, lookAt, player->pos);
    sgVectorClear(cam3_work.rot);
    sgVectorCopy(cam3_work.rot, player->rot);
    cam3RotFromTargetPos(lookAt);
    sgMatrixCopy(cam3_work.mtx, sg_matrix_unit);
    cam3Rotate(camWork->mtx, camWork->rot);
    cam3Move(player->pos);
    GameCameraMatrixSet(cam3_work.mtx);
}

/* chooses the thing to focus on, and whether the camera turns to it in this frame */
// XBOX 0x001026d0 PC 0x00500980
static void cam3InitRuntime(void)
{
    cam3AFSetFocusItem();
    cam3_afwork.finish = 0;
    if (cam3AFCheck() == 1) {
        cam3_work.step = CAM3_STEP_AUTOFOCUS;
    } else {
        cam3_afwork.lockedObjID = -1;
        cam3_afwork.lock = 0;
        cam3_work.step = CAM3_STEP_NORMAL;
    }
}

static void cam3AFSetPreTarget(void)           /* nothing reads preObj */
{
    _cam3ldkAF *p_cam3af;
    p_cam3af = &cam3_afwork;
    if (p_cam3af->focusItem) p_cam3af->preObj = p_cam3af->focusItem->obj;
    else p_cam3af->preObj = 0;
}

// XBOX 0x00101ab0 PC 0x004ffb90
static void cam3FinalizeRuntime(void)
{
    cam3_afwork.cancel = 0;
    cam3SetRotFromZ();
    cam3_work.forceRotate = 0;
    Player3ldkForceRotateFlagClear();
    GameCameraMatrixSet(cam3_work.mtx);
    cam3AFSetPreTarget();
    if (gamew.stage == GAME_STAGE_3LDK) Camera3ldkEventMain();
}

/* The camera is over Henry: 1.5 m above the floor in the flat, with the up and down of his steps as strong as the option says; 60 cm above him in the
   tunnel, where he crawls. When he is dead it sinks with him. */
// XBOX 0x00102710 PC 0x005009d0
static void cam3DecidePosition(void)
{
    _GAME_WORK *gw;
    _PLAYER_WORK *player;
    sgVec4 pos;

    gw = &gamew;
    player = gw->player;
    sgVectorCopy(pos, player->pos);
    if (player->battle_stat >= PB_STAT_DEAD) pos[1] -= CAM3_EYE_HEIGHT;
    else if (gw->stage != GAME_STAGE_TUNNEL) pos[1] = -CAM3_EYE_HEIGHT;
    else pos[1] -= METER(0.6f);

    if (gamew.stage != GAME_STAGE_TUNNEL && player->battle_stat < PB_STAT_DEAD) {
        float shake;
        int shakeLvl;
        pos[1] = -CAM3_EYE_HEIGHT;
        shake = cam3GetShakeHeight();
        shakeLvl = miscOptionGetPtr()->head_motion;
        switch (shakeLvl) {
        case HEAD_MOTION_OFF:
            break;
        case HEAD_MOTION_SLIGHT:
            pos[1] += 3.0f * (0.5f * shake);
            break;
        case HEAD_MOTION_ON:
            pos[1] += 3.0f * shake;
            break;
        }
    }
    cam_height = pos[1];
    cam3Move(pos);
}

static void cam3Move(float *pos)
{
    _cam3Work *cam3Work;
    cam3Work = &cam3_work;
    sgVectorCopy(cam3Work->mtx[3], pos);
    cam3Work->mtx[3][3] = 1.0f;
}

/* turns cm by rot: about the world's y axis and about its own x axis */
// XBOX 0x00101b10 PC 0x004ffbf0
static void cam3Rotate(float cm[4][4], float *rot)
{
    sgMat4 rym;
    sgMat4 rxm;

    sgMatrixRotY(rym, sg_matrix_unit, rot[1]);
    sgMatrixRotX(rxm, sg_matrix_unit, rot[0]);
    sgMatrixMul(cm, rym, cm);
    sgMatrixMul(cm, cm, rxm);
}

/* Goes up and down between -1 and 1 while Henry walks: a sine, the faster the faster he moves. Each full turn makes the sound of a footstep. */
// XBOX 0x00101b60 PC 0x004ffc40
static float cam3GetShakeHeight(void)
{
    static float tf = 0.0f;
    float mv;
    float side;
    sgVec4 moved;

    PlayerAnotherGetUI(0);
    sgVectorCopy(moved, player_ext_info[0].moved_speed);
    sgVector3Abs(moved, moved);
    mv = moved[0];
    side = moved[2];
    mv = (mv <= side ? side : mv) / 250.0f;     /* never below 0, so the two branches for that are never reached */
    if (player_ext_info[0].status == PLAYER_STAT_MOVE) {
        if (mv < 0.0f) mv = mv / 0.45f;
        else if (mv > 0.0f) mv = mv * 1.3f;
        tf += mv * RAD(12.0f);
        if (tf > RAD(180.0f)) {
            tf -= RAD(360.0f);
            sfSeCallEx(SE_FOOTSTEP_3LDK, 1.0f, 0.0f, 0, 1);
        } else if (tf < -RAD(180.0f)) {
            tf += RAD(360.0f);
            sfSeCallEx(SE_FOOTSTEP_3LDK, 1.0f, 0.0f, 0, 1);
        }
    }
    return sgMathSinF(tf);
}

/* 1: the camera has made the turn from prev_rot to rot, so Player3ldkNormalObj may set prev_rot for the next one. ORDER: stands here, with = 0 */
int pcCamera3ldkRotTaken = 0;

static void cam3SetLookAt(float *pos) { sgVectorCopy(cam3_work.lookat, pos); }          /* nothing reads lookat */

/* ---------------------------------------------------------------- autofocus: turning to a thing */

/* Is the angle that is left (radians) less than 0.006, about a third of a degree, both ways? */
/* (No copy of its own in the Xbox program; the PC has it at 0x004ffd60: cam3AFLookAtItem holds its instructions.) */
static int cam3AFCheckNearCenter(float *src)
{
    int x;
    int y;

    x = (int)(src[0] * 1000.0f);
    y = (int)(src[1] * 1000.0f);
    if (x >= -5 && x <= 5 && y >= -5 && y <= 5) return 1;
    return 0;
}

/* Turns Henry a tenth of the way that is left to the thing. When the camera looks at it, the focus is over: finish. Returns 0 if there is no thing.
   The parameter is not used. */
// XBOX 0x00101c50 PC 0x004ffda0
static int cam3AFLookAtItem(float *unused)
{
    sgVec4 tv;
    sgVec4 subVec;
    sgVec4 target;
    sgVec4 targetRot;
    float dist;

    if (!p_cam3af->focusItem) return 0;
    if (p_cam3af->focusItem) {                  /* always true here */
        if (!GameObjGetPos(p_cam3af->focusItem->obj, target)) return 0;

        sgVectorSub(subVec, target, cam3_work.mtx[3]);
        targetRot[1] = sgMathAngleRegulateF(sgMathAtan2F(subVec[0], subVec[2]));
        dist = sgMathSqrtF(subVec[0] * subVec[0] + subVec[2] * subVec[2]);
        targetRot[0] = -1.0f * sgMathAtan2F(subVec[1], dist);   /* targetRot[2] gets no value; Henry's rot[2] is set to 0 anyway */
        cam3_work.rot[1] = sgMathAngleRegulateF(cam3_work.rot[1]);
        sgVector3Sub(subVec, targetRot, cam3_work.rot);
        subVec[1] = sgMathAngleRegulateF(subVec[1]);
        sgVector3Scale(tv, subVec, 0.1f);
        Player3ldkAddRotation(tv);

        if (cam3AFCheckNearCenter(subVec) == 1 && cam3_afwork.lock == 1) {
            cam3_afwork.lockedObjID = -1;
            cam3_afwork.lock = 0;
            cam3_afwork.finish = 1;
            cam3_work.step = CAM3_STEP_NORMAL;
        } else cam3_afwork.finish = 0;
        return 1;
    }
    return 0;
}

static void cam3AFRegistFocusItem(_cam3AFItem *item)
{
    _cam3ldkAF *afWork;
    afWork = &cam3_afwork;
    if (item) afWork->focusItem = item;
}

static void cam3AFEjectFocusItem(void)
{
    cam3_afwork.focusItem = 0;
    cam3_afwork.lockedObjID = -1;
}

/* Returns 0 if the player does something that ends the focus: looks round, presses the button that brings his eyes back to 12.7 degrees
   down (KEY_3LDK_CAM_RESET), or pushes the left stick to a side or back. The question about walking is never true, as lock is always set here. */
// XBOX 0x00101df0 PC 0x004fff80
static int cam3AFCheckInput(void)
{
    _player3ldkUiWork *ui_3ldk;
    int check;

    ui_3ldk = Player3ldkGetWork(0);
    check = 1;
    if (Player3ldkGetEyerotResetFlag() == 1) check = 0;
    else if (ui_3ldk->eye_move == 1) check = 0;
    else if (player_ext_info[0].status == PLAYER_STAT_MOVE && !cam3_afwork.lock) check = 0;
    else if (ui_3ldk->eye_reset) check = 0;
    else if (GamePadGetAnalogLX(0) > 0.1f || GamePadGetAnalogLX(0) < -0.1f || GamePadGetAnalogLY(0) > 0.0f) check = 0;
    return check;
}

/* Returns 1 if the camera turns to focusItem in this frame: the action button has been pressed, now or before (lock), and nothing ends the focus.
   Without lock it only shows the mark. */
// XBOX 0x00101e80 PC 0x00500010
static int cam3AFCheck(void)
{
    PlayerUIWork *ui;
    int check;

    ui = PlayerAnotherGetUI(0);
    Player3ldkGetWork(0);
    check = 1;
    /* MATCH: "== 0"; with "!" 124 bytes differ. Three texts give the bytes: this one, a local variable for the two asked with "!", and a small
       function for them. The prototype too works out 0 or 1 first and then tests it, on one line (843), and lists no such variable */
    if ((cam3_afwork.focusItem && cam3_afwork.itemNum) == 0) {
        cam3_afwork.lockedObjID = -1;
        cam3_afwork.lock = 0;
        return 0;
    }
    if (cam3_afwork.cancel == 1) {
        cam3_afwork.lockedObjID = -1;
        cam3_afwork.lock = 0;
        return 0;
    }

    if (ui->access == 1) cam3_afwork.lock = 1;
    if (!cam3_afwork.lock) GameGuiAccessMarkDisp();
    if (!cam3_afwork.lock) return 0;
    if (!Camera3ldkEventIsActive()) check = cam3AFCheckInput();
    if (p_cam3af->focusItem->disable == 1) check = 0;           /* never: the entry is new in every frame */
    if (!check) {
        cam3_afwork.lockedObjID = -1;
        cam3_afwork.lock = 0;
    }
    if (check == 1) {
        cam3_afwork.lock = 1;
        p_cam3af->focusItem->disable = 1;
        check = 1;
    }
    return check;
}

/* ---------------------------------------------------------------- autofocus: the list of things */

/* Puts obj on the list if it is near enough and in sight. Called in every frame for each thing of the scene that can be focused on. */
// XBOX 0x00102820 PC 0x00500ab0
void Camera3ldkAFSearch(sfObj *obj)
{
    sgVec4 target;
    GameObjType objType;
    int distRet;
    int sightRet;

    objType = GameObjGetType(obj);
    GameObjGetID(obj);
    switch (objType) {
    case GAME_OBJ_TYPE_ITEM:
    case GAME_OBJ_TYPE_SEARCH:
    case GAME_OBJ_TYPE_TEXTEVENT:
    case GAME_OBJ_TYPE_MEMOITEM:
    case GAME_OBJ_TYPE_EVHIT:
        GameObjGetPos(obj, target);
        distRet = Camera3ldkAFCheckItemDistance((_ObjHitData *)target);
        sightRet = Camera3ldkAFCheckItemInSight((_ObjHitData *)target);
        if (distRet != 1 || sightRet != 1) break;
        cam3AFSearchItem(obj, 0);
        break;
    }
}

/* Ends the focus: an event begins, or the game is paused. The camera is told by cancel, in its next frame. */
// XBOX 0x00101f60 PC 0x005000e0
void Camera3ldkAFCancel(void)
{
    cam3_afwork.cancel = 1;
}

// XBOX 0x001028a0 PC 0x00500b40
int Camera3ldkAFEjectItem(sfObj *obj)
{
    int objID;
    if (!obj) return 0;
    objID = GameObjGetID(obj);
    cam3ldkAFEjectItem(objID);
    return 1;
}

/* The next two read only the place, which is the first thing in an _ObjHitData; Camera3ldkAFSearch gives them nothing but a place. */

/* Returns 1 if it is within 2.25 m of the camera. */
// XBOX 0x00101f70 PC 0x005000f0
int Camera3ldkAFCheckItemDistance(_ObjHitData *hitdt)
{
    sgVec4 cam;
    sgVec4 t2c;

    sgVectorCopy(cam, cam3_work.mtx[3]);
    cam[3] = 0.0f;
    sgVector3Sub(t2c, hitdt->pos, cam);
    if (sgVector3Length(t2c) < METER(2.25f)) return 1;
    return 0;
}

/* Returns 1 if the place is in the middle of the screen, within 270 x 240 pixels. What lies straight behind the camera would be there too, so that is
   sorted out first. */
// XBOX 0x00101fd0 PC 0x00500160
int Camera3ldkAFCheckItemInSight(_ObjHitData *hitdt)
{
    sgVec4 tv;
    int x0;
    int y0;
    int x1;
    int y1;

    {
        /* MATCH: camZ and dot in a block of their own. With both declared at the top, in the order of the prototype's list or with camZ
           first, and without dot, 8 bytes differ (places in the frame). Not known: what stood here in the developers' text; the prototype's
           list of locals does not show blocks. */
        sgVec4 camZ;
        float dot;

        sfCameraGetDirZ(camZ);
        sgVector3Sub(tv, cam3_work.mtx[3], hitdt->pos);
        sgVector3Normalize(tv, tv);
        dot = sgVector3Dot(camZ, tv);
        if (dot >= 0.7f) return 0;              /* tv points from the thing to the camera */
    }
    cam3ldkGetDispPos(tv, hitdt->pos);
    x0 = 0x7790;                                /* see cam3ldkGetDispPos */
    y0 = 0x7880;
    x1 = 0x8870;
    y1 = 0x8780;
    if ((int)tv[0] < x0 || (int)tv[0] > x1 || (int)tv[1] < y0 || (int)tv[1] > y1) return 0;
    return 1;
}

static void cam3ldkAFInitItemList(void)
{
    memset(p_cam3af->items, 0, sizeof p_cam3af->items);
    p_cam3af->itemNum = 0;
    p_cam3af->preObj = 0;
}

/* Chooses the thing on the list that is nearest to the middle of the view. The code means to stay with a thing once the camera turns to it, and to
   pass over one that has had its turn (disable). But the list is new in every frame, and focusItem 0 when this is called: both questions about it in
   the beginning are never true, and prvFocusItem stays 0. That the camera stays with one thing is because it turns to it. */
// XBOX 0x00102090 PC 0x00500230
static _cam3AFItem *cam3AFSetFocusItem(void)
{
    _cam3AFItem *pItem;
    int i;

    if (!p_cam3af->itemNum) {
        cam3AFEjectFocusItem();
        return 0;
    }

    if (cam3_afwork.lock == 1 && p_cam3af->focusItem) {
        if (p_cam3af->prvFocusItem) {
            p_cam3af->prvFocusItem->disable = 0;
            p_cam3af->prvFocusItem = 0;
        }
        return p_cam3af->focusItem;
    }
    if (p_cam3af->focusItem && p_cam3af->focusItem->disable == 1) {
        p_cam3af->prvFocusItem = p_cam3af->focusItem;
        cam3AFEjectFocusItem();
    }

    for (i = 0; i < p_cam3af->itemNum; i++) {
        pItem = &p_cam3af->items[i];
        if (!pItem->valid) continue;
        if (pItem->disable == 1) continue;
        if (!p_cam3af->focusItem) cam3AFRegistFocusItem(pItem);
        if (p_cam3af->focusItem->dot > pItem->dot) {
            p_cam3af->focusItem->disable = 0;
            cam3AFRegistFocusItem(pItem);
        }
    }
    return p_cam3af->focusItem;
}

/* the cosine of the angle between the view and the way from item to the camera: -1 in the middle of the view, more toward the side */
/* (No copy of its own in the Xbox program; the PC has it at 0x00500310: cam3AFSearchItem holds its instructions.) */
static float cam3ldkAFGetDotItem2Cam(float *item)
{
    _cam3Work *camWork;
    sgVec4 i2c;
    sgVec4 camZ;
    float dot;

    camWork = &cam3_work;
    sgVector3Sub(i2c, camWork->mtx[3], item);
    sgVector3Normalize(i2c, i2c);
    sgVector3Normalize(camZ, camZ);             /* camZ has no value and is not used again: the Xbox program normalizes these 16 bytes of the stack
                                                   all the same, in both places where cam3AFSearchItem holds this function. The prototype has the
                                                   local too; the PC has neither it nor the call */
    dot = sgVector3Dot(camWork->mtx[2], i2c);
    return dot;
}

/* Puts an object on the list, or brings its entry up to date. Returns its place on the list, or -1 if the list is full. With eject 1 it would take the
   object off, but nothing calls it so: cam3ldkAFEjectItem does that. */
// XBOX 0x00102170 PC 0x00500380
static int cam3AFSearchItem(sfObj *obj, int eject)
{
    _cam3AFItem *pItem;
    _cam3AFItem *firstValid;
    sgVec4 itemPos;
    int ln;
    int validNum;

    firstValid = 0;
    if (!cam3_afwork.itemNum && eject == 1) return 0;
    GameObjGetPos(obj, itemPos);
    for (ln = 0; ln < CAM3_AF_ITEM_MAX; ln++) {
        pItem = &p_cam3af->items[ln];
        if (!pItem->valid) {
            if (!firstValid) {
                firstValid = pItem;
                validNum = ln;
            }
            if (!p_cam3af->itemNum) break;
            continue;
        }
        if (GameObjGetID(pItem->obj) == GameObjGetID(obj)) {
            if (eject == 1) {
                if (p_cam3af->focusItem == pItem) cam3AFEjectFocusItem();
                if (p_cam3af->prvFocusItem == pItem) p_cam3af->prvFocusItem = 0;
                pItem->valid = 0;
                pItem->obj = 0;
                pItem->disable = 0;
                pItem->id = -1;
                pItem->dot = 0.0f;
                p_cam3af->itemNum--;
            } else {
                pItem = &p_cam3af->items[ln];
                pItem->obj = obj;
                pItem->id = GameObjGetID(obj);
                pItem->valid = 1;
                pItem->dot = cam3ldkAFGetDotItem2Cam(itemPos);
            }
            return ln;
        }
    }
    if (!eject) {
        if (!firstValid) return -1;
        GameObjGetPos(firstValid->obj, itemPos);        /* BUG (original): the entry has no object yet. Harmless: GameObjGetPos then does
                                                           nothing, and itemPos already holds the place of obj */
        firstValid->obj = obj;
        firstValid->id = GameObjGetID(obj);
        firstValid->dot = cam3ldkAFGetDotItem2Cam(itemPos);
        firstValid->valid = 1;
        p_cam3af->itemNum++;
        return validNum;
    }
    return -1;
}

/* Takes the object with this number off the list. Returns its place, or -1 if it was not there. */
// XBOX 0x001023a0 PC 0x00500540
static int cam3ldkAFEjectItem(int objID)
{
    _cam3AFItem *pItem;
    int i;

    for (i = 0; i < CAM3_AF_ITEM_MAX; i++) {
        pItem = &p_cam3af->items[i];
        if (!pItem->valid) continue;
        if (GameObjGetID(pItem->obj) != objID) continue;
        if (p_cam3af->focusItem == pItem) cam3AFEjectFocusItem();
        if (p_cam3af->prvFocusItem == pItem) p_cam3af->prvFocusItem = 0;
        pItem->valid = 0;
        pItem->obj = 0;
        pItem->disable = 0;
        pItem->id = -1;
        pItem->dot = 0.0f;
        p_cam3af->itemNum--;
        return i;
    }
    return -1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
