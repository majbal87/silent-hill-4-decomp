/* sh4/game/enemy/en_pendulum.c: the feet of somebody who floats. They hang from the hips like pendulums: they fall, are dragged along, swing,
   do not go through walls and stay within what a leg can do. The ghosts use it (ghost/en_ghost_common.c).
   Names are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's (tools/xbox/offsets.py checks
   them). Everything stands twice, once for each leg, in the order in which the ghost names its bones (en_ghost_common.c). */
#ifndef EN_PENDULUM_H
#define EN_PENDULUM_H
#include "enemy.h"

typedef enum {                              /* one byte on the PS2 */
    ENEMY_FEET_MODE_NORMAL,                 /* walls and floors stop the feet */
    ENEMY_FEET_MODE_ONLY_FLOOR,             /* only floors do */
    ENEMY_FEET_MODE_CIRCLELIMIT,            /* from here on the legs may point in any direction */
    ENEMY_FEET_MODE_NOCHECK_ALL,            /* nothing stops them */
    ENEMY_FEET_MODE_CLOSE,                  /* the heels go to target_pos; then FIX */
    ENEMY_FEET_MODE_CLOSE_PRE,              /* stands still, until the owner sets CLOSE */
    ENEMY_FEET_MODE_FIX                     /* stands still for EnemyFeetMove; the feet of ghosts then belong to the animation */
} EnemyFeetMode;
typedef struct {                            /* lengths at scale 1, angles in radians */
    float leg_length;                       /* 00 */
    float foot_size;                        /* 04  from the heel to the toes */
    float foot_thickness;                   /* 08 */
    float angle_limit_h;                    /* 0c  how far a leg may point away from "straight back" */
    float angle_limit_fh;                   /* 10  the foot against the calf, sideways */
    float angle_limit_fvl;                  /* 14  up and down: least */
    float angle_limit_fvh;                  /* 18  and most */
    float leg_minimum;                      /* 1c  least distance from the hips to hit_pos */
    float move_limit_minimum;               /* 20  the same on the plan: least */
    float move_limit_maximum;               /* 24  and most */
    float attenuation_air;                  /* 28  share of the speed that is lost in each frame, */
    float attenuation;                      /* 2c  ... and when the foot touches something */
    float approach_speed;                   /* 30  a foot is never moved faster than this sideways or up, per second */
} EnemyFeetParameter;                       /* 0x34 bytes */
typedef struct {
    sgVec4 hit_pos[2];                      /* 000 the points that fall and touch things: the heels after a reset, from the next frame on the toes */
    sgVec4 move[2];                         /* 020 speeds, per second */
    sgVec4 heel_pos[2];                     /* 040 the results: heels, */
    sgVec4 toe_pos[2];                      /* 060 toes */
    sgVec4 old_crotch_pos[2];               /* 080 where the legs hung from in the last frame */
    sgVec4 target_pos[2];                   /* 0a0 for ENEMY_FEET_MODE_CLOSE */
    sgVec4 foot_rot[2];                     /* 0c0 and the feet's rotations */
    float angle_v[2];                       /* 0e0 the foot against the calf, up and down; huge after a reset */
    float friction[2];                      /* 0e8 for how long the foot has been touching something, in seconds */
    float friction_limit[2];                /* 0f0 after that long it comes loose */
    EnemyFeetParameter *fparam;             /* 0f8 */
    EnemyFeetMode mode;                     /* 0fc */
    int swing_mode;                         /* 100 1: the swinging starts again and again, 0: it dies away */
    int reset;                              /* 104 not 0: start again from heel_pos and foot_rot */
    float swing;                            /* 108 both legs swing sideways together: how far, */
    float swing_add;                        /* 10c ... and the change in this frame */
    float scale;                            /* 110 size of the body */
} EnemyFeet;                                /* 0x114 bytes */

EnemyFeet *EnemyFeetWorkAllocate(sfObj *obj);
void EnemyFeetConstruct(EnemyFeet *pef, EnemyFeetParameter *fparam);
void EnemyFeetResetPos(EnemyFeet *pef, float (*heel_pos)[4], float (*foot_rot)[4]);     /* arrays of two, here and below */
void EnemyFeetSetMode(EnemyFeet *pef, EnemyFeetMode mode);
EnemyFeetMode EnemyFeetGetMode(EnemyFeet *pef);
void EnemyFeetSetSwingMode(EnemyFeet *pef, int mode);
void EnemyFeetSetScale(EnemyFeet *pef, float scale);
void EnemyFeetMove(EnemyFeet *pef, float (*crotch_pos)[4], float *waist_rot, float (*calf_rot)[4]);     /* once per frame */
void EnemyFeetSetTarget(EnemyFeet *pef, float (*target_pos)[4]);
void EnemyFeetGetPosAndRot(EnemyFeet *pef, float (*heel_pos)[4], float (*foot_rot)[4]);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
