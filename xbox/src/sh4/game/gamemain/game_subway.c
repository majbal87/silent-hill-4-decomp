/* sh4/game/gamemain/game_subway.c: what is special in the subway world, above all Cynthia, who comes along on the first visit (event/subway0/
   cynthia.c). game_common.c calls the functions: when the stage begins, when a scene begins, in each of its frames, and at its end. */
#include "gamemain.h"
#include "sf_geometry.h"
#include "ev_subway0.h"
#include "game_misc_map.h"

// XBOX 0x000fcf50 PC 0x004fa790
void GameSubwayInit(void) { CynthiaGameInit(); }

static __inline void GameSubwayScene13Init(void) { sfLightCameraZLightSetColor(0x40, 0x40, 0x40); }

/* A scene begins. On the first visit Cynthia is put into it, if she belongs there. When Henry comes to scene 21 after event 85, she is there and
   follows him again.
   STAND-IN: one way out returns a result that nobody reads, the others return nothing: with `return 0;` at the end 5 bytes differ. */
// XBOX 0x000fcf60 PC 0x004fa7a0
int GameSubwaySceneInit(void)
{
    if (gamew.scene == SCENE_SB14_TRAIN || gamew.scene == SCENE_SB22_TRAIN_MOVED) gamew.fog_effect_off = 1;
    if (!StageInfoIsLatterHalf()) {
        if (gamew.scene == SCENE_SB21_TRAIN_OPEN) {
            if (EVENT_FLAG_CHECK(EVENT_SB15_BUTTON_PRESSED) && !EVENT_FLAG_CHECK(EVENT_CYNTHIA_BACK)) {
                EVENT_FLAG_ON(EVENT_CYNTHIA_BACK);
                return CynthiaFollowingInit(0);
            }
        } else if (gamew.scene == SCENE_SB13_ESCALATOR) {
            GameSubwayScene13Init();
        }
        CynthiaCheckAndCall();
    }
}

// XBOX 0x000fcfd0 PC 0x004fa810
void GameSubwaySceneExec(void)
{
    if (gamew.scene == SCENE_SB01_ARRIVAL) GameSpecialModeItemSelect();          /* the weapons that lie there only in the special game modes */
    if (gamew.scene == 19) miscMapDoorSetHistory(GAME_STAGE_SUBWAY, MAP_MARK_NO_DOOR, DOOR_HISTORY_PASSED);
}

/* The scene ends. If Cynthia is in it, she comes through the door with Henry, except from scene 4 to 2, into 5 and 15, and into 4 from anywhere but
   7: there she stays behind. */
// XBOX 0x000fd000 PC 0x004fa840
void GameSubwaySceneEnd(void)
{
    if (CynthiaExistence() == 1) {
        if (gamew.scene == SCENE_SB04_TURNSTILES && gamew.next_scene == 2) CynthiaSetAlone();
        else if (gamew.next_scene == 5) CynthiaSetAlone();
        else if (gamew.next_scene == SCENE_SB15_TRAIN_BUTTON) CynthiaSetAlone();
        else if (gamew.next_scene == SCENE_SB04_TURNSTILES && gamew.scene != SCENE_SB07_ESCALATOR_TOP) CynthiaSetAlone();
        else CynthiaSetWithHenry();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
