/* sh4/game/event/3ldk0/ev_3ldk0_etc.c: events of Henry's flat that are neither demos nor texts nor items: noises that he hears in one room and that
   come from another or from the front door, the plates in the store room, the television, a head that passes the windows, the telephone's buttons.

   Each event is an _EventDriver at the end of its functions; the scenes' tables (scene_obj_data_3ldk.c) say in which rooms it can begin, and
   event_flag_table_3ldk_wrap.c which event flags its number waits for and which it sets when it ends. An event without an exec function ends at once.
   One whose exec never returns 1 ends when Henry leaves the room, and that sets its flags too.

   Most noises share _RoomSound and the ev_room_sound_... functions. What the sounds are is taken from the developers' names (chaim, knock, washer
   ...); nobody has listened to them for these comments. */
#include "ev_3ldk0.h"

/* The event flags that begin and stop the noises, EVENT_..._BEGUN and ..._STOPPED, are in event_flag.h. The first of a pair is set by the event whose
   number stands there, the second by the "_off" function */
#define EVENT_PROLOGUE_TV_HEARD 1668            /* event 2322 has run in one of the rooms */

/* The sounds, named after what is heard or after the moment when it is. SD_...: streams, SE_...: sounds of the sound bank */
#define SE_BELL           0xcf0d
#define SD_BELL2          0x4e80
#define SD_VOICE_AT_DOOR  0x4e81
#define SE_KNOCK_DOOR     0xcf13
#define SE_WASHER         0xc611                /* the first five seconds ... */
#define SE_WASHER_MOTOR   0xc9f8                /* ... and from then on */
#define SE_KNOCK_LATE     0xcb2c                /* the second half of the game: event 148 */
#define SE_KNOCK_LATE2    0xcb2f                /* event 189 */
#define SE_CHARM_USED     0xc613                /* the stain goes, the wall with places for four plates is there */
#define SE_WALL_GONE      0xcde2
#define SE_PLATE_SET      0xc60f
#define SE_PICK_USED      0xc35e                /* the wall of the living room is opened */
#define SD_BATH_HOLE      0x4e7a
#define SD_BATH_HOLE_BUILDING 0x4e7b            /* when it leads to the building */
#define SD_STORE_ROOM_HOLE 0x4f13

/* the picture on the television, for the events 2202 and 2322 */
#define TV_MODEL ARC(FILE_EVENT_RL00, 2)
#define TV_TEX   ARC(FILE_EVENT_RL00, 3)
#define TV_ANIM  ARC(FILE_EVENT_RL00, 4)

/* --------- 64: a sound in the bedroom, when Henry comes near its door for the first time. Only after it he can leave the room
   (DoorCheckAtRL00Door01) */

// XBOX 0x000d6e50 PC 0x004d3c60
static int ev_3ldk0_rl01_064_exec(sfObj *obj)
{
    sgVec4 pos = { 662.8f, -248.7f, -355.9f };
    sfSePosCallEx(0xc353, 1.0f, pos, 0, 0, SE_RANGE, 1);
    return 1;
}
_EventDriver ev_3ldk0_rl01_064 = { 64, 0, 0, ev_3ldk0_rl01_064_exec };

/* --------- sounds that come from a place of the flat, in whichever room the player is */

/* Returns by how much the way to tpos turns away from the camera's direction, seen from above, in radians: for sfSdSetAngle. */
// XBOX 0x000d6eb0 PC 0x004d3cc0
float ev_sound_angle_from_camera(float *tpos)
{
    float angle;
    float cangle;
    float tangle;
    sgVec4 vz;
    sgVec4 cpos;
    sgVec4 dir;

    sfCameraGetDirZ(vz);
    cangle = sgMathAtan2F(vz[0], vz[2]);
    sfCameraGetPos(cpos);
    sgVector3Sub(dir, tpos, cpos);
    sgVector3Normalize(dir, dir);
    tangle = sgMathAtan2F(dir[0], dir[2]);
    angle = -(tangle - cangle);
    return angle;
}

/* How loud, and from where. The first index: where the sound comes from (sfObj.kind, ROOM_SOUND_...): the front door, the bathroom, the store room, the
   television. The second: the room Henry is in, gamew.scene - 1: living room, bedroom, bathroom, store room */
static const float sd_vol[4][4] = {
    { 1.0f, 0.5f, 0.35f, 0.75f }, { 0.8f, 0.3f, 1.0f, 0.15f }, { 0.7f, 0.2f, 0.0f, 1.0f }, { 0.5f, 0.2f, 0.1f, 0.25f }
};
static const float sd_pos[4][4][4] = {
    { { 450.0f, -180.0f, 900.0f, 0.0f }, { -10.0f, -180.0f, 60.0f, 0.0f }, { -30.0f, -180.0f, -170.0f, 0.0f }, { 50.0f, -180.0f, 10.0f, 0.0f } },
    { { -413.0f, -180.0f, 296.0f, 0.0f }, { -10.0f, -180.0f, 60.0f, 0.0f }, { -30.0f, -180.0f, -170.0f, 0.0f }, { 50.0f, -180.0f, 10.0f, 0.0f } },
    { { 318.0f, -180.0f, 480.0f, 0.0f }, { -10.0f, -180.0f, 60.0f, 0.0f }, { -30.0f, -180.0f, -170.0f, 0.0f }, { -283.0f, -95.0f, 275.0f, 0.0f } },
    { { 457.0f, -170.0f, -436.0f, 0.0f }, { -10.0f, -180.0f, 60.0f, 0.0f }, { -30.0f, -180.0f, -170.0f, 0.0f }, { 50.0f, -180.0f, 10.0f, 0.0f } }
};
typedef struct {
    int timer;                                  /* 00 frames */
    int sd_no;                                  /* 04 val[0] */
    int sd_slot;                                /* 08 */
    int start_time;                             /* 0c val[2], there in seconds */
    float volume;                               /* 10 */
    sgVec4 pos;                                 /* 14 0, 0, 0 would mean: from everywhere. But sd_pos has no such place */
    int step;                                   /* 24 ROOM_SOUND_STEP_... */
    int adx;                                    /* 28 val[1]. 1: a stream (sfSd...), 0: a sound of the sound bank (sfSe...) */
} _RoomSound;                                   /* 0x2c bytes */

#define ROOM_SOUND_STEP_WAIT  0                 /* until start_time */
#define ROOM_SOUND_STEP_HEARD 1

static void ev_room_sound_volume_set(sfObj *obj)
{
    ((_RoomSound *)obj->work_pt0)->volume = sd_vol[(short)obj->kind][gamew.scene - 1];
}

static void ev_room_sound_pos_set(sfObj *obj)
{
    _RoomSound *room_sound = (_RoomSound *)obj->work_pt0;
    sgVectorClear(room_sound->pos);
    sgVectorCopy(room_sound->pos, (float *)sd_pos[(short)obj->kind][gamew.scene - 1]);
}

/* Returns 0 while Henry is about to wake up in the bedroom, otherwise 1. */
// XBOX 0x000d6f20 PC 0x004d3d50
int ev_room_sound_trgchk(sfObj *obj)
{
    if (gamew.scene == SCENE_RL01_BEDROOM && WakuupDemoCheckEnable() == 1) return 0;
    return 1;
}

/* The driver's val: [0] the sound, [1] 1 for a stream, [2] after how many seconds it begins. */
// XBOX 0x000d6f40 PC 0x004d3d70
static int ev_room_sound_init(sfObj *obj)
{
    _RoomSound *room_sound;
    _EventInst *evinst;
    sfWork val;

    evinst = EventObjEventinst(obj);
    room_sound = (_RoomSound *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_RoomSound)));
    val = EventInstVal(evinst, 0);
    room_sound->sd_no = val.si;
    val = EventInstVal(evinst, 1);
    room_sound->adx = val.si;
    val = EventInstVal(evinst, 2);
    room_sound->start_time = val.si * sfSysEnvFPS();

    ev_room_sound_volume_set(obj);
    ev_room_sound_pos_set(obj);
    return 1;
}

/* Begins the sound when its time has come, and from then on keeps its direction right while Henry turns and walks. Never returns 1: the
   noise goes on until its caller ends it or Henry leaves the room. */
// XBOX 0x000d6ff0 PC 0x004d3e40
static int ev_room_sound_exec(sfObj *obj)
{
    _RoomSound *room_sound = (_RoomSound *)obj->work_pt0;
    float angle;

    room_sound->timer++;
    switch (room_sound->step) {
    case ROOM_SOUND_STEP_WAIT:
        if (room_sound->timer >= room_sound->start_time) {
            if (room_sound->adx) {
                if (sgVector3Length(room_sound->pos) != 0.0f) {
                    sfSdCallEx(room_sound->sd_no, SD_TRACK_AUTO, room_sound->volume, 0, SD_VOL_FIXED, SD_STOP_NEVER);
                    angle = ev_sound_angle_from_camera(room_sound->pos);
                    sfSdSetAngle(room_sound->sd_no, angle);
                } else {
                    sfSdCallEx(room_sound->sd_no, SD_TRACK_AUTO, room_sound->volume, 0, SD_VOL_FIXED, SD_STOP_NEVER);
                }
            } else {
                if (sgVector3Length(room_sound->pos) == 0.0f)
                    room_sound->sd_slot = sfSeCallEx(room_sound->sd_no, room_sound->volume, 0.0f, 0, 1);
                else
                    room_sound->sd_slot = sfSePosCallEx(room_sound->sd_no, room_sound->volume, room_sound->pos, 0, 0, SE_RANGE, 1);
            }
            room_sound->step++;
        }
    /* fall through */
    case ROOM_SOUND_STEP_HEARD:                 /* also while it still waits */
        if (room_sound->adx) {
            if (sgVector3Length(room_sound->pos) != 0.0f) {
                angle = ev_sound_angle_from_camera(room_sound->pos);
                sfSdSetAngle(room_sound->sd_no, angle);
            }
        } else {
            sfSePosChangeEx(room_sound->sd_no, room_sound->volume, room_sound->pos, 0, 0, SE_RANGE, room_sound->sd_slot);
        }
        break;
    }
    return 0;
}

// XBOX 0x000d7150 PC 0x004d3f90
static int ev_room_sound_end(sfObj *obj)
{
    _RoomSound *room_sound = (_RoomSound *)obj->work_pt0;
    if (room_sound->adx) sfSdStop(room_sound->sd_no, SD_FADE_0_5_SEC);
    else sfSeStop(room_sound->sd_no, room_sound->sd_slot);
    return 1;
}

/* --------- noises that go on until something ends them. Each has two events, the washing machine three. The first has a number: when the flags allow
   it, it begins, ends at once and so sets the flag "begun". The second is the noise itself, one for all rooms where it is heard; it begins again in
   each room that Henry enters until the flag "stopped" is set. That is done by the "_off" function, mostly called by what he does to find out about
   the noise. */

/* 21: a bell at the front door ("chaim": chime), after his first visit to the forest world, until he looks through the peephole. If he does not, it
   rings again each time he comes back to the flat, up to the end of that world. */
// XBOX 0x000d7190 PC 0x004d3fd0
static int ev_3ldk0_021a_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_BELL_BEGUN); }
_EventDriver ev_3ldk0_021a = { 21, ev_3ldk0_021a_trgchk };
// XBOX 0x000d71a0 PC 0x004d3fe0
void ev_3ldk0_021a_chaim_off(void) { EVENT_FLAG_ON(EVENT_BELL_STOPPED); }

// XBOX 0x000d71b0 PC 0x004d3ff0
static int ev_3ldk0_021a_chaim_trgchk(sfObj *obj)
{
    if (ev_room_sound_trgchk(obj) && EVENT_FLAG_CHECK(EVENT_BELL_BEGUN) && !EVENT_FLAG_CHECK(EVENT_BELL_STOPPED)) return 1;
    return 0;
}

// XBOX 0x000d71e0 PC 0x004d4020
static int ev_3ldk0_021a_chaim_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_BELL_STOPPED)) return 1;
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_021a_chaim = {
    0, ev_3ldk0_021a_chaim_trgchk, ev_room_sound_init, ev_3ldk0_021a_chaim_exec, 0, ev_room_sound_end, 0, { SE_BELL, 0, 1 }
};

/* 30: the bell again, between the end of the forest world and that of the water prison */
// XBOX 0x000d7200 PC 0x004d4040
static int ev_3ldk0_030a_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_BELL2_BEGUN); }
_EventDriver ev_3ldk0_030a = { 30, ev_3ldk0_030a_trgchk };
// XBOX 0x000d7210 PC 0x004d4050
void ev_3ldk0_030a_chaim_off(void) { EVENT_FLAG_ON(EVENT_BELL2_STOPPED); }

// XBOX 0x000d7220 PC 0x004d4060
static int ev_3ldk0_030a_chaim_trgchk(sfObj *obj)
{
    if (ev_room_sound_trgchk(obj) && EVENT_FLAG_CHECK(EVENT_BELL2_BEGUN) && !EVENT_FLAG_CHECK(EVENT_BELL2_STOPPED)) return 1;
    return 0;
}

// XBOX 0x000d7250 PC 0x004d4090
static int ev_3ldk0_030a_chaim_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_BELL2_STOPPED)) return 1;
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_030a_chaim = {
    0, ev_3ldk0_030a_chaim_trgchk, ev_room_sound_init, ev_3ldk0_030a_chaim_exec, 0, ev_room_sound_end, 0, { SD_BELL2, 1, 1 }
};

/* 3032: a voice at the front door, after the shower (2200), until he looks through the peephole. Only heard in the living room */
// XBOX 0x000d7270 PC 0x004d40b0
static int ev_3ldk0_034a_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_VOICE_BEGUN); }
_EventDriver ev_3ldk0_034a = { 3032, ev_3ldk0_034a_trgchk };
// XBOX 0x000d7280 PC 0x004d40c0
void ev_3ldk0_034a_voice_off(void) { EVENT_FLAG_ON(EVENT_VOICE_STOPPED); }

// XBOX 0x000d7290 PC 0x004d40d0
static int ev_3ldk0_034a_voice_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (gamew.scene == SCENE_RL00_LIVING_ROOM && EVENT_FLAG_CHECK(EVENT_VOICE_BEGUN) && !EVENT_FLAG_CHECK(EVENT_VOICE_STOPPED)) return 1;
    return 0;
}

// XBOX 0x000d72d0 PC 0x004d4110
static int ev_3ldk0_034a_voice_exec(sfObj *obj)
{
    _RoomSound *room_sound = (_RoomSound *)obj->work_pt0;

    if (EVENT_FLAG_CHECK(EVENT_VOICE_STOPPED)) return 1;

    if (obj->step == 0) {                       /* once, in the first frame: louder than sd_vol says */
        room_sound->volume *= 8.0f;
        obj->step++;
    }

    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_034a_voice = {
    0, ev_3ldk0_034a_voice_trgchk, ev_room_sound_init, ev_3ldk0_034a_voice_exec, 0, ev_room_sound_end, 0, { SD_VOICE_AT_DOOR, 1, 1 }
};

/* 2200: the shower, after the water prison, until Henry comes into the bathroom */
// XBOX 0x000d7320 PC 0x004d4160
static int ev_3ldk0_2200_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_SHOWER_BEGUN); }
_EventDriver ev_3ldk0_2200 = { 2200, ev_3ldk0_2200_trgchk };
static void ev_3ldk0_2200_shower_off(void) { EVENT_FLAG_ON(EVENT_SHOWER_STOPPED); }

// XBOX 0x000d7330 PC 0x004d4170
static int ev_3ldk0_2200_shower_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_SHOWER_BEGUN) && !EVENT_FLAG_CHECK(EVENT_SHOWER_STOPPED)) return 1;
    return 0;
}

// XBOX 0x000d7360 PC 0x004d41a0
static int ev_3ldk0_2200_shower_exec(sfObj *obj)
{
    if (gamew.scene == SCENE_RL02_BATHROOM) {
        ev_3ldk0_2200_shower_off();
        return 1;
    }
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_2200_shower = {
    0, ev_3ldk0_2200_shower_trgchk, ev_room_sound_init, ev_3ldk0_2200_shower_exec, 0, ev_room_sound_end, 0, { SE_SHOWER, 0, 1 }
};

/* 2203: a knocking at the front door, not heard in the bathroom. It begins while Henry is in the bedroom, after he has seen what the voice was, and
   ends when he looks through the peephole; or when he comes back after the apartments have begun (g3ldkInit). */
// XBOX 0x000d7390 PC 0x004d41d0
static int ev_3ldk0_2203_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_KNOCK_BEGUN); }
_EventDriver ev_3ldk0_2203 = { 2203, ev_3ldk0_2203_trgchk };

// XBOX 0x000d73a0 PC 0x004d41e0
void ev_3ldk0_2203_knock_off(void)
{
    if (EVENT_FLAG_CHECK(EVENT_KNOCK_BEGUN)) EVENT_FLAG_ON(EVENT_KNOCK_STOPPED);
}

// XBOX 0x000d73c0 PC 0x004d4200
static int ev_3ldk0_2203_knock_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_KNOCK_BEGUN) && !EVENT_FLAG_CHECK(EVENT_KNOCK_STOPPED) && !EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER)) return 1;
    return 0;
}

// XBOX 0x000d7400 PC 0x004d4240
static int ev_3ldk0_2203_knock_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_KNOCK_STOPPED)) return 1;
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_2203_knock = {
    0, ev_3ldk0_2203_knock_trgchk, ev_room_sound_init, ev_3ldk0_2203_knock_exec, 0, ev_room_sound_end, 0, { SE_KNOCK_DOOR, 0, 1 }
};

/* 2207: and again, between the building and the apartments. Never heard: no scene's table has these two events, and nothing calls them */
// XBOX 0x000d7420 PC 0x004d4260
static int ev_3ldk0_2207_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_KNOCK2_BEGUN); }
_EventDriver ev_3ldk0_2207 = { 2207, ev_3ldk0_2207_trgchk };

// XBOX 0x000d7430 PC 0x004d4270
void ev_3ldk0_2207_knock_off(void)
{
    if (EVENT_FLAG_CHECK(EVENT_KNOCK2_BEGUN)) EVENT_FLAG_ON(EVENT_KNOCK2_STOPPED);
}

// XBOX 0x000d7450 PC 0x004d4290
static int ev_3ldk0_2207_knock_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_KNOCK2_BEGUN) && !EVENT_FLAG_CHECK(EVENT_KNOCK2_STOPPED)) return 1;
    return 0;
}

// XBOX 0x000d7480 PC 0x004d42c0
static int ev_3ldk0_2207_knock_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_KNOCK2_STOPPED)) return 1;
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_2207_knock = {
    0, ev_3ldk0_2207_knock_trgchk, ev_room_sound_init, ev_3ldk0_2207_knock_exec, 0, ev_room_sound_end, 0, { SE_KNOCK_DOOR, 0, 1 }
};

/* 2209: the washing machine in the store room, after his first visit to the apartments: five seconds of one sound, then its motor. It begins when he is
   in the passage between the living room and the doors of bedroom and bathroom, and ends when he looks at the dryer; at the latest with the first half
   of the game, for only the scenes of that half have it. */
// XBOX 0x000d74a0 PC 0x004d42e0
static int ev_3ldk0_2209_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_WASHER_BEGUN); }
_EventDriver ev_3ldk0_2209 = { 2209, ev_3ldk0_2209_trgchk };

// XBOX 0x000d74b0 PC 0x004d42f0
void ev_3ldk0_2209_washer_off(void)
{
    if (EVENT_FLAG_CHECK(EVENT_WASHER_BEGUN)) EVENT_FLAG_ON(EVENT_WASHER_STOPPED);
}

// XBOX 0x000d74d0 PC 0x004d4310
static int ev_3ldk0_2209_washer_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_WASHER_BEGUN) && !EVENT_FLAG_CHECK(EVENT_WASHER_STOPPED) && !EVENT_FLAG_CHECK(EVENT_WASHER_MOTOR)) return 1;
    return 0;
}

// XBOX 0x000d7500 PC 0x004d4340
static int ev_3ldk0_2209_washer_exec(sfObj *obj)
{
    _RoomSound *room_sound = (_RoomSound *)obj->work_pt0;

    if (EVENT_FLAG_CHECK(EVENT_WASHER_STOPPED) || room_sound->timer >= sfSysEnvFPS() * 5) return 1;
    ev_room_sound_exec(obj);
    return 0;
}

// XBOX 0x000d7540 PC 0x004d4380
static int ev_3ldk0_2209_washer_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_WASHER_MOTOR);
    return ev_room_sound_end(obj);
}
_EventDriver ev_3ldk0_2209_washer = {
    0, ev_3ldk0_2209_washer_trgchk, ev_room_sound_init, ev_3ldk0_2209_washer_exec, 0, ev_3ldk0_2209_washer_end, 0, { SE_WASHER, 0, 0 }
};

// XBOX 0x000d7590 PC 0x004d43d0
static int ev_3ldk0_2209_washer_motor_trgchk(sfObj *obj)
{
    if (!ev_room_sound_trgchk(obj)) return 0;
    if (EVENT_FLAG_CHECK(EVENT_WASHER_BEGUN) && !EVENT_FLAG_CHECK(EVENT_WASHER_STOPPED) && EVENT_FLAG_CHECK(EVENT_WASHER_MOTOR)) return 1;
    return 0;
}

// XBOX 0x000d75c0 PC 0x004d4400
static int ev_3ldk0_2209_washer_motor_exec(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_WASHER_STOPPED)) return 1;
    ev_room_sound_exec(obj);
    return 0;
}
_EventDriver ev_3ldk0_2209_washer_motor = {
    0, ev_3ldk0_2209_washer_motor_trgchk, ev_room_sound_init, ev_3ldk0_2209_washer_motor_exec, 0, ev_room_sound_end, 0, { SE_WASHER_MOTOR, 0, 0 }
};

/* --------- 148 and 189: in the second half of the game somebody knocks at the front door from time to time while Henry is in the living room; 189
   takes the place of 148 from his second visit to the water prison on. val[0]: the sound */

static int ev_knock_sd_no = -1;
static int ev_knock_sd_slot = -1;               /* -1: it has not knocked yet */
static int ev_knock_wait_timer;                 /* frames; starts again whenever he enters the room */

// XBOX 0x000d75e0 PC 0x004d4420
void ev_3ldk0_rl00_knock_clear(void)
{
    ev_knock_sd_no = -1;
    ev_knock_sd_slot = -1;
    ev_knock_wait_timer = 0;
}

// XBOX 0x000d7600 PC 0x004d4440
void ev_3ldk0_rl00_knock_off(void)
{
    if (ev_knock_sd_no != -1 && ev_knock_sd_slot != -1) sfSeStop(ev_knock_sd_no, ev_knock_sd_slot);
}

/* where Henry hears it from: the front door, as it sounds in the living room */
#define KNOCK_VOL sd_vol[ROOM_SOUND_FRONT_DOOR][SCENE_RL00_LIVING_ROOM - 1]
#define KNOCK_POS sd_pos[ROOM_SOUND_FRONT_DOOR][SCENE_RL00_LIVING_ROOM - 1]

/* Returns 3 to 10 minutes, in frames. */
static int ev_3ldk0_rl00_knock_timer_set(void) { return (int)((float)sfSysEnvFPS() * sgMathRandF() * 7.0f * 60.0f) + sfSysEnvFPS() * 180; }

// XBOX 0x000d7620 PC 0x004d4460
static int ev_3ldk0_rl00_knock_init(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    evinst = EventObjEventinst(obj);
    ev_3ldk0_rl00_knock_clear();
    val = EventInstVal(evinst, 0);
    ev_knock_sd_no = val.si;
    ev_knock_sd_slot = -1;
    ev_knock_wait_timer = ev_3ldk0_rl00_knock_timer_set();
    return 1;
}

/* Its result is not used. */
// XBOX 0x000d76a0 PC 0x004d44e0
static int ev_3ldk0_rl00_knock_exec(void)
{
    sgVec4 pos;

    if (ev_knock_wait_timer-- == 0) {
        ev_knock_sd_slot = sfSePosCallEx(ev_knock_sd_no, KNOCK_VOL, (float *)KNOCK_POS, 0, 0, SE_RANGE, 1);
        ev_knock_wait_timer = ev_3ldk0_rl00_knock_timer_set();
    }

    if (ev_knock_sd_slot != -1) {
        sgVectorClear(pos);
        pos[0] = KNOCK_POS[0];
        pos[1] = KNOCK_POS[1];
        pos[2] = KNOCK_POS[2];
        sfSePosChangeEx(ev_knock_sd_no, KNOCK_VOL, pos, 0, 0, SE_RANGE, ev_knock_sd_slot);
    }
    return 1;
}

// XBOX 0x000d7790 PC 0x004d45c0
static int ev_3ldk0_rl00_knock_end(sfObj *obj)
{
    ev_3ldk0_rl00_knock_off();
    ev_3ldk0_rl00_knock_clear();
    return 1;
}

// XBOX 0x000d77e0 PC 0x004d4610
static int ev_3ldk0_rl00_148_exec(sfObj *obj)
{
    ev_3ldk0_rl00_knock_exec();
    return 0;
}
_EventDriver ev_3ldk0_rl00_148 = {
    148, ev_room_sound_trgchk, ev_3ldk0_rl00_knock_init, ev_3ldk0_rl00_148_exec, 0, ev_3ldk0_rl00_knock_end, 0, { SE_KNOCK_LATE }
};

static int ev_3ldk0_rl00_189_exec(sfObj *obj)
{
    ev_3ldk0_rl00_knock_exec();
    return 0;
}
_EventDriver ev_3ldk0_rl00_189 = {
    189, ev_room_sound_trgchk, ev_3ldk0_rl00_knock_init, ev_3ldk0_rl00_189_exec, 0, ev_3ldk0_rl00_knock_end, 0, { SE_KNOCK_LATE2 }
};

/* --------- 80: Eileen sweeps the hallway, once the telephone call is over (EVENT_PHONE_OVER). EVENT_EILEEN_SWEEPS is only set while this event runs.
   It is over (EVENT_EILEEN_SWEPT) when Henry has seen her through the peephole (demo 56 in ev_3ldk0_peepdoor.c), or with the end of the subway. */

// XBOX 0x000d77f0 PC 0x004d4620
int EvIsEileenSweeping(void)
{
    if (EVENT_FLAG_CHECK(EVENT_EILEEN_SWEEPS) && !EVENT_FLAG_CHECK(EVENT_EILEEN_SWEPT)) return 1;
    return 0;
}

typedef struct {
    int is_sweeping;                            /* 00 set to 1 and never read */
    int se_slot;                                /* 04 not used */
    float volume_ratio;                         /* 08 */
    sgVec4 sound_source;                        /* 0c */
} SweepNoiseWork;                               /* 0x1c bytes */
#define SWEEP_STEP_STOP  0
#define SWEEP_STEP_BEGIN 1

// XBOX 0x000d7810 PC 0x004d4640
static int rl_080_sweep_noise_trgchk(sfObj *obj)
{
    int rtv = 0;
    if (EVENT_FLAG_CHECK(EVENT_PHONE_OVER)) rtv = 1;
    return rtv;
}

/* BUG (original): the scenes' table gives kind 1 to the store room and 3 to the bedroom (SWEEP_KIND_...), but in sd_pos the bedroom is 1 and the store
   room 3. So the two have each other's place. A player will hardly notice: the places are 40 cm apart. The volumes need not be exchanged: in sd_vol too
   the front door is louder in the store room than in the bedroom. */
// XBOX 0x000d7830 PC 0x004d4660
static int rl_080_sweep_noise_init(sfObj *obj)
{
    SweepNoiseWork *s;

    if (EVENT_FLAG_CHECK(EVENT_EILEEN_SWEPT)) return 0;
    if (obj) {
        s = (SweepNoiseWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(SweepNoiseWork)));
        if (s) {
            s->is_sweeping = 1;
            switch ((short)obj->kind) {
            case SWEEP_KIND_LIVING_ROOM:
                s->volume_ratio = 1.0f;
                sgVectorCopy(s->sound_source, (float *)sd_pos[ROOM_SOUND_FRONT_DOOR][SCENE_RL00_LIVING_ROOM - 1]);
                break;
            case SWEEP_KIND_STORE_ROOM:
                s->volume_ratio = 0.6f;
                sgVectorCopy(s->sound_source, (float *)sd_pos[ROOM_SOUND_FRONT_DOOR][SCENE_RL01_BEDROOM - 1]);
                break;
            case SWEEP_KIND_BATHROOM:
                s->volume_ratio = 0.2f;
                sgVectorCopy(s->sound_source, (float *)sd_pos[ROOM_SOUND_FRONT_DOOR][SCENE_RL02_BATHROOM - 1]);
                break;
            case SWEEP_KIND_BEDROOM:
                s->volume_ratio = 0.2f;
                sgVectorCopy(s->sound_source, (float *)sd_pos[ROOM_SOUND_FRONT_DOOR][SCENE_RL03_STORE_ROOM - 1]);
                break;
            }
        }
        EVENT_FLAG_ON(EVENT_EILEEN_SWEEPS);
    }
    return 1;
}

// XBOX 0x000d78e0 PC 0x004d4740
static int rl_080_sweep_noise_exec(sfObj *obj)
{
    int rtv = 0;
    float angle;
    int end;
    SweepNoiseWork *s = (SweepNoiseWork *)obj->work_pt0;

    if (s) {
        switch (obj->step) {
        case SWEEP_STEP_STOP:                   /* one that may still be heard */
            sfSdStop(SD_SWEEP_NOISE, SD_FADE_0_5_SEC2);
            obj->step++;
            break;
        case SWEEP_STEP_BEGIN:
            sfSdCallEx(SD_SWEEP_NOISE, SD_TRACK_AUTO, s->volume_ratio, 0, SD_VOL_FIXED, SD_STOP_NEVER);
            obj->step++;
            break;
        default:                                /* heard, until he has seen her */
            angle = ev_sound_angle_from_camera(s->sound_source);
            sfSdSetAngle(SD_SWEEP_NOISE, angle);

            end = EVENT_FLAG_CHECK(EVENT_EILEEN_SWEPT);
            if (end == 1) {
                sfSdStop(SD_SWEEP_NOISE, SD_FADE_0_5_SEC2);
                rtv = end;
            }
            break;
        }
    }
    return rtv;
}

// XBOX 0x000d7990 PC 0x004d47f0
static int rl_080_sweep_noise_destruct(sfObj *obj)
{
    sfSdStop(SD_SWEEP_NOISE, SD_FADE_0_5_SEC2);
    EVENT_FLAG_OFF(EVENT_EILEEN_SWEEPS);
    return 1;
}
_EventDriver ev_3ldk0_rl_080 = {
    80, rl_080_sweep_noise_trgchk, rl_080_sweep_noise_init, rl_080_sweep_noise_exec, 0, rl_080_sweep_noise_destruct, 0,
    { (int)Msg3ldk0_014 }                       /* not used here: the text of the telephone call */
};

/* --------- 151: the charm of the succubus is used on the stain in the store room ("You used the Succubus Talisman"). Then rl03_wall.c shows a wall
   with places for four plates */

typedef struct { int timer; } _ev151work;       /* frames */
#define CHARM_STEP_TEXT   0
#define CHARM_STEP_DARK   1
#define CHARM_STEP_CHANGE 2
#define CHARM_STEP_LIGHT  3                     /* until the picture is back */

// XBOX 0x000d79b0 PC 0x004d4810
static int ev_3ldk0_rl03_151_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev151work));
    EventInstSetPlayerStopMatchless(EventObjEventinst(obj), 1);
    ev_cmn_init_mcd_val0(obj);
    return 1;
}

// XBOX 0x000d79f0 PC 0x004d4850
static int ev_3ldk0_rl03_151_exec(sfObj *obj)
{
    _ev151work *wp = (_ev151work *)obj->work_pt0;

    switch (obj->step) {
    case CHARM_STEP_TEXT:                       /* the text, then the picture goes dark */
        if (ev_cmn_exec_mcd(obj)) {
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;
    case CHARM_STEP_DARK:                       /* a sound, and a second later the wall changes */
        if (sfFilterAutoFadeCheckEnd()) {
            miscItemmenuEraseItemByKind(ITEM_CHARM_OF_SUCCUBUS);
            sfSeCallEx(SE_CHARM_USED, 1.0f, 0.0f, 0, 1);
            wp->timer = sfSysEnvFPS();
            obj->step++;
        }
        break;
    case CHARM_STEP_CHANGE:
        if (wp->timer-- == 0) {
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            EVENT_FLAG_ON(EVENT_WALL_SEEN);
            obj->step++;
        }
        break;
    case CHARM_STEP_LIGHT:
        if (sfFilterAutoFadeCheckEnd()) return 1;
        break;
    }
    return 0;
}
_EventDriver ev_3ldk0_rl03_151 = {
    151, ev_cmn_trgchk_mcd, ev_3ldk0_rl03_151_init, ev_3ldk0_rl03_151_exec, 0, 0, 0, { (int)Msg3ldk0_151 }
};

/* --------- 153: the four plates. Events 3157 to 3160 each put one into its place; 3156 begins by itself when all are there. Then the wall goes away
   (rl03_wall.c), and the hole to the hospital is there */

typedef struct { int timer; } _ev153work;       /* frames */
#define WALL_STEP_BEGIN  0
#define WALL_STEP_WAIT   1
#define WALL_STEP_DARK   2
#define WALL_STEP_CHANGE 3
#define WALL_STEP_LIGHT  4                      /* until the picture is back */

// XBOX 0x000d7af0 PC 0x004d4950
static int ev_3ldk0_rl03_153_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev153work));
    EventInstSetPlayerStopMatchless(EventObjEventinst(obj), 1);
    obj->step = WALL_STEP_WAIT;                 /* leaves out WALL_STEP_BEGIN, a second of waiting: the timer is 0, so it goes on at once */
    return 1;
}

// XBOX 0x000d7b30 PC 0x004d4990
static int ev_3ldk0_rl03_153_exec(sfObj *obj)
{
    _ev153work *wp = (_ev153work *)obj->work_pt0;

    switch (obj->step) {
    case WALL_STEP_BEGIN:                       /* never reached */
        wp->timer = sfSysEnvFPS();
        obj->step++;
        break;
    case WALL_STEP_WAIT:
        if (wp->timer-- == 0) {
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;
    case WALL_STEP_DARK:                        /* a sound, and a second later the wall is gone */
        if (sfFilterAutoFadeCheckEnd()) {
            sfSeCallEx(SE_WALL_GONE, 1.0f, 0.0f, 0, 1);
            wp->timer = sfSysEnvFPS();
            obj->step++;
        }
        break;
    case WALL_STEP_CHANGE:
        if (wp->timer-- == 0) {
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            EVENT_FLAG_ON(EVENT_WALL_GONE);
            obj->step++;
        }
        break;
    case WALL_STEP_LIGHT:
        if (sfFilterAutoFadeCheckEnd()) return 1;
        break;
    }
    return 0;
}
_EventDriver ev_3ldk0_rl03_153_plate_hole = { 3156, 0, ev_3ldk0_rl03_153_init, ev_3ldk0_rl03_153_exec };

#define PLATE_EVENT_TEMPTATION   3157           /* the four events' numbers */
#define PLATE_EVENT_ORIGIN       3158
#define PLATE_EVENT_SURVEILLANCE 3159
#define PLATE_EVENT_CHAOS        3160
#define PLATE_STEP_BEGIN 0
#define PLATE_STEP_TEXT  1

/* A plate is put into its place. The event waits for the plate as an item (EventActiveTriggerItem); its number says which one it is. */
// XBOX 0x000d7c20 PC 0x004d4a80
static int ev_3ldk0_rl03_153_plate_set_exec(sfObj *obj)
{
    int ret;
    int idx;                                    /* PLATE_TEMPTATION to PLATE_CHAOS */
    unsigned int *msg[PLATE_NUM] = { Msg3ldk0_PlateOfDesire, Msg3ldk0_PlateOfOrigin, Msg3ldk0_PlateOfObservation, Msg3ldk0_PlateOfChaos };
    int flag[PLATE_NUM] = {                     /* not the flags that 3156 waits for: those are set when this event ends */
        EVENT_PLATE_OF_TEMPTATION_SHOWN, EVENT_PLATE_OF_ORIGIN_SHOWN, EVENT_PLATE_OF_SURVEILLANCE_SHOWN, EVENT_PLATE_OF_CHAOS_SHOWN
    };

    switch (EventInstEventNumber(EventObjEventinst(obj))) {
    case PLATE_EVENT_TEMPTATION: idx = PLATE_TEMPTATION; break;
    case PLATE_EVENT_ORIGIN: idx = PLATE_ORIGIN; break;
    case PLATE_EVENT_SURVEILLANCE: idx = PLATE_SURVEILLANCE; break;
    case PLATE_EVENT_CHAOS: idx = PLATE_CHAOS; break;
    }

    ret = 0;
    switch (obj->step) {
    case PLATE_STEP_BEGIN:
        MessageCtrlDtInit((McdData *)msg[idx]);
        EVENT_FLAG_ON(flag[idx]);
        miscItemmenuEraseItemByKind(EventActiveTriggerItem());
        sfSeCallEx(SE_PLATE_SET, 1.0f, 0.0f, 0, 1);
        obj->step++;
    /* fall through */
    case PLATE_STEP_TEXT:
        if (MessageCtrlDtMain()) ret = 1;
        break;
    }
    return ret;
}
_EventDriver ev_3ldk0_rl03_153_plate_temp = { PLATE_EVENT_TEMPTATION, ev_cmn_trgchk_mcd, 0, ev_3ldk0_rl03_153_plate_set_exec };
_EventDriver ev_3ldk0_rl03_153_plate_origin = { PLATE_EVENT_ORIGIN, ev_cmn_trgchk_mcd, 0, ev_3ldk0_rl03_153_plate_set_exec };
_EventDriver ev_3ldk0_rl03_153_plate_surveil = { PLATE_EVENT_SURVEILLANCE, ev_cmn_trgchk_mcd, 0, ev_3ldk0_rl03_153_plate_set_exec };
_EventDriver ev_3ldk0_rl03_153_plate_chaos = { PLATE_EVENT_CHAOS, ev_cmn_trgchk_mcd, 0, ev_3ldk0_rl03_153_plate_set_exec };

/* --------- 165: in the haunted flat, a sound at the same place of the bedroom as in event 64, again when Henry comes near the door. Before it he
   cannot leave the room (DoorCheckAtRL00Door01); after it the living room has another form (game_mapset.c) and the radio only makes noise */

// XBOX 0x000d7d50 PC 0x004d4bb0
static int ev_3ldk0_rl01_165_exec(sfObj *obj)
{
    sgVec4 pos = { 662.8f, -248.7f, -355.9f };
    sfSePosCallEx(0xc60e, 1.0f, pos, 0, 0, SE_RANGE, 1);
    return 1;
}
_EventDriver ev_3ldk0_rl01_165 = { 165, 0, 0, ev_3ldk0_rl01_165_exec };

/* --------- 196: a sound from the store room, after event 49 of the past apartments, when he is in the passage to bedroom and bathroom */

// XBOX 0x000d7db0 PC 0x004d4c10
static int ev_3ldk0_rl00_196_exec(sfObj *obj)
{
    sfSePosCallEx(0xc35d, 1.0f, (float *)sd_pos[ROOM_SOUND_STORE_ROOM][SCENE_RL00_LIVING_ROOM - 1], 0, 0, SE_RANGE, 1);
    return 1;
}
_EventDriver ev_3ldk0_rl00_196 = { 196, 0, 0, ev_3ldk0_rl00_196_exec };

/* --------- 197: the pick of hope is used in the living room and opens the way to the room of scene 5, behind the wall. Only in the form the living
   room has after event 165 (map 22) */

typedef struct { int timer; } _ev197work;       /* frames */
#define PICK_STEP_BEGIN 0
#define PICK_STEP_DARK  1
#define PICK_STEP_OPEN  2
#define PICK_STEP_LIGHT 3                       /* until the picture is back */

// XBOX 0x000d7de0 PC 0x004d4c40
static int ev_3ldk0_rl00_197_trgchk(sfObj *obj) { return gamew.real_scene == RL_MAP_LIVING_NOISE; }

// XBOX 0x000d7df0 PC 0x004d4c50
static int ev_3ldk0_rl00_197_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev197work));
    EventInstSetPlayerStopMatchless(EventObjEventinst(obj), 1);
    return 1;
}

// XBOX 0x000d7e30 PC 0x004d4c90
static int ev_3ldk0_rl00_197_exec(sfObj *obj)
{
    _ev197work *wp = (_ev197work *)obj->work_pt0;

    switch (obj->step) {
    case PICK_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        obj->step++;
        break;
    case PICK_STEP_DARK:                        /* a sound, and Henry is put in front of the opening */
        if (sfFilterAutoFadeCheckEnd()) {
            miscItemmenuEraseItemByKind(ITEM_PICK_OF_HOPE);
            sfSeCallEx(SE_PICK_USED, 1.0f, 0.0f, 0, 1);
            {
                sgVec4 ppos;
                sgVec4 lpos = { -649.415f, -230.426f, 170.308f, 1.0f };
                PlayerGetPos(ppos, 0);
                ppos[0] = -254.35f;
                ppos[2] = 147.308f;
                Player3ldkForceLookAt(lpos);
                PlayerSetLocalPos(ppos, 0);
            }
            wp->timer = sfSysEnvFPS();
            obj->step++;
        }
        break;
    case PICK_STEP_OPEN:
        if (wp->timer-- == 0) {
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            EVENT_FLAG_ON(EVENT_PICK_OF_HOPE_USED);                /* now DoorCheckAtRL00Door04 lets him through */
            obj->step++;
        }
        break;
    case PICK_STEP_LIGHT:
        if (sfFilterAutoFadeCheckEnd()) return 1;
        break;
    }
    return 0;
}
_EventDriver ev_3ldk0_rl00_197 = { 197, ev_3ldk0_rl00_197_trgchk, ev_3ldk0_rl00_197_init, ev_3ldk0_rl00_197_exec };

/* --------- 2202: the television is on by itself, from Henry's first return from the water prison until he goes through a hole of the bathroom again
   (ev_3ldk0_2202_tv_off). Two events have this number, the picture (only in the living room) and the noise. When one of them ends because he leaves
   the room, EVENT_TV_ON is set. EVENT_TV_DRAWN is set while the picture runs */

typedef struct {
    sfCharacter chr;                            /* 00 the picture on the screen */
    int timer;                                  /* f0 not used */
} _ev2202work;                                  /* 0x100 bytes */

// XBOX 0x000d7fb0 PC 0x004d4df0
void ev_3ldk0_2202_tv_off(void)
{
    if (EVENT_FLAG_CHECK(EVENT_TV_ON)) {
        EVENT_FLAG_ON(EVENT_TV_LOOKED_AT);
        EVENT_FLAG_ON(EVENT_TV_OFF);
    }
}

// XBOX 0x000d7fd0 PC 0x004d4e10
static int ev_3ldk0_2202_init(sfObj *obj)
{
    _ev2202work *pt;
    sgAnime *anm;

    pt = (_ev2202work *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev2202work)));
    sfCharacterConstruct(&pt->chr, sfFileArcGetAddress(TV_MODEL), sfFileArcGetAddress(TV_TEX));
    anm = sfCharacterAnime(&pt->chr);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(TV_ANIM));
    EVENT_FLAG_ON(EVENT_TV_DRAWN);
    return 1;
}

// XBOX 0x000d8040 PC 0x004d4e80
static int ev_3ldk0_2202_exec(sfObj *obj)
{
    _ev2202work *pt = (_ev2202work *)obj->work_pt0;
    sgAnime *anm;

    anm = sfCharacterAnime(&pt->chr);
    sgAnimeProcess(anm);
    return 0;
}

// XBOX 0x000d8060 PC 0x004d4eb0
static int ev_3ldk0_2202_draw(sfObj *obj)
{
    _ev2202work *pt = (_ev2202work *)obj->work_pt0;
    sfCharacterDraw(&pt->chr);
    return 1;
}

// XBOX 0x000d8080 PC 0x004d4ed0
static int ev_3ldk0_2202_end(sfObj *obj)
{
    _ev2202work *pt = (_ev2202work *)obj->work_pt0;
    sfCharacterDestruct(&pt->chr);
    EVENT_FLAG_OFF(EVENT_TV_DRAWN);
    return 1;
}
_EventDriver ev_3ldk0_2202 = { 2202, 0, ev_3ldk0_2202_init, ev_3ldk0_2202_exec, ev_3ldk0_2202_draw, ev_3ldk0_2202_end };

/* Its noise. In the bathroom only if it has been on before. "trghck" is the developers' */
// XBOX 0x000d80a0 PC 0x004d4ef0
static int ev_3ldk0_2202_noise_trghck(sfObj *obj) {
    if (gamew.scene == SCENE_RL02_BATHROOM) return EVENT_FLAG_CHECK(EVENT_TV_ON) != 0;
    return 1;
}
_EventDriver ev_3ldk0_2202_noise = {
    2202, ev_3ldk0_2202_noise_trghck, ev_room_sound_init, ev_room_sound_exec, 0, ev_room_sound_end, 0, { SE_TV, 0, 1 }
};

/* --------- 2322: in the prologue: the television and the radio are on, and in the other rooms the television is heard. Event 67 ends it */

typedef struct {
    sfCharacter chr_tv;                         /* 000 */
    sfCharacter chr_radio;                      /* 0f0 */
    int tv_sd_slot;                             /* 1e0 */
    float tv_vol;                               /* 1e4 */
    sgVec4 tv_pos;                              /* 1e8 */
    int radio_sd_slot;                          /* 1f8 */
    float radio_vol;                            /* 1fc */
    sgVec4 radio_pos;                           /* 200 */
} _ev2322work;                                  /* 0x210 bytes */
static sfObj *ev2322_obj;                       /* for ev_3ldk0_2322_sound_end */
#define PROLOGUE_STEP_BEGIN   0
#define PROLOGUE_STEP_GOES_ON 1

/* In the other rooms not before it has run once. */
// XBOX 0x000d80c0 PC 0x004d4f10
static int ev_3ldk0_2322_trgchk(sfObj *obj) {
    if (gamew.scene != SCENE_RL00_LIVING_ROOM) return EVENT_FLAG_CHECK(EVENT_PROLOGUE_TV_HEARD) != 0;
    return 1;
}

// XBOX 0x000d80e0 PC 0x004d4f30
static int ev_3ldk0_2322_init(sfObj *obj)
{
    _ev2322work *pt;
    sgAnime *anm;

    pt = (_ev2322work *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev2322work)));
    if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
        sfCharacterConstruct(&pt->chr_tv, sfFileArcGetAddress(TV_MODEL), sfFileArcGetAddress(TV_TEX));
        anm = sfCharacterAnime(&pt->chr_tv);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(TV_ANIM));
        sfCharacterConstruct(&pt->chr_radio, sfFileArcGetAddress(RADIO_LCD_MODEL), sfFileArcGetAddress(RADIO_LCD_TEX));
        anm = sfCharacterAnime(&pt->chr_radio);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(RADIO_LCD_ANIM));
    }
    ev2322_obj = obj;
    return 1;
}

// XBOX 0x000d81a0 PC 0x004d4ff0
static int ev_3ldk0_2322_exec(sfObj *obj)
{
    _ev2322work *pt = (_ev2322work *)obj->work_pt0;
    sgAnime *anm;

    switch (obj->step) {
    case PROLOGUE_STEP_BEGIN:
        if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
            pt->radio_vol = 1.0f;
            sgVectorClear(pt->radio_pos);
            pt->radio_pos[0] = 407.09f;
            pt->radio_pos[1] = -240.426f;
            pt->radio_pos[2] = -808.275f;
            pt->radio_sd_slot = sfSePosCallEx(SE_RADIO_NOISE, pt->radio_vol, pt->radio_pos, 0, 0, SE_RANGE, 1);
        }

        /* BUG (original): the volume is the television's, but the place is that of obj->kind, and the scenes' table gives this event no kind: so it is
           0, the front door. In the living room the television is heard from there. For the other rooms the places of the two are the same. */
        pt->tv_vol = sd_vol[ROOM_SOUND_TV][gamew.scene - 1];
        sgVectorClear(pt->tv_pos);
        pt->tv_pos[0] = sd_pos[(short)obj->kind][gamew.scene - 1][0];
        pt->tv_pos[1] = sd_pos[(short)obj->kind][gamew.scene - 1][1];
        pt->tv_pos[2] = sd_pos[(short)obj->kind][gamew.scene - 1][2];
        pt->tv_sd_slot = sfSePosCallEx(SE_TV, pt->tv_vol, pt->tv_pos, 0, 0, SE_RANGE, 1);
        obj->step++;
    /* fall through */
    case PROLOGUE_STEP_GOES_ON:
        if (gamew.scene == SCENE_RL00_LIVING_ROOM) sfSePosChangeEx(SE_RADIO_NOISE, pt->radio_vol, pt->radio_pos, 0, 0, SE_RANGE, pt->radio_sd_slot);
        sfSePosChangeEx(SE_TV, pt->tv_vol, pt->tv_pos, 0, 0, SE_RANGE, pt->tv_sd_slot);
        break;
    }

    if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
        anm = sfCharacterAnime(&pt->chr_tv);
        sgAnimeProcess(anm);
        anm = sfCharacterAnime(&pt->chr_radio);
        sgAnimeProcess(anm);
    }
    return 0;
}

// XBOX 0x000d8370 PC 0x004d51c0
static int ev_3ldk0_2322_draw(sfObj *obj)
{
    _ev2322work *pt = (_ev2322work *)obj->work_pt0;

    if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
        sfCharacterDraw(&pt->chr_tv);
        sfCharacterDraw(&pt->chr_radio);
    }
    return 1;
}

// XBOX 0x000d83a0 PC 0x004d51f0
static int ev_3ldk0_2322_end(sfObj *obj)
{
    _ev2322work *pt = (_ev2322work *)obj->work_pt0;

    if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
        sfSeStop(SE_RADIO_NOISE, pt->radio_sd_slot);
        sfCharacterDestruct(&pt->chr_tv);
        sfCharacterDestruct(&pt->chr_radio);
    }

    sfSeStop(SE_TV, pt->tv_sd_slot);
    EVENT_FLAG_ON(EVENT_PROLOGUE_TV_HEARD);
    return 1;
}
_EventDriver ev_3ldk0_2322 = {
    2322, ev_3ldk0_2322_trgchk, ev_3ldk0_2322_init, ev_3ldk0_2322_exec, ev_3ldk0_2322_draw, ev_3ldk0_2322_end
};

/* Event 67 begins: both fall silent. The event itself still runs. */
// XBOX 0x000d8410 PC 0x004d5260
void ev_3ldk0_2322_sound_end(void)
{
    _ev2322work *pt = (_ev2322work *)ev2322_obj->work_pt0;

    sfSeStop(SE_RADIO_NOISE, pt->radio_sd_slot);
    sfSeStop(SE_TV, pt->tv_sd_slot);
}

/* --------- the sound that comes out of the hole in the bathroom or, in the second half of the game, out of the one in the store room */

typedef struct {
    int step;                                   /* 00 HOLE_STEP_... */
    int play;                                   /* 04 set to 1 and never read */
    int no;                                     /* 08 the sound, a stream */
    int slot;                                   /* 0c not used */
    float angle;                                /* 10 */
    float volume;                               /* 14 not used */
} _HoleSound;                                   /* 0x18 bytes */
#define HOLE_STEP_BEGIN   0
#define HOLE_STEP_GOES_ON 1
#define HOLE_STEP_FIXED   2                     /* its direction no longer changes */
static _HoleSound holesound;
static int lumber_hole;                         /* sfObj.kind, HOLE_SOUND_...: which hole ("lumber room": the store room) */

/* The direction, as Henry stands now. kind: HOLE_SOUND_... */
// XBOX 0x000d8450 PC 0x004d52a0
static void ev_bathhole_sound_variable(int kind)
{
    _HoleSound *hs = &holesound;
    sgVec4 tpos;

    if (kind == HOLE_SOUND_BATHROOM) {
        tpos[0] = -256.0f;
        tpos[1] = -265.0f;
        tpos[2] = 80.0f;
    } else {
        tpos[0] = -779.0f;
        tpos[1] = -217.0f;
        tpos[2] = 163.0f;
    }
    tpos[3] = 0.0f;
    hs->angle = ev_sound_angle_from_camera(tpos);
    sfSdSetAngle(hs->no, hs->angle);
}

/* Demo 53 is over: the sound stays as it is until the scene ends. */
// XBOX 0x000d84e0 PC 0x004d5320
void ev_bathhole_sound_fixstep(void) { holesound.step = HOLE_STEP_FIXED; }

// XBOX 0x000d84f0 PC 0x004d5330
static int ev_bathhole_sound_init(sfObj *obj)
{
    _HoleSound *hs = &holesound;
    int sd[4] = { SD_BATH_HOLE, SD_BATH_HOLE, SD_BATH_HOLE, SD_BATH_HOLE_BUILDING };    /* HOLE_LEVEL_SUBWAY to HOLE_LEVEL_BUILDING */

    memset(hs, 0, sizeof(_HoleSound));
    lumber_hole = (short)obj->kind;
    if (lumber_hole == HOLE_SOUND_BATHROOM) hs->no = sd[HoleBathroomHoleLevel() - HOLE_LEVEL_SUBWAY];
    else hs->no = SD_STORE_ROOM_HOLE;
    return 1;
}

/* Demo 53 calls this too, without an object: while a demo runs the event does not. Never returns 1. */
// XBOX 0x000d8570 PC 0x004d53a0
int ev_bathhole_sound_exec(sfObj *obj)
{
    _HoleSound *hs = &holesound;

    switch (hs->step) {
    case HOLE_STEP_BEGIN:
        sfSdCallEx(hs->no, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
        hs->play = 1;
        hs->step = HOLE_STEP_GOES_ON;
    /* fall through */
    case HOLE_STEP_GOES_ON:
        if (GameSetNextStageSceneCheck() == 1) hs->step = HOLE_STEP_FIXED;
        else ev_bathhole_sound_variable(lumber_hole);
        break;
    }
    return 0;
}

// XBOX 0x000d85e0 PC 0x004d5410
static int ev_bathhole_sound_end(sfObj *obj)
{
    sfSdStop(holesound.no, SD_FADE_0_5_SEC);
    return 1;
}

/* The last two forms make no sound: the hole after the building (HOLE_LEVEL_HOME) and the closed one of the second half. */
// XBOX 0x000d8600 PC 0x004d5430
static int ev_3ldk0_rl02_hole_sound_trgchk(sfObj *obj)
{
    int level;

    level = HoleBathroomHoleLevel();
    if (level > HOLE_LEVEL_NONE && level <= HOLE_LEVEL_BUILDING) return 1;
    return 0;
}
_EventDriver ev_3ldk0_rl02_hole_sound = {
    0, ev_3ldk0_rl02_hole_sound_trgchk, ev_bathhole_sound_init, ev_bathhole_sound_exec, 0, ev_bathhole_sound_end
};

// XBOX 0x000d8620 PC 0x004d5450
static int ev_3ldk0_rl03_hole_sound_trgchk(sfObj *obj) {
    if (EVENT_FLAG_CHECK(EVENT_WALL_GONE)) return 1;
    return 0;
}
_EventDriver ev_3ldk0_rl03_hole_sound = {
    0, ev_3ldk0_rl03_hole_sound_trgchk, ev_bathhole_sound_init, ev_bathhole_sound_exec, 0, ev_bathhole_sound_end
};

/* --------- through the opened front door into the hallway, which belongs to the past apartments */

// XBOX 0x000d1390 PC 0x004d5460
static int ev_3ldk0_rl00_goto_passageway_trgchk(sfObj *obj) {
    if (EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) return 1;
    return 0;
}

// XBOX 0x000d8630 PC 0x004d5470
static int ev_3ldk0_rl00_goto_passageway_end(sfObj *obj)
{
    DoorSeCallOpenInstantly(DOOR_MAT_WOOD);
    DoorSeCallCloseReserve(DOOR_MAT_WOOD);
    ev_3ldk0_goto_passageway(0);
    return 1;
}
_EventDriver ev_3ldk0_rl00_goto_passageway = {
    0, ev_3ldk0_rl00_goto_passageway_trgchk, 0, 0, 0, ev_3ldk0_rl00_goto_passageway_end, blank_loadfiles
};

/* --------- 2206: during the building's part of the story a head passes a window of the living room or the bedroom, falling and rising in turn,
   with about 25 seconds in between. It is the model of room_outside_etc.c, whose name there is "Kubi" (head). It turns slowly and gets faster on its
   way, which takes 8 seconds */

typedef struct {
    int timer;                                  /* 000 frames until it comes */
    sgVec4 start_pos;                           /* 004 */
    sgVec4 end_pos;                             /* 014 */
    sfCharacter chr;                            /* 030 */
    sgVec4 pos;                                 /* 120 */
    sgVec4 rot;                                 /* 130 */
    int fall;                                   /* 140 1: down, 0: up */
    float move_unit;                            /* 144 how far it moves in a frame */
} _ev2206work;                                  /* 0x150 bytes */
#define HEAD_MODEL ARC(FILE_EVENT_RL, 0)
#define HEAD_TEX   ARC(FILE_EVENT_RL, 1)
#define HEAD_STEP_WAIT 0
#define HEAD_STEP_PASS 1
static float move_unit = 0.5f;                  /* at first ... */
static float unit_multi = 1.01f;                /* ... and by how much more in each frame */

/* never read: ev_3ldk0_rl00_2206_init has other numbers */
static float start_rot_x = 0.0f, start_rot_y = 0.0f, start_rot_z = 0.0f;
static float move_rot_x = 0.0f;                 /* radians in a frame */
static float move_rot_y = 0.004f;
static float move_rot_z = 0.0025f;

/* One of the room's two windows and a place in it, at random; from above the window to below it, or the other way */
// XBOX 0x000d8650 PC 0x004d5490
static void ev_3ldk0_rl00_2206_set_pos(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;
    int rand;                                   /* which window */
    float rl00_x_range[2][2] = { { 930.0f, 870.0f }, { 660.0f, 600.0f } };      /* the windows: from where to where */
    float rl01_x_range[2][2] = { { 470.0f, 370.0f }, { 200.0f, 100.0f } };

    if (gamew.scene == SCENE_RL00_LIVING_ROOM) {
        rand = sgMathRandI() & 1;
        wk->start_pos[0] = rl00_x_range[rand][0] + (int)((rl00_x_range[rand][1] - rl00_x_range[rand][0]) * sgMathRandF());
        wk->start_pos[2] = -950.0f;
    } else if (gamew.scene == SCENE_RL01_BEDROOM) {
        rand = sgMathRandI() & 1;
        wk->start_pos[0] = rl01_x_range[rand][0] + (int)((rl01_x_range[rand][1] - rl01_x_range[rand][0]) * sgMathRandF());
        wk->start_pos[2] = -950.0f;
    }

    sgVector3Copy(wk->end_pos, wk->start_pos);
    if (wk->fall) {
        wk->start_pos[1] = -450.0f;
        wk->end_pos[1] = 50.0f;
    } else {
        wk->start_pos[1] = 50.0f;
        wk->end_pos[1] = -450.0f;
    }
    sgVector3Copy(wk->pos, wk->start_pos);
}

static void ev_3ldk0_rl00_2206_reset_moveunit(sfObj *obj) { ((_ev2206work *)obj->work_pt0)->move_unit = move_unit; }

// XBOX 0x000d8790 PC 0x004d55b0
static void ev_3ldk0_rl00_2206_set_timer(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;

    wk->timer = sfSysEnvFPS() * 300 / 12;       /* 25 seconds, and up to 2 more or less */
    wk->timer += sgMathRandI() % 60 * ((sgMathRandI() & 1) ? 1 : -1);
}

/* Turns it on by these angles. */
// XBOX 0x000d87f0 PC 0x004d5620
static void ev_3ldk0_rl00_2206_moverot(sfObj *obj, float x, float y, float z)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;
    sgVec4 rot_x;
    sgVec4 rot_y;
    sgVec4 rot_z;

    sgQuatFromAxisAngle(rot_x, sg_vector_unit_x, x);
    sgQuatFromAxisAngle(rot_y, sg_vector_unit_y, y);
    sgQuatFromAxisAngle(rot_z, sg_vector_unit_z, z);
    sgQuatMul(wk->rot, wk->rot, rot_x);
    sgQuatMul(wk->rot, wk->rot, rot_y);
    sgQuatMul(wk->rot, wk->rot, rot_z);
}

static void ev_3ldk0_rl00_2206_set_startrot(sfObj *obj, float x, float y, float z)
{
    sgQuatFromMatrix(((_ev2206work *)obj->work_pt0)->rot, sg_matrix_unit);
    ev_3ldk0_rl00_2206_moverot(obj, x, y, z);
}

/* One frame on its way. Returns 1 when it has arrived. */
// XBOX 0x000d8870 PC 0x004d56a0
static int ev_3ldk0_rl00_2206_move(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;
    int ret = 0;

    if (wk->fall) {
        wk->pos[1] += wk->move_unit;
        if (wk->pos[1] > wk->end_pos[1]) ret = 1;
        ev_3ldk0_rl00_2206_moverot(obj, move_rot_x, move_rot_y, move_rot_z);
    } else {
        wk->pos[1] -= wk->move_unit;
        if (wk->pos[1] < wk->end_pos[1]) ret = 1;
        ev_3ldk0_rl00_2206_moverot(obj, -move_rot_x, -move_rot_y * 0.5f, -move_rot_z);
    }
    wk->move_unit *= unit_multi;
    return ret;
}

// XBOX 0x000d8950 PC 0x004d5760
static int ev_3ldk0_rl00_2206_init(sfObj *obj)
{
    _ev2206work *wk;

    wk = (_ev2206work *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_ev2206work)));
    sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(HEAD_MODEL), sfFileArcGetAddress(HEAD_TEX));
    wk->fall = sgMathRandI() & 1;
    ev_3ldk0_rl00_2206_set_timer(obj);
    ev_3ldk0_rl00_2206_set_pos(obj);
    ev_3ldk0_rl00_2206_reset_moveunit(obj);

    /* both branches are the same, here and in ev_3ldk0_rl00_2206_exec */
    if (wk->fall) ev_3ldk0_rl00_2206_set_startrot(obj, -3.14f, -3.24f, -0.359999985f);
    else ev_3ldk0_rl00_2206_set_startrot(obj, -3.14f, -3.24f, -0.359999985f);
    return 1;
}

// XBOX 0x000d8a20 PC 0x004d5830
static int ev_3ldk0_rl00_2206_exec(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;

    switch (obj->step) {
    case HEAD_STEP_WAIT:
        if (wk->timer-- <= 0) obj->step++;
        break;
    case HEAD_STEP_PASS:
        if (ev_3ldk0_rl00_2206_move(obj)) {     /* next time the other way */
            wk->fall ^= 1;
            ev_3ldk0_rl00_2206_set_timer(obj);
            ev_3ldk0_rl00_2206_set_pos(obj);
            ev_3ldk0_rl00_2206_reset_moveunit(obj);
            if (wk->fall) ev_3ldk0_rl00_2206_set_startrot(obj, -3.14f, -3.24f, -0.359999985f);
            else ev_3ldk0_rl00_2206_set_startrot(obj, -3.14f, -3.24f, -0.359999985f);
            obj->step = HEAD_STEP_WAIT;
        }
        break;
    }
    return 0;
}

// XBOX 0x000d8b00 PC 0x004d5910
static int ev_3ldk0_rl00_2206_draw(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;

    if (obj->step == HEAD_STEP_PASS) {
        sfCharacterSetTrans(&wk->chr, wk->pos);
        sfCharacterSetRot(&wk->chr, wk->rot);
        GameObjEntryCharacter(obj, &wk->chr);
    } else {
        GameObjEntryCharacter(obj, 0);
    }
    return 1;
}

// XBOX 0x000d8b60 PC 0x004d5970
static int ev_3ldk0_rl00_2206_end(sfObj *obj)
{
    _ev2206work *wk = (_ev2206work *)obj->work_pt0;
    sfCharacterDestruct(&wk->chr);
    return 1;
}
_EventDriver ev_3ldk0_rl00_2206 = {
    2206, 0, ev_3ldk0_rl00_2206_init, ev_3ldk0_rl00_2206_exec, ev_3ldk0_rl00_2206_draw, ev_3ldk0_rl00_2206_end
};

/* --------- 2213: the bedroom's telephone, seen close: the player presses its buttons with a cursor.

   The one number that matters is a bar's ("bar_answer"), 555-3750: a strange noise answers. After event 2247, on his second visit to the building, a
   voice says there that the new number is 555-4890, and the noise answers under that one. The last four figures open a door in the building
   (ev_building0_etc.c). Events 2214 and 2215 (PHONE_EVENT_...) only stand for these two parts of the story; nothing asks for the flags they set.

   The game stands still meanwhile: the picture goes dark, then pausefunc_ev_panel_main runs in the game's place until it sets is_panel_func_end.
   What was pressed is kept by ev_panel.c. */

#define PHONE_FILE FILE_SNAP_DIAL               /* telephone, buttons and cursor in one picture */
#define SE_PHONE_BUTTON 0xc60d
#define SD_PHONE_STRANGE 0x4efe                 /* streams */
#define SD_PHONE_NOT_USED 0x4efb
#define PHONE_EVENT_OLD_NUMBER 2214             /* events without a driver: only their flags are asked and set */
#define PHONE_EVENT_NEW_NUMBER 2215
#define PHONE_MSG_NOT_USED 201                  /* "The phone number you are trying to reach is no longer in service." */
#define PHONE_MSG_NEW_NUMBER 202                /* "The new number is 555-4890." */
#define PHONE_MSG_NO_ANSWER 203                 /* "No answer, just like I thought." */
#define PHONE_MSG_STRANGE 204                   /* "...That noise just now... What was that...?" */
#define PHONE_BUTTON_STAR  10                   /* the buttons' numbers; 0 to 9 are the figures */
#define PHONE_BUTTON_SHARP 11
#define PHONE_BUTTON_MAX   12
#define PHONE_FIGURES 7
static EvPanelButton button_atari[PHONE_BUTTON_MAX] = {         /* 0, 1 to 9, * and #. "atari": where it is hit */
    { 246, 263, 20, 20 }, { 219, 188, 20, 20 }, { 246, 188, 20, 20 },
    { 272, 188, 20, 20 }, { 219, 213, 20, 20 }, { 246, 213, 20, 20 },
    { 272, 213, 20, 20 }, { 219, 238, 20, 20 }, { 246, 238, 20, 20 },
    { 272, 238, 20, 20 }, { 219, 263, 20, 20 }, { 272, 263, 20, 20 }
};
enum {                                          /* EvPanelWork.step */
    PHONE_STEP_BEGIN,
    PHONE_STEP_FADE_IN,
    PHONE_STEP_INPUT,
    PHONE_STEP_WRONG_NUMBER = 4,
    PHONE_STEP_STRANGE,
    PHONE_STEP_NOT_USED,
    PHONE_STEP_WAIT = 99,
    PHONE_STEP_FADE_OUT
};
typedef struct {
    EvPanel panel;                              /* 000 */
    sf2dQuad img;                               /* 040 */
    sf2dQuad button_img;                        /* 0b8 */
    sf2dQuad cursor;                            /* 130 */
    unsigned char btn_timer;                    /* 1a8 frames the pressed button is still shown pressed */
    char pushed_btn;                            /* 1a9 -1: none */
    unsigned char is_panel_ok;                  /* 1aa 1: 555-3750 was dialled. Not set for the new number */
    unsigned char step;                         /* 1ab PHONE_STEP_... */
    unsigned char step_s;                       /* 1ac the step within tel_miss (MISS_STEP_...), tel_bar_strange (STRANGE_STEP_...)
                                                       or tel_bar_dontuse (DONTUSE_STEP_...) */
    unsigned char is_panel_func_end;            /* 1ad 1: the game may go on */
    short wait;                                 /* 1ae frames */
} EvPanelWork;                                  /* 0x1b0 bytes */
#define CALL_STEP_BEGIN 0                       /* sfObj.step of the event */
#define CALL_STEP_DARK  1
#define CALL_STEP_PANEL 2                       /* the game stands still: pausefunc_ev_panel_main */
#define CALL_STEP_LIGHT 3
static EvPanelWork ev_panel_work;
static const char bar_answer[PHONE_FIGURES] = { 5, 5, 5, 3, 7, 5, 0 };
static const char bar_answer2[PHONE_FIGURES] = { 5, 5, 5, 4, 8, 9, 0 };         /* the new number */

// XBOX 0x000d8b80 PC 0x004d5990
static void bg_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 512.0f, 447.0f);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 447);
}

// XBOX 0x000d8be0 PC 0x004d59f0
static void button_img_init(sf2dQuad *img)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadUseSprite(img);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, 32.0f, 32.0f);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 32, 32);
}

/* The cursor is drawn in 640 by 480; x and y are given in the PS2's 512 by 448. */
// XBOX 0x000d8c40 PC 0x004d5a50
static void cursor_init(sf2dQuad *img, float x, float y)
{
    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, x * (640.0f / 512.0f), y * (480.0f / 448.0f), 36.0f, 36.0f);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 475, 448, 511, 484);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(img, SF_2D_QUAD, ALPHA_MIX_80);
}

static void bg_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PHONE_FILE, 0);
    cbp = sf2dGetCBP(PHONE_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(img, SF_2D_QUAD);
}

/* Draws the pressed button over the picture of the telephone. pushed_number: its place in button_atari, -1: none */
// XBOX 0x000d8d00 PC 0x004d5b00
static void button_img_draw(sf2dQuad *img, int pushed_number)
{
    sgTexData *tex;
    unsigned int cbp;
    float u;
    static struct { short x, y; } pos[PHONE_BUTTON_MAX] = {
        { 241, 256 }, { 217, 185 }, { 241, 185 }, { 265, 185 }, { 217, 209 }, { 241, 209 },
        { 265, 208 }, { 217, 232 }, { 241, 232 }, { 265, 232 }, { 217, 256 }, { 265, 256 }
    };

    if (pushed_number != -1) {
        tex = sf2dGetTex(PHONE_FILE, 0);
        cbp = sf2dGetCBP(PHONE_FILE, 0);
        sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
        sf2dQuadSetXYWH(img, (float)pos[pushed_number].x, (float)pos[pushed_number].y, 32.0f, 32.0f);
        sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);

        u = pushed_number * 32.0f;
        switch (pushed_number) {                /* in the picture: 1 to 9, *, 0, # */
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
            u = (pushed_number - 1) * 32.0f;
            break;
        case PHONE_BUTTON_STAR:
            u = 288.0f;
            break;
        case PHONE_BUTTON_SHARP:
            u = 352.0f;
            break;
        case 0:
            u = 320.0f;
            break;
        }

        sf2dQuadSetUV(img, (int)u, 448, (int)(u + 32.0f), 480);
        sf2dDraw(img, SF_2D_QUAD);
    }
}

static void cursor_draw(sf2dQuad *img)
{
    sgTexData *tex;
    unsigned int cbp;

    tex = sf2dGetTex(PHONE_FILE, 0);
    cbp = sf2dGetCBP(PHONE_FILE, 0);
    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    sf2dQuadRawXY(1);
    sf2dDraw(img, SF_2D_QUAD);
    sf2dQuadRawXY(0);
}

/* XBOX: no place of its own (PC 0x004d5c40). The Xbox program has its instructions inside pausefunc_ev_panel_main, the only caller. */
static void cursor_set_xy(sf2dQuad *img, float x, float y)
{
    sf2dQuadSetXYWH(img, x * (640.0f / 512.0f), y * (480.0f / 448.0f), 36.0f, 36.0f);
}

// XBOX 0x000d8e30 PC 0x004d5c80
static void pausefunc_ev_panel_init(void)
{
    memset(&ev_panel_work, 0, sizeof(EvPanelWork));
    ev_panel_init(&ev_panel_work.panel, button_atari, PHONE_BUTTON_MAX, PHONE_FIGURES);
    ev_panel_set_cursor_pos(&ev_panel_work.panel, 256.0f, 224.0f);
    ev_panel_work.btn_timer = 0;
    ev_panel_work.pushed_btn = -1;
    ev_panel_work.is_panel_ok = 0;
    bg_init(&ev_panel_work.img);
    button_img_init(&ev_panel_work.button_img);
    cursor_init(&ev_panel_work.cursor, 256.0f, 224.0f);
}

/* Returns whether the figures pressed so far are shown; 0 if there is no pnl. The name is ours: the prototype has no such function.
   MATCH: the check for pnl, which cannot fail here (the one caller hands in the address of a static structure). Certain: the Xbox program
   widens the byte and tests the whole word in pausefunc_ev_panel_draw (movzx eax, test eax, eax). Tried there: the field read in place, with
   and without `val`, and this function without the check: 22 bytes differ each time. With the check the bytes are the program's, in this
   wording (the one ev_panel.c's functions have), with an early return, and with `?:`. Each of the three files with a panel
   (ev_3ldk0_etc.c, ev_building0_etc.c, ev_water0_etc.c) has its own copy; whether the developers had one function for all is not known. */
static __inline int ev_panel_is_number_disp(EvPanel *pnl)
{
    int rtv = 0;
    if (pnl) rtv = pnl->number_disp_ok;
    return rtv;
}

// XBOX 0x000d8eb0 PC 0x004d5d00
static void pausefunc_ev_panel_draw(void)
{
    EvPanelWork *wk = &ev_panel_work;
    int i;
    int val;
    int mes_id;
    static char buf[16];

    bg_draw(&wk->img);
    button_img_draw(&wk->button_img, wk->pushed_btn);

    /* the number as far as it is dialled, below the telephone; until somebody answers */
    memset(buf, -1, sizeof(buf));
    ev_panel_get_result(&wk->panel, buf);
    val = ev_panel_is_number_disp(&wk->panel);
    if (val) {
        sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        for (i = 0; i < sizeof(bar_answer); i++) {
            if (buf[i] != -1) {
                val = buf[i];
                mes_id = -1;
                if (val >= 0 && val <= 9) mes_id = val + MES_DIGIT_0;
                else if (val == PHONE_BUTTON_STAR) mes_id = MES_KEY_STAR;
                else if (val == PHONE_BUTTON_SHARP) mes_id = MES_KEY_SHARP;
                if (mes_id != -1) MessagePut(MES_PACK_COMMON, mes_id, 192 + i * 20, 384);
            }
        }
    }

    cursor_draw(&wk->cursor);
}

#define MISS_STEP_BEGIN 0
#define MISS_STEP_WAIT  1
#define MISS_STEP_TEXT  2

/* The three answers. Each returns 1 when it is over.
   A wrong number: after a second Henry says that there is no answer. */
// XBOX 0x000d9010 PC 0x004d5e70
static int tel_miss(void)
{
    EvPanelWork *wk = &ev_panel_work;
    int ret = 0;

    switch (wk->step_s) {
    case MISS_STEP_BEGIN:
        wk->wait = 0;
        wk->step_s++;
        break;
    case MISS_STEP_WAIT:
        wk->wait++;
        if (wk->wait > sfSysEnvFPS()) {
            wk->panel.number_disp_ok = 0;
            MessageSubtitlesPut(MES_PACK_3LDK, PHONE_MSG_NO_ANSWER);
            wk->step_s++;
        }
        break;
    case MISS_STEP_TEXT:
        if (MessageStatusCheck() == MES_STATUS_END) {
            MessageClear();
            ret = 1;
        }
        break;
    }
    return ret;
}

#define STRANGE_STEP_BEGIN     0                /* each of the steps ..._ON, _OFF and _SAY first waits until the time is over, then does it */
#define STRANGE_STEP_NOISE_ON  1
#define STRANGE_STEP_NOISE_OFF 2
#define STRANGE_STEP_SAY       3
#define STRANGE_STEP_TEXT      4

/* The strange noise, for 15 seconds, then what Henry says about it. */
// XBOX 0x000d9090 PC 0x004d5ef0
static int tel_bar_strange(void)
{
    EvPanelWork *wk = &ev_panel_work;
    int ret = 0;

    switch (wk->step_s) {
    case STRANGE_STEP_BEGIN:
        wk->step_s++;
        wk->wait = sfSysEnvFPS() / 2;
        break;
    case STRANGE_STEP_NOISE_ON:
        if (--wk->wait <= 0) {
            wk->panel.number_disp_ok = 0;
            sfSdCallEx(SD_PHONE_STRANGE, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
            wk->step_s++;
            wk->wait = sfSysEnvFPS() * 15;
        }
        break;
    case STRANGE_STEP_NOISE_OFF:
        if (--wk->wait <= 0) {
            sfSdStop(SD_PHONE_STRANGE, SD_FADE_0_5_SEC);
            wk->step_s++;
            wk->wait = sfSysEnvFPS() / 2;
        }
        break;
    case STRANGE_STEP_SAY:
        if (--wk->wait <= 0) {
            MessageSubtitlesPut(MES_PACK_3LDK, PHONE_MSG_STRANGE);
            wk->step_s++;
        }
        break;
    case STRANGE_STEP_TEXT:
        if (MessageStatusCheck() == MES_STATUS_END) {
            MessageClear();
            ret = 1;
        }
        break;
    }
    return ret;
}

#define DONTUSE_STEP_BEGIN     0                /* the others first wait until the time is over, as above */
#define DONTUSE_STEP_VOICE_ON  1
#define DONTUSE_STEP_TEXT1     2
#define DONTUSE_STEP_TEXT2     3
#define DONTUSE_STEP_VOICE_OFF 4
#define DONTUSE_STEP_END       5

/* A voice says that the number is not in use and gives the new one, with two subtitles if the player wants them. */
// XBOX 0x000d91a0 PC 0x004d6000
static int tel_bar_dontuse(void)
{
    EvPanelWork *wk = &ev_panel_work;
    int ret = 0;

    switch (wk->step_s) {
    case DONTUSE_STEP_BEGIN:
        wk->step_s++;
        wk->wait = sfSysEnvFPS() / 2;
        break;
    case DONTUSE_STEP_VOICE_ON:
        if (--wk->wait <= 0) {
            wk->panel.number_disp_ok = 0;
            sfSdCallEx(SD_PHONE_NOT_USED, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
            wk->wait = (int)(sfSysEnvFPS() * 3.0f);
            wk->step_s++;
        }
        break;
    case DONTUSE_STEP_TEXT1:
        if (--wk->wait <= 0) {
            MessageClear();
            if (miscOptionGetPtr()->subtitles) MessageDemoSubtitlesPut(MES_PACK_3LDK, PHONE_MSG_NOT_USED);
            wk->wait = (int)(sfSysEnvFPS() * 4.0f);
            wk->step_s++;
        }
        break;
    case DONTUSE_STEP_TEXT2:
        if (--wk->wait <= 0) {
            MessageClear();
            if (miscOptionGetPtr()->subtitles) MessageDemoSubtitlesPut(MES_PACK_3LDK, PHONE_MSG_NEW_NUMBER);
            wk->wait = (int)(sfSysEnvFPS() * 7.0f);
            wk->step_s++;
        }
        break;
    case DONTUSE_STEP_VOICE_OFF:
        if (--wk->wait <= 0) {
            sfSdStop(SD_PHONE_NOT_USED, SD_FADE_0_5_SEC);
            MessageClear();
            wk->wait = sfSysEnvFPS() / 2;
            wk->step_s++;
        }
        break;
    case DONTUSE_STEP_END:
        if (--wk->wait <= 0) {
            wk->wait = 0;
            wk->step_s++;
            ret = 1;
        }
        break;
    }
    return ret;
}

/* Called every frame while the game stands still. */
// XBOX 0x000d9390 PC 0x004d61f0
static void pausefunc_ev_panel_main(void)
{
    int f_rtv;
    float x, y;
    EvPanelWork *wk = &ev_panel_work;
    int id;

    sfPadGet(0);
    x = 0.0f;
    y = 0.0f;

    switch (wk->step) {
    case PHONE_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        GameGuiDispOff();
        wk->step++;
        wk->step_s = 0;
    /* fall through */
    case PHONE_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            wk->step++;
            wk->step_s = 0;
        }
        break;
    case PHONE_STEP_INPUT:
        ev_panel_get_cursor_pos(&wk->panel, &x, &y);
        cursor_set_xy(&wk->cursor, x, y);

        /* a button is pressed: only how it looks and sounds. ev_panel_exec notes it */
        if (GamePadChkTrg(0, KEY_ACTION)) {
            id = ev_panel_get_id(&wk->panel);
            if (id != -1) {
                sfSeSysCallEx(SE_PHONE_BUTTON);
                wk->btn_timer = 4;
                wk->pushed_btn = id;
            }
        }

        f_rtv = ev_panel_exec(&wk->panel);
        if (f_rtv != PANEL_GOES_ON) {
            if (f_rtv == PANEL_FULL) {          /* seven figures */
                if (EventFlagCheckMayBegin(PHONE_EVENT_NEW_NUMBER)) {
                    if (ev_panel_check_answer(&wk->panel, (char *)bar_answer)) {
                        wk->is_panel_ok = 1;
                        wk->step = PHONE_STEP_NOT_USED;
                        wk->step_s = 0;
                    } else if (ev_panel_check_answer(&wk->panel, (char *)bar_answer2)) {
                        wk->step = PHONE_STEP_STRANGE;
                        wk->step_s = 0;
                    } else {
                        wk->step = PHONE_STEP_WRONG_NUMBER;
                        wk->step_s = 0;
                    }
                } else {
                    if (ev_panel_check_answer(&wk->panel, (char *)bar_answer)) {
                        wk->is_panel_ok = 1;
                        wk->step = PHONE_STEP_STRANGE;
                        wk->step_s = 0;
                    } else {
                        wk->step = PHONE_STEP_WRONG_NUMBER;
                        wk->step_s = 0;
                    }
                }
            } else if (f_rtv == PANEL_QUIT) {
                wk->wait = 0;
                wk->step = PHONE_STEP_WAIT;
                wk->step_s = 0;
            }
        }
        break;
    case PHONE_STEP_WRONG_NUMBER:
        if (tel_miss()) {
            wk->wait = 0;
            wk->step = PHONE_STEP_WAIT;
            wk->step_s = 0;
        }
        break;
    case PHONE_STEP_STRANGE:
        if (tel_bar_strange()) {
            wk->wait = 0;
            wk->step = PHONE_STEP_WAIT;
            wk->step_s = 0;
        }
        break;
    case PHONE_STEP_NOT_USED:
        if (tel_bar_dontuse()) {
            wk->wait = 0;
            wk->step = PHONE_STEP_WAIT;
            wk->step_s = 0;
        }
        break;
    case PHONE_STEP_WAIT:                       /* half a second, or until a button is pressed */
        if (GamePadChkTrg(0, KEY_ACTION) || GamePadChkTrg(0, KEY_CANCEL) || ++wk->wait > sfSysEnvFPS() / 2) {
            wk->panel.number_disp_ok = 0;
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            wk->step = PHONE_STEP_FADE_OUT;
            wk->step_s = 0;
        }
        break;
    case PHONE_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) {
            EventPauseFuncEnd();
            GameGuiDispOn();
            wk->is_panel_func_end = 1;
        }
        break;
    }

    if (wk->btn_timer) {
        wk->btn_timer--;
        if (wk->btn_timer == 0) {
            wk->pushed_btn = -1;
            wk->btn_timer = 0;
        }
    }

    pausefunc_ev_panel_draw();
}

// XBOX 0x000d96f0 PC 0x004d6530
static int ev_3ldk0_phone_init(sfObj *obj)
{
    _EventInst *inst;
    inst = EventObjEventinst(obj);
    pausefunc_ev_panel_init();
    EventInstSetPlayerStopMatchless(inst, 1);
    return 1;
}

// XBOX 0x000d9720 PC 0x004d6560
static int ev_3ldk0_phone_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case CALL_STEP_BEGIN:
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        PlayerUIMotionStop();
        obj->step++;
    /* fall through */
    case CALL_STEP_DARK:
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step++;
            EventPauseSet();
            EventPauseFuncSet(pausefunc_ev_panel_main);
        }
        break;
    case CALL_STEP_PANEL:                       /* reached again when the game goes on */
        if (ev_panel_work.is_panel_func_end) {
            EventPauseReset();
            sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;
    case CALL_STEP_LIGHT:
        if (sfFilterAutoFadeCheckEnd()) rtv = 1;
        break;
    }
    return rtv;
}

static int ev_3ldk0_phone_draw(sfObj *obj) { return 1; }

// XBOX 0x000d97f0 PC 0x004d6630
static int ev_3ldk0_phone_end(sfObj *obj)
{
    EvPanelWork *wk = &ev_panel_work;

    if (wk->is_panel_ok) {
        if (EventFlagCheckMayBegin(PHONE_EVENT_NEW_NUMBER)) EventFlagSetFinish(PHONE_EVENT_NEW_NUMBER);
        else if (EventFlagCheckMayBegin(PHONE_EVENT_OLD_NUMBER)) EventFlagSetFinish(PHONE_EVENT_OLD_NUMBER);
    }
    ev_panel_end(&wk->panel);
    PlayerUIMotionStart();
    return 1;
}

/* Not while it rings: then it is answered (event 14). */
// XBOX 0x000d9850 PC 0x004d6690
static int ev_3ldk0_phone_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_PHONE_RINGS) && !EVENT_FLAG_CHECK(EVENT_PHONE_ANSWERED)) return 0;
    return 1;
}
_EventDriver ev_3ldk0_phone = {
    2213, ev_3ldk0_phone_trgchk, ev_3ldk0_phone_init, ev_3ldk0_phone_exec, ev_3ldk0_phone_draw, ev_3ldk0_phone_end
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
