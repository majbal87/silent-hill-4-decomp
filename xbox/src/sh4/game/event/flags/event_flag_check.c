/* sh4/game/event/flags/event_flag_check.c: may an event begin, and what does its end do to the event flags? Both stand in tables, one pair for each
   stage (event_flag_table_*.c; how to read them: ev_flags.h), and a last pair for all stages.

   What happens to an event that is not in its stage's table differs. EventFlagCheckMayBegin looks into the common table then; EventFlagSetFinish
   means to, but does it only in stages that have no table of their own; EventFlagCheckFinish never does. Event 0 is an event without flags: it
   may always begin and sets nothing. */
#define NO_PC_FLOATS                            /* XBOX: no copy of the three numbers of sh4.h stands before this file's variables in the Xbox program */
#include "ev_flags.h"

/* By stage (GAME_STAGE_...). The tunnel and the spiral stairs have no table of their own; the last pair, in the place of the test stage, is the one
   for all stages. */
static EventBeginTable *event_begin_table[GAME_STAGE_MAX] = {
    0, event_begin_3ldk, event_begin_subway, event_begin_forest, event_begin_water, event_begin_building, event_begin_home,
    event_begin_hospital, event_begin_pasthome, event_begin_last, 0, 0, event_begin_other
};
static EventFinishTable *event_finish_table[GAME_STAGE_MAX] = {
    0, event_finish_3ldk, event_finish_subway, event_finish_forest, event_finish_water, event_finish_building, event_finish_home,
    event_finish_hospital, event_finish_pasthome, event_finish_last, 0, 0, event_finish_other
};
#define TABLE_OTHER GAME_STAGE_TEST

/* Returns 1 if the event may begin, 0 if not, -1 if it is not in this table. The conditions are joined from left to right, each with "and", or with
   "or" if the word before it carries FLAG_OR. */
// XBOX 0x000e0e60 PC 0x004dde40
static int EventFlagCheckMain(int evnum, EventBeginTable *ptable)
{
    EventBeginTable dat;
    int flag_data;                              /* the answer so far */
    int next_flag_type;                         /* 1: the next condition is joined with "or" */
    int nf;

    /* to the event's number */
    do {
        dat = *ptable++;
        if (dat.flag.end_bit) return -1;
    } while (!dat.number.data_type || dat.number.number != evnum);

    /* its conditions, up to the next event's number or the end of the table. The first is joined to a 0 with "or" */
    flag_data = 0;
    next_flag_type = 1;
    do {
        dat = *ptable++;
        if (dat.flag.data_type) break;

        if (dat.flag.flag == 0) {
            nf = 1;
        } else {
            nf = EVENT_FLAG_CHECK(dat.flag.flag) != 0;
            if (!dat.flag.on_off) nf = !nf;     /* FLAG_OFF */
        }

        if (next_flag_type) flag_data |= nf;
        else flag_data &= nf;
        next_flag_type = dat.flag.or_flag;
    } while (!dat.flag.end_bit);

    return flag_data;
}

/* Do the event flags allow the event to begin? An event that is in neither table may always begin. */
// XBOX 0x000e0f30 PC 0x004ddf10
int EventFlagCheckMayBegin(int evnum)
{
    EventBeginTable *ptable;
    int r;

    if (!evnum) return 1;

    ptable = event_begin_table[gamew.stage];
    if (ptable) {
        r = EventFlagCheckMain(evnum, ptable);
        if (r != -1) return r;
    }
    r = EventFlagCheckMain(evnum, event_begin_table[TABLE_OTHER]);
    if (r != -1) return r;
    return 1;
}

/* Sets and clears the flags that stand behind the event's number. Returns 1, or -1 if the event is not in this table. */
// XBOX 0x000e0f80 PC 0x004ddf60
static int EventFlagSetMain(int evnum, EventFinishTable *ptable)
{
    EventFinishTable dat;

    do {
        dat = *ptable++;
        if (dat.flag.end_bit) return -1;
    } while (!dat.number.data_type || dat.number.number != evnum);

    do {
        dat = *ptable++;
        if (dat.flag.data_type) break;
        if (dat.flag.on_off) EVENT_FLAG_ON(dat.flag.flag);
        else EVENT_FLAG_OFF(dat.flag.flag);
    } while (!dat.flag.end_bit);
    return 1;
}

/* An event is over: its flags are set and cleared.
   BUG (original): an event that is not in its stage's table should be looked up in the common one, but EventFlagSetMain returns -1 for it, not 0. So
   the common table is used only where the stage has none: in the tunnel and on the spiral stairs. A player does not notice: the events in it that
   change a flag happen only there. */
// XBOX 0x000e1030 PC 0x004de010
void EventFlagSetFinish(int evnum)
{
    EventFinishTable *ptable;
    int r;

    if (evnum) {
        r = 0;
        ptable = event_finish_table[gamew.stage];
        if (ptable) r = EventFlagSetMain(evnum, ptable);
        if (!r) EventFlagSetMain(evnum, event_finish_table[TABLE_OTHER]);
    }
}

/* Are the flags as the event leaves them? Returns 1 if so, 0 if not, -1 if the event is not in this table. */
// XBOX 0x000e1070 PC 0x004de050
static int EventFlagCheckFinishMain(int evnum, EventFinishTable *ptable)
{
    EventFinishTable dat;

    do {
        dat = *ptable++;
        if (dat.flag.end_bit) return -1;
    } while (!dat.number.data_type || dat.number.number != evnum);

    do {
        dat = *ptable++;
        if (dat.flag.data_type) break;
        if (dat.flag.on_off) {
            if (!EVENT_FLAG_CHECK(dat.flag.flag)) return 0;
        } else {
            if (EVENT_FLAG_CHECK(dat.flag.flag)) return 0;
        }
    } while (!dat.flag.end_bit);
    return 1;
}

/* Has the event been over already, as far as the flags show? Asked only by EventEileenCheckTalkingPossible (event_eicheck.c), which takes every
   answer but 0 for a yes: so also the -1 for an event that is not in the stage's table. In a stage without a table the answer is 0. */
// XBOX 0x000e1110 PC 0x004de0f0
int EventFlagCheckFinish(int evnum)
{
    EventFinishTable *ptable;
    int r;

    r = 0;
    if (evnum == 0) return 1;

    ptable = event_finish_table[gamew.stage];
    if (ptable) r = EventFlagCheckFinishMain(evnum, ptable);
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
