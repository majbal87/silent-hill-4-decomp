/* sh4/game/event/event_eicheck.c: may Eileen begin to talk? Not while an event that loads files (such as a demo) still waits in the
   scene. GameFileReadAhead asks the same before it reads files for the next scene. The tables name scenes, stage by stage, probably those where she
   was to be silent until a flag is set. Nothing reads them, in the prototype neither. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2a9b50, without the three numbers of sh4.h in front of them */
#include "game_event.h"

typedef struct {
    short sn;                                   /* 0 the scene; -1: the end */
    short on_flag;                              /* 2 the event flag; 0: func answers; -1: neither, what it meant is not known */
    int (*func)(void);                          /* 4 */
} _EitalkCheck;                                 /* 0x8 bytes */

/* not in the prototype */
// XBOX 0x000d2160 PC 0x004ced40
int eitalk_check_sb_322_323(void)
{
    if (EVENT_FLAG_CHECK(EVENT_SB10_LADDER_DEMO_OVER) || EVENT_FLAG_CHECK(EVENT_SB11_LADDER_DEMO_OVER)) return 1;
    return 0;
}

/* not in the prototype */
// XBOX 0x000d2180 PC 0x004ced60
int eitalk_check_cm_1136_1180(void)
{
    if (EVENT_FLAG_CHECK(FATHER_FLAG_204) && EVENT_FLAG_CHECK(FATHER_FLAG_207)) return 1;
    return 0;
}

_EitalkCheck eitalk_check_sb[] = {
    { SCENE_SB20_TURNSTILES_LATE, EVENT_SB20_DEMO_OVER }, { SCENE_SB10_LADDER, 0, eitalk_check_sb_322_323 },
    { SCENE_SB11_LADDER, 0, eitalk_check_sb_322_323 }, { -1 }
};
_EitalkCheck eitalk_check_fr[] = { { 16, EVENT_FR16_DEMO_OVER }, { -1 } };
_EitalkCheck eitalk_check_mz[] = { { -1 } };
_EitalkCheck eitalk_check_bd[] = { { SCENE_BD03_SCRATCH, 912 }, { 4, EVENT_BUILDING_GHOSTS }, { -1 } };
_EitalkCheck eitalk_check_hs[] = {
    { SCENE_HS01_ARRIVAL, EVENT_HS_FIRST_DEMO_OVER }, { SCENE_HS04_LIFT, 1326 }, { SCENE_HS10_EILEEN, EVENT_WHEELS_GONE },
    { 6, EVENT_HS06_DEMO_OVER }, { -1 }
};
_EitalkCheck eitalk_check_cm[] = {
    { 3, 1190 }, { SCENE_CM24_HALLWAY, -1 }, { 2, 0, eitalk_check_cm_1136_1180 }, { 10, FATHER_FLAG_205 }, { 4, FATHER_FLAG_206 },
    { 5, FATHER_FLAG_208 }, { 6, FATHER_FLAG_209 }, { SCENE_CM01_SKETCHBOOK, EVENT_CM01_DEMO_OVER }, { 9, EVENT_CM_CORD_TAKEN }, { 15, -1 }, { -1 }
};
_EitalkCheck eitalk_check_st[] = { { -1 } };
_EitalkCheck *eitalk_check[GAME_STAGE_TEST] = {
    0, 0, eitalk_check_sb, eitalk_check_fr, eitalk_check_mz, eitalk_check_bd, 0, eitalk_check_hs, eitalk_check_cm, 0, 0, eitalk_check_st
};

// XBOX 0x000d21a0 PC 0x004ced80
int EventEileenCheckTalkingPossible(void)
{
    _EventHitWork *evhit;

    for (evhit = evhit_handler.first_evhit; evhit; evhit = evhit->next) {
        if (EV_NO_POINTER(evhit->evdriver)) continue;
        if (!evhit->evdriver->file) continue;
        if (!EventFlagCheckFinish(evhit->evdriver->evnum)) return 0;
    }
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
