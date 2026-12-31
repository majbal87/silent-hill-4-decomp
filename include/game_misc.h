/* sh4/game/misc: the screens around the play: options, title, map, memos, films, result, and the health gauge that lies over the picture. A section
   for each file. The rest of the folder has headers of its own: game_misc_item.h (icons, the item menu, the chest), game_misc_map.h (the maps' data)
   and misc_option.h (one small function for each option).
   Screens that the player opens have a ...Main function that is called in every frame and says when they are closed.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef GAME_MISC_H
#define GAME_MISC_H
#include "gamemain.h"
#include "sf_2d.h"
#include "sf_filter.h"

/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define OPTION_TEX FILE_SNAP_OPTION                 /* the pictures behind the options */
#define MISC_PARTS_TEX ARC(FILE_SYSTEM_LOAD, 4)     /* small pictures that several screens use: digits, arrows, the health gauge, marks */
#define MAP_MEMO_TEX ARC(FILE_SYSTEM_LOAD, 6)       /* with these two pictures: */
#define PICT_MAP_PAPER 0                            /* the paper behind the map, and the map's marks for doors and holes */
#define PICT_MEMO_PAGE 1                            /* the scrapbook's page */

/* ---------------------------------------------------------------- misc_frame.c: the frame around the explanation of an item, and the menus' cursor */

/* Sony's macro for the PS2's register ALPHA, how a color is mixed with the picture: ((a - b) * c >> 7) + d. The usual values have names in
   sg_texture.h, ALPHA_... */
#define SCE_GS_SET_ALPHA(a, b, c, d, fix) ((u64)(a) | ((u64)(b) << 2) | ((u64)(c) << 4) | ((u64)(d) << 6) | ((u64)(fix) << 32))

typedef enum { FRAME_LINE, FRAME_LINE_WITH_BG } MISC_FRAME_TYPE;                /* the second is never used */
typedef struct {
    float x, y, w, h;                           /* 00 */
    float pre_x, pre_y, pre_w, pre_h;           /* 10 before the last miscFrameSetRect */
    float bold;                                 /* 20 twice the thickness of the lines, in pixels */
    MISC_FRAME_TYPE type;                       /* 24 */
    unsigned int col, pre_col;                  /* 28 the lines have an alpha of their own */
    unsigned int alpha;                         /* 30 never read, nor is the next */
    unsigned int timer;                         /* 34 */
    int disp_flag;                              /* 38 1: it is drawn */
    int blur_flag;                              /* 3c 1: a frame that moves leaves a trail */
    unsigned int ot;                            /* 40 never read */
} MiscFrame;                                    /* 0x44 bytes */
void miscFrameDraw(MiscFrame *wk);
void miscFrameConstruct(MiscFrame *wk);
void miscFrameSetRect(MiscFrame *work, float x, float y, float w, float h);
void miscFrameGetRect(float *dst, MiscFrame *work);
void miscFrameSetColor(MiscFrame *work, unsigned int rgba);
void miscFrameDispOn(MiscFrame *work);
void miscFrameDispOff(MiscFrame *work);
void miscCursorSetBaseAlphaRatio(float val);    /* 0: not to be seen, 1: as usual */
void miscCursorConstruct(void);
void miscCursorSetXYWH(float cx, float cy, float w, float h);
void miscCursorSetTimer(unsigned int val);      /* 0: the cursor's lines grow again */
void miscCursorSetColor(unsigned int argb);
int miscCursorIsActDone(void);
void miscCursorUpdate(void);
void miscCursorDispOn(void);
void miscCursorDispOff();                       /* without (void): pcCursorDispOff hands it an argument */
void miscCursorDraw(void);
void pcCursorDispOff(void);

/* ---------------------------------------------------------------- misc_option.c: the options, and their screen */

#define HEAD_MOTION_OFF    0                    /* MiscOption.head_motion */
#define HEAD_MOTION_SLIGHT 1
#define HEAD_MOTION_ON     2
/* What the player has chosen. It lies in the save file's system data (CommonSaveData.option). At the very first start: def_option in misc_option.c */
typedef struct {
    int screen_pos[2];                          /* 00 no effect on the PC, and nothing there sets it */
    char head_motion;                           /* 08 HEAD_MOTION_... */
    char hide_gauge;                            /* 09 1: the health gauge fades away when nothing happens */
    char hide_icon;                             /* 0a 1: the item menu fades away after five seconds */
    char vibration;                             /* 0b */
    char sound;                                 /* 0c 0 mono, 1 stereo, 2 3D ("Dolby Digital"), as OUTPUT_... in pc_sound.h */
    char bgm_vol;                               /* 0d 0 to 10, the next too */
    char se_vol;                                /* 0e */
    char keyconf;                               /* 0f which of the PS2's three layouts of the buttons; always 0 on the PC */
    char brightness;                            /* 10 1 to 8, usually 4 */
    char language;                              /* 11 LANGUAGE_... */
    char subtitles;                             /* 12 */
    char blood_col;                             /* 13 BLOOD_COLOR_NORMAL, _GREEN or _VIOLET */
    char noise_eff;                             /* 14 1: the noise of the stage lies over the picture (game_filter_noise.c) */
    char contrast;                              /* 15 1 to 8, usually 5 */
    char cam_reverse;                           /* 16 1: up and down are exchanged on the right stick, for the cameras */
    char move_parallel;                         /* 17 in the flat and the tunnel: 1: left and right are steps to the side, 0: turns */
    char is_walk;                               /* 18 the opposite of its name. 1: he runs unless the button is held; 0: he walks unless it is held */
    char realtime_shadow;                       /* 19 PC only from here on. 1: shadows everywhere; 0: only in some places (sf_shadow.c, sf_chara.c) */
    char pad2[2];
    int gamma;                                  /* 1c red, green and blue, a byte each, in tenths: 10 (at first) to 40 */
    char resolution;                            /* 20 0 to 5, see resolution_val in misc_option.c: Konami's from 400x300 to 1600x1200, today others */
    char pad3[3];
} MiscOption;                                   /* 0x24 bytes */
MiscOption *miscOptionGetPtr(void);
int pcOptScreenIsBrightness(void);              /* which of its two screens misc_opt_screen.c shows, this or ... */
int pcOptScreenIsGamma(void);                   /* ... this */
int gammaGet(void);                             /* MiscOption.gamma; the brightness is another thing */
int miscOptionGetButtonMesId(unsigned int pad); /* the text with a button's picture; not seen on the PC */
/* a small triangle that points to dir. size 0 is a larger one, but everybody asks for 1 */
void optDrawTri(float x, float y, sfMenuCmd dir, float size, unsigned int aabbggrr);
void miscMorphBgInit(void);                     /* this, the next and miscMorphBgDraw: the moving background of the title */
void miscMorphSetAlpha(unsigned char alpha);
extern unsigned int mode_width;                 /* the width of the largest 4:3 picture the screen can show; d3d_device.c sets it */
int optionNScreenSizes(void);                   /* how many of the six resolutions it can show; in the GOG build always 6 */
void miscMorphBgDraw(sgTexData *tex, unsigned int cbp);
void miscOptionSettingsToSystem(void);          /* after miscOptionWorkLoad: makes the options take effect */
extern int safe_graphics;                       /* 1: start with resolution 1, because the last run broke off. Never so in the GOG build */
void miscOptionWorkColdInit(void);
void miscOptionWorkLoad(MiscOption *src);
void miscOptionWorkSave(MiscOption *dst);
void miscOptionStepInit(void);
#define OPTION_FROM_TITLE 0                     /* mode */
#define OPTION_FROM_PAUSE 1                     /* the game's picture comes back at the end */
int miscOptionMain(int mode);                   /* returns 1: closed */
extern int save_file_found;                     /* 0: there was none (or a bad one) and an empty one was made */

/* ---------------------------------------------------------------- misc_keyconf.c, misc_opt_screen.c, misc_title.c, misc_result.c */

int pcOptionTexLoad(void);                      /* misc_option.c, as the next: the menu's background for misc_keyconf.c. 1: it is loaded */
void pcOptionBgDraw(void);
void kcnf_GamePadSetKeyAssign(int type);
int KeyconfDrawMain(MiscOption *opt);           /* 1: closed; so with OptBrightness and OptScreenPos */
int pcKeyNameMessage(void);                     /* the number of the text with the name of the key that opens the scrapbook */
int OptBrightness(MiscOption *opt);
int OptScreenPos(MiscOption *opt);              /* never reached on the PC */
void OptBrightnessToSystem(int level);          /* 1 to 8, the next too */
void OptContrastToSystem(int level);
void OptScreenToSystem(int x, int y);
void gammaSet(int gamma);                       /* as MiscOption.gamma; the brightness is another thing */
void miscTitlePreStepSet(int step);             /* the program's step (STEP_...) that the title is reached from: after the load screen and the
                                                   options its short version comes */
int TitleDrawMain(void);                        /* the program's next step; 0: none yet */

/* ---------------------------------------------------------------- misc_map_memo.c: the screen that shows the map or the memos */

void miscStepInit(void);                        /* steps inside steps: a part of a menu calls Push, and Pop at its end */
void miscStepPush(void);
void miscStepPop(void);
int miscStepGet(void);
void miscStepSet(int step);
void miscStepUp(void);
int miscMMFade(int d_depth);                    /* makes the screen darker by d_depth (below 0: brighter); returns how dark it is, 0 to FADE_MAX */
int miscMMFadeGet(void);
float miscMMFadeStrAlphaRatioGet(void);         /* the alpha for texts, 1 to 0: they lie over that darkness and have to fade by themselves */
void miscMapMemoModeReset(void);
int pcMapMemoSwitchEnabled(void);               /* is there a way from the map to the memos? On the PC never */
void miscMapMemoInit(void);
int miscMapMemoMain(void);                      /* 1: closed */
int miscMapMemoMorphDraw(void);

/* ---------------------------------------------------------------- misc_map.c, misc_memo.c */

/* what miscMapMain and miscMemoMain return to miscMapMemoMain */
#define MAP_MEMO_OPEN    0                      /* the screen stays */
#define MAP_MEMO_TO_MAP  1                      /* from the memos to the map; never on the PC, nor is the next */
#define MAP_MEMO_TO_MEMO 2                      /* from the map to the memos */
#define MAP_MEMO_CLOSED  3
void miscMemoInit(void);
int miscMemoMain(void);                         /* MAP_MEMO_... */
int miscMapCanGo(void);                         /* is there a map to show? */
int miscMemoHaveAMemo(GameItem kind);

/* ---------------------------------------------------------------- misc_gauge.c: Henry's health, and the strength he gathers for an attack */

void miscGaugeDispOn(void);
void miscGaugeDispOff(void);
void miscGaugeHideModeForceOn(void);
void miscGaugeConstruct(float max, float val);
void miscGaugeValSet(float val);
void miscGaugeChargeValSet(float val);          /* the strength he has gathered; 100: all */
void miscGaugeExec(void);
void miscGaugeDraw(void);
void pcGaugeDispOff(void);

/* ---------------------------------------------------------------- misc_movie.c: the films. Which file each number is: src/pc/movie.cpp */

/* MoviePlay's numbers */
#define MOVIE_OPENING           0               /* before the title; M_OP on the PS2 (its list of films: misc_movie.c, whole in the Xbox version) */
#define MOVIE_048               1               /* after it Henry wakes up in his bedroom (event 68); M_048 on the PS2 */
#define MOVIE_ENDING_ESCAPE     2               /* the endings by their names in the game, as ENDING_... in sys_storage_mc.h */
#define MOVIE_ENDING_MOTHER     3
#define MOVIE_ENDING_EILEEN     4
#define MOVIE_ENDING_SACRAMENTS 5
#define MOVIE_STAFF_ROLL        6
#define MOVIE_EN01              7               /* these seven are named as their files on the PS2. This one: subway, event 2700 */
#define MOVIE_ENCYU             8               /* spiral stairs, event 2705 */
#define MOVIE_ENFAST            9               /* subway on the second visit, event 2701 */
#define MOVIE_ENFAT             10              /* water prison, event 2706: from then on the FAT is in more scenes */
#define MOVIE_ENFLA             11              /* forest on the second visit, event 2702 */
#define MOVIE_ENLAST            12              /* the past home, event 61 */
#define MOVIE_ENSCR             13              /* building world on the second visit, event 2703 */

void MovieSetVol(int movie_fade_flag, float movie_fade_pow);
int IsMovieAbleToSkip(void);                    /* meant for the endings: only when they were seen before. On the PC always 1 */
int MoviePlay(int id);                          /* comes back when the film is over or was skipped */

/* ---------------------------------------------------------------- misc_logo.c */

void KonamiLogoDrawMain(void);

/* ---------------------------------------------------------------- misc_movie_demo.c */

void MovieDemoDrawMain(void);

/* ---------------------------------------------------------------- misc_movie_message.c */

void MovieMessage(int movie_id, unsigned int now_frame);        /* the subtitles; called for every frame of the film */

/* ---------------------------------------------------------------- misc_gameover.c */

int miscGameOver(void);

/* ---------------------------------------------------------------- misc_result.c */

int miscResult_calc(void);                      /* the points; 100 is the most, but see SCORE_COMPLETE */
int miscResult(void);
int result_check_complete(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
