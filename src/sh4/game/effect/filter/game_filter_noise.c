/* sh4/game/effect/filter/game_filter_noise.c: the grain that lies over the whole game. By
   itself it is only white noise, a little weaker in room 302, and stronger there in the second half of the game. Film grain, flicker and sharper
   edges come only for a while, from demos, events and the curse, and when Henry dies; in the tunnel they stay. The option for the noise takes away
   only the first, the stage's own: all that is asked for with GameFilterNoiseSetTarget, the title and the loading screen keep their grain. */
#include "game_filter.h"
#include "gamemain.h"
#include "game_misc.h"

typedef struct {
    short whitenoise;                           /* 0 */
    short filmnoise;                            /* 2 */
    short flash;                                /* 4 */
    short slide;                                /* 6 */
    short sharp;                                /* 8 */
    short dmy;                                  /* a */
} FilterNoise;

/* by stage. The table has room for 13, but GAME_STAGE_TEST, the last, has no row: all 0 */
static FilterNoise def_tbl[13] = {
    { 0, 0, 0, 0, 0 },                          /* GAME_STAGE_DUMMY */
    { 32, 0, 0, 0, 0 },                         /* GAME_STAGE_3LDK */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_SUBWAY */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_FOREST */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_WATER */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_BUILDING */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_HOME */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_HOSPITAL */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_PAST_HOME */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_LAST */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_TUNNEL */
    { 48, 0, 0, 0, 0 }                          /* GAME_STAGE_SPIRAL */
};
/* the same for the second half of the game */
static FilterNoise def_tbl_latter[13] = {
    { 0, 0, 0, 0, 0 },                          /* GAME_STAGE_DUMMY */
    { 64, 0, 0, 0, 0 },                         /* GAME_STAGE_3LDK */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_SUBWAY */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_FOREST */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_WATER */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_BUILDING */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_HOME */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_HOSPITAL */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_PAST_HOME */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_LAST */
    { 48, 0, 0, 0, 0 },                         /* GAME_STAGE_TUNNEL */
    { 48, 0, 0, 0, 0 }                          /* GAME_STAGE_SPIRAL */
};
static FilterNoise target;
static FilterNoise current;

/* one step from cur to tgt */
#define NOISE_STEP(cur, tgt) ((tgt) == (cur) ? (tgt) : (tgt) > (cur) ? (cur) + 1 : (tgt) < (cur) ? (cur) - 1 : (tgt))

// PC 0x00432ee0
void GameFilterNoiseSetTarget(int whitenoise, int filmnoise, int flash, int slide, int sharp)
{
    target.whitenoise = whitenoise;
    target.filmnoise = filmnoise;
    target.flash = flash;
    target.slide = slide;
    target.sharp = sharp;
}

// PC 0x00432f20
void GameFilterNoiseInit(void)
{
    current.whitenoise = 0;
    current.filmnoise = 0;
    current.flash = 0;
    current.slide = 0;
    current.sharp = 0;
    target.whitenoise = 0;
    target.filmnoise = 0;
    target.flash = 0;
    target.slide = 0;
    target.sharp = 0;
}

// PC 0x00432f60
static void noise_draw(void)
{
    if (current.sharp) sfFilterSharp(current.sharp);
    if (current.flash) sfFilterFlash(current.flash);
    if (current.filmnoise) sfFilterNoiseSet(SF_NOISE_FILM, current.filmnoise);
    else sfFilterNoiseSetState();
    if (current.whitenoise) sfFilterNoiseSet(SF_NOISE_WHITE, current.whitenoise);
    if (current.slide) sfFilterSlide();
}

// PC 0x00432fe0
void GameFilterNoiseDraw(void)
{
    static int noise_ct = 0;

    current.whitenoise = NOISE_STEP(current.whitenoise, target.whitenoise);
    current.filmnoise = NOISE_STEP(current.filmnoise, target.filmnoise);
    current.flash = NOISE_STEP(current.flash, target.flash);
    current.sharp = NOISE_STEP(current.sharp, target.sharp);
    current.slide = target.slide;
    noise_draw();
    if (!miscOptionGetPtr()->noise_eff) {       /* only the stage's own values go */
        target.whitenoise = 0;
        target.filmnoise = 0;
        target.flash = 0;
        target.slide = 0;
        target.sharp = 0;
    } else if (EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) {        /* the second half of the game */
        target.whitenoise = def_tbl_latter[gamew.stage].whitenoise;
        target.filmnoise = def_tbl_latter[gamew.stage].filmnoise;
        target.flash = def_tbl_latter[gamew.stage].flash;
        target.slide = def_tbl_latter[gamew.stage].slide;
        target.sharp = def_tbl_latter[gamew.stage].sharp;
    } else {
        target.whitenoise = def_tbl[gamew.stage].whitenoise;
        target.filmnoise = def_tbl[gamew.stage].filmnoise;
        target.flash = def_tbl[gamew.stage].flash;
        target.slide = def_tbl[gamew.stage].slide;
        target.sharp = def_tbl[gamew.stage].sharp;
    }
    if (gamew.stage == GAME_STAGE_TUNNEL) {     /* strong noise after a moment */
        if (++noise_ct > 16) GameFilterNoiseSetTarget(100, 100, 32, 1, 128);
    } else {
        noise_ct = 0;
    }
}

/* draws the noise without moving it on; the "game over" screen uses it */
// PC 0x004331e0
void GameFilterNoiseDrawAsIs(void)
{
    noise_draw();
}

/* for the title and the loading screen, where the game does not run */
// PC 0x004331f0
void GameFilterNoiseDrawForce(int depth)
{
    sfFilterSharp(depth);
    sfFilterNoiseSet(SF_NOISE_FILM, depth);
    sfFilterNoiseSet(SF_NOISE_WHITE, depth);
    if (depth > 64) sfFilterSlide();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
