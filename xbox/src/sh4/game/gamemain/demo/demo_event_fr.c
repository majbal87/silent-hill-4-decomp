/* sh4/game/gamemain/demo/demo_event_fr.c: demos of the forest: 9 its first, 17 the last of the first visit, in which Jasper burns, and 18, in
   scene 16, with a candle. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2e0c28, without the three numbers of sh4.h in front of them */
#include "game_demo.h"
#include "sg_light.h"

static void DemoEventInitFR017(sfObj *obj);
static void DemoEventExecFR017(sfObj *obj);
static void DemoEventEndFR017(sfObj *obj);
static void DemoEventInitFR018(sfObj *obj);
static void DemoEventExecFR018(sfObj *obj);
static void DemoEventEndFR018(sfObj *obj);

static int demo017_effect;                      /* 1: Jasper burns */

DemoEventTable demo_event_fr009 = { 9, DemoEventInitStageStart, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };
DemoEventTable demo_event_fr012 = { 12, 0, 0, 0, 0 };
DemoEventTable demo_event_fr017 = { 17, DemoEventInitFR017, DemoEventExecFR017, DemoEventEndFR017, (DemoEventFunc)DemoEventDrawStageFinish };
DemoEventTable demo_event_fr018 = { 18, DemoEventInitFR018, DemoEventExecFR018, DemoEventEndFR018, 0 };

// XBOX 0x00108d70 PC 0x00507820
static void DemoEventInitFR017(sfObj *obj)
{
    DemoEventStageFinishSetTime(520);
    sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_ADD);
    demo017_effect = 0;
}

/* From the first frame on Jasper burns, more strongly from 950 on, and from 1045 on the floor under him burns too. */
// XBOX 0x00108d90 PC 0x00507840
static void DemoEventExecFR017(sfObj *obj)
{
    int i;

    if (!demo017_effect) {
        /* the light that throws the shadows lights the map too */
        for (i = 0; i < DemoGetNLight(); i++) {
            if (DemoGetLight(i)->is_shadow_light) {
                sfLightActivateForBg(DemoGetLight(i)->light_id);
                break;
            }
        }
        JasperFire_FromBody_Genarate(1);
        demo017_effect = 1;
    } else {
        if (DemoEventJustTime(950)) JasperFire_FromBody_PowerUp(1);
        if (DemoEventJustTime(1045)) JasperFire_FromFloor_Generate(1);
        JasperFire_FromBody_Renewal();
    }
}

/* Sets the mode that DemoEventInitFR017 has set already, so it stays after the demo. SG_EM_LIGHTING_OFF was probably meant: the flat, where the game
   goes on, sets no mode. */
// XBOX 0x00108e30 PC 0x005078e0
static void DemoEventEndFR017(sfObj *obj)
{
    sgEMRenderStateSetLightingMode(SG_EM_LIGHTING_ADD);
    DemoEventEndStageFinish(obj);
}

// XBOX 0x0010aa10 PC 0x00507340
static void DemoEventInitFR018(sfObj *obj) { DemoSetLightEffectPow(0); }

/* lights a candle in the first frame: its flame, and a light in the same place that also lights the map */
// XBOX 0x00108e40 PC 0x005078f0
static void DemoEventExecFR018(sfObj *obj)
{
    sgLight *wk;
    u32 id;

    if (!obj->step) {
        sgVec4 color = { 0.89f, 0.67f, 0.542f, 1.0f };
        sgVec4 pos = { -239.28516f, -313.9359f, -678.0801f };
        obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(sgLight));
        wk = (sgLight *)obj->work_pt1;
        sgLightConstruct(wk);
        sgLightSetSpecularOff(wk);
        sgLightSetType(wk, SG_LIGHT_POINT);
        sgLightSetColor(wk, color);
        sgLightSetFalloff(wk, METER(1.0f), METER(5.0f));
        sgLightSetPosition(wk, pos);
        id = sfLightAdd(wk);
        sfLightActivateForBg(id);
        CandlestickFire_Generate(1, pos, METER(1.0f), METER(0.2f), 1);
        obj->step++;
    }
}

// XBOX 0x00172250 PC 0x00401000
static void DemoEventEndFR018(sfObj *obj) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
