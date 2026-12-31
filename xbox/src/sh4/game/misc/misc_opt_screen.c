/* sh4/game/misc/misc_opt_screen.c: two screens for the options menu (misc_option.c): brightness and contrast, and the place of the picture on
   a television.

   Brightness and contrast: the player sees four bars that go from full strength to black (red, green, blue, white), a red line across them near the
   dark end, and "Adjust so that only the portion under the red line is black". Under that stand two values from 1 to 8, "Default" and "Exit", each
   with the picture of its button: left and right change the brightness, up and down the contrast. There is no line to choose, as there is on the PC,
   and the PC's gamma screen does not exist here.

   Every change shows at once: brightness and contrast go to the system, which draws the finished picture with them (DrawToDisp, raster.c, 0x1577b0).
   OptBrightness puts the values into the options, however the player leaves: here Cancel does the same as "Exit". Only a "No" to the question at
   the end of the menu brings the old values back.

   OptBrightness and OptScreenPos are called in every frame until they return 1. Each has three steps (begin, main, end), and its main part has
   three of its own (fade in, the player, fade out).
   The second screen is whole, but the menu has no line that leads to it (change_brightness is the only one of the two that is in its tables). */
#include "game_misc.h"
#include "sf_message.h"
#include "sg_math.h"
#include "sys_env.h"
#include "game_message.h"
#include "sg_dma.h"
#include "sys_sound.h"
#include <stdio.h>

/* texts of pack 0 */
enum {
    MES_ADJUST = 0x50,                          /* "Adjust so that only the portion under the red line is black." */
    MES_BTN_DEFAULT = 0x7a,                     /* the picture of the button that sets the default values, SF_PAD_DEFAULT */
    MES_BTN_UP_DOWN = 0x87,                     /* pictures of the direction buttons */
    MES_BTN_LEFT_RIGHT,
    MES_CONTRAST = 0x115
};
enum { GRAD_RED, GRAD_GREEN, GRAD_BLUE, GRAD_WHITE };                           /* the bars of the test picture */

#define LEVEL_MIN 1                             /* brightness and contrast */
#define LEVEL_MAX 8
#define LEVEL_DEFAULT 5                         /* for both, as in def_option (misc_option.c); on the PC 4 */
#define OFS_MAX 16                              /* the place of the picture, to each side */
#define FADE_SPEED 8

/* the layout, in pixels of the PS2's 512 x 448 screen */
#define NAME_X 64
#define BTN_X 192                               /* the picture of the buttons that change the value */
#define VALUE_X 224
#define BTN_DEFAULT_X 162
#define LINE_Y 336                              /* the first line, and from line to line */
#define LINE_H 24
#define EXIT_X 320
#define PRESS_X 376
#define BTN_EXIT_X 432
#define EXIT_Y 380

/* the steps of OptBrightness and OptScreenPos */
#define SCREEN_STEP_BEGIN 0
#define SCREEN_STEP_MAIN  1
#define SCREEN_STEP_END   2
/* the steps of OptBrightnessMain and OptScreenPosMain */
#define MAIN_STEP_FADE_IN  0
#define MAIN_STEP_HANDLE   1                    /* the player changes the values */
#define MAIN_STEP_FADE_OUT 2

#define GRAD_STEPS 32
#define COL_RGBA(r, g, b, a) ((a) << 24 | (b) << 16 | (g) << 8 | (r))

typedef struct {
    int ofs_x, ofs_y;                           /* 00 the place of the picture */
    int brightness, contrast;                   /* 08 LEVEL_MIN to LEVEL_MAX */
    int pre_ofs_x, pre_ofs_y;                   /* 10 the values from before, for OptBrightnessCanceled and OptScreenCanceled */
    int pre_brightness, pre_contrast;           /* 18 */
    int is_canceled;                            /* 20 never set to anything but 0: nothing is taken back here */
} ScrInfo;

int fade_depth = FADE_MAX;                      /* how dark the screen is */
static ScrInfo scr_info = { 0 };
int mes_num[10] = { 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };       /* the texts "0" to "9" */
/* What the levels mean to the system; level 0 is not used. 0x80 leaves the picture as it is in both: level 6 of the brightness, level 7 of the
   contrast (DrawToDisp, 0x1577b0: below it the picture gets darker, above it brighter). The values of the levels 1 to 8 are lower than the PC's,
   where 0x80 is level 4 in both. */
static const unsigned char bri_tbl[9] = { 0x7c, 0x6c, 0x70, 0x74, 0x78, 0x7c, 0x80, 0x84, 0x88 };
static const unsigned char cont_tbl[9] = { 0x60, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90 };

/* a text with its shadow */
static __inline void put_mes(int mes_id, int x, int y, sfMessageColor col)
{
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePut(MES_PACK_COMMON, mes_id, x + 2, y + 2);
    sfMessageSetColor(col);
    MessagePut(MES_PACK_COMMON, mes_id, x, y);
}

/* the picture of a button; it stands two pixels lower than a text of the same line.
   MATCH: the last button of OptBrightnessDispInfo and of OptScreenDispInfo, the one for KEY_ACTION, is written out as two lines and not put
   through this function: with put_btn there the first has 626 bytes where the program has 625 and the second 439 where it has 443. */
static __inline void put_btn(int mes_id, int x, int y)
{
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, mes_id, x, y + 2);
}

// XBOX 0x001229a0 PC 0x005212a0
void OptBrightnessToSystem(int level)
{
    if (level >= LEVEL_MIN && level <= LEVEL_MAX) sfSysEnvSetBright(bri_tbl[level]);
}

// XBOX 0x001229c0 PC 0x005212c0
void OptContrastToSystem(int level)
{
    if (level >= LEVEL_MIN && level <= LEVEL_MAX) sfSysEnvSetContrast(cont_tbl[level]);
}

/* The PC's gammaSet (PC 0x005212e0) is not in the Xbox program: draw_grad follows directly behind OptContrastToSystem. */

/* ---------------------------------------------------------------- brightness and contrast */

/* a bar of 33 steps, each h high, from full strength at the top to black. kind: GRAD_... */
static __inline void one_grad(int kind, int x, int y, int w, int h)
{
    int i;

    for (i = 0; i <= GRAD_STEPS; i++) {
        unsigned char v = 128 - i * 128 / GRAD_STEPS;
        unsigned int col;

        switch (kind) {
        case GRAD_RED: col = COL_RGBA(v, 0, 0, 0x80); break;
        case GRAD_GREEN: col = COL_RGBA(0, v, 0, 0x80); break;
        case GRAD_BLUE: col = COL_RGBA(0, 0, v, 0x80); break;
        case GRAD_WHITE: col = COL_RGBA(v, v, v, 0x80); break;
        }
        pcPrimRect((float)x, (float)(y + i * h), (float)(x + w), (float)(y + (i + 1) * h), 1.0f, 1.0f, 1.0f, 1.0f, col, col);
    }
}

/* The test picture: four bars, 264 pixels high, and at y 239 and 240 a red line, where they are nearly black. The line leaves out the middle of each
   bar, so that the player can compare what lies above and below it. */
// XBOX 0x001229e0 PC 0x005215d0
static void draw_grad(void)
{
    static float line_x[5][2] = { { 0.0f, 32.0f }, { 96.0f, 160.0f }, { 224.0f, 288.0f }, { 352.0f, 416.0f }, { 480.0f, 512.0f } };
    static sf2dLine border;
    static sf2dQuad img;
    static char flag = 0;
    int i;
    int w = sfSysEnvDrawBufferWidth();

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&img, 0x80000000, 0x80000000, 0x80000000, 0x80000000);
        sf2dConstruct(&border, SF_2D_LINE);
        sf2dLineSetColor(&border, 0x80000080, 0x80000080);
        flag++;
    }
    sf2dDraw(&img, SF_2D_QUAD);                 /* black behind it all */
    sgDmaDrawPathWait();

    w = sfSysEnvDrawBufferWidth() / 4;
    pcPrimClear();
    one_grad(GRAD_RED, 0, 0, w, 8);
    one_grad(GRAD_GREEN, w, 0, w, 8);
    one_grad(GRAD_BLUE, w * 2, 0, w, 8);
    one_grad(GRAD_WHITE, w * 3, 0, w, 8);
    pcPrimDraw(ALPHA_COPY_80, PRIM_SPRITE, TEST_ALL, 0, 0, 1.0f, 1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_PS2);

    for (i = 0; i < sizeof(line_x) / sizeof(line_x[0]); i++) {
        sf2dLineSetXY(&border, line_x[i][0], 239.0f, line_x[i][1], 239.0f);
        sf2dDraw(&border, SF_2D_LINE);
        sf2dLineSetXY(&border, line_x[i][0], 240.0f, line_x[i][1], 240.0f);
        sf2dDraw(&border, SF_2D_LINE);
    }
}

/* the texts, the values and the pictures of the buttons */
// XBOX 0x00122d60 PC 0x00521980
static void OptBrightnessDispInfo(void)
{
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(FADE_MAX - fade_depth);
    put_mes(MES_ADJUST, 48, 272, SF_MES_COLOR_WHITE);

    put_mes(MES_BRIGHTNESS, NAME_X, LINE_Y, SF_MES_COLOR_WHITE);
    put_btn(MES_BTN_LEFT_RIGHT, BTN_X, LINE_Y);
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePut(MES_PACK_COMMON, mes_num[scr_info.brightness], VALUE_X + 2, LINE_Y + 2);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, mes_num[scr_info.brightness], VALUE_X, LINE_Y);

    put_mes(MES_CONTRAST, NAME_X, LINE_Y + LINE_H, SF_MES_COLOR_WHITE);
    put_btn(MES_BTN_UP_DOWN, BTN_X, LINE_Y + LINE_H);
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePut(MES_PACK_COMMON, mes_num[scr_info.contrast], VALUE_X + 2, LINE_Y + LINE_H + 2);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, mes_num[scr_info.contrast], VALUE_X, LINE_Y + LINE_H);

    put_mes(MES_SET_DEFAULT, NAME_X, LINE_Y + LINE_H * 2, SF_MES_COLOR_WHITE);
    put_btn(MES_BTN_DEFAULT, BTN_DEFAULT_X, LINE_Y + LINE_H * 2);
    put_mes(MES_EXIT, EXIT_X, EXIT_Y, SF_MES_COLOR_WHITE);
    put_mes(MES_PRESS, PRESS_X, EXIT_Y, SF_MES_COLOR_WHITE);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, miscOptionGetButtonMesId(GamePadGetWork(KEY_ACTION)), BTN_EXIT_X, EXIT_Y + 2);
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* Takes the changes back. Never reached: nothing sets is_canceled. */
// XBOX 0x00122fe0 PC 0x00521e40
static void OptBrightnessCanceled(MiscOption *opt)
{
    opt->brightness = scr_info.pre_brightness;
    opt->contrast = scr_info.pre_contrast;
    scr_info.brightness = opt->brightness;
    OptBrightnessToSystem(scr_info.brightness);
    scr_info.contrast = opt->contrast;
    OptContrastToSystem(scr_info.contrast);
    scr_info.is_canceled = 0;
}

/* from the options into scr_info */
// XBOX 0x00123050 PC 0x00521ee0
static int OptBrightnessInit(MiscOption *opt)
{
    scr_info.brightness = opt->brightness;
    OptBrightnessToSystem(scr_info.brightness);
    scr_info.contrast = opt->contrast;
    OptContrastToSystem(scr_info.contrast);
    scr_info.pre_brightness = opt->brightness;
    scr_info.pre_contrast = opt->contrast;
    scr_info.is_canceled = 0;
    fade_depth = FADE_MAX;
    return 1;
}

/* One frame of the player's buttons. Returns 1 when he leaves. */
// XBOX 0x001230d0 PC 0x00521f90
static int OptBrightnessHandle(void)
{
    int rtv = 0;
    unsigned int trg = GamePadGetRepForMenu(0);

    if (GamePadChkTrg(0, KEY_ACTION)) {
        sfSeSysCallEx(SE_DECISION);
        rtv = 1;
    } else if (GamePadChkTrg(0, KEY_CANCEL)) {
        sfSeSysCallEx(SE_CANCEL);
        rtv = 1;
    } else if (trg & SF_PAD_DEFAULT) {
        scr_info.brightness = LEVEL_DEFAULT;
        OptBrightnessToSystem(scr_info.brightness);
        scr_info.contrast = LEVEL_DEFAULT;
        OptContrastToSystem(scr_info.contrast);
    } else {
        /* the values stop at their ends */
        if (trg & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
            int b = scr_info.brightness;

            if (trg & SF_PAD_RIGHT) {
                if (b < LEVEL_MAX) {
                    b++;
                    sfSeSysCallEx(SE_SELECT);
                }
            } else if (trg & SF_PAD_LEFT) {
                if (b > LEVEL_MIN) {
                    b--;
                    sfSeSysCallEx(SE_SELECT);
                }
            }
            scr_info.brightness = b;
            OptBrightnessToSystem(b);
        }
        if (trg & (SF_PAD_UP | SF_PAD_DOWN)) {
            int b = scr_info.contrast;

            if (trg & SF_PAD_UP) {
                if (b < LEVEL_MAX) {
                    b++;
                    sfSeSysCallEx(SE_SELECT);
                }
            } else if (trg & SF_PAD_DOWN) {
                if (b > LEVEL_MIN) {
                    b--;
                    sfSeSysCallEx(SE_SELECT);
                }
            }
            scr_info.contrast = b;
            OptContrastToSystem(b);
        }
    }
    return rtv;
}

/* for both kinds of screens; they return 1 when the screen is bright, or dark */
static __inline int fade_in(void)
{
    int rtv = 0;

    fade_depth -= FADE_SPEED;
    if (fade_depth <= 0) {
        fade_depth = 0;
        rtv = 1;
    }
    return rtv;
}

static __inline int fade_out(void)
{
    int rtv = 0;

    fade_depth += FADE_SPEED;
    if (fade_depth >= FADE_MAX) {
        fade_depth = FADE_MAX;
        rtv = 1;
    }
    return rtv;
}

// XBOX 0x001231e0 PC 0x005226b0
static int OptBrightnessMain(MiscOption *opt)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case MAIN_STEP_FADE_IN:
        if (fade_in()) miscStepUp();
        break;
    case MAIN_STEP_HANDLE:
        if (OptBrightnessHandle()) miscStepUp();
        break;
    case MAIN_STEP_FADE_OUT:
        if (fade_out()) {
            if (scr_info.is_canceled) OptBrightnessCanceled(opt);
            rtv = 1;
        }
        break;
    }
    miscStepPop();
    draw_grad();
    OptBrightnessDispInfo();
    sfFilterAutoFadeSetCurrent(fade_depth);
    return rtv;
}

/* From scr_info into the options. The Xbox has no function of its own for it (PC 0x00522750): it is part of OptBrightness. */
static __inline int OptBrightnessEnd(MiscOption *opt)
{
    opt->brightness = scr_info.brightness;
    opt->contrast = scr_info.contrast;
    return 1;
}

/* The screen for brightness and contrast. opt: where the values come from and go to. Returns 1 when the player has left it. */
// XBOX 0x00123280 PC 0x00522790
int OptBrightness(MiscOption *opt)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case SCREEN_STEP_BEGIN:
        OptBrightnessInit(opt);
        miscStepUp();
        break;
    case SCREEN_STEP_MAIN:
        if (OptBrightnessMain(opt)) miscStepUp();
        break;
    case SCREEN_STEP_END:
        if (OptBrightnessEnd(opt)) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

/* ---------------------------------------------------------------- the place of the picture. Never reached, see the top of the file

   The direction buttons change the place by up to 16 steps to each side. It has no effect: nothing reads it (sfSysEnvSetScreenAdjust, raster.c). */

// XBOX 0x00123300 PC 0x00522810
void OptScreenToSystem(int x, int y) { sfSysEnvSetScreenAdjust(x, y); }

// XBOX 0x00123310 PC 0x00522820
static void draw_black(void)
{
    static sf2dQuad img;
    static char flag = 0;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetColor(&img, 0x80000000, 0x80000000, 0x80000000, 0x80000000);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        flag++;
    }
    sf2dDraw(&img, SF_2D_QUAD);
}

/* The test picture: a grid of squares, each line with a fainter one beside it, and a border 8 pixels thick. The squares are 32 pixels high and only
   about 31 wide, because a pixel of the PS2 is not square (sfSysEnvPixelAspect). */
// XBOX 0x00123390 PC 0x005228b0
static void draw_grid(void)
{
    static sf2dQuad box;
    static sf2dLine img;
    static char flag = 0;
    int i;
    int x, y;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_LINE);
        sf2dSetPrim(&img, SF_2D_LINE, PRIM_GOURAUD);
        sf2dLineSetColor(&img, 0x80606060, 0x80606060);
        sf2dConstruct(&box, SF_2D_QUAD);
        sf2dQuadSetColor(&box, 0x80606080, 0x80606080, 0x80606080, 0x80606080);
        flag++;
    }

    for (i = 0; i < sfSysEnvDrawBufferWidth() / (32.0f * sfSysEnvPixelAspect()) + 1.0f; i++) {
        x = (i - 1) * (32.0f * sfSysEnvPixelAspect()) + (32.0f * sfSysEnvPixelAspect()) * 0.5f;     /* MATCH: the last pair of brackets (205 bytes) */
        sf2dLineSetColor(&img, 0x80606060, 0x80606060);
        sf2dLineSetXY(&img, (float)x, -16.0f, (float)x, (float)(sfSysEnvDrawBufferHeight() + 16));
        sf2dDraw(&img, SF_2D_LINE);
        sf2dLineSetColor(&img, 0x40606060, 0x40606060);
        x++;
        sf2dLineSetXY(&img, (float)x, -16.0f, (float)x, (float)(sfSysEnvDrawBufferHeight() + 16));
        sf2dDraw(&img, SF_2D_LINE);
    }

    for (i = 0; i < sfSysEnvDrawBufferHeight() / 32 + 1; i++) {
        y = (i - 1) * 32 + 16;
        sf2dLineSetColor(&img, 0x80606060, 0x80606060);
        sf2dLineSetXY(&img, -16.0f, (float)y, (float)(sfSysEnvDrawBufferWidth() + 16), (float)y);
        sf2dDraw(&img, SF_2D_LINE);
        sf2dLineSetColor(&img, 0x40606060, 0x40606060);
        sf2dLineSetXY(&img, -16.0f, (float)(y + 1), (float)(sfSysEnvDrawBufferWidth() + 16), (float)(y + 1));
        sf2dDraw(&img, SF_2D_LINE);
    }

    sf2dQuadSetXYWH(&box, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), 8.0f);
    sf2dDraw(&box, SF_2D_QUAD);
    sf2dQuadSetXYWH(&box, 0.0f, (float)(sfSysEnvDrawBufferHeight() - 8), (float)sfSysEnvDrawBufferWidth(), 8.0f);
    sf2dDraw(&box, SF_2D_QUAD);
    sf2dQuadSetXYWH(&box, 0.0f, 0.0f, 8.0f, (float)sfSysEnvDrawBufferHeight());
    sf2dDraw(&box, SF_2D_QUAD);
    sf2dQuadSetXYWH(&box, (float)(sfSysEnvDrawBufferWidth() - 8), 0.0f, 8.0f, (float)sfSysEnvDrawBufferHeight());
    sf2dDraw(&box, SF_2D_QUAD);
}

// XBOX 0x00123750 PC 0x00522c80
static void OptScreenDispInfo(void)
{
    static char mes[16];
    int ofs_x = scr_info.ofs_x;
    int ofs_y = scr_info.ofs_y;
    int x, y;

    sfMessageSetAlpha(FADE_MAX - fade_depth);
    sfMessageSetColor(SF_MES_COLOR_BLUE);

    /* the numbers in the middle, with the pictures of the buttons (\@19, \@18) that change them */
    x = sfSysEnvDrawBufferWidth() / 2 - 64;
    y = sfSysEnvDrawBufferHeight() / 2 - 28;
    sprintf(mes, "X:\\@19%2d", ofs_x);
    sfMessagePrint(dicSetStr(mes), x, y);
    x = sfSysEnvDrawBufferWidth() / 2 - 64;
    y = sfSysEnvDrawBufferHeight() / 2 + 4;
    sprintf(mes, "Y:\\@18%2d", ofs_y);
    sfMessagePrint(dicSetStr(mes), x, y);
    x = sfSysEnvDrawBufferWidth() / 2 - 64;
    put_mes(MES_SET_DEFAULT, x, 256, SF_MES_COLOR_WHITE);
    x = sfSysEnvDrawBufferWidth() / 2 + 34;
    put_btn(MES_BTN_DEFAULT, x, 256);
    put_mes(MES_EXIT, EXIT_X, EXIT_Y, SF_MES_COLOR_WHITE);
    put_mes(MES_PRESS, PRESS_X, EXIT_Y, SF_MES_COLOR_WHITE);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, miscOptionGetButtonMesId(GamePadGetWork(KEY_ACTION)), BTN_EXIT_X, EXIT_Y + 2);
}

/* takes the changes back; never reached either */
// XBOX 0x00123910 PC 0x00522df0
static void OptScreenCanceled(MiscOption *opt)
{
    opt->screen_pos[0] = scr_info.pre_ofs_x;
    opt->screen_pos[1] = scr_info.pre_ofs_y;
    scr_info.ofs_x = opt->screen_pos[0];
    scr_info.ofs_y = opt->screen_pos[1];
    OptScreenToSystem(scr_info.ofs_x, scr_info.ofs_y);
    scr_info.is_canceled = 0;
}

static __inline void set_pre_ofs(int x, int y)
{
    fade_depth = FADE_MAX;
    scr_info.pre_ofs_x = x;
    scr_info.pre_ofs_y = y;
}

static __inline int OptScreenPosInit(MiscOption *opt)
{
    scr_info.ofs_x = opt->screen_pos[0];
    scr_info.ofs_y = opt->screen_pos[1];
    set_pre_ofs(opt->screen_pos[0], opt->screen_pos[1]);
    scr_info.is_canceled = 0;
    return 1;
}

/* one frame of the player's buttons. Returns 1 when he leaves */
// XBOX 0x00123940 PC 0x00522e30
static int OptScreenHandle(void)
{
    int rtv = 0;
    unsigned int trg = GamePadGetRepForMenu(0);
    int x, y;

    if (GamePadChkTrg(0, KEY_ACTION)) {
        sfSeSysCallEx(SE_DECISION);
        rtv = 1;
    } else if (GamePadChkTrg(0, KEY_CANCEL)) {
        sfSeSysCallEx(SE_CANCEL);
        rtv = 1;
    } else if (trg & (SF_PAD_DEFAULT | SF_PAD_UP | SF_PAD_DOWN | SF_PAD_LEFT | SF_PAD_RIGHT)) {
        x = scr_info.ofs_x;
        y = scr_info.ofs_y;

        if (trg & SF_PAD_DEFAULT) {
            x = 0;
            y = 0;
        } else {
            if (trg & SF_PAD_UP) {
                if (y > -OFS_MAX) {
                    y--;
                    sfSeSysCallEx(SE_SELECT);
                }
            } else if (trg & SF_PAD_DOWN) {
                if (y < OFS_MAX) {
                    y++;
                    sfSeSysCallEx(SE_SELECT);
                }
            }
        }

        y = y < -OFS_MAX ? -OFS_MAX : y > OFS_MAX ? OFS_MAX : y;
        if (trg & SF_PAD_LEFT) {
            if (x > -OFS_MAX) {
                x--;
                sfSeSysCallEx(SE_SELECT);
            }
        } else if (trg & SF_PAD_RIGHT) {
            if (x < OFS_MAX) {
                x++;
                sfSeSysCallEx(SE_SELECT);
            }
        }

        x = x < -OFS_MAX ? -OFS_MAX : x > OFS_MAX ? OFS_MAX : x;
        scr_info.ofs_x = x;
        scr_info.ofs_y = y;
        OptScreenToSystem(scr_info.ofs_x, scr_info.ofs_y);
    }
    return rtv;
}

// XBOX 0x00123a50 PC 0x00522f40
static int OptScreenPosMain(MiscOption *opt)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case MAIN_STEP_FADE_IN:
        if (fade_in()) miscStepUp();
        break;
    case MAIN_STEP_HANDLE:
        if (OptScreenHandle()) miscStepUp();
        break;
    case MAIN_STEP_FADE_OUT:
        if (fade_out()) {
            if (scr_info.is_canceled) OptScreenCanceled(opt);
            rtv = 1;
        }
        break;
    }
    miscStepPop();
    draw_black();
    draw_grid();
    OptScreenDispInfo();
    sfFilterAutoFadeSetCurrent(fade_depth);
    return rtv;
}

static __inline int OptScreenPosEnd(MiscOption *opt)
{
    opt->screen_pos[0] = scr_info.ofs_x;
    opt->screen_pos[1] = scr_info.ofs_y;
    return 1;
}

/* returns 1 when the player has left the screen */
// XBOX 0x00123af0 PC 0x00522fe0
int OptScreenPos(MiscOption *opt)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case SCREEN_STEP_BEGIN:
        if (OptScreenPosInit(opt)) miscStepUp();
        break;
    case SCREEN_STEP_MAIN:
        if (OptScreenPosMain(opt)) miscStepUp();
        break;
    case SCREEN_STEP_END:
        if (OptScreenPosEnd(opt)) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
