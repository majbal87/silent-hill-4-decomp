/* sh4/game/gamemain/game_3ldk_lost.c (file and name ours): a file of the game of which only the three numbers of sh4.h are left:
   its functions were not needed and the linker left them out, or it never had any. That a file stood here is known from its numbers in the PC
   program (PC 0x62bd80), between those of game_3ldk.c and game_access.c; the Xbox program has not even those. The prototype has no file in this
   place, so what it was is not known. */
#define NO_PC_FLOATS                    /* XBOX: between game_3ldk.c's variables and game_anotherworld.c's the Xbox program has the three numbers
                                           once only (0x2bced0), with the camera tables behind them: that set is game_another_lost.c's. So no
                                           value is left of this file there */
#include "sh4.h"

/* Xbox: 2,056 bytes (0xbec208 to 0xbeca10) that nothing in the program uses, between the variables of game_3ldk.c and game_anotherworld.c; the PC has
   3,600 (PC 0xfd5c80). On the PC they are not game_3ldk.c's: a variable of 64 bytes or more would put that file's block on a line of 8, and it stands at
   PC 0xfd5c7c. So they belong to one of the three files between the two (this one, game_access.c, game_another_lost.c), or to game_anotherworld.c; which,
   and what stood there, is not known. The name is a placeholder of ours, after the PC's place. */
static char unused_fd5c80[2056] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
