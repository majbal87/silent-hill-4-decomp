/* sh4/game/enemy/hyena: the dogs (players call them Sniffer Dogs). The top of en_hyena.c tells how they behave; en_hyena_tangue.c is their long
   tongue. Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef EN_HYENA_H
#define EN_HYENA_H
#include "player.h"             /* playerw, player_ext_info */
#include "enemy.h"

/* ---------------------------------------------------------------- en_hyena_tangue.c (the developers' spelling): the tongue is a chain of bones */
#define HYENA_TONGUE_NUM 8                  /* its bones: 1a to 21 */
typedef struct {                            /* one bone of the tongue */
    int stat;                               /* 00 TONGUE_... (en_hyena_tangue.c): whether it hangs free, touches something, is bent too far */
    int old_stat;                           /* 04 stat in the last frame */
    sgVec4 v;                               /* 08 where it is */
    sgVec4 old_v;                           /* 18 v in the last frame */
    sgVec4 mv;                              /* 28 set, but nobody asks for it */
    float weight;                           /* 38 how fast it falls; the same for all */
    float length;                           /* 3c from here to the next one */
    float bend_limit;                       /* 40 radians: how far it may turn off from the direction of the one before it */
    sgBone *bone;                           /* 44 */
    sgVec4 bk_quat;                         /* 48 its rotation when the dog was made */
} HyenaTonguePoint;                         /* 0x58 bytes */

HyenaTonguePoint *EnemyHyenaTongueGetWork(sfObj *obj, int num);
void EnemyHyenaTongueDeleteWork(HyenaTonguePoint *ton);
void EnemyHyenaTongueInit(sfObj *obj, HyenaTonguePoint *ton, int num, float rot);
void EnemyHyenaTongueBendlimitSetDefault(sfObj *obj, HyenaTonguePoint *ton, int num);
void EnemyHyenaTongueBendlimitSetSoft(sfObj *obj, HyenaTonguePoint *ton, int num);
void EnemyHyenaTongueUpdate(sfObj *obj, HyenaTonguePoint *ton, int num);
void EnemyHyenaTongueStraight(sfObj *obj, HyenaTonguePoint *ton, int num, float rad_x, float rad_y);
void EnemyHyenaTongueReflectionRot(sfObj *obj, HyenaTonguePoint *ton, int num);

/* ---------------------------------------------------------------- en_hyena.c */
/* EnemyObjType: the model */
#define HYENA_TYPE_NORMAL 0
#define HYENA_TYPE_HOLD   1                 /* after its bite it holds on to the leg (EN_HYENA_STEP_HOLDING) */
typedef enum {                              /* what it is after. It never chooses EILEEN, and never finds a TERRITORY: EnemyHyenaTargetSearch_sub */
    HYENA_TARGET_NONE = -1, HYENA_TARGET_PLAYER = 0, HYENA_TARGET_HENRY = 0, HYENA_TARGET_EILEEN = 1, HYENA_TARGET_PLAYER_MAX = 1,
    HYENA_TARGET_BLOOD = 100, HYENA_TARGET_TERRITORY = 200
} EnemyHyenaTarget;
typedef enum {                              /* the animations. In the comments: the number of the first one in the line */
    EN_HYENA_ANM_MIN,
    EN_HYENA_ANM_ATT1 = 0,                  /* 00 leaps out of a run */
    EN_HYENA_ANM_ATT2,                      /* 01 bites */
    EN_HYENA_ANM_ATT3,                      /* 02 holds a leg with its teeth */
    EN_HYENA_ANM_DIEL, EN_HYENA_ANM_DIER,   /* 03 a last twitch, on its left or right side. Begins and ends in the same pose, that of a dead dog */
    EN_HYENA_ANM_DMH1, EN_HYENA_ANM_DMH2, EN_HYENA_ANM_DMP1, EN_HYENA_ANM_DMP2, EN_HYENA_ANM_DMP3, EN_HYENA_ANM_DMP4, EN_HYENA_ANM_DMS1,  /* 05 */
    EN_HYENA_ANM_DMS2,                      /* 0c DM: hurt, stays on its feet. Which one: EnemyHyenaDamageAdditional */
    EN_HYENA_ANM_NT,                        /* 0d stands ("neutral") */
    EN_HYENA_ANM_ROTL, EN_HYENA_ANM_ROTR,   /* 0e struggles on the ground, on its left or right side */
    EN_HYENA_ANM_RUN,                       /* 10 */
    EN_HYENA_ANM_STY1,                      /* 11 smells the ground */
    EN_HYENA_ANM_STY2,                      /* 12 drinks blood */
    EN_HYENA_ANM_STY3,                      /* 13 growls */
    EN_HYENA_ANM_STY4,                      /* 14 lies */
    EN_HYENA_ANM_STY5,                      /* 15 lies down; backwards: gets up again */
    EN_HYENA_ANM_STY6,                      /* 16 is about to growl */
    EN_HYENA_ANM_UPL, EN_HYENA_ANM_UPR,     /* 17 gets up after ROTL or ROTR */
    EN_HYENA_ANM_WLK, EN_HYENA_ANM_WLK2,    /* 19 walks; WLK2: when it is after Henry */
    EN_HYENA_ANM_WLKB,                      /* 1b leaps back */
    EN_HYENA_ANM_XXC, EN_HYENA_ANM_XXG1, EN_HYENA_ANM_XXG2, EN_HYENA_ANM_XXG3, EN_HYENA_ANM_XXP1, EN_HYENA_ANM_XXP2, EN_HYENA_ANM_XXP3,    /* 1c */
    EN_HYENA_ANM_XXP4, EN_HYENA_ANM_XXS1, EN_HYENA_ANM_XXS2,    /* 23 XX: hurt, and falls. To which side: down_lr in EnemyHyenaAnimeSet */
    EN_HYENA_ANM_DED,                       /* 26 a dog that is dead from the beginning */
    EN_HYENA_ANM_MAX = 0x26, EN_HYENA_ANM_NUM
} EnemyHyenaAnime;
typedef enum {                              /* EnemyObjStep: which EnemyHyenaControl... function runs. Named after the functions. FINISH is not used */
    EN_HYENA_STEP_INIT, EN_HYENA_STEP_NT, EN_HYENA_STEP_WANDER, EN_HYENA_STEP_DESCENT, EN_HYENA_STEP_APPROACH, EN_HYENA_STEP_LIE_DOWN,
    EN_HYENA_STEP_SMELL, EN_HYENA_STEP_RUN_ATTACK, EN_HYENA_STEP_WALK_ATTACK, EN_HYENA_STEP_HOLDING, EN_HYENA_STEP_ESCAPE,
    EN_HYENA_STEP_DAMAGE, EN_HYENA_STEP_DOWN, EN_HYENA_STEP_STRUGGLE, EN_HYENA_STEP_FINISH, EN_HYENA_STEP_DEAD,
    EN_HYENA_STEP_DEAD_ABRUPTLY, EN_HYENA_STEP_DEAD_DEMO, EN_HYENA_STEP_RISE, EN_HYENA_STEP_THREATEN, EN_HYENA_STEP_BACKSTEP,
    EN_HYENA_STEP_BLOOD_SIP, EN_HYENA_STEP_SMELL_TERRITORY, EN_HYENA_STEP_BACKSTEP_ATTACK, EN_HYENA_STEP_NONE = 0xffff
} EnemyHyenaStep;
typedef struct {                            /* how far an animation carries it in the frames staf to endf: by `move` altogether */
    int staf;                               /* 00 -1: the end of the table */
    int endf;                               /* 04 */
    sgVec4 move;                            /* 08 z is forward, x to the left */
} _MotionLinkMoveParam;                     /* 0x18 bytes */

/* EnemyHyenaWork.wander_next */
#define HYENA_WANDER_SMELL      0
#define HYENA_WANDER_LIE_DOWN   1
#define HYENA_WANDER_STAND      2
/* EnemyHyenaWork.tougue_mode */
#define HYENA_TONGUE_HANGS      0
#define HYENA_TONGUE_STRAIGHT   1
#define HYENA_TONGUE_AS_IT_IS   2           /* as the animation has it */
/* EnemyHyenaWork.down_lr */
#define HYENA_SIDE_LEFT         0
#define HYENA_SIDE_RIGHT        1

typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target_pos;                      /* 000 where it wants to go. If it is after Henry this follows him (EnemyHyenaTargetPosUpdate) */
    EnemySenseData *player_check;           /* 010 taken and given back, not used otherwise */
    float anime_speed;                      /* 014 multiplies how far the animation carries it; the animation itself plays at 1, or backwards when
                                                   it gets up from lying */
    float pow;                              /* 018 how fast it falls (DESCENT), units a second */
    EnemyObjHook *animechange_hook;         /* 01c */
    EnemyObjHook *animeupdate_hook;         /* 020 */
    EnemyHyenaTarget target;                /* 024 */
    short target_player;                    /* 028 its place in playerw: 0, or -1 if it is not after Henry */
    short target_bodypart;                  /* 02a the leg it holds: HOLD_AT_FOOT_L or HOLD_AT_FOOT_R */
    float target_rad;                       /* 02c the direction it turns to */
    u16 old_step;                           /* 030 the step before this one */
    u16 next_step;                          /* 032 the step it has asked for; EN_HYENA_STEP_NONE: none */
    EnemyHyenaAnime old_anime;              /* 034 the animation before this one */
    PlayerExtStatus old_playerstat;         /* 038 what Henry did in the last frame; PLAYER_STAT_ABSENT if it was not after him */
    sgVec4 rot;                             /* 03c radians. Only [1] is used: the direction it looks in */
    char run;                               /* 04c 1: it runs or leaps (RUN, ATT1) */
    char wander_lr;                         /* 04d the side of a turn that is not toward Henry; at random */
    char wander_horming;                    /* 04e "homing". 1: the next turn is toward Henry */
    char target_find;                       /* 04f 1: it has noticed something, and goes there when the round of the animation is over */
    char down_lr;                           /* 050 the side it has fallen to, HYENA_SIDE_...; LEFT also while it stands */
    char set_blood;                         /* 051 1: its pool of blood is there */
    char bone_ctrl_false;                   /* 052 1: it lies dead from the beginning, only the animation moves its body */
    char anime_chg;                         /* 053 set and cleared, but nobody asks for it */
    char anime_just_set;                    /* 054 meant: an animation has begun in this frame. Always 0 when asked for: the update hook clears it
                                                   at once */
    char target_dummy_enable;               /* 055 1: it does not go straight at Henry, but at a place that swings to and fro beside him. Chosen
                                                   with the target: two times in three (EnemyHyenaTargetDummyPlayerInit) */
    char target_dummy_lr;                   /* 056 to which side that place moves now */
    char oiuti;                             /* 057 1: it lies dying (DEAD) and can be finished off */
    char stamp_cnt;                         /* 058 finishing attacks it has taken; two at most */
    char stamp_dead;                        /* 059 1: such an attack has just hit it, and DEAD has to show it */
    char kill_counted;                      /* 05a */
    char chainsaw_damage_se_timer;          /* 05b frames until the chainsaw makes it cry again */
    u16 anime_play_timer;                   /* 05c frames since the animation began; nobody asks for it */
    short wander_cnt;                       /* 05e turns before it stops wandering; see EnemyHyenaControlWander */
    short wander_next;                      /* 060 what it does then: HYENA_WANDER_... */
    short angry_timer;                      /* 062 from here to frighten_disable_timer: frames. While this one runs it gives up Henry only if it
                                                   runs against something */
    short ignore_blood_timer;               /* 064 it does not notice blood */
    short ignore_terri_timer;               /* 066 ... or a territory */
    short ignore_play_timer;                /* 068 ... or Henry, unless he touches or hurts it */
    short invalid_walkattack_timer;         /* 06a it does not begin to growl at him out of APPROACH */
    short frighten_disable_timer;           /* 06c nothing frightens it */
    short play_anime_times;                 /* 06e how often the animation still has to play */
    short run_attack_cnt;                   /* 070 leaps in a row that have hit nobody; after two it comes walking */
    short tougue_mode;                      /* 072 HYENA_TONGUE_... */
    short oiuti_timer;                      /* 074 frames until it is dead for good */
    float src_threaten_dist;                /* 078 how far away Henry was when it began to growl */
    float nt_inter_time;                    /* 07c always -1: see EnemyHyenaAnimeNTInterTime */
    float holding_dist;                     /* 080 how far its nose was from holding_pos when it took hold */
    float old_epos_x;                       /* 084 where it was in the last frame */
    float old_epos_z;                       /* 088 */
    float target_dummy_rot;                 /* 08c a random angle that nobody asks for */
    sgVec4 target_dummy_move;               /* 090 [0]: how far beside Henry that place is now */
    sgVec4 old_terri_pos;                   /* 0a0 not used */
    sgVec4 holding_pos;                     /* 0b0 where the leg was when it took hold */
    sgVec4 ppos;                            /* 0c0 where Henry was when it began to growl */
    EnemySenseResult blood_res;             /* 0d0 the pool of blood it has found */
    int loop_se;                            /* 0ec the long sound it makes; 0: none */
    int loop_se_slot;                       /* 0f0 */
    BattleDamageType bd_type;               /* 0f4 bd: the last hit */
    BattleAttackKind bd_kind;               /* 0f8 */
    float bd_shock;                         /* 0fc */
    sgVec4 bd_dir;                          /* 100 in the world, not as the dog sees it */
    sgVec4 ffoot;                           /* 110 a point in front of it. The next two follow it: its spine bends after them (EnemyHyenaFootMove) */
    sgVec4 waist;                           /* 120 */
    sgVec4 bfoot;                           /* 130 */
    HyenaTonguePoint *tongue;               /* 140 */
    float neck_now_rad;                     /* 144 how far its head is turned */
    char flag[2];                           /* 148 flag and wk: 0 when a step begins; each step uses them for its own purpose:
                                                   flag[0] APPROACH, ESCAPE: it has to stop running; RUN_ATTACK: it has hit; THREATEN: it still turns
                                                   after Henry; BLOOD_SIP: the sound has begun. flag[1] BLOOD_SIP: the first round is over */
    sfWork wk[2];                           /* 14c wk[0] frames: that it has run on the spot (EnemyHyenaRunCornerCheck); in HOLDING, since Henry died.
                                                   wk[1] is not used */
    short rest_timer;                       /* 154 frames; runs down to 0 */
    short step_timer;                       /* 156 frames since the step began */
} EnemyHyenaWork;                           /* 0x158 bytes */

void EnemyHyenaConstruct(sfObj *obj);
void EnemyHyenaHandle(sfObj *obj);
void EnemyHyenaDraw(sfObj *obj);                                    /* empty */
void EnemyHyenaDestruct(sfObj *obj);
void EnemyHyenaDataPreserve(sfObj *obj);
void EnemyHyenaDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
