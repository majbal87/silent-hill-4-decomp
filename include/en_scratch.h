/* sh4/game/enemy/scratch: two enemies that share nearly all of their code (en_scratch.c). SCRATCH, the ghost of Richard Braintree, is in the
   building world in the second half of the game, and in the past home. It moves the way a record is scratched: forwards, backwards and in jerks; an
   afterimage trails behind it, and it warps to behind the player. NURSE (in the hospital and the past home; players call them "patients") is no
   ghost: it can be killed for good, has no afterimage and does not warp. Names of structures, fields and functions are the developers' (prototype's
   debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_SCRATCH_H
#define EN_SCRATCH_H
#include "gamemain.h"
#include "en_ghost.h"

/* ---------------------------------------------------------------- en_scratch.c */
/* EnemyObjParameterType: whose row in enemy_parameter.c */
#define EN_SCR_PARAM_SCRATCH 0
#define EN_SCR_PARAM_NURSE   1              /* EnemyParameterIndexGet takes it for ENEMY_KIND_NURSE too */
typedef enum {                              /* one byte on the PS2 */
    EN_SCR_ANM_NT, EN_SCR_ANM_NT2, EN_SCR_ANM_NT3,                              /* 00 stands ("neutral") */
    EN_SCR_ANM_WLK, EN_SCR_ANM_WLKB, EN_SCR_ANM_WLKR, EN_SCR_ANM_WLKL, EN_SCR_ANM_WLKS,     /* 03 walks: forwards, back, right, left, to seize */
    EN_SCR_ANM_DMH1, EN_SCR_ANM_DMH2, EN_SCR_ANM_DMP1, EN_SCR_ANM_DMP2, EN_SCR_ANM_DMP3, EN_SCR_ANM_DMS1, EN_SCR_ANM_DMS2,
    EN_SCR_ANM_DMCA,                        /* 08 DM: hurt, stays on its feet; DMC: by the chainsaw. Up to XXC2: an EnemyBattleDamageAnimeNumber + 8 */
    EN_SCR_ANM_XXP1, EN_SCR_ANM_XXP2, EN_SCR_ANM_XXP3, EN_SCR_ANM_XXS1, EN_SCR_ANM_XXS2, EN_SCR_ANM_XXG1, EN_SCR_ANM_XXG2,
    EN_SCR_ANM_XXC1, EN_SCR_ANM_XXC2,       /* 10 XX: hurt and falls */
    EN_SCR_ANM_DMCB,                        /* 19 the end of DMCA */
    EN_SCR_ANM_UPU, EN_SCR_ANM_UPD,         /* 1a gets up. From here on U: from its back, D: from its face */
    EN_SCR_ANM_DNT1, EN_SCR_ANM_DNT2,       /* 1c lies */
    EN_SCR_ANM_ROTU, EN_SCR_ANM_ROTD,       /* 1e lies and writhes */
    EN_SCR_ANM_ATT1,                        /* 20 a single hit */
    EN_SCR_ANM_ATT2A, EN_SCR_ANM_ATT2B, EN_SCR_ANM_ATT2C,   /* 21 hit after hit: begins, goes on, ends */
    EN_SCR_ANM_ATT3A, EN_SCR_ANM_ATT3B, EN_SCR_ANM_ATT3C,   /* 24 reaches into the player's heart: tries, holds, lets go */
    EN_SCR_ANM_ATT4,                        /* 27 hits the player behind it */
    EN_SCR_ANM_TDMU, EN_SCR_ANM_TDMD,       /* 28 writhes under the sword */
    EN_SCR_ANM_ST1, EN_SCR_ANM_ST2,         /* 2a for the story; ST1 is not used */
    EN_SCR_ANM_REVERSE                      /* 2c added to one of the others: play it backwards. Not used */
} EnemyScratchAnime;
/* how it plays its animation in EN_SCR_MODE_SCRATCH (EnemyScratchAnimeControl). SCRATCH and SCRATCH2: jumps to and fro on one spot, then goes on
   forwards or backwards; the last three: forwards and then backwards, the other way round, and forwards, backwards, forwards */
typedef enum {                              /* one byte on the PS2 */
    EN_SCR_MOVE_FORWARD, EN_SCR_MOVE_BACKWARD, EN_SCR_MOVE_SCRATCH, EN_SCR_MOVE_SCRATCH2, EN_SCR_MOVE_FORWARD_AND_BACKWARD,
    EN_SCR_MOVE_BACKWARD_AND_FORWARD, EN_SCR_MOVE_TRIPLE
} EnemyScratchMovePattern;
typedef enum {                              /* EnemyObjStep: which EnemyScratchControl... function runs. Named after the functions */
    EN_SCR_STEP_INIT, EN_SCR_STEP_WANDER, EN_SCR_STEP_PERFORM, EN_SCR_STEP_CAUTION, EN_SCR_STEP_CHASE, EN_SCR_STEP_WARP, EN_SCR_STEP_TO_WARP,
    EN_SCR_STEP_TO_WARP2, EN_SCR_STEP_ATTACK, EN_SCR_STEP_SEIZE, EN_SCR_STEP_BACK_ATTACK, EN_SCR_STEP_TURN, EN_SCR_STEP_IN_WALL,
    EN_SCR_STEP_DAMAGE, EN_SCR_STEP_DOWN, EN_SCR_STEP_EXORCISM_DOWN, EN_SCR_STEP_FINISHED, EN_SCR_STEP_EVENT, EN_SCR_STEP_DEAD,
    EN_SCR_STEP_LEAVE                       /* 13 has no function: the player leaves the scene (EnemyScratchDestruct). It can follow him into another one */
} EnemyScratchStep;
typedef enum {                              /* EnemyObjMode: what EnemyScratchAnimeControl does with the animation */
    EN_SCR_MODE_NORMAL,
    EN_SCR_MODE_SCRATCH,                    /* 1 plays it by the move patterns */
    EN_SCR_MODE_SKIP,                       /* 2 jumps ahead now and then */
    EN_SCR_MODE_STOP,                       /* 3 */
    EN_SCR_MODE_FALL                        /* 4 tumbles down stairs */
} EnemyScratchMode;
/* EnemyScratchWork.falling_direction; added to an animation for the back (UPU, DNT1, ROTU, TDMU) it gives the one for the face */
#define SCR_LIES_ON_BACK 0
#define SCR_LIES_ON_FACE 1
typedef struct {                            /* the invisible wall while the story plays: EnemyScratchMakeWall */
    float polywork[4][4];                   /* 00 */
    sgPolygon *poly;                        /* 40 */
    int maphit_id;                          /* 44 */
} EnemyScratchMapHit;                       /* 0x48 bytes */
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 hitback;                         /* 00 the push of the hits, added up; fades quickly */
    float timer;                            /* 10 seconds, for each step's own purpose */
    int down_count;                         /* 14 goes up by 1 when it gets up, then is halved if it had no health; the higher, the less health it gets back.
                                               0 when the sword is pulled out, or when a candle or the medallion strikes it down */
    int falling_direction;                  /* 18 SCR_LIES_... */
    int on_attack;                          /* 1c its attack can hurt now */
    EnemyScratchMovePattern move_pattern;   /* 20 */
    int scratch_count;                      /* 24 these two for SCRATCH and SCRATCH2: how often it has jumped ... */
    int scratch_start_frame;                /* 28 ... and from which frame of the animation */
    float move_timer;                       /* 2c seconds until the next pattern */
    float move_timer_calc1;                 /* 30 these two: sgMathNoise1f's */
    float move_timer_calc2;                 /* 34 */
    float scratch_timer;                    /* 38 seconds until it jumps again */
    float anime_speed;                      /* 3c these two: sgMathNoise1f's */
    float anime_speed_add;                  /* 40 */
    float attack_wait;                      /* 44 seconds until EnemyScratchControlPerform may hurt again */
    float slowly;                           /* 48 0 to 1: how much candles and the medallion slow it down */
    float warp_before;                      /* 4c seconds in which it fades out ... */
    float warp_after;                       /* 50 ... and in */
    int finish_count;                       /* 54 finishing attacks it has taken; the second kills a NURSE */
    int attack_success;                     /* 58 how often it has hit him in this PERFORM */
    EnemySenseData *player_check;           /* 5c for noticing him */
    EnemyRwWork *rw_work;                   /* 60 */
    EnemyFmWork *fm_work;                   /* 64 */
    EnemyScratchMapHit *maphit;             /* 68 */
    sfObj *aai_obj;                         /* 6c the afterimage; a NURSE has none (0) */
    int fall_count;                         /* 70 how often it has bumped down a stair */
    float stay_time;                        /* 74 seconds it has been in the building's scene 3 since the player came in, without the story; it leaves
                                               after 30. Stands still once EVENT_SCR_MAY_STAY is set */
} EnemyScratchWork;                         /* 0x80 bytes */
typedef char EnemyScratchWork_size_check[sizeof(EnemyScratchWork) == 0x80 ? 1 : -1];

void EnemyScratchConstruct(sfObj *obj);
void EnemyScratchHandle(sfObj *obj);
void EnemyScratchDraw(sfObj *obj);
void EnemyScratchDestruct(sfObj *obj);
void EnemyScratchDataPreserve(sfObj *obj);
void EnemyScratchDataExtract(sfObj *obj);
void EnemyNurseConstruct(sfObj *obj);
void EnemyNurseHandle(sfObj *obj);
void EnemyNurseDraw(sfObj *obj);
void EnemyNurseDestruct(sfObj *obj);
void EnemyNurseDataPreserve(sfObj *obj);
void EnemyNurseDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
