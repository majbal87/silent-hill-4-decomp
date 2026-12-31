    int p[4];
    p[0] = BITS(420.0); p[1] = BITS(-10.0); p[2] = BITS(-978.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_FOREST, 9);
    PlayerSetNextStartPos((float *)p, 0.0f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    GameItemGet(ITEM_FIRST_LETTER); GameItemGet(ITEM_RED_DIARY_0408); GameItemGet(ITEM_JASPERS_MEMO); GameItemGet(ITEM_EXPLORERS_MEMO); GameItemGet(ITEM_PICTURE_BOOK);
    GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_HEALTH_DRINK);
    EVENT_FLAG_ON(1506);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
