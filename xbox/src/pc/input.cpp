/* pc/input.cpp: the Xbox's gamepads.

   One object, Pad, made at the first call, holds the four sockets. pcPadUpdate, once a frame from sfPadRead, opens gamepads that were plugged in,
   closes those that were pulled out, reads all four and sends the rumble. The game asks through the pcPad... functions below (sf_pad2.c), each with
   the socket's number.
   A button is "down" for the game when it is one of the digital ones, or an analog one pressed harder than ANALOG_MIN; the sticks count from
   STICK_MIN on. The socket whose gamepad was used last is the one that rumbles (active). A socket whose gamepad was used and then pulled out
   brings up the wait screen (wait_screen.c), which is why waitScreenNeeded is here.

   XBOX: all of this file is the Xbox's own. The PC's input.cpp, with mouse, keyboard, DirectInput and the player's choice of keys, is not in the
   Xbox program: of the PC's functions only the pcPad... named below have a twin here, with other parameters. The Xbox's file also stands
   elsewhere: before wait_screen.c, where the PC's stands behind it. The map (work/xbox/map.tsv) had put seven of the PC's functions at 0x156b0 to
   0x161e0; those places belong to the class for saved games (their callers are McSaveMain, FreeCheck and CheckMemoryCardExist), and two tiny ones
   had even matched there by chance.
   Names: the class's and its members' are ours. */
// FLAGS /GX
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_input.h"

#define STICK_MIN  0x1eb8               /* of 32767: a stick counts from here on */
#define ANALOG_MIN 0x20                 /* of 255: an analog button counts as down above this */

/* Pad::rumble_state */
#define RUMBLE_OFF  (-1)
#define RUMBLE_STOP 0                   /* the motors are still to be told to stop */
#define RUMBLE_ON   1

class Pad {
public:
    HANDLE handle[4];                   /* 000  the gamepad in each socket, 0: none */
    DWORD connected;                    /* 010  a bit for each socket with a gamepad */
    DWORD inserted;                     /* 014  what changed since the frame before */
    DWORD removed;                      /* 018 */
    u8 changed;                         /* 01c  1: something did */
    u8 keep_analog;                     /* 01d  never set. 1: the strength of each analog button is kept in `analog` */
    u8 analog[4][8];                    /* 01e */
    DWORD now[4];                       /* 040  the buttons that are down: bits 0 to 7 the digital ones, 8 to 15 the analog ones */
    DWORD before[4];                    /* 050  a frame earlier */
    DWORD trigger[4];                   /* 060  went down in this frame */
    short stick[4][4];                  /* 070  left x, left y, right x, right y; 0 near the middle */
    DWORD repeat[4];                    /* 090  went down, or are held and their time has come again */
    struct Rapid {
        u16 bits;                       /* the buttons of this group */
        u8 interval;                    /* frames between two repeats */
        u8 delay;                       /* frames before the first one; 0: the interval */
        u8 count[4];                    /* frames left, for each socket */
    } rapid[3];                         /* 0a0  pcPadSetRapid sets them */
    XbPadFeedback feedback[4];        /* 0b8  what was sent to the motors last */
    float motor_left[4];                /* 1d0  0 to 1 */
    float motor_right[4];               /* 1e0 */
    int rumble_state[4];                /* 1f0  RUMBLE_... */
    int active;                         /* 200  the socket that was used last, -1: none */
    XbPadCaps caps[4];        /* 204  asked for when a gamepad is opened, never read */
    short used[4];                      /* 268  1: this socket's gamepad was used */

    Pad();
    static Pad *get();
    void clearPort(int port);
    int open(DWORD inserted, DWORD removed);
    void updateRumble();
    int setRumble(int unused, float left, float right, int unused2);
    int isMissing(int *port);
    void forgetMissing();
    int updateRepeat(int port);
    int read(int port, XbPadState *state);
    int readAll();
    int update();
};

static Pad *pad_instance = 0;           /* 331138 */

/* A stick's value, or 0 while the stick is nearer to its middle than STICK_MIN. The name is ours. */
static inline short stickValue(short v)
{
    if (v < STICK_MIN && v > -STICK_MIN) return 0;
    return v;
}

/* Forgets everything about a socket and closes its gamepad. */
// XBOX 0x00014710
void Pad::clearPort(int port)
{
    int i;

    if (active == port) active = -1;
    if (handle[port]) {
        XInputClose(handle[port]);
        handle[port] = 0;
    }
    now[port] = 0;
    before[port] = 0;
    trigger[port] = 0;
    repeat[port] = 0;
    for (i = 0; i < 4; i++) stick[port][i] = 0;
    for (i = 0; i < 8; i++) analog[port][i] = 0;
    memset(&feedback[port], 0, sizeof feedback[port]);
    motor_left[port] = 0.0f;
    motor_right[port] = 0.0f;
    rumble_state[port] = RUMBLE_OFF;
    memset(&caps[port], 0, sizeof caps[port]);
}

/* Closes the gamepads of the sockets in `removed` and opens those in `inserted` (a bit each). Returns 1 if a gamepad was opened and asking for
   its capabilities then failed (XInputGetCapabilities gave something other than 0), else 0. Neither caller, pcPadInit and update, looks at the
   result. */
// XBOX 0x000147c0
int Pad::open(DWORD inserted, DWORD removed)
{
    int result = 0;
    int i;

    for (i = 0; i < 4; i++) {
        if ((removed & (1 << i)) && handle[i]) {
            XInputClose(handle[i]);
            handle[i] = 0;
            clearPort(i);
        }
        if (inserted & (1 << i)) {
            handle[i] = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, 0, NULL);
            if (handle[i] && XInputGetCapabilities(handle[i], &caps[i])) result = 1;
        }
    }
    return result;
}

/* Sends the motors' strength to every gamepad that rumbles, and switches off those that are to stop. Nothing is sent while the last message to a
   gamepad is still on its way. */
// XBOX 0x00014850
void Pad::updateRumble()
{
    int i;

    for (i = 0; i < 4; i++) {
        if (handle[i]) {
            if (rumble_state[i] == RUMBLE_STOP) {
                motor_left[i] = 0.0f;
                motor_right[i] = 0.0f;
                if (feedback[i].status != ERROR_IO_PENDING) {
                    feedback[i].left_motor = 0;
                    feedback[i].right_motor = 0;
                    XInputSetState(handle[i], &feedback[i]);
                    rumble_state[i] = RUMBLE_OFF;
                }
            } else if (rumble_state[i] == RUMBLE_ON) {
                if (feedback[i].status != ERROR_IO_PENDING) {
                    feedback[i].left_motor = (WORD)(motor_left[i] * 65535.0f);
                    feedback[i].right_motor = (WORD)(motor_right[i] * 65535.0f);
                    XInputSetState(handle[i], &feedback[i]);
                }
            }
        }
    }
}

/* Sets the strength of the two motors of the gamepad that was used last, 0 to 1 each; -1 or less leaves a motor as it is. Both 0 stops the
   rumble. Returns 0 if there is no such gamepad. The first and the last parameter are not used. */
// XBOX 0x00014900
int Pad::setRumble(int unused, float left, float right, int unused2)
{
    int port = active;
    int result = 0;

    if (port != -1 && handle[port]) {
        if (left > -1.0f) motor_left[port] = left;
        if (right > -1.0f) motor_right[port] = right;
        if (motor_left[port] < 0.0f) motor_left[port] = 0.0f;
        else if (motor_left[port] > 1.0f) motor_left[port] = 1.0f;
        if (motor_right[port] < 0.0f) motor_right[port] = 0.0f;
        else if (motor_right[port] > 1.0f) motor_right[port] = 1.0f;
        if (motor_left[port] > 0.0f || motor_right[port] > 0.0f) rumble_state[port] = RUMBLE_ON;
        else if (rumble_state[port] == RUMBLE_ON) rumble_state[port] = RUMBLE_STOP;
        result = 1;
    }
    return result;
}

/* Returns 1 if a gamepad that was used is no longer there, with its socket in *port, or if there is no gamepad at all, with -1. */
// XBOX 0x00014a00
int Pad::isMissing(int *port)
{
    int i;

    *port = 0;
    for (i = 0; i < 4; i++) {
        if (used[i] == 1 && !(connected & (1 << i))) {
            *port = i;
            return 1;
        }
    }
    if (connected == 0) {
        *port = -1;
        return 1;
    }
    return 0;
}

/* The sockets whose gamepad was used and is gone count as never used again. */
// XBOX 0x00014a70
void Pad::forgetMissing()
{
    int i;

    for (i = 0; i < 4; i++) {
        if (used[i] == 1 && !(connected & (1 << i))) used[i] = 0;
    }
}

/* Makes `repeat` for a socket from the three groups of pcPadSetRapid: a button of a group counts when it goes down, and again each time the
   group's count has run out while it is held. Always returns 0. */
// XBOX 0x00014ab0
int Pad::updateRepeat(int port)
{
    Rapid *r;
    int i;

    repeat[port] = 0;
    if (now[port] != 0) {
        for (i = 0, r = rapid; i < 3; i++, r++) {
            DWORD bits = r->bits;
            int delay = r->delay;
            int interval = r->interval;
            int count = r->count[port];
            if (now[port] & bits) {
                DWORD pressed = trigger[port] & bits;
                if (pressed) {
                    repeat[port] |= pressed;
                    if (delay) count = delay;
                    else count = interval;
                } else if (count) {
                    count--;
                } else {
                    repeat[port] |= now[port] & bits;
                    count = interval;
                }
                r->count[port] = count;
            }
        }
    }
    return 0;
}

// XBOX 0x00014c10
Pad::Pad()
{
    int i;

    connected = 0;
    inserted = 0;
    removed = 0;
    changed = 0;
    keep_analog = 0;
    memset(rapid, 0, sizeof rapid);
    active = -1;
    for (i = 0; i < 4; i++) {
        handle[i] = 0;
        clearPort(i);
        used[i] = 0;
    }
}

/* The one object; made at the first call. */
// XBOX 0x00014c80
Pad *Pad::get()
{
    if (!pad_instance) pad_instance = new Pad;
    return pad_instance;
}

/* Takes over what a gamepad reports: buttons, sticks, repeats. Any button or stick marks the socket as used and as the active one. Always
   returns 0. */
// XBOX 0x00014cb0
int Pad::read(int port, XbPadState *state)
{
    XbGamepad pad = state->pad;
    DWORD buttons = pad.buttons & 0xff;
    int i;

    for (i = 0; i < 8; i++) {
        if (keep_analog) analog[port][i] = pad.analog[i];
        if (pad.analog[i] > ANALOG_MIN) buttons |= 1 << (i + 8);
    }
    before[port] = now[port];
    now[port] = buttons;
    trigger[port] = ~before[port] & buttons;
    stick[port][0] = stickValue(pad.stick_lx);
    stick[port][1] = stickValue(pad.stick_ly);
    stick[port][2] = stickValue(pad.stick_rx);
    stick[port][3] = stickValue(pad.stick_ry);
    updateRepeat(port);
    if (now[port] || stick[port][0] || stick[port][1] || stick[port][2] || stick[port][3]) {
        used[port] = 1;
        active = port;
    }
    return 0;
}

extern "C" {

/* Called once, by sfPadInit: opens the gamepads that are plugged in at the start. */
// XBOX 0x00014ec0 PC 0x004073a0
void pcPadInit(void)
{
    Pad *pad = Pad::get();
    XbDeviceCount types[1] = { { XDEVICE_TYPE_GAMEPAD, 4 } };

    XInitDevices(1, types);
    pad->connected = XGetDevices(XDEVICE_TYPE_GAMEPAD);
    if (pad->connected) pad->open(pad->connected, 0);
}

/* the buttons of a socket that are down */
// XBOX 0x00014f10 PC 0x00407430
void pcPadGet(int port, u32 *buttons) { *buttons = Pad::get()->now[port]; }
/* those that went down in this frame */
// XBOX 0x00014f30 PC 0x00407440
void pcPadGetTrigger(int port, u32 *buttons) { *buttons = Pad::get()->trigger[port]; }
// XBOX 0x00014f50 PC 0x00407460
void pcPadGetRepeat(int port, u32 *buttons) { *buttons = Pad::get()->repeat[port]; }

/* See Pad::setRumble. Xbox only (name ours); sfPadActuatorRun, sfPadActuatorStop and sfPadActuatorStopAll call it. */
// XBOX 0x00014f70
int pcPadRumble(int unused, float left, float right, int unused2)
{
    Pad *pad = Pad::get();

    return pad->setRumble(unused, left, right, unused2);
}

// XBOX 0x00014fa0 PC 0x00407480
void pcPadGetStick(int port, short *lx, short *ly, short *rx, short *ry)
{
    Pad *pad = Pad::get();

    *lx = pad->stick[port][0];
    *ly = pad->stick[port][1];
    *rx = pad->stick[port][2];
    *ry = pad->stick[port][3];
}

/* Must the wait screen be shown (wait_screen.c)? See Pad::isMissing. On the PC it always answers 0, and stands in ps2_sys.c. */
// XBOX 0x00014fe0 PC 0x00401010
int waitScreenNeeded(int *what)
{
    Pad *pad = Pad::get();

    return pad->isMissing(what);
}

/* See Pad::forgetMissing. Xbox only (name ours). The wait screen calls it when it is allowed again and when the player has pressed the button.
   On the PC an empty function is called at these two places (pcEmpty in ps2_sys.c). */
// XBOX 0x00015000
void pcPadForgetMissing(void) { Pad::get()->forgetMissing(); }

/* group 0, 1, 2: which buttons repeat while they are held, how many frames lie between two repeats, and how many before the first */
// XBOX 0x00015010 PC 0x004073c0
void pcPadSetRapid(int group, u16 bits, u8 interval, u8 delay)
{
    Pad *pad = Pad::get();
    int i;

    pad->rapid[group].bits = bits;
    pad->rapid[group].interval = interval;
    pad->rapid[group].delay = delay;
    for (i = 0; i < 4; i++) pad->rapid[group].count[i] = 0;
}

}

/* Reads every gamepad that is open. Returns 1 if one could not be read. */
// XBOX 0x00015050
int Pad::readAll()
{
    XbPadState state;
    int failed = 0;
    int i;

    for (i = 0; i < 4; i++) {
        if (handle[i]) {
            if (XInputGetState(handle[i], &state)) failed = 1;
            else read(i, &state);
        }
    }
    return failed;
}

/* One frame: see the head of the file. Always returns 0. */
// XBOX 0x000150a0
int Pad::update()
{
    if (XGetDeviceChanges(XDEVICE_TYPE_GAMEPAD, &inserted, &removed) == 1) {
        changed = 1;
        open(inserted, removed);
        connected = (connected & ~removed) | inserted;
    } else {
        changed = 0;
    }
    readAll();
    updateRumble();
    return 0;
}

extern "C" {
/* once a frame, from sfPadRead */
// XBOX 0x00015110 PC 0x00407c00
int pcPadUpdate(void) { return Pad::get()->update(); }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
