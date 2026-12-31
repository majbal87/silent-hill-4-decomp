    int p[4];
    p[0] = BITS(923.0); p[1] = BITS(-5.0); p[2] = BITS(-2600.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SUBWAY, 16);
    PlayerSetNextStartPos((float *)p, -0.4f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_SB20_DEMO_OVER); EVENT_FLAG_ON(343);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_FINISHER); GameItemGet(ITEM_SAINT_MEDALLION);
    playerw[0].wp_last = ITEM_IRON_PIPE;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
