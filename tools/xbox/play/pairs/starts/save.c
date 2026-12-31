    int p[4];
    p[0] = BITS(1060.0); p[1] = BITS(-20.0); p[2] = BITS(-400.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_3LDK, 1);
    PlayerSetNextStartPos((float *)p, 3.1415927f);
    event_flag.flag[187] |= 0xe0; event_flag.flag[188] = 0xff; event_flag.flag[189] |= 1;
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_SMALL_BULLET); GameItemGet(ITEM_HEALTH_DRINK);
    playerw[0].life = 60.0f;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
