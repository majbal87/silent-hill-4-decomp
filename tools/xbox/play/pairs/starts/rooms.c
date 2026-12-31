    int p[4];
    p[0] = BITS(0.0); p[1] = BITS(-10.0); p[2] = BITS(-7000.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SUBWAY, 2);
    PlayerSetNextStartPos((float *)p, 3.1415927f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(301);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_SMALL_BULLET); GameItemGet(ITEM_HEALTH_DRINK);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
