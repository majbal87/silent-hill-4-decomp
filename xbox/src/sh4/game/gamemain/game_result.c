/* sh4/game/gamemain/game_result.c: a remainder: the address of the results in playing_info.c, which nobody asks for. The page at the
   end of the game takes its numbers from elsewhere (misc_result.c). */
#define NO_PC_FLOATS                    /* see sh4.h: the game has them once for game_peep.c and this file. That it is this one that lacks them is a guess */
#include "gamemain.h"

static GameResult *game_result;

// XBOX 0x000fc3f0 PC 0x004f9c00
void GameResultSetDataAddress(GameResult *adr) { game_result = adr; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
