/* sh4/game/event/event_camera.c: places of a scene where the camera stands still and looks in one direction as long as the player is inside. Each
   is an object of the scene's table (OBJ(EVCAMERA) in scene_obj_data_*.c); its shape is the one all objects have that the player can stand at
   (_ObjHitData). In every frame EventCameraExec gives its view to the camera (CameraEngine_SetBypassCamera), which otherwise goes its own way.

   The flags and the function of such a place are only asked when the player comes in. If a flag changes while he is inside, the view stays until
   he goes out. */
#include "game_event.h"
#include <stdio.h>

enum {
    EVCAM_TYPE_ANG,                             /* the camera's place and two angles */
    EVCAM_TYPE_WATCHPOS                         /* its place and what it looks at */
};
typedef struct {
    int type;                                   /* 00 EVCAM_TYPE_... */
    sgVec4 cam_pos;                             /* 04 */
    float cam_ang_x;                            /* 14 radians */
    float cam_ang_y;                            /* 18 */
    sgVec4 watch_pos;                           /* 1c */
    float view_angle;                           /* 2c 0: as it is */
    int (*trgchk)(void);                        /* 30 asked too; 0: none */
    int flag_check;                             /* 34 this event flag must be set; 0: none */
    int flag_off_check;                         /* 38 and this one must not */
    float out_width;                            /* 3c so much larger is the place for one who is inside */
    _ObjHitData bkhit;                          /* 40 the place as it was made */
    int existence_step;                         /* 6c EVCAM_OUTSIDE or EVCAM_INSIDE */
} _EvCameraWork;                                /* 0x70 bytes */
#define EVCAM_OUTSIDE 0                         /* the player is */
#define EVCAM_INSIDE  1                         /* ... and the place is the larger one */
#define EVCAM(obj) ((_EvCameraWork *)(obj)->work_pt0)
#define EVCAM_RAD (3.1415927f / 180.0f)

static void EventCameraRestoreHitdata(sfObj *obj)
{
    _EvCameraWork *cam = EVCAM(obj);

    memcpy(obj->objhit_work, &cam->bkhit, sizeof(_ObjHitData));
}

/* makes the place larger, so that the camera does not change to and fro at its edge.
   XBOX: no place of its own (PC 0x004ce8c0). The Xbox program has its instructions inside EventCameraExistenceSet, the only caller. */
static void EventCameraChangeHitdata(sfObj *obj)
{
    _EvCameraWork *cam = EVCAM(obj);
    _ObjHitData *hitdt = (_ObjHitData *)obj->objhit_work;

    switch (hitdt->type) {
    case OBJ_HIT_CYLINDER:
        hitdt->u.cl.r += cam->out_width;
        break;
    case OBJ_HIT_CUBE:
        hitdt->u.cb.w += 2.0f * cam->out_width;
        hitdt->u.cb.d += 2.0f * cam->out_width;
        break;
    case OBJ_HIT_SPHERE:
        hitdt->u.sp.r += cam->out_width;
        break;
    }
}

/* Sets the object's "existence" while the player is inside; EventCameraExec goes by it. */
// XBOX 0x000d1c60 PC 0x004ce900
static void EventCameraExistenceSet(sfObj *obj)
{
    _EvCameraWork *cam = EVCAM(obj);
    int chk;
    char buf[256];

    GameObjRemoveExistence(obj);
    chk = 1;

    switch (cam->existence_step) {
    case EVCAM_OUTSIDE:                         /* may it begin? */
        if (cam->flag_check) {
            if (!EVENT_FLAG_CHECK(cam->flag_check)) chk = 0;
        }
        if (chk && cam->flag_off_check) {
            if (EVENT_FLAG_CHECK(cam->flag_off_check)) chk = 0;
        }
        if (chk && cam->trgchk) {
            if (!cam->trgchk()) chk = 0;
        }
        if (chk) {
            if (!ObjHitPlayerHitCheckDefault(obj)) chk = 0;
        }
        if (chk) {
            GameObjSetExistence(obj);
            cam->existence_step++;
            EventCameraChangeHitdata(obj);
        }
        break;

    case EVCAM_INSIDE:                          /* only whether he is still there */
        if (!ObjHitPlayerHitCheckDefault(obj)) chk = 0;
        sprintf(buf, "chk = %d\n", chk);         /* XBOX: a text of the developers' that nobody reads; the PC program does not have it */
        if (chk) {
            GameObjSetExistence(obj);
        } else {
            cam->existence_step = EVCAM_OUTSIDE;
            EventCameraRestoreHitdata(obj);
        }
        break;

    default:
        GameObjRemoveExistence(obj);
        break;
    }
}

// XBOX 0x000d1de0 PC 0x004cea00
void EventCameraExec(sfObj *obj)
{
    _EvCameraWork *cam = EVCAM(obj);
    float view_angle;

    EventCameraExistenceSet(obj);
    if (GameObjGetExistence(obj) == 1) {
        if (cam->view_angle == 0.0f) view_angle = CameraEngine_GetViewAngle();
        else view_angle = cam->view_angle;

        switch (cam->type) {
        case EVCAM_TYPE_ANG:
            CameraEngine_SetBypassCameraByAngle(cam->cam_pos, cam->cam_ang_x, cam->cam_ang_y, view_angle);
            break;
        case EVCAM_TYPE_WATCHPOS:
            CameraEngine_SetBypassCamera(cam->cam_pos, cam->watch_pos, view_angle);
            break;
        }
    }
}

/* What the scene's table gives (GameObjEventData; in brackets the words of scene_obj_data.h that fill it in):
     id1                  EVCAM_TYPE_... (CAM_TYPE)
     dmy[0]               the view angle in degrees; 0: as it is (CAM_VIEW_ANGLE)
     dmy[1] to dmy[6]     the shape of the place, read by ObjHitSetData (game_objhit.c)
     dmy[7]               a function that is asked too (CAM_CHECK)
     dmy[8], dmy[9]       the event flag that must be set (IF_FLAG), and the one that must not (IF_NOT_FLAG)
     dmy[11]              half of out_width; 0: out_width is 0.8 m (CAM_WIDTH)
     dmy[12] to dmy[14]   the camera's place (CAM_POS)
     dmy[15] to dmy[17]   what it looks at (CAM_WATCH), or in the first two the angles in degrees: up and down, round (CAM_ANG) */
// XBOX 0x000d1e70 PC 0x004cea90
void EventCameraConstruct(sfObj *obj)
{
    GameObjEventData *info = GameObjGetWorkEvCamera(obj);
    sgVec4 cpos;
    sgVec4 lpos;
    _EvCameraWork *cam;

    cpos[0] = info->dmy[OBJ_DMY_CAM_POS].f;
    cpos[1] = info->dmy[OBJ_DMY_CAM_POS + 1].f;
    cpos[2] = info->dmy[OBJ_DMY_CAM_POS + 2].f;
    cpos[3] = 1.0f;
    lpos[0] = info->dmy[OBJ_DMY_CAM_LOOK].f;
    lpos[1] = info->dmy[OBJ_DMY_CAM_LOOK + 1].f;
    lpos[2] = info->dmy[OBJ_DMY_CAM_LOOK + 2].f;
    lpos[3] = 1.0f;

    obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(_EvCameraWork));
    cam = EVCAM(obj);
    cam->type = info->id1;
    switch (cam->type) {
    case EVCAM_TYPE_ANG:
        cam->cam_ang_x = info->dmy[OBJ_DMY_CAM_LOOK].f * EVCAM_RAD;
        cam->cam_ang_y = info->dmy[OBJ_DMY_CAM_LOOK + 1].f * EVCAM_RAD;
        break;
    case EVCAM_TYPE_WATCHPOS:
        sgVectorCopy(cam->watch_pos, lpos);
        break;
    }

    sgVectorCopy(cam->cam_pos, cpos);
    cam->view_angle = info->dmy[OBJ_DMY_CAM_VIEW_ANGLE].f * EVCAM_RAD;
    cam->trgchk = info->dmy[OBJ_DMY_CAM_CHECK].pt;
    cam->flag_check = info->dmy[OBJ_DMY_FLAG_CHECK].si;
    cam->flag_off_check = info->dmy[OBJ_DMY_FLAG_OFF_CHECK].si;
    if (info->dmy[OBJ_DMY_CAM_WIDTH].f == 0.0f) cam->out_width = METER(0.8f);
    else cam->out_width = 2.0f * info->dmy[OBJ_DMY_CAM_WIDTH].f;

    cam->bkhit = *(_ObjHitData *)obj->objhit_work;
}

void EventCameraDestruct(sfObj *obj) {}
void EventCameraDraw(sfObj *obj) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
