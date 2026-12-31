/* The words for the lists of sh4/game/objs/scene_obj_data*.c: every object of every scene, its place and what it does. game_objset.c reads the
   lists at run time as rows of 32-bit words: a word with the entry's kind (lower half) and its number of data words (upper half), then the data;
   what each kind does is in set_sdata there. All names of the entries are ours.
   In the prototype these files were assembler, not C (their names carry no types, and no debug data mentions the files), and so they were on the PC:
   in every file with two lists the second begins right behind the first, also at an address that is no multiple of 8, where this compiler never puts
   an array or a structure of this size; and the files lack the three numbers of sh4.h. As C, a list is therefore written the way an assembler has
   it: each entry is a small variable of its own, and they stand in memory in the order written. (The compiler keeps every variable that has a value.)
   A variable's name is the entry's kind and its line, so one line can hold several entries, but not two of the same kind.

   LIST(name, n) begins a list with its scene n (LIST_FIRST: the file's first list), LIST_END ends it.
   SCENE(n) begins a scene, OBJ(type) an object (GAME_OBJ_TYPE_...); what follows on the same and the next lines belongs to it.
   For all objects:
     FUNCS(func, construct, destruct, draw)   or one by one: FUNC(f) CNST(f) DEST(f) REND(f); two rows of four have names: PLAYER_FUNCS,
                                              EVENT_HIT_FUNCS. The latter give what game_objset.c gives such an object anyway
     POS(x, y, z)  ROT(angle)                 the place, and the turn around the upright axis in radians
     KIND(n)                                  sfObj.kind, for functions that serve several objects (not for PLAYER, ENEMY, EFFECT: there it is lost)
     IF_FLAG(n)  IF_NOT_FLAG(n)               only when this event flag is set, or is not (event_flag.h has names for many)
   Enemies:
     ENEMY(kind)                              ENEMY_KIND_...; gives the four functions as well. The files of that enemy must stand in the scene's list
                                              in gamemain/scene_file
     INI(n)  DIF(n)                           GameObjEnemyData.ini: how it begins (enemy.h), a sum of TYPE(n), TYPE2(n), an ENEMY_PLACE_... and an
                                              ENEMY_STATUS_...; what is 0 is left out, so INI(0) is type 0 in the usual state. The two types differ from
                                              kind to kind; those that have names are in the enemy's own header. As numbers stand: TYPE2 of HIL and CELL,
                                              the area it keeps to (en_hil.c, en_cell.c); TYPE2 of JINMEN, the golf club it has (JIN_CLUB_... in
                                              en_jinmen.c); TYPE of MM, which of the worms of its scene; TYPE(6) of KILLER, his real body. .dif: the
                                              levels of the game it is there, a bit for each (1 << ACTION_LEVEL_...); always 0x1f, all of them
     ID2(n)  SERIAL(n)                        .id2: GHOST_ID(n), or an object of a list: OBJ_ID, OBJ_ID_L; .serial: its number in the stage
   What the player can use, take or read (event_hit.c):
     EVENT(driver)                            what happens
     HIT(type)  HIT_ATTR(...)  HIT_ROT(a)     where and how the player must stand: OBJ_HIT_..., OBJ_HIT_ATTR_... (game_objhit.c)
     CYLINDER(r, h)  CUBE(w, h, d)  DOOR(n)   the size of the place, or the number of the door
     HIT_CHECK(func)                          asked too
     ITEM(item)  ITEM_SERIAL(n)               the item, and its number among those of the scene
     TRIGGER_ITEM(item)                       the item the player must use here
     LEVEL(LEVELS_...)                        the levels of the game it is there. Without it: all. As bits: 1, 2 or 3 easy, 4 normal, 8 hard, 7 easy
                                              and normal, 15 all; no other sums
     MODEL(file)  TEX(file)                   other files than the item's own (OBJ_FILE); -1: nothing to see
     QUAT(x, y, z, w)                         how the item lies
   Points Henry looks at: PRIORITY(n), LOOK_AT(x, y, z): another place than its own.
   Cameras (event_camera.c): CAM_TYPE(EVCAM_TYPE_...), CAM_POS(x, y, z), then CAM_ANG(x, y) in degrees or CAM_WATCH(x, y, z),
     CAM_VIEW_ANGLE(degrees), CAM_CHECK(func), CAM_WIDTH(w): for one who is inside, the place reaches 2 * w further on every side (without it 0.8 m).

   Lines may be added and taken away. An object's place in its scene counts, though: it is part of its table id, by which en_manage.c and
   ID2(OBJ_ID(...)) know an enemy. */
#ifndef SCENE_OBJ_DATA_H
#define SCENE_OBJ_DATA_H
#include "game_event.h"
#include "enemy.h"
/* the names of the enemies' types */
#include "en_buzz.h"
#include "en_cell.h"
#include "en_flames.h"
#include "en_hil.h"
#include "en_hyena.h"
#include "en_jinmen.h"
#include "en_kabe.h"
#include "en_killer.h"
#include "en_mm.h"
#include "en_multi.h"
#include "en_mush.h"
#include "en_pickgirl.h"
#include "en_twins.h"
#include "en_wheel.h"

typedef struct { unsigned int head; int v; } ObjsetInt;
typedef struct { unsigned int head; float v; } ObjsetFloat;
typedef struct { unsigned int head; float v[2]; } ObjsetFloat2;
typedef struct { unsigned int head; float v[3]; } ObjsetFloat3;
typedef struct { unsigned int head; float v[4]; } ObjsetFloat4;
typedef struct { unsigned int head; void (*v)(sfObj *); } ObjsetFunc;
typedef struct { unsigned int head; void *v; } ObjsetPtr;

enum { EVCAM_TYPE_ANG, EVCAM_TYPE_WATCHPOS };           /* the same as in event_camera.c */
#define GHOST_ID(n) (0xffff0000 | (n))                  /* see EnemyManageIsGhostID */
#define OBJ_ID(stage, scene, n) ((stage) << 24 | (scene) << 16 | (n))           /* object n of a scene, as GameObjSetMakeID numbers them */
#define OBJ_ID_L(stage, scene, n) (0x80000000 | OBJ_ID(stage, scene, n))        /* the same in the second half of the game */
#define OBJ_FILE(archive, n) ARC(archive, n)            /* file n of an archive, for sfFileArcGetAddress: the same as ARC (sys_storage_files.h) */
#define TYPE(n) ((n) << 8)                              /* the two types in INI: EnemyObjType, EnemyObjType2 */
#define TYPE2(n) ((n) << 12)
#define LEVELS_EASY   3                                 /* 1 << ACTION_LEVEL_..., for every level of the game that counts as easy */
#define LEVELS_NORMAL 4
#define LEVELS_HARD   8
#define LEVELS_ALL    15
/* the bits of HIT_ATTR under short names */
#define RANGE OBJ_HIT_ATTR_RANGE
#define FRONT OBJ_HIT_ATTR_FRONT
#define BUTTON OBJ_HIT_ATTR_BUTTON
#define ITEM_SIZE OBJ_HIT_ATTR_ITEM_SIZE
#define NOT_HIT OBJ_HIT_ATTR_NOT

#ifdef __clang__        /* clang leaves out a static variable that nothing names, so nearly the whole lists, unless it is marked like this */
#define OBJSET_NAME2(kind, line) __attribute__((used)) kind##_##line
#else
#define OBJSET_NAME2(kind, line) kind##_##line
#endif
#define OBJSET_NAME(kind, line) OBJSET_NAME2(kind, line)

#define OBJSET_ENTRY(type, kind, words, v) static type OBJSET_NAME(kind, __LINE__) = { OBJSET_##kind | (words) << 16, v };
#define OBJSET_ENTRY2(type, kind, words, a, b) static type OBJSET_NAME(kind, __LINE__) = { OBJSET_##kind | (words) << 16, { a, b } };
#define OBJSET_ENTRY3(type, kind, words, a, b, c) static type OBJSET_NAME(kind, __LINE__) = { OBJSET_##kind | (words) << 16, { a, b, c } };
#define OBJSET_ENTRY4(type, kind, words, a, b, c, d) static type OBJSET_NAME(kind, __LINE__) = { OBJSET_##kind | (words) << 16, { a, b, c, d } };

#define LIST(name, n) ObjsetInt name = { OBJSET_SCENE | 1 << 16, n };
#define LIST_FIRST(name, n) __declspec(align(16)) LIST(name, n)
#define LIST_END static unsigned int OBJSET_NAME(END, __LINE__) = OBJSET_END;
#define SCENE(n) OBJSET_ENTRY(ObjsetInt, SCENE, 1, n)
#define OBJ(type) OBJSET_ENTRY(ObjsetInt, TYPE, 1, GAME_OBJ_TYPE_##type)
#define FUNC(f) OBJSET_ENTRY(ObjsetFunc, FUNC, 1, f)
#define CNST(f) OBJSET_ENTRY(ObjsetFunc, CNST, 1, f)
#define DEST(f) OBJSET_ENTRY(ObjsetFunc, DEST, 1, f)
#define REND(f) OBJSET_ENTRY(ObjsetFunc, REND, 1, f)
#define FUNCS(func, cnst, dest, rend) FUNC(func) CNST(cnst) DEST(dest) REND(rend)
/* two rows of functions that come again and again */
#define PLAYER_FUNCS FUNCS(PlayerAnotherWorldNormalObj, PlayerAnotherWorldNormalObjConstruct, PlayerAnotherWorldNormalObjDestruct, PlayerAnotherWorldNormalObjDraw)
#define EVENT_HIT_FUNCS FUNCS(EventHitExec, EventHitConstruct, EventHitDestruct, EventHitDraw)
#define ENEMY(kind) OBJSET_ENTRY(ObjsetInt, ENEMY_KIND, 1, ENEMY_KIND_##kind)
#define POS(x, y, z) OBJSET_ENTRY4(ObjsetFloat4, POS, 4, x, y, z, 1.0f)
#define ROT(a) OBJSET_ENTRY(ObjsetFloat, ROT, 1, a)
#define INI(n) OBJSET_ENTRY(ObjsetInt, INI, 1, n)
#define DIF(n) OBJSET_ENTRY(ObjsetInt, DIF, 1, n)
#define MODEL(file) OBJSET_ENTRY(ObjsetInt, MODEL, 1, file)
#define TEX(file) OBJSET_ENTRY(ObjsetInt, TEX, 1, file)
#define ITEM(item) OBJSET_ENTRY(ObjsetInt, ITEM, 1, item)
#define LEVEL(bits) OBJSET_ENTRY(ObjsetInt, LEVEL, 1, bits)
#define HIT(type) OBJSET_ENTRY(ObjsetInt, HIT_TYPE, 1, OBJ_HIT_##type)
#define HIT_ATTR(bits) OBJSET_ENTRY(ObjsetInt, HIT_ATTR, 1, bits)
#define CYLINDER(r, h) OBJSET_ENTRY2(ObjsetFloat2, HIT_CYLINDER, 2, r, h)
#define CUBE(w, h, d) OBJSET_ENTRY3(ObjsetFloat3, HIT_CUBE, 3, w, h, d)
#define HIT_ROT(a) OBJSET_ENTRY(ObjsetFloat, HIT_ROT, 1, a)
#define EVENT(driver) OBJSET_ENTRY(ObjsetPtr, EVENT, 1, &driver)
#define IF_FLAG(n) OBJSET_ENTRY(ObjsetInt, FLAG_CHECK, 1, n)
#define KIND(n) OBJSET_ENTRY(ObjsetInt, KIND, 1, n)
#define ITEM_SERIAL(n) OBJSET_ENTRY(ObjsetInt, ITEM_SERIAL, 1, n)
#define TRIGGER_ITEM(item) OBJSET_ENTRY(ObjsetInt, TRIGGER_ITEM, 1, item)
#define QUAT(x, y, z, w) OBJSET_ENTRY4(ObjsetFloat4, QUAT, 4, x, y, z, w)
#define DOOR(n) OBJSET_ENTRY(ObjsetInt, HIT_DOOR, 1, n)
#define HIT_CHECK(func) OBJSET_ENTRY(ObjsetPtr, HIT_CHECK, 1, func)
#define CAM_POS(x, y, z) OBJSET_ENTRY3(ObjsetFloat3, CAM_POS, 3, x, y, z)
#define CAM_WATCH(x, y, z) OBJSET_ENTRY3(ObjsetFloat3, CAM_WATCH, 3, x, y, z)
#define CAM_ANG(x, y) OBJSET_ENTRY2(ObjsetFloat2, CAM_ANG, 2, x, y)
#define CAM_VIEW_ANGLE(a) OBJSET_ENTRY(ObjsetFloat, CAM_VIEW_ANGLE, 1, a)
#define CAM_TYPE(type) OBJSET_ENTRY(ObjsetInt, CAM_TYPE, 1, type)
#define CAM_CHECK(func) OBJSET_ENTRY(ObjsetPtr, CAM_CHECK, 1, func)
#define IF_NOT_FLAG(n) OBJSET_ENTRY(ObjsetInt, FLAG_OFF_CHECK, 1, n)
#define LOOK_AT(x, y, z) OBJSET_ENTRY3(ObjsetFloat3, LOOK_AT, 3, x, y, z)
#define PRIORITY(n) INI(n)                      /* the same word */
#define CAM_WIDTH(w) OBJSET_ENTRY(ObjsetFloat, CAM_WIDTH, 1, w)
#define ID2(id) OBJSET_ENTRY(ObjsetInt, ID2, 1, id)
#define SERIAL(n) OBJSET_ENTRY(ObjsetInt, SERIAL, 1, n)
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
