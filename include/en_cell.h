/* sh4/game/enemy/cell: "cells", flat things that crawl over floors and walls. They are only drawn as pictures on the surface below them and do nobody
   any harm. Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are
   the PC's. */
#ifndef EN_CELL_H
#define EN_CELL_H
#include "gamemain.h"           /* GAME_STAGE_... */
#include "player.h"
#include "enemy.h"
#include "en_texture.h"
#include "sg_intersect.h"       /* sgAABB */

typedef enum {                              /* EnemyObjStep; named after the functions */
    EN_CELL_STEP_INIT, EN_CELL_STEP_WANDER,
    EN_CELL_STEP_APPROACH, EN_CELL_STEP_APPROACH_KILLER,        /* 2 to the player; 3 to Walter (ENEMY_KIND_KILLER) */
    EN_CELL_STEP_ESCAPE                                         /* 4 not used */
} EnemyCellStep;

/* EnemyObjType */
#define CELL_TYPE_STRIP  0                  /* a small strip that bends like a leech (en_hil.c); the only type in the scenes */
#define CELL_TYPE_SQUARE 1                  /* a small square */
#define CELL_TYPE_BIG    2                  /* a strip ten times as big, and faint */

typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 wall_normal;                     /* 00 of the surface it sits on */
    sgVec4 bpos[4];                         /* 10 the points of its body behind the front one */
    float dir;                              /* 50 how far it turns in a frame */
    float dir_add;                          /* 54 sgMathNoise1f's, for dir */
    float move_speed;                       /* 58 */
    float move_speed_add;                   /* 5c sgMathNoise1f's, for move_speed */
    float viscosity;                        /* 60 how much its body stays behind, 0 to 1 */
    float old_pos[3];                       /* 64 not used */
    int texanime_count;                     /* 70 the picture's number, 20 a second */
    float texanime_count2;                  /* 74 seconds */
} EnemyCellWork;                            /* 0x80 bytes */
typedef char EnemyCellWork_size_check[sizeof(EnemyCellWork) == 0x80 ? 1 : -1];

void EnemyCellConstruct(sfObj *obj);
void EnemyCellHandle(sfObj *obj);
void EnemyCellDraw(sfObj *obj);
void EnemyCellDestruct(sfObj *obj);
void EnemyCellDataPreserve(sfObj *obj);
void EnemyCellDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
