/* sh4/game/objs/game_obj.c: the game's side of an object. sfObj runs a function every frame; the SceneObjWork beside it says what kind of
   thing it is, how it is made, drawn and removed, and what data it was placed with. game_objset.c makes the objects of a scene.

   An object draws itself in its function rend, or it hands its model over with GameObjEntryCharacter and leaves the drawing to the ...Characters
   functions. The objects of a demo have functions of their own ("...Demo").

   XBOX: the PC's draw order of an object (SceneObjWork.rend_order, GameObjSetRenderOrder, GameObjRenderAfterChara, GameObjRenderAfterShadow) is
   absent. Instead an object can be marked to be drawn before the others (GameObjSetRenderFirst), and GameObjRender tells the model renderer
   while an item draws itself. */
#include "game_objs.h"
#include "enemy.h"
#include "sys_storage.h"
#include "sg_terender.h"         /* model3_drawing_item */
#include <string.h>

#define SOBJ_FLAG_EXIST 1                       /* SceneObjWork.flags, the only one: see GameObjSetExistence */
#define SOBJ_TYPE_REND_FIRST 0x8000             /* XBOX: in SceneObjWork.type beside the GameObjType: GameObjRender draws this object before the others */

static int sobj_num;                            /* places used so far; it does not go down when an object is removed */
static SceneObjWork sobj_work[SCENE_OBJ_MAX];

/* XBOX: GameObjSetRenderOrder (PC 0x0052abb0) is not in the Xbox program. The map's guess for it, 0x12a7a0, is SceneObjAllocate, which the Xbox
   compiler left a function of its own; SceneObjWork has no rend_order there (0xac bytes). Its five PC callers (the afterimage, the flame and
   the general effect of the enemies, en_flames.c and the refrigerator of ev_home0_etc.c) have no call in its place in this tree.
   GameObjSetRenderFirst below is another thing: its one caller is EnemyGhostStainConstruct, which sets no order on the PC. */

static SceneObjWork *SceneObjAllocate(void);

// XBOX 0x0012a810 PC 0x0052abd0
void GameObjInit(void)
{
    int i;

    for (i = 0; i < SCENE_OBJ_MAX; i++) {
        sobj_work[i].scene_id = i;
        sobj_work[i].obj = 0;
    }
    sobj_num = 0;
}

/* Takes every object off the table. The objects themselves stay. */
// XBOX 0x0012a850 PC 0x0052ac10
void GameObjClearControl(void)
{
    int i;
    sfObj *obj;

    for (i = 0; i < SCENE_OBJ_MAX; i++) {
        sobj_work[i].scene_id = i;
        obj = sobj_work[i].obj;
        if (obj) {
            obj->scene_work = 0;
            sobj_work[i].obj = 0;
        }
    }
    sobj_num = 0;
}

/* Returns an empty place of the table, or 0 if there is none. Places given back are used again only when every place has been used once. */
// XBOX 0x0012a7a0
static SceneObjWork *SceneObjAllocate(void)
{
    int i;
    SceneObjWork *s;

    if (sobj_num < SCENE_OBJ_MAX) {
        i = sobj_num++;
        s = &sobj_work[i];
    } else {
        s = sobj_work;
        for (i = 0; s->obj; s++) {
            i++;
            if (i >= SCENE_OBJ_MAX) return 0;
        }
    }
    memset(s, 0, sizeof(SceneObjWork));
    s->scene_id = i;
    s->idata[0].si = 0;
    return s;
}

/* Gives obj its place in the table and its thread. Returns 0 if the table is full. */
// XBOX 0x0012ae40 PC 0x0052b2c0
int GameObjConstruct(sfObj *obj, GameObjType type)
{
    int th;
    SceneObjWork *s = SceneObjAllocate();

    if (!s) return 0;
    s->type = type;
    s->obj = obj;
    th = GAME_THREAD_ETC;
    if (type == GAME_OBJ_TYPE_PLAYER) th = GAME_THREAD_PLAYER;
    else if (type == GAME_OBJ_TYPE_ENEMY) th = GAME_THREAD_ENEMY;
    sfObjSetThread(obj, th);
    obj->scene_work = (sfWork *)s;
    GameObjSetExistence(obj);
    return 1;
}

// XBOX 0x0012a890 PC 0x0052ac50
void GameObjSetConstructor(sfObj *obj, void (*func)(sfObj *)) { if (obj && obj->scene_work) SCENE_WORK(obj)->cnst = func; }
// XBOX 0x0012a8b0 PC 0x0052ac70
void GameObjSetDestructor(sfObj *obj, void (*func)(sfObj *)) { if (obj && obj->scene_work) SCENE_WORK(obj)->dest = func; }
// XBOX 0x0012a8d0 PC 0x0052ac90
void GameObjSetRenderFunc(sfObj *obj, void (*func)(sfObj *)) { if (obj && obj->scene_work) SCENE_WORK(obj)->rend = func; }
// XBOX 0x0012a8f0 PC 0x0052acb0
void GameObjSetPreRenderFunc(sfObj *obj, void (*func)(sfObj *)) { if (obj && obj->scene_work) SCENE_WORK(obj)->prerend = func; }
// XBOX 0x0012a910 PC 0x0052acd0
void GameObjSetPostRenderFunc(sfObj *obj, void (*func)(sfObj *)) { if (obj && obj->scene_work) SCENE_WORK(obj)->postrend = func; }
// XBOX 0x0012a930 PC 0x0052acf0
void GameObjExecuteConstructor(sfObj *obj) { if (obj && obj->scene_work && SCENE_WORK(obj)->cnst) SCENE_WORK(obj)->cnst(obj); }

/* The destructor is taken out before it is called, so it runs only once, also when it calls GameObjDestruct itself (EventHitDestruct). */
static __inline void GameObjExecuteDestructor(sfObj *obj)
{
    void (*destruct_func)(sfObj *);
    if (obj->scene_work) {
        destruct_func = SCENE_WORK(obj)->dest;
        if (destruct_func) {
            SCENE_WORK(obj)->dest = 0;
            destruct_func(obj);
        }
    }
}

// XBOX 0x0012a950 PC 0x0052ad10
void GameObjExecuteRenderFunc(sfObj *obj) { if (obj && obj->scene_work && SCENE_WORK(obj)->rend) SCENE_WORK(obj)->rend(obj); }
// XBOX 0x0012a970 PC 0x0052ad30
void GameObjEntryCharacter(sfObj *obj, sfCharacter *chara) { if (obj && obj->scene_work) SCENE_WORK(obj)->chara = chara; }

// XBOX 0x0012a990 PC 0x0052ad50
sfCharacter *GameObjCharacter(sfObj *obj)
{
    SceneObjWork *s;
    if (!obj) return 0;
    s = SCENE_WORK(obj);
    if (!s) return 0;
    return s->chara;
}

/* ---------------------------------------------------------------- drawing: see the head of the file */

/* XBOX: marks an object to be drawn before the others (see GameObjRender). Only the Xbox has it; the name is ours. Its one caller is
   EnemyGhostStainConstruct. */
// XBOX 0x0012ae20
void GameObjSetRenderFirst(sfObj *obj)
{
    SceneObjWork *s;
    if (!obj) return;
    s = SCENE_WORK(obj);
    if (s) s->type |= SOBJ_TYPE_REND_FIRST;
}

/* The objects marked with GameObjSetRenderFirst, then the others; no effects and no fog. XBOX: the mark stands in the type, and while an item
   draws itself the model renderer is told so. */
// XBOX 0x0012aea0 PC 0x0052b380
void GameObjRender(void)
{
    int i;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO
                && GameObjGetType(obj) != GAME_OBJ_TYPE_EFFECT && GameObjGetType(obj) != GAME_OBJ_TYPE_FOG
                && (GameObjGetType(obj) & SOBJ_TYPE_REND_FIRST)) {
                GameObjExecuteRenderFunc(obj);
            }
        }
    }
    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO
                && GameObjGetType(obj) != GAME_OBJ_TYPE_EFFECT && GameObjGetType(obj) != GAME_OBJ_TYPE_FOG
                && !(GameObjGetType(obj) & SOBJ_TYPE_REND_FIRST)) {
                if (GameObjGetType(obj) == GAME_OBJ_TYPE_ITEM) model3_drawing_item = 1;
                GameObjExecuteRenderFunc(obj);
                model3_drawing_item = 0;
            }
        }
    }
}

/* XBOX: GameObjRenderAfterChara (PC 0x0052ad70) and GameObjRenderAfterShadow (PC 0x0052ade0) are not in the Xbox program: they need
   SceneObjWork.rend_order, which the Xbox does not have, and no function of this file's range (0x12a7a0 to 0x12b430) is left without a name. */

// XBOX 0x0012afd0 PC 0x0052b480
void GameObjEffectRender(void)
{
    int i;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO && GameObjGetType(obj) == GAME_OBJ_TYPE_EFFECT) GameObjExecuteRenderFunc(obj);
        }
    }
}

// XBOX 0x0012b0b0 PC 0x0052b4f0
void GameObjRenderDemo(void)
{
    int i;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no == GAME_THREAD_DEMO
                && GameObjGetType(obj) != GAME_OBJ_TYPE_EFFECT && GameObjGetType(obj) != GAME_OBJ_TYPE_FOG) {
                GameObjExecuteRenderFunc(obj);
            }
        }
    }
}

// XBOX 0x0012b040 PC 0x0052b560
void GameObjFogRender(void)
{
    int i;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO && GameObjGetType(obj) == GAME_OBJ_TYPE_FOG) GameObjExecuteRenderFunc(obj);
        }
    }
}

// XBOX 0x0012b120 PC 0x0052b5d0
void GameObjEffectRenderDemo(void)
{
    int i;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no == GAME_THREAD_DEMO
                && (GameObjGetType(obj) == GAME_OBJ_TYPE_EFFECT || GameObjGetType(obj) == GAME_OBJ_TYPE_FOG)) {
                GameObjExecuteRenderFunc(obj);
            }
        }
    }
}

/* Draws the models handed over with GameObjEntryCharacter. The brighter light for items is never needed: they do not hand theirs over, EventHitDraw
   (event_hit.c) draws them, with the same light. */
// XBOX 0x0012a9b0 PC 0x0052ae50
void GameObjRenderCharacters(void)
{
    int i;
    sfCharacter *chara;
    sfObj *obj;
    SceneObjWork *s;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO) {
                s = SCENE_WORK(obj);
                if (s->prerend) s->prerend(obj);
                chara = s->chara;
                if (chara) {
                    if (s->type == GAME_OBJ_TYPE_ITEM) sfCharacterSetLightUpOn(chara, 1);
                    sfCharacterDraw(chara);
                }
                if (s->postrend) s->postrend(obj);
            }
        }
    }
}

// XBOX 0x0012aa50 PC 0x0052aef0
void GameObjRenderCharactersDemo(void)
{
    int i;
    sfCharacter *chara;
    sfObj *obj;
    SceneObjWork *s;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no == GAME_THREAD_DEMO) {
                s = SCENE_WORK(obj);
                if (s->prerend) s->prerend(obj);
                chara = s->chara;
                if (chara) sfCharacterDraw(chara);
                if (s->postrend) s->postrend(obj);
            }
        }
    }
}

// XBOX 0x0012aac0 PC 0x0052af60
void GameObjRenderCharactersShadow(void)
{
    int i;
    sfCharacter *chara;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no != GAME_THREAD_DEMO) {
                chara = SCENE_WORK(obj)->chara;
                if (chara) sfCharacterShadowDraw(chara);
            }
        }
    }
}

// XBOX 0x0012ab20 PC 0x0052afc0
void GameObjRenderCharactersShadowDemo(void)
{
    int i;
    sfCharacter *chara;
    sfObj *obj;

    if (sobj_num) {
        for (i = 0; i < sobj_num; i++) {
            obj = sobj_work[i].obj;
            if (obj && obj->thread_no == GAME_THREAD_DEMO) {
                chara = SCENE_WORK(obj)->chara;
                if (chara) sfCharacterShadowDraw(chara);
            }
        }
    }
}

// XBOX 0x0012ab80 PC 0x0052b020
void GameObjDestruct(sfObj *obj)
{
    if (!obj) return;

    GameObjExecuteDestructor(obj);
    if (obj->scene_work) SCENE_WORK(obj)->obj = 0;
    sfObjDestruct(obj);
}

// XBOX 0x0012abd0 PC 0x0052b070
void GameObjDestructSpecifiedThread(int thread_no)
{
    int i;
    sfObj *obj;

    for (i = 0; i < sobj_num; i++) {
        obj = sobj_work[i].obj;
        if (obj && obj->thread_no == thread_no) GameObjDestruct(obj);
    }
}

// XBOX 0x0012ac40 PC 0x0052b0e0
void GameObjDestructAll(void)
{
    int i;
    sfObj *obj;

    for (i = 0; i < sobj_num; i++) {
        obj = sobj_work[i].obj;
        if (obj) GameObjDestruct(obj);
    }
    EnemyDestructAll();
    GameObjClearControl();
}

/* Whether the thing is there for the player; from the start it is. An object can run and yet not "exist": an item that has been taken, an event whose
   flags are not right (EventExistenceSet), a camera place while he is not in it (event_camera.c). */
// XBOX 0x0012ace0 PC 0x0052b180
void GameObjSetExistence(sfObj *obj)
{
    SceneObjWork *s;
    if (!obj) return;
    s = SCENE_WORK(obj);
    if (s) s->flags |= SOBJ_FLAG_EXIST;
}

// XBOX 0x0012ad00 PC 0x0052b1a0
void GameObjRemoveExistence(sfObj *obj)
{
    SceneObjWork *s;
    if (!obj) return;
    s = SCENE_WORK(obj);
    if (s) s->flags &= ~SOBJ_FLAG_EXIST;
}

// XBOX 0x0012ad20 PC 0x0052b1c0
int GameObjGetExistence(sfObj *obj)
{
    SceneObjWork *s;
    int ret;

    if (!obj) s = 0;
    else s = SCENE_WORK(obj);
    ret = 0;
    if (s && (s->flags & SOBJ_FLAG_EXIST)) ret = 1;
    return ret;
}

/* Gives the place in the object's data: where it was put when it was made, not where it is now. Only Jasper writes his new places there as he walks
   (ev_forest0_etc.c). Returns 0, without a place, if the object does not exist. */
// MATCH: nothing uses s here. But this one mention of obj->scene_work more makes compiler 7.1 keep the field's address and read it twice, as the program
// does; without it the code is another. The prototype has a line without code at this place (713), room for the declaration.
// XBOX 0x0012b190 PC 0x0052b640
int GameObjGetPos(sfObj *obj, float *pos)
{
    GameObjFigureData *fig;
    int ret;

    if (!obj) return 0;
    ret = GameObjGetExistence(obj);
    if (ret) {
        SceneObjWork *s = SCENE_WORK(obj);

        fig = GameObjGetWorkFigure(obj);
        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 1.0f;
    }
    return ret;
}

/* Returns how many objects of that type exist. */
// XBOX 0x0012b1e0 PC 0x0052b680
int GameObjGetTypeN(GameObjType type)
{
    int i;
    int num = 0;
    sfObj *obj;

    for (i = 0; i < sobj_num; i++) {
        obj = sobj_work[i].obj;
        if (obj && GameObjGetType(obj) == type && GameObjGetExistence(obj)) num++;
    }
    return num;
}

/* Returns the num-th existing object of that type, counted from 0, or 0 if there are fewer. */
// XBOX 0x0012b240 PC 0x0052b6e0
sfObj *GameObjGetTypeObj(GameObjType type, int num)
{
    int i;
    int inum = 0;
    sfObj *obj;

    for (i = 0; i < sobj_num; i++) {
        obj = sobj_work[i].obj;
        if (obj && GameObjGetType(obj) == type && GameObjGetExistence(obj)) {
            if (inum == num) return obj;
            inum++;
        }
    }
    return 0;
}

// XBOX 0x0012ad50 PC 0x0052b1f0
int GameObjGetAllN(void)
{
    int i;
    int num = 0;
    sfObj *obj;

    for (i = 0; i < sobj_num; i++) {
        obj = sobj_work[i].obj;
        if (obj && GameObjGetExistence(obj)) num++;
    }
    return num;
}

/* A figure (GAME_OBJ_TYPE_FIGURE) without functions of its own: a model that only stands there, with its shape to bump into. dmy[8] of its data is an
   event flag that must be set for it to be there, dmy[9] one that must not (0: none); both are only asked here, when the scene is made. */
// XBOX 0x0012b2a0 PC 0x0052b740
void GameObjDontMoveConstruct(sfObj *obj)
{
    sgVec4 vec;
    sgVec4 quat;
    GameObjFigureData *ow = GameObjGetWorkFigure(obj);
    GameObjDontMoveWork *w;
    void *tex;

    if (ow->dmy[OBJ_DMY_FLAG_CHECK].si && !EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_CHECK].si)) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    if (ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si && EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si)) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(GameObjDontMoveWork));
    w = (GameObjDontMoveWork *)obj->work_pt0;
    tex = sfFileArcGetAddress(ow->id2);
    sfCharacterConstruct(&w->chr, sfFileArcGetAddress(ow->id1), tex);
    vec[0] = ow->x;
    vec[1] = ow->y;
    vec[2] = ow->z;
    vec[3] = 0.0f;
    sgQuatFromAxisAngle(quat, sg_vector_unit_y, ow->rot);
    sfCharacterSetRot(&w->chr, quat);
    sfCharacterSetTrans(&w->chr, vec);
    sfCldObjectConstruct(&w->cld_obj);
    sfCharacterCldObjectCreate(&w->chr, &w->cld_obj);
    sfCldEntryObject(&w->cld_obj);
}

// XBOX 0x00172250 PC 0x00401000
void GameObjDontMove(sfObj *obj) {}

// XBOX 0x0012b3e0 PC 0x0052b880
void GameObjDontMoveRender(sfObj *obj)
{
    GameObjFigureData *ow = GameObjGetWorkFigure(obj);           /* never read */
    sfCharacterDraw(&((GameObjDontMoveWork *)obj->work_pt0)->chr);
}

// XBOX 0x0012b400 PC 0x0052b8a0
void GameObjDontMoveDestruct(sfObj *obj)
{
    GameObjFigureData *ow = GameObjGetWorkFigure(obj);           /* never read */
    GameObjDontMoveWork *w = (GameObjDontMoveWork *)obj->work_pt0;
    sfCldRemoveObject(&w->cld_obj);
    sfCldObjectDestruct(&w->cld_obj);
    sfCharacterDestruct(&w->chr);
}

// XBOX 0x0012ad90 PC 0x0052b230
GameObjType GameObjGetType(sfObj *obj)
{
    SceneObjWork *s;
    if (!obj) return GAME_OBJ_TYPE_NONE;
    s = SCENE_WORK(obj);
    if (!s) return GAME_OBJ_TYPE_NONE;
    return s->type;
}

// XBOX 0x0012adb0 PC 0x0052b250
int GameObjGetID(sfObj *obj)
{
    SceneObjWork *s = SCENE_WORK(obj);
    if (s) return s->scene_id;
    return 0;
}

/* id: 0, or made by GameObjSetMakeID (game_objset.c) */
// XBOX 0x0012add0 PC 0x0052b270
void GameObjSet_SetTableID(sfObj *obj, unsigned int id)
{
    SceneObjWork *s = SCENE_WORK(obj);
    if (s) s->idata[0].ui = id;
}

/* The data an object was placed with, one function for each type of object. Only ...EHit asks whether there is any. Nobody calls ...Common
   and ...TEvent. */
sfWork *GameObjGetWorkCommon(sfObj *obj) { return SCENE_WORK(obj)->idata; }
GameObjPlayerData *GameObjGetWorkPlayer(sfObj *obj) { return (GameObjPlayerData *)SCENE_WORK(obj)->idata; }
// XBOX 0x0012ae10 PC 0x0052b290
GameObjEnemyData *GameObjGetWorkEnemy(sfObj *obj) { return (GameObjEnemyData *)SCENE_WORK(obj)->idata; }
GameObjSearchData *GameObjGetWorkSearch(sfObj *obj) { return (GameObjSearchData *)SCENE_WORK(obj)->idata; }
GameObjFigureData *GameObjGetWorkFigure(sfObj *obj) { return (GameObjFigureData *)SCENE_WORK(obj)->idata; }
GameObjTEventData *GameObjGetWorkTEvent(sfObj *obj) { return (GameObjTEventData *)SCENE_WORK(obj)->idata; }

// XBOX 0x0012adf0 PC 0x0052b2a0
GameObjEventData *GameObjGetWorkEHit(sfObj *obj)
{
    SceneObjWork *s = SCENE_WORK(obj);
    if (!s) return 0;
    return (GameObjEventData *)s->idata;
}

GameObjEventData *GameObjGetWorkEvent(sfObj *obj) { return (GameObjEventData *)SCENE_WORK(obj)->idata; }
GameObjEventData *GameObjGetWorkEvCamera(sfObj *obj) { return (GameObjEventData *)SCENE_WORK(obj)->idata; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
