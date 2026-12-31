/* sh4/game/gamemain/stage_info.c: questions about how far the game is. */
#include "gamemain.h"

/* the comparison with 0 where it is used is in the game's code: the developers had a macro or a small function too */
#define GAME_STAGE_IS_SUBJECTIVE(stage) ((stage) == GAME_STAGE_3LDK || (stage) == GAME_STAGE_TUNNEL)


/* 1: seen through Henry's eyes (his flat and the tunnel) */
// PC 0x004fc810
int StageInfoSubjectivity(void)
{
    if (GAME_STAGE_IS_SUBJECTIVE(gamew.stage) != 0) return 1;
    return 0;
}

/* gives 0 in the prototype too */
// PC 0x00401010
int StageInfoGetStageGroup(void) { return 0; }
// PC 0x004fc830
int StageInfoIsLatterHalf(void) { return EVENT_FLAG_CHECK(EVENT_LATTER_HALF) != 0; }
// PC 0x004fc840
int StageInfoIsAfterPrologue(void) { return EVENT_FLAG_CHECK(EVENT_AFTER_PROLOGUE) != 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
