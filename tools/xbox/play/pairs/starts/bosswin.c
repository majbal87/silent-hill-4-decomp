// ALSO src/sh4/game/enemy/en_battle.c | damage *= d; | damage *= d * 20.0f;
    int p[4]; int i;
    p[0] = BITS(-600.0); p[1] = BITS(-10.0); p[2] = BITS(724.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_SPIRAL, 7);
    PlayerSetNextStartPos((float *)p, -1.57f);
    EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_KABEBOSS_START); EVENT_FLAG_ON(1506);
    GameItemGet(ITEM_HANDGUN);
    for (i = 0; i < 4; i++) GameItemGet(ITEM_SMALL_BULLET);
    playerw[0].wp_last = ITEM_HANDGUN;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
