/* sh4/game/gamemain/game_stage.c: a stage (Henry's flat, the subway world ...) from the loading of its files to its end.

   GameStageMain is called in every frame of the play (game.c). Its step says what is done: GameStageStart loads the stage gamew.next_stage in eight
   steps; Game3ldkMain or GameAnotherWorldMain runs it, scene by scene, until it calls GameStageSetEndStep; GameStageEnd goes back to the start for the
   next stage, or, when Henry is dead or the game is won, tells game.c that it is over. A saved game and a "continue" begin in GameStageStart too. */
#include "game_camera.h"        /* brings gamemain.h, and must come before it */
#include "sys_sound.h"
#include "sys_storage.h"
#include "camera_funcs.h"
#include "game_effect.h"
#include "game_event.h"
#include "pc_misc.h"
#include "pc_settings.h"
#include "sys_storage_mc.h"

static void GameStageStart(void);
static void GameStageEnd(void);

/* the steps of GameStageMain: places in the table */
#define STAGE_STEP_START        0
#define STAGE_STEP_3LDK         1               /* the flat and the tunnel */
#define STAGE_STEP_ANOTHERWORLD 2
#define STAGE_STEP_END          3
static void (*game_stage_func[5])(void) = { GameStageStart, Game3ldkMain, GameAnotherWorldMain, GameStageEnd, 0 };
#include "stage_picture.h"                      /* ORDER: a table that nothing uses */
static int stage_to_end;                        /* 1: the stage's function has finished */

/* The files are there: the stage's data are set up. The first scene is chosen later, from gamew.next_scene. */
// PC 0x004fa3c0
static void GameStageInit(void)
{
    int stage = gamew.stage;

    gamew.world = GameStageIsAnotherWorld(gamew.stage);
    gamew.scene = 0;
    PlayerInitStage();
    CameraInit();
    GameObjSetInit(stage);                      /* the lists of the stage's objects */
    if (!GameStageIsAnotherWorld(gamew.stage)) gamew.control = 0;
    else gamew.control = 1;
    miscMapMemoModeReset();
    EventStageInit();
    PlayerCandleEffectInit();
    gamew.open_door_sn = -1;
    gamew.open_door_dn = -1;
}

/* A help for those who die often ("heta": unskilled): with every "continue", up to the tenth, Henry deals more damage and takes less. Returns by how
   much: 1 and, for each of them, 0.2 in an easy game, 0.1 in a normal and 0.05 in a hard one. Level 0 does not exist (GameSetGameLevel).
   Each "continue" counts, also at the same place: every stage where one can begin stores the new count at its start (GameSetContinue). */
// PC 0x004fa450
static float get_heta_ratio(void)
{
    int lv = GameGetGameLevel();
    int cnt = GameGetContinueCount();
    float r[4] = { 0.4f, 0.2f, 0.1f, 0.05f };
    if (cnt > 10) cnt = 10;
    return 1.0f + cnt * r[lv];
}

/* Loads the stage, one step after the other, with the picture dark and the loading sign on it. */
// PC 0x004fa4b0
static void GameStageStart(void)
{
    float ratio;

    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        if (gamew.load_stage_start) {           /* set in misc_title.c and save_main.c */
            RestoreSaveData();                  /* it sets gamew.next_stage too */
            if (gamew.load_stage_start == LOAD_START_CONTINUE) {
                GameSetContinueCountUp();
                ratio = get_heta_ratio();
                PlayerSetStrengthHenry(ratio);
                PlayerSetDefenseHenry(ratio);
            }
            gamew.load_stage_start = 0;
        }
        GameWorkInitStage();
        GamePauseDisable();
        gamew.stage = gamew.next_stage;
        gamew.next_stage = GAME_STAGE_DUMMY;
        sfFilterAutoFadeSetCurrent(0x80);       /* black */
        NowLoadingByObj();
        adxFilePartitionChangeStart();
        sfStepUp();
        break;
    case 0x20:                                  /* PC only: the same without a saved game. Never reached: nothing sets this step */
        GameWorkInitStage();
        GamePauseDisable();
        gamew.stage = gamew.next_stage;
        gamew.next_stage = GAME_STAGE_DUMMY;
        sfFilterAutoFadeSetCurrent(0x80);
        NowLoadingByObj();
        adxFilePartitionChangeStart();
        sfStepSet(1);
        break;
    case 1:
        if (!adxFilePartitionChange()) break;   /* the file with the stage's demos and their sound */
        SoftResetEnable();
        sfStepUp();
        /* fall through */
    case 2:
        if (!GameOverlaySetStage(gamew.stage)) break;           /* the stage's part of the program; the PC loads none */
        sfStepUp();
        break;
    case 3:
        if (!GameOverlayWait()) break;
        GameFileLoadStage(gamew.stage);
        sfStepUp();
        break;
    case 4:
        if (!sfFileWait(1)) break;
        sfStepUp();
        break;
    case 5:
        pcGameFilePreloadStage(gamew.stage);    /* and its sounds, up to step 7 */
        sdSysStopSeq(1);
        SoftResetDisable();
        sfSoundDataStageSet();
        sfStepUp();
        break;
    case 6:
        if (!sfSoundDataSetEndCheck()) break;
        soundSystemToolDataUpdate();
        sfStepUp();
        break;
    case 7:
        if (!soundSystemToolDataUpdateWait()) break;
        SoftResetEnable();
        GameStageInit();
        sfLightRemoveAll();
        sfStepPop();
        if (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL) sfStepSet(STAGE_STEP_3LDK);
        else sfStepSet(STAGE_STEP_ANOTHERWORLD);
        placeMarkSetStage(gamew.stage);
        return;
    }
    sfStepPop();
}

/* The stage is over. gamew.gameover: Henry has died, or the game is won. */
// PC 0x004fa6f0
static void GameStageEnd(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        GameFileFreeStage();
        sfLightRemoveAll();
        if (!gamew.gameover) {
            sfStepPop();
            sfStepSet(STAGE_STEP_START);        /* the next stage */
            return;
        }
        sfStepUp();
        break;
    case 1:
        gamew.gameover_ok = 1;                  /* GamePlay (game.c) goes on with GameOver */
        break;
    }
    sfStepPop();
}

/* called by the stage's function when it has nothing left to do */
// PC 0x004fa740
void GameStageSetEndStep(void) { stage_to_end = 1; }

/* a frame of the stage */
// PC 0x004fa750
void GameStageMain(void)
{
    int step;

    sfStepPush();
    step = sfStepGet();
    game_stage_func[step]();
    if (stage_to_end) {
        sfStepSet(STAGE_STEP_END);
        stage_to_end = 0;
    }
    sfStepPop();
}
