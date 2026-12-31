/* sh4/game/enemy/kabe: "wall": the "Wall Men" of the game's guides, who come out of a wall. en_kabe.c is the ordinary one, in a wall or
   (KABE_PARAM_ABOVE, only in GAME_STAGE_PAST_HOME) coming down from above; en_kabe_boss.c the boss fight: twelve of them on poles, of whom one
   is the true one. Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them;
   offsets are the PC's. */
#ifndef EN_KABE_H
#define EN_KABE_H
#include "player.h"
#include "enemy.h"

/* EnemyObjType: the model, and the piece of wall before his hole (EnemyKabeDrawWall) */
#define KABE_TYPE_WALL   0                              /* another model and wall in each place */
#define KABE_TYPE_SLANT1 1                              /* 1 and 2: in the two walls of the long escalator, scene 13 of the subway */
#define KABE_TYPE_SLANT2 2
#define KABE_TYPE_ABOVE  3                              /* no wall: those from above, and one in scene 6 of the past home that never moves */
#define KABE_MODEL_BOSS  99                             /* those of the boss fight are of type 0, but this is their model (en_modeldata.c) */

/* EnemyObjParameterType: whose health and whose animations he has */
#define KABE_PARAM_WALL  0
#define KABE_PARAM_ABOVE 1                              /* KABE_TYPE_ABOVE */
#define KABE_PARAM_BOSS  2

/* what a hit does to him: set_damage_anime of both files returns it */
#define KABE_HIT_STANDS   0
#define KABE_HIT_LIMP     1                             /* he goes limp */
#define KABE_HIT_CHAINSAW 2                             /* a chainsaw holds him */

/* sounds of both files */
#define SE_KABE_APPEAR    0xeb8c
#define SE_KABE_DISAPPEAR 0xeb8d
#define SE_KABE_ATTACK    0xeb8e
#define SE_KABE_DAMAGE    0xeb8f
#define SE_KABE_STOP      0xeb90                        /* arrives at the lower end of its way */
#define SE_KABE_DAMAGE_S  0xeb91                        /* for damage that has no sound of its own, like the spray's */

/* bones of both. HAND1 is the right one, HAND2 the left */
enum { KABE_BONE_CHEST = 2, KABE_BONE_HEAD = 0xb, KABE_BONE_HAND1 = 0x10, KABE_BONE_HAND2 = 0x14 };

/* ---------------------------------------------------------------- en_kabe.c */
typedef enum {                              /* the animations; up to DIE the same as EnemyKabeBossAnime */
    EN_KABE_ANM_NT, EN_KABE_ANM_DMH1, EN_KABE_ANM_DMP1, EN_KABE_ANM_DMP2, EN_KABE_ANM_DMP3, EN_KABE_ANM_DMS1, EN_KABE_ANM_DMS2,
    EN_KABE_ANM_XXP1, EN_KABE_ANM_XXP2, EN_KABE_ANM_XXS1, EN_KABE_ANM_XXG1, EN_KABE_ANM_XXG2, EN_KABE_ANM_XXC1, EN_KABE_ANM_XXC2,
    EN_KABE_ANM_ATT1, EN_KABE_ANM_ATT2, EN_KABE_ANM_ATT3, EN_KABE_ANM_ATT4, EN_KABE_ANM_ATT5,
    EN_KABE_ANM_ROD, EN_KABE_ANM_UPU, EN_KABE_ANM_DDM, EN_KABE_ANM_DIE,
    EN_KABE_ANM_APPEAR,                     /* 17 comes out of the wall */
    EN_KABE_ANM_PEEP,                       /* 18 puts out its head */
    EN_KABE_ANM_LOOK,                       /* 19 looks around */
    EN_KABE_ANM_SINK,                       /* 1a dead, goes back into the wall */
    EN_KABE_ANM_EVENT,                      /* 1b the same file as LOOK; seen through the peephole (EnemyKabeControlEvent) */
    /* no files: another animation backwards */
    EN_KABE_ANM_DISAPPEAR,                  /* 1c APPEAR */
    EN_KABE_ANM_PEEP_END,                   /* 1d PEEP */
    EN_KABE_ANM_HIDDEN                      /* 1e in the wall */
} EnemyKabeAnime;
typedef enum {                              /* EnemyObjStep; named after the functions EnemyKabeControl... */
    EN_KABE_STEP_INIT, EN_KABE_STEP_HIDDEN, EN_KABE_STEP_WAIT, EN_KABE_STEP_LOOK, EN_KABE_STEP_ATTACK_W, EN_KABE_STEP_APPEAR,
    EN_KABE_STEP_STAY, EN_KABE_STEP_DISAPPEAR, EN_KABE_STEP_ATTACK_A, EN_KABE_STEP_DAMAGE, EN_KABE_STEP_DOWN, EN_KABE_STEP_DEAD,
    EN_KABE_STEP_DEAD_SINCE_START, EN_KABE_STEP_EVENT, EN_KABE_STEP_NOMOVE,
    EN_KABE_STEP_WAIT2, EN_KABE_STEP_APPEAR2, EN_KABE_STEP_DISAPPEAR2, EN_KABE_STEP_DEAD2,      /* 0f those from above */
    EN_KABE_STEP_TEST, EN_KABE_STEP_MAX
} EnemyKabeStep;
typedef struct {                            /* EnemyObjCommonWork.work */
    float timer;                            /* 0 seconds */
    float transparency;                     /* 4 1: not drawn */
    int target_player;                      /* 8 an EnemyPlayerType */
    int on_attack;                          /* c its hand or head hurts now */
} EnemyKabeWork;                            /* 0x10 bytes */
typedef char EnemyKabeWork_size_check[sizeof(EnemyKabeWork) == 0x10 ? 1 : -1];

void EnemyKabeConstruct(sfObj *obj);
void EnemyKabeHandle(sfObj *obj);
void EnemyKabeDraw(sfObj *obj);
void EnemyKabeDestruct(sfObj *obj);
void EnemyKabeDataPreserve(sfObj *obj);
void EnemyKabeDataExtract(sfObj *obj);

/* ---------------------------------------------------------------- en_kabe_boss.c */
typedef enum {
    EN_KABEBOSS_ANM_NT,                     /* 00 hangs there */
    EN_KABEBOSS_ANM_DMH1, EN_KABEBOSS_ANM_DMP1, EN_KABEBOSS_ANM_DMP2, EN_KABEBOSS_ANM_DMP3, EN_KABEBOSS_ANM_DMS1, EN_KABEBOSS_ANM_DMS2,
    EN_KABEBOSS_ANM_XXP1, EN_KABEBOSS_ANM_XXP2, EN_KABEBOSS_ANM_XXS1, EN_KABEBOSS_ANM_XXG1, EN_KABEBOSS_ANM_XXG2, EN_KABEBOSS_ANM_XXC1,
    EN_KABEBOSS_ANM_XXC2,                   /* 0d DM: hurt, XX: hurt and goes limp; XXC1: shaken by the chainsaw */
    EN_KABEBOSS_ANM_ATT1, EN_KABEBOSS_ANM_ATT2, EN_KABEBOSS_ANM_ATT3, EN_KABEBOSS_ANM_ATT4, EN_KABEBOSS_ANM_ATT5,
    EN_KABEBOSS_ANM_ROD,                    /* 13 hangs limp */
    EN_KABEBOSS_ANM_UPU,                    /* 14 recovers */
    EN_KABEBOSS_ANM_DDM,                    /* 15 hurt while it hangs limp */
    EN_KABEBOSS_ANM_DIE                     /* 16 */
} EnemyKabeBossAnime;
typedef enum {                              /* EnemyObjStep; named after the functions. NT, perhaps "not true": the others do what the true one does */
    EN_KABEBOSS_STEP_APPEAR, EN_KABEBOSS_STEP_UPDOWN, EN_KABEBOSS_STEP_ATTACK, EN_KABEBOSS_STEP_DAMAGE, EN_KABEBOSS_STEP_DOWN,
    EN_KABEBOSS_STEP_DEAD, EN_KABEBOSS_STEP_DAMAGE_NT, EN_KABEBOSS_STEP_DOWN_NT, EN_KABEBOSS_STEP_EVENT, EN_KABEBOSS_STEP_MAX
} EnemyKabeBossStep;
typedef struct {                            /* EnemyObjCommonWork.work */
    float local_time;                       /* 00 set to 0, nobody reads it */
    float timer;                            /* 04 seconds */
    int id;                                 /* 08 its number: each is a little further on in the wave than the one before it */
    int on_attack;                          /* 0c its hand or head hurts now */
    int landing;                            /* 10 the sound of its arrival below has been heard */
} EnemyKabeBossWork;                        /* 0x14 bytes */
typedef char EnemyKabeBossWork_size_check[sizeof(EnemyKabeBossWork) == 0x14 ? 1 : -1];

void EnemyKabeBossConstruct(sfObj *obj);
void EnemyKabeBossHandle(sfObj *obj);
void EnemyKabeBossDraw(sfObj *obj);
void EnemyKabeBossDestruct(sfObj *obj);
void EnemyKabeBossDataPreserve(sfObj *obj);
void EnemyKabeBossDataExtract(sfObj *obj);
int EnemyKabeBossIsTrue(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
