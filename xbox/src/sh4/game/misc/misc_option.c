/* sh4/game/misc/misc_option.c: the options: their values, and the menu in which the player changes them, from the title or from the pause.

   The menu has two pages ("Option 1" and "Option 2"). A line has its name on the left and the present choice on the right, and a text at the bottom
   explains the chosen line. Up and down choose a line, left and right change it; the white and black buttons (SF_PAD_L1, SF_PAD_R1) turn the page. A line that
   was changed is yellow, the chosen one red. Two lines open a screen of their own, with the action button: the buttons (misc_keyconf.c), and
   brightness and contrast (misc_opt_screen.c). Whoever leaves with a change is asked "Do you want to change the options?".
   A third page with four test options of the developers is still in the tables, but no key leads to it. The PC's lines for the mouse, the
   resolution, the gamma, the sound output and the shadows do not exist here; the two for the first-person view have moved to the screen of the
   buttons.

   Where the choice is kept: option_mng.option_val. The whole game reads it through miscOptionGetPtr, so a change counts at once, while the menu
   is still open. No brings back pre_option_val, the copy opt_Init made. The menu itself writes no save file: saving a game does (save_data.c).

   miscOptionMain is called in every frame. The functions below it have steps inside steps (miscStepPush, misc_map_memo.c):
   miscOptionMain (which screen) > opt_Main (fade in, menu, question, fade out) > opt_Exec (one page, or two while they change) > opt_Select (the
   buttons), which calls the line's own change_... function from the tables option1_item to option3_item. */
#include "game_misc.h"
#include "misc_option.h"
#include "sys_sound.h"
#include "game_message.h"
#include "pc_save.h"            /* xboxLanguageGet */
#include <stdlib.h>

enum { PAGE_1, PAGE_2, PAGE_TEST, PAGE_NUM };
#define PAGE_LAST PAGE_2                        /* the last page that the player can reach */
/* the lines of the pages, in the order of option1_item to option3_item */
enum { ITEM1_BRIGHTNESS, ITEM1_LANGUAGE, ITEM1_SUBTITLES, ITEM1_VIBRATION, ITEM1_BGM_VOL, ITEM1_SE_VOL, ITEM1_EXIT, ITEM1_NUM };
enum {
    ITEM2_KEYCONF, ITEM2_WALK_OR_RUN, ITEM2_NOISE, ITEM2_BLOOD, ITEM2_HEAD_MOTION, ITEM2_HIDE_GAUGE, ITEM2_HIDE_ICON, ITEM2_EXIT, ITEM2_NUM
};
enum { TEST_EXT_000, TEST_EXT_001, TEST_EXT_002, TEST_EXT_003, TEST_EXIT, TEST_NUM };

/* The player's wish on its way up through three functions, each with numbers of its own. The place of the picture is never asked for. */
enum { CHANGE_NONE, CHANGE_PAGE, CHANGE_KEYCONF, CHANGE_BRIGHTNESS, CHANGE_SCREEN_POS, CHANGE_END };           /* what a change function returns */
enum { SELECT_NONE, SELECT_END, SELECT_PAGE, SELECT_KEYCONF, SELECT_BRIGHTNESS, SELECT_SCREEN_POS };           /* what opt_Select returns */
enum { NEXT_NONE, NEXT_END, NEXT_KEYCONF, NEXT_BRIGHTNESS, NEXT_SCREEN_POS };           /* what opt_Exec and opt_Main return; OptMng.next_step */

/* the steps of miscOptionMain, opt_Main and opt_Confirm */
enum {
    MAIN_INIT, MAIN_LOAD, MAIN_MENU, MAIN_KEYCONF, MAIN_BRIGHTNESS, MAIN_SCREEN_POS,
    MAIN_CLOSE = 100, MAIN_FADE_IN
};
enum { MENU_BEGIN, MENU_FADE_IN, MENU_WAIT, MENU_EXEC, MENU_CONFIRM, MENU_FADE_OUT };
enum { CONFIRM_CHECK, CONFIRM_ASK, CONFIRM_WAIT, CONFIRM_END = 100 };
/* of opt_tex_load */
#define TEX_STEP_LOAD 0
#define TEX_STEP_WAIT 1
/* of opt_Select */
#define SELECT_STEP_WAIT  0                     /* for the player */
#define SELECT_STEP_MOVED 1                     /* another line is chosen */
/* of opt_Change */
#define CHANGE_STEP_BEGIN 0
#define CHANGE_STEP_SLIDE 1
#define CHANGE_STEP_END   2
/* of opt_Exec */
#define EXEC_STEP_INIT   0
#define EXEC_STEP_SELECT 1
#define EXEC_STEP_CHANGE 2                      /* the page turns */
/* of opt_FadeIn */
#define FADE_IN_STEP_INIT 0
#define FADE_IN_STEP_RUN  1

/* OptMng.active_change_flag: why the page changes */
#define TURN_BY_ARROW 1                         /* the white or black button */
#define TURN_BY_LINE  2                         /* a line of the menu; never */

/* what opt_Confirm returns; 0: not decided yet */
#define CONFIRM_LEAVE 1
#define CONFIRM_BACK  (-1)                      /* back into the menu */

enum { SE_CHANGE = 0x9c43, SE_VOLUME = 0x9c45 };

/* texts of pack 0, named after the English ones */
enum {
    MES_HEAD_MOTION = 0x20, MES_HIDE_GAUGE, MES_HIDE_ICON, MES_VIBRATION, MES_SOUND, MES_BGM_VOL, MES_SE_VOL, MES_BUTTON_CONFIG,
    MES_LANGUAGE = 0x2a, MES_SUBTITLES, MES_BLOOD_COL,
    MES_NOISE = 0x2f, MES_ON = 0x31, MES_OFF, MES_STEREO = 0x34, MES_MONAURAL, MES_PAGE_1, MES_PAGE_2,
    MES_OWN_LANGUAGE,                           /* each pack has the name of its own language here, but the English one "Japanese" */
    MES_ENGLISH, MES_SLIGHT, MES_RED, MES_GREEN, MES_PURPLE,
    MES_RUN = 0x69, MES_WALK, MES_DEFAULT_CONTROL = 0x6d,
    MES_BTN_L = 0x80, MES_BTN_R = 0x83          /* pictures of the white and black buttons */
};
#define MES_TEST(n) (0x80000000 | (n))          /* texts of the test options, from a list that the program does not have */
/* the explanations at the bottom of the screen. Where an option has several, the others follow the one named here */
enum {
    MES_EXPL_HEAD_MOTION = 0x51, MES_EXPL_HIDE_GAUGE = 0x54, MES_EXPL_HIDE_ICON = 0x56, MES_EXPL_VIBRATION = 0x58,
    MES_EXPL_STEREO = 0x5a, MES_EXPL_MONAURAL, MES_EXPL_BGM_VOL, MES_EXPL_SE_VOL, MES_EXPL_BUTTON_CONFIG, MES_EXPL_BRIGHTNESS,
    MES_EXPL_LANGUAGE = 0x61, MES_EXPL_SUBTITLES, MES_EXPL_BLOOD_COL = 0x64, MES_EXPL_NOISE = 0x67, MES_EXPL_WALK = 0x6b, MES_EXPL_RUN
};

#define VOLUME_MAX 10
#define MESH 8                                  /* the background is a mesh of 8 x 8 cells, see morph_reset */
#define POINTS (MESH + 1)

/* the layout, in pixels of the PS2's 512 x 448 screen */
#define ROW_X 104
#define ROW_Y 96                                /* the first line, and from line to line */
#define ROW_H 32
#define VAL_X 324
#define ARROW_L 20                              /* the two arrows beside the chosen line's value, from VAL_X */
#define ARROW_R 124
#define VOL_ARROW_R 100                         /* the right one stands closer to the bars of a volume */
#define BTN_X (VAL_X + 64)                      /* the picture of the action button behind "Press" */
#define TITLE_X 40
#define TITLE_Y 60
#define MARGIN 40.0f                            /* the arrows at the top, which stand for the other page, and the white and black buttons beside them */
#define TRI_W 8.0f
#define TRI_Y 34.0f
#define EXPL_X 64
#define EXPL_Y 360
#define SLIDE_TIME 10                           /* frames for turning a page */
#define FADE_SPEED 8

typedef struct {                                /* one line of the menu */
    int (*change)();                            /* 00 called when the line is used; returns CHANGE_... */
    int (*get_val)(void);                       /* 04 the choice made now; -1: a line without choices */
    int buru_cnt;                               /* 08 above 0: for so many frames the line still shakes ("buru") */
    int *MesId_val;                             /* 0c the texts of the choices */
    int MesId_val_num;                          /* 10 */
    int MesId_item;                             /* 14 the text of its name */
    int (*get_expl_mes_id)(void);               /* 18 the text of its explanation; 0: none */
} OptItem;

typedef struct {                                /* one page */
    sfMenu menu;                                /* 00 */
    int num;                                    /* 2c lines */
    int id;                                     /* 30 the chosen line */
    int title_mes_id;                           /* 34 */
} OptPage;                                      /* 0x38 bytes */

typedef struct {
    OptPage opt[PAGE_NUM];                      /* 000 */
    OptPage *cur_opt;                           /* 0a8 this and the next: set when the menu opens, never read */
    OptItem *cur_item;                          /* 0ac */
    MiscOption option_val;                      /* 0b0 the options in force */
    MiscOption pre_option_val;                  /* 0d0 as they were when the menu was opened */
    int active_change_flag;                     /* 0f0 TURN_... */
    int active;                                 /* 0f4 the page, PAGE_... */
    int next_active;                            /* 0f8 */
    int dir;                                    /* 0fc where the pages move, -1: to the left */
    int next_step;                              /* 100 NEXT_... */
    int lang_change_flag;                       /* 104 1: the language has changed, so opt_Destruct loads the texts again */
    int slide_cnt;                              /* 108 frames since the page began to change */
    int canceled_flag;                          /* 10c 1: the player answered No */
    unsigned int expl_timer;                    /* 110 frames since the explanation began to come in */
} OptMng;                                       /* 0x114 bytes */

typedef struct { sfMorph morph; unsigned int timer; } DoorMorph;               /* timer: not used */
typedef struct { unsigned int pad; int mes_id; } BtnMes;

static int change_headmotion(MiscOption *opt, int num);
static int change_hidegauge(MiscOption *opt, int num);
static int change_hideicon(MiscOption *opt, int num);
static int change_brightness(void);
static int change_keyconf(void);
static int change_vibration(MiscOption *opt);
static int change_language(MiscOption *opt, int num);
static int change_subtitles(MiscOption *opt);
static int change_bgm_vol(MiscOption *opt);
static int change_se_vol(MiscOption *opt);
static int change_blood_col(MiscOption *opt, int num);
static int change_noise_eff(MiscOption *opt);
static int change_walk_or_run(MiscOption *opt);
static int change_end(void);
static int change_dummy_ext_000(MiscOption *opt, int num);
static int change_dummy_ext_001(MiscOption *opt, int num);
static int change_dummy_ext_002(MiscOption *opt, int num);
static int change_dummy_ext_003(MiscOption *opt, int num);
static int get_dummy_ext_000(void);
static int get_dummy_ext_001(void);
static int get_dummy_ext_002(void);
static int get_dummy_ext_003(void);

int miscOptionGetDummy(void);

static int get_expl_mes_id_head_motion(void);
static int get_expl_mes_id_gauge(void);
static int get_expl_mes_id_icon(void);
static int get_expl_mes_id_vibration(void);
static int get_expl_mes_id_sound(void);
static int get_expl_mes_id_bgm(void);
static int get_expl_mes_id_se(void);
static int get_expl_mes_id_dummy(void);
static int get_expl_mes_id_keyconf(void);
static int get_expl_mes_id_brightness(void);
static int get_expl_mes_id_language(void);
static int get_expl_mes_id_subtitles(void);
static int get_expl_mes_id_blood(void);
static int get_expl_mes_id_noise(void);
static int get_expl_mes_id_walk_or_run(void);
static int get_expl_mes_id_ext_000(void);
static int get_expl_mes_id_ext_001(void);
static int get_expl_mes_id_ext_002(void);
static int get_expl_mes_id_ext_003(void);

/* ---------------------------------------------------------------- the tables of the menu */

#include "stage_picture.h"
unsigned char vib_data[272] = {                 /* what the pad does when the vibration is switched on, as in a vibration file (VibFile, game_pad.c) */
    0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x06, 0xe0, 0x03, 0x00, 0x05, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x03, 0x00, 0x0b,
};
unsigned char volume_alpha_value = 0x80;

/* the texts of the choices, by the option's value */
int head_motion_val[3] = { MES_OFF, MES_SLIGHT, MES_ON };
int on_off_val[2] = { MES_OFF, MES_ON };
int sound_val[2] = { MES_MONAURAL, MES_STEREO };                               /* no line of the menu uses it */
int lang_val[7] = {
    MES_OWN_LANGUAGE, MES_ENGLISH, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE
};
int blood_col_val[3] = { MES_RED, MES_GREEN, MES_PURPLE };
int press_val[1] = { MES_PRESS };               /* lines without a choice; the picture of the button stands behind it */
int volume_val[VOLUME_MAX + 1] = {              /* not seen: opt_OneItemDraw draws bars for the two volumes */
    MES_DIGIT_0, MES_DIGIT_0 + 1, MES_DIGIT_0 + 2, MES_DIGIT_0 + 3, MES_DIGIT_0 + 4, MES_DIGIT_0 + 5, MES_DIGIT_0 + 6, MES_DIGIT_0 + 7, MES_DIGIT_0 + 8,
    MES_DIGIT_0 + 9, MES_DIGIT_0 + 10
};
int run_walk_val[2] = { MES_WALK, MES_RUN };    /* is_walk 1 means: he RUNS unless the button is held (player_another_ui.c) */

OptItem option1_item[ITEM1_NUM] = {
    { change_brightness, miscOptionGetDummy, 0, press_val, 1, MES_BRIGHTNESS, get_expl_mes_id_brightness },
    { change_language, miscOptionGetLanguage, 0, lang_val, 7, MES_LANGUAGE, get_expl_mes_id_language },
    { change_subtitles, miscOptionGetSubtitle, 0, on_off_val, 2, MES_SUBTITLES, get_expl_mes_id_subtitles },
    { change_vibration, miscOptionGetVibration, 0, on_off_val, 2, MES_VIBRATION, get_expl_mes_id_vibration },
    { change_bgm_vol, miscOptionGetBgmVol, 0, volume_val, VOLUME_MAX + 1, MES_BGM_VOL, get_expl_mes_id_bgm },
    { change_se_vol, miscOptionGetSeVol, 0, volume_val, VOLUME_MAX + 1, MES_SE_VOL, get_expl_mes_id_se },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};
OptItem option2_item[ITEM2_NUM] = {
    { change_keyconf, miscOptionGetDummy, 0, press_val, 1, MES_BUTTON_CONFIG, get_expl_mes_id_keyconf },
    { change_walk_or_run, miscOptionGetIsWalk, 0, run_walk_val, 2, MES_DEFAULT_CONTROL, get_expl_mes_id_walk_or_run },
    { change_noise_eff, miscOptionGetNoiseEffect, 0, on_off_val, 2, MES_NOISE, get_expl_mes_id_noise },
    { change_blood_col, miscOptionGetBloodColor, 0, blood_col_val, 3, MES_BLOOD_COL, get_expl_mes_id_blood },
    { change_headmotion, miscOptionGetHeadMotion, 0, head_motion_val, 3, MES_HEAD_MOTION, get_expl_mes_id_head_motion },
    { change_hidegauge, miscOptionGetHideGauge, 0, on_off_val, 2, MES_HIDE_GAUGE, get_expl_mes_id_gauge },
    { change_hideicon, miscOptionGetHideIcon, 0, on_off_val, 2, MES_HIDE_ICON, get_expl_mes_id_icon },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};

/* The third page: four options that change nothing but their own number. The player cannot reach it. */
int dbg_ext_000_val[3] = { MES_TEST(5), MES_TEST(6), MES_TEST(7) };
int dbg_ext_001_val[2] = { MES_OFF, MES_ON };
int dbg_ext_002_val[2] = { MES_TEST(0xf), MES_TEST(0x10) };
int dbg_ext_003_val[4] = { MES_TEST(0x11), MES_TEST(0x12), MES_TEST(0x13), MES_TEST(0x14) };
OptItem option3_item[TEST_NUM] = {
    { change_dummy_ext_000, get_dummy_ext_000, 0, dbg_ext_000_val, 3, MES_TEST(1), get_expl_mes_id_ext_000 },
    { change_dummy_ext_001, get_dummy_ext_001, 0, dbg_ext_001_val, 2, MES_TEST(2), get_expl_mes_id_ext_001 },
    { change_dummy_ext_002, get_dummy_ext_002, 0, dbg_ext_002_val, 2, MES_TEST(3), get_expl_mes_id_ext_002 },
    { change_dummy_ext_003, get_dummy_ext_003, 0, dbg_ext_003_val, 4, MES_TEST(4), get_expl_mes_id_ext_003 },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};

/* the options at the start of the program; miscOptionWorkColdInit replaces the language */
const MiscOption def_option = {
    { 0, 0 },                                   /* screen_pos */
    HEAD_MOTION_ON, 1, 1, 1,                    /* head_motion, hide_gauge, hide_icon, vibration */
    1, VOLUME_MAX, VOLUME_MAX,                  /* sound stereo, bgm_vol, se_vol */
    0, 5,                                       /* keyconf, brightness */
    LANGUAGE_ENGLISH, 1, 0, 1,                  /* language, subtitles, blood_col red, noise_eff */
    5, 0, 0, 0                                  /* contrast, cam_reverse, move_parallel, is_walk */
};

/* ---------------------------------------------------------------- the state */

static OptMng option_mng;
static float m_dst[POINTS * POINTS][4];         /* the mesh the background starts from, in spite of its name: see morph_reset */
static float m_src[POINTS * POINTS][4];         /* ORDER: declared after m_dst, it lies before it */
static unsigned int tri_index[MESH * MESH * 6];
static DoorMorph door_morph;
static sf2dQuad opt_bg;                         /* set up, but never drawn: opt_MenuBgDraw draws the background */

/* Xbox, STAND-IN, ORDER: four bytes at 0xca55c0 that nothing uses, between two variables of functions below. unused_options is never called; without it
   they would get no place. */
static int unused_option;
static void unused_options(void) { unused_option = 0; }
static int slide_ofs_x = 0;                     /* how far the page has moved aside while the pages change */

/* Not in the Xbox program, whose first function here is miscOptionGetPtr, behind OptScreenPos of misc_opt_screen.c: pcOptScreenIsBrightness and
   pcOptScreenIsGamma (PC 0x00523080, 0x005230a0). */

// XBOX 0x00123b90 PC 0x005230c0
MiscOption *miscOptionGetPtr(void) { return &option_mng.option_val; }

static __inline void miscOptionCopy(MiscOption *dst, MiscOption *src) { *dst = *src; }

/* for the lines of the menu that have no choices */
int miscOptionGetDummy(void) { return -1; }

/* The random time of a change of the background, in frames.
   BUG (original): the random number is only cut off at max, not brought into the range. sgMathRandI gives up to 2^31 - 1, so practically always max
   comes out. The player only notices that change of the background takes two seconds. */
static __inline int rand_clamp(int min, int max)
{
    int r = sgMathRandI();
    return r < min ? min : r > max ? max : r;
}

/* how much of max_cnt has passed, 0 to 1 */
static __inline float get_ratio(int cnt, int max_cnt)
{
    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    return itof(cnt) / itof(max_cnt);
}

/* The text that consists of the picture of this button, a bit of the pad's word; -1: there is none. */
// XBOX 0x00123ba0 PC 0x005230e0
int miscOptionGetButtonMesId(unsigned int pad)
{
    static BtnMes btn_tbl[12] = {
        { 0x400, 0x78 }, { 0x100, 0x79 }, { 0x800, 0x7a }, { 0x200, 0x7b }, { 0x40, 0x7c }, { 0x80, 0x7d },
        { 0x10, 0x7e }, { 0x20, 0x7f }, { 0x2000, MES_BTN_L }, { 0x4000, 0x81 }, { 0x8000, 0x82 }, { 0x1000, MES_BTN_R },
    };
    BtnMes *h = btn_tbl;
    int i;

    for (i = 0; i < sizeof(btn_tbl) / sizeof(btn_tbl[0]); h++, i++) {
        if (h->pad == pad) return h->mes_id;
    }
    return -1;
}

/* ---------------------------------------------------------------- the explanations at the bottom of the screen

   One function for each line (OptItem.get_expl_mes_id). It returns the text for the choice made now. */

// XBOX 0x001266f0 PC 0x00525420
static int get_expl_mes_id_head_motion(void)
{
    static int id[3] = { MES_EXPL_HEAD_MOTION, MES_EXPL_HEAD_MOTION + 1, MES_EXPL_HEAD_MOTION + 2 };
    return id[miscOptionGetHeadMotion()];
}

// XBOX 0x00126700 PC 0x00525430
int get_expl_mes_id_gauge(void)
{
    static int id[2] = { MES_EXPL_HIDE_GAUGE, MES_EXPL_HIDE_GAUGE + 1 };
    return id[miscOptionGetHideGauge()];
}

// XBOX 0x00126710 PC 0x00525440
int get_expl_mes_id_icon(void)
{
    static int id[2] = { MES_EXPL_HIDE_ICON, MES_EXPL_HIDE_ICON + 1 };
    return id[miscOptionGetHideIcon()];
}

// XBOX 0x00126720 PC 0x00525450
int get_expl_mes_id_vibration(void)
{
    static int id[2] = { MES_EXPL_VIBRATION, MES_EXPL_VIBRATION + 1 };
    return id[miscOptionGetVibration()];
}

/* Nothing calls it, since the menu has no line for the sound: it is not in the Xbox program, but its table is. */
static int get_expl_mes_id_sound(void)
{
    static int id[2] = { MES_EXPL_MONAURAL, MES_EXPL_STEREO };
    return id[miscOptionGetSound()];
}

// XBOX 0x00123bd0 PC 0x00523110
int get_expl_mes_id_bgm(void) { return MES_EXPL_BGM_VOL; }
// XBOX 0x00123be0 PC 0x00523120
int get_expl_mes_id_se(void) { return MES_EXPL_SE_VOL; }
int get_expl_mes_id_dummy(void) { return 0; }          /* "Exit" is not explained */
// XBOX 0x00123bf0 PC 0x00523130
static int get_expl_mes_id_keyconf(void) { return MES_EXPL_BUTTON_CONFIG; }
// XBOX 0x00123c00 PC 0x00523140
int get_expl_mes_id_brightness(void) { return MES_EXPL_BRIGHTNESS; }

// XBOX 0x00123c10 PC 0x00523150
int get_expl_mes_id_language(void) { return MES_EXPL_LANGUAGE; }

// XBOX 0x00126730 PC 0x00525480
static int get_expl_mes_id_subtitles(void)
{
    static int id[2] = { MES_EXPL_SUBTITLES, MES_EXPL_SUBTITLES + 1 };
    return id[miscOptionGetSubtitle()];
}

// XBOX 0x00126740 PC 0x00525490
int get_expl_mes_id_blood(void)
{
    static int id[3] = { MES_EXPL_BLOOD_COL, MES_EXPL_BLOOD_COL + 1, MES_EXPL_BLOOD_COL + 2 };
    return id[miscOptionGetBloodColor()];
}

// XBOX 0x00126750 PC 0x005254a0
int get_expl_mes_id_noise(void)
{
    static int id[2] = { MES_EXPL_NOISE, MES_EXPL_NOISE + 1 };
    return id[miscOptionGetNoiseEffect()];
}

// XBOX 0x00126760 PC 0x005254b0
int get_expl_mes_id_walk_or_run(void)
{
    static int id[2] = { MES_EXPL_WALK, MES_EXPL_RUN };
    return id[miscOptionGetIsWalk()];
}

/* The explanations of the test options. The PC has others in their place: for the resolution, the gamma and the first-person view. */

// XBOX 0x00126770
static int get_expl_mes_id_ext_000(void)
{
    static int id[3] = { MES_TEST(8), MES_TEST(9), MES_TEST(0xa) };
    return id[get_dummy_ext_000()];
}

// XBOX 0x00126780
static int get_expl_mes_id_ext_001(void)
{
    static int id[2] = { MES_TEST(0xb), MES_TEST(0xc) };
    return id[get_dummy_ext_001()];
}

// XBOX 0x00126790
static int get_expl_mes_id_ext_002(void)
{
    static int id[2] = { MES_TEST(0xf), MES_TEST(0x10) };
    return id[get_dummy_ext_002()];
}

// XBOX 0x001267a0
static int get_expl_mes_id_ext_003(void)
{
    static int id[4] = { MES_TEST(0x15), MES_TEST(0x16), MES_TEST(0x17), MES_TEST(0x18) };
    return id[get_dummy_ext_003()];
}

/* ---------------------------------------------------------------- the background, which slowly bends

   sf_morphing.c draws the same picture twice, bent by one mesh and by the other, and goes from the first to the second in two seconds. At the
   beginning and at the end the picture is not bent at all, so two new random meshes can be taken there without a jump (morph_draw). */

/* up to 0.15 of a cell, to either side */
static __inline float morph_noise(void)
{
    float d = sgMathRandFs() * 0.15f;
    d /= MESH;
    return d;
}

/* Two new meshes, m_dst for the start and m_src for the end: they are named the wrong way round. The points of the border stay fixed, the inner ones
   get a small random offset. x and y are parts of the picture, 0 to 1. */
// XBOX 0x00123c20 PC 0x00523160
static void morph_reset(sfMorph *m)
{
    int i, j;
    int cnt;

    sfMorphTimerClear(m);

    /* two triangles for each cell */
    cnt = 0;
    for (i = 0; i < MESH; i++) {
        for (j = 0; j < MESH; j++) {
            tri_index[cnt + 0] = i * POINTS + j;
            tri_index[cnt + 1] = i * POINTS + j + 1;
            tri_index[cnt + 2] = (i + 1) * POINTS + j;
            cnt += 3;
            tri_index[cnt + 0] = i * POINTS + j + 1;
            tri_index[cnt + 1] = (i + 1) * POINTS + j + 1;
            tri_index[cnt + 2] = (i + 1) * POINTS + j;
            cnt += 3;
        }
    }

    for (i = 0; i < POINTS; i++) {
        for (j = 0; j < POINTS; j++) {
            if (i == 0 || i == MESH || j == 0 || j == MESH) {
                m_dst[i * POINTS + j][0] = (float)j / MESH;
                m_dst[i * POINTS + j][1] = (float)i / MESH;
                m_dst[i * POINTS + j][2] = 0.0f;
                m_dst[i * POINTS + j][3] = 0.0f;
            } else {
                m_dst[i * POINTS + j][0] = (float)j / MESH + morph_noise();
                m_dst[i * POINTS + j][1] = (float)i / MESH + morph_noise();
                m_dst[i * POINTS + j][2] = 0.0f;
                m_dst[i * POINTS + j][3] = 0.0f;
            }
        }
    }
    sfMorphSetSrcVertices(m, m_dst, POINTS * POINTS);

    for (i = 0; i < POINTS; i++) {
        for (j = 0; j < POINTS; j++) {
            if (i == 0 || i == MESH || j == 0 || j == MESH) {
                m_src[i * POINTS + j][0] = (float)j / MESH;
                m_src[i * POINTS + j][1] = (float)i / MESH;
                m_src[i * POINTS + j][2] = 0.0f;
                m_src[i * POINTS + j][3] = 0.0f;
            } else {
                m_src[i * POINTS + j][0] = (float)j / MESH + morph_noise();
                m_src[i * POINTS + j][1] = (float)i / MESH + morph_noise();
                m_src[i * POINTS + j][2] = 0.0f;
                m_src[i * POINTS + j][3] = 0.0f;
            }
        }
    }
    sfMorphSetDstVertices(m, m_src, POINTS * POINTS);

    sfMorphSetMorphTime(m, rand_clamp(sfSysEnvFPS() / 2, sfSysEnvFPS() * 2));
}

/* the right stick slowly pushes the inner points of the first mesh, by at most a thirtieth of the screen before the next mesh comes */
// XBOX 0x00123ec0 PC 0x005233b0
static void morph_move_src_vec(void)
{
    int i, j;
    float ana_r_x = -1.0f * GamePadGetAnalogRX(0);
    float ana_r_y = -1.0f * GamePadGetAnalogRY(0);

    if (sgMathAbsF(ana_r_x) < 0.5f) ana_r_x = 0.0f;
    ana_r_x = ana_r_x / (30.0f * (sfSysEnvFPS() * 2));
    if (sgMathAbsF(ana_r_y) < 0.5f) ana_r_y = 0.0f;
    ana_r_y = ana_r_y / (30.0f * (sfSysEnvFPS() * 2));

    for (i = 0; i < POINTS; i++) {
        for (j = 0; j < POINTS; j++) {
            if (i == 0 || i == MESH || j == 0 || j == MESH) continue;
            m_dst[i * POINTS + j][0] += ana_r_x;
            m_dst[i * POINTS + j][1] += ana_r_y;
        }
    }
}

// XBOX 0x00124080 PC 0x005234c0
static void morph_init(DoorMorph *dm)
{
    sfMorph *m = &dm->morph;

    sfMorphConstruct(m);
    sfMorphSetMorphTime(m, rand_clamp(sfSysEnvFPS() / 2, sfSysEnvFPS() * 2));
    sfMorphSetIndices(m, tri_index, MESH * MESH * 6);
    sfMorphSetColor(m, 0x80, 0x80, 0x80);
    sfMorphSetOffsetXY(m, SF_MORPH_SRC, 0.0f, 0.0f);
    sfMorphSetXYWH(m, SF_MORPH_SRC, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetUV(m, SF_MORPH_SRC, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetOffsetXY(m, SF_MORPH_DST, 0.0f, 0.0f);
    sfMorphSetXYWH(m, SF_MORPH_DST, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sfMorphSetUV(m, SF_MORPH_DST, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    morph_reset(m);
}

static __inline int morph_update(DoorMorph *dm)
{
    morph_move_src_vec();
    return sfMorphUpdate(&dm->morph);
}

static __inline void morph_draw(DoorMorph *dm, sgTexData *tex, unsigned int cbp)
{
    if (morph_update(dm)) morph_reset(&dm->morph);
    sfMorphSetTex(&dm->morph, SF_MORPH_SRC, tex);
    sfMorphSetClut(&dm->morph, SF_MORPH_SRC, cbp, 0);
    sfMorphSetTex(&dm->morph, SF_MORPH_DST, tex);
    sfMorphSetClut(&dm->morph, SF_MORPH_DST, cbp, 0);
    sfMorphDraw(&dm->morph);
}

/* ---------------------------------------------------------------- drawing

   Colors are aabbggrr, as on the PS2: 0x80 is full strength. */

/* A small triangle that points to dir; x, y is its upper left corner. size 0 makes it larger; every caller hands over 1. */
// XBOX 0x001241c0 PC 0x00523620
void optDrawTri(float x, float y, sfMenuCmd dir, float size, unsigned int aabbggrr)
{
    static sf2dTri tri;
    static char flag = 0;
    float w, h;

    if (!flag) {
        sf2dConstruct(&tri, SF_2D_TRI);
        sf2dSetPrim(&tri, SF_2D_TRI, PRIM_BLEND);
        sf2dSetAlpha(&tri, SF_2D_TRI, ALPHA_MIX_80);
        flag++;
    }

    if (size == 0.0f) {
        w = 10.0f;
        h = 30.0f;
    } else {
        w = TRI_W;
        h = 24.0f;
    }

    sf2dTriSetColor(&tri, aabbggrr, aabbggrr, aabbggrr);
    switch (dir) {
    case SF_MENU_UP:
        sf2dTriSetXY(&tri, x + w / 2.0f, y, x, y + h, x + w, y + h);
        break;
    case SF_MENU_DOWN:
        sf2dTriSetXY(&tri, x, y, x + w, y, x + w / 2.0f, y + h);
        break;
    case SF_MENU_LEFT:
        sf2dTriSetXY(&tri, x, y + h / 2.0f, x + w, y, x + w, y + h);
        break;
    case SF_MENU_RIGHT:
        sf2dTriSetXY(&tri, x, y, x + w, y + h / 2.0f, x, y + h);
        break;
    }
    sf2dDraw(&tri, SF_2D_TRI);
}

/* bar number val of a volume, 0 to 9: 10 pixels high and one more for each number. All ten end at the same height, y + 20 */
// XBOX 0x001243d0 PC 0x005237e0
static void opt_OneVolumeDraw(int val, int x, int y, unsigned int col)
{
    static sf2dQuad img;
    static char flag = 0;
    int d = VOLUME_MAX - val;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        flag++;
    }
    sf2dQuadSetXYWH(&img, (float)x, (float)(y + d), 7.0f, (float)(20 - d));
    sf2dQuadSetColor(&img, col, col, col, col);
    sf2dDraw(&img, SF_2D_QUAD);
}

static __inline void opt_VolumeAlphaSet(unsigned int alpha) { volume_alpha_value = alpha; }
static __inline unsigned int get_volume_col(unsigned int col) { return (col & 0xffffff) | (volume_alpha_value << 24); }

/* ten dark bars, and over them, a little up and left, as many bright ones as the volume says */
// XBOX 0x00124470 PC 0x00523880
static void draw_vol(int val, int x, int y, unsigned int col)
{
    int i;

    for (i = 0; i < VOLUME_MAX; i++) {
        opt_OneVolumeDraw(i, x + i * 8 + 3, y + 3, get_volume_col(0x202020));
        if (i < val) opt_OneVolumeDraw(i, x + i * 8, y, get_volume_col(col));
    }
}

/* buru above 0: the line has just been chosen and shakes. It is drawn twice, very thin, buru pixels to the left and to the right. The same in Mes */
// XBOX 0x001244e0 PC 0x005238f0
static void opt_VolumeDraw(int val, int x, int y, unsigned int col, int buru)
{
    if (buru) {
        int x0 = VAL_X - buru;
        int x1 = VAL_X + buru;

        opt_VolumeAlphaSet(0x18);
        draw_vol(val, x0, y, col);
        draw_vol(val, x1, y, col);
        opt_VolumeAlphaSet(0x80);
    } else {
        opt_VolumeAlphaSet(0x80);
        draw_vol(val, x, y, col);
    }
}

/* a text with its shadow; id 0: none */
// XBOX 0x00124530 PC 0x005239a0
static void Mes(int id, int x, int y, unsigned int col, int buru)
{
    if (!id) return;
    if (buru) {
        int x0 = x - buru;
        int x1 = x + buru;

        sfMessageSetAlpha(0x30);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, id, x0 + 2, y + 2);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x0, y);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, id, x1 + 2, y + 2);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x1, y);
        sfMessageSetAlpha(0x80);
    } else {
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        MessagePut(MES_PACK_COMMON, id, x + 2, y + 2);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x, y);
    }
}

/* a button's picture, two pixels lower than a text of the same line */
// XBOX 0x001245f0
static void Btn(int id, int x, int y, unsigned int col, int buru)
{
    if (buru) {
        sfMessageSetAlpha(0x30);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x - buru, y + 2);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x + buru, y + 2);
        sfMessageSetAlpha(0x80);
    } else {
        sfMessageSetAlpha(0x80);
        sfMessageSetColor(col);
        MessagePut(MES_PACK_COMMON, id, x, y + 2);
    }
}

/* Xbox only, as Mes: a text of the program itself with its shadow. The name is ours. MATCH: forced inline; the compiler makes a plain __inline a
   function of its own, which the program does not have. A macro gives the same bytes. */
static __forceinline void MesStr(char *str, int x, int y, unsigned int col, int buru)
{
    if (buru) {
        int x0 = x - buru;
        int x1 = x + buru;

        sfMessageSetAlpha(0x30);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        sfMessagePrint(dicSetStr(str), x0 + 2, y + 2);
        sfMessageSetColor(col);
        sfMessagePrint(dicSetStr(str), x0, y);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        sfMessagePrint(dicSetStr(str), x1 + 2, y + 2);
        sfMessageSetColor(col);
        sfMessagePrint(dicSetStr(str), x1, y);
        sfMessageSetAlpha(0x80);
    } else {
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        sfMessagePrint(dicSetStr(str), x + 2, y + 2);
        sfMessageSetColor(col);
        sfMessagePrint(dicSetStr(str), x, y);
    }
}

/* the chosen line shakes for 4 to 6 frames, from frame to frame by less; the others stand still */
// XBOX 0x00124670 PC 0x00523a60
static void miscOptSetBuruCnt(OptItem *opt, int menu_num, int menu_id)
{
    int i;

    for (i = 0; i < menu_num; i++) {
        opt[i].buru_cnt = 0;
        if (i == menu_id) opt[i].buru_cnt = rand() % 3 + 4;
    }
}

static __inline void miscOptClearAllBuruCnt(OptItem *opt, int menu_num)
{
    int i;

    for (i = 0; i < menu_num; i++) opt[i].buru_cnt = 0;
}

/* ---------------------------------------------------------------- what was changed */

/* Returns 1 if the option of this line (no) on this page is not as it was when the menu was opened. The line of the buttons also stands for the two
   options of the first-person view, which the player changes on that screen. */
// XBOX 0x001246b0 PC 0x00523aa0
static int miscOptionIsChange(OptMng *mng, int option_mode, int no)
{
    int rtv = 0;
    MiscOption *cur = &mng->option_val;
    MiscOption *pre = &mng->pre_option_val;

    if (option_mode == PAGE_1) {
        switch (no) {
        case ITEM1_BRIGHTNESS: rtv = cur->brightness != pre->brightness || cur->contrast != pre->contrast; break;
        case ITEM1_LANGUAGE: rtv = cur->language != pre->language; break;
        case ITEM1_SUBTITLES: rtv = cur->subtitles != pre->subtitles; break;
        case ITEM1_VIBRATION: rtv = cur->vibration != pre->vibration; break;
        case ITEM1_BGM_VOL: rtv = cur->bgm_vol != pre->bgm_vol; break;
        case ITEM1_SE_VOL: rtv = cur->se_vol != pre->se_vol; break;
        }
    } else if (option_mode == PAGE_2) {
        switch (no) {
        case ITEM2_KEYCONF:
            rtv = cur->keyconf != pre->keyconf || cur->cam_reverse != pre->cam_reverse || cur->move_parallel != pre->move_parallel;
            break;
        case ITEM2_WALK_OR_RUN: rtv = cur->is_walk != pre->is_walk; break;
        case ITEM2_NOISE: rtv = cur->noise_eff != pre->noise_eff; break;
        case ITEM2_BLOOD: rtv = cur->blood_col != pre->blood_col; break;
        case ITEM2_HEAD_MOTION: rtv = cur->head_motion != pre->head_motion; break;
        case ITEM2_HIDE_GAUGE: rtv = cur->hide_gauge != pre->hide_gauge; break;
        case ITEM2_HIDE_ICON: rtv = cur->hide_icon != pre->hide_icon; break;
        }
    }
    return rtv;
}

// XBOX 0x00124880 PC 0x00523d20
static int miscOptionIsChangeAll(OptMng *mng)
{
    static int menu_num[PAGE_NUM] = { ITEM1_NUM, ITEM2_NUM, TEST_NUM };
    int rtv = 0;
    int i, mode;

    for (mode = 0; mode < PAGE_NUM; mode++) {
        for (i = 0; i < menu_num[mode]; i++) {
            if (miscOptionIsChange(mng, mode, i)) {
                rtv = 1;
                break;
            }
        }
    }
    return rtv;
}

/* everything back to how it was */
static __inline void miscOptionSetPreValue(OptMng *mng) { miscOptionCopy(&mng->option_val, &mng->pre_option_val); }

/* ---------------------------------------------------------------- setting up the menu */

/* The lines of the three pages, 32 pixels apart. */
// XBOX 0x001248d0 PC 0x00523d70
static void opt_OptItemInit(OptMng *mng)
{
    static int opt_num[PAGE_NUM] = { ITEM1_NUM, ITEM2_NUM, TEST_NUM };
    static int mes_id[PAGE_NUM] = { MES_PAGE_1, MES_PAGE_2, MES_TEST(0) };
    static OptItem *item[PAGE_NUM] = { option1_item, option2_item, option3_item };
    _sfMenuObjRect rect;
    int i, n;
    int opt_max;
    OptItem *opt_item;

    for (i = 0; i < PAGE_NUM; i++) {
        sfMenuConstruct(&mng->opt[i].menu);
        opt_max = opt_num[i];
        mng->opt[i].num = opt_max;
        mng->opt[i].id = 0;
        mng->opt[i].title_mes_id = mes_id[i];
        opt_item = item[i];
        for (n = 0; n < opt_max; n++) {
            rect.w = 220;
            rect.h = 24;
            rect.x = ROW_X;
            rect.y = ROW_Y + n * ROW_H;
            sfMenuAdd(&mng->opt[i].menu, rect);
            opt_item->buru_cnt = 0;
            opt_item++;
        }
    }
}

// XBOX 0x001249a0 PC 0x00523e40
static void opt_Init(OptMng *mng)
{
    _sfMenuObjRect rect;

    opt_OptItemInit(mng);
    mng->cur_opt = &mng->opt[PAGE_1];
    mng->cur_item = option1_item;
    mng->active_change_flag = 0;
    mng->active = PAGE_1;
    mng->next_step = NEXT_END;
    mng->lang_change_flag = 0;
    mng->slide_cnt = 0;
    mng->canceled_flag = 0;
    mng->expl_timer = 0;
    rect = sfMenuGetRect(&mng->opt[PAGE_1].menu, 0);          /* not used */
    miscOptionCopy(&mng->pre_option_val, &mng->option_val);             /* for "No" at the end */
    slide_ofs_x = 0;
    morph_init(&door_morph);
}

/* loads the picture of the background into gamew.snap_texture_load_buffer. Returns 1 when it is there */
// XBOX 0x00124a30 PC 0x00523ed0
static int opt_tex_load(void)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case TEX_STEP_LOAD:
        if (sfFileLoadToAddr(OPTION_TEX, gamew.snap_texture_load_buffer) == 0) miscStepUp();
        break;
    case TEX_STEP_WAIT:
        if (sfFileWait(1) == 1) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

// XBOX 0x00124a90 PC 0x00523f40
static int opt_TexConstruct(void)
{
    sf2dConstruct(&opt_bg, SF_2D_QUAD);
    sf2dQuadSetXYWH(&opt_bg, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetColor(&opt_bg, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(&opt_bg, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&opt_bg, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&opt_bg, SF_2D_QUAD, PRIM_GOURAUD);        /* a color for each corner */
    sf2dSetPrim(&opt_bg, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&opt_bg, 0, 0, 512, 448);
    return 1;
}

// XBOX 0x00124b50 PC 0x00524010
static void opt_MenuBgDraw(void)
{
    sgTexData *tex = sf2dGetTex(OPTION_TEX, 0);
    unsigned int cbp = sf2dGetCBP(OPTION_TEX, 0);

    morph_draw(&door_morph, tex, cbp);
}

/* The moving background for the title, with a picture of its own. */
// XBOX 0x00124be0 PC 0x005240b0
void miscMorphBgInit(void) { morph_init(&door_morph); }
// XBOX 0x00124bf0 PC 0x005240c0
void miscMorphSetAlpha(unsigned char alpha) { sfMorphSetAlpha(&door_morph.morph, alpha); }
// XBOX 0x00124c10 PC 0x005240e0
void miscMorphBgDraw(sgTexData *tex, unsigned int cbp) { morph_draw(&door_morph, tex, cbp); }

/* ---------------------------------------------------------------- the menu */

/* One line: its name, its value, and beside the chosen line's value the two arrows. In Japanese and English the name of the line for the buttons does
   not come from the pack of texts, but stands here. */
// XBOX 0x00124c90 PC 0x005254f0
static void opt_OneItemDraw(OptItem *item, _sfMenuObjRect rect, int ofs_x, sfMessageColor mes_col, unsigned int vol_col, int is_focus)
{
    int buru = item->buru_cnt;
    int val, x, y;
    int btn_mes_id;

    if (is_focus && buru) item->buru_cnt = buru - 1;

    /* the name */
    x = rect.x + ofs_x;
    y = rect.y;
    if ((option_mng.option_val.language == LANGUAGE_ENGLISH || option_mng.option_val.language == LANGUAGE_JAPANESE)
        && item->MesId_item == MES_BUTTON_CONFIG) MesStr("\\hButton Settings", x, y, mes_col, buru);
    else Mes(item->MesId_item, x, y, mes_col, buru);

    /* a line without choices has only "Press" and the button, and only while it is the chosen one */
    val = item->get_val();
    if (is_focus && val == -1) {
        btn_mes_id = miscOptionGetButtonMesId(GamePadGetWork(KEY_ACTION));
        x = VAL_X + ofs_x;
        Mes(item->MesId_val[0], x, y, SF_MES_COLOR_RED, buru);
        if (btn_mes_id != -1) Btn(btn_mes_id, BTN_X + ofs_x, y, SF_MES_COLOR_WHITE, buru);
    }
    if (val == -1) return;

    x = VAL_X + ofs_x;
    if (item->MesId_item >= MES_BGM_VOL && item->MesId_item <= MES_SE_VOL) {
        /* the two volumes: bars instead of a text */
        y += 8;
        opt_VolumeDraw(val, x, y, vol_col, buru);
        if (is_focus) {
            optDrawTri((float)(x - ARROW_L), (float)y, SF_MENU_LEFT, 1.0f, 0x80808080);
            optDrawTri((float)(x + VOL_ARROW_R), (float)y, SF_MENU_RIGHT, 1.0f, 0x80808080);
        }
    } else {
        Mes(item->MesId_val[val], x, y, mes_col, buru);
        if (is_focus) {
            optDrawTri((float)(x - ARROW_L), (float)(y + 4), SF_MENU_LEFT, 1.0f, 0x80808080);
            optDrawTri((float)(x + ARROW_R), (float)(y + 4), SF_MENU_RIGHT, 1.0f, 0x80808080);
        }
    }
}

/* a page: its title in green and its lines. A changed line is yellow, the chosen one red */
// XBOX 0x00125190 PC 0x00525990
static void opt_MenuDraw(OptMng *mng, int option_mode, OptPage *o, OptItem *opt_item, int ofs_x)
{
    int i;
    int menu_num = o->num;
    _sfMenuObjRect rect;
    int mes_col, is_focus;
    unsigned int vol_col;

    Mes(o->title_mes_id, ofs_x + TITLE_X, TITLE_Y, SF_MES_COLOR_GREEN, 0);

    for (i = 0; i < menu_num; i++) {
        mes_col = SF_MES_COLOR_WHITE;
        vol_col = 0x80606060;
        is_focus = 0;
        if (i == o->id) is_focus = 1;
        if (miscOptionIsChange(mng, option_mode, i)) {
            mes_col = SF_MES_COLOR_YELLOW;
            vol_col = 0x80306060;
        }
        if (is_focus) {
            mes_col = SF_MES_COLOR_RED;
            vol_col = 0x80404060;
        }

        rect = sfMenuGetRect(&o->menu, i);
        opt_OneItemDraw(&opt_item[i], rect, ofs_x, mes_col, vol_col, is_focus);
    }
    sfMessageSetColor(SF_MES_COLOR_WHITE);
}

/* The text for the chosen line, in small letters. In English the one for the buttons stands here, as its name in opt_OneItemDraw. */
// XBOX 0x001252b0 PC 0x00524160
static void opt_ExplanationDraw(OptItem *item, int x, int y)
{
    int id;

    if (item && item->get_expl_mes_id) {
        id = item->get_expl_mes_id();
        if (id == MES_EXPL_BUTTON_CONFIG && option_mng.option_val.language == LANGUAGE_ENGLISH) {
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            MesStr("\\hSets button settings.", x, y, SF_MES_COLOR_WHITE, 0);
            sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        } else if (id) {
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            Mes(id, x, y, SF_MES_COLOR_WHITE, 0);
            sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        }
    }
}

/* One frame of the player's buttons. Returns SELECT_...: what opt_Exec has to do, mostly nothing. The action button, left or right on a line calls its
   change function; everything else is done here. */
// XBOX 0x00125370 PC 0x00525aa0
static int opt_Select(OptMng *mng, OptPage *m, OptItem *opt_item)
{
    static int exit_no[PAGE_NUM] = { ITEM1_EXIT, ITEM2_EXIT, TEST_EXIT };
    static int selected_id;
    int rtv = 0;
    unsigned int pad_menu = sfPadGetForMenu(0);
    unsigned int trig_menu = sfPadGetTriggerForMenu(0);
    unsigned int rep_menu = GamePadGetRepForMenu(0);
    OptItem *item;
    sfMenuCmd cmd;

    miscStepPush();
    switch (miscStepGet()) {
    case SELECT_STEP_WAIT:                      /* waits for the player */
        m->id = sfMenuGetId(&m->menu);
        if (GamePadChkTrg(0, KEY_CANCEL)) {
            sfMenuSetCurSelId(&m->menu, exit_no[mng->active]);
            sfSeSysCallEx(SE_CANCEL);
            rtv = SELECT_END;
        } else if (trig_menu & (SF_PAD_L1 | SF_PAD_R1)) {
            /* the other page */
            mng->active_change_flag = TURN_BY_ARROW;
            if (trig_menu & SF_PAD_R1) {
                mng->dir = -1;
                mng->next_active = mng->active + 1;
                if (mng->next_active > PAGE_LAST) mng->next_active = PAGE_1;
            } else {
                mng->dir = 1;
                mng->next_active = mng->active - 1;
                if (mng->next_active < PAGE_1) mng->next_active = PAGE_LAST;
            }
            rtv = SELECT_PAGE;
            mng->expl_timer = 0;
            /* so the first page always comes from the left and the second from the right, whichever of the white and black buttons it was */
            mng->dir = mng->next_active > mng->active ? -1 : 1;
        } else if ((pad_menu & (SF_PAD_LEFT | SF_PAD_RIGHT)) || GamePadChkTrg(0, KEY_ACTION)) {
            /* the line is used: its change function finds out which button it was */
            item = &opt_item[m->id];
            switch (item->change(&mng->option_val, item->MesId_val_num)) {
            case CHANGE_PAGE:                   /* never reached: no change function returns it any more */
                mng->active_change_flag = TURN_BY_LINE;
                rtv = SELECT_PAGE;
                break;
            case CHANGE_KEYCONF:
                rtv = SELECT_KEYCONF;
                break;
            case CHANGE_BRIGHTNESS:
                rtv = SELECT_BRIGHTNESS;
                break;
            case CHANGE_SCREEN_POS:             /* never reached either */
                rtv = SELECT_SCREEN_POS;
                break;
            case CHANGE_END:
                rtv = SELECT_END;
                break;
            }
        } else if (rep_menu & (SF_PAD_UP | SF_PAD_DOWN)) {
            /* one line up or down */
            if (rep_menu & SF_PAD_UP) {
                sfSeSysCallEx(SE_SELECT);
                cmd = SF_MENU_UP;
            } else if (rep_menu & SF_PAD_DOWN) {
                sfSeSysCallEx(SE_SELECT);
                cmd = SF_MENU_DOWN;
            }
            sfMenuHandle(&m->menu, cmd);
            selected_id = sfMenuGetId(&m->menu);
            mng->expl_timer = 0;
            miscStepUp();
        }
        break;
    case SELECT_STEP_MOVED:                     /* a frame later: the newly chosen line shakes */
        m->id = selected_id;
        miscOptSetBuruCnt(opt_item, m->num, selected_id);
        mng->expl_timer = 0;
        miscStepSet(SELECT_STEP_WAIT);
        break;
    }
    miscStepPop();
    return rtv;
}

/* Turns the page: the old one moves out sideways while the next one comes in behind it, in ten frames. Draws only the new one (opt_Exec draws the old
   one). Returns 1 when that is over. */
// XBOX 0x001255e0 PC 0x00526210
static int opt_Change(OptMng *mng)
{
    static int buru_menu_id = -1;
    static OptItem *next_item[PAGE_NUM] = { option1_item, option2_item, option3_item };
    static OptItem *opt_item;
    static OptItem *dst_item;
    static OptPage *dst_opt;
    static char dir = 0;
    static int dst_active = 0;
    static int next_menu_id[PAGE_NUM] = { 0 };
    int rtv = 0;
    int dst_slide_ofs_x;
    float ratio;

    miscStepPush();
    switch (miscStepGet()) {
    case CHANGE_STEP_BEGIN:
        if (mng->active_change_flag == TURN_BY_LINE) {  /* never. There are still the texts "Go to Option 2" and "Go to Option 1", 0x2d and 0x2e */
            if (mng->active == PAGE_1) {
                mng->next_active = PAGE_2;
                mng->dir = -1;
            } else {
                mng->next_active = PAGE_1;
                mng->dir = 1;
            }
            sfMenuSetCurSelId(&mng->opt[mng->next_active].menu, next_menu_id[mng->next_active]);
            mng->opt[mng->next_active].id = next_menu_id[mng->next_active];
            buru_menu_id = next_menu_id[mng->next_active];
        } else {
            buru_menu_id = sfMenuGetId(&mng->opt[mng->next_active].menu);
        }
        dst_item = next_item[mng->next_active];
        dst_opt = &mng->opt[mng->next_active];
        dst_active = mng->next_active;
        dir = mng->dir;
        slide_ofs_x = 0;
        mng->slide_cnt = 0;
        sfSeSysCallEx(SE_PAGE_TURN);
        miscStepUp();
    /* fall through */
    case CHANGE_STEP_SLIDE:
        ratio = get_ratio(mng->slide_cnt, SLIDE_TIME);
        slide_ofs_x = ratio * sfSysEnvDrawBufferWidth() * dir;
        ratio = get_ratio(mng->slide_cnt, SLIDE_TIME);
        dst_slide_ofs_x = (1.0f - ratio) * sfSysEnvDrawBufferWidth() * -dir;
        if (mng->slide_cnt >= SLIDE_TIME) {
            mng->active = mng->next_active;
            mng->active_change_flag = 0;
            mng->slide_cnt = 0;
            miscStepUp();
        } else {
            mng->slide_cnt++;
        }
        opt_MenuDraw(mng, dst_active, dst_opt, dst_item, dst_slide_ofs_x);
        break;
    case CHANGE_STEP_END:
        slide_ofs_x = 0;
        opt_item = next_item[mng->active];
        miscOptSetBuruCnt(opt_item, mng->opt[mng->active].num, buru_menu_id);
        mng->slide_cnt = 0;
        rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

/* A frame of the menu while it is open: the player's wish, then the page, the explanation, and at the top the arrows with the white and black buttons. Returns
   NEXT_NONE, or what comes next. */
// XBOX 0x00125890 PC 0x00526490
static int opt_Exec(OptMng *mng)
{
    static OptItem *next_item[PAGE_NUM] = { option1_item, option2_item, option3_item };
    int rtv = 0;
    int sel_id = -1;
    int expl_ok = 0;
    float x, ratio, alpha;
    OptPage *m = &mng->opt[mng->active];
    OptItem *opt_item = next_item[mng->active];

    miscStepPush();
    switch (miscStepGet()) {
    case EXEC_STEP_INIT:
        miscOptClearAllBuruCnt(opt_item, m->num);
        miscStepUp();
    /* fall through */
    case EXEC_STEP_SELECT:                      /* the player chooses and changes */
        sel_id = sfMenuGetId(&m->menu);
        switch (opt_Select(mng, m, opt_item)) {
        case SELECT_END: rtv = NEXT_END; break;
        case SELECT_PAGE: miscStepUp(); break;
        case SELECT_KEYCONF: rtv = NEXT_KEYCONF; break;
        case SELECT_BRIGHTNESS: rtv = NEXT_BRIGHTNESS; break;
        case SELECT_SCREEN_POS: rtv = NEXT_SCREEN_POS; break;
        }
        expl_ok = 1;
        break;
    case EXEC_STEP_CHANGE:                      /* the page turns; no explanation */
        if (opt_Change(mng)) miscStepSet(EXEC_STEP_SELECT);
        break;
    }
    miscStepPop();

    opt_MenuDraw(mng, mng->active, m, opt_item, slide_ofs_x);
    if (expl_ok) {                              /* it comes in from the right in a fifth of a second, and out of the dark */
        int timer = mng->expl_timer;

        ratio = get_ratio(timer, sfSysEnvFPS() / 5);
        x = ratio * (EXPL_X - (sfSysEnvDrawBufferWidth() + 16)) + (sfSysEnvDrawBufferWidth() + 16);
        alpha = 128.0f * (ratio * ratio);
        sfMessageSetAlpha(ftoi(alpha));
        opt_ExplanationDraw(&opt_item[sel_id], ftoi(x), EXPL_Y);
        sfMessageSetAlpha(0x80);
        mng->expl_timer++;
    }
    optDrawTri(MARGIN, TRI_Y, SF_MENU_LEFT, 1.0f, 0x80808080);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, MES_BTN_L, 50, 30);
    optDrawTri(sfSysEnvDrawBufferWidth() - MARGIN - TRI_W, TRI_Y, SF_MENU_RIGHT, 1.0f, 0x80808080);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePut(MES_PACK_COMMON, MES_BTN_R, sfSysEnvDrawBufferWidth() - MARGIN - TRI_W - 32.0f - 2.0f, 31);
    return rtv;
}

/* "Do you want to change the options?", if something was changed. Yes and No both lead out of the menu: returns 1, as it does at once if nothing was
   changed. No only notes canceled_flag, opt_Main does the rest. Cancel leads back into the menu: -1. Nothing is saved here, unlike on the PC. */
// XBOX 0x00125c70 PC 0x00526810
static int opt_Confirm(OptMng *mng)
{
    static int back_to_option = 0;
    static sfMenu select;
    static int selected_id = 1;
    int rtv = 0;

    sfPadGetTriggerForMenu(0);
    miscStepPush();
    switch (miscStepGet()) {
    case CONFIRM_CHECK:
        if (miscOptionIsChangeAll(mng)) miscStepUp();
        else rtv = CONFIRM_LEAVE;
        break;
    case CONFIRM_ASK:
        back_to_option = 0;
        mng->lang_change_flag = 0;
        MessageSubtitlesPut(MES_PACK_COMMON, MES_CHANGE_OK);
        miscStepUp();
    /* fall through */
    case CONFIRM_WAIT:
        if (GamePadChkTrg(0, KEY_CANCEL)) {
            miscStepSet(CONFIRM_END);
            back_to_option = 1;
            sfSeSysCallEx(SE_CANCEL);
        } else if (MessageStatusCheck() == MES_STATUS_SELECT_END) {
            selected_id = MessageNowSelect();
            if (selected_id == MES_ANSWER_NO) {
                mng->canceled_flag = 1;
            } else if (selected_id == MES_ANSWER_YES) {
                if (miscOptionIsChange(mng, PAGE_1, ITEM1_LANGUAGE)) mng->lang_change_flag = 1;
            }
            miscStepSet(CONFIRM_END);
        }
        break;
    case CONFIRM_END:
        sfMenuDestruct(&select);
        if (back_to_option) rtv = CONFIRM_BACK;
        else rtv = CONFIRM_LEAVE;
        break;
    }
    miscStepPop();
    return rtv;
}

/* never used: the question above as a message program (MCD_..., game_message.h), with two answers that end it */
int unused_dt[9] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, MES_CHANGE_OK, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};

/* The menu from its fade in to its fade out. Returns NEXT_... once the screen is black: the end, or the screen that comes next. After that one
   miscOptionMain begins here again, on the same page. */
// XBOX 0x001267b0 PC 0x00526a50
static int opt_Main(OptMng *mng)
{
    static int depth = FADE_MAX;                /* how dark the screen is */
    int rtv = 0;

    opt_MenuBgDraw();
    miscStepPush();
    switch (miscStepGet()) {
    case MENU_BEGIN:
        depth = FADE_MAX;
        miscStepUp();
    /* fall through */
    case MENU_FADE_IN:
        depth -= FADE_SPEED;
        if (depth <= 0) {
            depth = 0;
            miscStepUp();
        }
        break;
    case MENU_WAIT:
        miscStepUp();
        break;
    case MENU_EXEC:
        switch (opt_Exec(mng)) {
        case NEXT_END:
            mng->next_step = NEXT_END;
            miscStepSet(MENU_CONFIRM);
            break;
        case NEXT_KEYCONF:
            mng->next_step = NEXT_KEYCONF;
            miscStepSet(MENU_FADE_OUT);
            break;
        case NEXT_BRIGHTNESS:
            mng->next_step = NEXT_BRIGHTNESS;
            miscStepSet(MENU_FADE_OUT);
            break;
        case NEXT_SCREEN_POS:
            mng->next_step = NEXT_SCREEN_POS;
            miscStepSet(MENU_FADE_OUT);
            break;
        }
        break;
    case MENU_CONFIRM:
        switch (opt_Confirm(mng)) {
        case CONFIRM_LEAVE:
            miscStepUp();
            break;
        case CONFIRM_BACK:
            miscStepSet(MENU_EXEC);
            break;
        }
        break;
    case MENU_FADE_OUT:
        depth += FADE_SPEED;
        if (depth >= FADE_MAX) {
            depth = FADE_MAX;

            if (mng->canceled_flag) {           /* the player answered No */
                miscOptionSetPreValue(mng);
                miscOptionSettingsToSystem();
            }
            rtv = mng->next_step;
        }
        break;
    }
    miscStepPop();
    sfFilterAutoFadeSetCurrent(depth);
    return rtv;
}

// XBOX 0x00125e30 PC 0x005241b0
static int opt_Destruct(OptMng *mng)
{
    int i;

    for (i = 0; i < PAGE_NUM; i++) sfMenuDestruct(&mng->opt[i].menu);
    if (mng->lang_change_flag) MessageReload();
    return 1;
}

/* after the pause's options: the game's picture comes back. Returns 1 when it is there */
// XBOX 0x00125e70 PC 0x005241f0
static int opt_FadeIn(void)
{
    static int depth = FADE_MAX;
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case FADE_IN_STEP_INIT:
        depth = FADE_MAX;
        miscStepUp();
    /* fall through */
    case FADE_IN_STEP_RUN:
        depth -= FADE_SPEED;
        if (depth <= 0) {
            depth = 0;
            rtv = 1;
        }
        break;
    }
    miscStepPop();
    sfFilterAutoFadeSetCurrent(depth);
    return rtv;
}

/* ---------------------------------------------------------------- the options and the rest of the program */

/* the volume 0 to 10 as the sound system wants it, 0 to 1 */
// XBOX 0x00125ed0 PC 0x00524250
static float calc_vol(int v)
{
    float vol = itof(v) * 0.1f;

    if (sgMathAbsF(vol) < 1.0f / 65536) vol = 0.0f;
    else if (vol >= 1.0f) vol = 1.0f;
    return vol;
}

/* Hands over what the program does not read from the options by itself. */
// XBOX 0x00125f30 PC 0x00524320
void miscOptionSettingsToSystem(void)
{
    kcnf_GamePadSetKeyAssign(option_mng.option_val.keyconf);
    OptBrightnessToSystem(option_mng.option_val.brightness);
    OptContrastToSystem(option_mng.option_val.contrast);
    OptScreenToSystem(option_mng.option_val.screen_pos[0], option_mng.option_val.screen_pos[1]);
    sfSetBgmMaster(calc_vol(option_mng.option_val.bgm_vol));
    sfSetSeMaster(calc_vol(option_mng.option_val.se_vol));
}

/* At the start of the program: def_option, in the language of the console. */
// XBOX 0x00126060 PC 0x00524470
void miscOptionWorkColdInit(void)
{
    miscOptionCopy(&option_mng.option_val, (MiscOption *)&def_option);
    miscOptionCopy(&option_mng.pre_option_val, (MiscOption *)&def_option);
    option_mng.option_val.language = xboxLanguageGet();
    option_mng.pre_option_val.language = option_mng.option_val.language;
    miscOptionSettingsToSystem();
}

/* For save_main.c and save_data.c. The language stays as it is. Whoever loads must call miscOptionSettingsToSystem as well. */
// XBOX 0x001260a0 PC 0x00524630
void miscOptionWorkLoad(MiscOption *src)
{
    int language = option_mng.option_val.language;

    miscOptionCopy(&option_mng.option_val, src);
    option_mng.option_val.language = language;
}

// XBOX 0x001260d0 PC 0x00524660
void miscOptionWorkSave(MiscOption *dst) { miscOptionCopy(dst, &option_mng.option_val); }

/* before the first miscOptionMain */
// XBOX 0x001260f0 PC 0x00524680
void miscOptionStepInit(void) { miscStepInit(); }

/* The whole options screen; called in every frame until it returns 1. mode: OPTION_FROM_TITLE, or OPTION_FROM_PAUSE, where the game's picture then comes
   back out of the dark. The buttons and the brightness have screens of their own, each of which returns 1 when the player leaves it. */
// XBOX 0x00126930 PC 0x00526be0
int miscOptionMain(int mode)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case MAIN_INIT:
        if (opt_TexConstruct()) {
            opt_Init(&option_mng);
            miscStepUp();
        }
        break;
    case MAIN_LOAD:
        if (opt_tex_load()) miscStepUp();
        break;
    case MAIN_MENU:
        switch (opt_Main(&option_mng)) {
        case NEXT_KEYCONF:
            miscStepSet(MAIN_KEYCONF);
            break;
        case NEXT_BRIGHTNESS:
            miscStepSet(MAIN_BRIGHTNESS);
            break;
        case NEXT_SCREEN_POS:
            miscStepSet(MAIN_SCREEN_POS);
            break;
        case NEXT_END:
            miscStepSet(MAIN_CLOSE);
            break;
        }
        break;
    case MAIN_KEYCONF:
        if (KeyconfDrawMain(&option_mng.option_val)) miscStepSet(MAIN_LOAD);
        break;
    case MAIN_BRIGHTNESS:
        if (OptBrightness(&option_mng.option_val)) miscStepSet(MAIN_MENU);
        break;
    case MAIN_SCREEN_POS:                       /* never reached: the menu has no line for it */
        if (OptScreenPos(&option_mng.option_val)) miscStepSet(MAIN_MENU);
        break;
    case MAIN_CLOSE:
        if (opt_Destruct(&option_mng)) {
            if (mode == OPTION_FROM_TITLE) rtv = 1;
            else miscStepUp();
        }
        break;
    case MAIN_FADE_IN:
        if (opt_FadeIn()) rtv = 1;
        break;
    }
    miscStepPop();
    if (rtv) MessageClear();
    return rtv;
}

/* ---------------------------------------------------------------- the change functions

   opt_Select calls them when the chosen line is used. num is the number of choices; past the last comes the first, only the volumes stop at their
   ends. Left goes back, right goes on. They write into option_mng.option_val, so the change counts at once. The return value is CHANGE_...; an
   ordinary option returns 0. */

/* its values run backwards: right goes from On to Slight to Off */
// XBOX 0x00126100 PC 0x00524690
static int change_headmotion(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_RIGHT) opt->head_motion = (opt->head_motion - 1 + num) % num;
        else if (trig & SF_PAD_LEFT) opt->head_motion = (opt->head_motion + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126160 PC 0x00524760
static int change_hidegauge(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_LEFT) opt->hide_gauge = (opt->hide_gauge - 1 + num) % num;
        else if (trig & SF_PAD_RIGHT) opt->hide_gauge = (opt->hide_gauge + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x001261c0 PC 0x00524830
static int change_hideicon(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_LEFT) opt->hide_icon = (opt->hide_icon - 1 + num) % num;
        else if (trig & SF_PAD_RIGHT) opt->hide_icon = (opt->hide_icon + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126220 PC 0x00524900
static int change_brightness(void)
{
    int rtv = 0;

    if (GamePadChkTrgForMenu(0, KEY_ACTION)) {
        rtv = CHANGE_BRIGHTNESS;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

// XBOX 0x00126250 PC 0x00524940
static int change_keyconf(void)
{
    int rtv = 0;

    if (GamePadChkTrgForMenu(0, KEY_ACTION)) {
        rtv = CHANGE_KEYCONF;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

/* when it is switched on, the pad shakes to show it */
// XBOX 0x00126280 PC 0x00524980
static int change_vibration(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);
    int prev_value = opt->vibration;
    int is_vibe = 0;

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) opt->vibration ^= 1;
    if (prev_value != opt->vibration) {
        if (prev_value == 0 && opt->vibration) is_vibe = 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    if (is_vibe) GamePadVibDataSet(vib_data);
    else sfPadActuatorStopAll();
    return 0;
}

/* Only Japanese, English and Korean, in this order; num is not used. The menu itself shows the new language at once, because MessageAddress takes
   each text from the pack of the present language. */
// XBOX 0x001262f0 PC 0x00524a20
static int change_language(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_LEFT) {
            if (opt->language == LANGUAGE_KOREAN) opt->language = LANGUAGE_ENGLISH;
            else opt->language = opt->language == LANGUAGE_ENGLISH ? LANGUAGE_JAPANESE : LANGUAGE_KOREAN;
        } else if (trig & SF_PAD_RIGHT) {
            if (opt->language == LANGUAGE_KOREAN) opt->language = LANGUAGE_JAPANESE;
            else opt->language = opt->language == LANGUAGE_ENGLISH ? LANGUAGE_KOREAN : LANGUAGE_ENGLISH;
        }
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126390 PC 0x00524af0
static int change_subtitles(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        opt->subtitles ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

/* The PC's change_sound (PC 0x00524b60) is not in the Xbox program: no line of the menu names it, and between change_subtitles and change_bgm_vol
   there is no room for it. */

// XBOX 0x001263c0 PC 0x00524c00
static int change_bgm_vol(MiscOption *opt)
{
    unsigned int rep = GamePadGetRepForMenu(0);

    if (rep & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (rep & SF_PAD_LEFT) {
            if (opt->bgm_vol) {
                opt->bgm_vol--;
                sfSetBgmMaster(calc_vol(opt->bgm_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        } else if (rep & SF_PAD_RIGHT) {
            if (opt->bgm_vol < VOLUME_MAX) {
                opt->bgm_vol++;
                sfSetBgmMaster(calc_vol(opt->bgm_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        }
    }
    return 0;
}

// XBOX 0x00126420 PC 0x00524cd0
static int change_se_vol(MiscOption *opt)
{
    unsigned int rep = GamePadGetRepForMenu(0);

    if (rep & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (rep & SF_PAD_LEFT) {
            if (opt->se_vol) {
                opt->se_vol--;
                sfSetSeMaster(calc_vol(opt->se_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        } else if (rep & SF_PAD_RIGHT) {
            if (opt->se_vol < VOLUME_MAX) {
                opt->se_vol++;
                sfSetSeMaster(calc_vol(opt->se_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        }
    }
    return 0;
}

// XBOX 0x00126480 PC 0x00524da0
static int change_blood_col(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & SF_PAD_LEFT) {
        opt->blood_col = (opt->blood_col - 1 + num) % num;
        sfSeSysCallEx(SE_CHANGE);
    } else if (trig & SF_PAD_RIGHT) {
        opt->blood_col = (opt->blood_col + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x001264e0 PC 0x00524e40
static int change_noise_eff(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        opt->noise_eff ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126510 PC 0x00524eb0
static int change_walk_or_run(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        opt->is_walk ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126540 PC 0x00524f90
static int change_end(void)
{
    int rtv = 0;

    if (GamePadChkTrg(0, KEY_ACTION)) {
        rtv = CHANGE_END;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

/* ---------------------------------------------------------------- the four test options of the third page, which nobody can reach

   Each has only a number of its own, which nothing else reads. The PC has the last one's variable left and other options in their place. */
static int val_dummy_ext_000 = 0;
static int val_dummy_ext_001 = 0;
static int val_dummy_ext_002 = 0;
static int val_dummy_ext_003 = 0;

// XBOX 0x00126570
static int change_dummy_ext_000(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_LEFT) val_dummy_ext_000 = (val_dummy_ext_000 - 1 + num) % num;
        else if (trig & SF_PAD_RIGHT) val_dummy_ext_000 = (val_dummy_ext_000 + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x001265c0
static int get_dummy_ext_000(void) { return val_dummy_ext_000; }

// XBOX 0x001265d0
static int change_dummy_ext_001(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_RIGHT) val_dummy_ext_001 = (val_dummy_ext_001 - 1 + num) % num;
        else if (trig & SF_PAD_LEFT) val_dummy_ext_001 = (val_dummy_ext_001 + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126620
static int get_dummy_ext_001(void) { return val_dummy_ext_001; }

// XBOX 0x00126630
static int change_dummy_ext_002(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_RIGHT) val_dummy_ext_002 = (val_dummy_ext_002 - 1 + num) % num;
        else if (trig & SF_PAD_LEFT) val_dummy_ext_002 = (val_dummy_ext_002 + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x00126680
static int get_dummy_ext_002(void) { return val_dummy_ext_002; }

// XBOX 0x00126690
static int change_dummy_ext_003(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (trig & (SF_PAD_LEFT | SF_PAD_RIGHT)) {
        if (trig & SF_PAD_LEFT) val_dummy_ext_003 = (val_dummy_ext_003 - 1 + num) % num;
        else if (trig & SF_PAD_RIGHT) val_dummy_ext_003 = (val_dummy_ext_003 + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// XBOX 0x001266e0
static int get_dummy_ext_003(void) { return val_dummy_ext_003; }

/* Not in the Xbox program, which has the functions of the test options here and misc_result.c behind miscOptionMain:
   - for the PC's resolution, gamma and shadows: change_resolution, get_resolution, get_expl_mes_id_resolution, miscOptionGetResolution,
     optionNScreenSizes, pcResolutionToSystem, change_gamma, get_expl_mes_id_gamma, gammaGet, change_realtime_shadow, get_expl_mes_id_realtime_shadow;
   - for its lines of the first-person view: change_move_parallel, change_cam_reverse, get_expl_mes_id_move_parallel, get_expl_mes_id_cam_reverse;
   - for words that need more room: is_mono_wide, is_dolby_wide, is_resolution_wide, is_on_off_wide, is_on_off_wide_id, is_two_rows,
     is_from_two_rows_id, is_after_two_rows;
   - language_check, and for the menu's background pcOptionTexLoad and pcOptionBgDraw. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
