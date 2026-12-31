/* sh4/game/misc/misc_keyconf.c: "Button Config", a screen of the options. On the PC it shows three pages of actions, each action with a key of the
   keyboard and a part of the game pad, which the player changes one by one.

   KeyconfDrawMain is called by misc_option.c in every frame while the screen is open; kcnf_Select does what the player wants. He works on a copy
   (KeyConfMng.conf). When he leaves, kcnf_ReflectToSystem writes input.ini with src/pc/input.cpp, which reads it again through drc.dll. An action is
   a number, ACT_...; its key and its part of the pad are places in the tables key_codes and pad_codes of input.cpp.

   The PS2 had three ready-made layouts instead and showed them beside a picture of its pad. Of that the PC only uses the first layout (type_a), which
   says what button each KEY_... of the game is. The drawing of lines and texts is left, but never called. */
#include "game_misc.h"
#include "sf_message.h"
#include "pc_input.h"
#include "game_message.h"
#include "sys_sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KEY_TYPE_NUM 3
#define PAGE_NUM 3
#define LINE_Y 70                               /* the first action's place, and from line to line */
#define LINE_H 24
#define KEY_WAIT 10                             /* frames, a third of a second: see kcnf_Select */

/* the lines' colors; red is in the lowest byte */
#define COL_CHOSEN  0x808080                    /* white */
#define COL_NORMAL  0x404040
#define COL_CHANGED 0x808000                    /* light blue: the player has changed this action */

/* the actions the player can set; named after their texts */
enum {
    ACT_FORWARD, ACT_BACKWARD, ACT_MOVE_LEFT, ACT_MOVE_RIGHT, ACT_TURN_LEFT, ACT_TURN_RIGHT, ACT_UP, ACT_DOWN, ACT_LEFT, ACT_RIGHT,
    ACT_ENTER, ACT_ACTION, ACT_CANCEL, ACT_SKIP_DEMO, ACT_PAUSE, ACT_READY_WEAPON, ACT_EVADE, ACT_REAR_CAMERA, ACT_RUN_WALK,
    ACT_SCRAP_BOOK, ACT_MAP, ACT_USE_ITEM, ACT_ITEM_INFO, ACT_CAM_LEFT, ACT_CAM_RIGHT, ACT_CAM_UP, ACT_CAM_DOWN, ACT_NUM
};
/* keys that cannot be chosen, by their place in key_codes; CODE_NONE: no key, or no part of the pad */
enum {
    CODE_NONE = -1, CODE_F1 = 0x3a, CODE_F2, CODE_F3, CODE_F4, CODE_F5, CODE_F6, CODE_F7, CODE_F8, CODE_F9, CODE_F10,
    CODE_DECIMAL = 0x52, CODE_F11 = 0x54, CODE_F12, CODE_DELETE = 0x80
};

/* kind of kcnf_DrawArrow */
#define ARROW_MOVE 1
/* the steps of KeyconfDrawMain */
#define KEYCONF_STEP_LOAD 0
#define KEYCONF_STEP_INIT 1
#define KEYCONF_STEP_MAIN 2
#define KEYCONF_STEP_END  3
/* the steps of kcnf_Main */
#define MAIN_STEP_INIT     0                    /* nothing to do */
#define MAIN_STEP_FADE_IN  1
#define MAIN_STEP_SELECT   2                    /* the player changes the settings */
#define MAIN_STEP_FADE_OUT 3

typedef struct { unsigned int keys[21]; } GamePadType;          /* the button (a bit) for each KEY_...; there are 19 of those. Some of the
                                                                   buttons have names, SF_PAD_... in sys_apps.h */
typedef struct { short x, y; } LinePoint;
typedef struct { int mes_id; short x, y; } KeyMes;
typedef struct { int keys[ACT_NUM], pads[ACT_NUM]; } PadConf;   /* places in key_codes and pad_codes, or CODE_NONE */
/* pre_...: as it was when the screen was opened */
typedef struct {
    int pre_key_type, pre_cam_reverse, pre_cam_move;            /* 000 */
    int key_type, cam_reverse, cam_move;        /* 00c on the PC this screen does not change them */
    PadConf conf;                               /* 018 PC only, the next too */
    PadConf pre_conf;                           /* 0f0 */
    int fade_depth;                             /* 1c8 0: all to be seen, FADE_MAX: dark */
    unsigned char is_canceled;                  /* 1cc the player does not want to keep the changes */
} KeyConfMng;                                   /* 0x1d0 bytes */

/* The three layouts. MiscOption.keyconf says which one counts; nothing on the PC changes it, so it is always the first. */
const GamePadType type_a = { {
    0x40, 0x10, 0x80, 0x400, 0x800, 4, 8, 0x1000, 0x4000, 0x2000, 0x8000, 0x20, 0x100, 0x200, 0x40, 0x2000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000
} };
const GamePadType type_b = { {
    0x40, 0x20, 0x80, 0x400, 0x800, 4, 8, 0x1000, 0x4000, 0x2000, 0x8000, 0x10, 0x100, 0x200, 0x40, 0x2000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000
} };
const GamePadType type_c = { {
    0x10, 0x40, 0x80, 0x400, 0x800, 4, 8, 0x1000, 0x4000, 0x2000, 0x8000, 0x20, 0x100, 0x200, 0x10, 0x2000, 0x10000, 0x20000, 0x40000, 0x80000, 0x100000
} };
const GamePadType *game_pad_type[KEY_TYPE_NUM] = { &type_a, &type_b, &type_c };

/* From here to cam_mes_type: the PS2's screen, never shown on the PC.
   Lines from a part of the pad's picture to its text (3KAKU, 4KAKU, MARU, BATSU: triangle, square, circle, cross) */
const LinePoint l_L2[4] = { { 208, 202 }, { 160, 176 }, { 144, 176 }, { -1, -1 } };
const LinePoint l_R[4] = { { 244, 320 }, { 160, 350 }, { 144, 350 }, { -1, -1 } };
const LinePoint l_L[4] = { { 220, 320 }, { 160, 350 }, { 144, 350 }, { -1, -1 } };
const LinePoint l_SELECT[4] = { { 194, 300 }, { 160, 264 }, { 144, 264 }, { -1, -1 } };
const LinePoint l_ANA_L[4] = { { 204, 274 }, { 160, 224 }, { 144, 224 }, { -1, -1 } };
const LinePoint l_R2[4] = { { 310, 202 }, { 352, 144 }, { 368, 144 }, { -1, -1 } };
const LinePoint l_3KAKU[4] = { { 310, 264 }, { 352, 192 }, { 368, 192 }, { -1, -1 } };
const LinePoint l_4KAKU[4] = { { 304, 286 }, { 352, 246 }, { 368, 246 }, { -1, -1 } };
const LinePoint l_MARU[4] = { { 324, 294 }, { 352, 312 }, { 368, 312 }, { -1, -1 } };
const LinePoint l_BATSU[4] = { { 310, 308 }, { 352, 350 }, { 368, 350 }, { -1, -1 } };
const LinePoint l_START[4] = { { 204, 320 }, { 160, 304 }, { 144, 304 }, { -1, -1 } };
const LinePoint l_ANA_R[4] = { { 280, 304 }, { 352, 336 }, { 368, 336 }, { -1, -1 } };
const LinePoint l_ANA_L_ARROW[4] = { { 208, 306 }, { 48, 336 }, { 48, 344 }, { -1, -1 } };
const LinePoint l_ANA_R_ARROW[4] = { { 266, 312 }, { 352, 336 }, { 368, 336 }, { -1, -1 } };
const LinePoint l_ANA_R_ARROW_FOR_CAM[4] = { { 262, 316 }, { 240, 360 }, { 256, 360 }, { -1, -1 } };
const LinePoint *basic_line_v[11] = { l_L2, l_R, l_L, l_SELECT, l_ANA_L, l_R2, l_3KAKU, l_4KAKU, l_MARU, l_BATSU, l_START };
const LinePoint *move_line_v[1] = { l_ANA_L_ARROW };
const LinePoint *cam_line_v[1] = { l_ANA_R_ARROW_FOR_CAM };
/* the texts, for each layout */
const KeyMes basic_mes_type_a[12] = {
    { 0x14f, 40, 128 }, { 0x140, 372, 328 }, { 0x141, 372, 302 }, { 0x143, 372, 184 }, { 0x145, 40, 292 }, { 0x147, 40, 250 },
    { 0x148, 40, 340 }, { 0x149, 372, 220 }, { 0x14c, 40, 168 }, { 0x14b, 372, 136 }, { 0x14d, 40, 216 }, { 0 },
};
const KeyMes basic_mes_type_b[12] = {
    { 0x150, 40, 128 }, { 0x140, 372, 328 }, { 0x141, 372, 240 }, { 0x143, 372, 184 }, { 0x145, 40, 292 }, { 0x147, 40, 250 },
    { 0x148, 40, 340 }, { 0x149, 372, 282 }, { 0x14c, 40, 168 }, { 0x14b, 372, 136 }, { 0x14d, 40, 216 }, { 0 },
};
const KeyMes basic_mes_type_c[12] = {
    { 0x151, 40, 128 }, { 0x140, 372, 282 }, { 0x141, 372, 348 }, { 0x143, 372, 184 }, { 0x145, 40, 292 }, { 0x147, 40, 250 },
    { 0x148, 40, 340 }, { 0x149, 372, 220 }, { 0x14c, 40, 168 }, { 0x14b, 372, 136 }, { 0x14d, 40, 216 }, { 0 },
};
const KeyMes move_mes_circle[2] = { { 0x15b, 40, 344 }, { 0 } };
const KeyMes move_mes_parallel[2] = { { 0x15c, 40, 344 }, { 0 } };
const KeyMes cam_mes_normal[2] = { { 0x15d, 264, 352 }, { 0 } };
const KeyMes cam_mes_reverse[2] = { { 0x15e, 264, 352 }, { 0 } };
const KeyMes *basic_mes_type[KEY_TYPE_NUM] = { basic_mes_type_a, basic_mes_type_b, basic_mes_type_c };
const KeyMes *move_mes_type[2] = { move_mes_circle, move_mes_parallel };
const KeyMes *cam_mes_type[2] = { cam_mes_normal, cam_mes_reverse };

const KeyMes menu_mes_tbl[1] = { { 0x27, 170, 18 } };           /* "Button Config" */

/* PC only from here on. The names of the keys, in the order of key_codes: from 0x16b "Esc" to 0x1fa "MediaSelect" */
int key_name_mes[144] = {
    0x16b, 0x16c, 0x16d, 0x16e, 0x16f, 0x170, 0x171, 0x172, 0x173, 0x174, 0x175, 0x176, 0x177, 0x178, 0x179, 0x17a,
    0x17b, 0x17c, 0x17d, 0x17e, 0x17f, 0x180, 0x181, 0x182, 0x183, 0x184, 0x185, 0x186, 0x187, 0x188, 0x189, 0x18a,
    0x18b, 0x18c, 0x18d, 0x18e, 0x18f, 0x190, 0x191, 0x192, 0x193, 0x194, 0x195, 0x196, 0x197, 0x198, 0x199, 0x19a,
    0x19b, 0x19c, 0x19d, 0x19e, 0x19f, 0x1a0, 0x1a1, 0x1a2, 0x1a3, 0x1a4, 0x1a5, 0x1a6, 0x1a7, 0x1a8, 0x1a9, 0x1aa,
    0x1ab, 0x1ac, 0x1ad, 0x1ae, 0x1af, 0x1b0, 0x1b1, 0x1b2, 0x1b3, 0x1b4, 0x1b5, 0x1b6, 0x1b7, 0x1b8, 0x1b9, 0x1ba,
    0x1bb, 0x1bc, 0x1bd, 0x1be, 0x1bf, 0x1c0, 0x1c1, 0x1c2, 0x1c3, 0x1c4, 0x1c5, 0x1c6, 0x1c7, 0x1c8, 0x1c9, 0x1ca,
    0x1cb, 0x1cc, 0x1cd, 0x1ce, 0x1cf, 0x1d0, 0x1d1, 0x1d2, 0x1d3, 0x1d4, 0x1d5, 0x1d6, 0x1d7, 0x1d8, 0x1d9, 0x1da,
    0x1db, 0x1dc, 0x1dd, 0x1de, 0x1df, 0x1e0, 0x1e1, 0x1e2, 0x1e3, 0x1e4, 0x1e5, 0x1e6, 0x1e7, 0x1e8, 0x1e9, 0x1ea,
    0x1eb, 0x1ec, 0x1ed, 0x1ee, 0x1ef, 0x1f0, 0x1f1, 0x1f2, 0x1f3, 0x1f4, 0x1f5, 0x1f6, 0x1f7, 0x1f8, 0x1f9, 0x1fa,
};
/* The names of a game pad's parts, in the order of pad_codes: the direction pad, the sticks, "Button00" to "Button31".
   BUG (original): pad_codes has one entry more, because button 15 stands in it twice. So each button from number 16 on is shown with the name of the
   next one, and number 31 with the text behind this table, "Move Forward". */
int pad_name_mes[44] = {
    0x10d, 0x114, 0x10e, 0x113, 0x119, 0x11a, 0x117, 0x118, 0x12a, 0x12b, 0x11b, 0x124, 0x1ff, 0x200, 0x201, 0x202,
    0x203, 0x204, 0x205, 0x206, 0x207, 0x208, 0x209, 0x20a, 0x20b, 0x20c, 0x20d, 0x20e, 0x20f, 0x210, 0x211, 0x212,
    0x213, 0x214, 0x215, 0x216, 0x217, 0x218, 0x219, 0x21a, 0x21b, 0x21c, 0x21d, 0x21e,
};
/* the actions' names, page by page, in the order of ACT_... */
int move_mes[10] = { 0x84, 0x85, 0x93, 0x94, 0x87, 0x86, 0x88, 0x89, 0x8a, 0x8b };        /* walking, and the menus' directions */
int action_mes[9] = { 0xf6, 0x8c, 0x8d, 0xf8, 0x8e, 0x8f, 0x90, 0x91, 0x92 };        /* "Enter", "Cancel", "Pause", and what Henry does */
int screen_mes[8] = { 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c };        /* the scrap book, the map, the items, the camera */
int *page_mes[PAGE_NUM] = { move_mes, action_mes, screen_mes };
int page_line_num[PAGE_NUM] = { 10, 9, 8 };

static sfMenu main_menu;
static PadConf def_conf;                        /* the settings that "Default" brings back */
static PadConf sys_conf = { 0 };                /* those in input.ini */
static int now_page = 0;
static int now_line = 0;                        /* after a page's actions come "Default" and "Exit" */
static int is_waiting = 0;                      /* 1: the next key pressed is taken for the chosen action */
static unsigned int wait_blink = 0;             /* 0 to 0x100, again and again: the chosen line gets dark and bright */
static int is_asking = 0;                       /* 1: the question whether to keep the changes stands on the screen */
static int unused_96c = 0;                      /* only ever set to 0 */

/* an action's number, counted through all pages */
static __inline int action_no(int page, int line)
{
    int i;
    for (i = 0; i < page; i++) line += page_line_num[i];
    return line;
}

// PC 0x00517560
static int now_action_no(void) { return action_no(now_page, now_line); }

/* Returns 1 if a key or a part of the pad is another than when the screen was opened. */
// PC 0x00517580
static int kcnf_IsChange(KeyConfMng *mng)
{
    int i;
    int rtv = 0;

    for (i = 0; i < ACT_NUM; i++) {
        if (mng->conf.keys[i] != mng->pre_conf.keys[i] || mng->conf.pads[i] != mng->pre_conf.pads[i]) rtv = 1;
    }
    return rtv;
}

static __inline void put_name(int mes_id, int x, int y, unsigned int col, sfMessageAlignRow align)
{
    sfMessageSetColorDirect(col);
    MessagePutAlign(MES_PACK_COMMON, mes_id, x, y, align, SF_MES_ALIGN_TOP);
}

static __inline void put_none(int x, int y, unsigned int col)
{
    char str[20];
    sfMessageSetColorDirect(col);
    sprintf(str, "\\h------");
    sfMessagePrint(dicSetStr(str), x, y);
}

/* Draws a page: in each line the key, the action, the part of the game pad; then "Default" and "Exit". The chosen line is brighter and stands 2 pixels
   higher and to the left; it pulses while the screen waits for a key. */
// PC 0x005176a0
static void kcnf_DrawList(KeyConfMng *mng)
{
    int i;
    int num = page_line_num[now_page];
    int ofs;
    unsigned int col;

    optDrawTri(120.0f, 25.0f, SF_MENU_LEFT, 1.0f, 0x80808080);
    optDrawTri(380.0f, 25.0f, SF_MENU_RIGHT, 1.0f, 0x80808080);

    for (i = 0; i < num; i++) {
        int no = action_no(now_page, i);
        int key = mng->conf.keys[no];
        int pad = mng->conf.pads[no];
        int pre_key = mng->pre_conf.keys[no];
        int pre_pad = mng->pre_conf.pads[no];

        if (i == now_line) {
            col = COL_CHOSEN;
            if (is_waiting) {
                int v = abs(wait_blink - 0x80);
                col = v << 16 | v << 8 | v;
            }
            ofs = 2;
        } else {
            col = COL_NORMAL;
            if (key != pre_key || pad != pre_pad) col = COL_CHANGED;
            ofs = 0;
        }

        if (key != CODE_NONE) put_name(key_name_mes[key], 150 - ofs, i * LINE_H + LINE_Y - ofs, col, SF_MES_ALIGN_RIGHT);
        else put_none(98 - ofs, i * LINE_H + LINE_Y - ofs, col);
        put_name(page_mes[now_page][i], 272 - ofs, i * LINE_H + LINE_Y - ofs, col, SF_MES_ALIGN_CENTER);
        if (pad != CODE_NONE) put_name(pad_name_mes[pad], 394 - ofs, i * LINE_H + LINE_Y - ofs, col, SF_MES_ALIGN_LEFT);
        else put_none(394 - ofs, i * LINE_H + LINE_Y - ofs, col);
    }

    if (num == now_line) {
        col = COL_CHOSEN;
        ofs = 2;
    } else {
        col = COL_NORMAL;
        ofs = 0;
    }
    put_name(MES_SET_DEFAULT, 272 - ofs, num * LINE_H + LINE_Y + LINE_H - ofs, col, SF_MES_ALIGN_CENTER);

    if (num + 1 == now_line) {
        col = COL_CHOSEN;
        ofs = 2;
    } else {
        col = COL_NORMAL;
        ofs = 0;
    }
    put_name(MES_EXIT, 272 - ofs, num * LINE_H + LINE_Y + LINE_H * 2 - ofs, col, SF_MES_ALIGN_CENTER);
}

/* These three pass the settings on to src/pc/input.cpp and back. */
// PC 0x00517960
static void kcnf_ConfRead(PadConf *conf)
{
    int keys[ACT_NUM], pads[ACT_NUM];
    int i;

    memset(pads, 0xff, sizeof(pads));
    memset(keys, 0xff, sizeof(keys));
    padConfigRead(keys, ACT_NUM, pads, ACT_NUM);
    for (i = 0; i < ACT_NUM; i++) {
        conf->keys[i] = keys[i];
        conf->pads[i] = pads[i];
    }
}

// PC 0x005179d0
static void kcnf_ConfWrite(PadConf conf)
{
    int keys[ACT_NUM], pads[ACT_NUM];
    memcpy(pads, conf.pads, sizeof(pads));
    memcpy(keys, conf.keys, sizeof(keys));
    padConfigWrite(keys, ACT_NUM, pads, ACT_NUM);
}

// PC 0x00517a20
static void kcnf_ConfDefault(PadConf *conf)
{
    int keys[ACT_NUM], pads[ACT_NUM];
    int i;

    memset(pads, 0xff, sizeof(pads));
    memset(keys, 0xff, sizeof(keys));
    padConfigDefault(keys, ACT_NUM, pads, ACT_NUM);
    for (i = 0; i < ACT_NUM; i++) {
        conf->keys[i] = keys[i];
        conf->pads[i] = pads[i];
    }
}

static __inline void kcnf_ConfSet(PadConf *dst, PadConf src) { *dst = src; }

/* The buttons of the layout count from now on (g_pad in game_pad.c). Which key of the keyboard is which button is another matter: pcPadReadConfig. */
// PC 0x00517a90
void kcnf_GamePadSetKeyAssign(int type)
{
    const GamePadType *pad = game_pad_type[type];
    int i;
    for (i = 0; i < 21; i++) GamePadSet(i, pad->keys[i]);
    MessageChangeButtonIcon();
}

/* Draws lines from point to point; { -1, -1 } ends one. Never called on the PC, like kcnf_DrawKeyKind and draw_basic_handle below. */
// PC 0x00517ac0
static void kcnf_DrawLine(const LinePoint **line, int num)
{
    static sf2dLine img;
    static char flag = 0;
    int i;
    const LinePoint *l;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_LINE);
        sf2dSetPrim(&img, SF_2D_LINE, PRIM_GOURAUD);
        sf2dLineSetColor(&img, 0x80608080, 0x80608080);
        flag++;
    }
    for (i = 0; i < num; i++) {
        l = line[i];
        while (l[0].x != -1 && l[0].y != -1 && l[1].x != -1 && l[1].y != -1) {
            sf2dLineSetXY(&img, l[0].x, l[0].y, l[1].x, l[1].y);
            sf2dDraw(&img, SF_2D_LINE);
            l++;
        }
    }
}

// PC 0x00517bd0
static void kcnf_MenuInit(void)
{
    int i;

    sfMenuConstruct(&main_menu);
    for (i = 0; i < sizeof(menu_mes_tbl) / sizeof(menu_mes_tbl[0]); i++) {
        _sfMenuObjRect rect;
        rect.x = menu_mes_tbl[i].x;
        rect.y = menu_mes_tbl[i].y;
        rect.w = 64;
        rect.h = 16;
        sfMenuAdd(&main_menu, rect);
    }
}

static __inline void kcnf_MenuEnd(void) { sfMenuDestruct(&main_menu); }

/* The title, in red as selected is always 0, and which of the three pages this is. */
// PC 0x00517c30
static void kcnf_MenuDisp(int selected, KeyConfMng *mng)
{
    int i;
    const KeyMes *tbl = menu_mes_tbl;
    char str[12];

    sfMessageSetAlpha(FADE_MAX - mng->fade_depth);
    for (i = 0; i < sizeof(menu_mes_tbl) / sizeof(menu_mes_tbl[0]); i++, tbl++) {
        if (i == selected) {
            sfMessageSetColor(SF_MES_COLOR_GRAY);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x + 2, tbl->y + 2);
            sfMessageSetColor(SF_MES_COLOR_RED);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x, tbl->y);
        } else {
            sfMessageSetColor(SF_MES_COLOR_GRAY);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x + 2, tbl->y + 2);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x, tbl->y);
        }
    }
    sprintf(str, "\\h%d/3", now_page + 1);
    sfMessagePrint(dicSetStr(str), 335, 21);
}

// PC 0x00517cf0
static void kcnf_DrawKeyKind(const KeyMes *mes, int fade)
{
    int i;

    sfMessageSetAlpha(FADE_MAX - fade);
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    for (i = 0; mes[i].mes_id; i++) {
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, mes[i].mes_id, mes[i].x + 2, mes[i].y + 2);
        sfMessageSetColor(SF_MES_COLOR_WHITE);
        MessagePut(MES_PACK_COMMON, mes[i].mes_id, mes[i].x, mes[i].y);
    }
}

/* An arrow beside a stick of the pad; ARROW_MOVE: the left one, else the right one (the Xbox version draws both). Never called, so the PC program does
   not have it. ORDER: it stands here for its img, which the program has (docs/evidence.md). 0xf000f1eb is the PS2 prototype's number of
   snap_kcon.bin, the file that the Xbox's function takes too. On the PC that file is FILE_SNAP_KCON, and 0xf000f1eb is snap_kyoten.bin. */
static void kcnf_DrawArrow(int kind, int x, int y)
{
    sgTexData *tex = sf2dGetTex(0xf000f1eb, 0);
    unsigned int cbp = sf2dGetCBP(0xf000f1eb, 0);
    static sf2dQuad img;
    static char flag = 0;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }
    if (kind == ARROW_MOVE) sf2dQuadSetUV(&img, 64, 160, 128, 224);
    else sf2dQuadSetUV(&img, 0, 160, 64, 224);
    sf2dQuadSetXYWH(&img, (float)x, (float)y, 64.0f, 64.0f);
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp & 0xffff, 0);
    sf2dDraw(&img, SF_2D_QUAD);
}

static int unused_108f974[3] = { 0 };           /* STAND-IN: 12 bytes that nothing uses; what stood here is not known (docs/evidence.md) */

// PC 0x00517d70
static void draw_basic_handle(KeyConfMng *mng)
{
    int type = mng->key_type;
    kcnf_DrawLine(basic_line_v, sizeof(basic_line_v) / sizeof(basic_line_v[0]));
    kcnf_DrawKeyKind(basic_mes_type[type], mng->fade_depth);
}

/* Never called on the PC, so the compiler left out all but its table. */
static void kcnf_Draw(KeyConfMng *mng)
{
    static void (*draw[1])(KeyConfMng *) = { draw_basic_handle };
    draw[sfMenuGetId(&main_menu)](mng);
}

// PC 0x00517da0
static void kcnf_Init(KeyConfMng *mng, MiscOption *opt)
{
    memset(mng, 0, sizeof(KeyConfMng));
    mng->key_type = opt->keyconf;
    mng->cam_move = opt->move_parallel;
    mng->cam_reverse = opt->cam_reverse;
    mng->pre_key_type = opt->keyconf;
    mng->pre_cam_move = opt->move_parallel;
    mng->pre_cam_reverse = opt->cam_reverse;
    kcnf_ConfRead(&sys_conf);
    kcnf_ConfSet(&mng->conf, sys_conf);
    kcnf_ConfSet(&mng->pre_conf, sys_conf);
    kcnf_ConfDefault(&def_conf);
    mng->fade_depth = FADE_MAX;
    kcnf_MenuInit();
    mng->is_canceled = 0;
}

/* Two actions that may have the same key: Enter and Action; Cancel and Run/Walk; any two of Cancel, Pause and Skip Demo. */
#define MAY_SHARE(no, i) \
    (((no) == ACT_CANCEL && ((i) == ACT_PAUSE || (i) == ACT_SKIP_DEMO || (i) == ACT_RUN_WALK)) \
    || ((no) == ACT_PAUSE && ((i) == ACT_CANCEL || (i) == ACT_SKIP_DEMO)) \
    || ((no) == ACT_SKIP_DEMO && ((i) == ACT_PAUSE || (i) == ACT_CANCEL)) \
    || ((no) == ACT_ENTER && (i) == ACT_ACTION) || ((no) == ACT_RUN_WALK && (i) == ACT_CANCEL) || ((no) == ACT_ACTION && (i) == ACT_ENTER))

/* counts down to 0 */
static __inline void count_down(int *cnt)
{
    if (*cnt > 0) (*cnt)--;
    else *cnt = 0;
}

/* What the player does. Returns 1 when he leaves the screen; is_canceled then says that the old settings are to stay. The changes do not count yet
   on this screen itself: until he leaves, its keys are the old ones. */
// PC 0x00517e60
static int kcnf_Select(KeyConfMng *mng)
{
    /* If the key just chosen for an action is this screen's "Cancel", "Enter", "Move Left" or "Move Right", that does nothing here for KEY_WAIT
       frames. The four directions are not held back. */
    static int cancel_wait = 0, enter_wait = 0, left_wait = 0, right_wait = 0;
    int rtv = 0;
    unsigned int trg = sfPadGetTriggerForMenu(0);
    unsigned int rep = GamePadGetRepForMenu(0);
    int key_cancel = mng->pre_conf.keys[ACT_CANCEL];
    int key_enter = mng->pre_conf.keys[ACT_ENTER];
    int key_left = mng->pre_conf.keys[ACT_MOVE_LEFT];
    int key_right = mng->pre_conf.keys[ACT_MOVE_RIGHT];
    int pad_cancel = mng->pre_conf.pads[ACT_CANCEL];
    int pad_enter = mng->pre_conf.pads[ACT_ENTER];
    int pad_left = mng->pre_conf.pads[ACT_MOVE_LEFT];
    int pad_right = mng->pre_conf.pads[ACT_MOVE_RIGHT];

    count_down(&cancel_wait);
    count_down(&enter_wait);
    count_down(&left_wait);
    count_down(&right_wait);

    /* "Do you want to change the options?" "Cancel" goes back to the pages */
    if (is_asking) {
        if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
            is_asking = 0;
            sfSeSysCallEx(SE_CANCEL);
        } else if (MessageStatusCheck() == MES_STATUS_SELECT_END) {
            int sel = MessageNowSelect();
            if (sel == MES_ANSWER_NO) {
                mng->is_canceled = 1;
                is_asking = 0;
                rtv = 1;
            } else if (sel == MES_ANSWER_YES) {
                is_asking = 0;
                rtv = 1;
            }
        }

    /* the next key or part of the pad is for the chosen action */
    } else if (is_waiting) {
        int key = pcPadWhichKey();
        int pad = pcPadWhichPad();
        wait_blink += 5;
        if (wait_blink > 0x100) wait_blink = 0;

        /* a key serves one action only, but for MAY_SHARE: it is taken from the others, which then have none */
        if (key != CODE_NONE && key != CODE_DELETE && key != CODE_DECIMAL && key != CODE_F1 && key != CODE_F2 && key != CODE_F3 && key != CODE_F4
            && key != CODE_F5 && key != CODE_F6 && key != CODE_F7 && key != CODE_F8 && key != CODE_F9 && key != CODE_F10 && key != CODE_F11
            && key != CODE_F12) {
            int no = now_action_no();
            int i;
            int num = action_no(PAGE_NUM, 0);   /* all actions */

            for (i = 0; i < num; i++) {
                if (key == mng->conf.keys[i]) {
                    if (MAY_SHARE(no, i)) continue;
                    mng->conf.keys[i] = CODE_NONE;
                }
            }
            if (key == key_cancel) cancel_wait = KEY_WAIT;
            if (key == key_enter) enter_wait = KEY_WAIT;
            if (key == key_left) left_wait = KEY_WAIT;
            if (key == key_right) right_wait = KEY_WAIT;
            if (key != mng->conf.keys[no]) mng->conf.keys[no] = key;
            is_waiting = 0;
            sfSeSysCallEx(SE_DECISION);
        }

        /* the same for the pad */
        if (pad != CODE_NONE) {
            int no = now_action_no();
            int i;
            int num = action_no(PAGE_NUM, 0);   /* all actions */

            for (i = 0; i < num; i++) {
                if (pad == mng->conf.pads[i]) {
                    if (MAY_SHARE(no, i)) continue;
                    mng->conf.pads[i] = CODE_NONE;
                }
            }
            if (pad == pad_cancel) cancel_wait = KEY_WAIT;
            if (pad == pad_enter) enter_wait = KEY_WAIT;
            if (pad == pad_left) left_wait = KEY_WAIT;
            if (pad == pad_right) right_wait = KEY_WAIT;
            if (pad != mng->conf.pads[no]) mng->conf.pads[no] = pad;
            is_waiting = 0;
            sfSeSysCallEx(SE_DECISION);
        }

    /* the pages */
    } else {
        wait_blink = 0;

        /* Right or "Move Right" (R1): the next page; Left or "Move Left" (L1): the one before */
        if ((right_wait == 0 && (trg & SF_PAD_R1)) || (trg & SF_PAD_RIGHT)) {
            now_line = 0;
            if (now_page < PAGE_NUM - 1) now_page++;
            else now_page = 0;
            sfSeSysCallEx(SE_PAGE_TURN);
        } else if ((left_wait == 0 && (trg & SF_PAD_L1)) || (trg & SF_PAD_LEFT)) {
            now_line = 0;
            if (now_page > 0) now_page--;
            else now_page = PAGE_NUM - 1;
            sfSeSysCallEx(SE_PAGE_TURN);
        }

        /* wheel, up, down or the pointer choose the line */
        if (mouseWheelDown() || (rep & SF_PAD_DOWN)) {
            if (now_line < page_line_num[now_page] + 1) {
                now_line++;
                sfSeSysCallEx(SE_SELECT);
            }
        } else if (mouseWheelUp() || (rep & SF_PAD_UP)) {
            if (now_line > 0) {
                now_line--;
                sfSeSysCallEx(SE_SELECT);
            }
        } else if (mouseMoved()) {
            int pre_line = now_line;
            int line = now_line;
            int i;
            _sfMenuObjRect area;

            area.x = 0;
            area.y = LINE_Y;
            area.w = 512;
            area.h = LINE_H;
            for (i = 0; i < page_line_num[now_page]; i++) {
                if (mouseInArea(&area)) line = i;
                area.y += LINE_H;
            }
            area.y += LINE_H;                   /* an empty line before "Default" and "Exit" */
            for (i = page_line_num[now_page]; i < page_line_num[now_page] + 2; i++) {
                if (mouseInArea(&area)) line = i;
                area.y += LINE_H;
            }
            if (line != pre_line) {
                now_line = line;
                sfSeSysCallEx(SE_SELECT);
            }
        }

        /* "Enter" takes the chosen line */
        if (enter_wait == 0 && GamePadChkTrg(0, PC_KEY_ENTER)) {
            if (now_line == page_line_num[now_page]) {
                kcnf_ConfSet(&mng->conf, def_conf);
            } else if (now_line == page_line_num[now_page] + 1) {
                if (kcnf_IsChange(mng)) {
                    MessageSubtitlesPut(MES_PACK_COMMON, MES_CHANGE_OK);
                    is_asking = 1;
                } else {
                    rtv = 1;
                }
                sfSeSysCallEx(SE_DECISION);
            } else {
                is_waiting = 1;
            }
        }

        /* The left mouse button: on one of the two arrows it turns the page; anywhere else it takes the chosen line, also beside it. */
        if (mouseLeftPressed()) {
            _sfMenuObjRect left, right;

            left.x = 110;
            left.y = 25;
            left.w = 24;
            left.h = 24;
            right.x = 375;
            right.y = 25;
            right.w = 24;
            right.h = 24;
            if (mouseInArea(&left)) {
                if (now_page > 0) {
                    now_page--;
                    now_line = 0;
                } else {
                    now_page = PAGE_NUM - 1;
                    now_line = 0;
                }
                sfSeSysCallEx(SE_PAGE_TURN);
            } else if (mouseInArea(&right)) {
                if (now_page < PAGE_NUM - 1) {
                    now_page++;
                    now_line = 0;
                } else {
                    now_page = 0;
                    now_line = 0;
                }
                sfSeSysCallEx(SE_PAGE_TURN);
            } else if (now_line == page_line_num[now_page]) {
                kcnf_ConfSet(&mng->conf, def_conf);
            } else if (now_line == page_line_num[now_page] + 1) {
                if (kcnf_IsChange(mng)) {
                    MessageSubtitlesPut(MES_PACK_COMMON, MES_CHANGE_OK);
                    is_asking = 1;
                } else {
                    rtv = 1;
                }
                sfSeSysCallEx(SE_DECISION);
            } else {
                is_waiting = 1;
                sfSeSysCallEx(SE_DECISION);
            }
        }

        /* "Cancel" leaves, like "Exit" */
        if (mouseRightPressed() || (cancel_wait == 0 && (sfPadGetTrigger(0) & SF_PAD_CANCEL))) {
            if (kcnf_IsChange(mng)) {
                MessageSubtitlesPut(MES_PACK_COMMON, MES_CHANGE_OK);
                is_asking = 1;
            } else {
                rtv = 1;
            }
            sfSeSysCallEx(SE_CANCEL);
        }
    }
    return rtv;
}

/* The new settings count from now on; if the player does not want them, the old ones are written again. */
// PC 0x00518680
static void kcnf_ReflectToSystem(KeyConfMng *mng, MiscOption *opt)
{
    if (mng->is_canceled) {
        kcnf_GamePadSetKeyAssign(mng->pre_key_type);
        opt->keyconf = mng->pre_key_type;
        opt->cam_reverse = mng->pre_cam_reverse;
        opt->move_parallel = mng->pre_cam_move;
        sys_conf = mng->pre_conf;
        kcnf_ConfWrite(mng->pre_conf);
        pcPadReadConfig();
        mng->is_canceled = 0;
    } else {
        kcnf_GamePadSetKeyAssign(mng->key_type);
        opt->keyconf = mng->key_type;
        opt->cam_reverse = mng->cam_reverse;
        opt->move_parallel = mng->cam_move;
        sys_conf = mng->conf;
        kcnf_ConfWrite(mng->conf);
        pcPadReadConfig();
    }
}

/* These two return 1 when they are done, after 16 frames. */
static __inline int fade_in(KeyConfMng *mng)
{
    int rtv = 0;

    mng->fade_depth -= 8;
    if (mng->fade_depth <= 0) {
        mng->fade_depth = 0;
        rtv = 1;
    }
    return rtv;
}

static __inline int fade_out(KeyConfMng *mng)
{
    int rtv = 0;

    mng->fade_depth += 8;
    if (mng->fade_depth >= FADE_MAX) {
        mng->fade_depth = FADE_MAX;
        rtv = 1;
    }
    return rtv;
}

// PC 0x00518740
static int kcnf_Main(KeyConfMng *mng, MiscOption *opt)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case MAIN_STEP_INIT:                        /* nothing to do */
        miscStepUp();
    /* fall through */
    case MAIN_STEP_FADE_IN:
        if (fade_in(mng)) miscStepUp();
        break;
    case MAIN_STEP_SELECT:
        if (kcnf_Select(mng)) miscStepUp();
        break;
    case MAIN_STEP_FADE_OUT:
        if (fade_out(mng)) {
            kcnf_ReflectToSystem(mng, opt);
            rtv = 1;
        }
        break;
    }
    miscStepPop();

    pcOptionBgDraw();
    if (!is_asking) {
        kcnf_MenuDisp(0, mng);
        sfMessageSetAlpha(FADE_MAX - mng->fade_depth);
        sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        kcnf_DrawList(mng);
    }
    sfFilterAutoFadeSetCurrent(mng->fade_depth);
    return rtv;
}

static __inline int kcnf_Destruct(void)
{
    kcnf_MenuEnd();
    return 1;
}

/* One frame of the screen. Returns 1 when it is closed. */
// PC 0x00518830
int KeyconfDrawMain(MiscOption *opt)
{
    static KeyConfMng key_conf_mng;
    int rtv = 0;

    unused_96c = 0;
    miscStepPush();
    switch (miscStepGet()) {
    case KEYCONF_STEP_LOAD:
        if (pcOptionTexLoad()) miscStepUp();
        break;
    case KEYCONF_STEP_INIT:
        kcnf_Init(&key_conf_mng, opt);
        miscStepUp();
        break;
    case KEYCONF_STEP_MAIN:
        if (kcnf_Main(&key_conf_mng, opt)) miscStepUp();
        break;
    case KEYCONF_STEP_END:
        if (kcnf_Destruct()) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

/* Returns the number of the text with the name of the key that opens the scrapbook. sf_message.c writes it where a text has picture 2.
   BUG (original): without a test for CODE_NONE. If the player has given that key to another action and none to the scrapbook, the word in front of
   the table is taken for the number of a text, and far outside of the texts something is read. */
// PC 0x005188e0
int pcKeyNameMessage(void)
{
    kcnf_ConfRead(&sys_conf);
    return key_name_mes[sys_conf.keys[ACT_SCRAP_BOOK]];
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
