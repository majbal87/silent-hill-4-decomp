/* sh4/game/enemy/twins: the Twin Victims, two heads on one body that walks on its hands. The top of en_twins.c tells how they behave.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_TWINS_H
#define EN_TWINS_H
#include "gamemain.h"           /* GAME_STAGE_... */
#include "player.h"
#include "enemy.h"

/* EnemyObjType: the model (en_modeldata.c) */
#define EN_TWN_TYPE_NORMAL 0
#define EN_TWN_TYPE_STRONG 1                /* has more health (enemy_parameter.c); only in the past home */
#define EN_TWN_TYPE_SMALL  2                /* added to one of the two: the same at three quarters of the size */

typedef enum {                              /* EnemyObjStep: which EnemyTwinsControl... function runs. Named after the functions */
    EN_TWN_STEP_INIT, EN_TWN_STEP_WANDER, EN_TWN_STEP_POSE, EN_TWN_STEP_DASH, EN_TWN_STEP_CAUTION, EN_TWN_STEP_INTERVAL,
    EN_TWN_STEP_APPROACH, EN_TWN_STEP_ATTACK, EN_TWN_STEP_JUMP_ATTACK, EN_TWN_STEP_BACK_ATTACK, EN_TWN_STEP_ESCAPE, EN_TWN_STEP_DAMAGE,
    EN_TWN_STEP_DOWN, EN_TWN_STEP_DEAD, EN_TWN_STEP_EVENT, EN_TWN_STEP_TEST,
    EN_TWN_STEP_MAX
} EnemyTwinsStep;
typedef enum {                              /* the animations */
    EN_TWN_ANM_NT,                          /* 00 stands */
    EN_TWN_ANM_LOOK, EN_TWN_ANM_POINT,
    EN_TWN_ANM_PEND,                        /* 03 stops pointing */
    EN_TWN_ANM_WLK, EN_TWN_ANM_TURN, EN_TWN_ANM_RUN,
    EN_TWN_ANM_DMP1, EN_TWN_ANM_DMP2, EN_TWN_ANM_DMS1, EN_TWN_ANM_DMS2,     /* 07 hurt; ...1 hit from the front, ...2 from behind */
    EN_TWN_ANM_XXP1, EN_TWN_ANM_XXP2, EN_TWN_ANM_XXS1, EN_TWN_ANM_XXS2,     /* 0b hurt, and falls */
    EN_TWN_ANM_DNT,                         /* 0f lies */
    EN_TWN_ANM_UP,                          /* 10 gets up */
    EN_TWN_ANM_ROT,                         /* 11 struggles on the ground */
    EN_TWN_ANM_ATT1, EN_TWN_ANM_ATT2,       /* 12 hits with one hand; jumps at him */
    EN_TWN_ANM_ATT3                         /* 14 spins round and hits */
} EnemyTwinsAnime;

typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target_pos;                      /* 00 where it wants to go */
    sgVec4 hitback;                         /* 10 the push of the hits, added up; fades quickly */
    EnemySearchData *search;                /* 20 */
    EnemySenseData *player_check;           /* 24 */
    float anime_speed;                      /* 28 not used */
    float move_speed;                       /* 2c 0 to 1: rises to full speed in half a second after it starts to walk or run */
    float timer;                            /* 30 seconds; each step uses it for its own purpose */
    float attack_timer;                     /* 34 seconds until it may attack again */
    int finish_count;                       /* 38 finishing attacks it has taken on the ground; the second kills it at once */
    BattleAttackKind attack_kind;           /* 3c the attack under way, until it has hit or run out; else BAK_NOTHING */
    int target_player;                      /* 40 an EnemyPlayerType: whom it hunts */
    int first_pose;                         /* 44 1: it has not noticed anybody yet */
    sfObj *tmp_obj;                         /* 48 nothing sets it. EnemyTwinsDestruct would delete it for a twin of an event (ENEMY_STATUS_EVENT_1) */
} EnemyTwinsWork;                           /* 0x50 bytes */
typedef char EnemyTwinsWork_size_check[sizeof(EnemyTwinsWork) == 0x50 ? 1 : -1];

void EnemyTwinsConstruct(sfObj *obj);
void EnemyTwinsHandle(sfObj *obj);
void EnemyTwinsDraw(sfObj *obj);
void EnemyTwinsDestruct(sfObj *obj);
void EnemyTwinsDataPreserve(sfObj *obj);
void EnemyTwinsDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
