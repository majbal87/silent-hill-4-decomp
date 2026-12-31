/* sh4/game/event/3ldk0/ev_3ldk0_peepdoor.c: what Henry sees through the peephole of the front door: the hallway, sometimes with somebody in it.

   The first time is event 3, ev_3ldk0_rl00_003. From then on it is ev_peepdoor: get_demo_info chooses who is there, and ev_peepdoor_event_set gives
   the event the functions for it: ev_peepdoor_exec and its neighbors play a demo in the hallway, ev_peepdoor_hallway_exec and its neighbors show
   the hallway without one. The choice goes in this order:
   - the scenes of the story, as soon as their flags allow them (event_demo_tbl);
   - after event 2280 of the apartment world nobody else;
   - if enough time has passed since somebody was there, one of the others at random (other_demo_tbl);
   - else the empty hallway.
   gamew.pre_door_demo_no and pre_door_timer remember who was there last and when: ev_3ldk0_peeproom.c does not show Eileen in her room right after
   she was in the hallway. */
#include "ev_3ldk0.h"
#include "sg_dma.h"
#include "pc_misc.h"            /* waitScreenAllow */

/* files: the characters of the demos are DEMO_FILE_... in gamemain.h, and ... */
#define WALTER_FILE    FILE_KL1HK
/* ... and what every look needs */
#define HALLWAY_FILE   FILE_RL06A               /* the hallway's model and, as file 1, its texture */
#define PEEP_VIEW_ANGLE RAD(90.0f)
#define MES_CHECK_ON_NEIGHBOR 209               /* "BETTER CHECK ON YOUR NEIGHBOR SOON!", in MES_PACK_3LDK */

static struct {
    int model_draw_flag;                        /* 0 1: PEEPDOOR_TEXT: the text is on the wall */
    int message_draw_flag;                      /* 4 1: and shown as a message, once the picture is clear */
} rl_text;
static short demo_end_flag;                     /* only set to 0, nobody asks for it */

typedef struct {
    int demo_num;                               /* 00 PEEPDOOR_... */
    int flag;                                   /* 04 the event flag that is set when it has been seen; 0: none */
    unsigned int *file_tbl;                     /* 08 */
    unsigned int timer;                         /* 0c not used; in ev_3ldk0_peeproom.c it is */
    sgEMModel em_model;                         /* 10 the hallway */
    unsigned char is_cancel_ok;                 /* 24 1: KEY_CANCEL ends it. What skips any demo ends it with 0 too (DemoSkipMain) */
} PeepdoorWork;                                 /* 0x28 bytes. XBOX: the PC's structure has one field more, addr_check: the top of the stack memory before the
                                                   files were loaded, which the PC program frees down to when the look ends. The Xbox program has neither
                                                   the field nor the calls of sfMemoryStackAlloc and sfMemoryStackSaveFree. */

/* Sets the fog of a demo; for PEEPDOOR_NOBODY, the hallway without a demo, that of DEMO_DOOR_TEXT. */
// XBOX 0x000da5a0 PC 0x004d7420
static void ev_peepdoor_fog_set(int demo_id)
{
    DemoParam param;
    unsigned char col[4];

    param = GetDemoParam(demo_id);
    if (demo_id == PEEPDOOR_NOBODY) param = GetDemoParam(DEMO_DOOR_TEXT);
    col[0] = param.color_r;
    col[1] = param.color_g;
    col[2] = param.color_b;
    sfSceneSetFogEnable(1);
    sfSceneSetFogColor(col);
    sfSceneSetFogPower((float)param.near_, param.near_value, (float)param.far_, param.far_value);
    sfSysEnvSetClearColor(col);
}

/* The camera stands at the peephole, and the player can turn it a little (peepdoor_get_camera_vwm). For the hallway without a demo ... */
static void force_camera_set(void)
{
    sgMat4 vwm;

    peepdoor_get_camera_vwm(vwm);
    sfCameraSetViewWorldMatrix(vwm);
    sfCameraSetViewAngle(PEEP_VIEW_ANGLE);
}

/* ... and for a demo, instead of the demo's own camera. */
static void force_demo_camera_set(void)
{
    sgMat4 vwm;

    peepdoor_get_camera_vwm(vwm);
    DemoSetJackCamera(1);
    DemoSetJackCameraParam(vwm, PEEP_VIEW_ANGLE);
}

/* ---------------------------------------------------------------- the hallway without a demo: PEEPDOOR_NOBODY and PEEPDOOR_TEXT */

#define LOOK_STEP_BEGIN 0                       /* sfObj.step, also of ev_peepdoor_exec */
#define LOOK_STEP_LOOK  1
#define LOOK_STEP_DARK  2

// XBOX 0x000da660 PC 0x004d74e0
static int ev_peepdoor_hallway_exec(sfObj *obj)
{
    int rtv = 0;
    PeepdoorWork *info;

    force_camera_set();
    switch (obj->step) {
    case LOOK_STEP_BEGIN:                       /* the hallway instead of the room; the picture gets clear in a second */
        GameGuiDispOff();
        sfObjSetThread(obj, GAME_THREAD_ALWAYS);
        sfPadActuatorStopAll();                 /* XBOX: the PC program has no call here */
        GameCommonMapDrawOff();
        info = (PeepdoorWork *)obj->work_pt0;
        if (info) {
            sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE));
            sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE + 0x10000));
            sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
        }

        ev_peepdoor_fog_set(PEEPDOOR_NOBODY);
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        gamew.now_peeping = 1;
        obj->step++;
        break;

    case LOOK_STEP_LOOK:                        /* until the player has seen enough */
        if (sfFilterAutoFadeCheckEnd() && rl_text.model_draw_flag) rl_text.message_draw_flag = 1;
        if (GamePadChkTrg(0, KEY_DEMOSKIP) || GamePadChkTrg(0, KEY_CANCEL)) {
            rl_text.message_draw_flag = 0;
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;

    case LOOK_STEP_DARK:                        /* dark again */
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

// XBOX 0x000da7d0 PC 0x004d7660
static int ev_peepdoor_hallway_draw(sfObj *obj)
{
    PeepdoorWork *info = (PeepdoorWork *)obj->work_pt0;

    if (info) {
        sgEMRenderDraw(&info->em_model);
        HandPrintDraw(0);
        if (rl_text.model_draw_flag) {
            TextPrintDraw(0);
            if (rl_text.message_draw_flag) MessageSubtitlesPut(MES_PACK_3LDK, MES_CHECK_ON_NEIGHBOR);
            else MessageClear();
        }
    }
    GamePeep(PEEP_DOOR);
    return 1;
}

/* BUG (original): GameDataSetFogData is missing here; the ends of all other looks through the two holes have it. So the living room keeps the fog of
   the hallway until its scene is built again or one of those puts it right. By day the two are the same; in the evening and at night they differ a
   little. */
// XBOX 0x000da850 PC 0x004d76e0
static int ev_peepdoor_hallway_end(sfObj *obj)
{
    sfCameraSetViewAngle(GetDemoDefViewAngle());
    GameCommonMapDrawOn();
    GameGuiDispOn();
    sfFilterAutoFadeSetCurrent(0x80);
    rl_text.model_draw_flag = 0;
    sfSdPause(SD_PAUSE_END);
    return 1;
}

static unsigned int ev_peepdoor_hallway_file[] = { HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };

/* ---------------------------------------------------------------- event 3: the first time */

/* DEMO_DOOR_TEXT plays in the living room: Henry finds "Don't go out!! Walter" on the inside of the door. Then he sees Eileen in the hallway. */

#define FIRST_STEP_BEGIN   0
#define FIRST_STEP_ROOM    1
#define FIRST_STEP_HALLWAY 2
#define FIRST_STEP_DARK    3

// XBOX 0x000da890 PC 0x004d7720
static int ev_3ldk0_rl00_003_init(sfObj *obj)
{
    _EventInst *evinst;
    PeepdoorWork *info;

    evinst = EventObjEventinst(obj);
    info = (PeepdoorWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PeepdoorWork)));
    if (info) sgEMModelConstruct(&info->em_model);

    EventInstSetFadeflag(evinst, 1);
    EventInstSetPlayerStop(evinst, 1);
    EventInstSetSubtitleDisable(evinst, 1);
    gamew.door_move_disable = 1;
    DemoSet(DEMO_DOOR_TEXT);
    SetDemoDefViewAngle();
    demo_end_flag = 0;
    ev_radio_end_reserved();
    sfSdPause(SD_PAUSE_NO_VOICES);                               /* the sounds of the flat are turned down */
    return 1;
}

// XBOX 0x000da910 PC 0x004d77b0
static int ev_3ldk0_rl00_003_exec(sfObj *obj)
{
    int rtv = 0;
    PeepdoorWork *info;

    if (obj->step >= FIRST_STEP_HALLWAY) force_demo_camera_set();
    switch (obj->step) {
    case FIRST_STEP_BEGIN:
        GameGuiDispOff();
        DemoModeEnter();
        gamew.now_peeping = 1;
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        obj->step++;
        break;

    case FIRST_STEP_ROOM:                       /* the living room; then it gets dark and the hallway takes its place */
        if (DemoMain()) {
            DemoSet(PEEPDOOR_FIRST);
            GameCommonMapDrawOff();
            sfPadActuatorStopAll();             /* XBOX: this and the two waitScreenAllow below are not in the PC program */
            info = (PeepdoorWork *)obj->work_pt0;
            if (info) {
                sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE));
                sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE + 0x10000));
                sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
            }
            sfFilterAutoFadeSetCurrent(0x80);
            obj->step++;
        }
        waitScreenAllow();
        DemoAutoFade();
        break;

    case FIRST_STEP_HALLWAY:
        if (DemoMain()) {
            ev_peepdoor_fog_set(PEEPDOOR_FIRST);
            obj->step++;
        }
        waitScreenAllow();
        DemoAutoFade();
        break;

    case FIRST_STEP_DARK:
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

// XBOX 0x000daa60 PC 0x004d7910
static int ev_3ldk0_rl00_003_draw(sfObj *obj)
{
    if (obj->step == FIRST_STEP_ROOM) RL00FridgeModelDraw();
    if (obj->step >= FIRST_STEP_HALLWAY) {
        sgEMRenderDraw(&((PeepdoorWork *)obj->work_pt0)->em_model);
        HandPrintDraw(0);
    }
    return 1;
}

// XBOX 0x000daaa0 PC 0x004d7950
static int ev_3ldk0_rl00_003_end(sfObj *obj)
{
    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    gamew.door_move_disable = 0;
    DemoModeExit();
    GameDataSetFogData();
    sfSdPause(SD_PAUSE_END);
    return 1;
}

/* FILE_DI50: thing 509, which Eileen has in demo 75 */
static unsigned int ev_3ldk0_rl00_003_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN, FILE_DI50, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl00_003 = {
    3, ev_demo_trgchk, ev_3ldk0_rl00_003_init, ev_3ldk0_rl00_003_exec, ev_3ldk0_rl00_003_draw, ev_3ldk0_rl00_003_end, ev_3ldk0_rl00_003_file
};

/* ---------------------------------------------------------------- the later times: the files */

/* The numbers in the names here and below are not those of the demos. 81, 21, 2204 and 2208 are events; 2029 to 2036 stand in no table of events.
   FILE_DI56 is thing 501, which is also in her first demo in her room (101), where she looks for her broom */
static unsigned int ev081_file[] = { DEMO_FILE_EILEEN, FILE_DI56, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };
static unsigned int ev021_file[] = { DEMO_FILE_EILEEN, DEMO_FILE_RICHARD, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };
static unsigned int ev2034_file[] = { DEMO_FILE_RICHARD, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };
static unsigned int ev030_b_file[] = { DEMO_FILE_SUPER, FILE_DI59, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };        /* thing 507, in demo 59 */
static unsigned int ev034_b_file[] = { DEMO_FILE_EILEEN, DEMO_FILE_SUPER, FILE_DI61, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };    /* thing 506 */
static unsigned int ev2029_file[] = { DEMO_FILE_SUPER, FILE_DI907, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };        /* thing 535 */
static unsigned int ev2208_file[] = { FILE_KMNK, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };                     /* character 322 */
static unsigned int ev2030_file[] = { WALTER_FILE, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };
static unsigned int ev_monster_file[] = { DEMO_FILE_SUPER, FILE_JIN, HALLWAY_FILE, PEEP_TEX_DOOR, EVENT_FILE_END };      /* character 516 */

/* ---------------------------------------------------------------- may it be shown? For event_demo_tbl */

/* A "check" says so. A "func" is called when its demo has been chosen, and ends the sound that made Henry look. */

/* Events without a driver: only their flags are asked, with EventFlagCheckMayBegin. ev_peepdoor sets them by itself (PeepdoorDemo.flag) */
#define PEEPDOOR_EVENT_TEXT           2204
#define PEEPDOOR_EVENT_SUPER_EILEEN   3033
#define PEEPDOOR_EVENT_SUPER_KEY      3031
#define PEEPDOOR_EVENT_EILEEN_RICHARD 3025

/* PEEPDOOR_SUPER_MONSTER: never. What PhenomGetStatus says is thrown away. */
// XBOX 0x000daaf0 PC 0x004d79c0
static int ev_3ldk_peepdoor_monster_check(void)
{
    PhenomGetStatus(PHENOM_ENT);
    return 0;
}

/* PEEPDOOR_HAUNTED: always, while the front door is haunted. */
// XBOX 0x000dab00 PC 0x004d79d0
int ev_3ldk_peepdoor_check_2208(void)
{
    int rtv = 0;
    if (PhenomGetStatus(PHENOM_ENT) == PHENOM_STAT_ON) rtv = 1;
    return rtv;
}

static void ev_3ldk_peepdoor_func_2208(void) {}

/* PEEPDOOR_TEXT: once, while the knocking of event 2203 goes on. Also sets the flag that puts the text on the wall. */
// XBOX 0x000dab20 PC 0x004d79f0
int ev_3ldk_peepdoor_check_2204(void)
{
    int rtv = 0;

    if (!EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER) && EventFlagCheckMayBegin(PEEPDOOR_EVENT_TEXT) == 1) {
        rl_text.model_draw_flag = 1;
        rtv = 1;
    }
    return rtv;
}

// XBOX 0x000dab50 PC 0x004d7a20
static void ev_3ldk_peepdoor_func_2204(void) { ev_3ldk0_2203_knock_off(); }

/* The next three: the demo has not been seen yet, and what announces it has been heard since Henry came to the flat (events 3032, 30 and 21 set
   EVENT_VOICE_BEGUN, BELL2_BEGUN and BELL_BEGUN, and ev_3ldk0_stage_init clears them). Here a voice, before Eileen and the superintendent talk ... */
// XBOX 0x000dab60 PC 0x004d7a30
int ev_3ldk_peepdoor_check_34b(void)
{
    int rtv = 0;
    if (EventFlagCheckMayBegin(PEEPDOOR_EVENT_SUPER_EILEEN) == 1) rtv = 1;
    return rtv;
}

// XBOX 0x000dab80 PC 0x004d7a50
static void ev_3ldk_peepdoor_func_34b(void) { ev_3ldk0_034a_voice_off(); }

/* ... the bell, before the superintendent tries his key ... */
// XBOX 0x000dab90 PC 0x004d7a60
int ev_3ldk_peepdoor_check_30b(void)
{
    int rtv = 0;
    if (EventFlagCheckMayBegin(PEEPDOOR_EVENT_SUPER_KEY) == 1) rtv = 1;
    return rtv;
}

// XBOX 0x000dabb0 PC 0x004d7a80
static void ev_3ldk_peepdoor_func_30b(void) { ev_3ldk0_030a_chaim_off(); }

/* ... and the bell, before Eileen and Richard talk. ev_3ldk0_peep.c asks this and the first too: then Eileen is not in her room. */
// XBOX 0x000dabc0 PC 0x004d7a90
int ev_3ldk_peepdoor_check_21(void)
{
    int rtv = 0;
    if (EventFlagCheckMayBegin(PEEPDOOR_EVENT_EILEEN_RICHARD) == 1) rtv = 1;
    return rtv;
}

// XBOX 0x000dabe0 PC 0x004d7ab0
static void ev_3ldk_peepdoor_func_21(void) { ev_3ldk0_021a_chaim_off(); }

/* ---------------------------------------------------------------- may it be shown? For other_demo_tbl */

/* The flags in these say how far the story is (event_flag_table_3ldk_wrap.c). */

/* how unlikely each of them is: a random number from 0 to 99 must be greater */
static const struct { int demo_no, prob; } demo_prob[] = {
    { PEEPDOOR_SUPER_1, 50 }, { PEEPDOOR_RICHARD_2, 20 }, { PEEPDOOR_RICHARD_1, 20 }, { PEEPDOOR_EILEEN, 5 },
    { PEEPDOOR_SUPER_3, 33 }, { PEEPDOOR_WALTER, 1 }, { PEEPDOOR_SUPER_2, 33 }, { PEEPDOOR_SUPER_4, 10 }
};

// XBOX 0x000dabf0 PC 0x004d7ac0
static int is_prob_ok(int demo_no)
{
    int prob;
    int i;

    prob = sgMathRandI() % 100;
    for (i = 0; i < sizeof(demo_prob) / sizeof(demo_prob[0]); i++) {
        if (demo_prob[i].demo_no == demo_no && prob > demo_prob[i].prob) return 1;
    }
    return 0;
}

/* The superintendent: from event 16 in the subway until Henry goes to the forest, and again between his own two scenes of the story (59 and 61). */
// XBOX 0x000dac30 PC 0x004d7b10
static int ev_3ldk_peepdoor_check_2029(void)
{
    int rtv = 0;
    if ((EVENT_FLAG_CHECK(EVENT_SB14_VOICE_OVER) && !EVENT_FLAG_CHECK(EVENT_FOREST_HOLE_ASKED))
        || (EVENT_FLAG_CHECK(EVENT_SUPER_TRIES_KEY) && !EVENT_FLAG_CHECK(EVENT_SUPER_WITH_EILEEN))) rtv = is_prob_ok(PEEPDOOR_SUPER_1);
    return rtv;
}

/* Richard, from his talk with Eileen (58) until Henry comes back from the forest. Until the second of his demos has been seen both are always
   possible, afterwards both are rare. */
// XBOX 0x000dac70 PC 0x004d7b50
static int ev_3ldk_peepdoor_check_2034(void)
{
    int rtv = 0;

    if (EVENT_FLAG_CHECK(EVENT_RICHARD_IN_HALLWAY) && !EVENT_FLAG_CHECK(EVENT_FR_LAST_DEMO_OVER)) {
        if (!EVENT_FLAG_CHECK(EVENT_PEEPDOOR_2034_SEEN)) {
            rtv = 1;
        } else {
            if (sgMathRandI() % 5 == 0) rtv = is_prob_ok(PEEPDOOR_RICHARD_2);
        }
    }
    return rtv;
}

// XBOX 0x000dacc0 PC 0x004d7bb0
static int ev_3ldk_peepdoor_check_2033(void)
{
    int rtv = 0;

    if (EVENT_FLAG_CHECK(EVENT_RICHARD_IN_HALLWAY) && !EVENT_FLAG_CHECK(EVENT_FR_LAST_DEMO_OVER)) {
        if (!EVENT_FLAG_CHECK(EVENT_PEEPDOOR_2034_SEEN)) {
            rtv = 1;
        } else {
            if (sgMathRandI() % 5 == 0) rtv = is_prob_ok(PEEPDOOR_RICHARD_1);
        }
    }
    return rtv;
}

/* Eileen, from the first demo of the forest to the last one of the water prison. Not if she was what Henry last saw in her room and began with it less
   than five minutes ago. */
// XBOX 0x000dad10 PC 0x004d7c10
static int ev_3ldk_peepdoor_check_2036(void)
{
    int rtv = 0;
    unsigned __int64 interval;
    int minute;

    if (gamew.pre_demo_index != EIL_DEMO_NOBODY) {
        interval = PlayTimeSince(gamew.pre_eil_timer);
        minute = sfSysEnvFPS() * 300;
        if (interval < minute) return 0;
    }
    if (EVENT_FLAG_CHECK(EVENT_FR_FIRST_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_MZ_LAST_DEMO_OVER)) rtv = is_prob_ok(PEEPDOOR_EILEEN);
    return rtv;
}

/* The superintendent again, after he has tried his key (59). */
// XBOX 0x000dad70 PC 0x004d7c70
static int ev_3ldk_peepdoor_check_2031(void)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_SUPER_TRIES_KEY)) rtv = is_prob_ok(PEEPDOOR_SUPER_3);
    return rtv;
}

/* Walter, once Henry has been in the apartment world. */
// XBOX 0x000dad90 PC 0x004d7c90
static int ev_3ldk_peepdoor_check_2035(void)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) rtv = is_prob_ok(PEEPDOOR_WALTER);
    return rtv;
}

/* the last two: the superintendent, as ev_3ldk_peepdoor_check_2031 */
// XBOX 0x000dadb0 PC 0x004d7cb0
static int ev_3ldk_peepdoor_check_2030(void)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_SUPER_TRIES_KEY)) rtv = is_prob_ok(PEEPDOOR_SUPER_2);
    return rtv;
}

// XBOX 0x000dadd0 PC 0x004d7cd0
static int ev_3ldk_peepdoor_check_2032(void)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_SUPER_TRIES_KEY)) rtv = is_prob_ok(PEEPDOOR_SUPER_4);
    return rtv;
}

/* ---------------------------------------------------------------- who is there? */

static __inline int clampI(int i, int min, int max) { if (i < min) return min; if (i > max) return max; return i; }

/* After somebody was there, nobody else comes for so many frames.
   BUG (original): three to five minutes were meant, but the random number is not brought into that range, only cut. sgMathRandI gives
   0 to 0x7fffffff, so it is five minutes but for a few times in a million. */
static unsigned int get_next_interval(void) { return clampI(sgMathRandI(), sfSysEnvFPS() * 180, sfSysEnvFPS() * 300); }

typedef struct {
    int demo_num;                               /* 00 these four: as in PeepdoorWork */
    int (*chk_func)(void);                      /* 04 may it be shown? */
    int flag;                                   /* 08 */
    unsigned int *file_tbl;                     /* 0c */
    void (*func)(void);                         /* 10 called when it has been chosen; 0: none */
    unsigned char is_cancel_ok;                 /* 14 */
} PeepdoorDemo;                                 /* 0x18 bytes */

/* Chooses who is there. If it is somebody, or only the text, that is noted in gamew. */
// XBOX 0x000dadf0 PC 0x004d7cf0
static const PeepdoorDemo *get_demo_info(void)
{
    static const PeepdoorDemo event_demo_tbl[] = {
        { PEEPDOOR_SUPER_MONSTER, ev_3ldk_peepdoor_monster_check, 0, ev_monster_file, 0, 1 },
        { PEEPDOOR_HAUNTED, ev_3ldk_peepdoor_check_2208, 0, ev2208_file, ev_3ldk_peepdoor_func_2208, 1 },
        { PEEPDOOR_TEXT, ev_3ldk_peepdoor_check_2204, EVENT_PEEPDOOR_TEXT_SEEN, ev_peepdoor_hallway_file, ev_3ldk_peepdoor_func_2204, 1 },
        { PEEPDOOR_SUPER_EILEEN, ev_3ldk_peepdoor_check_34b, EVENT_SUPER_WITH_EILEEN, ev034_b_file, ev_3ldk_peepdoor_func_34b, 0 },
        { PEEPDOOR_SUPER_KEY, ev_3ldk_peepdoor_check_30b, EVENT_SUPER_TRIES_KEY, ev030_b_file, ev_3ldk_peepdoor_func_30b, 0 },
        { PEEPDOOR_EILEEN_RICHARD, ev_3ldk_peepdoor_check_21, EVENT_RICHARD_IN_HALLWAY, ev021_file, ev_3ldk_peepdoor_func_21, 0 },
        { PEEPDOOR_EILEEN_SWEEPS, EvIsEileenSweeping, EVENT_EILEEN_SWEPT, ev081_file, 0, 1 }
    };
    static const PeepdoorDemo other_demo_tbl[] = {
        { PEEPDOOR_SUPER_1, ev_3ldk_peepdoor_check_2029, 0, ev2029_file, 0, 1 },
        { PEEPDOOR_RICHARD_2, ev_3ldk_peepdoor_check_2034, EVENT_PEEPDOOR_2034_SEEN, ev2034_file, 0, 1 },
        { PEEPDOOR_RICHARD_1, ev_3ldk_peepdoor_check_2033, 0, ev2034_file, 0, 1 },
        { PEEPDOOR_EILEEN, ev_3ldk_peepdoor_check_2036, 0, ev081_file, 0, 1 },
        { PEEPDOOR_SUPER_3, ev_3ldk_peepdoor_check_2031, 0, ev030_b_file, 0, 1 },
        { PEEPDOOR_WALTER, ev_3ldk_peepdoor_check_2035, 0, ev2030_file, 0, 1 },
        { PEEPDOOR_SUPER_2, ev_3ldk_peepdoor_check_2030, 0, ev030_b_file, 0, 1 },
        { PEEPDOOR_SUPER_4, ev_3ldk_peepdoor_check_2032, 0, ev030_b_file, 0, 1 }
    };
    static const PeepdoorDemo default_demo = { PEEPDOOR_NOBODY, 0, 0, ev_peepdoor_hallway_file, 0, 1 };
    const PeepdoorDemo *param;
    int i;
    int start;

    /* the scenes of the story: the first that is allowed */
    param = event_demo_tbl;
    for (i = 0; i < sizeof(event_demo_tbl) / sizeof(event_demo_tbl[0]); param++, i++) {
        if (param->chk_func && param->chk_func()) {
            gamew.pre_door_timer = GameGetPlayTime();
            gamew.door_interval = get_next_interval();
            gamew.pre_door_demo_no = param->demo_num;
            if (param->func) param->func();
            return param;
        }
    }

    /* event 2280 of the apartment world has happened: nobody comes any more */
    if (EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER)) {
        gamew.pre_door_timer = GameGetPlayTime();
        gamew.pre_door_demo_no = PEEPDOOR_NOBODY;
        return &default_demo;
    }

    /* the others: all in turn, beginning with any of them, until one is allowed */
    if (PlayTimeSince(gamew.pre_door_timer) > gamew.door_interval) {
        start = sgMathRandI() % (sizeof(other_demo_tbl) / sizeof(other_demo_tbl[0]));
        for (i = 0; i < sizeof(other_demo_tbl) / sizeof(other_demo_tbl[0]); i++) {
            param = &other_demo_tbl[(start + i) % (sizeof(other_demo_tbl) / sizeof(other_demo_tbl[0]))];
            if (param->chk_func && param->chk_func()) {
                gamew.pre_door_timer = GameGetPlayTime();
                gamew.door_interval = get_next_interval();
                gamew.pre_door_demo_no = param->demo_num;
                if (param->func) param->func();
                return param;
            }
        }
    }
    return &default_demo;
}

static int ev_peepdoor_exec(sfObj *obj);
static int ev_peepdoor_draw(sfObj *obj);
static int ev_peepdoor_end(sfObj *obj);

/* Gives the event the files and functions for what was chosen. The flag of the text is set here, that of a demo in ev_peepdoor_end. */
// XBOX 0x000db2c0 PC 0x004d8200
static void ev_peepdoor_event_set(sfObj *obj, PeepdoorWork *src)
{
    _EventInst *dst;

    if (obj) {
        dst = EventObjEventinst(obj);
        EventInstSetFileList(dst, src->file_tbl);
        if (src->demo_num == PEEPDOOR_NOBODY || src->demo_num == PEEPDOOR_TEXT) {
            EventInstSetExecFunc(dst, ev_peepdoor_hallway_exec);
            EventInstSetDrawFunc(dst, ev_peepdoor_hallway_draw);
            EventInstSetEndFunc(dst, ev_peepdoor_hallway_end);
            if (src->demo_num == PEEPDOOR_TEXT) EVENT_FLAG_ON(src->flag);
        } else {
            EventInstSetExecFunc(dst, ev_peepdoor_exec);
            EventInstSetDrawFunc(dst, ev_peepdoor_draw);
            EventInstSetEndFunc(dst, ev_peepdoor_end);
        }
    }
}

/* Which demo is to follow; 0: none, -1: no change.
   BUG (original): for 58, 59, 61 and 136 it has no effect. They are "endless" (DemoEventInitDoorPeepEndless in demo_event_rl.c): they stay on their
   last frame, and PlayDemo (game_demo.c) asks for that before it looks for a demo that follows. So Richard or the superintendent never comes back
   while the player goes on looking. */
// XBOX 0x000daf40 PC 0x004d7e60
static int decide_next_demo(int demo_num)
{
    int next_demo = -1;
    int prob;

    prob = sgMathRandI();
    switch (demo_num) {
    case PEEPDOOR_EILEEN_RICHARD:
    case PEEPDOOR_RICHARD_2:
        if (prob & 1) next_demo = PEEPDOOR_RICHARD_1;
        break;
    case PEEPDOOR_SUPER_KEY:
    case PEEPDOOR_SUPER_EILEEN:
        switch (prob % 3) {                     /* 2: no change (on the PC never 2) */
        case 0: next_demo = PEEPDOOR_SUPER_1; break;
        case 1: next_demo = PEEPDOOR_SUPER_3; break;
        }
        break;
    case PEEPDOOR_HAUNTED:                      /* never reached: demo_setting does not ask for it */
        next_demo = PEEPDOOR_NOBODY;
        break;
    }
    return next_demo;
}

/* Sets the demo and what follows it. Those below that follow themselves go on until the player looks away: four really begin again (131, 132, 134 and
   139), the other four are endless and stay on their last frame. */
// XBOX 0x000db000 PC 0x004d7f30
static void demo_setting(PeepdoorWork *info)
{
    int next_demo;

    DemoSet(info->demo_num);
    switch (info->demo_num) {
    case PEEPDOOR_EILEEN_SWEEPS:                /* for this one the answer is always -1 */
    case PEEPDOOR_EILEEN_RICHARD:
    case PEEPDOOR_SUPER_KEY:
    case PEEPDOOR_SUPER_EILEEN:
    case PEEPDOOR_RICHARD_2:
        next_demo = decide_next_demo(info->demo_num);
        if (next_demo != -1) DemoSetLoop(next_demo);
        break;
    case PEEPDOOR_SUPER_1:
    case PEEPDOOR_SUPER_2:
    case PEEPDOOR_SUPER_3:
    case PEEPDOOR_SUPER_4:
    case PEEPDOOR_RICHARD_1:
    case PEEPDOOR_WALTER:
    case PEEPDOOR_EILEEN:
    case PEEPDOOR_HAUNTED:
        DemoSetLoop(info->demo_num);
        break;
    }
}

/* ---------------------------------------------------------------- ev_peepdoor: every time but the first */

/* Not before the first time (event 3), and not when the door stands open. */
// XBOX 0x000db0b0 PC 0x004d7fe0
static int ev_peepdoor_trgchk(sfObj *obj)
{
    if (Room302EntranceOpen() == 1) return 0;
    if (EVENT_FLAG_CHECK(EVENT_PEEPHOLE_USED)) return ev_demo_trgchk(obj);
    return 0;
}

// XBOX 0x000db370 PC 0x004d82b0
static int ev_peepdoor_init(sfObj *obj)
{
    PeepdoorWork *info;
    const PeepdoorDemo *src;
    _EventInst *evinst;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PeepdoorWork));
    ev_3ldk0_2207_knock_off();                  /* does nothing: that knocking never begins (ev_3ldk0_etc.c) */
    info = (PeepdoorWork *)obj->work_pt0;
    if (info) {
        evinst = EventObjEventinst(obj);
        rl_text.model_draw_flag = 0;
        rl_text.message_draw_flag = 0;

        src = get_demo_info();
        info->demo_num = src->demo_num;
        info->flag = src->flag;
        info->file_tbl = src->file_tbl;
        info->is_cancel_ok = src->is_cancel_ok;
        ev_peepdoor_event_set(obj, info);
        demo_setting(info);
        if (info->demo_num == PEEPDOOR_EILEEN_SWEEPS) sfSdStop(SD_SWEEP_NOISE, SD_FADE_0_5_SEC);

        sgEMModelConstruct(&info->em_model);
        EventInstSetFadeflag(evinst, 1);
        EventInstSetPlayerStop(evinst, 1);
        EventInstSetSubtitleDisable(evinst, 1);
        SetDemoDefViewAngle();
        demo_end_flag = 0;
        ev_3ldk0_rl00_knock_off();
        ev_radio_end_reserved();
        sfSdPause(SD_PAUSE_NO_VOICES);
        return 1;
    }
    return 0;
}

// XBOX 0x000db0d0 PC 0x004d8000
static int ev_peepdoor_exec(sfObj *obj)
{
    int rtv = 0;
    PeepdoorWork *info = (PeepdoorWork *)obj->work_pt0;

    force_demo_camera_set();
    switch (obj->step) {
    case LOOK_STEP_BEGIN:
        GameGuiDispOff();
        DemoModeEnter();
        GameCommonMapDrawOff();
        sfPadActuatorStopAll();                 /* XBOX: this and waitScreenAllow below are not in the PC program */
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        {                                       /* the hallway instead of the room */
            PeepdoorWork *info = (PeepdoorWork *)obj->work_pt0;
            if (info) {
                sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE));
                sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(HALLWAY_FILE + 0x10000));
                sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
            }
        }
        gamew.now_peeping = 1;
        obj->step++;
        break;

    case LOOK_STEP_LOOK:                        /* the demo, until it is over or the player has seen enough */
        if (info->is_cancel_ok) {
            if (GamePadChkTrg(0, KEY_CANCEL)) DemoEndSignal();
        }
        if (DemoMain()) {
            ev_peepdoor_fog_set(info->demo_num);
            obj->step++;
        }
        waitScreenAllow();
        DemoAutoFade();
        break;

    case LOOK_STEP_DARK:                        /* dark again */
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

// XBOX 0x000db200 PC 0x004d8130
static int ev_peepdoor_draw(sfObj *obj)
{
    PeepdoorWork *info = (PeepdoorWork *)obj->work_pt0;

    if (info) {
        sgDmaDrawPathWait();
        sgEMRenderDraw(&info->em_model);
        sgDmaDrawPathWait();
        HandPrintDraw(0);
    }
    return 1;
}

// XBOX 0x000db240 PC 0x004d8170
static int ev_peepdoor_end(sfObj *obj)
{
    PeepdoorWork *info = (PeepdoorWork *)obj->work_pt0;

    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    DemoModeExit();
    if (info->flag) EVENT_FLAG_ON(info->flag);
    GameDataSetFogData();
    sfSdPause(SD_PAUSE_END);
    return 1;
}

_EventDriver ev_peepdoor = {
    0, ev_peepdoor_trgchk, ev_peepdoor_init, ev_peepdoor_exec, ev_peepdoor_draw, ev_peepdoor_end, ev_peepdoor_hallway_file
};
/* Nobody uses this constant copy, whose first function differs: it would let the player look even when the door stands open. */
const _EventDriver ev_peepdoor_const = {
    0, ev_demo_trgchk, ev_peepdoor_init, ev_peepdoor_exec, ev_peepdoor_draw, ev_peepdoor_end, ev_peepdoor_hallway_file
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
