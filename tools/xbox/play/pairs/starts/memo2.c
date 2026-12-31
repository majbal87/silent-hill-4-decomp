    int p[4]; int i;
    p[0] = BITS(420.0); p[1] = BITS(-10.0); p[2] = BITS(-978.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_FOREST, 9);
    PlayerSetNextStartPos((float *)p, 0.0f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(1506);
    for (i = ITEM_FIRST_LETTER; i <= ITEM_PASSWORD_MEMO; i++) {
        int flag = GameGetItemParamMemoFlag(i);
        EVENT_FLAG_ON(flag);
    }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
