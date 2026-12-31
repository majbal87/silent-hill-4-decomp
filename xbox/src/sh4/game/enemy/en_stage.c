/* sh4/game/enemy/en_stage.c: what the enemies ask about the place they are in. The answers differ from stage to stage: they are in
   stages/en_stage_*.c, one file per stage; here is only the choice between them. A stage that is not named in a function has the general
   answer that stands before its `switch`. */
#include "enemy.h"
#include "gamemain.h"
#include "sys_sound.h"

/* nobody uses these two (the prototype has them too): how many scenes a stage has, and a number for each scene of each stage, one stage after the
   other: by its name, how many things stand there */
static const u8 scene_in_stage[GAME_STAGE_MAX] = { 0, 10, 50, 48, 86, 56, 24, 34, 25, 2, 11, 7, 4 };
static const u8 object_in_scene[357] = {
    /* 3LDK */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* SUBWAY */
    0, 4, 0, 1, 3, 0, 2, 0, 0, 0, 0, 0, 24, 8, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 7, 0, 0, 0, 1, 0, 7, 2, 2, 0, 0, 2, 24, 2, 0,
    0, 0, 0, 0, 1, 0, 2, 0, 0, 0,
    /* FOREST */
    0, 0, 7, 6, 0, 0, 3, 6, 0, 6, 5, 5, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 2, 3, 0,
    0, 0, 1, 0, 0, 0, 1, 0,
    /* WATER */
    0, 0, 0, 0, 1, 0, 4, 0, 3, 5, 20, 0, 0, 0, 0, 2, 0, 1, 0, 2, 20, 0, 0, 9, 1, 2, 2, 0, 0, 2, 12, 0, 0, 6, 14, 0, 0, 0, 0, 5,
    0, 0, 0, 20, 0, 0, 0, 1, 0, 4, 0, 3, 5, 20, 0, 0, 0, 0, 2, 0, 1, 0, 2, 0, 0, 0, 9, 1, 2, 2, 0, 0, 2, 12, 3, 1, 6, 14, 0, 0,
    0, 0, 1, 0, 0, 0,
    /* BUILDING */
    8, 5, 0, 5, 5, 3, 1, 0, 0, 13, 0, 0, 0, 15, 0, 0, 0, 5, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 2, 2, 0, 0, 0, 0,
    /* HOME */
    4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 4,
    /* HOSPITAL */
    1, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 6, 0, 0,
    /* PAST_HOME */
    0, 2, 0, 2, 1, 1, 0, 0, 0, 2, 1, 4, 0, 0, 3, 1, 1, 0, 1, 0, 0, 0, 2, 4, 0,
    /* LAST */
    0, 2,
    /* TUNNEL */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* SPIRAL */
    0, 0, 0, 0, 0, 0, 12,
    /* TEST */
    0, 0, 0, 1
};

void EnemyStageDataInit(void) {}
// XBOX 0x00072fc0 PC 0x0046f520
int EnemyNowStage(void) { return gamew.stage; }
// XBOX 0x00072fd0 PC 0x0046f530
int EnemyNowScene(void) { return gamew.scene; }

/* which floor of the stage a scene is on, or GHOST_FLOOR_ANY or GHOST_FLOOR_NONE. See EnemyManageMayAppearGhost */
// XBOX 0x00072fe0 PC 0x0046f540
int EnemyGetFloorNumber(int scene)
{
    int stage = EnemyNowStage();
    int r = GHOST_FLOOR_ANY;

    switch (stage) {
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayGetFloorNumber(scene); break;
    case GAME_STAGE_FOREST: r = EnemyStageForestGetFloorNumber(scene); break;
    case GAME_STAGE_WATER: r = EnemyStageWaterGetFloorNumber(scene); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingGetFloorNumber(scene); break;
    case GAME_STAGE_HOME: r = EnemyStageHomeGetFloorNumber(scene); break;
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalGetFloorNumber(scene); break;
    case GAME_STAGE_PAST_HOME: r = GHOST_FLOOR_NONE; break;
    }
    return r;
}

/* some scenes are divided by walls: which part pos is in */
// XBOX 0x00073040 PC 0x0046f5a0
int EnemyGetPartitionInScene(float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    switch (stage) {
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayGetPartitionInScene(pos, scene); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingGetPartitionInScene(pos, scene); break;
    }
    return r;
}

/* the height of the lowest floor */
// XBOX 0x00073080 PC 0x0046f5e0
float EnemyGetBottomHeightInScene(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int f = 0;                              /* XBOX: a whole number, a float on the PC. All heights the stages give are whole, so nothing is lost */

    switch (stage) {
    case GAME_STAGE_SUBWAY: f = EnemyStageSubwayGetBottomHeightInScene(scene); break;
    case GAME_STAGE_FOREST: f = EnemyStageForestGetBottomHeightInScene(scene); break;
    case GAME_STAGE_WATER: f = EnemyStageWaterGetBottomHeightInScene(scene); break;
    case GAME_STAGE_BUILDING: f = EnemyStageBuildingGetBottomHeightInScene(scene); break;
    case GAME_STAGE_HOME: f = EnemyStageHomeGetBottomHeightInScene(scene); break;
    case GAME_STAGE_HOSPITAL: f = EnemyStageHospitalGetBottomHeightInScene(scene); break;
    case GAME_STAGE_PAST_HOME: f = EnemyStagePastHomeGetBottomHeightInScene(scene); break;
    }
    return f;
}

/* the height below which something has fallen out of the world */
// XBOX 0x00073160 PC 0x0046f670
float EnemyGetAbyssHeightInScene(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int f = 0;                              /* XBOX: a whole number, a float on the PC. All heights the stages give are whole, so nothing is lost */

    switch (stage) {
    case GAME_STAGE_SUBWAY: f = EnemyStageSubwayGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_FOREST: f = EnemyStageForestGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_WATER: f = EnemyStageWaterGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_BUILDING: f = EnemyStageBuildingGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_HOME: f = EnemyStageHomeGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_HOSPITAL: f = EnemyStageHospitalGetAbyssHeightInScene(scene); break;
    case GAME_STAGE_PAST_HOME: f = EnemyStagePastHomeGetAbyssHeightInScene(scene); break;
    }
    return f;
}

/* 1: an enemy may be at pos. Only a place inside a wall is refused: what the stages say is not looked at (and it is always yes) */
// XBOX 0x00073240 PC 0x0046f700
int EnemyCheckInMovableRange(float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();

    if (EnemyClCheckInWall(pos)) return 0;
    switch (stage) {
    case GAME_STAGE_3LDK: EnemyStage3ldkCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_SUBWAY: EnemyStageSubwayCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_FOREST: EnemyStageForestCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_WATER: EnemyStageWaterCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_BUILDING: EnemyStageBuildingCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_HOME: EnemyStageHomeCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_HOSPITAL: EnemyStageHospitalCheckInMovableRangeInScene(pos, scene); return 1;
    case GAME_STAGE_LAST: EnemyStageLastCheckInMovableRangeInScene(pos, scene); return 1;
    }
    return 1;
}

/* 1: pos is in one of the boxes that enemies keep out of */
// XBOX 0x000739a0 PC 0x0046fed0
int EnemyCheckDoNotEnterAreaInScene(float *pos)
{
    EnemyAreaBox *pa;
    int n = 0;

    while ((pa = EnemyGetDoNotEnterAreaInScene(n))) {
        if (pos[0] > pa->x_mini && pos[0] < pa->x_max && pos[2] > pa->z_mini && pos[2] < pa->z_max
            && pos[1] > pa->y_mini && pos[1] < pa->y_max) return 1;
        n++;
    }
    return 0;
}

/* the scene's boxes one by one; 0: there are no more */
// XBOX 0x00073340 PC 0x0046f800
EnemyAreaBox *EnemyGetDoNotEnterAreaInScene(int index)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    EnemyAreaBox *pa = 0;

    switch (stage) {
    case GAME_STAGE_SUBWAY: pa = EnemyStageSubwayDoNotEnterArea(scene, index); break;
    case GAME_STAGE_BUILDING: pa = EnemyStageBuildingDoNotEnterArea(scene, index); break;
    case GAME_STAGE_HOSPITAL: pa = EnemyStageHospitalDoNotEnterArea(scene, index); break;
    case GAME_STAGE_PAST_HOME: pa = EnemyStagePastHomeDoNotEnterArea(scene, index); break;
    }
    return pa;
}

/* 1: something can float up from pos, as far as *height (y points down). height may be 0 */
// XBOX 0x000733c0 PC 0x0046f880
int EnemyMayBalloon(float *pos, float *height)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r;
    float dummy;
    float *outp = height ? height : &dummy;
    EnemyClHitResult *cres;
    sgVec4 tpos;

    r = -1;
    switch (stage) {
    case GAME_STAGE_WATER: r = EnemyStageWaterMayBalloon(pos, outp, scene); break;
    }
    if (r == -1) {
        cres = EnemyClHitResultTmpNew();
        sgVectorCopy(tpos, pos);
        tpos[1] -= 2000.0f;
        if (EnemyClCheckHitOnlyWall(cres, pos, tpos)) {
            float h;
            EnemyClHitResultGetPos(cres, tpos);
            h = tpos[1] + 200.0f;
            if (h < pos[1]) {
                *outp = h;
                r = 1;
            } else {
                r = 0;
            }
        } else {
            r = 1;
            *outp = pos[1] - 2000.0f;
        }
        EnemyClHitResultTmpDelete(cres);
    }
    return r;
}

// XBOX 0x000734a0 PC 0x0046f950
int EnemyMayShowShadowInScene(EnemyKind kind)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 1;

    switch (stage) {
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayMayShowShadowInScene(scene, kind); break;
    case GAME_STAGE_WATER: r = EnemyStageWaterMayShowShadowInScene(scene, kind); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingMayShowShadowInScene(scene, kind); break;
    }
    return r;
}

/* 1: something can grow out of a dead enemy here */
// XBOX 0x000734f0 PC 0x0046f9a0
int EnemyCanSproutInScene(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 1;

    switch (stage) {
    case GAME_STAGE_WATER: r = EnemyStageWaterCanSproutInScene(scene); break;
    }
    return r;
}

/* how long a ghost waits before it follows the player here; if the stage says less than 0: for ever */
// XBOX 0x00073510 PC 0x0046f9c0
float EnemyGetGhostWaitTime(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    float r = 0.0f;

    switch (stage) {
    case GAME_STAGE_WATER: r = EnemyStageWaterGetGhostWaitTime(scene); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingGetGhostWaitTime(scene); break;
    }
    if (r < 0.0f) r = 1.7014118e38f;
    return r;
}

// XBOX 0x00073560 PC 0x0046fa10
int EnemyCheckGhostTrap(float *dst, float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    switch (stage) {
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayCheckGhostTrap(dst, pos, scene); break;
    }
    return r;
}

/* for ghosts that go through walls */
// XBOX 0x00073590 PC 0x0046fa40
float EnemyGetWallThickness(float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    float r = 0.0f;

    switch (stage) {
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayGetWallThickness(pos, scene); break;
    case GAME_STAGE_FOREST: r = EnemyStageForestGetWallThickness(pos, scene); break;
    case GAME_STAGE_WATER: r = EnemyStageWaterGetWallThickness(pos, scene); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingGetWallThickness(pos, scene); break;
    case GAME_STAGE_HOME: r = EnemyStageHomeGetWallThickness(pos, scene); break;
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalGetWallThickness(pos, scene); break;
    }
    return r;
}

/* the axis of a round room (the water prison); 0: the room is not round */
// XBOX 0x00073630 PC 0x0046faf0
int EnemyGetCylinderCenterPos(float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    sgVectorClear(pos);
    switch (stage) {
    case GAME_STAGE_WATER: r = EnemyStageWaterGetCylinderCenterPos(pos, scene); break;
    }
    return r;
}

/* Gives 0 in the prototype too, where it is listed without parameters (the listing leaves out unused ones); the three here are what
   EnemyGhostStainConstruct hands over */
// XBOX 0x00073670 PC 0x00401010
int EnemyGetDrumCenterPos(float *center, float *line, float *pos) { return 0; }

// XBOX 0x00073680 PC 0x0046fb30
int EnemyGetDoorNumber(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    switch (stage) {
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalGetDoorNumber(scene); break;
    }
    return r;
}

/* a place in front of the scene's door number num, on the floor; pos[3] gets the direction */
// XBOX 0x000736a0 PC 0x0046fb50
void EnemyGetDoorPos(int num, float *pos)
{
    int *door;
    sgVec4 tpos;
    sgVec4 vec;
    EnemyClHitResult *cres;
    EnemyMeasureResult mres;
    float dir;

    door = GameSceneLinkGetDoorByIndex(EnemyNowScene(), num);
    GameSceneLinkDoorStartPosition(door, pos);
    sgVectorCopy(tpos, pos);
    tpos[1] -= 100.0f;
    if (EnemyMeasureFloor(&mres, tpos)) {
        sgVectorCopy(pos, mres.pos);
        sgVectorCopy(tpos, pos);
        tpos[1] -= 100.0f;
    }
    dir = GameSceneLinkDoorStartRotationAngleY(door);
    cres = EnemyClHitResultTmpNew();
    sgVu0SinCos(vec, dir);
    sgVector3Scale(vec, vec, -1000.0f);
    sgVector3Add(vec, tpos, vec);
    if (EnemyClCheckHitOnlyWall(cres, tpos, vec)) {     /* back against the door itself */
        EnemyClHitResultGetPos(cres, tpos);
        pos[0] = tpos[0];
        pos[2] = tpos[2];
    }
    EnemyClHitResultTmpDelete(cres);
    pos[3] = dir;
}

// XBOX 0x000737c0 PC 0x0046fca0
void EnemyDoorOpen(int num)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    switch (stage) {
    case GAME_STAGE_HOSPITAL: EnemyStageHospitalDoorOpen(scene, num); break;
    }
}

// XBOX 0x000737e0 PC 0x0046fcd0
void EnemyDoorClose(int num)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    switch (stage) {
    case GAME_STAGE_HOSPITAL: EnemyStageHospitalDoorClose(scene, num); break;
    }
}

// XBOX 0x00073800 PC 0x0046fd00
int EnemyIsDoorOpen(int num)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    switch (stage) {
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalIsDoorOpen(scene, num); break;
    }
    return r;
}

// XBOX 0x00073830 PC 0x0046fd30
int EnemyIsDoorClose(int num)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 1;

    switch (stage) {
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalIsDoorClose(scene, num); break;
    }
    return r;
}

/* the door the player came in by: its place, and as the result its direction */
// XBOX 0x00073860 PC 0x0046fd60
float EnemyGetPlayerAppearDoorPosAndRot(float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    float r = 0.0f;

    switch (stage) {
    case GAME_STAGE_FOREST: r = EnemyStageForestGetPlayerAppearDoorPosAndRot(pos, scene); break;
    case GAME_STAGE_WATER: r = EnemyStageWaterGetPlayerAppearDoorPosAndRot(pos, scene); break;
    }
    return r;
}
static int door_sound[7][2] = {             /* by the door's DOOR_MAT_..., then by EN_DOOR_SOUND_... */
    { 0, 0 }, { SE_STEEL_DOOR_OPEN, SE_STEEL_DOOR_CLOSE }, { SE_WOOD_DOOR_OPEN, SE_WOOD_DOOR_CLOSE },
    { SE_ELEVATOR_DOOR_OPEN, SE_ELEVATOR_DOOR_CLOSE }, { SE_LATTICE_DOOR_OPEN, SE_LATTICE_DOOR_CLOSE },
    { SE_BIG_DOOR_OPEN, SE_BIG_DOOR_CLOSE }, { SE_TRAIN_DOOR_OPEN, SE_TRAIN_DOOR_CLOSE }
};

/* its sound; type: an EN_DOOR_SOUND_... */
// XBOX 0x000738b0 PC 0x0046fda0
int EnemyGetPlayerAppearDoorSound(int type)
{
    int *door;
    int mat;
    int door_no = gamew.start_door;

    door = GameSceneLinkGetDoor(EnemyNowScene(), door_no);
    if (!door) return 0;
    mat = GameSceneLinkDoorMaterial(door);
    return door_sound[mat][type];
}

/* the places where things that enemies have robbed turn up again */
// XBOX 0x000738f0 PC 0x0046fde0
int EnemyGetLostItemPosNum(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r = 0;

    switch (stage) {
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingGetLostItemPosNum(scene); break;
    }
    return r;
}

// XBOX 0x00073910 PC 0x0046fe00
void EnemyGetLostItemPos(int num, float *pos)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    switch (stage) {
    case GAME_STAGE_BUILDING: EnemyStageBuildingGetLostItemPos(num, pos, scene); break;
    }
}

/* between a place in the scene and the same place in the whole stage */
// XBOX 0x00073940 PC 0x0046fe30
void EnemyTransToGlobalPos(float *global_pos, float *local_pos)
{
    sgVec4 ofs;
    GameGetMapOffset(ofs);
    sgVector3Add(global_pos, local_pos, ofs);
}

// XBOX 0x00073970 PC 0x0046fe80
void EnemyTransToLocalPos(float *local_pos, float *global_pos)
{
    sgVec4 ofs;
    GameGetMapOffset(ofs);
    sgVector3Sub(local_pos, global_pos, ofs);
}

/* 1: this texture (an EnemyTexIdentity) can be needed in the scene */
// XBOX 0x00073a10 PC 0x0046ff50
int EnemyCheckUseTexInStage(int texid)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();
    int r;

    switch (texid) {
    case EN_TEX_ID_COALTAR:
    case EN_TEX_ID_GHOSTSTAIN:
    case EN_TEX_ID_BLOODPOOL:
        return 1;
    }
    switch (stage) {
    case GAME_STAGE_3LDK: r = EnemyStage3ldkCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_SUBWAY: r = EnemyStageSubwayCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_FOREST: r = EnemyStageForestCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_WATER: r = EnemyStageWaterCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_BUILDING: r = EnemyStageBuildingCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_HOME: r = EnemyStageHomeCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_HOSPITAL: r = EnemyStageHospitalCheckUseTexInScene(texid, scene); break;
    case GAME_STAGE_LAST: r = EnemyStageLastCheckUseTexInScene(texid, scene); break;
    default: r = EnemyStageTestCheckUseTex(texid); break;
    }
    return r;
}

int EnemyStageTestCheckUseTex(int texid)
{
    int r = 1;

    switch (texid) {
    case EN_TEX_ID_CELL:
    case EN_TEX_ID_CELL2:
        r = 0;
        break;
    case EN_TEX_ID_EARTHWORM:
    case EN_TEX_ID_EARTHWORM2:
    case EN_TEX_ID_EARTHWORM3:
    case EN_TEX_ID_EARTHWORM4:
        r = 0;
        break;
    case EN_TEX_ID_FIRE:
    case EN_TEX_ID_FIRELIGHT:
        r = 0;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
