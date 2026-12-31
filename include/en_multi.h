/* sh4/game/enemy/multi: MULTI, the ordinary ghosts: they float after the player, seize him by the heart or bite, and get up again as long as no sword
   pins them down. The top of en_multi.c tells how they behave. Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv
   lists them; offsets are the PC's. */
#ifndef EN_MULTI_H
#define EN_MULTI_H
#include "en_ghost.h"

/* ---------------------------------------------------------------- en_multi.c */
/* EnemyObjType: the model. Which ghosts have it (GHOST_ID in the scenes' tables): */
#define MULTI_TYPE_COMMON 0                 /* four of them, 10 to 13, each in a world of its own */
#define MULTI_TYPE_BIG    1                 /* only 6, in the building world; a tenth bigger */
#define MULTI_TYPE_KEY    2                 /* only 1: it lies pinned down in the building world with a key (EnemyMultiControlEvent); later
                                               also in the forest */
#define MULTI_TYPE_SUBWAY 3                 /* only 7: in the subway, later also in the forest */
typedef enum {                              /* the animations. One byte on the PS2 */
    EN_MULTI_ANM_NT, EN_MULTI_ANM_NT2, EN_MULTI_ANM_NT3,        /* 00 floats on the spot ("neutral") */
    EN_MULTI_ANM_WLK, EN_MULTI_ANM_WLKB,    /* 03 floats forwards, backwards */
    EN_MULTI_ANM_DMH1, EN_MULTI_ANM_DMH2, EN_MULTI_ANM_DMP1, EN_MULTI_ANM_DMP2, EN_MULTI_ANM_DMP3, EN_MULTI_ANM_DMS1, EN_MULTI_ANM_DMS2,
    EN_MULTI_ANM_DMCA,                      /* 05 to 0c: DM: hurt, stays up; DMC: by the chainsaw. Up to XXC2: an EnemyBattleDamageAnimeNumber + 5 */
    EN_MULTI_ANM_XXP1, EN_MULTI_ANM_XXP2, EN_MULTI_ANM_XXP3, EN_MULTI_ANM_XXS1, EN_MULTI_ANM_XXS2, EN_MULTI_ANM_XXG1, EN_MULTI_ANM_XXG2,
    EN_MULTI_ANM_XXC1, EN_MULTI_ANM_XXC2,   /* 0d to 15: XX: hurt and falls; 1 on its back, 2 and 3 on its face */
    EN_MULTI_ANM_DMCB,                      /* 16 the end of DMCA */
    EN_MULTI_ANM_UPU, EN_MULTI_ANM_UPD,     /* 17 gets up; U: from its back, D: from its face */
    EN_MULTI_ANM_DNT1, EN_MULTI_ANM_DNT2,   /* 19 lies: on its back, on its face */
    EN_MULTI_ANM_ROTU, EN_MULTI_ANM_ROTD,   /* 1b is hit while it lies, or stirs by itself */
    EN_MULTI_ANM_ATT1A, EN_MULTI_ANM_ATT1B, EN_MULTI_ANM_ATT1C, /* 1d seizes the player with its hand: reaches out, holds, lets go */
    EN_MULTI_ANM_ATT2A, EN_MULTI_ANM_ATT2B, EN_MULTI_ANM_ATT2C, /* 20 bites him: the same three */
    EN_MULTI_ANM_WA,                        /* 23 comes out of a wall */
    EN_MULTI_ANM_WPS,                       /* 24 goes into a wall */
    EN_MULTI_ANM_TDMU, EN_MULTI_ANM_TDMD,   /* 25 writhes under the sword */
    EN_MULTI_ANM_KEY,                       /* 27 pinned down, holding a key */
    EN_MULTI_ANM_KNT                        /* 28 ... the key is gone */
} EnemyMultiAnime;
typedef enum {                              /* EnemyObjStep: which EnemyMultiControl... function runs. Named after the functions */
    MULTI_STEP_INIT, MULTI_STEP_WANDER, MULTI_STEP_CHASE, MULTI_STEP_RISE, MULTI_STEP_ATTACK, MULTI_STEP_ATTACK2, MULTI_STEP_LEAVE,
    MULTI_STEP_THROUGH_WALL, MULTI_STEP_CHASE_IN_WALL, MULTI_STEP_APPEAR_FROM_WALL, MULTI_STEP_PUSH, MULTI_STEP_DAMAGE, MULTI_STEP_ESCAPE,
    MULTI_STEP_ROUND, MULTI_STEP_DOWN, MULTI_STEP_EXORCISM_DOWN, MULTI_STEP_FINISHED, MULTI_STEP_EVENT,
    MULTI_STEP_END                          /* 12 has no function: the player leaves the scene (EnemyMultiDestruct) */
} EnemyMultiStep;
typedef enum {                              /* EnemyObjSubStep during MULTI_STEP_DAMAGE; the developers' */
    EN_MULTI_SS_DAMAGE_INIT, EN_MULTI_SS_DAMAGE_NORMAL, EN_MULTI_SS_DAMAGE_DOWN, EN_MULTI_SS_DAMAGE_CHAINSAW, EN_MULTI_SS_DAMAGE_SPRAY,
    EN_MULTI_SS_DAMAGE_COUNTER
} EnemyMultiSubStepDamage;
enum {                                      /* EnemyObjMode */
    MULTI_MODE_NORMAL,                      /* 0 floats freely and leans to one side and the other (EnemyMultiSwing) */
    MULTI_MODE_APPEAR,                      /* 1 comes out of a wall */
    MULTI_MODE_DAMAGE,                      /* 2 these: upright */
    MULTI_MODE_ATTACK,
    MULTI_MODE_SEIZE,                       /* 4 holds the player: it takes up more room (EnemyMultiControl) */
    MULTI_MODE_IN_WALL
};
/* EnemyMultiWork.falling_direction: how it lies. Added to the animations, of which there are two each */
#define MULTI_ON_BACK 0
#define MULTI_ON_FACE 1
typedef struct {
    float *pos;                             /* 0 */
    float dist;                             /* 4 */
    EnemyPlayerType type;                   /* 8 */
} EnemyPlayerDistanceMeasureData;
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 hitback;                         /* 00 the push of the hits, added up; fades quickly */
    sgVec4 attack_pos;                      /* 10 where it holds the player's heart, from its own place and as it is turned */
    float move_speed;                       /* 20 a factor on its speed, 0 to 3; these two are sgMathNoise1f's (EnemyMultiMoveSpeedControl) */
    float move_speed_accel;                 /* 24 */
    float anime_speed;                      /* 28 how fast it moves its body while it floats along, 0.2 to 1; these two as well */
    float anime_speed_add;                  /* 2c */
    float swing_speed;                      /* 30 of its leaning to the side */
    float timer;                            /* 34 seconds; each step uses these two for its own purpose. They run down to 0; in DAMAGE timer runs up */
    float timer2;                           /* 38 */
    float sound_timer;                      /* 3c seconds until it may moan again */
    float transparency;                     /* 40 not used; see EnemyGhostCommonWork.transparency */
    int falling_direction;                  /* 44 MULTI_ON_BACK or MULTI_ON_FACE */
    int attack_success;                     /* 48 how many of its grips have run their course since it last came out of a wall */
    int down_count;                         /* 4c goes up by 1 when it gets up, then is halved if it had no health; the higher, the less health it
                                                   gets back. 0 when the sword is pulled out, or when a candle or the medallion strikes it down */
    int counter;                            /* 50 1: it strikes back although it has just been hit */
    int same_attack;                        /* 54 how many hits in a row have given the animation it was in already */
    float slowly;                           /* 58 0 to 1: how much candles and the medallion slow it down */
    EnemySenseData *player_check;           /* 5c for noticing him ... */
    EnemySenseData *player_check2;          /* 60 ... and for attacking him */
    EnemyPlayerDistanceMeasureData player_measure;  /* 64 not used */
} EnemyMultiWork;                           /* 0x70 bytes */
typedef char EnemyMultiWork_size_check[sizeof(EnemyMultiWork) == 0x70 ? 1 : -1];

void EnemyMultiConstruct(sfObj *obj);
void EnemyMultiHandle(sfObj *obj);
void EnemyMultiDraw(sfObj *obj);
void EnemyMultiDestruct(sfObj *obj);
void EnemyMultiDataPreserve(sfObj *obj);
void EnemyMultiDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
