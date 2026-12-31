    int p[4]; int i;
    PhenomWork *w = GetPhenomWork(0);
    p[0] = BITS(200.0); p[1] = BITS(-20.0); p[2] = BITS(0.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_3LDK, 2);
    PlayerSetNextStartPos((float *)p, 1.5707964f);
    for (i = 187; i < 195; i++) event_flag.flag[i] = 0xff;
    EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_FLAT_HAUNTED);
    PhenomSysStart();
    for (i = 0; i < PHENOM_MAX; i++) { w[i].level = 10000.0f; w[i].stat = PHENOM_STAT_ON; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
