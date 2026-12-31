/* sh4/game/event/event_pause.c: an event halts the game and runs a function of its own instead (a message, a panel with
   buttons, the chest, saving, the files loading). */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "game_event.h"

// XBOX 0x000d4080 PC 0x004d0c60
int EventPauseSet(void)
{
    int ret;
    GamePauseEnable();
    ret = GamePauseEnter();
    GamePauseDisable();
    return ret;
}

/* func is called every frame while the game stands still */
// XBOX 0x000d40a0 PC 0x004d0c80
void EventPauseFuncSet(void (*func)(void)) { GamePauseSetExecuteFunc(func); }
// XBOX 0x000d40b0 PC 0x004d0c90
int EventPauseFuncEnd(void) { return GamePauseExit(); }
// XBOX 0x000d40c0 PC 0x004d0ca0
void EventPauseReset(void) { GamePauseEnable(); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
