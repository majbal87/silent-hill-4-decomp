/* sh4/game/gamemain/access_data/scene_access_ie.c (file and names ours): the ways out of the scenes of the apartment world, a list for each scene.
   Only tables, and nothing reads them: see scene_access.h. The lists ie24 to ie34 are in no table; that they are there is known
   from the room they take (the hospital world has 34 scenes as well, so the file was likely a copy of its file). */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c1318, without the three numbers of sh4.h in front of them */
#include "sh4.h"
#include "scene_access.h"

static SceneAccess ie01[] = {
    { ACCESS_DOOR, 0, 2, 0, { 1400.0f, 0.0f, 1050.0f } },
    { ACCESS_DOOR, 0, 3, 0, { -1100.0f, 0.0f, 1050.0f } },
    { ACCESS_4, 0, 11, 0, { 1400.0f, -880.0f, 1050.0f } },
    { ACCESS_4, 0, 12, 0, { -1100.0f, -880.0f, 1050.0f } },
    { ACCESS_4, 0, 20, 0, { 3400.0f, -1760.0f, 2200.0f } },
    { ACCESS_4, 0, 21, 0, { 3400.0f, -1760.0f, 4933.0f } },
    { ACCESS_4, 0, 22, 0, { 3400.0f, -1760.0f, 8775.0f } },
    { ACCESS_4, 0, 23, 0, { 3200.0f, -1760.0f, 700.0f } },
    { ACCESS_4, 0, 0, 0, { 50.0f, 0.0f, 1400.0f } },
    { ACCESS_4, 0, 0, 0, { 1000.0f, 0.0f, 700.0f } },
    { ACCESS_END }
};
static SceneAccess ie02[] = {
    { ACCESS_DOOR, 0, 1, 1, { -2300.0f, 0.0f, -4650.0f } },
    { ACCESS_DOOR, 0, 4, 0, { -300.0f, 0.0f, -3500.0f } },
    { ACCESS_DOOR, 0, 5, 0, { -300.0f, 0.0f, -777.0f } },
    { ACCESS_DOOR, 0, 6, 0, { -300.0f, 0.0f, 3050.0f } },
    { ACCESS_DOOR, 0, 10, 0, { -466.0f, 0.0f, -5000.0f } },
    { ACCESS_END }
};
static SceneAccess ie03[] = {
    { ACCESS_DOOR, 0, 1, 2, { 2250.0f, 0.0f, 0.0f } },
    { ACCESS_DOOR, 0, 7, 0, { 400.0f, 0.0f, 1100.0f } },
    { ACCESS_DOOR, 0, 8, 0, { 400.0f, 0.0f, 3850.0f } },
    { ACCESS_DOOR, 0, 9, 0, { 650.0f, 0.0f, -300.0f } },
    { ACCESS_END }
};
static SceneAccess ie04[] = {
    { ACCESS_DOOR, 0, 2, 1, { 750.0f, 0.0f, 450.0f } },
    { ACCESS_END }
};
static SceneAccess ie05[] = {
    { ACCESS_DOOR, 0, 2, 2, { 800.0f, 0.0f, 500.0f } },
    { ACCESS_END }
};
static SceneAccess ie06[] = {
    { ACCESS_DOOR, 0, 2, 3, { 750.0f, 0.0f, 400.0f } },
    { ACCESS_END }
};
static SceneAccess ie07[] = {
    { ACCESS_DOOR, 0, 3, 1, { -750.0f, 0.0f, 500.0f } },
    { ACCESS_END }
};
static SceneAccess ie08[] = {
    { ACCESS_DOOR, 0, 3, 2, { -750.0f, 0.0f, 350.0f } },
    { ACCESS_END }
};
static SceneAccess ie09[] = {
    { ACCESS_DOOR, 0, 3, 3, { 400.0f, 0.0f, 1500.0f } },
    { ACCESS_END }
};
static SceneAccess ie10[] = {
    { ACCESS_DOOR, 0, 2, 4, { -150.0f, 0.0f, 1550.0f } },
    { ACCESS_END }
};
static SceneAccess ie11[] = { { 0 } };
static SceneAccess ie12[] = { { 0 } };
static SceneAccess ie13[] = { { 0 } };
static SceneAccess ie14[] = { { 0 } };
static SceneAccess ie15[] = { { 0 } };
static SceneAccess ie16[] = { { 0 } };
static SceneAccess ie17[] = { { 0 } };
static SceneAccess ie18[] = { { 0 } };
static SceneAccess ie19[] = { { 0 } };
static SceneAccess ie20[] = { { 0 } };
static SceneAccess ie21[] = { { 0 } };
static SceneAccess ie22[] = { { 0 } };
static SceneAccess ie23[] = { { 0 } };
static SceneAccess ie24[] = { { 0 } };
static SceneAccess ie25[] = { { 0 } };
static SceneAccess ie26[] = { { 0 } };
static SceneAccess ie27[] = { { 0 } };
static SceneAccess ie28[] = { { 0 } };
static SceneAccess ie29[] = { { 0 } };
static SceneAccess ie30[] = { { 0 } };
static SceneAccess ie31[] = { { 0 } };
static SceneAccess ie32[] = { { 0 } };
static SceneAccess ie33[] = { { 0 } };
static SceneAccess ie34[] = { { 0 } };

SceneAccess *scene_access_ie[] = {
    0, ie01, ie02, ie03, ie04, ie05, ie06, ie07, ie08, ie09, ie10, ie11, ie12, ie13, ie14, ie15, ie16, ie17, ie18, ie19,
    ie20, ie21, ie22, ie23
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
