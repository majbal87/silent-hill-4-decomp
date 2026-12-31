/* sh4/game/objs/game_objset.c: makes the objects of a scene (Henry, enemies, items, places where an event waits, fixed cameras) from the lists in
   scene_obj_data*.c. The words of the lists are explained in scene_obj_data.h.

   When a stage begins, GameObjSetInit looks up where each scene begins in the stage's list. When a scene begins, GameObjSetScene reads its entries:
   set_sdata puts one after the other into tmp_data, and once the next object begins, GameObjSetCreate1 makes the one that is complete.
   GameObjAdd makes a single object that is in no list; the caller fills in its data: an event that starts (event_obj.c), an item that is put
   somewhere (game_get_item.c).

   Each object of a list has a number, its table id: which half of the game, stage, scene, and its place among the objects of the scene. en_manage.c
   remembers by it what has become of an enemy. */
#include "game_event.h"         /* before gamemain.h, which leaves its types out then */
#include "gamemain.h"
#include <stdio.h>
#include <string.h>

/* A save point that is in no list. Nothing uses it, and no function knows its hit type, 8. */
static GameObjSetData save_point_data = {
    GAME_OBJ_TYPE_EVHIT, EventHitExec, EventHitConstruct, EventHitDestruct, EventHitDraw, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0,
    { 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (int)&ev_save_point }
};

/* The list of each stage (GAME_STAGE_...), for the first half of the game and for the second. A stage without a second list has the
   same one in both. In scene_obj_data*.c each entry is a variable of its own; here a list is read as a row of words. */
extern unsigned int scene_obj_data_start[], scene_obj_data_3ldk_start[], scene_obj_data_3ldk_l_start[], scene_obj_data_subway_start[],
                    scene_obj_data_subway_l_start[], scene_obj_data_forest_start[], scene_obj_data_forest_l_start[], scene_obj_data_water_start[],
                    scene_obj_data_water_l_start[], scene_obj_data_building_start[], scene_obj_data_building_l_start[],
                    scene_obj_data_home_start[], scene_obj_data_hospital_start[], scene_obj_data_pasthome_start[],
                    scene_obj_data_laststage_start[], scene_obj_data_tunnel_start[], scene_obj_data_spiral_start[];
unsigned int *obj_datas[GAME_STAGE_MAX] = {
    scene_obj_data_start, scene_obj_data_3ldk_start, scene_obj_data_subway_start, scene_obj_data_forest_start, scene_obj_data_water_start,
    scene_obj_data_building_start, scene_obj_data_home_start, scene_obj_data_hospital_start, scene_obj_data_pasthome_start,
    scene_obj_data_laststage_start, scene_obj_data_tunnel_start, scene_obj_data_spiral_start, scene_obj_data_start
};
unsigned int *obj_datas_l[GAME_STAGE_MAX] = {
    scene_obj_data_start, scene_obj_data_3ldk_l_start, scene_obj_data_subway_l_start, scene_obj_data_forest_l_start, scene_obj_data_water_l_start,
    scene_obj_data_building_l_start, scene_obj_data_home_start, scene_obj_data_hospital_start, scene_obj_data_pasthome_start,
    scene_obj_data_laststage_start, scene_obj_data_tunnel_start, scene_obj_data_spiral_start, scene_obj_data_start
};

#define SCENE_ADDR_MAX 256

static GameObjSetData tmp_data;                         /* the object being read */
static unsigned int *scene_addr_tbl[SCENE_ADDR_MAX];    /* the first entry of each scene of the stage; 0: there is no such scene */
static int set_count;                                   /* objects of this scene so far, for the table id */
static unsigned short tmp_kind = 0;                     /* KIND(n) of the object being read, for sfObj.kind */
static GameObjSetData def_data = { 0 };                 /* an empty tmp_data */

static sfObj *GameObjSetCreate1(GameObjSetData *data, int scene, unsigned int set_id);

/* ---------------------------------------------------------------- reading a list */

/* The stage begins: forgets all objects and looks up the scenes of its list. */
// PC 0x0052c4c0
void GameObjSetInit(int stage)
{
    int i;
    unsigned int *d;

    GameObjInit();
    for (i = 0; i < SCENE_ADDR_MAX; i++) scene_addr_tbl[i] = 0;

    if (StageInfoIsLatterHalf()) d = obj_datas_l[stage];
    else d = obj_datas[stage];
    while (*d != OBJSET_END) {
        if ((*d & 0xffff) == OBJSET_SCENE) scene_addr_tbl[d[1]] = d + 2;        /* d[1]: the scene's number */
        d += (*d >> 16 & 0xffff) + 1;
    }
}

static __inline void clear_sdata(void)
{
    memcpy(&tmp_data, &def_data, sizeof(tmp_data));
    tmp_kind = 0;
}

/* Puts one entry of a list into tmp_data. type: OBJSET_..., d: its data. Entries that are not for an object (OBJSET_SCENE) do nothing.

   Here one can read what the words id1 to id4 and dmy[] of an object mean. The same word is used for different things by different types of object:
   dmy[2] to [4] are the size of a place, the door of a place, or the point Henry is to look at. The structures GameObjEnemyData, GameObjSearchData
   and so on (game_objs.h) are the same words under other names. */
// PC 0x0052c530
static void set_sdata(int type, unsigned int *d)
{
    float *f = (float *)d;
    EnemyKindTable *t;

    switch (type) {
    case OBJSET_TYPE:                           /* these types have usual functions; entries that follow can put others in their place */
        tmp_data.type = *d;
        if (*d == GAME_OBJ_TYPE_FIGURE) {
            tmp_data.func = GameObjDontMove;
            tmp_data.cnst = GameObjDontMoveConstruct;
            tmp_data.dest = GameObjDontMoveDestruct;
            tmp_data.rend = GameObjDontMoveRender;
        } else if (*d == GAME_OBJ_TYPE_EVHIT || *d == GAME_OBJ_TYPE_TEXTEVENT || *d == GAME_OBJ_TYPE_MEMOITEM || *d == GAME_OBJ_TYPE_ITEM) {
            tmp_data.func = EventHitExec;
            tmp_data.cnst = EventHitConstruct;
            tmp_data.dest = EventHitDestruct;
            tmp_data.rend = EventHitDraw;
        } else if (*d == GAME_OBJ_TYPE_EVCAMERA) {
            tmp_data.func = EventCameraExec;
            tmp_data.cnst = EventCameraConstruct;
            tmp_data.dest = EventCameraDestruct;
            tmp_data.rend = EventCameraDraw;
        }
        break;

    /* its functions */
    case OBJSET_FUNC: tmp_data.func = (void (*)(sfObj *))*d; break;
    case OBJSET_CNST: tmp_data.cnst = (void (*)(sfObj *))*d; break;
    case OBJSET_DEST: tmp_data.dest = (void (*)(sfObj *))*d; break;
    case OBJSET_REND: tmp_data.rend = (void (*)(sfObj *))*d; break;
    case OBJSET_FUNCS: memcpy(&tmp_data.func, (void *)*d, 16); break;
    case OBJSET_ENEMY_KIND:
        t = EnemyKindTableGetAddress(*d);
        if (t) {
            tmp_data.func = t->func;
            tmp_data.cnst = t->cnst;
            tmp_data.dest = t->dest;
            tmp_data.rend = t->rend;
        }
        break;

    /* where it is, its files or numbers */
    case OBJSET_POS: memcpy(&tmp_data.x, d, 12); break;
    case OBJSET_ROT: tmp_data.rot = *f; break;
    case OBJSET_ID1234: memcpy(&tmp_data.id1, d, 16); break;
    case OBJSET_INI: case OBJSET_MODEL: tmp_data.id1 = *d; break;
    case OBJSET_DIF: case OBJSET_TEX: tmp_data.id2 = *d; break;
    case OBJSET_ITEM: tmp_data.id3 = *d; break;
    case OBJSET_LEVEL: tmp_data.id4 = *d; break;

    /* the place where the player can use it: see ObjHitSetData */
    case OBJSET_DMY0: tmp_data.dmy[0].si = *d; break;
    case OBJSET_HIT_TYPE: tmp_data.dmy[OBJ_DMY_HIT_TYPE].si = *d; break;
    case OBJSET_HIT_CYLINDER: memcpy(&tmp_data.dmy[OBJ_DMY_HIT_SIZE], d, 8); break;
    case OBJSET_HIT_CUBE: memcpy(&tmp_data.dmy[OBJ_DMY_HIT_SIZE], d, 12); break;
    case OBJSET_HIT_SPHERE: tmp_data.dmy[OBJ_DMY_HIT_SIZE].f = *f; break;
    case OBJSET_HIT_DOOR: tmp_data.dmy[OBJ_DMY_HIT_SIZE].si = *d; break;
    case OBJSET_HIT_ROT: tmp_data.dmy[OBJ_DMY_HIT_ROT].f = *f; break;
    case OBJSET_HIT_ATTR: tmp_data.dmy[OBJ_DMY_HIT_ATTR].si = *d; break;

    /* items and events */
    case OBJSET_ITEM_SERIAL: tmp_data.dmy[OBJ_DMY_ITEM_SERIAL].si = *d; break;
    case OBJSET_FLAG_CHECK: tmp_data.dmy[OBJ_DMY_FLAG_CHECK].si = *d; break;
    case OBJSET_FLAG_OFF_CHECK: tmp_data.dmy[OBJ_DMY_FLAG_OFF_CHECK].si = *d; break;
    case OBJSET_HIT_CHECK: tmp_data.dmy[OBJ_DMY_HIT_CHECK].si = *d; break;
    case OBJSET_EVENT: tmp_data.dmy[OBJ_DMY_EVENT].si = *d; break;
    case OBJSET_TRIGGER_ITEM: tmp_data.dmy[OBJ_DMY_TRIGGER_ITEM].si = *d; break;
    case OBJSET_QUAT: memcpy(&tmp_data.dmy[OBJ_DMY_QUAT], d, 16); break;
    case OBJSET_KIND: tmp_kind = *d; break;

    /* a point Henry looks at (OBJ(SEARCH)), and the fixed cameras */
    case OBJSET_LOOK_AT: memcpy(&tmp_data.dmy[OBJ_DMY_LOOK_AT], d, 12); break;
    case OBJSET_CAM_POS: memcpy(&tmp_data.dmy[OBJ_DMY_CAM_POS], d, 12); break;
    case OBJSET_CAM_WATCH: memcpy(&tmp_data.dmy[OBJ_DMY_CAM_LOOK], d, 12); break;
    case OBJSET_CAM_ANG: memcpy(&tmp_data.dmy[OBJ_DMY_CAM_LOOK], d, 8); break;
    case OBJSET_CAM_VIEW_ANGLE: tmp_data.dmy[OBJ_DMY_CAM_VIEW_ANGLE].f = *f; break;
    case OBJSET_CAM_TYPE: tmp_data.id1 = *d; break;
    case OBJSET_CAM_CHECK: tmp_data.dmy[OBJ_DMY_CAM_CHECK].si = *d; break;
    case OBJSET_CAM_WIDTH: tmp_data.dmy[OBJ_DMY_CAM_WIDTH].f = *f; break;

    /* enemies */
    case OBJSET_ID2: tmp_data.id3 = *d; break;
    case OBJSET_SERIAL: tmp_data.id4 = *d; break;
    }
}

/* ---------------------------------------------------------------- the table id */

/* Bit 31: the second half of the game; bits 24 to 28: the stage; 16 to 23: the scene; 0 to 15: the object's place in it, from 0 on. An object that is
   in no list has 0. EnemyMakeNewObj gives a small number (EnemyManageGetNewID) or keeps the id of the enemy that it makes again. */

static __inline void GameObjSetMakeIDSceneInit(void) { set_count = 0; }

static __inline unsigned int GameObjSetMakeID(int latter, int stage, int scene)
{
    unsigned int set_id = (stage << 8 | scene) << 16 | set_count;

    if (latter) set_id |= 0x80000000;
    set_count++;
    return set_id;
}

// PC 0x0052c8c0
int GameObjSetTableID_GetStage(unsigned int id) { return id >> 24 & 0x1f; }
static __inline int GameObjSetTableID_GetScene(unsigned int id) { return id >> 16 & 0xff; }
static __inline int GameObjSetTableID_GetIndex(unsigned int id) { return id & 0xff; }     /* only the lower half of it */

/* Returns 1 if the id is that of an object of a list. The last question is never true. */
// PC 0x0052c8d0
int GameObjSetTableID_IsValid(unsigned int id)
{
    if (GameObjSetTableID_GetStage(id) <= 0) return 0;
    if (GameObjSetTableID_GetScene(id) <= 0) return 0;
    if (GameObjSetTableID_GetIndex(id) < 0) return 0;
    return 1;
}

/* ---------------------------------------------------------------- making the objects */

/* Makes all objects of a scene of the current stage. */
// PC 0x0052ca00
void GameObjSetScene(int scene)
{
    unsigned int *d;
    int words;
    unsigned int set_id;

    EnemySceneInit();
    GameObjClearControl();
    d = scene_addr_tbl[scene];
    if (!d) {
        printf("Error!: Can't find scene data. (%d)\n", scene);
        return;
    }

    GameObjSetMakeIDSceneInit();
    for (;;) {
        words = (*d >> 16 & 0xffff) + 1;
        set_sdata(*d & 0xffff, d + 1);
        d += words;

        /* An object ends where the next one or the next scene begins, or where the list ends. All three branches make it in the same way. */
        if (*d == OBJSET_END) {
            set_id = GameObjSetMakeID(StageInfoIsLatterHalf(), gamew.stage, scene);
            GameObjSetCreate1(&tmp_data, scene, set_id);
            clear_sdata();
            break;
        }
        if ((*d & 0xffff) == OBJSET_SCENE) {
            set_id = GameObjSetMakeID(StageInfoIsLatterHalf(), gamew.stage, scene);
            GameObjSetCreate1(&tmp_data, scene, set_id);
            clear_sdata();
            break;
        }
        if ((*d & 0xffff) == OBJSET_TYPE) {
            set_id = GameObjSetMakeID(StageInfoIsLatterHalf(), gamew.stage, scene);
            GameObjSetCreate1(&tmp_data, scene, set_id);
            clear_sdata();
        }
    }
    EnemySceneSet();
}

/* Makes the enemies of another scene beside the objects of this one: for Henry's look through the peephole of a prison cell (ev_water0_etc.c). They
   get the status ENEMY_STATUS_EVENT_1 (the twins, for example, then only stand there) and no table id. */
// PC 0x0052cb60
void GameObjSetSceneOnlyEnemy(int scene)
{
    unsigned int *d;
    int words;

    EnemyManageSetAdditionalSceneNumber(scene);
    d = scene_addr_tbl[scene];
    if (!d) {
        printf("Error!: Can't find scene data. (%d)\n", scene);
        return;
    }

    clear_sdata();
    for (;;) {
        words = (*d >> 16 & 0xffff) + 1;
        set_sdata(*d & 0xffff, d + 1);
        d += words;
        if (*d != OBJSET_END && (*d & 0xffff) != OBJSET_SCENE && (*d & 0xffff) != OBJSET_TYPE) continue;        /* the object goes on */

        if (tmp_data.type == GAME_OBJ_TYPE_ENEMY) {
            tmp_data.id1 |= ENEMY_STATUS_EVENT_1;               /* GameObjEnemyData.ini */
            GameObjAdd(&tmp_data, scene);
        }
        clear_sdata();
        if ((*d & 0xffff) != OBJSET_TYPE) break;
    }
}

/* Makes an object from data and calls its constructor. Returns 0 if there is no room for it. The constructor may have removed the object again
   (GameObjDontMoveConstruct does, if an event flag says so); it is returned all the same. scene is not used. MATCH: static */
// PC 0x0052c900
static sfObj *GameObjSetCreate1(GameObjSetData *data, int scene, unsigned int set_id)
{
    sfObj *obj;
    sfWork *idata;

    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, data->func);
    if (!GameObjConstruct(obj, data->type)) {
        sfObjDestruct(obj);
        return 0;
    }

    GameObjSet_SetTableID(obj, set_id);
    GameObjSetConstructor(obj, data->cnst);
    GameObjSetDestructor(obj, data->dest);
    GameObjSetRenderFunc(obj, data->rend);
    GameObjGetAllN();                           /* the result is not used */
    idata = (sfWork *)GameObjGetWorkEnemy(obj);
    memcpy(&idata[1], &data->x, 31 * sizeof(sfWork));           /* from x to dmy[22]; idata[0] is the table id */

    /* only these have a place for the player and a kind. The candles of the lists (OBJ(EFFECT)) are given a KIND too, but it is lost here */
    switch (data->type) {
    case GAME_OBJ_TYPE_FIGURE:
    case GAME_OBJ_TYPE_ITEM:
    case GAME_OBJ_TYPE_SEARCH:
    case GAME_OBJ_TYPE_TEXTEVENT:
    case GAME_OBJ_TYPE_MEMOITEM:
    case GAME_OBJ_TYPE_EVHIT:
    case GAME_OBJ_TYPE_EVENT:
    case GAME_OBJ_TYPE_EVCAMERA:
        obj->kind = tmp_kind;
        ObjHitSetData(obj);
        break;
    }

    GameObjExecuteConstructor(obj);
    return obj;
}

/* Makes an object that is in no list: its table id is 0. */
// PC 0x0052c9e0
sfObj *GameObjAdd(GameObjSetData *data, int scene) { return GameObjSetCreate1(data, scene, 0); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
