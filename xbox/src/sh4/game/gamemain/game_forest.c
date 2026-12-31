/* sh4/game/gamemain/game_forest.c: what is special in the forest world: an additional piece of map in two of its scenes (10 and 14), smoke over the
   burnt house (23), lighting that differs between the two halves of the game, and the path that leads back to itself (13). game_common.c calls the
   two functions: GameForestSceneInit when a scene begins, GameForestSceneExec in every frame. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2be660, without the three numbers of sh4.h in front of them */
#include "gamemain.h"
#include "sf_geometry.h"
#include "game_effect.h"
#include "game_misc_map.h"
#include "sys_storage.h"

/* Adds a piece of map to that of the scene. model, texture: file numbers. MATCH: forced inline; with plain __inline the compiler calls it, and 106
   bytes of GameForestSceneInit differ. A macro gives the same bytes */
static __forceinline void set_additional_map(int model, int texture)
{
    sgEMModel add_model;

    sgEMModelConstruct(&add_model);
    sgEMModelSetModelData(&add_model, sfFileArcGetAddress(model));
    sgEMModelSetTexture(&add_model, sfFileArcGetAddress(texture));
    sgEMModelSetGlobalTexture(&add_model, sfFileArcGetAddress(ARC(FILE_FRGB, 0)));
    GameCommonSetAdditionalBG(&add_model);
}

static __inline void GameForestChildInit(void) {}               /* empty; in the prototype it has 8 bytes, which is an empty function too */

// XBOX 0x000f6480 PC 0x004f3860
void GameForestSceneInit(void)
{
    switch (gamew.scene) {
    case 10:
        if (!StageInfoIsLatterHalf()) set_additional_map(ARC(FILE_FR50, 1), ARC(FILE_FR50, 0));
        break;
    case 14:
        if (!StageInfoIsLatterHalf()) set_additional_map(ARC(FILE_FR51, 1), ARC(FILE_FR51, 0));
        else set_additional_map(ARC(FILE_FR52, 1), ARC(FILE_FR52, 0));
        break;
    case 16:                                    /* the child comes in these two */
    case 19:
        GameForestChildInit();
        break;
    case SCENE_FR23_BURNT_HOUSE:
        SmokeRising_FromBurntHouse_fr23();
        break;
    }

    if (StageInfoIsLatterHalf()) {
        sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_ADD);
        gamew.fog_effect_off = 1;
    } else {
        sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_OFF);
    }
}

// XBOX 0x000f6620 PC 0x004f3a00
void GameForestSceneExec(void)
{
    static float len = METER(20.0f);

    switch (gamew.scene) {
    case SCENE_FR13_LOOP:
    case SCENE_FR23_BURNT_HOUSE:
        /* While the flag is on, door 14 leads from scene 13 back into scene 13 (ev_forest0_fr17_095b). It is on as long as Henry carries the key. */
        if (!StageInfoIsLatterHalf() && EVENT_FLAG_CHECK(EVENT_FR17_DEMO_OVER) && GameItemPossessionNumberSum(ITEM_RUSTY_BLOODY_KEY)) {
            EVENT_FLAG_ON(EVENT_FOREST_LOOP);
        } else {
            EVENT_FLAG_OFF(EVENT_FOREST_LOOP);
        }
        break;
    case 19:                                    /* one of its doors leads to the spiral stairs */
        if (StageInfoIsLatterHalf()) miscMapDoorSetHistory(GAME_STAGE_FOREST, MAP_MARK_NO_DOOR, DOOR_HISTORY_PASSED);
        break;
    }

    if (StageInfoIsLatterHalf() && gamew.scene == 16) sfLightSetCurrentShadowLength(len);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
