/* sh4/game/misc/misc_keyconf.c: the buttons' screen of the options (misc_option.c calls KeyconfDrawMain in every frame while it is open).

   The Xbox has the PS2's screen, not the PC's, which lets the player choose every key. Here he chooses one of three ready-made layouts (type_a to
   type_c, which say what button each KEY_... of the game has), how he moves in the first-person view, and whether up and down are exchanged for its
   camera. A menu of three lines stands at the top left: up and down go to a line, left and right change its setting. The picture
   behind it (kcnf_DrawBg) is taken to be the controller, because lines go from places on it to the names of what the buttons and sticks do; which
   lines and names, the chosen line of the menu decides.

   The game's file calls the first-person part "fps". KeyConfMng holds the settings while the screen is open, and those from before beside them; when
   the player leaves, kcnf_ReflectToSystem puts the new ones into the options. Both ways out keep them: is_canceled is never set to 1. Whoever wants
   the old ones back says "No" to the question at the end of the options menu.

   The names of the functions, tables and fields are the developers' (the PS2 prototype has them), and so is MAX_KEY_NUM. Ours are put_mes, fade_in,
   fade_out, the names of the four structures, and the other #defines and enums.

   Not in the Xbox program, with their tables: the functions of the PC's key screen, now_action_no (PC 0x00517560), kcnf_IsChange (0x00517580),
   kcnf_DrawList (0x005176a0), kcnf_ConfRead (0x00517960), kcnf_ConfWrite (0x005179d0), kcnf_ConfDefault (0x00517a20) and pcKeyNameMessage
   (0x005188e0). The functions below fill the program from 0x119550 to the end of KeyconfDrawMain without a gap of more than 15 bytes. */
#include "game_misc.h"
#include "sf_message.h"
#include "game_message.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include <string.h>

#define KEYCONF_TEX FILE_SNAP_KCON              /* the file with the picture of the controller and the arrows beside its sticks */
#define KEY_TYPE_NUM 3
#define MAX_KEY_NUM (KEY_3LDK_CAM_RESET + 1)     /* the keys of a layout; the PC has three more keys behind them */
#define FADE_SPEED 8
/* The word kcnf_DrawBg hands to pcPrimDraw (sf_2d.c), without PRIM_TEXTURE. pcPrimDraw draws each list by the list's own kind and switches the
   texture on whenever it is given one; the word itself goes on to gsSetPrim, and what that does with the bits was not followed. */
#define PRIM_BG (PRIM_TRIANGLE | PRIM_UV)

/* the lines of the menu */
enum { MENU_TYPE, MENU_MOVE, MENU_CAM, MENU_NUM };
enum { ARROW_CAM, ARROW_MOVE };                  /* kind of kcnf_DrawArrow: beside the right stick, beside the left one */

/* texts of pack 0, named after the English ones */
enum {
    MES_BTN_LEFT_RIGHT = 0x88,                  /* a picture (0x13). That it shows the direction buttons, left and right, is taken from
                                                   its use beside the settings they change; the picture was not looked at */
    MES_BTN_ACTION,                             /* picture 90, which MessageChangeButtonIcon makes the button of KEY_ACTION */
    MES_INVESTIGATE = 0x107, MES_CANCEL_RUN, MES_MAP_MEMO = 0x10a, MES_PAUSE = 0x10c, MES_ITEM_INFO = 0x10e, MES_ITEM_SELECT, MES_USE_ITEM,
    MES_REAR_CAMERA = 0x112, MES_POSE, MES_MOVE_EVADE, MES_TYPE_A = 0x116, MES_TYPE_B, MES_TYPE_C,
    MES_BASIC_CONTROLS = 0x11c, MES_FPS_MOVE, MES_FPS_CAM,
    MES_ROTATE = 0x122, MES_SIDEWAYS, MES_NORMAL, MES_REVERSE
};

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
/* the steps of kcnf_tex_load */
#define TEX_STEP_LOAD 0
#define TEX_STEP_WAIT 1

typedef struct { unsigned int keys[MAX_KEY_NUM]; } GamePadType; /* the button (a bit) for each KEY_...; some have names, SF_PAD_... in sys_apps.h */
typedef struct { short x, y; } LinePoint;
typedef struct { int mes_id; short x, y; } KeyMes;
typedef struct {
    int pre_key_type, pre_cam_reverse, pre_cam_move;            /* 00 as it was when the screen was opened */
    int key_type, cam_reverse, cam_move;        /* 0c MiscOption.keyconf, cam_reverse and move_parallel */
    int fade_depth;                             /* 18 0: all to be seen, FADE_MAX: dark */
    unsigned char is_canceled;                  /* 1c 1: the old settings are to come back. Never set to anything but 0 */
} KeyConfMng;                                   /* 0x20 bytes */

/* The three layouts. B exchanges the buttons of KEY_CANCEL and KEY_USEITEM, C those of KEY_ACTION (and KEY_EVENT_TRG) and KEY_CANCEL. */
const GamePadType type_a = { {
    0x100, 0x200, 0x800, 0x10, 0x20, 4, 8, 0x2000, 0x1000, 0x4000, 0x8000, 0x400, 0x40, 0x10, 0x100, 0x80
} };
const GamePadType type_b = { {
    0x100, 0x400, 0x800, 0x10, 0x20, 4, 8, 0x2000, 0x1000, 0x4000, 0x8000, 0x200, 0x40, 0x10, 0x100, 0x80
} };
const GamePadType type_c = { {
    0x200, 0x100, 0x800, 0x10, 0x20, 4, 8, 0x2000, 0x1000, 0x4000, 0x8000, 0x400, 0x40, 0x10, 0x200, 0x80
} };
const GamePadType *game_pad_type[KEY_TYPE_NUM] = { &type_a, &type_b, &type_c };

/* Lines from a part of the controller's picture to its text; { -1, -1 } ends one. The names are those of the PS2's buttons (3KAKU, 4KAKU, MARU,
   BATSU: triangle, square, circle, cross), and the points are the PS2's too: they are the same in the PC program. */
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
/* the texts, for each layout; one with number 0 ends the list */
const KeyMes basic_mes_type_a[12] = {
    { MES_TYPE_A, 40, 128 }, { MES_INVESTIGATE, 372, 328 }, { MES_CANCEL_RUN, 372, 302 }, { MES_MAP_MEMO, 372, 184 }, { MES_PAUSE, 40, 292 },
    { MES_ITEM_INFO, 40, 250 }, { MES_ITEM_SELECT, 40, 340 }, { MES_USE_ITEM, 372, 220 }, { MES_POSE, 40, 168 }, { MES_REAR_CAMERA, 372, 136 },
    { MES_MOVE_EVADE, 40, 216 }, { 0 }
};
const KeyMes basic_mes_type_b[12] = {
    { MES_TYPE_B, 40, 128 }, { MES_INVESTIGATE, 372, 328 }, { MES_CANCEL_RUN, 372, 240 }, { MES_MAP_MEMO, 372, 184 }, { MES_PAUSE, 40, 292 },
    { MES_ITEM_INFO, 40, 250 }, { MES_ITEM_SELECT, 40, 340 }, { MES_USE_ITEM, 372, 282 }, { MES_POSE, 40, 168 }, { MES_REAR_CAMERA, 372, 136 },
    { MES_MOVE_EVADE, 40, 216 }, { 0 }
};
const KeyMes basic_mes_type_c[12] = {
    { MES_TYPE_C, 40, 128 }, { MES_INVESTIGATE, 372, 282 }, { MES_CANCEL_RUN, 372, 348 }, { MES_MAP_MEMO, 372, 184 }, { MES_PAUSE, 40, 292 },
    { MES_ITEM_INFO, 40, 250 }, { MES_ITEM_SELECT, 40, 340 }, { MES_USE_ITEM, 372, 220 }, { MES_POSE, 40, 168 }, { MES_REAR_CAMERA, 372, 136 },
    { MES_MOVE_EVADE, 40, 216 }, { 0 }
};
const KeyMes move_mes_circle[2] = { { MES_ROTATE, 40, 344 }, { 0 } };
const KeyMes move_mes_parallel[2] = { { MES_SIDEWAYS, 40, 344 }, { 0 } };
const KeyMes cam_mes_normal[2] = { { MES_NORMAL, 264, 352 }, { 0 } };
const KeyMes cam_mes_reverse[2] = { { MES_REVERSE, 264, 352 }, { 0 } };
const KeyMes *basic_mes_type[KEY_TYPE_NUM] = { basic_mes_type_a, basic_mes_type_b, basic_mes_type_c };
const KeyMes *move_mes_type[2] = { move_mes_circle, move_mes_parallel };
const KeyMes *cam_mes_type[2] = { cam_mes_normal, cam_mes_reverse };

const KeyMes menu_mes_tbl[MENU_NUM] = { { MES_BASIC_CONTROLS, 80, 38 }, { MES_FPS_MOVE, 80, 63 }, { MES_FPS_CAM, 80, 88 } };
static sfMenu main_menu;

/* The buttons of the layout count from now on (g_pad in game_pad.c), and the texts show them. */
// XBOX 0x00119550 PC 0x00517a90
void kcnf_GamePadSetKeyAssign(int type)
{
    const GamePadType *pad = game_pad_type[type];
    int i;
    for (i = 0; i < MAX_KEY_NUM; i++) GamePadSet(i, pad->keys[i]);
    MessageChangeButtonIcon();
}

/* a text with its shadow */
static __inline void put_mes(int mes_id, int x, int y, sfMessageColor col)
{
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePut(MES_PACK_COMMON, mes_id, x + 2, y + 2);
    sfMessageSetColor(col);
    MessagePut(MES_PACK_COMMON, mes_id, x, y);
}

/* "Exit", "Press" and the button, at the bottom right */
// XBOX 0x00119580
static void kcnf_DispInfo(KeyConfMng *mng)
{
    sfMessageSetAlpha(FADE_MAX - mng->fade_depth);
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    put_mes(MES_EXIT, 320, 380, SF_MES_COLOR_WHITE);
    put_mes(MES_PRESS, 376, 380, SF_MES_COLOR_WHITE);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, MES_BTN_ACTION, 432, 382);
}

// XBOX 0x00119630 PC 0x00517ac0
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

// XBOX 0x00119730 PC 0x00517bd0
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

/* The menu. The chosen line is red and has the picture of the left and right buttons beside it. */
// XBOX 0x001197a0 PC 0x00517c30
static void kcnf_MenuDisp(int selected, KeyConfMng *mng)
{
    int i;
    const KeyMes *tbl = menu_mes_tbl;

    sfMessageSetAlpha(FADE_MAX - mng->fade_depth);
    for (i = 0; i < sizeof(menu_mes_tbl) / sizeof(menu_mes_tbl[0]); tbl++, i++) {
        if (i == selected) {
            sfMessageSetColor(SF_MES_COLOR_GRAY);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x + 2, tbl->y + 2);
            sfMessageSetColor(SF_MES_COLOR_RED);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x, tbl->y);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            MessagePut(MES_PACK_COMMON, MES_BTN_LEFT_RIGHT, tbl->x - 24, tbl->y + 2);
        } else {
            sfMessageSetColor(SF_MES_COLOR_GRAY);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x + 2, tbl->y + 2);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            MessagePut(MES_PACK_COMMON, tbl->mes_id, tbl->x, tbl->y);
        }
    }
}

// XBOX 0x00119870 PC 0x00517cf0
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

/* The arrows beside a stick, 64 pixels large. */
// XBOX 0x001198f0
static void kcnf_DrawArrow(int kind, int x, int y)
{
    sgTexData *tex = sf2dGetTex(KEYCONF_TEX, 0);
    unsigned int cbp = sf2dGetCBP(KEYCONF_TEX, 0);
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
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&img, SF_2D_QUAD);
}

/* The whole screen in one color (a spot of 8 x 8 pixels of the texture), and the picture of the controller on it. */
// XBOX 0x00119a20
static void kcnf_DrawBg(void)
{
    sgTexData *tex = sf2dGetTex(KEYCONF_TEX, 0);
    unsigned int cbp = sf2dGetCBP(KEYCONF_TEX, 0);

    pcTexSet(tex, 0);
    pcTexSetClut(cbp, 0, 0);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 480.0f, 0.0f, 488.0f, 8.0f, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_MIX, PRIM_BG, TEST_NONE, 1, tex, -1.0f, -1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_640);
    pcPrimClear();
    pcPrimRect(208.0f, 132.0f, 442.0f, 416.0f, 200.0f, 20.0f, 434.0f, 304.0f, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_MIX, PRIM_BG, TEST_NONE, 1, tex, -1.0f, -1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_640);
}

/* ---------------------------------------------------------------- what is drawn for each line of the menu */

// XBOX 0x00119b30 PC 0x00517d70
static void draw_basic_handle(KeyConfMng *mng)
{
    int type = mng->key_type;
    kcnf_DrawLine(basic_line_v, sizeof(basic_line_v) / sizeof(basic_line_v[0]));
    kcnf_DrawKeyKind(basic_mes_type[type], mng->fade_depth);
}

// XBOX 0x00119b60
static void draw_fps_move(KeyConfMng *mng)
{
    int type = mng->cam_move;
    kcnf_DrawLine(move_line_v, sizeof(move_line_v) / sizeof(move_line_v[0]));
    kcnf_DrawArrow(ARROW_MOVE, 178, 270);
    kcnf_DrawKeyKind(move_mes_type[type], mng->fade_depth);
}

// XBOX 0x00119ba0
static void draw_fps_cam(KeyConfMng *mng)
{
    int type = mng->cam_reverse;
    kcnf_DrawLine(cam_line_v, sizeof(cam_line_v) / sizeof(cam_line_v[0]));
    kcnf_DrawArrow(ARROW_CAM, 236, 286);
    kcnf_DrawKeyKind(cam_mes_type[type], mng->fade_depth);
}

static __inline void kcnf_Draw(KeyConfMng *mng)
{
    static void (*draw[MENU_NUM])(KeyConfMng *) = { draw_basic_handle, draw_fps_move, draw_fps_cam };
    int id = sfMenuGetId(&main_menu);

    kcnf_DrawBg();
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    kcnf_MenuDisp(id, mng);
    draw[id](mng);
    kcnf_DispInfo(mng);
}

/* ---------------------------------------------------------------- the steps of the screen */

/* Loads the pictures. Returns 1 when they are there. */
// XBOX 0x00119be0
static int kcnf_tex_load(void)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case TEX_STEP_LOAD:
        if (sfFileLoadToAddr(KEYCONF_TEX, gamew.snap_texture_load_buffer) == 0) miscStepUp();
        break;
    case TEX_STEP_WAIT:
        if (sfFileWait(1) == 1) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

// XBOX 0x00119c40 PC 0x00517da0
static void kcnf_Init(KeyConfMng *mng, MiscOption *opt)
{
    memset(mng, 0, sizeof(KeyConfMng));
    mng->key_type = opt->keyconf;
    mng->cam_move = opt->move_parallel;
    mng->cam_reverse = opt->cam_reverse;
    mng->pre_key_type = opt->keyconf;
    mng->pre_cam_move = opt->move_parallel;
    mng->pre_cam_reverse = opt->cam_reverse;
    mng->fade_depth = FADE_MAX;
    kcnf_MenuInit();
    mng->is_canceled = 0;
}

/* These three change the setting of a line with left and right. */
// XBOX 0x00119ca0
static void kcnf_SelectType(KeyConfMng *mng)
{
    if (sfPadGetTriggerForMenu(0) & SF_PAD_LEFT) {
        mng->key_type = (mng->key_type + KEY_TYPE_NUM - 1) % KEY_TYPE_NUM;
        sfSeSysCallEx(SE_SELECT);
    } else if (sfPadGetTriggerForMenu(0) & SF_PAD_RIGHT) {
        mng->key_type = (mng->key_type + 1) % KEY_TYPE_NUM;
        sfSeSysCallEx(SE_SELECT);
    }
}

// XBOX 0x00119cf0
static void kcnf_SelectReverse(KeyConfMng *mng)
{
    if (sfPadGetTriggerForMenu(0) & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        mng->cam_reverse ^= 1;
        sfSeSysCallEx(SE_SELECT);
    }
}

// XBOX 0x00119d20
static void kcnf_SelectMove(KeyConfMng *mng)
{
    if (sfPadGetTriggerForMenu(0) & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        mng->cam_move ^= 1;
        sfSeSysCallEx(SE_SELECT);
    }
}

/* What the player does. Returns 1 when he leaves: both buttons do, and both keep what he has set. */
// XBOX 0x00119d50 PC 0x00517e60
static int kcnf_Select(KeyConfMng *mng)
{
    static void (*conf[MENU_NUM])(KeyConfMng *) = { kcnf_SelectType, kcnf_SelectMove, kcnf_SelectReverse };
    int rtv = 0;

    if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
        sfSeSysCallEx(SE_DECISION);
        rtv = 1;
    } else if (sfPadGetTrigger(0) & SF_PAD_CANCEL) {
        sfSeSysCallEx(SE_CANCEL);
        rtv = 1;
    } else {
        unsigned int trg = sfPadGetTriggerForMenu(0);

        if (trg & (SF_PAD_UP | SF_PAD_DOWN)) {
            sfMenuCmd cmd;
            if (trg & SF_PAD_UP) cmd = SF_MENU_UP;
            else if (trg & SF_PAD_DOWN) cmd = SF_MENU_DOWN;
            sfMenuHandle(&main_menu, cmd);
            sfSeSysCallEx(SE_SELECT);
        } else if (trg & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
            int id = sfMenuGetId(&main_menu);
            conf[id](mng);
        }
    }
    return rtv;
}

/* The settings of the screen become those of the options, and the layout counts from now on. */
// XBOX 0x00119e00 PC 0x00518680
static void kcnf_ReflectToSystem(KeyConfMng *mng, MiscOption *opt)
{
    if (mng->is_canceled) {
        kcnf_GamePadSetKeyAssign(mng->pre_key_type);
        opt->keyconf = mng->pre_key_type;
        opt->cam_reverse = mng->pre_cam_reverse;
        opt->move_parallel = mng->pre_cam_move;
        mng->is_canceled = 0;
    } else {
        kcnf_GamePadSetKeyAssign(mng->key_type);
        opt->keyconf = mng->key_type;
        opt->cam_reverse = mng->cam_reverse;
        opt->move_parallel = mng->cam_move;
    }
}

/* These two return 1 when they are done, after 16 frames. */
static __inline int fade_in(KeyConfMng *mng)
{
    int rtv = 0;

    mng->fade_depth -= FADE_SPEED;
    if (mng->fade_depth <= 0) {
        mng->fade_depth = 0;
        rtv = 1;
    }
    return rtv;
}

static __inline int fade_out(KeyConfMng *mng)
{
    int rtv = 0;

    mng->fade_depth += FADE_SPEED;
    if (mng->fade_depth >= FADE_MAX) {
        mng->fade_depth = FADE_MAX;
        rtv = 1;
    }
    return rtv;
}

// XBOX 0x00119e50 PC 0x00518740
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

    kcnf_Draw(mng);
    sfFilterAutoFadeSetCurrent(mng->fade_depth);
    return rtv;
}

static __inline int kcnf_Destruct(void)
{
    kcnf_MenuEnd();
    return 1;
}

/* One frame of the screen. Returns 1 when it is closed. */
// XBOX 0x00119f20 PC 0x00518830
int KeyconfDrawMain(MiscOption *opt)
{
    static KeyConfMng key_conf_mng;
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case KEYCONF_STEP_LOAD:
        if (kcnf_tex_load()) miscStepUp();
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
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
