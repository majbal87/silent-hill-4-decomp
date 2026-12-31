    int p[4];
    p[0] = BITS(65.0); p[1] = BITS(-10.0); p[2] = BITS(300.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SPIRAL, 7);
    PlayerSetNextStartPos((float *)p, 1.57f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_KABEBOSS_START);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_REVOLVER); GameItemGet(ITEM_LARGE_BULLET); GameItemGet(ITEM_HEALTH_DRINK);
    playerw[0].wp_last = ITEM_REVOLVER;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
