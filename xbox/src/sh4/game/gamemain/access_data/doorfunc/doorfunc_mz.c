/* sh4/game/gamemain/access_data/doorfunc/doorfunc_mz.c: the locked doors of the water prison (a table that lockdoor.c reads), and the doors
   between its cells and the round corridors outside them, which lead somewhere else when a floor has been turned. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c45a8, without the three numbers of sh4.h in front of them */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_water0.h"
#include "game_misc_map.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h). Doors 14 and 42 stand at the same place: 14 is the one
   of the first visit, 42 that of the second. */
LockDoor mz_stg_ld[10] = {
    { 2, LDOOR_UNLOCK_ITEM_USE, EVENT_MZ_DOOR2_UNLOCKED, 34, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock, (int)MsgWater0_use_mz_upper_key,
      ITEM_MZ_UPPER_KEY },
    { 8, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_MZ35_DOOR_UNLOCKED, SCENE_MZ35_CELLAR_MIDDLE, (int)MsgCommon_OpenKey, (int)MsgWater0_100 },
    { 9, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_MZ_DOOR9_UNLOCKED, SCENE_MZ37_CELLAR, (int)MsgCommon_OpenKey, (int)MsgWater0_100 },
    { 10, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_MZ_DOOR10_UNLOCKED, SCENE_MZ36_CELLAR, (int)MsgCommon_OpenKey, (int)MsgWater0_100 },
    { 7, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_MZ_DOOR7_UNLOCKED, SCENE_MZ43_SECOND_START, (int)MsgCommon_OpenKey, (int)MsgWater0_100 },
    { 15, LDOOR_LOCK_MESSAGE, EVENT_ANDREW_ESCAPED, (int)MsgCommon_LockedKey },
    { 14, LDOOR_CONDITION, EVENT_LATTER_HALF, 0 },
    { 42, LDOOR_UNLOCK_ITEM_USE, EVENT_MZ_DOOR42_UNLOCKED, SCENE_MZ32_WATER_WHEEL, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgWater0_use_mz_generator_rooms_key, ITEM_UNDERGROUND_KEY },
    { 12, LDOOR_CONDITION, EVENT_MZ_LOCK_SOLVED, 1 },
    { -1 }
};
static _EventDriver mz02_locked = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_HardClose } };      /* not used */

/* The doors between the cells and the round corridors of the three upper floors (scenes 21, 11 and 1). Always returns -1: where a door leads
   depends on how the floor is turned, so the function sets the next scene itself. In the map's history a passage counts for the
   door that belonged to the cell before anything was turned. */
// XBOX 0x000ff180 PC 0x004fce20
int DoorCheckAtMz(int scene_no, int next_scene_no)
{
    int floor = GameWaterPrisonSceneToFloor(scene_no);
    int next_door_no;
    int is_locked;
    int door_no_for_history;
    int pos_no;
    int rot_n;

    next_scene_no = 0;
    /* from the corridor into a cell */
    if (scene_no == SCENE_MZ21_CORRIDOR_3F || scene_no == SCENE_MZ11_CORRIDOR_2F || scene_no == SCENE_MZ01_CORRIDOR_1F) {
        int door = gamew.player_touch_door_no;  /* MATCH: a local of its own; without it 69 bytes differ */
        next_scene_no = GameWaterGetNextSceneToRoom(door);
        next_door_no = GameWaterSceneToDoor(next_scene_no);
        door_no_for_history = next_door_no;
        is_locked = GameWaterIsLocked(next_scene_no);
    } else {                                    /* from a cell into the corridor */
        pos_no = GameWaterSceneToPos(floor, scene_no);
        rot_n = GameWaterGetFloorRot(floor);
        next_door_no = GameWaterPosToDoor(floor, pos_no);
        door_no_for_history = GameWaterPosToDoor(floor, (pos_no + rot_n) % 8);
        switch (floor) {
        case MZ_FLOOR_3F: next_scene_no = SCENE_MZ21_CORRIDOR_3F; break;
        case MZ_FLOOR_2F: next_scene_no = SCENE_MZ11_CORRIDOR_2F; break;
        case MZ_FLOOR_1F: next_scene_no = SCENE_MZ01_CORRIDOR_1F; break;
        }
        is_locked = GameWaterIsLocked(scene_no);
    }
    if (next_scene_no && next_door_no) {
        if (is_locked) {
            EventDriverWakeUpEventText(&ev_water0_locked, 0);
            miscMapDoorSetHistory(gamew.stage, door_no_for_history, DOOR_HISTORY_BLOCKED);
            DoorSeCallBroken(next_scene_no, next_door_no);
        } else {
            GameSetNextSceneDoor(next_scene_no, next_door_no);
            DoorSeCallOpenInstantly(DOOR_MAT_STEEL);
            DoorSeCallCloseReserve(DOOR_MAT_STEEL);
            miscMapDoorSetHistory(gamew.stage, door_no_for_history, DOOR_HISTORY_PASSED);
        }
    }
    return -1;
}

/* Door 3, between scenes 34 and 40. In the second half of the game it must be unlocked once, from scene 40. */
// XBOX 0x000ff2c0 PC 0x004fcf70
int DoorCheckAtMz34(int scene_no, int next_scene_no)
{
    static LockDoor door_34 = {
        3, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_MZ_DOOR3_UNLOCKED, SCENE_MZ40_FAT, (int)MsgCommon_OpenKey, (int)MsgCommon_BacksideLock
    };
    if (EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) return LockDoorUnlockOnesideTouch(&door_34, scene_no);
    return 1;
}

/* What Henry says at the lock with numbers in scene 38: too dark, right, wrong. Nothing uses these three (ev_water0_etc.c has the lock). */
_EventDriver ev_water0_password_dark = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_281_01 } };
_EventDriver ev_water0_password_ok = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_281_02 } };
_EventDriver ev_water0_password_ng = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_281_03 } };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
