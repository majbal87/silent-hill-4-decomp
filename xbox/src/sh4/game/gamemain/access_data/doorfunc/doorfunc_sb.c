/* sh4/game/gamemain/access_data/doorfunc/doorfunc_sb.c: the doors of the subway that do not simply open: the table of its locks, which lockdoor.c
   reads.

   Many doors, and ways on without a door, stand two or three times at the same place, under different numbers, and lead to different versions of a
   scene. Event flags decide which one is open:
     scenes 4, 25, 20    the same place before EVENT_SB13_REACHED, after it, and in the second half of the game (EVENT_LATTER_HALF)
     scenes 9, 21        before and after EVENT_SB15_BUTTON_PRESSED
     scenes 14, 22       before and after EVENT_SB_TRAIN_MOVED */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c47e8, without the three numbers of sh4.h in front of them */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_subway0.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h): for LDOOR_CONDITION pairs of an event flag and what
   it must be, where 0 may be left out at the end. A door with two rows must pass both. */
LockDoor sb_stg_ld[53] = {
    { 1, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_SB_DOOR1_UNLOCKED, 19, (int)MsgCommon_OpenKey, (int)MsgCommon_BacksideLock },
    { 4, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 7, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 5, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 6, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 37, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 38, LDOOR_CONDITION, EVENT_SB13_REACHED, 0 },
    { 50, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 69, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 51, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 52, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 53, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 54, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 62, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 67, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 63, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 64, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 65, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 66, LDOOR_CONDITION, EVENT_SB13_REACHED, 1, EVENT_LATTER_HALF },
    { 9, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 0 },
    { 32, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 0 },
    { 32, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_SB_DOOR32_UNLOCKED, SCENE_SB11_LADDER, (int)MsgCommon_OpenKey, (int)MsgCommon_BacksideLock },
    { 11, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 0 },
    { 12, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 0 },
    { 19, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 0 },
    { 55, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 1 },
    { 56, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 1 },
    { 56, LDOOR_UNLOCK_ONESIDE_TOUCH, EVENT_SB_DOOR32_UNLOCKED, SCENE_SB11_LADDER, (int)MsgCommon_OpenKey, (int)MsgCommon_BacksideLock },
    { 57, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 1 },
    { 58, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 1 },
    { 59, LDOOR_CONDITION, EVENT_SB15_BUTTON_PRESSED, 1 },
    { 34, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 0 },
    { 43, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 0 },
    { 44, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 0 },
    { 60, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 1 },
    { 61, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 1 },
    { 68, LDOOR_CONDITION, EVENT_SB_TRAIN_MOVED, 1 },
    { 70, LDOOR_UNLOCK_ITEM_USE, EVENT_SB_DOOR70_UNLOCKED, SCENE_SB20_TURNSTILES_LATE, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgSubway0_use_sb24_key, ITEM_SB24_KEY },
    { 85, LDOOR_CONDITION, EVENT_PLATE_OF_TEMPTATION_TAKEN, 1 },            /* the plate of temptation, which hung on it, is taken */
    { 71, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 72, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 73, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 74, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 75, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 76, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 77, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 78, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 79, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 81, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 82, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 83, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 84, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { -1 }
};

/* only together with Eileen */
// XBOX 0x000ff380 PC 0x004fd030
int DoorCheckAtSb22Door35(void)
{
    int rtv = -1;
    if (!EileenIsWithHenry()) EventDriverWakeUpEventText(&ev_sb22_175, 0);
    else rtv = 1;
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
