/* sh4/game/enemy/ghost: what the ghosts share: MULTI, PICKGIRL, FLAMES, FAT and SCRATCH (EnemyIsGhost); NURSE, who is no ghost, uses the code too.
   The ordinary one, multi/en_multi.c, is the pattern for the others.

   Whose ghosts they are is known from the story, not from this code: PICKGIRL type 0 is Cynthia Velasquez (subway), FLAMES type 0 Jasper Gein
   (forest), FAT Andrew DeSalvo (water prison), SCRATCH Richard Braintree (building world).

   What all ghosts have in common:
   - All but SCRATCH, which walks, float. MULTI, PICKGIRL and FAT go into walls and come out again; FLAMES only comes out.
   - Whoever is near is hurt by their curse (EnemyBattleAttackSetDamageExtent; explained in player_battle_curse.c). Candles and the saint medallion
     hurt the ghost in turn: its exorcism_damage. The medallion also protects Henry; that is decided in three places, one of them for the stain
     (en_ghoststain.c).
   - Most of them can seize Henry by the heart (EnemyGhostCommonPlayerBattleHit...; player_battle_hit.c).
   - They cannot be killed. A ghost without health lies on the floor for one to two minutes (PICKGIRL mostly only for seconds), and for ten to twenty
   if something holy has struck it down; then it gets up with half of its health (FAT with 40%). While it lies there (ENEMY_CONDITION_DYING) Henry can
   pin it down with a sword (player_sword.c). Only that makes it ENEMY_CONDITION_DEAD, until he pulls the sword out again.
   - If he leaves the scene they are remembered (en_manage.c), recover, and can come after him, as told next. A pinned one stays where it is, but its
   down_timer runs off all the same, and after that its health comes back too.

   How a ghost follows Henry, which is spread over several files:
   - In the same scene by the steps of its own kind, told at the top of its file (en_multi.c: CHASE, and THROUGH_WALL, CHASE_IN_WALL and
     APPEAR_FROM_WALL when a wall is between).
   - From another scene of the same stage: EnemyManageExecute (en_manage.c) goes through the enemies it remembers in every frame, and through
     EnemyKindExecuteWaiting every ghost comes to EnemyGhostCommonAnotherExecuteWaiting (en_ghost_common_control.c). That asks
     EnemyManageMayAppearGhost whether this ghost may come into this scene (its floor, and rules for single scenes and ghosts), and
     EnemyGetGhostWaitTime how long Henry must have been here first: 0 but for a few scenes of the water prison and the building world.
   - Then EnemyGhostCommonAnotherConstruct makes a stand-in that nobody sees. It waits until the ghost could get up and has all its health again, and
     then in each frame with a chance of 5% changes into the real ghost (EnemyGhostCommonAnotherShiftToNormal). That one is made with
     ENEMY_STATUS_ANOTHERSCENE, which means: its first step is the one inside a wall, and from there it comes out as in the first case.
   - The tables of the scenes place the same ghost (GHOST_ID) in several scenes. If it is remembered somewhere else, no second one is made
     (EnemyManageEntry).

   Names of structures, fields and functions are the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the
   Xbox's (tools/xbox/offsets.py checks them). */
#ifndef EN_GHOST_H
#define EN_GHOST_H
#include "enemy.h"
#include "en_pendulum.h"        /* EnemyFeet */

/* ---------------------------------------------------------------- effect/en_effect_sticky.c, here because a ghost's own structures hold it (the
   other effects: en_hit_effect.h): threads between a ghost and the wall it comes out of */
typedef struct EnemyEffectStickyWork EnemyEffectStickyWork;
typedef struct {                            /* where a thread is fastened */
    int bone;                               /* 00 the ghost's bone ... */
    float pos[3];                           /* 04 ... and the place, as that bone sees it */
    float y_deviation;                      /* 10 its end on the wall is that much lower than the bone (below 0: higher) */
    int direction;                          /* 14 an EN_STRING_... */
} EnemyEffectStickyBone;                    /* 0x18 bytes */
EnemyEffectStickyWork *EnemyEffectStickyConstruct(sfObj *obj, EnemyEffectStickyBone *psb, int data_max);
void EnemyEffectStickyDestruct(EnemyEffectStickyWork *esw);
void EnemyEffectStickyStart(EnemyEffectStickyWork *esw, float *wall_pos, float *normal);
void EnemyEffectStickyCut(EnemyEffectStickyWork *esw);
int EnemyEffectStickyCheckDisappear(EnemyEffectStickyWork *esw);
void EnemyEffectStickyControl(EnemyEffectStickyWork *esw);
void EnemyEffectStickyDraw(EnemyEffectStickyWork *esw);

/* ---------------------------------------------------------------- en_ghoststain.c: the dark stain on a wall out of which a ghost comes, with spots,
   drips and drops around it */
#define EN_STAIN_DIV 9                      /* the stain is a net of 9 x 9 points, moving a little */
#define EN_STAIN_SPOT_MAX 25
#define EN_STAIN_DRIP_MAX 16
#define EN_STAIN_DROP_MAX 5
/* EnemyGhostStainWork.spot_type: what belongs to the stain */
#define EN_STAIN_TYPE_NO_SPOTS   0
#define EN_STAIN_TYPE_SPOTS      1          /* spots, drips and drops */
#define EN_STAIN_TYPE_THIN_WALL  2          /* the same, and the stain is on both sides of the wall */
#define EN_STAIN_TYPE_ONLY_SPOTS 3          /* spots and drips, no drops and no stain: in demos and for the haunting in room 302 */
/* EnemyGhostStainWork.step */
#define EN_STAIN_STEP_APPEAR     0
#define EN_STAIN_STEP_STAY       1
#define EN_STAIN_STEP_DISAPPEAR  2
/* EnemyGhostSpotWork.step */
#define EN_SPOT_STEP_THERE       0
#define EN_SPOT_STEP_DISAPPEAR   1
#define EN_SPOT_STEP_GONE        2
/* cylinder_mode of both: the shape of the wall under the stain */
#define EN_STAIN_ON_PLANE        0
#define EN_STAIN_ON_CYLINDER     1          /* a round wall: scenes 21, 31 and 33 of the water prison (EnemyGetCylinderCenterPos) */
#define EN_STAIN_ON_DRUM         2          /* never: EnemyGetDrumCenterPos always gives 0 */
typedef struct {
    float size_w;                           /* 00 half of the net's width ... */
    float size_h;                           /* 04 ... and of its height */
    float appear_time;                      /* 08 seconds, as all below */
    float spot_appear_wait_time;            /* 0c */
    float spot_appear_time;                 /* 10 */
    float disappear_wait_time;              /* 14 */
    float disappear_time;                   /* 18 */
} EnemyGhostStainParameter;                 /* 0x1c bytes */
typedef struct {                            /* the spots around a stain: an object of its own */
    sgVec4 center_org;                      /* 000 */
    sgVec4 center[EN_STAIN_SPOT_MAX];       /* 010 of each spot; [3]: how it is turned */
    sgVec4 drop_pos[EN_STAIN_DROP_MAX];     /* 1a0 on the floor; [3]: how it is turned, 1.7e38: none */
    sgVec4 normal;                          /* 1f0 */
    sgVec4 floor_normal;                    /* 200 */
    sgVec4 cylinder_center;                 /* 210 */
    sgVec4 drum_center_line;                /* 220 */
    float size[EN_STAIN_SPOT_MAX];          /* 230 a factor on the size of its picture */
    float drip_range[EN_STAIN_DRIP_MAX];    /* 294 how far it has run down */
    float drip_limit[EN_STAIN_DRIP_MAX];    /* 2d4 and how far it will */
    int tex_type[EN_STAIN_DRIP_MAX];        /* 314 which picture; -1: not there yet */
    short timer[EN_STAIN_SPOT_MAX];         /* 354 these three in 1/1024 seconds, counted down when it disappears; below 0 it fades */
    short timer2[EN_STAIN_DRIP_MAX];        /* 386 */
    short timer3[EN_STAIN_DROP_MAX];        /* 3a6 */
    float double_range;                     /* 3b0 as in EnemyGhostStainWork, but only on the side that `normal` points to */
    float disappear_time;                   /* 3b4 seconds a thing takes to fade */
    float exorcism_damage;                  /* 3b8 as in EnemyGhostStainWork, of this frame */
    short appear_spot;                      /* 3bc how many there are; the next two too */
    short appear_drip;                      /* 3be */
    short appear_drop;                      /* 3c0 below 0: there will be none */
    short cylinder_mode;                    /* 3c2 */
    short step;                             /* 3c4 EN_SPOT_STEP_... */
    short spot_type;                        /* 3c6 EN_STAIN_TYPE_... */
    sfObj *myobj;                           /* 3c8 */
    char drip_table_copy[EN_STAIN_SPOT_MAX];    /* 3cc for each spot the number of its drip; -1: none */
} EnemyGhostSpotWork;                       /* 0x3e8 bytes */
typedef struct {
    sgVec4 center;                          /* 000 */
    sgVec4 normal;                          /* 010 */
    sgVec4 cylinder_center;                 /* 020 */
    sgVec4 drum_center_line;                /* 030 */
    EnemyGhostStainParameter parameter;     /* 040 */
    float width[EN_STAIN_DIV];              /* 05c where the lines of the net are, from the middle; the ..._add belong to sgMathNoise1f */
    float width_add[EN_STAIN_DIV];          /* 080 */
    float height[EN_STAIN_DIV];             /* 0a4 */
    float height_add[EN_STAIN_DIV];         /* 0c8 */
    float strength;                         /* 0ec 0 to 1 */
    float alpha[4];                         /* 0f0 of the four pictures that lie over each other, up to about 128 */
    float alpha_add[4];                     /* 100 */
    float double_range;                     /* 110 not 0: a thin wall; the stain is drawn on both sides, so far from its middle */
    int cylinder_mode;                      /* 114 an EN_STAIN_ON_... */
    int step;                               /* 118 EN_STAIN_STEP_... */
    float timer;                            /* 11c seconds since it began; while it disappears it starts below 0 */
    float attack_wait;                      /* 120 seconds until it may hurt again */
    int spot_type;                          /* 124 EN_STAIN_TYPE_... */
    EnemyGhostSpotWork *spot;               /* 128 0: no spots */
    sfObj *myobj;                           /* 12c */
    float exorcism_damage;                  /* 130 what candles or the medallion have done to it: seconds that it disappears sooner */
    EnemyBattleAttack *attack;              /* 134 0: none now */
} EnemyGhostStainWork;                      /* 0x138 bytes */
EnemyGhostStainWork *EnemyGhostStainConstruct(float *center, float *normal, int spot, float double_range, EnemyGhostStainParameter *gsp);
void EnemyGhostStainDestruct(EnemyGhostStainWork *pgs);
void EnemyGhostStainSetThreadDemo(EnemyGhostStainWork *pgs);
void EnemyGhostStainDisappear(EnemyGhostStainWork *pgs);

/* ---------------------------------------------------------------- en_ghost_common.c */
/* how a ghost floats (EnemyGhostCommonHeightControl). NOMOVE: its height is left alone. NORMAL: up and down at random around its height. SLOW: the
   same, gently. STAY: straight to its height. ..._IW ("in wall"): the floor does not count, for ways through walls and floors. INTOFLOOR and
   INTOCEILING. THROUGH and THROUGH_STAY: like NORMAL and STAY, but not even the bottom of the scene counts. FALL: down to the floor */
typedef enum {                              /* one byte on the PS2 */
    ENEMY_GHOST_FLOAT_NOMOVE, ENEMY_GHOST_FLOAT_NORMAL, ENEMY_GHOST_FLOAT_SLOW, ENEMY_GHOST_FLOAT_STAY, ENEMY_GHOST_FLOAT_NORMAL_IW,
    ENEMY_GHOST_FLOAT_SLOW_IW, ENEMY_GHOST_FLOAT_STAY_IW, ENEMY_GHOST_FLOAT_INTOFLOOR, ENEMY_GHOST_FLOAT_INTOCEILING,
    ENEMY_GHOST_FLOAT_THROUGH, ENEMY_GHOST_FLOAT_THROUGH_STAY, ENEMY_GHOST_FLOAT_FALL
} EnemyGhostFloatMode;
typedef struct {                            /* a ghost's own table for that. y points down: heights above the floor are positive here */
    float lower_limit;                      /* 00 its middle stays that high above the floor */
    float fall_limit;                       /* 04 the same when it has fallen */
    float rise_speed;                       /* 08 per second */
    float descent_speed;                    /* 0c */
    float fall_speed;                       /* 10 */
    float noise_limit;                      /* 14 these four: the floating at random, sgMathNoise1f */
    float noise_rate;                       /* 18 */
    float noise_t_rate;                     /* 1c */
    float noise_a_rate;                     /* 20 */
} EnemyGhostFloatParameter;                 /* 0x24 bytes */
typedef struct {                            /* a ghost's own table about its feet */
    int bone_name[2];                       /* 00 the bones that hold the legs' IK handles */
    int heel_bone_name[2];                  /* 08 */
    int toe_bone_name[2];                   /* 10 */
    int waist_bone_name;                    /* 18 */
    EnemyFeetParameter fparam;              /* 1c */
} EnemyGhostFeetParameter;                  /* 0x50 bytes */

/* EnemyGhostCommonWork.sticky_mode: the threads between the ghost and the wall */
#define GHOST_STICKY_NONE    0
#define GHOST_STICKY_HOLD    1
#define GHOST_STICKY_CUT     2              /* they are cut, and disappear; then NONE */
/* EnemyGhostCommonWork.sound_type: where its sound is */
#define GHOST_SOUND_NONE     0
#define GHOST_SOUND_AT_GHOST 1
#define GHOST_SOUND_AT_WALL  2              /* at enter_pos */
typedef struct {                            /* EnemyObjCommonWork.ghost_common_work */
    sgVec4 target_pos;                      /* 00 where it goes; for the ghost's own steps (FLAMES has its own field) and for the ways inside walls */
    sgVec4 enter_pos;                       /* 10 where it goes into or comes out of a wall; [3]: that point's number (EnemySearchPointDataWrite) */
    sgVec4 wall_normal;                     /* 20 out of the wall; see EnemyGhostCommonSearchEnterPoint for a thin one */
    EnemyMeasureTargetData measure_target;  /* 30 for EnemyGhostCommonSetEventMeasureTargetNearXZ */
    sfObj *parent;                          /* 3c the ghost */
    sfObj *myobj;                           /* 40 the helper object that holds this memory */
    int center_bone;                        /* 44 nobody reads it */
    EnemySearchData *search_d;              /* 48 its way through the room */
    EnemyEffectStickyWork *sticky_work;     /* 4c */
    EnemyGhostStainWork *stain_work;        /* 50 0: no stain, or it is left to disappear by itself */
    EnemyIKHandle *feet_IKHandle[2];        /* 54 */
    EnemyFeet *feet;                        /* 5c */
    EnemyGhostFeetParameter *feet_parameter;    /* 60 */
    EnemyGhostFloatParameter *float_parameter;  /* 64 */
    EnemyBlockHitWork *block_hit_work;      /* 68 always 0: set_block_hit makes none */
    float standard_height;                  /* 6c these two are heights of its middle in the world: where it wants to be ... */
    float height;                           /* 70 ... and where it is */
    float height_accel;                     /* 74 how much `height` changes in this frame, while it floats at random */
    EnemyGhostFloatMode float_mode;         /* 78 */
    char search_mode;                       /* 7c 1: on its way to a wall, to go through it */
    char sticky_mode;                       /* 7d a GHOST_STICKY_... */
    char move_mode;                         /* 7e a GHOST_MOVE_... */
    char landing;                           /* 7f 1: it has fallen to the floor */
    char sound_type;                        /* 80 a GHOST_SOUND_... */
    int sound_no;                           /* 84 */
    int sound_slot;                         /* 88 */
    float transparency;                     /* 8c 0: solid, 1: not drawn */
    float wall_thickness;                   /* 90 0: a thick wall */
    float hide_time;                        /* 94 seconds since it was last on the screen */
    float down_timer;                       /* 98 seconds until it gets up; at 0 the ghost's own code makes it */
    float block_hit_ratio;                  /* 9c these three: for the block that is never made */
    float block_hit_front;                  /* a0 */
    float block_hit_rear;                   /* a4 */
    EnemyObjHook *animechange_hook;         /* a8 */
    EnemyObjHook *animeupdate_hook;         /* ac */
    EnemyGhostStainParameter *gs_parameter; /* b0 */
    EnemyPlayerDirectionDifferentData player_dirdiff;   /* b4 for the change of move_mode */
} EnemyGhostCommonWork;                     /* 0xc0 bytes */

int EnemyGhostCommonWorkConstruct(sfObj *obj, int center_bone_name);
void EnemyGhostCommonWorkDestruct(sfObj *obj);
void EnemyGhostCommonStickyInit(sfObj *obj, EnemyEffectStickyBone *psb, int data_max);
void EnemyGhostCommonFeetInit(sfObj *obj, EnemyGhostFeetParameter *pfp);
void EnemyGhostCommonStainSetParameter(sfObj *obj, EnemyGhostStainParameter *psp);
void EnemyGhostCommonCheckEnterStage(sfObj *obj);
float *EnemyGhostCommonTargetPos(sfObj *obj);
void *EnemyGhostCommonSearchWork(sfObj *obj);
void EnemyGhostCommonFeetSetMode(sfObj *obj, EnemyFeetMode mode);
void EnemyGhostCommonFeetSwingStart(sfObj *obj);
void EnemyGhostCommonFeetSwingStop(sfObj *obj);
void EnemyGhostCommonSoundCall(sfObj *obj, int sound);
void EnemyGhostCommonWallSoundCall(sfObj *obj, int sound);
void EnemyGhostCommonSoundStop(sfObj *obj);
void EnemyGhostCommonStainAppear(sfObj *obj, int splash);
void EnemyGhostCommonStainDisappear(sfObj *obj);
void EnemyGhostCommonStickyAppear(sfObj *obj);
void EnemyGhostCommonStickyCut(sfObj *obj);
void EnemyGhostCommonSetTransparency(sfObj *obj, float transparency);
float EnemyGhostCommonGetTransparency(sfObj *obj);
void EnemyGhostCommonHandle(sfObj *obj);
void EnemyGhostCommonDraw(sfObj *obj);
void EnemyGhostCommonDrawCharacter(sfObj *obj);
int EnemyGhostCommonCheckNearGhostPoint(float *pos, float range);
void EnemyGhostCommonResetPath(sfObj *obj);
int EnemyGhostCommonCheckPath(sfObj *obj, float *target, float *pos);
#define GHOST_PATH_NONE      (-1)           /* what EnemyGhostCommonSearchPath returns: there is no way */
#define GHOST_PATH_GO        0              /* just go to dst */
#define GHOST_PATH_WALL_NEAR 1              /* dst is a wall that it has to go through, and near ... */
#define GHOST_PATH_WALL_FAR  2              /* ... or still far */
int EnemyGhostCommonSearchPath(sfObj *obj, float *dst, float *target, float *pos, float hit_range, float broad_range);
int EnemyGhostCommonSearchPathDirect(sfObj *obj, float *dst, float *target, float *pos, float hit_range, float broad_range);
#define GHOST_POINT_NONE     0              /* what EnemyGhostCommonSearchAppearPoint returns: there is no free point */
#define GHOST_POINT_IN_WALL  1
#define GHOST_POINT_IN_ROOM  2              /* a "warp point"; never, no scene has any */
int EnemyGhostCommonSearchAppearPoint(float *dst, float *pos, float warp_prob, float *ignore_pos);
#define GHOST_WALL_NONE      0              /* what the next three return: no wall there, or no free ghost point */
#define GHOST_WALL_THICK     1
#define GHOST_WALL_THIN      2              /* a room lies behind it: the ghost can go through */
int EnemyGhostCommonSearchEnterPoint(sfObj *obj, float *dst, float *pos);
int EnemyGhostCommonSetEnterPoint(sfObj *obj, float *pos);
int EnemyGhostCommonSetEnterPointByNum(sfObj *obj, int num);
void EnemyGhostCommonWarpPointLock(sfObj *obj, float *pos);
void EnemyGhostCommonEnterPointUnlock(sfObj *obj);
void EnemyGhostCommonReverseWallNormal(sfObj *obj);
void EnemyGhostCommonGetEnterPos(sfObj *obj, float *pos);
void EnemyGhostCommonGetWallNormal(sfObj *obj, float *normal);
float EnemyGhostCommonGetWallThickness(sfObj *obj);
void EnemyGhostCommonSetEventMeasureTargetNearXZ(sfObj *obj, float *target, float *pos, float dist, void (*exec_func)(void *, int));
void EnemyGhostCommonSetFloatParameter(sfObj *obj, EnemyGhostFloatParameter *pfp);
void EnemyGhostCommonResetHeight(sfObj *obj, float standard_height);        /* these two: above the floor; a height above it is below 0 */
void EnemyGhostCommonSetHeight(sfObj *obj, float standard_height);
void EnemyGhostCommonResetHeightTarget(sfObj *obj, float standard_height);  /* these two: in the world */
void EnemyGhostCommonSetHeightTarget(sfObj *obj, float standard_height);
void EnemyGhostCommonSetHeightAccel(sfObj *obj, float accel);
void EnemyGhostCommonSetFloatMode(sfObj *obj, EnemyGhostFloatMode mode);
void EnemyGhostCommonHeightControl(sfObj *obj);
int EnemyGhostCommonCheckLanding(sfObj *obj);
void EnemyGhostCommonResetHideTime(sfObj *obj);
float EnemyGhostCommonHideTime(sfObj *obj);
void EnemyGhostCommonSetDownTimer(sfObj *obj, float time);
void EnemyGhostCommonAddDownTimer(sfObj *obj, float time);
float EnemyGhostCommonDownTimer(sfObj *obj);
void EnemyGhostCommonSetBlockHit(sfObj *obj, float front, float rear);
void EnemyGhostCommonDeleteBlockHit(sfObj *obj);
/* EnemyGhostCommonWork.move_mode: how fast the ghost is to be. SLOW and FAST change into each other (EnemyGhostCommonHandle) */
#define GHOST_MOVE_ANY  0                   /* that does not count now */
#define GHOST_MOVE_SLOW 1                   /* the player looks this way */
#define GHOST_MOVE_FAST 2                   /* he does not */
void EnemyGhostCommonResetMoveMode(sfObj *obj, int move_mode);
int EnemyGhostCommonMoveMode(sfObj *obj);
#define GHOST_ARRIVAL_NO     0              /* what EnemyGhostCommonCheckPlayerArrival returns. The callers only ask whether it is 0 */
#define GHOST_ARRIVAL_FREE   1              /* no wall in between */
#define GHOST_ARRIVAL_HEIGHT 2              /* there is one, but his height fits */
int EnemyGhostCommonCheckPlayerArrival(sfObj *obj, float check_height);
int EnemyGhostCommonPlayerBattleHitHoldSetHeart(float time, float damage);
int EnemyGhostCommonPlayerBattleHitSetHeartPos(float *pos);
void EnemyGhostCommonPlayerBattleHitGetHeartPos(float *pos);
void EnemyGhostCommonPlayerRelease(void);

/* ---------------------------------------------------------------- en_ghost_common_control.c: the ways of ghosts through walls. Each of the three
   goes on from frame to frame by the object's sub step (at first ENEMY_SUB_STEP_BEGIN) and gives 0 as long as nothing special has happened */
typedef struct {                            /* a ghost's own table for going through a wall */
    int enter_anime;                        /* 00 */
    float move_speed;                       /* 04 per second */
    float rot_limit;                        /* 08 per second */
    float stain_appear_range;               /* 0c this near to the wall the stain appears, and the ghost becomes ENEMY_CONDITION_INVINCIBLE */
    float stain_disappear_range;            /* 10 this far inside the wall it has gone (the stain itself is given up before that) */
    float through_range;                    /* 14 this near to the wall enter_anime starts; plus the wall's thickness: the speed through a thin one */
    int enter_sound;                        /* 18 */
} EnemyGhostWallThroughParameter;           /* 0x1c bytes */
typedef struct {                            /* ... for being in a wall */
    float warp_rate;                        /* 00 no effect: how much it prefers points in the room, but there are none (...SearchAppearPoint) */
    float awake_rate;                       /* 04 how likely it is in each frame to look for a way out; nearer than target_range it always does */
    float trap_rate;                        /* 08 no effect: EnemyCheckGhostTrap always returns 0 */
    float move_speed;                       /* 0c per second; a quarter of it until it has found a way out */
    float target_range;                     /* 10 it wants to appear this far in front of the player, where he looks */
    float stain_appear_range;               /* 14 it goes to a place this far behind the wall's surface ... */
    float appear_range;                     /* 18 ... and is there when it is this near to it */
} EnemyGhostInWallParameter;                /* 0x1c bytes */
/* EnemyGhostAppearFromWallParameter.anime_type */
#define GHOST_ANIME_COMES_OUT 0             /* the animation itself comes out of the wall */
#define GHOST_ANIME_IN_PLACE  1             /* it stays in place, and the ghost is moved */
typedef struct {                            /* ... for coming out of a wall */
    int appear_anime;                       /* 00 */
    int anime_type;                         /* 04 a GHOST_ANIME_... */
    int neutral_anime;                      /* 08 */
    int neutral_anime_valiation;            /* 0c how many of them there are */
    float move_speed;                       /* 10 per second, inside the wall */
    float move_range;                       /* 14 COMES_OUT: so far in front of the wall it is put; IN_PLACE: how fast it moves out, per second */
    float appear_range;                     /* 18 this near to the surface it becomes visible and appear_anime starts */
    float stain_appear_range;               /* 1c it starts this far behind the surface; then the stain appears */
    float stain_disappear_range;            /* 20 not used */
    float awake_rate;                       /* 24 when it is out: how likely it is in each frame to go on */
    float normal_height;                    /* 28 at which it floats afterwards */
    int float_start_frame;                  /* 2c COMES_OUT: the frame from which it floats freely; IN_PLACE: not used */
    int appear_sound;                       /* 30 */
} EnemyGhostAppearFromWallParameter;        /* 0x34 bytes */
/* what the three return, besides 0 */
#define GHOST_THROUGH_NO_WAY  (-1)          /* no free ghost point, or no way to it */
#define GHOST_THROUGH_ON_WAY  1             /* to the wall. Once the stain is there it is 0, until one of the next two */
#define GHOST_THROUGH_INSIDE  2             /* it is in the wall */
#define GHOST_THROUGH_BEHIND  3             /* it has gone through a thin one */
#define GHOST_IN_WALL_READY   1             /* it is behind the surface of a wall, ready to come out */
#define GHOST_IN_WALL_THIN    2             /* 2 m to one side of a thin wall, to go through it */
#define GHOST_IN_WALL_ROOM    3             /* at a place in the room; never, as no scene has such points */
#define GHOST_APPEAR_COMING   1             /* from the stain on */
#define GHOST_APPEAR_OUT      2             /* it floats freely; with COMES_OUT its animation may not be over yet */
#define GHOST_APPEAR_FINISHED 3             /* it goes on to something else */
int EnemyGhostCommonThroughWall(sfObj *obj, EnemyGhostWallThroughParameter *pwp);
int EnemyGhostCommonInWall(sfObj *obj, EnemyGhostInWallParameter *pip);
int EnemyGhostCommonAppearFromWall(sfObj *obj, EnemyGhostAppearFromWallParameter *paw);
int EnemyGhostCommonCheckAppearFinish(sfObj *obj);              /* 1: it is out of the wall */
/* a ghost that is in another scene than the player */
void EnemyGhostCommonAnotherDestruct(sfObj *obj);
void EnemyGhostCommonAnotherDataPreserve(sfObj *obj);
void EnemyGhostCommonAnotherExecuteWaiting(EnemyManageDataOne *data);

/* ---------------------------------------------------------------- en_wall_ghost.c: the ghost that hangs in a wall */
sfObj *EnemyWallGhostConstruct(void);
void EnemyWallGhostAppear(float *pos, float *normal);
void EnemyWallGhostDisappear(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
