/* sh4/game/enemy/effect/en_effect_demo_ghost.c: a ghost comes out of a wall in a demo: the spots of blood on the wall (ghost/en_ghoststain.c)
   and the threads between it and him (en_effect_sticky.c). Used once: event 67, demo 47, in which a ghost comes into the living room of room 302.

   EnemyEffectDemoGhostConstruct makes one object that lives as long as the demo. The three times it is given are frames of the demo: when the spots
   appear, when the threads begin, and when the spots go again. The threads tear by themselves. */
#include "en_hit_effect.h"
#include "gamemain.h"           /* Demo... */

typedef struct {
    sgVec4 pos;                                 /* 00 */
    sgVec4 normal;                              /* 10 */
    int start_frame;                            /* 20 the spots begin to appear */
    int sticky_appear;                          /* 24 the threads are there */
    int erase_frame;                            /* 28 the spots go; not above 0: they stay. The one caller gives -1 */
    int chara_index;                            /* 2c whose bones the threads hang on */
    EnemyGhostStainWork *stain_work;            /* 30 */
    EnemyEffectStickyWork *sticky_work;         /* 34 */
    int sticky_on;                              /* 38 1: from sticky_appear on */
} EnemyEffectDemoGhostWork;                     /* 0x3c bytes */

/* sfObj.step: which frame of the demo it waits for */
#define STEP_WAIT_START  0                      /* start_frame */
#define STEP_WAIT_STICKY 1                      /* sticky_appear */
#define STEP_WAIT_ERASE  2                      /* erase_frame */
#define STEP_ERASED      3                      /* none any more */

#define KIND_DEMO_GHOST 0xdeae                  /* no enemy's number: EnemyObjChara then takes the character from work_pt1 */

#define BONE(no) { no, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }, { no, { 0.0f, 0.0f, 0.0f }, 0.0f, EN_STRING_UPRIGHT }  /* two threads from each */
static EnemyEffectStickyBone bone_data[32] = {
    BONE(1), BONE(2), BONE(3), BONE(5), BONE(6), BONE(8), BONE(9), BONE(11), BONE(12), BONE(13), BONE(14), BONE(16), BONE(17), BONE(18),
    BONE(19), BONE(21)
};
static EnemyGhostStainParameter demo_ghost_stain_parameter = { 100.0f, 100.0f, 3.0f, 1.0f, 2.0f, 5.0f, 2.0f };

static void EnemyEffectDemoGhostHandle(sfObj *obj);
static void EnemyEffectDemoGhostDestruct(sfObj *obj);
static void EnemyEffectDemoGhostDraw(sfObj *obj);

// XBOX 0x0007b2a0 PC 0x00477a00
void EnemyEffectDemoGhostConstruct(float *pos, float *normal, int start_frame, int sticky_appear, int erase_frame, int chara_index)
{
    sfObj *obj;
    EnemyEffectDemoGhostWork *ew;

    obj = sfObjAllocate();
    if (!obj) return;
    sfObjConstruct(obj, EnemyEffectDemoGhostHandle);
    if (!GameObjConstruct(obj, GAME_OBJ_TYPE_ENEMY)) {
        sfObjDestruct(obj);
        return;
    }
    GameObjSetDestructor(obj, EnemyEffectDemoGhostDestruct);
    GameObjSetRenderFunc(obj, EnemyEffectDemoGhostDraw);
    sfObjSetThread(obj, GAME_THREAD_DEMO);
    obj->kind = KIND_DEMO_GHOST;
    ew = (EnemyEffectDemoGhostWork *)sfObjWorkAllocateAlign16(obj, sizeof(EnemyEffectDemoGhostWork));
    obj->work_pt0 = (sfWork *)ew;
    ew->sticky_work = EnemyEffectStickyConstruct(obj, bone_data, 32);
    sgVectorCopy(ew->pos, pos);
    sgVectorCopy(ew->normal, normal);
    ew->start_frame = start_frame;
    ew->sticky_appear = sticky_appear;
    ew->erase_frame = erase_frame;
    ew->chara_index = chara_index;
    obj->step = STEP_WAIT_START;
}

/* for the end of the demo's event */
// XBOX 0x0007b370 PC 0x00477ae0
void EnemyEffectDemoGhostDestructDirect(void)
{
    sfObj *obj = sfObjSearchFunc(EnemyEffectDemoGhostHandle);

    if (obj) GameObjDestruct(obj);
}

// XBOX 0x0007b120 PC 0x00477880
static void EnemyEffectDemoGhostDestruct(sfObj *obj)
{
    EnemyEffectDemoGhostWork *ew = (EnemyEffectDemoGhostWork *)obj->work_pt0;

    if (ew->stain_work) EnemyGhostStainDestruct(ew->stain_work);
    if (ew->sticky_work) EnemyEffectStickyDestruct(ew->sticky_work);
}

// XBOX 0x0007b150 PC 0x004778b0
static void EnemyEffectDemoGhostHandle(sfObj *obj)
{
    EnemyEffectDemoGhostWork *ew;
    int frame;

    if (!DemoPlayFlag()) return;
    EnemySystemPrepare();
    ew = (EnemyEffectDemoGhostWork *)obj->work_pt0;
    frame = ftoi(DemoGetCurrentTime());
    switch (obj->step) {
    case STEP_WAIT_START:
        if (frame >= ew->start_frame) {
            ew->stain_work = EnemyGhostStainConstruct(ew->pos, ew->normal, EN_STAIN_TYPE_ONLY_SPOTS, 0.0f, &demo_ghost_stain_parameter);
            EnemyGhostStainSetThreadDemo(ew->stain_work);
            obj->step = STEP_WAIT_STICKY;
        }
        break;
    case STEP_WAIT_STICKY:
        if (frame >= ew->sticky_appear) {
            obj->work_pt1 = (sfWork *)DemoGetsfObj(ew->chara_index)->work[0].pt;        /* the character */
            if (ew->sticky_work) {
                ew->sticky_on = 1;
                EnemyEffectStickyStart(ew->sticky_work, ew->pos, ew->normal);
            }
            obj->step = STEP_WAIT_ERASE;
        }
        break;
    /* Waits for erase_frame, which never comes: the one caller gives -1.
       BUG (original), without effect for that reason: after EnemyGhostStainDisappear the stain's object ends by itself, but stain_work still points
       to it. EnemyEffectDemoGhostDestruct would find it empty and do nothing or, if another object has taken its place by then, take that one's
       memory for a stain. */
    case STEP_WAIT_ERASE:
        if (ew->erase_frame > 0 && frame >= ew->erase_frame) {
            if (ew->stain_work) EnemyGhostStainDisappear(ew->stain_work);
            obj->step = STEP_ERASED;
        }
        break;
    }
    if (ew->sticky_on) EnemyEffectStickyControl(ew->sticky_work);
    EnemySystemPutAway();
}

// XBOX 0x0007b270 PC 0x004779d0
static void EnemyEffectDemoGhostDraw(sfObj *obj)
{
    EnemyEffectDemoGhostWork *ew;

    EnemySystemPrepare();
    ew = (EnemyEffectDemoGhostWork *)obj->work_pt0;
    if (ew->sticky_on) EnemyEffectStickyDraw(ew->sticky_work);
    EnemySystemPutAway();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
