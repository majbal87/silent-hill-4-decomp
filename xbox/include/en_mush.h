/* sh4/game/enemy/mush: the mushrooms ("mush") that stand in some scenes and grow out of HYENA, TWINS and JINMEN that have been dead for long
   (hardly ever here, see the BUG in EnemyManageSceneSet). Touching one hurts. Names of structures, fields and functions are the developers'
   (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's (tools/xbox/offsets.py checks them). */
#ifndef EN_MUSH_H
#define EN_MUSH_H
#include "gamemain.h"
#include "enemy.h"

/* ---------------------------------------------------------------- en_mush.c */
enum { EN_MUSH_ANM_CLOSED, EN_MUSH_ANM_OPEN };
enum { EN_MUSH_MODE_CLOSED, EN_MUSH_MODE_OPENING, EN_MUSH_MODE_OPEN };      /* EnemyObjMode */
typedef enum {                              /* EnemyObjStep: the place in mush_jump_table; named after the functions EnemyMushControl... */
    EN_MUSH_STEP_INIT, EN_MUSH_STEP_GROW, EN_MUSH_STEP_STAND, EN_MUSH_STEP_DEAD, EN_MUSH_STEP_WAIT, EN_MUSH_STEP_EVENT, EN_MUSH_STEP_EVENT_WAIT
} EnemyMushStep;
#define MUSH_TYPE_NORMAL 0                  /* EnemyObjType: it grows ... */
#define MUSH_TYPE_SMALL  1                  /* ... or is small, and nearly full-grown from the start */
/* EnemyMushWork.reset_flag */
#define MUSH_GROWTH_AGAIN (-1)              /* begins again from nothing */
#define MUSH_GROWTH_NEW   0                 /* has not grown yet: chance decides how far it is already */
#define MUSH_GROWTH_SET   1                 /* has its growth */
#define EN_MUSH_POINT_NUM 6
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 pos[EN_MUSH_POINT_NUM];          /* 00 points of the stem in the world, from the bottom up; the last is the top */
    float growth;                           /* 60 */
    float growth_speed;                     /* 64 a second */
    float max_growth;                       /* 68 */
    float growth_scale;                     /* 6c its height is growth times this */
    float wither;                           /* 70 1: fresh, 0: sunk to the ground */
    float transparency;                     /* 74 */
    float swing_h;                          /* 78 how it sways: these are sgMathNoise1f's. h: how far to the side the top is */
    float swing_h_add;                      /* 7c */
    float swing_v;                          /* 80 the top's height (below 0: y points down) */
    float swing_v_add;                      /* 84 */
    float swing_r;                          /* 88 how fast it circles */
    float swing_r_add;                      /* 8c */
    float swing_rot;                        /* 90 the side to which it leans */
    float timer;                            /* 94 seconds */
    int reset_flag;                         /* 98 MUSH_GROWTH_... */
    int clip_part_num;                      /* 9c a wider part of it, for the test whether it stands before the camera */
    EnemySoundTypeControl *sound_control;   /* a0 */
} EnemyMushWork;                            /* 0xa4 bytes */

void EnemyMushConstruct(sfObj *obj);
void EnemyMushHandle(sfObj *obj);
void EnemyMushDraw(sfObj *obj);                 /* an empty function */
void EnemyMushDestruct(sfObj *obj);
void EnemyMushDataPreserve(sfObj *obj);
void EnemyMushDataExtract(sfObj *obj);
sfObj *EnemyMushSprout(float *pos, float time);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
