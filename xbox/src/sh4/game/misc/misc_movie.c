/* sh4/game/misc/misc_movie.c: the films. MoviePlay is what the game calls. It only hands over to moviePlay (src/pc/movie.cpp, 0x1f030), which comes
   back when the film is over. The rest of the PS2's film player is gone. Its variables are still here, and only ap_obj.id is still read. */
#include "game_misc.h"
#include "sys_sound.h"
#include "sys_storage_mc.h"
#include "pc_movie.h"

/* The PS2's list of the films, by MoviePlay's number. Nothing uses it: src/pc/movie.cpp has its own. sfd_id looks like the file numbers that
   sfFileLoadToAddr takes; most of the first seven have none.
   XBOX: the first two rows are filled (0x2e4ff8), where the PC program has two empty rows: the opening film and film 48 with a file number. */
static struct { char *filename; int sfd_id; } movie_files[14] = {
    { "\\MV\\M_OP.SFD", 0 }, { "\\MV\\M_048.SFD", FILE_M_048 },
    { "\\MV\\M_END01.SFD", 0 }, { "\\MV\\M_END02.SFD", 0 }, { "\\MV\\M_END03.SFD", 0 }, { "\\MV\\M_END04.SFD", 0 }, { "\\MV\\M_STAFF.SFD", 0 },
    { "\\MV\\M_EN01.SFD", FILE_M_ENEMY01 }, { "\\MV\\M_ENCYU.SFD", FILE_M_ENEMY_CYUBO },
    { "\\MV\\M_ENFAST.SFD", FILE_M_ENEMY_FASTKILL }, { "\\MV\\M_ENFAT.SFD", FILE_M_ENEMY_FAT },
    { "\\MV\\M_ENFLA.SFD", FILE_M_ENEMY_FLA }, { "\\MV\\M_ENLAST.SFD", FILE_M_ENEMY_LAST }, { "\\MV\\M_ENSCR.SFD", FILE_M_ENEMY_SCR },
};

/* The film that runs, as the PS2 keeps it. Nothing writes into it: the only place of the program that names id is IsMovieAbleToSkip. */
struct {
    char player[168];                           /* 00 the PS2 film player's own data; not used */
    int id;                                     /* a8 the film's number; always 0, see IsMovieAbleToSkip */
    int term_flag;                              /* ac not used, nor is the next */
    int disp_flag;                              /* b0 */
} ap_obj;

/* STAND-IN: left over from the PS2, like the one in MoviePlay; no code uses them. The movie_fade_flag in MovieSetVol is its parameter, not this one. */
static int movie_fade_flag = 0;
static int is_movie_play = 0;
static struct { char *rtdir; int rdmode; int fsmode; int lkmode; } ht_sprm = { 0 };

/* Sets the film's volume: that of the music in the options, and while the film fades out (movie_fade_flag) that times movie_fade_pow, 0 to 1.
   BUG (original): sdGetMovieVolume multiplies by the music's volume a second time. So with the music turned down the films are quieter than they should
   be: with the music at half, a film gets a quarter. */
// XBOX 0x00122810 PC 0x00521110
void MovieSetVol(int movie_fade_flag, float movie_fade_pow)
{
    float vol;

    if (movie_fade_flag) vol = sfGetBgmMaster() * movie_fade_pow;
    else vol = sfGetBgmMaster();
    movieSetVolume(sdGetMovieVolume(vol));
}

/* Returns 1 if the player may skip the film. An ending was to be skipped only if it was seen before, the staff roll only if any ending was.
   BUG (original): nothing sets ap_obj.id, so it is always 0 and the answer always 1: every film can be skipped, also the first time. */
// XBOX 0x00122840 PC 0x00521140
int IsMovieAbleToSkip(void)
{
    int ending_info = McGetEndingInfo();

    switch (ap_obj.id) {
    case MOVIE_ENDING_ESCAPE:
        if (!(ending_info & ENDING_ESCAPE)) return 0;
        break;
    case MOVIE_ENDING_MOTHER:
        if (!(ending_info & ENDING_MOTHER)) return 0;
        break;
    case MOVIE_ENDING_EILEEN:
        if (!(ending_info & ENDING_EILEEN)) return 0;
        break;
    case MOVIE_ENDING_SACRAMENTS:
        if (!(ending_info & ENDING_SACRAMENTS)) return 0;
        break;
    case MOVIE_STAFF_ROLL:
        if (!ending_info) return 0;
        break;
    }
    return 1;
}

/* Plays film id, 0 to 13, and comes back when it is over or was skipped. Returns 0. */
// XBOX 0x001228a0 PC 0x005211a0
int MoviePlay(int id)
{
    static void *allocate_start_ptr = 0;        /* not used: where the PS2 had the film's memory */

    moviePlay(id);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
