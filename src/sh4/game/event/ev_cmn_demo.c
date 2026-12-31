/* sh4/game/event/ev_cmn_demo.c: functions for events that play a demo (a scene acted by the game's own characters, game_demo.c) or a film. A
   level's event puts ev_demo_init, _exec, _draw and _end, or ev_movie_..., into its _EventDriver; val[0] says which demo or film. An event with
   needs of its own writes functions around these.
   Also here: the wall around a character of a half demo, that is a demo during which the player can walk about. */
#include "game_event.h"
#include "sys_sound.h"

static float pre_view_angle;
static struct {
    sfCldPart cld_part;                         /* 000 */
    sgBone bone;                                /* 0c0 */
    sgPolyPool pool;                            /* 130 */
    __declspec(align(16)) float polygons[24][4];        /* 140 */
    int id;                                     /* 2c0 */
} demo_chara_hit;                               /* a wall where a character of a half demo stands */

// PC 0x004cd0f0
void SetDemoDefViewAngle(void)
{
    float angle;

    angle = sfCameraViewAngle();
    pre_view_angle = angle;
}

// PC 0x004cd100
float GetDemoDefViewAngle(void) { return pre_view_angle; }

/* the darkness at a demo's beginning and end: one second each */
// PC 0x004cd110
void DemoAutoFade(void)
{
    if (DemoIsAbleToFadeIn()) sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
    if (DemoIsAbleToFadeOut(1.0f)) sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
}

int ev_demo_trgchk(sfObj *obj) { return 1; }

#define EVDEMO_STEP_BEGIN 0                     /* sfObj.step of an event with a demo */
#define EVDEMO_STEP_PLAY  1

/* val[0]: the demo. The picture goes dark before it and comes back after it; the item menu stays locked until the event ends. */
// PC 0x004cd170
int ev_demo_init(sfObj *obj)
{
    _EventInst *evinst;
    int demo_num;

    evinst = EventObjEventinst(obj);
    demo_num = EventInstVal(evinst, 0).si;
    EventInstSetFadeflag(evinst, 1);
    miscItemmenuHandleLock();
    DemoSet(demo_num);
    return 1;
}

/* Plays the demo and returns 1 when it is over. From the first frame on the event's own object belongs to the demo's thread: while a demo
   plays only such objects run, and those that always do. */
// PC 0x004cd1b0
int ev_demo_exec(sfObj *obj)
{
    int rtv;

    EventObjEventinst(obj);
    rtv = 0;
    switch (obj->step) {
    case EVDEMO_STEP_BEGIN:
        DemoModeEnter();
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        obj->step++;
        break;
    case EVDEMO_STEP_PLAY:
        rtv = DemoMain();
        DemoAutoFade();
        break;
    }
    return rtv;
}

/* the same with other times for the fading in and out, in seconds */
// PC 0x004cd200
int ev_demo_exec_nfade(sfObj *obj, float in, float out)
{
    int rtv;

    EventObjEventinst(obj);
    rtv = 0;
    switch (obj->step) {
    case EVDEMO_STEP_BEGIN:
        DemoModeEnter();
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        obj->step++;
        break;
    case EVDEMO_STEP_PLAY:
        rtv = DemoMain();
        if (DemoIsAbleToFadeIn()) sfFilterAutoFadeSetTarget(0, (int)(128.0f / (float)sfSysEnvFPS() * (1.0f / in)));
        if (DemoIsAbleToFadeOut(out)) {
            DemoSetFadeOutTime(out);
            sfFilterAutoFadeSetTarget(0x80, (int)(128.0f / (float)sfSysEnvFPS() * (1.0f / out)));
        }
        break;
    }
    return rtv;
}

int ev_demo_draw(sfObj *obj) { return 1; }

// PC 0x004cd2e0
int ev_demo_end(sfObj *obj)
{
    sfFilterAutoFadeSetCurrent(0x80);
    DemoModeExit();
    return 1;
}

/* A box around pos that the player cannot walk through: scale to each side, three times that up and down. There is one at a time, and it stays until
   ev_demo_remove_hit or a new scene. */
// PC 0x004cd300
void ev_demo_set_hit(float *pos, float scale, float rot)
{
    sfCldPart *cld_part;
    sfCldBody *cld_body;
    sgPolyPool *pool;
    sgBone *bone;
    sgVec4 q;
    static sgVec4 obb_w;                        /* half the box's width, height and depth */

    cld_part = &demo_chara_hit.cld_part;
    bone = &demo_chara_hit.bone;
    obb_w[0] = obb_w[2] = scale;
    obb_w[1] = 3.0f * scale;

    sfCldPartConstruct(cld_part);
    sfCldPartSetType(cld_part, SF_CLD_TYPE_OBB);
    sfCldPartSetParent(cld_part, bone);
    cld_body = sfCldPartLocalBody(cld_part);
    sgMatrixCopy(cld_body->obb.mat, sg_matrix_unit);
    sgVectorCopy(cld_body->obb.half_w, obb_w);

    pool = &demo_chara_hit.pool;
    pool->n_polygons = 0;
    pool->polygons_offset = (char *)demo_chara_hit.polygons - (char *)pool;

    sgBoneSetLocalTrans(bone, pos);
    sgQuatFromAxisAngle(q, sg_vector_unit_y, rot);
    sgBoneSetLocalRot(bone, q);
    sfCldPartUpdate(cld_part);
    sgPolyPoolMakePolygonsFromOBB(pool, &sfCldPartWorldBody(cld_part)->obb);
    demo_chara_hit.id = sfMaphitMovesEntry((sgPolygon *)((char *)pool + pool->polygons_offset), pool->n_polygons);
}

// PC 0x004cd410
void ev_demo_remove_hit(void) { sfMaphitMovesRemove(demo_chara_hit.id); }

#define FILM_STEP_BEGIN 0                       /* sfObj.step of an event with a film */
#define FILM_STEP_PLAY  1
#define FILM_STEP_OVER  2

/* The film itself is played by ev_movie_draw, which has nothing else to do. */
// PC 0x004cd420
int ev_movie_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    EventInstSetFadeflag(evinst, 1);
    miscItemmenuHandleLock();
    GameGuiDispOff();
    PlayerUIMotionStop();
    sfFilterAutoFadeSetCurrent(0x80);
    return 1;
}

// PC 0x004cd460
int ev_movie_exec(sfObj *obj) { return obj->step == FILM_STEP_OVER; }

/* val[0]: the film. Waits until the music has stopped, then calls MoviePlay, which comes back only when the film is over. */
// PC 0x004cd480
int ev_movie_draw(sfObj *obj)
{
    _EventInst *evinst;
    int movie_id;

    evinst = EventObjEventinst(obj);
    movie_id = EventInstVal(evinst, 0).si;
    sfFilterAutoFadeSetCurrent(0x80);
    switch (obj->step) {
    case FILM_STEP_BEGIN:
        sfSdPause(SD_PAUSE_MOVIE);
        obj->step++;
        break;
    case FILM_STEP_PLAY:
        if (adxSoundStopWait()) {
            MoviePlay(movie_id);
            obj->step++;
        }
        break;
    }
    return 0;
}

// PC 0x004cd4f0
int ev_movie_end(sfObj *obj)
{
    PlayerUIMotionStart();
    GameGuiDispOn();
    sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
    sfSdPause(SD_PAUSE_END);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
