/* sh4/game/gamemain/demo/demo_event_sb.c: demos of the subway: 1 its first, 6 the last of the first visit, and 7, in scene 20, probably with Cynthia's
   ghost ("cyoh"; its model is of the archive enemy_model_cyo.bin). */
#include "game_demo.h"
#include "sg_terender.h"

static void DemoEventExecFR002(sfObj *obj);
static void DemoEventExecFR004(sfObj *obj);
static void DemoEventInitFR017(sfObj *obj);
static void set_reverse(sfObj *obj);
static void reset_transparency(sfObj *obj);
static void DemoEventInitSB007(sfObj *obj);
static void DemoEventExecSB007(sfObj *obj);

static int demo007_init;                        /* 1: the ghost has its two functions */

DemoEventTable demo_event_sb001 = { 1, DemoEventInitStageStart, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };
DemoEventTable demo_event_sb002 = { 2, DemoEventExecFR002, 0, 0, 0 };
DemoEventTable demo_event_sb004 = { 4, 0, DemoEventExecFR004, 0, 0 };
DemoEventTable demo_event_sb006 = { 6, DemoEventInitFR017, 0, DemoEventEndStageFinish, (DemoEventFunc)DemoEventDrawStageFinish };
DemoEventTable demo_event_sb007 = { 7, DemoEventInitSB007, DemoEventExecSB007, 0, 0 };

/* The names of these three speak of the forest ("FR"), and the first of "Exec", but they belong to the demos 2, 4 and 6 of the subway. */
// XBOX 0x0010aa10 PC 0x00507340
static void DemoEventExecFR002(sfObj *obj) { DemoSetLightEffectPow(0); }

// XBOX 0x00172250 PC 0x00401000
static void DemoEventExecFR004(sfObj *obj) {}

// XBOX 0x0010aa20 PC 0x00509590
static void DemoEventInitFR017(sfObj *obj) { DemoEventStageFinishSetTime(1179); }

/* called before the ghost is drawn: its colors are taken away from the picture behind it */
// XBOX 0x0010aa30 PC 0x0045c840
static void set_reverse(sfObj *obj)
{
    sgTERenderStateSetGS_ALPHA(ALPHA_SUB);
    sgTERenderStateSetGS_TEST(TEST_NEAR_RGB);
}

/* called after it is drawn */
// XBOX 0x00108c80 PC 0x005095a0
static void reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

/* sets up a shadow that belongs to no visible object */
// XBOX 0x0010aa50 PC 0x005095b0
static void DemoEventInitSB007(sfObj *obj)
{
    sgVec4 pos = { 50.0f, -20.0f, 0.0f, 1.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };
    DemoEventSetOkimono(0, 0, ARC(FILE_SB20, 5), pos, rot);
    demo007_init = 0;
}

// XBOX 0x0010aad0 PC 0x00509630
static void DemoEventExecSB007(sfObj *obj)
{
    sfObj *cyoh_obj;

    if (!demo007_init) {
        cyoh_obj = DemoGetsfObj(DEMO_CHARA_CYNTHIA_GHOST);
        GameObjSetPreRenderFunc(cyoh_obj, set_reverse);
        GameObjSetPostRenderFunc(cyoh_obj, reset_transparency);
        demo007_init = 1;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
