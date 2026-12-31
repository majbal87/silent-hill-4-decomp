/* sh4/game/misc/misc_title.c: the title and its menu.

   StepTitle (common/step.c) calls TitleDrawMain in every frame until it returns the program's next step. Beside its own steps two things go on:
   - What is seen, one function for each step (seq_tbl): the trembling logo comes and goes; out of the black come the background, the logo and the
     menu. After the options or the load screen the shorter short_seq_tbl brings them in together. misc_TitleBaseDraw runs one step in every frame.
   - What the player chooses (misc_TitleHandle): a line of the menu, and after "New Game" the difficulty. It listens only while the first is at
     seq_draw_title_handling; the action button or Start before that jumps there (seq_force_set).

   Mist made of pieces of the logo ("lp", logo particle) leaves the letters while the menu waits. When the player has chosen, the whole logo turns into
   mist while the screen gets dark. If nothing is chosen for a minute, the film comes.

   Some things are left without effect: the large logo, rights_quad, and the fields of TitleParam that say so.

   XBOX: the PC tree has seven files behind this one, misc_title_lost1.c to misc_title_lost7.c, each for a set of the three numbers of sh4.h
   whose file is lost. This tree has none of them: behind this file's set (0x2e59a8) the program's data has only two more (0x2e5b00,
   0x2e5b0c) before the set of game_objset.c (0x2e5b18), and those two are taken to be game_obj.c's and game_objhit.c's. */
#include "game_misc.h"
#include "sf_message.h"
#include "sg_math.h"
#include "pc_misc.h"
#include "game_filter.h"
#include "sys_env.h"
#include "sys_storage.h"
#include "sys_storage_mc.h"
#include "sys_sound.h"
#include "game_message.h"
#include <string.h>

#define TITLE_TEX FILE_SNAP_TITLE               /* with these two pictures: */
#define PICT_BG    0                            /* the background */
#define PICT_PARTS 1                            /* the letters and all other parts */
#define TITLE_BGM 0x274a
#define PC_Y(y) ((y) * 480.0f / 448.0f)         /* a height of the PS2's picture, of 448 lines, in one of 480 */
#define MENU_Y 226                              /* the menu's first line, and from line to line */
#define MENU_LINE 28
#define LOGO_X 64                               /* the letters "SILENT HILL 4" on a screen of 640 x 480 ... */
#define LOGO_Y 68
#define LOGO_V0 88                              /* ... and in the picture */
#define LOGO_V1 208
#define LOGO_W 512
#define LOGO_H (LOGO_V1 - LOGO_V0)
#define COL_GRAY(v) (((v) & 0xff) << 16 | ((v) & 0xff) << 8 | ((v) & 0xff))
#define PRIM_LOGO (PRIM_UV | PRIM_STRIP_TEX)
#define IS_DECIDED (GamePadChkTrg(0, KEY_ACTION) || (sfPadGetTrigger(0) & SF_PAD_START))
enum { SE_START = 0x9c47 };                     /* the game starts, or another line of the menu is taken */

/* logo_particle_step */
#define MIST_NONE  0
#define MIST_LEAK  1                            /* mist leaks from the letters */
#define MIST_BEGIN 2                            /* the player has chosen: mist takes the place of the logo at once ... */
#define MIST_BLOW  3                            /* ... which blows away */

/* LogoParticle.step */
#define CLOUD_WAIT 0                            /* part of the logo until its turn comes; the clouds that leak stay at 0 and are not asked */
#define CLOUD_MOVE 1                            /* it flies off */

/* the steps of TitleDrawMain */
#define TITLE_STEP_LOAD      0
#define TITLE_STEP_LOAD_WAIT 1
#define TITLE_STEP_BLACK     2
#define TITLE_STEP_SHOW      3
#define TITLE_STEP_CHOSEN    4                  /* or the minute is over */
#define TITLE_STEP_PROLOGUE  10                 /* never reached. A guess: it asks for is_prologue_end */
#define TITLE_STEP_FADE_OUT  100
#define TITLE_STEP_END       101

/* the steps of misc_TitleHandle */
#define MENU_STEP_INIT   0
#define MENU_STEP_SELECT 1
#define MENU_STEP_LEVEL  2                      /* the difficulties */

/* lines of the menu: places in sel */
#define LINE_NEW_GAME 0
#define LINE_CONTINUE 1
#define LINE_LOAD     2

/* the steps in seq_tbl and in short_seq_tbl */
#define SEQ_NUM       16
#define SHORT_SEQ_NUM 8

typedef struct { int mes_id, nextstep, is_debug_start, is_continue; } TitleSel;         /* nextstep: STEP_...; is_debug_start is not used */
typedef struct { int level, mes_id; } LevelSel;
typedef struct {
    unsigned int timer;                         /* 00 frames since this step began */
    unsigned int blink_timer;                   /* 04 for the blinking of the chosen line, see font_blink; 0: at its brightest */
    unsigned short step, step_s;                /* 08 the place in seq_tbl or short_seq_tbl; step_s is never read */
    unsigned int mes_color;                     /* 0c of the chosen line */
    int prologue_mes_y;                         /* 10 never read */
    unsigned char mes_alpha;                    /* 14 of the menu */
    unsigned char logo_upset;                   /* 15 1: the letters tremble */
    unsigned char alpha;                        /* 16 of the trembling logo */
    unsigned char is_handle_end;                /* 17 1: the player has chosen */
    unsigned char is_large_step;                /* 18 1: draw_large_logo and a blur. Never set to 1 */
    unsigned char bokasi_size;                  /* 19 how strong that blur is ("bokashi") */
    unsigned char is_noise;                     /* 1a 1: grain over the picture */
    unsigned char is_bgm_ok;                    /* 1b 1: the music has been started */
    unsigned char is_prologue_end;              /* 1c never set to 1 */
    unsigned char is_level_select;              /* 1d 1: the difficulties are shown instead of the menu */
    unsigned char is_rights_ok;                 /* 1e 1: draw_rights is called */
    unsigned char is_rights_drawn;              /* 1f 1: the line about the rights need not fade in any more */
} TitleParam;
typedef struct { short x, y; unsigned int abgr; } UpsetVertex;
typedef struct { float depth, speed; int wait; } FadeWork;
typedef struct {                                /* one cloud of mist */
    float pos_x, pos_y, w, h;                   /* 00 */
    float vx, vy, ax, ay;                       /* 10 */
    float u0, v0, u1, v1;                       /* 20 */
    unsigned char a, r, g, b;                   /* 30 */
    float scale;                                /* 34 */
    int timer;                                  /* 38 frames until it is gone; at first, for the whole logo, until it moves */
    float work;                                 /* 3c for the mist that leaks: the timer's first value. For the whole logo it is never read */
    char step, s_step, is_alive;                /* 40 step: CLOUD_... (exec_mist); s_step is never read */
} LogoParticle;                                 /* 0x44 bytes */

static __inline int TIME(float frames) { return ftoi(frames * (itof(sfSysEnvFPS()) / 30.0f)); }
static void draw_font_title_select(void);
static int seq_draw_title_init(TitleParam *p), seq_draw_title_logo_fadein(TitleParam *p), seq_draw_title_logo_wait(TitleParam *p);
static int seq_draw_title_logo_fadeout(TitleParam *p), seq_draw_title_black_wait(TitleParam *p), seq_draw_title_fadein(TitleParam *p);
static int seq_draw_title_wait(TitleParam *p), seq_draw_title_title_logo_fadein(TitleParam *p), seq_draw_title_mes_fadein(TitleParam *p);
static int seq_draw_title_mes_wait(TitleParam *p), seq_draw_title_image_comp(TitleParam *p), seq_draw_title_mes_focus_fadein(TitleParam *p);
static int seq_draw_title_mes_comp(TitleParam *p), seq_draw_title_handling(TitleParam *p), seq_draw_title_logo_large(void), seq_draw_title_end(void);
static int short_seq_title_init(TitleParam *p), short_seq_title_fadein(TitleParam *p);
static void lp_init(void);

TitleSel sel[5] = {
    { 0x8d, STEP_GAME, 0, 0 },                  /* "New Game" */
    { 0x8e, STEP_GAME, 0, 1 },                  /* "Continue" */
    { 0x8f, STEP_MEM_LOAD, 0, 0 },              /* "Load" */
    { 0x90, STEP_OPTION, 0, 0 },                /* "Options" */
    { 0 },
};
static const LevelSel level_menu[3] = {         /* "Easy", "Normal", "Hard" */
    { GAME_LEVEL_EASY, 0x4b }, { GAME_LEVEL_NORMAL, 0x4c }, { GAME_LEVEL_HARD, 0x4d }
};
int menu_select = -1;                           /* the chosen line of the menu, or of the difficulties; -1: none */
char pre_step = STEP_KONAMI_LOGO;               /* the step of the program that came before the title */
int (*seq_tbl[SEQ_NUM])() = {
    seq_draw_title_init, seq_draw_title_logo_fadein, seq_draw_title_logo_wait, seq_draw_title_logo_fadeout, seq_draw_title_black_wait,
    seq_draw_title_fadein, seq_draw_title_wait, seq_draw_title_title_logo_fadein, seq_draw_title_mes_fadein, seq_draw_title_mes_wait,
    seq_draw_title_image_comp, seq_draw_title_mes_focus_fadein, seq_draw_title_mes_comp, seq_draw_title_handling, seq_draw_title_logo_large,
    seq_draw_title_end,
};
int (*short_seq_tbl[SHORT_SEQ_NUM])() = {
    short_seq_title_init, short_seq_title_fadein, seq_draw_title_image_comp, seq_draw_title_mes_focus_fadein, seq_draw_title_mes_comp,
    seq_draw_title_handling, seq_draw_title_logo_large, seq_draw_title_end,
};
static TitleParam param;
static char is_short_version = 0;               /* 1: the player comes back from the options or from loading */
static int logo_particle_step = 0;              /* MIST_... */
static sf2dQuad title_logo, title_large_logo, rights_quad;     /* rights_quad only gets colors, it is never drawn. Xbox, ORDER: its name is not the PC's (rights_img): there it lies elsewhere */
static unsigned int str_color;                  /* of the line about the rights. ORDER: keep the name (docs/evidence.md) */
static FadeWork fade_work;
static sfMenu menu_mng;
static LogoParticle *logo_particle[1024];
static sfObj *particle_obj[256];

// XBOX 0x00127810 PC 0x00527a50
void miscTitlePreStepSet(int step) { pre_step = step; }
static __inline int miscTitlePreStepGet(void) { return pre_step; }

/* one line of the menu, with its shadow */
static __inline void Mes(int id, int x, int y, unsigned int col)
{
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePutAlign(MES_PACK_COMMON, id, x + 2, y + 2, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
    sfMessageSetColorDirect(col);
    MessagePutAlign(MES_PACK_COMMON, id, x, y, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
}

/* Returns 1 if a step has lasted that long; 30 frames make a second. */
static __inline int is_time_over(unsigned int timer, float frames) { return timer >= TIME(frames); }

/* 0 to 1, fast at first.
   MATCH: `t - 1.0f` written out twice; with 1 taken off t first and `1.0f - t * t` seq_draw_title_mes_fadein differs in 135 bytes. */
static __inline float get_ratio(int cnt, int max_cnt)
{
    float t;

    if (cnt < 0) t = 0.0f;
    else if (cnt >= max_cnt) t = 1.0f;
    else {
        t = itof(cnt) / itof(max_cnt);
        t = 1.0f - (t - 1.0f) * (t - 1.0f);
    }
    return t;
}

/* 0 to 1, slow at first */
static __inline float get_ratio2(int cnt, int max_cnt)
{
    float t;

    if (cnt < 0) t = 0.0f;
    else if (cnt >= max_cnt) t = 1.0f;
    else {
        t = itof(cnt) / itof(max_cnt);
        t = t * t;
    }
    return t;
}

/* Sets param back to the start, all but is_rights_drawn. A function of its own here, whose name is ours; the PC has it in misc_TitleConstruct. */
// XBOX 0x00127820
static void title_param_init(TitleParam *p)
{
    p->timer = 0;
    p->blink_timer = 0;
    p->step_s = 0;
    p->step = 0;
    p->mes_color = 0;
    p->prologue_mes_y = itof(sfSysEnvDrawBufferHeight() + 8);   /* the program makes a float of it and an int again */
    p->mes_alpha = 0;
    p->logo_upset = 0;
    p->alpha = 0;
    p->is_handle_end = 0;
    p->is_large_step = 0;
    p->bokasi_size = 2;
    p->is_noise = 0;
    p->is_bgm_ok = 0;
    p->is_prologue_end = 0;
    p->is_level_select = 0;
    p->is_rights_ok = 0;
}

// XBOX 0x00127880 PC 0x00527a60
static void draw_font_level_select(void)
{
    int i;
    TitleParam *p = &param;

    sfMessageSetAlpha(p->mes_alpha);
    for (i = 0; i < sizeof(level_menu) / sizeof(level_menu[0]); i++) {
        if (i == menu_select) Mes(level_menu[i].mes_id, 256, MENU_Y + i * MENU_LINE, p->mes_color);
        else Mes(level_menu[i].mes_id, 256, MENU_Y + i * MENU_LINE, 0x404040);
    }
    sfMessageSetAlpha(0x80);
}

/* "Continue" is darker while there is nothing to continue. Saved games do not count: only a game played since the program was started can be continued
   (McIsContinueExist). */
// XBOX 0x00127930 PC 0x00527b10
static void draw_font_title_select(void)
{
    int i;
    TitleParam *p = &param;
    unsigned int v;

    sfMessageSetAlpha(p->mes_alpha);
    for (i = 0; sel[i].mes_id; i++) {
        if (i == menu_select) {
            if (sel[i].is_continue && !McIsContinueExist()) {
                v = p->mes_color >> 1 & 0x7f;
                Mes(sel[i].mes_id, 256, MENU_Y + i * MENU_LINE, v << 16 | v << 8 | v);
            } else {
                Mes(sel[i].mes_id, 256, MENU_Y + i * MENU_LINE, p->mes_color);
            }
        } else {
            if (sel[i].is_continue && !McIsContinueExist()) Mes(sel[i].mes_id, 256, MENU_Y + i * MENU_LINE, 0x101010);
            else Mes(sel[i].mes_id, 256, MENU_Y + i * MENU_LINE, 0x404040);
        }
        sfMessageSetColor(SF_MES_COLOR_WHITE);
    }
    sfMessageSetAlpha(0x80);
}

static __inline void draw_font(void)
{
    if (param.is_level_select) {
        waitScreenAllow();                      /* StepTitle has forbidden it in this frame; for the box that asks for a gamepad (wait_screen.c) */
        draw_font_level_select();
    } else {
        draw_font_title_select();
    }
}

// XBOX 0x00127a90 PC 0x00527c80
static void init_title_logo(void)
{
    sf2dConstruct(&title_logo, SF_2D_QUAD);
    sf2dQuadUseSprite(&title_logo);
    sf2dQuadSetXYWH(&title_logo, 320.0f, PC_Y(64), 512.0f, 120.0f);
    sf2dQuadSetOffsetXY(&title_logo, 256, 0);
    sf2dQuadSetColor(&title_logo, 0, 0, 0, 0);
    sf2dSetPrim(&title_logo, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dSetPrim(&title_logo, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dSetPrim(&title_logo, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&title_logo, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dQuadSetUV(&title_logo, 0, LOGO_V0, 512, LOGO_V1);
    sf2dSetTest(&title_logo, SF_2D_QUAD, TEST_ALL_ALPHA);
}

// XBOX 0x00127b60 PC 0x00527d50
static void init_title_large_logo(void)
{
    sf2dConstruct(&title_large_logo, SF_2D_QUAD);
    sf2dQuadUseSprite(&title_large_logo);
    sf2dQuadSetXYWH(&title_large_logo, 320.0f, PC_Y(64), 512.0f, 120.0f);
    sf2dQuadSetOffsetXY(&title_large_logo, 0, 150);
    sf2dQuadSetColor(&title_large_logo, 0, 0, 0, 0);
    sf2dSetPrim(&title_large_logo, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dSetPrim(&title_large_logo, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dSetPrim(&title_large_logo, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&title_large_logo, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dQuadSetUV(&title_large_logo, 0, LOGO_V0, 512, LOGO_V1);
    sf2dSetTest(&title_large_logo, SF_2D_QUAD, TEST_ALL_ALPHA);
}

/* ---------------------------------------------------------------- the steps of seq_tbl and short_seq_tbl. They return 1 when they are over

   First the logo alone, trembling, with grain over the picture: it comes, stays for a moment and goes. */
// XBOX 0x00127c30 PC 0x00527e20
static int seq_draw_title_init(TitleParam *p)
{
    sfSysEnvSetBlurRatio(0.6f);
    p->logo_upset = 1;
    p->is_noise = 1;
    p->alpha = 0;
    p->is_rights_ok = 0;
    p->is_rights_drawn = 0;
    return 1;
}

// XBOX 0x00127c60 PC 0x00527e50
int seq_draw_title_logo_fadein(TitleParam *p)
{
    int rtv = 0;
    sf2dQuad *img = &title_logo;
    float ratio = get_ratio2(p->timer, TIME(16));
    int alpha = ftoi(80.0f * ratio);
    unsigned int col = alpha << 24 | 0x808080;

    p->alpha = alpha;
    sf2dQuadSetColor(img, col, col, col, col);
    if (is_time_over(p->timer, 16)) rtv = 1;
    return rtv;
}

// XBOX 0x00127da0 PC 0x00527f30
int seq_draw_title_logo_wait(TitleParam *p)
{
    int rtv = 0;
    if (is_time_over(p->timer, 4)) rtv = 1;
    return rtv;
}

// XBOX 0x00127e00 PC 0x00527f80
static int seq_draw_title_logo_fadeout(TitleParam *p)
{
    int rtv = 0;
    sf2dQuad *img = &title_logo;
    float ratio = 1.0f - get_ratio(p->timer, TIME(12));
    int alpha = ftoi(80.0f * ratio);
    unsigned int col = alpha << 24 | 0x808080;

    p->alpha = alpha;
    sf2dQuadSetColor(img, col, col, col, col);
    if (is_time_over(p->timer, 12)) {
        p->logo_upset = 0;
        p->is_noise = 0;
        rtv = 1;
    }
    return rtv;
}

/* a moment of black, then the music */
// XBOX 0x00127f60 PC 0x00528080
int seq_draw_title_black_wait(TitleParam *p)
{
    int rtv = 0;

    if (is_time_over(p->timer, 16)) {
        sfSysEnvSetBlurRatio(0.3f);
        sfSdCallEx(TITLE_BGM, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        p->is_bgm_ok = 1;
        rtv = 1;
    }
    return rtv;
}

/* the background */
// XBOX 0x00127ff0 PC 0x00528100
int seq_draw_title_fadein(TitleParam *p)
{
    int rtv = 0;
    float ratio = get_ratio2(p->timer, TIME(60));
    int alpha = ftoi(128.0f * ratio);

    miscMorphSetAlpha(alpha);
    if (is_time_over(p->timer, 60)) rtv = 1;
    return rtv;
}

// XBOX 0x00128110 PC 0x005281d0
static int seq_draw_title_wait(TitleParam *p)
{
    int rtv = 0;
    if (is_time_over(p->timer, 30)) rtv = 1;
    return rtv;
}

/* The logo again, now still. draw_font shows nothing yet: mes_alpha is 0. */
// XBOX 0x00128170 PC 0x00528220
int seq_draw_title_title_logo_fadein(TitleParam *p)
{
    int rtv = 0;
    sf2dQuad *img = &title_logo;
    float ratio = get_ratio2(p->timer, TIME(60));
    int alpha = ftoi(128.0f * ratio);
    unsigned int col = alpha << 24 | 0x808080;

    sf2dQuadSetColor(img, col, col, col, col);
    if (is_time_over(p->timer, 60)) rtv = 1;
    draw_font();
    return rtv;
}

/* the menu, all lines dark */
// XBOX 0x001282c0 PC 0x00528320
int seq_draw_title_mes_fadein(TitleParam *p)
{
    int rtv = 0;
    float ratio = get_ratio(p->timer, TIME(20));
    int alpha = ftoi(128.0f * ratio);

    p->mes_color = 0x303030;
    p->mes_alpha = alpha;
    if (is_time_over(p->timer, 20)) rtv = 1;
    draw_font();
    return rtv;
}

// XBOX 0x00128410 PC 0x00528420
static int seq_draw_title_mes_wait(TitleParam *p)
{
    int rtv = 0;
    if (is_time_over(p->timer, 10)) rtv = 1;
    draw_font();
    return rtv;
}

/* the short version: background, logo, menu and the line about the rights together */
// XBOX 0x00128490 PC 0x00528490
static int short_seq_title_init(TitleParam *p)
{
    sfSysEnvSetBlurRatio(0.3f);
    p->alpha = 0;
    if (!p->is_bgm_ok) {
        sfSdCallEx(TITLE_BGM, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        p->is_bgm_ok = 1;
    }
    p->is_rights_ok = 1;
    return 1;
}

// XBOX 0x001284e0 PC 0x005284e0
int short_seq_title_fadein(TitleParam *p)
{
    int rtv = 0;
    sf2dQuad *img = &title_logo;
    float ratio = get_ratio2(p->timer, TIME(60));
    int alpha = ftoi(128.0f * ratio);
    unsigned int col = alpha << 24 | 0x808080;

    miscMorphSetAlpha(alpha);
    sf2dQuadSetColor(img, col, col, col, col);
    p->mes_alpha = alpha;
    str_color = alpha << 24 | 0x202020;
    p->mes_color = 0x303030;
    p->is_rights_drawn = 1;
    draw_font();
    if (is_time_over(p->timer, 60)) rtv = 1;
    return rtv;
}

/* Both versions from here on. The background, the logo and the menu are complete, also when the steps before were jumped over (seq_force_set). */
// XBOX 0x00128660 PC 0x00528600
int seq_draw_title_image_comp(TitleParam *p)
{
    sf2dQuadSetColor(&title_logo, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    miscMorphSetAlpha(0x80);
    sf2dQuadSetColor(&rights_quad, 0, 0, 0, 0);
    p->mes_color = 0x303030;
    p->mes_alpha = 0x80;
    p->logo_upset = 0;
    p->is_noise = 0;
    p->is_rights_ok = 1;
    draw_font();
    return 1;
}

/* the chosen line gets bright; in the long version the line about the rights comes in */
// XBOX 0x001286e0 PC 0x00528680
int seq_draw_title_mes_focus_fadein(TitleParam *p)
{
    int rtv = 0;
    float ratio = get_ratio(p->timer, TIME(20));
    int alpha = ftoi(128.0f * ratio);
    int v = ftoi(80.0f * ratio + 48.0f);

    p->mes_color = COL_GRAY(v);
    if (!p->is_rights_drawn) str_color = alpha << 24 | 0x202020;
    if (is_time_over(p->timer, 20)) {
        p->is_rights_drawn = 1;
        rtv = 1;
    }
    draw_font();
    return rtv;
}

// XBOX 0x00128890 PC 0x005287d0
static int seq_draw_title_mes_comp(TitleParam *p)
{
    sf2dQuadSetColor(&rights_quad, 0x80606060, 0x80606060, 0x80606060, 0x80606060);
    str_color = 0x80202020;
    p->mes_color = 0x808080;
    p->mes_alpha = 0x80;
    p->alpha = 0x80;
    p->blink_timer = 0;
    draw_font();
    logo_particle_step = MIST_LEAK;
    return 1;
}

/* until the player has chosen */
// XBOX 0x00128910 PC 0x00528850
int seq_draw_title_handling(TitleParam *p)
{
    draw_font();
    return p->is_handle_end;
}

/* Draws the menu for one more frame. The large logo that gave it its name does not come (is_large_step). */
// XBOX 0x00128940 PC 0x00528880
int seq_draw_title_logo_large(void)
{
    draw_font();
    return 1;
}

int seq_draw_title_end(void) { return 1; }

/* The player does not want to wait: straight to seq_draw_title_mes_comp, and from there to the menu. */
// XBOX 0x00128970 PC 0x005288b0
static void seq_force_set(void)
{
    TitleParam *p = &param;
    int i;
    int num = SEQ_NUM;

    int (**f)() = seq_tbl;
    if (is_short_version) {
        num = SHORT_SEQ_NUM;
        f = short_seq_tbl;
    }
    sfSysEnvSetBlurRatio(0.3f);
    for (i = 0; i < num; i++) {
        if (f[i] == seq_draw_title_mes_comp) {
            seq_draw_title_image_comp(p);
            p->step = i;
            p->step_s = 0;
            p->timer = 0;
            break;
        }
    }
    if (!p->is_bgm_ok) {
        sfSdCallEx(TITLE_BGM, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
        p->is_bgm_ok = 1;
    }
}

/* to the last step: the title is over */
// XBOX 0x00128a10 PC 0x00528950
static void seq_force_end(void)
{
    TitleParam *p = &param;

    p->step_s = 0;
    p->step = SHORT_SEQ_NUM - 1;
    if (!is_short_version) p->step = SEQ_NUM - 1;
    p->timer = 0;
    sfSysEnvSetBlurRatio(0.0f);
}

/* The chosen line goes from bright to dark and back in two seconds. */
// XBOX 0x00128a50 PC 0x00528990
static void font_blink(void)
{
    TitleParam *p = &param;
    float rad = PI2 * p->blink_timer / 60.0f;
    int v = ftoi(32.0f * sgMathCosF(rad)) + 0x80;

    v &= 0xff;
    p->mes_color = COL_GRAY(v);
    p->blink_timer++;
}

// XBOX 0x00128ad0 PC 0x00528a10
static int is_seq_handle_ok(void)
{
    TitleParam *p = &param;
    if (is_short_version) return short_seq_tbl[p->step] == seq_draw_title_handling;
    return seq_tbl[p->step] == seq_draw_title_handling;
}

static __inline int is_rights_draw_ok(void) { return param.is_rights_ok; }

/* The picture is loaded: everything back to the start. The version depends on where the player comes from. */
// XBOX 0x0012a290 PC 0x0052a670
static int misc_TitleConstruct(void)
{
    int prev;

    miscMorphBgInit();
    miscMorphSetAlpha(0);
    init_title_logo();
    init_title_large_logo();
    str_color = 0x202020;
    title_param_init(&param);
    menu_select = -1;
    logo_particle_step = MIST_NONE;
    lp_init();
    prev = miscTitlePreStepGet();
    if (prev >= STEP_MEM_LOAD && prev <= STEP_OPTION) is_short_version = 1;
    else is_short_version = 0;
    return 1;
}

/* The menu, and after "New Game" the difficulty. Returns the line that the player has taken, its place in sel, or -1 as long as he has
   taken none. Up and down choose a line, the action button or Start takes it. */
// XBOX 0x00128b10 PC 0x00528a50
static int misc_TitleHandle(void)
{
    static int selected_id = 0;
    static char load_first = 0;                     /* 1: "Load" has been preselected once */
    int rtv = -1;
    int level_sel;
    int i;
    _sfMenuObjRect rect;
    sfMenuCmd cmd;
    unsigned int rep = GamePadGetRepForMenu(0);

    sfStepPush();
    switch (sfStepGet()) {
    case MENU_STEP_INIT:                        /* builds the menu */
        sfMenuConstruct(&menu_mng);
        for (i = 0; sel[i].mes_id; i++) {
            rect.x = 64;
            rect.y = MENU_Y + i * MENU_LINE;
            rect.w = 96;
            rect.h = 16;
            sfMenuAdd(&menu_mng, rect);
        }
        /* Which line is chosen at first: "Continue" if there is something to continue; else, once, "Load" if sfNMcGetOptionFlag gives
           1; else the line of last time, but not "Continue".
           This step also runs when the player comes back from the difficulties, so then the cursor can go from "New Game" to "Continue". */
        if (McIsContinueExist()) {
            selected_id = LINE_CONTINUE;
        } else if (sfNMcGetOptionFlag() == 1 && !load_first) {
            selected_id = LINE_LOAD;
            load_first = 1;
        }
        if (selected_id == LINE_CONTINUE && !McIsContinueExist()) selected_id = sfNMcGetOptionFlag() == 1 ? LINE_LOAD : LINE_NEW_GAME;
        sfMenuSetCurSelId(&menu_mng, selected_id);
        menu_select = selected_id;
        sfStepUp();
        break;
    case MENU_STEP_SELECT:                      /* the menu */
        if (is_seq_handle_ok()) {
            font_blink();
            selected_id = sfMenuGetId(&menu_mng);
            menu_select = selected_id;
            if (IS_DECIDED) {
                if (selected_id != -1) {
                    if (sel[selected_id].nextstep == STEP_GAME && !sel[selected_id].is_continue) {          /* "New Game": on to the difficulties */
                        param.is_level_select = 1;
                        sfMenuDestruct(&menu_mng);
                        sfMenuConstruct(&menu_mng);
                        for (i = 0; i < sizeof(level_menu) / sizeof(level_menu[0]); i++) {
                            rect.x = 64;
                            rect.y = MENU_Y + i * MENU_LINE;
                            rect.w = 96;
                            rect.h = 16;
                            sfMenuAdd(&menu_mng, rect);
                        }
                        sfMenuSetCurSelId(&menu_mng, 1);                /* "Normal" */
                        menu_select = 1;
                        sfSeSysCallEx(SE_DECISION);
                        sfStepUp();
                    } else if (sel[selected_id].is_continue && !McIsContinueExist()) {
                        sfSeSysCallEx(SE_CANCEL);
                    } else {
                        sfSeSysCallEx(SE_START);
                        param.is_handle_end = 1;
                        rtv = selected_id;
                    }
                }
            } else if (rep & (SF_PAD_UP | SF_PAD_DOWN)) {
                if (rep & SF_PAD_UP) {
                    cmd = SF_MENU_UP;
                    sfSeSysCallEx(SE_SELECT);
                } else if (rep & SF_PAD_DOWN) {
                    cmd = SF_MENU_DOWN;
                    sfSeSysCallEx(SE_SELECT);
                }
                sfMenuHandle(&menu_mng, cmd);
                param.blink_timer = 0;
            }
        }
        break;
    case MENU_STEP_LEVEL:                       /* the difficulties */
        font_blink();
        level_sel = sfMenuGetId(&menu_mng);
        menu_select = level_sel;
        if (IS_DECIDED) {
            if (level_sel != -1) {
                sfSeSysCallEx(SE_START);
                GameSetGameLevel(level_menu[level_sel].level);
                param.is_handle_end = 1;
                rtv = selected_id;
            }
        } else if (GamePadChkTrg(0, KEY_CANCEL)) {      /* back to the menu */
            sfMenuDestruct(&menu_mng);
            menu_select = LINE_NEW_GAME;
            param.is_level_select = 0;
            sfSeSysCallEx(SE_CANCEL);
            sfStepSet(MENU_STEP_INIT);
        } else if (rep & (SF_PAD_UP | SF_PAD_DOWN)) {
            if (rep & SF_PAD_UP) {
                cmd = SF_MENU_UP;
                sfSeSysCallEx(SE_SELECT);
            } else if (rep & SF_PAD_DOWN) {
                cmd = SF_MENU_DOWN;
                sfSeSysCallEx(SE_SELECT);
            }
            sfMenuHandle(&menu_mng, cmd);
            param.blink_timer = 0;
        }
        break;
    }
    sfStepPop();
    return rtv;
}

// XBOX 0x00128ef0 PC 0x00529180
static void draw_black_bg(void)
{
    static sf2dQuad img;
    static char flag = 0;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&img, 0, 0, 0, 0);
        flag++;
    }
    sf2dDraw(&img, SF_2D_QUAD);
}

static __inline void draw_bg(void)
{
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_BG);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_BG);
    miscMorphBgDraw(tex, cbp);
}

// XBOX 0x00128f70 PC 0x00529200
static void draw_logo(void)
{
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_PARTS);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_PARTS);

    sf2dSetTexData(&title_logo, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&title_logo, SF_2D_QUAD, cbp, 0);
    sf2dQuadRawXY(1);
    sf2dDraw(&title_logo, SF_2D_QUAD);
    sf2dQuadRawXY(0);
}

/* draws what draw_logo2 has gathered */
// XBOX 0x00128fe0 PC 0x00529270
static void draw_logo2_end(void)
{
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_PARTS);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_PARTS);
    pcTexSet(tex, 0);
    pcTexSetClut(cbp, 0, 0);
    pcPrimDraw(ALPHA_MIX_80, PRIM_LOGO, TEST_ALL, 1, tex, -1.0f, -1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_640);
}

/* Gathers the logo for draw_logo2_end, with its corners 60 pixels to the right of v. Returns 1. */
// XBOX 0x00129050 PC 0x005292e0
static int draw_logo2(UpsetVertex *v)
{
    pcVertex p[4];
    int i;

    for (i = 0; i < 4; i++) {
        p[i].x = (float)(v[i].x + 60);
        p[i].y = (float)v[i].y;
        p[i].z = PC_Z_SHAPES;
        p[i].col = v[i].abgr;
        if (i % 2) p[i].u = 640.0f;
        else p[i].u = 0.0f;
        if (i / 2) p[i].v = LOGO_V1;
        else p[i].v = LOGO_V0;
    }
    pcPrimQuad(&p[0], &p[1], &p[3], &p[2]);
    return 1;
}

/* Three trembling copies, each of them drawn in half of the frames, at random. */
// XBOX 0x00129180 PC 0x00529390
static void draw_upset_logo(void)
{
    static UpsetVertex v0[4] = { { 40, 34, 0x40808080 }, { 680, 34, 0x40808080 }, { 0, 188, 0x40808080 }, { 640, 188, 0x40808080 } };
    static UpsetVertex v1[4] = { { -20, 51, 0x50808080 }, { 660, 51, 0x50808080 }, { -20, 205, 0x50808080 }, { 660, 205, 0x50808080 } };
    static UpsetVertex v2[4] = { { 0, 68, 0x40808080 }, { 640, 68, 0x60808080 }, { 0, 188, 0x50808080 }, { 640, 188, 0x30808080 } };
    static UpsetVertex v3[4] = { { 0, 68, 0x80808080 }, { 640, 68, 0x80808080 }, { 0, 257, 0x808080 }, { 640, 257, 0x808080 } };
    UpsetVertex *v[4] = { v0, v1, v2, v3 };
    int flag = 0;
    int is_drawn = 0;
    int i;

    pcPrimClear();
    for (i = 0; i < 3u; i++) {
        UpsetVertex tmp[4];
        int j;
        int alpha = param.alpha;
        float r = itof(alpha) / 128.0f;
        for (j = 0; j < 4; j++) {
            float a;
            int ia;
            tmp[j].x = v[i][j].x + (sgMathRandI() % 8 - 3) * 1.25f;
            tmp[j].y = v[i][j].y + (sgMathRandI() % 8 - 3) * (480.0f / 448.0f);
            a = (v[i][j].abgr >> 24) * r;
            ia = ftoi(a);
            tmp[j].abgr = (v[i][j].abgr & 0xffffff) | ia << 24;
        }
        if (sgMathRandI() & 1) {
            is_drawn |= draw_logo2(tmp);
            flag++;
        }
        /* Never true: i ends at 2. So v3 is never drawn, and in one trembling frame out of eight there is no logo. */
        if (i == 3 && flag == 0) is_drawn |= draw_logo2(tmp);
    }
    if (is_drawn) draw_logo2_end();
}

/* Sixteen copies, each a little larger. Never called: is_large_step stays 0. */
// XBOX 0x00129310 PC 0x00529530
static void draw_large_logo(void)
{
    int i;
    float scale;
    unsigned int col;
    sf2dQuad *img = &title_large_logo;
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_PARTS);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_PARTS);
    float s;

    sf2dSetTexData(img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(img, SF_2D_QUAD, cbp, 0);
    scale = title_logo.scale_x;
    col = (unsigned char)(title_large_logo.col[0] >> 24) << 24 | 0x808080;
    sf2dQuadSetColor(img, col, col, col, col);
    for (i = 0; i < 16; i++) {
        s = scale + i * 0.00625f;
        sf2dQuadSetScaleX(img, s);
        sf2dQuadSetScaleY(img, s);
        sf2dDraw(img, SF_2D_QUAD);
    }
    draw_logo();
}

/* the line at the bottom: who owns the rights */
// XBOX 0x00129440 PC 0x00529650
static void draw_rights(void)
{
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_PARTS);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_PARTS);

    pcTexSet(tex, 0);
    pcTexSetClut(cbp, 0, 0);
    pcPrimClear();
    pcPrimRect(64.0f, PC_Y(380), (float)(sfSysEnvDrawBufferWidth() + 64), PC_Y(380) + 48.0f,
        0.0f, 400.0f, (float)sfSysEnvDrawBufferWidth(), 448.0f, str_color, str_color);
    pcPrimDraw(ALPHA_MIX_80, PRIM_LOGO, TEST_ALL, 1, tex, -1.0f, -1.0f, 0, PC_Z_SHAPES, 1, PC_SPACE_640);
}

/* Runs the current step, then draws the title. Behind the last step only the drawing goes on: the menu, which the steps draw, is gone. */
// XBOX 0x00129500 PC 0x00529720
static void misc_TitleBaseDraw(void)
{
    TitleParam *p = &param;
    int step = p->step;
    int num = SEQ_NUM;
    int ret;

    if (is_short_version) num = SHORT_SEQ_NUM;
    if (step >= 0 && step < num) {
        if (is_short_version) ret = short_seq_tbl[step](p);
        else ret = seq_tbl[step](p);
        p->timer++;
        if (ret) {
            p->step++;
            p->step_s = 0;
            p->timer = 0;
        }
    }

    draw_black_bg();
    draw_bg();
    if (logo_particle_step < MIST_BLOW) {
        if (p->logo_upset) draw_upset_logo();
        else if (p->is_large_step) draw_large_logo();
        else draw_logo();
    }
    if (is_rights_draw_ok()) draw_rights();
    if (p->is_large_step) sfFilterBlur(p->bokasi_size);
    if (p->is_noise) GameFilterNoiseDrawForce(0x80);
}

/* The fade of the whole screen: at depth 128 it is black. fade_in and fade_out return 1 when they are over. wait: the frames until the film. */
static __inline void fade_start(FadeWork *fade, float depth, float speed, int wait)
{
    fade->depth = depth;
    fade->wait = wait;
    fade->speed = speed;
}

static __inline void fade_set_speed(FadeWork *fade, float speed) { fade->speed = speed; }

static __inline int fade_in(FadeWork *fade)
{
    int rtv = 0;

    fade->depth -= fade->speed;
    if (fade->depth <= 0.0f) {
        fade->wait = 0;
        fade->depth = 0.0f;
        rtv = 1;
    }
    return rtv;
}

static __inline int fade_out(FadeWork *fade)
{
    int rtv = 0;

    fade->depth += fade->speed;
    if (fade->depth >= 128.0f) {
        fade->wait = 0;
        fade->depth = 128.0f;
        rtv = 1;
    }
    return rtv;
}

static void misc_TitleParticleExec(void), misc_TitleParticleDraw(void);
static void lp_end(void);

/* One frame of the title. Returns 0 while it goes on, at the end the program's next step (STEP_...).
   The film comes one minute after the last button or push of the right stick. The left stick does not count, though it moves the cursor too. */
// XBOX 0x0012a310 PC 0x0052a760
int TitleDrawMain(void)
{
    static int next_step = -1;
    static char draw_flag = 0;
    static int selected = -1;
    int next_step_go = 0;
    float ana_r_x = sgMathAbsF(GamePadGetAnalogRX(0));
    float ana_r_y = sgMathAbsF(GamePadGetAnalogRY(0));

    sfStepPush();
    switch (sfStepGet()) {
    case TITLE_STEP_LOAD:                       /* loads the pictures */
        draw_flag = 0;
        sfFileLoad(TITLE_TEX);
        sfStepUp();
    /* fall through */
    case TITLE_STEP_LOAD_WAIT:
        if (sfFileWait(1) == 1) {
            misc_TitleConstruct();
            fade_start(&fade_work, 128.0f, 2.0f, sfSysEnvFPS() * 60);
            sfStepUp();
        }
        break;
    case TITLE_STEP_BLACK:                      /* about two seconds of black: nothing is drawn yet */
        /* BUG (original): the action button or Start was to end them, but the brackets are wrong: with Start this asks for KEY_CANCEL (1), else for
           KEY_ACTION (0). So Start alone does nothing here. */
        if (GamePadChkTrg(0, KEY_ACTION || (sfPadGetTrigger(0) & SF_PAD_START))) {
            fade_set_speed(&fade_work, 6.0f);
            fade_work.depth = 0.0f;
        }
        if (fade_in(&fade_work)) {
            fade_work.wait = sfSysEnvFPS() * 60;
            draw_flag = 1;
            selected = -1;
            sfStepUp();
        }
        break;
    case TITLE_STEP_SHOW:                       /* the title, until the player has chosen or the minute is over */
        if (fade_work.wait) fade_work.wait--;
        if (sfPadGet(0)) {
            if (IS_DECIDED && !is_seq_handle_ok()) seq_force_set();
            fade_work.wait = sfSysEnvFPS() * 60;
        } else if (ana_r_x >= 0.5f || ana_r_y >= 0.5f) {
            fade_work.wait = sfSysEnvFPS() * 60;
        }
        if (fade_work.wait <= 0) {
            fade_work.wait = sfSysEnvFPS() * 60;
            next_step = STEP_MOVIE_DEMO;
            sfStepUp();
        } else {
            float fps;
            selected = misc_TitleHandle();
            if (selected != -1) {
                logo_particle_step = MIST_BEGIN;
                fade_work.wait = sfSysEnvFPS() * 60;
                fps = sfSysEnvFPS();
                fade_set_speed(&fade_work, 128.0f / fps);
                next_step = sel[selected].nextstep;
                sfStepUp();
            }
        }
        break;
    case TITLE_STEP_CHOSEN:                     /* the music fades; both branches are the same */
        sfSdStop(TITLE_BGM, SD_FADE_0_5_SEC);
        param.is_bgm_ok = 0;
        if (next_step == STEP_GAME) sfStepSet(TITLE_STEP_FADE_OUT);
        else sfStepSet(TITLE_STEP_FADE_OUT);
        break;
    case TITLE_STEP_PROLOGUE:                   /* never reached */
        if (GamePadChkTrg(0, KEY_ACTION) || param.is_prologue_end) sfStepSet(TITLE_STEP_FADE_OUT);
        break;
    case TITLE_STEP_FADE_OUT:
        if (fade_out(&fade_work)) {
            draw_flag = 0;
            fade_work.depth = 128.0f;
            gamew.continue_play = 0;
            gamew.load_stage_start = LOAD_START_NEW;
            /* load_stage_start is for GameStageStart.
               BUG (original): before the film selected is -1, so this reads the memory in front of sel. It does no harm: what lies there (0x2e59a8:
               the numbers of sh4.h, 1.0f and then a 0) is neither STEP_MEM_LOAD nor a "continue". */
            if (sel[selected].nextstep == STEP_MEM_LOAD) {
                gamew.load_stage_start = LOAD_START_SAVED;
            } else if (sel[selected].is_continue) {
                gamew.continue_play = 1;
                gamew.load_stage_start = LOAD_START_CONTINUE;
            }
            sfStepUp();
        }
        param.mes_alpha = 128.0f - fade_work.depth;             /* seen only before the film: after a choice the menu is gone already */
        break;
    case TITLE_STEP_END:                        /* cleans up */
        lp_end();
        logo_particle_step = MIST_NONE;
        sfMenuDestruct(&menu_mng);
        seq_force_end();
        next_step_go = 1;
        break;
    }
    sfStepPop();
    misc_TitleParticleExec();
    if (draw_flag) {
        misc_TitleBaseDraw();
        misc_TitleParticleDraw();
    }
    sfFilterAutoFadeSetCurrent(ftoi(fade_work.depth));
    if (next_step_go) {
        sfSdStopAllForce();
        return next_step;
    }
    return 0;
}

/* ---------------------------------------------------------------- the mist

   1024 clouds, each a piece of the logo's picture, kept four by four in the memory of 256 objects ("lp" for logo particle) */
// XBOX 0x00129600 PC 0x00529820
static void lp_init(void)
{
    int i;
    int particle_cnt = 0;
    sfObj **obj = particle_obj;

    memset(particle_obj, 0, sizeof(particle_obj));
    memset(logo_particle, 0, sizeof(logo_particle));
    for (i = 0; i < 256; i++, obj++) {
        int j;
        sfObj *o = sfObjAllocate();
        *obj = o;
        if (o) {
            sfObjConstruct(o, sfObjFuncDummy);
            for (j = 0; j < 4; j++) {
                void *wk = sfObjWorkAllocateAlign16(o, sizeof(LogoParticle));
                if (wk && particle_cnt < 1024) logo_particle[particle_cnt++] = wk;
            }
        }
    }
}

static __inline void lp_one_init(LogoParticle *p)
{
    if (p) {
        memset(p, 0, sizeof(LogoParticle));
        p->pos_x = 0.0f;
        p->pos_y = 0.0f;
        p->w = 1.0f;
        p->h = 1.0f;
        p->vx = 0.0f;
        p->vy = 0.0f;
        p->ax = 0.0f;
        p->ay = 0.0f;
        p->a = 0x80;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->scale = 1.0f;
        p->timer = sfSysEnvFPS();
        p->is_alive = 1;
    }
}

/* Returns a free one, made ready, or 0 if all are in use. */
// XBOX 0x00129690 PC 0x005298b0
static LogoParticle *lp_get_particle(void)
{
    LogoParticle **p = logo_particle;
    int i;

    for (i = 0; i < 1024u; p++, i++) {
        if (*p && !(*p)->is_alive) {
            lp_one_init(*p);
            return *p;
        }
    }
    return 0;
}

static __inline int lp_one_update(LogoParticle *p)
{
    if (p && p->is_alive) {
        p->pos_x += p->vx;
        p->pos_y += p->vy;
        p->vx += p->ax;
        p->vy += p->ay;
    }
    if (--p->timer <= 0) p->is_alive = 0;
    return p->is_alive;
}

// XBOX 0x00129720 PC 0x00529930
static void lp_all_update(void)
{
    LogoParticle **p = logo_particle;
    int i;
    for (i = 0; i < 1024u; i++, p++) {
        if (*p && (*p)->is_alive) lp_one_update(*p);
    }
}

// XBOX 0x00129a40 PC 0x00529b90
static void lp_all_die(void)
{
    LogoParticle **p = logo_particle;
    int i;
    for (i = 0; i < 1024u; i++, p++) {
        if (*p) (*p)->is_alive = 0;
    }
}

// XBOX 0x00129a90 PC 0x00529c10
static void lp_end(void)
{
    sfObj **obj = particle_obj;
    int i;

    lp_all_die();
    for (i = 0; i < 256; i++, obj++) {
        if (*obj) {
            sfObjDestruct(*obj);
            *obj = 0;
        }
    }
}

/* the frames of a second and one more. The 128 looks like a fading alpha, but nothing makes these clouds fainter */
static __inline int mist_time(void) { return 128.0f / (128.0f / sfSysEnvFPS()) + 1.0f; }

/* The whole logo turned into mist: 16 layers of 16 x 4 pieces of its picture, all 1024 clouds. timer: the further right, the later a piece moves.
   MATCH: the whole numbers go through itof, here and in generate_leak_mist. Certain: the program turns each into a float when it runs
   (0x129ae0: mov eax, 0x1e; cvtsi2ss), where the compiler would work a written constant out itself; with `LOGO_H / 4` or `LOGO_X` without
   itof 329 and 236 bytes differ here, with `LOGO_Y` 330 there. */
// XBOX 0x00129ac0 PC 0x00529c40
static void generate_mist(void)
{
    int i;
    LogoParticle *p;
    int h, v;

    for (i = 0; i < 16; i++) {
        for (v = 0; v < 4; v++) {
            float height = itof(LOGO_H / 4);
            float dy = height * v;
            float y = dy + itof(LOGO_Y);
            for (h = 0; h < 16; h++) {
                float width = itof(LOGO_W / 16);
                float dx = width * h;
                float x = dx + itof(LOGO_X);
                p = lp_get_particle();
                if (p) {
                    float u0, v0, u1, v1;
                    p->pos_x = x;
                    p->pos_y = y;
                    p->w = width;
                    p->h = height;
                    p->a = 0x10;
                    p->r = 0x80;
                    p->g = 0x80;
                    p->b = 0x80;
                    u0 = dx;
                    v0 = dy + LOGO_V0;
                    u1 = u0 + width;
                    v1 = v0 + height;
                    if (u1 > 512.0f) u1 = 512.0f;
                    if (v1 > LOGO_V1) v1 = LOGO_V1;
                    p->u0 = u0;
                    p->v0 = v0;
                    p->u1 = u1;
                    p->v1 = v1;
                    p->timer = h / 2 * 2;
                    p->work = itof(mist_time());
                }
            }
        }
    }
}

static __inline void lp_set_step(LogoParticle *p, int step) { p->step = step; p->s_step = 0; }

/* The pieces start from the left to the right, two columns at a time. Each flies off in a direction of its own, grows, and is gone after a second. */
// XBOX 0x00129c60 PC 0x00529db0
static void exec_mist(void)
{
    static float scale_ratio = 1.005f;
    LogoParticle **p = logo_particle;
    int i;

    for (i = 0; i < 1024u; i++, p++) {
        if (*p && (*p)->is_alive) {
            int step = (*p)->step;
            if (step == CLOUD_WAIT) {
                if ((*p)->timer <= 1) {
                    float rad = sgMathRandFs() * PI2;
                    float vx, vy, ax, ay;
                    int timer;
                    if (rad < 0.0f) rad += PI2;
                    if (rad > PI2) rad -= PI2;
                    vx = 2.0f * 1.25f * sgMathSinF(rad);
                    vy = 2.0f * 1.25f * sgMathCosF(rad);
                    ax = 0.05f * 1.25f * sgMathSinF(rad);
                    ay = 0.05f * 1.25f * sgMathCosF(rad);
                    (*p)->vx = vx;
                    (*p)->vy = vy;
                    (*p)->ax = ax;
                    (*p)->ay = ay;
                    timer = mist_time();                    /* MATCH: through a local, or two instructions change places */
                    (*p)->timer = timer;
                    lp_set_step(*p, step + 1);
                }
            } else {
                (*p)->scale *= scale_ratio;
            }
        }
    }
}

/* In one frame out of four at random: obj_num clouds or more, but fewer than twice as many, which leave the logo to the right. */
// XBOX 0x00129dc0 PC 0x00529ef0
static void generate_leak_mist(int obj_num)
{
    int n, i;
    LogoParticle *p;

    if (obj_num == 0) obj_num = 4;              /* never true, like n == 0 below: obj_num is 4 to 16 */
    if (sgMathRandI() % 4 == 0) {
        n = sgMathRandI() % obj_num + obj_num;
        if (n == 0) n++;
        for (i = 0; i < n; i++) {
            p = lp_get_particle();
            if (p) {
                unsigned char a = sgMathRandI() % 32 + 0x40;
                unsigned char c = 0x80;
                float dx = sgMathRandI() % 512;
                float x = dx + itof(LOGO_X);
                float dy = sgMathRandI() % 120;
                float y = dy + itof(LOGO_Y);
                float u0, v0, u1, v1;
                float rad = sgMathRandFs() * PI2;
                float vx, vy, ax, ay;
                int timer = sgMathRandI() % 30 + sfSysEnvFPS();
                p->a = a;
                p->r = c;
                p->g = c;
                p->b = c;
                p->pos_x = x;
                p->pos_y = y;
                p->w = 40.0f;
                p->h = PC_Y(32);
                u0 = dx;
                v0 = dy + LOGO_V0;
                u1 = u0 + 40.0f;
                v1 = v0 + PC_Y(32);
                if (u1 > 512.0f) u1 = 512.0f;
                if (v1 > LOGO_V1) v1 = LOGO_V1;
                p->u0 = u0;
                p->v0 = v0;
                p->u1 = u1;
                p->v1 = v1;
                if (rad < 0.0f) rad += PI2;
                if (rad > PI2) rad -= PI2;
                vx = sgMathAbsF(0.5f * 1.25f * sgMathSinF(rad));
                vy = 0.0f;
                ax = sgMathAbsF(0.01f * 1.25f * sgMathSinF(rad));
                ay = 0.0f;
                p->vx = vx;
                p->vy = vy;
                p->ax = ax;
                p->ay = ay;
                p->timer = timer;
                p->work = itof(timer);
            }
        }
    }
}

/* Sets a cloud's size. The name is ours.
   MATCH: exec_leak_mist stores a cloud's scale onto itself through this function. Certain: the Xbox program reads scale and stores it back
   unchanged (0x12a0ce to 0x12a0d3). Written in place as `x = x`, through a local `scale` (the prototype and the PC have one), times 1.0f,
   plus 0.0f, or without the line, the compiler drops the store: 206 bytes where the program has 214. Through this function it stays.
   Not known: what the developers' text had there (the prototype has two lines without code between the read and the store). */
static __inline void lp_set_scale(LogoParticle *p, float scale) { p->scale = scale; }

/* They fade out. scale is only set to itself: these clouds do not grow. */
// XBOX 0x0012a010 PC 0x0052a170
static void exec_leak_mist(void)
{
    LogoParticle **p = logo_particle;
    int i;

    for (i = 0; i < 1024u; i++, p++) {
        if (*p && (*p)->is_alive) {
            int timer = (*p)->timer;
            float max_timer = (*p)->work;
            float ratio = get_ratio2(timer, max_timer);
            int alpha = itof((*p)->a) * ratio;
            (*p)->a = itof(alpha);
            lp_set_scale(*p, (*p)->scale);        /* MATCH: see lp_set_scale */
        }
    }
}

/* One frame of the mist. While it leaks it gets thicker, by obj_num. */
// XBOX 0x0012a0f0 PC 0x0052a4d0
static void misc_TitleParticleExec(void)
{
    static int obj_num = 4;

    switch (logo_particle_step) {
    case MIST_NONE:
    default:
        obj_num = 4;
        break;
    case MIST_LEAK:
        if (obj_num < 16 && sgMathRandI() % 16 == 0) obj_num++;
        generate_leak_mist(obj_num);
        exec_leak_mist();
        break;
    case MIST_BEGIN:
    case MIST_BLOW:
        if (logo_particle_step == MIST_BEGIN) {
            lp_all_die();
            generate_mist();
            logo_particle_step = MIST_BLOW;
        }
        exec_mist();
        break;
    }
    lp_all_update();
}

static __inline unsigned int lp_color(LogoParticle *p) { return p->a << 24 | p->b << 16 | p->g << 8 | p->r; }

// XBOX 0x0012a170 PC 0x0052a560
void misc_TitleParticleDraw(void)
{
    int i;
    LogoParticle **p = logo_particle;
    sgTexData *tex = sf2dGetTex(TITLE_TEX, PICT_PARTS);
    unsigned int cbp = sf2dGetCBP(TITLE_TEX, PICT_PARTS);

    pcTexSet(tex, 0);
    pcTexSetClut(cbp, 0, 0);
    pcPrimClear();
    for (i = 0; i < 1024u; i++, p++) {
        if (*p && (*p)->is_alive) {
            float x1 = (*p)->pos_x + (*p)->w * (*p)->scale;
            float y1 = (*p)->pos_y + (*p)->h * (*p)->scale;
            float u0 = (*p)->u0;
            float v0 = (*p)->v0;
            float u1 = (*p)->u1;
            float v1 = (*p)->v1;
            pcPrimRect((*p)->pos_x, (*p)->pos_y, x1, y1, u0, v0, u1, v1,
                lp_color(*p), lp_color(*p));
        }
    }
    pcPrimDraw(ALPHA_MIX_80, PRIM_RECT_TEX_GOURAUD, TEST_ALL_ALPHA, 1, tex, -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);
}

/* STAND-IN (docs/stand-ins.md): showed a notice before the title. The program has only its variables; what it did is not written here. Never called. */
static void miscTitleNotice(void)
{
    static int draw_flag = 0;
    static unsigned int count = 0;
    if (!draw_flag) { draw_flag = 1; count = 0; }
    count++;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
