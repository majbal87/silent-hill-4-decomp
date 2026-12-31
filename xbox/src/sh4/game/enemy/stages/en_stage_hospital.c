/* sh4/game/enemy/stages/en_stage_hospital.c: the hospital in answer to the questions of en_stage.c. What each question means stands there;
   `scene` is the number in a scene's name. In the corridor with the 22 doors the Wheelmen (en_wheel.c) open and close them. */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "enemy.h"
#include "gamemain.h"           /* SCENE_... */
#include "ev_hospital0.h"

static EnemyAreaBox do_not_enter_hs04 = { -800.0f, -1000.0f, 2900.0f, 200.0f, 400.0f, 4000.0f };
static EnemyAreaBox do_not_enter_hs30a = { -500.0f, -800.0f, -500.0f, -250.0f, 0.0f, 5000.0f };
static EnemyAreaBox do_not_enter_hs30b = { 224.0f, -800.0f, 283.0f, 389.0f, 0.0f, 361.0f };

/* It decides nothing: only ghosts have a use for floors, and there are none in the hospital. */
// XBOX 0x000c61f0 PC 0x004c1940
int EnemyStageHospitalGetFloorNumber(int scene)
{
    int r = GHOST_FLOOR_NONE;

    switch (scene) {
    case SCENE_HS01_ARRIVAL:
    case 3:
    case 23:
    case 33:
    case 34:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x000c6240 PC 0x004c1990
float EnemyStageHospitalGetBottomHeightInScene(int scene)
{
    float r = 0.0f;

    switch (scene) {
    case 18:
        r = 500.0f;
        break;
    case 34:
        r = 2620.0f;
        break;
    }
    return r;
}
float EnemyStageHospitalGetAbyssHeightInScene(int scene) { return EnemyStageHospitalGetBottomHeightInScene(scene); }

int EnemyStageHospitalCheckInMovableRangeInScene(float *pos, int scene) { return 1; }

// XBOX 0x000c6280 PC 0x004c19c0
EnemyAreaBox *EnemyStageHospitalDoNotEnterArea(int scene, int index)
{
    EnemyAreaBox *pa = 0;

    switch (scene) {
    case SCENE_HS04_LIFT:
        if (index == 0) pa = &do_not_enter_hs04;
        break;
    case 30:
        switch (index) {
        case 0:
            pa = &do_not_enter_hs30a;
            break;
        case 1:
            pa = &do_not_enter_hs30b;
            break;
        }
        break;
    }
    return pa;
}

float EnemyStageHospitalGetWallThickness(float *pos, int scene) { return METER(0.5f); }

// XBOX 0x000c62c0 PC 0x004c1a00
int EnemyStageHospitalGetDoorNumber(int scene)
{
    int r = 0;

    switch (scene) {
    case SCENE_HS32_CORRIDOR:
        r = 22;
        break;
    }
    return r;
}

// XBOX 0x000c62e0 PC 0x004c1a20
void EnemyStageHospitalDoorOpen(int scene, int num)
{
    switch (scene) {
    case SCENE_HS32_CORRIDOR:
        ev_hospital0_hs32_door_open(ev_hospital0_hs32_door_get_obj(num));
        break;
    }
}

// XBOX 0x000c6300 PC 0x004c1a40
void EnemyStageHospitalDoorClose(int scene, int num)
{
    switch (scene) {
    case SCENE_HS32_CORRIDOR:
        ev_hospital0_hs32_door_close(ev_hospital0_hs32_door_get_obj(num));
        break;
    }
}

// XBOX 0x000c6320 PC 0x004c1a60
int EnemyStageHospitalIsDoorOpen(int scene, int num)
{
    int r = 0;

    switch (scene) {
    case SCENE_HS32_CORRIDOR:
        r = ev_hospital0_hs32_is_door_open(ev_hospital0_hs32_door_get_obj(num));
        break;
    }
    return r;
}

// XBOX 0x000c6340 PC 0x004c1a80
int EnemyStageHospitalIsDoorClose(int scene, int num)
{
    int r = 1;

    switch (scene) {
    case SCENE_HS32_CORRIDOR:
        r = ev_hospital0_hs32_is_door_close(ev_hospital0_hs32_door_get_obj(num));
        break;
    }
    return r;
}

// XBOX 0x000c6360 PC 0x004c1aa0
int EnemyStageHospitalCheckUseTexInScene(int texid, int scene)
{
    int r = 0;

    switch (texid) {
    case EN_TEX_ID_CELL:
    case EN_TEX_ID_CELL2:
    case EN_TEX_ID_MUCUS:
    case EN_TEX_ID_CRUSH_HIL:
        r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
