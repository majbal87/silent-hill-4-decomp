/* sh4/game/objs: the game's side of an object: what kind of thing it is, its place, how it is drawn, and the data it was placed with. An object itself
   is an sfObj (sys_apps.h), which runs a function every frame; a SceneObjWork beside it holds the rest (SCENE_WORK).
   Goes with it: scene_obj_data.h, the words of the scenes' lists; game_event.h for places where an event waits; enemy.h.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef GAME_OBJS_H
#define GAME_OBJS_H
#include "sys_apps.h"
#include "event_flag.h"
#include "sg_math.h"
#include "sg_bone.h"
#include "sg_anime.h"
#include "sg_renderer.h"        /* sgTEModel, sgSVModel */
#include "sg_intersect.h"       /* sgQTObject */
#include "sf_collision.h"       /* sfCldObject, sfCldPart */
#include "sf_geometry.h"        /* sfCharacter */

/* ---------------------------------------------------------------- game_obj.c */

typedef enum {
    GAME_OBJ_TYPE_NONE,
    GAME_OBJ_TYPE_PLAYER,
    GAME_OBJ_TYPE_ENEMY,
    GAME_OBJ_TYPE_FIGURE,
    GAME_OBJ_TYPE_ITEM,
    GAME_OBJ_TYPE_SEARCH,
    GAME_OBJ_TYPE_EFFECT,
    GAME_OBJ_TYPE_TEXTEVENT,
    GAME_OBJ_TYPE_MEMOITEM,
    GAME_OBJ_TYPE_EVHIT,
    GAME_OBJ_TYPE_EVENT,
    GAME_OBJ_TYPE_EVCAMERA,
    GAME_OBJ_TYPE_FOG,                          /* not in the prototype. The textured fog and effects drawn with it, last of all */
    GAME_OBJ_TYPE_LAST
} GameObjType;

/* An object's thread is one bit: which group of objects runs together (GamePlayObjsExecute and its neighbors in game.c). Drawing only tells
   GAME_THREAD_DEMO from the rest. */
enum {
    GAME_THREAD_ETC = 2,                        /* the usual one */
    GAME_THREAD_4 = 4,                          /* run first */
    GAME_THREAD_PLAYER = 8,
    GAME_THREAD_ENEMY = 0x10,
    GAME_THREAD_DEMO = 0x20,                    /* objects of a demo: run and drawn only while it plays */
    GAME_THREAD_ALWAYS = 0x40                   /* run even while the game is paused */
};

/* when an object is drawn (SceneObjWork.rend_order); PC only */
enum {
    GAME_REND_NORMAL,
    GAME_REND_FIRST,                            /* before the others */
    GAME_REND_AFTER_CHARA,                      /* after the characters */
    GAME_REND_AFTER_SHADOW                      /* after the shadows */
};

typedef struct SceneObjWork {                   /* behind sfObj.scene_work */
    unsigned short scene_id;                    /* 00 its place in sobj_work */
    unsigned short set_id;                      /* 02 not used: the table id is idata[0] */
    unsigned short pad;                         /* 04 */
    unsigned short type;                        /* 06 GameObjType */
    struct SceneObjWork *next;                  /* 08 not used */
    unsigned int flags;                         /* 0c bit 0: it exists (GameObjGetExistence) */
    sfObj *obj;                                 /* 10 0: this place is free */
    sfCharacter *chara;                         /* 14 */
    void (*cnst)(sfObj *);                      /* 18 constructor */
    void (*dest)(sfObj *);                      /* 1c destructor */
    void (*rend)(sfObj *);                      /* 20 draws the object */
    void (*prerend)(sfObj *);                   /* 24 called before its character is drawn */
    void (*postrend)(sfObj *);                  /* 28 and after */
    sfWork idata[32];                           /* 2c what it was placed with: one of the structures below; idata[0] is its table id */
    unsigned short rend_order;                  /* ac GAME_REND_...; not in the prototype */
} SceneObjWork;                                 /* 0xb0 bytes; ac on the PS2 */
#define SCENE_WORK(obj) ((SceneObjWork *)(obj)->scene_work)

#define SCENE_OBJ_MAX 300
/* These two are static in game_obj.c: no other file can use them. sobj_num: places of sobj_work used since the scene began; it does not go down
   when an object is removed */
extern int sobj_num;
extern SceneObjWork sobj_work[SCENE_OBJ_MAX];

/* What an object is placed with, by its type (SceneObjWork.idata). All begin alike. In the lists: scene_obj_data.h; from there set_sdata in
   game_objset.c fills in the words. */
typedef struct {
    int id;                                     /* 00 table id: see game_objset.c */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
} GameObjPlayerData;

typedef struct {
    unsigned int id;                            /* 00 */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
    int ini;                                    /* 14 how it begins: see enemy.h at EnemyFirstStatus */
    int dif;                                    /* 18 */
    unsigned int id2;                           /* 1c GHOST_ID(n), or the id of another object */
    int serial;                                 /* 20 its number in the stage: whether it is dead is remembered by it */
    int eventdata;                              /* 24 */
    sfWork dmy2[7];                             /* 28 */
    int flagcheck;                              /* 44 */
    int flagoffcheck;                           /* 48 */
} GameObjEnemyData;

typedef struct {
    int id;                                     /* 00 */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
    int f1, f2, f3, f4;                         /* 14 */
    sfWork dmy[2];                              /* 24 */
    float vx, vy, vz;                           /* 2c */
    sfWork dmy2[3];                             /* 38 */
    int flagcheck;                              /* 44 */
    int flagoffcheck;                           /* 48 */
} GameObjSearchData;

typedef struct {
    int id;                                     /* 00 */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
    int id1, id2, id3, id4;                     /* 14 a figure's model and texture are id1 and id2 */
    sfWork dmy[10];                             /* 24 */
} GameObjFigureData;

typedef struct {
    int id;                                     /* 00 */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
    int id1, id2, id3, id4;                     /* 14 */
    sfWork dmy[7];                              /* 24 */
} GameObjTEventData;                            /* text events; items and memos have the same shape */

typedef struct {
    int id;                                     /* 00 */
    float x, y, z;                              /* 04 */
    float rot;                                  /* 10 */
    int id1, id2, id3, id4;                     /* 14 */
    sfWork dmy[23];                             /* 24 */
} GameObjEventData;                             /* 0x80 bytes: events, event hits and event cameras */

/* GameObjEventData.dmy as the lists fill it (set_sdata), for items, memos, texts and places; 8 and 9 for figures too. A running event has other
   things in 0 to 2 (GameObjGetWorkEvent) */
#define OBJ_DMY_HIT_TYPE       1                /* OBJ_HIT_... */
#define OBJ_DMY_HIT_SIZE       2                /* up to three numbers, or the number of a door */
#define OBJ_DMY_HIT_ROT        5
#define OBJ_DMY_HIT_ATTR       6                /* OBJ_HIT_ATTR_... */
#define OBJ_DMY_ITEM_SERIAL    7
#define OBJ_DMY_FLAG_CHECK     8                /* the event flag that must be set; 0: none */
#define OBJ_DMY_FLAG_OFF_CHECK 9                /* the one that must not */
#define OBJ_DMY_HIT_CHECK      10               /* a function that is asked too */
#define OBJ_DMY_EVENT          12               /* _EventDriver */
#define OBJ_DMY_TRIGGER_ITEM   13
#define OBJ_DMY_QUAT           14               /* four numbers */
/* a point to look at has it in 2 to 4, and cameras have in place of some of these: */
#define OBJ_DMY_LOOK_AT        2
#define OBJ_DMY_CAM_VIEW_ANGLE 0                /* degrees */
#define OBJ_DMY_CAM_CHECK      7
#define OBJ_DMY_CAM_WIDTH      11
#define OBJ_DMY_CAM_POS        12               /* three numbers */
#define OBJ_DMY_CAM_LOOK       15               /* three numbers, or two angles in degrees */

typedef struct {                                /* behind work_pt0 of an object of GameObjDontMove */
    sfCharacter chr;                            /* 000 */
    sfCldObject cld_obj;                        /* 0f0 */
    sfCldPart cld_part;                         /* 140 not used */
} GameObjDontMoveWork;                          /* 0x200 bytes */

void GameObjInit(void);
void GameObjSetRenderOrder(sfObj *obj, int order);
void GameObjClearControl(void);
int GameObjConstruct(sfObj *obj, GameObjType type);
void GameObjSetConstructor(sfObj *obj, void (*func)(sfObj *));
void GameObjSetDestructor(sfObj *obj, void (*func)(sfObj *));
void GameObjSetRenderFunc(sfObj *obj, void (*func)(sfObj *));
void GameObjSetPreRenderFunc(sfObj *obj, void (*func)(sfObj *));
void GameObjSetPostRenderFunc(sfObj *obj, void (*func)(sfObj *));
void GameObjExecuteConstructor(sfObj *obj);
void GameObjExecuteRenderFunc(sfObj *obj);
void GameObjEntryCharacter(sfObj *obj, sfCharacter *chara);
sfCharacter *GameObjCharacter(sfObj *obj);
void GameObjRender(void);
void GameObjRenderAfterChara(void);
void GameObjRenderAfterShadow(void);
void GameObjEffectRender(void);
void GameObjFogRender(void);
void GameObjRenderDemo(void);
void GameObjEffectRenderDemo(void);
void GameObjRenderCharacters(void);
void GameObjRenderCharactersDemo(void);
void GameObjRenderCharactersShadow(void);
void GameObjRenderCharactersShadowDemo(void);
void GameObjDestruct(sfObj *obj);
void GameObjDestructSpecifiedThread(int thread_no);
void GameObjDestructAll(void);
void GameObjSetExistence(sfObj *obj);
void GameObjRemoveExistence(sfObj *obj);
int GameObjGetExistence(sfObj *obj);
int GameObjGetPos(sfObj *obj, float *pos);
int GameObjGetTypeN(GameObjType type);
sfObj *GameObjGetTypeObj(GameObjType type, int num);
int GameObjGetAllN(void);
void GameObjDontMoveConstruct(sfObj *obj);
void GameObjDontMove(sfObj *obj);
void GameObjDontMoveRender(sfObj *obj);
void GameObjDontMoveDestruct(sfObj *obj);
GameObjType GameObjGetType(sfObj *obj);
int GameObjGetID(sfObj *obj);
void GameObjSet_SetTableID(sfObj *obj, unsigned int id);
GameObjPlayerData *GameObjGetWorkPlayer(sfObj *obj);
GameObjEnemyData *GameObjGetWorkEnemy(sfObj *obj);
GameObjSearchData *GameObjGetWorkSearch(sfObj *obj);
GameObjFigureData *GameObjGetWorkFigure(sfObj *obj);
GameObjEventData *GameObjGetWorkEHit(sfObj *obj);
GameObjEventData *GameObjGetWorkEvent(sfObj *obj);              /* dmy[0]: _EventDriver, dmy[1]: _EventHitWork, dmy[2]: GameObjType */
GameObjEventData *GameObjGetWorkEvCamera(sfObj *obj);

/* ---------------------------------------------------------------- game_objset.c: the objects of a scene, made from a table */

/* A stage's table is a row of entries: a word with the entry's kind (lower half) and its number of data words (upper half), then the data.
   OBJSET_SCENE begins a scene, OBJSET_TYPE an object; the entries after it fill in the object. The numbers are the data's; named after what
   reads each word. The tables are scene_obj_data*.c, and scene_obj_data.h explains the words. */
enum {
    OBJSET_SCENE, OBJSET_TYPE, OBJSET_FUNC, OBJSET_CNST, OBJSET_DEST, OBJSET_REND,
    OBJSET_FUNCS,                               /* 6 a table of the four functions; in no table */
    OBJSET_ENEMY_KIND, OBJSET_POS, OBJSET_ROT,
    OBJSET_ID1234,                              /* 10 in no table */
    OBJSET_INI, OBJSET_DIF, OBJSET_MODEL, OBJSET_TEX, OBJSET_ITEM, OBJSET_LEVEL,
    OBJSET_DMY0,                                /* 17 in no table */
    OBJSET_HIT_TYPE, OBJSET_HIT_ATTR,
    OBJSET_HIT_CYLINDER, OBJSET_HIT_CUBE,       /* 20 */
    OBJSET_HIT_ROT,
    OBJSET_HIT_SPHERE,                          /* 23 in no table */
    OBJSET_EVENT, OBJSET_FLAG_CHECK, OBJSET_KIND, OBJSET_ITEM_SERIAL, OBJSET_TRIGGER_ITEM, OBJSET_QUAT,
    OBJSET_HIT_DOOR, OBJSET_HIT_CHECK,          /* 30 */
    OBJSET_CAM_POS, OBJSET_CAM_WATCH, OBJSET_CAM_ANG, OBJSET_CAM_VIEW_ANGLE, OBJSET_CAM_TYPE, OBJSET_CAM_CHECK,
    OBJSET_FLAG_OFF_CHECK, OBJSET_LOOK_AT,
    OBJSET_CAM_WIDTH, OBJSET_ID2, OBJSET_SERIAL /* 40 */
};
#define OBJSET_END 0xf0f0f0f0

typedef struct {                                /* an object to be made */
    int type;                                   /* 00 GameObjType */
    void (*func)(sfObj *);                      /* 04 */
    void (*cnst)(sfObj *);                      /* 08 */
    void (*dest)(sfObj *);                      /* 0c */
    void (*rend)(sfObj *);                      /* 10 */
    float x, y, z;                              /* 14 from here on it is SceneObjWork.idata from its second word */
    float rot;                                  /* 20 */
    int id1, id2, id3, id4;                     /* 24 */
    sfWork dmy[24];                             /* 34 */
} GameObjSetData;                               /* 0x94 bytes */

/* An object's table id says where it came from. 0 or a small number: from no list (EnemyManageGetNewID gives the numbers); else bit 31: the second half
   of the game, 24-28: stage, 16-23: scene, 0-15: its place there */
void GameObjSetInit(int stage);
int GameObjSetTableID_GetStage(unsigned int id);
int GameObjSetTableID_IsValid(unsigned int id);
void GameObjSetScene(int scene);
void GameObjSetSceneOnlyEnemy(int scene);
sfObj *GameObjAdd(GameObjSetData *data, int scene);

/* ---------------------------------------------------------------- game_objhit.c: is the player where an object can be used? */

typedef struct { float r, h; } _ObjHitCylinder;
typedef struct { float w, h, d; } _ObjHitCube;
typedef struct { float r; } _ObjHitSphere;
typedef struct { int num; } _ObjHitDoor;
typedef struct {                                /* behind sfObj.objhit_work */
    sgVec4 pos;                                 /* 00 the middle of the foot; a height of 400 is taken for the player */
    int type;                                   /* 10 OBJ_HIT_... */
    unsigned int attr;                          /* 14 OBJ_HIT_ATTR_... */
    float rot;                                  /* 18 where the object faces */
    int (*check_func)(void *);                  /* 1c asked too, by ObjHitCheckFunc; void * in the prototype */
    union {
        _ObjHitCylinder cl;
        _ObjHitCube cb;
        _ObjHitSphere sp;
        _ObjHitDoor dr;
    } u;                                        /* 20 nameless in the prototype */
} _ObjHitData;                                  /* 0x30 bytes */

enum {                                          /* named after the functions that check them */
    OBJ_HIT_NONE,
    OBJ_HIT_CYLINDER,
    OBJ_HIT_CUBE,
    OBJ_HIT_SPHERE,
    OBJ_HIT_FOCUS,                              /* the thing the camera of the flat looks at */
    OBJ_HIT_ALWAYS,
    OBJ_HIT_DOOR,                               /* the door the player stands at and looks at (gamew.player_touch_door_no) */
    OBJ_HIT_NEAR_CENTER                         /* near the middle of the picture, in the flat */
};
enum {
    OBJ_HIT_ATTR_RANGE = 1,                     /* the player must be turned toward the place (cylinder, cube, sphere) */
    OBJ_HIT_ATTR_FRONT = 2,                     /* he must look against its rot (cylinder, cube, sphere), or stand on the side it faces (focus,
                                                   near center). A door does not ask for it */
    OBJ_HIT_ATTR_BUTTON = 4,                    /* the button must be pressed, while the player can act */
    OBJ_HIT_ATTR_ITEM_SIZE = 8,                 /* the size is the usual one of an item, not the object's own */
    OBJ_HIT_ATTR_NOT = 0x10                     /* the answer is turned round */
};
int ObjHitPlayerHitCheckHitdt(_ObjHitData *hitdt);
int ObjHitPlayerHitCheckDefault(sfObj *obj);
int ObjHitCheckFunc(sfObj *obj);
int ObjHitCheckFrontFocus(sfObj *obj, float range);
void ObjHitSetData(sfObj *obj);
int ObjHitType(sfObj *obj);
unsigned int ObjHitAttr(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
