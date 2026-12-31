    int p[4];
    EileenSaveData *s = EileenSaveDataGet();
    p[0] = BITS(0.0); p[1] = BITS(-10.0); p[2] = BITS(0.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_HOSPITAL, 3);
    PlayerSetNextStartPos((float *)p, 1.5707964f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_WHEELS_GONE); EVENT_FLAG_ON(343);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HEALTH_DRINK);
    playerw[0].wp_last = ITEM_IRON_PIPE;
    gamew.eileen_status = EILEEN_STATUS_WITH_HENRY;
    s->stay_stage = GAME_STAGE_HOSPITAL; s->stay_scene = 3;
    s->position[2] = 150.0f;
    s->cursed_ratio = 1.0f;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
