/* sh4/game/gamemain/access_data/scene_start_rl.c: where the player stands when he comes into a scene of room 302: x, y, z and
   the angle he looks to. Only tables, and nothing reads them: see scene_access.h. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c2ea8, without the three numbers of sh4.h in front of them */
#include "sh4.h"
#include "sg_math.h"                      /* PI */
#include "scene_access.h"

static SceneStartPos rl01[] = {
    { 600.0f, -20.3f, 640.0f, PI },
};
static SceneStartPos rl02[] = {
    { 0.0f, -20.3f, 0.0f, 0.0f },
};
static SceneStartPos rl03[] = {
    { 0.0f, -20.3f, 0.0f, 0.0f },
};
static SceneStartPos rl04[] = {
    { 0.0f, -20.3f, 0.0f, 0.0f },
};
static SceneStartPos rl05[] = {
    { 0.0f, -20.3f, 0.0f, 0.0f },
};
static SceneStartPos rl06[] = { { 0 } };

SceneStartPos *scene_start_rl[] = {
    0, rl01, rl02, rl03, rl04, rl05, rl06
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
