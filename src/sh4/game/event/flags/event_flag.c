/* sh4/game/event/flags/event_flag.c: the event flags as a whole. EventNumberkeyKeySet, which was to choose the numbers of the two number locks by
   the game's difficulty (numberkey_hina), is empty, in the prototype too: only its call is left, which says nothing. */
#include "ev_flags.h"
#include "gamemain.h"
#include "sg_utility.h"

typedef struct {
    int id;                                     /* 0 which lock */
    int diff;                                   /* 4 difficulty */
    char key[4];                                /* 8 */
} _NumberkeyData;

EventFlag event_flag;                           /* 13d80a0 */
static _NumberkeyData numberkey_hina[8] = {
    { 0, 0, { 0, 1, 2, 3 } }, { 0, 1, { 0, 1, 2, 3 } }, { 0, 2, { 0, 1, 2, 3 } }, { 0, 3, { 0, 1, 2, 3 } },
    { 1, 0, { 4, 5, 6, 7 } }, { 1, 1, { 4, 5, 6, 7 } }, { 1, 2, { 4, 5, 6, 7 } }, { 1, 3, { 4, 5, 6, 7 } }
};
static void EventNumberkeyKeySet(int id, int diff);

// PC 0x004dde20
void EventFlagInit(void)
{
    int i;
    sgQzero(&event_flag, sizeof(event_flag));
    for (i = 0; i < 2; i++) EventNumberkeyKeySet(i, gamew.level);
}

// PC 0x004ddde0
void EventFlagDataSave(EventFlag *adr) { *adr = event_flag; }
// PC 0x004dde00
void EventFlagDataLoad(EventFlag *adr) { event_flag = *adr; }
static void EventNumberkeyKeySet(int id, int diff) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
