    int p[4];
    p[0] = BITS(-1470.0); p[1] = BITS(-10.0); p[2] = BITS(840.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_LAST, 2);
    PlayerSetNextStartPos((float *)p, 0.838f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(1901);
    GameItemGet(ITEM_REVOLVER); GameItemGet(ITEM_LARGE_BULLET); GameItemGet(ITEM_NAVEL_STRING);
    playerw[0].wp_last = ITEM_REVOLVER;
    EVENT_FLAG_ON(1506);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
