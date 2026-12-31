/* sh4/game/gamemain/demo/demo_event_hs.c: the hospital: 40 its first demo; 38 with the door of its lift, which the hospital's events own. */
#include "game_demo.h"
#include "ev_hospital0.h"

static void DemoEventInitHS038(sfObj *obj);
static void DemoEventExecHS038(sfObj *obj);
static void DemoEventDrawHS038(sfObj *obj);
static void DemoEventEndHS038(sfObj *obj);
static void DemoEventInitHS040(sfObj *obj);

DemoEventTable demo_event_hs038 = { 38, DemoEventInitHS038, DemoEventExecHS038, DemoEventEndHS038, DemoEventDrawHS038 };
DemoEventTable demo_event_hs040 = { 40, DemoEventInitHS040, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };

// PC 0x005079d0
static void DemoEventInitHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_init(obj); }
// PC 0x005079e0
static void DemoEventExecHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_exec(obj); }
// PC 0x005079f0
static void DemoEventDrawHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_draw(obj); }
// PC 0x00507a00
static void DemoEventEndHS038(sfObj *obj) { ev_hospital0_hs04_elvdoor_end(obj); }

// PC 0x00507a10
static void DemoEventInitHS040(sfObj *obj)
{
    DemoSetLightEffectPow(0);
    DemoEventInitStageStart(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
