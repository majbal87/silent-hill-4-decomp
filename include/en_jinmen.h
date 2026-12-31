/* sh4/game/enemy/jinmen: "man face", the ape-like "Gumheads" of the game's guides. The top of en_jinmen.c tells how they behave.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef EN_JINMEN_H
#define EN_JINMEN_H
#include "player.h"
#include "enemy.h"

/* EnemyObjType: the first two are also the model (en_modeldata.c). For those that only leap by (ENEMY_STATUS_EVENT_1) type 1 does not mean a thief:
   these begin up to 3 m to the side and go askew (EnemyJinmenControlJump) */
#define EN_JIN_TYPE_NORMAL 0
#define EN_JIN_TYPE_THIEF  1                /* faster, and steals from Henry */
#define EN_JIN_TYPE_GUARD  2                /* added to one of the two: stays where it was put (EN_JIN_STEP_GUARD), and never steals */
#define EN_JIN_MODEL_JUMP  2                /* only a model: of those that leap by (EN_JIN_STEP_JUMP) */

typedef enum {                              /* where its first head looks. Nothing sets OBJ and TARGET */
    EN_JIN_VIEW_NOTHING,                    /* straight ahead; at the start and after DAMAGE as the animation has it */
    EN_JIN_VIEW_PLAYER, EN_JIN_VIEW_OBJ,
    EN_JIN_VIEW_ENEMY,                      /* 3 at the Gumhead whose message it has heard */
    EN_JIN_VIEW_TARGET,
    EN_JIN_VIEW_DAMAGE                      /* 5 wherever the animation turns it */
} EnemyJinmenViewType;
typedef enum {                              /* EnemyObjStep: which EnemyJinmenControl... function runs. "4": on all fours */
    EN_JIN_STEP_INIT, EN_JIN_STEP_DESCENT,
    EN_JIN_STEP_FALL,                       /* 02 the same function: there was no floor under it at the start */
    EN_JIN_STEP_WANDER, EN_JIN_STEP_CAUTION, EN_JIN_STEP_ANGRY, EN_JIN_STEP_APPROACH, EN_JIN_STEP_ATTACK, EN_JIN_STEP_AWAY,
    EN_JIN_STEP_WILD,                       /* 09 wanders on all fours */
    EN_JIN_STEP_CAUTION4,
    EN_JIN_STEP_KABADDI,                    /* 0b leaps to and fro around the player, as in the game of kabaddi */
    EN_JIN_STEP_SEARCH, EN_JIN_STEP_GATHER, EN_JIN_STEP_APPROACH4, EN_JIN_STEP_ATTACK4, EN_JIN_STEP_AWAY4, EN_JIN_STEP_LEAP,
    EN_JIN_STEP_DAMAGE, EN_JIN_STEP_DOWN,
    EN_JIN_STEP_GUARD,                      /* 14 keeps to its place */
    EN_JIN_STEP_WAIT,                       /* 15 hidden until Henry comes near */
    EN_JIN_STEP_NOMOVE,                     /* 16 only stands there; never used */
    EN_JIN_STEP_JUMP,                       /* 17 leaps by, in scene 18 of the building */
    EN_JIN_STEP_MAX
} EnemyJinmenStep;
typedef enum {                              /* the animations. ARM: with a weapon in its hand; R in front: on all fours */
    EN_JIN_ANM_NT, EN_JIN_ANM_RNT,          /* 00 stands */
    EN_JIN_ANM_NT_RNT, EN_JIN_ANM_RNT_NT,   /* 02 goes down on all fours; gets up */
    EN_JIN_ANM_ARM,                         /* 04 added to one of the others up to RUNL */
    EN_JIN_ANM_WLK = 0x8,                   /* walks forwards; B: backwards, R, L: to the right, left */
    EN_JIN_ANM_WLKB, EN_JIN_ANM_WLKR, EN_JIN_ANM_WLKL,
    EN_JIN_ANM_WLKARM, EN_JIN_ANM_WLKBARM, EN_JIN_ANM_WLKRARM, EN_JIN_ANM_WLKLARM,
    EN_JIN_ANM_RUN,                         /* 10 runs on all fours; B, R, L: one leap */
    EN_JIN_ANM_RUNB, EN_JIN_ANM_RUNR, EN_JIN_ANM_RUNL,
    EN_JIN_ANM_RUNARM, EN_JIN_ANM_RUNBARM, EN_JIN_ANM_RUNRARM, EN_JIN_ANM_RUNLARM,
    EN_JIN_ANM_DMH1,                        /* 18 hurt: up to XXC2 in the order of EnemyBattleDamageAnimeNumber */
    EN_JIN_ANM_DMH2, EN_JIN_ANM_DMP1, EN_JIN_ANM_DMP2, EN_JIN_ANM_DMP3, EN_JIN_ANM_DMS1, EN_JIN_ANM_DMS2,
    EN_JIN_ANM_DMC,
    EN_JIN_ANM_XXP1,                        /* 20 hurt, and falls */
    EN_JIN_ANM_XXP2, EN_JIN_ANM_XXP3, EN_JIN_ANM_XXS1, EN_JIN_ANM_XXS2, EN_JIN_ANM_XXG1, EN_JIN_ANM_XXG2,
    EN_JIN_ANM_XXC1, EN_JIN_ANM_XXC2,
    EN_JIN_ANM_DMC_2,                       /* 29 the same file as DMC */
    EN_JIN_ANM_RDMH1,                       /* 2a the same 18 again, on all fours */
    EN_JIN_ANM_RDMH2, EN_JIN_ANM_RDMP1, EN_JIN_ANM_RDMP2, EN_JIN_ANM_RDMP3, EN_JIN_ANM_RDMS1, EN_JIN_ANM_RDMS2,
    EN_JIN_ANM_RDMC, EN_JIN_ANM_RXXP1, EN_JIN_ANM_RXXP2, EN_JIN_ANM_RXXP3, EN_JIN_ANM_RXXS1, EN_JIN_ANM_RXXS2, EN_JIN_ANM_RXXG1,
    EN_JIN_ANM_RXXG2, EN_JIN_ANM_RXXC1, EN_JIN_ANM_RXXC2, EN_JIN_ANM_RDMC_2,
    EN_JIN_ANM_UP1, EN_JIN_ANM_UP2,         /* 3c gets up. 1 and 2 in these six: EnemyJinmenWork.falling_direction */
    EN_JIN_ANM_ROT1, EN_JIN_ANM_ROT2,       /* 3e struggles on the ground */
    EN_JIN_ANM_XXD1, EN_JIN_ANM_XXD2,       /* 40 hurt while it lies */
    EN_JIN_ANM_STAND,                       /* 42 these two: threatens */
    EN_JIN_ANM_STAND2,
    EN_JIN_ANM_LOOK,                        /* 44 looks round */
    EN_JIN_ANM_ATT1,                        /* 45 hits with the empty hand or something short; 2, 3: with JIN_LONG_WEAPONS */
    EN_JIN_ANM_ATT2, EN_JIN_ANM_ATT3, EN_JIN_ANM_RATT1, EN_JIN_ANM_RATT2, EN_JIN_ANM_RATT3,
    EN_JIN_ANM_FALL, EN_JIN_ANM_LAND,       /* 4b comes down from above */
    EN_JIN_ANM_JUMP1, EN_JIN_ANM_JUMP2, EN_JIN_ANM_JUMP3,       /* 4d EN_JIN_STEP_JUMP */
    EN_JIN_ANM_MAX
} EnemyJinmenAnime;
typedef enum {                              /* EnemyObjMode: how it stands on the floor */
    EN_JIN_MODE_STAND, EN_JIN_MODE_FOUR, EN_JIN_MODE_LIE,
    EN_JIN_MODE_STAIRS,                     /* 3 slides down a staircase */
    EN_JIN_MODE_NOFLOOR,                    /* 4 added to the first three: what is below it is no floor for enemies */
    EN_JIN_MODE_FLY = 7,                    /* comes down from above, or leaps by */
    EN_JIN_MODE_NONE                        /* 8 waits (EN_JIN_STEP_WAIT) */
} EnemyJinmenMode;
/* EnemyJinmenWork.head_mode: what turns the first head */
#define JIN_HEAD_ANIME   0                  /* the animation */
#define JIN_HEAD_LOOK    1                  /* head_rot: it looks at view_target */
/* EnemyJinmenWork.head2_mode: ... and the second */
#define JIN_HEAD2_ANIME  0
#define JIN_HEAD2_SWING  1                  /* head2_rot: it swings by itself (EnemyJinmenHead2Control) */
#define JIN_HEAD2_RETURN 2                  /* goes back to the animation */

typedef struct {                            /* EnemyObjCommonWork.work */
    sgVec4 target_pos;                      /* 00 where it wants to go */
    sgVec4 view_target;                     /* 10 where it looks */
    sgVec4 head_move;                       /* 20 the second head: its speed */
    sgVec4 head_old;                        /* 30 ... where it was */
    sgVec4 head_rot;                        /* 40 the first head */
    sgVec4 head2_rot;                       /* 50 the second */
    sgVec4 hitback;                         /* 60 the push of the hits, added up; fades quickly */
    EnemyRwWork *rw_work;                   /* 70 */
    EnemyFmWork *fm_work;                   /* 74 */
    EnemySearchData *search;                /* 78 */
    EnemySenseData *player_check;           /* 7c */
    EnemyJinmenViewType view_type;          /* 80 */
    int head_mode;                          /* 84 JIN_HEAD_... */
    int head2_mode;                         /* 88 JIN_HEAD2_... */
    float anime_speed;                      /* 8c */
    float timer;                            /* 90 seconds; each step uses it for its own purpose */
    float move_speed;                       /* 94 how fast it falls (DESCENT) or leaps by (JUMP) */
    int falling_direction;                  /* 98 0 or 1: how it lies */
    int finish_count;                       /* 9c finishing attacks it has taken on the ground; the second kills it at once */
    int b_count;                            /* a0 leaps back in a row */
    void *view_target_obj;                  /* a4 */
    EnemyObjHook *animechange_hook;         /* a8 */
    EnemyObjHook *animeupdate_hook;         /* ac */
    int attack_kind;                        /* b0 the BattleAttackKind under way, until it has hit or run out; else BAK_NOTHING */
    int target_player;                      /* b4 an EnemyPlayerType: whom it is after */
    sfObj *weapon_obj;                      /* b8 what it holds in its hand, mostly a weapon, or 0 */
    EnemySoundTypeControl *sound_control;   /* bc */
    GameItem first_item;                    /* c0 what it had from the start, not stolen from the player */
    int waiting;                            /* c4 1: it was in EN_JIN_STEP_WAIT and has not come down yet */
} EnemyJinmenWork;                          /* 0xd0 bytes */
typedef char EnemyJinmenWork_size_check[sizeof(EnemyJinmenWork) == 0xd0 ? 1 : -1];

void EnemyJinmenConstruct(sfObj *obj);
void EnemyJinmenHandle(sfObj *obj);
void EnemyJinmenDraw(sfObj *obj);
void EnemyJinmenDestruct(sfObj *obj);
void EnemyJinmenDataPreserve(sfObj *obj);
void EnemyJinmenDataExtract(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
