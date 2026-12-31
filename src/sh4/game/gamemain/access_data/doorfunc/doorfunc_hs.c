/* sh4/game/gamemain/access_data/doorfunc/doorfunc_hs.c: the locked doors of the hospital. Only a table; lockdoor.c reads it. */
#include "player.h"             /* the items; it brings gamemain.h */
#include "ev_hospital0.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h): an event flag, a scene, texts, an item */
LockDoor hs_stg_ld[6] = {
    { 10, LDOOR_UNLOCK_ITEM_USE, EVENT_HS_DOOR10_UNLOCKED, SCENE_HS32_CORRIDOR, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgHospital0_161e2, ITEM_KEY_OF_SICKROOM },
    { 34, LDOOR_UNLOCK_ITEM_USE, EVENT_HS_DOOR34_UNLOCKED, SCENE_HS04_LIFT, (int)MsgCommon_LockedKey, (int)MsgCommon_BacksideLock,
      (int)MsgHospital0_442_03, ITEM_SMALL_KEY },
    { 35, LDOOR_LOCK_MESSAGE, EVENT_HS04_LIFT_OPEN, (int)MsgHospital0_1202_04 },
    { 36, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 37, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { -1 }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
