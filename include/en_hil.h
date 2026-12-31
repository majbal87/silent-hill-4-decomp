/* sh4/game/enemy/hil: the leeches (Japanese hiru) of the water prison and the building world; a few are in the subway and at GAME_STAGE_HOME.
   Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the
   PC's. */
#ifndef EN_HIL_H
#define EN_HIL_H
#include "gamemain.h"           /* GAME_STAGE_..., gamew */
#include "player.h"
#include "game_battle.h"        /* before enemy.h, which has only a part of it */
#include "enemy.h"
#include "en_texture.h"
#include "sg_intersect.h"       /* sgLine */

typedef enum {                              /* EnemyObjStep: which function of en_hil.c is at work; named after the functions */
    EN_HIL_STEP_INIT, EN_HIL_STEP_WANDER, EN_HIL_STEP_APPROACH, EN_HIL_STEP_ESCAPE,
    EN_HIL_STEP_FALL,                       /* 4 hurt: it comes off the wall and lies on its back */
    EN_HIL_STEP_FALL2,                      /* 5 lets itself drop from the ceiling, or has lost its hold */
    EN_HIL_STEP_CRUSH                       /* 6 becomes a stain */
} EnemyHilStep;
typedef enum { EN_HIL_ANM_NT, EN_HIL_ANM_FALL, EN_HIL_ANM_CRUSH, EN_HIL_ANM_RISE } EnemyHilAnime;
typedef enum {                              /* EnemyObjMode */
    EN_HIL_MODE_CRAWL,                      /* 0 EnemyHilSkeletonControl bends it, no animation */
    EN_HIL_MODE_ANIME, EN_HIL_MODE_CRUSHED,
    EN_HIL_MODE_BOUNCE,                     /* 3 has touched the floor */
    EN_HIL_MODE_FALL,
    EN_HIL_MODE_THROUGH                     /* 5 for one frame: goes through the floor it sits on, to its underside */
} EnemyHilMode;

/* EnemyObjType: its size. In the water prison EnemyHilConstruct adds HIL_TYPE_WATER: the same sizes with another model */
#define HIL_TYPE_SMALL  0
#define HIL_TYPE_MIDDLE 1
#define HIL_TYPE_BIG    2
#define HIL_TYPE_WATER  3

typedef struct {                            /* its trail: work of its helper object */
    sgVec4 pos_m[13];                       /* 000 the points that are drawn */
    sgVec4 pos[36];                         /* 0d0 where its end was, every 20th of a second; [3]: how far from the one after it */
    float timer;                            /* 310 */
    float transparency;                     /* 314 1: gone */
} EnemyHilMucus;                            /* 0x320 bytes */
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 wall_normal;                     /* 00 of the surface it sits on */
    sgVec4 direction;                       /* 10 where it looked when the trail was last drawn */
    sgVec4 bpos[4];                         /* 20 its bones, from the front */
    sgVec4 move;                            /* 60 while it falls: how fast */
    sgVec4 old_pos;                         /* 70 ... and where it was */
    sfObj *mucus_obj;                       /* 80 */
    EnemyHilMucus *mucus;                   /* 84 */
    float dir;                              /* 88 how far it turns in a frame; falling: the way it will lie; crushed: the size of the stain */
    float dir_add;                          /* 8c for sgMathNoise1f; falling: how much of the turn is done; crushed: how big it is already */
    int now_speed;                          /* 90 1: the faster of its two speeds, EnemyParameterMoveSpeed2 */
    float speed_scale;                      /* 94 1 / root of its size */
    float move_speed;                       /* 98 falling: seconds it has lain still */
    float move_speed_add;                   /* 9c */
    float timer;                            /* a0 seconds */
    float viscosity;                        /* a4 how much its bones stay behind, 0 to 1 */
    int limit_type;                         /* a8 which area of its scene it keeps to (limit_move); 0: none */
    int is_limit;                           /* ac 1: it has come to the area's edge */
    int tex_type;                           /* b0 the stain's picture, 0 to 2, or CRUSH_TEX_NONE */
    float tex_rot;                          /* b4 */
    int drip_tex_type;                      /* b8 what runs down the wall: CRUSH_TEX_DRIP or the one after it; 0: nothing */
    float drip_range;                       /* bc how far it has run */
    float attack_timer;                     /* c0 seconds until it may hurt again */
    int on_attack;                          /* c4 HIL_ATTACK_... */
    int fall_sound;                         /* c8 1: it has been heard */
    EnemySoundTypeControl *sound_control;   /* cc */
} EnemyHilWork;                             /* 0xd0 bytes */
typedef char EnemyHil_size_check[sizeof(EnemyHilWork) == 0xd0 && sizeof(EnemyHilMucus) == 0x320 ? 1 : -1];

void EnemyHilConstruct(sfObj *obj);
void EnemyHilHandle(sfObj *obj);
void EnemyHilDraw(sfObj *obj);
void EnemyHilDestruct(sfObj *obj);
void EnemyHilDataPreserve(sfObj *obj);
void EnemyHilDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
