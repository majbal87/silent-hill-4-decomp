/* sh4/game/gamemain/access_data/doorfunc/doorfunc_cm.c: the locked doors of the past home (Henry's apartment house again). Only a table; lockdoor.c
   reads it. */
#include "gamemain.h"
#include "ev_pasthome0.h"

/* A row: the door, the kind of its lock, then what that kind needs (LDOOR_... in gamemain.h): for LDOOR_CONDITION pairs of an event flag and what
   it must be. */
LockDoor cm_stg_ld[29] = {
    { 3, LDOOR_CONDITION, EVENT_CM_DOOR3_CHAINS_GONE, 1, EVENT_CM_DOOR3_OPEN, 1 },
    { 28, LDOOR_BROKEN, (int)MsgPasthome0_msg_1117_15 },
    { 29, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 30, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 31, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 32, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 33, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 34, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 35, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 36, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 37, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 38, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 39, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 40, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 41, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 42, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 43, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 44, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 45, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 46, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 47, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 48, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 49, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 50, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 51, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 52, LDOOR_BROKEN, (int)MsgCommon_BrokenKey },
    { 53, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { 55, LDOOR_HARD_CLOSE, (int)MsgCommon_HardClose },
    { -1 }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
