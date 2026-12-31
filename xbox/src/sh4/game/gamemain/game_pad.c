/* sh4/game/gamemain/game_pad.c: the pad as the game sees it.

   Keys: the game asks for its own keys (KEY_... in gamemain.h), and g_pad says which button each of them is. The game can also press a key or push
   the right stick itself (GamePadKeyValueForceSet, GamePadAnalogRValueForceSet); then the player's pad is not asked for one frame.

   Vibration: each of the two motors has a queue of steps, a strength and a time. "high" is meant as the large motor, "l" in other names, "low" as the
   small one, "s". GamePadVibKindSet starts one of ten usual vibrations, GamePadVibDataSet a longer one from data, and GamePadVibeDrive plays both, in
   every frame of the play and of the options, but not in demos and other pauses. sfPadActuatorRun hands the strength (0 to 255) to the motor as 0 to
   1. "high" (motor 1) goes to the pad's right motor, "low" (motor 2) to the left one (sf_pad2.c). (The PC ignores the strength and only switches one
   vibration on and off.) */
#include "player.h"             /* brings gamemain.h */
#include "game_misc.h"
#include "player_battle.h"

#define GAME_KEY_MAX 16                         /* KEY_ACTION to KEY_3LDK_CAM_RESET; the PC has 21 places, for three keys of its own and two spare */

typedef struct { unsigned char level, frame; } VibData;         /* a step: strength, frames */
#define VIB_QUEUE_MAX 1800
typedef struct {
    VibData data[VIB_QUEUE_MAX];                /* 000 a ring */
    int head;                                   /* e10 the next step */
    int size;                                   /* e14 how many wait */
} VibQueue;
typedef struct {
    int l_priority;                             /* 0000 of what the large motor plays. Lower: more important; VIB_FREE: nothing */
    int s_priority;                             /* 0004 the same for the small one */
    VibQueue high_que;                          /* 0008 */
    int high_wait_cnt;                          /* 0e20 frames until the next step */
    VibQueue low_que;                           /* 0e24 */
    int low_wait_cnt;                           /* 1c3c */
    int l_kind;                                 /* 1c40 which of the usual vibrations; VIB_FILE_PRIORITY: data */
    int s_kind;                                 /* 1c44 */
    unsigned char l_flag;                       /* 1c48 1: runs */
    unsigned char s_flag;                       /* 1c49 */
} VibBuffer;                                    /* 0x1c4c bytes */
typedef struct {                                /* the head of vibration data; the steps of the large motor follow, then those of the small one */
    unsigned int length_hi;                     /* 0 how many steps */
    unsigned int length_low;                    /* 4 */
    unsigned int data_num;                      /* 8 not used here */
    unsigned int padding;
} VibFile;
typedef struct {
    int kind;                                   /* 0 */
    int pri;                                    /* 4 lower: more important */
    VibData data;                               /* 8 */
} VibParam;
#define VIB_FREE 0x100
#define VIB_FILE_PRIORITY 0x80
#define VIB_MOTOR_L 1
#define VIB_MOTOR_S 2

/* The buttons of each KEY_... until the options are read; then they come from game_pad_type (misc_keyconf.c). */
static const unsigned int GamePadDef[GAME_KEY_MAX] = {
    0x100, 0x200, 0x800, 0x10, 0x20, 4, 8, 0x2000, 0x1000, 0x4000, 0x8000, 0x400, 0x40, 0x10, 0x100, 0x80
};                                              /* other buttons than on the PC, but for KEY_ITEM_L, KEY_ITEM_R and KEY_FIGHTING_POSE */
/* The usual vibrations: kind, priority, strength; the frames are filled in at the start (get_vib_frame). */
static VibParam vib_param[10] = {
    { PAD_VIB_HURT, 0, { 200 } },
    { PAD_VIB_STRONG_ATTACK, 1, { 255 } },
    { PAD_VIB_ATTACK, 2, { 150 } },
    { PAD_VIB_SHOT, 3, { 150 } },
    { PAD_VIB_FINISH_START, 4, { 150 } },
    { PAD_VIB_CHAINSAW, 5, { 80 } },
    { PAD_VIB_CHAINSAW_ATTACK, 5, { 120 } },
    { PAD_VIB_CURSE, 6, { 1 } },                /* its strength is calculated from the damage that the curse does (player_battle_curse.c) */
    { PAD_VIB_FINISH, 0, { 1 } }, { PAD_VIB_TOUCH, 1, { 1 } }
};

static unsigned int g_pad[GAME_KEY_MAX];
static VibBuffer vib_buf;
typedef struct {
    unsigned int pad;                           /* 00 */
    float analog_l_x, analog_l_y;               /* 04 */
    float analog_r_x, analog_r_y;               /* 0c */
    int is_force_mode;                          /* 14 1: the player's pad is not asked */
} ForceValue;                                   /* what the game itself presses */
static int unused_107be44 = 0;                  /* ORDER: nothing uses these four bytes (0xc91abc; the name has the PC's place); what stood here is not known */
static ForceValue force_value = { 0 };          /* for this frame */
static ForceValue force_value_in = { 0 };       /* being filled, for the next */

/* Returns how many frames a usual vibration lasts. The short ones are asked for again as long as their cause lasts. */
// XBOX 0x000fa810 PC 0x004f7ce0
static int get_vib_frame(int kind)
{
    float frame = 0.0f;

    switch (kind) {
    case PAD_VIB_HURT: frame = sfSysEnvFPS() * 0.5f; break;
    case PAD_VIB_STRONG_ATTACK: frame = sfSysEnvFPS() * 0.4f; break;
    case PAD_VIB_ATTACK: frame = sfSysEnvFPS() * 0.25f; break;
    case PAD_VIB_SHOT: frame = sfSysEnvFPS() * 0.25f; break;
    case PAD_VIB_FINISH_START: frame = sfSysEnvFPS() * 0.25f; break;
    case PAD_VIB_CHAINSAW: frame = 1.0f; break;
    case PAD_VIB_CHAINSAW_ATTACK: frame = 1.0f; break;
    case PAD_VIB_CURSE: frame = 1.0f; break;
    case PAD_VIB_FINISH: frame = 1.0f; break;
    case PAD_VIB_TOUCH: frame = 1.0f; break;
    }
    return ftoi(frame);
}

static void init_vib_param_table_init(void)
{
    int i;
    VibParam *param = vib_param;
    for (i = 0; i < sizeof(vib_param) / sizeof(vib_param[0]); i++, param++) param->data.frame = get_vib_frame(param->kind);
}

static void sfVibDataClear(VibBuffer *buf)
{
    memset(buf, 0, sizeof(VibBuffer));
    buf->l_priority = VIB_FREE;
    buf->s_priority = VIB_FREE;
    buf->l_kind = VIB_FREE;
    buf->s_kind = VIB_FREE;
}

static void sfVibQueueInit(VibQueue *que)
{
    memset(que->data, 0, sizeof(que->data));
    que->head = 0;
    que->size = 0;
}

static int sfVibQueueEnQueue(VibQueue *dst, VibData *data)
{
    int index;
    if (dst->size >= VIB_QUEUE_MAX) return -1;
    index = (dst->head + dst->size++) % VIB_QUEUE_MAX;
    dst->data[index] = *data;
    return 1;
}

static VibData *sfVibQueueDeQueue(VibQueue *src)
{
    VibData *rtv;

    if (src->size <= 0) return 0;
    rtv = &src->data[src->head];
    src->head = (src->head + 1) % VIB_QUEUE_MAX;
    src->size--;
    return rtv;
}

// XBOX 0x000fa8b0 PC 0x004f7dc0
static void GamePadOneVibDataSet(VibQueue *dst, VibData *src, int data_num)
{
    int i;
    sfVibQueueInit(dst);
    for (i = 0; i < data_num; i++) sfVibQueueEnQueue(dst, src++);
}

/* Plays vibration data (VibFile). Only the options do so, to show what vibration is when it is switched on (misc_option.c). Any of the usual
   vibrations is more important. Returns 1. */
// XBOX 0x000fa910 PC 0x004f7e20
int GamePadVibDataSet(void *src)
{
    VibFile *head = src;
    VibData *data;
    unsigned int len_high;
    unsigned int len_low;

    sfPadActuatorStopAll();
    len_high = head->length_hi;
    len_low = head->length_low;
    data = (VibData *)(head + 1);
    GamePadOneVibDataSet(&vib_buf.high_que, data, len_high);
    vib_buf.high_wait_cnt = 0;
    vib_buf.l_flag = 1;
    data += len_high;
    GamePadOneVibDataSet(&vib_buf.low_que, data, len_low);
    vib_buf.low_wait_cnt = 0;
    vib_buf.s_flag = 1;
    vib_buf.l_priority = VIB_FILE_PRIORITY;
    vib_buf.s_priority = VIB_FILE_PRIORITY;
    vib_buf.l_kind = VIB_FILE_PRIORITY;
    vib_buf.s_kind = VIB_FILE_PRIORITY;
    return 1;
}

static VibParam *get_vib_param(int kind)
{
    int i;
    VibParam *p = vib_param;

    for (i = 0; i < sizeof(vib_param) / sizeof(vib_param[0]); i++) {
        if (kind == p->kind) return p;
        p++;
    }
    return 0;
}

/* Returns the strength of the vibration for the damage that the curse does in a frame: 50 to 150. */
// XBOX 0x000fa990 PC 0x004f7ea0
static int GetAreaDamage(void)
{
    float rtv;
    float ratio = PlayerCurseGetDamageTotal() / 0.03f;
    rtv = sgMathClampF(ratio * 200.0f, 50.0f, 150.0f);
    return ftoi(rtv);
}

/* the only step of a usual vibration goes into the queue of its motor */
// XBOX 0x000faa00 PC 0x004f7f00
static void GamePadVibDataSetByKind(int kind)
{
    VibBuffer *dst = &vib_buf;
    VibParam *p = get_vib_param(kind);

    if (p) {
        switch (p->kind) {
        case PAD_VIB_HURT:
        case PAD_VIB_STRONG_ATTACK:
        case PAD_VIB_ATTACK:
        case PAD_VIB_SHOT:
        case PAD_VIB_FINISH_START:
        case PAD_VIB_CHAINSAW:
        case PAD_VIB_CHAINSAW_ATTACK:
            GamePadOneVibDataSet(&dst->high_que, &p->data, 1);
            dst->l_priority = p->pri;
            dst->l_kind = p->kind;
            dst->high_wait_cnt = 0;
            break;
        case PAD_VIB_CURSE:
            p->data.level = GetAreaDamage();
            GamePadOneVibDataSet(&dst->high_que, &p->data, 1);
            dst->l_priority = p->pri;
            dst->l_kind = p->kind;
            dst->high_wait_cnt = 0;
            break;
        case PAD_VIB_FINISH:
        case PAD_VIB_TOUCH:
            GamePadOneVibDataSet(&dst->low_que, &p->data, 1);
            dst->s_priority = p->pri;
            dst->s_kind = p->kind;
            dst->low_wait_cnt = 0;
            break;
        }
    }
}

/* Starts one of the usual vibrations, if the same motor does not play one that is as important or more. Returns 1 if it begins. */
// XBOX 0x000faae0 PC 0x004f7fe0
int GamePadVibKindSet(int kind)
{
    VibBuffer *dst = &vib_buf;
    VibParam *param = get_vib_param(kind);
    int pri;
    int is_ok = 1;
    int is_large = 0;
    int i;
    int act_no;

    if (!param) return 0;
    switch (param->kind) {
    case PAD_VIB_HURT:
    case PAD_VIB_STRONG_ATTACK:
    case PAD_VIB_ATTACK:
    case PAD_VIB_SHOT:
    case PAD_VIB_FINISH_START:
        pri = dst->l_priority;
        is_large = 1;
        break;
    case PAD_VIB_CHAINSAW:                      /* asked for in every frame. That none begins again while it runs follows from the priority too */
    case PAD_VIB_CHAINSAW_ATTACK:
    case PAD_VIB_CURSE:
        if (dst->l_kind == param->kind) is_ok = 0;
        pri = dst->l_priority;
        is_large = 1;
        break;
    case PAD_VIB_FINISH:
    case PAD_VIB_TOUCH:
        if (dst->s_kind == param->kind) is_ok = 0;
        pri = dst->s_priority;
        is_large = 0;
        break;
    default:
        pri = VIB_FREE;
        break;
    }
    if (!is_ok) return 0;
    if (param->pri >= pri) return 0;
    if (is_large) {
        dst->l_flag = 1;
        act_no = VIB_MOTOR_L;
    } else {
        act_no = VIB_MOTOR_S;
        dst->s_flag = 1;
    }
    for (i = 0; i < 4; i++) sfPadActuatorStop(i, act_no);
    GamePadVibDataSetByKind(kind);
    return 1;
}

/* A frame of one motor (kind: VIB_MOTOR_...). Returns 1 when its queue is empty and the motor has been stopped. A step lasts one frame longer than
   its number says. */
// XBOX 0x000fabd0 PC 0x004f80d0
static int GamePadOneVibe(int kind, VibBuffer *data, VibQueue *que)
{
    int rtv = 0;
    int *p_cnt = kind == VIB_MOTOR_L ? &data->high_wait_cnt : &data->low_wait_cnt;
    VibData *v;

    if (*p_cnt <= 0) {
        v = sfVibQueueDeQueue(que);
        if (v) {
            if (v->level > 0 && v->frame > 0) sfPadActuatorRun(0, kind, v->level, v->frame);
            else sfPadActuatorStop(0, kind);
            *p_cnt = v->frame;
        } else {
            sfPadActuatorStop(0, kind);
            *p_cnt = 0;
            rtv = 1;
        }
    } else {
        (*p_cnt)--;
    }
    return rtv;
}

/* a frame of the vibration */
// XBOX 0x000faca0 PC 0x004f81b0
void GamePadVibeDrive(void)
{
    VibBuffer *data = &vib_buf;
    int f_rtv0;
    int f_rtv1;

    if (miscOptionGetPtr()->vibration) {
        if (data->l_flag) {
            f_rtv0 = GamePadOneVibe(VIB_MOTOR_L, data, &data->high_que);
            if (f_rtv0) {
                data->l_priority = VIB_FREE;
                data->l_kind = VIB_FREE;
                data->l_flag = 0;
            }
        }
        if (data->s_flag) {
            f_rtv1 = GamePadOneVibe(VIB_MOTOR_S, data, &data->low_que);
            if (f_rtv1) {
                data->s_priority = VIB_FREE;
                data->s_kind = VIB_FREE;
                data->s_flag = 0;
            }
        }
    }
}

static void GamePadSetDefaultKey(void) { memcpy(g_pad, GamePadDef, sizeof(g_pad)); }

// XBOX 0x000fb2e0 PC 0x004f87a0
void GamePadInit(void)
{
    GamePadSetDefaultKey();
    sfVibDataClear(&vib_buf);
    init_vib_param_table_init();
    GamePadForceValueClear();
}

static int IsPlayerDead(void)
{
    PlayerExtInfo *info = player_ext_info;
    return info->status == PLAYER_STAT_DEAD;
}

/* Returns 1 for the keys that do nothing while the player has no control of Henry (PlayerUIMotionStop), and when he is dead. */
// XBOX 0x000fad20 PC 0x004f8240
static int is_disabled_key(int key)
{
    int tbl[9] = {
        KEY_MAP, KEY_ITEMINFO, KEY_PARALLEL_L, KEY_PARALLEL_R, KEY_SEARCHVIEW, KEY_FIGHTING_POSE, KEY_USEITEM, KEY_AVOIDANCE, KEY_EVENT_TRG
    };
    int i;

    if (PlayerUIMotion() || IsPlayerDead()) {
        for (i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++) {
            if (tbl[i] == key) return 1;
        }
    }
    return 0;
}

// XBOX 0x000fada0 PC 0x004f82c0
unsigned int GamePadGetWork(int key) { return g_pad[key]; }

/* In the next frame the game presses this key, whatever the player does. */
// XBOX 0x000fadb0 PC 0x004f82d0
void GamePadKeyValueForceSet(int key)
{
    if (key >= 0 && key < GAME_KEY_MAX) {
        force_value_in.is_force_mode = 1;
        force_value_in.pad = g_pad[key];
    }
}

/* The same for the right stick. y is turned round here because GamePadGetAnalogRY turns it back. */
// XBOX 0x000fade0 PC 0x004f8300
void GamePadAnalogRValueForceSet(float x, float y)
{
    x = sgMathClampF(x, -1.0f, 1.0f);
    y = sgMathClampF(y, -1.0f, 1.0f);
    if (miscOptionGetPtr()->cam_reverse) y *= -1.0f;
    force_value_in.is_force_mode = 1;
    force_value_in.analog_r_x = x;
    force_value_in.analog_r_y = y;
}

/* Once in every frame of the game: what has been set since the last call counts from now on. */
// XBOX 0x000faeb0 PC 0x004f83c0
void GamePadForceValueUpdate(void)
{
    force_value = force_value_in;
    force_value_in.pad = 0;
    force_value_in.analog_l_x = 0.0f;
    force_value_in.analog_l_y = 0.0f;
    force_value_in.analog_r_x = 0.0f;
    force_value_in.analog_r_y = 0.0f;
    force_value_in.is_force_mode = 0;
}

// XBOX 0x000faf30 PC 0x004f8400
void GamePadForceValueClear(void)
{
    force_value.pad = 0;
    force_value.analog_l_x = 0.0f;
    force_value.analog_l_y = 0.0f;
    force_value.analog_r_x = 0.0f;
    force_value.analog_r_y = 0.0f;
    force_value.is_force_mode = 0;
    force_value_in.pad = 0;
    force_value_in.analog_l_x = 0.0f;
    force_value_in.analog_l_y = 0.0f;
    force_value_in.analog_r_x = 0.0f;
    force_value_in.analog_r_y = 0.0f;
    force_value_in.is_force_mode = 0;
}

/* The next three return 1 if the buttons of a key are down (Chk), if they went down in this frame (ChkTrg), or if they went down in this frame or are
   held and their repeat is due (ChkRep; Pad::updateRepeat in pc/input.cpp). They return 0 for a key without a button. A key that the game itself
   presses counts in all three. (On the PC ChkTrg tells when a button is let go, and ChkRep when it goes down.) */
// XBOX 0x000faf90 PC 0x004f8440
int GamePadChk(int port_no, int key)
{
    int rtv = 0;
    unsigned int pad;

    if (!is_disabled_key(key)) {
        pad = GamePadGetWork(key);
        if (pad) rtv = ((force_value.pad ? force_value.pad : force_value.is_force_mode ? 0 : sfPadGet(port_no)) & pad) == pad;
    }
    return rtv;
}

// XBOX 0x000fb000 PC 0x004f84a0
int GamePadChkTrg(int port_no, int key)
{
    int rtv = 0;
    unsigned int pad;

    if (!is_disabled_key(key)) {
        pad = GamePadGetWork(key);
        if (pad) rtv = ((force_value.pad ? force_value.pad : force_value.is_force_mode ? 0 : sfPadGetTrigger(port_no)) & pad) == pad;
    }
    return rtv;
}

// XBOX 0x000fb070 PC 0x004f8500
int GamePadChkRep(int port_no, int key)
{
    int rtv = 0;
    unsigned int pad;

    if (!is_disabled_key(key)) {
        pad = GamePadGetWork(key);
        if (pad) rtv = ((force_value.pad ? force_value.pad : force_value.is_force_mode ? 0 : sfPadGetRepeat(port_no)) & pad) == pad;
    }
    return rtv;
}

/* The same as ChkTrg, for a menu: keys the game presses do not count, and the left stick counts as the direction buttons (sfPadRead). */
// XBOX 0x000fb0e0 PC 0x004f8560
int GamePadChkTrgForMenu(int port_no, int key)
{
    int rtv = 0;
    unsigned int pad;

    if (!is_disabled_key(key)) {
        pad = GamePadGetWork(key);
        if (pad) rtv = (sfPadGetTriggerForMenu(port_no) & pad) == pad;
    }
    return rtv;
}

/* Returns the buttons that are down, for moving through a menu: a direction in its first frame, then after 16 frames in every second one. */
// XBOX 0x000fb130 PC 0x004f85a0
unsigned int GamePadGetRepForMenu(int port_no)
{
    unsigned int rtv = 0;
    unsigned int pad;
    static unsigned __int64 cnt = 0;

    if (sfPadGetTriggerForMenu(port_no)) cnt = 0;
    pad = sfPadGetForMenu(port_no);
    if (cnt == 0 || (cnt >= 16 && (cnt & 1) == 0)) rtv = pad;
    if (pad) cnt++;
    return rtv;
}

/* The sticks, -1 to 1. */
// XBOX 0x000fb1a0 PC 0x004f8610
float GamePadGetAnalogLX(int port_no)
{
    return force_value.analog_l_x != 0.0f ? force_value.analog_l_x
        : force_value.is_force_mode ? 0.0f : sfPadGetAnalogLX(port_no);
}

// XBOX 0x000fb1e0 PC 0x004f8660
float GamePadGetAnalogLY(int port_no)
{
    return force_value.analog_l_y != 0.0f ? force_value.analog_l_y
        : force_value.is_force_mode ? 0.0f : sfPadGetAnalogLY(port_no);
}

// XBOX 0x000fb220 PC 0x004f86b0
float GamePadGetAnalogRX(int port_no)
{
    return force_value.analog_r_x != 0.0f ? force_value.analog_r_x
        : force_value.is_force_mode ? 0.0f : sfPadGetAnalogRX(port_no);
}

// XBOX 0x000fb260 PC 0x004f8700
float GamePadGetAnalogRY(int port_no)
{
    float y = force_value.analog_r_y != 0.0f ? force_value.analog_r_y
        : force_value.is_force_mode ? 0.0f : sfPadGetAnalogRY(port_no);
    if (miscOptionGetPtr()->cam_reverse) y *= -1.0f;
    return y;
}

/* Gives a key its button, from game_pad_type. The PC's players can choose their own (pcPadReadConfig, not in the Xbox program). */
// XBOX 0x000fb2c0 PC 0x004f8780
void GamePadSet(int key, unsigned int val)
{
    if (key >= 0 && key < GAME_KEY_MAX) g_pad[key] = val;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
