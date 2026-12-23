/* sh4/game/gamemain/game_tunnel.c: the tunnel behind the hole, from the flat to another world and back. The next stage's files are read
   meanwhile. */
#include "gamemain.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include "game_effect.h"
#include "game_event.h"

// PC 0x004fa880
void GameTunnelSceneInit(void)
{
    HoleWorkInit();
    EventSetDisable();
}

// PC 0x004fa890
void GameTunnelExec(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        adxFilePartitionGameChangeStart(HoleStageToGo());
        sfStepUp();
        /* fall through */
    case 1:
        if (!adxFilePartitionChange()) break;
        EventSetEnable();
        if (gamew.scene == 1 && !EVENT_FLAG_CHECK(EVENT_TUNNEL_PASSED)) sfSdCallEx(0x272c, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        sfStepUp();
        break;
    case 2:
        if (!sfFileWait(1)) break;
        GameFileLoadStage(HoleStageToGo());
        sfStepUp();
        break;
    }
    sfStepPop();
}

// PC 0x004fa930
void GameTunnelSceneEnd(void)
{
    NowLoadingByObj();
    gamew.stage_data_save = 1;
    if (HoleStageToGo() == GAME_STAGE_3LDK) gamew.pause_disable_contine = 1;
}
