    int p[4];
    p[0] = BITS(-264.0); p[1] = BITS(-68.0); p[2] = BITS(330.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_FOREST, 8);
    PlayerSetNextStartPos((float *)p, 2.35f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE);
    GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_SMALL_BULLET); GameItemGet(ITEM_IRON_PIPE);
    playerw[0].wp_last = ITEM_HANDGUN;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
