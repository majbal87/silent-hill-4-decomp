/* sh4/game/event/event_epi.c: which of the endings ("epilogues") the player gets, and what finishing the game unlocks. */
#define NO_PC_FLOATS                            /* XBOX: no copy of the three numbers of sh4.h stands before this file's variables in the Xbox program */
#include "game_event.h"
#include "sys_storage_mc.h"

typedef struct {
    short flag;                                 /* 0 the event flag that stands for the ending */
    int (*func)(void);                          /* 4 is it this one? 0: yes, if none before it was */
    int id;                                     /* 8 its number, EPILOGUE_... */
} _EpilogueSetData;                             /* 0xc bytes */

/* A: Eileen lives and enough phenomena were driven out of the flat */
// XBOX 0x000d21f0 PC 0x004cedd0
static int epilogue_is_A(void)
{
    if (EileenEventEndingType() == 1) return 0;
    if (PhenomGetCurseForEnding()) return 1;
    return 0;
}

// XBOX 0x000d2210 PC 0x004cedf0
static int epilogue_is_B(void) { return EileenEventEndingType() != 1; }
// XBOX 0x000d2220 PC 0x004cee00
static int epilogue_is_C(void) { return PhenomGetCurseForEnding() != 0; }
static int epilogue_is_D(void) { return 1; }

static _EpilogueSetData epilogue_set_data[] = {
    { EVENT_ENDING_1, epilogue_is_A, EPILOGUE_ESCAPE }, { EVENT_ENDING_2, epilogue_is_B, EPILOGUE_MOTHER },
    { EVENT_ENDING_3, epilogue_is_C, EPILOGUE_EILEEN }, { EVENT_ENDING_4, epilogue_is_D, EPILOGUE_SACRAMENTS }, { EVENT_ENDING_5, 0, EPILOGUE_UFO }
};
#define EPILOGUE_MAX (sizeof(epilogue_set_data) / sizeof(epilogue_set_data[0]))

// XBOX 0x000d2230 PC 0x004cee10
static void epilogue_flag_reset(void)
{
    int i;
    for (i = 0; i < EPILOGUE_MAX; i++) EVENT_FLAG_OFF(epilogue_set_data[i].flag);
}

// XBOX 0x000d2300 PC 0x004ceee0
void EventEpilogueSet(void)
{
    int i;

    epilogue_flag_reset();
    for (i = 0; i < EPILOGUE_MAX; i++) {
        _EpilogueSetData *p = &epilogue_set_data[i];
        /* BUG (original): never true, "||" was meant, to pass over the fifth. Without effect: the fourth always says yes */
        if (p->id < EPILOGUE_ESCAPE && p->id > EPILOGUE_SACRAMENTS) continue;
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

/* the fifth ending. Not in the prototype. Never used: only ev_3ldk0_UFO_init calls it, and no scene has that event */
// XBOX 0x000d2370 PC 0x004cef50
void EventEpilogueSetE(void)
{
    epilogue_flag_reset();
    EVENT_FLAG_ON(EVENT_ENDING_5);
}

// XBOX 0x000d2380 PC 0x004cef60
int EventEpilogueID(void)
{
    int i;

    for (i = 0; i < EPILOGUE_MAX; i++) {
        _EpilogueSetData *p = &epilogue_set_data[i];
        if (EVENT_FLAG_CHECK(p->flag)) return p->id;
    }
    return EPILOGUE_SACRAMENTS;
}

/* Eileen's other clothes: an ending in which she lives, with the uniform in hand */
// XBOX 0x000d23d0 PC 0x004cefb0
void EventEpilogueSetCostumeChange(void)
{
    int id;
    id = EventEpilogueID();
    if (id == EPILOGUE_ESCAPE || id == EPILOGUE_MOTHER) {
        if (GameItemPossessionNumberSum(ITEM_UNIFORM)) McSetEileenDressAvailable(1);
    }
}

/* Cynthia's other clothes: all four endings seen */
// XBOX 0x000d2400 PC 0x004cefe0
void EventEpilogueSetCynthiaCostumeChange(void)
{
    int i;
    int ending;

    ending = McGetEndingInfo();
    for (i = EPILOGUE_ESCAPE; i <= EPILOGUE_SACRAMENTS; i++) {
        if (!(ending & 1 << i)) return;
    }
    McSetCynthiaDressAvailable(1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
