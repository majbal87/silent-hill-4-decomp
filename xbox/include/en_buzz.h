/* sh4/game/enemy/buzz: the Buzzes, winged things that hang on ceilings and walls and fly at the player's head. The top of en_buzz.c tells how they
   behave. Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef EN_BUZZ_H
#define EN_BUZZ_H
#include "player.h"
#include "enemy.h"

typedef enum {                              /* EnemyObjStep: which EnemyBuzzControl... function runs. Named after the functions */
    EN_BUZZ_STEP_INIT, EN_BUZZ_STEP_STAY_ON_CEILING, EN_BUZZ_STEP_STAY_ON_WALL, EN_BUZZ_STEP_STAY_ON_FLOOR, EN_BUZZ_STEP_WANDER,
    EN_BUZZ_STEP_TO_HOLD, EN_BUZZ_STEP_CAUTION, EN_BUZZ_STEP_ROUND, EN_BUZZ_STEP_DIVE, EN_BUZZ_STEP_SUCK_ATTACK, EN_BUZZ_STEP_PECK_ATTACK,
    EN_BUZZ_STEP_ESCAPE, EN_BUZZ_STEP_GATHER, EN_BUZZ_STEP_DAMAGE, EN_BUZZ_STEP_DOWN, EN_BUZZ_STEP_WAIT
} EnemyBuzzStep;
typedef enum {                              /* EnemyObjMode: how EnemyBuzzFlyControl moves it */
    EN_BUZZ_MODE_WANDER,                    /* 00 toward `target`; nothing brakes it, so it swings widely */
    EN_BUZZ_MODE_FLY,                       /* 01 is braked, so it follows `target` more closely */
    EN_BUZZ_MODE_HOVER,                     /* 02 more closely still, and upright */
    EN_BUZZ_MODE_ATTACK,                    /* 03 as closely, but faster, and looks at the player */
    EN_BUZZ_MODE_STOP,                      /* 04 not used */
    EN_BUZZ_MODE_SUCK,                      /* 05 hangs on the player's head */
    EN_BUZZ_MODE_TAKE_OFF,                  /* 06 like FLY, but upright */
    EN_BUZZ_MODE_TAKE_OFF_FREE,             /* 07 ... and does not look for walls in its way */
    EN_BUZZ_MODE_TO_WALL,                   /* 08 to a place before the wall ... */
    EN_BUZZ_MODE_LANDING,                   /* 09 ... and onto it */
    EN_BUZZ_MODE_ROUND,                     /* 0a the same as ATTACK */
    EN_BUZZ_MODE_DIVE,                      /* 0b fast and without brakes; fastest when the player looks away */
    EN_BUZZ_MODE_ESCAPE,                    /* 0c away from `target`, looking at the player */
    EN_BUZZ_MODE_GATHER,                    /* 0d stays a little before and above `target` */
    EN_BUZZ_MODE_DAMAGE,                    /* 0e has been hit: `target` does not count, the push fades */
    EN_BUZZ_MODE_FALL,                      /* 0f falls out of the world */
    EN_BUZZ_MODE_HOLD                       /* 10 sits */
} EnemyBuzzMode;
typedef enum {                              /* the animations */
    EN_BUZZ_ANM_CEILING, EN_BUZZ_ANM_WALL, EN_BUZZ_ANM_FLOOR,               /* 00 sits */
    EN_BUZZ_ANM_TO_CEILING,                 /* 03 */
    EN_BUZZ_ANM_WALK,                       /* 04 on a wall */
    EN_BUZZ_ANM_OFF_CEILING, EN_BUZZ_ANM_OFF_WALL, EN_BUZZ_ANM_OFF_FLOOR,   /* 05 */
    EN_BUZZ_ANM_DAMAGE,                     /* 08 */
                                            /* of the next three there are two each: add EnemyBuzzWork.round_dir */
    EN_BUZZ_ANM_CRASH,                      /* 09 falls onto the floor */
    EN_BUZZ_ANM_DOWN = 0xb,                 /* 0b lies and struggles */
    EN_BUZZ_ANM_DIE = 0xd,                  /* 0d */
    EN_BUZZ_ANM_FLY = 0xf,                  /* 0f from here on with the other model, the one that flies */
    EN_BUZZ_ANM_ESCAPE, EN_BUZZ_ANM_HOVER, EN_BUZZ_ANM_PECK, EN_BUZZ_ANM_SUCK
} EnemyBuzzAnime;
typedef enum {                              /* EnemyObjType: what it was placed as; EnemyBuzzWork.first_type: what it is now */
    EN_BUZZ_TYPE_NORMAL,
    EN_BUZZ_TYPE_GUARD,                     /* 1 hangs still until somebody comes very near (EnemyBuzzControlStayOnCeiling); then it becomes NORMAL */
    EN_BUZZ_TYPE_INCREASE,                  /* 2 hospital, scene 18: kept inside a box, does not land by itself; more of them appear (check_increase) */
    EN_BUZZ_TYPE_WAIT                       /* 3 forest, scene 19: waits on the floor, and takes off through whatever is above it */
} EnemyBuzzType;
/* its two models (en_modeldata.c), changed with the animation (EnemyBuzzAnimeSet); neither has to do with its type */
#define EN_BUZZ_MODEL_SIT 0                 /* for the animations before EN_BUZZ_ANM_FLY */
#define EN_BUZZ_MODEL_FLY 1
/* EnemyBuzzWork.round_dir: how it falls. Added to the animations, of which there are two each */
#define BUZZ_CANNOT_GET_UP 0                /* it lies there until it dies or the player leaves the scene */
#define BUZZ_CAN_GET_UP    1                /* as long as it has health left */
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target;                          /* 00 where it flies to; ToHold: the place on the wall. In the step DAMAGE: a rotation */
    sgVec4 wall_normal;                     /* 10 of the wall, floor or ceiling it sits on, or is about to sit down on */
    sgVec4 move_bk;                         /* 20 its speed, a second */
    float vertical_accel;                   /* 30 sgMathNoise1f's, for the height of `target` */
    int round_dir;                          /* 34 BUZZ_CANNOT_GET_UP or BUZZ_CAN_GET_UP */
    float rotate;                           /* 38 how far it turns in a frame while it walks on a wall; sucking: to which side of the head it sits */
    float timer;                            /* 3c mostly seconds; each step uses these two for its own purpose */
    float timer2;                           /* 40 */
    EnemySenseData *player_check;           /* 44 */
    EnemyPlayerType target_player;          /* 48 whom it hunts */
    sfObj *sub_obj;                         /* 4c a second object, a ball below it: was to notice hits that miss, but never does (HIT_CLOSE_BY) */
    int can_attack;                         /* 50 1: it looks out for the player (WANDER, GATHER). At random: the healthier he is, the seldomer */
    int attack_step;                        /* 54 the step in which its attack is active; 0: none */
    EnemySoundTypeControl *sound_control;   /* 58 */
    float speed_control;                    /* 5c its top speed is multiplied by this: about 1. These two are sgMathNoise1f's */
    float speed_control2;                   /* 60 */
    int first_type;                         /* 64 an EnemyBuzzType; NORMAL as soon as it has taken off or begun to fall */
    int finish_count;                       /* 68 how often it was hit while it lay there without health; the second kills it at once */
    int first_down;                         /* 6c 1: it has lain there from the beginning; until it gets up or dies it is not remembered */
} EnemyBuzzWork;                            /* 0x70 bytes */
typedef struct {                            /* of the second object */
    sfObj *original;                        /* 0 */
} EnemyBuzzWork2;

void EnemyBuzzConstruct(sfObj *obj);
void EnemyBuzzHandle(sfObj *obj);
void EnemyBuzzDraw(sfObj *obj);
void EnemyBuzzDestruct(sfObj *obj);
void EnemyBuzzDataPreserve(sfObj *obj);
void EnemyBuzzDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
