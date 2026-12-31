/* sh4/game/enemy/stages/en_stage_water.c: the water prison in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name, 31 for mz31.

   Each of the prison's three floors is a round of eight cells. Their doors lead to the round corridor outside (SCENE_MZ01_CORRIDOR_1F and the like),
   and in the middle is the room with the peepholes (SCENE_MZ03_MIDDLE_1F).

   The only ghost of the prison is the FAT, in the second half, and it stays in the scenes of floor 2. So some answers here are never used: the
   floors of the first half, the times to wait for a ghost, the round rooms, and how high something can float in scene 33. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"
#include "gamemain.h"
#include "player.h"

/* the first half of the game, by scene; 0: GHOST_FLOOR_ANY */
static char water_floor_number[44] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 6, 4, 1, 5, 5, 5, 5, 5, 0, 6, 6, 4
};

// XBOX 0x000c6560 PC 0x004c1c80
int EnemyStageWaterGetFloorNumber(int scene)
{
    int r;

    if (!StageInfoIsLatterHalf()) return water_floor_number[scene];
    r = GHOST_FLOOR_NONE;
    switch (scene) {
    case SCENE_MZ31_TOWER:
    case SCENE_MZ33_TOWER_TOP:
        r = 1;
        break;
    case SCENE_MZ32_WATER_WHEEL:
    case SCENE_MZ36_CELLAR:
    case SCENE_MZ37_CELLAR:
    case SCENE_MZ38_CELLAR_LOCK:
    case SCENE_MZ40_FAT:
        r = 2;
        break;
    }
    return r;
}

// XBOX 0x000c65c0 PC 0x004c1ce0
float EnemyStageWaterGetBottomHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case SCENE_MZ31_TOWER:
    case SCENE_MZ40_FAT:
        r = 1240.0f;
        break;
    }
    return r;
}

// XBOX 0x000c65f0 PC 0x004c1d00
float EnemyStageWaterGetAbyssHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case SCENE_MZ31_TOWER:
        r = 2000.0f;
        break;
    case SCENE_MZ32_WATER_WHEEL:
        r = 1760.0f;
        break;
    case SCENE_MZ40_FAT:
        r = 1240.0f;
        break;
    }
    return r;
}

int EnemyStageWaterCheckInMovableRangeInScene(float *pos, int scene) { return 1; }

// XBOX 0x000c6640 PC 0x004c1d40
int EnemyStageWaterMayBalloon(float *pos, float *height, int scene)
{
    int r = -1;                                         /* not known: EnemyMayBalloon finds it out */

    switch (scene) {
    case SCENE_MZ33_TOWER_TOP:
        *height = -800.0f;
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x000c6670 PC 0x004c1d60
int EnemyStageWaterMayShowShadowInScene(int scene, EnemyKind kind)
{
    int r = 1;

    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
    case SCENE_MZ11_CORRIDOR_2F:
    case SCENE_MZ21_CORRIDOR_3F:
    case 34:
        if (kind == ENEMY_KIND_HIL) r = 0;
        break;
    }
    return r;
}

int EnemyStageWaterCanSproutInScene(int scene) { return 1; }

// XBOX 0x000c66d0 PC 0x004c1dc0
float EnemyStageWaterGetGhostWaitTime(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case SCENE_MZ03_MIDDLE_1F:
    case SCENE_MZ13_MIDDLE_2F:
    case SCENE_MZ23_MIDDLE_3F:
        if (EnemyActionLevelNow() < ACTION_LEVEL_NORMAL) r = -1.0f;     /* on the easy level: never */
        break;
    }
    return r;
}

float EnemyStageWaterGetWallThickness(float *pos, int scene) { return METER(0.5f); }

/* For Walter in scene 31, who comes in after Henry through door 6, from scene 33 (EnemyKillerControlWait). When Henry has come another way Walter is
   there already, and nobody asks. */
// XBOX 0x000c6720 PC 0x004c1e00
float EnemyStageWaterGetPlayerAppearDoorPosAndRot(float *pos, int scene)
{
    int door_no;
    int *door;

    door_no = gamew.start_door;
    switch (door_no) {
    case 6:
        door = GameSceneLinkGetDoor(scene, door_no);
        GameSceneLinkDoorStartPosition(door, pos);
        return GameSceneLinkDoorStartRotationAngleY(door);
    }
    return 0.0f;
}

// XBOX 0x000c6760 PC 0x004c1e40
int EnemyStageWaterGetCylinderCenterPos(float *pos, int scene)
{
    int r = 0;

    sgVectorClear(pos);
    switch (scene) {
    case SCENE_MZ21_CORRIDOR_3F:
        r = 1;
        break;
    case SCENE_MZ31_TOWER:
        r = 1;
        pos[2] = -2320.0f;
        break;
    case SCENE_MZ33_TOWER_TOP:
        r = 1;
        pos[2] = -1440.0f;
        break;
    }
    return r;
}

// XBOX 0x000c67c0 PC 0x004c1e80
int EnemyStageWaterCheckUseTexInScene(int texid, int scene)
{
    int r = 0;

    switch (texid) {
    case EN_TEX_ID_CELL:
    case EN_TEX_ID_CELL2:
    case EN_TEX_ID_MUCUS:
    case EN_TEX_ID_CRUSH_HIL:
        r = 1;
        break;
    case EN_TEX_ID_EARTHWORM:
    case EN_TEX_ID_EARTHWORM2:
    case EN_TEX_ID_EARTHWORM3:
    case EN_TEX_ID_EARTHWORM4:
        if (scene == SCENE_MZ32_WATER_WHEEL) r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
