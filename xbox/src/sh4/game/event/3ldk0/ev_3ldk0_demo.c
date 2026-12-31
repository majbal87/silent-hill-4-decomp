/* sh4/game/event/3ldk0/ev_3ldk0_demo.c: the demos of Henry's flat (scenes that the game plays by itself), the strange noise from the
   bathroom that makes him look round, and the telephone that rings. The demos in which he wakes up are in ev_3ldk0_demowake.c, those at the two
   peepholes in ev_3ldk0_peepdoor.c and ev_3ldk0_peeproom.c.

   In the order of the story: 67 and 68 end the prologue; 2 the telephone is dead; 4 the noise; 5 the bathroom; demo 53 into the hole; 79, 14 the
   telephone rings; 198 the room behind the wall; 200 the front door is opened; 217 to the last stage. A demo's number is in val[0] of the event and
   is not the event's number. */
#include "ev_3ldk0.h"
#include "camera_3ldk_work.h"
#include "en_hit_effect.h"
#include "pc_misc.h"            /* waitScreenAllow */

#define SE_TELEPHONE_FLAT 0xcf11
#define SE_BATH_NOISE     0xc352
#define SD_PHONE_VOICE    0x4ef8                /* a stream */

/* --------- the top of the stack memory is remembered when a demo begins, to free afterwards what came on top of it. Only event 67 does free it */

typedef struct {
    void *addr_check;                           /* 0 the top of the stack memory when the demo began */
    unsigned int timer;                         /* 4 not used */
} MemoryStackWork;                              /* 0x8 bytes */

static void MemoryStackAlloc(sfObj *obj)
{
    MemoryStackWork *wk;

    if (obj) {
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(MemoryStackWork));
        wk = (MemoryStackWork *)obj->work_pt0;
        if (wk) wk->addr_check = sfMemoryStackAlloc(0);
    }
}

static void MemoryStackSaveFree(sfObj *obj)
{
    if (obj && obj->work_pt0) sfMemoryStackSaveFree(((MemoryStackWork *)obj->work_pt0)->addr_check);
}

/* --------- the bedroom's telephone and its stand are drawn by the demos themselves. The first two functions are for ev_3ldk0_demowake.c */

// XBOX 0x000d58e0 PC 0x004d25f0
int ev_rl01a_demo_init(sfObj *obj)
{
    MemoryStackAlloc(obj);
    RL01aTelephoneModelConstruct();
    return ev_demo_init(obj);
}

// XBOX 0x000d5920 PC 0x004d2630
int ev_rl01a_demo_draw(sfObj *obj)
{
    RL01aTelephoneModelDraw();
    return ev_demo_draw(obj);
}

// XBOX 0x000d5930 PC 0x004d2640
static int ev_rl01a_demo_telstand_init(sfObj *obj)
{
    RL01aTelephoneStandModelConstruct();
    return ev_demo_init(obj);
}

// XBOX 0x000d5940 PC 0x004d2650
static int ev_rl01a_demo_telstand_draw(sfObj *obj)
{
    RL01aTelephoneStandModelDraw();
    return ev_demo_draw(obj);
}

/* --------- 67 (demo 47): cracks open in the walls and the ceiling of the living room and a ghost comes out: the end of the prologue */

static unsigned int ev_3ldk0_rl00_067_file[] = { FILE_MLTK, FILE_CRACK_3LDK, EVENT_FILE_END };
static sgVec4 ev_3ldk0_rl00_067_pos = { 1256.0291f, -273.0f, -92.0f, 0.0f };
static sgVec4 ev_3ldk0_rl00_067_normal = { -1.0f, 0.0f, 0.0f, 0.0f };
typedef struct {
    unsigned int id;                            /* 00 filled in when the crack is made */
    int start_time;                             /* 04 frames of the demo */
    sgVec4 pos;                                 /* 08 */
    sgVec4 vec;                                 /* 18 the way the wall or the ceiling faces */
    float size_tgt;                             /* 28 the radius it grows to ... */
    float core_tgt;                             /* 2c ... and that of its core */
    int graw_time;                              /* 30 seconds. "graw" is the developers' */
} Demo067Effect;                                /* 0x34 bytes */
#define DEMO067_EFFECT_NUM 20
static Demo067Effect demo067_effect[DEMO067_EFFECT_NUM] = {
    { 0, 270, { 1279.0f, -241.0f, -581.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 440.0f, 50.0f, 11 },
    { 0, 700, { 1279.0f, -220.0f, -340.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 200.0f, 20.0f, 6 },
    { 0, 350, { 1279.0f, -417.0f, -457.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 300.0f, 14.0f, 5 },
    { 0, 170, { 1175.0f, -161.0f, -880.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, 140.0f, 20.0f, 1 },
    { 0, 1200, { 1066.0f, -385.0f, -880.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, 100.0f, 10.0f, 3 },
    { 0, 210, { 1167.0f, -470.0f, -651.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, 260.0f, 40.0f, 2 },
    { 0, 320, { 1136.0f, -470.0f, -200.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, 400.0f, 12.0f, 2 },
    { 0, 500, { 1279.0f, -369.0f, -781.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 260.0f, 60.0000038f, 3 },
    { 0, 480, { 1156.0f, -273.0f, -880.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, 200.0f, 48.0f, 4 },
    { 0, 870, { 1115.0f, -470.0f, -880.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, 200.0f, 100.0f, 4 },
    { 0, 860, { 1115.0f, -470.0f, -800.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, 200.0f, 100.0f, 4 },
    { 0, 630, { 1185.0f, -330.0f, -880.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, 160.0f, 40.0f, 3 },
    { 0, 950, { 1279.0f, -320.0f, -600.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 200.0f, 32.0f, 4 },
    { 0, 950, { 1279.0f, -300.0f, -320.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 240.000015f, 20.0f, 4 },
    { 0, 800, { 1279.0f, -210.0f, -700.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 160.0f, 34.0f, 3 },
    { 0, 620, { 1279.0f, -360.0f, -580.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 200.0f, 38.0f, 3 },
    { 0, 1150, { 1279.0f, -380.0f, -220.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 220.0f, 36.0f, 3 },
    { 0, 1300, { 1279.0f, -160.0f, -800.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 200.0f, 40.0f, 3 },
    { 0, 1250, { 1279.0f, -390.0f, -20.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f }, 220.0f, 40.0f, 3 },
    { 0, 1000, { 1197.0f, -470.0f, -400.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, 220.0f, 40.0f, 3 }
};

// XBOX 0x000d5950 PC 0x004d2660
static int ev_3ldk0_rl00_067_init(sfObj *obj)
{
    int r;

    r = ev_demo_init(obj);
    MemoryStackAlloc(obj);
    ErodeCrack3LDK_ConstructObjForDemo();
    EnemyEffectDemoGhostConstruct(ev_3ldk0_rl00_067_pos, ev_3ldk0_rl00_067_normal, 700, 750, -1, 403);
    ev_3ldk0_2322_sound_end();
    return r;
}

// XBOX 0x000d59c0 PC 0x004d26d0
static int ev_3ldk0_rl00_067_exec(sfObj *obj)
{
    int i;

    for (i = 0; i < DEMO067_EFFECT_NUM; i++) {
        if (DemoEventJustTime(demo067_effect[i].start_time))
            demo067_effect[i].id = ErodeCrack3LDK_EffectInstanceCreate(demo067_effect[i].pos, demo067_effect[i].vec,
                demo067_effect[i].size_tgt, demo067_effect[i].core_tgt, (float)demo067_effect[i].graw_time);
    }

    /* a little before a crack has its size, it is told to grow on */
    for (i = 0; i < DEMO067_EFFECT_NUM; i++) {
        if (DemoEventJustTime(demo067_effect[i].start_time + (int)((float)sfSysEnvFPS() * demo067_effect[i].graw_time * 0.8f)))
            ErodeCrack3LDK_EffectInstanceRenewal(demo067_effect[i].id, demo067_effect[i].size_tgt * 1.3f,
                demo067_effect[i].core_tgt * 1.3f, 1.0f, 30.0f);
    }
    return ev_demo_exec_nfade(obj, 2.0f, 3.0f);
}

// XBOX 0x000e7a70 PC 0x004d27b0
static int ev_3ldk0_rl00_067_draw(sfObj *obj) { return ev_demo_draw(obj); }

/* The player cannot pause before the film of event 68, nor when the bedroom begins after it, until Henry has woken up (GameCommonSceneSet). */
// XBOX 0x000d5ab0 PC 0x004d27c0
static void ev_3ldk0_rl00_067_destruct(sfObj *obj)
{
    GamePauseDisable();
    gamew.pause_disable_contine = 1;
}

// XBOX 0x000d5ac0 PC 0x004d27d0
static int ev_3ldk0_rl00_067_end(sfObj *obj)
{
    int r;

    r = ev_demo_end(obj);
    MemoryStackSaveFree(obj);
    EnemyEffectDemoGhostDestructDirect();
    ErodeCrack3LDK_DestructObjForDemo();
    sfObjSetDestructor(obj, ev_3ldk0_rl00_067_destruct);
    return r;
}
_EventDriver ev_3ldk0_rl00_067 = {
    67, ev_demo_trgchk, ev_3ldk0_rl00_067_init, ev_3ldk0_rl00_067_exec, ev_3ldk0_rl00_067_draw, ev_3ldk0_rl00_067_end,
    ev_3ldk0_rl00_067_file, { DEMO_PROLOGUE_GHOST }
};

/* --------- 68: film 1; then the bedroom, where Henry wakes up (event 1) */

// XBOX 0x000d5b10 PC 0x004d2820
static int ev_3ldk0_rl00_068_movie_end(sfObj *obj)
{
    GameSetNextScene(SCENE_RL01_BEDROOM);
    WakuupDemoSetEnable();
    return ev_movie_end(obj);
}
_EventDriver ev_3ldk0_rl00_068 = {
    68, ev_demo_trgchk, ev_movie_init, ev_movie_exec, ev_movie_draw, ev_3ldk0_rl00_068_movie_end, 0, { MOVIE_048 }
};

/* --------- 3192: the fifth ending, "U.F.O.". Never begins: no scene's table has this event and nothing calls it. Nor could its five flags be set: they
   belong to events 3187 to 3191, which stand in the flags' table but do not exist. It would play film 1, the one of event 68 */

typedef struct { short timer; } UFOWork;        /* frames */
#define UFO_STEP_WAIT 0
#define UFO_STEP_FADE 1
#define UFO_STEP_DARK 2
#define UFO_STEP_FILM 3

/* Returns 1 if the game was finished before and the five flags are set. */

// XBOX 0x000d5b30 PC 0x004d2840
static int ev_3ldk0_UFO_trgchk(sfObj *obj)
{
    int flags[5] = { 1669, 1670, 1671, 1672, 1673 };
    int i;

    if (!McGetEndingInfo()) return 0;
    for (i = 0; i < 5; i++) {
        if (!EVENT_FLAG_CHECK(flags[i])) return 0;
    }
    return ev_demo_trgchk(obj);
}

// XBOX 0x000d5bc0 PC 0x004d28d0
static int ev_3ldk0_UFO_init(sfObj *obj)
{
    _EventInst *inst;
    UFOWork *wk;

    inst = EventObjEventinst(obj);
    EventEpilogueSetE();
    EventInstSetPlayerStopMatchless(inst, 1);
    wk = (UFOWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(UFOWork)));
    wk->timer = sfSysEnvFPS() / 2;
    return 1;
}

// XBOX 0x000d5c10 PC 0x004d2920
static int ev_3ldk0_UFO_exec(sfObj *obj)
{
    UFOWork *wk = (UFOWork *)obj->work_pt0;
    int rtv = 0;

    switch (obj->step) {
    case UFO_STEP_WAIT:
        if (wk->timer-- <= 0) obj->step++;
        break;
    case UFO_STEP_FADE:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        obj->step++;
        break;
    case UFO_STEP_DARK:                         /* until it is */
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case UFO_STEP_FILM:
        MoviePlay(MOVIE_048);
        obj->step++;
        rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000d5cc0 PC 0x004d29d0
static int ev_3ldk0_UFO_end(sfObj *obj)
{
    GameSetGameClear();
    return 1;
}
_EventDriver ev_3ldk0_UFO = { 3192, ev_3ldk0_UFO_trgchk, ev_3ldk0_UFO_init, ev_3ldk0_UFO_exec, 0, ev_3ldk0_UFO_end };

/* --------- 2 (demo 49): Henry tries the telephone in the bedroom: dead, but somebody says "Help...me...", and its cord is cut. From now on its buttons
   can be pressed (ev_3ldk0_phone in ev_3ldk0_etc.c) */

static unsigned int ev_3ldk0_rl01_002_file[] = { DEMO_FILE_HENRY, FILE_DI49, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl01_002 = {
    2, ev_demo_trgchk, ev_rl01a_demo_telstand_init, ev_demo_exec, ev_rl01a_demo_telstand_draw, ev_demo_end, ev_3ldk0_rl01_002_file, { 49 }
};

/* --------- 4: a noise from the bathroom: Henry turns his head to it and says "What was that...?". Not a demo: the game's own camera is turned, and the
   letterbox bars of a demo are drawn. sfObj.kind, BATHSOUND_LIVING_ROOM or _BEDROOM, says where he is. From now on the hole is in the bathroom */

enum {
    BATHSOUND_STEP_DARK,                        /* until the picture is no longer black */
    BATHSOUND_STEP_WAIT,
    BATHSOUND_STEP_SOUND,
    BATHSOUND_STEP_WAIT2,
    BATHSOUND_STEP_BELT,                        /* the bars are there, but still transparent */
    BATHSOUND_STEP_BELT_IN,
    BATHSOUND_STEP_WAIT3,
    BATHSOUND_STEP_TURN,
    BATHSOUND_STEP_WAIT4,
    BATHSOUND_STEP_MESSAGE,
    BATHSOUND_STEP_BELT_OUT,
    BATHSOUND_STEP_END
};
typedef struct {
    int wait;                                   /* 00 frames */
    int msg_idx;                                /* 04 */
    float rot_spd;                              /* 08 these three are never read */
    float now_rot;                              /* 0c */
    float trg_rot;                              /* 10 */
    unsigned int belt_timer;                    /* 14 frames */
    unsigned int belt_col;                      /* 18 black; only how opaque it is changes, up to 0x80 */
    sgVec4 cpos;                                /* 1c the camera */
    sgVec4 cdir;                                /* 2c not used */
    sgVec4 cquat;                               /* 3c how it is turned at the beginning ... */
    sgVec4 tpos;                                /* 4c where the noise comes from */
    sgVec4 tdir;                                /* 5c not used */
    sgVec4 tquat;                               /* 6c ... and at the end */
    short slerp_timer;                          /* 7c not used */
    short slerp_end_time;                       /* 7e frames, if it turned at the same speed all the way */
    float slerp;                                /* 80 how far the head has turned, 0 to 1 */
} _BathStrangeSound;                            /* 0x84 bytes */
#define BATHSOUND_MSG_NONE -1                   /* no text for this time */
#define BATHSOUND_MSG_END -2
typedef struct { short msg; float time; } DemoMsg;      /* seconds */
#define MES_WHAT_WAS_THAT 32                    /* "What was that...?", in MES_PACK_3LDK */
#define MSG004_PUT  0                           /* sfObj.step_s in BATHSOUND_STEP_MESSAGE */
#define MSG004_WAIT 1

// XBOX 0x000d5cd0 PC 0x004d29e0
static int ev_3ldk0_004_init(sfObj *obj)
{
    _EventInst *inst;
    _BathStrangeSound *bath;

    inst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(inst, 1);
    EventInstSetGuiDispOff(inst, 1);
    ev_radio_end_reserved();
    gamew.door_move_disable = 1;
    PlayerUIMotionStop();
    bath = (_BathStrangeSound *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_BathStrangeSound)));
    bath->wait = sfSysEnvFPS() / 2;

    /* tpos is still 0, 0, 0, but nothing uses the result */
    GetPlayerRotationToTargetXZ(bath->tpos, &bath->now_rot, &bath->trg_rot);
    bath->rot_spd = (PI / 2.0f) / sfSysEnvFPS();

    if (obj->kind == BATHSOUND_LIVING_ROOM) {
        bath->tpos[0] = 189.635f;
        bath->tpos[1] = -240.0f;
        bath->tpos[2] = 174.538f;
    } else {
        bath->tpos[0] = -87.0f;
        bath->tpos[1] = -240.0f;
        bath->tpos[2] = 45.0f;
    }

    bath->slerp_end_time = sfSysEnvFPS();
    return 1;
}

/* From how the camera is turned now to how it must be turned to look at the noise. */
// XBOX 0x000d5dc0 PC 0x004d2aa0
static void init_camera(sfObj *obj)
{
    _BathStrangeSound *bath = (_BathStrangeSound *)obj->work_pt0;
    sgMat4 m;
    sgVec4 vz, vx, vy;

    Player3ldkGetEyePos(bath->cpos);
    sfCameraGetViewWorldMatrix(m);
    sgQuatFromMatrix(bath->cquat, m);

    sgVector3Sub(vz, bath->tpos, bath->cpos);
    sgVector3Normalize(vz, vz);
    sgVector3Cross(vx, sg_vector_unit_y, vz);
    sgVector3Normalize(vx, vx);
    sgVector3Cross(vy, vz, vx);
    sgVectorCopy(m[0], vx);
    sgVectorCopy(m[1], vy);
    sgVectorCopy(m[2], vz);
    sgQuatFromMatrix(bath->tquat, m);
}

/* One frame of turning, about two seconds in all; the last fifth of the way gets slower and slower. Returns 1 when the head is turned. */
// XBOX 0x000d5e90 PC 0x004d2c30
static int rot_camera(sfObj *obj)
{
    _BathStrangeSound *bath = (_BathStrangeSound *)obj->work_pt0;
    sgVec4 quat;
    sgVec4 dir;
    int ret;
    float add_slerp;

    add_slerp = 1.0f / bath->slerp_end_time;
    if (bath->slerp >= 0.8f) {
        add_slerp = (1.0f - bath->slerp) * add_slerp * 5.0000005f;
        if (add_slerp < 0.0001f) add_slerp = 0.0001f;
    }
    bath->slerp += add_slerp;
    if (bath->slerp > 1.0f) bath->slerp = 1.0f;

    sgQuatSlerp(quat, bath->cquat, bath->tquat, bath->slerp);
    sgQuatMulVector(dir, quat, sg_vector_unit_z);
    {
        sgMat4 m;
        sgMatrixFromQuat(m, quat);
        sgVectorCopy(m[3], bath->cpos);
        m[0][3] = m[1][3] = m[2][3] = 0.0f;
        m[3][3] = 1.0f;
        GameCameraMatrixSet(m);
    }

    ret = 0;
    if (bath->slerp == 1.0f) ret = 1;
    return ret;
}

/* Returns 1 when all texts have been shown; there is only one. */
// XBOX 0x000d5fb0 PC 0x004d2d60
static int ev_3ldk0_004_exec_msg(sfObj *obj)
{
    DemoMsg msg004[3] = { { MES_WHAT_WAS_THAT, 2.5f }, { BATHSOUND_MSG_NONE, 0.1f }, { BATHSOUND_MSG_END } };
    _BathStrangeSound *bath = (_BathStrangeSound *)obj->work_pt0;

    switch (obj->step_s) {
    case MSG004_PUT:
        MessageClear();
        if (msg004[bath->msg_idx].msg == BATHSOUND_MSG_END) return 1;
        if (msg004[bath->msg_idx].msg != BATHSOUND_MSG_NONE) MessageDemoSubtitlesPut(MES_PACK_3LDK, msg004[bath->msg_idx].msg);
        bath->wait = (int)(sfSysEnvFPS() * msg004[bath->msg_idx].time);
        obj->step_s++;
        break;
    case MSG004_WAIT:
        if (--bath->wait == 0) {
            bath->msg_idx += 2;                 /* to the end: leaves the second line out */
            obj->step_s = MSG004_PUT;
        }
        break;
    }
    return 0;
}

// XBOX 0x000d6070 PC 0x004d2e20
static int ev_3ldk0_004_exec(sfObj *obj)
{
    _BathStrangeSound *bath = (_BathStrangeSound *)obj->work_pt0;
    int ret = 0;
    unsigned int col;

    switch (obj->step) {
    case BATHSOUND_STEP_DARK:
        if (ev_cmn_trgchk_not_fadeblack(0)) obj->step++;
        break;
    case BATHSOUND_STEP_WAIT:
        if (--bath->wait == 0) obj->step++;
        break;
    case BATHSOUND_STEP_SOUND:
        sfSePosCallEx(SE_BATH_NOISE, 4.0f, bath->tpos, 0, 0, SE_RANGE, 1);
        bath->wait = sfSysEnvFPS() * 5 / 2;
        obj->step++;
        break;
    case BATHSOUND_STEP_WAIT2:
        if (--bath->wait == 0) obj->step++;
        break;
    case BATHSOUND_STEP_BELT:
        GameGuiBeltDispOn();
        GameGuiSetTopBeltColor(0);
        GameGuiSetBtmBeltColor(0);
        obj->step++;
        break;
    case BATHSOUND_STEP_BELT_IN:                /* a quarter of a second */
        bath->belt_timer++;
        col = (unsigned int)((float)bath->belt_timer / (sfSysEnvFPS() / 2) * 256.0f);
        if (col > 0x80) col = 0x80;
        bath->belt_col = col << 24;
        GameGuiSetTopBeltColor(bath->belt_col);
        GameGuiSetBtmBeltColor(bath->belt_col);
        if (bath->belt_col == 0x80000000) {
            bath->wait = sfSysEnvFPS();
            obj->step++;
        }
        break;
    case BATHSOUND_STEP_WAIT3:
        if (--bath->wait == 0) {
            init_camera(obj);
            obj->step++;
        }
        break;
    case BATHSOUND_STEP_TURN:
        if (rot_camera(obj)) {
            bath->wait = sfSysEnvFPS();
            obj->step++;
        }
        break;
    case BATHSOUND_STEP_WAIT4:
        if (--bath->wait == 0) obj->step++;
        break;
    case BATHSOUND_STEP_MESSAGE:
        if (ev_3ldk0_004_exec_msg(obj)) {
            bath->belt_timer = 0;
            obj->step++;
        }
        break;
    case BATHSOUND_STEP_BELT_OUT:
        bath->belt_timer++;
        col = (unsigned int)((float)bath->belt_timer / (sfSysEnvFPS() / 2) * 256.0f);
        if (col > 0x80) col = 0x80;
        bath->belt_col = (0x80 - col) << 24;
        GameGuiSetTopBeltColor(bath->belt_col);
        GameGuiSetBtmBeltColor(bath->belt_col);
        if (bath->belt_col == 0) {
            bath->wait = sfSysEnvFPS() / 2;
            obj->step++;
        }
        break;
    case BATHSOUND_STEP_END:
        GameGuiBeltDispOff();
        waitScreenAllow();                      /* XBOX: the PC program has no call here */
        ret = 1;
        break;
    }

    pcDrawBeltRequest = 1;                      /* the PS2 called GameGuiDrawBelt here */
    return ret;
}

// XBOX 0x000d6340 PC 0x004d30f0
static int ev_3ldk0_004_end(sfObj *obj)
{
    _BathStrangeSound *bath = (_BathStrangeSound *)obj->work_pt0;

    gamew.door_move_disable = 0;
    PlayerUIMotionStart();
    Player3ldkForceLookAt(bath->tpos);
    return 1;
}
_EventDriver ev_3ldk0_004 = { 4, 0, ev_3ldk0_004_init, ev_3ldk0_004_exec, 0, ev_3ldk0_004_end };

/* --------- 5 (demo 52): Henry comes into the bathroom and sees the hole. The steel pipe hangs there, but in the game with one weapon there is none */

static unsigned int ev_3ldk0_rl02_005_file[] = { DEMO_FILE_HENRY, FILE_HENRY01, EVENT_FILE_END };
static sfCharacter rl02_005_chara_pipe;

// XBOX 0x000d6370 PC 0x004d3120
static int ev_3ldk0_rl02_005_init(sfObj *obj)
{
    sgVec4 pos;
    sgVec4 quat;

    pos[0] = -244.0f;
    pos[1] = -277.62f;
    pos[2] = 99.02f;

    quat[0] = 0.925077f;
    quat[1] = 0.069261f;
    quat[2] = 0.371623f;
    quat[3] = 0.036506f;

    sfCharacterConstruct(&rl02_005_chara_pipe, sfFileArcGetAddress(ARC(FILE_ITEM_MODEL2, 0)), sfFileArcGetAddress(ARC(FILE_ITEM_MODEL2, 1)));
    sfCharacterSetTrans(&rl02_005_chara_pipe, pos);
    sfCharacterSetRot(&rl02_005_chara_pipe, quat);
    return ev_demo_init(obj);
}

// XBOX 0x000d6430 PC 0x004d31c0
static int ev_3ldk0_rl02_005_draw(sfObj *obj)
{
    if (McGetGameMode() != MC_GAME_ONE_WEAPON) sfCharacterDraw(&rl02_005_chara_pipe);
    return ev_demo_draw(obj);
}

// XBOX 0x000d6450 PC 0x004d31e0
static int ev_3ldk0_rl02_005_end(sfObj *obj)
{
    sfCharacterDestruct(&rl02_005_chara_pipe);
    ev_3ldk0_set_player_lookat(-1.297253f);
    return ev_demo_end(obj);
}
_EventDriver ev_3ldk0_rl02_005 = {
    5, ev_demo_trgchk, ev_3ldk0_rl02_005_init, ev_demo_exec, ev_3ldk0_rl02_005_draw, ev_3ldk0_rl02_005_end, ev_3ldk0_rl02_005_file, { 52 }
};

/* --------- the bedroom's telephone rings, heard in every room of the flat. Its flags follow each other: EVENT_PHONE_MAY_RING (set by event 13, the
   first look through the hole in the wall), EVENT_PHONE_TO_RING (set by 79, when Henry is in the living room), EVENT_PHONE_RINGS and
   EVENT_PHONE_ANSWERED (both set below), EVENT_PHONE_OVER (event 14 is over; then Eileen may sweep the hallway, ev_3ldk0_rl_080) */

// XBOX 0x000d6470 PC 0x004d3200
static int rl00_079_exec(sfObj *obj)
{
    int rtv = 0;

    if (EVENT_FLAG_CHECK(EVENT_PHONE_MAY_RING)) {
        EVENT_FLAG_ON(EVENT_PHONE_TO_RING);
        rtv = 1;
    }
    return rtv;
}
_EventDriver ev_3ldk0_rl00_079 = { 79, 0, 0, rl00_079_exec };

typedef struct {
    int timer;                                  /* 0 frames since the event began */
    int current_scene;                          /* 4 never read */
    float volume_ratio;                         /* 8 */
    int slot;                                   /* c the sound's */
} TelephoneCallWork;                            /* 0x10 bytes */
#define RING_STEP_BEGIN 0
#define RING_STEP_WAIT  1
#define RING_STEP_RINGS 2

/* From where it is heard, and how loud, by the room Henry is in (sfObj.kind, PHONE_CALL_...): the bedroom itself, living room, bathroom, store room */
static sgVec4 phone_sound_source[4] = {
    { 600.0f, -130.0f, -355.0f, 0.0f }, { -410.0f, -180.0f, -10.0f, 0.0f }, { -30.0f, -180.0f, -170.0f, 0.0f }, { 50.0f, -180.0f, 10.0f, 0.0f }
};
static float phone_vol_ratio[4] = { 1.0f, 0.5f, 0.3f, 0.3f };

// XBOX 0x000d6490 PC 0x004d3220
static void telephone_call_on(sfObj *obj, int kind)
{
    TelephoneCallWork *c = (TelephoneCallWork *)obj->work_pt0;

    c->volume_ratio = phone_vol_ratio[kind];
    c->slot = sfSePosCallEx(SE_TELEPHONE_FLAT, c->volume_ratio, phone_sound_source[kind], 0, 0, SE_RANGE, 1);
}

// XBOX 0x000d64e0 PC 0x004d3270
static void telephone_call_update(sfObj *obj, int kind)
{
    TelephoneCallWork *c = (TelephoneCallWork *)obj->work_pt0;

    c->volume_ratio = phone_vol_ratio[kind];
    sfSePosChangeEx(SE_TELEPHONE_FLAT, c->volume_ratio, phone_sound_source[kind], 0, 0, SE_RANGE, c->slot);
}

// XBOX 0x000d6530 PC 0x004d32c0
static int rl_telephone_call_trgchk(sfObj *obj)
{
    int rtv = 0;

    if (EVENT_FLAG_CHECK(EVENT_PHONE_TO_RING) && !EVENT_FLAG_CHECK(EVENT_PHONE_OVER)) rtv = 1;
    return rtv;
}

// XBOX 0x000d6550 PC 0x004d32e0
static int rl_telephone_call_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_PHONE_OVER)) return 0;
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(TelephoneCallWork));
    EVENT_FLAG_ON(EVENT_PHONE_RINGS);
    return 1;
}

/* Rings from a second after the event began until he answers. Never returns 1: the event ends when he leaves the room. */
// XBOX 0x000d6590 PC 0x004d3320
static int rl_telephone_call_exec(sfObj *obj)
{
    TelephoneCallWork *c = 0;

    if (obj->work_pt0) c = (TelephoneCallWork *)obj->work_pt0;
    switch (obj->step) {
    case RING_STEP_BEGIN:
        if (c) {
            c->timer = 0;
            c->current_scene = gamew.scene;
        }
        obj->step++;
    /* fall through */
    case RING_STEP_WAIT:
        if (c) {
            if (c->timer++ > sfSysEnvFPS()) {
                if (ev_room_sound_trgchk(obj) == 1) {
                    telephone_call_on(obj, (short)obj->kind);
                    obj->step++;
                }
            }
        }
        break;
    case RING_STEP_RINGS:
        /* MATCH: "!= 0"; without it 36 bytes differ. `|` in place of `||`, and no "!= 0", gives the same bytes */
        if ((EVENT_FLAG_CHECK(EVENT_PHONE_ANSWERED) || EVENT_FLAG_CHECK(EVENT_PHONE_OVER)) != 0) {
            sfSeStop(SE_TELEPHONE_FLAT, ((TelephoneCallWork *)obj->work_pt0)->slot);
            obj->step++;
        } else {
            telephone_call_update(obj, (short)obj->kind);
        }
        break;
    }
    return 0;
}

// XBOX 0x000d6650 PC 0x004d33e0
static int rl_telephone_call_end(sfObj *obj)
{
    sfSeStop(SE_TELEPHONE_FLAT, ((TelephoneCallWork *)obj->work_pt0)->slot);
    return 1;
}
_EventDriver ev_3ldk0_rl_079_calling = { 0, rl_telephone_call_trgchk, rl_telephone_call_init, rl_telephone_call_exec, 0, rl_telephone_call_end };

/* --------- 14: Henry answers the telephone. A voice: "...Where did you go...? ...Hurry... Save me... If you need a token...there's one here..." */

#define ANSWER_STEP_BEGIN 0
#define ANSWER_STEP_VOICE 1                     /* after it: the texts */
typedef struct { int unknown0; int unknown4; } Rl01_014Work;    /* never read; only that it is there is asked */

// XBOX 0x000d6680 PC 0x004d3410
static int rl01_014_trgchk(sfObj *obj)
{
    int rtv = 0;

    if (!ev_cmn_trgchk_mcd(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_PHONE_RINGS) && !EVENT_FLAG_CHECK(EVENT_PHONE_ANSWERED)) rtv = 1;
    return rtv;
}

// XBOX 0x000d66b0 PC 0x004d3440
static int rl01_014_init(sfObj *obj)
{
    Rl01_014Work *wk;
    _EventInst *inst;

    wk = (Rl01_014Work *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(Rl01_014Work)));
    if (wk) wk->unknown4 = 0;
    EVENT_FLAG_ON(EVENT_PHONE_ANSWERED);

    /* the player wants no subtitles: a program that takes as long, without texts */
    if (!miscOptionGetPtr()->subtitles) {
        inst = EventObjEventinst(obj);
        EventInstSetValAddr(inst, 0, Msg3ldk0_014_off);
    }
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

// XBOX 0x000d6710 PC 0x004d34a0
static int rl01_014_exec(sfObj *obj)
{
    int rtv = 0;

    if (obj->work_pt0) {
        switch (obj->step) {
        case ANSWER_STEP_BEGIN:
            obj->step++;
            break;
        case ANSWER_STEP_VOICE:                 /* the voice; from the next frame on the texts */
            sfSdCallEx(SD_PHONE_VOICE, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
            obj->step++;
            break;
        default:
            rtv = ev_cmn_exec_mcd(obj);
            break;
        }
    }

    GameGuiAccessMarkOff();
    return rtv;
}

static int rl01_014_destruct(sfObj *obj) { return 1; }
_EventDriver ev_3ldk0_rl01_014 = {
    14, rl01_014_trgchk, rl01_014_init, rl01_014_exec, 0, rl01_014_destruct, 0, { (int)Msg3ldk0_014 }
};

/* --------- demo 53: Henry climbs into the hole of the bathroom for the first time (called by event 7, ev_3ldk0_text.c). The hole's sound goes on
   meanwhile (ev_3ldk0_etc.c) */

static unsigned int ev_3ldk0_rl02_demo53_file[] = { DEMO_FILE_HENRY, EVENT_FILE_END };

// XBOX 0x000d6790 PC 0x004d3520
static int ev_3ldk0_rl02_demo53_exec(sfObj *obj)
{
    ev_bathhole_sound_exec(0);
    return ev_demo_exec(obj);
}

// XBOX 0x000d67a0 PC 0x004d3530
static int ev_3ldk0_rl02_demo53_end(sfObj *obj)
{
    GameSetNextStage(GAME_STAGE_TUNNEL, SCENE_GT01_TO_SUBWAY);
    ev_bathhole_sound_fixstep();
    return ev_demo_end(obj);
}
_EventDriver ev_3ldk0_rl02_demo53 = {
    0, ev_demo_trgchk, ev_demo_init, ev_3ldk0_rl02_demo53_exec, ev_demo_draw, ev_3ldk0_rl02_demo53_end, ev_3ldk0_rl02_demo53_file, { 53 }
};

/* --------- 198 (demo 66): Henry comes into the room of scene 5 for the first time. The way there is the wall he opens with the pick of hope (197) */

static unsigned int ev_3ldk0_rl04a_198_file[] = { DEMO_FILE_HENRY, FILE_DI66, EVENT_FILE_END };

// XBOX 0x000d67c0 PC 0x004d3550
static int ev_3ldk0_rl04a_198_end(sfObj *obj)
{
    sgVec4 ppos;

    PlayerGetPos(ppos, 0);
    ppos[0] = -171.445f;
    ppos[2] = 7.0f;
    ev_3ldk0_set_player_lookat(PI);
    PlayerSetLocalPos(ppos, 0);
    return ev_demo_end(obj);
}
_EventDriver ev_3ldk0_rl04a_198 = {
    198, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_3ldk0_rl04a_198_end, ev_3ldk0_rl04a_198_file, { 66 }
};

/* --------- 200 (demo 51): the key of liberation is used at the front door; then the hallway, which belongs to the past apartments. Called by
   ev_3ldk0_rl00_UseLiberationKey (ev_3ldk0_text.c) */

static unsigned int ev_3ldk0_rl00_200_file[] = {
    FILE_RL06B, FILE_DI025A, FILE_DI025B, FILE_DI025C, FILE_DI025D, FILE_DI025E, EVENT_FILE_END
};
typedef struct {
    sgEMModel bg_rl06;                          /* 00 the hallway in front of the door */
    int mapoff;                                 /* 14 1: the flat is no longer drawn */
} Ev200Work;                                    /* 0x18 bytes */
static Ev200Work *ev200wk_pt;

// XBOX 0x000d6810 PC 0x004d35a0
static int ev_3ldk0_rl00_200_init(sfObj *obj)
{
    int ret;

    ret = ev_demo_init(obj);
    ev200wk_pt = (Ev200Work *)sfObjWorkAllocateAlign16(obj, sizeof(Ev200Work));
    sgEMModelConstruct(&ev200wk_pt->bg_rl06);
    sgEMModelSetModelData(&ev200wk_pt->bg_rl06, sfFileArcGetAddress(ARC(FILE_RL06B, 0)));
    sgEMModelSetTexture(&ev200wk_pt->bg_rl06, sfFileArcGetAddress(ARC(FILE_RL06B, 1)));
    return ret;
}

// XBOX 0x000d6870 PC 0x004d3600
static int ev_3ldk0_rl00_200_exec(sfObj *obj)
{
    int ret;

    ret = ev_demo_exec(obj);
    if (!ev200wk_pt->mapoff && DemoPlayFlag()) {
        GameCommonMapDrawOff();
        ev200wk_pt->mapoff = 1;
    }
    if (ret) miscItemmenuEraseItemByKind(ITEM_KEY_OF_LIBERATION);
    return ret;
}

// XBOX 0x000d68c0 PC 0x004d3650
static int ev_3ldk0_rl00_200_draw(sfObj *obj)
{
    sgEMRenderDraw(&ev200wk_pt->bg_rl06);
    return ev_demo_draw(obj);
}

/* MATCH: arg is not used, but both callers give a 0: the program pushes it in ev_3ldk0_rl00_goto_passageway_end */
// XBOX 0x000d68e0 PC 0x004d3670
int ev_3ldk0_goto_passageway(int arg)
{
    sgVec4 pos = { -43.0f, 0.0f, 3840.0f };

    GameSetNextStage(GAME_STAGE_PAST_HOME, SCENE_CM24_HALLWAY);
    PlayerSetNextStartPos(pos, 1.57f);
    return 1;
}

// XBOX 0x000d6930 PC 0x004d36c0
static int ev_3ldk0_rl00_200_end(sfObj *obj)
{
    ev_3ldk0_goto_passageway(0);
    return ev_demo_end(obj);
}
_EventDriver ev_3ldk0_rl00_200 = {
    200, ev_demo_trgchk, ev_3ldk0_rl00_200_init, ev_3ldk0_rl00_200_exec, ev_3ldk0_rl00_200_draw, ev_3ldk0_rl00_200_end,
    ev_3ldk0_rl00_200_file, { 51 }
};

/* --------- 217 (demo 60): from the room of scene 5 to the last stage. Called when Henry goes into the hollow there (ev_3ldk0_rl04_Msg_Hollow) */

static unsigned int ev_3ldk0_rl04b_217_file[] = { EVENT_FILE_END };

/* XBOX: no place of its own (PC 0x004d3720). The Xbox program has its instructions inside ev_3ldk0_rl04b_217_end, the only caller. The PC program
   calls it with the object, which it does not take; with that call this compiler keeps it a function of its own, so the Xbox source called it without. */
int ev_3ldk0_rl04b_217_nextstage()
{
    sgVec4 pos = { -245.039f, -16.561f, 579.325f };

    GameSetNextStage(GAME_STAGE_LAST, SCENE_LS01_ARRIVAL);
    PlayerSetNextStartPos(pos, 2.845f);
    return 1;
}

// XBOX 0x000d6990 PC 0x004d3770
static int ev_3ldk0_rl04b_217_end(sfObj *obj)
{
    ev_3ldk0_rl04b_217_nextstage();
    return ev_demo_end(obj);
}
_EventDriver ev_3ldk0_rl04b_217 = {
    217, ev_demo_trgchk, ev_demo_init, ev_demo_exec, ev_demo_draw, ev_3ldk0_rl04b_217_end, ev_3ldk0_rl04b_217_file, { 60 }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
