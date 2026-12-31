/* sh4/game/enemy/stages/en_stage_forest.c: the forest in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name, 19 for fr19. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"
#include "gamemain.h"

static sgVec4 fr19_start_pos = { 250.0f, 0.0f, 2800.0f, 3.14f };    /* [3]: the direction */

/* A "floor" is a part of the forest here. In the second half only number 3 matters, where the FLAMES of EN_FLA_TYPE_FIRE goes about: for the other ghosts
   EnemyManageMayAppearGhost names their scenes itself. */
// XBOX 0x000c5f40 PC 0x004c16b0
int EnemyStageForestGetFloorNumber(int scene)
{
    int r = GHOST_FLOOR_NONE;

    if (!StageInfoIsLatterHalf()) {
        switch (scene) {
        case SCENE_FR01_ARRIVAL:
        case 15:
        case 18:
            r = 1;
            break;
        }
    } else {
        switch (scene) {
        case 14:
        case 15:
        case 19:
            r = 1;
            break;
        case 11:
            r = 2;
            break;
        case 4:
        case 5:
        case SCENE_FR06_JASPERS_STONE:
        case 7:
        case 8:
            r = 3;
            break;
        case SCENE_FR20_HOUSE:
        case 21:
        case 22:
        case 24:
            r = 4;
            break;
        }
    }
    return r;
}

// XBOX 0x000c5fd0 PC 0x004c1740
float EnemyStageForestGetBottomHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 3:
    case 4:
    case 5:
    case 7:
    case 8:
        r = 640.0f;
        break;
    case 12:
        r = 20.0f;
        break;
    case 10:
    case 16:
        r = 30.0f;
        break;
    case 15:
        r = 40.0f;
        break;
    case 11:
    case SCENE_FR13_LOOP:
    case 14:
        r = 80.0f;
        break;
    }
    return r;
}

// XBOX 0x000c6080 PC 0x004c17c0
float EnemyStageForestGetAbyssHeightInScene(int scene) { return EnemyStageForestGetBottomHeightInScene(scene); }
int EnemyStageForestCheckInMovableRangeInScene(float *pos, int scene) { return 1; }
float EnemyStageForestGetWallThickness(float *pos, int scene) { return METER(0.5f); }

/* For Walter, who waits outside in the scenes 14, 15 and 19 and comes in after Henry (EnemyKillerControlWait). In scene 14 he always comes through
   door 17, from scene 15, also when Henry has used one of its other two doors, 16 and 25. If Henry has come through no door (0), scene 19 has a
   place for it; in the others pos stays as it is.
   In scene 15 Henry can come out of a hole. pos then stays 0, the scene's origin; that is half a meter from door 17, so Walter comes in there all
   the same. */
// XBOX 0x000c6090 PC 0x004c17d0
float EnemyStageForestGetPlayerAppearDoorPosAndRot(float *pos, int scene)
{
    float r = 0.0f;
    int door_no;
    int *door;

    door_no = gamew.start_door;
    switch (door_no) {
    case 16:
    case 25:
        door_no = 17;
    /* fall through */
    case 17:
    case 18:
        door = GameSceneLinkGetDoor(scene, door_no);
        GameSceneLinkDoorStartPosition(door, pos);
        return GameSceneLinkDoorStartRotationAngleY(door);
    default:
        if (scene == 19) {
            sgVectorCopy(pos, fr19_start_pos);
            r = fr19_start_pos[3];
        }
        break;
    }
    return r;
}

// XBOX 0x000c6130 PC 0x004c1870
int EnemyStageForestCheckUseTexInScene(int texid, int scene)
{
    int r = 0;

    switch (texid) {
    case EN_TEX_ID_MUCUS:
    case EN_TEX_ID_CRUSH_HIL:
        r = 1;
        break;
    case EN_TEX_ID_EARTHWORM:
    case EN_TEX_ID_EARTHWORM2:
    case EN_TEX_ID_EARTHWORM3:
    case EN_TEX_ID_EARTHWORM4:
        if (scene == 3) r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
