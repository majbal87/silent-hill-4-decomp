/* sh4/game/effect/filter: what the game lays over the finished picture: the filters that the curse asks for, the noise, and the light in the
   fog. The filters themselves are in sf_filter.h.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's (tools/xbox/offsets.py
   checks them). */
#ifndef GAME_FILTER_H
#define GAME_FILTER_H
#include "sf_filter.h"

/* ---------------------------------------------------------------- game_filter_control.c: up to four filters asked for in one frame. Only
   player_battle_curse.c does */

typedef enum {
    GAME_FILTER_TYPE_NONE,
    GAME_FILTER_TYPE_WHITEOUT,
    GAME_FILTER_TYPE_REDOUT,
    GAME_FILTER_TYPE_BLOODEDGE,
    GAME_FILTER_TYPE_BLUEEDGE,
    GAME_FILTER_TYPE_CONTRAST,
    GAME_FILTER_TYPE_ILLUSTRATE,
    GAME_FILTER_TYPE_SHADE,
    GAME_FILTER_TYPE_SHADE_BL,
    GAME_FILTER_TYPE_GRAYSCALE,
    GAME_FILTER_TYPE_SEPIA,
    GAME_FILTER_TYPE_DMY
} GameFilterType;

void GameFilterControlClear(void);
int GameFilterControlSet(GameFilterType type, int depth);       /* depth: 0..128. 1: it will be drawn */
void GameFilterControlDraw(void);

/* ---------------------------------------------------------------- game_filter_noise.c: the grain that lies over the whole game. The option for it
   only takes away the stage's own values; what calls GameFilterNoiseSetTarget still has grain */

/* each 0..128, but slide, which is 0 or 1. The noise moves toward them by one a frame; XBOX: sharp goes up by two and down at once; slide changes
   at once. Calling it once has no lasting effect: at the end of every frame the stage's own values are set again */
void GameFilterNoiseSetTarget(int whitenoise, int filmnoise, int flash, int slide, int sharp);
void GameFilterNoiseInit(void);
void GameFilterNoiseDraw(void);
void GameFilterNoiseDrawAsIs(void);
void GameFilterNoiseDrawForce(int depth);

/* ---------------------------------------------------------------- game_light_fog.c: the glow around the lights */

void GameFilterLightFogInit(void);
void GameFilterLightFogInitScene(void);
void GameFilterLightFogDraw(void);
/* always returns 1. ZbufVal: the depth to draw at */
int FillAllFrameBufferWithSameSizeSplite(unsigned char r, unsigned char g, unsigned char b, unsigned char a, unsigned int ZbufVal, u64 alpha_reg,
                                         u64 test_reg);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
