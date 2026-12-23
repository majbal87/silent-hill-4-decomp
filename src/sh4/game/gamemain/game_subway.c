/* sh4/game/gamemain/game_subway.c: what is special in the subway world, above all Cynthia, who comes along on the first visit (event/subway0/
   cynthia.c). game_common.c calls the functions: when the stage begins, when a scene begins, in each of its frames, and at its end. */
#include "gamemain.h"
#include "sf_geometry.h"
#include "ev_subway0.h"
#include "game_misc_map.h"

// PC 0x004fa790
void GameSubwayInit(void) { CynthiaGameInit(); }

static __inline void GameSubwayScene13Init(void) { sfLightCameraZLightSetColor(0x40, 0x40, 0x40); }

/* A scene begins. On the first visit Cynthia is put into it, if she belongs there. When Henry comes to scene 21 after event 85, she is there and
   follows him again.
   STAND-IN: one way out returns a result that nobody reads, the others return nothing (docs/stand-ins.md). */
// PC 0x004fa7a0
int GameSubwaySceneInit(void)
{
    if (gamew.scene == 14 || gamew.scene == 22) gamew.fog_effect_off = 1;
    if (!StageInfoIsLatterHalf()) {
        if (gamew.scene == 21) {
            if (EVENT_FLAG_CHECK(EVENT_SB15_BUTTON_PRESSED) && !EVENT_FLAG_CHECK(EVENT_CYNTHIA_BACK)) {
                EVENT_FLAG_ON(EVENT_CYNTHIA_BACK);
                return CynthiaFollowingInit(0);
            }
        } else if (gamew.scene == 13) {
            GameSubwayScene13Init();
        }
        CynthiaCheckAndCall();
    }
}

// PC 0x004fa810
void GameSubwaySceneExec(void)
{
    if (gamew.scene == 1) GameSpecialModeItemSelect();          /* the weapons that lie there only in the special game modes */
    if (gamew.scene == 19) miscMapDoorSetHistory(GAME_STAGE_SUBWAY, MAP_MARK_NO_DOOR, DOOR_HISTORY_PASSED);
}

/* The scene ends. If Cynthia is in it, she comes through the door with Henry, except from scene 4 to 2, into 5 and 15, and into 4 from anywhere but
   7: there she stays behind. */
// PC 0x004fa840
void GameSubwaySceneEnd(void)
{
    if (CynthiaExistence() == 1) {
        if (gamew.scene == 4 && gamew.next_scene == 2) CynthiaSetAlone();
        else if (gamew.next_scene == 5) CynthiaSetAlone();
        else if (gamew.next_scene == 15) CynthiaSetAlone();
        else if (gamew.next_scene == 4 && gamew.scene != 7) CynthiaSetAlone();
        else CynthiaSetWithHenry();
    }
}
