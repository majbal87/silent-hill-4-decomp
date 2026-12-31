/* sh4/game/event/demo_mode.c: the game while a demo plays, or while Henry looks out of a window or through a
   peephole: he and the enemies stand still, and the displays are gone. */
#include "game_event.h"
#include "camera_funcs.h"

// XBOX 0x000cff20 PC 0x004ccbf0
void DemoModeEnter(void)
{
    GameSetModeDemo();
    GameGuiDispOff();
}

// XBOX 0x000cff30 PC 0x004ccc00
void DemoModeExit(void)
{
    GameSetModePlay();
    GameGuiDispOn();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
