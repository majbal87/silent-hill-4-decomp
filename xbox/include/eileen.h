/* sh4/game/eileen: Eileen, who walks with Henry in the second half of the game: how she thinks, moves, fights, is hurt and is animated.

   How it hangs together. Eileen is one object (EileenObj), made again for every scene; everything about her is in an EileenWork behind its
   work_pt0. What lasts longer, except her life, is in EileenSaveData: it is read when the object is made and written back when Henry leaves the scene
   (eileen_save.c). Her body lies in the place of a second player: character, life and collision are those of playerw[1], and player_ext_info[1] is
   what others may know about her. In every frame Eileen() (eileen.c) looks at the world (EileenAnalize, EileenCldCheck, EilBattleEnemyAnalize),
   decides what to do (EileenThink), does it (one function per action), and then moves, animates and sounds her.

   When Henry leaves her behind she is not lost. If a way without a door joins her scene to the new one, her object is made there too, with
   out_of_scene set, and walks after him along the paths of the stage. Whether she comes along is decided in EileenSceneEnd, whether she is in a new
   scene in EileenSceneStart.

   Cynthia (sh4/game/event/subway0/cynthia.c), who comes along in the first half, has an EileenWork too and is moved, animated and heard by the
   functions of this folder. Life, character and collision are then those of a CynthiaWork, `action` and `next_action` count other actions
   (CYN_ACTION_...), and what lasts of her lies in the same EileenSaveData.

   Lengths are in units of 5 mm, y points down, angles are radians, times are frames (30 a second), speeds are units a frame. Angles about the y
   axis count from where she faces: above 0 is to her right. */
#ifndef EILEEN_H
#define EILEEN_H
#include "player.h"             /* playerw, player_ext_info */
#include "enemy.h"

typedef struct EilMessage {                     /* one part of something she says; the tables are in eileen_event.c */
    int message_pack_id;                        /* 0 the text: pack and message */
    int message_id;                             /* 4 */
    int voice_no;                               /* 8 the voice file; 0: none, the voice of the part before goes on */
    short frames;                               /* c until when the text stays, counted from the start of the first part; 0: as long as the voice */
    short last;                                 /* e how many more parts follow; below 0: the end of the table */
} EilMessage;                                   /* 0x10 bytes */

/* gamew.eileen_status: she is not in the game; she comes to the next scene with him; she stays where EileenSaveData says */
enum { EILEEN_STATUS_NONE, EILEEN_STATUS_WITH_HENRY, EILEEN_STATUS_ALONE };

/* What she can do (EileenWork.action, and sfObj.step): one function of eileen.c each */
typedef enum {
    EIL_ACTION_NONE,                            /* sfObj.step: a new object, still to be filled (EileenConstruct) */
    EIL_ACTION_WAIT,
    EIL_ACTION_TURN,
    EIL_ACTION_FOLLOW,                          /* walks or runs to where target_dir points, not only after Henry */
    EIL_ACTION_RUN_STOP,                        /* never begins: nothing asks for it */
    EIL_ACTION_TARGETING_MOVE,                  /* small steps to and from an enemy */
    EIL_ACTION_SLIDE_MOVE,                      /* steps aside */
    EIL_ACTION_DAMAGE,
    EIL_ACTION_PUSHED,                          /* Henry walks into her */
    EIL_ACTION_BREATH,                          /* gets her breath back; begins only out of FOLLOW, and ends at once if she is not tired */
    EIL_ACTION_STAND_BY,                        /* does something while nothing happens */
    EIL_ACTION_EQUIP,                           /* takes another weapon */
    EIL_ACTION_ATTACK,
    EIL_ACTION_MIDDLE_ATTACK,
    EIL_ACTION_LOWER_ATTACK,
    EIL_ACTION_ATTACK_SPECIAL,                  /* three strikes in a row */
    EIL_ACTION_ATTACK_FINISH,                   /* finishes an enemy on the floor */
    EIL_ACTION_GUN_ATTACK,
    EIL_ACTION_TALK,
    EIL_ACTION_INSANE,                          /* one of her fits */
    EIL_ACTION_HENRY_DEAD,
    EIL_ACTION_DOWN,                            /* her life is used up */
    EIL_ACTION_ANIME_TEST = 255                 /* the developers' test; nothing asks for it */
} EilAction;
#define EIL_STEP_BEGIN          0               /* sfObj.step_s: the first step of every action (StepChange); the others stand with the functions */
/* and what it is about (action_target). HIT: what has just hurt her */
enum { EIL_TARGET_NONE, EIL_TARGET_HENRY, EIL_TARGET_ENEMY, EIL_TARGET_HIT };
/* where she looks (face_move_step). COMMAND: where an order says. KEEP: at the point that was given last */
enum { EIL_FACE_NONE, EIL_FACE_HENRY, EIL_FACE_ENEMY, EIL_FACE_HIT, EIL_FACE_COMMAND, EIL_FACE_KEEP };
/* What others can tell her to do: places in command_status. If several are given, the one further back wins; TURN_FACE goes with any other */
enum { EIL_COMMAND_TALK, EIL_COMMAND_INSANE, EIL_COMMAND_GO, EIL_COMMAND_TURN, EIL_COMMAND_EQUIP, EIL_COMMAND_TURN_FACE, EIL_COMMAND_MAX };
enum { EIL_COMMAND_STATUS_NONE, EIL_COMMAND_STATUS_ON, EIL_COMMAND_STATUS_END };
/* What touches her (hit_status). Of several things in one frame the one further back counts */
enum { EIL_HIT_NONE, EIL_HIT_HENRY_ATTACK, EIL_HIT_ENEMY_BODY, EIL_HIT_ENEMY_ATTACK, EIL_HIT_HENRY_BODY };
/* How she attacks (attack_method_suggest). NONE: not at all, with the club against an enemy on the floor */
enum { EIL_ATTACK_NONE, EIL_ATTACK_NORMAL, EIL_ATTACK_MIDDLE, EIL_ATTACK_LOWER, EIL_ATTACK_SPECIAL, EIL_ATTACK_FINISH };

/* curse_value_current from 0.25, 0.5 and 0.7 on; and her life below 99%, 50% and 25% */
typedef enum { EIL_CURSED_NONE, EIL_CURSED_SLIGHT, EIL_CURSED_MIDDLE, EIL_CURSED_SERIOUS } EilCursedLevel;
typedef enum { EIL_DAMAGED_NONE, EIL_DAMAGED_SLIGHT, EIL_DAMAGED_MIDDLE, EIL_DAMAGED_SERIOUS } EilDamagedLevel;

/* Her animations: places in eil_anime_tbl (eil_data.c), named after where they are used. Two that belong together are mixed (EilAnimeSetLink) */
typedef enum {
    EIL_ANIME_WAIT = 1,                         /* also played in place of one that is missing */
    EIL_ANIME_WALK = 2, EIL_ANIME_PUSHED_BACK = 3,
    EIL_ANIME_SLIDE_0 = 4, EIL_ANIME_SLIDE_1 = 5,               /* to her left, to her right */
    EIL_ANIME_LIMP = 6,
    EIL_ANIME_RUN = 8, EIL_ANIME_LIMP_RUN = 9,                  /* mixed with WALK and LIMP */
    EIL_ANIME_TURN_0 = 10, EIL_ANIME_TURN_0_LARGE = 11,         /* to her left; LARGE: by more than 135 degrees */
    EIL_ANIME_TURN_1 = 12, EIL_ANIME_TURN_1_LARGE = 13,         /* to her right */
    EIL_ANIME_RUN_STOP = 15,                                    /* never plays, as EIL_ACTION_RUN_STOP never begins */
    EIL_ANIME_STEP_FORWARD = 19, EIL_ANIME_STEP_BACK = 20,
    EIL_ANIME_STAND_BY_0 = 21, EIL_ANIME_STAND_BY_1, EIL_ANIME_STAND_BY_2, EIL_ANIME_STAND_BY_3, EIL_ANIME_STAND_BY_4, EIL_ANIME_STAND_BY_5,
    EIL_ANIME_BREATH = 28, EIL_ANIME_BREATH_HARD = 29, EIL_ANIME_HENRY_DEAD = 32,
    EIL_ANIME_DAMAGE_FRONT = 37, EIL_ANIME_DAMAGE_FRONT_LARGE, EIL_ANIME_DAMAGE_BACK, EIL_ANIME_DAMAGE_BACK_LARGE,
    EIL_ANIME_WAIT_CURSED = 41, EIL_ANIME_WAIT_CURSED_MORE = 42,
    EIL_ANIME_PUSHED_FRONT_HARD = 43, EIL_ANIME_PUSHED_BACK_HARD = 44,          /* Henry runs into her: from the front, from behind */
    EIL_ANIME_MOUTH = 45,                       /* only her mouth: played on top of the others while she speaks */
    EIL_ANIME_TALK_0 = 46, EIL_ANIME_TALK_1, EIL_ANIME_TALK_2, EIL_ANIME_TALK_3,
    EIL_ANIME_INSANE_0_START = 50, EIL_ANIME_INSANE_0, EIL_ANIME_INSANE_0_END,
    EIL_ANIME_INSANE_1_START = 56, EIL_ANIME_INSANE_1, EIL_ANIME_INSANE_1_END, EIL_ANIME_INSANE_2 = 59,
    EIL_ANIME_EQUIP = 60, EIL_ANIME_HANDBAG_ATTACK = 61, EIL_ANIME_HANDBAG_SPECIAL = 62, EIL_ANIME_HANDBAG_FINISH = 63,
    EIL_ANIME_ATTACK = 64, EIL_ANIME_MIDDLE_ATTACK = 65, EIL_ANIME_LOWER_ATTACK = 66, EIL_ANIME_ATTACK_SPECIAL = 67, EIL_ANIME_ATTACK_FINISH = 68,
    EIL_ANIME_GUN_READY = 69, EIL_ANIME_GUN_SHOOT = 70, EIL_ANIME_GUN_END = 71,
    EIL_ANIME_DOWN = 76, EIL_ANIME_DOWN_STAY = 77, EIL_ANIME_DOWN_END = 78
} EilAnimeNo;

/* EileenWork.op_move_mode: beside her own movement, or in place of it. Nothing sets INSTEAD */
enum { EIL_OP_MOVE_NONE, EIL_OP_MOVE_ADD, EIL_OP_MOVE_INSTEAD };

/* EileenWork.path_search_status */
#define EIL_PATH_NONE           0               /* nothing stands between her and Henry */
#define EIL_PATH_SEARCH         1               /* a wall does: a path must be found. Stays so while there is none */
#define EIL_PATH_FOLLOW         2               /* EilPathSearch has found one; stays so if it is lost again */

/* EileenWork.hurdle_status */
#define EIL_HURDLE_NONE         0
#define EIL_HURDLE_SLOWED       1               /* she got less than 40% as far as she meant to */
#define EIL_HURDLE_STOPPED      2               /* less than 10% */

/* EileenWork.status_when_end: what an event has settled for the end of the scene */
#define EIL_END_STAYS           1               /* she stays behind (EileenSetAlone) */
#define EIL_END_COMES           2               /* she comes along, wherever she is (EileenSetWithHenry) */
#define EIL_END_SAFE            3               /* where she is decides, as usual; but if she stays no enemy there will hurt her */

/* EileenWork.global_target_status: how far she is on her way through the stage (EilPathSearchGlobal) */
#define EIL_GLOBAL_NONE         0               /* no way is known */
#define EIL_GLOBAL_START_SET    1               /* first_global_target is set */
#define EIL_GLOBAL_TO_START     2               /* she goes there */
#define EIL_GLOBAL_ON_PATH      3
#define EIL_GLOBAL_ARRIVED      4               /* she is in the scene that is played */

/* EileenSaveData.left_with_enemy_status, from EilBattleSceneLeftEnemyCheck: how dangerous the enemies in a scene are */
#define EIL_DANGER_NONE         0
#define EIL_DANGER_SOME         1
#define EIL_DANGER_GREAT        2

/* A side of her: what EilCheckSide and its neighbors return, and EileenWork.slide_side */
#define EIL_SIDE_RIGHT          0
#define EIL_SIDE_LEFT           1
#define EIL_SIDE_BOTH           2
#define EIL_SIDE_NONE           (-1)
#define EIL_SIDE_ROOMIER        (-1)            /* slide_side_in: the side with more room */

/* EileenWork.insane_type, and for EileenCommandInsane: her fits */
#define EIL_INSANE_WORDS        0               /* with words that are only signs */
#define EIL_INSANE_CRIES        1               /* no words: she cries again and again until the order ends */
#define EIL_INSANE_ONCE         2               /* no words: one animation, once, with cries in it too */

/* the two parts of her model that change with her weapon (sgTEModelSetPartHide) */
#define EIL_PART_NO_WEAPON      1               /* shown while she has none */
#define EIL_PART_WEAPON         2               /* shown while she has one */

#define FACE_HEIGHT 330.0f                      /* from Henry's feet to his face, where she looks */

/* Her sounds, for EilSe, named after where they are played: what is heard in them was not looked at. Her weapons and steps are in eil_sound.c */
#define EIL_SE_CRY_0            40117           /* in her fits, and now and then when she is hurt */
#define EIL_SE_CRY_1            40118           /* the same */
#define EIL_SE_PUSHED           40119           /* Henry runs into her; in her fits; when he leaves her talking */
#define EIL_SE_CRY_2            40121           /* now and then when she is hurt */
#define EIL_SE_CRY_3            40122           /* in her fits; when Henry leaves her talking */
#define EIL_SE_DAMAGE_LARGE     40123
#define EIL_SE_DAMAGE           40130
#define EIL_SE_STAND_BY_1       40132           /* with EIL_ANIME_STAND_BY_1 */
#define EIL_SE_BREATH           40133           /* out of breath, on the floor, and in her fits */
#define EIL_SE_DOWN             40134
#define EIL_SE_CHAIN            40135           /* the chain clinks when its end swings fast */
#define EIL_SE_INSANE_1         40136           /* the second kind of fit */
#define EIL_SE_TALK_QUIT        40120           /* when Henry leaves her talking */
#define EIL_SD_LAST_FALL        20241           /* for EilSd: the last fight, she has come to the machine */

typedef struct EileenWork {
    /* ---- life and curse */
    float *life;                                /* 000 = &playerw[1].life: 100 is full, down to -10 while she lies on the floor */
    float *life_max;                            /* 004 = &playerw[1].life_max: 100 */
    float curse_value;                          /* 008 how cursed she is, 0 to 1. What raises and lowers it: eil_battle.c */
    float curse_value_current;                  /* 00c what shows of it, and what most rules ask: follows curse_value by 0.025 a frame. EileenEventCheck
                                                   keeps it at 0 until event flag 343 (the film in scene 23 of the subway) */
    float curse_value_base;                     /* 010 what curse_value drifts toward, 0 to 0.95: how Henry has treated her all along. Worked out once
                                                   for each scene (EileenBattleInit) */
    float total_damage;                         /* 014 all damage that attacks and curses have done to her; raises curse_value_base */

    /* ---- where she is */
    sfCharacter *chara;                         /* 018 = &playerw[1].chara */
    short stage_no;                             /* 01c */
    short scene_no;                             /* 01e her own scene, not Henry's: while she is out_of_scene the one he left her in */
    float *local_pos;                           /* 020 = playerw[1].v_pos: her feet, in the coordinates of the scene that is played */
    sgVec4 global_pos;                          /* 024 the same in those of the stage */

    /* ---- where she wants to go, and Henry */
    sgVec4 target_dir;                          /* 034 the direction she goes or turns to; not always of length 1 */
    float follow_to_target;                     /* 044 how far it still is (0 when she follows Henry): below 4 m she slows
                                                   down. FOLLOW_FAR (eileen.c): she does not */
    sgVec4 pl_pos;                              /* 048 where Henry is */
    sgVec4 pl_rot;                              /* 058 nobody asks */
    sgVec4 pl_dir;                              /* 068 the direction from her to him, length 1 */
    float distance_to_henry;                    /* 078 */
    float distance_to_henry_last;               /* 07c in the last frame: does the distance shrink? */
    float to_henry_angle_y;                     /* 080 from where she faces to him */
    int limping;                                /* 084 1: less than a quarter of her life is left, and she walks so */
    u8 henry_is_attacking;                      /* 088 1: he holds his weapon raised, or attacks */
    u8 hurry_to_henry;                          /* 089 1: he is at a door to another scene, or was so in the last 60 frames */
    u16 henry_door_touch_timer;                 /* 08a counts these 60 */

    /* ---- what curse_value_base is made of; kept in EileenSaveData */
    u32 eileen_play_time;                       /* 08c frames with her object there ... */
    u32 with_henry_eileen_play_time;            /* 090 ... and those within 4 m of Henry */
    u16 down_count;                             /* 094 how often she has been brought down; counted when she gets up */
    u16 henry_atk_count;                        /* 096 how often Henry has hit her while no enemy was near her */

    u8 attack_attitude;                         /* 098 how ready her weapon makes her to fight: ATTITUDE_... in eileen.c */

    /* ---- what hits her (EileenCldCheck, EilBattleHitProcess) */
    int hit_status;                             /* 09c EIL_HIT_... in this frame */
    sgVec4 hit_origin;                          /* 0a0 where the middle of that thing is */
    sfCldObject *cld_object;                    /* 0b0 = &playerw[1].cld_obj */
    BattleHit *recieve_attack;                  /* 0b4 the attack that hits her in this frame, or 0 */
    int recieve_attack_id;                      /* 0b8 the last one that hurt her: it cannot do so twice */
    sfObj *body_hit_enemy;                      /* 0bc the last enemy she bumped into: for 90 frames it does not count again ... */
    short body_hit_timer;                       /* 0c0 ... counted here */
    short attack_hit_timer;                     /* 0c2 frames until an attack can hurt her again, 15 after each */
    int damage_is_large;                        /* 0c4 1: the last attack was a strong one */
    int camera_overlap;                         /* 0c8 1: the camera is inside her, so she is not drawn */

    /* ---- the way to Henry, inside a scene and through the stage (eil_path.c) */
    int path_search_status;                     /* 0cc EIL_PATH_... */
    int out_of_scene;                           /* 0d0 1: Henry left her in another scene and she is on her way into this one */
    sgVec4 global_target;                       /* 0d4 where he was when the scene began, in the stage's coordinates: that is where she goes */
    sgVec4 first_global_target;                 /* 0e4 the point of the stage's paths she starts from; set when Henry leaves the scene. Before that
                                                   EileenThink_HurdleAvoid keeps another point here, in the scene's coordinates */
    u8 global_target_status;                    /* 0f4 EIL_GLOBAL_... */
    u8 global_path_search_failed;               /* 0f5 1: there is no way, so she waits; for the whole scene */

    /* ---- animation (eil_anime.c) */
    sfAnimeControl *anm_ctrl;                   /* 0f8 */
    int anm_slot;                               /* 0fc the slot of what plays */
    float anm_ratio;                            /* 100 of two animations that are mixed: 0 only the first, 1 only the second */
    u8 anime_mixer_using;                       /* 104 1: two are mixed */
    u8 anime_end;                               /* 105 1: the animation has reached its end */
    u8 left_foot_on;                            /* 106 1: it stands on the ground */
    u8 right_foot_on;                           /* 107 */
    float left_foot_hosei;                      /* 108 how far the foot was moved to meet the ground, down if above 0 ("hosei": correction) */
    float right_foot_hosei;                     /* 10c */
    int turn_face;                              /* 110 1: she looks at face_target */
    float turn_ratio;                           /* 114 how far her head follows that, 0 to 1; 20 frames from one to the other */
    sgVec4 face_target;                         /* 118 */
    sgVec4 turned_face_rot;                     /* 128 how her head was turned in the last frame */

    /* ---- movement (eil_move.c) */
    sgVec4 body_dir;                            /* 138 where she faces, length 1, level */
    sgVec4 move_dir;                            /* 148 where she moves to in this frame ... */
    float speed;                                /* 158 ... and how far. Set to 0 at the start of each frame. More than 22 is not taken (EileenMove) */
    float accel;                                /* 15c while she is pushed: what speed gains in a frame */
    float op_move_speed;                        /* 160 a second movement for this frame, along op_move_dir: only the escalator of the subway */
    u8 limping_move;                            /* 164 1: the walk that plays is the limping one */
    u8 op_move_mode;                            /* 165 EIL_OP_MOVE_... */
    sgVec4 op_move_dir;                         /* 168 */
    sgVec4 last_pos;                            /* 178 the four of the last frame: where she was, ... */
    sgVec4 last_move_dir;                       /* 188 (nobody asks) */
    float last_speed;                           /* 198 */
    sgVec4 ball_last;                           /* 19c */
    sgSphere ball;                              /* 1ac the ball that bumps into the map in her place; it floats above her feet */
    u8 hurdle_status;                           /* 1c0 EIL_HURDLE_... */
    u8 slope_status;                            /* 1c1 1: the ground around her is not even: more than 20 cm between highest and lowest */
    float front_height;                         /* 1c4 of the ground half a meter before her */
    sgPolygon *ground_poly;                     /* 1c8 what she stands on, or 0 */

    /* ---- what she does (eileen.c) */
    u8 action;                                  /* 1cc EIL_ACTION_... of the last frame */
    u8 action_target;                           /* 1cd EIL_TARGET_... */
    u8 next_action;                             /* 1ce what the EileenThink functions want; 0: go on as before */
    u8 next_action_target;                      /* 1cf */
    u8 action_mask;                             /* 1d0 1: the action cannot be interrupted now, and she does not think of orders, Henry or enemies */
    u8 face_move_step;                          /* 1d1 EIL_FACE_... */
    u8 down_at_first;                           /* 1d2 1: she lay on the floor when the scene began, so she does not fall first */
    u8 hurdle_avoid;                            /* 1d3 the step of EileenThink_HurdleAvoid: EIL_AVOID_... in eileen.c */
    u8 hurdle_avoid_enter;                      /* 1d4 what begins it: EIL_AVOID_ENTER_... */
    u8 hurdle_avoid_tried_check;                /* 1d5 how often she has stepped aside without getting free */
    short hurdle_avoid_timer;                   /* 1d6 frames that a step may still last */
    short hurdle_avoid_retry_timer;             /* 1d8 counts down from 60 after a step aside; nobody asks */
    float action_frames;                        /* 1dc frames that the action still lasts; EilStandBy: the frame it ends at */
    float angle_speed;                          /* 1e0 radians a frame while she turns, above 0: to the right */
    int timer;                                  /* 1e4 frames, for the action that runs */
    u8 wait_type;                               /* 1e8 EilWait: 0 to 2, how much the curse shows. In the last fight 1: she has rested in this step */
    float speed_ratio;                          /* 1ec EilFollow: 0 to 1.2, from standing to running. EilTargetingMove: -1 back to 1
                                                   forward. EilSlideMove: -1 left to 1 right */
    short slide_side_in;                        /* 1f0 to which side she is to step: EIL_SIDE_RIGHT, ..._LEFT or ..._ROOMIER */
    short slide_side;                           /* 1f2 to which side she does */
    short breath_type;                          /* 1f4 BREATH_TYPE_... in eileen.c: how much out of breath. Cynthia: which way she is pushed */
    short turn_large;                           /* 1f6 1: she turns by more than 135 degrees */
    float max_angle_sp;                         /* 1f8 only for Cynthia: her largest angle_speed */

    /* ---- the enemy, chosen again in each frame (EilBattleEnemyAnalize) */
    sfObj *battle_target;                       /* 1fc the nearest within 6 m with no wall between, or 0. Whether she fights it: AttackOnCheck */
    sgVec4 battle_target_position;              /* 200 its middle ... */
    sgVec4 battle_target_center;                /* 210 ... always the same */
    sgVec4 battle_target_direction;             /* 220 from a meter above her feet to there, length 1 */
    float to_battle_target;                     /* 230 how far it is on the floor */
    float battle_target_angle_y;                /* 234 from where she faces */
    u8 invincible;                              /* 238 1: she is on the floor, or Henry is dead: attacks do nothing to her. A curse still hurts */
    u8 attack_method_suggest;                   /* 239 EIL_ATTACK_...: by kind and height of the enemy */
    u8 target_is_large;                         /* 23a 1: a TWINS or a NURSE */
    u8 battle_target_is_seizing;                /* 23b 1: it holds somebody */
    u8 curse_on_henry;                          /* 23c 1: she is in one of her fits, which hurts him (EilBattleHitProcess, in the next frame) */
    u8 curse_suffer;                            /* 23d 1: a curse hurts her in this frame */
    u8 gun_attack_result;                       /* 23e 1: one of her shots has hit an enemy since she began to shoot */
    short weapon_type;                          /* 240 EIL_ARMS_... */
    short weapon_to_equip;                      /* 242 the one she shall take, for EIL_COMMAND_EQUIP */
    short attacking_on;                         /* 244 1: she attacks in this frame; else Eileen() makes her weapon harmless */
    short attack_times;                         /* 246 how many more times the gun's animation plays */
    short henry_attack_check_timer;             /* 248 not 0: Henry has had his weapon raised a moment ago. How long that counts: EileenThink_ToEnemy */

    /* ---- her right hand while she shoots (eil_anime.c) */
    int gun_aiming;                             /* 24c 1: it points the gun at aim_target_position */
    sgVec4 aim_target_position;                 /* 250 */
    sgVec4 current_hand_position;               /* 260 where the hand is */
    float moving_ratio;                         /* 270 how far it goes in this frame to where it shall be, 0 to 1. In the last fight something else:
                                                   the smaller, the faster she walks (EilFollow_LAST) */
    sgVec4 arm_drot;                            /* 274 set once, nobody asks */
    sgVec4 ud_offset;                           /* 284 not used */

    /* ---- fits, voice and sounds (eileen_event.c, eil_sound.c) */
    short insane_type;                          /* 294 EIL_INSANE_...: which kind of fit */
    short insane_timer;                         /* 296 frames until it ends */
    short event_step;                           /* 298 the step of the event unit that runs */
    u32 se_no;                                  /* 29c a sound that waits for a frame of the animation (EilSeFrameSet); 0: none */
    short se_set_frame;                         /* 2a0 that frame */
    short se_reset_frame;                       /* 2a2 the frame at which it sounded last; below 0: it can sound again */
    u8 words_end;                               /* 2a4 1: she has finished speaking */
    u8 speaking;                                /* 2a5 1: her mouth moves */
    short talk_step;                            /* 2a6 see EileenEventTalk */
    short talk_timer;                           /* 2a8 frames since she began to speak; goes on through all parts */
    EilMessage *current_message;                /* 2ac the part she speaks now; 0: she is silent */
    int tired_param;                            /* 2b0 0 to 10240: 20 * speed_ratio more in each frame she walks, 10 less in every frame */

    /* ---- orders (EileenCommand...) */
    u8 command_status[8];                       /* 2b4 EIL_COMMAND_STATUS_... by EIL_COMMAND_...; the last two are not used */
    sgVec4 go_target;                           /* 2bc */
    sgVec4 turn_target;                         /* 2cc */
    sgVec4 watch_target;                        /* 2dc */
    short talk_motion;                          /* 2ec EIL_ANIME_...: the animation she shall talk with, or EIL_TALK_ANY */
    short go_slide_flag;                        /* 2ee 1: Henry stood in her way to go_target, and she steps round him */
    short step_counter;                         /* 2f0 frames until she may begin another action, 5 after each */
    short status_when_end;                      /* 2f2 EIL_END_..., or 0 */
} EileenWork;                                   /* 0x2f4 bytes */
#define EIL_WORK(obj) ((EileenWork *)(obj)->work_pt0)

/* What stays from scene to scene and in a saved game (eileen_save.c). The numbers are for CalcCurseBaseValue (eil_battle.c), which makes
   curse_value_base of them; there they are only read when a scene begins. While she has no object,
   cursed_ratio is the only curse there is */
typedef struct EileenSaveData {
    sgVec4 position;                            /* 00 where she is, in the coordinates of stay_scene */
    sgVec4 rotation;                            /* 10 */
    float cursed_ratio;                         /* 20 curse_value */
    float total_damage;                         /* 24 */
    u8 arms_type;                               /* 28 EIL_ARMS_... */
    u8 stay_stage;                              /* 29 */
    u8 stay_scene;                              /* 2a */
    u8 status;                                  /* 2b gamew.eileen_status and ... */
    u8 cynthia_status;                          /* 2c ... gamew.cynthia_status; only while the game is saved or loaded */
    u8 left_with_enemy_status;                  /* 2d EIL_DANGER_...: of the enemies that Henry left her with. While she is there each scene that Henry
                                                   enters, but for room 302, costs her 5 or 10 life; with ..._NONE it gives her 1 */
    u16 left_with_enemy_count;                  /* 2e the sum of left_with_enemy_status over all changes of scene */
    u16 scene_change_count;                     /* 30 how often Henry has left a scene since she came ... */
    u16 scene_change_with_eileen_count;         /* 32 ... and how often her object was there then, though perhaps far from him */
    u16 down_count;                             /* 34 these four: see EileenWork */
    u16 henry_atk_count;                        /* 36 */
    u32 eileen_play_time;                       /* 38 */
    u32 with_henry_eileen_play_time;            /* 3c */
    char flags[21];                             /* 40 what she has said, and whether she died in the last fight: EilFlags in eileen_event.c */
} EileenSaveData;                               /* 0x58 bytes */

/* her weapons: the handbag, the nightstick, the riding crop, the chain, the submachine gun */
typedef enum {
    EIL_ARMS_NONE, EIL_ARMS_HANDBAG, EIL_ARMS_CLUB, EIL_ARMS_ROD, EIL_ARMS_CHAIN, EIL_ARMS_GUN, EIL_ARMS_MAX
} EileenArmsTypeNo;

/* ---------------------------------------------------------------- eileen.c: how she thinks and acts */
void EileenGameInit(void);
void EilDrawPre(sfObj *obj);                    /* these two also for her in the demos */
void EilDrawPost(sfObj *obj);
/* The place of Henry's face. XBOX: one function at 0x444f0 (eil_anime.c says where it stands), which EilEventInsane calls; its other users have it
   in place. The name is ours: the PC source writes the two lines out everywhere. */
__inline void EilGetHenryFace(EileenWork *eil, float *v)
{
    sgVectorCopy(v, eil->pl_pos);
    v[1] -= FACE_HEIGHT;
}
void EilGetPos(EileenWork *eil, float *v);
void EilGetGlobalPos(EileenWork *eil, float *v);
void EilGetRot(EileenWork *eil, float *q);
/* For everybody else. These also answer while she is in another scene */
sfObj *EileenObj(void);                         /* her object, also while she is out_of_scene; 0: there is none in this scene */
int EileenStayStage(void);
int EileenStayScene(void);
void EileenGetPos(float *v);                    /* in the coordinates of EileenStayScene() */
void EileenGetRot(float *q);                    /* right only while EileenExistence() is EILEEN_IS_HERE */
int EileenExistence(void);                      /* one of these: */
#define EILEEN_IS_NOWHERE       0               /* not in the game */
#define EILEEN_IS_HERE          1
#define EILEEN_IS_ELSEWHERE     2               /* in another scene, or on her way here */
void EileenCall(void);
void EileenDelete(void);
void EileenSetAlone(void);                      /* she stays behind when this scene ends */
void EileenSetWithHenry(void);                  /* she comes along */
void EileenWarp(int stage, int scene, float *pos, float *rot);
void EileenMoveByForceV(float *dir, float per_sec);             /* for one frame; per_sec: units a second */
void EileenSceneStart(void);
void EileenSceneEnd(void);
int EileenIsWithHenry(void);                    /* 1: within 4 m of him; always 0 in the last stage */
void EileenDemoDisplayOn(void);
void EileenDemoDisplayOff(void);
EileenArmsTypeNo EileenCurrentEquipArms(void);
void EileenCommandEquipArms(EileenArmsTypeNo eileen_arms_type);
void EileenLastSet(sfObj *obj);                 /* she takes the place of obj in the last fight */
void EileenStand(sfObj *obj);
/* Orders. An order replaces the one before of the same kind and waits until her action can be interrupted. EileenCommandTurn returns 0 while she
   still turns for the last order; else it, ...Go and ...Talk return 1, also when she is not in this scene. The ...Result functions: 1 done,
   0 not yet, -1 she has no object here */
int EileenCommandGo(float *pos);                /* done within 0.8 m of pos */
int EileenCommandGoResult(void);
int EileenCommandTurn(float *pos);              /* done within 22.5 degrees */
int EileenCommandTurnResult(void);
#define EIL_TALK_ANY            0               /* motion_no: one of four animations, by chance */
int EileenCommandTalk(int motion_no);           /* she stands and talks until EileenCommandTalkStop; motion_no: EileenWork.talk_motion */
void EileenCommandTalkStop(void);
void EileenCommandInsane(int itype);
void EileenCommandInsaneStop(void);
void EileenCommandTurnFace(float *pos);         /* where she looks. Give it in every frame: the next action may look elsewhere. 0: as she likes */

/* ---------------------------------------------------------------- eil_battle.c */
EilCursedLevel EilStatusCursedLevel(EileenWork *eil);
EilCursedLevel EilStatusCursedLevelSaved(void);
void EilBattleAdvanceCurse(EileenWork *eil, float curse_pow);
EilDamagedLevel EilStatusDamagedLevel(EileenWork *eil);
void EileenBattleSetDamageForce(float attack_pow);
void EileenBattleSetRecoverForce(float recover_pow);
void EilBattleRecoverLife(EileenWork *eil, float recover_pow);
void EileenBattleInit(EileenWork *eil);
void EileenCldCheck(EileenWork *eil);
void EilBattleHitProcess(EileenWork *eil);
/* Is somebody right before her? check_target: who. w_size, z_size: how wide and how deep the box is; for the second function how long the line */
#define EIL_CHECK_ENEMY         0
#define EIL_CHECK_HENRY         1
#define EIL_CHECK_BOTH          2               /* nobody passes it */
#define EIL_BOX_SMALL           0
#define EIL_BOX_LARGE           1
int EilBattleNearFrontCheck(EileenWork *eil, int check_target, int w_size, int z_size);
int EilBattleStraightFrontCheck(EileenWork *eil, int check_target, int z_size);
void EilBattleEnemyAnalize(EileenWork *eil);
int EilBattleSceneLeftEnemyCheck(EileenWork *eil);                          /* eil is not used */
float EilBattleAttackRange(EileenWork *eil);
void EilBattleFinishReport(EileenWork *eil);

/* ---------------------------------------------------------------- eil_path.c */
void EilPathSearchInit(EileenWork *eil);                                    /* eil is not used */
void EilPathSearchRequest(EileenWork *eil);     /* only the Xbox version has it; the name is ours */
int EilPathSearch(EileenWork *eil, float *target_pos, float *dest_pos);     /* 1: she is there, 0: on the way, below 0: there is no path */
int EilPathEscapePoint(EileenWork *eil, float *caused_point, float *destination);       /* these three: 0: there is none */
int EilPathNearestPoint(EileenWork *eil, float *destination);
int EilPathCheckSceneConnection(int stage, int from_scene, int to_scene);
int EilPathSearchGlobal(EileenWork *eil, float *target_pos, float *dest_pos);           /* returns the same as EilPathSearch */
void EilPathUpdateGlobalPathStart(EileenWork *eil);

/* ---------------------------------------------------------------- eil_sound.c */
void EilSd(EileenWork *eil, int sd_no);                                     /* eil is not used */
void EilSe(EileenWork *eil, int se_no);                                     /* EIL_SE_... */
void EilSeFrameReset(EileenWork *eil);
void EilSeFrame(EileenWork *eil, int se_no, int fr_no);
void EilSeFrameSet(EileenWork *eil, int se_no, int fr_no);
void EilSeArmsAttack(EileenWork *eil, EileenArmsTypeNo weapon);
void EileenSound(EileenWork *eil);

/* ---------------------------------------------------------------- eil_weapon.c */
/* 3_1, 3_2, 3_3: the three strikes of the special attack. But EilAttackSpecial takes 3_1 for all of them, and nothing uses the other two */
typedef enum { EIL_AK_NORMAL, EIL_AK_3_1, EIL_AK_3_2, EIL_AK_3_3, EIL_AK_FINISH } EilAttackKind;
/* For the models with the other dresses. EOL: Eileen and Cynthia in play; EOH, EOS, CYBH: in the demos; nothing uses CYBL */
typedef enum { EILEEN_BUST_EOL, EILEEN_BUST_EOH, EILEEN_BUST_EOS, EILEEN_BUST_CYBL, EILEEN_BUST_CYBH } EileenBustType;
void EilWeaponRotHoseiSet(int val);
void EileenWeaponInit(void);
int EileenWeaponCreate(EileenWork *eil, EileenArmsTypeNo arms_type);
void EileenWeaponDelete(void);
void EileenWeaponHitSet(EilAttackKind sub_kind);
int EileenWeaponHitCheck(void);
void EileenWeaponHitDelete(void);
void EileenWeaponGunfireSet(void);
float EilArmsRange(EileenArmsTypeNo arms_type);
void EileenBustMoveSet(sfCharacter *eileen_chara, EileenBustType type);

/* ---------------------------------------------------------------- eileen_event.c */
void EileenEventInit(EileenWork *eil);
void EileenEventStaticInit(void);
void EileenEventCheck(EileenWork *eil);
void EileenEventProcess(EileenWork *eil);
int EileenEventTalkSet(EileenWork *eil, EilMessage *emes);                  /* 0: she is still speaking */
void EileenEventTalk(EileenWork *eil);
void EileenEventTalkCancel(EileenWork *eil);
#define EIL_READ_NORMAL         0
#define EIL_READ_AS_CHILD       1               /* like the child who wrote the diary: she is cursed */
int EileenEventFRReadStyle(void);
#define EIL_CM_DEMO_WELL    0
#define EIL_CM_DEMO_CURSED  1                   /* the curse is above 0.4 */
#define EIL_CM_DEMO_SERIOUS 2                   /* EIL_CURSED_SERIOUS */
int EileenEventCMDemoType(void);                /* EIL_CM_DEMO_...: which form of the past home's demos fits her (game_pasthome.c) */
void EileenEventLastBattleDeadSet(void);
int EileenEventEndingType(void);                                            /* 1: she died in the last fight */
/* where she stands in some events: water stage ("MZ"), subway ("SB"), building ("BD") */
void EileenEventMZHoleStand(void);
void EileenEventMZHoleStandEnd(void);
void EileenEventMZPeepStandSet(int scene_no);
void EileenEventMZPeepStandEnd(void);
void EileenEventSBStandStart(void);
void EileenEventSBStandEnd(void);
void EileenEventBD12StandSet(void);
void EileenEventBD12StandUpDown(void);

/* ---------------------------------------------------------------- eileen_save.c */
EileenSaveData *EileenSaveDataGet(void);
void EileenSaveDataInitAll(void);
void EileenSaveDataInit(void);
void EileenSaveDataUpdate(EileenSaveData *data);
void EileenSaveDataRestore(EileenSaveData *data);
void EileenSaveDataToWork(EileenWork *eil);
void EileenSaveDataFromWork(EileenWork *eil);
void *EileenSaveDataFlags(void);                 /* EileenSaveData.flags */
int EileenSaveGlobalPathEnable(void);           /* 1: from where she was left she can find the way after Henry */

/* ---------------------------------------------------------------- eil_data.c: her files */
void EilDataInit(void);                         /* empty */
/* model_type */
#define EIL_MODEL_OWN_DRESS     0               /* Eileen */
#define EIL_MODEL_OTHER_DRESS   1               /* with McGetEileenDress */
#define EIL_MODEL_HANDBAG       2
#define EIL_MODEL_CLUB          3
#define EIL_MODEL_ROD           4
#define EIL_MODEL_CHAIN         5
#define EIL_MODEL_GUN           6
void *EilDataModel(int model_type);
void *EilDataTexture(int model_type);
void *EilDataShadowModel(int model_type);       /* 0: none */
void *EilDataAnime(int anime_no);               /* 0: there is no such animation */
#define EIL_MISC_CURSE          1               /* the pictures for EilMakeCursedTexture */
void *EilDataMisc(int data_no);                 /* EIL_MISC_... */

/* ---------------------------------------------------------------- eil_anime.c */
#define EIL_SKELETON_EILEEN     0               /* the type for EilAnimeInit: whose bones */
#define EIL_SKELETON_CYNTHIA    1
void EilAnimeInit(EileenWork *eil, void *defailt_anime, int type);
void EilAnimeQuit(EileenWork *eil);
void EilAnimeSetTurnFace(EileenWork *eil, int turn_on);
void EilAnimeSetTurnFaceTarget(EileenWork *eil, float *pos);
void EilAnimeGunAimOff(EileenWork *eil);
void EilAnimeSetGunAimTarget(EileenWork *eil, float *pos);
void EilAnimeSetToeControlOff(EileenWork *eil);                             /* for one frame; eil is not used */
void EilAnimeSetImmediate(EileenWork *eil, int anime_no);
void EilAnimeSet(EileenWork *eil, int anime_no);                            /* goes over to it in half a second */
void EilAnimeSetDelay(EileenWork *eil, int anime_no, float sec);
void EilAnimeSetLink(EileenWork *eil, int anime_no0, int anime_no1);        /* a mix of the two: EileenWork.anm_ratio */
void EilAnimeTest(sfObj *obj);
sgAnime *EilGetAnime(EileenWork *eil);                                      /* what plays; of two that are mixed, the first */
sgAnime *EilGetTargetAnime(EileenWork *eil);                                /* the second; 0: nothing is mixed */
void EilAnimeSetSpeed(EileenWork *eil, float sp);
void EileenAnime(EileenWork *eil);                                          /* one step of all this */

/* ---------------------------------------------------------------- eil_move.c */
int GetStandPosition(float *sc, float *current);                            /* puts the nearest place to stand into sc. 0: there is none */
int EilCheckHurdle(EileenWork *eil, float *target_);                        /* 1: a wall stands between her and target_ */
/* to which side is there room? EIL_SIDE_...; only the last two return ..._BOTH */
int EilCheckSide(EileenWork *eil);
int EilCheckFrontSide(EileenWork *eil);
int EilCheckBackSide(EileenWork *eil);
float CheckPointHeight(float *pos);
float CheckPointSlope(float *pos, sgPlane *plane);
int EilMoveInit(EileenWork *eil, int with_henry);
void EileenMove(EileenWork *eil);
void EilMoveAddtional(EileenWork *eil, float *dir, float speed);

/* ---------------------------------------------------------------- eil_sub.c */
extern struct IDirect3DTexture8 *eileen_special_texture;                           /* the curse on her, painted; model3_vu1.c draws with it. IDirect3DTexture8: xbox_d3d.h */
float AngleZXFromVertices(float *from, float *to);                          /* the turn about the y axis from one to the other */
float AxisAngleFromVertices(float *axis, float *src, float *dst);
float SubTitleMessageAlphaFromPos(float near_, float far_, float *target_pos);
u64 EilMakeCursedTexture(float po);
void effectMakeTextures(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
