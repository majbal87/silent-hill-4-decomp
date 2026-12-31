/* sh4/game/event/flags: the tables that say which event flags (event_flag.h) an event waits for and which it sets. Structures and names are the
   developers' (from the prototype's debug data) unless docs/our-names.tsv lists them.

   A table is a list of 16-bit words: EVENT(number), then its flags; the last word of the table carries TABLE_END.
   Begin tables: the event may begin when the conditions, taken from left to right, are true: FLAG_ON(n) flag n is set, FLAG_OFF(n) it is not,
   and FLAG_OR on a condition joins the next one with "or", not with "and". Flag 0 is always true.
   Finish tables: what happens to the flags when the event is over: FLAG_ON sets, FLAG_OFF clears.
   An event that is in no table may always begin.
   The tables: event/flags/event_flag_table_*.c, a pair for each stage and a common pair, ..._other. When an event ends, the common one is only used in
   stages without a table of their own (EventFlagSetFinish).
   Most flags that stand there as a number are only the event's own: it has been there once, and nobody else asks. Each of the others is set, or asked
   for, only by events that have no driver any more. */
#ifndef EV_FLAGS_H
#define EV_FLAGS_H
#include "game_event.h"

typedef struct {
    unsigned short flag : 12;
    unsigned short on_off : 1;                  /* 1: set */
    unsigned short or_flag : 1;                 /* the next one is joined with "or" */
    unsigned short data_type : 1;               /* 0: a flag, 1: an event's number */
    unsigned short end_bit : 1;                 /* the table's last word */
} EventBeginTableFlag;
typedef struct {
    unsigned short flag : 12;
    unsigned short on_off : 1;
    unsigned short padding : 1;
    unsigned short data_type : 1;
    unsigned short end_bit : 1;
} EventFinishTableFlag;
typedef struct {
    unsigned short number : 12;
    unsigned short padding1 : 1;
    unsigned short padding2 : 1;
    unsigned short data_type : 1;
    unsigned short end_bit : 1;
} EventTableEventNumber;
typedef union { unsigned short direct; EventBeginTableFlag flag; EventTableEventNumber number; } EventBeginTable;
typedef union { unsigned short direct; EventFinishTableFlag flag; EventTableEventNumber number; } EventFinishTable;

/* the words of a table */
#define EVENT(no) (0x4000 | (no))
#define FLAG_OFF(no) (no)
#define FLAG_ON(no) (0x1000 | (no))
#define FLAG_OR 0x2000
#define TABLE_END 0x8000

extern EventBeginTable event_begin_3ldk[], event_begin_building[], event_begin_forest[], event_begin_home[], event_begin_hospital[],
                       event_begin_last[], event_begin_other[], event_begin_pasthome[], event_begin_subway[], event_begin_water[];
extern EventFinishTable event_finish_3ldk[], event_finish_building[], event_finish_forest[], event_finish_home[], event_finish_hospital[],
                        event_finish_last[], event_finish_other[], event_finish_pasthome[], event_finish_subway[], event_finish_water[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
