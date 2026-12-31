    int p[4]; int i;
    PhenomWork *w = GetPhenomWork(0);
    p[0] = BITS(1000.0); p[1] = BITS(-20.0); p[2] = BITS(560.0); p[3] = BITS(1.0);
    GameSetNextStage(GAME_STAGE_3LDK, 1);
    PlayerSetNextStartPos((float *)p, 0.0f);
    for (i = 187; i < 195; i++) event_flag.flag[i] = 0xff;
    EVENT_FLAG_ON(EVENT_LATTER_HALF); EVENT_FLAG_ON(EVENT_FLAT_HAUNTED);
    PhenomSysStart();
    for (i = PHENOM_TV; i <= PHENOM_SINK; i++) { w[i].level = 10000.0f; w[i].stat = PHENOM_STAT_ON; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
