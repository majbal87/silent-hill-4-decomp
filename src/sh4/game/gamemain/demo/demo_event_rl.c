/* sh4/game/gamemain/demo/demo_event_rl.c: demos of Henry's flat ("rl"; RL00 is the living room, RL01 the bedroom). There are three kinds:
   - in the flat itself, most of them of him waking up. In nearly all a fan turns under the ceiling, another model for each room and time of day;
   - what he sees through the hole in the wall into Eileen's room (the "room" peephole: 46 and 101 to 149 but for 131 to 139);
   - what he sees through the peephole of the front door ("door": 56, 58, 59, 61, 64, 75 and 131 to 139).
   "Endless": the last frame stays until the player leaves. Which demo comes when: event/3ldk0. Never shown: 48, 64, 106, 122,
   125, 129 and 130; for 64, 125 and 129 the event files have a condition that is never true, and 130 would follow 129. */
#include "game_demo.h"
#include "pc_input.h"
#include "pc_d3d.h"
#include "ps2_sys.h"
#include "sg_dma.h"
#include <d3d8.h>

#define PEEP_MAX 0.06f                          /* how far the view through a peephole can turn, in radians */
#define PEEP_Z_MAX 0.03f                        /* the same, up and down at the hole in the wall */

static void DemoOkimonoRL00FanSet(int kind);
static void DemoOkimonoRL01FanSet(int kind);
static void DemoOkimonoFanAnm(void);
static void DemoEventInitRL00Fan0(sfObj *obj);
static void DemoEventInitRL00Fan2(sfObj *obj);
static void DemoEventInitRL01Fan0(sfObj *obj);
static void DemoEventInitRL01Fan1(sfObj *obj);
static void DemoEventInitRL01Fan2(sfObj *obj);
static void DemoEventExecFan(sfObj *obj);
static void DemoEventInitRLWakeUpDaytime(sfObj *obj);
static void DemoEventInitRLWakeUpEvening(sfObj *obj);
static void DemoEventInitRLWakeUpNight(sfObj *obj);
static void DemoEventInitDoorPeep(sfObj *obj);
static void DemoEventInitDoorPeepEndless(sfObj *obj);
static void DemoEventExecDoorPeep(sfObj *obj);
static void DemoEventDrawDoorPeep(sfObj *obj);
static void DemoEventInitRoomPeep(sfObj *obj);
static void DemoEventInitRoomPeepEndless(sfObj *obj);
static void DemoEventExecRoomPeep(sfObj *obj);
static void DemoEventDrawRoomPeep(sfObj *obj);
static void DemoEventInitRLWakeUp(void);
static void DemoEventEndRLWakeUp(sfObj *obj);
static void DemoEventDrawRLWakeUp(sfObj *obj);
static void DemoEventEndRL045(sfObj *obj);
static void DemoEventDrawRL045(sfObj *obj);
static void DemoEventEndRL047(sfObj *obj);
static void DemoEventDrawRL047(sfObj *obj);
static void DemoEventInitRL050(sfObj *obj);
static void DemoEventExecRL050(sfObj *obj);
static void DemoEventDrawRL050(sfObj *obj);
static void DemoEventExecRL058(sfObj *obj);
static void DemoEventExecRL059(sfObj *obj);
static void demo_event_rl063_init(sfObj *obj);
static void demo_event_rl063_exec(sfObj *obj);
static void demo_event_rl074_init(sfObj *obj);
static void DemoEventInitRL150(sfObj *obj);
static void DemoEventInitRL066(sfObj *obj);
static void DemoEventInitRL060(sfObj *obj);

static sfObj *fanobj;
static sfCharacter *fanchr;
static sgAnime *fananm;
static float peep_x;                            /* how far the view is turned around each axis: x and y for the door, ... */
static float peep_y;
static float peep_z = 0.0f;                     /* ... y and z for the hole in the wall. ORDER: written with a value */
static float demo050_alpha;                     /* 0 to 1: how much of the writing is to be seen */
static sgEMModel door_text_model;               /* the writing on the door */
static sgEMModel telephone;                     /* not used, see DemoEventInitRL060 */

DemoEventTable demo_event_rl045 = { 45, DemoEventInitRLWakeUpNight, DemoEventExecFan, DemoEventEndRL045, DemoEventDrawRL045 };
DemoEventTable demo_event_rl046 = { 46, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl047 = { 47, DemoEventInitRL00Fan2, DemoEventExecFan, DemoEventEndRL047, DemoEventDrawRL047 };
DemoEventTable demo_event_rl048 = { 48, DemoEventInitRL00Fan0, DemoEventExecFan, 0, 0 };
DemoEventTable demo_event_rl049 = { 49, DemoEventInitRL01Fan0, DemoEventExecFan, 0, 0 };
DemoEventTable demo_event_rl050 = { 50, DemoEventInitRL050, DemoEventExecRL050, 0, DemoEventDrawRL050 };
DemoEventTable demo_event_rl054 = { 54, DemoEventInitRLWakeUpDaytime, DemoEventExecFan, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl055 = { 55, DemoEventInitRL00Fan0, DemoEventExecFan, 0, 0 };
DemoEventTable demo_event_rl057 = { 57, DemoEventInitRLWakeUpDaytime, DemoEventExecFan, DemoEventEndRL045, DemoEventDrawRL045 };
DemoEventTable demo_event_rl079 = { 79, DemoEventInitRLWakeUpDaytime, DemoEventExecFan, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl058 = { 58, DemoEventInitDoorPeepEndless, DemoEventExecRL058, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl059 = { 59, DemoEventInitDoorPeepEndless, DemoEventExecRL059, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl062 = { 62, DemoEventInitRLWakeUpNight, DemoEventExecFan, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl063 = { 63, demo_event_rl063_init, demo_event_rl063_exec, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl064 = { 64, DemoEventInitDoorPeep, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl074 = { 74, demo_event_rl074_init, DemoEventExecFan, 0, 0 };
DemoEventTable demo_event_rl087 = { 87, DemoEventInitRLWakeUpEvening, DemoEventExecFan, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl101 = { 101, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl102 = { 102, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl103 = { 103, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl104 = { 104, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl105 = { 105, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl106 = { 106, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl107 = { 107, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl108 = { 108, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl109 = { 109, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl110 = { 110, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl111 = { 111, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl112 = { 112, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl113 = { 113, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl114 = { 114, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl115 = { 115, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl116 = { 116, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl117 = { 117, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl118 = { 118, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl119 = { 119, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl120 = { 120, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl121 = { 121, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl122 = { 122, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl123 = { 123, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl124 = { 124, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl125 = { 125, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl126 = { 126, DemoEventInitRoomPeepEndless, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl127 = { 127, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl128 = { 128, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl129 = { 129, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl130 = { 130, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl140 = { 140, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl141 = { 141, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl142 = { 142, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl143 = { 143, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl144 = { 144, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl145 = { 145, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl146 = { 146, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl147 = { 147, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl148 = { 148, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl149 = { 149, DemoEventInitRoomPeep, DemoEventExecRoomPeep, 0, DemoEventDrawRoomPeep };
DemoEventTable demo_event_rl056 = { 56, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl061 = { 61, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl075 = { 75, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl131 = { 131, DemoEventInitDoorPeep, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl132 = { 132, DemoEventInitDoorPeep, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl133 = { 133, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl134 = { 134, DemoEventInitDoorPeep, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl135 = { 135, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl136 = { 136, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl137 = { 137, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl138 = { 138, DemoEventInitDoorPeepEndless, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl139 = { 139, DemoEventInitDoorPeep, DemoEventExecDoorPeep, 0, DemoEventDrawDoorPeep };
DemoEventTable demo_event_rl150 = { 150, DemoEventInitRL150, DemoEventExecFan, DemoEventEndRLWakeUp, DemoEventDrawRLWakeUp };
DemoEventTable demo_event_rl066 = { 66, DemoEventInitRL066, 0, 0, 0 };
DemoEventTable demo_event_rl060 = { 60, DemoEventInitRL060, 0, 0, 0 };

/* ---------------------------------------------------------------- the fan. kind: GAME_3LDK_TIME_... */

/* in the living room; it is never asked for the evening */
static void DemoOkimonoRL00FanSet(int kind)
{
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };

    switch (kind) {
    case GAME_3LDK_TIME_DAYTIME:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL00, 5), ARC(FILE_EVENT_RL00, 6), 0, sg_vector_zero, rot);
        break;
    case GAME_3LDK_TIME_EVENING:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL00, 7), ARC(FILE_EVENT_RL00, 8), 0, sg_vector_zero, rot);
        break;
    case GAME_3LDK_TIME_NIGHT:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL00_CMN, 17), ARC(FILE_EVENT_RL00_CMN, 18), 0, sg_vector_zero, rot);
        break;
    }
    fanchr = DemoEventGetOkimonoChara(fanobj);
    fananm = sfCharacterAnime(fanchr);
    sgAnimeSetPlayData(fananm, sfFileArcGetAddress(ARC(FILE_EVENT_RL00_CMN, 19)));
}

/* in the bedroom */
static void DemoOkimonoRL01FanSet(int kind)
{
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };

    switch (kind) {
    case GAME_3LDK_TIME_DAYTIME:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL01, 2), ARC(FILE_EVENT_RL01, 3), 0, sg_vector_zero, rot);
        break;
    case GAME_3LDK_TIME_EVENING:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL01, 4), ARC(FILE_EVENT_RL01, 5), 0, sg_vector_zero, rot);
        break;
    case GAME_3LDK_TIME_NIGHT:
        fanobj = DemoEventSetOkimono(ARC(FILE_EVENT_RL01_CMN, 0), ARC(FILE_EVENT_RL01_CMN, 1), 0, sg_vector_zero, rot);
        break;
    }
    fanchr = DemoEventGetOkimonoChara(fanobj);
    fananm = sfCharacterAnime(fanchr);
    sgAnimeSetPlayData(fananm, sfFileArcGetAddress(ARC(FILE_EVENT_RL01_CMN, 2)));
}

static void DemoOkimonoFanAnm(void) { sgAnimeProcess(fananm); }

// PC 0x005086a0
static void DemoEventInitRL00Fan0(sfObj *obj) { DemoOkimonoRL00FanSet(GAME_3LDK_TIME_DAYTIME); }
// PC 0x00508720
static void DemoEventInitRL00Fan2(sfObj *obj) { DemoOkimonoRL00FanSet(GAME_3LDK_TIME_NIGHT); }
// PC 0x005087a0
static void DemoEventInitRL01Fan0(sfObj *obj) { DemoOkimonoRL01FanSet(GAME_3LDK_TIME_DAYTIME); }
// PC 0x00508820
static void DemoEventInitRL01Fan1(sfObj *obj) { DemoOkimonoRL01FanSet(GAME_3LDK_TIME_EVENING); }
// PC 0x005088a0
static void DemoEventInitRL01Fan2(sfObj *obj) { DemoOkimonoRL01FanSet(GAME_3LDK_TIME_NIGHT); }

// PC 0x00508920
static void DemoEventExecFan(sfObj *obj) { DemoOkimonoFanAnm(); }

// PC 0x00509560
static void DemoEventInitRLWakeUpDaytime(sfObj *obj)
{
    DemoEventInitRLWakeUp();
    DemoEventInitRL01Fan0(obj);
}

// PC 0x00509570
static void DemoEventInitRLWakeUpEvening(sfObj *obj)
{
    DemoEventInitRLWakeUp();
    DemoEventInitRL01Fan1(obj);
}

// PC 0x00509580
static void DemoEventInitRLWakeUpNight(sfObj *obj)
{
    DemoEventInitRLWakeUp();
    DemoEventInitRL01Fan2(obj);
}

/* ---------------------------------------------------------------- the peepholes

   The player can look round a little with the right stick or the mouse: that turns the view, and in every frame it goes back to the middle by a
   tenth. The two ..._get_camera_vwm are called by the event files, also when no demo plays. */

/* Puts the camera at the peephole of the front door into vwm, and turns the view by what the player does in this frame. */
// PC 0x00508930
void peepdoor_get_camera_vwm(float vwm[4][4])
{
    float x;
    float y;
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 0.0f };

    sgMatrixFromEulerZYX(vwm, rot);
    x = GamePadGetAnalogRX(0) * 0.015f;
    y = GamePadGetAnalogRY(0) * 0.015f;
    if (mouseMovedX()) x = pcMouseToStick(mouseDX()) * 0.015f;
    if (mouseMovedY()) y = pcMouseToStick(mouseDY()) * 0.015f;

    peep_x = peep_x - y;
    peep_y = peep_y + x;
    peep_x = sgMathClampF(peep_x, -PEEP_MAX, PEEP_MAX);
    peep_y = sgMathClampF(peep_y, -PEEP_MAX, PEEP_MAX);
    if (sgMathAbsF(peep_x) < 0.0003f) peep_x = 0.0f;
    if (sgMathAbsF(peep_y) < 0.0003f) peep_y = 0.0f;
    sgMatrixRotX(vwm, vwm, peep_x);
    sgMatrixRotY(vwm, vwm, peep_y);
    peep_x *= 0.9f;
    peep_y *= 0.9f;
    {
        sgVec4 pos = { -44.2f, -300.0f, -254.2f, 1.0f };
        sgVectorCopy(vwm[3], pos);
    }
}

// PC 0x00508b80
static void DemoEventInitDoorPeep(sfObj *obj)
{
    DemoSetDontDrawBelt(1);
    GamePeepInit();
}

// PC 0x00508b90
static void DemoEventInitDoorPeepEndless(sfObj *obj)
{
    DemoSetEndless(1);
    DemoEventInitDoorPeep(obj);
}

// PC 0x00401000
static void DemoEventExecDoorPeep(sfObj *obj) {}

// PC 0x00508bb0
static void DemoEventDrawDoorPeep(sfObj *obj) { GamePeep(PEEP_DOOR); }

/* the same for the hole in the wall, which looks along the x axis: up and down is a turn around z here */
// PC 0x00508bc0
void peeproom_get_camera_vwm(float vwm[4][4])
{
    float y;
    float z;
    sgVec4 rot = { 0.0f, 1.5708f, 0.0f, 0.0f };

    sgMatrixFromEulerZYX(vwm, rot);
    y = GamePadGetAnalogRX(0) * 0.015f;
    z = GamePadGetAnalogRY(0) * 0.0075f;
    if (mouseMovedX()) y = pcMouseToStick(mouseDX()) * 0.015f;
    if (mouseMovedY()) z = pcMouseToStick(mouseDY()) * 0.0075f;

    peep_z = peep_z + z;
    peep_y = peep_y + y;
    peep_y = sgMathClampF(peep_y, -PEEP_MAX, PEEP_MAX);
    peep_z = sgMathClampF(peep_z, -PEEP_Z_MAX, PEEP_Z_MAX);
    if (sgMathAbsF(peep_y) < 0.0003f) peep_y = 0.0f;
    if (sgMathAbsF(peep_z) < 0.0003f) peep_z = 0.0f;
    sgMatrixRotZ(vwm, vwm, peep_z);
    sgMatrixRotY(vwm, vwm, peep_y);
    peep_y *= 0.9f;
    peep_z *= 0.9f;
    {
        sgVec4 pos = { -367.7f, -161.9f, -196.2f, 1.0f };
        sgVectorCopy(vwm[3], pos);
    }
}

// PC 0x00508e10
static void DemoEventInitRoomPeep(sfObj *obj) { DemoSetDontDrawBelt(1); }

// PC 0x00508e20
static void DemoEventInitRoomPeepEndless(sfObj *obj)
{
    DemoSetEndless(1);
    DemoEventInitRoomPeep(obj);
}

// PC 0x00401000
static void DemoEventExecRoomPeep(sfObj *obj) {}

// PC 0x00508e40
static void DemoEventDrawRoomPeep(sfObj *obj) { GamePeep(PEEP_WALL); }

/* ---------------------------------------------------------------- Henry wakes up

   The picture is blurred and grows clear in ten seconds. The letterbox bars fade away during the last 32 frames, because the game goes on without a
   cut. */

static void DemoEventInitRLWakeUp(void) { GameFilterNoiseInit(); }

// PC 0x00508e50
static void DemoEventEndRLWakeUp(sfObj *obj)
{
    GameGuiInitBelt();
    GameFilterNoiseInit();
}

// PC 0x00508e60
static void DemoEventDrawRLWakeUp(sfObj *obj)
{
    int demo_flame;
    unsigned int col;
    int length;
    int alpha;

    demo_flame = (int)DemoGetCurrentTime();
    col = 0x80000000;
    length = (int)DemoGetDemoLength();
    if (DemoEventDuringTime(0, 300)) {
        sceGsSyncPath(0, 0);
        sfFilterBlurBL(5, (int)(100.0f * (300 - demo_flame) / 300.0f));
        sceGsSyncPath(0, 0);
        sfFilterBlur((int)(128.0f * (300 - demo_flame) / 300.0f));
        sceGsSyncPath(0, 0);
    }
    GameGuiInitBelt();
    GameGuiBeltDispOn();
    if (DemoEventDuringTime(length - 32, length)) {
        alpha = (int)(4.0f * (length - DemoGetCurrentTime()));
        col = alpha << 24;
    }
    GameGuiSetTopBeltColor(col);
    GameGuiSetBtmBeltColor(col);
}

// PC 0x00508e50
static void DemoEventEndRL045(sfObj *obj) { DemoEventEndRLWakeUp(obj); }
// PC 0x00508f50
static void DemoEventDrawRL045(sfObj *obj) { DemoEventDrawRLWakeUp(obj); }

/* ---------------------------------------------------------------- single demos */

// PC 0x00507350
static void DemoEventEndRL047(sfObj *obj) { GameFilterNoiseInit(); }

/* 47, the end of the prologue: from frame 200 on the picture is blurred, more and more for 50 frames; over the last 1700 frames grain, flashes and hard
   edges grow. */
// PC 0x00508f60
static void DemoEventDrawRL047(sfObj *obj)
{
    int demo_length;
    int demo_frame;
    int noise_pow;

    demo_length = (int)DemoGetDemoLength();
    demo_frame = (int)DemoGetCurrentTime();
    if (DemoEventDuringTime(200, demo_length)) {
        int blur = demo_frame - 200;
        if (blur > 50) blur = 50;
        sgDmaDrawPathWait();
        sfFilterBlurBL(16, blur);
        sgDmaDrawPathWait();
    }
    if (DemoEventJustTime(demo_length - 1700)) GameFilterNoiseInit();
    if (demo_frame + 1700 >= demo_length) {
        noise_pow = (int)(128.0f * (demo_frame + 1700 - demo_length) / 1700.0f);
        if (!noise_pow) noise_pow = 1;
        GameFilterNoiseSetTarget(noise_pow, noise_pow, noise_pow, 0, noise_pow);
    }
}

/* 50: writing appears on the inside of the front door, between the frames 1000 and 1100 */
// PC 0x00509010
static void DemoEventInitRL050(sfObj *obj)
{
    sgVec4 unused = { 0.0f, 0.0f, 0.0f, 0.0f };         /* MATCH: a vector that nothing uses */

    sgEMModelConstruct(&door_text_model);
    sgEMModelSetModelData(&door_text_model, sfFileArcGetAddress(ARC(FILE_RL00A_TEXT, 0)));
    sgEMModelSetTexture(&door_text_model, sfFileArcGetAddress(ARC(FILE_RL00A_TEXT, 1)));
    demo050_alpha = 0.0f;
    DemoEventInitRL00Fan0(obj);
}

// PC 0x00509070
static void DemoEventExecRL050(sfObj *obj)
{
    float time;

    if (DemoEventDuringTime(1000, 1100)) {
        time = DemoGetCurrentTime() - 1000.0f;
        demo050_alpha = time / 100.0f;
    }
    DemoEventExecFan(obj);
}

// PC 0x005090b0
static void DemoEventDrawRL050(sfObj *obj)
{
    static int a;
    float col[4];                               /* PC only: the pixel shader gets the transparency from it */

    a = (int)(128.0f * demo050_alpha);
    sgDmaDrawPathWait();
    col[0] = col[1] = col[2] = 1.0f;
    col[3] = a / 128.0f;
    shaderSetPixel(PIXEL_SHADER_FADE);
    IDirect3DDevice8_SetPixelShaderConstant(d3d_device, 0, col, 1);
    sgEMRenderStateSetGS_ALPHA((unsigned __int64)a << 32 | ALPHA_MIX_FIX);
    sgEMRenderStateSetGS_TEST(TEST_NEAR_ALPHA);
    sgEMRenderDraw(&door_text_model);
    sgEMRenderStateResetGS_ALPHA();
    sgEMRenderStateResetGS_TEST();
    shaderSetPixel(PIXEL_SHADER_NONE);
    sgDmaDrawPathWait();
}

/* 58 and 59: someone knocks at the door while Henry looks through its peephole. At each of these frames the picture grows or shrinks, and a frame later
   it jumps up or down; it comes to rest by itself (GamePeep). */
// PC 0x00509160
static void DemoEventExecRL058(sfObj *obj)
{
    short knock_time[27] = {
        68, 72, 82, 90, 95, 122, 127, 137, 147, 168, 178, 187, 202, 208, 218, 248, 259, 451, 461, 471, 479, 519, 528, 555, 599, 1347, 0
    };
    sgVec4 unused = { 0.0f, 0.0f, 0.0f, 0.0f };         /* as in DemoEventInitRL050 */
    int i;

    DemoEventExecDoorPeep(obj);
    for (i = 0; knock_time[i]; i++) {
        if (DemoEventJustTime(knock_time[i])) {
            if (sgMathRandI() % 2) GamePeepShakeBig();
            else GamePeepShakeSmall();
        }
        if (DemoEventJustTime(knock_time[i] + 1)) {
            if (sgMathRandI() % 2) GamePeepShakeUp();
            else GamePeepShakeDown();
        }
    }
}

/* the same with other times */
// PC 0x005092e0
static void DemoEventExecRL059(sfObj *obj)
{
    short knock_time[35] = {
        348, 353, 360, 370, 380, 410, 414, 423, 434, 454, 464, 475, 488, 494, 504, 535, 548, 817, 823, 830, 840, 850, 877, 884, 894, 904,
        1677, 1518, 1528, 1542, 1548, 1558, 1588, 1598, 0
    };
    sgVec4 unused = { 0.0f, 0.0f, 0.0f, 0.0f };         /* as in DemoEventInitRL050 */
    int i;

    DemoEventExecDoorPeep(obj);
    for (i = 0; knock_time[i]; i++) {
        if (DemoEventJustTime(knock_time[i])) {
            if (sgMathRandI() % 2) GamePeepShakeBig();
            else GamePeepShakeSmall();
        }
        if (DemoEventJustTime(knock_time[i] + 1)) {
            if (sgMathRandI() % 2) GamePeepShakeUp();
            else GamePeepShakeDown();
        }
    }
}

// PC 0x00509580
static void demo_event_rl063_init(sfObj *obj) { DemoEventInitRLWakeUpNight(obj); }
// PC 0x00508920
static void demo_event_rl063_exec(sfObj *obj) { DemoEventExecFan(obj); }

/* 74: he wakes up after the prologue. Loads his model if it is not there yet. */
// PC 0x005094a0
static void demo_event_rl074_init(sfObj *obj)
{
    if (!sfFileArcGetAddress(DEMO_FILE_HENRY)) {
        sfFileLoad(DEMO_FILE_HENRY);
        sfFileWait(0);
    }
    DemoEventInitRL01Fan0(obj);
}

/* 150: he wakes up when no other of these demos is due */
// PC 0x005094d0
static void DemoEventInitRL150(sfObj *obj)
{
    DemoEventInitRLWakeUp();
    switch (GameGet3LDKTime()) {
    case GAME_3LDK_TIME_DAYTIME:
        DemoEventInitRL01Fan0(obj);
        break;
    case GAME_3LDK_TIME_EVENING:
        DemoEventInitRL01Fan1(obj);
        break;
    case GAME_3LDK_TIME_NIGHT:
        DemoEventInitRL01Fan2(obj);
        break;
    }
}

/* 66 and 60 play in the room behind the wall of the living room (RL04) */
// PC 0x00509500
static void DemoEventInitRL066(sfObj *obj)
{
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 1.0f };

    DemoEventSetOkimono(ARC(FILE_EVENT_RL04_L, 0), ARC(FILE_EVENT_RL04_L, 1), 0, sg_vector_zero, rot);
    DemoSetLightEffectPow(0);
}

/* STAND-IN: empty in the program; the `if (0)` is a guess (docs/stand-ins.md) */
// PC 0x00401000
static void DemoEventInitRL060(sfObj *obj)
{
    if (0) sgEMModelConstruct(&telephone);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
