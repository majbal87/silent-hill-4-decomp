/* sh4/game/enemy/stages/en_stage_subway.c: the subway in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name, 7 for sb07. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"
#include "gamemain.h"

/* The floor of each scene; 0: GHOST_FLOOR_ANY, -1: GHOST_FLOOR_NONE. In the first half of the game EnemyManageMayAppearGhost goes by rules of its
   own; the first table only counts at the end of that half, when EnemyManageStageEnemyDestroy asks which ghosts may stay where they are. */
static char subway_floor_number[26] = {
    0, -1, 1, -1, 1, 1, -1, 2, 2, 2, -1, 2, 2, 4, 3, -1, 2, -1, 2, -1, 3, 2, 3, 3, -1, 1
};
static char subway_floor_number_l[26] = {               /* in the second half */
    0, -1, -1, 1, 1, -1, -1, -1, -1, 1, -1, -1, 2, -1, 2, 1, 1, 1, -1, -1, 1, 1, 2, -1, -1, 1
};
static EnemyAreaBox do_not_enter_sb07 = { 2400.0f, 0.0f, 5000.0f, 6000.0f, 2000.0f, 6200.0f };
static EnemyAreaBox do_not_enter_sb14 = { 4400.0f, -2000.0f, -200.0f, 6200.0f, 2000.0f, 500.0f };
static EnemyAreaBox do_not_enter_sb09 = { 500.0f, -1000.0f, -2200.0f, 1000.0f, 0.0f, 2000.0f };
static EnemyAreaBox do_not_enter_sb09b = { 500.0f, -1000.0f, -6200.0f, 1000.0f, 0.0f, -5600.0f };
static EnemyAreaBox do_not_enter_sb08 = { -1000.0f, -1000.0f, -2200.0f, -500.0f, 0.0f, 2000.0f };

/* BUG (original): a ghost that is in no scene has 99 (MANAGE_SCENE_NOWHERE), far behind the end of the tables. Both times a 68 stands there. No scene
   has that floor, so it opens none; only where EnemyManageEntry asks about 99 itself is the answer yes, in the second half. That does no harm. */
// XBOX 0x000c63b0 PC 0x004c1ae0
int EnemyStageSubwayGetFloorNumber(int scene)
{
    if (!StageInfoIsLatterHalf()) return subway_floor_number[scene];
    return subway_floor_number_l[scene];
}

// XBOX 0x000c63e0 PC 0x004c1b10
int EnemyStageSubwayGetPartitionInScene(float *pos, int scene)
{
    int r = 0;

    switch (scene) {
    case SCENE_SB07_ESCALATOR_TOP:
        if (pos[2] < 3700.0f) r = 0;
        else r = 1;
        break;
    case SCENE_SB13_ESCALATOR:
        if (pos[2] < 0.0f) r = 0;
        else r = 1;
        break;
    }
    return r;
}

// XBOX 0x000c6420 PC 0x004c1b60
float EnemyStageSubwayGetBottomHeightInScene(int scene)
{
    float h = 0.0f;

    switch (scene) {
    case SCENE_SB07_ESCALATOR_TOP:
        h = 933.0f;
        break;
    }
    return h;
}

float EnemyStageSubwayGetAbyssHeightInScene(int scene)
{
    float h = 0.0f;

    switch (scene) {
    case SCENE_SB07_ESCALATOR_TOP:
        h = 933.0f;
        break;
    }
    return h;
}

int EnemyStageSubwayCheckInMovableRangeInScene(float *pos, int scene) { return 1; }

// XBOX 0x000c6450 PC 0x004c1b80
EnemyAreaBox *EnemyStageSubwayDoNotEnterArea(int scene, int index)
{
    EnemyAreaBox *pa = 0;

    switch (scene) {
    case SCENE_SB07_ESCALATOR_TOP:
        if (index == 0) pa = &do_not_enter_sb07;
        break;
    case SCENE_SB14_TRAIN:
    case SCENE_SB22_TRAIN_MOVED:
        if (index == 0) pa = &do_not_enter_sb14;
        break;
    case 9:
    case SCENE_SB21_TRAIN_OPEN:
        if (index == 0) pa = &do_not_enter_sb09;
        else if (index == 1) pa = &do_not_enter_sb09b;
        break;
    case 8:
        if (index == 0) pa = &do_not_enter_sb08;
        break;
    }
    return pa;
}

int EnemyStageSubwayMayShowShadowInScene(int scene, EnemyKind kind) { return 1; }
int EnemyStageSubwayCheckGhostTrap(float *dst, float *pos, int scene) { return 0; }

// XBOX 0x000c64e0 PC 0x004c1c10
float EnemyStageSubwayGetWallThickness(float *pos, int scene)
{
    float t = METER(0.05f);

    switch (scene) {
    case 8:
    case 9:
        t = METER(0.02f);
        break;
    }
    return t;
}

// XBOX 0x000c6510 PC 0x004c1c30
int EnemyStageSubwayCheckUseTexInScene(int texid, int scene)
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
        switch (scene) {
        case 5:
        case SCENE_SB14_TRAIN:
        case SCENE_SB22_TRAIN_MOVED:
            r = 1;
            break;
        }
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
