/* sh4/game/event/3ldk0/ev_3ldk0_demowake.c: the demos in which Henry wakes up in his bedroom, when he comes back to the flat from another place.
   ev_3ldk0_rl01_wakedemo is the event that starts: it looks for the first demo whose flags allow it and takes over its functions. */
#include "ev_3ldk0.h"
#include "camera_3ldk_work.h"

/* Henry looks into this direction, at the height of his eyes. rad: radians */
// XBOX 0x000d69f0 PC 0x004d3790
void ev_3ldk0_set_player_lookat(float rad)
{
    sgVec4 dir;
    sgVec4 pos;
    static float len = 300.0f;

    Player3ldkGetEyePos(pos);
    CalcDirvectorXZ_Radian(dir, rad, len);
    sgVector3Add(pos, pos, dir);
    Player3ldkForceLookAt(pos);
}

/* Puts Henry at a place of the bedroom and lets him look into a direction, while the picture is dark.
   XBOX: a function of its own, called twice; the PC program has its instructions inside the two callers, so there is no PC place. */
// XBOX 0x000d6a40
static void set_wakeup_startpos_at_fade(float x, float z, float angle)
{
    sgVec4 ppos;

    PlayerGetPos(ppos, 0);
    ppos[0] = x;
    ppos[2] = z;
    ev_3ldk0_set_player_lookat(angle);
    PlayerSetLocalPos(ppos, 0);
}

/* RL_MAP_BEDROOM_DAYTIME, the bedroom from the end of the prologue to that of the water prison: there the demo must draw the telephone itself
   (ev_3ldk0_demo.c). */
// XBOX 0x000d6cc0 PC 0x004d37f0
static int ev_wakedemo_common_init(sfObj *obj)
{
    if (gamew.real_scene == RL_MAP_BEDROOM_DAYTIME) ev_rl01a_demo_init(obj);
    else ev_demo_init(obj);
    DemoSetSeamless(1);
    return 1;
}

// XBOX 0x000d6ac0 PC 0x004d3840
static int ev_wakedemo_common_draw(sfObj *obj)
{
    if (gamew.real_scene == RL_MAP_BEDROOM_DAYTIME) return ev_rl01a_demo_draw(obj);
    return ev_demo_draw(obj);
}

/* The play goes on without a cut: Henry stands where the demo's camera is and looks where it looks. If the player skipped the demo, he stands at a
   fixed place instead and the picture comes back from the dark. */
// XBOX 0x000d6ae0 PC 0x004d3860
static int ev_wakedemo_common_end(sfObj *obj)
{
    static int f1 = 1;                          /* these two are never changed */
    static int f2 = 1;
    static int unknown = 1;                     /* never read */
    static float lookdist = 1.0f;

    DemoModeExit();
    miscItemmenuDispOn();
    miscGaugeDispOn();
    miscCursorDispOn();
    if (!WasDemoCanceled()) {
        /* ORDER: declared inside this block (docs/evidence.md) */
        static sgVec4 cpos, ppos, prot;
        static float angle;
        static sgVec4 vz, vz2, look;

        sfCameraGetPos(cpos);
        sfCameraGetDirZ(vz);

        if (f1) {
            sgVectorCopy(ppos, cpos);
            ppos[1] = -18.0f;
            PlayerSetLocalPos(ppos, 0);
            cpos[1] = Camera3ldkGetHeight();
            Camera3ldkForcePos(cpos);
        }
        if (f2) {
            angle = CalcRadianXZ_V2V(vz, sg_vector_zero);
            sgVectorClear(prot);                /* prot is never read */
            prot[1] = angle;
            sgVector3Scale(vz2, vz, lookdist);
            sgVector3Add(look, cpos, vz2);
            Player3ldkForceLookAt(look);
        }
    } else {
        set_wakeup_startpos_at_fade(416.975f, -334.6f, -1.37075f);
        sfFilterAutoFadeSetCurrent(0x80);
    }

    GameSetContinue();
    WakuupDemoSetDisable();
    return 1;
}

/* --------- 63: the beginning of the game: Henry wakes up in the prologue. The menus' cursor is made invisible for it */

// XBOX 0x000d6c20 PC 0x004d3a40
static int ev_063_init(sfObj *obj)
{
    miscCursorSetBaseAlphaRatio(0.0f);
    return ev_wakedemo_common_init(obj);
}
static unsigned int ev_3ldk0_rl01_063_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_063 = {
    63, ev_demo_trgchk, ev_063_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_063_file, { 45 }
};

/* --------- the later ones: each is played once, at a return to the flat after a part of the story. 11: the beginning of the subway; 18: the end of the
   subway, 29: of the forest, 106: of the water prison */

static unsigned int ev_3ldk0_rl01_011_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_011 = {
    11, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_011_file, { 54 }
};
static unsigned int ev_3ldk0_rl01_018_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_018 = {
    18, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_018_file, { 57 }
};
static unsigned int ev_3ldk0_rl01_029_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_029 = {
    29, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_029_file, { 79 }
};
static unsigned int ev_3ldk0_rl01_106_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };  /* not used: the driver has none */
_EventDriver ev_3ldk0_rl01_106 = {
    106, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, 0, { 87 }
};

/* 1: after the prologue and the film that follows it (event 68). Fades in and out in two seconds */
// XBOX 0x000d6c70 PC 0x004d3aa0
static int ev_rl01a_demo_001_exec(sfObj *obj) { return ev_demo_exec_nfade(obj, 2.0f, 2.0f); }

// XBOX 0x000d6c90 PC 0x004d3ac0
static int ev_rl01a_demo_001_end(sfObj *obj)
{
    set_wakeup_startpos_at_fade(276.033f, -423.767f, -0.73f);
    GameSetContinue();
    WakuupDemoSetDisable();
    return ev_demo_end(obj);
}

static unsigned int ev_3ldk0_rl01_001_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_001 = {
    1, ev_demo_trgchk, ev_rl01a_demo_init, ev_rl01a_demo_001_exec, ev_wakedemo_common_draw, ev_rl01a_demo_001_end, ev_3ldk0_rl01_001_file, { 74 }
};

/* 145: after the end of the apartments, 164: when the flat has become haunted. 221, with the demo of 164 again, never begins: it waits for flag 2052,
   which only event 220 of the last stage would set, and there is no such event */
static unsigned int ev_3ldk0_rl01_145_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_145 = {
    145, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_145_file, { 62 }
};
static unsigned int ev_3ldk0_rl01_164_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_164 = {
    164, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_164_file, { 63 }
};
static unsigned int ev_3ldk0_rl01_221_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_221 = {
    221, ev_demo_trgchk, ev_wakedemo_common_init, ev_demo_exec, ev_wakedemo_common_draw, ev_wakedemo_common_end, ev_3ldk0_rl01_221_file, { 63 }
};

/* --------- at all other returns: demo 150, which is broken off after 120 frames. Only after the end of the building and before
   the apartments begin (EVENT_BD_LAST_DEMO_OVER, EVENT_IE_FIRST_DEMO_OVER) it is played to its end */

static int ev_wakedemo_allpurpose_init(sfObj *obj) { return ev_wakedemo_common_init(obj); }

// XBOX 0x000d6d10 PC 0x004d3b20
static int ev_wakedemo_allpurpose_exec(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_BD_LAST_DEMO_OVER) || EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) {
        if (DemoEventJustTime(120)) DemoEndSignal();
    }
    return ev_demo_exec(obj);
}

// XBOX 0x000d6d40 PC 0x004d3b50
static int ev_wakedemo_allpurpose_end(sfObj *obj)
{
    ev_wakedemo_common_end(obj);
    return 1;
}
static unsigned int ev_wakedemo_allpurpose_01_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };
_EventDriver ev_wakedemo_allpurpose_01 = {
    0, ev_demo_trgchk, ev_wakedemo_allpurpose_init, ev_wakedemo_allpurpose_exec, ev_wakedemo_common_draw, ev_wakedemo_allpurpose_end,
    ev_wakedemo_allpurpose_01_file, { 150 }
};

/* --------- the event that the scenes have. It has no number and no functions but these two: its init chooses a demo and puts that one's number,
   functions and files into the running event */

/* The first whose flags allow it is taken. The order is that of the story, from its end. */
static _EventDriver *wakedemo_exclusive[] = {
    &ev_3ldk0_rl01_221, &ev_3ldk0_rl01_164, &ev_3ldk0_rl01_145, &ev_3ldk0_rl01_106, &ev_3ldk0_rl01_029, &ev_3ldk0_rl01_018, &ev_3ldk0_rl01_011,
    &ev_3ldk0_rl01_001, &ev_3ldk0_rl01_063
};
static _EventDriver *wakedemo_allpurpose[] = { &ev_wakedemo_allpurpose_01 };

// XBOX 0x000d6d60 PC 0x004d3b70
static _EventDriver *ev_3ldk0_rl01_wakedemo_get_evdrv(void)
{
    int i;
    for (i = 0; i < sizeof(wakedemo_exclusive) / sizeof(wakedemo_exclusive[0]); i++) {
        if (EventTriggerCheckFlag(wakedemo_exclusive[i]) && EventTriggerCheckFunc(wakedemo_exclusive[i])) return wakedemo_exclusive[i];
    }
    return wakedemo_allpurpose[sgMathRandI() % (sizeof(wakedemo_allpurpose) / sizeof(wakedemo_allpurpose[0]))];
}

/* Not if Henry comes from another room of the flat: each demo ends with WakuupDemoSetDisable. WakuupDemoSetEnable is called when he goes into a hole,
   in the flat or elsewhere (hole_ctrl.c), and after the film of event 68. */
// XBOX 0x000d6db0 PC 0x004d3bc0
static int ev_3ldk0_rl01_wakedemo_trgchk(sfObj *obj) { return WakuupDemoCheckEnable() != 0; }

// XBOX 0x000d6dc0 PC 0x004d3bd0
static int ev_3ldk0_rl01_wakedemo_init(sfObj *obj)
{
    _EventDriver *wake_evdrv;
    _EventInst *evinst;
    EventFunc init;
    sfWork val;

    wake_evdrv = ev_3ldk0_rl01_wakedemo_get_evdrv();
    evinst = EventObjEventinst(obj);
    EventInstSetEventNumber(evinst, EventDriverEvnum(wake_evdrv));
    init = EventDriverInitFunc(wake_evdrv);
    EventInstSetInitFunc(evinst, init);
    EventInstSetExecFunc(evinst, EventDriverExecFunc(wake_evdrv));
    EventInstSetDrawFunc(evinst, EventDriverDrawFunc(wake_evdrv));
    EventInstSetEndFunc(evinst, EventDriverEndFunc(wake_evdrv));
    EventInstSetFileList(evinst, EventDriverFileList(wake_evdrv));
    val = EventDriverVal(wake_evdrv, 0);
    EventInstSetVal(evinst, 0, val);
    init(obj);
    return 1;
}
_EventDriver ev_3ldk0_rl01_wakedemo = { 0, ev_3ldk0_rl01_wakedemo_trgchk, ev_3ldk0_rl01_wakedemo_init, 0, 0, 0, blank_loadfiles };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
