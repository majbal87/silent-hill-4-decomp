/* sh4/game/gamemain/access_data/scene_access_sb.c: the ways out of the scenes of the subway world, a list for each scene.
   Only tables, and nothing reads them: see scene_access.h. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c1ae0, without the three numbers of sh4.h in front of them */
#include "sh4.h"
#include "scene_access.h"

static SceneAccess sb01[] = {
    { ACCESS_PASSAGE, 0, 2, 0, { -500.0f, 0.0f, 800.0f }, { 500.0f, 0.0f, 1000.0f } },
    { ACCESS_DOOR, 0, 19, 0, { -3500.0f, 0.0f, -4800.0f }, { -3700.0f, 0.0f, -4800.0f } },
    { ACCESS_4, 0, 0, 0, { -3800.0f, 0.0f, -4500.0f }, { -3800.0f, 0.0f, -4300.0f } },
    { ACCESS_END }
};
static SceneAccess sb02[] = {
    { ACCESS_PASSAGE, 0, 1, 1, { 500.0f, 0.0f, -7700.0f }, { -500.0f, 0.0f, -7400.0f } },
    { ACCESS_DOOR, 0, 3, 0, { -500.0f, 0.0f, -2100.0f }, { -500.0f, 0.0f, -1900.0f } },
    { ACCESS_DOOR, 0, 3, 1, { -500.0f, 0.0f, -1700.0f }, { -500.0f, 0.0f, -1500.0f } },
    { ACCESS_PASSAGE, 0, 4, 0, { -500.0f, 0.0f, 200.0f }, { 500.0f, 0.0f, 0.0f } },
    { ACCESS_END }
};
static SceneAccess sb03[] = {
    { ACCESS_DOOR, 0, 2, 1, { 650.0f, 0.0f, 100.0f }, { 650.0f, 0.0f, -100.0f } },
    { ACCESS_DOOR, 0, 2, 2, { 650.0f, 0.0f, 400.0f }, { 650.0f, 0.0f, 200.0f } },
    { ACCESS_END }
};
static SceneAccess sb04[] = {
    { ACCESS_PASSAGE, 0, 2, 3, { 500.0f, 0.0f, -4400.0f }, { -700.0f, 0.0f, -3900.0f } },
    { ACCESS_PASSAGE, 0, 5, 0, { -700.0f, 0.0f, 4500.0f }, { 500.0f, 0.0f, 4300.0f } },
    { ACCESS_DOOR, 0, 7, 0, { 250.0f, 0.0f, -100.0f }, { 50.0f, 0.0f, -100.0f } },
    { ACCESS_DOOR, 0, 7, 1, { -150.0f, 0.0f, -100.0f }, { -350.0f, 0.0f, -100.0f } },
    { ACCESS_DOOR, 0, 7, 2, { 50.0f, 0.0f, 1200.0f }, { 250.0f, 0.0f, 1200.0f } },
    { ACCESS_DOOR, 0, 7, 3, { -350.0f, 0.0f, 1200.0f }, { -150.0f, 0.0f, 1200.0f } },
    { ACCESS_END }
};
static SceneAccess sb05[] = {
    { ACCESS_PASSAGE, 0, 4, 1, { 500.0f, 0.0f, -1900.0f }, { -700.0f, 0.0f, -1700.0f } },
    { ACCESS_END }
};
static SceneAccess sb07[] = {
    { ACCESS_PASSAGE, 0, 4, 2, { -50.0f, 800.0f, -3000.0f }, { 200.0f, 800.0f, -3700.0f } },
    { ACCESS_PASSAGE, 0, 4, 3, { -550.0f, 800.0f, -3000.0f }, { -250.0f, 800.0f, -3700.0f } },
    { ACCESS_PASSAGE, 0, 4, 4, { 200.0f, 800.0f, 4000.0f }, { -50.0f, 800.0f, 4500.0f } },
    { ACCESS_PASSAGE, 0, 4, 5, { -250.0f, 800.0f, 4000.0f }, { -550.0f, 800.0f, 4500.0f } },
    { ACCESS_PASSAGE, 0, 8, 0, { 2200.0f, 1200.0f, -5500.0f }, { 1800.0f, 1200.0f, -5000.0f } },
    { ACCESS_PASSAGE, 0, 9, 0, { -1000.0f, 1200.0f, -5500.0f }, { -1300.0f, 1200.0f, -5000.0f } },
    { ACCESS_PASSAGE, 0, 13, 0, { 3000.0f, 1000.0f, 6200.0f }, { 2800.0f, 1000.0f, 5300.0f } },
    { ACCESS_END }
};
static SceneAccess sb08[] = {
    { ACCESS_PASSAGE, 0, 7, 4, { 0.0f, 0.0f, -3100.0f }, { 400.0f, 0.0f, -2900.0f } },
    { ACCESS_DOOR, 0, 10, 0, { -50.0f, 0.0f, 6100.0f }, { 150.0f, 0.0f, 6100.0f } },
    { ACCESS_DOOR, 0, 16, 0, { -500.0f, 0.0f, 2500.0f }, { -500.0f, 0.0f, 2800.0f } },
    { ACCESS_DOOR, 0, 17, 0, { -500.0f, 0.0f, 700.0f }, { -500.0f, 0.0f, 1000.0f } },
    { ACCESS_DOOR, 0, 18, 2, { -500.0f, 0.0f, -3100.0f }, { -500.0f, 0.0f, -2800.0f } },
    { ACCESS_END }
};
static SceneAccess sb09[] = {
    { ACCESS_PASSAGE, 0, 7, 5, { -400.0f, 0.0f, -2600.0f }, { 0.0f, 0.0f, -2900.0f } },
    { ACCESS_DOOR, 0, 11, 0, { -150.0f, 0.0f, 6100.0f }, { 50.0f, 0.0f, 6100.0f } },
    { ACCESS_DOOR, 0, 16, 1, { 500.0f, 0.0f, 2800.0f }, { 500.0f, 0.0f, 2500.0f } },
    { ACCESS_DOOR, 0, 17, 1, { 500.0f, 0.0f, 1000.0f }, { 500.0f, 0.0f, 700.0f } },
    { ACCESS_DOOR, 0, 18, 3, { 500.0f, 0.0f, -2800.0f }, { 500.0f, 0.0f, -3100.0f } },
    { ACCESS_END }
};
static SceneAccess sb10[] = {
    { ACCESS_DOOR, 0, 8, 1, { 200.0f, 0.0f, -650.0f }, { 0.0f, 0.0f, -650.0f } },
    { ACCESS_3, 0, 12, 0, { -150.0f, 0.0f, 100.0f }, { 0.0f, 0.0f, 100.0f } },
    { ACCESS_END }
};
static SceneAccess sb11[] = {
    { ACCESS_DOOR, 0, 9, 1, { 0.0f, 0.0f, -650.0f }, { -200.0f, 0.0f, -650.0f } },
    { ACCESS_3, 0, 12, 1, { 0.0f, 0.0f, 50.0f }, { 200.0f, 0.0f, 50.0f } },
    { ACCESS_END }
};
static SceneAccess sb12[] = {
    { ACCESS_3, 0, 10, 1, { 950.0f, 0.0f, 200.0f }, { 1050.0f, 0.0f, 200.0f } },
    { ACCESS_3, 0, 11, 1, { -1600.0f, 0.0f, 200.0f }, { -1500.0f, 0.0f, 200.0f } },
    { ACCESS_DOOR, 0, 14, 0, { 3500.0f, 960.0f, 3600.0f }, { 3500.0f, 960.0f, 3400.0f } },
    { ACCESS_END }
};
static SceneAccess sb13[] = {
    { ACCESS_PASSAGE, 0, 7, 6, { -1800.0f, -700.0f, -300.0f }, { -1600.0f, -700.0f, 300.0f } },
    { ACCESS_PASSAGE, 0, 14, 1, { 1400.0f, 800.0f, 300.0f }, { 1300.0f, 800.0f, -300.0f } },
    { ACCESS_END }
};
static SceneAccess sb14[] = {
    { ACCESS_DOOR, 0, 12, 2, { -3200.0f, 0.0f, 50.0f }, { -3200.0f, 0.0f, 250.0f } },
    { ACCESS_PASSAGE, 0, 13, 1, { 6000.0f, 0.0f, -150.0f }, { 6300.0f, 0.0f, 500.0f } },
    { ACCESS_DOOR, 0, 23, 0, { 10800.0f, 0.0f, 500.0f }, { 10800.0f, 0.0f, -200.0f } },
    { ACCESS_END }
};
static SceneAccess sb15[] = {
    { ACCESS_DOOR, 0, 16, 2, { 50.0f, 0.0f, -50.0f }, { -50.0f, 0.0f, -50.0f } },
    { ACCESS_END }
};
static SceneAccess sb16[] = {
    { ACCESS_DOOR, 0, 17, 2, { 500.0f, 0.0f, -3800.0f }, { 300.0f, 0.0f, -3800.0f } },
    { ACCESS_DOOR, 0, 8, 2, { 750.0f, 0.0f, -3000.0f }, { 750.0f, 0.0f, -3200.0f } },
    { ACCESS_DOOR, 0, 17, 3, { -450.0f, 0.0f, -3800.0f }, { -650.0f, 0.0f, -3800.0f } },
    { ACCESS_DOOR, 0, 9, 2, { -950.0f, 0.0f, -3200.0f }, { -950.0f, 0.0f, -2900.0f } },
    { ACCESS_DOOR, 0, 15, 0, { -650.0f, 0.0f, -400.0f }, { -450.0f, 0.0f, -400.0f } },
    { ACCESS_END }
};
static SceneAccess sb17[] = {
    { ACCESS_DOOR, 0, 16, 3, { 250.0f, 0.0f, -400.0f }, { 550.0f, 0.0f, -400.0f } },
    { ACCESS_DOOR, 0, 16, 4, { -700.0f, 0.0f, -400.0f }, { -500.0f, 0.0f, -400.0f } },
    { ACCESS_DOOR, 0, 18, 0, { 550.0f, 0.0f, -3800.0f }, { 300.0f, 0.0f, -3800.0f } },
    { ACCESS_DOOR, 0, 18, 1, { -500.0f, 0.0f, -3800.0f }, { -700.0f, 0.0f, -3800.0f } },
    { ACCESS_DOOR, 0, 8, 3, { 750.0f, 0.0f, -1000.0f }, { 750.0f, 0.0f, -1300.0f } },
    { ACCESS_DOOR, 0, 9, 3, { -950.0f, 0.0f, -1300.0f }, { -950.0f, 0.0f, -1000.0f } },
    { ACCESS_END }
};
static SceneAccess sb18[] = {
    { ACCESS_DOOR, 0, 17, 4, { 300.0f, 0.0f, -400.0f }, { 500.0f, 0.0f, -400.0f } },
    { ACCESS_DOOR, 0, 17, 5, { -700.0f, 0.0f, -400.0f }, { -500.0f, 0.0f, -400.0f } },
    { ACCESS_DOOR, 0, 8, 4, { 750.0f, 0.0f, -1000.0f }, { 750.0f, 0.0f, -1300.0f } },
    { ACCESS_DOOR, 0, 9, 4, { -950.0f, 0.0f, -1300.0f }, { -950.0f, 0.0f, -1000.0f } },
    { ACCESS_END }
};
static SceneAccess sb19[] = {
    { ACCESS_DOOR, 0, 1, 2, { 350.0f, 0.0f, 400.0f }, { 550.0f, 0.0f, 400.0f } },
    { ACCESS_4, 0, 0, 0, { -100.0f, 0.0f, 400.0f }, { 100.0f, 0.0f, 400.0f } },
    { ACCESS_END }
};
static SceneAccess sb20[] = {
    { ACCESS_DOOR, 0, 14, 3, { 300.0f, 0.0f, 1900.0f } },
    { ACCESS_DOOR, 0, 19, 0, { 0.0f, 0.0f, 2300.0f } },
    { ACCESS_DOOR, 0, 21, 0, { 0.0f, 0.0f, -1800.0f } },
    { ACCESS_END }
};
static SceneAccess sb21[] = {
    { ACCESS_DOOR, 0, 20, 2, { 0.0f, 0.0f, 2300.0f } },
    { ACCESS_DOOR, 0, 22, 0, { 0.0f, 0.0f, -1700.0f } },
    { ACCESS_END }
};
static SceneAccess sb22[] = {
    { ACCESS_DOOR, 0, 21, 1, { 0.0f, 0.0f, 2300.0f } },
    { ACCESS_END }
};

SceneAccess *scene_access_sb[] = {
    0, sb01, sb02, sb03, sb04, sb05, 0, sb07, sb08, sb09, sb10, sb11, sb12, sb13, sb14, sb15, sb16, sb17, sb18, sb19,
    sb20, sb21, sb22, 0, 0, 0
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
