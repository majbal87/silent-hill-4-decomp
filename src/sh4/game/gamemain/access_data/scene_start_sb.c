/* sh4/game/gamemain/access_data/scene_start_sb.c: where the player stands when he comes into a scene of the subway world: x, y, z and
   the angle he looks to. Only tables, and nothing reads them: see scene_access.h. */
#include "sh4.h"
#include "scene_access.h"

static SceneStartPos sb01[] = {
    { -6000.0f, 0.0f, 0.0f, 1.5707964f },
    { 0.0f, 0.0f, 700.0f, 3.1415927f },
    { -3600.0f, 0.0f, -4700.0f, 0.0f },
};
static SceneStartPos sb02[] = {
    { 0.0f, 0.0f, -7300.0f, 0.0f },
    { -300.0f, 0.0f, -2000.0f, 1.5707964f },
    { -300.0f, 0.0f, -1600.0f, 1.5707964f },
    { 0.0f, 0.0f, -200.0f, 3.1415927f },
};
static SceneStartPos sb03[] = {
    { 450.0f, 0.0f, 0.0f, -1.5707964f },
    { 450.0f, 0.0f, 300.0f, -1.5707964f },
};
static SceneStartPos sb04[] = {
    { -100.0f, 0.0f, -3500.0f, 0.0f },
    { -100.0f, 0.0f, 4100.0f, 3.1415927f },
    { 150.0f, 0.0f, -100.0f, 0.0f },
    { -250.0f, 0.0f, -100.0f, 0.0f },
    { 150.0f, 0.0f, 1200.0f, 3.1415927f },
    { -250.0f, 0.0f, 1200.0f, 3.1415927f },
};
static SceneStartPos sb05[] = {
    { -100.0f, 0.0f, -1500.0f, 0.0f },
};
static SceneStartPos sb06[] = { { 0 } };
static SceneStartPos sb07[] = {
    { 100.0f, 900.0f, -4100.0f, 3.1415927f },
    { -400.0f, 900.0f, -4100.0f, 3.1415927f },
    { 100.0f, 900.0f, 5200.0f, 0.0f },
    { -400.0f, 900.0f, 5200.0f, 0.0f },
    { 2000.0f, 900.0f, -4800.0f, 0.0f },
    { -1300.0f, 900.0f, -4700.0f, 0.0f },
    { 2600.0f, 900.0f, 6000.0f, -1.5707964f },
};
static SceneStartPos sb08[] = {
    { 150.0f, 0.0f, -3200.0f, 3.1415927f },
    { 0.0f, 0.0f, 6000.0f, 3.1415927f },
    { -400.0f, 0.0f, 2600.0f, 1.5707964f },
    { -400.0f, 0.0f, 850.0f, 1.5707964f },
    { -400.0f, 0.0f, -3000.0f, 1.5707964f },
};
static SceneStartPos sb09[] = {
    { -200.0f, 0.0f, -3200.0f, 3.1415927f },
    { 0.0f, 0.0f, 6000.0f, 3.1415927f },
    { 350.0f, 0.0f, 2700.0f, -1.5707964f },
    { 400.0f, 0.0f, 800.0f, -1.5707964f },
    { 400.0f, 0.0f, -3000.0f, -1.5707964f },
};
static SceneStartPos sb10[] = {
    { 75.0f, 0.0f, -500.0f, 0.0f },
    { -150.0f, 0.0f, 50.0f, 3.1415927f },
};
static SceneStartPos sb11[] = {
    { -75.0f, 0.0f, -500.0f, 0.0f },
    { 50.0f, 0.0f, 0.0f, 3.1415927f },
};
static SceneStartPos sb12[] = {
    { 1000.0f, 0.0f, 200.0f, 3.1415927f },
    { -1500.0f, 0.0f, 200.0f, 3.1415927f },
    { 3400.0f, 900.0f, 3500.0f, -1.5707964f },
};
static SceneStartPos sb13[] = {
    { -1500.0f, -650.0f, 200.0f, 1.5707964f },
    { 250.0f, 200.0f, 200.0f, -1.5707964f },
};
static SceneStartPos sb14[] = {
    { -3000.0f, 0.0f, 150.0f, 1.5707964f },
    { 6500.0f, 0.0f, 0.0f, 1.5707964f },
    { -600.0f, 0.0f, -4800.0f, 1.5707964f },
};
static SceneStartPos sb15[] = { { 0 } };
static SceneStartPos sb16[] = {
    { 600.0f, 0.0f, -3100.0f, -1.5707964f },
    { -750.0f, 0.0f, -3100.0f, 1.5707964f },
    { -550.0f, 0.0f, -500.0f, 3.1415927f },
    { 350.0f, 0.0f, -3700.0f, 0.0f },
    { -550.0f, 0.0f, -3700.0f, 0.0f },
};
static SceneStartPos sb17[] = {
    { 650.0f, 0.0f, -1100.0f, -1.5707964f },
    { -850.0f, 0.0f, -1100.0f, 1.5707964f },
    { 400.0f, 0.0f, -450.0f, 3.1415927f },
    { -550.0f, 0.0f, -450.0f, 3.1415927f },
    { 400.0f, 0.0f, -3700.0f, 0.0f },
    { -600.0f, 0.0f, -3700.0f, 0.0f },
};
static SceneStartPos sb18[] = {
    { 350.0f, 0.0f, -450.0f, 3.1415927f },
    { -650.0f, 0.0f, -450.0f, 3.1415927f },
    { 650.0f, 0.0f, -1100.0f, -1.5707964f },
    { -850.0f, 0.0f, -1100.0f, 1.5707964f },
};
static SceneStartPos sb19[] = {
    { 450.0f, 0.0f, 310.0f, 3.1415927f },
};
static SceneStartPos sb20[] = {
    { 0.0f, 0.0f, 0.0f, 3.1415927f },
    { 0.0f, 0.0f, 0.0f, 3.1415927f },
    { 0.0f, 0.0f, -1600.0f, 0.0f },
};
static SceneStartPos sb21[] = {
    { 0.0f, 0.0f, 2000.0f, 3.1415927f },
    { 0.0f, 0.0f, -1500.0f, 0.0f },
};
static SceneStartPos sb22[] = {
    { 0.0f, 0.0f, 2000.0f, 3.1415927f },
};
static SceneStartPos sb23[] = { { 0 } };
static SceneStartPos sb24[] = { { 0 } };
static SceneStartPos sb25[] = { { 0 } };

SceneStartPos *scene_start_sb[] = {
    0, sb01, sb02, sb03, sb04, sb05, sb06, sb07, sb08, sb09, sb10, sb11, sb12, sb13, sb14, sb15, sb16, sb17, sb18, sb19,
    sb20, sb21, sb22, sb23, sb24, sb25
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
