/* sh4/game/gamemain/game_misc.c: small things the whole game asks for. First those that set or read a field of gamew: the camera, the next scene and
   stage, the play time, the level, the counts. Among them GamePlayEventConflictSolveAndExecute, which decides after the objects have run which events
   start and whether the player goes through a door.

   Then the items that lie there only under some condition: help for a player who dies again and again, and the items of the two special kinds of
   game (MC_GAME_..., sys_storage_mc.h). They all stand in the tables of the scenes, with a serial number, and are switched on and off here with the
   bits of game_get_item.c. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of game_gui.c and of game_overlay.c: the files there that have them fill the sets the
                                           program has */
#include "gamemain.h"
#include "ev_forest0.h"
#include "game_misc_map.h"
#include "sys_storage_mc.h"

#define WAKE_EVENT_MAX        5                 /* there is room for so many events of a frame */

/* serial numbers of items (ITEM_SERIAL in scene_obj_data_*.c) */
#define HELP_ITEM_DRINK       0x27              /* in the living room, scene 1 of the flat: a health drink */
#define HELP_ITEM_AID_KIT     0x28              /* a first aid kit */
#define HELP_ITEM_AMPLE       0x29              /* an ampoule */
#define CHOICE_ITEM_FIRST     11                /* in scene 1 of the subway: eleven weapons side by side */
#define CHOICE_ITEM_NUM       11
#define PRIZE_DRINK_FIRST     0x14              /* in the living room, in the refrigerator: ten health drinks */
#define PRIZE_BULLET_FIRST    0x14              /* in the store room: six packs of bullets for the handgun */

/* helper_rank: which help the player gets */
#define HELP_RANK_NONE        0
#define HELP_RANK_DRINK       1
#define HELP_RANK_AID_KIT     2
#define HELP_RANK_AMPLE       3                 /* or 4 */

static int helper_rank;                         /* HELP_RANK_... */

// XBOX 0x000f9c60 PC 0x004f7080
void GameCameraMatrixSet(float vwm[4][4]) { sgMatrixCopy(gamew.next_camera_mtx, vwm); }

// XBOX 0x000f9c80 PC 0x004f70a0
void GameCameraViewAngleSet(float angle) { gamew.game_view_angle = angle; }

/* The same, but at once: it does not wait until next_camera_mtx is taken over. */
// XBOX 0x000f9c90 PC 0x004f70b0
void GameCameraMatrixSetForce(float vwm[4][4])
{
    sgMatrixCopy(gamew.next_camera_mtx, vwm);
    sgMatrixCopy(gamew.current_camera_mtx, vwm);
    sfCameraSetViewWorldMatrix(gamew.current_camera_mtx);
    sfCameraUpdate();
}

/* How dark the shadows are to be, until the scene ends. Without effect (ShadowDraw in sf_shadow.c). */
// XBOX 0x000f9cc0 PC 0x004f70f0
void GameShadowDensitySet(unsigned char density) { gamew.shadow_density = density; }

/* The shadows are as dark as their light says. */
// XBOX 0x000f9cd0 PC 0x004f7100
void GameShadowDensitySetDisable(void) { gamew.shadow_density = -1; }

/* Where a scene lies in its stage: what must be added to a place in the scene. */
// XBOX 0x000f9ce0 PC 0x004f7110
void GameGetSceneOffset(float *offset, int stage, int scene_no)
{
    float (*offset_tbl)[4];

    if (stage < GAME_STAGE_3LDK || stage > GAME_STAGE_TEST) stage = GAME_STAGE_DUMMY;
    offset_tbl = scene_offset_tbl[stage];
    if (!offset_tbl) sgVectorCopy(offset, sg_vector_unit_w);
    else sgVectorCopy(offset, offset_tbl[scene_no]);
}

/* This scene ends, and another one of this stage begins, or the same one again; not through a door. The places of Henry and Eileen are kept in
   pos_bak and rot_bak. */
// XBOX 0x000f9d30 PC 0x004f7180
void GameSetNextScene(int scene)
{
    int i;

    gamew.next_scene = scene;
    gamew.start_door = 0;
    gamew.prev_scene = gamew.scene;
    gamew.prev_stage = gamew.stage;
    for (i = 0; i < 2; i++) {
        sgVectorCopy(playerw[i].pos_bak, playerw[i].pos);
        sgVectorCopy(playerw[i].rot_bak, playerw[i].rot);
    }
    PlayerSetSceneChange();
}

/* The same, through a door. */
// XBOX 0x000f9da0 PC 0x004f7220
void GameSetNextSceneDoor(int scene, int door_no)
{
    int i;

    gamew.next_scene = scene;
    gamew.start_door = door_no;
    gamew.prev_scene = gamew.scene;
    gamew.prev_stage = gamew.stage;
    for (i = 0; i < 2; i++) {
        sgVectorCopy(playerw[i].pos_bak, playerw[i].pos);
        sgVectorCopy(playerw[i].rot_bak, playerw[i].rot);
    }
    PlayerSetSceneChange();
}

/* Ends the stage and begins another one with this scene. */
// XBOX 0x000f9e10 PC 0x004f72b0
void GameSetNextStage(int stage, int scene)
{
    gamew.next_stage = stage;
    GameSetNextScene(scene);
}

static __inline void GameSetNextCancel(void)
{
    gamew.next_stage = GAME_STAGE_DUMMY;
    gamew.next_scene = 0;
    gamew.start_door = 0;
}

/* Returns 1 if the scene or the stage is about to end. */
// XBOX 0x000f9e30 PC 0x004f72d0
int GameSetNextStageSceneCheck(void)
{
    if (gamew.next_stage || gamew.next_scene) return 1;
    return 0;
}

/* Henry goes through the door that GameAccessCheck has found. Returns 0 if there is none, or if the door's own function refuses. */
// XBOX 0x000f9e50 PC 0x004f72f0
static int GamePlayDoorMoveExecute(void)
{
    int *door = gamew.passing_door;
    int next_scene;
    int door_no;
    int scene;

    if (!door) return 0;
    scene = gamew.scene;
    next_scene = GameSceneLinkMoveExecute(door);
    if (next_scene) {
        door_no = GameSceneLinkDoorNo(door);
        GameSetNextSceneDoor(next_scene, door_no);
        DoorSeCallOpen(scene, door_no);

        /* the next scene begins with the sound of this door closing */
        gamew.open_door_sn = scene;
        gamew.open_door_dn = door_no;
        PlayerSetGotmode();
        miscMapDoorSetHistory(gamew.stage, door_no, DOOR_HISTORY_PASSED);
        GamePauseDisable();
        return 1;
    }
    return 0;
}

/* Several events may want to start in the same frame (event_wake.c), and Henry may be at a door. Decides which of them do, and starts them:

   an item or a memo     keeps back the door, texts and events with files
   an event with files   (a demo) keeps back the door, texts, items and memos. If there is an item as well, neither starts
   the door              keeps back texts
   what runs already     a text, item or memo keeps back events with files; a demo keeps back texts, items and memos

   All other events (EVENT_TYPE_ETC) always start. */
// XBOX 0x000f9ed0 PC 0x004f7370
void GamePlayEventConflictSolveAndExecute(void)
{
    int i;
    int n_events;
    int n_entry_events;
    int event_type;

    struct { int event_idx, event_type; } waked_events[WAKE_EVENT_MAX];
    int door_move_disable = 0;
    int text_event_disable = 0;
    int item_event_disable = 0;
    int fileload_event_disable = 0;
    sfObj *obj;
    _EventController *evctl;

    /* Henry is dead: no event, no door */
    if (player_ext_info[0].status == PLAYER_STAT_DEAD) {
        GamePauseCancel();
        GamePauseDisable();
        GameSetNextCancel();
        GameSetModePlay();
        EventSetDisable();
        return;
    }

    n_events = EventWakeGetAllNum();
    if (n_events > WAKE_EVENT_MAX) n_events = WAKE_EVENT_MAX;
    n_entry_events = 0;
    for (i = 0; i < n_events; i++) {
        event_type = EventWakeGetEventType(i);
        if (event_type) {
            waked_events[n_entry_events].event_idx = i;
            waked_events[n_entry_events].event_type = event_type;
            n_entry_events++;
        }
    }

    /* what each of them keeps back */
    for (i = 0; i < n_entry_events; i++) {
        switch (waked_events[i].event_type) {
        case EVENT_TYPE_ITEM:
        case EVENT_TYPE_MEMO:
            /* Henry is being hit, so the item is not to start. BUG (original): the loop at the end does not know EVENT_TYPE_INVALID and starts it all
               the same; only the others are no longer kept back. get_item.c and memo_item.c then break it off if he is still hurt in the next
               frame. */
            if (player_ext_info[0].status == PLAYER_STAT_DAMAGE) {
                waked_events[i].event_type = EVENT_TYPE_INVALID;
                break;
            }
            door_move_disable = 1;
            text_event_disable = 1;
            fileload_event_disable = 1;
            break;
        case EVENT_TYPE_FILELOAD:
            door_move_disable = 1;
            text_event_disable = 1;
            item_event_disable = 1;
            break;
        }
    }

    if (!door_move_disable && gamew.passing_door) {
        if (GamePlayDoorMoveExecute()) text_event_disable = 1;
    }

    if (EventHandlerGet()->drive_text) fileload_event_disable = 1;
    if (EventHandlerGet()->drive_demo) {
        item_event_disable = 1;
        text_event_disable = 1;
    }

    /* The events that the door has started just now, and all beyond the first five. BUG (original): nobody asks whether waked_events still has room,
       so with more than five in one frame this writes behind it. Whether that ever happens in the game is not known. */
    for (i = n_events; i < EventWakeGetAllNum(); i++) {
        event_type = EventWakeGetEventType(i);
        if (event_type) {
            waked_events[n_entry_events].event_idx = i;
            waked_events[n_entry_events].event_type = event_type;
            n_entry_events++;
        }
    }

    for (i = 0; i < n_entry_events; i++) {
        if (waked_events[i].event_type == EVENT_TYPE_ITEM) {
            if (item_event_disable) continue;
        } else if (waked_events[i].event_type == EVENT_TYPE_MEMO) {
            if (item_event_disable) continue;
        } else if (waked_events[i].event_type == EVENT_TYPE_TEXT) {
            if (text_event_disable) continue;
        } else if (waked_events[i].event_type == EVENT_TYPE_FILELOAD) {
            if (fileload_event_disable) continue;
        }

        obj = EventWakeEventObjCreate(waked_events[i].event_idx);
        if (gamew.stage == GAME_STAGE_FOREST && obj) {          /* Jasper is spoken to: Henry stands still at once */
            evctl = (_EventController *)obj->event_work;
            if (evctl && evctl->evdriver == &ev_forest0_fr09_025_action) PlayerUIMotionStop();
        }
    }
    EventWakeListClear();
}

// XBOX 0x000fa0a0 PC 0x004f7550
void GameGetMapOffset(float *ofs) { sgVectorCopy(ofs, gamew.map_offset); }

// XBOX 0x000fa0c0 PC 0x004f7580
void GameSetGameOver(void)
{
    sfPadActuatorStopAll();
    gamew.gameover = 1;
}

/* The game is won. It ends in the same way, but without "game over". */
// XBOX 0x000fa0d0 PC 0x004f7590
void GameSetGameClear(void)
{
    gamew.game_complete = 1;
    GameSetGameOver();
}

// XBOX 0x000fa0f0 PC 0x004f75b0
void GameSetPlayTime(unsigned int time) { gamew.play_time = time; }

// XBOX 0x000fa100 PC 0x004f75c0
unsigned int GameGetPlayTime(void) { return gamew.play_time; }

// XBOX 0x000fa110 PC 0x004f75d0
float GameGetPlayTimeSec(void)
{
    float sec;
    float n_frames = itof(gamew.play_time);
    sec = n_frames / sfSysEnvFPS();
    return sec;
}

// XBOX 0x000fa140 PC 0x004f7600
float GameGetPlayTimeSecByFrame(unsigned int time)
{
    float sec;
    float n_frames = itof(time);
    sec = n_frames / sfSysEnvFPS();
    return sec;
}

// XBOX 0x000fa170 PC 0x004f7620
void GameSetGameLevel(int lv)
{
    if (lv > 0) {
        gamew.level = lv;
        if (lv <= ACTION_LEVEL_HARD) return;
    }
    gamew.level = ACTION_LEVEL_NORMAL;
}

// XBOX 0x000fa190 PC 0x004f7640
int GameGetGameLevel(void) { return gamew.level; }

// XBOX 0x000fa1a0 PC 0x004f7650
void GameSetContinueCountUp(void) { gamew.continue_count++; }
// XBOX 0x000fa1b0 PC 0x004f7660
unsigned int GameGetContinueCount(void) { return gamew.continue_count; }
// XBOX 0x000fa1c0 PC 0x004f7670
void GameSetContinueCount(unsigned int num) { gamew.continue_count = num; }

// XBOX 0x000fa1d0 PC 0x004f7680
void GameKilledEnemyCountUp(void) { gamew.killed_enemy++; }
// XBOX 0x000fa1e0 PC 0x004f7690
unsigned int GameGetKilledEnemy(void) { return gamew.killed_enemy; }
// XBOX 0x000fa1f0 PC 0x004f76a0
void GameSetKilledEnemy(unsigned int num) { gamew.killed_enemy = num; }

/* The place for a "continue" is to be here. GameUpdateContinueData does it when the scene runs. */
// XBOX 0x000fa200 PC 0x004f76b0
void GameSetContinue(void) { gamew.update_continue = 1; }

/* Called in every frame. Before Henry has woken up for the first time there is no "continue". */
// XBOX 0x000fa210 PC 0x004f76c0
void GameUpdateContinueData(void)
{
    if (EVENT_FLAG_CHECK(EVENT_FIRST_WAKE_OVER) && gamew.update_continue) {
        MakeSaveData();
        gamew.update_continue = 0;
    }
}

/* ---------------------------------------------------------------- help for a player who dies again and again

   Three things lie in the living room, but not for everybody. The first time that the flat or the tunnel begins after a start of the game, one of
   them is put there, if all of this is true: it is the second half of the game, Henry has nothing that heals, neither with him nor in the box, the
   player has died and gone on with "continue" often enough, and Henry has lost more than half of his life. After still more deaths he gets a drink
   without that, and otherwise the next better thing. */

/* The game starts, as a new one, a saved one or a "continue": nothing lies there yet (a saved game brings its own bits afterwards), and the count
   goes up or back to 0. game_overed is set by the first death or ending, and only a soft reset clears it. */
// XBOX 0x000fa240 PC 0x004f76f0
void GameHelpClumsyItemGameStartCheck(void)
{
    _GAME_WORK *w = &gamew;
    unsigned char *item_set_table = GameGetItemDiasableDataFlagPtr();

    GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_DRINK);
    GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_AID_KIT);
    GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_AMPLE);

    if (!w->continue_play) {
        w->risky_continue_count = 0;
        return;
    }
    if (w->game_overed) w->risky_continue_count++;
}

/* The flat or the tunnel begins: which help is due? On "Hard" there is none. */
// XBOX 0x000fa2a0 PC 0x004f7750
void GameHelpClumsyItemCheck(void)
{
    _GAME_WORK *w = &gamew;
    int game_level;
    int has_recover_item;
    int rank = HELP_RANK_NONE;
    float hp_ratio;
    float hp_max;
    float hp;

    helper_rank = HELP_RANK_NONE;
    if (!StageInfoIsLatterHalf()) {
        w->risky_continue_count = 0;
        return;
    }
    game_level = GameGetGameLevel();
    has_recover_item = GameItemHaveARecoveryItem();
    if (has_recover_item) {
        w->risky_continue_count = 0;
        return;
    }
    if (w->continue_item) {
        helper_rank = HELP_RANK_NONE;
        return;
    }

    hp_max = playerw[0].life_max;
    hp = playerw[0].life;
    if (hp_max == 0.0f) hp_max = 100.0f;
    hp_ratio = hp / hp_max;
    switch (game_level) {
    case ACTION_LEVEL_EASY:
        if (w->risky_continue_count >= 1) {
            if (hp_ratio < 0.5f) rank = HELP_RANK_AID_KIT;
            if (hp_ratio < 0.25f) rank = HELP_RANK_AMPLE;
            if (w->risky_continue_count >= 3) rank++;
        }
        break;
    case ACTION_LEVEL_NORMAL:
        if (w->risky_continue_count >= 3) {
            if (hp_ratio < 0.5f) rank = HELP_RANK_DRINK;
            if (hp_ratio < 0.25f) rank = HELP_RANK_AID_KIT;
            if (w->risky_continue_count >= 5) rank++;
        }
        break;
    }
    helper_rank = rank;
}

/* Puts the help there. Only once after each start of the game, also if there was nothing to give. */
// XBOX 0x000fa380 PC 0x004f7850
void GameHelpClumsyItemSet(void)
{
    unsigned char *item_set_table;

    if (gamew.continue_item) return;
    item_set_table = GameGetItemDiasableDataFlagPtr();
    switch (helper_rank) {
    case HELP_RANK_NONE:
        break;
    case HELP_RANK_DRINK:
        GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_DRINK);
        break;
    case HELP_RANK_AID_KIT:
        GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_AID_KIT);
        break;
    default:                                    /* HELP_RANK_AMPLE */
        GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, HELP_ITEM_AMPLE);
        break;
    }
    gamew.continue_item = 1;
}

/* ---------------------------------------------------------------- the two special kinds of game */

/* MC_GAME_ALL_WEAPONS: whenever the flat or the tunnel begins, ten health drinks stand in the refrigerator and six packs of bullets for the
   handgun lie in the store room, unless the box holds plenty of them already. In other games they are never there. There is no
   seventh pack, PRIZE_BULLET_FIRST + 6; that it is only switched on, and never off, makes no difference. */
// XBOX 0x000fa3d0 PC 0x004f78a0
void GamePrize3LDKItemSet(void)
{
    int set_items = 0;
    unsigned char *item_set_table = GameGetItemDiasableDataFlagPtr();

    if (McGetGameMode() == MC_GAME_ALL_WEAPONS) set_items = 1;

    if (set_items) {
        if (GameItemBoxNumberSum(ITEM_HEALTH_DRINK) < 900) {
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 1);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 2);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 3);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 4);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 5);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 6);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 7);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 8);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 9);
        }
        if (GameItemBoxNumberSum(ITEM_SMALL_BULLET) < 500) {
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 1);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 2);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 3);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 4);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 5);
            GameGetItemSetPutEnable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 6);
        }
    } else {
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 1);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 2);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 3);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 4);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 5);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 6);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 7);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 8);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, PRIZE_DRINK_FIRST + 9);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 1);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 2);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 3);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 4);
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL03_STORE_ROOM, PRIZE_BULLET_FIRST + 5);
    }
}

/* Takes away the items that this kind of game does not have. Called at every start of the game; a saved game brings its own bits afterwards.
   With MC_GAME_ONE_WEAPON eleven weapons are missing at their usual places. The same eleven lie side by side in the subway, and Henry may take one
   of them (GameSpecialModeItemSelect). In an ordinary game it is the other way round, and with MC_GAME_ALL_WEAPONS he can have them all. */
// XBOX 0x000fa5c0 PC 0x004f7a90
void GameSpecialModeItemInit(void)
{
    unsigned char *item_set_table = GameGetItemDiasableDataFlagPtr();

    if (McGetGameMode() == MC_GAME_ONE_WEAPON) {
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL02_BATHROOM, 1);                      /* iron pipe */
        event_flag.flag[EVENT_IRON_PIPE_TAKEN / 8] |= 1 << (EVENT_IRON_PIPE_TAKEN & 7); /* so that the story goes on without it */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_3LDK, SCENE_RL00_LIVING_ROOM, 6);                   /* wine bottle */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_WATER, SCENE_MZ14_CELL_HOLE, 0x3f);                 /* stun gun */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_BUILDING, 8, 0x3f);                                 /* metal bat */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_BUILDING, 13, 0x3d);                                /* scoop */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_BUILDING, SCENE_BD14_BAR, 0x32);                    /* rusty hatchet */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_HOME, 13, 0x3f);                                    /* spray */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_PAST_HOME, 13, 0x3f);                               /* spray */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_HOME, 17, 1);                                       /* revolver */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_PAST_HOME, 17, 1);                                  /* revolver */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_HOSPITAL, 5, 0x3f);                                 /* cutter knife */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_FOREST, 11, 2);                                     /* pick of despair */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_FOREST, 5, 10);                                     /* chainsaw */
    }
    if (McGetGameMode() == MC_GAME_NORMAL) {
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST);     /* iron pipe */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 1); /* wine bottle */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 2); /* stun gun */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 3); /* metal bat */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 4); /* scoop */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 5); /* rusty hatchet */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 6); /* spray */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 7); /* revolver */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 8); /* cutter knife */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 9); /* pick of despair */
        GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, CHOICE_ITEM_FIRST + 10); /* chainsaw */
    }
}

/* Called in every frame in scene 1 of the subway, for the eleven weapons there. In an ordinary game they are not there. With MC_GAME_ONE_WEAPON
   all of them disappear as soon as Henry has taken one. */
// XBOX 0x000fa730 PC 0x004f7c00
void GameSpecialModeItemSelect(void)
{
    int i;
    int n;
    unsigned char *item_set_table = GameGetItemDiasableDataFlagPtr();

    if (McGetGameMode() == MC_GAME_NORMAL) {
        for (i = 0; i < CHOICE_ITEM_NUM; i++) {
            n = i + CHOICE_ITEM_FIRST;
            GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, n);
        }
    } else if (McGetGameMode() == MC_GAME_ONE_WEAPON) {
        for (i = 0; i < CHOICE_ITEM_NUM; i++) {                 /* is one of them gone? */
            n = i + CHOICE_ITEM_FIRST;
            if (!GameGetItemCheckPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, n)) break;
        }
        if (i != CHOICE_ITEM_NUM) {
            for (i = 0; i < CHOICE_ITEM_NUM; i++) {
                n = i + CHOICE_ITEM_FIRST;
                GameGetItemSetPutDisable(item_set_table, GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL, n);
            }
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
