/* pc/kt_libpad.c: the pad part of Konami's own library "kt" for the PS2: it opens a controller, reads it and runs its motors. The Xbox program
   contains it, as the PC's does, but nothing that runs leads to it (tools/xbox/reached.py): the gamepads are read by pc/input.cpp. Sony's pad
   functions, which it needs, do nothing here and give 0 (ps2_sys.c), so it would never get beyond opening.

   Each controller has a KtPad. In every frame Pad_Read calls one of three steps: step_open until the port is open, step_read as long as the same
   controller is wanted, then step_close. step_read asks for the controller's state. If it answers, pad_stab_sub first gives it the orders that
   are still open, one after the other: its mode, the places of the motors in what is sent, the pressure of the buttons. After that it reads it in
   every frame (pad_read) and moves the motors (pad_actu).

   ORDER: the functions stand in the order of the prototype's symbol table. */
#include "sh4.h"
#include "ps2_sys.h"
#include <string.h>

/* Sony's numbers for the state of a controller (scePadGetState) and of the last order given to it (scePadGetReqState) */
enum { SCE_PAD_DISCONN = 0, SCE_PAD_FINDPAD = 1, SCE_PAD_FINDCTP1 = 2, SCE_PAD_EXECCMD = 5, SCE_PAD_STABLE = 6, SCE_PAD_ERROR = 7, SCE_PAD_CLOSED = 99 };
enum { SCE_PAD_REQ_COMPLETE, SCE_PAD_REQ_FAILED, SCE_PAD_REQ_BUSY };

#define PAD_ACT_MAX 6                       /* KT_PAD_MAX_ACTUATER in the developers' source: motors, and the bytes that drive them */
#define PAD_RAPID_GRP 3                     /* KT_PAD_RAPID_GRP: groups of buttons that repeat */
#define PAD_N_PRESS 12                      /* KT_PAD_N_PRESS: buttons that tell how hard they are pressed */
#define ID_DIGITAL 4                        /* the kind of controller that has no sticks (KtPad.id) */
#define ID_ANALOG_PRESS 0x79                /* the DualShock 2 with the pressure on (KtPad.receive_id) */
#define ACT_NONE 0xff                       /* act_align.number: this motor is not there */
#define LOCK_FIRM 3                         /* KtPad.req_id_lock: the mode is asked for until the controller accepts the order */
#define INFO_MODE_IDS 4                     /* scePadInfoMode: the list of the controller's modes: the one at place `offs`; -1: how many */

/* KtPad.step, the steps of pad_stab_sub: an order is given in one and waited for in the next */
#define PAD_STEP_ASK        0               /* asks the controller what it is */
#define PAD_STEP_MODE       1               /* pad_SetMode */
#define PAD_STEP_MODE_WAIT  2
#define PAD_STEP_ALIGN      3               /* pad_ActAlign */
#define PAD_STEP_ALIGN_WAIT 4
#define PAD_STEP_PRESS      5               /* pad_PressMode */
#define PAD_STEP_PRESS_WAIT 6
#define PAD_STEP_READ       7               /* no order is left: reads it in every frame */

/* what pad_SetMode, pad_ActAlign and pad_PressMode return */
#define ORDER_FAILED  (-1)                  /* it is to be given again */
#define ORDER_NOTHING 0                     /* there is nothing to order, or it was given up */
#define ORDER_GIVEN   1

/* PadAdjust.kind; any other: the value stays as it comes */
#define ADJUST_CENTER 1                     /* a stick with a middle */
#define ADJUST_EDGE   2                     /* from one end to the other */

/* KtPad.req_press_mode; any other: no pressure */
#define PRESS_IF_ABLE 1                     /* on if the controller can */
#define PRESS_FORCE   2                     /* asked for until the controller takes the order, even if it says that it cannot */

/* KtPad.ctrl */
#define PAD_CLOSE       0x00002             /* it is to be closed */
#define PAD_ANALOG      0x00004             /* read the sticks */
#define PAD_ACT_ENABLE  0x00008             /* the motors may run */
#define PAD_REQ_ALIGN   0x00010             /* to do: tell the controller the order of the motors' bytes, */
#define PAD_REQ_MODE    0x00020             /* set its mode, */
#define PAD_REQ_PRESS   0x00040             /* turn the pressure on or off */
#define PAD_MYRULE      0x10000             /* the last reading failed, or it is a new controller: buttons held now do not count as just pressed */
#define PAD_HAS_ACT     0x20000             /* its motors take orders */
#define PAD_STABLE      0x40000             /* ready: it was read in this frame */
#define PAD_HAS_PRESS   0x80000             /* it can tell how hard buttons are pressed */

typedef struct { u8 func, subfunc, size, curr; } PadActInfo;    /* what a controller says of one of its motors; size: bytes that drive it */
typedef struct { u16 bit; u8 cnt, dly; } PadRapid;              /* cnt: frames left. dly: before the first repeat (& 0xf0), between two (& 0xf) */
typedef struct { u8 kind, min, max, center; } PadAdjust;        /* kind: ADJUST_... */
typedef struct {
    u16 joy;                                /* 00 buttons held, */
    u16 trg;                                /* 02 just pressed, */
    u16 rpd;                                /* 04 just pressed, and again and again while held */
    u32 ca;                                 /* 08 the four values of the sticks, corrected */
    u32 ch;                                 /* 0c as they come */
    u8 press[PAD_N_PRESS];                  /* 10 */
    PadActInfo info_act[PAD_ACT_MAX];       /* 1c */
    u8 info_mode[4];                        /* 34 its mode: id now, extended id, place in the list of its ids, the id at that place */
    PadRapid rpd_set[PAD_RAPID_GRP];        /* 38 */
    PadAdjust ch_adj[4];                    /* 44 */
    struct { u8 kind, timer, level; } act[PAD_ACT_MAX];                 /* 54 */
    u32 enable_id;                          /* 68 a bit for each kind of controller that may be used */
    int port, slot;                         /* 6c -1: closed */
    int req_port, req_slot;                 /* 74 the one wanted */
    int req_id;                             /* 7c the mode wanted, 0: any */
    int req_id_lock;                        /* 80 handed on to Sony's scePadSetMainMode; see LOCK_FIRM */
    int req_id_error;                       /* 84 how often that failed */
    int step;                               /* 88 PAD_STEP_... */
    int stat;                               /* 8c SCE_PAD_... as last asked; -1 when the main step changes */
    int main_step;                          /* 90 the place in Pad_Read's table */
    int id;                                 /* 94 its kind, the upper half of the id it sends; 0: the last reading failed */
    int error;                              /* 98 readings that failed, one after the other */
    int req_press_mode;                     /* 9c pressure of the buttons: PRESS_... */
    int wait_timer;                         /* a0 frames that the last order has been waited for; nothing reads it */
    struct { u8 number, offset; } act_align[PAD_ACT_MAX];               /* a4 which of its motors (or ACT_NONE) and which byte */
    u32 ctrl;                               /* b0 PAD_... */
    u32 actuate_data[2];                    /* b4 what the motors were told last */
    int receive_id;                         /* bc the id in the last reading: kind, and how many pairs of bytes follow */
    int receive_length;                     /* c0 */
    u8 receive[32];                         /* c4 what was read: 0 (right), id, buttons (0: held), sticks, pressure */
    unsigned __int64 dma_buffer[32];        /* e8 for Sony's library */
} KtPad;

/* STAND-IN: likely, no code of the program shows it (docs/evidence.md). The library's own few numbers. */
static struct {
    KtPad *pad_work;                        /* 0 one for each controller */
    int n_pad;                              /* 4 */
    int exclusive_sema_id;                  /* 8 */
    unsigned int work_allocated : 1;        /* c the library got the memory itself */
} environment;

/* 20e9c0 func and subfunc for act.kind: none, and the two motors. Which of them is the large one is not shown here. */
static const u8 actuater_kind_table[3][2] = { { 0, 0 }, { 1, 2 }, { 1, 1 } };

static void pad_zeroActuate(int port, int slot);
static void clear_act_align(KtPad *p);
static void clear_info_act(KtPad *p);
static void clear_info_mode(KtPad *p);
static void clear_act(KtPad *p);
static void pad_work_init2(KtPad *p);
static void pad_work_init1(KtPad *p);
static __inline int wait_request(int *wait_timer, int port, int slot, int step);
static void pad_request_ActAlign(KtPad *p);
static int is_continuous_error(KtPad *p);
static int check_close(KtPad *p);
static void enable_myrule(KtPad *p);
static void disable_myrule(KtPad *p);
static int is_myrule(KtPad *p);
static void get_PadInfoAct(KtPad *p);
static int get_PadInfoMode(KtPad *p);
static void pad_disc(KtPad *p);
static void pad_find(KtPad *p);
static void pad_ctp1(KtPad *p);
static void pad_exec(KtPad *p);
static void pad_stab(KtPad *p);
static void pad_stab_sub(KtPad *p, int stable);
static void pad_erro(KtPad *p);
static unsigned int PadRead_Fill(KtPad *p);
static int get_analog(KtPad *p);
static int is_analog(int id);
static void pad_button_set(KtPad *p, int joy, int trg, int rpd);
static void pad_press_set(KtPad *p, u8 *src, int n);
static u8 analog_adjust(int v, int type, int min, int max, int center);
static int adjust_sub(int v, int range, int min, int max);
static u8 analog_adjust_center(int v, int min, int max, int center);
static u8 analog_adjust_edge(int v, int min, int max);
static int pad_read(KtPad *p, int size);
static int search_act(PadActInfo *info, int kind);
static int is_act_align(KtPad *p);
static int pad_ActAlign(KtPad *p);
static void pad_actu(KtPad *p, int on);
static int detect_id(int port, int slot, int id);
static int is_change_mode(KtPad *p);
static int pad_SetMode(KtPad *p);
static int request_press_mode(KtPad *p);
static int enter_press_mode(KtPad *p);
static int request_force_press_mode(KtPad *p);
static void clear_set_press_flag(KtPad *p);
static int is_press_mode(int id);
static int pad_PressMode(KtPad *p);
static int step_open(KtPad *p), step_read(KtPad *p), step_close(KtPad *p);

/* sets or clears one flag */
static __inline void set_flag(KtPad *p, u32 flag, int on)
{
    u32 flags = p->ctrl | flag;
    if (!on) flags ^= flag;
    p->ctrl = flags;
}

/* Stops the motors. ORDER: actdata and zero_press need their `= { 0 }` (docs/evidence.md). */
static __inline void pad_zeroActuate(int port, int slot)
{
    static u8 actdata[6] = { 0 };           /* f8f894 */
    scePadSetActDirect(port, slot, actdata);
}

static u8 zero_press[PAD_N_PRESS] = { 0 };  /* f8f89c the pressures of a controller that does not send any */

static __inline void clear_act_align(KtPad *p) { memset(p->act_align, 0, sizeof(p->act_align)); }

static __inline void clear_info_act(KtPad *p) { memset(p->info_act, 0, sizeof(p->info_act)); }
static __inline void clear_info_mode(KtPad *p) { memset(p->info_mode, 0, sizeof(p->info_mode)); }

static __inline void clear_act(KtPad *p)
{
    int i;
    for (i = 0; i < PAD_ACT_MAX; i++) {
        p->act[i].timer = 0;
        p->act[i].level = 0;
    }
}

/* Forgets what was read, and starts again with PAD_STEP_ASK. */
// XBOX 0x00171120 PC 0x00574da0
static void pad_work_init2(KtPad *p)
{
    p->joy = 0;
    set_flag(p, PAD_REQ_PRESS, 1);
    p->trg = 0;
    p->rpd = 0;
    p->ca = 0;
    p->ch = 0;
    p->id = 0;
    p->error = 0;
    p->step = PAD_STEP_ASK;
    clear_act(p);
}

/* The same, and also what is known about the controller: nothing is plugged in. */
static __inline void pad_work_init1(KtPad *p)
{
    clear_act_align(p);
    clear_info_act(p);
    clear_info_mode(p);
    pad_work_init2(p);
    p->receive_id = 0;
    if (p->req_id) p->ctrl |= PAD_REQ_MODE;
}

static __inline void pad_request_ActAlign(KtPad *p) { p->ctrl |= PAD_REQ_ALIGN; }

/* ---------------------------------------------------------------- the three steps of Pad_Read; each returns 1 when it is time for the next */

// XBOX 0x00171170 PC 0x00574df0
static int step_open(KtPad *p)
{
    int port = p->port, slot = p->slot;
    int req_port = p->req_port, req_slot = p->req_slot;

    if (ktMtapBusy(req_port)) return 0;
    if (port == req_port && slot == req_slot) return 0;
    if (req_port == -1 || req_slot == -1) return 0;
    if (scePadPortOpen(req_port, req_slot, p->dma_buffer) == 1) {
        p->port = req_port;
        p->slot = req_slot;
        return 1;
    }
    return 0;
}

// XBOX 0x00171d60 PC 0x005759b0
static int step_read(KtPad *p)
{
    int ret = 0;

    if (check_close(p)) ret = 1;
    else switch (p->stat = scePadGetState(p->port, p->slot)) {
    case SCE_PAD_DISCONN: pad_disc(p); break;
    case SCE_PAD_FINDPAD: pad_find(p); break;
    case SCE_PAD_FINDCTP1: pad_ctp1(p); break;
    case SCE_PAD_EXECCMD: pad_exec(p); break;
    case SCE_PAD_STABLE: pad_stab(p); break;
    case SCE_PAD_ERROR: pad_erro(p); break;
    case SCE_PAD_CLOSED: pad_disc(p); ret = 1; break;
    default: pad_disc(p); break;
    }
    return ret;
}

static __inline int is_continuous_error(KtPad *p) { return 0; }

/* Returns 1 if this controller is to be closed: another one is wanted, or the adapter for four controllers is busy. */
static __inline int check_close(KtPad *p)
{
    int ret = 0, close = 0;

    if (ktMtapBusy(p->port)) close = 1;
    if (is_continuous_error(p)) close = 1;
    if (p->port != p->req_port || p->slot != p->req_slot) close = 1;
    if (close) {
        p->ctrl |= PAD_CLOSE;
        ret = 1;
    }
    return ret;
}

// XBOX 0x001711e0 PC 0x00574e60
static int step_close(KtPad *p)
{
    int ret = 0;

    if (scePadGetState(p->port, p->slot) == SCE_PAD_CLOSED) ret = 1;
    else if (scePadPortClose(p->port, p->slot) == 1) ret = 1;
    if (ret) {
        p->ctrl &= ~PAD_CLOSE;
        p->port = -1;
        p->slot = -1;
    }
    return ret;
}

static __inline void enable_myrule(KtPad *p) { p->ctrl |= PAD_MYRULE; }
static __inline void disable_myrule(KtPad *p) { p->ctrl &= ~PAD_MYRULE; }
static __inline int is_myrule(KtPad *p) { return p->ctrl & PAD_MYRULE; }

/* ---------------------------------------------------------------- one function for each state of the controller, and what they need */

/* Asks what the controller says of its motors: scePadInfoAct's questions 1 to 4 are the four fields of PadActInfo. */
// XBOX 0x00171230 PC 0x00574eb0
static void get_PadInfoAct(KtPad *p)
{
    int port = p->port, slot = p->slot;
    int n, i, j;

    n = scePadInfoAct(port, slot, -1, 0);
    if (n > PAD_ACT_MAX) n = PAD_ACT_MAX;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 4; j++) (&p->info_act[i].func)[j] = scePadInfoAct(port, slot, i, j + 1);
    }
}

/* Asks for the controller's mode. Returns 1 if it is not the one known so far. */
// XBOX 0x001712c0 PC 0x00574f40
static int get_PadInfoMode(KtPad *p)
{
    int port = p->port, slot = p->slot;
    u8 mode[4];
    int ret = 0;
    int i;

    for (i = 0; i < 4; i++) {
        mode[i] = scePadInfoMode(port, slot, i + 1, ret);
        ret = mode[i];
    }
    if (*(int *)p->info_mode != *(int *)mode) {
        ret = 1;
        *(int *)p->info_mode = *(int *)mode;
    } else {
        ret = 0;
    }
    return ret;
}

// XBOX 0x00171330 PC 0x00574fb0
static void pad_disc(KtPad *p) { pad_work_init1(p); }
static __inline void pad_find(KtPad *p) { pad_work_init2(p); }
static __inline void pad_ctp1(KtPad *p) { pad_stab_sub(p, 0); }
static __inline void pad_exec(KtPad *p) { pad_work_init2(p); }
static __inline void pad_stab(KtPad *p) { pad_stab_sub(p, 1); }

/* A controller that answers: asks it what it is, gives the orders that are open, one after the other, and then reads it. stable: 0 for
   the simplest kind, whose motors take no orders.
   p->step: PAD_STEP_...; an order that is not needed skips its waiting. When there is something new to order, PAD_STEP_READ goes back to
   PAD_STEP_ASK. */
// XBOX 0x00171b60 PC 0x005757b0
static void pad_stab_sub(KtPad *p, int stable)
{
    int port = p->port, slot = p->slot;
    int step = p->step;
    int change = 0;
    int size = PadRead_Fill(p);

    int (*func)(KtPad *p);
    int n;
    u32 flags;

    if (size) {                             /* another kind of controller: from the start */
        int id = p->receive[1];
        if ((p->receive_id & 0xf0) != (id & 0xf0)) {
            step = PAD_STEP_ASK;
            change = 1;
        }
        p->receive_id = id;
    }

    switch (step) {
    case PAD_STEP_ASK:
        p->req_id_error = 0;
        p->error = 0;
        enable_myrule(p);
        change |= get_PadInfoMode(p);
        if (change) {
            get_PadInfoAct(p);
            flags = p->ctrl | PAD_REQ_ALIGN | PAD_HAS_ACT;
            if (!stable) flags ^= PAD_HAS_ACT;
            p->ctrl = flags;
        }
        step++;
    /* fall through */
    case PAD_STEP_MODE:
        func = pad_SetMode;
        goto order;
    case PAD_STEP_ALIGN:
        func = pad_ActAlign;
        goto order;
    case PAD_STEP_PRESS:
        func = pad_PressMode;
order:
        switch (func(p)) {
        case ORDER_NOTHING: n = 2; break;   /* skip the waiting */
        case ORDER_GIVEN: n = 1; break;
        default: n = 0; break;              /* ORDER_FAILED: again in the next frame */
        }
        if (n > 0) p->wait_timer = 0;
        step += n;
        break;
    case PAD_STEP_MODE_WAIT:
    case PAD_STEP_ALIGN_WAIT:
    case PAD_STEP_PRESS_WAIT:
        step = wait_request(&p->wait_timer, port, slot, step);
        break;
    default:                                /* PAD_STEP_READ */
        pad_actu(p, pad_read(p, size));
        if (is_change_mode(p) || is_act_align(p) || request_press_mode(p)) {
            pad_work_init2(p);
            step = p->step;
        } else {
            p->ctrl |= PAD_STABLE;
        }
        break;
    }
    p->step = step;
}

static __inline void pad_erro(KtPad *p) { p->error++; }

/* Reads the controller into p->receive and fills the rest of it with 0xff. Returns the number of bytes read, 0 if it failed. */
static __inline unsigned int PadRead_Fill(KtPad *p)
{
    unsigned int i = scePadRead(p->port, p->slot, p->receive);
    unsigned int n = i;
    while (i != 0 && i < 32) p->receive[i++] = 0xff;
    p->receive_length = n;
    return n;
}

static __inline int get_analog(KtPad *p) { return p->ctrl & PAD_ANALOG; }
static __inline int is_analog(int id) { return id != ID_DIGITAL; }

static __inline void pad_button_set(KtPad *p, int joy, int trg, int rpd)
{
    p->joy = joy;
    p->trg = trg;
    p->rpd = rpd;
}

static __inline void pad_press_set(KtPad *p, u8 *src, int n)
{
    u8 *dst = p->press;
    int i;
    for (i = 0; i < n; i++) dst[i] = src[i];
}

/* Corrects one value of a stick, 0 to 255, by PadAdjust; type is its kind, ADJUST_... */
static __inline u8 analog_adjust(int v, int type, int min, int max, int center)
{
    switch (type) {
    case ADJUST_CENTER: return analog_adjust_center(v, min, max, center);
    case ADJUST_EDGE: return analog_adjust_edge(v, min, max);
    default: return v;
    }
}

/* Turns v from min..max into 0..range - 1. */
static __inline int adjust_sub(int v, int range, int min, int max)
{
    int r = v - min;

    if (r < 0) {
        r = 0;
    } else {
        r = r * range / (max - min);
        if (r >= range) r = range - 1;
    }
    return r;
}

/* Returns how far a stick is from its middle, -127 to 127 (as a byte). Up to min away it counts as the middle, from max on as pushed to the end. */
// XBOX 0x00171380 PC 0x00575000
static u8 analog_adjust_center(int v, int min, int max, int center)
{
    int limit = center < 128 ? center : 256 - center;
    int d;

    if (max >= limit) max = limit - 1;
    if (v >= center) d = v - center;
    else d = center - v - 1;
    d = adjust_sub(d, 128, min, max);
    if (v < center) d = -d;
    return d;
}

static __inline u8 analog_adjust_edge(int v, int min, int max) { return adjust_sub(v, 256, min, max); }

/* Works out what was read (size bytes): buttons, repeats, sticks, pressure. Returns 1 if it can be used, and only then may the motors run. */
// XBOX 0x00171840 PC 0x00575510
static int pad_read(KtPad *p, int size)
{
    int ok = 0;
    int id = 0;
    int joy = 0, trg = 0, rpd = 0;
    u32 an0 = 0, ana = 0;
    u8 *press = zero_press;
    u8 *rdata = p->receive;
    int i;

    if (size != 0 && rdata[0] == 0) {
        int full_id = rdata[1];
        id = full_id >> 4 & 0xf;
        if (p->enable_id & 1 << id) {
            rpd = 0;
            joy = (rdata[2] << 8 | rdata[3]) ^ 0xffff;      /* the controller sends 0 for a button that is held */
            trg = (p->joy ^ joy) & joy;

            /* repeats: a group counts as pressed when one of its buttons goes down, and again whenever the count has run out */
            if (joy) {
                PadRapid *r = p->rpd_set;
                for (i = 0; i < PAD_RAPID_GRP; i++, r++) {
                    int bit = r->bit;
                    int cnt = r->cnt;
                    int dly = r->dly;
                    if (!(bit & joy)) continue;
                    if (bit & trg) {
                        rpd |= bit & trg;
                        cnt = dly & 0xf0;
                        if (!cnt) goto fresh;
                    } else if (cnt) {
                        cnt--;
                    } else {
                        rpd |= bit & joy;
fresh:                                      /* MATCH: the test above jumps in here. With `if (!cnt) cnt = dly & 0xf;` there the
                                               Xbox's compiler writes another function: 664 of 828 bytes differ */
                        cnt = dly & 0xf;
                    }
                    r->cnt = cnt;
                }
            }

            /* the four values of the sticks, the last one read into the highest byte */
            if (get_analog(p) && is_analog(id)) {
                for (i = 0; i < 4; i++) {
                    u8 v = rdata[7 - i];
                    int min = p->ch_adj[i].min, max = p->ch_adj[i].max, center = p->ch_adj[i].center;
                    u8 t = analog_adjust(v, p->ch_adj[i].kind, min, max, center);
                    an0 = an0 << 8 | v;
                    ana = ana << 8 | t;
                }
            } else {
                an0 = 0;
                ana = 0;
            }

            if (is_press_mode(full_id)) press = rdata + 8;
            if (is_myrule(p)) {
                trg = 0;
                disable_myrule(p);
            }
            if (!is_myrule(p)) ok = 1;      /* always so: the flag has just been cleared */
            p->error = 0;
        }
    } else {
        joy = 0;
        trg = 0;
        rpd = 0;
        an0 = 0;
        ana = 0;
        p->error++;
        enable_myrule(p);
    }
    pad_button_set(p, joy, trg, rpd);
    pad_press_set(p, press, PAD_N_PRESS);
    p->ch = an0;
    p->ca = ana;
    p->id = id;
    return ok;
}

/* ---------------------------------------------------------------- the motors */

/* Returns which of the controller's motors is of this kind (a line of actuater_kind_table), or ACT_NONE. */
static __inline int search_act(PadActInfo *info, int kind)
{
    int func = actuater_kind_table[kind][0], subfunc = actuater_kind_table[kind][1];
    int ret = ACT_NONE;
    int i;

    if (kind) {
        for (i = 0; i < PAD_ACT_MAX; i++) {
            if (info[i].func == func && info[i].subfunc == subfunc) {
                ret = i;
                break;
            }
        }
    }
    return ret;
}

static __inline int is_act_align(KtPad *p) { return (p->ctrl & PAD_REQ_ALIGN) != 0; }

/* Gives each motor that is wanted its place in the six bytes that are sent later, and tells the controller. Returns: see pad_SetMode. */
// XBOX 0x001713d0 PC 0x00575050
static int pad_ActAlign(KtPad *p)
{
    int port = p->port, slot = p->slot;
    int ret = ORDER_NOTHING;

    if (is_act_align(p)) {
        char align[PAD_ACT_MAX];
        int offset, i;
        memset(align, 0xff, sizeof(align));
        offset = 0;
        for (i = 0; i < PAD_ACT_MAX; i++) {
            int n;
            p->act[i].timer = 0;
            n = search_act(p->info_act, p->act[i].kind);
            if (n != ACT_NONE) {
                int next = p->info_act[n].size;
                if (next == 0) next = 1;
                next += offset;
                if (next > PAD_ACT_MAX) break;
                align[offset] = n;
                p->act_align[i].number = n;
                p->act_align[i].offset = offset;
                offset = next;
            } else {
                p->act_align[i].number = ACT_NONE;
            }
        }
        for (; i < PAD_ACT_MAX; i++) p->act_align[i].number = ACT_NONE;         /* no room for these */
        if (p->ctrl & PAD_HAS_ACT) {
            ret = scePadSetActAlign(port, slot, align);
            if (ret != 1) ret = ORDER_FAILED;       /* Sony's 1 is ORDER_GIVEN too */
            else pad_zeroActuate(port, slot);
        }
        if (ret != ORDER_FAILED) p->ctrl ^= PAD_REQ_ALIGN;
    }
    return ret;
}

/* Moves the motors: works out the six bytes and sends them if they have changed. on 0: all stop. Each motor runs until its timer is 0. */
// XBOX 0x00171520 PC 0x005751d0
static void pad_actu(KtPad *p, int on)
{
    union { char b[8]; u32 w[2]; } data;
    int port = p->port, slot = p->slot;
    unsigned int i;
    int j;

    on = on && (p->ctrl & PAD_ACT_ENABLE);
    for (i = 0; i < 2; i++) data.w[i] = 0;
    for (j = 0; j < PAD_ACT_MAX; j++) {
        int act = p->act_align[j].number;
        int offset = p->act_align[j].offset;
        int timer = p->act[j].timer;
        unsigned int level = p->act[j].level;
        int size;

        if (act == ACT_NONE) continue;
        if (!on) timer = 0;
        if (timer) timer--;
        else level = 0;
        size = p->info_act[act].size;
        switch (size) {
        case 0:                             /* a motor that only runs or stops */
            if (level) level = 1;
            size = 1;
            break;
        case 1:
            break;
        default:                            /* more than one byte: level is the highest, which is sent first */
            level *= 1 << ((size - 1) * 8);
            break;
        }
        p->act[j].timer = timer;
        for (size--; size >= 0; size--) {
            data.b[offset + size] = level;
            level >>= 8;
        }
    }

    for (i = 0; i < 2; i++) {
        if (data.w[i] != p->actuate_data[i]) {
            if (p->ctrl & PAD_HAS_ACT) {
                scePadSetActDirect(port, slot, &data);
                p->actuate_data[0] = data.w[0];
                p->actuate_data[1] = data.w[1];
            }
            break;
        }
    }
}

/* ---------------------------------------------------------------- the mode, the pressure */

/* Returns the place of a mode in the controller's list, or -1 if it does not have it. */
// XBOX 0x00171660 PC 0x00575330
static int detect_id(int port, int slot, int id)
{
    int i = 0;
    int n = scePadInfoMode(port, slot, INFO_MODE_IDS, -1);
    int r;

    for (; i < n; i++) {
        r = scePadInfoMode(port, slot, INFO_MODE_IDS, i);
        if (r <= 0) break;
        if (r == id) return i;
    }
    return -1;
}

static __inline int is_change_mode(KtPad *p) { return (p->ctrl & PAD_REQ_MODE) != 0; }

/* Orders the mode that is wanted. This, pad_ActAlign and pad_PressMode return ORDER_... With the seventh failure the mode is given up, unless the
   lock is LOCK_FIRM. */
// XBOX 0x001716a0 PC 0x00575370
static int pad_SetMode(KtPad *p)
{
    int ret = ORDER_NOTHING;
    int id = p->req_id, lock = p->req_id_lock;
    int port = p->port, slot = p->slot;
    int n;

    if (is_change_mode(p)) {
        if (lock) {
            if (id == 0) id = p->info_mode[0];
        } else {
            if (id == p->info_mode[0]) id = 0;
        }
        if (id > 0) {
            n = detect_id(port, slot, id);
            if (n >= 0) {
                if (scePadSetMainMode(port, slot, n, lock) == 1) {
                    ret = ORDER_GIVEN;
                } else {
                    n = p->req_id_error;
                    if (n > 5) {
                        ret = ORDER_NOTHING;
                        n = 0;
                    } else {
                        ret = ORDER_FAILED;
                        if (lock != LOCK_FIRM) n++;
                    }
                    p->req_id_error = n;
                }
            }
            if (lock == LOCK_FIRM && ret == ORDER_NOTHING) ret = ORDER_FAILED;
        }
        if (ret >= ORDER_NOTHING) p->ctrl ^= PAD_REQ_MODE;
        if (ret == ORDER_GIVEN) pad_request_ActAlign(p);
    }
    return ret;
}

static __inline int request_press_mode(KtPad *p) { return (p->ctrl & PAD_REQ_PRESS) != 0; }

/* Is the pressure wanted? */
static __inline int enter_press_mode(KtPad *p)
{
    switch (p->req_press_mode) {
    case PRESS_IF_ABLE: return 1;
    case PRESS_FORCE: return 1;
    default: return 0;
    }
}

/* Is it to be asked for again and again, even if the controller says that it cannot? */
static __inline int request_force_press_mode(KtPad *p)
{
    switch (p->req_press_mode) {
    case PRESS_IF_ABLE: return 0;
    case PRESS_FORCE: return 1;
    default: return 0;
    }
}

static __inline void clear_set_press_flag(KtPad *p) { set_flag(p, PAD_REQ_PRESS, 0); }

static __inline int is_press_mode(int id)
{
    int ret = 0;
    if (id == ID_ANALOG_PRESS) ret = 1;
    return ret;
}

/* Turns the pressure on or off, if it is not as it should be. */
// XBOX 0x00171770 PC 0x00575440
static int pad_PressMode(KtPad *p)
{
    int port = p->port, slot = p->slot;
    int ret = ORDER_NOTHING;
    int able = scePadInfoPressMode(port, slot) == 1;

    set_flag(p, PAD_HAS_PRESS, able);
    if (request_press_mode(p)) {
        int enter = enter_press_mode(p);
        if (enter != is_press_mode(p->receive_id)) {
            int (*func)(int port, int slot);
            int force;
            if (enter) {
                func = scePadEnterPressMode;
                force = request_force_press_mode(p);
            } else {
                func = scePadExitPressMode;
                force = 0;
            }
            if (able) {
                if (func(port, slot) == 1) ret = ORDER_GIVEN;
                else ret = ORDER_FAILED;
            } else if (force) {
                ret = ORDER_FAILED;
            } else {
                ret = ORDER_NOTHING;
            }
        } else {
            ret = ORDER_NOTHING;
        }
        if (ret >= ORDER_NOTHING) clear_set_press_flag(p);
    }
    return ret;
}

/* Has the last order been carried out? Returns the next step then, the same step while the controller is busy, the step before if the order failed. But
   it is not given again: its PAD_REQ_... flag was cleared when it was given, so the step before finds nothing to do and goes on. */
static __inline int wait_request(int *wait_timer, int port, int slot, int step)
{
    int wait = *wait_timer;

    switch (scePadGetReqState(port, slot)) {
    case SCE_PAD_REQ_COMPLETE: step++; break;
    case SCE_PAD_REQ_BUSY: wait++; break;
    default: step--; break;
    }
    *wait_timer = wait;
    return step;
}

/* ---------------------------------------------------------------- reading all controllers
   STAND-IN: these two are not in the program, as nobody calls ktPadRead; only the table and the three functions in it are (docs/evidence.md). */

/* Does one step for a controller. After the last step, which -1 follows in the table, it begins again with the first. */
static void Pad_Read(KtPad *p)
{
    static int (*func[4])(KtPad *p) = { step_open, step_read, step_close, (int (*)(KtPad *))-1 };       /* 32d470 */
    int step = p->main_step;

    p->ctrl &= ~PAD_STABLE;
    if (func[step](p)) {
        step++;
        if (func[step] == (int (*)(KtPad *))-1) step = 0;
        p->main_step = step;
        p->stat = -1;
    }
}

void ktPadRead(void)
{
    KtPad *p = environment.pad_work;
    int i;

    for (i = environment.n_pad; i > 0; i--) Pad_Read(p++);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
