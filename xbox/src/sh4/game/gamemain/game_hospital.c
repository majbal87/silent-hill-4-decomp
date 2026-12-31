/* sh4/game/gamemain/game_hospital.c: what is special in the hospital world: 22 doors of scene 32 lead to 22 rooms, and which leads where is
   decided at random, once in each game (game_scenelink.c). game_common.c calls the two functions, when the stage and when a scene begins. */
#include "gamemain.h"

int hs01_set_continue;                          /* set by the event ev_hospital0_hs01_155: entering scene 4 saves the place for a "continue" */

// XBOX 0x000f7fe0 PC 0x004f5320
void GameHospitalStageInit(void) { hs01_set_continue = 0; }

// XBOX 0x000f7ff0 PC 0x004f5330
void GameHospitalStageSceneInit(void)
{
    if (!EVENT_FLAG_CHECK(EVENT_HS32_ROOMS_DEALT)) {
        EVENT_FLAG_ON(EVENT_HS32_ROOMS_DEALT);
        GameSceneLinkhs32DoorAssignedScene();
    }
    if (EVENT_FLAG_CHECK(EVENT_HS32_ROOMS_DEALT)) GameSceneLinkhs32DoorReplaceScene();        /* puts them into the table of doors */

    if (gamew.scene == SCENE_HS04_LIFT && hs01_set_continue) {
        GameSetContinue();
        hs01_set_continue = 0;
    }

    if (gamew.scene == SCENE_HS04_LIFT && EVENT_FLAG_CHECK(EVENT_WHEELS_GONE)) gamew.fog_effect_off = 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
