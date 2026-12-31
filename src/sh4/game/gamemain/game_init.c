/* sh4/game/gamemain/game_init.c: what is set up when the program starts, and when a game begins and ends. "Cold" and "warm": the PC does both
   just once, at the start (src/pc/main.c). */
#include "game_camera.h"        /* brings gamemain.h, and must come before it */
#include "game_message.h"
#include "sf_collision.h"
#include "game_effect.h"
#include "game_event.h"
#include "game_filter.h"
#include "game_misc_map.h"
#include "sys_storage_mc.h"

// PC 0x004f53a0
void GameSystemColdInit(void)
{
    GameWorkInitCold();
    PlayingInfoInit();
    GamePadInit();
    miscOptionWorkColdInit();
    ErodeCrack3LDK_FirstGameInit();
}

// PC 0x004f53c0
void GameSystemWarmInit(void)
{
    GameWorkInitWarm();
    GameObjSetInit(0);
    MessageInit();
    GameGuiInit();
    GameGuiAccessMarkInit();
    EventHandlerInit();
    DemoReset();
}

// PC 0x004f53f0
void GameInit(void)
{
    GameWorkInitGame();
    sfCldInit();
    PlayingInfoReset();
    EventFlagInit();
    GameItemInit();
    GemaGetItemAllInit();
    PlayerInitParam();
    PlayerInitGame();
    sfFilterAutoFadeSetCurrent(FADE_MAX);
    GameCameraMatrixSetForce(sg_matrix_unit);
    EnemyInit();
    miscMapWarmInit();
    GameClearMzStageRotInfo();
    MessageClear();
    GameFilterNoiseInit();
    PlayerInfoAllClear();
    GameFilterLightFogInit();
    PhenomSysInit();
    McNewGame();
    GamePauseCancel();
    GameSetNextStage(GAME_STAGE_3LDK, SCENE_RL01_BEDROOM);
    gamew.game_init_executed = 1;
    GameCommonMapDrawOff();
    miscItemmenuInit();
    miscGaugeConstruct(playerw[0].life_max, 100.0f);
    miscGaugeValSet(0.0f);
    Peep3ldkInit();
    EileenGameInit();
    EileenSaveDataInitAll();
    RoomOutSideEtcInit();
    EventInitAll();
    GameHelpClumsyItemGameStartCheck();
    GameSpecialModeItemInit();
    sfStepUp();
}

// PC 0x004f54c0
void GameQuit(void)
{
    GameObjDestructAll();
    sfLightRemoveAll();
    sfCldQuit();
    GameFilterNoiseInit();
    GameFilterControlClear();
    sfMemoryStackFree(gamew.game_memory_top);
    gamew.game_memory_top = 0;
    gamew.game_init_executed = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
