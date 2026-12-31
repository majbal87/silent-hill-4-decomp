/* sh4/game/event/spiral0/ev_spiral0_demo.c: 2705: film 8, in scene 7 of the spiral stairs. */
#include "ev_spiral0.h"

static int ev_spiral0_st07_2705_end(sfObj *obj);
_EventDriver ev_spiral0_st07_2705 = { 2705, 0, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_spiral0_st07_2705_end, 0, { MOVIE_ENCYU } };

// PC 0x004e6df0
static int ev_spiral0_st07_2705_end(sfObj *obj)
{
    GameSetContinue();
    return ev_movie_end(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
