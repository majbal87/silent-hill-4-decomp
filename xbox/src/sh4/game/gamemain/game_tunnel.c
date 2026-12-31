/* sh4/game/gamemain/game_tunnel.c: the tunnel behind the hole, from the flat to another world and back. The next stage's files are read
   meanwhile. */
#define NO_PC_FLOATS                    /* XBOX: of the files game_subway.c, game_tunnel.c the Xbox program has the three numbers of sh4.h for 1
                                           only. Which ones cannot be told from the program; that game_subway.c has them is a guess */
#include "gamemain.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include "game_effect.h"
#include "game_event.h"

#define SD_TUNNEL_FIRST 10028                   /* a stream, played only the first time that Henry is in the tunnel */

/* the steps of GameTunnelExec */
#define TUNNEL_STEP_PARTITION      0            /* a change of file that has no effect any more (adx_file_partition.c) */
#define TUNNEL_STEP_PARTITION_WAIT 1            /* after it the events can begin */
#define TUNNEL_STEP_LOAD           2            /* the files of the stage at the other end; after it nothing more is to do */

// XBOX 0x000fd040 PC 0x004fa880
void GameTunnelSceneInit(void)
{
    HoleWorkInit();
    EventSetDisable();
}

// XBOX 0x000fd050 PC 0x004fa890
void GameTunnelExec(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case TUNNEL_STEP_PARTITION:
        adxFilePartitionGameChangeStart(HoleStageToGo());
        sfStepUp();
        /* fall through */
    case TUNNEL_STEP_PARTITION_WAIT:
        if (!adxFilePartitionChange()) break;
        EventSetEnable();
        if (gamew.scene == SCENE_GT01_TO_SUBWAY && !EVENT_FLAG_CHECK(EVENT_TUNNEL_PASSED)) {
            sfSdCallEx(SD_TUNNEL_FIRST, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        }
        sfStepUp();
        break;
    case TUNNEL_STEP_LOAD:
        if (!sfFileWait(1)) break;
        GameFileLoadStage(HoleStageToGo());
        sfStepUp();
        break;
    }
    sfStepPop();
}

// XBOX 0x000fd0f0 PC 0x004fa930
void GameTunnelSceneEnd(void)
{
    NowLoadingByObj();
    gamew.stage_data_save = 1;
    if (HoleStageToGo() == GAME_STAGE_3LDK) gamew.pause_disable_contine = 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
