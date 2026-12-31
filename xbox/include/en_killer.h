/* sh4/game/enemy/killer: Walter Sullivan. en_killer.c: the man who hunts the player through the game; en_killer_last.c: the last fight, with his real
   body; en_killer_sub.c: what both need: his hands, weapons and animations. Names of structures, fields and functions are the developers'
   (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's (tools/xbox/offsets.py checks them). */
#ifndef EN_KILLER_H
#define EN_KILLER_H
#include "player.h"
#include "enemy.h"
#include "sys_sound.h"          /* SE_REVOLVER, SE_CHAINSAW_... and the doors' sounds */

/* ---------------------------------------------------------------- what all three files use */
#define PLAYER ENEMY_PLAYER_TYPE_PLAYER     /* he hunts only Henry */

/* a whole number from 0 to n - 1. XBOX: only for an n that is a constant: where n is calculated the Xbox program converts it with itof, and
   en_killer_last.c writes the expression out there (EnemyKillerLastControlReady, EnemyKillerLastControlBlow). */
static __inline int rand_int(int n) { float f = sgMathRandF() * n; return ftoi(f); }

/* the sounds */
#define SE_KILLER_DAMAGE 0xebf0
#define SE_KILLER_VOICE1 0xebf1
#define SE_KILLER_VOICE2 0xebf2
#define SE_KILLER_FALL 0xebf3
#define SE_KILLER_DAMAGE_HEAVY 0xebf5
#define SE_KILLER_DIE 0xec25                /* from here on: the last fight */
#define SE_KILLER_BODY_DAMAGE 0xec23
#define SE_KILLER_BODY_ROAR 0xec24
#define SE_KILLER_BODY_LAST_SPEAR 0xc672
#define SE_KILLER_BODY 0xf00a               /* goes on until it is stopped */

/* bone numbers of his model that this folder uses */
enum {
    KIL_BONE_FOOT_R = 4, KIL_BONE_FOOT_L = 7, KIL_BONE_CHEST = 9, KIL_BONE_HEAD = 0xb, KIL_BONE_SHOULDER_R = 0xc, KIL_BONE_SHOULDER_L = 0x11,
    KIL_BONE_WEAPON_L = 0x31, KIL_BONE_WEAPON_R, KIL_BONE_IK_L = 0x35, KIL_BONE_IK_R
};
#define KIL_BONE_IK_FOOT_L 0x33             /* where his feet have to stand (IK goals), as IK_L and IK_R are for his hands */
#define KIL_BONE_IK_FOOT_R 0x34
/* EnemyObjType: what he holds. GUN2 and GUN3 stand in one place (KIL_STEP_CM); PIPE2 is only in the last fight */
enum { KIL_TYPE_PIPE, KIL_TYPE_GUN, KIL_TYPE_CHAINSAW, KIL_TYPE_GUN2, KIL_TYPE_GUN3, KIL_TYPE_PIPE2 };
/* EnemyObjParameterType: his rows in enemy_parameter.c, and which animations (en_modeldata.c) */
#define KIL_PARAM_HUNT 0                    /* the man who hunts the player */
#define KIL_PARAM_LAST 1                    /* Walter in the last fight */
#define KIL_PARAM_BODY 2                    /* his real body; it has no row */
/* EnemyKillerSubWork.hand */
#define KIL_HAND_R 0                        /* pipe, chain saw or gun */
#define KIL_HAND_L 1                        /* always a gun */
/* model and texture types of the two in the last fight (en_modeldata.c); before it he has 0 */
#define KLL_MODEL 99                        /* Walter */
#define KLB_MODEL 98                        /* his real body */

typedef enum {                              /* 1, 2: struck from the front and from behind; S: the stronger one; U, D: on his back and on his face */
    EN_KIL_ANM_NT, EN_KIL_ANM_WALK, EN_KIL_ANM_BACK, EN_KIL_ANM_RUN,
    EN_KIL_ANM_BAS0, EN_KIL_ANM_BAS1,       /* 04 rests */
    EN_KIL_ANM_DMH1, EN_KIL_ANM_DMH2, EN_KIL_ANM_DMH1S, EN_KIL_ANM_DMH2S, EN_KIL_ANM_DMP1, EN_KIL_ANM_DMP2, EN_KIL_ANM_DMP1S, EN_KIL_ANM_DMP2S,
    EN_KIL_ANM_DMS1, EN_KIL_ANM_DMS2, EN_KIL_ANM_DMS1S, EN_KIL_ANM_DMS2S,       /* DM: he is hit */
    EN_KIL_ANM_XXU, EN_KIL_ANM_XXD,         /* 12 falls */
    EN_KIL_ANM_DNTU, EN_KIL_ANM_DNTD,       /* 14 lies */
    EN_KIL_ANM_UPU, EN_KIL_ANM_UPD,         /* 16 gets up */
    EN_KIL_ANM_ROTU, EN_KIL_ANM_ROTD,       /* 18 struggles on the ground */
    EN_KIL_ANM_XXG,                         /* 1a staggers for a while, then falls on his back */
    EN_KIL_ANM_DEADU, EN_KIL_ANM_DEADD,     /* 1b hit on the ground, and lies as if dead */
    /* 1: raises the gun, 2: aims, 3: shoots, 4: lets it down */
    EN_KIL_ANM_GUNR1, EN_KIL_ANM_GUNR2, EN_KIL_ANM_GUNR3, EN_KIL_ANM_GUNR4,     /* 1d right hand */
    EN_KIL_ANM_GUNL1, EN_KIL_ANM_GUNL2, EN_KIL_ANM_GUNL3, EN_KIL_ANM_GUNL4,     /* 21 left hand */
    EN_KIL_ANM_GUNB1, EN_KIL_ANM_GUNB2, EN_KIL_ANM_GUNB3, EN_KIL_ANM_GUNB4,     /* 25 both */
    EN_KIL_ANM_PIPEA, EN_KIL_ANM_PIPEB,     /* 29 strikes with the pipe; B takes twice as long and hurts more */
    EN_KIL_ANM_CHA1, EN_KIL_ANM_CHA2, EN_KIL_ANM_CHA3, EN_KIL_ANM_CHB1, EN_KIL_ANM_CHB2, EN_KIL_ANM_CHB3,       /* 2b chain saw: A stabs, B swings */
    EN_KIL_ANM_TURN                         /* 31 turns round once; only in the last fight, the other Walter has no file for it */
} EnemyKillerAnime;

/* EnemyKillerHand.rot_mode and EnemyKillerSubWork.head_mode */
enum {
    KIL_CONTROL_NONE,                       /* the animation alone moves it */
    KIL_CONTROL_AIM,
    KIL_CONTROL_END,                        /* goes back to the animation, then NONE */
    KIL_CONTROL_WAIT                        /* stays as it is; only the arms */
};
typedef struct {
    float arm_rot;                          /* 00 how far the arm is turned toward what he aims at: sideways ... */
    float arm_rot_v;                        /* 04 ... and up and down */
    int rot_mode;                           /* 08 */
    sfObj *weapon_obj;                      /* 0c */
    int bullet;                             /* 10 how many are left; a pipe or a chain saw has 0 */
    int fire_count;                         /* 14 frames since a shot, for the flash; -1: none */
} EnemyKillerHand;                          /* 0x18 bytes */
typedef struct {                            /* the beginning of EnemyObjCommonWork.work of both */
    sgVec4 head_rot;                        /* 00 */
    sgVec4 neck_rot;                        /* 10 */
    EnemyKillerHand hand[2];                /* 20 KIL_HAND_R, KIL_HAND_L */
    int head_mode;                          /* 50 */
    EnemyRwWork *rw_work;                   /* 54 */
    EnemyFmWork *fm_work;                   /* 58 */
    sfObj *target_obj;                      /* 5c whom he aims at; 0: the player */
    EnemyObjHook *animechange_hook;         /* 60 */
    EnemyObjHook *animeupdate_hook;         /* 64 */
    int falling_direction;                  /* 68 1: the last hit that stopped him came from behind, so he falls on his face. Added to ..._U */
} EnemyKillerSubWork;                       /* 0x6c bytes */

/* ---------------------------------------------------------------- en_killer.c. Its Construct, Handle ... are the only ones the game calls; they
   hand the last fight's two objects on to en_killer_last.c */
typedef enum {                              /* EnemyObjStep: which EnemyKillerControl... is at work; named after the functions */
    KIL_STEP_INIT, KIL_STEP_WANDER, KIL_STEP_RUN, KIL_STEP_CATTACK, KIL_STEP_APPROACH, KIL_STEP_READY, KIL_STEP_SHOOT, KIL_STEP_RAPIDFIRE,
    KIL_STEP_ESCAPE, KIL_STEP_DASH, KIL_STEP_ATTACK, KIL_STEP_INTERVAL, KIL_STEP_BACKSTEP, KIL_STEP_DAMAGE, KIL_STEP_DOWN, KIL_STEP_FINISH,
    KIL_STEP_CM, KIL_STEP_CM2,              /* the same function for both */
    KIL_STEP_WAIT, KIL_STEP_EVENT, KIL_STEP_TEST,
    KIL_STEP_MAX
} EnemyKillerStep;
typedef struct {                            /* EnemyObjCommonWork.work */
    EnemyKillerSubWork subwork;             /* 00 */
    sgVec4 target_pos;                      /* 6c where he wants to go; WAIT: the door he comes through, and [3] the way he looks then */
    int head_mode;                          /* 7c not used */
    int super_armor_count;                  /* 80 hits in a row, cleared by torch or saw: the second or third stops him */
    float super_armor_wait;                 /* 84 seconds since the last one; at 1.6 the count goes down by one and this begins again */
    int attack_hand;                        /* 88 the hand that shoots: KIL_HAND_... */
    BattleAttackKind attack_kind;           /* 8c 0: the pipe has hit or its time is over */
    float timer;                            /* 90 seconds; each step uses this and attack_timer for its own purpose */
    int attack_count;                       /* 94 CM: how often he has shot since he last aimed */
    float attack_timer;                     /* 98 */
    float distance;                         /* 9c to the player, in the last frame, while he aims (READY, RAPIDFIRE) */
    EnemySearchData *search;                /* a0 */
    EnemySenseData *player_check;           /* a4 */
    int sound_slot;                         /* a8 the chain saw; -1: silent */
    int sound_no;                           /* ac */
} EnemyKillerWork;                          /* 0xb0 bytes */

void EnemyKillerConstruct(sfObj *obj);
void EnemyKillerHandle(sfObj *obj);
void EnemyKillerDraw(sfObj *obj);
void EnemyKillerDestruct(sfObj *obj);
void EnemyKillerDataPreserve(sfObj *obj);
void EnemyKillerDataExtract(sfObj *obj);

/* ---------------------------------------------------------------- en_killer_last.c. Last: Walter as he fights; Body: his real body, a giant */
typedef enum {                              /* EnemyObjStep of Walter; named after the functions. I: before the spears are in the body */
    KLL_STEP_ROUND_I, KLL_STEP_ATTACK_I, KLL_STEP_READY_I, KLL_STEP_WARP_I, KLL_STEP_BLOW_I,
    KLL_STEP_EVENT1, KLL_STEP_EVENT2, KLL_STEP_EVENT3,
    KLL_STEP_APPROACH, KLL_STEP_ATTACK, KLL_STEP_READY, KLL_STEP_BLOW, KLL_STEP_DASH, KLL_STEP_CAUTION, KLL_STEP_INTERVAL, KLL_STEP_BACKSTEP,
    KLL_STEP_DAMAGE, KLL_STEP_FINISH, KLL_STEP_DEAD,
    KLL_STEP_MAX
} EnemyKillerLastStep;
/* EnemyKillerLastWork.avoid_check */
#define KLL_AVOID_NONE 0
#define KLL_AVOID_NOW  1                    /* the player dodges */
#define KLL_AVOID_OVER 2                    /* he has dodged, and has stopped */
typedef struct {                            /* EnemyObjCommonWork.work of Walter */
    EnemyKillerSubWork subwork;             /* 00 */
    sgVec4 target_pos;                      /* 6c where he wants to go */
    float timer;                            /* 7c seconds; each step uses these two for its own purpose */
    float timer2;                           /* 80 */
    int super_armor_count;                  /* 84 hits in a row, cleared by torch or saw: the third stops him */
    float super_armor_wait;                 /* 88 seconds since the last one; at 1.6 the count goes down by one and this begins again */
    BattleAttackKind attack_kind;           /* 8c 0: the attack has hit or is over */
    float blow_range;                       /* 90 how far his turn hurts: grows */
    int revenge;                            /* 94 hits he has taken and not paid back: the more, the fiercer he is */
    int avoid_check;                        /* 98 KLL_AVOID_...: whether the player dodged while he aimed */
    EnemySearchData *search;                /* 9c */
} EnemyKillerLastWork;                      /* 0xa0 bytes */

#define KLL_SPEAR_MAX 8
typedef struct {                            /* EnemyObjCommonWork.work of the body */
    float timer;                            /* 00 */
    EnemyObjHook *animechange_hook;         /* 04 */
    sgBone *spear_bone[KLL_SPEAR_MAX];      /* 08 the spears of the Holy Mother that stick in it */
    int spear_num;                          /* 28 -1: the umbilical cord has not been used yet */
    int sound_slot;                         /* 2c */
    int roar_on;                            /* 30 1: this roar has been heard */
    int damage_is_effective;                /* 34 1: all spears are in; now Walter can be hurt */
    int blood_count;                        /* 38 so many times it still bleeds */
    float blood_wait;                       /* 3c */
    int additional_damage;                  /* 40 1: bleeds where any of the spears is, 0: where the last one is */
} EnemyKillerBodyWork;                      /* 0x44 bytes */

void EnemyKillerLastConstruct(sfObj *obj);
void EnemyKillerLastHandle(sfObj *obj);
void EnemyKillerLastDraw(sfObj *obj);
void EnemyKillerLastDestruct(sfObj *obj);
void EnemyKillerLastDataPreserve(sfObj *obj);
void EnemyKillerLastDataExtract(sfObj *obj);
void EnemyKillerBodyConstruct(sfObj *obj);
void EnemyKillerBodyHandle(sfObj *obj);
void EnemyKillerBodyDraw(sfObj *obj);
void EnemyKillerBodyDestruct(sfObj *obj);
void EnemyKillerBodyStabSpear(sgBone *bone);                        /* the player has pushed a spear into it; bone: the spear */
int EnemyCheckStuckAllSpears(void);                                 /* 1: all eight are in it */
int EnemyKillerLastIsReadying(void);                                /* 1: he aims, shoots or lets his gun down */

/* ---------------------------------------------------------------- en_killer_sub.c */
int EnemyKillerCheckGun(sfObj *obj);                                /* 1: he has two guns */
void EnemyKillerSubConstruct(sfObj *obj);
void EnemyKillerSubDestruct(sfObj *obj);
void EnemyKillerWeaponDraw(sfObj *obj);
void EnemyKillerWeaponHidden(sfObj *obj);
void EnemyKillerSetHit(sfObj *obj);
void EnemyKillerSetLieHit(sfObj *obj);
void EnemyKillerEraseHit(sfObj *obj);
void EnemyKillerSetLighting(sfObj *obj);
void EnemyKillerSetTargetObj(sfObj *obj, sfObj *target);
sfObj *EnemyKillerTargetObj(sfObj *obj);
void EnemyKillerHeadControlStart(sfObj *obj);
void EnemyKillerHeadControlEnd(sfObj *obj);
void EnemyKillerHeadControlEndForce(sfObj *obj);
void EnemyKillerHeadControl(sfObj *obj);
void EnemyKillerRightHandControlStart(sfObj *obj);
void EnemyKillerLeftHandControlStart(sfObj *obj);
void EnemyKillerHandControlWait(sfObj *obj);
void EnemyKillerHandControlRestart(sfObj *obj);
void EnemyKillerHandControlEnd(sfObj *obj);
void EnemyKillerHandControlEndForce(sfObj *obj);
void EnemyKillerHandControl(sfObj *obj);
/* CanAttack: the player may be attacked now (EnemyMayAttackPlayer); CanFinish: he is dead. Both do not use obj */
int EnemyKillerCanAttack(sfObj *obj);
int EnemyKillerCanFinish(sfObj *obj);
/* what EnemyKillerCheckShootRange returns */
#define KIL_SHOOT_RANGE_OUT  0              /* the player is not before him or more than 15 m away, or there is a wall */
#define KIL_SHOOT_RANGE_IN   1              /* he can hit him */
#define KIL_SHOOT_RANGE_BACK 2              /* the same, but the player has his back to him; then walls are not asked for */
int EnemyKillerCheckShootRange(sfObj *obj);
void EnemyKillerReload(sfObj *obj);
int EnemyKillerBulletRest(sfObj *obj, int lr);
int EnemyKillerCanUseWeapon(sfObj *obj);                            /* 1: he has a pipe or the saw, or a bullet in one of his two guns */
int EnemyKillerCanUseGun(sfObj *obj);                               /* 1: there is a bullet left */
void EnemyKillerShoot(sfObj *obj, int hand, BattleAttackKind kind);
void EnemyKillerSubMove(sfObj *obj);
void EnemyKillerAnimeSet(sfObj *obj, EnemyKillerAnime anime);
void EnemyKillerSetDamageMotion(sfObj *obj, EnemyBattleDamage *bd);
void EnemyKillerSubDraw(sfObj *obj);
void EnemyKillerDamageSoundCall(sfObj *obj, EnemyBattleDamage *bd);
void EnemyKillerReflectSoundCall(sfObj *obj, EnemyBattleDamage *bd);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
