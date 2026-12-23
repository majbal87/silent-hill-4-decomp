/* sh4/game/event/event_epi.c: which of the endings ("epilogues") the player gets, and what finishing the game unlocks. */
#include "game_event.h"
#include "sys_storage_mc.h"

typedef struct {
    short flag;                                 /* 0 the event flag that stands for the ending */
    int (*func)(void);                          /* 4 is it this one? 0: yes, if none before it was */
    int id;                                     /* 8 its number, 1 to 5 */
} _EpilogueSetData;                             /* 0xc bytes */

/* A: Eileen lives and enough phenomena were driven out of the flat */
// PC 0x004cedd0
static int epilogue_is_A(void)
{
    if (EileenEventEndingType() == 1) return 0;
    if (PhenomGetCurseForEnding()) return 1;
    return 0;
}

// PC 0x004cedf0
static int epilogue_is_B(void) { return EileenEventEndingType() != 1; }
// PC 0x004cee00
static int epilogue_is_C(void) { return PhenomGetCurseForEnding() != 0; }
static int epilogue_is_D(void) { return 1; }

static _EpilogueSetData epilogue_set_data[] = {
    { EVENT_ENDING_1, epilogue_is_A, 1 }, { EVENT_ENDING_2, epilogue_is_B, 2 }, { EVENT_ENDING_3, epilogue_is_C, 3 },
    { EVENT_ENDING_4, epilogue_is_D, 4 }, { EVENT_ENDING_5, 0, 5 }
};
#define EPILOGUE_MAX (sizeof(epilogue_set_data) / sizeof(epilogue_set_data[0]))

// PC 0x004cee10
static void epilogue_flag_reset(void)
{
    int i;
    for (i = 0; i < EPILOGUE_MAX; i++) EVENT_FLAG_OFF(epilogue_set_data[i].flag);
}

// PC 0x004ceee0
void EventEpilogueSet(void)
{
    int i;

    epilogue_flag_reset();
    for (i = 0; i < EPILOGUE_MAX; i++) {
        _EpilogueSetData *p = &epilogue_set_data[i];
        /* BUG (original): never true, "||" was meant, to pass over the fifth. Without effect: the fourth always says yes */
        if (p->id < 1 && p->id > 4) continue;
        if (p->func) {
            if (p->func()) {
                EVENT_FLAG_ON(p->flag);
                return;
            }
        } else {
            EVENT_FLAG_ON(p->flag);
            return;
        }
    }
    EVENT_FLAG_ON(EVENT_ENDING_4);
}

/* the fifth ending. Not in the prototype */
// PC 0x004cef50
void EventEpilogueSetE(void)
{
    epilogue_flag_reset();
    EVENT_FLAG_ON(EVENT_ENDING_5);
}

// PC 0x004cef60
int EventEpilogueID(void)
{
    int i;

    for (i = 0; i < EPILOGUE_MAX; i++) {
        _EpilogueSetData *p = &epilogue_set_data[i];
        if (EVENT_FLAG_CHECK(p->flag)) return p->id;
    }
    return 4;
}

/* Eileen's other clothes: ending 1 or 2 with the uniform in hand */
// PC 0x004cefb0
void EventEpilogueSetCostumeChange(void)
{
    int id;
    id = EventEpilogueID();
    if (id == 1 || id == 2) {
        if (GameItemPossessionNumberSum(ITEM_UNIFORM)) McSetEileenDressAvailable(1);
    }
}

/* Cynthia's other clothes: all four endings seen */
// PC 0x004cefe0
void EventEpilogueSetCynthiaCostumeChange(void)
{
    int i;
    int ending;

    ending = McGetEndingInfo();
    for (i = 1; i <= 4; i++) {
        if (!(ending & 1 << i)) return;
    }
    McSetCynthiaDressAvailable(1);
}
