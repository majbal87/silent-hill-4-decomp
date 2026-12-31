/* sh4/game/misc/misc_opt_screen.c: three screens that the options menu opens (misc_option.c): brightness and contrast, the gamma, and the place of
   the picture on a television.

   Brightness and contrast: the player sees four bars that go from full strength to black (red, green, blue, white), a red line across them near the
   dark end, and "Adjust so that only the portion under the red line is black". Under that stand two values from 1 to 8, "Default" and "Exit". Up,
   down or the pointer choose a line, left, right or a click on an arrow change it. The gamma (PC only) is the same screen with three other lines:
   red, green and blue, 1.0 to 4.0. pcOptScreenIsBrightness and pcOptScreenIsGamma say which of the two is meant.

   Every change shows at once. Brightness and contrast go to the pixel shader that draws the finished picture (DrawToDisp, raster.c), the gamma goes
   to Direct3D (gammaSet). OptBrightnessEnd puts the values into the options, however the player leaves: here Cancel does the same as "Exit".
   Only a "No" to the question at the end of the menu brings the old values back.

   OptBrightness and OptScreenPos are called in every frame until they return 1. Each has three steps (begin, main, end), and its main part has
   three of its own (fade in, the player, fade out).
   The third screen is whole, but the PC's menu has no line that leads to it, and moving the picture has no effect there. */
#include "game_misc.h"
#include "sf_message.h"
#include "sg_math.h"
#include "sys_env.h"
#include "pc_input.h"
#include "pc_d3d.h"
#include "game_message.h"
#include "sg_dma.h"
#include "sys_sound.h"
#include <stdio.h>
#include <math.h>

/* texts of pack 0 */
enum {
    MES_ADJUST = 0x50,                          /* "Adjust so that only the portion under the red line is black." */
    MES_GAMMA_TITLE = 0x80,                     /* "Gamma", as 0x77 in the menu */
    MES_CONTRAST = 0x14e
};
enum { SEL_BRIGHTNESS, SEL_CONTRAST, SEL_DEFAULT, SEL_EXIT };                   /* scr_info.sel */
enum { SEL_RED, SEL_GREEN, SEL_BLUE, SEL_GAMMA_DEFAULT, SEL_GAMMA_EXIT };       /* scr_info.gamma_sel */
enum { GRAD_RED, GRAD_GREEN, GRAD_BLUE, GRAD_WHITE };                           /* the bars of the test picture */

#define LEVEL_MIN 1                             /* brightness and contrast */
#define LEVEL_MAX 8
#define LEVEL_DEFAULT 4
#ifdef GOG_EDITS
#define CONTRAST_DEFAULT 5              /* what it is at first: def_option in misc_option.c */
#else
#define CONTRAST_DEFAULT LEVEL_DEFAULT
#endif
#define GAMMA_MIN 10.0f                         /* in tenths */
#define GAMMA_MAX 40.0f
#define GAMMA_DEFAULT 0x0a0a0a
#define OFS_MAX 16                              /* the place of the picture, to each side */
#define FADE_SPEED 8

/* the layout, in pixels of the PS2's 512 x 448 screen */
#define NAME_X 64
#define VALUE_X 224
#define DEFAULT_X 204
#define LINE_Y 312                              /* the first line, and from line to line */
#define LINE_H 24
#define TRI_L 186.0f                            /* the two arrows */
#define TRI_R 276.0f
#define ARROW_AREA_W 12.0f                      /* where the mouse can click on an arrow; it is a little wider than the arrow */
#define EXIT_X 416
#define EXIT_Y 400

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
    int gamma;                                  /* 10 PC only, as MiscOption.gamma: red, green and blue, a byte each, in tenths */
    int pre_ofs_x, pre_ofs_y;                   /* 14 the values from before, for OptBrightnessCanceled and OptScreenCanceled */
    int pre_brightness, pre_contrast;           /* 1c */
    int pre_gamma;                              /* 24 PC only */
    int is_canceled;                            /* 28 never set to anything but 0: nothing is taken back here */
    int gamma_sel;                              /* 2c PC only: the chosen line of the gamma. It stays for the next visit, and so does sel */
    int sel;                                    /* 30 PC only: the chosen line of brightness and contrast */
    int is_exit_sel;                            /* 34 PC only: "Exit" is chosen */
} ScrInfo;

int fade_depth = FADE_MAX;                      /* how dark the screen is */
static ScrInfo scr_info = { 0 };
int mes_num[10] = { 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47 };       /* the texts "0" to "9" */
/* What the levels mean to the system. 0x80, level 4, leaves the picture as it is in both; level 0 is not used. */
static const unsigned char bri_tbl[9] = { 0x70, 0x74, 0x78, 0x7c, 0x80, 0x84, 0x88, 0x8c, 0x90 };
static const unsigned char cont_tbl[9] = { 0x80, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0 };

/* a text with its shadow */
static __inline void put_mes(int mes_id, int x, int y, sfMessageColor col)
{
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePut(MES_PACK_COMMON, mes_id, x + 2, y + 2);
    sfMessageSetColor(col);
    MessagePut(MES_PACK_COMMON, mes_id, x, y);
}

// PC 0x005212a0
void OptBrightnessToSystem(int level)
{
    if (level >= LEVEL_MIN && level <= LEVEL_MAX) sfSysEnvSetBright(bri_tbl[level]);
}

// PC 0x005212c0
void OptContrastToSystem(int level)
{
    if (level >= LEVEL_MIN && level <= LEVEL_MAX) sfSysEnvSetContrast(cont_tbl[level]);
}

static __forceinline int gamma_r(int gamma) { int v = gamma & 0xff; return v; }
static __forceinline int gamma_g(int gamma) { int v = gamma >> 8 & 0xff; return v; }
static __forceinline int gamma_b(int gamma) { int v = gamma >> 16 & 0xff; return v; }

/* PC only. In spite of its name it sets the gamma: red, green and blue, a byte each, in tenths (0x0a0a0a: 1.0 for all). Direct3D gets a table that
   says, for each of the 256 strengths of each color, how strong it comes out on the screen, 0 to 0xffff: x to the power of 1 / gamma, so a gamma
   above 1 makes the middle tones brighter and leaves black and full strength alone. It works on the whole screen until the next call. d3dReset sets
   it again after a reset, and movie.cpp sets 1.0 while a movie runs. A value outside of 1.0 to 4.0 does nothing. MATCH: this one function was built
   without optimization. */
#pragma optimize("", off)

// PC 0x005212e0
void gammaSet(int gamma)
{
    int r = gamma_r(gamma);
    int g = gamma_g(gamma);
    int b = gamma_b(gamma);
    int i = 0;
    float fr = r / 10.0f;
    float fg = g / 10.0f;
    float fb = b / 10.0f;
    WORD wr = 0, wg = 0, wb = 0;
    D3DGAMMARAMP ramp = { { 0 } };

    if (fr >= 1.0f && fr <= 4.0f && fg >= 1.0f && fg <= 4.0f && fb >= 1.0f && fb <= 4.0f) {
        for (i = 0; i < 256; i++) {
            double x = i / 256.0f;
            double y = 1.0;
            double v = 1.0;

            y = 1.0f / fr;
            v = pow(x, y);
            wr = v * 65536.0;
            y = 1.0f / fg;
            v = pow(x, y);
            wg = v * 65536.0;
            y = 1.0f / fb;
            v = pow(x, y);
            wb = v * 65536.0;

            ramp.red[i] = wr;
            ramp.green[i] = wg;
            ramp.blue[i] = wb;
        }
        ramp.red[255] = 0xffff;
        ramp.green[255] = 0xffff;
        ramp.blue[255] = 0xffff;
        IDirect3DDevice8_SetGammaRamp(d3d_device, 0, &ramp);
    }
}
#pragma optimize("", on)

/* ---------------------------------------------------------------- brightness and contrast, gamma */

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
// PC 0x005215d0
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
    pcPrimDraw(ALPHA_ONLY, PRIM_SPRITE, TEST_ALL, 0, 0, 1.0f, 1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_PS2);

    for (i = 0; i < sizeof(line_x) / sizeof(line_x[0]); i++) {
        sf2dLineSetXY(&border, line_x[i][0], 239.0f, line_x[i][1], 239.0f);
        sf2dDraw(&border, SF_2D_LINE);
        sf2dLineSetXY(&border, line_x[i][0], 240.0f, line_x[i][1], 240.0f);
        sf2dDraw(&border, SF_2D_LINE);
    }
}

/* the texts, the values and the arrows. "Default" and "Exit" are white while they are chosen */
// PC 0x00521980
static void OptBrightnessDispInfo(void)
{
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(FADE_MAX - fade_depth);
    put_mes(MES_ADJUST, 48, 248, SF_MES_COLOR_WHITE);

    if (pcOptScreenIsBrightness()) {
        int sel = scr_info.sel;

        put_mes(MES_BRIGHTNESS, NAME_X, LINE_Y, SF_MES_COLOR_WHITE);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, mes_num[scr_info.brightness], VALUE_X + 2, LINE_Y + 2);
        sfMessageSetColor(SF_MES_COLOR_WHITE);
        MessagePut(MES_PACK_COMMON, mes_num[scr_info.brightness], VALUE_X, LINE_Y);
        put_mes(MES_CONTRAST, NAME_X, LINE_Y + LINE_H, SF_MES_COLOR_WHITE);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, mes_num[scr_info.contrast], VALUE_X + 2, LINE_Y + LINE_H + 2);
        sfMessageSetColor(SF_MES_COLOR_WHITE);
        MessagePut(MES_PACK_COMMON, mes_num[scr_info.contrast], VALUE_X, LINE_Y + LINE_H);
        if (sel == SEL_BRIGHTNESS || sel == SEL_CONTRAST) {
            float y = sel * (float)LINE_H + (float)LINE_Y;

            optDrawTri(TRI_L, y, SF_MENU_LEFT, 1.0f, 0x80808080);
            optDrawTri(TRI_R, y, SF_MENU_RIGHT, 1.0f, 0x80808080);
        }
        if (sel == SEL_DEFAULT) put_mes(MES_SET_DEFAULT, DEFAULT_X, LINE_Y + LINE_H * 2, SF_MES_COLOR_WHITE);
        else put_mes(MES_SET_DEFAULT, DEFAULT_X, LINE_Y + LINE_H * 2, SF_MES_COLOR_GRADATION);
    } else if (pcOptScreenIsGamma()) {
        char str_r[12], str_g[12], str_b[12];
        float val;
        int sel = scr_info.gamma_sel;

        /* \h: Latin letters follow (dicSetStrBuffer) */
        val = (scr_info.gamma & 0xff) * 0.1f;
        sprintf(str_r, "\\h%2.1f", val);
        val = (scr_info.gamma >> 8 & 0xff) * 0.1f;
        sprintf(str_g, "\\h%2.1f", val);
        val = (scr_info.gamma >> 16 & 0xff) * 0.1f;
        sprintf(str_b, "\\h%2.1f", val);

        put_mes(MES_GAMMA_TITLE, NAME_X, LINE_Y, SF_MES_COLOR_WHITE);
        sfMessagePrint(dicSetStr("R"), 160, LINE_Y);
        sfMessagePrint(dicSetStr(str_r), VALUE_X, LINE_Y);
        sfMessagePrint(dicSetStr("G"), 160, LINE_Y + LINE_H);
        sfMessagePrint(dicSetStr(str_g), VALUE_X, LINE_Y + LINE_H);
        sfMessagePrint(dicSetStr("B"), 160, LINE_Y + LINE_H * 2);
        sfMessagePrint(dicSetStr(str_b), VALUE_X, LINE_Y + LINE_H * 2);
        if (sel == SEL_RED || sel == SEL_GREEN || sel == SEL_BLUE) {
            float y = sel * (float)LINE_H + (float)LINE_Y;

            optDrawTri(TRI_L, y, SF_MENU_LEFT, 1.0f, 0x80808080);
            optDrawTri(TRI_R, y, SF_MENU_RIGHT, 1.0f, 0x80808080);
        }
        if (sel == SEL_GAMMA_DEFAULT) put_mes(MES_SET_DEFAULT, DEFAULT_X, LINE_Y + LINE_H * 3, SF_MES_COLOR_WHITE);
        else put_mes(MES_SET_DEFAULT, DEFAULT_X, LINE_Y + LINE_H * 3, SF_MES_COLOR_GRADATION);
    }

    if (scr_info.is_exit_sel) put_mes(MES_EXIT, EXIT_X, EXIT_Y, SF_MES_COLOR_WHITE);
    else put_mes(MES_EXIT, EXIT_X, EXIT_Y, SF_MES_COLOR_GRADATION);
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* Takes the changes back. Never reached: nothing sets is_canceled. */
// PC 0x00521e40
static void OptBrightnessCanceled(MiscOption *opt)
{
    if (pcOptScreenIsBrightness()) {
        opt->brightness = scr_info.pre_brightness;
        opt->contrast = scr_info.pre_contrast;
        scr_info.brightness = opt->brightness;
        OptBrightnessToSystem(scr_info.brightness);
        scr_info.contrast = opt->contrast;
        OptContrastToSystem(scr_info.contrast);
    } else if (pcOptScreenIsGamma()) {
        opt->gamma = scr_info.pre_gamma;
        scr_info.gamma = scr_info.pre_gamma;
        gammaSet(scr_info.gamma);
    }
    scr_info.is_canceled = 0;
}

/* from the options into scr_info */
// PC 0x00521ee0
static int OptBrightnessInit(MiscOption *opt)
{
    if (pcOptScreenIsBrightness()) {
        scr_info.brightness = opt->brightness;
        OptBrightnessToSystem(scr_info.brightness);
        scr_info.contrast = opt->contrast;
        OptContrastToSystem(scr_info.contrast);
        scr_info.pre_brightness = opt->brightness;
        scr_info.pre_contrast = opt->contrast;
    } else if (pcOptScreenIsGamma()) {
        scr_info.gamma = opt->gamma;
        gammaSet(scr_info.gamma);
        scr_info.pre_gamma = opt->gamma;
    }
    scr_info.is_canceled = 0;
    fade_depth = FADE_MAX;
    return 1;
}

/* One frame of the player's keys and mouse, for both screens; the second half is the first once more, for the gamma. Returns 1 when he leaves. BUG
   (original): "Default" sets the contrast to 4, but the game starts with 5 (def_option in misc_option.c). Probably nothing to see: in this kind of
   pixel shader (1.1) a constant ends at 1, and both give at least that. Not tried. The GOG build was changed by hand and sets 5 (docs/hand-edits.md);
   below is Konami's version. */
// PC-EDITED 0x00521f90
static int OptBrightnessHandle(void)
{
    int rtv = 0;
    unsigned int rep = GamePadGetRepForMenu(0);
    int is_exit = 0;
    int on_exit;
    int on_line, on_left, on_right;

    /* MATCH: two calls whose answers are not used; the program has them */
    if (pcOptScreenIsBrightness()) {
    }
    if (pcOptScreenIsGamma()) {
    }

    /* "Exit" is chosen with the keys, or as soon as the pointer is on it */
    if ((pcOptScreenIsBrightness() && scr_info.sel == SEL_EXIT) || (pcOptScreenIsGamma() && scr_info.gamma_sel == SEL_GAMMA_EXIT)) is_exit = 1;
    {
        MouseAreaF exit;

        exit.x = (float)(EXIT_X - 10);
        exit.y = (float)(EXIT_Y - 5);
        exit.w = 60.0f;
        exit.h = 30.0f;
        if (mouseInAreaF(&exit)) {
            on_exit = 1;
            if (!is_exit) {
                if (pcOptScreenIsBrightness()) scr_info.sel = SEL_EXIT;
                else if (pcOptScreenIsGamma()) scr_info.gamma_sel = SEL_GAMMA_EXIT;
                is_exit = 1;
            }
        } else {
            on_exit = 0;
        }
    }
    scr_info.is_exit_sel = is_exit;

    /* leaving */
    if ((mouseLeftPressed() && on_exit) || (GamePadChkTrg(0, PC_KEY_ENTER) && scr_info.is_exit_sel)) {
        if (pcOptScreenIsBrightness()) {
            sfSeSysCallEx(SE_DECISION);
            rtv = 1;
        } else if (pcOptScreenIsGamma()) {
            sfSeSysCallEx(SE_DECISION);
            rtv = 1;
        }
    } else if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
        sfSeSysCallEx(SE_CANCEL);
        rtv = 1;
    } else {
        int is_bri = pcOptScreenIsBrightness();         /* STAND-IN (docs/stand-ins.md): with a variable, and the default's lines below twice */

        if (rep & SF_PAD_DEFAULT) {
            /* the button for the map sets the default values */
            if (is_bri) {
                scr_info.brightness = LEVEL_DEFAULT;
                OptBrightnessToSystem(scr_info.brightness);
                scr_info.contrast = CONTRAST_DEFAULT;
                OptContrastToSystem(scr_info.contrast);
            } else if (pcOptScreenIsGamma()) {
                scr_info.gamma = GAMMA_DEFAULT;
                gammaSet(scr_info.gamma);
            }
        } else if (is_bri) {
            /* -------- brightness and contrast. Up, down or the pointer choose the line */
            if (rep & (SF_PAD_UP | SF_PAD_DOWN)) {
                if (rep & SF_PAD_UP) {
                    if (scr_info.sel > 0) {
                        scr_info.sel--;
                        sfSeSysCallEx(SE_SELECT);
                    }
                } else if (rep & SF_PAD_DOWN) {
                    if (scr_info.sel < SEL_EXIT) {
                        scr_info.sel++;
                        sfSeSysCallEx(SE_SELECT);
                    }
                }
            } else if (mouseMoved()) {
                int sel = scr_info.sel;
                int pre_sel = scr_info.sel;
                int i;
                MouseAreaF area;

                area.x = TRI_L;
                area.y = (float)LINE_Y;
                area.w = TRI_R + ARROW_AREA_W - TRI_L;
                area.h = (float)LINE_H;
                for (i = 0; i < SEL_EXIT; i++) {
                    if (mouseInAreaF(&area)) sel = i;
                    area.y += (float)LINE_H;
                }
                if (sel != pre_sel) {
                    scr_info.sel = sel;
                    sfSeSysCallEx(SE_SELECT);
                }
            }

            /* is the pointer on "Default", or on an arrow of the chosen line? */
            {
                MouseAreaF line, left, right;

                line.x = TRI_L;
                line.y = scr_info.sel * (float)LINE_H + (float)LINE_Y;
                line.w = TRI_R + ARROW_AREA_W - TRI_L;
                line.h = (float)LINE_H;
                left.x = TRI_L;
                left.y = scr_info.sel * (float)LINE_H + (float)LINE_Y;
                left.w = ARROW_AREA_W;
                left.h = (float)LINE_H;
                right.x = TRI_R;
                right.y = scr_info.sel * (float)LINE_H + (float)LINE_Y;
                right.w = ARROW_AREA_W;
                right.h = (float)LINE_H;
                on_line = mouseInAreaF(&line);
                on_left = mouseInAreaF(&left);
                on_right = mouseInAreaF(&right);
            }
            if (scr_info.sel == SEL_DEFAULT) {
                on_left = 0;
                on_right = 0;
            } else {
                on_line = 0;
            }

            /* left, right or a click on an arrow change the value; it stops at its ends */
            if (((on_left || on_right) && mouseLeftPressed()) || (rep & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
                int b = scr_info.brightness;
                int c = scr_info.contrast;

                switch (scr_info.sel) {
                case SEL_BRIGHTNESS:
                    if ((on_right && mouseLeftPressed()) || (rep & SF_PAD_RIGHT)) {
                        if (b < LEVEL_MAX) {
                            b++;
                            sfSeSysCallEx(SE_SELECT);
                        }
                    } else if ((on_left && mouseLeftPressed()) || (rep & SF_PAD_LEFT)) {
                        if (b > LEVEL_MIN) {
                            b--;
                            sfSeSysCallEx(SE_SELECT);
                        }
                    }
                    scr_info.brightness = b;
                    OptBrightnessToSystem(b);
                    break;
                case SEL_CONTRAST:
                    if ((on_right && mouseLeftPressed()) || (rep & SF_PAD_RIGHT)) {
                        if (c < LEVEL_MAX) {
                            c++;
                            sfSeSysCallEx(SE_SELECT);
                        }
                    } else if ((on_left && mouseLeftPressed()) || (rep & SF_PAD_LEFT)) {
                        if (c > LEVEL_MIN) {
                            c--;
                            sfSeSysCallEx(SE_SELECT);
                        }
                    }
                    scr_info.contrast = c;
                    OptContrastToSystem(c);
                    break;
                }
            }

            /* "Default" */
            if ((scr_info.sel == SEL_DEFAULT && GamePadChkTrg(0, PC_KEY_ENTER)) || (on_line && mouseLeftPressed())) {
                scr_info.brightness = LEVEL_DEFAULT;
                OptBrightnessToSystem(scr_info.brightness);
                scr_info.contrast = CONTRAST_DEFAULT;
                OptContrastToSystem(scr_info.contrast);
            }
        } else if (pcOptScreenIsGamma()) {
            /* -------- the gamma, in the same order */
            if (rep & (SF_PAD_UP | SF_PAD_DOWN)) {
                if (rep & SF_PAD_UP) {
                    if (scr_info.gamma_sel > 0) {
                        scr_info.gamma_sel--;
                        sfSeSysCallEx(SE_SELECT);
                    }
                } else if (rep & SF_PAD_DOWN) {
                    if (scr_info.gamma_sel < SEL_GAMMA_EXIT) {
                        scr_info.gamma_sel++;
                        sfSeSysCallEx(SE_SELECT);
                    }
                }
            } else if (mouseMoved()) {
                int sel = scr_info.gamma_sel;
                int pre_sel = scr_info.gamma_sel;
                int i;
                MouseAreaF area;

                area.x = TRI_L;
                area.y = (float)LINE_Y;
                area.w = TRI_R + ARROW_AREA_W - TRI_L;
                area.h = (float)LINE_H;
                for (i = 0; i < SEL_GAMMA_EXIT; i++) {
                    if (mouseInAreaF(&area)) sel = i;
                    area.y += (float)LINE_H;
                }
                if (sel != pre_sel) {
                    scr_info.gamma_sel = sel;
                    sfSeSysCallEx(SE_SELECT);
                }
            }

            /* is the pointer on "Default", or on an arrow of the chosen line? */
            {
                MouseAreaF right, left, line;

                line.x = TRI_L;
                line.y = scr_info.gamma_sel * (float)LINE_H + (float)LINE_Y;
                line.w = TRI_R + ARROW_AREA_W - TRI_L;
                line.h = (float)LINE_H;
                left.x = TRI_L;
                left.y = scr_info.gamma_sel * (float)LINE_H + (float)LINE_Y;
                left.w = ARROW_AREA_W;
                left.h = (float)LINE_H;
                right.x = TRI_R;
                right.y = scr_info.gamma_sel * (float)LINE_H + (float)LINE_Y;
                right.w = ARROW_AREA_W;
                right.h = (float)LINE_H;
                on_line = mouseInAreaF(&line);
                on_left = mouseInAreaF(&left);
                on_right = mouseInAreaF(&right);
            }
            if (scr_info.gamma_sel == SEL_GAMMA_DEFAULT) {
                on_left = 0;
                on_right = 0;
            } else {
                on_line = 0;
            }

            /* one color up or down by a tenth, then the three are put together again */
            if (((on_left || on_right) && mouseLeftPressed()) || (rep & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
                int r = scr_info.gamma & 0xff;
                int g = scr_info.gamma >> 8 & 0xff;
                int b = scr_info.gamma >> 16 & 0xff;
                int none = 0;
                int *val = &none;

                if (scr_info.gamma_sel >= SEL_RED && scr_info.gamma_sel <= SEL_BLUE) {
                    if (((on_left || on_right) && mouseLeftPressed()) || (rep & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
                        switch (scr_info.gamma_sel) {
                        case SEL_RED: val = &r; break;
                        case SEL_GREEN: val = &g; break;
                        case SEL_BLUE: val = &b; break;
                        case SEL_GAMMA_DEFAULT: val = &none; break;             /* never reached: the line is red, green or blue here */
                        }
                        if ((on_left && mouseLeftPressed()) || (rep & SF_PAD_LEFT)) {
                            if (*val > GAMMA_MIN) {
                                (*val)--;
                                sfSeSysCallEx(SE_SELECT);
                            }
                        } else if ((on_right && mouseLeftPressed()) || (rep & SF_PAD_RIGHT)) {
                            if (*val < GAMMA_MAX) {
                                (*val)++;
                                sfSeSysCallEx(SE_SELECT);
                            }
                        }
                    }
                    scr_info.gamma = (scr_info.gamma & 0xff000000) | (b & 0xff) << 16 | (g & 0xff) << 8 | (r & 0xff);
                    gammaSet(scr_info.gamma);
                }
            }

            /* "Default" */
            if ((scr_info.gamma_sel == SEL_GAMMA_DEFAULT && GamePadChkTrg(0, PC_KEY_ENTER)) || (on_line && mouseLeftPressed())) {
                scr_info.gamma = GAMMA_DEFAULT;
                gammaSet(scr_info.gamma);
            }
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

// PC 0x005226b0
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

/* from scr_info into the options */
// PC 0x00522750
static int OptBrightnessEnd(MiscOption *opt)
{
    if (pcOptScreenIsBrightness()) {
        opt->brightness = scr_info.brightness;
        opt->contrast = scr_info.contrast;
    } else if (pcOptScreenIsGamma()) {
        opt->gamma = scr_info.gamma;
    }
    return 1;
}

/* The screen for brightness and contrast or for the gamma. opt: where the values come from and go to. Returns 1 when the player has left it. */
// PC 0x00522790
int OptBrightness(MiscOption *opt)
{
    int rtv = 0;

    scr_info.is_exit_sel = 0;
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

/* ---------------------------------------------------------------- the place of the picture. Never reached on the PC, see the top of the file

   The arrow keys move the picture on the television, up to 16 steps to each side. */

/* the PC keeps the numbers, but they move nothing */
// PC 0x00522810
void OptScreenToSystem(int x, int y) { sfSysEnvSetScreenAdjust(x, y); }

// PC 0x00522820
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
   about 29 wide, because a pixel of the PS2 is not square (sfSysEnvPixelAspect). */
// PC 0x005228b0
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
        x = (i - 1) * (32.0f * sfSysEnvPixelAspect()) + (32.0f * sfSysEnvPixelAspect()) * 0.5f;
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

// PC 0x00522c80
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
    put_mes(MES_EXIT, 360, 400, SF_MES_COLOR_WHITE);
    put_mes(MES_PRESS, 416, 400, SF_MES_COLOR_WHITE);
}

static __inline void set_ofs(int *dst_x, int *dst_y, int x, int y) { *dst_x = x; *dst_y = y; }

/* takes the changes back; never reached either */
// PC 0x00522df0
static void OptScreenCanceled(MiscOption *opt)
{
    opt->screen_pos[0] = scr_info.pre_ofs_x;
    opt->screen_pos[1] = scr_info.pre_ofs_y;
    set_ofs(&scr_info.ofs_x, &scr_info.ofs_y, opt->screen_pos[0], opt->screen_pos[1]);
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
    set_ofs(&scr_info.ofs_x, &scr_info.ofs_y, opt->screen_pos[0], opt->screen_pos[1]);
    set_pre_ofs(opt->screen_pos[0], opt->screen_pos[1]);
    scr_info.is_canceled = 0;
    return 1;
}

/* one frame of the player's buttons. Returns 1 when he leaves */
// PC 0x00522e30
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

// PC 0x00522f40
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
// PC 0x00522fe0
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
