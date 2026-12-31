/* sh4/game/gamemain/demo/demo_event_ep.c: demos of the last stage. 69 plays in the ritual chamber, the room of the last fight: the great wheel
   of thorns ("toge") turns, and the pool of blood under it is there only at times. 70 has the same wheel and pool; in 71 the child fades away.
   Nothing in the game starts 70 and 71, and the endings that the player sees are films (event/last0/ev_last0_demo.c). */
#include "game_demo.h"
#include "sg_terender.h"
#include "ev_last0.h"

typedef struct {
    int step;                                   /* 0 EP071_STEP_... */
    sfObj *obj;                                 /* 4 the child */
    float alpha;                                /* 8 how much of him is still to be seen: 1 to 0 */
} Ep071Work;

static void DemoEventInitLS069(sfObj *obj);
static void DemoEventExecLS069(sfObj *obj);
static void DemoEventDrawLS069(sfObj *obj);
static void DemoEventEndLS069(sfObj *obj);
static void DemoEventInitLS070(sfObj *obj);
static void DemoEventExecLS070(sfObj *obj);
static void ep071_set_transparency(sfObj *obj);
static void ep071_reset_transparency(sfObj *obj);
static void DemoEventInitEp071(sfObj *obj);
static void DemoEventExecEp071(sfObj *obj);

/* the steps of DemoEventExecLS069 (sfObj.step), for 69 and 70 */
#define LS069_STEP_INIT 0
#define LS069_STEP_PLAY 1
/* the steps of DemoEventExecEp071 */
#define EP071_STEP_FIND_CHILD 0
#define EP071_STEP_FADE       1                 /* after it he is gone, and nothing more is to do */

sfObj *demo069_obj;                             /* the wheel of thorns, for 69 and 70 */
static Ep071Work ep071wk;

DemoEventTable demo_event_ls069 = { 69, DemoEventInitLS069, DemoEventExecLS069, DemoEventEndLS069, DemoEventDrawLS069 };
DemoEventTable demo_event_ls070 = { 70, DemoEventInitLS070, DemoEventExecLS070, DemoEventEndLS069, DemoEventDrawLS069 };
DemoEventTable demo_event_ep071 = { 71, DemoEventInitEp071, DemoEventExecEp071, 0, 0 };

// XBOX 0x0010aa10 PC 0x00507340
static void DemoEventInitLS069(sfObj *obj) { DemoSetLightEffectPow(0); }

/* The 1 of LastPoolSurface_Stop and _Start means the pool of the demos; the game has one of its own. */
// XBOX 0x00108aa0 PC 0x00507540
static void DemoEventExecLS069(sfObj *obj)
{
    switch (obj->step) {
    case LS069_STEP_INIT:
        demo069_obj = ev_last0_ls02_toge_construct_for_demo();
        ev_last0_ls02_toge_init(demo069_obj);
        obj->step++;
        /* fall through */
    case LS069_STEP_PLAY:
        ev_last0_ls02_toge_exec(demo069_obj);
        if (DemoEventJustTime(530)) LastPoolSurface_Stop(1);
        if (DemoEventJustTime(1700)) LastPoolSurface_Start(1);
        if (DemoEventJustTime(1840)) LastPoolSurface_Stop(1);
        if (DemoEventJustTime(2300)) LastPoolSurface_Start(1);
        if (DemoEventJustTime(2355)) LastPoolSurface_Stop(1);
        break;
    }
}

// XBOX 0x00108b70 PC 0x00507610
static void DemoEventDrawLS069(sfObj *obj) { ev_last0_ls02_toge_draw(demo069_obj); }

// XBOX 0x00108b80 PC 0x00507620
static void DemoEventEndLS069(sfObj *obj)
{
    ev_last0_ls02_toge_end(demo069_obj);
    ev_last0_ls02_toge_destruct_for_demo(demo069_obj);
    demo069_obj = 0;
}

// XBOX 0x00108bb0 PC 0x00507650
static void DemoEventInitLS070(sfObj *obj)
{
    DemoEventInitLS069(obj);
    DemoSetLightEffectPow(0);
}

// XBOX 0x00108bd0 PC 0x00507670
static void DemoEventExecLS070(sfObj *obj)
{
    DemoEventExecLS069(obj);
    if (DemoEventJustTime(250)) LastPoolSurface_Stop(1);
}

/* Called before the child is drawn: he is drawn as transparent as ep071wk.alpha says. */
// XBOX 0x00108c00 PC 0x005076a0
static void ep071_set_transparency(sfObj *obj)
{
    Ep071Work *wk;
    int a;

    wk = &ep071wk;
    a = ftoi(128.0f * wk->alpha);
    a = (int)sgMathClampF(0.0f, 128.0f, (float)a);      /* the Xbox's order: 0, then 128 as the lower and a as the upper limit, which gives the
                                                           smaller of 128 and a. The PC has 128, 0, a, which comes to the same */
    sgTERenderStateSetGS_ALPHA((unsigned __int64)a << 32 | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR);
}

/* called after he is drawn */
// XBOX 0x00108c80 PC 0x00507240
static void ep071_reset_transparency(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
}

// XBOX 0x00108c90 PC 0x00507750
static void DemoEventInitEp071(sfObj *obj) { memset(&ep071wk, 0, sizeof ep071wk); }

// XBOX 0x00108cb0 PC 0x00507770
static void DemoEventExecEp071(sfObj *obj)
{
    Ep071Work *wk;
    int demo_flame;

    wk = &ep071wk;
    switch (wk->step) {
    case EP071_STEP_FIND_CHILD:
        wk->obj = DemoGetsfObj(DEMO_CHARA_CHILD);
        if (!wk->obj) break;
        wk->step++;
        break;
    case EP071_STEP_FADE:
        demo_flame = (int)DemoGetCurrentTime();
        if (demo_flame >= 939) {
            GameObjEntryCharacter(wk->obj, 0);          /* gone */
            wk->step++;
        } else if (demo_flame >= 909) {                 /* he fades away in a second */
            wk->alpha = 1.0f - (demo_flame - 909) / 30.0f;
            GameObjSetPreRenderFunc(wk->obj, ep071_set_transparency);
            GameObjSetPostRenderFunc(wk->obj, ep071_reset_transparency);
        }
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
