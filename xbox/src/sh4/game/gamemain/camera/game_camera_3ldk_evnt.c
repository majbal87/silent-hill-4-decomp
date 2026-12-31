/* sh4/game/gamemain/camera/game_camera_3ldk_evnt.c: in Henry's flat the game sometimes turns him by itself to look at something: when he
   walks over a certain place while a certain event may begin.

   Camera3ldkEventMain runs every frame and does what a player would do: it pushes the right stick until Henry looks nearly at the target, then it
   presses the action button, and the autofocus (game_camera_3ldk.c) does the rest and starts the event of the thing that stands there. Then the
   entry is over for good (until the flat is entered again). */
#include "game_camera.h"
#include "camera_3ldk_work.h"                   /* ORDER: brings an unused cam3_work */
#include "sg_intersect.h"
#include "game_objs.h"                          /* the event flags */

typedef struct {
    sgVec4 target;                              /* 00 what he is turned to: the place of the thing in the object list */
    sgVec4 area_center;                         /* 10 the ball he must walk into; y 0 is the floor */
    float radius;                               /* 20 */
    short sceneNo;                              /* 24 -1 ends the list */
    int evntNo;                                 /* 28 the event that must be able to begin; -1 would be: always */
    int active;                                 /* 2c 1: this scene's, not complete, and the event may begin */
    int complete;                               /* 30 1: he has looked at it */
} _cam3EvSet;                                   /* 0x34 bytes */

enum { CAM3EV_STEP_WAIT, CAM3EV_STEP_ROTATE, CAM3EV_STEP_FOCUS, CAM3EV_STEP_END, CAM3EV_STEP_CLEAR };
#define EVNT_LOOKS_LIKE_FACE 65                 /* has a condition of its own, see cam3EvInitEventFlag; it sets EVENT_PROLOGUE_TEXT_SEEN */

static _cam3EvSet cam3ev_evnt[] = {
    { { 399.89914f, -74.619415f, -206.37549f }, { 600.0f, 0.0f, -206.37549f }, 60.0f, SCENE_RL00_LIVING_ROOM, 72 }, /* the chest */
    { { 1150.0f, -115.0f, 100.0f }, { 950.0f, 0.0f, 100.0f }, 180.0f, SCENE_RL00_LIVING_ROOM, 12 },                 /* the furniture that was moved */
    { { 634.7868f, -224.65012f, -893.1555f }, { 634.7868f, 0.0f, -585.0f }, 60.0f, SCENE_RL00_LIVING_ROOM, 71 },    /* the window: Cynthia outside */
    { { 149.46835f, -224.65012f, -893.1555f }, { 149.46835f, 0.0f, -650.0f }, 60.0f, SCENE_RL01_BEDROOM, 71 },      /* the same from the bedroom */
    { { 536.0f, -135.0f, -350.0f }, { 205.0f, 0.0f, -360.0f }, 70.0f, SCENE_RL01_BEDROOM, 2 },                      /* the telephone */
    /* prologue: "It looks like a face." */
    { { 1277.0f, -305.0f, -68.0f }, { 1000.0f, 0.0f, -68.0f }, 60.0f, SCENE_RL00_LIVING_ROOM, EVNT_LOOKS_LIKE_FACE },
    { { 0.0f }, { 0.0f }, -1.0f, -1 }
};
static float rot_start_value;                   /* 0 to 1: the turning begins softly */
static _cam3EvSet *cam3ev_active_evnt;
static int cam3ev_active;                       /* 1: Henry looks nearly at the target, and the autofocus is to do the rest */
static int cam3ev_step;

static void cam3EvActiveSetFlag(void) { cam3ev_active = 1; }
static void cam3EvActiveClearFlag(void) { cam3ev_active = 0; }
static int cam3EvIsComplete(int evnt_no) { return cam3ev_evnt[evnt_no].complete; }
static void cam3EvActiveSetComplete(void) { cam3ev_active_evnt->complete = 1; }
static void cam3EvActiveSet(int evnt_no) { cam3ev_active_evnt = &cam3ev_evnt[evnt_no]; }
static void cam3EvClearActive(void) { cam3ev_active_evnt = 0; }
static _cam3EvSet *cam3EvGetActive(void) { return cam3ev_active_evnt; }
static float *cam3EvGetActivePos(void) { return cam3ev_active_evnt->target; }
static void cam3EvStepClear(void) { cam3ev_step = CAM3EV_STEP_WAIT; }
static void cam3EvStepUp(void) { cam3ev_step++; }
static void cam3EvStepSet(int step) { cam3ev_step = step; }

static void cam3EvMakeSphere(sgSphere *sphere, float rad, float *center)
{
    sgVectorCopy(sphere->center, center);
    sphere->radius = rad;
}

/* a level line through pos along the camera's x axis, 7.5 cm to each side */
// XBOX 0x00102a90 PC 0x00500d50
static void cam3EvMakeLine(sgLine *line, float *pos, float cam[4][4])
{
    sgMat4 camMtx;
    sgVec4 tv;
    sgVec4 side;

    sgMatrixCopy(camMtx, cam);
    camMtx[0][1] = 0.0f;
    sgVector3Normalize(side, camMtx[0]);
    sgVectorScale(tv, side, 15.0f);
    tv[1] = 0.0f;
    sgVector3Add(line->start, pos, tv);
    sgVector3Sub(line->end, pos, tv);
}

/* how far he must turn, left or right, to face trg_pos */
// XBOX 0x00102b00 PC 0x00500dd0
static float cam3EvGetPlayerRotDifferFromTargetXZ(float *ply_pos, float ply_yrot, float *trg_pos)
{
    sgVec4 ply;
    sgVec4 trg;
    sgVec4 sub;
    sgVec4 p2t;
    float p2tAng;
    float rad;

    sgVectorCopy(trg, trg_pos);
    trg[1] = 0.0f;
    sgVectorCopy(ply, ply_pos);
    ply[1] = 0.0f;
    sgVector3Sub(sub, trg, ply);
    sgVector3Normalize(p2t, sub);
    p2tAng = sgMathAtan2F(p2t[0], p2t[2]);
    sgVu0SendMicroCode();
    rad = sgMathAngleRegulateF(p2tAng - ply_yrot);
    return rad;
}

/* how far up or down one looks from cam to trg; above 0 is up */
// XBOX 0x00102b90 PC 0x00500e50
static float cam3EvGetRotXFromTargetPos(float *cam, float *trg)
{
    sgVec4 subVec;
    sgVec4 rot;
    float dist;

    sgVectorSub(subVec, trg, cam);
    rot[1] = sgMathAngleRegulateF(sgMathAtan2F(subVec[0], subVec[2]));
    dist = sgMathSqrtF(subVec[0] * subVec[0] + subVec[2] * subVec[2]);
    rot[0] = -1.0f * sgMathAtan2F(subVec[1], dist);
    rot[2] = 0.0f;
    return rot[0];
}

/* Returns the first entry of this scene whose event may begin and in whose ball he stands (his line of cam3EvMakeLine touches it), or -1. */
// XBOX 0x00102c20 PC 0x00500f00
static int cam3EvCheckIntersect(float *p_pos)
{
    _cam3EvSet *evSet;
    int i;
    sgSphere sphere;
    sgLine line;

    evSet = cam3ev_evnt;
    i = 0;
    cam3EvMakeLine(&line, p_pos, gamew.current_camera_mtx);
    while (evSet->sceneNo != -1) {
        if (evSet->sceneNo == gamew.scene && evSet->active == 1) {
            cam3EvMakeSphere(&sphere, evSet->radius, evSet->area_center);
            if (sgLineCollideSphere(&line, &sphere) == 1) return i;
        }
        evSet++;
        i++;
    }
    return -1;
}

static void cam3EvPlayerForceRotStart(void) { rot_start_value = 0.0f; }

/* The next two say in *dst how the right stick must be pushed. They return 1 if he looks there already, within 5 degrees. */
// XBOX 0x00102cc0 PC 0x00500fa0
static int cam3EvPlayerForceRotX(float *dst, float *p_pos, float *p_rot)
{
    _cam3EvSet *active_evnt;
    float ang;

    active_evnt = cam3EvGetActive();
    if (!active_evnt) return 1;
    ang = cam3EvGetPlayerRotDifferFromTargetXZ(p_pos, p_rot[1], active_evnt->target);
    if (RAD(5.0f) < ang) {
        *dst = 0.8f * rot_start_value;
        return 0;
    } else if (-RAD(5.0f) > ang) {
        *dst = -0.8f * rot_start_value;
        return 0;
    } else {
        *dst = 0.0f;
    }
    return 1;
}

// XBOX 0x00102d40 PC 0x00501010
static int cam3EvPlayerForceRotY(float *dst, float *p_pos, float *trg)
{
    sgVec4 camZ;
    sgVec4 eye;
    float trgRad;
    float eyeRad;
    float sub;

    trgRad = cam3EvGetRotXFromTargetPos(sfCameraPos(), trg);
    sfCameraGetDirZ(camZ);
    sgVector3Add(eye, sfCameraPos(), camZ);
    eyeRad = cam3EvGetRotXFromTargetPos(sfCameraPos(), eye);
    sub = trgRad - eyeRad;
    if (RAD(5.0f) < sub) {
        *dst = -0.5f * rot_start_value;
        return 0;
    } else if (-RAD(5.0f) > sub) {
        *dst = 0.5f * rot_start_value;
        return 0;
    } else {
        *dst = 0.0f;
    }
    return 1;
}

/* Pushes the right stick for him, harder from frame to frame up to the tenth. Returns 1 when he looks at the target within 5 degrees. */
// XBOX 0x00102df0 PC 0x005010e0
static int cam3EvPlayerForceRot(float *p_pos, float *p_rot, float *t_pos)
{
    float yRot;
    float xRot;
    int xok;
    int yok;

    yRot = 0.0f;
    xRot = 0.0f;
    rot_start_value += 0.1f;
    rot_start_value = sgMathClampF(rot_start_value, 0.0f, 1.0f);
    yok = cam3EvPlayerForceRotY(&yRot, p_pos, t_pos);
    xok = cam3EvPlayerForceRotX(&xRot, p_pos, p_rot);
    GamePadAnalogRValueForceSet(xRot, yRot);
    if (yok && xok) return 1;
    return 0;
}

/* which of this scene's events may begin now */
// XBOX 0x00102eb0 PC 0x00501190
static void cam3EvInitEventFlag(void)
{
    _cam3EvSet *evSet;
    int curSceneNo;

    evSet = cam3ev_evnt;
    curSceneNo = gamew.scene;
    while (evSet->sceneNo != -1) {
        if (evSet->sceneNo != curSceneNo || evSet->complete == 1) {
            evSet->active = 0;
        } else if (evSet->evntNo == -1) {
            evSet->active = 1;
        } else if (evSet->evntNo == EVNT_LOOKS_LIKE_FACE) {
            if (!EVENT_FLAG_CHECK(EVENT_PROLOGUE_TEXT_SEEN)) evSet->active = 1;
            else evSet->active = 0;
        } else if (EventFlagCheckMayBegin(evSet->evntNo)) {
            evSet->active = 1;
        } else {
            evSet->active = 0;
        }
        evSet++;
    }
}

/* Does he walk into a ball now? Then its entry is the active one. */
// XBOX 0x00102f30 PC 0x00501210
static int cam3EvCheckStatus(void)
{
    _PLAYER_WORK *pw;
    int evntNo;

    pw = gamew.player;
    cam3EvClearActive();
    evntNo = cam3EvCheckIntersect(pw->pos);
    if (evntNo != -1 && cam3ev_evnt[evntNo].active == 1 && !cam3EvIsComplete(evntNo)) {
        cam3EvActiveSet(evntNo);
        return 1;
    }
    return 0;
}

/* Is the thing that the autofocus would turn to now the one at the target? */
// XBOX 0x00102f80 PC 0x00501260
static int cam3EvIsCameraFocusActive(void)
{
    sfObj *obj;
    sgVec4 objPos;
    sgVec4 trgPos;

    obj = cam3_afwork.focusItem ? cam3_afwork.focusItem->obj : 0;
    if (!obj) return 0;
    GameObjGetPos(obj, objPos);
    sgVectorCopy(trgPos, cam3EvGetActivePos());
    if (sgMathAbsF(trgPos[0] - objPos[0]) <= 0.0001f && sgMathAbsF(trgPos[1] - objPos[1]) <= 0.0001f
        && sgMathAbsF(trgPos[2] - objPos[2]) <= 0.0001f) return 1;
    return 0;
}

/* One frame; called by cam3FinalizeRuntime in game_camera_3ldk.c, after the camera. Always returns 0. */
// XBOX 0x00103040 PC 0x00501320
int Camera3ldkEventMain(void)
{
    _PLAYER_WORK *pw;
    int camera_ok;
    int focus_ok;

    pw = gamew.player;
    switch (cam3ev_step) {
    case CAM3EV_STEP_WAIT:
        cam3EvInitEventFlag();
        if (cam3EvCheckStatus() == 1) {
            cam3EvPlayerForceRotStart();
            cam3EvStepUp();
        }
        break;
    case CAM3EV_STEP_ROTATE:
        camera_ok = cam3EvPlayerForceRot(pw->pos, pw->rot, cam3EvGetActivePos());
        focus_ok = cam3EvIsCameraFocusActive();
        if (camera_ok && focus_ok) {
            cam3EvStepSet(CAM3EV_STEP_FOCUS);
            cam3EvActiveSetFlag();
        }
        break;
    case CAM3EV_STEP_FOCUS:                     /* the action button, until the autofocus has reached the thing */
        GamePadKeyValueForceSet(KEY_ACTION);
        if (cam3_afwork.finish) {
            cam3EvActiveSetComplete();
            cam3EvStepUp();
        }
        break;
    case CAM3EV_STEP_END:                       /* two frames later the player has the camera again */
        cam3EvStepUp();
        break;
    case CAM3EV_STEP_CLEAR:
        cam3EvActiveClearFlag();
        cam3EvStepClear();
        break;
    }
    return 0;
}

/* Returns 1 while the autofocus turns Henry to an event's target. The first part of the turn does not count. */
// XBOX 0x00103130 PC 0x00501410
int Camera3ldkEventIsActive(void) { return cam3ev_active; }

// XBOX 0x00103140 PC 0x00501420
void Camera3ldkEventSceneEnd(void)
{
    cam3EvActiveClearFlag();
    cam3EvClearActive();
    cam3EvStepClear();
}

// XBOX 0x00103160 PC 0x00501440
void Camera3ldkEventInit(void)
{
    _cam3EvSet *evSet;

    evSet = cam3ev_evnt;
    while (evSet->sceneNo != -1) {
        evSet->active = 0;
        evSet->complete = 0;
        evSet++;
    }
    cam3EvActiveClearFlag();
    cam3EvStepClear();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
