/* sh4/game/misc/misc_movie_demo.c: the film before the title. */
#include "game_misc.h"

// PC 0x005211b0
void MovieDemoDrawMain(void)
{
    MoviePlay(MOVIE_OPENING);
    sfStepUp();
}
