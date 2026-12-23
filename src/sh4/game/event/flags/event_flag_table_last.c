/* sh4/game/event/flags/event_flag_table_last.c: which flags the events of the last level wait for, and which they set (see ev_flags.h). */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_flags.h"

EventBeginTable event_begin_last[] = {
    EVENT(218), FLAG_OFF(1901), EVENT(50), FLAG_OFF(1903), EVENT(2327), FLAG_OFF(EVENT_LAST_FIGHT_START),
    EVENT(3131), FLAG_ON(1901), FLAG_OFF(EVENT_WALTER_KNOCKED_DOWN),
    EVENT(219), FLAG_OFF(2051), FLAG_ON(1903), FLAG_ON(EVENT_WALTER_KNOCKED_DOWN),
    EVENT(222), FLAG_OFF(2060), FLAG_ON(1903), FLAG_ON(EVENT_WALTER_KNOCKED_DOWN),
    EVENT(220), FLAG_OFF(2052), FLAG_ON(2051), EVENT(51), FLAG_OFF(2053), FLAG_ON(2052), EVENT(3132), FLAG_OFF(2054), FLAG_ON(2053),
    EVENT(52), FLAG_OFF(2055), FLAG_ON(2051), EVENT(3133), FLAG_OFF(2056), FLAG_ON(2055) | TABLE_END
};
EventFinishTable event_finish_last[] = {
    EVENT(218), FLAG_ON(1901), EVENT(50), FLAG_ON(1903), EVENT(2327), FLAG_ON(EVENT_LAST_FIGHT_START), EVENT(3131), FLAG_ON(1902),
    EVENT(219), FLAG_ON(2051), EVENT(222), FLAG_ON(2060), EVENT(220), FLAG_ON(2052), EVENT(51), FLAG_ON(2053), EVENT(3132), FLAG_ON(2054),
    EVENT(52), FLAG_ON(2055), EVENT(3133), FLAG_ON(2056) | TABLE_END
};
