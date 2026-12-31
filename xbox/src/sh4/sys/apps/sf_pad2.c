/* sh4/sys/apps/sf_pad2.c: the controllers. The PS2 version talks to Sony's pad library here (101 functions); the Xbox version asks its own
   input code (pc/input.cpp, declared in pc_input.h) and keeps only the part the game calls.

   XBOX: there are four controllers, and all four count as one: the game asks for controller 0 and gets the buttons of all of them together.
   Of a stick it gets, for each axis by itself, the number of the first controller on which that axis is off the middle; so x and y can
   come from two controllers. The PC version has one controller and takes keyboard and mouse into it. */
#include "sys_apps.h"
#include "sg_math.h"
#include "ps2_sys.h"
#include "pc_input.h"
#include <string.h>

#define PAD_MAX 4

typedef struct { unsigned short bit; unsigned char delay, interval; } sfPadRapid;

static sfPadStatus pad_status[PAD_MAX];

static __inline float ktClampFloat(float f, float min, float max)
{
    if (f > max) return max;
    if (f < min) return min;
    return f;
}

/* level: 0 to 255, the strength of motor act_no (1 the large, 2 the small: VIB_MOTOR_... in game_pad.c). XBOX: the PC starts one fixed
   vibration whatever the level. port_no and the time (seconds, worked out here as frames, at most 255) are handed on, but the input code reads
   neither: it acts on the gamepad that was used last (Pad::setRumble in input.cpp). */
// XBOX 0x00151a40 PC 0x00553cb0
void sfPadActuatorRun(int port_no, int act_no, int level, float time)
{
    int vib_time = time * 30.0f;
    float power;

    if (vib_time > 255) vib_time = 255;
    power = level * (1.0f / 255.0f);
    if (power > 1.0f) power = 1.0f;
    if (act_no == 1) pcPadRumble(port_no, -1.0f, power, vib_time);
    else if (act_no == 2) pcPadRumble(port_no, power, -1.0f, vib_time);
}

// XBOX 0x00151ad0 PC 0x00553cd0
void sfPadActuatorStop(int port_no, int act_no)
{
    if (act_no == 1) pcPadRumble(port_no, -1.0f, 0.0f, 0);
    else if (act_no == 2) pcPadRumble(port_no, 0.0f, -1.0f, 0);
}

// XBOX 0x00151b10 PC 0x00553cf0
void sfPadActuatorStopAll(void)
{
    int i;
    for (i = 0; i < PAD_MAX; i++) pcPadRumble(i, 0.0f, 0.0f, 0);
}

/* Works out the two sticks of one controller: direction, how far it is pushed (the first 48 of 127 steps count as 0), and from these x and y.
   XBOX: x and y are made from direction and strength; the PC takes them from the stick's own numbers. */
// XBOX 0x00151b30 PC 0x00553d20
static void PadAnalogGet(int pad_no)
{
    short lx, ly, rx, ry;
    int i, ix, iy;
    float power, degree, x, y;

    pcPadGetStick(pad_no, &lx, &ly, &rx, &ry);
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            ix = lx / 256;
            iy = -(ly / 256);
        } else {
            ix = rx / 256;
            iy = -(ry / 256);
        }
        degree = sgMathAtan2F(iy, ix);
        if (degree < 0.0f) degree += PI2;
        degree = ktClampFloat(degree, 0.0f, PI2);
        power = sgMathSqrtF(iy * iy + ix * ix);
        power -= 48.0f;
        if (power < 0.0f) power = 0.0f;
        else if (power > 79.0f) power = 79.0f;
        power *= 1.0f / 79.0f;
        if (power < 0.0f) power = 0.0f;
        else if (power > 1.0f) power = 1.0f;
        if (i == 0) {
            x = sgMathCosF(degree);
            y = sgMathSinF(degree);
            pad_status[pad_no].stick.lxf = x * power;
            pad_status[pad_no].stick.lyf = y * power;
            pad_status[pad_no].stick.degree_l = degree;
            pad_status[pad_no].stick.power_l = power;
        } else {
            x = sgMathCosF(degree);
            y = sgMathSinF(degree);
            pad_status[pad_no].stick.rxf = x * power;
            pad_status[pad_no].stick.ryf = y * power;
            pad_status[pad_no].stick.degree_r = degree;
            pad_status[pad_no].stick.power_r = power;
        }
    }
}

/* a direction of the stick as direction buttons: eight sectors, the first begins at 0, which is to
   the right, and the next ones follow downwards (clockwise) */
// XBOX 0x00151d30 PC 0x00554100
static unsigned int Analog2CrossKey(float degree)
{
    unsigned int pad_stat = 0;
    int di = degree * (8.0f / PI2);

    if (di < 0) di = 0;
    else if (di > 7) di = 7;
    switch (di) {
    case 0: pad_stat = SF_PAD_RIGHT; break;
    case 1: pad_stat = SF_PAD_DOWN | SF_PAD_RIGHT; break;
    case 2: pad_stat = SF_PAD_DOWN; break;
    case 3: pad_stat = SF_PAD_DOWN | SF_PAD_LEFT; break;
    case 4: pad_stat = SF_PAD_LEFT; break;
    case 5: pad_stat = SF_PAD_UP | SF_PAD_LEFT; break;
    case 6: pad_stat = SF_PAD_UP; break;
    case 7: pad_stat = SF_PAD_UP | SF_PAD_RIGHT; break;
    }
    return pad_stat;
}

// XBOX 0x00151db0 PC 0x005541a0
void sfPadInit(void)
{
    /* XBOX: three, as on the PS2; the third is not handed over */
    static sfPadRapid rapid[3] = { { 0x000f, 16, 2 }, { 0x0f00, 16, 2 }, { 0xf0c0, 32, 4 } };
    int i;

    memset(pad_status, 0, sizeof(pad_status));
    pcPadInit();
    for (i = 0; i < 2; i++) pcPadSetRapid(i, rapid[i].bit, rapid[i].interval, rapid[i].delay);
}

/* XBOX: sfPadQuit (PC 0x00554220) is not in the Xbox program: every function of this file's range (0x151a40 to 0x152140) is another one,
   and nothing shuts the input code down. */

// XBOX 0x001520a0 PC 0x00554390
void sfPadRead(void)
{
    int pad_no;
    unsigned int pad_dir_old;
    unsigned int pad_dir;

    pcPadUpdate();
    for (pad_no = 0; pad_no < PAD_MAX; pad_no++) {
        pcPadGet(pad_no, &pad_status[pad_no].work);
        pcPadGetTrigger(pad_no, &pad_status[pad_no].trg);
        pcPadGetRepeat(pad_no, &pad_status[pad_no].repeat);
        PadAnalogGet(pad_no);
    }
    for (pad_no = 0; pad_no < PAD_MAX; pad_no++) {
        pad_dir_old = pad_status[pad_no].cross_dir;
        pad_dir = pad_status[pad_no].work & SF_PAD_CROSS;
        /* MATCH: the store in the first line, which the line behind the `else` overwrites. Certain: the program has both stores (0x1520fc, 0x152128).
           Without the first, as `if (!pad_dir && ...)` or with an empty branch, the function is shorter than the program's. */
        if (pad_dir) pad_status[pad_no].cross_dir = pad_dir;
        else if (pad_status[pad_no].stick.power_l > 0.5f) pad_dir = Analog2CrossKey(pad_status[pad_no].stick.degree_l);
        pad_status[pad_no].cross_dir = pad_dir;
        pad_status[pad_no].cross_dir_trg = (pad_dir_old ^ pad_dir) & pad_dir;
        pad_status[pad_no].cross_dir |= pad_status[pad_no].work & ~SF_PAD_CROSS;
        pad_status[pad_no].cross_dir_trg |= pad_status[pad_no].trg & ~SF_PAD_CROSS;
    }
}

/* XBOX: each of these gives the four controllers together. */
// XBOX 0x00151e10 PC 0x00554230
unsigned int sfPadGet(int no)
{
    if (no == 0) return pad_status[3].work | pad_status[2].work | pad_status[1].work | pad_status[0].work;
    return 0;
}

// XBOX 0x00151e40 PC 0x00554250
unsigned int sfPadGetTrigger(int no)
{
    if (no == 0) return pad_status[3].trg | pad_status[2].trg | pad_status[1].trg | pad_status[0].trg;
    return 0;
}

/* XBOX: sfPadGetRelease (PC 0x00554270) is not in the Xbox program. The map had put it at 0x151e70, but that function reads the field repeat:
   it is sfPadGetRepeat. */

// XBOX 0x00151e70 PC 0x00554280
unsigned int sfPadGetRepeat(int no)
{
    if (no == 0) return pad_status[3].repeat | pad_status[2].repeat | pad_status[1].repeat | pad_status[0].repeat;
    return 0;
}

// XBOX 0x00151ea0 PC 0x005542a0
unsigned int sfPadGetForMenu(int no)
{
    if (no == 0) return pad_status[3].cross_dir | pad_status[2].cross_dir | pad_status[1].cross_dir | pad_status[0].cross_dir;
    return 0;
}

// XBOX 0x00151ed0 PC 0x005542c0
unsigned int sfPadGetTriggerForMenu(int no)
{
    if (no == 0) return pad_status[3].cross_dir_trg | pad_status[2].cross_dir_trg | pad_status[1].cross_dir_trg | pad_status[0].cross_dir_trg;
    return 0;
}

#define STICK_MOVED (1.0f / 65536.0f)

/* XBOX: this axis from the first controller on which it is off the middle. Each of the four functions looks for itself. */
// XBOX 0x00151f00 PC 0x005542e0
float sfPadGetAnalogLX(int no)
{
    int i;

    if (no == 0) {
        for (i = 0; i < PAD_MAX; i++) {
            if (sgMathAbsF(pad_status[i].stick.lxf) < STICK_MOVED) continue;
            return pad_status[i].stick.lxf;
        }
    }
    return 0.0f;
}

// XBOX 0x00151f60 PC 0x00554300
float sfPadGetAnalogLY(int no)
{
    int i;

    if (no == 0) {
        for (i = 0; i < PAD_MAX; i++) {
            if (sgMathAbsF(pad_status[i].stick.lyf) < STICK_MOVED) continue;
            return pad_status[i].stick.lyf;
        }
    }
    return 0.0f;
}

/* XBOX: sfPadGetPageDir (PC 0x00554320) is not in the Xbox program: it reads the PC's second word of keys, which the Xbox does not have. */

/* The right stick. Unlike the left one these two answer for another controller than 0 too. */
// XBOX 0x00151fc0 PC 0x00554350
float sfPadGetAnalogRX(int no)
{
    int i;
    float f = 0.0f;

    if (no == 0) {
        for (i = 0; i < PAD_MAX; i++) {
            if (sgMathAbsF(pad_status[i].stick.rxf) < STICK_MOVED) continue;
            return pad_status[i].stick.rxf;
        }
    } else {
        f = pad_status[no].stick.rxf;
    }
    return f;
}

// XBOX 0x00152030 PC 0x00554370
float sfPadGetAnalogRY(int no)
{
    int i;
    float f = 0.0f;

    if (no == 0) {
        for (i = 0; i < PAD_MAX; i++) {
            if (sgMathAbsF(pad_status[i].stick.ryf) < STICK_MOVED) continue;
            return pad_status[i].stick.ryf;
        }
    } else {
        f = pad_status[no].stick.ryf;
    }
    return f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
