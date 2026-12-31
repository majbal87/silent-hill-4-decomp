/* sh4/game/enemy/flames: FLAMES, a ghost that burns: Jasper Gein (type 0). A second type, the developers' "oji", has the same code but no fire and
   no light. The top of en_flames.c tells how they behave; what all ghosts have in common: en_ghost.h. Names of structures, fields and functions are
   the developers' (prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_FLAMES_H
#define EN_FLAMES_H
#include "player.h"
#include "sg_light.h"
#include "en_ghost.h"

/* ---------------------------------------------------------------- en_flames.c */
/* EnemyObjType: also the model (en_modeldata.c) */
#define EN_FLA_TYPE_FIRE 0                  /* the one that burns, Jasper Gein */
#define EN_FLA_TYPE_OJI  1                  /* another ghost, without fire */
typedef enum {                              /* EnemyObjStep: the place in flames_jump_table; named after the functions EnemyFlamesControl... */
    EN_FLA_STEP_INIT, EN_FLA_STEP_FLOAT, EN_FLA_STEP_DESCENT, EN_FLA_STEP_APPROACH, EN_FLA_STEP_ATTACK, EN_FLA_STEP_BITE, EN_FLA_STEP_CONFRONT,
    EN_FLA_STEP_INTERVAL, EN_FLA_STEP_IN_WALL, EN_FLA_STEP_FROM_WALL, EN_FLA_STEP_DAMAGE, EN_FLA_STEP_DOWN, EN_FLA_STEP_EXORCISM_DOWN,
    EN_FLA_STEP_FINISHED, EN_FLA_STEP_WAIT, EN_FLA_STEP_EVENT_WAIT, EN_FLA_STEP_FLAG_WAIT, EN_FLA_STEP_TEST,
    EN_FLA_STEP_LEAVE                       /* 12 has no function: the player leaves the scene (EnemyFlamesDestruct) */
} EnemyFlamesStep;
typedef enum {                              /* EnemyObjMode: how EnemyFlamesMoveControl moves it */
    EN_FLA_MODE_FLOAT,                      /* 0 only drifts on with the speed it has */
    EN_FLA_MODE_MOVE,                       /* 1 toward `target` */
    EN_FLA_MODE_BITE,                       /* 2 the same, but gathers speed faster; it takes up less room then */
    EN_FLA_MODE_DAMAGE,                     /* 3 stops soon */
    EN_FLA_MODE_SEIZE,                      /* 4 these three: not at all. SEIZE: it takes up more room than usual */
    EN_FLA_MODE_FINISHED, EN_FLA_MODE_WALL
} EnemyFlamesMode;
typedef enum {                              /* the animations */
    EN_FLA_ANM_NT,                          /* 00 floats */
    EN_FLA_ANM_NT2, EN_FLA_ANM_NT3,         /* 01 keeps away from the player, far from him and near him (INTERVAL) */
    EN_FLA_ANM_MOVE, EN_FLA_ANM_BACK,       /* 03 floats along, backwards */
    EN_FLA_ANM_DM,                          /* 05 plus an EnemyBattleDamageAnimeNumber: is hit; so 05 to 0x15 */
    EN_FLA_ANM_XX = 0xd,                    /* 0d from here on, of these: hit and falls */
    EN_FLA_ANM_XXC = 0x14,                  /* 14 of these too: falls after the chainsaw, a candle or the medallion. This one,
                                               DNT, DDM, UP and TDM: + falling_direction */
    EN_FLA_ANM_DMC_END = 0x16,              /* 16 the saw has let go */
    EN_FLA_ANM_DNT = 0x17,                  /* 17 lies */
    EN_FLA_ANM_DDM = 0x19,                  /* 19 is hit while it lies, or stirs by itself */
    EN_FLA_ANM_UP = 0x1b,                   /* 1b gets up */
    EN_FLA_ANM_ATT1 = 0x1d, EN_FLA_ANM_ATT2,                /* 1d strikes with its hand */
    EN_FLA_ANM_BITE1, EN_FLA_ANM_BITE2, EN_FLA_ANM_BITE3,   /* 1f reaches for the heart, holds it, lets go */
    EN_FLA_ANM_FROM_WALL,                   /* 22 comes out of a wall */
    EN_FLA_ANM_TDM = 0x24                   /* 24 writhes under the sword */
} EnemyFlamesAnime;
typedef enum {                              /* EnemyFlamesWork.flame_rise_mode: what the fire does */
    EN_FLA_FIRE_RISE,                       /* 0 grows, then BURN */
    EN_FLA_FIRE_FALL,                       /* 1 goes out */
    EN_FLA_FIRE_BURN,                       /* 2 */
    EN_FLA_FIRE_HP,                         /* 3 small, the smaller the less hp it has */
    EN_FLA_FIRE_FULL                        /* 4 grows, and stays */
} EnemyFlamesFireMode;
typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target;                          /* 00 where it goes */
    sgVec4 moves;                           /* 10 its speed, per second */
    sgVec4 attack_pos;                      /* 20 where it holds the player's heart, at its mouth: from its own place and as it is turned */
    sgLight light;                          /* 30 type 0 only */
    float flame_force;                      /* 80 0 to 1: how much it burns; its curse too depends on it. Type 1: always 1 */
    float flame_force_rise;                 /* 84 its change: sgMathNoise1f's */
    float timer;                            /* 88 seconds, for each step's own purpose */
    float slowly;                           /* 8c 0 to 1: how much candles and the medallion slow it down */
    int falling_direction;                  /* 90 0, 1: which of two animations when it falls and lies */
    int down_count;                         /* 94 goes up by 1 when it gets up, then is halved if it had no health; the higher, the less health
                                               it gets back. 0 when the sword is pulled out, or when a candle or the medallion strikes it down */
    int flame_rise_mode;                    /* 98 an EnemyFlamesFireMode */
    int counter;                            /* 9c 1: bites as soon as it is done with the hit, turns faster then, and hits do not stop it */
    int same_attack;                        /* a0 how many hits in a row have given the animation it was in already */
    EnemyObjHook *animechange_hook;         /* a4 */
    EnemyObjHook *animeupdate_hook;         /* a8 */
    EnemyRwWork *rw_work;                   /* ac */
    EnemyFmWork *fm_work;                   /* b0 not used: it never gets a motion */
    sfObj *particle_obj;                    /* b4 holds the fire: an EnemyFlamesParticleWork; 0: no fire */
    EnemySoundTypeControl *sound_control;   /* b8 */
} EnemyFlamesWork;                          /* 0xc0 bytes */
typedef char EnemyFlamesWork_size_check[sizeof(EnemyFlamesWork) == 0xc0 ? 1 : -1];
#define EN_FLA_FIRE_MAX 17
typedef struct {                            /* where it burns */
    char bone_name;                         /* 00 */
    char particle_num;                      /* 01 how many flames */
    char tex_rate;                          /* 02 percent: how likely a flame has the first of the two textures */
    char local_flag;                        /* 03 1: not at the bone itself, but at pos */
    float width;                            /* 04 of one flame */
    float height;                           /* 08 */
    float pos[3];                           /* 0c */
} EnemyFlamesSkeleton;                      /* 0x18 bytes */
typedef struct {
    EnemyParticleList plist[EN_FLA_FIRE_MAX];   /* 00 */
    sfAllocateList local_bones;             /* 88 bones of its own for the fires with a local_flag */
} EnemyFlamesParticleWork;                  /* 0x94 bytes */

void EnemyFlamesConstruct(sfObj *obj);
void EnemyFlamesHandle(sfObj *obj);
void EnemyFlamesDraw(sfObj *obj);
void EnemyFlamesDestruct(sfObj *obj);
void EnemyFlamesDataPreserve(sfObj *obj);
void EnemyFlamesDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
