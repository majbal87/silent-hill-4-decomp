/* sh4/game/enemy/stages/en_stage_water.c: the water prison in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name, 31 for mz31.

   Each of the prison's three floors is a round of eight cells with two rooms inside it: a large one onto which the cells open (scenes 1, 11, 21), and
   in the middle of that the one with the peepholes (3, 13, 23).

   The only ghost of the prison is the FAT, in the second half, and it stays in the scenes of floor 2. So some answers here are never used: the
   floors of the first half, the times to wait for a ghost, the round rooms, and how high something can float in scene 33. */
#include "enemy.h"
#include "gamemain.h"
#include "player.h"

/* the first half of the game, by scene; 0: GHOST_FLOOR_ANY */
static char water_floor_number[44] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 6, 4, 1, 5, 5, 5, 5, 5, 0, 6, 6, 4
};

// PC 0x004c1c80
int EnemyStageWaterGetFloorNumber(int scene)
{
    int r;

    if (!StageInfoIsLatterHalf()) return water_floor_number[scene];
    r = GHOST_FLOOR_NONE;
    switch (scene) {
    case 31:
    case 33:
        r = 1;
        break;
    case 32:
    case 36:
    case 37:
    case 38:
    case 40:
        r = 2;
        break;
    }
    return r;
}

// PC 0x004c1ce0
float EnemyStageWaterGetBottomHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 31:
    case 40:
        r = 1240.0f;
        break;
    }
    return r;
}

// PC 0x004c1d00
float EnemyStageWaterGetAbyssHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 31:
        r = 2000.0f;
        break;
    case 32:
        r = 1760.0f;
        break;
    case 40:
        r = 1240.0f;
        break;
    }
    return r;
}

int EnemyStageWaterCheckInMovableRangeInScene(float *pos, int scene) { return 1; }

// PC 0x004c1d40
int EnemyStageWaterMayBalloon(float *pos, float *height, int scene)
{
    int r = -1;                                         /* not known: EnemyMayBalloon finds it out */

    switch (scene) {
    case 33:
        *height = -800.0f;
        r = 1;
        break;
    }
    return r;
}

// PC 0x004c1d60
int EnemyStageWaterMayShowShadowInScene(int scene, EnemyKind kind)
{
    int r = 1;

    switch (scene) {
    case 1:
    case 11:
    case 21:
    case 34:
        if (kind == ENEMY_KIND_HIL) r = 0;
        break;
    }
    return r;
}

int EnemyStageWaterCanSproutInScene(int scene) { return 1; }

// PC 0x004c1dc0
float EnemyStageWaterGetGhostWaitTime(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 3:
    case 13:
    case 23:
        if (EnemyActionLevelNow() < 2) r = -1.0f;       /* on the easy level (1): never */
        break;
    }
    return r;
}

float EnemyStageWaterGetWallThickness(float *pos, int scene) { return METER(0.5f); }

/* For Walter in scene 31, who comes in after Henry through door 6, from scene 33 (EnemyKillerControlWait). When Henry has come another way Walter is
   there already, and nobody asks. */
// PC 0x004c1e00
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

// PC 0x004c1e40
int EnemyStageWaterGetCylinderCenterPos(float *pos, int scene)
{
    int r = 0;

    sgVectorClear(pos);
    switch (scene) {
    case 21:
        r = 1;
        break;
    case 31:
        pos[2] = -2320.0f;
        r = 1;
        break;
    case 33:
        pos[2] = -1440.0f;
        r = 1;
        break;
    }
    return r;
}

// PC 0x004c1e80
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
        if (scene == 32) r = 1;
        break;
    }
    return r;
}
