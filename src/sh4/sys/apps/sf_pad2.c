/* sh4/sys/apps/sf_pad2.c: the controller. The PS2 version talks to Sony's pad library here (101 functions); the PC version asks its own
   input code (pcPad...) and keeps only the part the game calls. There is one controller, number 0. */
#include "sys_apps.h"
#include "sg_math.h"
#include "pc_d3d.h"             /* main_window */
#include "pc_input.h"
#include "ps2_sys.h"
#include <string.h>

typedef struct { unsigned short bit; unsigned char delay, interval; } sfPadRapid;

static sfPadStatus pad_status[4];
static unsigned int pad_sub_repeat = 0;         /* buttons of the PC's second word: SUB_... */
/* two of its bits, "MoveForward" and "MoveBackward" (bit_names in src/pc/input.cpp) */
#define SUB_FORWARD  4
#define SUB_BACKWARD 8

static __inline float ktClampFloat(float f, float min, float max)
{
    if (f > max) return max;
    if (f < min) return min;
    return f;
}

/* act_no: the motor, 1 the large, 2 the small one (VIB_MOTOR_... in game_pad.c) */
// PC 0x00553cb0
void sfPadActuatorRun(int port_no, int act_no, int level, float time)
{
    if (act_no == 1) pcPadRumbleStart(act_no);
    else if (act_no == 2) pcPadRumbleStart(act_no);
}

// PC 0x00553cd0
void sfPadActuatorStop(int port_no, int act_no)
{
    if (act_no == 1) pcPadRumbleStop(act_no);
    else if (act_no == 2) pcPadRumbleStop(act_no);
}

// PC 0x00553cf0
void sfPadActuatorStopAll(void)
{
    int i;
    for (i = 0; i < 4; i++) ktpoiPadSetActuater(i, 0, 0, 0);
    pcPadRumbleStop(1);
}

// PC 0x00553d20
static void PadAnalogGet(int pad_no)
{
    short lx, ly, rx, ry;
    int i, ix, iy;
    float power, degree, x, y;

    pcPadGetStick(&lx, &ly, &rx, &ry);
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
        power = sgMathClampF(power * (1.0f / 79.0f), 0.0f, 1.0f);
        if (i == 0) {
            x = lx ? (lx + 0.5f) * (1.0f / 32767.5f) : 0.0f;
            y = ly ? (ly + 0.5f) * (-1.0f / 32767.5f) : 0.0f;
            if (x * x + y * y > 1.0f) {
                x = x / sgMathSqrtF(x * x + y * y);
                y = y / sgMathSqrtF(x * x + y * y);         /* BUG (original): with the new x, so y is too large on a diagonal (docs/faults.md) */
            }
            pad_status[0].stick.lxf = x;
            pad_status[0].stick.lyf = y;
            pad_status[0].stick.degree_l = degree;
            pad_status[0].stick.power_l = power;
        } else {
            x = rx ? (rx + 0.5f) * (1.0f / 32767.5f) : 0.0f;
            y = ry ? (ry + 0.5f) * (-1.0f / 32767.5f) : 0.0f;
            if (x * x + y * y > 1.0f) {
                x = x / sgMathSqrtF(x * x + y * y);
                y = y / sgMathSqrtF(x * x + y * y);         /* the same mistake */
            }
            pad_status[0].stick.rxf = x;
            pad_status[0].stick.ryf = y;
            pad_status[0].stick.degree_r = degree;
            pad_status[0].stick.power_r = power;
        }
    }
}

/* a direction of the stick as direction buttons: eight sectors, the first begins at 0, which is to
   the right, and the next ones follow downwards (clockwise) */
// PC 0x00554100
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

// PC 0x005541a0
void sfPadInit(void)
{
    /* three on the PS2. In the PC program a fourth follows, the same as the first, and eight bytes of 0 */
    static sfPadRapid rapid[6] = { { 0x000f, 16, 4 }, { 0x00f0, 16, 4 }, { 0xf300, 32, 8 }, { 0x000f, 16, 4 } };
    int i;
    memset(pad_status, 0, sizeof(pad_status));
    pcPadInit(main_window);
    for (i = 0; i < 2; i++) pcPadSetRapid(i, rapid[i].bit, rapid[i].interval, rapid[i].delay);
    pcPadSetRapid(2, rapid[0].bit, rapid[0].interval, rapid[0].delay);
}

// PC 0x00554220
void sfPadQuit(void)
{
    ktpoiPadQuit();
    pcPadQuit();
}

// PC 0x00554390
void sfPadRead(void)
{
    unsigned int pad_dir_old;
    unsigned int pad_dir;

    pcPadUpdate();
    pad_status[0].work = pcPadGet();
    pad_status[0].trg = pcPadGetTrigger();
    pad_status[0].repeat = pcPadGetRepeat();
    pad_sub_repeat = pcPadGetSubRepeat();
    PadAnalogGet(0);
    pad_dir_old = sfPadGetForMenu(0);
    pad_dir = sfPadGet(0) & SF_PAD_CROSS;
    if (pad_dir == 0 && pad_status[0].stick.power_l > 0.5f) pad_dir = Analog2CrossKey(pad_status[0].stick.degree_l);
    pad_status[0].cross_dir = pad_dir;
    pad_status[0].cross_dir_trg = (pad_dir_old ^ pad_dir) & pad_dir;
    pad_status[0].cross_dir |= sfPadGet(0) & ~SF_PAD_CROSS;
    pad_status[0].cross_dir_trg |= sfPadGetTrigger(0) & ~SF_PAD_CROSS;
}

// PC 0x00554230
unsigned int sfPadGet(int no) { return no == 0 ? pad_status[0].work : 0; }
// PC 0x00554250
unsigned int sfPadGetTrigger(int no) { return no == 0 ? pad_status[0].trg : 0; }

/* in spite of its name: the buttons that just went down (Input::update). sfPadGetTrigger gives those just let go */
// PC 0x00554270
unsigned int sfPadGetRelease(int no)
{
    if (no) return 0;
    return pcPadGetRelease();
}

// PC 0x00554280
unsigned int sfPadGetRepeat(int no) { return no == 0 ? pad_status[0].repeat : 0; }
// PC 0x005542a0
unsigned int sfPadGetForMenu(int no) { return no == 0 ? pad_status[0].cross_dir : 0; }
// PC 0x005542c0
unsigned int sfPadGetTriggerForMenu(int no) { return no == 0 ? pad_status[0].cross_dir_trg : 0; }

// PC 0x005542e0
float sfPadGetAnalogLX(int no)
{
    if (no) return 0.0f;
    return pad_status[0].stick.lxf;
}

// PC 0x00554300
float sfPadGetAnalogLY(int no)
{
    if (no) return 0.0f;
    return pad_status[0].stick.lyf;
}

/* 1 or -1 when the key for going forward or that for going backward is pressed, and again while it is held: the map screen's next and last map */
// PC 0x00554320
int sfPadGetPageDir(int no)
{
    int rtv = 0;
    if (no) return rtv;
    if (pad_sub_repeat & SUB_FORWARD) rtv = 1;
    else if (pad_sub_repeat & SUB_BACKWARD) rtv = -1;
    return rtv;
}

// PC 0x00554350
float sfPadGetAnalogRX(int no)
{
    if (no) return 0.0f;
    return pad_status[0].stick.rxf;
}

// PC 0x00554370
float sfPadGetAnalogRY(int no)
{
    if (no) return 0.0f;
    return pad_status[0].stick.ryf;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
