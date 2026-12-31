/* sh4/game/gamemain: the top of the game: its main loop, stages and scenes, demos, items, doors, the pad. Most files of the game include this one,
   many of them through player.h. In order:
     the program's steps; gamew, the state of the running game; stages; demos (cutscenes); game_misc.c, with the way to the next scene; an event's
     line (_EventDriver); items in the scenes; items of Henry; the water prison; the pad; files; pause; maps; doors and locks
   Goes with it: event_flag.h (what has happened), game_objs.h (objects), game_event.h (events), game_demo.h (what happens in each demo),
   sys_storage_mc.h (saved games).
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef GAMEMAIN_H
#define GAMEMAIN_H
#include "sg_emrender.h"
#include "game_objs.h"
#include "sys_env.h"
#include "sf_filter.h"
#include "sf_collision.h"
#include <string.h>

/* ---------------------------------------------------------------- sh4/common/step.c: the program's steps: logo, title, game... */

enum { STEP_INIT, STEP_KONAMI_LOGO, STEP_MOVIE_DEMO, STEP_TITLE, STEP_MEM_LOAD, STEP_OPTION, STEP_GAME, STEP_QUIT };
/* the steps inside STEP_GAME; those of the others are in step.c */
#define STEP_GAME_CHECK 0                       /* McCheckStart, once in a run of the program */
#define STEP_GAME_INIT  1
#define STEP_GAME_PLAY  2                       /* GameMain runs */
#define STEP_GAME_END   3                       /* back to the title */
extern unsigned int step_counter;               /* counts the frames */
void MainStep(void);
void StepMemoeryFree(void);                     /* "Memoery" is the developers' */

/* ---------------------------------------------------------------- game.c: the state of the running game */

typedef enum {
    GAME_STAGE_DUMMY,
    GAME_STAGE_3LDK,                            /* Henry's flat ("3LDK": three rooms, living, dining, kitchen) */
    GAME_STAGE_SUBWAY,
    GAME_STAGE_FOREST,
    GAME_STAGE_WATER,
    GAME_STAGE_BUILDING,
    GAME_STAGE_HOME,
    GAME_STAGE_HOSPITAL,
    GAME_STAGE_PAST_HOME,
    GAME_STAGE_LAST,
    GAME_STAGE_TUNNEL,
    GAME_STAGE_SPIRAL,
    GAME_STAGE_TEST,
    GAME_STAGE_MAX
} GAME_STAGE;

/* Scenes: values of gamew.scene. (What goes with the map of a room of the flat, as its lights and its fog, is counted by gamew.real_scene instead:
   RL_MAP_... below.) In front stands what the developers' files and events call it ("sb13": scene 13 of the subway; only the flat counts from 0
   there), behind it what the scene is, as far as the code shows it. Scenes without a name here stand as plain numbers. */
#define SCENE_RL00_LIVING_ROOM  1
#define SCENE_RL01_BEDROOM      2
#define SCENE_RL02_BATHROOM     3
#define SCENE_RL03_STORE_ROOM   4
#define SCENE_RL04_HIDDEN_ROOM  5               /* behind the wall of the living room */
#define SCENE_RL05_EILEENS_ROOM 6               /* as the hole in the wall shows it */
#define SCENE_RL06_HALLWAY      7               /* as the peephole of the front door shows it */
#define SCENE_GT01_TO_SUBWAY    1               /* the tunnel has a scene for each stage it leads to: hole_ctrl.c */
#define SCENE_GT02_TO_FOREST    2
#define SCENE_GT03_TO_WATER     3
#define SCENE_GT04_TO_BUILDING  4
#define SCENE_GT05_TO_HOME      5
#define SCENE_GT06_TO_HOSPITAL  6               /* from here on: the second half of the game */
#define SCENE_GT07_TO_SUBWAY_LATE 7
#define SCENE_GT08_TO_FOREST_LATE 8
#define SCENE_GT09_TO_WATER_LATE 9
#define SCENE_GT10_TO_BUILDING_LATE 10
#define SCENE_GT11_TO_PAST_HOME 11
#define SCENE_SB01_ARRIVAL      1               /* where Henry comes out of the tunnel the first time */
#define SCENE_SB03_TOILETS      3               /* in two halves, his and hers */
#define SCENE_SB04_TURNSTILES   4               /* scenes 25 and 20 take its place later (doorfunc_sb.c) */
#define SCENE_SB07_ESCALATOR_TOP 7              /* the upper end of the long escalator */
#define SCENE_SB10_LADDER       10              /* from here and from 11 a ladder leads down to scene 12 */
#define SCENE_SB11_LADDER       11
#define SCENE_SB12_UNDER_LADDERS 12             /* where the ladders of scenes 10 and 11 end; one of its walls moves later */
#define SCENE_SB13_ESCALATOR    13              /* the long one, from scene 7 down to 14 */
#define SCENE_SB14_TRAIN        14              /* the station with the train that Henry moves */
#define SCENE_SB20_TURNSTILES_LATE 20           /* scene 4 on the second visit; there the demo with the ghost PICKGIRL plays */
#define SCENE_SB21_TRAIN_OPEN   21              /* scene 9, where Cynthia is shut in, once the train's doors are open */
#define SCENE_SB22_TRAIN_MOVED  22              /* scene 14 once the train has moved */
#define SCENE_SB15_TRAIN_BUTTON 15              /* the button that opens the train's doors */
#define SCENE_SB23_WALTER       23              /* film 9 plays there, and Walter waits with his gun up (en_killer.c) */
#define SCENE_FR01_ARRIVAL      1
#define SCENE_FR06_JASPERS_STONE 6              /* Jasper is there on the first visit */
#define SCENE_FR13_LOOP         13              /* the path that can lead back to itself: EVENT_FOREST_LOOP */
#define SCENE_FR20_HOUSE        20              /* in the house, behind door 20 of scene 9; Jasper walks about there */
#define SCENE_FR23_BURNT_HOUSE  23              /* scene 9 on the second visit */
#define SCENE_MZ01_CORRIDOR_1F  1               /* the round corridors outside the cells */
#define SCENE_MZ11_CORRIDOR_2F  11
#define SCENE_MZ21_CORRIDOR_3F  21
#define SCENE_MZ03_MIDDLE_1F    3               /* the rooms in the middle, from which Henry peeps into the cells */
#define SCENE_MZ13_MIDDLE_2F    13
#define SCENE_MZ23_MIDDLE_3F    23              /* with a valve too */
#define SCENE_MZ04_CELL_HOLE    4               /* these three: cells of the first floor with a hole in the floor */
#define SCENE_MZ06_CELL_HOLE    6
#define SCENE_MZ09_CELL_HOLE    9
#define SCENE_MZ14_CELL_HOLE    14              /* these five: the same on the second floor */
#define SCENE_MZ15_CELL_HOLE    15
#define SCENE_MZ18_CELL_HOLE    18
#define SCENE_MZ19_CELL_HOLE    19
#define SCENE_MZ20_CELL_HOLE    20
#define SCENE_MZ25_CELL_HOLE    25              /* these three: cells of the top floor with a hole in the floor (mz_hole_stand_points) */
#define SCENE_MZ28_CELL_HOLE    28
#define SCENE_MZ29_CELL_HOLE    29
#define SCENE_MZ31_TOWER        31              /* around the tower, above the water */
#define SCENE_MZ32_WATER_WHEEL  32              /* in the cellar */
#define SCENE_MZ33_TOWER_TOP    33              /* with the gate */
#define SCENE_MZ35_CELLAR_MIDDLE 35             /* a ladder leads up to scene 3; there Henry talks with Andrew */
#define SCENE_MZ36_CELLAR       36              /* these four lie under cells 4, 9, 6 and 7 of the first floor */
#define SCENE_MZ37_CELLAR       37
#define SCENE_MZ38_CELLAR_LOCK  38              /* with the lock with numbers */
#define SCENE_MZ39_CELLAR_LAST  39              /* behind that lock; the first visit ends there */
#define SCENE_MZ40_FAT          40              /* where the FAT waits the first time (en_fat.c) */
#define SCENE_MZ42_DYNAMO       42              /* behind door 42 of scene 32; small twins wait there on the second visit. Scene 41 has a dynamo too */
#define SCENE_MZ43_SECOND_START 43              /* the second visit begins there */
#define SCENE_BD03_SCRATCH      3               /* film 13 plays there, and a SCRATCH has its scene in the story (en_scratch.c) */
#define SCENE_BD07_PINNED_GHOST 7               /* the ghost that lies there under a sword from the beginning, with a key */
#define SCENE_BD12_LIFTS        12              /* the two lifts and their shafts */
#define SCENE_BD14_BAR          14              /* the lock with the bar's telephone number, the billiard ball */
#define SCENE_BD17_WHEELCHAIRS  17              /* with the fan, and WHEELs on their rails */
#define SCENE_BD18_ARRIVAL      18
#define SCENE_IE01_STAIRCASE    1               /* Walter is there, with the doll */
#define SCENE_IE24_HALLWAY      24              /* before the doors of Henry's and Eileen's flats */
#define SCENE_HS01_ARRIVAL      1
#define SCENE_HS04_LIFT         4               /* with the lift's door */
#define SCENE_HS10_EILEEN       10              /* the room in which Henry finds her */
#define SCENE_HS12_FLESH_FLOOR  12              /* its floor of flesh holds back whoever walks on it */
#define SCENE_HS14_KEY          14              /* the room with the key of Eileen's (ITEM_KEY_OF_SICKROOM) */
#define SCENE_HS31_WHEELCHAIR   31              /* a room where a WHEEL only sits */
#define SCENE_HS32_CORRIDOR     32              /* with 22 doors to the rooms, scenes 10 to 31 (hs32_roomdata) */
#define SCENE_CM01_SKETCHBOOK   1               /* Eileen goes to the sketchbook that lies there */
#define SCENE_CM12_CORRIDOR     12              /* a long one, with bundles on ropes and cages in it (ev_pasthome0_etc.c) */
#define SCENE_CM21_OLD_ROOM_302 21              /* Henry's flat of long ago; the two books lie there */
#define SCENE_CM24_HALLWAY      24              /* before the door of room 302 */
#define SCENE_LS01_ARRIVAL      1
#define SCENE_LS02_CHAMBER      2               /* the ritual chamber, the room of the last fight */
#define SCENE_ST01_UNDER_HOSPITAL 1             /* these five: the stairs from each world down to the next, with a hole back to the flat */
#define SCENE_ST02_UNDER_SUBWAY 2
#define SCENE_ST03_UNDER_FOREST 3
#define SCENE_ST04_UNDER_WATER  4
#define SCENE_ST05_UNDER_BUILDING 5
#define SCENE_ST06_LIFT         6               /* from the stairs under the forest to the water prison */
#define SCENE_ST07_WALL_MEN     7               /* the fight with them */

/* gamew.level (GameGetGameLevel): other names for the same three */
#define GAME_LEVEL_EASY   ACTION_LEVEL_EASY
#define GAME_LEVEL_NORMAL ACTION_LEVEL_NORMAL
#define GAME_LEVEL_HARD   ACTION_LEVEL_HARD

/* gamew.control */
#define CONTROL_FLAT          0                 /* the flat and the tunnel, seen through Henry's eyes: the stick turns him */
#define CONTROL_ANOTHER_WORLD 1                 /* he goes where the stick points */

enum { GAME_MODE_PLAY, GAME_MODE_DEMO, GAME_MODE_PAUSE };       /* named after GameSetModePlay and its neighbors */

/* The "init_at" fields mark where each part begins: a part, and all after it up to work_end, is cleared when that starts: the program (cold, then
   warm), a game, a stage, a scene, a frame ("loop"). All parts but the first and the last hold the top of the stack memory of their time, which is
   given back at the next start. The four door fields behind work_end stay. */
typedef struct {
    int init_at_cold[1];                        /* 000 */
    int logo_displayed;                         /* 004 1: Konami's logo has been shown: the next time straight to the title */
    int init_at_warm[1];                        /* 008 */
    int game_init_executed;                     /* 00c 1: between GameInit and GameQuit */
    void *warm_memory_top;                      /* 010 */
    int load_stage_start;                       /* 014 LOAD_START_... */
    int continue_play;                          /* 018 1: started with "continue" */
    int game_overed;                            /* 01c 1: Henry has died, or the game was finished, since the program started */
    int risky_continue_count;                   /* 020 how often he has died and gone on: for GameHelpClumsyItemCheck */
    int level;                                  /* 024 ACTION_LEVEL_EASY, ..._NORMAL or ..._HARD: 1 to 3 (GameSetGameLevel) */
    int init_at_game[1];                        /* 028 */
    void *game_memory_top;                      /* 02c */
    int stage;                                  /* 030 GAME_STAGE_... */
    int scene;                                  /* 034 */
    int prev_scene;                             /* 038 */
    int prev_stage;                             /* 03c */
    int next_stage;                             /* 040 */
    int next_scene;                             /* 044 */
    int start_door;                             /* 048 the door by which he comes into the scene, or into the next; 0: by none */
    int world;                                  /* 04c 1: another world, 0: the flat or the tunnel; nobody reads it */
    int real_scene;                             /* 050 the map that a room of the flat shows now, or that of the tunnel (game_mapset.c); in other
                                                       stages an old value */
    sgMat4 current_camera_mtx;                  /* 060 */
    sgMat4 next_camera_mtx;                     /* 0a0 */
    sgMat4 game_camera_back;                    /* 0e0 the camera of the play, kept while a demo runs */
    float game_view_angle;                      /* 120 */
    float game_view_angle_back;                 /* 124 kept by GameSetModeDemo, read by nobody */
    sgVec4 map_offset;                          /* 130 where the scene lies: scene_offset_tbl */
    void *player;                               /* 140 the _PLAYER_WORK of the one who is played (PlayerSetType) */
    int control;                                /* 144 CONTROL_...: how the buttons move him */
    int player_pos;                             /* 148 not used */
    unsigned int next_flags;                    /* 14c not used */
    int gameover;                               /* 150 1: he has died, or the game is won: the stage ends */
    int gameover_ok;                            /* 154 1: it has ended */
    int game_complete;                          /* 158 1: won */
    int gauge;                                  /* 15c not used */
    int event_disable;                          /* 160 1: no new event starts (EventSetDisable) */
    int eileen_status;                          /* 164 EILEEN_STATUS_... */
    int cynthia_status;                         /* 168 CYNTHIA_STATUS_... */
    int pause_disable_contine;                  /* 16c 1: the next scene begins without the right to a pause. "contine" is theirs */
    unsigned int play_time;                     /* 170 frames in which game_in_action was set */
    unsigned int continue_count;                /* 174 */
    unsigned int killed_enemy;                  /* 178 */
    unsigned int held_ghost;                    /* 17c not used */
    int update_continue;                        /* 180 1: the place for a "continue" is to be here (GameSetContinue) */
    int continue_item;                          /* 184 1: GameHelpClumsyItemSet has been here */
    int now_peeping;                            /* 188 1: he looks through the front door's peephole or the hole in the wall */
    unsigned int pre_eil_timer;                 /* 18c these four: Eileen's room at the last look (ev_3ldk0_peep.c): the play time ... */
    unsigned int eil_interval;                  /* 190 ... how long it stays so, in frames ... */
    int pre_demo_index;                         /* 194 ... EilDemoIndex ... */
    unsigned int pre_demo_type;                 /* 198 ... EIL_DEMO_TYPE_... */
    unsigned int pre_door_timer;                /* 19c these three: the same for the front door's peephole (ev_3ldk0_peepdoor.c) */
    unsigned int door_interval;                 /* 1a0 */
    unsigned int pre_door_demo_no;              /* 1a4 PEEPDOOR_... */
    int init_at_stage[1];                       /* 1a8 */
    void *stage_memory_top;                     /* 1ac */
    int stage_data_save;                        /* 1b0 1: the tunnel has read the next stage's files already, they must stay */
    int init_at_scene[1];                       /* 1b4 */
    void *scene_memory_top;                     /* 1b8 */
    void *snap_texture_load_buffer;             /* 1bc not used; on the PC game_memory serves instead */
    int game_mode;                              /* 1c0 GAME_MODE_... */
    int shadow_density;                         /* 1c4 how dark the shadows are to be; below 0: as the scene's lights say. No effect on the PC */
    int door_move_disable;                      /* 1c8 1: no door opens, while an event runs */
    int fog_effect_off;                         /* 1cc 1: no glow around the lights in this scene (GameFilterLightFogDraw) */
    int init_at_loop[1];                        /* 1d0 */
    int game_in_action;                         /* 1d4 1: a scene or a demo runs in this frame: it counts as play time */
    int player_touch_door_no;                   /* 1d8 the door he stands at and looks at in this frame, or the way he has crossed; 0: none */
    int *passing_door;                          /* 1dc the door he goes through in this frame; 0: none */
    int work_end[1];                            /* 1e0 */
    int open_door_sn;                           /* 1e4 the scene and the door he came from: it is heard closing in the next scene. -1: none */
    int open_door_dn;                           /* 1e8 */
    int close_door_se_disable;                  /* 1ec 1: it is not heard */
    int close_door_se_reserve;                  /* 1f0 1: its sound comes from DoorSeCallCloseReserve */
} _GAME_WORK;                                   /* 0x200 bytes */
extern _GAME_WORK gamew;

/* gamew.load_stage_start: what GameStageStart begins with */
#define LOAD_START_NEW      0
#define LOAD_START_SAVED    1                   /* a saved game */
#define LOAD_START_CONTINUE 2                   /* "continue" in the title */

typedef struct { int b1_rot_n, f1_rot_n, f2_rot_n, f3_rot_n; } MzStageRotInfo;  /* how the floors of the water prison are turned */

void GameClearMzStageRotInfo(void);
MzStageRotInfo *GameGetMzStageRotInfo(void);
void GameSaveMzRotInfo(void *dst);
void GameLoadMzRotInfo(void *src);
void GameWorkInitCold(void);
void GameWorkInitWarm(void);
void GameWorkInitGame(void);
void GameWorkInitStage(void);
void GameWorkInitScene(void);
void GameSetModePlay(void);
void GameSetModeDemo(void);
void GameSetModePause(void);
void GameMain(void);
void GameExecPostdrawOt(void);
extern int pcDrawBeltRequest, pcAfterShadowRender;      /* see game.c */
extern unsigned char pcNoEffects;               /* 1 would leave out candle flames, blood and some other things (see game.c); nothing sets it */

/* ---------------------------------------------------------------- game_init.c, game_stage.c, game_3ldk.c, game_anotherworld.c */

void GameSystemColdInit(void);                  /* once, when the program starts */
void GameSystemWarmInit(void);                  /* the same, after GameSystemColdInit */
void GameInit(void);                            /* a game begins, or a saved one is about to be loaded: everything is cleared */
void GameQuit(void);                            /* a game ends: its objects and its memory are given back. The title follows */
void GameStageMain(void);

static __inline int GameStageIsAnotherWorld(int stage)
{
    if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) return 0;
    return 1;
}
void GameStageSetEndStep(void);                 /* the stage ends */
void Game3ldkMain(void);                        /* a frame of the flat and the tunnel */
extern float (*scene_offset_tbl[])[4];          /* game_anotherworld.c: where each scene lies, by stage; no row for scene 7 of the spiral */
void GameAnotherWorldMain(void);                /* a frame of any other stage */
enum { GAME_3LDK_TIME_DAYTIME, GAME_3LDK_TIME_EVENING, GAME_3LDK_TIME_NIGHT, GAME_3LDK_TIME_MAX };
int GameGet3LDKTime(void);                      /* the time of day in the flat */
#define PEEP_LEVEL_START    0
#define PEEP_LEVEL_WATER    1                   /* Henry has been in the water prison */
#define PEEP_LEVEL_BUILDING 2                   /* and in the building */
int ev_3ldk_get_peep_level(void);               /* PEEP_LEVEL_...: which chances count for what is behind the hole in the wall */

/* ---------------------------------------------------------------- stage_info.c */

int StageInfoGetStageGroup(void);               /* always 0 on the PC; message_load.c calls it, but does not use the answer */
int StageInfoSubjectivity(void);                /* 1: seen through Henry's eyes: his flat and the tunnel */
int StageInfoIsAfterPrologue(void);
int StageInfoIsLatterHalf(void);                /* 1: the second half of the game, in which the subway, the forest, the water prison and
                                                   the building are visited again */

/* ---------------------------------------------------------------- game_demo.c */

typedef struct {
    sgMat4 view_world;                          /* 00 */
    float view_angle;                           /* 40 */
    float focus_depth;                          /* 44 */
    float focus_range;                          /* 48 */
    float focus_intensity;                      /* 4c */
    short focus_type;                           /* 50 */
    short focus_level;                          /* 52 */
} DemoCamera;                                   /* 0x60 bytes */

/* A demo ("demo_id") is a film in the game's own graphics: animations for characters, camera and lights, read from the disc while it plays.
   A "half demo" moves only characters that are there already, while the game goes on. What else happens in each demo: game_demo.h. */
void DemoReset(void);
void DemoSet(int demo_id);                      /* the demo to play; then DemoMain every frame until it returns 1 */
int DemoMain(void);
int GetDemoID(void);
/* what GetDemoID gives, for the demos that the renderer or a filter treats in its own way. DEMO_DOOR_TEXT begins with DemoSet
   (ev_3ldk0_peepdoor.c), the others with the _EventDriver whose last number they are. One more, only on the Xbox: PEEPDOOR_EILEEN_RICHARD */
#define DEMO_SB01_CYNTHIA   2                   /* event 9: Henry and Cynthia in the first scene of the subway world */
#define DEMO_FR01_ARRIVAL   9                   /* event 90, the first of the forest world */
#define DEMO_MZ_FLOOR_RIGHT 15                  /* the valve turns a floor of the water prison to the right */
#define DEMO_MZ_FLOOR_LEFT  16
#define DEMO_IE24_ARRIVAL   19                  /* event 40, the first of the apartments world. Only the Xbox's renderer treats it apart */
#define DEMO_PROLOGUE_GHOST 47                  /* event 67, the end of the prologue: a ghost comes into the living room */
#define DEMO_DOOR_TEXT      50                  /* event 3, in the living room: Henry finds the text on the inside of the door */
#define DEMO_MZ33_GATE      67                  /* the gate on the water prison's tower opens, and the water runs down */
void DemoPlayFlagSet(int demo_play_flag);
int DemoPlayFlag(void);                         /* 1: a demo plays */
void DemoSetHalfDemo(int flag);
int DemoHalfDemo(void);                         /* a demo in which the player can still act */
void DemoSetOffsetFlag(int flag);               /* the demo plays in another place, and turned: 1: DemoSetOffset counts */
int DemoGetOffsetFlag(void);                    /* 1: DemoGetOffset counts */
void DemoSetOffset(sgQuatTrans offset);
sgQuatTrans DemoGetOffset(void);
int DemoGetAnotherOffsetFlag(void);             /* always 0: nothing sets it. 1 would use the next one instead of the map's offset */
void DemoGetAnotherOffset(float *offset);
void DemoSetLightUsePlayableLight(int flag);    /* 1: the lights and the fog of the game stay */
void DemoSetDontDrawBelt(int flag);
int DemoGetDontDrawBelt(void);
void DemoSetEndless(int flag);                  /* 1: the last frame stays */
void DemoSetSeamless(int flag);                 /* 1: no darkness at the end */
void DemoSetMessageAlpha(int alpha);
int DemoGetMessageAlpha(void);
void DemoSetMessageAlphaDefault(void);
void DemoSetSoundVolume(float vol);
float DemoGetSoundVolume(void);
void DemoSetMessageAlphaAndVolume(float near_, float far_, float *target_pos);  /* both grow weaker with the distance */
int DemoIsAbleToFadeIn(void);
int DemoIsAbleToFadeOut(float time);
void DemoSetFadeOutTime(float time);            /* seconds */
void DemoEndSignal(void);                       /* ends the demo as if the player had skipped it */
int DemoGetPageFlag(void);
void DemoSetPlayHighSpeed(int flag);
int DemoGetPlayHighSpeed(void);                 /* 1: twice as fast */
void DemoSetLightEffectPow(short flag);         /* how strongly lights glow; 0: they do not */
void DemoSetLoop(short demo_id);                /* the demo that follows without a gap, with the same characters; 0: none */
int DemoGetLoopGap(void);
void DemoSetJackCamera(int flag);               /* 1: the demo's camera is not used */
void DemoSetJackCameraParam(float matrix[4][4], float angle);
sfCharacter *DemoGetsfCharacter(int chara_id);  /* these two: 0: the demo has no such character. Not for a half demo: it would crash */
sfObj *DemoGetsfObj(int chara_id);
sfObj *DemoGetEventOBj(void);                   /* an empty object for the functions of game_demo.h */
int WasDemoCanceled(void);
int DemoWithoutBGM(void);
int DemoGetShadowPow(void);
void DemoCharacterAddHalfDemo(sfCharacter *chara, int chara_id);
struct sfSqtLight *DemoGetLight(int index);
int DemoGetNLight(void);
void DemoDestroy(void);
float DemoCameraViewAngle(void);                /* degrees */
void DemoCameraCurrentFrame(DemoCamera *camera_parameters);
float DemoGetCurrentTime(void);                 /* frames of 30 a second */
float DemoGetOldTime(void);
float DemoGetDemoLength(void);
void DemoDraw(void);
void DemoDrawAfter(void);

/* characters of the demos: chara_id, and the file of the model for an event's list of files. All of them: demo_chara_list in game_demo.c */
#define DEMO_CHARA_CHILD         303
#define DEMO_CHARA_KILLER_LAST   325            /* Walter in the last fight */
#define DEMO_CHARA_CYNTHIA_GHOST 326            /* that it is she is a guess after the file's name */
/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define DEMO_FILE_HENRY     FILE_HENHK
#define DEMO_FILE_CHILD     FILE_CHIK
#define DEMO_FILE_RICHARD   FILE_RICHK
#define DEMO_FILE_EILEEN    FILE_EINK           /* until Henry comes back from the building */
#define DEMO_FILE_EILEEN_2  FILE_EIHK           /* in the second half: with the marks of the curse on her skin */
#define DEMO_FILE_SUPER     FILE_JANK           /* the superintendent */

/* ---------------------------------------------------------------- game_gi_para.c: the items that lie in the scenes: model, texture, message, memo
   flag, size, and from how far they can be taken, the same for all (Cl cylinder, Cb box, Sp sphere) */

float GameGetItemParamClR(int item);
float GameGetItemParamClH(int item);
float GameGetItemParamCbW(int item);
float GameGetItemParamCbH(int item);
float GameGetItemParamCbD(int item);
float GameGetItemParamSpR(int item);
float GameGetItemParamSx(int item);
float GameGetItemParamSy(int item);
float GameGetItemParamSz(int item);
unsigned int GameGetItemParamModelId(int item);
unsigned int GameGetItemParamTexId(int item);
unsigned int *GameGetItemMsgCtrlDt(int item);   /* the message program that offers the item */
short GameGetItemParamMemoFlag(int item);

/* ---------------------------------------------------------------- game_gi_func.c */

void CalcDirvectorUnitXZ_Radian(float *dir, float rad);
void CalcDirvectorXZ_Radian(float *dir, float rad, float length);
void CalcDirvectorUnitXZ_V2V(float *dir, float *to_v, float *from_v);
float CalcRadianXZ_V2V(float *v0, float *v1);
float Calc2VectorsFormRadian(float *v0, float *v1);
void GetPlayerRotationToTargetXZ(float *trg, float *now_rot, float *trg_rot);

/* ---------------------------------------------------------------- game_misc.c */

void GameCameraMatrixSet(float vwm[4][4]);
void GameCameraViewAngleSet(float angle);
void GameCameraMatrixSetForce(float vwm[4][4]);
void GameShadowDensitySet(unsigned char density);
void GameShadowDensitySetDisable(void);
void GameGetSceneOffset(float *offset, int stage, int scene_no);
void GameSetNextScene(int scene);
void GameSetNextSceneDoor(int scene, int door_no);
void GameSetNextStage(int stage, int scene);
int GameSetNextStageSceneCheck(void);
void GamePlayEventConflictSolveAndExecute(void);
void GameGetMapOffset(float *ofs);
void GameSetGameOver(void);
void GameSetGameClear(void);
void GameSetPlayTime(unsigned int time);        /* in frames */
unsigned int GameGetPlayTime(void);
float GameGetPlayTimeSec(void);
float GameGetPlayTimeSecByFrame(unsigned int time);
void GameSetGameLevel(int lv);                  /* 1 to 3; anything else: 2 */
int GameGetGameLevel(void);
void GameSetContinueCountUp(void);
unsigned int GameGetContinueCount(void);
void GameSetContinueCount(unsigned int num);
void GameKilledEnemyCountUp(void);
unsigned int GameGetKilledEnemy(void);
void GameSetKilledEnemy(unsigned int num);
void GameSetContinue(void);
void GameUpdateContinueData(void);
void GameHelpClumsyItemGameStartCheck(void);
void GameHelpClumsyItemCheck(void);
void GameHelpClumsyItemSet(void);
void GamePrize3LDKItemSet(void);
void GameSpecialModeItemInit(void);
void GameSpecialModeItemSelect(void);

/* ---------------------------------------------------------------- an event of the game (sh4/game/event/event_driver.c; more in game_event.h) */

typedef struct {
    int evnum;                                  /* 00 its number in the tables of event flags (ev_flags.h); 0: it has none */
    int (*trgchk)(sfObj *);                     /* 04 may it begin? 0: no question of its own */
    int (*init)(sfObj *);                       /* 08 */
    int (*exec)(sfObj *);                       /* 0c every frame until it returns 1 */
    int (*draw)(sfObj *);                       /* 10 */
    int (*end)(sfObj *);                        /* 14 */
    unsigned int *file;                         /* 18 the files it needs, up to EVENT_FILE_END; 0: none */
    sfWork val[4];                              /* 1c what its functions work with; each event its own way */
} _EventDriver;                                 /* 0x2c bytes */

/* ---------------------------------------------------------------- game_get_item.c: which items lie in the scenes. An item of a scene's own table
   has a bit that says it was taken; an item put there while the game runs ("enforce") has a place among 32, and stays when the scene is left */

#define PUT_ITEM_STAGE_MAX 13
#define PUT_ITEM_SCENE_MAX 50
#define PUT_ITEM_SERIAL_MAX 64
typedef struct { unsigned char flag[PUT_ITEM_STAGE_MAX * PUT_ITEM_SCENE_MAX * PUT_ITEM_SERIAL_MAX / 8]; } _PutItemDisableData;   /* 0x1450 bytes */
typedef struct {
    char use;                                   /* 00 0: free, 1: lies there, 2: the same, from an enemy: GameGetItemReplaceLostItem collects it */
    char finisher;                              /* 01 1: the place where a sword of obedience can be pulled out of a ghost */
    short live;                                 /* 02 1 while it is in use */
    short no;                                   /* 04 always 0, nobody reads it */
    short stage;                                /* 06 */
    short scene;                                /* 08 */
    short type;                                 /* 0a GameObjType */
    sgVec4 p;                                   /* 10 */
    sgVec4 quat;                                /* 20 */
    int model_id;                               /* 30 */
    int tex_id;                                 /* 34 */
    int item_id;                                /* 38 */
    short level;                                /* 3c */
    _ObjHitData hitdt;                          /* 40 */
    int val[1];                                 /* 70 of a sword: the id of its ghost */
} _EnforceItemWork;                             /* 0x80 bytes */
#define ENFORCE_ITEM_MAX 32
typedef struct { _EnforceItemWork item_work[ENFORCE_ITEM_MAX]; } _EnforceItemData;     /* 0x1000 bytes */

/* an event that waits for the player at a place; items are such events (sh4/game/event/event_hit.c) */
typedef struct _EventHitWork {
    _EventDriver *evdriver;                     /* 00 */
    sfObj *obj;                                 /* 04 */
    struct _EventHitWork *prev;                 /* 08 */
    struct _EventHitWork *next;                 /* 0c */
    sgVec4 pos;                                 /* 10 */
    short setlevel;                             /* 20 LEVEL(...) of scene_obj_data.h */
    short item_id;                              /* 22 */
    short item_serial_no;                       /* 24 */
    sgVec4 item_quat;                           /* 30 */
    sfCharacter *item_character;                /* 40 */
    short is_enforce_item;                      /* 44 */
    _EnforceItemWork *enforce_item_work;        /* 48 */
} _EventHitWork;                                /* 0x50 bytes */

void GemaGetItemAllInit(void);                  /* "Gema" is the developers' */
void GameGetItemSetPutDisable(unsigned char *buff, int stage, int scene, int serial);   /* the item was taken */
void GameGetItemSetPutEnable(unsigned char *buff, int stage, int scene, int serial);
int GameGetItemCheckPutDisable(unsigned char *buff, int stage, int scene, int serial);  /* 1: it lies there, against the name */
void GameGetItemDiasableDataReset(void);        /* "Diasable" is the developers' */
void GameGetItemDiasableDataLoad(_PutItemDisableData *addr);
void GameGetItemDiasableDataSave(_PutItemDisableData *addr);
_PutItemDisableData *GameGetItemDiasableDataPtr(void);
unsigned char *GameGetItemDiasableDataFlagPtr(void);
void GameGetItemEnforceDataDelete(_EnforceItemWork *eitem);
int GameGetItemEnforceDataGetLive(_EnforceItemWork *eitem);
_EnforceItemData *GameGetItemEnforceDataPtr(void);
void GameGetItemEnforceDataReset(void);
void GameGetItemEnforceDataLoad(_EnforceItemData *addr);
void GameGetItemEnforceDataSave(_EnforceItemData *addr);
_EventHitWork *GameGetItemEnforceSetWithObjHit(float *p, float rot, int model_id, int tex_id, int item_id, _ObjHitData *hitdt);
_EventHitWork *GameGetItemEnforceSet(float *p, float rot, int model_id, int tex_id, int item_id);
void GameGetItemEnforceSetQuat(_EventHitWork *item, float *quat);
_EnforceItemWork *GameGetItemEnforceCheckNearPos(float *p, float range);
void GameGetItemEnforceSetSceneInit(void);
void GameGetItemEnforceSetLostItemFlag(_EventHitWork *item);
void GameGetItemReplaceLostItem(void);
void GameGetItemEnforceSetVal(_EnforceItemWork *enforce, int idx, int val);
int GameGetItemEnforceVal(_EnforceItemWork *enforce, int idx);
int FinisherGetEventEnforceSet(float *p, int id);
void FinisherGetEventMoveScene(int id, int old_scene, int new_scene, int move_flag, float *move);

/* ---------------------------------------------------------------- game_item.c */

/* Every kind of thing Henry can have. On the PS2 a GameItem takes one byte, on the PC four */
typedef enum GameItem {
    ITEM_EMPTY,
    ITEM_SMALL_BULLET,
    ITEM_LARGE_BULLET,
    ITEM_SILVER_BULLET,
    ITEM_HOLY_CANDLE,
    ITEM_FINISHER,
    ITEM_RED_CHRISM,
    ITEM_LOADS_PRAYER,
    ITEM_SAINT_MEDALLION,
    ITEM_HEALTH_DRINK,
    ITEM_AMPLE,
    ITEM_FIRST_AID_KIT,
    ITEM_HANDGUN = 0x10,                        /* the weapons: 0x10 to 0x35 */
    ITEM_REVOLVER, ITEM_IRON_PIPE, ITEM_CUTTER_KNIFE, ITEM_METAL_BAT, ITEM_DRIVER, ITEM_DRIVER_BROKEN, ITEM_SPOON, ITEM_SPOON_BROKEN,
    ITEM_MID_MASHY, ITEM_MID_MASHY_BROKEN, ITEM_MASHY_IRON, ITEM_MASHY_IRON_BROKEN, ITEM_MASHY, ITEM_MASHY_BROKEN, ITEM_SPADE_MASHY,
    ITEM_SPADE_MASHY_BROKEN, ITEM_MASHY_NIBLICK, ITEM_MASHY_NIBLICK_BROKEN, ITEM_PITCHER, ITEM_PITCHER_BROKEN, ITEM_NIBLICK,
    ITEM_NIBLICK_BROKEN, ITEM_PITCHING_WEDGE, ITEM_PITCHING_WEDGE_BROKEN, ITEM_SAND_WEDGE, ITEM_SAND_WEDGE_BROKEN, ITEM_PUTTER,
    ITEM_PUTTER_BROKEN, ITEM_WINE_BOTTLE, ITEM_WINE_BOTTLE_BROKEN, ITEM_SCOOP, ITEM_RUSTY_HATCHET, ITEM_PICK_OF_DESPAIR,
    ITEM_STUN_GUN, ITEM_SPRAY, ITEM_CLUB, ITEM_CHAIN_SAW,
    ITEM_KEY_OF_LIBERATION = 0x3c, ITEM_COIN_OF_LYNCHSTREETLINE, ITEM_CHOCOLATE_MILK, ITEM_SHOVEL_WITH_BLOOD_CHARACTER,
    ITEM_RUSTY_BLOODY_KEY, ITEM_RED_PAPER_1, ITEM_RED_PAPER_2, ITEM_RED_PAPER_3, ITEM_RED_PAPER_4, ITEM_RED_PAPER_5,
    ITEM_RED_PAPER_6, ITEM_TORN_RED_PAPER_1, ITEM_TORN_RED_PAPER_2, ITEM_TORN_RED_PAPER_MISS, ITEM_KEY_OF_SUPERINTENDANT,
    ITEM_KEY_ROCKER106, ITEM_CASSETTE_TAPE, ITEM_KEY_WITH_DOLL, ITEM_CHARM_OF_SUCCUBUS, ITEM_KEY_OF_SICKROOM, ITEM_RED_ENVELOPE,
    ITEM_SMALL_KEY, ITEM_CYNTHIAS_PASS, ITEM_OLD_DOLL, ITEM_MASTER_KEY_TO_APART, ITEM_ARMORIAL_MEDAL, ITEM_PICK_OF_HOPE,
    ITEM_NAVEL_STRING, ITEM_ALESSAS_SPEAR, ITEM_DIRTY_ENVELOPE, ITEM_TOY_KEY, ITEM_1SS_COIN_DIRTY, ITEM_1SS_COIN, ITEM_SB24_KEY,
    ITEM_HANDLE, ITEM_DOLLS_HEAD, ITEM_DOLLS_RIGHT_ARM, ITEM_DOLLS_LEFT_ARM, ITEM_DOLLS_RIGHT_LEG, ITEM_DOLLS_LEFT_LEG,
    ITEM_UNDERGROUND_KEY, ITEM_PRISONERS_SHIRT, ITEM_BILLIARD_BALL, ITEM_STUFFED_CAT, ITEM_VOLLEYBALL, ITEM_SMALL_CANDLE_PACKED,
    ITEM_SMALL_CANDLE, ITEM_GHOSTS_KEY, ITEM_DIRTY_STONE1, ITEM_DIRTY_STONE2, ITEM_DIRTY_STONE3, ITEM_DIRTY_STONE4,
    ITEM_DIRTY_STONE5, ITEM_CHANNELING_STONE1, ITEM_CHANNELING_STONE2, ITEM_CHANNELING_STONE3, ITEM_CHANNELING_STONE4,
    ITEM_CHANNELING_STONE5, ITEM_PLATE_OF_TEMPTATION, ITEM_PLATE_OF_ORIGIN, ITEM_PLATE_OF_SURVEILLANCE, ITEM_PLATE_OF_CHAOS,
    ITEM_ALBERT_SPORTS_KEY, ITEM_UNIFORM, ITEM_MZ_UPPER_KEY, ITEM_TRAILER_KEY,
    ITEM_HANDBAG = 0x80, ITEM_SUBMACHINEGUN, ITEM_BLACKJACK, ITEM_HORSEWHIP, ITEM_CHAIN,
    ITEM_FIRST_LETTER = 0x88, ITEM_SCRAP_OF_BOOK, ITEM_RED_DIARY_0408, ITEM_RED_DIARY_0404, ITEM_SCRAP_OF_BIBLE,
    ITEM_DIARY_OF_NEIGHBOUR, ITEM_SUPERINTENDANTS_MEMO, ITEM_SUPERINTENDANTS_DIARY, ITEM_RED_DIARY_0502, ITEM_RED_DIARY_0514,
    ITEM_RED_DIARY_0520, ITEM_SCRAP_OF_RED_DIARY, ITEM_SCRAP_OF_RED_DIARY_2, ITEM_MIKES_LOVELETTER, ITEM_RED_DIARY_0713,
    ITEM_RED_DIARY_0720, ITEM_HOLY_MOTHER_21_SACRAMENTS, ITEM_RED_BOOK, ITEM_PICTURE_BOOK, ITEM_RED_DIARY_0611, ITEM_RED_DIARY_0614,
    ITEM_RED_DIARY_SOMETIMEAGO, ITEM_RED_DIARY_0717, ITEM_RED_DIARY_0718, ITEM_RED_DIARY_0723, ITEM_RED_DIARY_0725,
    ITEM_RED_DIARY_0728, ITEM_RED_DIARY_0729, ITEM_RED_DIARY_0802, ITEM_RED_DIARY_0803, ITEM_RED_DIARY_0804, ITEM_RED_DIARY_0805,
    ITEM_RED_DIARY_0807, ITEM_SUPERINTENDANTS_DIARY_COUT, ITEM_JOSEPHS_LETTER, ITEM_JOSEPHS_REPORT, ITEM_NURSE_MEMO,
    ITEM_CHILD_LETTER, ITEM_BLOODY_SHIRT, ITEM_BARTENDERS_MEMO, ITEM_BARTENDERS_MEMO2, ITEM_MEMOIRS, ITEM_JASPERS_MEMO,
    ITEM_BURNED_OUT_MEMO, ITEM_DOLLS_TEXT, ITEM_EXPLORERS_MEMO, ITEM_SENTINELS_DIARY, ITEM_PLATE_ABOUT_WATERWHEEL,
    ITEM_PRISONERS_DIARY, ITEM_REPORT_1F, ITEM_REPORT_2F, ITEM_PASSWORD_MEMO,
    ITEM_BRICK = 0xe4, ITEM_KILLER_PIPE, ITEM_KILLER_GUN1, ITEM_KILLER_GUN2, ITEM_KIND_MAX
} GameItem;

/* In the functions below num is a place in the menu, 0 to 9; in GameItemBox... one of the box, the chest in Henry's flat, 0 to 135 */
typedef struct {
    float durability;                           /* 0 */
    unsigned short num;                         /* 4 how many; of a gun: how many bullets are in it */
    unsigned char kind;                         /* 6 GameItem; 0: the place is empty */
    char work;                                  /* 7 a medallion: it is worn */
} ItemSlot;
enum { ITEM_ATTR_UNKNOWN, ITEM_ATTR_WEAPON, ITEM_ATTR_EIL_WEAPON, ITEM_ATTR_JOREI, ITEM_ATTR_RECOVERY, ITEM_ATTR_KEY, ITEM_ATTR_MEMO };
/* what GameItemGetAttr gives; "jorei": driving out spirits */
enum { ITEM_RESULT_NONE, ITEM_RESULT_USE, ITEM_RESULT_KEY, ITEM_RESULT_ATTACK, ITEM_RESULT_WEAPONCHG, ITEM_RESULT_EILEENS_WEAPON };
/* what GameItemUseItem gives */
#define ITEM_POSSESSION_MAX 10
#define ITEM_BOX_MAX 136
#define ITEM_FLAG_MAX 136
typedef struct GameItemData {
    ItemSlot possession[ITEM_POSSESSION_MAX];   /* 000 what Henry carries, without gaps */
    ItemSlot box[ITEM_BOX_MAX];                 /* 050 */
    unsigned short box_max;                     /* 490 places in use */
    unsigned char handgun_ammo;                 /* 492 GameItem: the kind of bullets in the pistol */
    unsigned char weapon_kind;                  /* 493 not used */
    char is_saint_medallion_equiped;            /* 494 */
    char pad[3];
    unsigned char flag_tbl[ITEM_FLAG_MAX];      /* 498 1: this kind has been found once */
} GameItemData;                                 /* 0x520 bytes */
extern GameItemData game_item;
int GameItemSearchTidyIndex(GameItem kind);          /* its place in the order of the items */
int GameItemGetDefaultNum(GameItem kind);       /* how many come in one find; of a gun: how many bullets it holds */
int GameItemIsWeapon(GameItem kind);                 /* weapons and bullets */
int GameItemIsConsume(GameItem kind);
int GameItemIsKey(GameItem kind);
int GameItemIsMemo(GameItem kind);
int GameItemIsEileensWeapon(GameItem kind);
int GameItemGetAttr(GameItem kind);
void GameItemInit(void);
int GameItemCheckPossessionFull(void);
int GameItemCheckBoxFull(GameItem kind, int add_num);
int GameItemSearchItem(GameItem kind);
int GameItemGetIndex(GameItem kind);                 /* where the item would go in the menu; -1: no room */
int GameItemGet(GameItem kind);                      /* 0: Henry has it, 1: no room */
int GameItemPossessionNumberAll(void);
GameItem GameItemPossessionKind(int num);
int GameItemPossessionNumber(int num);
int GameItemPossessionNumberSum(GameItem kind);
float GameItemGetRecoveryValue(GameItem kind);
float GameItemDurability(GameItem kind);
float GameItemDurabilityByNum(int num);
/* one use: a hit, for the medallion a frame against one spot of the curse. Returns what is left; 1 if a weapon has just broken */
float GameItemDecreaseDurability(GameItem kind);
int GameItemWeaponEquip(int num);
void GameItemWeaponUnequip(void);               /* empty, in the prototype too */
int GameItemSaintMedallionEquip(int num);
void GameItemSaintMedallionUnequip(void);
int GameItemIsEquipSaintMedallion(void);
int GameItemGetEquipedSaintMedallionNumber(void);               /* -1: none */
int GameItemErase(int num);                     /* takes one away; 1: it was the last */
int GameItemRob(int num);                       /* the same */
int GameItemUseItem(int num);
GameItem GameItemHandgunAmmoKind(void);
/* the pistol gets the bullets of a place, which gets the old ones. 1: impossible; so with the two Reload functions */
int GameItemEquipHandgunAmmo(int num);
int GameItemIsReloadable(GameItem gun_kind, GameItem bullet);   /* 1: this gun can take more of these bullets */
int GameItemReloadHandgunAmmo(int num);         /* num -1 would be: any fitting bullets; never given in the game */
int GameItemReloadRevolverAmmo(int num);
int GameItemIsAmmoEmpty(GameItem kind);
int GameItemExchangeWithBox(int p_num, int b_num);              /* these three: 1: no room. This one is only called by the next two */
int GameItemBoxToPossession(int box_num);
int GameItemPossessionToBox(int poss_num);
float GameItemBoxDurabilityByNum(int num);
int GameItemBoxToPossessionIndex(GameItem kind);                /* the place in the menu it would get; -1: no room */
/* Would the bullets fit into the box without a new place? It often says no wrongly; the caller makes no use of it */
int GameItemBoxIsAbleToMerge(int menu_id);
void GameItemBoxTidy(void);
int GameItemBoxNumberAll(void);
int GameItemBoxKind(int num);
int GameItemBoxNumber(int num);
int GameItemBoxNumberSum(GameItem kind);
int GameItemHaveARecoveryItem(void);            /* in the menu or the box */
void GameItemGetFlagOn(GameItem kind);
int GameItemFlagGet(GameItem kind);

/* ---------------------------------------------------------------- game_water.c: the water prison ("MZ"): three round floors, each with eight cells,
   a round corridor outside them (scenes 1, 11, 21) and a room in the middle (3, 13, 23), and a cellar. The upper two floors can be turned; light
   falls and water runs from floor to floor where holes and pipes lie above each other. */

enum { MZ_FLOOR_B1 = 1, MZ_FLOOR_1F, MZ_FLOOR_2F, MZ_FLOOR_3F };
int GameWaterPrisonSceneToFloor(int scene);
int GameWaterPosToDoor(int floor, int pos_no);  /* pos_no: 0 to 7, the place on the round, whichever cell is there now */
int GameWaterDoorToPos(int door_index);
int GameWaterPosToScene(int floor, int pos_no);
int GameWaterSceneToPos(int floor, int scene_no);               /* -1: not on the round */
int GameWaterSceneToDoor(int scene);
int GameWaterIsWaterTurbineOk(void);            /* the light works */
int GameWaterIsBright(int scene_no);
int GameWaterIsHole(int scene);                 /* the cell has a hole in its floor */
int GameWaterIsRotScene(int scene);             /* the cell is on a floor that turns */
int GameWaterGetDefaultRotScene(int floor, int pos_no);         /* the cell that was there at first */
int GameWaterIsExistPipe(int floor, int pos_no);
int GameWaterIsBrokenPipe(int floor, int pos_no);
int GameWaterIsWaterFlow(int floor, int pos_no);
int GameWaterIsWaterLeakage(int floor, int pos_no);
void GameWaterGetPipePos(float *dst, int pipe_no);
int GameWaterGetFloorRot(int floor);
void GameWaterRotateFloor(int floor, int dir);
int GameWaterGetNextSceneToRoom(int door_index);
int GameWaterIsLocked(int scene);
int GameWaterGetNextSceneUnderHole(int scene);
int GameWaterIsFloorWet(int scene);
void GameWaterPeepingFlagOn(void);              /* the player looks through a peephole */
void GameWaterPeepingFlagOff(void);
int GameWaterIsPeeping(void);
extern int mz33_set_continue;                   /* set by an event. 1: entering scene 43 saves the place for a "continue" */

/* ---------------------------------------------------------------- playing_info.c, game_result.c: how the game is played and how well. All of it is
   a remainder that nothing reads: the PC's options live in misc_option.c, the numbers of the page at the end in misc_result.c */

typedef struct GameResult {
    int item_get;                               /* 00 */
    int hidden_item_get;                        /* 04 */
    int save_count;                             /* 08 */
    int kill_by_shot;                           /* 0c */
    int kill_by_fight;                          /* 10 */
    int kill_by_exorcise;                       /* 14 */
    float time;                                 /* 18 */
    float walk_distance;                        /* 1c */
    float run_distance;                         /* 20 */
    float damage_total;                         /* 24 */
} GameResult;                                   /* 0x28 bytes */
typedef enum { ACTION_LEVEL_BEGINNER, ACTION_LEVEL_EASY, ACTION_LEVEL_NORMAL, ACTION_LEVEL_HARD, ACTION_LEVEL_MANIA } PlayingInfoActionLevelM;
typedef enum { RIDDLE_LEVEL_BEGINNER, RIDDLE_LEVEL_EASY, RIDDLE_LEVEL_NORMAL, RIDDLE_LEVEL_HARD } PlayingInfoRiddleLevelM;
typedef enum {
    LANGUAGE_JAPANESE, LANGUAGE_ENGLISH, LANGUAGE_FRENCH, LANGUAGE_GERMAN, LANGUAGE_ITALIAN, LANGUAGE_SPANISH
} PlayingInfoLanguageM;
typedef enum { VIBRATION_OFF, VIBRATION_SOFT, VIBRATION_NORMAL, VIBRATION_HARD } PlayingInfoVibrationM;
typedef enum { AUTO_LOAD_OFF, AUTO_LOAD_ON } PlayingInfoAutoLoadM;
typedef enum { SOUND_STEREO_SPEAKER, SOUND_STEREO_HEADPHONE, SOUND_MONAURAL } PlayingInfoSoundM;
typedef enum { BLOOD_COLOR_NORMAL, BLOOD_COLOR_GREEN, BLOOD_COLOR_VIOLET, BLOOD_COLOR_BLACK } PlayingInfoBloodColorM;
typedef enum { VIEW_CONTROL_NORMAL, VIEW_CONTROL_REVERSE_HORIZON, VIEW_CONTROL_REVERSE_VERTICAL, VIEW_CONTROL_REVERSE_ALL } PlayingInfoViewControlM;
typedef enum { MAP_ZOOM_IN, MAP_ZOOM_OUT } PlayingInfoMapZoomM;
typedef enum { SUBTITLES_OFF, SUBTITLES_ON } PlayingInfoSubtitlesM;
typedef enum { NOISE_EFFECT_OFF, NOISE_EFFECT_ON } PlayingInfoNoiseEffectM;
typedef struct {
    unsigned char action_level;                 /* 00 */
    unsigned char riddle_level;                 /* 01 */
    unsigned char clear_kind;                   /* 02 */
    unsigned char clear_number;                 /* 03 */
    unsigned char clear_a_level;                /* 04 */
    unsigned char clear_r_level;                /* 05 */
    unsigned char last_game_score;              /* 06 */
    float total_time;                           /* 08 */
    GameResult result;                          /* 0c */
    unsigned char language;                     /* 34 */
    unsigned char brightness_level;             /* 35 */
    char screen_position_x;                     /* 36 */
    char screen_position_y;                     /* 37 */
    unsigned char vibration;                    /* 38 */
    unsigned char auto_load;                    /* 39 */
    unsigned char sound;                        /* 3a */
    unsigned char bgm_volume;                   /* 3b 0 to 15 */
    unsigned char se_volume;                    /* 3c */
    unsigned char blood_color;                  /* 3d */
    unsigned char view_control;                 /* 3e */
    unsigned char map_zoom;                     /* 3f */
    unsigned char bullet_adjust;                /* 40 */
    unsigned char subtitles;                    /* 41 */
    unsigned char noise_effect;                 /* 42 */
} PlayingInfo;                                  /* 0x44 bytes */
void PlayingInfoInit(void);                     /* when the program starts */
void PlayingInfoReset(void);                    /* a new game: clears the results only */
void GameResultSetDataAddress(GameResult *adr);

/* ---------------------------------------------------------------- game_pad.c */

/* The keys of the game: the developers' numbers and names; the last three are the PC's. Which button a key has: misc_keyconf.c */
enum {
    KEY_ACTION, KEY_CANCEL, KEY_MAP, KEY_PAUSE, KEY_ITEMINFO, KEY_ITEM_L, KEY_ITEM_R, KEY_PARALLEL_L, KEY_PARALLEL_R, KEY_SEARCHVIEW,
    KEY_FIGHTING_POSE, KEY_USEITEM, KEY_AVOIDANCE, KEY_DEMOSKIP, KEY_EVENT_TRG, KEY_3LDK_CAM_RESET, PC_KEY_RUN, PC_KEY_ENTER,
    PC_KEY_MEMO                                 /* opens and closes the scrapbook */
};
/* key: KEY_... port_no: 0 */
int GamePadVibDataSet(void *src);               /* plays vibration data (VibFile, game_pad.c); only the options do. Returns 1 */
/* the ten usual vibrations; 0 to 7 with the large motor, the last two with the small one */
#define PAD_VIB_HURT            0               /* Henry is hit, held or hurt by the curse, or falls */
#define PAD_VIB_STRONG_ATTACK   1
#define PAD_VIB_ATTACK          2
#define PAD_VIB_SHOT            3
#define PAD_VIB_FINISH_START    4               /* the finishing attack begins */
#define PAD_VIB_CHAINSAW        5               /* it runs */
#define PAD_VIB_CHAINSAW_ATTACK 6               /* at full power */
#define PAD_VIB_CURSE           7               /* near a ghost or a haunted place: its strength follows the damage */
#define PAD_VIB_FINISH          8               /* the finishing attack has hit */
#define PAD_VIB_TOUCH           9               /* the weapon touches a wall or an enemy */
int GamePadVibKindSet(int kind);                /* 1: it begins; 0: the same motor plays one as important or more, which can be the same one */
void GamePadVibeDrive(void);                    /* each frame */
void GamePadInit(void);
unsigned int GamePadGetWork(int key);           /* the buttons of a key of the game */
void GamePadKeyValueForceSet(int key);          /* the game itself presses a key or moves the stick: for the next frame, instead of the player */
void GamePadAnalogRValueForceSet(float x, float y);
void GamePadForceValueUpdate(void);
void GamePadForceValueClear(void);
int GamePadChk(int port_no, int key);
int GamePadChkTrg(int port_no, int key);
int GamePadChkRep(int port_no, int key);
int GamePadChkTrgForMenu(int port_no, int key);
unsigned int GamePadGetRepForMenu(int port_no);
float GamePadGetAnalogLX(int port_no);
float GamePadGetAnalogLY(int port_no);
float GamePadGetAnalogRX(int port_no);
float GamePadGetAnalogRY(int port_no);
void GamePadSet(int key, unsigned int val);     /* gives a key its button, from the layout in misc_keyconf.c. What the player chooses is
                                                   read by pcPadReadConfig */

/* ---------------------------------------------------------------- game_fileread.c, game_overlay.c */

void GameFileLoadStage(int stage);
void pcGameFilePreloadStage(int stage);         /* PC only: makes the Direct3D textures and buffers of these files (src/pc/preload.c) */
void GameFileLoadScene(int stage, int scene);
void pcGameFilePreloadScene(int stage, int scene);
void GameFileReadAhead(sfObj *obj);
void GameFileFreeStage(void);                   /* these two are empty, in the prototype too */
void GameFileFreeScene(void);
int GameOverlaySetStage(int stage);             /* the stage's part of the program; the PC loads none: these two always return 1 */
int GameOverlayWait(void);

/* scene_file/*.c: which files a stage needs (the first list) and each of its scenes; FILE_LIST_END ends a list. _l: for the second half of the
   game */
#define FILE_LIST_END 0x0fffffff
extern int *scene_files_bd[], *scene_files_cm[], *scene_files_fr[], *scene_files_gt[], *scene_files_hs[], *scene_files_ie[], *scene_files_ls[],
    *scene_files_mz[], *scene_files_rl[], *scene_files_sb[], *scene_files_st[];
extern int *scene_files_bd_l[], *scene_files_fr_l[], *scene_files_mz_l[], *scene_files_rl_l[], *scene_files_sb_l[];

/* ---------------------------------------------------------------- game_pause.c */

void GamePauseForceItemInfoSet(int menu_id);
void GamePauseCancel(void);
int GamePauseSet(void);                         /* 1: a pause begins, or a map was asked for where there is none. Nobody asks for the result */
void GamePauseEnable(void);
void GamePauseDisable(void);
int GamePauseIsPausing(void);
int GamePauseShiftNextLoop(void);
int GamePauseEnter(void);
int GamePauseSetExecuteFunc(void (*func)(void));
int GamePauseExit(void);
void GamePauseMain(void);
extern int pcTitleRequest;                      /* PC_TITLE_...: back to the title, asked for in the pause. WinMain (src/pc/main.c) does it */
#define PC_TITLE_NONE 0
#define PC_TITLE_ASKED 1
#define PC_TITLE_FADE 2                         /* the picture gets dark */
#define PC_TITLE_NOW 3
#define PC_PAUSE_MAP 1                          /* what the player chose: the map ... */
#define PC_PAUSE_MEMO 2                         /* ... or the memos */
int pcPauseMapMode(void);                       /* PC_PAUSE_MAP or PC_PAUSE_MEMO; 0 before the first choice */
int pcPauseMapDirect(void);
int GamePauseSeFlag(void);
int GamePauseSeFlag2(void);

/* ---------------------------------------------------------------- game_common.c: the steps that all stages share: the scene's map, its beginning, its
   frames, its end */

void GameCommonMapDraw(void);
void GameCommonMapDrawSortPart(void);
int GameCommonMapDrawStatus(void);
extern void *game_memory;                       /* PC only: 2 MB from Windows for pictures of memos and options (game_common.c) */
void GameCommonMapDrawOn(void);
void GameCommonMapDrawOff(void);
void GameCommonSetModelData(void *model_data);
void GameCommonStageInit(void);
void GameCommonSceneInit(void);
void GameCommonSceneSet(void);
void GameCommonSceneMain(void);
void GameCommonSceneEnd(void);
void GameCommonStageEnd(void);
void GameCommonSetAdditionalBG(sgEMModel *add_model);           /* a second map in the same scene */

/* ---------------------------------------------------------------- the stages' own functions (game_subway.c, game_forest.c ...), called by
   game_common.c through its tables */

void GameSubwayInit(void);
int GameSubwaySceneInit(void);                 /* gives CynthiaFollowingInit's result back on one way out, nothing on the others: see there */
void GameSubwaySceneExec(void);
void GameSubwaySceneEnd(void);
void GameForestSceneInit(void);
void GameForestSceneExec(void);
void GameWaterInit(void);
void GameWaterSceneInit(void);
void GameWaterMain(void);
void GamebuildingStageInit(void);
void GamebuildingSceneInit(void);
void GamebuildingSceneMain(void);
void GameHomeInit(void);
void GameHomeSceneInit(void);
void GameHomeMain(void);
void GameHomeEnd(void);
extern int hs01_set_continue;                   /* 1: entering scene 4 saves the place for a "continue" */
void GameHospitalStageInit(void);
void GameHospitalStageSceneInit(void);
void GamePasthomeSceneInit(void);
void GamePasthomeExec(void);
void GamePasthomeEnd(void);
void GameLaststageSceneInit(void);
void GameTunnelSceneInit(void);
void GameTunnelExec(void);
void GameTunnelSceneEnd(void);
void GameSpiralSceneInit(void);
void GameSpiralMain(void);

/* ---------------------------------------------------------------- game_mapset.c: which files make up each scene's map */

typedef struct {                                /* a scene's files, for sfFileArcGetAddress; 0: none */
    int model;                                  /* 00 */
    int global;                                 /* 04 textures shared with other scenes */
    int semitrans;                              /* 08 half-transparent textures; no map has any */
    int collision;                              /* 0c */
    int emtex;                                  /* 10 the scene's own textures */
    int mode;                                   /* 14 nobody reads it */
    int file;                                   /* 18 the file to load: it holds all but the shared textures */
} GAME_MAPDATA;
/* gamew.real_scene: the maps of the flat. A room has one for each state it can be in, from the event on that is named here (cross_tbl_rl00 and its
   neighbors in game_mapset.c); in the tunnel it is the scene, but for GT_MAP_FIRST_TIME */
#define RL_MAP_LIVING_PROLOGUE     26
#define RL_MAP_LIVING_DAYTIME      1            /* the prologue is over */
#define RL_MAP_LIVING_STRAIGHT     8            /* a piece of furniture has been put straight */
#define RL_MAP_LIVING_EVENING      15           /* the first visit to the water prison is over */
#define RL_MAP_LIVING_NIGHT        20           /* the second half of the game */
#define RL_MAP_LIVING_NOISE        22           /* the radio only makes noise */
#define RL_MAP_LIVING_DOOR_OPEN    29           /* the front door is open */
#define RL_MAP_LIVING_ENDING       24           /* the endings 2 and 4 */
#define RL_MAP_BEDROOM_PROLOGUE    30
#define RL_MAP_BEDROOM_DAYTIME     2
#define RL_MAP_BEDROOM_EVENING     9
#define RL_MAP_BEDROOM_NIGHT       16
#define RL_MAP_BATHROOM            3            /* no hole in its wall yet */
#define RL_MAP_BATHROOM_TO_SUBWAY  10           /* these five: the hole leads to a new stage */
#define RL_MAP_BATHROOM_TO_FOREST  17
#define RL_MAP_BATHROOM_TO_WATER   21
#define RL_MAP_BATHROOM_TO_BUILDING 23
#define RL_MAP_BATHROOM_TO_HOME    25
#define RL_MAP_BATHROOM_NIGHT      27
#define RL_MAP_STORE_ROOM          18
#define RL_MAP_STORE_ROOM_PLATES   4            /* the first demo of the apartments is over: the wall with the plates can appear (rl03_wall.c) */
#define RL_MAP_STORE_ROOM_LAST     11           /* event 49 of the past home is over */
#define RL_MAP_HIDDEN_ROOM         5            /* with Walter's body */
#define RL_MAP_HIDDEN_ROOM_EMPTY   12           /* it is gone */
#define RL_MAP_EILEENS_DAYTIME     6            /* her room, as the hole in the wall shows it */
#define RL_MAP_EILEENS_EVENING     13
#define RL_MAP_EILEENS_NIGHT       19
#define RL_MAP_HALLWAY             7
#define RL_MAP_HALLWAY_NIGHT       14
#define GT_MAP_FIRST_TIME          12           /* the tunnel, the only time that the player crawls through it himself */
GAME_MAPDATA *GameMapsetGetTable(void);
int GameMapsetGet3ldkScene(int scene);          /* the map a scene of the flat shows now */
int GameMapsetGetFileID(void);

/* ---------------------------------------------------------------- mapdata/game_multimap.c, multimap_all.c: maps drawn in addition to the scene's own */

enum { MULTIMAP_IF_FLAG, MULTIMAP_ALWAYS, MULTIMAP_END = 3 };
#define MULTIMAP_FLAG_SET     0                 /* flagmode: drawn while the event flag is set ... */
#define MULTIMAP_FLAG_NOT_SET 1                 /* ... or while it is not */
typedef struct {
    int stage;                                  /* 00 */
    int scene;                                  /* 04 */
    unsigned int flag;                          /* 08 an event flag */
    short mode;                                 /* 0c MULTIMAP_...: is it loaded even when the flag is not right? */
    short flagmode;                             /* 0e MULTIMAP_FLAG_... */
    GAME_MAPDATA idtable;                       /* 10 */
} MULTIMAP_TABLE;                               /* 0x2c bytes */
extern MULTIMAP_TABLE game_multimap_tbl[11];
void GameMultimapSet(void);
void GameMultimapLoad(void);

/* ---------------------------------------------------------------- game_dataset.c: a scene's lights, fog and paths */

void GameDataSetSceneLightData(void);
void GameDataLightHitDestructor(void);
void GameDataSetLightData(void *adr);
void GameDataSetFogData(void);
void GameDataSetPathData(void);
void GameGuiDispOn(void);
void GameGuiDispOff(void);

/* ---------------------------------------------------------------- game_scenelink.c: the doors of a scene. A door is a row of numbers (SceneDoor in
   scene_doors.h); only these functions know them. */

enum { DOOR_TYPE_NONE, DOOR_TYPE_DOOR, DOOR_TYPE_NEXT, DOOR_TYPE_MAX };     /* DOOR: must be opened, NEXT: just a way on */
int GameSceneLinkNDoors(int scene_no);
int *GameSceneLinkGetDoor(int scene_no, int door_no);
int *GameSceneLinkGetDoorByIndex(int scene_no, int door_idx);
int GameSceneLinkDoorNo(int *door_);
int GameSceneLinkDoorType(int *door_);
void GameSceneLinkDoorStartPosition(int *door_, float *pos);
float GameSceneLinkDoorStartRotationAngleY(int *door_);
int GameSceneLinkDoorPlayerCheck(int *door_);
typedef enum {                                  /* "koshi": a lattice */
    DOOR_MAT_NONE, DOOR_MAT_STEEL, DOOR_MAT_WOOD, DOOR_MAT_ELEVATOR, DOOR_MAT_KOSHI, DOOR_MAT_LARGE, DOOR_MAT_TRAIN, DOOR_MAT_MAX
} DOOR_MAT;
int GameSceneLinkDoorMaterial(int *door_);
int GameSceneLinkDoorNextSceneNo(int *door_);
typedef struct { char door_num[22]; } Hs32RoomData;
extern Hs32RoomData hs32_roomdata;              /* door_num[n]: the room, 10 to 31, behind the n-th door of the hospital's scene 32 */
int GameSceneLinkhs32DoorAssignedScene(void);
int GameSceneLinkhs32DoorReplaceScene(void);
void GameSceneLinkhs32DoorCopySaveArea(void *pDst);
void GameSceneLinkhs32DoorCopyLoadArea(void *pSrc);
int GameSceneLinkMoveExecute(int *door_);        /* the scene behind the door; 0: he cannot, or the door's own function has done the rest */

/* ---------------------------------------------------------------- game_peep.c: the view through one of the two holes of Henry's flat */

#define PEEP_DOOR 0                             /* the peephole of the front door, with a lens */
#define PEEP_WALL 1                             /* the hole in the wall to Eileen's room */
#define PEEP_TEX_DOOR FILE_DOORSCOPE            /* files: the edges of the holes */
#define PEEP_TEX_WALL FILE_PEEPHOLE
void GamePeep(int which_peep);                  /* draws it over the frame. which_peep: PEEP_DOOR, PEEP_WALL */
void GamePeepInit(void);                        /* empty on the PC */
void GamePeepShakeUp(void);                     /* the peephole shakes and jumps; it comes to rest by itself */
void GamePeepShakeDown(void);
void GamePeepShakeBig(void);
void GamePeepShakeSmall(void);

/* ---------------------------------------------------------------- game_gui.c: what lies over the 3D picture: the menu of the items, the bar of life,
   the pointer; the belts: the letterbox bars of a demo; the access mark: the sign that something in the flat can be used */

void GameGuiInitBelt(void);
void GameGuiSetTopBeltColor(u32 col);           /* belts: the letterbox bars, black, above and below the picture */
void GameGuiSetBtmBeltColor(u32 col);
void GameGuiBeltDispOn(void);
void GameGuiBeltDispOff(void);
void GameGuiInit(void);
void GameGuiAccessMarkInit(void);
void GameGuiAccessMarkOn(void);
void GameGuiAccessMarkOff(void);
void GameGuiAccessMarkDisp(void);               /* show the mark in this frame */
void GameGuiAccessMarkDraw(void);
void GameGuiExec(void);
void GameGuiDraw(void);
void GameGuiDrawBelt(void);
void Peep3ldkInit(void);
void Peep3ldkExec(void);                        /* empty on the PC */
void GameMultimapDraw(void);

/* ---------------------------------------------------------------- access_data/doorfunc: what happens at certain doors. sn: scene, dn: door */

typedef enum {
    DOOR_SE_KIND_OPEN, DOOR_SE_KIND_CLOSE, DOOR_SE_KIND_BROKEN, DOOR_SE_KIND_KEY_UNLOCK, DOOR_SE_KIND_KEY_LOCK, DOOR_SE_KIND_MAX
} DOOR_SE_KIND;
void DoorSeCallOpen(int sn, int dn);
void DoorSeCallClose(int sn, int dn);
void DoorSeCallBroken(int sn, int dn);
void DoorSeCallKeyUnLock(int sn, int dn);
void DoorSeCallKeyLock(int sn, int dn);
void DoorSeCallCloseDisable(void);
void DoorSeCallCloseReserve(DOOR_MAT mat);
void DoorSeCallOpenInstantly(DOOR_MAT mat);

typedef enum {
    LDOOR_UNLOCK_ONESIDE_TOUCH,                 /* event flag, scene from which it opens, message when it opens, message from the other side */
    LDOOR_UNLOCK_ITEM_USE,                      /* flag, scene, message without the key, message from the other side, message with it, item */
    LDOOR_UNLOCK_ITEM_USE_NOT_ERASE,            /* the same; the item is kept */
    LDOOR_BROKEN,                               /* message */
    LDOOR_HARD_CLOSE,                           /* message */
    LDOOR_CONDITION,                            /* up to three pairs: flag, what it must be (0 or 1); flag 0: none */
    LDOOR_LOCK_MESSAGE                          /* flag that opens it, message */
} LDOOR_TYPE;
typedef struct {                                /* a door that does not simply open */
    int door;                                   /* 00 the door's number; -1 ends a table */
    LDOOR_TYPE type;                            /* 04 one byte on the PS2 */
    sfWork v0, v1, v2, v3, v4, v5;              /* 08 what the type needs, in the order given above */
} LockDoor;                                     /* 0x20 bytes */
extern LockDoor bd_stg_ld[44], fr_stg_ld[14], hs_stg_ld[6], ie_stg_ld[37], mz_stg_ld[10], sb_stg_ld[53], cm_stg_ld[29];
int LockDoorCheckThrough(int door_no);          /* always 1 on the PC */
/* 1: the door is open; -1: it is not, or has only just been unlocked. A message says so, but not with LDOOR_CONDITION. door_no -1: the door touched */
int LockDoorCheckThroughAndWakeUpEvent(int door_no);
int LockDoorUnlockOnesideTouch(LockDoor *ldoor, int scene_no);
int LockDoorDataMain(void);                     /* always 1 */

/* The functions asked before the player goes through certain doors (see game_scenelink.c). 1: go on, -1: no, or the function does the rest */
int ElvDoorCheckBD(int scene_no, int next_scene_no);
int DoorPassClockDoor(void);
int DoorFuncFr20Door19(void);
int DoorCheckAtIe24Door21(void);
int DoorCheckAtIe24Door20(int scene_no);
int DoorCheckAtMz(int scene_no, int next_scene_no);             /* always -1: it sets the next scene itself, if the door is not locked */
int DoorCheckAtMz34(int scene_no, int next_scene_no);
int DoorCheckAtRL00Door01(void);
int DoorCheckAtRL00Door02(int scene_no);
int DoorCheckAtRL00Door03(int scene_no);
int DoorCheckAtRL00Door04(void);
int DoorCheckAtSb22Door35(void);
int DoorCheckAtSb10Door31(int scene_no);
int DoorCheckAtSb11Door33(int scene_no);
extern _EventDriver mz31_ladder_up;
extern _EventDriver mz31_ladder_down;
extern _EventDriver mz31_ladder_updown;
extern _EventDriver mz40_ladder_up;
extern _EventDriver mz40_ladder_down;
int LadderCheckFunc();                          /* ladder.c; takes (int scene_no), but ElvDoorCheckBD gives it the next scene too */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
