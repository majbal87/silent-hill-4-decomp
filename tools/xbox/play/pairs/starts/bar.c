    int p[4];
    p[0] = BITS(-380.0); p[1] = BITS(-10.0); p[2] = BITS(900.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SUBWAY, 4);
    PlayerSetNextStartPos((float *)p, 1.5707964f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_SMALL_BULLET); GameItemGet(ITEM_HEALTH_DRINK);
    playerw[0].wp_last = ITEM_IRON_PIPE;
    playerw[0].life = 100.0f;
    EVENT_FLAG_ON(1506);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
