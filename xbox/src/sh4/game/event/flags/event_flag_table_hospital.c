/* sh4/game/event/flags/event_flag_table_hospital.c: which flags the events of the hospital wait for, and which they set (see ev_flags.h). Most of the
   events have a driver, in event/hospital0, with the event's number in front.

   The hospital's own flags begin at 1301. EVENT_SMALL_KEY_TAKEN is set in the flat. These say how far the story is:
     EVENT_HS_FIRST_DEMO_OVER   Henry has arrived
     EVENT_HS09_PHOTO_DOWN      the photo in scene 9 has been looked at, or Eileen is found without it
     EVENT_WHEELS_GONE          Eileen is found (event 44)
     EVENT_FLAT_HAUNTED         Henry has left her at the hole of scene 6 (event 163)
     EVENT_HS06_DEMO_OVER       he is back with her (event 45)
     EVENT_HS_DOOR34_UNLOCKED   the way to the spiral stairs is open, with the small key. 1313, the flag of event 170, is set only if the player
                                used the key from the menu */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_flags.h"

EventBeginTable event_begin_hospital[] = {
    EVENT(155), FLAG_OFF(EVENT_HS_FIRST_DEMO_OVER), EVENT(156), FLAG_OFF(EVENT_HS09_PHOTO_DOWN), FLAG_OFF(EVENT_WHEELS_GONE), EVENT(157), FLAG_OFF(0),
    EVENT(158), FLAG_OFF(EVENT_NURSE_MEMO_TAKEN),
    EVENT(159), FLAG_OFF(0), EVENT(3074), FLAG_OFF(0), EVENT(3075), FLAG_OFF(1316), EVENT(3076), FLAG_OFF(1316),
    EVENT(3077), FLAG_OFF(EVENT_HS04_LIFT_OPEN), EVENT(3078), FLAG_ON(EVENT_HS04_LIFT_OPEN), EVENT(44), FLAG_OFF(EVENT_WHEELS_GONE),
    EVENT(163), FLAG_OFF(EVENT_FLAT_HAUNTED), FLAG_ON(EVENT_WHEELS_GONE),
    EVENT(3087), FLAG_ON(EVENT_FLAT_HAUNTED), EVENT(45), FLAG_OFF(EVENT_HS06_DEMO_OVER), FLAG_ON(EVENT_SMALL_KEY_TAKEN), EVENT(170), FLAG_OFF(0),
    EVENT(2290), FLAG_OFF(1326),
    EVENT(2291), FLAG_OFF(1327), EVENT(2561), FLAG_OFF(EVENT_WHEELS_GONE) | TABLE_END
};

EventFinishTable event_finish_hospital[] = {
    EVENT(155), FLAG_ON(EVENT_HS_FIRST_DEMO_OVER), EVENT(156), FLAG_ON(EVENT_HS09_PHOTO_DOWN), EVENT(157), FLAG_ON(1303),
    EVENT(158), FLAG_ON(EVENT_NURSE_MEMO_TAKEN),
    EVENT(159), FLAG_ON(1314),
    EVENT(3074), FLAG_ON(1315), EVENT(3075), FLAG_ON(1316), EVENT(3076), FLAG_ON(EVENT_HS_DOOR34_UNLOCKED),
    EVENT(3077), FLAG_ON(EVENT_HS04_LIFT_OPEN),
    EVENT(3078), FLAG_ON(1319), EVENT(44), FLAG_ON(EVENT_WHEELS_GONE), EVENT(163), FLAG_ON(EVENT_FLAT_HAUNTED), EVENT(3087), FLAG_ON(1322),
    EVENT(45), FLAG_ON(EVENT_HS06_DEMO_OVER),
    EVENT(170), FLAG_ON(1313), EVENT(2290), FLAG_ON(1326), EVENT(2291), FLAG_ON(1327), EVENT(2561), FLAG_ON(1329) | TABLE_END
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
