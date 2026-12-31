/* sh4/game/gamemain/game_building.c: what is special in the building world, called from game_common.c: the sounds of the clock in scene 24, and
   the light of the second visit.

   The clock. On his second visit scene 24 is upside down and its clock stands still. When Henry has put four things back into their places
   (EVENT_CANDLE_BACK to EVENT_BALL_BACK), the clock is heard: EVENT_CLOCK_STARTED. In any other scene EVENT_CLOCK_GOES follows at once, and with it
   the room is the right way up. Once he has gone through the clock's door, it is heard only in its own room. The clock itself:
   event/building0/ev_building0_etc.c. */
#define NO_PC_FLOATS                    /* XBOX: this file's `len` (0x2bde2c, read by GamebuildingSceneInit) stands straight behind
                                           game_anotherworld.c's last table; the three numbers of sh4.h come behind it (0x2bde30), not in
                                           front, so they are another file's */
#include "gamemain.h"
#include "sys_sound.h"
#include "sf_geometry.h"
#include "ev_building0.h"
#include "game_misc_map.h"

/* What each of the two sounds is was not listened to; the names say where they are heard. */
#define SE_CLOCK_ROOM 0xc806                    /* only in the clock's room, scene 24 */
#define SE_CLOCK      0xcfd7                    /* there too, and softly in the other scenes */
#define CLOCK_SCENE   24

int g_clock_slot;                               /* the slots in which the clock's sounds play; -1: none */
int g_clock_slot2;                              /* only in the clock's room: SE_CLOCK */

// XBOX 0x000f3140 PC 0x004f03a0
void GamebuildingStageInit(void) { ev_building0_stage_init(); }

/* each frame of a scene */
// XBOX 0x000f3150 PC 0x004f03b0
void GamebuildingSceneMain(void)
{
    /* it only begins when the four things are back and it has not come yet; it sets EVENT_CLOCK_STARTED */
    if (EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) EventDriverWakeUpEventForce(&ev_building0_bd_2245, 1);

    if (gamew.scene == CLOCK_SCENE) {
        sgVec4 pos = { 889.93408f, -381.09106f, -1155.1167f };          /* the clock */
        if (EVENT_FLAG_CHECK(EVENT_CLOCK_STARTED)) {
            sfSePosChangeEx(SE_CLOCK_ROOM, 1.0f, pos, 0, 0, METER(20.0f), g_clock_slot);
            sfSePosChangeEx(SE_CLOCK, 1.0f, pos, 0, 0, METER(20.0f), g_clock_slot2);
        }
    } else if (!EVENT_FLAG_CHECK(EVENT_CLOCK_GOES)) {
        if (EVENT_FLAG_CHECK(EVENT_CLOCK_STARTED)) {            /* it has just started */
            g_clock_slot = sfSeCallEx(SE_CLOCK, 0.45f, 0.0f, 0, 1);
            EVENT_FLAG_ON(EVENT_CLOCK_GOES);
        }
    } else if (EVENT_FLAG_CHECK(EVENT_CLOCK_STARTED) && !EVENT_FLAG_CHECK(EVENT_CLOCK_DOOR_PASSED)) {
        sfSeChangeEx(SE_CLOCK, 0.45f, 0.0f, 0, g_clock_slot);
    }

    /* on the second visit the map shows the way MAP_MARK_NO_DOOR as if he had gone through it */
    if (gamew.scene == SCENE_BD03_SCRATCH && StageInfoIsLatterHalf()) {
        miscMapDoorSetHistory(GAME_STAGE_BUILDING, MAP_MARK_NO_DOOR, DOOR_HISTORY_PASSED);
    }
}

/* A scene begins. MATCH: the fourth value of `pos` is left out: the program fills it with a whole 0. With 0.0f 222 bytes differ. */
// XBOX 0x000f3290 PC 0x004f04e0
void GamebuildingSceneInit(void)
{
    static float len = METER(20.0f);
    int scene = gamew.scene;

    g_clock_slot = -1;
    g_clock_slot2 = -1;
    if (gamew.scene == CLOCK_SCENE) {
        sgVec4 pos = { 889.93408f, -381.09106f, -1155.1167f };
        if (EVENT_FLAG_CHECK(EVENT_CLOCK_STARTED)) {
            g_clock_slot = sfSePosCallEx(SE_CLOCK_ROOM, 1.0f, pos, 0, 0, METER(20.0f), 1);
            g_clock_slot2 = sfSePosCallEx(SE_CLOCK, 1.0f, pos, 0, 0, METER(20.0f), 1);
        } else if (StageInfoIsLatterHalf()) {
            PlayerUIStickSetReverse();          /* the room is upside down */
        }
    } else if (EVENT_FLAG_CHECK(EVENT_CLOCK_STARTED) && !EVENT_FLAG_CHECK(EVENT_CLOCK_DOOR_PASSED)) {
        g_clock_slot = sfSeCallEx(SE_CLOCK, 0.45f, 0.0f, 0, 1);
    }

    /* on the second visit the map of two scenes is lit in another way, and in four scenes the glow of the lights in the fog is left out */
    sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_OFF);
    if (StageInfoIsLatterHalf()) {
        if (scene == 16 || scene == 21) {
            sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_ADD);
            gamew.fog_effect_off = 1;
        }
        if (scene == 1 || scene == 21 || scene == 25) gamew.fog_effect_off = 1;
    }
    if (scene == SCENE_BD17_WHEELCHAIRS) sfLightSetCurrentShadowLength(len);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
