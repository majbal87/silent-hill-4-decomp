    int p[4];
    EileenSaveData *s = EileenSaveDataGet();
    p[0] = BITS(-264.0); p[1] = BITS(-68.0); p[2] = BITS(330.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_FOREST, 8);
    PlayerSetNextStartPos((float *)p, 0.7f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(328); EVENT_FLAG_ON(523); EVENT_FLAG_ON(343); EVENT_FLAG_ON(566); EVENT_FLAG_ON(1506);
    GameItemGet(ITEM_IRON_PIPE);
    playerw[0].wp_last = ITEM_IRON_PIPE;
    gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
    s->stay_stage = GAME_STAGE_FOREST; s->stay_scene = 8;
    s->position[0] = -200.0f; s->position[2] = 330.0f;
    s->cursed_ratio = 0.5f;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
