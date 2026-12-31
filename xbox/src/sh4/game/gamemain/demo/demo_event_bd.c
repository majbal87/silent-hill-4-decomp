/* sh4/game/gamemain/demo/demo_event_bd.c: what the program adds to the demos of the building: 34 its first, 36 in the elevator (event 36, nothing
   is added), 37 the last of the first visit, with Richard in the electric chair, and 39 in scene 4 on the second visit (event 48). Times are frames
   of the demo. */
#include "game_demo.h"
#include "sg_terender.h"

static float child_alpha;                       /* how much of the child is still to be seen in demo 37: 1 to 0 */

static void bd15_set_transparency(sfObj *obj);
static void bd15_reset_transparency(sfObj *obj);
static void DemoEventInitBD037(sfObj *obj);
static void DemoEventExecBD037(sfObj *obj);
static void DemoEventEndBD037(sfObj *obj);
static void DemoEventInitBD039(sfObj *obj);

DemoEventTable demo_event_bd034 = { 34, DemoEventInitStageStart, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };
DemoEventTable demo_event_bd036 = { 36, 0, 0, 0, 0 };
DemoEventTable demo_event_bd037 = { 37, DemoEventInitBD037, DemoEventExecBD037, DemoEventEndBD037, (DemoEventFunc)DemoEventDrawStageFinish };
DemoEventTable demo_event_bd039 = { 39, DemoEventInitBD039, 0, 0, 0 };

/* The next two are called before and after the child is drawn. The PC's own calls for the fading (pcSetFadeColor, shaderSetPixel) are not in the
   Xbox program. The second is the same as ep071_reset_transparency, and the linker kept that one. */
// XBOX 0x00108760 PC 0x00507190
static void bd15_set_transparency(sfObj *obj)
{
    int a;

    a = ftoi(128.0f * child_alpha);
    a = (int)sgMathClampF(0.0f, 128.0f, (float)a);     /* the Xbox's order: 0, then 128 as the lower and a as the upper limit, which gives the
                                                          smaller of 128 and a. The PC has 128, 0, a, which comes to the same */
    sgTERenderStateSetGS_ALPHA((unsigned __int64)a << 32 | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR);
}

// XBOX 0x00108c80 PC 0x00507240
static void bd15_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

// XBOX 0x001087e0 PC 0x00507260
static void DemoEventInitBD037(sfObj *obj)
{
    DemoSetLightEffectPow(0);
    ElectricChair_SparkSmoke();
    DemoEventStageFinishSetTime(828);           /* the grain grows for that long before the end */
}

// XBOX 0x00108800 PC 0x00507280
static void DemoEventExecBD037(sfObj *obj)
{
    sfObj *child_obj;

    if (DemoEventJustTime(377) || DemoEventJustTime(378)) ElectricChair_LineSpark_FromHenry();
    if (DemoEventJustTime(580)) ElectricChair_BodySmoke_Weak();
    if (DemoEventJustTime(1570)) ElectricChair_BodySmoke_Strong();

    if (DemoEventDuringTime(900, 938)) {        /* the child fades away */
        child_obj = DemoGetsfObj(DEMO_CHARA_CHILD);
        child_alpha = (938.0f - DemoGetCurrentTime()) / 38.0f;
        GameObjSetPreRenderFunc(child_obj, bd15_set_transparency);
        GameObjSetPostRenderFunc(child_obj, bd15_reset_transparency);
    }
}

// XBOX 0x001088b0 PC 0x00507330
static void DemoEventEndBD037(sfObj *obj) { DemoEventEndStageFinish(); }
// XBOX 0x0010aa10 PC 0x00507340
static void DemoEventInitBD039(sfObj *obj) { DemoSetLightEffectPow(0); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
