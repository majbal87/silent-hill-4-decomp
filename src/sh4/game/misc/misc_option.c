/* sh4/game/misc/misc_option.c: the options: their values, and the menu in which the player changes them, from the title or from the pause.

   The menu has three pages (Video & Sound, Control, Others). A line has its name on the left and the present choice on the right, and a text at the
   bottom explains the chosen line. Up, down, the mouse wheel or the pointer choose a line; left, right, enter or a click on the arrows beside the
   value change it; a click on the arrows at the top or the keys for walking sideways (SF_PAD_L1, SF_PAD_R1) turn the page. A line that was changed is
   yellow, the chosen one red. Three lines open a screen of their own: the buttons (misc_keyconf.c), brightness and contrast, and the gamma (both
   misc_opt_screen.c). Whoever leaves with a change is asked "Do you want to change the options?".

   Where the choice is kept: option_mng.option_val. The whole game reads it through miscOptionGetPtr, so a change counts at once, while the menu
   is still open; only the resolution waits for the question. Yes writes it into the part of the save file that belongs to no single game. No brings
   back pre_option_val, the copy opt_Init made. Saving a game writes that part again, with the options in force (Make2ndCommonSaveData).

   miscOptionMain is called in every frame. The functions below it have steps inside steps (miscStepPush, misc_map_memo.c):
   miscOptionMain (which screen) > opt_Main (fade in, menu, question, fade out) > opt_Exec (one page, or two while they change) > opt_Select (keys and
   mouse), which calls the line's own change_... function from the tables option1_item to option3_item.
   The prototype's menu has none of these: the mouse, the resolution, the gamma, Dolby, the realtime shadows, the two lines for the first-person
   view. */
#include "game_misc.h"
#include "misc_option.h"
#include "sys_sound.h"
#include "sys_storage_mc.h"
#include "game_message.h"
#include "pc_settings.h"
#include <stdlib.h>

enum { PAGE_VIDEO_SOUND, PAGE_CONTROL, PAGE_OTHERS, PAGE_NUM };
/* the lines of the three pages, in the order of option1_item to option3_item */
enum { VIDEO_RESOLUTION, VIDEO_BRIGHTNESS, VIDEO_GAMMA, VIDEO_BGM_VOL, VIDEO_SE_VOL, VIDEO_SOUND, VIDEO_EXIT, VIDEO_NUM };
enum {
    CONTROL_KEYCONF, CONTROL_WALK_OR_RUN, CONTROL_VIBRATION, CONTROL_HEAD_MOTION, CONTROL_MOVE_PARALLEL, CONTROL_CAM_REVERSE, CONTROL_EXIT, CONTROL_NUM
};
enum {
    OTHERS_LANGUAGE, OTHERS_SUBTITLES, OTHERS_NOISE, OTHERS_BLOOD, OTHERS_HIDE_GAUGE, OTHERS_HIDE_ICON, OTHERS_SHADOW, OTHERS_EXIT, OTHERS_NUM
};

/* The player's wish on its way up through three functions, each with numbers of its own. The place of the picture is never asked for on the PC. */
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
#define TURN_BY_ARROW 1                         /* the arrows at the top, or the keys for them (SF_PAD_L1, SF_PAD_R1) */
#define TURN_BY_LINE  2                         /* a line of the menu; never */

/* what opt_Confirm returns; 0: not decided yet */
#define CONFIRM_LEAVE 1
#define CONFIRM_BACK  (-1)                      /* back into the menu */

enum { ADJUST_BRIGHTNESS = 1, ADJUST_GAMMA };   /* screen_adjust_kind */
enum { SOUND_MONO, SOUND_STEREO, SOUND_DOLBY }; /* MiscOption.sound, as OUTPUT_... in pc_sound.h */
enum { SE_CHANGE = 0x9c43, SE_VOLUME = 0x9c45 };

/* texts of pack 0, named after the English ones */
enum {
    MES_HEAD_MOTION = 0x20, MES_HIDE_GAUGE, MES_HIDE_ICON, MES_VIBRATION, MES_SOUND, MES_BGM_VOL, MES_SE_VOL, MES_BUTTON_CONFIG,
    MES_LANGUAGE = 0x2a, MES_SUBTITLES, MES_BLOOD_COL,
    MES_NOISE = 0x2f, MES_ON = 0x31, MES_OFF, MES_STEREO = 0x34, MES_MONAURAL,
    MES_OWN_LANGUAGE = 0x38,                    /* each pack has the name of its own language here, but the English one "Japanese" */
    MES_ENGLISH, MES_SLIGHT, MES_RED, MES_GREEN, MES_PURPLE,
    MES_RUN = 0x69, MES_WALK, MES_DEFAULT_CONTROL = 0x6d,
    MES_PAGE_VIDEO_SOUND, MES_PAGE_CONTROL, MES_PAGE_OTHERS, MES_RESOLUTION, MES_SIZE_1, MES_SIZE_2, MES_SIZE_3, MES_SIZE_4, MES_SIZE_5,
    MES_GAMMA, MES_REALTIME_SHADOW,
    MES_SIZE_0 = 0x81, MES_DOLBY = 0x9d,
    MES_MOVEMENT = 0x156, MES_CAMERA,           /* "First Person Movement", "First Person Camera" */
    MES_ROTATE = 0x15b, MES_SIDEWAYS, MES_NORMAL, MES_REVERSE
};
/* the explanations at the bottom of the screen. Where an option has several, the others follow the one named here */
enum {
    MES_EXPL_HEAD_MOTION = 0x51, MES_EXPL_HIDE_GAUGE = 0x54, MES_EXPL_HIDE_ICON = 0x56, MES_EXPL_VIBRATION = 0x58,
    MES_EXPL_STEREO = 0x5a, MES_EXPL_MONAURAL, MES_EXPL_BGM_VOL, MES_EXPL_SE_VOL, MES_EXPL_BUTTON_CONFIG, MES_EXPL_BRIGHTNESS,
    MES_EXPL_LANGUAGE = 0x61, MES_EXPL_SUBTITLES, MES_EXPL_BLOOD_COL = 0x64, MES_EXPL_NOISE = 0x67, MES_EXPL_WALK = 0x6b, MES_EXPL_RUN,
    MES_EXPL_DOLBY = 0x9e, MES_EXPL_GAMMA, MES_EXPL_SHADOW_ON, MES_EXPL_SHADOW_OFF,             /* the last two are the same text */
    MES_EXPL_RESOLUTION, MES_EXPL_ROTATE, MES_EXPL_SIDEWAYS, MES_EXPL_CAM_NORMAL, MES_EXPL_CAM_REVERSE
};

#define VOLUME_MAX 10
#define MESH 8                                  /* the background is a mesh of 8 x 8 cells, see morph_reset */
#define POINTS (MESH + 1)

/* the layout, in pixels of the PS2's 512 x 448 screen */
#define ROW_X 40
#define ROW_Y 96                                /* the first line, and from line to line */
#define ROW_H 32
#define VAL_W 100.0f                            /* room for a value: */
#define TRI_W 8.0f                              /* from the right edge a margin, an arrow, the value */
#define MARGIN 40.0f
#define VAL_X (sfSysEnvDrawBufferWidth() - MARGIN - VAL_W - TRI_W)
#define ARROW_L 20                              /* the left arrow's distance from the value */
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
    MiscOption pre_option_val;                  /* 0d4 as they were when the menu was opened */
    int active_change_flag;                     /* 0f8 TURN_... */
    int active;                                 /* 0fc the page, PAGE_... */
    int next_active;                            /* 100 */
    int dir;                                    /* 104 where the pages move, -1: to the left */
    int next_step;                              /* 108 NEXT_... */
    int lang_change_flag;                       /* 10c 1 would load the texts again at the end; never set */
    int slide_cnt;                              /* 110 frames since the page began to change */
    int canceled_flag;                          /* 114 1: the player answered No */
    unsigned int expl_timer;                    /* 118 frames since the explanation began to come in */
} OptMng;

typedef struct { sfMorph morph; unsigned int timer; } DoorMorph;               /* timer: not used */
typedef struct { unsigned int pad; int mes_id; } BtnMes;

/* beside those of misc_option.h */
__inline int miscOptionGetResolution(void) { return miscOptionGetPtr()->resolution; }

static int change_resolution(MiscOption *opt, int num);
static int change_gamma(void);
static int change_headmotion(MiscOption *opt, int num);
static int change_hidegauge(MiscOption *opt, int num);
static int change_hideicon(MiscOption *opt, int num);
static int change_brightness(void);
static int change_keyconf(void);
static int change_vibration(MiscOption *opt);
static int change_language(MiscOption *opt, int num);
static int change_subtitles(MiscOption *opt);
static int change_sound(MiscOption *opt, int num);
static int change_bgm_vol(MiscOption *opt);
static int change_se_vol(MiscOption *opt);
static int change_blood_col(MiscOption *opt, int num);
static int change_noise_eff(MiscOption *opt);
static int change_walk_or_run(MiscOption *opt);
static int change_realtime_shadow(MiscOption *opt);
static int change_end(void);
static int change_move_parallel(MiscOption *opt, int num);
static int change_cam_reverse(MiscOption *opt, int num);
static int get_resolution(void);
static int get_dummy_ext_000(void);

/* is a text wider than its space? At the end of the file */
static int is_dolby_wide(void);
static int is_mono_wide(void);
static int is_resolution_wide(void);
static int is_on_off_wide(void);
static int is_on_off_wide_id(int id);
static int is_two_rows(void);
static int is_after_two_rows(void);
static int is_from_two_rows_id(int id);

void pcResolutionToSystem(int no);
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
static int get_expl_mes_id_realtime_shadow(void);
static int get_expl_mes_id_language(void);
static int get_expl_mes_id_subtitles(void);
static int get_expl_mes_id_blood(void);
static int get_expl_mes_id_noise(void);
static int get_expl_mes_id_walk_or_run(void);
int get_expl_mes_id_resolution(void);
int get_expl_mes_id_gamma(void);
int get_expl_mes_id_move_parallel(void);
int get_expl_mes_id_cam_reverse(void);

/* ---------------------------------------------------------------- the tables of the menu */

#include "stage_picture.h"
int resolution_at_start = 1;                    /* 1: pcResolutionToSystem sets the resolution even if the player did not change it */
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
int sound_val[3] = { MES_MONAURAL, MES_STEREO, MES_DOLBY };
int lang_val[7] = { MES_OWN_LANGUAGE, MES_ENGLISH, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE, MES_OWN_LANGUAGE };
int blood_col_val[3] = { MES_RED, MES_GREEN, MES_PURPLE };
int press_val[1] = { MES_PRESS };               /* lines without a choice; the PS2 had a picture of the button behind it */
int volume_val[VOLUME_MAX + 1] = {              /* not seen: opt_OneItemDraw draws bars for the two volumes */
    MES_DIGIT_0, MES_DIGIT_0 + 1, MES_DIGIT_0 + 2, MES_DIGIT_0 + 3, MES_DIGIT_0 + 4, MES_DIGIT_0 + 5, MES_DIGIT_0 + 6, MES_DIGIT_0 + 7, MES_DIGIT_0 + 8,
    MES_DIGIT_0 + 9, MES_DIGIT_0 + 10
};
int run_walk_val[2] = { MES_WALK, MES_RUN };    /* is_walk 1 means: he RUNS unless the button is held (player_another_ui.c) */
int move_parallel_val[2] = { MES_ROTATE, MES_SIDEWAYS };
int cam_reverse_val[2] = { MES_NORMAL, MES_REVERSE };
/* Konami's six sizes are 400x300, 640x480, 800x600, 1024x768, 1280x960 and 1600x1200. Later the texts and screenSizeApply (src/pc/main.c)
   were changed to 640x480, 1024x768, 1366x768, 1920x1080, 2560x1440 and 3840x2160 */
int resolution_val[6] = { MES_SIZE_0, MES_SIZE_1, MES_SIZE_2, MES_SIZE_3, MES_SIZE_4, MES_SIZE_5 };
int unused_val[2] = { MES_ON, MES_OFF };

OptItem option1_item[VIDEO_NUM] = {
    { change_resolution, get_resolution, 0, resolution_val, 6, MES_RESOLUTION, get_expl_mes_id_resolution },
    { change_brightness, miscOptionGetDummy, 0, press_val, 1, MES_BRIGHTNESS, get_expl_mes_id_brightness },
    { change_gamma, miscOptionGetDummy, 0, press_val, 1, MES_GAMMA, get_expl_mes_id_gamma },
    { change_bgm_vol, miscOptionGetBgmVol, 0, volume_val, VOLUME_MAX + 1, MES_BGM_VOL, get_expl_mes_id_bgm },
    { change_se_vol, miscOptionGetSeVol, 0, volume_val, VOLUME_MAX + 1, MES_SE_VOL, get_expl_mes_id_se },
    { change_sound, miscOptionGetSound, 0, sound_val, 3, MES_SOUND, get_expl_mes_id_sound },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};
OptItem option2_item[CONTROL_NUM] = {
    { change_keyconf, miscOptionGetDummy, 0, press_val, 1, MES_BUTTON_CONFIG, get_expl_mes_id_keyconf },
    { change_walk_or_run, miscOptionGetIsWalk, 0, run_walk_val, 2, MES_DEFAULT_CONTROL, get_expl_mes_id_walk_or_run },
    { change_vibration, miscOptionGetVibration, 0, on_off_val, 2, MES_VIBRATION, get_expl_mes_id_vibration },
    { change_headmotion, miscOptionGetHeadMotion, 0, head_motion_val, 3, MES_HEAD_MOTION, get_expl_mes_id_head_motion },
    { change_move_parallel, miscOptionGetMoveParallel, 0, move_parallel_val, 2, MES_MOVEMENT, get_expl_mes_id_move_parallel },
    { change_cam_reverse, miscOptionGetCamReverse, 0, cam_reverse_val, 2, MES_CAMERA, get_expl_mes_id_cam_reverse },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};
OptItem option3_item[OTHERS_NUM] = {
    { change_language, miscOptionGetLanguage, 0, lang_val, 7, MES_LANGUAGE, get_expl_mes_id_language },
    { change_subtitles, miscOptionGetSubtitle, 0, on_off_val, 2, MES_SUBTITLES, get_expl_mes_id_subtitles },
    { change_noise_eff, miscOptionGetNoiseEffect, 0, on_off_val, 2, MES_NOISE, get_expl_mes_id_noise },
    { change_blood_col, miscOptionGetBloodColor, 0, blood_col_val, 3, MES_BLOOD_COL, get_expl_mes_id_blood },
    { change_hidegauge, miscOptionGetHideGauge, 0, on_off_val, 2, MES_HIDE_GAUGE, get_expl_mes_id_gauge },
    { change_hideicon, miscOptionGetHideIcon, 0, on_off_val, 2, MES_HIDE_ICON, get_expl_mes_id_icon },
    { change_realtime_shadow, miscOptionGetRealtimeShadow, 0, on_off_val, 2, MES_REALTIME_SHADOW, get_expl_mes_id_realtime_shadow },
    { change_end, miscOptionGetDummy, 0, press_val, 1, MES_EXIT, get_expl_mes_id_dummy },
};

/* the options at the very first start, when there is no save file */
const MiscOption def_option = {
    { 0, 0 },                                   /* screen_pos */
    HEAD_MOTION_ON, 1, 1, 1,                    /* head_motion, hide_gauge, hide_icon, vibration */
    SOUND_DOLBY, VOLUME_MAX, VOLUME_MAX,        /* sound, bgm_vol, se_vol */
    0, 4,                                       /* keyconf, brightness */
    LANGUAGE_ENGLISH, 1, 0, 1,                  /* language, subtitles, blood_col red, noise_eff */
    5, 0, 0, 0,                                 /* contrast, cam_reverse, move_parallel, is_walk */
    1, { 0, 0 },                                /* realtime_shadow (miscOptionWorkColdInit takes it away from a slow computer) */
    0x0a0a0a, 1                                 /* gamma 1.0 for each color, resolution */
};

/* ---------------------------------------------------------------- the state */

static OptMng option_mng;
static __declspec(align(16)) float m_dst[POINTS * POINTS][4];         /* the mesh the background starts from, in spite of its name: see morph_reset */
static __declspec(align(16)) float m_src[POINTS * POINTS][4];         /* ORDER: declared after m_dst, it lies before it */
static unsigned int tri_index[MESH * MESH * 6];
static __declspec(align(16)) DoorMorph door_morph;
static sf2dQuad opt_bg;                         /* set up, but never drawn: opt_MenuBgDraw draws the background */

/* ORDER: with = 0 and in this order */
static int mouse_on_item = 0, mouse_on_left = 0, mouse_on_right = 0;            /* is the mouse on the chosen line's value, or on an arrow beside it? */
static int screen_adjust_kind = 0;              /* ADJUST_...: what the screen of misc_opt_screen.c is wanted for */
static int resolution_changed = 0;              /* the chosen resolution is not the one from before the menu; set by miscOptionIsChange */
static int system_ready = 0;                    /* 1: the gamma can be set, see miscOptionWorkColdInit */
static int now_item = 0;                        /* the line that is being drawn */
static int slide_ofs_x = 0;                     /* how far the page has moved aside while the pages change */

/* PC only: which of its two screens misc_opt_screen.c shows */
// PC 0x00523080
int pcOptScreenIsBrightness(void) { int rtv = 0; if (screen_adjust_kind == ADJUST_BRIGHTNESS) rtv = 1; return rtv; }
// PC 0x005230a0
int pcOptScreenIsGamma(void) { int rtv = 0; if (screen_adjust_kind == ADJUST_GAMMA) rtv = 1; return rtv; }

// PC 0x005230c0
MiscOption *miscOptionGetPtr(void) { return &option_mng.option_val; }

/* for gammaSet */
// PC 0x005230d0
int gammaGet(void) { return miscOptionGetPtr()->gamma; }

static __inline void miscOptionCopy(MiscOption *dst, MiscOption *src) { *dst = *src; }

/* for the lines of the menu that have no choices */
int miscOptionGetDummy(void) { return -1; }

/* The random time of a change of the background, in frames. raw comes from rand.
   BUG (original): the random number is only cut off at max, not brought into the range. r is 0 when raw is 0, and else 65,536 or more, so practically
   always max comes out. The player only notices that change of the background takes two seconds. */
static __inline int rand_clamp(int min, int max, unsigned int raw)
{
    int r = (raw & 0x7fff) << 16 | raw >> 1;
    return r < min ? min : r > max ? max : r;
}

/* how much of max_cnt has passed, 0 to 1 */
static __inline float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt < 0) t = 0.0f;
    else if (cnt > max_cnt) t = 1.0f;
    else t = (float)cnt / (float)max_cnt;
    return t;
}

/* The text that consists of the picture of this button, a bit of the pad's word; -1: there is none. Not seen on the PC: Btn below draws nothing, and
   misc_map.c and misc_memo.c do not use what they ask for. */
// PC 0x005230e0
int miscOptionGetButtonMesId(unsigned int pad)
{
    static BtnMes btn_tbl[12] = {
        { 0x20, 0xb1 }, { 0x40, 0xb2 }, { 0x80, 0xb3 }, { 0x10, 0xb4 }, { 0x100, 0xb5 }, { 0x200, 0xb6 },
        { 0x400, 0xb7 }, { 0x800, 0xb8 }, { 0x1000, 0xb9 }, { 0x2000, 0xba }, { 0x8000, 0xbb }, { 0x4000, 0xbc },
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

// PC 0x00525420
static int get_expl_mes_id_head_motion(void)
{
    static int id[3] = { MES_EXPL_HEAD_MOTION, MES_EXPL_HEAD_MOTION + 1, MES_EXPL_HEAD_MOTION + 2 };
    return id[miscOptionGetHeadMotion()];
}

// PC 0x00525430
int get_expl_mes_id_gauge(void)
{
    static int id[2] = { MES_EXPL_HIDE_GAUGE, MES_EXPL_HIDE_GAUGE + 1 };
    return id[miscOptionGetHideGauge()];
}

// PC 0x00525440
int get_expl_mes_id_icon(void)
{
    static int id[2] = { MES_EXPL_HIDE_ICON, MES_EXPL_HIDE_ICON + 1 };
    return id[miscOptionGetHideIcon()];
}

// PC 0x00525450
int get_expl_mes_id_vibration(void)
{
    static int id[2] = { MES_EXPL_VIBRATION, MES_EXPL_VIBRATION + 1 };
    return id[miscOptionGetVibration()];
}

// PC 0x00525460
static int get_expl_mes_id_sound(void)
{
    static int id[3] = { MES_EXPL_MONAURAL, MES_EXPL_STEREO, MES_EXPL_DOLBY };
    return id[miscOptionGetSound()];
}

// PC 0x00523110
int get_expl_mes_id_bgm(void) { return MES_EXPL_BGM_VOL; }
// PC 0x00523120
int get_expl_mes_id_se(void) { return MES_EXPL_SE_VOL; }
int get_expl_mes_id_dummy(void) { return 0; }          /* "Exit" is not explained */
// PC 0x00523130
static int get_expl_mes_id_keyconf(void) { return MES_EXPL_BUTTON_CONFIG; }
// PC 0x00523140
int get_expl_mes_id_brightness(void) { return MES_EXPL_BRIGHTNESS; }

// PC 0x00525470
int get_expl_mes_id_realtime_shadow(void)
{
    static int id[2] = { MES_EXPL_SHADOW_OFF, MES_EXPL_SHADOW_ON };
    return id[miscOptionGetRealtimeShadow()];
}

// PC 0x00523150
int get_expl_mes_id_language(void) { return MES_EXPL_LANGUAGE; }

// PC 0x00525480
static int get_expl_mes_id_subtitles(void)
{
    static int id[2] = { MES_EXPL_SUBTITLES, MES_EXPL_SUBTITLES + 1 };
    return id[miscOptionGetSubtitle()];
}

// PC 0x00525490
int get_expl_mes_id_blood(void)
{
    static int id[3] = { MES_EXPL_BLOOD_COL, MES_EXPL_BLOOD_COL + 1, MES_EXPL_BLOOD_COL + 2 };
    return id[miscOptionGetBloodColor()];
}

// PC 0x005254a0
int get_expl_mes_id_noise(void)
{
    static int id[2] = { MES_EXPL_NOISE, MES_EXPL_NOISE + 1 };
    return id[miscOptionGetNoiseEffect()];
}

// PC 0x005254b0
int get_expl_mes_id_walk_or_run(void)
{
    static int id[2] = { MES_EXPL_WALK, MES_EXPL_RUN };
    return id[miscOptionGetIsWalk()];
}

// PC 0x00526dd0
int get_expl_mes_id_resolution(void)
{
    static int id[6] = {
        MES_EXPL_RESOLUTION, MES_EXPL_RESOLUTION, MES_EXPL_RESOLUTION, MES_EXPL_RESOLUTION, MES_EXPL_RESOLUTION, MES_EXPL_RESOLUTION
    };
    return id[get_resolution()];
}

// PC 0x005254c0
int get_expl_mes_id_gamma(void)
{
    static int id[2] = { MES_EXPL_GAMMA, 0x80000005 };          /* never read: left over from a test option of the prototype */

    get_dummy_ext_000();                        /* STAND-IN (docs/stand-ins.md): does nothing, but the bytes need a call here */
    return MES_EXPL_GAMMA;
}
int unused_ext_mes_id[6] = { MES_EXPL_SHADOW_OFF, MES_EXPL_SHADOW_ON, 0x8000000a, 0x8000000b, 0x8000000c, 0x8000000d };         /* from test options too */

// PC 0x005254d0
int get_expl_mes_id_move_parallel(void)
{
    static int id[2] = { MES_EXPL_ROTATE, MES_EXPL_SIDEWAYS };
    return id[miscOptionGetMoveParallel()];
}

// PC 0x005254e0
int get_expl_mes_id_cam_reverse(void)
{
    static int id[2] = { MES_EXPL_CAM_NORMAL, MES_EXPL_CAM_REVERSE };
    return id[miscOptionGetCamReverse()];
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
// PC 0x00523160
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

    sfMorphSetMorphTime(m, rand_clamp(sfSysEnvFPS() / 2, sfSysEnvFPS() * 2, rand()));
}

/* the right stick slowly pushes the inner points of the first mesh, by at most a thirtieth of the screen before the next mesh comes */
// PC 0x005233b0
static void morph_move_src_vec(DoorMorph *dm)
{
    int i, j;
    float ana_r_x = -1.0f * GamePadGetAnalogRX(0);
    float ana_r_y = -1.0f * GamePadGetAnalogRY(0);

    if (sgMathAbsF(ana_r_x) < 0.5f) ana_r_x = 0.0f;
    ana_r_x /= 30.0f * (sfSysEnvFPS() * 2);
    if (sgMathAbsF(ana_r_y) < 0.5f) ana_r_y = 0.0f;
    ana_r_y /= 30.0f * (sfSysEnvFPS() * 2);

    for (i = 0; i < POINTS; i++) {
        for (j = 0; j < POINTS; j++) {
            if (i == 0 || i == MESH || j == 0 || j == MESH) continue;
            m_dst[i * POINTS + j][0] += ana_r_x;
            m_dst[i * POINTS + j][1] += ana_r_y;
        }
    }
}

// PC 0x005234c0
static void morph_init(DoorMorph *dm)
{
    sfMorph *m = &dm->morph;

    sfMorphConstruct(m);
    sfMorphSetMorphTime(m, rand_clamp(sfSysEnvFPS() / 2, sfSysEnvFPS() * 2, rand()));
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
    morph_move_src_vec(dm);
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
// PC 0x00523620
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
// PC 0x005237e0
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
// PC 0x00523880
static void draw_vol(int val, int x, int y, unsigned int col)
{
    int i;

    for (i = 0; i < VOLUME_MAX; i++) {
        opt_OneVolumeDraw(i, x + i * 8 + 3, y + 3, get_volume_col(0x202020));
        if (i < val) opt_OneVolumeDraw(i, x + i * 8, y, get_volume_col(col));
    }
}

/* buru above 0: the line has just been chosen and shakes. It is drawn twice, very thin, buru pixels to the left and to the right. The same in Mes */
// PC 0x005238f0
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
// PC 0x005239a0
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

/* The PS2 drew a button's picture here. On the PC only the settings around it are left. */
static __inline void Btn(int id, int x, int y, unsigned int col, int buru)
{
    if (buru) {
        sfMessageSetAlpha(0x30);
        sfMessageSetAlpha(0x80);
    } else {
        sfMessageSetAlpha(0x80);
    }
}

/* the chosen line shakes for 4 to 6 frames, from frame to frame by less; the others stand still */
// PC 0x00523a60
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

/* Returns 1 if the option of this line (no) on this page is not as it was when the menu was opened. For the resolution it also notes the answer in
   resolution_changed; without that pcResolutionToSystem would do nothing. */
// PC 0x00523aa0
static int miscOptionIsChange(OptMng *mng, int option_mode, int no)
{
    int rtv = 0;
    MiscOption *cur = &mng->option_val;
    MiscOption *pre = &mng->pre_option_val;

    if (option_mode == PAGE_VIDEO_SOUND) {
        switch (no) {
        case VIDEO_RESOLUTION: rtv = resolution_changed = cur->resolution != pre->resolution; break;
        case VIDEO_BRIGHTNESS: rtv = cur->brightness != pre->brightness || cur->contrast != pre->contrast; break;
        case VIDEO_GAMMA: rtv = cur->gamma != pre->gamma; break;
        case VIDEO_BGM_VOL: rtv = cur->bgm_vol != pre->bgm_vol; break;
        case VIDEO_SE_VOL: rtv = cur->se_vol != pre->se_vol; break;
        case VIDEO_SOUND: rtv = cur->sound != pre->sound; break;
        }
    } else if (option_mode == PAGE_CONTROL) {
        switch (no) {
        case CONTROL_KEYCONF: rtv = cur->keyconf != pre->keyconf; break;
        case CONTROL_WALK_OR_RUN: rtv = cur->is_walk != pre->is_walk; break;
        case CONTROL_VIBRATION: rtv = cur->vibration != pre->vibration; break;
        case CONTROL_HEAD_MOTION: rtv = cur->head_motion != pre->head_motion; break;
        case CONTROL_MOVE_PARALLEL: rtv = cur->move_parallel != pre->move_parallel; break;
        case CONTROL_CAM_REVERSE: rtv = cur->cam_reverse != pre->cam_reverse; break;
        }
    } else if (option_mode == PAGE_OTHERS) {
        switch (no) {
        case OTHERS_LANGUAGE: rtv = cur->language != pre->language; break;
        case OTHERS_SUBTITLES: rtv = cur->subtitles != pre->subtitles; break;
        case OTHERS_NOISE: rtv = cur->noise_eff != pre->noise_eff; break;
        case OTHERS_BLOOD: rtv = cur->blood_col != pre->blood_col; break;
        case OTHERS_HIDE_GAUGE: rtv = cur->hide_gauge != pre->hide_gauge; break;
        case OTHERS_HIDE_ICON: rtv = cur->hide_icon != pre->hide_icon; break;
        case OTHERS_SHADOW: rtv = cur->realtime_shadow != pre->realtime_shadow; break;
        }
    }
    return rtv;
}

// PC 0x00523d20
static int miscOptionIsChangeAll(OptMng *mng)
{
    static int menu_num[PAGE_NUM] = { VIDEO_NUM, CONTROL_NUM, OTHERS_NUM };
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

/* The lines of the three pages, 32 pixels apart. In French one is taller; opt_OneItemDraw and opt_Select see to that. */
// PC 0x00523d70
static void opt_OptItemInit(OptMng *mng)
{
    static int opt_num[PAGE_NUM] = { VIDEO_NUM, CONTROL_NUM, OTHERS_NUM };
    static int mes_id[PAGE_NUM] = { MES_PAGE_VIDEO_SOUND, MES_PAGE_CONTROL, MES_PAGE_OTHERS };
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

// PC 0x00523e40
static void opt_Init(OptMng *mng)
{
    _sfMenuObjRect rect;

    opt_OptItemInit(mng);
    mng->cur_opt = &mng->opt[PAGE_VIDEO_SOUND];
    mng->cur_item = option1_item;
    mng->active_change_flag = 0;
    mng->active = PAGE_VIDEO_SOUND;
    mng->next_step = NEXT_END;
    mng->lang_change_flag = 0;
    mng->slide_cnt = 0;
    mng->canceled_flag = 0;
    mng->expl_timer = 0;
    rect = sfMenuGetRect(&mng->opt[PAGE_VIDEO_SOUND].menu, 0);          /* not used */
    miscOptionCopy(&mng->pre_option_val, &mng->option_val);             /* for "No" at the end */
    slide_ofs_x = 0;
    morph_init(&door_morph);
}

/* loads the picture of the background into game_memory. Returns 1 when it is there */
// PC 0x00523ed0
static int opt_tex_load(void)
{
    int rtv = 0;

    miscStepPush();
    switch (miscStepGet()) {
    case TEX_STEP_LOAD:
        if (sfFileLoadToAddr(OPTION_TEX, game_memory) == 0) miscStepUp();
        break;
    case TEX_STEP_WAIT:
        if (sfFileWait(1) == 1) rtv = 1;
        break;
    }
    miscStepPop();
    return rtv;
}

/* PC only: for the button settings */
// PC 0x00523f30
int pcOptionTexLoad(void) { return opt_tex_load(); }

// PC 0x00523f40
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

// PC 0x00524010
static void opt_MenuBgDraw(void)
{
    sgTexData *tex = sf2dGetTex(OPTION_TEX, 0);
    unsigned int cbp = sf2dGetCBP(OPTION_TEX, 0);

    morph_draw(&door_morph, tex, cbp);
}

/* The moving background for other screens: the first for the button settings (PC only), the next three for the title, with a picture of its own. */
// PC 0x005240a0
void pcOptionBgDraw(void) { opt_MenuBgDraw(); }
// PC 0x005240b0
void miscMorphBgInit(void) { morph_init(&door_morph); }
// PC 0x005240c0
void miscMorphSetAlpha(unsigned char alpha) { sfMorphSetAlpha(&door_morph.morph, alpha); }
// PC 0x005240e0
void miscMorphBgDraw(sgTexData *tex, unsigned int cbp) { morph_draw(&door_morph, tex, cbp); }

/* ---------------------------------------------------------------- the menu */

/* One line: its name, its value, and beside the chosen line's value the two arrows. The arrow on the right moves out where a translated word needs
   more room than VAL_W, and in French one name takes two rows; the areas for the mouse in opt_Select follow the same rules. */
// PC 0x005254f0
static void opt_OneItemDraw(OptItem *item, _sfMenuObjRect rect, int ofs_x, sfMessageColor mes_col, unsigned int vol_col, int is_focus)
{
    int buru = item->buru_cnt;
    int val, x, y;
    int btn_mes_id;

    if (is_focus && buru) item->buru_cnt = buru - 1;

    /* the name */
    x = rect.x + ofs_x;
    if (is_after_two_rows()) Mes(item->MesId_item, x, rect.y + ROW_H, mes_col, buru);
    else Mes(item->MesId_item, x, rect.y, mes_col, buru);

    /* a line without choices has only "Press", and only while it is the chosen one */
    val = item->get_val();
    if (is_focus && val == -1) {
        btn_mes_id = miscOptionGetButtonMesId(GamePadGetWork(KEY_ACTION));
        x = VAL_X + ofs_x;
        if (is_after_two_rows()) Mes(item->MesId_val[0], x, rect.y + ROW_H, SF_MES_COLOR_RED, buru);
        else Mes(item->MesId_val[0], x, rect.y, SF_MES_COLOR_RED, buru);
        if (btn_mes_id != -1) Btn(btn_mes_id, sfSysEnvDrawBufferWidth(), rect.y, SF_MES_COLOR_WHITE, buru);
    }
    if (val == -1) return;

    /* the two volumes: bars instead of a text */
    x = VAL_X + ofs_x;
    if (item->MesId_item >= MES_BGM_VOL && item->MesId_item <= MES_SE_VOL) {
        y = rect.y + 8;
        opt_VolumeDraw(val, x, y, vol_col, buru);
        if (is_focus) {
            optDrawTri((float)(x - ARROW_L), (float)y, SF_MENU_LEFT, 1.0f, 0x80808080);
            optDrawTri((float)(x + 100), (float)y, SF_MENU_RIGHT, 1.0f, 0x80808080);
        }
        return;
    }

    /* the value; "Dolby Digital" begins 40 pixels further left */
    if (is_dolby_wide()) x -= 40;
    if (is_two_rows() || is_after_two_rows()) Mes(item->MesId_val[val], x, rect.y + ROW_H, mes_col, buru);
    else Mes(item->MesId_val[val], x, rect.y, mes_col, buru);
    if (!is_focus) return;

    /* the arrow on the left, close to the value */
    if (is_two_rows() || is_after_two_rows()) optDrawTri((float)(x - ARROW_L), (float)(rect.y + 4 + ROW_H), SF_MENU_LEFT, 1.0f, 0x80808080);
    else optDrawTri((float)(x - ARROW_L), (float)(rect.y + 4), SF_MENU_LEFT, 1.0f, 0x80808080);

    /* the arrow on the right, further out for the wide words: Monaural in Spanish, the large resolutions, Sideways in French, Reverse in
       German, On and Off in French */
    if (is_dolby_wide()) x += 40;
    else if (is_mono_wide() && option_mng.option_val.language == LANGUAGE_SPANISH) x += 20;
    if (is_resolution_wide()) x += 20;
    if (option_mng.option_val.move_parallel == 1 && option_mng.active == PAGE_CONTROL && now_item == CONTROL_MOVE_PARALLEL
        && option_mng.option_val.language == LANGUAGE_FRENCH) x += 20;
    if (option_mng.option_val.cam_reverse == 1 && option_mng.active == PAGE_CONTROL && now_item == CONTROL_CAM_REVERSE
        && option_mng.option_val.language == LANGUAGE_GERMAN) x += 35.0;
    if (is_on_off_wide()) x += 10;
    if (is_two_rows() || is_after_two_rows()) optDrawTri((float)(x + 100), (float)(rect.y + 4 + ROW_H), SF_MENU_RIGHT, 1.0f, 0x80808080);
    else optDrawTri((float)(x + 100), (float)(rect.y + 4), SF_MENU_RIGHT, 1.0f, 0x80808080);
}

/* a page: its title in green and its lines. A changed line is yellow, the chosen one red */
// PC 0x00525990
static void opt_MenuDraw(OptMng *mng, int option_mode, OptPage *o, OptItem *opt_item, int ofs_x)
{
    int i;
    int menu_num = o->num;
    _sfMenuObjRect rect;
    int mes_col, is_focus;
    unsigned int vol_col;

    Mes(o->title_mes_id, ofs_x + 140, 36, SF_MES_COLOR_GREEN, 0);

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
        now_item = i;
        opt_OneItemDraw(&opt_item[i], rect, ofs_x, mes_col, vol_col, is_focus);
    }
    sfMessageSetColor(SF_MES_COLOR_WHITE);
}

/* the text for the chosen line, in small letters */
// PC 0x00524160
static void opt_ExplanationDraw(OptItem *item, int x, int y)
{
    int id;

    if (item && item->get_expl_mes_id) {
        id = item->get_expl_mes_id();
        if (id) {
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            Mes(id, x, y, SF_MES_COLOR_WHITE, 0);
            sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        }
    }
}

/* One frame of the player's keys and mouse. Returns SELECT_...: what opt_Exec has to do, mostly nothing. A click, enter, left or right on a line
   calls its change function; everything else is done here. */
// PC 0x00525aa0
static int opt_Select(OptMng *mng, OptPage *m, OptItem *opt_item)
{
    static int exit_no[PAGE_NUM] = { VIDEO_EXIT, CONTROL_EXIT, OTHERS_EXIT };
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
        if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
            sfMenuSetCurSelId(&m->menu, exit_no[mng->active]);
            sfSeSysCallEx(SE_CANCEL);
            rtv = SELECT_END;
        } else if ((mouseLeftPressed() && (mouseInLeftArrow() || mouseInRightArrow())) || (trig_menu & (SF_PAD_L1 | SF_PAD_R1))) {
            /* the arrows at the top: the next page or the one before; past the last comes the first */
            mng->active_change_flag = TURN_BY_ARROW;
            if (mouseInRightArrow() || (trig_menu & SF_PAD_R1)) {
                mng->dir = -1;
                mng->next_active = mng->active + 1;
                if (mng->next_active > PAGE_NUM - 1) mng->next_active = 0;
            } else {
                mng->dir = 1;
                mng->next_active = mng->active - 1;
                if (mng->next_active < 0) mng->next_active = PAGE_NUM - 1;
            }
            rtv = SELECT_PAGE;
            mng->expl_timer = 0;
        } else {
            _sfMenuObj *obj = m->menu.top;
            _sfMenuObjRect rect = *obj->atari;
            _sfMenuObjRect left = rect;
            _sfMenuObjRect right = rect;
            int i;

            /* where the mouse can click on the chosen line: its value and the two arrows, moved for wide words as in opt_OneItemDraw */
            rect.x = VAL_X;
            rect.w = 100;
            left.x = VAL_X - 20.0f;
            left.w = 20;
            right.x = VAL_X + VAL_W;
            right.w = 20;
            if (option_mng.option_val.sound == SOUND_DOLBY && m->id == VIDEO_SOUND && option_mng.active == PAGE_VIDEO_SOUND) left.x -= 40;
            else if (is_resolution_wide()) right.x += 20;
            else if (is_mono_wide() && option_mng.option_val.language == LANGUAGE_SPANISH) right.x += 20;
            else if (option_mng.option_val.move_parallel == 1 && m->id == CONTROL_MOVE_PARALLEL && option_mng.active == PAGE_CONTROL
                && option_mng.option_val.language == LANGUAGE_FRENCH) right.x += 20;
            else if (is_on_off_wide_id(m->id)) right.x += 10;
            else if (option_mng.option_val.cam_reverse == 1 && m->id == CONTROL_CAM_REVERSE && option_mng.active == PAGE_CONTROL
                && option_mng.option_val.language == LANGUAGE_GERMAN) right.x += 35.0;

            for (i = 0; i < m->id; i++) obj = obj->next;
            rect.y = obj->atari->y;
            left.y = rect.y;
            right.y = rect.y;
            if (is_from_two_rows_id(m->id)) {
                rect.y += ROW_H;
                left.y += ROW_H;
                right.y += ROW_H;
            }

            mouse_on_item = 0;
            mouse_on_left = 0;
            mouse_on_right = 0;
            mouse_on_item = mouseInArea(&rect);
            mouse_on_left = mouseInArea(&left);
            mouse_on_right = mouseInArea(&right);

            if (((mouse_on_item || mouse_on_left || mouse_on_right) && mouseLeftPressed()) || (pad_menu & (SF_PAD_LEFT | SF_PAD_RIGHT))
                || GamePadChkTrg(0, PC_KEY_ENTER)) {
                /* the line is used: its change function finds out which key it was */
                item = &opt_item[m->id];
                switch (item->change(&mng->option_val, item->MesId_val_num)) {
                case CHANGE_PAGE:               /* never reached: no change function returns it any more */
                    mng->active_change_flag = TURN_BY_LINE;
                    rtv = SELECT_PAGE;
                    break;
                case CHANGE_KEYCONF:
                    rtv = SELECT_KEYCONF;
                    break;
                case CHANGE_BRIGHTNESS:         /* the gamma too */
                    rtv = SELECT_BRIGHTNESS;
                    break;
                case CHANGE_SCREEN_POS:         /* never reached either */
                    rtv = SELECT_SCREEN_POS;
                    break;
                case CHANGE_END:
                    rtv = SELECT_END;
                    break;
                }
            } else if (mouseWheelUp() || mouseWheelDown() || (rep_menu & (SF_PAD_UP | SF_PAD_DOWN))) {
                /* one line up or down */
                cmd = SF_MENU_INVALID_CMD;
                if (mouseWheelUp() || (rep_menu & SF_PAD_UP)) {
                    sfSeSysCallEx(SE_SELECT);
                    cmd = SF_MENU_UP;
                } else if (mouseWheelDown() || (rep_menu & SF_PAD_DOWN)) {
                    sfSeSysCallEx(SE_SELECT);
                    cmd = SF_MENU_DOWN;
                }
                sfMenuHandle(&m->menu, cmd);
                selected_id = sfMenuGetId(&m->menu);
                mng->expl_timer = 0;
                miscStepUp();
            } else if (mouseMoved()) {
                /* the pointer chooses the line it is on: as many steps up or down as lead there */
                int id = sfMenuGetId(&m->menu);
                int on = id;                    /* the line under the pointer */
                _sfMenuObj *o = m->menu.top;
                _sfMenuObjRect area = *o->atari;

                area.w = VAL_X - MARGIN + VAL_W;
                for (i = 0; i < m->num; i++) {
                    if (i == CONTROL_MOVE_PARALLEL) {           /* in French two rows, and what follows is lower */
                        if (option_mng.active == PAGE_CONTROL && option_mng.option_val.language == LANGUAGE_FRENCH) area.h += ROW_H;
                    } else if (i > CONTROL_MOVE_PARALLEL) {
                        if (option_mng.active == PAGE_CONTROL && option_mng.option_val.language == LANGUAGE_FRENCH) area.y += ROW_H;
                    }
                    if (mouseInArea(&area)) on = i;
                    o = o->next;
                    area = *o->atari;
                    area.w = VAL_X - MARGIN + VAL_W;
                }

                if (on > id) {
                    sfSeSysCallEx(SE_SELECT);
                    for (i = 0; i < on - id; i++) sfMenuHandle(&m->menu, SF_MENU_DOWN);
                    selected_id = sfMenuGetId(&m->menu);
                    mng->expl_timer = 0;
                    miscStepUp();
                } else if (on < id) {
                    sfSeSysCallEx(SE_SELECT);
                    for (i = 0; i < id - on; i++) sfMenuHandle(&m->menu, SF_MENU_UP);
                    selected_id = sfMenuGetId(&m->menu);
                    mng->expl_timer = 0;
                    miscStepUp();
                }
            }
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
// PC 0x00526210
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
            if (mng->active == PAGE_VIDEO_SOUND) {
                mng->next_active = PAGE_CONTROL;
                mng->dir = -1;
            } else {
                mng->next_active = PAGE_VIDEO_SOUND;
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

/* A frame of the menu while it is open: the player's wish, then the page, the explanation and the arrows at the top. Returns NEXT_NONE, or what comes
   next. */
// PC 0x00526490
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
    optDrawTri(slide_ofs_x + MARGIN, 42.0f, SF_MENU_LEFT, 1.0f, 0x80808080);
    optDrawTri(sfSysEnvDrawBufferWidth() - MARGIN - TRI_W + slide_ofs_x, 42.0f, SF_MENU_RIGHT, 1.0f, 0x80808080);
    return rtv;
}

/* "Do you want to change the options?", if something was changed. Yes and No both lead out of the menu: returns 1, as it does at once if nothing was
   changed. Yes sets the resolution and writes the save file; No only notes canceled_flag, opt_Main does the rest. Cancel leads back into the menu:
   -1. If the file cannot be written, the options hold until the program ends; the player is not told. */
// PC 0x00526810
static int opt_Confirm(OptMng *mng)
{
    static int back_to_option = 0;
    static sfMenu select;
    static int selected_id = 1;
    CommonSaveData data;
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
        if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
            miscStepSet(CONFIRM_END);
            back_to_option = 1;
            sfSeSysCallEx(SE_CANCEL);
        } else if (MessageStatusCheck() == MES_STATUS_SELECT_END) {
            selected_id = MessageNowSelect();
            if (selected_id == MES_ANSWER_NO) {
                mng->canceled_flag = 1;
            } else if (selected_id == MES_ANSWER_YES) {         /* in the save file only the options are replaced */
                resolution_at_start = 0;
                pcResolutionToSystem(mng->option_val.resolution);
                if (saveMakeFile()) {
                    saveRead(SAVE_KIND_SYSTEM, 0, &data, sizeof(data));
                    pcDecodeCommonSaveData(&data, sizeof(data));
                    miscOptionCopy((MiscOption *)data.option, &mng->option_val);
                    pcEncodeCommonSaveData(&data, sizeof(data));
                    saveWrite(SAVE_KIND_SYSTEM, 0, &data, sizeof(data));
                }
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
// PC 0x00526a50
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

            /* The player answered No. BUG (original): change_sound has already switched the sound output, and miscOptionSettingsToSystem does not
               switch it back. The menu shows the old choice again, but the game sounds as the player tried it out, until he changes that line again
               or starts the program again. */
            if (mng->canceled_flag) {
                miscOptionSetPreValue(mng);
                resolution_at_start = 0;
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

// PC 0x005241b0
static int opt_Destruct(OptMng *mng)
{
    int i;

    for (i = 0; i < PAGE_NUM; i++) sfMenuDestruct(&mng->opt[i].menu);
    if (mng->lang_change_flag) MessageReload();         /* never: MessageAddress loads the texts of a new language when it needs them */
    return 1;
}

/* after the pause's options: the game's picture comes back. Returns 1 when it is there */
// PC 0x005241f0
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
// PC 0x00524250
static float calc_vol(int v)
{
    float vol = v / 10.0f;

    if (sgMathAbsF(vol) < 1.0f / 65536) vol = 0.0f;
    else if (vol >= 1.0f) vol = 1.0f;
    return vol;
}

/* PC only. Notes the size of the picture, 0 to 5 (resolution_val); the main loop then sets it (screenSizeApply, src/pc/main.c). Does nothing unless
   the player has changed it in the menu or the program is just starting. */
// PC 0x005242a0
void pcResolutionToSystem(int no)
{
    if (resolution_changed || resolution_at_start) {
        switch (no) {
        case 0: screen_size_wanted = 0; break;
        case 1: screen_size_wanted = 1; break;
        case 2: screen_size_wanted = 2; break;
        case 3: screen_size_wanted = 3; break;
        case 4: screen_size_wanted = 4; break;
        case 5: screen_size_wanted = 5; break;
        }
    }
}

/* Hands over what the program does not read from the options by itself. The sound output is missing: change_sound and miscOptionWorkColdInit set
   it. */
// PC 0x00524320
void miscOptionSettingsToSystem(void)
{
    kcnf_GamePadSetKeyAssign(option_mng.option_val.keyconf);
    OptBrightnessToSystem(option_mng.option_val.brightness);
    OptContrastToSystem(option_mng.option_val.contrast);
    if (system_ready) gammaSet(option_mng.option_val.gamma);
    pcResolutionToSystem(option_mng.option_val.resolution);
    OptScreenToSystem(option_mng.option_val.screen_pos[0], option_mng.option_val.screen_pos[1]);
    sfSetBgmMaster(calc_vol(option_mng.option_val.bgm_vol));
    sfSetSeMaster(calc_vol(option_mng.option_val.se_vol));
}

/* Japanese and what lies behind Spanish cannot be chosen in the menu; if the file has it, English comes instead */
static __inline void language_check(void)
{
    if (option_mng.option_val.language <= LANGUAGE_JAPANESE || option_mng.option_val.language >= LANGUAGE_SPANISH + 1)
        option_mng.option_val.language = LANGUAGE_ENGLISH;
}

/* 1: start with resolution 1, because the last run did not end properly. WinMain sets it; the GOG build was changed so that it never does */
int safe_graphics = 0;

/* At the start of the program: takes the options from the save file, or writes def_option into it if there was none. */
// PC 0x00524470
void miscOptionWorkColdInit(void)
{
    saveMakeFile();
    if (save_file_found) {
        CommonSaveData data = { 0 };

        saveRead(SAVE_KIND_SYSTEM, 0, &data, sizeof(data));
        pcDecodeCommonSaveData(&data, sizeof(data));
        miscOptionCopy(&option_mng.option_val, (MiscOption *)data.option);
        miscOptionCopy(&option_mng.pre_option_val, (MiscOption *)data.option);
        if (safe_graphics) {
            option_mng.option_val.resolution = 1;
            option_mng.pre_option_val.resolution = 1;
            miscOptionCopy((MiscOption *)data.option, &option_mng.option_val);
            pcEncodeCommonSaveData(&data, sizeof(data));
            saveWrite(SAVE_KIND_SYSTEM, 0, &data, sizeof(data));
        }
        sdOutputMono(option_mng.option_val.sound);
        sfNMcSetOptionFlag(1);
    } else {
        CommonSaveData data = { 0 };
        MiscOption opt = def_option;

        if (cpu_class == 0) opt.realtime_shadow = 0;            /* a slow computer; always so in the GOG build (checkSpec, src/pc/main.c) */
        miscOptionCopy(&option_mng.option_val, &opt);
        miscOptionCopy(&option_mng.pre_option_val, &opt);
        miscOptionCopy((MiscOption *)data.option, &opt);
        pcEncodeCommonSaveData(&data, sizeof(data));
        saveWrite(SAVE_KIND_SYSTEM, 0, &data, sizeof(data));
        sfNMcSetOptionFlag(0);
    }

    /* The gamma is left out here, though Direct3D already runs; why is not known. misc_logo.c sets it after the logos, d3dReset at each reset. */
    language_check();
    resolution_at_start = 1;
    miscOptionSettingsToSystem();
    system_ready = 1;
    resolution_at_start = 0;
}

/* For save_main.c and save_data.c; opt_Confirm and miscOptionWorkColdInit copy by themselves. Whoever loads must call miscOptionSettingsToSystem as
   well. */
// PC 0x00524630
void miscOptionWorkLoad(MiscOption *src)
{
    miscOptionCopy(&option_mng.option_val, src);
    language_check();
}

// PC 0x00524660
void miscOptionWorkSave(MiscOption *dst) { miscOptionCopy(dst, &option_mng.option_val); }

/* before the first miscOptionMain */
// PC 0x00524680
void miscOptionStepInit(void) { miscStepInit(); }

/* The whole options screen; called in every frame until it returns 1. mode: OPTION_FROM_TITLE, or OPTION_FROM_PAUSE, where the game's picture then comes
   back out of the dark. The buttons, brightness and gamma have screens of their own, each of which returns 1 when the player leaves it. */
// PC 0x00526be0
int miscOptionMain(int mode)
{
    int rtv = 0;

    mouseShow();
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
    case MAIN_SCREEN_POS:                       /* never reached: the PC's menu has no line for it */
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
   ends. Left or the arrow on the left goes back; right, the arrow on the right or enter goes on. They write into option_mng.option_val, so the change
   counts at once. The return value is CHANGE_...; an ordinary option returns 0. */
#define CLICK_LEFT (mouse_on_left && mouseLeftPressed())
#define CLICK_RIGHT (mouse_on_right && mouseLeftPressed())
#define ENTER GamePadChkTrg(0, PC_KEY_ENTER)

/* the only line whose values run backwards: right goes from On to Slight to Off */
// PC 0x00524690
static int change_headmotion(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) opt->head_motion = (opt->head_motion - 1 + num) % num;
        else if (CLICK_LEFT || (trig & SF_PAD_LEFT)) opt->head_motion = (opt->head_motion + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524760
static int change_hidegauge(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (CLICK_LEFT || (trig & SF_PAD_LEFT)) opt->hide_gauge = (opt->hide_gauge - 1 + num) % num;
        else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) opt->hide_gauge = (opt->hide_gauge + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524830
static int change_hideicon(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (CLICK_LEFT || (trig & SF_PAD_LEFT)) opt->hide_icon = (opt->hide_icon - 1 + num) % num;
        else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) opt->hide_icon = (opt->hide_icon + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524900
static int change_brightness(void)
{
    int rtv = 0;

    if (mouseLeftPressed() || GamePadChkTrgForMenu(0, PC_KEY_ENTER)) {
        rtv = CHANGE_BRIGHTNESS;
        screen_adjust_kind = ADJUST_BRIGHTNESS;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

// PC 0x00524940
static int change_keyconf(void)
{
    int rtv = 0;

    if (mouseLeftPressed() || GamePadChkTrgForMenu(0, PC_KEY_ENTER)) {
        rtv = CHANGE_KEYCONF;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

/* when it is switched on, the pad shakes to show it */
// PC 0x00524980
static int change_vibration(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);
    int prev_value = opt->vibration;
    int is_vibe = 0;

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) opt->vibration ^= 1;
    if (prev_value != opt->vibration) {
        if (prev_value == 0 && opt->vibration) is_vibe = 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    if (is_vibe) GamePadVibDataSet(vib_data);
    else sfPadActuatorStopAll();
    return 0;
}

/* From English to Spanish; Japanese (0) is left out, num is not used. The menu itself shows the new language at once, because MessageAddress takes
   each text from the pack of the present language. */
// PC 0x00524a20
static int change_language(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if ((trig & SF_PAD_LEFT) || CLICK_LEFT) {
            opt->language--;
            if (opt->language == LANGUAGE_JAPANESE) opt->language = LANGUAGE_SPANISH;
        } else if (ENTER || (trig & SF_PAD_RIGHT) || CLICK_RIGHT) {
            opt->language++;
            if (opt->language == LANGUAGE_SPANISH + 1) opt->language = LANGUAGE_ENGLISH;
        }
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524af0
static int change_subtitles(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        opt->subtitles ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

/* the sound is switched over at once; after "No" it stays so, see opt_Main */
// PC 0x00524b60
static int change_sound(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if ((trig & SF_PAD_LEFT) || CLICK_LEFT) opt->sound = (opt->sound + 2) % num;           /* one back: num is 3 */
        else opt->sound = (opt->sound + 1) % num;
        sdOutputMono(opt->sound);
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524c00
static int change_bgm_vol(MiscOption *opt)
{
    unsigned int rep = GamePadGetRepForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (rep & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (CLICK_LEFT || (rep & SF_PAD_LEFT)) {
            if (opt->bgm_vol) {
                opt->bgm_vol--;
                sfSetBgmMaster(calc_vol(opt->bgm_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        } else if (ENTER || CLICK_RIGHT || (rep & SF_PAD_RIGHT)) {
            if (opt->bgm_vol < VOLUME_MAX) {
                opt->bgm_vol++;
                sfSetBgmMaster(calc_vol(opt->bgm_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        }
    }
    return 0;
}

// PC 0x00524cd0
static int change_se_vol(MiscOption *opt)
{
    unsigned int rep = GamePadGetRepForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (rep & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (CLICK_LEFT || (rep & SF_PAD_LEFT)) {
            if (opt->se_vol) {
                opt->se_vol--;
                sfSetSeMaster(calc_vol(opt->se_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        } else if (ENTER || CLICK_RIGHT || (rep & SF_PAD_RIGHT)) {
            if (opt->se_vol < VOLUME_MAX) {
                opt->se_vol++;
                sfSetSeMaster(calc_vol(opt->se_vol));
                sfSeSysCallEx(SE_VOLUME);
            }
        }
    }
    return 0;
}

// PC 0x00524da0
static int change_blood_col(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (CLICK_LEFT || (trig & SF_PAD_LEFT)) {
        opt->blood_col = (opt->blood_col - 1 + num) % num;
        sfSeSysCallEx(SE_CHANGE);
    } else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) {
        opt->blood_col = (opt->blood_col + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524e40
static int change_noise_eff(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        opt->noise_eff ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524eb0
static int change_walk_or_run(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        opt->is_walk ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524f20
static int change_realtime_shadow(MiscOption *opt)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        opt->realtime_shadow ^= 1;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00524f90
static int change_end(void)
{
    int rtv = 0;

    if (mouseLeftPressed() || GamePadChkTrgForMenu(0, PC_KEY_ENTER)) {
        rtv = CHANGE_END;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

/* The last of the prototype's four test options. Nothing calls the two functions; they are written after the prototype, for the sake of the variable.
   ORDER: val_dummy_ext_003 has a place in the program's memory (docs/evidence.md). */
static int val_dummy_ext_003;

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

static int get_dummy_ext_003(void) { return val_dummy_ext_003; }

/* ---------------------------------------------------------------- the resolution, the gamma and the first-person view: PC only */

int save_file_found = 1;                        /* 0: there was no save file, or a bad one, and saveFileMake (save_data.cpp) made an empty one */
unsigned int mode_width = 640;                  /* the width of the largest 4:3 picture that the screen can show and the graphics memory
                                                   allows (d3dListModes); d3dStart sets it */

/* How many of the six resolutions the screen can show; change_resolution and screenSizeApply use no others. Changed by hand later
   (docs/hand-edits.md): the first 7 bytes became `return 6`, and the rest is still there, never reached. That those 7 bytes read mode_width is a
   conclusion: nothing else reads it. Below is Konami's version. */
// PC-EDITED 0x00524fd0
int optionNScreenSizes(void)
{
#ifdef GOG_EDITS
    return 6;                           /* all of them, whatever the screen can show */
#else
    int no = 0;

    switch (mode_width) {
    case 640: no = 1; break;
    case 800: no = 2; break;
    case 1024: no = 3; break;
    case 1280: no = 4; break;
    case 1600: no = 5; break;
    default:
        if (mode_width > 1600) no = 5;
        break;
    }
    return no + 1;
#endif
}

/* The new size is only noted; the picture changes after "Yes" at the end (opt_Confirm). */
// PC 0x00525030
static int change_resolution(MiscOption *opt, int num)
{
    static int no = 0;
    unsigned int trig = sfPadGetTriggerForMenu(0);
    int max = optionNScreenSizes();

    no = opt->resolution;
    if (ENTER || CLICK_LEFT || CLICK_RIGHT || (trig & (SF_PAD_LEFT | SF_PAD_RIGHT))) {
        if (CLICK_LEFT || (trig & SF_PAD_LEFT)) no = (no - 1 + max) % max;
        else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) no = (no + 1) % max;
        opt->resolution = no;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x00526dc0
static int get_resolution(void) { return miscOptionGetResolution(); }

// PC 0x00525100
static int change_gamma(void)
{
    int rtv = 0;

    if (mouseLeftPressed() || GamePadChkTrgForMenu(0, PC_KEY_ENTER)) {
        rtv = CHANGE_BRIGHTNESS;                /* the same screen, with other lines */
        screen_adjust_kind = ADJUST_GAMMA;
        sfSeSysCallEx(SE_DECISION);
    }
    return rtv;
}

// PC 0x00525140
static int change_move_parallel(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (CLICK_LEFT || (trig & SF_PAD_LEFT)) {
        opt->move_parallel = (opt->move_parallel - 1 + num) % num;
        sfSeSysCallEx(SE_CHANGE);
    } else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) {
        opt->move_parallel = (opt->move_parallel + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

// PC 0x005251e0
static int change_cam_reverse(MiscOption *opt, int num)
{
    unsigned int trig = sfPadGetTriggerForMenu(0);

    if (CLICK_LEFT || (trig & SF_PAD_LEFT)) {
        opt->cam_reverse = (opt->cam_reverse - 1 + num) % num;
        sfSeSysCallEx(SE_CHANGE);
    } else if (ENTER || CLICK_RIGHT || (trig & SF_PAD_RIGHT)) {
        opt->cam_reverse = (opt->cam_reverse + 1) % num;
        sfSeSysCallEx(SE_CHANGE);
    }
    return 0;
}

/* ---------------------------------------------------------------- texts that need more room (PC only)

   For such a value the arrow on the right stands further out. One name takes two rows in French. opt_OneItemDraw and the mouse in opt_Select both
   ask. Some of these look at now_item, the line being drawn; those with "id" and the two after is_dolby_wide look at the chosen line. */

/* "Dolby Digital"; it begins further left instead */
static int is_dolby_wide(void)
{
    if (option_mng.option_val.sound == SOUND_DOLBY && option_mng.active == PAGE_VIDEO_SOUND && now_item == VIDEO_SOUND) return 1;
    return 0;
}

/* "Monaural"; the callers use the answer only for Spanish */
// PC 0x00525280
static int is_mono_wide(void)
{
    if (option_mng.option_val.sound == SOUND_MONO && option_mng.active == PAGE_VIDEO_SOUND
        && option_mng.opt[PAGE_VIDEO_SOUND].id == VIDEO_SOUND) return 1;
    return 0;
}

/* from number 3 on, Konami's 1024x768 */
// PC 0x005252b0
static int is_resolution_wide(void)
{
    if (option_mng.option_val.resolution > 2 && option_mng.active == PAGE_VIDEO_SOUND
        && option_mng.opt[PAGE_VIDEO_SOUND].id == VIDEO_RESOLUTION) return 1;
    return 0;
}

/* "On" and "Off" in French, on the line that is being drawn */
// PC 0x005252e0
static int is_on_off_wide(void)
{
    int vibration = option_mng.active == PAGE_CONTROL && now_item == CONTROL_VIBRATION;
    int head_motion = option_mng.active == PAGE_CONTROL && now_item == CONTROL_HEAD_MOTION;
    int subtitles = option_mng.active == PAGE_OTHERS && now_item == OTHERS_SUBTITLES;
    int noise = option_mng.active == PAGE_OTHERS && now_item == OTHERS_NOISE;
    int gauge = option_mng.active == PAGE_OTHERS && now_item == OTHERS_HIDE_GAUGE;
    int icon = option_mng.active == PAGE_OTHERS && now_item == OTHERS_HIDE_ICON;
    int shadow = option_mng.active == PAGE_OTHERS && now_item == OTHERS_SHADOW;

    if ((vibration || head_motion || subtitles || noise || gauge || icon || shadow)
        && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    return 0;
}

/* the same for line number id of the open page */
// PC 0x005253a0
static int is_on_off_wide_id(int id)
{
    if (option_mng.active == PAGE_CONTROL) {
        if ((id == CONTROL_VIBRATION || id == CONTROL_HEAD_MOTION) && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    } else if (option_mng.active == PAGE_OTHERS) {
        if ((id == OTHERS_SUBTITLES || id == OTHERS_NOISE || id == OTHERS_HIDE_GAUGE || id == OTHERS_HIDE_ICON || id == OTHERS_SHADOW)
            && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    }
    return 0;
}

/* left over from the first test option; get_expl_mes_id_gamma calls it */
static int get_dummy_ext_000(void) { return 0; }

/* The French name of "First Person Movement" takes two rows; its value stands in the second. The lines after it are one row lower. */
static int is_two_rows(void)
{
    if (now_item == CONTROL_MOVE_PARALLEL && option_mng.active == PAGE_CONTROL && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    return 0;
}

// PC 0x005253f0
static int is_after_two_rows(void)
{
    if (now_item > CONTROL_MOVE_PARALLEL && option_mng.active == PAGE_CONTROL && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    return 0;
}

/* that line or one after it: the value stands a row lower */
static int is_from_two_rows_id(int id)
{
    if (id >= CONTROL_MOVE_PARALLEL && option_mng.active == PAGE_CONTROL && option_mng.option_val.language == LANGUAGE_FRENCH) return 1;
    return 0;
}

/* 16 bytes that nothing uses; what stood here is not known (docs/evidence.md) */
static int unused_1092250[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
