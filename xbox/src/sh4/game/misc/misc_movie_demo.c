/* sh4/game/misc/misc_movie_demo.c: the film before the title. */
/* The Xbox program has the three numbers of sh4.h not for this file: between misc_memo.c's (0x2e4fdc) and misc_option.c's (0x2e5288) they stand
   only for misc_movie.c (0x2e4fe8), misc_movie_message.c (0x2e5068) and misc_opt_screen.c (0x2e5228). The PC program has them for it too. */
#define NO_PC_FLOATS
#include "game_misc.h"

// XBOX 0x001228b0 PC 0x005211b0
void MovieDemoDrawMain(void)
{
    MoviePlay(MOVIE_OPENING);
    sfStepUp();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
