/* sh4/game/enemy/pickgirl: PICKGIRL, a woman's ghost; type 0 is Cynthia Velasquez. en_pickgirl.c, at whose top is told how she behaves, is the
   ghost; en_pickgirl_hair.c the four long strands of hair of type 0. What all ghosts have in common: en_ghost.h. Names of structures, fields and
   functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_PICKGIRL_H
#define EN_PICKGIRL_H
#include "en_ghost.h"

/* EnemyObjType: also the model (en_modeldata.c) */
#define PICKGIRL_TYPE_CYNTHIA 0             /* the one with the long hair */
#define PICKGIRL_TYPE_NO_HAIR 1             /* another ghost */
#define PICKGIRL_MODEL_HAIR   2             /* added to the type: the model of its hair. Only CYNTHIA has one */

/* ---------------------------------------------------------------- en_pickgirl_hair.c. The hair is a model of its own on the ghost's skeleton,
   in two objects: one draws it, the other only writes its depth. Its bones hang in four lines that are moved here, bone by bone */
/* EnemyPickgirlHairWork.move_mode */
#define PICKGIRL_HAIR_HANGS   0
#define PICKGIRL_HAIR_SINKS   1             /* sinks down slowly: while she holds the player */
#define PICKGIRL_HAIR_REACHES 2             /* for its target, a place in the world */
#define PICKGIRL_HAIR_LINES 4               /* By the names of their tables: 0, 1: behind, right and left; 2, 3: in front */
typedef struct {                            /* one bone of a line, in the world */
    float pos[3];                           /* 00 */
    float move[3];                          /* 0c its speed, per second */
    float rot[4];                           /* 18 not the bone's: always "no turn" (EnemyPickgirlHairReset) */
} EnemyPickgirlHairData;                    /* 0x28 bytes */
typedef struct {
    int bone_name;                          /* 0 */
    float thickness;                        /* 4 */
    float length;                           /* 8 to the bone above it */
} EnemyPickgirlHairSkeleton;                /* 0xc bytes */
typedef struct {                            /* the bones of one line, from the head down */
    EnemyPickgirlHairSkeleton *data_address;    /* 0 */
    int data_number;                        /* 4 */
} EnemyPickgirlHairList;                    /* 0x8 bytes */
typedef struct {                            /* one line */
    EnemyPickgirlHairData *data_list;       /* 0 */
    EnemyPickgirlHairList *hair_list;       /* 4 */
    float move_mode;                        /* 8 a PICKGIRL_HAIR_...: HANGS, SINKS or REACHES */
} EnemyPickgirlHairWork;                    /* 0xc bytes */
typedef struct {
    sfObj *myobj;                           /* 00 holds the memory too; more objects, if they are needed, are linked through work_pt1 */
    sfObj *spare_obj;                       /* 04 the one for the depth */
    sfObj *parent;                          /* 08 the ghost */
    EnemyPickgirlHairWork *hair_work;       /* 0c one for each line */
    EnemyLocalHitWork *local_hit;           /* 10 the capsules of her body, which keep the hair out */
    int lines;                              /* 14 */
} EnemyPickgirlHairObjWork;                 /* 0x18 bytes */

EnemyPickgirlHairObjWork *EnemyPickgirlHairMakeWork(sfObj *obj);    /* 0: no room */
void EnemyPickgirlHairDeleteWork(EnemyPickgirlHairObjWork *phow);
void EnemyPickgirlHairDraw(EnemyPickgirlHairObjWork *phow);
void EnemyPickgirlHairHidden(EnemyPickgirlHairObjWork *phow);
void EnemyPickgirlHairAnimeChange(EnemyPickgirlHairObjWork *phow);
void EnemyPickgirlHairReset(EnemyPickgirlHairObjWork *phow);        /* starts to move from where the animation has it */
void EnemyPickgirlHairSetTarget(EnemyPickgirlHairObjWork *phow, int num, float *pos);       /* num: the line */
void EnemyPickgirlHairIgnoreTarget(EnemyPickgirlHairObjWork *phow, int num);
void EnemyPickgirlHairIgnoreTargetSlow(EnemyPickgirlHairObjWork *phow, int num);
void EnemyPickgirlHairMove(EnemyPickgirlHairObjWork *phow);         /* once per frame */
void EnemyPickgirlHairRestore(EnemyPickgirlHairObjWork *phow);      /* puts the bones where the last move left them */

/* ---------------------------------------------------------------- en_pickgirl.c */
typedef enum {                              /* unsigned char on the PS2 */
    EN_GIRL_ANM_NT,                         /* 00 floats on the spot ("neutral") */
    EN_GIRL_ANM_WLK,                        /* 01 floats along */
    EN_GIRL_ANM_WLKC,                       /* 02 gets up out of crawling */
    EN_GIRL_ANM_WLKN,                       /* 03 stops for a while as it crawls */
    EN_GIRL_ANM_WLKS,                       /* 04 crawls */
    EN_GIRL_ANM_DMH1, EN_GIRL_ANM_DMH2, EN_GIRL_ANM_DMP1, EN_GIRL_ANM_DMP2, EN_GIRL_ANM_DMP3, EN_GIRL_ANM_DMC1,
    EN_GIRL_ANM_DMC2,                       /* 05 to 0b: DM: hurt, stays up; DMC: by the chainsaw, 2 its end or a hit from behind */
    EN_GIRL_ANM_XXP1, EN_GIRL_ANM_XXP2, EN_GIRL_ANM_XXP3, EN_GIRL_ANM_XXS1, EN_GIRL_ANM_XXS2, EN_GIRL_ANM_XXG1, EN_GIRL_ANM_XXG2,
    EN_GIRL_ANM_XXC1,                       /* 0c to 13: XX: hurt and falls */
    EN_GIRL_ANM_UPD,                        /* 14 gets up */
    EN_GIRL_ANM_ROTD,                       /* 15 is hit while it lies, or stirs by itself */
    EN_GIRL_ANM_ATT1A, EN_GIRL_ANM_ATT1B, EN_GIRL_ANM_ATT1C,    /* 16 seizes the player: reaches out, holds, lets go */
    EN_GIRL_ANM_ATT2A, EN_GIRL_ANM_ATT2B, EN_GIRL_ANM_ATT2C,    /* 19 bites him: the same three */
    EN_GIRL_ANM_WKD1, EN_GIRL_ANM_WKD2,     /* 1c is hit while it crawls; 2: by a charged attack or the revolver */
    EN_GIRL_ANM_WO1,                        /* 1e comes out of a wall */
    EN_GIRL_ANM_WPS,                        /* 1f goes into a wall */
    EN_GIRL_ANM_DNT,                        /* 20 lies */
    EN_GIRL_ANM_TDM,                        /* 21 writhes under the sword */
    EN_GIRL_ANM_DM                          /* 22 lies and creeps along */
} EnemyPickgirlAnime;
typedef enum {                              /* EnemyObjStep; named after the functions EnemyPickgirlControl... */
    PICKGIRL_STEP_INIT, PICKGIRL_STEP_WANDER, PICKGIRL_STEP_CHASE, PICKGIRL_STEP_ATTACK, PICKGIRL_STEP_CONFRONT, PICKGIRL_STEP_CAPTURE,
    PICKGIRL_STEP_CAPTURE2, PICKGIRL_STEP_VACANT, PICKGIRL_STEP_CRAWL, PICKGIRL_STEP_CRAWL_CHASE, PICKGIRL_STEP_CAPTURE3,
    PICKGIRL_STEP_TREPANG, PICKGIRL_STEP_THROUGH_WALL, PICKGIRL_STEP_CHASE_IN_WALL, PICKGIRL_STEP_APPEAR_FROM_WALL, PICKGIRL_STEP_DAMAGE,
    PICKGIRL_STEP_DOWN, PICKGIRL_STEP_RISE, PICKGIRL_STEP_EXORCISM_DOWN, PICKGIRL_STEP_CRAWL_DAMAGE, PICKGIRL_STEP_FINISHED,
    PICKGIRL_STEP_EVENT, PICKGIRL_STEP_WAIT, PICKGIRL_STEP_FLAG_WAIT,
    PICKGIRL_STEP_LEAVE                     /* 18 has no function: the player leaves the scene (EnemyPickgirlDestruct) */
} EnemyPickgirlStep;
enum {                                      /* EnemyObjMode. Only the two CRAWLs are asked for: she takes up more room then (EnemyPickgirlControl) */
    PICKGIRL_MODE_NORMAL, PICKGIRL_MODE_APPEAR, PICKGIRL_MODE_DAMAGE, PICKGIRL_MODE_ATTACK, PICKGIRL_MODE_CRAWL, PICKGIRL_MODE_CRAWL_END,
    PICKGIRL_MODE_SEIZE, PICKGIRL_MODE_IN_WALL
};
/* EnemyPickgirlWork.head_mode */
#define PICKGIRL_HEAD_ANIME 0               /* as in the animation */
#define PICKGIRL_HEAD_LOOK  1               /* looks at the player */
#define PICKGIRL_HEAD_BACK  2               /* on its way back */
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 hitback;                         /* 00 the push of the hits, added up; fades quickly */
    sgVec4 attack_pos;                      /* 10 where she holds the player's heart, from her own place and as she is turned */
    sgVec4 head_rot;                        /* 20 the head's rotation in the world, while head_mode is not 0 */
    sgVec4 hair_swing[PICKGIRL_HAIR_LINES]; /* 30 how each line sways as it reaches out: sideways, up and down; [1], [3]: sgMathNoise1f's */
    float timer;                            /* 70 timer and timer2: each step uses them for its own purpose */
    float timer2;                           /* 74 */
    float move_speed;                       /* 78 a factor on her speed, 0 to 2; these two are sgMathNoise1f's */
    float move_speed_accel;                 /* 7c */
    float swing_speed;                      /* 80 nobody reads it */
    float sound_timer;                      /* 84 nobody reads it */
    float slowly;                           /* 88 0 to 1: how much candles and the medallion slow her down */
    int attack_success;                     /* 8c how many of her grips and bites have run their course; only 0 or not is asked for */
    int falling_direction;                  /* 90 always 0: nobody sets it, though EnemyPickgirlControlFinished adds it */
    int down_count;                         /* 94 goes up by 1 when she gets up, then is halved if she had no health; the higher, the less health
                                               she gets back. 0 when the sword is pulled out, or when a candle or the medallion strikes her down */
    int head_mode;                          /* 98 a PICKGIRL_HEAD_... */
    int continuity_count;                   /* 9c hits while she lay or crawled, since she last began to crawl */
    EnemyPickgirlHairObjWork *hair_work;    /* a0 0: type 1, which has none */
    EnemyRwWork *rw_work;                   /* a4 */
    EnemySenseData *player_check;           /* a8 for noticing the player ... */
    EnemySenseData *player_check2;          /* ac ... and for attacking him */
    EnemyObjHook *animechange_hook;         /* b0 */
    EnemyObjHook *animeupdate_hook;         /* b4 */
} EnemyPickgirlWork;                        /* 0xc0 bytes */
typedef char EnemyPickgirlWork_size_check[sizeof(EnemyPickgirlWork) == 0xc0 ? 1 : -1];

void EnemyPickgirlConstruct(sfObj *obj);
void EnemyPickgirlHandle(sfObj *obj);
void EnemyPickgirlDraw(sfObj *obj);
void EnemyPickgirlDestruct(sfObj *obj);
void EnemyPickgirlDataPreserve(sfObj *obj);
void EnemyPickgirlDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
