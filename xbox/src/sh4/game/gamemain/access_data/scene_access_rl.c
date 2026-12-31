/* sh4/game/gamemain/access_data/scene_access_rl.c: the ways out of the scenes of room 302, a list for each scene.
   Only tables, and nothing reads them: see scene_access.h. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c1a38, without the three numbers of sh4.h in front of them */
#include "sh4.h"
#include "scene_access.h"

static SceneAccess rl01[] = {
    { ACCESS_DOOR, 0, 2, 0, { -350.0f, 0.0f, 0.0f }, { -500.0f, 0.0f, 0.0f } },
    { ACCESS_DOOR, 0, 3, 0, { -500.0f, 0.0f, 300.0f }, { -350.0f, 0.0f, 300.0f } },
    { ACCESS_END }
};
static SceneAccess rl02[] = { { 0 } };
static SceneAccess rl03[] = { { 0 } };
static SceneAccess rl04[] = { { 0 } };
static SceneAccess rl05[] = { { 0 } };

SceneAccess *scene_access_rl[] = {
    0, rl01, rl02, rl03, rl04, rl05
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
