/* sh4/game/event/flags/event_flag_table_other.c: the common table, for events that are not in their stage's own: which flags they
   wait for, and which they set (see ev_flags.h). The second part is used only in the tunnel and on the spiral stairs (EventFlagSetFinish). */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_flags.h"

EventBeginTable event_begin_other[] = {
    EVENT(3018), FLAG_OFF(0), EVENT(3019), FLAG_OFF(0), EVENT(3106), FLAG_OFF(0), EVENT(3107), FLAG_ON(1851),
    EVENT(3120), FLAG_OFF(EVENT_ST02_DOOR_UNLOCKED),
    EVENT(3121), FLAG_ON(EVENT_ST02_DOOR_UNLOCKED), EVENT(2705), FLAG_OFF(EVENT_KABEBOSS_START), EVENT(3135), FLAG_OFF(0), EVENT(3015), FLAG_OFF(0),
    EVENT(73), FLAG_OFF(0),
    EVENT(1400), FLAG_OFF(EVENT_ST05_DIARY_TAKEN), EVENT(3167), FLAG_OFF(EVENT_ST07_DOOR_OPEN), FLAG_ON(EVENT_KABEBOSS_FALLEN) | TABLE_END
};
EventFinishTable event_finish_other[] = {
    EVENT(3017), FLAG_ON(EVENT_TUNNEL_PASSED), EVENT(3018), FLAG_OFF(0), EVENT(3019), FLAG_OFF(0), EVENT(3106), FLAG_ON(1851),
    EVENT(3107), FLAG_OFF(1851), EVENT(3120), FLAG_ON(EVENT_ST02_DOOR_UNLOCKED), EVENT(3121), FLAG_ON(1853),
    EVENT(2705), FLAG_ON(EVENT_KABEBOSS_START),
    EVENT(3135), FLAG_ON(3), EVENT(3015), FLAG_OFF(0), EVENT(73), FLAG_OFF(0), EVENT(1400), FLAG_ON(EVENT_ST05_DIARY_TAKEN),
    EVENT(3167), FLAG_ON(EVENT_ST07_DOOR_OPEN) | TABLE_END
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
