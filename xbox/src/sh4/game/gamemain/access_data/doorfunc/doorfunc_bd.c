/* sh4/game/gamemain/access_data/doorfunc/doorfunc_bd.c: the doors of the building world that do not simply open: the table of its locks, which
   lockdoor.c reads, and the doors of its two elevators.

   Some doors stand twice at the same place, under two numbers, and lead to two versions of a scene. An event flag decides which of the two opens. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c3428, without the three numbers of sh4.h in front of them */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_building0.h"
#include "game_misc_map.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h): for LDOOR_CONDITION pairs of an event flag and what
   it must be. The first row that keeps the door shut ends the search, so the second rows of doors 43 and 48 are never reached. */
LockDoor bd_stg_ld[44] = {
    { 4, LDOOR_CONDITION, EVENT_PLATE_OF_CHAOS_TAKEN, 1 },             /* the plate of chaos, which hung on it, is taken */
    { 3, LDOOR_UNLOCK_ITEM_USE, EVENT_BD_DOOR3_UNLOCKED, SCENE_BD07_PINNED_GHOST, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgBuilding0_msg_475_03, ITEM_GHOSTS_KEY },
    { 6, LDOOR_UNLOCK_ITEM_USE, EVENT_BD_DOOR6_UNLOCKED, 8, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock, (int)MsgBuilding0_msg_456_05,
      ITEM_ALBERT_SPORTS_KEY },
    /* When the newspaper in scene 20 has been read, event 3153 sets EVENT_BD_SCENE_28_OPEN. Until then doors 10 and 11 lead to scene 23, afterwards 35
       and 36 at the same places to scene 28. */
    { 10, LDOOR_CONDITION, EVENT_BD_SCENE_28_OPEN, 0 },
    { 11, LDOOR_CONDITION, EVENT_BD_SCENE_28_OPEN, 0 },
    { 35, LDOOR_CONDITION, EVENT_BD_SCENE_28_OPEN, 1 },
    { 36, LDOOR_CONDITION, EVENT_BD_SCENE_28_OPEN, 1 },
    { 12, LDOOR_CONDITION, EVENT_CLOCK_GOES, 1 },
    { 21, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_BD_DOOR21_UNLOCKED, 22, (int)MsgCommon_OpenKey, (int)MsgCommon_BacksideLock },
    /* The bar's door with the lock with numbers: 30 on the first visit, 32 on the second. */
    { 30, LDOOR_CONDITION, EVENT_LATTER_HALF, 0, EVENT_BD_LOCK_SOLVED, 1 },
    { 32, LDOOR_CONDITION, EVENT_LATTER_HALF, 1, EVENT_BD_LOCK_SOLVED_2, 1 },
    { 37, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 38, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 39, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 40, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 41, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 42, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 43, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 43, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 44, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 45, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 46, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 47, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 48, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 33, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 34, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 48, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 49, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 50, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 51, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 52, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 53, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 54, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 55, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 56, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 57, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 58, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 59, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 60, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 61, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 62, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 63, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 64, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { -1 }
};
static _EventDriver message_door = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd };

/* The doors of the shaft, scene 12: ELV0 and ELV1 are the two elevators, FLOOR0 is the lowest of the three floors. */
#define DOOR_ELV0_FLOOR2   17
#define DOOR_ELV1_FLOOR2   15                   /* from scene 3 ... */
#define DOOR_ELV1_FLOOR2_B 16                   /* ... and on the other side to scene 13 */
#define DOOR_ELV0_FLOOR1   20
#define DOOR_ELV0_FLOOR0   31
#define DOOR_ELV1_FLOOR0   25
#define DOOR_LADDER_A      22                   /* ladders down to scene 11 */
#define DOOR_LADDER_B      26

/* The doors of the shaft: those of the elevators open only while the elevator stands at that floor, and none while one moves. Two doors
   are ladders. For all others (65 to 68) the door is shut tight. Returns 1 if Henry may go through, -1 if not. */
// XBOX 0x000fee60 PC 0x004fca60
int ElvDoorCheckBD(int scene_no, int next_scene_no)
{
    int ret;
    sfWork MsgClose;

    MsgClose.pt = MsgBuilding0_elv_notopen;
    if (EVENT_FLAG_CHECK(EVENT_LIFT_MOVES)) return -1;
    switch (gamew.player_touch_door_no) {       /* ev_building0_elvflag[elevator][floor]: it stands there */
    case DOOR_ELV0_FLOOR2: ret = EVENT_FLAG_CHECK(ev_building0_elvflag[0][2]) ? 1 : -1; break;
    case DOOR_ELV1_FLOOR2:
    case DOOR_ELV1_FLOOR2_B: ret = EVENT_FLAG_CHECK(ev_building0_elvflag[1][2]) ? 1 : -1; break;
    case DOOR_ELV0_FLOOR1: ret = EVENT_FLAG_CHECK(ev_building0_elvflag[0][1]) ? 1 : -1; break;
    case DOOR_ELV0_FLOOR0: ret = EVENT_FLAG_CHECK(ev_building0_elvflag[0][0]) ? 1 : -1; break;
    case DOOR_ELV1_FLOOR0: ret = EVENT_FLAG_CHECK(ev_building0_elvflag[1][0]) ? 1 : -1; break;
    case DOOR_LADDER_A: return LadderCheckFunc(scene_no, next_scene_no);
    case DOOR_LADDER_B: return LadderCheckFunc(scene_no, next_scene_no);
    default:
        MsgClose.pt = MsgCommon_HardClose;
        ret = -1;
        break;
    }
    if (ret == -1) {
        EventDriverSetVal(&message_door, 0, MsgClose);
        EventDriverWakeUpEvent(&message_door, 0);
        miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_BLOCKED);
    } else {
        miscMapDoorSetHistory(gamew.stage, gamew.player_touch_door_no, DOOR_HISTORY_PASSED);
    }
    return ret;
}

/* Door 12, to the room of the clock. From now on the clock is no longer heard in the other scenes (game_building.c). */
// XBOX 0x000fefc0 PC 0x004fcc50
int DoorPassClockDoor(void)
{
    EVENT_FLAG_ON(EVENT_CLOCK_DOOR_PASSED);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
