/* sh4/game/gamemain/demo/demo_event_hs.c: the hospital: 40 its first demo; 38 with the door of its lift, which the hospital's events own. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2e0c78, without the three numbers of sh4.h in front of them */
#include "game_demo.h"
#include "ev_hospital0.h"

/* STAND-IN: 120 bytes that nothing uses, perhaps a sf2dQuad (0xc99410), between the variables of demo_event_fr.c and demo_event_ie.c; whose they are
   is not known. The PC source has them at the end of demo_event_fr.c; on the Xbox they are not that file's: with so large a variable in it, its block
   would begin on a line of 8, and it begins at 0xc9940c. This is the one file between the two. */
static char unused_c99410[120] = { 0 };

static void DemoEventInitHS038(sfObj *obj);
static void DemoEventExecHS038(sfObj *obj);
static void DemoEventDrawHS038(sfObj *obj);
static void DemoEventEndHS038(sfObj *obj);
static void DemoEventInitHS040(sfObj *obj);

DemoEventTable demo_event_hs038 = { 38, DemoEventInitHS038, DemoEventExecHS038, DemoEventEndHS038, DemoEventDrawHS038 };
DemoEventTable demo_event_hs040 = { 40, DemoEventInitHS040, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };

// XBOX 0x00108f40 PC 0x005079d0
static void DemoEventInitHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_init(obj); }
// XBOX 0x00108f50 PC 0x005079e0
static void DemoEventExecHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_exec(obj); }
// XBOX 0x00108f60 PC 0x005079f0
static void DemoEventDrawHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_draw(obj); }
// XBOX 0x00108f70 PC 0x00507a00
static void DemoEventEndHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_end(obj); }

// XBOX 0x00108f80 PC 0x00507a10
static void DemoEventInitHS040(sfObj *obj)
{
    DemoSetLightEffectPow(0);
    DemoEventInitStageStart(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
