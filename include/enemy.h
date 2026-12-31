/* sh4/game/enemy: what the enemies share. Every enemy (the subfolders) stands on these structures and functions.
   Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's.

   How an enemy is kept: a sfObj whose `kind` is the EnemyKind and whose work_pt0 points to an EnemyObjCommonWork. The enemy's own data is
   EnemyObjCommonWork.work. Helper objects ("SubObj": flames, stains, held weapons) have no common work: their own data is at work_pt0
   itself, and at work_pt1 their character, or an effect's EnemyEffectObjData. (The ghost's hair has a common work.) EnemyObjChara() hides that
   difference.

   How it lives:
   - A scene's table (scene_obj_data_*.c) names its kind, place and first status. game_objset.c makes the object and gives it the four functions of
     that kind from en_table.c: Handle (every frame), Construct, Destruct and Draw.
   - Construct asks EnemyManageEntry whether the enemy may appear at all, gives it character, collision and, but for CELL, health, and enters it in
   the list of the enemies in the scene (en_control.c). With that list the rest of the game finds it.
   - In every frame EnemyExecute runs first: time, sounds, the enemies of other scenes, where the people are, and the changes of step that were asked
   for in the last frame (en_eventdrive.c). Then each Handle runs one step of its enemy (EnemyObjStep, a number; most kinds have a table of functions
   for it). At the end EnemyExecuteAfter keeps the enemies out of walls and of each other and looks who has been hit; they ask for that in the next
   frame.
   - When the player leaves the scene, EnemyDestructAll removes them all, and each Destruct hands what is to be remembered to en_manage.c. */
#ifndef ENEMY_H
#define ENEMY_H
#include "sys_apps.h"
#include "game_objs.h"
#include "sg_math.h"
#include "sg_anime.h"
#include "sg_animemixer.h"
#include "sg_ikhandle.h"
#include "sg_renderer.h"
#include "sg_spk.h"             /* sgSpkWork */
#include "sf_geometry.h"        /* sfCharacter */
#include "sf_collision.h"       /* sfCldObject */
#include "game_battle.h"        /* attacks: BattleHit, BattleAttackKind */
#include "ps2_sys.h"

/* A pointer counts as missing when it is below 0x10000. The macro's name is ours. */
#define IS_NULL(p) ((u32)(p) < 0x10000)

/* ---------------------------------------------------------------- what all enemies share */

/* The names are the developers'. "Players:" is what players and the game's guides call it; those names are not in the program. The five from MULTI
   to SCRATCH are the ghosts (EnemyIsGhost): they get up again until a sword pins them to the ground, and hurt by being near.

   To add a kind, put it behind SAMPLE (saved games hold these numbers), raise ENEMY_KIND_ALL below, and go through all of these; what is
   forgotten shows late:
   - en_table.c: its four functions, in a row between SAMPLE's and the first effect's. en_effect_obj.c finds the effects by ENEMY_KIND_SAMPLE + kind;
     that must then name the new last kind.
   - en_kind.c, how it is remembered: both tables, and EnemyKindDataPreserve, which lets nothing behind SAMPLE into a saved game.
   - en_parameter.c, how many types it has, and enemy_parameter.c, five rows for each type; en_weakpoint.c, whose table nobody checks for its length;
     en_modeldata.c, its model, textures, shadow and animations.
   - Its attacks: a BattleAttackKind (game_battle.h) with its rows in battle_damage_table.c and battle_weapon_table.c, and a case in regist_damage
     (en_battle.c), or they hurt other enemies too.
   - Its line in the scenes' tables (objs/scene_obj_data_*.c), and its files in the list of each of these scenes (gamemain/scene_file).
   - Its sounds in src/pc/sound/sound_tables.h, with the two counts of their group. The enemies' files write the numbers as hexadecimal, that table as
     decimal. For a lasting one an EnemySoundType (en_sound.c).
   - What treats one kind in a way of its own: search for the name of a similar one, ENEMY_KIND_HIL for example (for a ghost ENEMY_KIND_FAT). It
     stands in en_manage.c, stages/, ../eileen and ../player/battle too. */
typedef enum {
    ENEMY_KIND_NOTHING,
    ENEMY_KIND_CELL,                        /* 01 flat things that crawl over floors and walls; harmless */
    ENEMY_KIND_MUSH,                        /* 02 a mushroom that bursts when touched; two models. Players: Toadstool and Whitestool */
    ENEMY_KIND_BUZZ,                        /* 03 winged, hangs on walls and ceilings and flies at the head. Players: Hummer */
    ENEMY_KIND_MM,                          /* 04 a worm in walls and floors (Japanese mimizu, earthworm). Players: Greedy Worm */
    ENEMY_KIND_WALLMAN,                     /* 05 folder kabe (Japanese for wall). Players: Wall Man */
    ENEMY_KIND_WHEEL,                       /* 06 a wheelchair on rails nobody sees. Players: Wheelman */
    ENEMY_KIND_JINMEN,                      /* 07 like an ape, with two heads. Players: Gumhead */
    ENEMY_KIND_TWINS,                       /* 08 two heads on one body that walks on its hands. Players: Twin Victim */
    ENEMY_KIND_HIL,                         /* 09 a leech (Japanese hiru). Players: Tremer */
    ENEMY_KIND_HYENA,                       /* 0a a dog. Players: Sniffer Dog */
    ENEMY_KIND_MULTI,                       /* 0b the ordinary ghosts: seven, with four models (en_multi.h). Whose the next four are: en_ghost.h */
    ENEMY_KIND_PICKGIRL,                    /* 0c a woman's ghost; type 0, Cynthia Velasquez, has the long hair */
    ENEMY_KIND_FLAMES,                      /* 0d a ghost that burns: type 0, Jasper Gein; type 1 has no fire */
    ENEMY_KIND_FAT,                         /* 0e the fat ghost that sings: Andrew DeSalvo */
    ENEMY_KIND_SCRATCH,                     /* 0f the ghost that moves in jerks, like a scratched record: Richard Braintree */
    ENEMY_KIND_KILLER,                      /* 10 Walter Sullivan */
    ENEMY_KIND_NURSE,                       /* 11 in the hospital and the past home; no ghost, but its code is that of SCRATCH. Players: Patient */
    ENEMY_KIND_SAMPLE,                      /* 12 the developers' example, debug/en_sample.c */
    ENEMY_KIND_MAX,                         /* 13 */
    ENEMY_KIND_TEST00 = 0,
    ENEMY_KIND_ALL = 0x13                   /* in searches: any kind. The same number as MAX, and must stay so */
} EnemyKind;

/* How an enemy begins: GameObjEnemyData.ini, INI(n) in the scenes' tables, read by EnemyObjFirstStatus. Four numbers of four bits each:
   bits 0 to 3 an EnemyFirstStatus, bits 4 to 7 an ENEMY_PLACE_..., bits 8 to 11 and 12 to 15 two types whose meaning differs from kind to kind
   (EnemyObjType, EnemyObjType2). What the first two do is also for each kind to decide. */
typedef enum {
    ENEMY_STATUS_NORMAL,
    ENEMY_STATUS_DYING,                     /* 1 lies on the ground as if dead (BUZZ) */
    ENEMY_STATUS_EVER_DYING,                /* 2 nothing asks for it */
    ENEMY_STATUS_DEAD,                      /* 3 lies there dead from the beginning (HYENA) */
    ENEMY_STATUS_ANOTHERSCENE,              /* 4 a ghost that comes after the player from another scene: it begins inside a wall */
    ENEMY_STATUS_EVENT_WAIT,                /* 5 nothing asks for it */
    ENEMY_STATUS_EVENT_1,                   /* 6 a part in one scene, most in the story; also those seen through a peephole. 7: a part of the
                                                   first sort */
    ENEMY_STATUS_EVENT_2,
    ENEMY_STATUS_BOSS                       /* 8 the boss fights of WALLMAN and KILLER */
} EnemyFirstStatus;
#define ENEMY_STATUS_MASK    0xf            /* EnemyObjFirstStatus gives all four numbers: this leaves the EnemyFirstStatus */
/* where it begins; 0: nothing special. FLOOR to CEILING are for the kinds that can sit anywhere, BUZZ, CELL and HIL */
#define ENEMY_PLACE_MASK     0xf0
#define ENEMY_PLACE_FLOOR    0x10
#define ENEMY_PLACE_WALL_0   0x20           /* on a wall that looks toward -z; the next ones are turned about the y axis by so many degrees more: */
#define ENEMY_PLACE_WALL_90  0x30           /* toward -x */
#define ENEMY_PLACE_WALL_180 0x40           /* toward +z */
#define ENEMY_PLACE_WALL_270 0x50           /* toward +x */
#define ENEMY_PLACE_CEILING  0x60
#define ENEMY_PLACE_WAIT     0x70           /* it waits first, seen or unseen, each kind in its own way (JINMEN, FAT, KILLER; EnemyMushSprout) */

typedef enum {                              /* what it is doing, as the rest of the game may know it (EnemyObjStep says it exactly) */
    ENEMY_CONDITION_NOENTRY,                /* 00 not in the game yet; EnemyManageDataOne: this place is free */
    ENEMY_CONDITION_NORMAL,
    ENEMY_CONDITION_CAUTION,
    ENEMY_CONDITION_CHASE,
    ENEMY_CONDITION_ESCAPE,
    ENEMY_CONDITION_BATTLE,
    ENEMY_CONDITION_SEIZE,                  /* 06 holds Henry */
    ENEMY_CONDITION_INVINCIBLE,
    ENEMY_CONDITION_RISE,                   /* 08 gets up */
    ENEMY_CONDITION_DAMAGE,
    ENEMY_CONDITION_DYING,                  /* 0a on the ground; it may get up again */
    ENEMY_CONDITION_DEAD,                   /* 0b of a ghost: pinned to the ground by a sword */
    ENEMY_CONDITION_SPECIAL,
    ENEMY_CONDITION_HIDDEN,                 /* 0d here, but not to be seen: inside a wall, for example */
    ENEMY_CONDITION_FULLHIDDEN,
    ENEMY_CONDITION_ANOTHERSCENE,           /* 0f a ghost in another scene, or on its way from there */
    ENEMY_CONDITION_ERASE,                  /* 10 is about to be removed, and is not remembered */
    ENEMY_CONDITION_FLAGWAIT,               /* 11 waits for an event flag */
    ENEMY_CONDITION_EVENT                   /* 12 plays a part in the story */
} EnemyCondition;

typedef enum {                              /* the bit's number in EnemyObjCommonWork.flags */
    ENEMY_FLAG_STEP_CHANGE,                 /* a registered event has changed the step in this frame (en_eventdrive.c); EnemyObjSetStep does not set it */
    ENEMY_FLAG_ANIME_STOP,
    ENEMY_FLAG_BLOOD_ENABLE,
    ENEMY_FLAG_SCALE_ENABLE,                /* chara_scale is not 1 */
    ENEMY_FLAG_TARGET_IS_CENTER,            /* `target` follows the character's middle */
    ENEMY_FLAG_TARGET_IS_CENTER_V,          /* ... with a height of its own */
    ENEMY_FLAG_TARGET_IS_MOVEPART,          /* `target` stands above the floor under its move part (en_collision.c) */
    ENEMY_FLAG_LIGHT_OFF,
    ENEMY_FLAG_SHADOW_OFF
} EnemyFlag;

/* functions an enemy wants called at certain moments: lists through memory the caller provides */
typedef struct EnemyObjHook {
    void (*func)(sfObj *);                  /* 0 */
    struct EnemyObjHook *next;              /* 4 */
} EnemyObjHook;
typedef struct EnemyObjHook2 {
    void (*func)(void *);                   /* 0 */
    void *work;                             /* 4 handed to func */
    struct EnemyObjHook2 *next;             /* 8 */
} EnemyObjHook2;

typedef struct EnemyObjCommonWork {         /* sfObj.work_pt0 of every enemy */
    sgVec4 center;                          /* 00 the character's middle in the world */
    sgVec4 target;                          /* 10 where others aim at it */
    EnemyKind kind;                         /* 20 one byte on the PS2 */
    void *work;                             /* 24 the enemy's own data */
    void *ghost_common_work;                /* 28 ghosts and NURSE only; enemy/ghost */
    sfObj *nextobj;                         /* 2c the next in the list of en_control.c */
    sfCharacter *chara;                     /* 30 */
    void *battle;                           /* 34 en_battle.c */
    void *collision;                        /* 38 en_collision.c */
    EnemyCondition condition;               /* 3c one byte on the PS2 */
    int param_type;                         /* 40 en_parameter.c */
    int mode;                               /* 44 each kind's own */
    int anime;                              /* 48 the number of the animation that plays; -1: none */
    int sound_no;                           /* 4c the sound it made last ... */
    int sound_slot;                         /* 50 ... where it plays; -1: none */
    float sound_past_time;                  /* 54 ... and since when, in seconds */
    void *anime_work;                       /* 58 en_anime.c */
    u32 flags;                              /* 5c one bit per EnemyFlag */
    float chara_scale;                      /* 60 */
    float center_height;                    /* 64 of `center` above its feet */
    float target_height;                    /* 68 of `target` above its feet, or with TARGET_IS_MOVEPART above the floor */
    float float_height;                     /* 6c so far above the floor its feet are kept (EnemyClStickFloor) */
    float p_dist;                           /* 70 distance to Henry */
    float eye_pos[3];                       /* 74 nothing uses it */
    float draw_transparency;                /* 80 */
    float leave_time;                       /* 84 seconds since it died, less 3000 for each MUSH grown out of it; counted only if one can
                                                   (EnemyCanSprout) */
    EnemyObjHook *destruct_hook;            /* 88 always 0: nothing enters one */
    EnemyObjHook *animechange_hook;         /* 8c */
    EnemyObjHook2 *animechange_hook2;       /* 90 */
    EnemyObjHook *animeupdate_hook;         /* 94 */
    void *model_data;                       /* 98 */
    void *tex_data;                         /* 9c */
} EnemyObjCommonWork;                       /* 0xa0 bytes */
typedef char EnemyObjCommonWork_size_check[sizeof(EnemyObjCommonWork) == 0xa0 ? 1 : -1];

/* the common work of an object. The developers' name for this is lost. Only en_common.c uses it */
#define ENEMY_WORK(obj) ((EnemyObjCommonWork *)(obj)->work_pt0)

/* Small pieces of work memory for helper objects, taken from as many objects as needed. After each piece comes a word: the address of the next
   piece, with the highest bit set while the piece is in use. */
typedef struct {
    char *work_top;                         /* 0 */
    sfObj *obj_top;                         /* 4 the objects are linked through work_pt1 */
    u32 size;                               /* 8 of a piece, without that word */
} EnemySubObjWorkList;

/* ---------------------------------------------------------------- en_common.c */

void EnemyObjConstruct(sfObj *obj, EnemyKind kind);
void EnemyObjCharaConstruct(sfObj *obj, int model_type, int tex_type);
void EnemyObjCharaConstructDirect(sfObj *obj, void *modeldata, void *texdata, void *shadowdata);
void EnemyObjCharaSetDefaultPos(sfObj *obj);
void EnemyObjCharaChange(sfObj *obj, int model_type, int tex_type, int base_anime);
void EnemyObjChangeShadow(sfObj *obj, int model_type);
void EnemyObjEraseShadow(sfObj *obj);
void EnemyObjDisplayShadow(sfObj *obj, int model_type);
void EnemyObjSetThread(sfObj *obj);
EnemyFirstStatus EnemyObjFirstStatus(sfObj *obj);
void EnemyObjGetDefaultPos(sfObj *obj, float *pos);
int EnemyObjType(sfObj *obj);
int EnemyObjType2(sfObj *obj);
int EnemyObjAppearLevel(sfObj *obj);
int EnemyObjFlagCheckData(sfObj *obj);
int EnemyObjFlagOffCheckData(sfObj *obj);
int EnemyObjStep(sfObj *obj);
void EnemyObjSetStep(sfObj *obj, int step);
#define ENEMY_SUB_STEP_BEGIN 0                  /* EnemyObjSetStep sets the sub step to it: a step begins with it, unless EnemyObjSetSubStep follows */
int EnemyObjSubStep(sfObj *obj);
void EnemyObjSetSubStep(sfObj *obj, int sub_step);
void EnemyObjNextSubStep(sfObj *obj);
void EnemyObjPrevSubStep(sfObj *obj);
int EnemyObjIsCommonWorkExistence(sfObj *obj);
void *EnemyObjWork(sfObj *obj);
void EnemyObjSetWork(sfObj *obj, void *pw);
void *EnemyObjGhostCommonWork(sfObj *obj);
void EnemyObjSetGhostCommonWork(sfObj *obj, void *pw);
u32 EnemyObjID(sfObj *obj);
void EnemyObjSetID(sfObj *obj, u32 eid);
u32 EnemyObjFixingID(sfObj *obj);
int EnemyObjSerial(sfObj *obj);
EnemyKind EnemyObjKind(sfObj *obj);
void EnemyObjSetKind(sfObj *obj, EnemyKind ekind);
int EnemyObjParameterType(sfObj *obj);
void EnemyObjSetParameterType(sfObj *obj, int type);
sfCharacter *EnemyObjChara(sfObj *obj);
void EnemyObjSetChara(sfObj *obj, sfCharacter *ch);
void *EnemyObjCharaModel(sfObj *obj);
void *EnemyObjCharaAnime(sfObj *obj);
sfObj *EnemyObjNext(sfObj *obj);
void EnemyObjSetNext(sfObj *obj, sfObj *next);
void *EnemyObjBattleData(sfObj *obj);
void EnemyObjSetBattleData(sfObj *obj, void *pbtl);
void *EnemyObjCollisionData(sfObj *obj);
void EnemyObjSetCollisionData(sfObj *obj, void *pcol);
void *EnemyObjModelData(sfObj *obj);
void EnemyObjSetModelData(sfObj *obj, void *modeldata);
void *EnemyObjTexData(sfObj *obj);
void EnemyObjSetTexData(sfObj *obj, void *texdata);
EnemyCondition EnemyObjCondition(sfObj *obj);
void EnemyObjSetCondition(sfObj *obj, EnemyCondition cond);
int EnemyObjMode(sfObj *obj);
void EnemyObjSetMode(sfObj *obj, int m);
/* numbers that no animation has */
#define ANIME_NONE (-1)
#define ANIME_RESTART (-2)                                          /* set before EnemyAnimeSet: it starts the animation even if that plays already */
int EnemyObjAnimeNum(sfObj *obj);
void EnemyObjSetAnimeNum(sfObj *obj, int anm);
void *EnemyObjAnimeWork(sfObj *obj);
void EnemyObjSetAnimeWork(sfObj *obj, void *aw);
int EnemyObjFlagCheck(sfObj *obj, EnemyFlag flag);
void EnemyObjFlagSet(sfObj *obj, EnemyFlag flag);
void EnemyObjFlagReset(sfObj *obj, EnemyFlag flag);
float EnemyObjCharaScale(sfObj *obj);
void EnemyObjSetCharaScale(sfObj *obj, float scale);
float EnemyObjCenterHeight(sfObj *obj);
void EnemyObjSetCenterHeight(sfObj *obj, float height);
float EnemyObjTargetHeight(sfObj *obj);
void EnemyObjSetTargetHeight(sfObj *obj, float height);
float EnemyObjFloatHeight(sfObj *obj);
void EnemyObjSetFloatHeight(sfObj *obj, float height);
float EnemyObjPlayerDistance(sfObj *obj);
void EnemyObjSetPlayerDistance(sfObj *obj, float dist);
void EnemyObjSetSoundNumber(sfObj *obj, int sd_no, int sd_slot);
void EnemyObjResetSoundNumber(sfObj *obj);
void EnemyObjSoundTimeProgress(sfObj *obj);
int EnemyObjSoundNumber(sfObj *obj);
int EnemyObjSoundSlot(sfObj *obj);
float EnemyObjSoundPastTime(sfObj *obj);
void EnemyObjSetLeaveTime(sfObj *obj, float time);
float EnemyObjLeaveTime(sfObj *obj);
int EnemyObjIsExistence(sfObj *obj);            /* 1: it is there and can be met: condition NORMAL to DYING */
int EnemySubObjIsExistence(sfObj *obj);
int EnemyIsDying(sfObj *obj);
int EnemyIsDead(sfObj *obj);
int EnemyObjCheckAndSetStepChangeFlag(sfObj *obj);
void EnemyObjDestruct(sfObj *obj);
void EnemyObjCommitSuicideDirect(sfObj *obj);
void EnemyObjCommitSuicide(sfObj *obj);
EnemyObjHook *EnemyObjHookWorkAllocate(sfObj *obj);
EnemyObjHook2 *EnemyObjHook2WorkAllocate(sfObj *obj);
void EnemyObjEntryAnimeChangeHook(sfObj *obj, EnemyObjHook *hook, void (*func)(sfObj *));
void EnemyObjLeaveAnimeChangeHook(sfObj *obj, EnemyObjHook *hook);
void EnemyObjCallAnimeChangeHook(sfObj *obj);
void EnemyObjEntryAnimeChangeHook2(sfObj *obj, EnemyObjHook2 *hook, void (*func)(void *), void *work);
void EnemyObjCallAnimeChangeHook2(sfObj *obj, void *old_anime, void *new_anime);
void EnemyObjEntryAnimeUpdateHook(sfObj *obj, EnemyObjHook *hook, void (*func)(sfObj *));
void EnemyObjLeaveAnimeUpdateHook(sfObj *obj, EnemyObjHook *hook);
void EnemyObjCallAnimeUpdateHook(sfObj *obj);
int EnemyObjWorkRestCheck(sfObj *obj, u32 size);                    /* 1: that much of the object's memory is free */
void *EnemyObjWorkAllocateDirect(sfObj *obj, u32 size);             /* Direct: only gives the memory */
void *EnemyObjWorkAllocateDirectAlign16(sfObj *obj, u32 size);
void *EnemyObjWorkAllocate(sfObj *obj, u32 size);                   /* ... and makes it the enemy's own data */
void *EnemyObjWorkAllocateAlign16(sfObj *obj, u32 size);
sfObj *EnemySubObjAllocate(void);
sfObj *EnemySubObjAllocateWithFunc(void (*func)(sfObj *));
void EnemySubObjDestruct(sfObj *obj);
void *EnemySubObjWorkAllocate(sfObj *obj, u32 size);
void *EnemySubObjWorkAllocateAlign16(sfObj *obj, u32 size);
void *EnemySubObjWork2AllocateAlign16(sfObj *obj, u32 size);
sfCharacter *EnemySubObjCharacterAllocate(sfObj *obj);
sfCharacter *EnemySubObjCharacter(sfObj *obj);
void EnemySubObjWorkListConstruct(EnemySubObjWorkList *psl, u32 size);
void *EnemySubObjWorkListAllocate(EnemySubObjWorkList *psl);
void *EnemySubObjWorkListAllocateAlign16(EnemySubObjWorkList *psl);
void *EnemySubObjWorkListTop(EnemySubObjWorkList *psl);
void *EnemySubObjWorkListNext(EnemySubObjWorkList *psl, void *pwl);
void EnemySubObjWorkListFree(EnemySubObjWorkList *psl, void *pwl);
void EnemySubObjWorkListAllDestruct(EnemySubObjWorkList *psl);
sfObj *EnemyMakeNewObj(u32 id, int serial, float *pos, float rot, int ini, void (*exec_func)(sfObj *), void (*cnst_func)(sfObj *),
                       void (*dest_func)(sfObj *), void (*rend_func)(sfObj *));     /* id 0: a new one. serial: not in the PS2 prototype, not used */
void EnemyDeleteObj(sfObj *obj);
float *EnemyObjCharaPos(sfObj *obj);
void EnemyObjGetCharaPos(sfObj *obj, float *pos);
float *EnemyObjCharaCenterPos(sfObj *obj);
void EnemyObjGetCharaCenterPos(sfObj *obj, float *pos);
float *EnemyObjCharaRot(sfObj *obj);
void EnemyObjGetCharaRot(sfObj *obj, float *rot);
float EnemyObjCharaAngle(sfObj *obj);
void EnemyObjSetCharaPos(sfObj *obj, float *pos);
void EnemyObjSetCharaCenterPos(sfObj *obj, float *pos);
void EnemyObjSetCharaRot(sfObj *obj, float *rot);
void EnemyObjSetCharaRotByCenter(sfObj *obj, float *rot);           /* turns it about its middle */
float *EnemyObjTargetPos(sfObj *obj);
void EnemyObjGetTargetPos(sfObj *obj, float *pos);
void EnemyObjSetTargetPos(sfObj *obj, float *pos);
void EnemyObjTargetPosIsCenter(sfObj *obj);
void EnemyObjTargetPosIsMovePart(sfObj *obj, float height);
void EnemyObjRotateWithStatus(sfObj *obj, int status);
sgBone *EnemyObjGetCharaRoot(sfObj *obj);
int EnemyObjCharaNBones(sfObj *obj);
sgBone *EnemyObjGetCharaBone(sfObj *obj, int bone_num);             /* below 0: the root */
void EnemyObjGetCharaBonePos(sfObj *obj, int bone_num, float *pos);
void EnemyObjGetCharaBoneRot(sfObj *obj, int bone_num, float *rot);
void EnemyObjGetCharaBonePosAndRot(sfObj *obj, int bone_num, float *pos, float *rot);
sgBone *EnemyObjGetTargetCharaBone(sfObj *obj, int bone_num);
int EnemyCheckBoneIsLocal(sgBone *bone);
int EnemyCheckBoneIsGlobal(sgBone *bone);
void EnemyObjCharaBoneRelease(sfObj *obj, int bone_num);
void EnemyCharaBoneRelease(sgBone *bone);
void EnemyGetCameraPos(float *pos);
void EnemyGetCameraDir(float *dir);
float EnemyCameraDistance(float *pos);
float EnemyDotVectorWithCameraDir(float *pos, float *dir);
void EnemySystemPrepare(void);
void EnemySystemPutAway(void);
void EnemyObjCommonHandle(sfObj *obj);
void EnemyObjDrawCommonHandle(sfObj *obj);                          /* the same as EnemySystemPrepare */
void EnemyObjCharaDraw(sfObj *obj);
void EnemyObjCharaDrawNormalNormalize(sfObj *obj);
void EnemyObjCharaDrawNoUpdateZBuffer(sfObj *obj);
void EnemyObjCharaErase(sfObj *obj);
void EnemyObjCharaDrawTransparency(sfObj *obj, float transparency); /* 0: solid, 1: not drawn */
void EnemyObjCharaDrawTransparencyNN(sfObj *obj, float transparency);
void EnemyObjCharaDrawReverse(sfObj *obj);
void EnemyObjCharaDrawZBufferOnly(sfObj *obj);
void EnemyCharaDrawDirect(sfCharacter *chara);
void EnemyCharaDrawDirectNN(sfCharacter *chara);
void EnemyCharaDrawDirectTransparency(sfCharacter *chara, float transparency);
void EnemyCharaDrawDirectTransparencyWZ(sfCharacter *chara, float transparency);
int EnemyCheckConditionForDraw(sfObj *obj);
void EnemyObjTurnToPlayerHorizontal(sfObj *obj, int player, float *pos, float rate);
void EnemyObjTurnToPlayerHorizontalLimitAngle(sfObj *obj, int player, float *pos, float angle);
int EnemyAllPurposeObjGetPos(sfObj *obj, float *pos);
int EnemyCheckCharaClip(sfObj *obj);
int EnemyCheckCharaClipPos(sfObj *obj, float *target);

/* ---------------------------------------------------------------- en_anime.c: animations */
typedef struct {                            /* one step of a walk */
    u16 frame;                              /* 0 */
    char dir;                               /* 2 1: heard only forwards, -1: only backwards, 0: both */
    u8 bone_num;                            /* 3 */
} EnemyFootStepData;
typedef struct {
    int sound;                              /* 0 */
    int data_number;                        /* 4 */
    EnemyFootStepData data[];               /* 8 as many as data_number */
} EnemyFootStepsData;
typedef struct EnemyAnimeMixer {            /* one animation turning into the next */
    sgAnimeMixer mixer;                     /* 00 */
    sgAnime *target;                        /* 1c */
    struct EnemyAnimeMixer *next;           /* 20 */
    struct EnemyAnimeMixer *prev;           /* 24 */
} EnemyAnimeMixer;                          /* 0x28 bytes: checked on the PC */
typedef struct {                            /* EnemyObjCommonWork.anime_work */
    EnemyAnimeMixer *mixer;                 /* 00 */
    sgAnime *base;                          /* 04 */
    void *base_anime_data;                  /* 08 */
    int use_default;                        /* 0c 1: the character's own skeleton is in use */
    int prev_frame;                         /* 10 */
    void *over_write;                       /* 14 always 0 */
    EnemyFootStepsData *footsteps;          /* 18 */
} EnemyAnimeWork;                           /* 0x1c bytes: checked on the PC, and the fields in EnemyAnimeConstruct */

void EnemyAnimeWorkInit(void);
int EnemyAnimeConstruct(sfObj *obj, int base_anime);                /* 1: the enemy has a skeleton now */
void EnemyAnimeDestruct(sfObj *obj);
void EnemyAnimeWorkAllDestruct(void);
void *EnemyAnimeTarget(sfObj *obj);                                 /* the sgAnime of the animation that was started last */
void EnemyAnimeSet(sfObj *obj, int anime);                          /* blends into it; nothing if it plays already */
void EnemyAnimeSetForce(sfObj *obj, int anime);                     /* at once */
void EnemyAnimeSetInterWithTime(sfObj *obj, int anime, float time); /* blends into it in that many seconds */
void EnemyAnimeSetFootStepsData(sfObj *obj, EnemyFootStepsData *footsteps);
void EnemyAnimeStop(sfObj *obj);
void EnemyAnimeStart(sfObj *obj);
void EnemyAnimeProcess(sfObj *obj);                                 /* one frame */
void EnemyAnimeUpdate(sfObj *obj);                                  /* the pose again, without time passing */
void EnemyAnimeChangeAllScale(sfObj *obj, float scale);             /* an empty function on the PC */
void EnemyAnimeSetSpeed(sfObj *obj, float speed);                   /* 1: as recorded */
float EnemyAnimeNowSpeed(sfObj *obj);
int EnemyAnimeIsEnd(sfObj *obj);
int EnemyAnimeIsOver(sfObj *obj);                                   /* 1: in this frame it began again */
int EnemyAnimeIsOverFrame(sfObj *obj, int frame);                   /* 1: in this frame it passed that one */
int EnemyAnimeIsEndSoon(sfObj *obj, float second);
int EnemyAnimeIsLoop(sfObj *obj);
int EnemyAnimeIsStop(sfObj *obj);
int EnemyAnimeIsSynthesizing(sfObj *obj);                           /* 1: still blending in from the last one */
float EnemyAnimeMixerRatio(sfObj *obj);
int EnemyAnimeNowFrame(sfObj *obj);
float EnemyAnimeNowFrameF(sfObj *obj);
int EnemyAnimeEndFrame(sfObj *obj);
float EnemyAnimeFrameRatio(sfObj *obj);                             /* 0 to 1 */
void EnemyAnimeSetFrame(sfObj *obj, int frame);                     /* a frame below 0 counts from the end: -1 is the one before it */
void EnemyAnimeSkip(sfObj *obj, float second);
int EnemyEDAnimeIsEnd(void *obj);                                   /* ED: tests for EnemyEventSet */
int EnemyEDAnimeIsOver(void *obj);
int EnemyEDAnimeIsEndSoon(void *obj);                               /* in half a second */
int EnemyEDAnimeIsEndSoon1(void *obj);                              /* in one */
int EnemyAnimeCheckBonesPre(void *old_anime, void *new_anime);
sgBone *EnemyAnimeCheckBones(sgBone *bone);
void EnemyAnimeCheckBonesPost(void);

/* ---------------------------------------------------------------- en_battle.c: hits and health */
#define EN_BATTLE_ATTACK_MAX 3

typedef struct {                            /* an attack of an enemy: a shape that hurts */
    sfCldObject cld_obj;                    /* 00 */
    BattleHit battle_hit;                   /* 50 */
    int reset;                              /* 90  EN_ATTACK_RESET_..., at first dir_type + 1. So with EN_ATTACK_DIR_NONE it is 2, and a ball never
                                                   gets a direction */
} EnemyBattleAttack;                        /* 0xa0 bytes */
#define EN_ATTACK_RESET_NO    0             /* a ball's direction is the way it has come since the last call, a line's is the line's */
#define EN_ATTACK_RESET_FIRST 1             /* it has no place yet, so there is no direction either; then NO */
typedef struct {                            /* an enemy has been hit */
    sgVec4 pos;                             /* 00 where it was hit */
    sgVec4 dir;                             /* 10 the direction of the attack */
    BattleAttackKind kind;                  /* 20 */
    BattleDamageType type;                  /* 24 */
    int id;                                 /* 28 BattleHit.id */
    float damage;                           /* 2c */
    float shock;                            /* 30 how hard it pushes */
} EnemyBattleDamage;                        /* 0x40 bytes */
typedef struct {
    EnemyBattleDamage damage_data;          /* 00 */
    sfObj *damage_obj;                      /* 40 the enemy that was hit */
    BattleHit *battle_hit;                  /* 44 */
} EnemyBattleDamageData;                    /* 0x50 bytes */
typedef struct {                            /* EnemyObjCommonWork.battle */
    float hp;                               /* 00 */
    float hp_max;                           /* 04 */
    float hp_rate;                          /* 08 percent */
    float endurance;                        /* 0c how much more it takes before it falls. Never above hp. Comes back with time in WALLMAN,
                                                   JINMEN, TWINS and HYENA (EnemyBattleAutoRecover) and in the ghosts, NURSE and KILLER (their
                                                   ...Recover functions, which say when). EnemyBattleAddHP fills it up at once, as far as hp
                                                   allows; BUZZ, MM and WHEEL call that in nearly every frame */
    float endurance_max;                    /* 10 */
    float exorcism_damage;                  /* 14 what Henry's candles and medallion have done to it; the ghosts take it from hp themselves */
    float splash_size;                      /* 18 how much it bleeds: 12 is normal */
    int last_damage_id;                     /* 1c BattleHit.id of the attack that hurt it last: that one does not hurt it twice */
    BattleAttackKind last_damage_kind;      /* 20 */
    EnemyBattleAttack *attack_cld[EN_BATTLE_ATTACK_MAX];    /* 24 */
} EnemyBattleData;                          /* 0x30 bytes */
typedef struct {
    sfObj *obj;                             /* 0 */
    sfCldObject *cld;                       /* 4 */
} ResultObj;
typedef struct {                            /* from here on the PC's code uses only the first three */
    sfAllocateList damage_data;             /* 00 EnemyBattleDamageData: who has been hit in this frame */
    sfAllocateList damage_data_ex;          /* 0c the same for the next frame; nothing puts anything in */
    sfAllocateList attack_cld;              /* 18 EnemyBattleAttack */
    ResultObj hitresult_enemy[4];           /* 24 */
    ResultObj hitresult_obj[8];             /* 44 */
    int hitresult_enemy_num;                /* 84 */
    int hitresult_obj_num;                  /* 88 */
} EnemyBattleWork;                          /* 0x8c bytes */
typedef enum {                              /* the animations for damage: DM it stays on its feet, XX it falls; 1: hit from in front, 2: from behind */
    EN_BDANM_DMH1, EN_BDANM_DMH2, EN_BDANM_DMP1, EN_BDANM_DMP2, EN_BDANM_DMP3, EN_BDANM_DMS1, EN_BDANM_DMS2, EN_BDANM_DMC,
    EN_BDANM_XXP1, EN_BDANM_XXP2, EN_BDANM_XXP3, EN_BDANM_XXS1, EN_BDANM_XXS2, EN_BDANM_XXG1, EN_BDANM_XXG2, EN_BDANM_XXC1, EN_BDANM_XXC2,
    EN_BDANM_EXTRA = -1
} EnemyBattleDamageAnimeNumber;

void EnemyBattleWorkInit(void);
void EnemyBattleWorkAllDestruct(void);
void EnemyBattleExecute(void);
void EnemyBattleDataConstruct(sfObj *obj);
void EnemyBattleDataDestruct(sfObj *obj);
int EnemyBattleDamageCheck(sfObj *obj);
int EnemyEDBattleDamageCheck(void *obj);
EnemyBattleDamage *EnemyBattleDamageCheckObj(sfObj *obj, EnemyBattleDamage *start);
int EnemyBattleDamageSynthesize(EnemyBattleDamage *pbd, sfObj *obj);
void EnemyEDBattleDamageReduceHP(void *obj);
void EnemyEDBattleDamageRefrect(void *obj, int param);           /* param is not used */
void EnemyBattleSetHP(sfObj *obj, float hp, float endurance);
void EnemyBattleResetHP(sfObj *obj, float hp);
float EnemyBattleHP(sfObj *obj);
float EnemyBattleHPRate(sfObj *obj);
float EnemyBattleMaxHP(sfObj *obj);
int EnemyBattleDiceHP(sfObj *obj, float border_l, float border_u);
float EnemyBattleEndurance(sfObj *obj);
float EnemyBattleEnduranceRate(sfObj *obj);
float EnemyBattleMaxEndurance(sfObj *obj);
int EnemyBattleIsEnduranceFull(sfObj *obj);
float EnemyBattleReduceHP(sfObj *obj, float damage);                /* returns the endurance left */
float EnemyBattleReduceHPOnly(sfObj *obj, float damage);            /* these three return the hp left */
float EnemyBattleAddHP(sfObj *obj, float heal);
float EnemyBattleAddHPDT(sfObj *obj, float heal);
float EnemyBattleAddEndurance(sfObj *obj, float heal);
float EnemyBattleAutoRecover(sfObj *obj);
/* Returns an EN_ATTACK_START_... damage, shock below 0: the values of attack_kind (battle_weapon_table.c). More in en_battle.c */
#define EN_ATTACK_START_FAILED  0
#define EN_ATTACK_START_NEW     1           /* the attack begins */
#define EN_ATTACK_START_GOES_ON 2           /* it is under way already */
/* dir_type: the attack's direction */
#define EN_ATTACK_DIR_MOVE 0                /* the way it moves */
#define EN_ATTACK_DIR_NONE 1                /* it has none: who is hit takes the direction from the attack's place to himself */
int EnemyBattleAttackStart(sfObj *obj, int attack_id, BattleAttackKind attack_kind, float damage, float shock, sfCldType type, int dir_type);
void EnemyBattleAttackEnd(sfObj *obj, int attack_id);
void EnemyBattleAttackEndAll(sfObj *obj);
void EnemyBattleAttackChangePos(sfObj *obj, int attack_id, float *pos, float radius);
void EnemyBattleAttackSetLine(sfObj *obj, int attack_id, float *pos, float *target);
sfCldPart *EnemyBattleAttackGetCld(sfObj *obj, int attack_id);
void EnemyBattleAttackUpdate(sfObj *obj, int attack_id);
void EnemyBattleAttackUpdateAll(sfObj *obj);
BattleHitResult EnemyBattleAttackResult(sfObj *obj, int attack_id);
int EnemyBattleAttackResultIsPlayerHit(sfObj *obj, int attack_id);
EnemyBattleAttack *EnemyBattleAttackStartDirect(sfObj *obj, BattleAttackKind attack_kind, float damage, float shock, sfCldType type,
                                                int dir_type);
void EnemyBattleAttackEndDirect(EnemyBattleAttack *pba);
void EnemyBattleAttackChangePosDirect(EnemyBattleAttack *pba, float *pos, float radius);
BattleHitResult EnemyBattleAttackResultDirect(EnemyBattleAttack *pba);
void EnemyBattleAttackSetDamageExtent(sfObj *obj, int type, float range_rate, float damage_rate);
float EnemyBattleAttackSetCurse(float *pos, float range, float damage);
void EnemyBattleAttackSetDamageDirect(float damage);
float EnemyBattleCheckExorcismDamage(sfObj *obj, int type, float range_rate);
float EnemyBattleGetExorcismDamage(sfObj *obj);
void EnemyBattleResetExorcismDamage(sfObj *obj);
EnemyBattleDamageAnimeNumber EnemyBattleDamageAnime(BattleDamageType type, float *dir, int down);
int EnemyBattleAnimeIsDown(EnemyBattleDamageAnimeNumber anime);
int EnemyBattleDamageStrength(BattleDamageType type);
int EnemyBattleDamageIsExorcism(BattleAttackKind kind);
/* what EnemyBattleDamageSoundType returns: which sound of pain goes with a hit */
#define EN_DAMAGE_SOUND_QUIET  0            /* none, or a quiet one */
#define EN_DAMAGE_SOUND_STRIKE 1
#define EN_DAMAGE_SOUND_SHOT   2
#define EN_DAMAGE_SOUND_FINISH 3            /* the finishing attack, but not the one with shovel, pickaxe or chain saw, nor Eileen's: those are STRIKE */
int EnemyBattleDamageSoundType(BattleAttackKind kind);
void EnemyBattleSetHitSplashSize(sfObj *obj, float size);
BattleAttackKind EnemyBattleLastHitKind(sfObj *obj);
void EnemyBattleSetLastHitKind(sfObj *obj, BattleAttackKind kind);
void EnemyBattleKilledCountUpByLastHitKind(sfObj *obj);
void EnemyBattleIgnoreLastDamageID(sfObj *obj);
/* what EnemyBattleAttackSoundType returns: how the weapon sounds in flesh */
#define EN_FLESH_SOUND_NONE    0
#define EN_FLESH_SOUND_STRIKE  1            /* everything else, bullets too */
#define EN_FLESH_SOUND_CUTTER  2
#define EN_FLESH_SOUND_PICK    3
int EnemyBattleAttackSoundType(BattleAttackKind kind);
/* a weapon hits flesh (the places for MH_MATERIAL_NIKU in player_sound.c's tables) */
enum { SE_FLESH_PIPE = 0x9c7a, SE_FLESH_PICK = 0x9c80, SE_FLESH_KNIFE = 0x9c86 };
void EnemyBattleHitSoundCall(sfObj *obj, BattleAttackKind kind);
float EnemyBattleGetFinishSoundDelay(sfObj *obj);
float EnemyBattleCheckWeakPoint(EnemyKind ekind, int attr);         /* en_weakpoint.c: what the damage is multiplied with: 1, 1.2 for a weak point,
                                                                       0: it cannot hurt */

/* ---------------------------------------------------------------- en_collision.c: enemies as things that bump into walls and each other */
typedef enum {                              /* what stops an enemy. H: the others push it only sideways, not up or down; W: it can stand on walls */
    EN_CL_TYPE_NORMAL, EN_CL_TYPE_NORMAL_H, EN_CL_TYPE_NORMAL_W, EN_CL_TYPE_THROUGH_WALL, EN_CL_TYPE_THROUGH_WALL_H, EN_CL_TYPE_THROUGH_CHARA,
    EN_CL_TYPE_THROUGH_CHARA_W, EN_CL_TYPE_THROUGH_ALL, EN_CL_TYPE_NOMOVE
} EnemyCollisionType;
typedef enum {                              /* who gives way to whom */
    EN_CL_PRIO_PLAYER, EN_CL_PRIO_S_HEAVY, EN_CL_PRIO_HEAVY, EN_CL_PRIO_MIDDLE, EN_CL_PRIO_LIGHT, EN_CL_PRIO_FEATHER
} EnemyClPriority;                          /* how heavy an enemy is when two are pushed apart, from S_HEAVY down; PLAYER: the people, as heavy
                                                   as LIGHT */
typedef enum {                              /* what a part is for. ENEMY: others bump into it (CLD_KIND_ENEMY_BODY), ENEMY_TARGET: it can be hurt */
    EN_CL_TTYPE_THROUGH, EN_CL_TTYPE_ENEMY, EN_CL_TTYPE_ENEMY_TARGET, EN_CL_TTYPE_BOTH
} EnemyClTargetType;
/* which polygons of the map count: ANY, or one of the next three, alone or with one of the last two. Only ANY, EXISTENCE and FLOOR are ever asked
   for */
#define EN_CL_POLY_ANY        0             /* all of them */
#define EN_CL_POLY_EXISTENCE  1
#define EN_CL_POLY_CAN_CATCH  2
#define EN_CL_POLY_NO_THROUGH 3
#define EN_CL_POLY_FLOOR      (1 << 3)      /* only floors */
#define EN_CL_POLY_NO_FLOOR   (2 << 3)
typedef enum { CLD_MAP = 1, CLD_CHARA = 2, CLD_PLAYER = 4, CLD_FLOOR = 8 } EnemyCldResult;     /* bits */
typedef struct EnemyCollision {             /* EnemyObjCommonWork.collision: the enemy as a thing that bumps into others */
    sfCldObject cld;                        /* 00 */
    EnemyCollisionType type;                /* 50 */
    sfObj *obj;                             /* 54 */
    void (*getfunc)(sfObj *, float *);      /* 58 give and take its place */
    void (*setfunc)(sfObj *, float *);      /* 5c */
    EnemyClPriority priority;               /* 60 */
    float move[3];                          /* 64 the way it wants to go in this frame */
    float old_pos[3];                       /* 70 where it was after the last EnemyCollide */
    float expand;                           /* 7c how much the move part has grown since then */
    int reset;                              /* 80  1: old_pos does not count */
    int pad84[3];                           /* 84 not in the prototype; en_collision.c does not use it */
    EnemyCldResult result;                  /* 90 */
    int move_part_n;                        /* 94 */
    int player_ignore;                      /* 98 1: goes through the people (EnemyClIgnorePlayerMove) */
    struct EnemyCollision *next;            /* 9c */
} EnemyCollision;                           /* a0 bytes */
typedef struct {                            /* the floor under a place */
    sgVec4 pos;                             /* 00 */
    sgVec4 normal;                          /* 10 */
    float dist;                             /* 20 not the depth if the floor is more than 1 m down: see EnemyMeasureFloor */
    int exist;                              /* 24 */
    sgPolygon *poly;                        /* 28 */
} EnemyMeasureResult;
typedef enum { EN_CL_RESULT_NOTHING, EN_CL_RESULT_WALL, EN_CL_RESULT_CHARA, EN_CL_RESULT_VOID } EnemyClHitResultType;
typedef struct {                            /* what a test for walls and characters found */
    EnemyClHitResultType type;              /* 00 VOID: this place among the temporary ones is free */
    union {
        sgPolygon *poly;                    /* 04 the wall ... */
        sfCldObject *cld;                   /* ... or the character */
    } u;                                    /* `u` is ours: the developers' compiler allowed a union without a name */
    float dist;                             /* 08 how far away; for a wall from the start to its plane, not along the line */
    float sdist;                            /* 0c how far the test reached: the length of its line, or its radius */
    sgVec4 cp;                              /* 10 where */
    sgVec4 normal;                          /* 20 */
} EnemyClHitResult;                         /* 0x30 bytes */

int EnemyEDClCheckLastCollidePlayer(void *obj);
void EnemyCollisionWorkInit(void);
void EnemyCollisionReset(void);
void EnemyCollisionWorkAllDestruct(void);
void EnemyClConstruct(sfObj *obj, void (*getfunc)(sfObj *, float *), void (*setfunc)(sfObj *, float *), EnemyClPriority priority,
        EnemyCollisionType type, float radius);
void EnemyClConstruct2(sfObj *obj, void (*getfunc)(sfObj *, float *), void (*setfunc)(sfObj *, float *), float radius);
void EnemyClDestruct(sfObj *obj);
sfCldObject *EnemyClGetCldObj(sfObj *obj);
void EnemyClResetPos(sfObj *obj);
void EnemyClSetPriority(sfObj *obj, EnemyClPriority priority);
void EnemyClSetType(sfObj *obj, EnemyCollisionType type);
EnemyCollisionType EnemyClType(sfObj *obj);
float EnemyClMovePartSize(sfObj *obj);
void EnemyClMovePartChangeSize(sfObj *obj, float size);
void EnemyClMovePartSetParent(sfObj *obj, sgBone *parent);
void EnemyClMovePartSetLocalPos(sfObj *obj, float *trans);
void EnemyClMovePartGetPos(sfObj *obj, float *pos);
void EnemyClMovePartUpdate(sfObj *obj);
void EnemyClMovePartUpdateByCenter(sfObj *obj);
void EnemyClSetPosByMovePart(sfObj *obj, float *pos);
int EnemyClPartAdd(sfObj *obj);
void EnemyClPartSetSphere(sfObj *obj, int part_n, float *center, float radius, EnemyClTargetType type);
void EnemyClPartSetSphereFollowBone(sfObj *obj, int part_n, int bone_n, float *center, float radius, EnemyClTargetType type);
void EnemyClPartSetObbFollowBone(sfObj *obj, int part_n, int bone_n, sgOBB *obb, EnemyClTargetType type);
void EnemyClPartChangeType(sfObj *obj, int part_n, EnemyClTargetType type);
void EnemyClPartTransSphereCenter(sfObj *obj, int part_n, float *center);
void EnemyClPartChangeRadius(sfObj *obj, int part_n, float radius);
void EnemyClBackupBoneNumber(sfObj *obj);
void EnemyClRestoreBoneNumber(sfObj *obj);
int EnemyClCheckLastCollideMap(sfObj *obj);
int EnemyClCheckLastCollideFloor(sfObj *obj);
int EnemyClCheckLastCollideChara(sfObj *obj);
int EnemyClCheckLastCollidePlayer(sfObj *obj);
void EnemyClGetMove(sfObj *obj, float *move);
void EnemyClAddMove(sfObj *obj, float *move);
void EnemyClAddMoveDirect(sfObj *obj, float *move);
int EnemyClLimitMove(sfObj *obj, float *pos, sgAABB *limit);
void EnemyClMoveBalanceByFloor(sfObj *obj, float h_range, float v_range);
void EnemyClMoveForce(sfObj *obj);
void EnemyClIgnorePlayer(void);                                     /* EnemyClCheckHitSphereOnlyChara does not see Henry, until the next enemy's
                                                                       turn; Eileen it still sees */
void EnemyClExistPlayer(void);
void EnemyClIgnorePlayerMove(sfObj *obj);
void EnemyClExistPlayerMove(sfObj *obj);
void EnemyClExecMove(sfObj *obj);
void EnemyClExecMoveCenter(sfObj *obj);
void EnemyCollide(void);
EnemyClHitResult *EnemyClHitResultTmpNew(void);
void EnemyClHitResultTmpDelete(EnemyClHitResult *res);
float EnemyClHitResultGetDistance(EnemyClHitResult *res);
void EnemyClHitResultGetPos(EnemyClHitResult *res, float *pos);     
void EnemyClHitResultGetNormal(EnemyClHitResult *res, float *normal);
sgPolygon *EnemyClHitResultPolygon(EnemyClHitResult *res);
sfCldObject *EnemyClHitResultObject(EnemyClHitResult *res);
int EnemyClHitResultCheckEffective(EnemyClHitResult *res, float error);
/* `res` may be 0 in all of these */
EnemyClHitResultType EnemyClCheckHitUnder(EnemyClHitResult *res, float *pos, float *rot, float limit);
EnemyClHitResultType EnemyClCheckHitOnlyWall(EnemyClHitResult *res, float *start, float *end);
EnemyClHitResultType EnemyClCheckHitOnlyWallPlus(EnemyClHitResult *res, float *start, float *end, float height);
EnemyClHitResultType EnemyClCheckHitOnlyFloor(EnemyClHitResult *res, float *start, float *end);
EnemyClHitResultType EnemyClCheckHitToWall(EnemyClHitResult *res, float *start, float *end, float range);
EnemyClHitResultType EnemyClCheckHitToWallTwoWay(EnemyClHitResult *res, float *start, float *end, float range);
EnemyClHitResultType EnemyClCheckHitEyeOnlyWall(EnemyClHitResult *res, float *start, float *end);
EnemyClHitResultType EnemyClCheckHitSphereOnlyWall(EnemyClHitResult *res, float *pos, float radius);
EnemyClHitResultType EnemyClCheckHitSphereOnlyWallN(EnemyClHitResult *res, float *pos, float radius, float *normal);
EnemyClHitResultType EnemyClCheckHitSphereOnlyChara(EnemyClHitResult *res, float *pos, float radius, sfObj *ignore_obj);
EnemyClHitResultType EnemyClCheckHitSphereOnlyPlayer(EnemyClHitResult *res, float *pos, float radius);
EnemyClHitResultType EnemyClCheckHitSphereEnemyTarget(EnemyClHitResult *res, float *pos, float radius, sfObj *ignore_obj);
int EnemyClGetHitPos(sfCldObject *cld, float *pos, float *hpos, float *hdir, float size);
int EnemyClCheckInWall(float *pos);
sgPolygon *EnemyClCheckJustWall(float *pos, float range);
int EnemyClGetWallNormal(float *normal, float *pos, float range);
int EnemyClGetWallPos(float *wpos, float *pos, float *normal, float range);
int EnemyClCheckStairs(float *pos, float *normal);
int EnemyClCheckNarrowPassage(float *pos, float range);
sgPolygon *EnemyClGetLastHitPolygon(void);
void EnemyClGetLastHitPlane(sgPlane *plane);
int EnemyClStickFloor(sfObj *obj);
void EnemyClFreeFall(sfObj *obj);
int EnemyClLanding(sfObj *obj, float size);
sfObj *EnemyClGetObj(sfCldObject *cld);
sfObj *EnemyClGetControlObj(sfCldObject *cld);
int EnemyClWhichRotRightOrLeft(float *pos, float *rot, float limit);
int EnemyClWhichRoundRightOrLeft(float *pos, float *tpos, float limit);
void EnemyClSetTargetEvadeWall(float *target, float *pos, float *rot, float range);
float EnemyClGetTargetSpace(float *pos, float *normal, float width, float range);
/* what EnemyClCheckTargetSpace returns: is the wall or the floor flat there? */
#define EN_CL_SPACE_NO_WALL   (-1)
#define EN_CL_SPACE_NOT_FLAT  0
#define EN_CL_SPACE_FLAT      1                                     /* but nothing that one can hold on to */
#define EN_CL_SPACE_CAN_CATCH 2                                     /* flat, and one can (EnemyMapPolygonCanCatch) */
int EnemyClCheckTargetSpace(float *pos, float *normal, float width, float range);
/* what EnemyClCheckRepelWall returns: what was in the way */
#define EN_CL_REPEL_NOTHING 0
#define EN_CL_REPEL_WALL    1
#define EN_CL_REPEL_FLOOR   2
#define EN_CL_REPEL_STUCK   3                                       /* pushed five times in a row, then given up; pos stays as it was */
int EnemyClCheckRepelWall(float *pos, float radius, float *move, int mode);     /* mode: EN_CL_POLY_... */
int EnemyClCheckRepelWallLine(float *pos, float *old_pos, int mode);
void EnemyGetRandomPointInPassage(float *pos, float range);
int EnemyMeasureFloor(EnemyMeasureResult *mres, float *pos);
int EnemyMeasureMyFloor(EnemyMeasureResult *mres, sfObj *obj);
void EnemyCalcLightColor(float *color, float *pos, float *normal);
int EnemySetLightingOffByFloor(sfObj *obj);
int EnemySetLightingOffByLasthitPolygon(sfObj *obj);
int EnemySetLightingOffBySphereHit(sfObj *obj, float radius);
int EnemySetShadowOffBySphereHit(sfObj *obj, float radius);
int EnemySetShadowOffBySphereHitDirect(void *chara, float *pos, float radius);
void EnemySetLightingAndShadowByObj(sfObj *obj, sfObj *base);
void EnemyClSetTargetHeight(float *target, float *pos, float height);
int EnemyClRaiseTargetHeight(float *target, float *pos, float height);
int EnemyMapPolygonIsNoThrough(sgPolygon *poly);
int EnemyMapPolygonCanCatch(sgPolygon *poly);
int EnemyMapPolygonIsExistence(sgPolygon *poly);
int EnemyClCheckHitCamera(sfObj *obj, int part);

/* ---------------------------------------------------------------- en_collision2.c: the body of the worm MM as walls of the map, and capsules that
   keep the ghost's hair out of her body */
typedef struct EnemyExtendedPolygonVertex {
    float x, z;                             /* 00 */
    float dx, dz;                           /* 08 from here to the next one */
    struct EnemyExtendedPolygonVertex *next;    /* 10  0: this place is free */
    struct EnemyExtendedPolygonVertex *prev;    /* 14 */
} EnemyExtendedPolygonVertex;
typedef struct {                            /* a convex outline seen from above, with a height: grows around everything that is added */
    EnemyExtendedPolygonVertex *work;       /* 00 */
    EnemyExtendedPolygonVertex *top;        /* 04 any one of the ring */
    int vertex_max;                         /* 08 nobody reads it */
    int vertex_number;                      /* 0c */
    float higher;                           /* 10 the smaller number: y points down */
    float lower;                            /* 14 */
} EnemyExtendedPolygon;
typedef struct {                            /* a thick line */
    float top[4];                           /* 00 */
    float end[4];                           /* 10 */
    float width;                            /* 20 */
} EnemyPrism;
typedef struct {                            /* an outline as walls of the map */
    sgPolygon *listbuffer;                  /* 0 */
    int n_polygons;                         /* 4 */
    int id;                                 /* 8 from sfMaphitMovesEntry */
} EnemyMaphitMoves;
typedef struct {                            /* what EnemyBlockHitMake makes one from; that function is not in the PC program */
    sgVec4 center;                          /* 00 */
    float front;                            /* 10 */
    float rear;                             /* 14 */
    float upper;                            /* 18 */
    float lower;                            /* 1c */
    float width;                            /* 20 */
    float rotate;                           /* 24 */
} EnemyBlockHit;                            /* 0x30 bytes */
typedef struct {                            /* a box as walls of the map */
    float polygon[24][4];                   /* 000 */
    int id;                                 /* 180 */
} EnemyBlockHitWork;
typedef struct {                            /* capsules that follow the bones of an enemy */
    sfAllocateList capsules;                /* 0 EnemyCapsuleSet */
    int id;                                 /* c the last one given */
} EnemyLocalHitWork;

EnemyBlockHitWork *EnemyBlockHitMake(EnemyBlockHit *pbh, sfMaphitMaterialType mtype);   /* not in the PC program, nor is its one call (en_mm.c) */
void EnemyExtendedPolygonConstruct(EnemyExtendedPolygon *pep, int max);
void EnemyExtendedPolygonDestruct(EnemyExtendedPolygon *pep);
void EnemyExtendedPolygonAddPrism(EnemyExtendedPolygon *pep, EnemyPrism *pp);
void EnemyMaphitMovesConstruct(EnemyMaphitMoves *pmm);
void EnemyMaphitMovesDestruct(EnemyMaphitMoves *pmm);
void EnemyMaphitMovesSetExtendedPolygon(EnemyMaphitMoves *pmm, EnemyExtendedPolygon *pep, sfMaphitMaterialType mtype);
void EnemyBlockHitDelete(EnemyBlockHitWork *pbhw);
EnemyLocalHitWork *EnemyLocalHitWorkNew(sfObj *obj);
void EnemyLocalHitWorkDelete(EnemyLocalHitWork *elh);
int EnemyLocalHitCapsuleNew(EnemyLocalHitWork *elh);                /* gives its id, or 0 */
void EnemyLocalHitCapsuleSet(EnemyLocalHitWork *elh, int id, sgBone *parent, float *pos1, float *pos2, float radius);
void EnemyLocalHitTestPre(EnemyLocalHitWork *elh);                  /* before a series of tests ... */
int EnemyLocalHitTestSphere(float *center, float radius, float *ppos, float *after_pos);
void EnemyLocalHitTestPost(void);                                   /* ... and after it */

/* ---------------------------------------------------------------- en_realwalk.c: moves an enemy as far as its feet go */
typedef struct {                            /* up to and including this frame ... */
    short frame;                            /* 0 */
    short cond;                             /* 2 ... EN_RW_... The list's last frame is 0x7fff */
} EnemyRwMotionParameter;
enum {                                      /* The first five: what stands still on the ground */
    EN_RW_NOTHING, EN_RW_RIGHT_FOOT, EN_RW_LEFT_FOOT, EN_RW_BOTH_FEET, EN_RW_BOTH_FEET_Z,   /* Z: only forwards and backwards */
    EN_RW_SLIDE, EN_RW_SLIDE_Z, EN_RW_SLIDE_X                                               /* goes on as fast as before; in no list */
};
typedef struct {
    short right_foot;                       /* 0 bone numbers */
    short left_foot;                        /* 2 */
    float rate;                             /* 4 */
    EnemyRwMotionParameter param[];         /* 8 */
} EnemyRwMotion;
typedef struct {
    float br[4], bl[4];                     /* 00 not used here */
    float x, z;                             /* 20 where the foot was, from the character; while sliding: the last move */
    short frame;                            /* 28 */
    short cond;                             /* 2a */
    EnemyRwMotion *motion;                  /* 2c */
} EnemyRwWork;                              /* 0x30 bytes */
typedef enum { ENEMY_FM_PARAM_Z_ONLY, ENEMY_FM_PARAM_X_ONLY, ENEMY_FM_PARAM_XZ, ENEMY_FM_PARAM_XYZ } EnemyFmMotionParameterType;
typedef struct {                            /* how far an animation goes in each of its frames */
    int max_frame;                          /* 0 */
    EnemyFmMotionParameterType param_type;  /* 4 */
    short param[];                          /* 8 in 256ths; one to three numbers for a frame */
} EnemyFmMotion;
typedef struct {
    float frame;                            /* 0 */
    EnemyFmMotion *motion;                  /* 4 */
    int reset;                              /* 8 */
} EnemyFmWork;
EnemyRwWork *EnemyRwWorkAllocate(sfObj *obj);
void EnemyRwMotionSet(EnemyRwWork *pw, EnemyRwMotion *pd);
void EnemyRwMove(sfObj *obj, EnemyRwWork *pw);
EnemyFmWork *EnemyFmWorkAllocate(sfObj *obj);
void EnemyFmMotionSet(EnemyFmWork *pw, EnemyFmMotion *pd);
void EnemyFmFrameReset(EnemyFmWork *pw);
void EnemyFmMove(sfObj *obj, EnemyFmWork *pw);

/* ---------------------------------------------------------------- en_ai.c: does nothing on the PC */
void EnemyAiWorkInit(void);
void EnemyAiWorkAllDestruct(void);

/* ---------------------------------------------------------------- en_effect_obj.c: effects that are objects of their own */
typedef enum {
    ENEMY_EFFECT_NONE, ENEMY_EFFECT_BLOODPOOL, ENEMY_EFFECT_TERRITORY, ENEMY_EFFECT_AFTERIMAGE, ENEMY_EFFECT_FLAME, ENEMY_EFFECT_TOACH,
    ENEMY_EFFECT_MAX
} EnemyEffectKind;
typedef enum {                              /* the bit's number in EnemyEffectObjData.attr */
    ENEMY_EFAT_BLOOD, ENEMY_EFAT_TERRITORY, ENEMY_EFAT_PLAYERWATCH
} EnemyEffectAttribute;
typedef struct EnemyEffectObjData {         /* sfObj.work_pt1 of an effect object */
    sgVec4 pos;                             /* 00 */
    EnemyEffectKind kind;                   /* 10 */
    u32 attr;                               /* 14 */
    sfObj *obj;                             /* 18 */
    struct EnemyEffectObjData *next;        /* 1c */
} EnemyEffectObjData;

void EnemyEffectObjWorkAllDestruct(void);       /* empty on the PC */
void EnemyEffectObjWorkInit(void);
sfObj *EnemyEffectObjSet(EnemyEffectKind kind, float *pos, float rot, int type);
void EnemyEffectObjEntry(sfObj *obj, EnemyEffectKind kind, int attr);
void EnemyEffectObjRemove(sfObj *obj);
void EnemyEffectObjGetFirstPos(sfObj *obj, float *pos);
float EnemyEffectObjGetFirstRot(sfObj *obj);
int EnemyEffectObjGetFirstType(sfObj *obj);
void EnemyEffectObjSuicide(sfObj *obj);
void EnemyEffectObjSetEffectType(sfObj *obj);
void EnemyEffectObjSetPos(sfObj *obj, float *pos);
float *EnemyEffectObjPos(sfObj *obj);
EnemyEffectKind EnemyEffectObjKind(sfObj *obj);
int EnemyObjIsEffect(sfObj *obj);
sfObj *EnemyEffectObjSearch(sfObj *obj);                            /* the one after obj; 0: the first */
sfObj *EnemyEffectObjSearchAttribute(EnemyEffectAttribute attr, sfObj *obj);

/* ---------------------------------------------------------------- en_ikhandle.c */
typedef struct {                            /* a hand or foot that stays where it is */
    float goal[3];                          /* 00 */
    sgIKHandle *IKHandle;                   /* 0c */
    int free_flag;                          /* 10  1: the animation leads it, goal does not count */
} EnemyIKHandle;

EnemyIKHandle *EnemyIKHandleWorkAllocate(sfObj *obj);           /* 462a80 */
void EnemyIKHandleConstruct(EnemyIKHandle *eih, sfObj *obj, int bone_no);
void EnemyIKHandleReconstruct(EnemyIKHandle *eih, sfObj *obj, int bone_no);
void EnemyIKHandleRestore(EnemyIKHandle *eih, sgBone *goal);
void EnemyIKHandleRelease(EnemyIKHandle *eih);
void EnemyIKHandleUse(EnemyIKHandle *eih);
void EnemyIKHandleSetPos(EnemyIKHandle *eih, float *pos);
void EnemyIKHandleGetPos(EnemyIKHandle *eih, float *pos);
void EnemyIKHandleCoordinate(EnemyIKHandle *eih, float limit);

/* ---------------------------------------------------------------- en_particle.c: small fires */
typedef enum {
    EN_PARTICLE_TYPE_UNKNOWN, EN_PARTICLE_TYPE_FLAME, EN_PARTICLE_TYPE_SPARK, EN_PARTICLE_TYPE_TOACH, EN_PARTICLE_TYPE_MAX
} EnemyParticleType;
typedef struct {                            /* a flame, also a torch's: a strip through five points that lags behind its bone */
    float pos[4][3];                        /* 00 from the second point on; the first is EnemyParticle.pos */
    float width;                            /* 30 */
    float height;                           /* 34 */
    float textype_rate;                     /* 38 how often it has the first of the two textures, 0 to 1 */
    float draw_alpha;                       /* 3c */
    float force;                            /* 40  0 to 1: the more, the higher and wider, and the more it flickers */
    float transparency;                     /* 44 these two belong to sgMathNoise1f */
    float tp_add;                           /* 48 */
    float anime_count;                      /* 4c */
    float appear_time;                      /* 50 seconds of its three phases */
    float keep_time;                        /* 54 */
    float fade_time;                        /* 58 */
    float time_count;                       /* 5c in this phase */
    short anime;                            /* 60 the picture's number */
    char textype;                           /* 62  FLAME_TEX_... (en_particle.c): 0, 1: flame, 2: torch */
    char fade_mode;                         /* 63  0: appears, 1: stays, 2: fades, -1: has not begun */
} EnemyParticleFlame;
typedef struct {
    float move[3];                          /* 00 a second */
    float transparency;                     /* 0c */
    int anime;                              /* 10 */
    float anime_count;                      /* 14 */
} EnemyParticleSpark;
typedef struct EnemyParticle {
    float pos[3];                           /* 00 */
    EnemyParticleType type;                 /* 0c */
    struct EnemyParticle *next;             /* 10 */
    struct EnemyParticleList *plist;        /* 14 the list it is in */
    union {
        EnemyParticleFlame flame;           /* 18 */
        EnemyParticleSpark spark;           /* 18 */
    } u;                                    /* `u` is ours */
} EnemyParticle;                            /* 0x7c bytes */
typedef struct EnemyParticleList {
    EnemyParticle *top;                     /* 0 */
    sgBone *parent;                         /* 4 where they burn */
} EnemyParticleList;

void EnemyParticleInit(void);
void EnemyParticleAllDestruct(void);
void EnemyParticleListConstruct(EnemyParticleList *ppl, sgBone *parent);
EnemyParticle *EnemyParticleAllocate(EnemyParticleList *ppl);       /* 0: no room */
void EnemyParticleRemove(EnemyParticle *pp);
void EnemyParticleListChangeParent(EnemyParticleList *ppl, sgBone *parent);
void EnemyParticleListDestruct(EnemyParticleList *ppl);
void EnemyParticleFlameConstruct(EnemyParticle *pp, float width, float height, float draw_rate, float tex_rate, float fade_time, float keep_time,
                                 float appear_time, float set_time);
void EnemyParticleFlameChangeForce(EnemyParticleList *ppl, float force);        /* of all flames in the list */
void EnemyParticleFlameDestruct(EnemyParticle *pp);
void EnemyParticleFlameMove(EnemyParticle *pp);
void EnemyParticleFlameDraw(EnemyParticle *pp);
void EnemyParticleSparkConstruct(EnemyParticle *pp, float *pos, float *move, float transparency);
void EnemyParticleSparkDestruct(EnemyParticle *pp);
void EnemyParticleSparkMove(EnemyParticle *pp);
void EnemyParticleSparkDraw(EnemyParticle *pp);
void EnemyParticleToachConstruct(EnemyParticle *pp, float width, float height, float draw_rate, float fade_time, float keep_time,
                                 float appear_time, float set_time);            /* keep_time is not used */
void EnemyParticleToachChangeForce(EnemyParticleList *ppl, float force);
void EnemyParticleToachDestruct(EnemyParticle *pp);
void EnemyParticleListMoveAll(EnemyParticleList *ppl);
void EnemyParticleListDrawAll(EnemyParticleList *ppl);

/* The PS2 has 16 KB of very fast memory ("scratchpad"); here it is ordinary memory. The enemies' functions take working space from it in units
   of 16 bytes, as if from a stack, and give it back before they end. */
extern int en_scratchpad_used;                                      /* fcefac: units in use */
static __inline void *EnemyScratchAllocate(int n) { int i = en_scratchpad_used; en_scratchpad_used = i + n; return pc_scratchpad + i * 16; }
static __inline void EnemyScratchFree(int n) { en_scratchpad_used -= n; }

/* ---------------------------------------------------------------- en_control.c: the list of the enemies in the scene */
typedef struct {
    sfObj *objtop;                          /* 0 */
    sfObj *objlast;                         /* 4 */
    int num;                                /* 8 */
} EnemyControlWork;

void EnemyControlReset(void);
void EnemyControlEntry(sfObj *obj);
void EnemyControlLeave(sfObj *obj);
void EnemyControlAllDestruct(void);
int EnemyControlNumber(void);
int EnemyObjInControl(sfObj *obj);
sfObj *EnemyControlSearchObj(sfObj *obj);                           /* the one after obj; 0: the first */
sfObj *EnemyControlSearchObjKind(EnemyKind kind, sfObj *obj);
sfObj *EnemyControlSearchObjID(u32 id);

/* ---------------------------------------------------------------- en_dt.c: time */
typedef struct {
    int delta_frame;                        /* 0 */
    float frame_per_second;                 /* 4 */
    float second_per_frame;                 /* 8 */
    float reverse_delta_time;               /* c  1 / (1 + second_per_frame) */
} EnemyDeltaTime;

void EnemySetDeltaFrame(int fpi);
float EnemyFramePerSecond(void);
float EnemySecondPerFrame(void);
float EnemyReverseDT(void);                 /* 1 / (1 + seconds per frame), so 30/31 at 30 frames a second: a factor that lets a speed or a push fade */

/* ---------------------------------------------------------------- en_communication.c: messages between enemies */
typedef enum {
    ENEMY_COM_VOID, ENEMY_COM_DISCOVERY, ENEMY_COM_ATTACK, ENEMY_COM_DAMAGE, ENEMY_COM_DEAD, ENEMY_COM_GATHER
} EnemyCommunicationCommand;
typedef struct {
    sgVec4 pos;                             /* 00 */
    sfObj *obj;                             /* 10 who sent it */
    EnemyKind kind;                         /* 14 */
    EnemyCommunicationCommand com;          /* 18 */
    float time;                             /* 1c seconds it still lives. Sent with 0: heard in the next frame only */
    float dist;                             /* 20 how far it reaches */
    int id;                                 /* 24 */
} EnemyCommunication;                       /* 0x30 bytes */
typedef struct {
    sfAllocateList work_list;               /* 0 */
    int id;                                 /* c the last one given */
} EnemyCommunicationWork;

void EnemyCommunicationWorkInit(void);
void EnemyCommunicationWorkAllDestruct(void);
void EnemyCommunicationTimePasses(void);
int EnemyCommunicationSet(sfObj *obj, EnemyKind kind, EnemyCommunicationCommand com, float *pos, float dist, float time);
void EnemyCommunicationAnnulSameObj(sfObj *obj);
int EnemyCommunicationTribe(EnemyKind kind, float *pos);            /* these two give an id for the next three, or 0 */
int EnemyCommunicationSearch(EnemyKind kind, EnemyCommunicationCommand com, float *pos);
EnemyCommunicationCommand EnemyCommunicationGetCommand(int id);
void EnemyCommunicationGetPos(int id, float *pos);
sfObj *EnemyCommunicationGetObj(int id);

/* ---------------------------------------------------------------- en_event.c: things of the story that enemies wait for */
typedef enum {
    ENEMY_EVENT_STARTING, ENEMY_EVENT_WATERGHOSTAPPEAR, ENEMY_EVENT_GET_GHOSTS_KEY, ENEMY_EVENT_PEEP_END
} EnemyEventID;
void EnemyEventHappen(EnemyEventID event);
void EnemyEventClearAll(void);
void EnemyEventClear(EnemyEventID event);
int EnemyCheckEventHappen(EnemyEventID event);

/* ---------------------------------------------------------------- en_eventdrive.c: "when that is so, do this", asked at the beginning of the next
   frame */
typedef struct {
    int (*test_func)(void *);               /* 0  0: always */
    void (*exec_func)(void *, int);         /* 4  gets exec_data and the test's answer */
    void *test_data;                        /* 8 */
    void *exec_data;                        /* c */
} EnemyEventDriveData;
typedef struct {                            /* for EnemyEDChangeStep */
    sfObj *obj;                             /* 0 */
    int step;                               /* 4 */
} EnemyEventDriveChangeStepData;
typedef struct {
    sfAllocateList2 work_list;              /* 00 */
    sfAllocateList2 work_list_cs;           /* 10 */
} EnemyEventDriveWork;

void EnemyEventDriveWorkInit(void);
void EnemyEventSet(int (*test_func)(void *), void *test_data, void (*exec_func)(void *, int), void *exec_data);
void EnemyEDNextSubStep(void *obj, int result);
void EnemyEDPrevSubStep(void *obj, int result);
void EnemyEventSetChangeStep(int (*test_func)(void *), void *test_data, void *obj, int step);
void EnemyEventSetNextSubStep(int (*test_func)(void *), void *test_data, void *obj);
void EnemyEventSetPrevSubStep(int (*test_func)(void *), void *test_data, void *obj);
void EnemyEventAnnul(int (*test_func)(void *), void *test_data);
void EnemyEventDriveWorkAllDestruct(void);
void EnemyEventDriven(void);

/* ---------------------------------------------------------------- en_external.c: what the rest of the game calls */
void EnemyInit(void);
void EnemyExecute(void);
void EnemyExecuteAfter(void);
void EnemySceneInit(void);
void EnemySceneSet(void);
void EnemyDestructAll(void);

/* ---------------------------------------------------------------- en_manage.c: the enemies of all scenes, also those that are not loaded */
typedef struct {                            /* an enemy that is kept while the player is elsewhere */
    sgVec4 pos;                             /* 00 */
    sgVec4 rot;                             /* 10 */
    u32 id;                                 /* 20 */
    short kind;                             /* 24 */
    short condition;                        /* 26 */
    float hp;                               /* 28 */
    float leave_time;                       /* 2c the seconds since it died: see EnemyObjCommonWork */
    short serial;                           /* 30 its number in the stage, from 1: for destroy_flag. 0: it has none */
    char step;                              /* 32 */
    char type;                              /* 33 */
    char mode;                              /* 34 */
    char anime;                             /* 35 */
    char stage;                             /* 36 */
    char scene;                             /* 37 */
    u32 lru_point;                          /* 38 grows as long as the player does not meet it; 0: he has just met it */
    sfWork work[4];                         /* 3c for the enemy's own use: see the ...DataPreserve of each kind. Of a ghost, [0].f is down_timer, the
                                                   seconds until it gets up; en_ghost_common_control.c lets it run on */
    u32 padding;                            /* 4c */
} EnemyManageDataOne;                       /* 0x50 bytes */
#define EN_MANAGE_DATA_MAX 64
#define EN_MANAGE_BLOODPOOL_MAX 64
typedef struct {
    float pos[3];                           /* 00 */
    float size;                             /* 0c */
    char stage;                             /* 10  0: this place is free */
    char scene;                             /* 11 */
    u16 lru_point;                          /* 12 grows with each scene and each new pool since the player saw it last */
} EnemyManageBloodPoolData;                 /* 0x14 bytes */
typedef struct {                            /* goes into the saved game */
    u32 destroy_flag[32];                   /* 0000 one bit per enemy: dead for good */
    EnemyManageDataOne data[EN_MANAGE_DATA_MAX];                    /* 0080 */
    EnemyManageBloodPoolData bloodpool[EN_MANAGE_BLOODPOOL_MAX];    /* 1480 */
    u32 item_data[128];                     /* 1980 en_item.c */
    float hil_size;                         /* 1b80 how big the leeches are, 1 to 2 */
    u32 version;                            /* 1b84 */
} EnemyManageData;                          /* 0x1b90 bytes */
typedef enum {
    ENEMY_MANAGE_ENTRY_TYPE_APPEAR,
    ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT,          /* not now: its event flags or, for a remembered ghost, EnemyManageMayAppearGhost say no */
    ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL,    /* not at this level of the game */
    ENEMY_MANAGE_ENTRY_TYPE_ERASED,             /* dead for good */
    ENEMY_MANAGE_ENTRY_TYPE_ALREADY,            /* it is remembered: goes on from there */
    ENEMY_MANAGE_ENTRY_TYPE_ANOTHER_SCENE       /* it is remembered, but has gone elsewhere */
} EnemyManageEntryType;
typedef enum { EN_MOVESCENE_ALL, EN_MOVESCENE_IN_SB14_TRAIN } EnemyManageMoveSceneType;

void EnemyManageDataInit(void);
int EnemyManageCheckTableID(u32 id);
int EnemyManageIsGhostID(u32 id);
void EnemyManageFlagSet(int stage, int serial);                     /* dead for good */
int EnemyManageFlagCheck(int stage, int serial);
u32 EnemyManageGetNewID(void);
void EnemyManageSceneInit(void);
void EnemyManageSceneSet(void);
void EnemyManageSceneEnd(void);
int EnemyManageInMainStep(void);                                    /* 1: between SceneInit and SceneEnd */
#define EN_PAUSE_NO   0
#define EN_PAUSE_NOW  1                                             /* the game is paused */
#define EN_PAUSE_NEXT 2                                             /* a pause has been asked for and has not begun yet: it will within two frames */
int EnemyManageInPause(void);                                       /* an EN_PAUSE_... */
float EnemyManageStayTime(void);                                    /* seconds since the scene began */
float EnemyManageHilSize(void);                                     /* 1 to 2 */
void EnemyManageHilExpand(void);
void EnemyManageHilDeflate(void);
void *EnemyManageItemData(void);
void EnemyManageSetAdditionalSceneNumber(int scene);
int EnemyManageAdditionalSceneNumber(void);
EnemyManageEntryType EnemyManageEntry(sfObj *obj);
int EnemyManageCheckEventFlag(sfObj *obj);                          /* 1: as far as the event flags go, it may be here now */
EnemyManageDataOne *EnemyManageDataEntry(void);                     /* always gives one: if all are taken, an enemy is forgotten */
EnemyManageDataOne *EnemyManageDataAddress(u32 id);
void EnemyManageDataErase(u32 id);
void EnemyManageDataEraseDirect(EnemyManageDataOne *pe);
void EnemyManageStageEnemyDestroy(int stage);
void EnemyManageStageGhostDestroy(int stage);
void EnemyManageMoveScene(int old_scene, int new_scene, EnemyManageMoveSceneType type, float *move);
void EnemyManageDataPreserveCommon(sfObj *obj, EnemyManageDataOne *pe);
void EnemyManageDataExtractCommon(sfObj *obj, EnemyManageDataOne *pe);
void EnemyManageDataSetBloodPool(float *pos, float size);
void EnemyManageDataSave(EnemyManageData *adr);
void EnemyManageDataLoad(EnemyManageData *adr);
void EnemyManageExecute(void);
void EnemyManageLeaveExec(EnemyManageDataOne *pe);
int EnemyManageMayAppearGhost(EnemyManageDataOne *pe, int scene);   /* 1: it may go to that scene, or be there if it is its own */
int EnemyCheckAppearFat(void);
#define EN_GHOST_FINISH_NO   0
#define EN_GHOST_FINISH_YES  1                                      /* the sword will pin it down */
#define EN_GHOST_FINISH_LATE 2                                      /* it is getting up already; never given */
int EnemyGhostFinish(sfObj *obj);                                   /* an EN_GHOST_FINISH_... */
void EnemyGhostRemoveSword(sfObj *obj);
int EnemyGhostCheckFinish(sfObj *obj);
int EnemyGhostCheckRemoveSword(sfObj *obj);
int EnemyEDGhostCheckFinish(void *obj);
void EnemyGhostIgnoreFinishAndRemove(sfObj *obj);

/* ---------------------------------------------------------------- en_table.c: the functions of each kind of enemy. The type name is the
   prototype's */
typedef struct {
    void (*func)(sfObj *);
    void (*cnst)(sfObj *);
    void (*dest)(sfObj *);
    void (*rend)(sfObj *);
} EnemyKindTable;
EnemyKindTable *EnemyKindTableGetAddress(int kind);

/* ---------------------------------------------------------------- en_kind.c, en_effect_obj.c, ghost/en_ghost_common.c */
void EnemyKindExecuteWaiting(EnemyManageDataOne *data, EnemyKind kind);
void EnemyKindDataPreserve(sfObj *obj, EnemyKind kind);
int EnemyIsGhost(EnemyKind kind);
int EnemyCanSprout(EnemyKind kind);

/* ---------------------------------------------------------------- en_math.c: angles are about the y axis, 0 is +z; y points down */
typedef struct {                            /* for EnemyEDMeasureTargetNearXZ */
    float *pos;                             /* 0 */
    float *target;                          /* 4 */
    float dist;                             /* 8 */
} EnemyMeasureTargetData;

extern const float en_vector_unit_y_minus[4];
/* turns by that many degrees; aligned: EnemyEffectDrawBoard shows it */
extern const sgVec4 en_quat_rot_y_30, en_quat_rot_y_60, en_quat_rot_y_90, en_quat_rot_y_150, en_quat_rot_y_270, en_quat_rot_y_300, en_quat_rot_y_330;
extern const sgVec4 en_quat_rot_x_45, en_quat_rot_x_90, en_quat_rot_x_270, en_quat_rot_x_300, en_quat_rot_z_90;

void EnemySinCosEasy(float *vec, int n, int div);                   /* the direction n / div of a circle */
float EnemyCosEasy(float angle);
float EnemyAddAngle(float r, float a);
float EnemyCloseToTarget(float base, float target, float limit);
float EnemyCloseToTargetAngle(float base, float target, float limit);
void EnemyAngleToVector(float *vec, float angle);
float EnemyVectorToAngle(float *vec);
float EnemyVectorToAngleWithRot(float *vec, float *rot);
void EnemyQuatToVectorZ(float *vec, float *rot);                    /* where the rotated z axis points: forward */
void EnemyQuatToVectorY(float *vec, float *rot);
void EnemyQuatToVectorX(float *vec, float *rot);
float EnemyQuatToAngle(float *rot);
void EnemyQuatToAngleZXY(float *rotv, float *rot);
void EnemyQuatToAngleZYX(float *rotv, float *rot);
void EnemyQuatCompensateByRotZ(float *dst, float *src);
void EnemyCalcRotFrontVector(float *rot, float *vec);
void EnemyCalcRotFrontHorizontalVector(float *rot, float *vec);
void EnemyCalcRotUpperVector(float *rot, float *vec);
void EnemyCalcRotLowerVector(float *rot, float *vec);
void EnemyCalcTrackBallMove(float *rot, float *move, float radius, float *normal);
u32 EnemyCalcColor(float *cv, u32 color);
void EnemyCalcVerticalVector(float *vec, float *normal);
void EnemyCalcVerticalHorizontalVector(float *vec, float *normal);
void EnemyCalcCylinderCurvePoint(float *dst, float *normal, float *src, float *point, float *center);
void EnemyCalcDrumCurvePoint(float *dst, float *normal, float *src, float *point, float *center, float *dir);
float EnemyCalcDirDiff(float *vec, float *rot);
float EnemyMeasureTargetDir(float *target, float *pos);
float EnemyMeasureTargetDist(float *target, float *pos);
float EnemyMeasureTargetDistSq(float *target, float *pos);          /* Sq: the square */
float EnemyMeasureTargetDistXZ(float *target, float *pos);          /* XZ: without the height */
float EnemyMeasureTargetDistXZSq(float *target, float *pos);
float EnemyCalcIntersectionLineAndPerpendicular(float *intersection, float *sp, float *ep, float *pos);
int EnemyEDMeasureTargetNearXZ(void *data);                         /* data: an EnemyMeasureTargetData */
int EnemyLimitVector(float *vec, float limit);
int EnemyQuatLimitAngle(float *dst, float *src, float limit);
int EnemyQuatLerpLimitAngle(float *dst, float *src, float *target, float limit);
int EnemyQuatLerpLimitAngleV(float *dst, float *src, float *target, float limit);
int EnemyWhichRightOrLeft(float *vec, float *rot);
void EnemyRandomVector(float *vec);
void EnemyRandomVectorWithPlane(float *vec, float *normal);
void EnemyRandomVectorInCircleWithPlane(float *vec, float *normal);
void EnemyTurnToTargetHorizontal(float *rot, float *pos, float *target, float rate);
void EnemyTurnToTargetHorizontalLimitAngle(float *rot, float *pos, float *target, float angle);

/* ---------------------------------------------------------------- en_modeldata.c: the files of models, textures, shadows, animations */
int EnemyModelDataID(EnemyKind kind, int type);                     /* ID: a file's number, 0: none; Address: its contents, 0: none */
int EnemyModelTextureID(EnemyKind kind, int type);
int EnemyModelShadowID(EnemyKind kind, int type);
int EnemyModelAnimeID(EnemyKind kind, int type, int anime);
int EnemyItemModelDataID(int item_kind);                            /* item_kind: a GameItem (player.h) */
int EnemyItemTextureDataID(int item_kind);
int EnemyWeaponModelDataID(int item_kind);
int EnemyWeaponTextureDataID(int item_kind);
int EnemyWeaponShadowDataID(int item_kind);
void *EnemyModelDataAddress(EnemyKind kind, int type);
void *EnemyModelTextureDataAddress(EnemyKind kind, int type);
void *EnemyModelShadowDataAddress(EnemyKind kind, int type);
void *EnemyModelAnimeDataAddress(EnemyKind kind, int type, int anime);
void *EnemyWeaponModelDataAddress(int item_kind);
void *EnemyWeaponTextureDataAddress(int item_kind);
void *EnemyWeaponShadowDataAddress(int item_kind);

/* ---------------------------------------------------------------- en_packet.c: what the effects are drawn with */
typedef enum {                              /* texture/en_texture.c */
    EN_TEX_ID_COALTAR, EN_TEX_ID_GHOSTSTAIN, EN_TEX_ID_CELL, EN_TEX_ID_CELL2, EN_TEX_ID_MUCUS, EN_TEX_ID_CRUSH_HIL, EN_TEX_ID_EARTHWORM,
    EN_TEX_ID_EARTHWORM2, EN_TEX_ID_EARTHWORM3, EN_TEX_ID_EARTHWORM4, EN_TEX_ID_BLOODPOOL, EN_TEX_ID_FLAME1, EN_TEX_ID_FLAME2, EN_TEX_ID_TOACH,
    EN_TEX_ID_FIRE, EN_TEX_ID_FIRELIGHT, EN_TEX_ID_WALL, EN_TEX_ID_MAX
} EnemyTexIdentity;
typedef struct {                            /* en_effect.c, texture/en_texture.c */
    struct { float S, T; } st[2];           /* 00 left upper and right lower corner of the part of the texture that is drawn */
    EnemyTexIdentity texid;                 /* 10 */
    u32 clamp;                              /* 14 the PS2's CLAMP register, here cut to 32 bits; nobody reads it on the PC */
    int rotate;                             /* 18 */
} EnemyTexParameter;                        /* 0x1c bytes */
typedef struct {                            /* a point as EnemyPacketSpkMakeData... gives it */
    float u, v;                             /* 00 */
    u32 col;                                /* 08 */
    float x, y, z, w;                       /* 0c  x, y: 2048, 2048 is the screen's middle; w: depth */
} EnemyPacketPoint;                         /* 0x1c bytes */

void EnemyPacketWorkInit(void);                                     /* empty on the PC */
void EnemyPacketWorkAllDestruct(void);
void EnemyDrawPre(void);
void EnemyDrawPost(void);
sgSpkWork *EnemyPacketWorkAddress(void);
void EnemyPacketWorkFix(void);
void EnemyPacketWorkDiscard(void);
void EnemyDrawEnvStore(void);
void EnemyDrawEnvSet(void *base_addr);
u32 EnemyDrawEnvSize(void);
float *EnemyCameraPos(void);
float *EnemyCameraRot(void);
int EnemyCalcFog(float q);                                          /* 0 to 255 */
void EnemyPacketClipReset(void);
int EnemyPacketRotTransPersAndClip(float *dst, float *vertex);      /* these: 1: cannot be drawn */
int EnemyPacketRotTransPersAndClipBillboard(float (*dst)[4], float *vertex, float w, float h);          /* fills dst[0] to dst[4] */
int EnemyPacketRotTransPersAndClipHorizontalLine(float (*dst)[4], float *vertex, float w);              /* dst[0] to dst[2] */
int EnemyPacketSpkSetData(float *vertex, u32 color, EnemyTexParameter *ptex, int num, pcVertex *out);
int EnemyPacketSpkSetDataByST(float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t, pcVertex *out);
int EnemyPacketSpkMakeDataByST(sgSpkWork *pkw, float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t, EnemyPacketPoint *out);
int EnemyPacketSpkMakeDataOnlyByST(EnemyPacketPoint *out, float *vertex, u32 color, EnemyTexParameter *ptex, float s, float t);
int EnemyPacketClipCheck(void);                                     /* 1: no point since ClipReset was on the screen */

/* ---------------------------------------------------------------- en_effect.c: draws the effects */
void EnemyEffectWorkInit(void);
void EnemyEffectDrawStuckPolygonWithRot(float *center, float *normal, float width, float height, float rotate, EnemyTexParameter *tex, u32 color,
                                        int mode);      /* a board on a wall or the floor; mode is not used on the PC */
/* a strip along a line of points on a wall (Sub: taken off the picture); -1: it could not be drawn */
int EnemyEffectDrawBoardParallelWithWall(float vlist[][4], int vnum, float *normal, float *def, float width, float float_height,
                                         EnemyTexParameter *tex, u32 rgba);
int EnemyEffectDrawBoardParallelWithWallSub(float vlist[][4], int vnum, float *normal, float *def, float width, float float_height,
                                            EnemyTexParameter *tex, u32 rgba);
void EnemyEffectDrawBoard(float *center, float *rot, float w, float h, EnemyTexParameter *tex, u32 rgba);
void EnemyEffectDrawBoardThinEdge2(float *center, float *rot, float w, float h, float margin, EnemyTexParameter *tex, u32 rgba1, u32 rgba2);
void EnemyEffectDrawParallelogramThinEdge(float *center, float *rot, float w, float h, float left_gap, float right_gap, float margin,
                                          EnemyTexParameter *tex, u32 rgba);
void EnemyEffectDrawBillboard(float *center, float w, float h, EnemyTexParameter *tex, u32 rgba, int sotenvid);     /* faces the camera */
void EnemyEffectDrawBlinds(float (*center)[4], float w, int div, EnemyTexParameter *tex, u32 rgba, int sotenvid);   /* a strip that faces it */
enum {                                      /* how a string's width lies at pos2 (dir); at pos1 it is always upright */
    EN_STRING_FLAT,                         /* 0 level, across the string */
    EN_STRING_UPRIGHT,                      /* 1 */
    EN_STRING_ALONG,                        /* 2 level, along the string */
    EN_STRING_DIR = 3,                      /* these three */
    EN_STRING_TWISTED = 4                   /* added to them: the edges change sides on the way */
};
void EnemyEffectDrawString(float *pos1, float *pos2, float width, int dir, float alpha, EnemyTexParameter *tex);
void EnemyEffectDrawSnappedString(float *pos1, float *pos2, float width, int dir, float snap_rate, float alpha, EnemyTexParameter *tex);
/* a net of width_div x height_div points, on a plane, around a cylinder or a drum; sheet textures (tex, alpha) over each other */
void EnemyEffectDrawTexture(float *center, float *normal, float *width, float *height, int width_div, int height_div, float *alpha,
                            EnemyTexParameter *tex, int sheet);
void EnemyEffectDrawTextureOnCylinder(float *center, float *normal, float *c_center, float *width, float *height, int width_div,
                                      int height_div, float *alpha, EnemyTexParameter *tex, int sheet);
void EnemyEffectDrawTextureOnDrum(float *center, float *normal, float *c_center, float *c_dir, float *width, float *height, int width_div,
                                  int height_div, float *alpha, EnemyTexParameter *tex, int sheet);

/* ---------------------------------------------------------------- en_parameter.c, enemy_parameter.c: how strong an enemy is */
enum {                                      /* named after the functions */
    EN_PARAM_HP, EN_PARAM_ENDURANCE, EN_PARAM_AUTO_RECOVER, EN_PARAM_MOVE_SPEED, EN_PARAM_MOVE_SPEED2, EN_PARAM_ATTACK_POINT,
    EN_PARAM_ATTACK_POINT2, EN_PARAM_ATTACK_POINT3, EN_PARAM_DAMAGE_RANGE, EN_PARAM_EXTENT_DAMAGE, EN_PARAM_MAX
};
typedef struct { float work[EN_PARAM_MAX]; } EnemyParameter;

EnemyParameter *EnemyParameterDataPtrGet(void);
float EnemyParameterHP(EnemyKind kind, int type);                   /* all for the game's level now; 0 if there is no such type */
float EnemyParameterEndurance(EnemyKind kind, int type);
float EnemyParameterAutoRecover(EnemyKind kind, int type);
float EnemyParameterMoveSpeed(EnemyKind kind, int type);
float EnemyParameterMoveSpeed2(EnemyKind kind, int type);
float EnemyParameterAttackPoint(EnemyKind kind, int type, int n);   /* n: which attack, 1 to 3; not an EN_PARAM_... Others give attack 1 */
float EnemyParameterDamageRange(EnemyKind kind, int type);
float EnemyParameterExtentDamage(EnemyKind kind, int type);

/* ---------------------------------------------------------------- en_playerinfo.c: the people the enemies hunt */
typedef enum {                              /* one signed byte on the PS2 */
    ENEMY_PLAYER_TYPE_PLAYER,               /* Henry */
    ENEMY_PLAYER_TYPE_HEROINE,              /* Eileen */
    ENEMY_PLAYER_TYPE_NPC,                  /* Cynthia, in the subway */
    ENEMY_PLAYER_TYPE_MAX,
    ENEMY_PLAYER_TYPE_NOTHING = -1
} EnemyPlayerType;
typedef struct {
    sgVec4 compel_move;                     /* 00 how far the enemies have pushed them in this frame; only Henry is really moved by it */
    BattleHit *battle_hit;                  /* 10 Henry's weapon, if it can hurt now (not spray and stun gun); of the others always 0 */
    float eye_height;                       /* 14 below 0: y points down */
    float ceiling_height;                   /* 18 nobody asks */
} EnemyPlayerInfo;                          /* 0x20 bytes */
typedef struct { EnemyPlayerInfo pi[ENEMY_PLAYER_TYPE_MAX]; } EnemyPlayerInfoWork;
typedef struct {                            /* for EnemyEDPlayerDirThisSide and OtherSide */
    float *pos;                             /* 0 */
    float angle;                            /* 4 */
    EnemyPlayerType type;                   /* 8 */
} EnemyPlayerDirectionDifferentData;

void EnemyGetPlayerInfo(void);
float *EnemyGetPlayerPos(EnemyPlayerType type);
float *EnemyGetPlayerRot(EnemyPlayerType type);
float EnemyGetPlayerDir(EnemyPlayerType type);
float *EnemyGetPlayerEyePos(EnemyPlayerType type);
float EnemyGetPlayerEyeHeight(EnemyPlayerType type);
float *EnemyGetPlayerEyeDir(EnemyPlayerType type);
float EnemyGetPlayerFloorHeight(EnemyPlayerType type);
float EnemyGetPlayerHPRate(EnemyPlayerType type);
float *EnemyGetPlayersWeaponPos(EnemyPlayerType type);
float *EnemyGetPlayerCompelMove(EnemyPlayerType type);
int EnemyIsPlayerExistence(EnemyPlayerType type);
/* what the next three return */
#define EN_FIGHT_NO    0
#define EN_FIGHT_THIS  1                                            /* yes, and obj is his target */
#define EN_FIGHT_OTHER 2                                            /* yes, but his target is another, or he has none */
int EnemyIsPlayerFighting(EnemyPlayerType type, sfObj *obj);        /* he holds his weapon up, or attacks */
int EnemyIsPlayerAttacking(EnemyPlayerType type, sfObj *obj);
int EnemyIsPlayerStrengthAttacking(EnemyPlayerType type, sfObj *obj);
int EnemyIsPlayerInvincible(EnemyPlayerType type);
int EnemyIsPlayerRunning(EnemyPlayerType type);
int EnemyIsPlayerStealthily(EnemyPlayerType type);
int EnemyIsPlayerAvoiding(EnemyPlayerType type);
int EnemyIsPlayerInAction(EnemyPlayerType type);
int EnemyIsPlayerCharging(EnemyPlayerType type);
int EnemyIsPlayerInDamage(EnemyPlayerType type);
int EnemyIsPlayerDead(EnemyPlayerType type);
int EnemyIsPlayerInEvent(void);
int EnemyMayAttackPlayer(EnemyPlayerType type);
int EnemyDoPlayerHaveSpear(void);
int EnemyCheckPlayerArrival(EnemyPlayerType type, float *pos, float check_height);
int EnemyCheckPlayerInSamePartition(EnemyPlayerType type, float *pos);
int EnemyGetPlayersWeapon(EnemyPlayerType type);                    /* a GameItem */
int EnemyIsPlayerWeaponGun(EnemyPlayerType type);
int EnemyIsPlayerWeaponAiming(EnemyPlayerType type);
float EnemyGetPlayerDirDiff(EnemyPlayerType type, float *pos);
float EnemyGetPlayerDirDiffXZ(EnemyPlayerType type, float *pos);
float EnemyGetPlayerDirDiff2XZ(EnemyPlayerType type, float *dir);
void *EnemyGetPlayerCharacter(EnemyPlayerType type);
int EnemyCheckPlayerObj(sfObj *obj);                                /* 0 if obj is Henry's, else -1 */
void *EnemyGetPlayerCollideObj(EnemyPlayerType type);
EnemyPlayerType EnemyCheckPlayerCollideObj(void *cld);
EnemyPlayerType EnemySearchNearestPlayer(float *pos);
EnemyPlayerType EnemySearchNearestPlayerWithHit(float *pos);
float EnemyPlayerDistance(sfObj *obj, EnemyPlayerType type);
float EnemyPlayerDistanceXZ(sfObj *obj, EnemyPlayerType type);
float EnemyPlayerDistanceY(sfObj *obj, EnemyPlayerType type);
float EnemyPlayerDirection(sfObj *obj, EnemyPlayerType type);
int EnemyEDPlayerDirThisSide(void *data);                           /* data: an EnemyPlayerDirectionDifferentData */
int EnemyEDPlayerDirOtherSide(void *data);
void EnemyPlayerPush(EnemyPlayerType type, float *move);
void EnemyPlayerTurn(EnemyPlayerType type, float *rot);
void EnemyPlayerTurnAngle(EnemyPlayerType type, float rot);
int EnemyActionLevelNow(void);                                      /* the game's level, 1 to 3: easy, normal, hard */
int EnemyActionLevelNowShift(void);                                 /* the same as a bit */
int EnemyActionLevelIsOverNormal(void);
int EnemyIsGameOver(void);

/* ---------------------------------------------------------------- en_sound.c. T: at the enemy; X: not remembered as its current sound; Fix: at
   volume -1: distance does not matter */
typedef enum {
    EN_SOUND_TYPE_FOOTSTEPS, EN_SOUND_TYPE_BUZZ, EN_SOUND_TYPE_MUCUS, EN_SOUND_TYPE_JINMEN, EN_SOUND_TYPE_HYENA, EN_SOUND_TYPE_MMZ,
    EN_SOUND_TYPE_MUSH, EN_SOUND_TYPE_TWINS, EN_SOUND_TYPE_FLAMES, EN_SOUND_TYPE_WHEEL, EN_SOUND_TYPE_MAX
} EnemySoundType;
#define EN_SOUND_RANK_NONE 0x10000          /* does not take part */
typedef struct {
    EnemySoundType sound_type;              /* 00 */
    float fadein_speed;                     /* 04 per second */
    float fadeout_speed;                    /* 08 */
    int call_no[];                          /* 0c as many as are heard at once */
} EnemySoundTypeControlData;
typedef struct EnemySoundTypeControl {      /* a sound that many enemies of a kind make: only a few are heard, meant to be the nearest (but see
                                               control_handle) */
    sfObj *obj;                             /* 00 */
    EnemySoundTypeControlData *data;        /* 04 */
    int rank;                               /* 08  0: the nearest to the player */
    int sound_rank;                         /* 0c which one of data->call_no it plays */
    int slot;                               /* 10  -1: silent */
    float volume;                           /* 14 */
    float base_volume;                      /* 18 the volume it begins with and never exceeds */
    struct EnemySoundTypeControl *next;     /* 1c */
    struct EnemySoundTypeControl *prev;     /* 20 */
} EnemySoundTypeControl;                    /* 0x24 bytes */

void EnemySoundWorkInit(void);
void EnemySoundWorkAllDestruct(void);
int EnemySoundCall(int call_no, float vol, float *pos);             /* these give the slot, or -1 */
int EnemySoundCallT(sfObj *obj, int call_no);                       /* stops the enemy's last sound first, and remembers this one as its last */
int EnemySoundCallTX(sfObj *obj, int call_no);                      /* only plays it: the last one goes on and stays the one that is remembered */
int EnemySoundCallTR(sfObj *obj, int call_no, float time);          /* not again within `time` seconds */
int EnemySoundCallFixT(sfObj *obj, int call_no);
int EnemySoundCallFixTX(sfObj *obj, int call_no);
void EnemySoundCallChange(int call_no, int slot, float vol, float *pos);
void EnemySoundCallChangeT(sfObj *obj, int call_no, int slot);
void EnemySoundCallDelayT(sfObj *obj, int call_no, float delay);
void EnemySoundCallDelayFixT(sfObj *obj, int call_no, float delay);
void EnemySoundCallFinishT(sfObj *obj, int call_no);                /* for finishing attacks */
void EnemySoundCallFinishFixT(sfObj *obj, int call_no);
void EnemySoundStop(int call_no, int slot);
void EnemySoundADXStart(int call_no, float volume);                 /* ADX: long sounds from the disc */
void EnemySoundADXPause(int call_no);
void EnemySoundADXRestart(int call_no);
void EnemySoundADXStop(int call_no);
void EnemySoundADXStopSudden(int call_no);
void EnemySoundADXChange(int call_no, float volume, float *pos);
int EnemySoundADXCheckPlayNow(int call_no);
int EnemySoundCheckFinish(void);
void EnemySoundCallFootStep(float *pos, float volume);
void EnemySoundTypeEntry(sfObj *obj, EnemySoundType type);
void EnemySoundTypeRemove(sfObj *obj, EnemySoundType type);
void EnemySoundTypeRemoveAll(sfObj *obj);
int EnemySoundTypeRank(sfObj *obj, EnemySoundType type);
EnemySoundTypeControl *EnemySoundTypeControlConstruct(sfObj *obj, EnemySoundTypeControlData *data);
void EnemySoundTypeControlDestruct(EnemySoundTypeControl *pstc);
void EnemySoundTypeChangeVolume(sfObj *obj, EnemySoundType type, float volume);
void EnemySoundHandle(void);                                        /* once per frame */

/* ---------------------------------------------------------------- en_stage.c: what the enemies ask about the place they are in */
typedef struct { float x_mini, y_mini, z_mini, x_max, y_max, z_max; } EnemyAreaBox;

int EnemyGetDrumCenterPos(float *center, float *line, float *pos);              /* always 0 */
void EnemyStageDataInit(void);                                      /* empty on the PC */
int EnemyNowStage(void);                                            /* GAME_STAGE_... */
int EnemyNowScene(void);
/* a scene's floor, for the ghosts: from 1, or one of these two */
#define GHOST_FLOOR_ANY  0                                          /* open to ghosts of every floor */
#define GHOST_FLOOR_NONE (-1)                                       /* closed to them */
int EnemyGetFloorNumber(int scene);
int EnemyGetPartitionInScene(float *pos);
float EnemyGetBottomHeightInScene(void);
float EnemyGetAbyssHeightInScene(void);
int EnemyCheckInMovableRange(float *pos);
int EnemyCheckDoNotEnterAreaInScene(float *pos);
EnemyAreaBox *EnemyGetDoNotEnterAreaInScene(int index);
int EnemyMayBalloon(float *pos, float *height);
int EnemyMayShowShadowInScene(EnemyKind kind);
int EnemyCanSproutInScene(void);
float EnemyGetGhostWaitTime(void);
int EnemyCheckGhostTrap(float *dst, float *pos);
float EnemyGetWallThickness(float *pos);
int EnemyGetCylinderCenterPos(float *pos);
int EnemyGetDoorNumber(void);
void EnemyGetDoorPos(int num, float *pos);                          /* pos[3]: the direction */
void EnemyDoorOpen(int num);
void EnemyDoorClose(int num);
int EnemyIsDoorOpen(int num);
int EnemyIsDoorClose(int num);
float EnemyGetPlayerAppearDoorPosAndRot(float *pos);                /* gives the direction */
#define EN_DOOR_SOUND_OPEN  0
#define EN_DOOR_SOUND_CLOSE 1
int EnemyGetPlayerAppearDoorSound(int type);                        /* type: EN_DOOR_SOUND_... */
int EnemyGetLostItemPosNum(void);
void EnemyGetLostItemPos(int num, float *pos);
void EnemyTransToGlobalPos(float *global_pos, float *local_pos);
void EnemyTransToLocalPos(float *local_pos, float *global_pos);
int EnemyCheckUseTexInStage(int texid);                             /* texid: an EnemyTexIdentity */
int EnemyStageTestCheckUseTex(int texid);

/* stages/en_stage_*.c: the same questions for one stage; only en_stage.c asks. The parameters are as en_stage.c gives them */
int EnemyStageSubwayGetFloorNumber(int scene);
int EnemyStageForestGetFloorNumber(int scene);
int EnemyStageWaterGetFloorNumber(int scene);
int EnemyStageBuildingGetFloorNumber(int scene);
int EnemyStageHomeGetFloorNumber(int scene);
int EnemyStageHospitalGetFloorNumber(int scene);
int EnemyStageSubwayGetPartitionInScene(float *pos, int scene);
int EnemyStageBuildingGetPartitionInScene(float *pos, int scene);
float EnemyStageSubwayGetBottomHeightInScene(int scene);
float EnemyStageForestGetBottomHeightInScene(int scene);
float EnemyStageWaterGetBottomHeightInScene(int scene);
float EnemyStageBuildingGetBottomHeightInScene(int scene);
float EnemyStageHomeGetBottomHeightInScene(int scene);
float EnemyStageHospitalGetBottomHeightInScene(int scene);
float EnemyStagePastHomeGetBottomHeightInScene(int scene);
float EnemyStageSubwayGetAbyssHeightInScene(int scene);
float EnemyStageForestGetAbyssHeightInScene(int scene);
float EnemyStageWaterGetAbyssHeightInScene(int scene);
float EnemyStageBuildingGetAbyssHeightInScene(int scene);
float EnemyStageHomeGetAbyssHeightInScene(int scene);
float EnemyStageHospitalGetAbyssHeightInScene(int scene);
float EnemyStagePastHomeGetAbyssHeightInScene(int scene);
int EnemyStage3ldkCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageSubwayCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageForestCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageWaterCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageBuildingCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageHomeCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageHospitalCheckInMovableRangeInScene(float *pos, int scene);
int EnemyStageLastCheckInMovableRangeInScene(float *pos, int scene);
EnemyAreaBox *EnemyStageSubwayDoNotEnterArea(int scene, int index);
EnemyAreaBox *EnemyStageBuildingDoNotEnterArea(int scene, int index);
EnemyAreaBox *EnemyStageHospitalDoNotEnterArea(int scene, int index);
EnemyAreaBox *EnemyStagePastHomeDoNotEnterArea(int scene, int index);
int EnemyStageWaterMayBalloon(float *pos, float *height, int scene);
int EnemyStageSubwayMayShowShadowInScene(int scene, EnemyKind kind);
int EnemyStageWaterMayShowShadowInScene(int scene, EnemyKind kind);
int EnemyStageBuildingMayShowShadowInScene(int scene, EnemyKind kind);
int EnemyStageWaterCanSproutInScene(int scene);
float EnemyStageWaterGetGhostWaitTime(int scene);
float EnemyStageBuildingGetGhostWaitTime(int scene);
int EnemyStageSubwayCheckGhostTrap(float *dst, float *pos, int scene);
float EnemyStageSubwayGetWallThickness(float *pos, int scene);
float EnemyStageForestGetWallThickness(float *pos, int scene);
float EnemyStageWaterGetWallThickness(float *pos, int scene);
float EnemyStageBuildingGetWallThickness(float *pos, int scene);
float EnemyStageHomeGetWallThickness(float *pos, int scene);
float EnemyStageHospitalGetWallThickness(float *pos, int scene);
int EnemyStageWaterGetCylinderCenterPos(float *pos, int scene);
int EnemyStageHospitalGetDoorNumber(int scene);
void EnemyStageHospitalDoorOpen(int scene, int num);
void EnemyStageHospitalDoorClose(int scene, int num);
int EnemyStageHospitalIsDoorOpen(int scene, int num);
int EnemyStageHospitalIsDoorClose(int scene, int num);
float EnemyStageForestGetPlayerAppearDoorPosAndRot(float *pos, int scene);
float EnemyStageWaterGetPlayerAppearDoorPosAndRot(float *pos, int scene);
int EnemyStageBuildingGetLostItemPosNum(int scene);
void EnemyStageBuildingGetLostItemPos(int num, float *pos, int scene);
int EnemyStage3ldkCheckUseTexInScene(int texid, int scene);
int EnemyStageSubwayCheckUseTexInScene(int texid, int scene);
int EnemyStageForestCheckUseTexInScene(int texid, int scene);
int EnemyStageWaterCheckUseTexInScene(int texid, int scene);
int EnemyStageBuildingCheckUseTexInScene(int texid, int scene);
int EnemyStageHomeCheckUseTexInScene(int texid, int scene);
int EnemyStageHospitalCheckUseTexInScene(int texid, int scene);
int EnemyStageLastCheckUseTexInScene(int texid, int scene);

/* ---------------------------------------------------------------- en_item.c: what enemies rob, leave behind and hold. `item`, `kind`: a GameItem
   (player.h) */
void EnemyItemInit(void);
int EnemyCanRobItem(int item_kind);
int EnemyIsItemWithModel(int item_kind);
int EnemyMyItem(sfObj *obj);                                        /* what it has robbed; 0: nothing */
int EnemyMyItemSet(sfObj *obj, int item);
void EnemyMyItemVanish(sfObj *obj);
int EnemyRobItem(sfObj *obj);                                       /* robs the player, if it succeeds: gives what it took, or 0 */
void EnemyRobbedItemAllLost(void);
int EnemyLeftItemSet(int kind, float *pos, float *rot);             /* these three: 0: not possible */
int EnemyLeftItemSetForce(int kind, float *pos, float *rot);
int EnemyLostItemSet(int kind);                 /* remembers the item as lost, for EnemyLostItemReplace; 0: the list is full */
void EnemyLostItemReplace(void);                                    /* puts lost things into the scene */
sfObj *EnemyItemObjConstruct(int kind);
void EnemyItemObjSetParentBone(sfObj *obj, sgBone *parent);
void EnemyItemObjDestruct(sfObj *obj);
void EnemyItemObjDraw(sfObj *obj);
void EnemyItemObjHidden(sfObj *obj);

/* ---------------------------------------------------------------- en_sense.c: seeing, feeling, smelling */
typedef enum { EN_SENSE_RES_NOTHING, EN_SENSE_RES_FOUND } EnemySenseResultType;
typedef enum {                              /* what EnemyEDSenseTest waits for: that he is noticed, or no longer */
    EN_SENSE_TYPE_SIGHT_OF_PLAYER, EN_SENSE_TYPE_SIGHT_OF_PLAYER_XZ, EN_SENSE_TYPE_NOSIGHT_OF_PLAYER, EN_SENSE_TYPE_NOSIGHT_OF_PLAYER_XZ
} EnemySenseType;
typedef struct {
    sgVec4 pos;                             /* 00 where it is that was sensed */
    EnemySenseResultType type;              /* 10 */
    float level;                            /* 14 sight: the square of the distance; smell: the distance */
    sfObj *obj;                             /* 18 smell: the thing (EnemyEffectObj...) */
} EnemySenseResult;                         /* 0x20 bytes */
typedef struct {                            /* for EnemyEDSenseTest */
    EnemySenseResult result;                /* 00 */
    float *pos;                             /* 20 */
    float *rot;                             /* 24 */
    float dist_limit;                       /* 28 how far it sees */
    float dist_limit2;                      /* 2c nearer than this it notices him without seeing him */
    float angle_limit;                      /* 30 */
    float check_height;                     /* 34 added to the player's eye height; below 0: higher */
    EnemySenseType type;                    /* 38 */
    EnemyPlayerType player;                 /* 3c */
} EnemySenseData;                           /* 0x40 bytes */

void EnemySenseWorkInit(void);
void EnemySenseTimePasses(void);                                    /* empty on the PC */
EnemySenseResultType EnemySenseSightOfPlayer(EnemySenseResult *res, EnemyPlayerType player, float *pos, float *rot, float dist, float angle);
EnemySenseResultType EnemySenseSightOfPlayerXZ(EnemySenseResult *res, EnemyPlayerType player, float *pos, float *rot, float dist, float angle);
EnemySenseResultType EnemySenseFeelPlayer(EnemySenseResult *res, EnemyPlayerType player, float *pos, float dist);
EnemySenseResultType EnemySenseFeelPlayerXZ(EnemySenseResult *res, EnemyPlayerType player, float *pos, float dist);
EnemySenseResultType EnemySenseSmellOfBlood(EnemySenseResult *res, sfObj *obj, float dist);
EnemySenseResultType EnemySenseSmellOfTerritory(EnemySenseResult *res, sfObj *obj, float dist);
float EnemySenseGetBloodRange(EnemySenseResult *res);
int EnemyEDSenseTest(void *sense_data);
EnemySenseData *EnemySenseDataWorkGet(void);                        /* memory for one, until ...Free or the scene's end */
void EnemySenseDataWorkFree(EnemySenseData *pwork);
void EnemySenseDataWorkAllDestruct(void);

/* ---------------------------------------------------------------- en_search.c: ways, and points to appear at and to warp to */
typedef enum { ENEMY_PATH_STAGE, ENEMY_PATH_DETAIL } EnemySearchPathType;   /* from room to room (nobody asks for it); through one room */
typedef struct {
    union {
        sfPathPoint pathpoint;              /* 00 a point of a way, or where a ghost appears */
        sgVec4 pos;                         /* 00 a point to warp to */
    };
    int type;                               /* 10 a sfPathType: where it comes from */
    int index;                              /* 14 */
    int available;                          /* 18  0: holds nothing */
} EnemySearchPoint;                         /* 0x20 bytes */
typedef struct {                            /* a way */
    sfPath path;                            /* 000 */
    sgVec4 start;                           /* 210 */
    sgVec4 goal;                            /* 220 */
    EnemySearchPathType type;               /* 230 */
    int success;                            /* 234  1: path holds the way from start to goal */
} EnemySearchData;                          /* 0x240 bytes */

void EnemySearchWorkInit(void);
EnemySearchData *EnemySearchDataAllocate(EnemySearchPathType type);
void EnemySearchDataConstruct(EnemySearchData *esd, EnemySearchPathType type);
void EnemySearchDataDestruct(EnemySearchData *esd);
void EnemySearchDataWorkAllDestruct(void);
void EnemySearchPointGetPos(EnemySearchPoint *esp, float *pos);
EnemySearchPoint *EnemySearchPointTmpAllocate(void);
int EnemySearchPointIsThinWall(EnemySearchPoint *esp);
int EnemySearchPointIsGoal(EnemySearchPoint *esp);
void EnemySearchPathReset(EnemySearchData *esd);
int EnemySearchPath(EnemySearchData *esd, EnemySearchPoint *esp, float *start, float *goal);        /* 0: there is no way */
int EnemySearchPathGetTargetPoint(EnemySearchData *esd, EnemySearchPoint *esp, float *pos, float hit_width, float range);
void EnemySearchPathGetLastPos(EnemySearchData *esd, float *pos);
int EnemySearchNearestGhostPoint(EnemySearchPoint *esp, float *pos, float *ignore);     /* these: 0: none found */
int EnemySearchAppearPointNumber(void);
int EnemySearchAppearPointGet(EnemySearchPoint *esp, int index);
int EnemySearchAppearPointNearLine(EnemySearchPoint *esp, float *pos, float *target, float width);
int EnemySearchWarpPointNumber(void);
int EnemySearchWarpPointGet(EnemySearchPoint *esp, int index);
int EnemySearchNearestWarpPoint(EnemySearchPoint *esp, float *pos);
void EnemySearchPointLock(EnemySearchPoint *esp);                   /* no other enemy takes it */
int EnemySearchPointIsLockG(int index);                             /* G: to appear at, W: to warp to */
int EnemySearchPointIsLockW(int index);
void EnemySearchPointDataWrite(sfWork *p, EnemySearchPoint *esp);   /* a point in one word */
void EnemySearchPointDataReset(sfWork *p);
void EnemySearchPointUnlockD(sfWork *p);
sfObj *EnemySearchNearestEnemyByKind(sfObj *obj, float *pos, EnemyKind kind, float limit, float *charapos);

/* ---------------------------------------------------------------- debug/en_sample.c */

void EnemySampleConstruct(sfObj *obj);
void EnemySampleHandle(sfObj *obj);
void EnemySampleDraw(sfObj *obj);
void EnemySampleDestruct(sfObj *obj);
void EnemySampleDataPreserve(sfObj *obj);
void EnemySampleDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
