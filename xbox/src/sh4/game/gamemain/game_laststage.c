/* sh4/game/gamemain/game_laststage.c: the last stage needs nothing of its own. */
#define NO_PC_FLOATS                    /* XBOX: of the files game_home.c, game_hospital.c, game_init.c, game_item.c, game_laststage.c the Xbox
                                           program has the three numbers of sh4.h for 2 only. Which ones cannot be told from the program;
                                           that game_home.c and game_hospital.c have them is a guess */
#include "gamemain.h"

void GameLaststageSceneInit(void) {}            /* empty functions are one in the program, at 0x172250 */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
