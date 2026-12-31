/* sh4/game/gamemain/access_data/scene_start_ie.c: where the player stands when he comes into a scene of the apartment world: x, y, z and
   the angle he looks to. Only tables, and nothing reads them: see scene_access.h. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c2c28, without the three numbers of sh4.h in front of them */
#include "sh4.h"
#include "sg_math.h"                      /* PI */
#include "scene_access.h"

static SceneStartPos ie01[] = {
    { 50.0f, 0.0f, 1200.0f, PI },
    { 1200.0f, 0.0f, 1050.0f, -(PI / 2.0f) },
    { -900.0f, 0.0f, 1050.0f, PI / 2.0f },
    { 1200.0f, -880.0f, 1050.0f, -(PI / 2.0f) },
    { -900.0f, -880.0f, 1050.0f, PI / 2.0f },
    { 3500.0f, -1760.0f, 2200.0f, PI / 2.0f },
    { 3500.0f, -1760.0f, 4933.0f, PI / 2.0f },
    { 3500.0f, -1760.0f, 8775.0f, PI / 2.0f },
    { 3200.0f, -1760.0f, 900.0f, 0.0f },
};
static SceneStartPos ie02[] = {
    { -2000.0f, 0.0f, -4650.0f, PI / 2.0f },
    { -150.0f, 0.0f, -3500.0f, PI / 2.0f },
    { -150.0f, 0.0f, -777.0f, PI / 2.0f },
    { -150.0f, 0.0f, 3050.0f, PI / 2.0f },
    { -466.0f, 0.0f, -4800.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie03[] = {
    { 2000.0f, 0.0f, 0.0f, -(PI / 2.0f) },
    { 200.0f, 0.0f, 1100.0f, -(PI / 2.0f) },
    { 200.0f, 0.0f, 3850.0f, -(PI / 2.0f) },
    { 650.0f, 0.0f, -150.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie04[] = {
    { 550.0f, 0.0f, 450.0f, -(PI / 2.0f) },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie05[] = {
    { 600.0f, 0.0f, 500.0f, -(PI / 2.0f) },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie06[] = {
    { 550.0f, 0.0f, 400.0f, -(PI / 2.0f) },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie07[] = {
    { -550.0f, 0.0f, 500.0f, PI / 2.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie08[] = {
    { -550.0f, 0.0f, 350.0f, PI / 2.0f },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie09[] = {
    { 400.0f, 0.0f, 1350.0f, PI },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie10[] = {
    { -150.0f, 0.0f, 1400.0f, PI },
    { 0.0f, 0.0f, 0.0f, 0.0f },
};
static SceneStartPos ie11[] = { { 0 } };
static SceneStartPos ie12[] = { { 0 } };
static SceneStartPos ie13[] = { { 0 } };
static SceneStartPos ie14[] = { { 0 } };
static SceneStartPos ie15[] = { { 0 } };
static SceneStartPos ie16[] = { { 0 } };
static SceneStartPos ie17[] = { { 0 } };
static SceneStartPos ie18[] = { { 0 } };
static SceneStartPos ie19[] = { { 0 } };
static SceneStartPos ie20[] = { { 0 } };
static SceneStartPos ie21[] = { { 0 } };
static SceneStartPos ie22[] = { { 0 } };
static SceneStartPos ie23[] = { { 0 } };

SceneStartPos *scene_start_ie[] = {
    0, ie01, ie02, ie03, ie04, ie05, ie06, ie07, ie08, ie09, ie10, ie11, ie12, ie13, ie14, ie15, ie16, ie17, ie18, ie19,
    ie20, ie21, ie22, ie23
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
