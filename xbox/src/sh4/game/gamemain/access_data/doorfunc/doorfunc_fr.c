/* sh4/game/gamemain/access_data/doorfunc/doorfunc_fr.c: the doors of the forest that do not simply open: the table of its locks, which lockdoor.c
   reads.

   Scene 9 of the first visit is scene 23 on the second. So four doors stand twice at the same place, under two numbers: 8, 9, 15 and 16 lead to
   scene 9, 22 to 25 to scene 23. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c3d88, without the three numbers of sh4.h in front of them */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_forest0.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h): for LDOOR_CONDITION pairs of an event flag and what
   it must be */
LockDoor fr_stg_ld[14] = {
    { 8, LDOOR_CONDITION, EVENT_LATTER_HALF, 0, EVENT_FR08_SIGN_READ, 1 },              /* the sign of Wish House */
    { 9, LDOOR_CONDITION, EVENT_LATTER_HALF, 0 },
    { 15, LDOOR_CONDITION, EVENT_LATTER_HALF, 0 },
    { 16, LDOOR_CONDITION, EVENT_LATTER_HALF, 0 },
    { 19, LDOOR_CONDITION, EVENT_PLATE_OF_ORIGIN_TAKEN, 1 },            /* the plate of origin, which hung on it, is taken */
    { 20, LDOOR_UNLOCK_ITEM_USE, EVENT_FR09_DOOR_OPEN, 9, (int)MsgForest0_091, (int)MsgCommon_BacksideLock, (int)MsgForest0_096,
      ITEM_RUSTY_BLOODY_KEY },
    { 21, LDOOR_CONDITION, EVENT_FR23_DOOR21_PASSED, 1 },       /* before that, event 180 asks him at this door whether to go through */
    { 22, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 23, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 24, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 25, LDOOR_CONDITION, EVENT_LATTER_HALF, 1 },
    { 14, LDOOR_CONDITION, EVENT_FOREST_LOOP, 0 },
    { 26, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { -1 }
};

/* The door is not heard to close behind him. */
// XBOX 0x000fefd0 PC 0x004fcc60
int DoorFuncFr20Door19(void)
{
    DoorSeCallCloseDisable();
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
