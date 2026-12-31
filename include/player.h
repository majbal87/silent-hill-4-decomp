/* sh4/game/player: Henry (and whoever else is played): his state, movement, animation, sounds, what the buttons ask of him, and the walk
   through his flat, which is seen through his eyes.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's.
   Structures the prototype leaves unnamed carry a name of ours.

   How it hangs together. playerw[0] is Henry. playerw[1] holds the life, the place, the model and the collision of Eileen (see eileen.h); nobody
   plays her, and her own fighting is in sh4/game/eileen. In the flat ("3LDK") the object's function is Player3ldkNormalObj and the orders come
   from PlayerAnotherGetUI and Player3ldkGetUIWork; everywhere else ("another world") it is PlayerAnotherWorldNormalObj, with orders from PlayerUISet.
   The tunnel goes with the flat here. At the end of each frame PlayerInfoSetHenry writes player_ext_info: what the enemies and the camera may know
   about him. */
#ifndef PLAYER_H
#define PLAYER_H
#include "gamemain.h"
#include "sg_animemixer.h"
#include "sg_light.h"

/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define PLAYER_FILE(n) (FILE_HENRY01 + ((n) << 16))     /* file n of Henry's archive, for sfFileArcGetAddress */

/* ---------------------------------------------------------------- the player's state */

/* _PLAYER_WORK.battle_stat: what Henry is doing with his weapon. The numbers are the developers', the names ours. Their order counts, also
   where a number between two of them is asked for: PB_STAT_FIGHT_END and PB_STAT_STEPS_END below */
enum {
    PB_STAT_NONE,                               /* the weapon is lowered */
    PB_STAT_START,                              /* raises it */
    PB_STAT_NEUTRAL,                            /* it is raised, and he is ready */
    PB_STAT_NORMAL_ATTACK,
    PB_STAT_STRONG_ATTACK,
    PB_STAT_FINISH,                             /* the finishing attack at an enemy on the floor */
    PB_STAT_FINISH_FROM_NONE,                   /* the same with the weapon lowered before */
    PB_STAT_EMPTY = 0xa,                        /* pulls the trigger with no bullets left */
    PB_STAT_STEP_START = 0x14,                  /* jumps back or to a side */
    PB_STAT_STEP,
    PB_STAT_ITEM_UP = 0x4e,                     /* stands up again after ITEM_DOWN */
    PB_STAT_ITEM_DOWN,                          /* bends down to take something, or to look at it */
    PB_STAT_RELOAD = 0x58,                      /* the motion of reloading; the bullets are in the gun already. Ends with the weapon raised */
    PB_STAT_RELOAD_FROM_NONE,                   /* never lasts, see PlayerBattleReload */
    PB_STAT_REEQUIP = 0x5f,                     /* takes his weapon back in hand after using the sword */
    PB_STAT_EQUIP_HEAVY = 0x61,                 /* the second motion of EQUIP and REEQUIP for the scoop, the pick and the chainsaw */
    PB_STAT_EQUIP,                              /* takes another weapon in hand */
    PB_STAT_STOP,                               /* lowers the weapon: the button was released, or the weapon broke */
    PB_STAT_DEAD,
    PB_STAT_GAMEOVER
};
#define PB_STAT_FIGHT_END 0x32                  /* from START up to this he fights with the weapon raised: START to STEP */
#define PB_STAT_STEPS_END 0x1e                  /* the same states; PlayerMoveNeck asks with this number */

/* _PLAYER_WORK.damage: he has been hit */
#define PLAYER_DAMAGE_NONE     0
#define PLAYER_DAMAGE_REELING  1                       /* staggers, lies on the floor, or is held */
#define PLAYER_DAMAGE_OVER     2                       /* for one frame, then NONE */
/* _PLAYER_WORK.hold and hold_kind: an enemy holds him, and where */
#define HOLD_NONE       0
#define HOLD_HELD       1
#define HOLD_BREAKS     2                       /* he gets free */
#define HOLD_AT_HEART   1                       /* between chest and left shoulder */
#define HOLD_AT_FOOT_L  2
#define HOLD_AT_FOOT_R  3
#define HOLD_AT_HEAD    4                       /* no enemy asks for these two */
#define HOLD_AT_NECK    5

/* _PLAYER_WORK.holy_stat: he uses a holy item (holy_kind) */
#define HOLY_STAT_NONE  0
#define HOLY_STAT_BEGIN 1
#define HOLY_STAT_USE   2
#define HOLY_STAT_DONE  3

typedef struct _PLAYER_WORK {
    int num;                                    /* 000 his place in playerw */
    int type;                                   /* 004 the same */
    float life;                                 /* 008 100: full */
    float str;                                  /* 00c strength: 1 at first, more with every "continue" */
    float def;                                  /* 010 defense: damage is divided by it. Also more with every "continue" */
    float tire;                                 /* 014 how tired he is, 0 to 74: the seconds he has moved in this scene. Then, standing still, he pants
                                                   from 60 on, out of breath from 66; standing takes 1.5 a second off, below 60 more */
    int dull_count;                             /* 018 frames he has stood still; after 540 an idle motion */
    int dulls;                                  /* 01c which of the idle motions comes next */
    int dull_motion;                            /* 020 the idle motion chosen last, PLAYER_ANIME_...; 0: none. Stays set while he walks away from it */
    int invincible;                             /* 024 1: nothing takes health from him (PlayerSetInvincible), during events */
    GameItem wp_last;                           /* 028 the weapon he held last */
    float life_max;                             /* 02c */
    float str_max;                              /* 030 always the same as str; this and the next are only saved with the game */
    float def_max;                              /* 034 the same as def */
    float ampule_time;                          /* 038 seconds the ampoule still heals him, by 1 in each */
    int draw_flag;                              /* 03c set to 1; nobody asks */
    sgVec4 pos;                                 /* 040 where he is */
    sgVec4 v_pos;                               /* 050 where he is drawn: the same, but his height follows bit by bit (player_normal.c) */
    sgVec4 eyerot;                              /* 060 how his head is turned, apart from rot; in room 302 how far his eyes turn in this frame */
    sgVec4 prev_pos;                            /* 070 pos in the last frame */
    sgVec4 rot;                                 /* 080 where he turns to: radians about x, y, z */
    sgVec4 prev_rot;                            /* 090 only in room 302: rot as the camera has followed it last */
    sgVec4 v_rot;                               /* 0a0 how he is drawn: follows rot bit by bit (about y) */
    float speed;                                /* 0b0 always 0 */
    sfCharacter chara;                          /* 0c0 his model and its pose */
    sfCharacter *obj;                           /* 1b0 = &chara */
    sgAnime *anim;                              /* 1b4 the same as the next */
    sgAnime *anim_frame;                        /* 1b8 his motion: how far it is */
    sfCldObject cld_obj;                        /* 1c0 his body, for whatever hits or touches him */
    sfObj *ch_obj;                              /* 210 the object that draws him */
    int battle_stat;                            /* 214 PB_STAT_... */
    int holy_stat;                              /* 218 HOLY_STAT_... */
    float power_attack;                         /* 21c how far a strong attack is charged, 0 to 100 */
    int damage;                                 /* 220 PLAYER_DAMAGE_... */
    int gotmode;                                /* 224 1: no hit, hold or curse can hurt him ("god mode"); set by every hit, for parts of
                                                   a jump or an attack, by events. Whoever clears it clears it for all */
    int hold;                                   /* 228 HOLD_... */
    int hold_kind;                              /* 22c where: HOLD_AT_... */
    float hold_time;                            /* 230 seconds until he gets free; shaking the stick shortens it */
    int gun_ikset;                              /* 234 1 once he has aimed a gun at an enemy in this scene; nobody asks */
    float gun_angle;                            /* 238 always 0 */
    sfObj *target;                              /* 23c the enemy he turns to, or 0 */
    int target_mode;                            /* 240 TARGET_MODE_... (player_battle.h) */
    GameItem weapon_kind;                       /* 244 what he holds, also while it is put away for a sword or a spear. In room 302: ITEM_EMPTY */
    sfCharacter weapon_chr;                     /* 250 the model in his hand: a weapon or the sword */
    sfCharacter *wp_chr;                        /* 340 = &weapon_chr; 0 after PlayerWeaponRelease. The sword leaves it set, though its model is gone */
    sfObj *wp_obj;                              /* 344 the object that draws it */
    sfCldObject weapon_cld;                     /* 350 the weapon's box; only swung weapons hit with it */
    sfCldObject *wp_cld;                        /* 3a0 = &weapon_cld once he has held a weapon, also when he holds none any more; before that 0 */
    int cld_entry;                              /* 3a4 1: the weapon can hit now */
    GameItem holy_kind;                         /* 3a8 the holy item he uses, see holy_stat */
    int autolock;                               /* 3ac always 0 on the PC */
    int sword_stat;                             /* 3b0 SWORD_STAT_... (player_battle.h) */
    int enemy_near;                             /* 3b4 1: an enemy is near (PlayerBattleSearchNearEnemies) */
    int anime_process;                          /* 3b8 PLAYER_ANIME_... Set to 0 to start the same motion again */
    int anime_sub;                              /* 3bc a second motion, for his legs or mixed with the first (player_anime_proc.c); 0: none */
    struct sfAnimeControl *anim_ctrl;           /* 3c0 */
    int slot_frame;                             /* 3c4 the slot of his motion in it */
    int link_anim;                              /* 3c8 LEGS_FORWARD to LEGS_RIGHT while his legs step on their own, else 0 */
    int slot_link;                              /* 3cc not used */
    float anim_speed;                           /* 3d0 factor for the speed of his motion, for one frame only; 0: none. Set it again in every frame */
    float hit_reduce;                           /* 3d4 above 1 his motion is slowed down by this factor; falls by 1 in each frame. Set by the hits
                                                   of most weapons, and by the floor of flesh (hospital, scene 12) */
    int auto_search;                            /* 3d8 not used */
    int pos_f;                                  /* 3dc 1: pos_bak and rot_bak say where he starts in the next scene */
    sgVec4 pos_bak;                             /* 3e0 */
    sgVec4 rot_bak;                             /* 3f0 */
    sgVec4 last_neck;                           /* 400 how his motion holds his head, without the turn by eyerot */
    int advance_only;                           /* 410 1 in the tunnel (Player3ldkSetAdvanceOnlyFlag) */
    int who;                                    /* 414 not used */
} _PLAYER_WORK;                                 /* 0x420 bytes; 0x440 on the PS2 */
typedef char _PLAYER_WORK_size_check[sizeof(_PLAYER_WORK) == 0x420 ? 1 : -1];

#define PLAYER_MAX 2
#define PLAYER_HENRY 0

/* Henry's bones, for sfCharacterBone; the last four are handles for sgAnimeBoneIKHandle, which bend an arm or a leg. Named after what the code
   uses them for; what the other numbers are is not known */
#define PLAYER_BONE_ANKLE_R     4
#define PLAYER_BONE_ANKLE_L     7
#define PLAYER_BONE_CHEST       9
#define PLAYER_BONE_NECK        10
#define PLAYER_BONE_HEAD        11
#define PLAYER_BONE_SHOULDER_R  12
#define PLAYER_BONE_HAND_R      16
#define PLAYER_BONE_SHOULDER_L  17
#define PLAYER_BONE_HAND_L      21              /* a holy candle hangs on it. That it is the left one follows only from the order of the bones */
#define PLAYER_BONE_TOE_R       22
#define PLAYER_BONE_TOE_L       24
#define PLAYER_BONE_WEAPON      25              /* in his right hand */
#define PLAYER_BONE_IK_FOOT_L   26
#define PLAYER_BONE_IK_FOOT_R   27
#define PLAYER_BONE_IK_HAND_L   28
#define PLAYER_BONE_IK_HAND_R   29
extern _PLAYER_WORK playerw[PLAYER_MAX];
#define PLAYER_NOW ((_PLAYER_WORK *)gamew.player)   /* the one that is played */

/* ---------------------------------------------------------------- player.c */

void PlayerInitGame(void);
void PlayerInitStage(void);
void PlayerInitParam(void);
void PlayerSetSceneChange(void);
void PlayerSetType(int type);
int PlayerGetCurrentType(void);
_PLAYER_WORK *PlayerGetCurrentWork(void);
void PlayerGetPos(float *pos, int num);
void PlayerSetLocalPos(float *pos, int num);
void PlayerSetAngleY(float angle, int num);
float PlayerGetFloorHeight(float s_upper, float s_lower);
void PlayerSetNextStartPos(float *pos, float y_rot);
void PlayerSetGotmode(void);
void PlayerStopGotmode(void);
void PlayerSetInvincible(void);
void PlayerStopInvincible(void);
void PlayerRotNormalize(void);
int PlayerDamage(int num, float damage);
void PlayerSetStrengthHenry(float strength);
void PlayerSetDefenseHenry(float defense);
void PlayerRecover(int num, float recov);
void PlayerRecoverByAmpule(int num);
void PlayerRecoverByAidKit(int num);

/* ---------------------------------------------------------------- player_info.c: what others may know about the player */

typedef enum {                                  /* what he is doing. Eileen's is set in UpdatePlayerInfo (eileen.c) */
    PLAYER_STAT_ABSENT,                         /* nothing of the following: he stands. Also while he jumps, unless that makes him GODMODE */
    PLAYER_STAT_MOVE,                           /* walks or runs */
    PLAYER_STAT_SILENT,                         /* sneaks. Never set; some enemies still ask for it (EnemyIsPlayerStealthily) */
    PLAYER_STAT_READY,                          /* holds the weapon up, without a target */
    PLAYER_STAT_LOCK,                           /* the same with a target */
    PLAYER_STAT_ATTACK,
    PLAYER_STAT_DAMAGE,                         /* staggers, lies on the floor, or is held */
    PLAYER_STAT_EVENT,                          /* an event moves him */
    PLAYER_STAT_SWORD,                          /* uses the sword on a ghost */
    PLAYER_STAT_GODMODE,                        /* nothing can hurt him: gotmode or invincible */
    PLAYER_STAT_DEAD
} PlayerExtStatus;                              /* one byte on the PS2, an int on the PC */

/* player_ext_info[0] is Henry's. For Eileen, [1], only pos, rot, target_pos, target_obj, move_speed, hp_rate and status are filled in.
   en_playerinfo.c asks her for most of the rest, but gives Henry's floor_height, and the EnemyGetPlayerDirDiff functions read her empty eye_pos and
   eye_dir: always 0. */
typedef struct {
    sgVec4 pos;                                 /* 00 */
    sgVec4 rot;                                 /* 10 how he is drawn, as a quaternion */
    sgVec4 move_rot;                            /* 20 where he turns to, the same way; nobody asks */
    sgVec4 eye_pos;                             /* 30 his head; in room 302 the place 1.5 m above pos */
    sgVec4 target_pos;                          /* 40 the middle of his target, or a place 3 m in front of his eyes; nobody asks */
    sgVec4 weapon_pos;                          /* 50 the middle of the box of his weapon (wp_cld) */
    sgVec4 eye_dir;                             /* 60 from eye_pos to target_pos, length 1 */
    sgVec4 floor_normal;                        /* 70 of the floor under him; nobody asks */
    sfObj *target_obj;                          /* 80 _PLAYER_WORK.target; ask PlayerInfoGetTargetEnemyObj */
    float dir;                                  /* 84 how he is drawn, about y, radians */
    float move_dir;                             /* 88 where he turns to; nobody asks */
    float move_speed;                           /* 8c PlayerUIWork.speed: how fast the player wants him to go */
    sgVec4 moved_speed;                         /* 90 how he has really moved in this frame, in units a second */
    float floor_height;                         /* a0 */
    float hp_rate;                              /* a4 his health, 0 to 100 */
    sgVec4 weapon_move;                         /* b0 where his weapon has moved to, length 1; nobody asks for this and the next */
    float weapon_speed;                         /* c0 units a second */
    PlayerExtStatus status;                     /* c4 */
    GameItem weapon_kind;                       /* c8 */
} PlayerExtInfo;                                /* 0xd0 bytes */
extern PlayerExtInfo player_ext_info[PLAYER_MAX];

void PlayerInfoAllClear(void);
void PlayerInfoHenrySetScene(void);
int PlayerInfoAccessReady(void);
int PlayerInfoIsHenryRun(void);
sfObj *PlayerInfoGetTargetEnemyObj(int num);
void PlayerInfoSetHenry(void);

/* ---------------------------------------------------------------- player_another_ui.c: what the buttons ask for */

/* what the player asks for in this frame. PlayerUISet fills it in, but PlayerAnotherGetUI in room 302 and the tunnel; PlayerUIGet gives it */
typedef struct {
    float move;                                 /* 00 how fast: 0 stands, 1 walks at full speed. Below 0, backwards: only in room 302 */
    float speed;                                /* 04 units a second; only the camera asks (player_ext_info.move_speed). His steps: player_normal.c */
    float rot;                                  /* 08 the direction he turns to, radians; in room 302 the stick, -1 to 1 */
    float side;                                 /* 0c how fast he walks to a side, -0.8 to 0.8, right above 0; only in room 302 */
    float vert;                                 /* 10 not used */
    float f_dir;                                /* 14 something carries him along (PlayerUIMoveByForce): the direction, radians */
    float f_move;                               /* 18 and the speed, units a second */
    sgVec4 f_push;                              /* 20 pushed in this frame, by jumps, steps, walls, enemies, Eileen (PlayerUIMoveByPush) */
    int item;                                   /* 30 nobody asks */
    int shoot;                                  /* 34 1: the attack button was let go while the weapon is up, or is being lowered: attack now */
    int curse;                                  /* 38 the holy item he uses from the menu, or 0 */
    int finisher;                               /* 3c 1: he uses the sword from the menu, ghost or not */
    int select;                                 /* 40 not used */
    int silent;                                 /* 44 1: he sneaks. Nothing sets it. Setting it would give PLAYER_STAT_SILENT, for which MULTI,
                                                   PICKGIRL, FAT and JINMEN notice him later, and in room 302 shorter steps to the side and a lower
                                                   `speed`; his other steps and their sound do not ask for it */
    int access;                                 /* 48 1: the action button was pressed. Only the camera of room 302 asks */
    float run;                                  /* 4c 0 walks, 1 runs: twice as fast, in room 302 1.3 times */
    int battle;                                 /* 50 1: the button that raises the weapon is held */
    int power;                                  /* 54 1: the attack button is held; charges a strong attack */
    int power_last;                             /* 58 power of the last frame */
    int backstep;                               /* 5c 1: jump away */
    float anim_speed;                           /* 60 how fast his walk is played, 0.6 to 1; see _PLAYER_WORK.anim_speed */
    int retarget;                               /* 64 1: choose the target again: battle has just become 1, or the button "SkipDemo" */
    int rstick;                                 /* 68 1: the right stick is moved: the next target on that side. Held, in every second frame */
    int stopping;                               /* 6c 1: he is coming to a stop; nobody asks */
    float stick_rot;                            /* 70 where the left stick points to in the world, radians */
    int search_view;                            /* 74 1: the camera button is held; nobody asks for this and the next two */
    float camera_x;                             /* 78 the right stick, -2 to 2 */
    float camera_y;                             /* 7c */
} PlayerUIWork;                                 /* 0x80 bytes */

typedef enum {                                  /* he takes something from the floor */
    ITEM_MOTION_STAT_NONE,
    ITEM_MOTION_STAT_DOWN,                      /* bends down */
    ITEM_MOTION_STAT_GETTING,                   /* is down, his hand at the thing. Stays so until PlayerUISetItemMotionEnd */
    ITEM_MOTION_STAT_UP,
    ITEM_MOTION_STAT_MAX
} PlayerUIItemMotionStatus;

void PlayerUISetCameraZ(float *camera_Z);
void PlayerUIInitLWork(void);
void PlayerUIClearLWork(void);
void PlayerUISetDefaultCameraZ(void);
PlayerUIWork *PlayerAnotherGetUI(int mode);
PlayerUIWork *PlayerUISet(void);
PlayerUIWork *PlayerUIGet(void);
int PlayerUIMotion(void);                       /* 1: the player has no control of him (demo, event, text) */
void PlayerUIItemORShoot(void);
void PlayerUIMotionStop(void);
void PlayerUIMotionStart(void);
void PlayerUIAnalogCut(int frame);
float PlayerUIGetAnalogLX(int port);
float PlayerUIGetAnalogLY(int port);
void PlayerUISetItemMotionStart(void);
void PlayerUISetCrouchMotionStart(void);
int PlayerUIGetItemGetMotion(void);
int PlayerUISetItemMotionEnd(void);
PlayerUIItemMotionStatus PlayerUIItemMotionGetStatus(void);
void PlayerUIStickSetReverse(void);
void PlayerUIMoveOver(float dir, float move);
void PlayerUIMoveByForce(float dir, float per_sec);
void PlayerUIMoveByPush(float *push_vec);
void PlayerUISetPushTarget(float *target);
void PlayerUISetPushCurrent(void);

/* ---------------------------------------------------------------- player_3ldk.c, player_3ldk_ui.c: in Henry's flat, and in the tunnel */

/* What the player asks for in room 302, but only where he looks: how he walks there is in PlayerUIWork. Filled in by Player3ldkGetUIWork */
typedef struct {
    sgVec4 rot;                                 /* 00 [1]: the left stick turns him. Only whether it is 0 is asked: if not, eye[1] does nothing */
    sgVec4 eye;                                 /* 10 how fast he looks up ([0], down below 0) and to the right ([1], left below 0): the right stick,
                                                   -1 to 1, or the mouse, almost -2 to 2 */
    float forward;                              /* 20 nobody asks */
    float side;                                 /* 24 not used */
    int eye_move;                               /* 28 1: eye is not 0 */
    int eye_reset;                              /* 2c 1: the camera button is held: back to looking ahead */
    int mode;                                   /* 30 not used */
    int shakeLevel;                             /* 34 always 0; nobody asks */
    sgVec4 accessPos;                           /* 40 not used, like the last two */
    int access;                                 /* 50 */
    int decide;                                 /* 54 */
} _player3ldkUiWork;                            /* 0x60 bytes */
extern _player3ldkUiWork p3ldk_ui_work;

_player3ldkUiWork *Player3ldkGetUIWork(void);   /* asks the sticks and the mouse again */
_player3ldkUiWork *Player3ldkGetWork(int player_no);            /* what they gave last */
void Player3ldkRecoverLife(void);
void Player3ldkNormalObjConstruct(sfObj *obj);
int Player3ldkGetEyerotResetFlag(void);
void Player3ldkClearEyerot(void);
void Player3ldkNormalObj(sfObj *obj);
void Player3ldkNormalObjDestruct(sfObj *obj);
void Player3ldkNormalObjDraw(sfObj *obj);
void Player3ldkSetAdvanceOnlyFlag(int flag);
int Player3ldkGetAdvanceOnlyFlag(void);
void Player3ldkAddRotation(float *rot);
void Player3ldkForceLookAt(float *pos);
int Player3ldkIsForceRotate(void);
void Player3ldkForceRotateFlagClear(void);
void pcPlayer3ldkFocusEnd(void);                /* these six are the PC's own */
int pcPlayer3ldkIsFocus(void);                  /* the camera is held by the thing it looks at */
void pcPlayer3ldkFocusStart(void);
void pcPlayer3ldkEventStart(void);
int pcPlayer3ldkIsEvent(void);                  /* a camera event turns him. In both cases mouse and sticks are not asked */
void pcPlayer3ldkEventEnd(void);
void Player3ldkGetEyePos(float *dst);

/* ---------------------------------------------------------------- player_anime_proc.c, player_anime_set.c: his motions */

/* The number of a motion ("process") is a place in motion_normal. Named after what he does while the code asks for it; numbers that are missing here
   are used by nothing, or only by dam_tbl (41 to 57: he is hit) and the idle lists (36 to 3e). _LOW: at something near the floor, _HIGH: at something
   high */
enum {
    PLAYER_ANIME_STAND, PLAYER_ANIME_WALK,
    PLAYER_ANIME_WALK_START,                    /* the first step */
    PLAYER_ANIME_RUN = 4, PLAYER_ANIME_RUN_START,
    PLAYER_ANIME_LEGS_FORWARD = 7, PLAYER_ANIME_LEGS_BACK, PLAYER_ANIME_LEGS_LEFT, PLAYER_ANIME_LEGS_RIGHT,     /* with the weapon up */
    PLAYER_ANIME_LEGS_JUMP_BACK,
    PLAYER_ANIME_JUMP_LEFT = 0xf, PLAYER_ANIME_JUMP_RIGHT, PLAYER_ANIME_JUMP_LEFT_GUN, PLAYER_ANIME_JUMP_RIGHT_GUN,
    PLAYER_ANIME_JUMP_LEFT_PICK, PLAYER_ANIME_JUMP_RIGHT_PICK, PLAYER_ANIME_JUMP_LEFT_SCOOP, PLAYER_ANIME_JUMP_RIGHT_SCOOP,
    PLAYER_ANIME_JUMP_LEFT_CHAIN, PLAYER_ANIME_JUMP_RIGHT_CHAIN, PLAYER_ANIME_JUMP_LEFT_CUTTER, PLAYER_ANIME_JUMP_RIGHT_CUTTER,
    PLAYER_ANIME_LEGS_TURN,                     /* on the spot, to his target */
    PLAYER_ANIME_WEAPON_UP, PLAYER_ANIME_WEAPON_UP_LOW,         /* 1c from here to ATTACK_STRONG each weapon has its own */
    PLAYER_ANIME_READY, PLAYER_ANIME_READY_LOW,
    PLAYER_ANIME_READY_MOVE,                    /* while his legs do one of LEGS_... */
    PLAYER_ANIME_WEAPON_DOWN, PLAYER_ANIME_WEAPON_DOWN_LOW,
    PLAYER_ANIME_ATTACK, PLAYER_ANIME_ATTACK_LOW, PLAYER_ANIME_ATTACK_STRONG,
    PLAYER_ANIME_CHANGE,                        /* 26 takes something into his hand or puts it away; the three heavy ones go on with: */
    PLAYER_ANIME_CHANGE_SCOOP, PLAYER_ANIME_CHANGE_PICK, PLAYER_ANIME_CHANGE_CHAIN,
    PLAYER_ANIME_CHANGE_CHAIN_START,            /* for the chain saw in place of CHANGE */
    PLAYER_ANIME_STAND_SCOOP = 0x2c, PLAYER_ANIME_WALK_SCOOP, PLAYER_ANIME_RUN_SCOOP, PLAYER_ANIME_STAND_PICK, PLAYER_ANIME_WALK_PICK,
    PLAYER_ANIME_RUN_PICK, PLAYER_ANIME_STAND_CHAIN, PLAYER_ANIME_WALK_CHAIN, PLAYER_ANIME_RUN_CHAIN,
    PLAYER_ANIME_DULL,                          /* 35 to 3e: he is bored. What each shows is not known, but for: */
    PLAYER_ANIME_DULL_CHAIN = 0x3c,             /* he starts the chain saw */
    PLAYER_ANIME_TIRED = 0x3f, PLAYER_ANIME_OUT_OF_BREATH,
    PLAYER_ANIME_HELD_HEART = 0x58, PLAYER_ANIME_FREE_HEART,    /* an enemy holds him there; he gets free */
    PLAYER_ANIME_HELD_NECK = 0x5b, PLAYER_ANIME_HELD_FOOT_L, PLAYER_ANIME_HELD_FOOT_R, PLAYER_ANIME_FREE_FOOT_L, PLAYER_ANIME_FREE_FOOT_R,
    PLAYER_ANIME_SUFFER,                        /* 60 a place hurts him, or the curse */
    PLAYER_ANIME_DIE = 0x62,
    PLAYER_ANIME_FINISH, PLAYER_ANIME_FINISH_SCOOP, PLAYER_ANIME_FINISH_PICK, PLAYER_ANIME_FINISH_CHAIN,        /* at one on the floor */
    PLAYER_ANIME_RELOAD, PLAYER_ANIME_EMPTY, PLAYER_ANIME_EMPTY_LOW,            /* 67 EMPTY: the gun is */
    PLAYER_ANIME_SET_CANDLE,
    PLAYER_ANIME_TAKE_ITEM = 0x6d, PLAYER_ANIME_CROUCH,
    PLAYER_ANIME_WEAPON_UP_HIGH, PLAYER_ANIME_READY_HIGH, PLAYER_ANIME_ATTACK_HIGH, PLAYER_ANIME_WEAPON_DOWN_HIGH,      /* 6f guns only */
    PLAYER_ANIME_ATTACK_STRONG_CUTTER, PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW,
    PLAYER_ANIME_SWORD_START, PLAYER_ANIME_SWORD_STAB, PLAYER_ANIME_SWORD_END,
    PLAYER_ANIME_SWORD_MISS,                    /* 78 the ghost is getting up already */
    PLAYER_ANIME_SPEAR_START, PLAYER_ANIME_SPEAR_PULL, PLAYER_ANIME_SPEAR_STAB
};
#define PLAYER_ANIME_BATTLE PLAYER_ANIME_WEAPON_UP              /* the motions that depend on the weapon */
#define PLAYER_ANIME_BATTLE_END PLAYER_ANIME_CHANGE
#define PLAYER_ANIME_MOVE_LAST 6                                /* from STAND to this one he stands, walks or runs, but for the heavy weapons */
#define PLAYER_ANIME_HIT 0x41                                   /* the first of those in which he is hit */
float PlayerAnimeGetSpeed(int process);
void PlayerAnimeSetStart(_PLAYER_WORK *p, int process);
void PlayerAnimeSetNext(_PLAYER_WORK *p, int process);
void PlayerAnimeSetNextSub(_PLAYER_WORK *p, int process, int subprocess);
void PlayerAnimeSetNextLinkMode(_PLAYER_WORK *p, int process, int subprocess, float ratio);
void PlayerAnimeProceed(_PLAYER_WORK *p);
int PlayerAnimeGetEnd(_PLAYER_WORK *p);
int PlayerAnimeOverByRatio(_PLAYER_WORK *p, float ratio);
int PlayerAnimeGetNextMotion(PlayerUIWork *ui_work);
int PlayerAnimeGetNextRunMotion(PlayerUIWork *ui_work);
int PlayerAnimeGetDullMotion(_PLAYER_WORK *p);

/* ---------------------------------------------------------------- player_foot.c: puts his feet on the floor, whatever its height */

void PlayerFootInitLWork(void);
void PlayerFootHeightSetTarget(float target);
float PlayerFootHeightGetCurrent(void);
void PlayerFootSetLastWork(void);
void PlayerFootAddWalkTime(void);
int PlayerFootIsWalkTimeOver(void);
int PlayerFootControlSlip(void);
/* the foot that is to stay in place: mode of PlayerFootControlBattleSlip; PlayerFootControlSlip takes the one in front */
#define SLIP_FOOT_NONE  0
#define SLIP_FOOT_RIGHT 1
#define SLIP_FOOT_LEFT  2
int PlayerFootControlBattleSlip(int mode);
void PlayerFootSetTarget(float *right, float *left);
void PlayerFootSetPos(void);
void PlayerFootAboveFloor(void);

/* ---------------------------------------------------------------- player_equip.c */

void PlayerEquipHandModelAllReset(int player_type);
/* mode of PlayerEquipHandModelSet */
#define HAND_MODEL_EMPTY  0
#define HAND_MODEL_WEAPON 1                     /* those that fit his weapon */
/* The hands: parts of his model, 1 to 7. Named after the weapons that show them (wp_param in player_weapon.c); none shows 7 */
#define HAND_R_EMPTY    1
#define HAND_R_WEAPON   2                       /* every weapon but the handgun, the revolver and the chainsaw */
#define HAND_R_CHAINSAW 3
#define HAND_R_GUN      4
#define HAND_L_WEAPON   5                       /* with scoop, pick and chainsaw always; with pipe, bat, golf clubs and ITEM_CLUB while raised */
#define HAND_L_EMPTY    6
#define HAND_PART_END   8                       /* one more than the last */
void PlayerEquipHandModelSet(int player_type, int mode);

/* ---------------------------------------------------------------- player_hand.c: moves his hands to a place */

void PlayerHandInitLWork(void);
void PlayerHandSetTarget(float *right, float *left);
void PlayerHandSetCurrent(float *right, float *left);
void PlayerHandSetPos(void);

/* ---------------------------------------------------------------- player_manage.c: the players' part of a saved game. */

typedef struct {
    float life;                                 /* 00 */
    float str;                                  /* 04 */
    float def;                                  /* 08 */
    float life_max;                             /* 0c */
    float str_max;                              /* 10 */
    float def_max;                              /* 14 */
    sgVec4 pos;                                 /* 20 */
    sgVec4 rot;                                 /* 30 */
} PlayerSaveParam;                              /* 0x40 bytes */
typedef struct {                                /* a holy candle that burns somewhere */
    int stage;                                  /* 00 GAME_STAGE_... */
    int scene;                                  /* 04 0: this place is free */
    sgVec4 trans;                               /* 10 where it stands */
    float time;                                 /* 20 how far it has burnt; at 100 it is gone */
    float time_bg;                              /* 24 grows while he is in another scene; until it is used up here the candle works twice as strong */
} PlayerHolyData;                               /* 0x30 bytes */
typedef struct {                                /* a "finisher", the sword that pins a ghost to the floor */
    int stage;                                  /* 00 */
    int scene;                                  /* 04 */
    sgVec4 trans;                               /* 10 */
    sgVec4 rot;                                 /* 20 */
    int en_id;                                  /* 30 the ghost's */
    sfObj *obj;                                 /* 34 the sword as an object, while he is in its scene */
} PlayerFinishData;                             /* 0x40 bytes */
#define PLAYER_HOLY_MAX 30
#define PLAYER_FINISH_MAX 18
typedef struct {
    PlayerSaveParam params[PLAYER_MAX];         /* 000 */
    PlayerHolyData holy_data[PLAYER_HOLY_MAX];  /* 080 */
    PlayerFinishData finish_data[PLAYER_FINISH_MAX];    /* 620 */
    struct {
        GameItem wp_last;                       /* aa0 */
        int curse_step;                         /* aa4 */
    } add_data;
} PlayerSaveData;                               /* 0xab0 bytes */
void PlayerManageRestoreData(PlayerSaveData *load_data);
void PlayerManageMakeData(PlayerSaveData *save_data);

/* ---------------------------------------------------------------- player_maphit.c */

void PlayerMaphitFromMoves(void);
void PlayerMaphitSetPos(float *pos_l, float *pos_n, float *pos_r);

/* ---------------------------------------------------------------- player_moveneck.c: what he turns his head to */

void PlayerNeckInit(void);
/* prio of PlayerViewPointSetTarget: the higher, the more important. The view points of the scenes have 0 or 2 (PRIORITY in their lists) */
#define VIEW_PRIO_NORMAL 0                      /* items, memos, his target in a fight, places that events give (PlayerMoveNeckSetTarget) */
#define VIEW_PRIO_ENEMY  3                      /* a near enemy: only for this one the whole way is tested */
void PlayerViewPointSetTarget(float *pos, float *v_point, int prio);
void PlayerMoveNeckSetTarget(float *pos);
void PlayerMoveNeck(_PLAYER_WORK *p);
void PlayerViewPointObj(sfObj *obj);

/* ---------------------------------------------------------------- player_normal.c: everywhere but in the flat and the tunnel */

void PlayerAnotherWorldNormalObjConstruct(sfObj *obj);
void PlayerAnotherWorldNormalObj(sfObj *obj);
void PlayerAnotherWorldNormalObjDestruct(sfObj *obj);
void PlayerAnotherWorldNormalObjDraw(sfObj *obj);

/* ---------------------------------------------------------------- player_sound.c */

void PlayerSESetPan(void);
void PlayerSEInit(void);
void PlayerSESetFoot(_PLAYER_WORK *p);
void PlayerSESetTire(void);
void PlayerSEResetTire(void);
void PlayerSESetDie(void);
void PlayerSEStopDamageLoop(void);
void PlayerSEStopDareaLoop(void);
void PlayerSESetDamageArea(int type, _PLAYER_WORK *p);
/* type of PlayerSESetBattleGeneral. Nobody asks for 9, 0xb and 0x11 */
#define PLAYER_SE_GUN_EMPTY     1
#define PLAYER_SE_RELOAD        2
#define PLAYER_SE_HELD          3               /* an enemy holds him by a foot */
#define PLAYER_SE_HELD_HEART    4               /* a ghost's hand in his chest */
#define PLAYER_SE_HELD_PICKGIRL 5               /* the same by the ghost ENEMY_KIND_PICKGIRL */
#define PLAYER_SE_HURT_LIGHT    6               /* hit, by the kind of hit: see damage_type_to_se in player_battle_hit.c */
#define PLAYER_SE_HURT_SUCKED   7
#define PLAYER_SE_HURT          8
#define PLAYER_SE_FALL          0xa             /* he hits the floor */
#define PLAYER_SE_HURT_HARD     0xc
#define PLAYER_SE_BOTTLE_BREAKS 0xd
#define PLAYER_SE_WEAPON_BREAKS 0xe
#define PLAYER_SE_FINISH        0xf             /* only the pad shakes */
#define PLAYER_SE_CHANGE        0x10            /* takes something in hand or puts it away */
#define PLAYER_SE_CURSE         0x11
#define PLAYER_SE_CRAWL         0x12            /* through the tunnel */
#define PLAYER_SE_SPEAR_PULL    0x13
#define PLAYER_SE_SPEAR_STAB    0x14
#define PLAYER_SE_CANDLE_FAILS  0x15
#define PLAYER_SE_CANDLE_SET    0x16
#define PLAYER_SE_CHAINSAW      0x17            /* running at full power */
/* type of PlayerSESetWeapon */
#define WEAPON_SE_READY  1
#define WEAPON_SE_NORMAL 2                      /* a normal attack */
#define WEAPON_SE_STRONG 3
#define WEAPON_SE_END    4                      /* the chainsaw runs down */
#define WEAPON_SE_OFF    5
void PlayerSESetBattleGeneral(int type, _PLAYER_WORK *p);
void PlayerSEPostBattleGeneral(void);
void PlayerSEStopBattleLoop(void);
void PlayerSEStopAttackLoop(void);
void PlayerSESetWeapon(int type, _PLAYER_WORK *p);
void PlayerSECheckChainsawVib(void);
void PlayerSECheckWeapon(_PLAYER_WORK *p);
void PlayerSESetWall(sfMaphitMaterialType mtr, _PLAYER_WORK *p);
void PlayerSEResetWall(void);
void PlayerSoundSetPage(void);

/* ---------------------------------------------------------------- effect/ */

/* player_candle_effect.c, player_gun_effect.c */
#define PLAYER_CANDLE_FILE ARC(FILE_WP_MODEL, 83)   /* the file with the pictures of the flames, for sfFileArcGetAddress */
void PlayerCandleEffectObjConstruct(sfObj *obj);
void PlayerCandleEffectObjFunc(sfObj *obj);
void PlayerCandleEffectObjRender(sfObj *obj);
void PlayerCandleEffectObjDestruct(sfObj *obj);
int PlayerCandleEffectNextNum(int num);
void PlayerCandleEffectInit(void);
int PlayerCandleEffectDraw(float *pos, int id_flame, int id_glow, int alpha, float scale_f, float scale_g);
int PlayerGunEffectDraw(float *pos, int id, int alpha);
/* player_stick_effect.c: the club as a torch, and one light for any weapon */
int PlayerGeneralLightSet(float *pos, float *col, float start, float end);
void PlayerGeneralLightUpdatePos(float *pos);
void PlayerGeneralLightOff(void);
void PlayerStickRemoveFire(void);
void PlayerStickSuspend(void);
void PlayerStickSetScene(void);
void PlayerStickSceneEnd(void);
int PlayerStickSetFire(void);
int PlayerStickRestoreFire(void);
int PlayerStickCheckFire(void);
void PlayerStickSetEffect(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
