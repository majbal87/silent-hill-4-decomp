/* sh4/game/enemy/mm: the worms that lie through walls and floors (in the prototype's names "mm" and "mmz", from the Japanese "mimizu", earthworm;
   players call them "greedy worms"). Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv
   lists them; offsets are the PC's. */
#ifndef EN_MM_H
#define EN_MM_H
#include "gamemain.h"
#include "enemy.h"

/* ---------------------------------------------------------------- en_mm.c */
/* NT1 to NT3: it lies and moves. For the worm that comes and goes (MM_COMES_AND_GOES): lies there, goes in, comes out */
enum { EN_MM_ANM_NT1, EN_MM_ANM_NT2, EN_MM_ANM_NT3, EN_MM_ANM_DAMAGE, EN_MM_ANM_DAMAGE_SHOT };
enum { EN_MM_STEP_INIT, EN_MM_STEP_STAY, EN_MM_STEP_DAMAGE };       /* EnemyObjStep */
#define MM_TYPE_SKIN 0                      /* EnemyObjType: the one worm of a scene that moves and draws the skin they all wear */
/* EnemyObjType2: how it behaves */
#define MM_USUAL          0
#define MM_BLEEDS         1                 /* as MM_USUAL, but each time its health is gone it leaves a pool of blood, three at most */
#define MM_CALM           2                 /* this and the next two: scene 32 of the water prison; a hit plays no animation of its own */
#define MM_CALM_PAUSES    3                 /* plays its animations to the end, with pauses */
#define MM_COMES_AND_GOES 4
#define EN_MM_PART_NUM 3
#define EN_MM_BONE_NUM 10
typedef struct {                            /* EnemyObjCommonWork.work */
    EnemyMaphitMoves maphit;                /* 00 its body as walls of the map */
    int part_num[EN_MM_PART_NUM];           /* 0c the numbers of its three spheres that can be hit (EnemyMmSetHitParts) */
    float scale[EN_MM_BONE_NUM];            /* 18 how thick each bone is; always 1 */
    float timer;                            /* 40 seconds */
    float hit_timer;                        /* 44 how long the player has been touching it, in seconds */
    EnemyObjHook *animeupdate_hook;         /* 48 */
    EnemySoundTypeControl *sound_control;   /* 4c */
    int bloodpool;                          /* 50 how many times it has bled; after three it leaves no more pools */
    EnemyBlockHitWork *block_hit;           /* 54 always 0 on the PC */
} EnemyMmWork;                              /* 0x58 bytes */
typedef char EnemyMmWork_size_check[sizeof(EnemyMmWork) == 0x58 ? 1 : -1];

void EnemyMmConstruct(sfObj *obj);
void EnemyMmHandle(sfObj *obj);
void EnemyMmDraw(sfObj *obj);
void EnemyMmDestruct(sfObj *obj);
void EnemyMmDataPreserve(sfObj *obj);
void EnemyMmDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
