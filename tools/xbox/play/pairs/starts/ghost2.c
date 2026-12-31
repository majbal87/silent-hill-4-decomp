    int p[4];
    p[0] = BITS(0.0); p[1] = BITS(-10.0); p[2] = BITS(900.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SUBWAY, 9);
    PlayerSetNextStartPos((float *)p, 3.1415927f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(301); EVENT_FLAG_ON(302); EVENT_FLAG_ON(304); EVENT_FLAG_ON(1506);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HEALTH_DRINK);
    playerw[0].wp_last = ITEM_IRON_PIPE;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
