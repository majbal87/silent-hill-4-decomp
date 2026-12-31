/* sh4/game/gamemain/game_init.c: what is set up when the program starts, and when a game begins and ends. "Cold": once,
   when the program starts; "warm": then, and again after each soft reset (pc/main.c). */
#define NO_PC_FLOATS                    /* XBOX: of the files game_home.c, game_hospital.c, game_init.c, game_item.c, game_laststage.c the Xbox
                                           program has the three numbers of sh4.h for 2 only. Which ones cannot be told from the program;
                                           that game_home.c and game_hospital.c have them is a guess */
#include "game_camera.h"        /* brings gamemain.h, and must come before it */
#include "game_message.h"
#include "sf_collision.h"
#include "game_effect.h"
#include "game_event.h"
#include "game_filter.h"
#include "game_misc_map.h"
#include "sys_storage_mc.h"

// XBOX 0x000f8060 PC 0x004f53a0
void GameSystemColdInit(void)
{
    GameWorkInitCold();
    PlayingInfoInit();
    GamePadInit();
    miscOptionWorkColdInit();
    ErodeCrack3LDK_FirstGameInit();
}

// XBOX 0x000f8080 PC 0x004f53c0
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

// XBOX 0x000f80b0 PC 0x004f53f0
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

/* XBOX: ends a running game for SoftReset (src/pc/main.c), its one caller: the objects, the lights, the collision data and the list of events
   that wait. It does nothing outside a game. The PC program has no such function; the name is the prototype's, whose GameSoftReset makes the
   same four calls. */
// XBOX 0x000f8180
void GameSoftReset(void)
{
    if (!gamew.game_init_executed) return;
    GameObjDestructAll();
    sfLightRemoveAll();
    sfCldQuit();
    EventWakeListClear();
}

// XBOX 0x000f81a0 PC 0x004f54c0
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
