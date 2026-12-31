/* sh4/game/gamemain/game_pasthome.c: what is special in the past home, the apartments of the past: which form of two demos with Eileen is played, and
   in scene 21 a light and a drip of black blood. game_common.c calls the three functions: when a scene begins, in each of its frames, and at its
   end. */
#include "gamemain.h"
#include "sg_light.h"
#include "sf_geometry.h"
#include "eileen.h"
#include "game_effect.h"

static sgLight cm21_light;                      /* just above the two books */

/* The two demos show how strongly Eileen is cursed. It can change at any time, so this is done in every frame. */
static __inline void set_eileen_demo_flags(void)
{
    EVENT_FLAG_OFF(EVENT_CM01_DEMO_WELL);
    EVENT_FLAG_OFF(EVENT_CM01_DEMO_CURSED);
    EVENT_FLAG_OFF(EVENT_CM01_DEMO_SERIOUS);
    EVENT_FLAG_OFF(EVENT_CM09_DEMO_WELL);
    EVENT_FLAG_OFF(EVENT_CM09_DEMO_CURSED);
    EVENT_FLAG_OFF(EVENT_CM09_DEMO_SERIOUS);

    switch (EileenEventCMDemoType()) {
    case EIL_CM_DEMO_WELL:
        EVENT_FLAG_ON(EVENT_CM01_DEMO_WELL);
        EVENT_FLAG_ON(EVENT_CM09_DEMO_WELL);
        break;
    case EIL_CM_DEMO_CURSED:
        EVENT_FLAG_ON(EVENT_CM01_DEMO_CURSED);
        EVENT_FLAG_ON(EVENT_CM09_DEMO_CURSED);
        break;
    case EIL_CM_DEMO_SERIOUS:
        EVENT_FLAG_ON(EVENT_CM01_DEMO_SERIOUS);
        EVENT_FLAG_ON(EVENT_CM09_DEMO_SERIOUS);
        break;
    }
}

// XBOX 0x000fb390 PC 0x004f8840
void GamePasthomeSceneInit(void)
{
    set_eileen_demo_flags();
    if (gamew.scene == SCENE_CM21_OLD_ROOM_302) {
        sgVec4 pos = { 259.541f, -700.0f, 456.057f, 0.0f };
        sgVec4 spd = { 0.0f, 0.0f, 0.0f, 0.0f };
        DropLiquid_BlackBloodFromGhost(pos, spd, 2.1f, 0, 0, 0);        /* it drips without end, from a height of 3.5 m */
    }

    sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_OFF);
    sgEMRenderStateRemoveLightAll();
    if (gamew.scene == SCENE_CM21_OLD_ROOM_302) {
        sgVec4 color;
        sgVec4 position;
        sgLightSetType(&cm21_light, SG_LIGHT_POINT);
        sgVectorSet(color, 1.0f, 1.0f, 0.8f, 1.0f);
        sgVectorSet(position, -260.0f, -120.0f, 30.0f, 1.0f);
        sgLightSetColor(&cm21_light, color);
        sgLightSetPosition(&cm21_light, position);
        sgLightSetFalloff(&cm21_light, 20.0f, 300.0f);
        sgEMRenderStateAddLight(&cm21_light);
        sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_ADD);
    }
}

// XBOX 0x000fb520 PC 0x004f89b0
void GamePasthomeExec(void)
{
    set_eileen_demo_flags();
    if (gamew.scene == SCENE_CM21_OLD_ROOM_302 && EVENT_FLAG_CHECK(EVENT_CM21_BOOK_TAKEN)) sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_OFF);
}

// XBOX 0x000fb590 PC 0x004f8a20
void GamePasthomeEnd(void)
{
    if (gamew.scene == SCENE_CM21_OLD_ROOM_302) sgEMRenderStateRemoveLightAll();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
