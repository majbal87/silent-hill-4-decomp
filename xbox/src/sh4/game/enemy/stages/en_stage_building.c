/* sh4/game/enemy/stages/en_stage_building.c: the building world in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name, 17 for bd17. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"
#include "gamemain.h"
#include "player.h"

/* the places for EnemyStageBuildingDoNotEnterArea; the names tell the scene */
static EnemyAreaBox do_not_enter_bd01 = { -3000.0f, -5000.0f, 600.0f, 2000.0f, 5000.0f, 3000.0f };
static EnemyAreaBox do_not_enter_bd04a = { -880.0f, -500.0f, -300.0f, -540.0f, 0.0f, 300.0f };
static EnemyAreaBox do_not_enter_bd04b = { 2700.0f, -2000.0f, 0.0f, 3000.0f, 0.0f, 300.0f };
static EnemyAreaBox do_not_enter_bd04c = { 2700.0f, -2000.0f, -3700.0f, 3000.0f, 0.0f, -3350.0f };
static EnemyAreaBox do_not_enter_bd17a = { -800.0f, 0.0f, -2300.0f, 800.0f, 100.0f, -600.0f };
static EnemyAreaBox do_not_enter_bd17b = { -160.0f, -800.0f, -600.0f, 900.0f, 800.0f, -250.0f };
/* where the things lie that enemies have robbed and lost */
static const sgVec4 bd02_lost_item_pos[2] = { { -400.0f, 0.0f, 800.0f, 0.0f }, { -250.0f, 0.0f, 830.0f, 0.0f } };
static const sgVec4 bd18_lost_item_pos[3] = {
    { -7350.0f, 0.0f, -20.0f, 0.0f }, { -7200.0f, 0.0f, 100.0f, 0.0f }, { -7250.0f, 0.0f, -120.0f, 0.0f }
};

/* It decides nothing: EnemyManageMayAppearGhost names the scenes of every ghost of the building itself. */
// XBOX 0x000c5b90 PC 0x004c1350
int EnemyStageBuildingGetFloorNumber(int scene)
{
    int r = GHOST_FLOOR_NONE;

    if (!StageInfoIsLatterHalf()) {
        switch (scene) {
        case SCENE_BD07_PINNED_GHOST:
        case 10:
        case 13:
        case 16:
        case 20:
        case 26:
            r = 1;
            break;
        }
    } else {
        switch (scene) {
        case SCENE_BD07_PINNED_GHOST:
        case 10:
        case 23:
        case 28:
            r = 1;
            break;
        case 2:
        case SCENE_BD03_SCRATCH:
        case 8:
        case 16:
        case 22:
            r = 2;
            break;
        }
    }
    return r;
}

// XBOX 0x000c5c30 PC 0x004c13f0
int EnemyStageBuildingGetPartitionInScene(float *pos, int scene)
{
    int r = 0;

    switch (scene) {
    case SCENE_BD03_SCRATCH:
        if (pos[1] < 800.0f) r = 0;
        else if (pos[2] > 2400.0f) r = 2;
        else r = 1;
        break;
    }
    return r;
}

// XBOX 0x000c5c70 PC 0x004c1430
float EnemyStageBuildingGetBottomHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case SCENE_BD17_WHEELCHAIRS:
    case 20:
        r = 800.0f;
        break;
    case 1:
    case SCENE_BD03_SCRATCH:
    case 19:
    case 21:
    case 22:
        r = 1600.0f;
        break;
    case 2:
    case 10:
        r = 2400.0f;
        break;
    case 27:
        r = 6400.0f;
        break;
    case 11:
        r = 40.0f;
        break;
    case 24:
        r = 320.0f;
        break;
    }
    return r;
}

// XBOX 0x000c5d40 PC 0x004c14c0
float EnemyStageBuildingGetAbyssHeightInScene(int scene) { return EnemyStageBuildingGetBottomHeightInScene(scene); }
int EnemyStageBuildingCheckInMovableRangeInScene(float *pos, int scene) { return 1; }

// XBOX 0x000c5d50 PC 0x004c14d0
EnemyAreaBox *EnemyStageBuildingDoNotEnterArea(int scene, int index)
{
    EnemyAreaBox *pa = 0;

    switch (scene) {
    case 1:                                 /* until event 35, a demo there, is over; after it more Gumheads come */
        if (index == 0 && !EVENT_FLAG_CHECK(EVENT_BD01_DEMO_OVER) && !StageInfoIsLatterHalf()) pa = &do_not_enter_bd01;
        break;
    case 4:
        switch (index) {
        case 0:
            pa = &do_not_enter_bd04a;
            break;
        case 1:
            pa = &do_not_enter_bd04b;
            break;
        case 2:
            pa = &do_not_enter_bd04c;
            break;
        }
        break;
    case SCENE_BD17_WHEELCHAIRS:
        if (index == 0) pa = &do_not_enter_bd17a;
        else if (index == 1 && StageInfoIsLatterHalf()) pa = &do_not_enter_bd17b;
        break;
    }
    return pa;
}

// XBOX 0x000c5de0 PC 0x004c1560
int EnemyStageBuildingMayShowShadowInScene(int scene, EnemyKind kind)
{
    int r = 1;

    switch (scene) {
    case 11:
    case SCENE_BD14_BAR:
        if (kind == ENEMY_KIND_HIL) r = 0;
        break;
    }
    return r;
}

// XBOX 0x000c5e00 PC 0x004c1580
float EnemyStageBuildingGetGhostWaitTime(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 8:
        r = 30.0f;
        break;
    case 10:
        r = 10.0f;
        break;
    case 16:
        if (!StageInfoIsLatterHalf()) {     /* only after event 2251, in which the camera turns to a place high up */
            if (EVENT_FLAG_CHECK(EVENT_BD16_LOOKED_UP)) r = 10.0f;
            else r = -1.0f;
        }
        break;
    }
    return r;
}

// XBOX 0x000c6710 PC 0x004c15d0
float EnemyStageBuildingGetWallThickness(float *pos, int scene) { return METER(0.5f); }

// XBOX 0x000c5e70 PC 0x004c15e0
int EnemyStageBuildingGetLostItemPosNum(int scene)
{
    int r = 0;

    switch (scene) {
    case 2:
        r = 2;
        break;
    case SCENE_BD18_ARRIVAL:
        r = 3;
        break;
    }
    return r;
}

// XBOX 0x000c5e90 PC 0x004c1600
void EnemyStageBuildingGetLostItemPos(int num, float *pos, int scene)
{
    switch (scene) {
    case 2:
        sgVectorCopy(pos, (float *)bd02_lost_item_pos[num]);
        break;
    case SCENE_BD18_ARRIVAL:
        sgVectorCopy(pos, (float *)bd18_lost_item_pos[num]);
        break;
    default:
        sgVectorClear(pos);
        break;
    }
}

// XBOX 0x000c5ef0 PC 0x004c1660
int EnemyStageBuildingCheckUseTexInScene(int texid, int scene)
{
    int r = 0;

    switch (texid) {
    case EN_TEX_ID_MUCUS:
    case EN_TEX_ID_CRUSH_HIL:
        r = 1;
        break;
    case EN_TEX_ID_FLAME1:
    case EN_TEX_ID_FLAME2:
        switch (scene) {
        case 16:
        case 21:
            r = 1;
            break;
        }
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
