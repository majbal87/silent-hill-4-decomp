/* sh4/sys/storage/save_main.c: the save screen, the load screen, and what is kept from one game to the next (endings, costumes, scores).

   Both screens are state machines that run one step in every frame: McSaveMain and McSaveDraw for saving, McLoadMain for loading. The
   reading and writing itself is done by the jobs of mc_sys.c. On the PS2 the screens show two memory cards side by side; the Xbox, like the PC,
   has one list of 30 games. When there is no room on the hard disk, the player can leave the game for the Xbox's own menu and delete something.
   Two checks run before the first screen: McCheckAtBoot reads the options, McCheckStart looks for room. */
#include "sys_storage_mc.h"
#include "game_event.h"
#include "pc_misc.h"
#include "pc_settings.h"
#include "sys_sound.h"
#include <stdio.h>
#include <string.h>

/* Names of the steps, the messages and the modes are ours. A job (save, load, delete) takes three steps: start it, wait until it is done, and
   keep its message on the screen until three seconds have passed. The message after that ("Save completed.") stays for one second. */
enum {                                          /* sfObj.step of the save screen. Before the list come steps that prepare it; 0, 1, 4 and 5 do nothing */
    SAVE_STEP_BEGIN = 0,
    SAVE_STEP_READ = 2,                         /* reads the system data: the list and the options. The next step waits until that is done */
    SAVE_STEP_SHOW = 6,
    SAVE_STEP_LIST = 7,                         /* choosing a place in the list */
    SAVE_STEP_QUIT = 8,
    SAVE_STEP_ASK_LEAVE = 0xa,                  /* leave without saving? Asked only after the end of the game */
    SAVE_STEP_NO_ROOM = 0x6e,
    SAVE_STEP_CREATE = 0x78,                    /* saves a new game */
    SAVE_STEP_OVERWRITE = 0x95,                 /* asks first, then saves over an old one */
    SAVE_STEP_SAVED = 0x99,
    SAVE_STEP_SAVE_FAILED = 0x9f,
    SAVE_STEP_DELETE = 0xc8,                    /* asks first */
    SAVE_STEP_DELETED = 0xcb,
    SAVE_STEP_DELETE_FAILED = 0xfa,
    SAVE_STEP_CREATE_HOLD = 0x12c,              /* the message stays */
    SAVE_STEP_OVERWRITE_HOLD = 0x12d,
    SAVE_STEP_DELETE_HOLD = 0x12e
};
enum {                                          /* sfStepGet() of the load screen. Before the list come steps that prepare it; 1, 4 and 5 do nothing */
    LOAD_STEP_PICTURE = 0,                      /* loads the background picture */
    LOAD_STEP_READ = 2,                         /* reads the system data, as in the save screen; the next step waits until that is done */
    LOAD_STEP_CURSOR = 6,                       /* starts at the game chosen last */
    LOAD_STEP_LIST = 7,
    LOAD_STEP_LOAD = 0x64,
    LOAD_STEP_LEVEL = 0x6e,                     /* a finished game was chosen: the level of the new one */
    LOAD_STEP_DRESS = 0x73,                     /* and Eileen's costume */
    LOAD_STEP_FAILED = 0x96,
    LOAD_STEP_DELETE = 0xc8,                    /* nothing leads there, not in the prototype either */
    LOAD_STEP_DELETED = 0xcb,
    LOAD_STEP_DELETE_FAILED = 0xfa,
    LOAD_STEP_LOAD_HOLD = 0x12c,
    LOAD_STEP_LOADED_HOLD = 0x12d,
    LOAD_STEP_DELETE_HOLD = 0x12e,
    LOAD_STEP_START_GAME = 0x3e6,
    LOAD_STEP_BACK = 0x3e7                      /* to the title */
};
enum {                                          /* sfStepGet() of McCheckAtBoot and McCheckStart */
    CHECK_STEP_INIT_NO_BUFFER = -1,             /* like the next one, but without AllocateCodedSaveData. Nothing sets this step */
    CHECK_STEP_INIT = 0,                        /* McCheckAtBoot begins here ... */
    CHECK_START_STEP_ROOM = 0,                  /* ... and McCheckStart here: is there room for a saved game? */
    CHECK_STEP_FIND = 1,                        /* is there a file with the options, or room for one? */
    CHECK_STEP_READ = 2,                        /* reads the options. The next step waits until that is done */
    CHECK_STEP_READ_HOLD = 4,                   /* the message stays until three seconds have passed */
    CHECK_STEP_READ_FAILED = 0x28,
    CHECK_STEP_READ_DONE = 0x32,
    CHECK_STEP_ROOM = 0x3a,                     /* on the PS2: is there enough room to save? */
    CHECK_STEP_NO_ROOM = 0x3c,
    CHECK_STEP_END = 0x3de
};
/* Steps that only the PS2 version has. McSaveDraw still asks for them here, but nothing sets them */
#define MC_STEP_CARD_FIRST 0x46                 /* from here to MC_STEP_CARD_LAST: a memory card is read again, with a message in place of the list */
#define MC_STEP_CARD_LAST  0x63
#define SAVE_STEP_FORMAT_FAILED 0x72            /* a memory card could not be formatted */
enum { MC_SAVE = 1, MC_LOAD = 2 };              /* which of the two screens it is */
enum { SAVE_NOW_SAVING = 1, SAVE_NOW_DELETING = 2 };
enum { ANSWER_YES = 0, ANSWER_NO = 1 };         /* yn_cur */
enum { SAVE_PLACE_USED = 2, SAVE_PLACE_FREE = 3, SAVE_PLACE_NO_ROOM = 4 };       /* what FreeCheck returns */
enum { SAVE_FOUND_GAME = 1, SAVE_FOUND_SYSTEM = 2 };     /* bits: what CheckMemoryCardExist returns */
enum { SIDE_LEFT = 0, SIDE_RIGHT = 1 };         /* McDraw3LRT */
enum { BAR_LARGE = 0, BAR_SMALL = 1 };          /* McDrawYN */

/* the messages, from pack 0. XBOX: the numbers are not the PC's; the texts were read in the English part of message_common.bin */
enum {
    MES_YES = 0,
    MES_NO = 1,
    MES_COSTUME = 0x91,                         /* "Eileen Costume", then the two choices */
    MES_COSTUME_NORMAL = 0x92,
    MES_COSTUME_NURSE = 0x93,
    MES_NO_ROOM_TITLE = 0xbd,                   /* "Your Xbox doesn't have enough free blocks to save games." */
    MES_NO_ROOM = 0xbe,                         /* the same in one text with the next two; it has a gap for the number of blocks */
    MES_NO_ROOM_KEYS = 0xbf,                    /* "Press A to continue without saving or B to free more blocks." */
    MES_OPTIONS_FAILED = 0xc1,
    MES_SAVING = 0xc2,
    MES_HARD_DISK = 0xc3,                       /* "Xbox hard disk", the heading of both screens */
    MES_MORE_BLOCKS = 0xc4,                     /* "more blocks must be made available in order to save.": the number stands in front of it */
    MES_LOADING_OPTIONS = 0xc5,
    MES_DELETE = 0xc7,                          /* "Delete", beside the picture of the BACK button */
    MES_SAVE_POSSIBLE = 0xc9,                   /* a free place in the list */
    MES_DAMAGED = 0xcb,                         /* "Damaged game data." */
    MES_ASK_OVERWRITE = 0xcc,
    MES_NOW_SAVING = 0xcd,                      /* in the line of the list */
    MES_SAVE_FAILED = 0xce,
    MES_SAVED = 0xcf,
    MES_LOADING = 0xd1,
    MES_LOAD_FAILED = 0xd2,                     /* "... Press A to continue." */
    MES_LOADED = 0xd3,
    MES_ASK_DELETE = 0xd6,
    MES_DELETING = 0xd7,
    MES_DELETE_FAILED = 0xd8,
    MES_DELETED = 0xd9,
    MES_NUMBER_OF_SAVES = 0xdd,
    MES_OPTIONS_DAMAGED = 0xe3,
    MES_LEVEL_TITLE = 0xe4,
    MES_ENDINGS_TITLE = 0xe5,                   /* "Clear Ending", then the names of the four endings */
    MES_ENDING_ESCAPE = 0xe6,
    MES_ENDING_MOTHER = 0xe7,
    MES_ENDING_EILEEN = 0xe8,
    MES_ENDING_SACRAMENTS = 0xe9,
    MES_ASK_LEAVE = 0xec,                       /* "Preparing to quit without saving game. Is this really okay?" */
    MES_LEVEL = 0xec,                           /* + level, 1 to 3: "Easy", "Normal", "Hard". The same number, but level is never 0 */
    MES_DONT_TURN_OFF = 0xf0,                   /* "Please don't turn off your Xbox console.", under every message of a job */
    MES_NO_DATA = 0xf3,
    MES_PLACE = 0xf4                            /* + SaveListEntry.last: "Room 302", "Return from Subway World", ... */
};

/* the cross and the buttons A, B, X, Y (SF_PAD_... in sys_apps.h) */
#define PAD_ANY (SF_PAD_UP | SF_PAD_DOWN | SF_PAD_LEFT | SF_PAD_RIGHT | SF_PAD_DECIDE | SF_PAD_CANCEL | SF_PAD_ITEM | SF_PAD_DEFAULT)
#define BUTTON_TEX FILE_FONTDATA_EX             /* the pictures of the buttons (FONT_EX_FILE in message_load.c) */

typedef struct { int hr3ldk; int ret; } LastVisitPlace;

char *tmp_save_filename = "host0:sh4dv000.sav";         /* the PS2's name; nothing uses it */

/* the world Henry last came back from (HR3LDK_STAT_...), and what the list of saved games calls it: MES_PLACE + ret */
LastVisitPlace lvp_list[19] = {
    { HR3LDK_STAT_NONE, 0 }, { HR3LDK_STAT_SUBWAY, 1 }, { HR3LDK_STAT_SUBWAY_LATER, 8 }, { HR3LDK_STAT_FOREST, 2 },
    { HR3LDK_STAT_FOREST_LATER, 10 }, { HR3LDK_STAT_WATER, 3 }, { HR3LDK_STAT_WATER_LATER, 12 }, { HR3LDK_STAT_BUILDING, 4 },
    { HR3LDK_STAT_BUILDING_LATER, 14 }, { HR3LDK_STAT_HOSPITAL, 6 }, { HR3LDK_STAT_HOME, 5 }, { HR3LDK_STAT_OLD_3LDK, 16 },
    { HR3LDK_STAT_PAST_HOME, 17 }, { HR3LDK_STAT_UNDER_HOSPITAL, 7 }, { HR3LDK_STAT_UNDER_SUBWAY, 9 }, { HR3LDK_STAT_UNDER_FOREST, 11 },
    { HR3LDK_STAT_UNDER_WATER, 13 }, { HR3LDK_STAT_UNDER_BUILDING, 15 }, { -1, 0 },
};

/* What the jobs of the PS2's memory card are called, in Shift-JIS: get data, format, unformat, save, load, big file, delete, end. Not used. */
char *mcstrs[9] = {
    "\203f\201[\203^\217\356\225\361\216\346\223\276", "\203t\203H\201[\203}\203b\203g", "\203A\203\223\203t\203H\201[\203}\203b\203g",
    "\203f\201[\203^\203Z\201[\203u", "\203f\201[\203^\203\215\201[\203h", "\221\345\203t\203@\203C\203\213", "\215\355\217\234", "\217I\227\271", 0,
};

static int check_needed = 1;

/* ORDER: do not rename or move these variables, it would change where they lie in memory (docs/evidence.md) */
static int save_dress;                      /* 1: Eileen wears the nurse's uniform */
static int ana_x, ana_xo, ana_yo, ana_yr;   /* the left stick, see McAnalogMain */
static int yn_cur;                          /* ANSWER_... */
static int save_timer;
static int save_ending_sc;
static int ana_yc, ana_yt;
static int save_count_old;
static int temp_gm_cur;                     /* the kind of game chosen for the new game, MC_GAME_... */
static int save_continue;
static int save_new_cos;                    /* the costume chosen for Eileen: 0 her own clothes, 1 the nurse's uniform */
static int save_cynthia_ava;
static int save_end;
static int ana_xt, ana_xc;
static int save_ending_no;
static int save_true;                       /* 1: the player may leave the screen without being asked */
static int save_dress_ava;
static int save_mode;                       /* 1: the save screen after the end of the game */
static int file_start[2];                   /* the first of the ten games on the screen */
static int save_1weapon;
static int stat_disp;                       /* 1: details of the chosen game are shown below the list */
static int save_hi_score;
static int ana_y;
static int mc_mode;                         /* MC_SAVE or MC_LOAD */
static int save_new_level;                  /* the level chosen for the new game, less 1: 0 is GAME_LEVEL_EASY */
static int save_draw;                       /* 0: McSaveDraw draws nothing. Else the list it shows, plus 1; always 1 here, but the PS2 has two lists */
static int save_count;
static int save_ending;                     /* the endings seen, ENDING_... */
static int temp_game_mode;                  /* how many of the two special kinds of game can be chosen */
static int last_selected;
static int save_game_mode;
static int fade_depth;
static int file_cursor[2];
static int save_step;
static int ana_xr;
static int save_now;                        /* SAVE_NOW_...: the chosen line of the list says so */
static int draw_cursor;
static int unused_13d1a1c_ck, unused_13d1a58_bi, unused_13d1a70, unused_13d1aa8_b;      /* fill gaps in memory (13d1a1c ...: the PC's places) */
static void unused_save_main(void) { unused_13d1a1c_ck = unused_13d1a58_bi = unused_13d1a70 = unused_13d1aa8_b = 0; }     /* keeps the compiler from dropping them */

/* a brightness that goes up and down, for whatever is chosen */
#define PULSE(n, m) (u8)((save_timer & (n)) ? ((save_timer & ((n) - 1)) + (n)) * (m) : (2 * (n) - (save_timer & ((n) - 1))) * (m))

/* ---------------------------------------------------------------- what is kept from one game to the next */

// XBOX 0x0016b520 PC 0x0056f4e0
void McSetNewGameMode(void) { save_game_mode = temp_gm_cur; }
// XBOX 0x0016b530 PC 0x0056f4f0
int McGetGameMode(void) { return save_game_mode; }
void McSetGameMode(int mode) { save_game_mode = mode; }
// XBOX 0x0016b540 PC 0x0056f500
int McGetClear1Weapon(void) { return save_1weapon; }
void McSetClear1Weapon(int wep) { save_1weapon = wep; }
// XBOX 0x0016b550 PC 0x0056f510
int McGetNewLevel(void) { return save_new_level + 1; }
// XBOX 0x0016b560 PC 0x0056f520
void McSetContinueExist(int n) { save_continue = n; }
// XBOX 0x0016b570 PC 0x0056f530
int McIsContinueExist(void) { return save_continue != 0; }

/* Is the chosen game a finished one? Its line in the list reads "A Brand-new Fear", and loading it starts a new game. */
// XBOX 0x0016b580 PC 0x0056f540
int McIsNewHorror(void)
{
    CommonSaveData *cptr = GetCommonSaveDataAddress(0);
    return cptr->list[last_selected].last == LAST_VISIT_CLEARED;
}

static int McIsNewHorrorAndDressAvailable(void)
{
    CommonSaveData *cptr = GetCommonSaveDataAddress(0);
    return cptr->list[last_selected].dress_ava;
}

// XBOX 0x0016b5b0 PC 0x0056f570
int McGetEileenDress(void) { return save_dress; }
// XBOX 0x0016b5c0 PC 0x0056f580
void McSetEileenDress(int flag) { save_dress = flag; }
// XBOX 0x0016b5d0 PC 0x0056f590
int McGetEileenDressAvailable(void) { return save_dress_ava; }
// XBOX 0x0016b5e0 PC 0x0056f5a0
void McSetEileenDressAvailable(int flag) { save_dress_ava = flag; }

/* The costume is chosen for Eileen; Cynthia changes with her if her own costume has been unlocked. */
// XBOX 0x0016ee70 PC 0x00570f10
int McGetCynthiaDress(void)
{
    if (McGetEileenDress() && McGetCynthiaDressAvailable()) return 1;
    return 0;
}

// XBOX 0x0016b5f0 PC 0x0056f5b0
int McGetCynthiaDressAvailable(void) { return save_cynthia_ava; }
// XBOX 0x0016b600 PC 0x0056f5c0
void McSetCynthiaDressAvailable(int flag) { save_cynthia_ava = flag; }
// XBOX 0x0016b610 PC 0x0056f5d0
int McGetSaveNum(void) { return save_count; }
// XBOX 0x0016b620 PC 0x0056f5e0
void McSetSaveNum(int n) { save_count = n; }

// XBOX 0x0016b630 PC 0x0056f5f0
static void McIncSaveNum(void)
{
    save_count_old = save_count;
    save_count++;
    if (save_count > 99) save_count = 99;
}

void McBackSaveNum(void) { save_count = save_count_old; }

// XBOX 0x0016b650 PC 0x0056f610
void McNewGame(void)
{
    if (!gamew.load_stage_start) {
        McSetSaveNum(0);
        save_ending = 0;
        save_dress = 0;
        save_dress_ava = 0;
        save_cynthia_ava = 0;
        save_hi_score = 0;
        save_game_mode = MC_GAME_NORMAL;
        save_1weapon = 0;
    }
}

// XBOX 0x0016b690 PC 0x0056f650
int McGetEndingInfo(void) { return save_ending; }
// XBOX 0x0016b6a0 PC 0x0056f660
void McSetEndingInfo(int flag) { save_ending = flag; }
// XBOX 0x0016b6b0 PC 0x0056f670
int McGetEndNo(void) { return save_ending_no; }
// XBOX 0x0016b6c0 PC 0x0056f680
int McGetEndSc(void) { return save_ending_sc; }

/* Adds the ending just seen and its score, and notes that a game with one weapon was won on "Hard". */
// XBOX 0x0016b6d0 PC 0x0056f690
static void McAddEndingInfo(void)
{
    int ret;
    int score;

    ret = 1 << EventEpilogueID();
    save_ending |= ret;
    save_ending_no = ret;
    score = miscResult_calc();
    if (score > save_hi_score) save_hi_score = score;
    if (save_game_mode == MC_GAME_ONE_WEAPON && GameGetGameLevel() == GAME_LEVEL_HARD) save_1weapon = 1;
    if (result_check_complete()) score = SCORE_COMPLETE;
    save_ending_sc = score;
}

// XBOX 0x0016b740 PC 0x0056f700
int McGetHiScore(void) { return save_hi_score; }
// XBOX 0x0016b750 PC 0x0056f710
void McSetHiScore(int score) { save_hi_score = score; }

// XBOX 0x0016b760 PC 0x0056f720
void McGetCursor(int port, int *cursor, int *start)
{
    *cursor = file_cursor[port];
    *start = file_start[port];
}

// XBOX 0x0016b780 PC 0x0056f740
void McSetCursor(int port, int cursor, int start)
{
    file_cursor[port] = cursor;
    file_start[port] = start;
}

// XBOX 0x0016b7a0 PC 0x0056f760
int McGetLastVisitPlace(void)
{
    int n;
    LastVisitPlace *lptr;

    if (save_mode) return LAST_VISIT_CLEARED;
    n = EventMiscReturnTo3ldkStatus();
    lptr = lvp_list;
    while (1) {
        if (lptr->hr3ldk == n) return lptr->ret;
        if (lptr->hr3ldk == -1) return lptr->ret;
        lptr++;
    }
}

/* the text's opacity, less whatever the screen is faded by */
static void McSetAlpha(int depth)
{
    depth -= fade_depth;
    if (depth < 0) depth = 0;
    sfMessageSetAlpha(depth);
}

/* ---------------------------------------------------------------- the left stick as arrow keys
   For left and right, and in the same way with y for up and down:
   ana_x   where the stick is: -1, 0 or 1
   ana_xo  where it was in the last frame
   ana_xt  like ana_x, but only in the frame in which it moves
   ana_xr  like ana_xt, and again while the stick is held: after half a second, then in every third frame
   ana_xc  counts the frames for that */

// XBOX 0x0016b7e0 PC 0x0056f7a0
static void McAnalogInit(void)
{
    ana_x = 0;
    ana_y = 0;
    ana_xt = 0;
    ana_yt = 0;
    ana_xo = 0;
    ana_yo = 0;
    ana_xr = 0;
    ana_yr = 0;
    ana_xc = 0;
    ana_yc = 0;
}

// XBOX 0x0016b820 PC 0x0056f7e0
static void McAnalogMain(void)
{
    float lx;
    float ly;

    ana_xo = ana_x;
    ana_yo = ana_y;
    lx = sfPadGetAnalogLX(0);
    ly = sfPadGetAnalogLY(0);
    ana_x = 0;
    if (lx >= 0.7f) ana_x = 1;
    if (lx <= -0.7f) ana_x = -1;
    ana_y = 0;
    if (ly >= 0.7f) ana_y = 1;
    if (ly <= -0.7f) ana_y = -1;
    ana_xt = 0;
    if (ana_xo != ana_x) ana_xt = ana_x;
    ana_yt = 0;
    if (ana_yo != ana_y) ana_yt = ana_y;
    ana_xr = 0;
    if (ana_x) {
        if (ana_xt) {
            ana_xr = ana_x;
            ana_xc = 16;
        } else if (ana_xc) {
            ana_xc--;
        } else {
            ana_xr = ana_x;
            ana_xc = 2;
        }
    }
    ana_yr = 0;
    if (ana_y) {
        if (ana_yt) {
            ana_yr = ana_y;
            ana_yc = 16;
        } else if (ana_yc) {
            ana_yc--;
        } else {
            ana_yr = ana_y;
            ana_yc = 2;
        }
    }
}

/* ---------------------------------------------------------------- is there room? */

/* May a game be saved as file_no? Returns SAVE_PLACE_...: a game would be overwritten, the place is free and there is room, or there is not:
   then *blocks is how many blocks are missing on the drive and *need_blocks how many the game needs (6 for a first save: 2 for the system data and 4
   for a saved game, as the code counts them). */
// XBOX 0x0016b990 PC 0x0056f940
static int FreeCheck(int file_no, int *blocks, int *need_blocks)
{
    int made, used;
    unsigned int need;
    int a, b;
    unsigned int free;

    if (xbSaveExists()) {
        made = saveSystemDataExists();
        used = saveIsUsed(file_no);
        if (used && made) return SAVE_PLACE_USED;
        else if (made) need = 2;
        else if (used) need = 4;
        else need = 6;
    } else {
        need = 6;
    }
    xbSaveGetBlocks(SAVE_DRIVE, &a, &b, &free);
    if (free >= need) return SAVE_PLACE_FREE;
    *blocks = need - free;
    *need_blocks = need;
    return SAVE_PLACE_NO_ROOM;
}

/* Returns two bits: SAVE_FOUND_GAME if a game is saved, SAVE_FOUND_SYSTEM if there is a file with the system data.
   *blocks: how many blocks are missing on the drive for what is not there yet, and then *need_blocks: how many that needs. */
// XBOX 0x0016ba20 PC 0x0056f9d0
static int CheckMemoryCardExist(int *blocks, int *need_blocks)
{
    int made = saveSystemDataExists();
    int used = saveIsAnyUsed();
    int cnt;
    unsigned int need;
    int a, b;
    unsigned int free;

    xbSaveGetBlocks(SAVE_DRIVE, &a, &b, &free);
    if (made) {
        if (used) {
            *blocks = 0;
            return SAVE_FOUND_GAME | SAVE_FOUND_SYSTEM;
        }
        need = 2;
        cnt = SAVE_FOUND_SYSTEM;
    } else if (used) {
        need = 4;
        cnt = SAVE_FOUND_GAME;
    } else {
        need = 6;
        cnt = 0;
    }
    if (free < need) {
        *blocks = need - free;
        *need_blocks = need;
    } else {
        *blocks = 0;
    }
    return cnt;
}

static void InitFileCursor(void)
{
    file_cursor[0] = 0;
    file_start[0] = 0;
    file_cursor[1] = 0;
    file_start[1] = 0;
}

/* ---------------------------------------------------------------- the list of games */

static int FileSelectSub_s(int port) { return file_cursor[port]; }
static int get_y30(int n);
static int get_y24_l(int n);
static int get_y24(int n);

/* Moves the cursor in the list and returns the chosen game, 0 to 29. The list scrolls so that the cursor stays among the ten games shown;
   left and right turn a whole page. fn is not looked at on the Xbox. */
// XBOX 0x0016baa0 PC 0x00570f30
static int FileSelectSub(int port, int fn)
{
    static int *file_cur;
    static int *file_1st;
    int old_cur;

    GetCommonSaveDataAddress(port);
    file_cur = &file_cursor[port];
    file_1st = &file_start[port];
    old_cur = *file_cur;
    if ((sfPadGetRepeat(0) & SF_PAD_DOWN) || ana_yr == 1) {
        if (++*file_cur == SAVE_LIST_NUM) *file_cur = SAVE_LIST_NUM - 1;
        if (*file_cur == (*file_1st + 10) % SAVE_LIST_NUM) ++*file_1st;
    }
    if ((sfPadGetRepeat(0) & SF_PAD_UP) || ana_yr == -1) {
        if (--*file_cur < 0) *file_cur = 0;
        if (*file_cur == (*file_1st + 29) % SAVE_LIST_NUM) --*file_1st;
    }
    if ((sfPadGetRepeat(0) & SF_PAD_RIGHT) || ana_xr == 1) {
        *file_cur += 10;
        if (*file_cur >= SAVE_LIST_NUM) *file_cur = SAVE_LIST_NUM - 1;
        *file_1st += 10;
        if (*file_1st >= SAVE_LIST_NUM - 10) *file_1st = SAVE_LIST_NUM - 10;
    }
    if ((sfPadGetRepeat(0) & SF_PAD_LEFT) || ana_xr == -1) {
        *file_cur -= 10;
        if (*file_cur < 0) *file_cur = 0;
        *file_1st -= 10;
        if (*file_1st < 0) *file_1st = 0;
    }
    if (old_cur != *file_cur) sfSeSysCallEx(SE_SELECT);
    return *file_cur;
}

/* the y of line n: of a question in large letters (not used), of the text below the list, and in the list itself */
static int get_y30(int n) { return n * 15 + 75; }
static int get_y24_l(int n) { return n * 12 + 316; }          /* two pixels lower than on the PC */
static int get_y24(int n) { return (n + 4) * 24 - 29; }

/* The bar behind "Yes" (cur ANSWER_YES) or "No". BAR_LARGE is not used. */
// XBOX 0x0016bc00 PC 0x0056fa50
static void McDrawYN(int cur, int mode)
{
    int x, y, w, h;
    u8 c = PULSE(32, 2);
    u32 col = (0x80 << 24) | (c << 16);     /* a pulsing blue, as on the PS2; the PC has c << 24 here, which is black */
    u64 alpha, prim;

    if (mode == BAR_LARGE) {
        alpha = ALPHA_MIX;
        prim = PRIM_SPRITE;
        w = 100;
        h = 30;
        y = get_y30(20);
    } else {
        alpha = ALPHA_ADD;
        prim = PRIM_SPRITE | PRIM_BLEND;
        w = 80;
        h = 24;
        y = get_y24_l(6);
    }
    if (cur == ANSWER_YES) x = 256 - w;
    else x = 256;
    pcPrimClear();
    pcPrimRect(x, y, x + w, y + h, 1.0f, 1.0f, 1.0f, 1.0f, col, col);
    pcPrimDraw(alpha, prim, TEST_ALL_NO_ATE, 0, 0, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
}

static __inline void pcVertexSet(pcVertex *v, float x, float y, float z, u32 col)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->col = col;
}

/* An arrow on one side (fn: SIDE_...) of the level: there is another kind of game there. color: the kind chosen now, MC_GAME_... */
// XBOX 0x0016bd20 PC 0x0056fb80
static void McDraw3LRT(int color, int fn)
{
    pcVertex v[3];
    u32 col;
    int x0, x1;
    int y = get_y24_l(3);

    if (color == MC_GAME_NORMAL) col = 0x80600000;
    else if (color == MC_GAME_ONE_WEAPON) col = 0x80000060;
    else col = 0x80006000;
    if (fn == SIDE_LEFT) x0 = 176;
    else x0 = 316;
    x1 = x0 + 20;
    pcPrimClear();
    if (fn == SIDE_LEFT) {
        pcVertexSet(&v[0], x1, y, 1.0f, col);
        pcVertexSet(&v[1], x0, y + 12, 1.0f, col);
        pcVertexSet(&v[2], x1, y + 24, 1.0f, col);
    } else {
        pcVertexSet(&v[0], x0, y, 1.0f, col);
        pcVertexSet(&v[1], x1, y + 12, 1.0f, col);
        pcVertexSet(&v[2], x0, y + 24, 1.0f, col);
    }
    pcPrimTriangle(&v[0], &v[1], &v[2]);
    pcPrimDraw(ALPHA_ADD, PRIM_TRIANGLE | PRIM_BLEND, TEST_ALL_NO_ATE, 0, 0, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
}

/* The kinds of game stand in a row: all weapons, normal, one weapon. An arrow for each side on which one can be chosen. */
// XBOX 0x0016be30 PC 0x0056fc70
static void McDraw3T(int color)
{
    if (temp_game_mode) {
        if (temp_gm_cur == MC_GAME_NORMAL) McDraw3LRT(color, SIDE_RIGHT);
        else if (temp_gm_cur == MC_GAME_ALL_WEAPONS) McDraw3LRT(color, SIDE_RIGHT);
        if (temp_gm_cur == MC_GAME_ONE_WEAPON) McDraw3LRT(color, SIDE_LEFT);
        else if (temp_gm_cur == MC_GAME_NORMAL && temp_game_mode == 2) McDraw3LRT(color, SIDE_LEFT);
    }
}

/* The bar behind one of the three lines below the list. color: the kind of game; blue, red or green. */
// XBOX 0x0016be90 PC 0x0056fcc0
static void McDraw3(int cur, int color)
{
    int y;
    u8 c = PULSE(32, 2);
    u32 col;

    if (color == MC_GAME_NORMAL) col = 0x80000000 | (c << 16);
    else if (color == MC_GAME_ONE_WEAPON) col = 0x80000000 | (u8)(c - 32);
    else col = 0x80000000 | ((u8)(c - 32) << 8);
    y = get_y24_l(cur * 2 + 1);
    pcPrimClear();
    pcPrimRect(216.0f, y, 296.0f, y + 24, 1.0f, 1.0f, 1.0f, 1.0f, col, col);
    pcPrimDraw(ALPHA_ADD, PRIM_SPRITE | PRIM_BLEND, TEST_ALL_PASS, 0, 0, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
}

/* The bar behind the chosen game; it pulses only while the list is in use. */
// XBOX 0x0016bf60 PC 0x0056fda0
static void McDrawCursor(void)
{
    int y;
    u8 c = PULSE(32, 2);
    u32 col;

    if (!stat_disp) c = 0x60;
    col = 0x80000000 | (c << 8) | c;
    y = get_y24(draw_cursor) + 2;
    pcPrimClear();
    pcPrimRect(32.0f, y, 480.0f, y + 22, 1.0f, 1.0f, 1.0f, 1.0f, col, col);
    pcPrimDraw(ALPHA_ADD, PRIM_SPRITE | PRIM_BLEND, TEST_ALL_PASS, 0, 0, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
}

/* the time played in minutes, 99:59 at most */
static int get_min(unsigned int played)
{
    int min;
    float f = GameGetPlayTimeSecByFrame(played);
    min = f * (1.0f / 60.0f);
    if (min > 5999) min = 5999;
    return min;
}

/* The color for the name of an ending. In a finished game the ending seen last gets a color for its score, and the others are dim. */
// XBOX 0x0016c020 PC 0x0056fe70
static void add_change_color(CommonSaveData *ptr, int cur, char flag)
{
    int sc;

    sfMessageSetColor(SF_MES_COLOR_WHITE);
    McSetAlpha(0x80);
    if (ptr->list[cur].last == LAST_VISIT_CLEARED) {
        if (ptr->list[cur].end_no & flag) {
            sc = ptr->list[cur].end_sc;
            if (sc == SCORE_COMPLETE) sfMessageSetColor(SF_MES_COLOR_BLUE);
            else if (sc >= 100) sfMessageSetColor(SF_MES_COLOR_YELLOW);
            else if (sc >= 90) sfMessageSetColor(SF_MES_COLOR_RED);
            else if (sc <= 10) sfMessageSetColor(SF_MES_COLOR_GRAY);
            else sfMessageSetColor(SF_MES_COLOR_WHITE);
        } else {
            McSetAlpha(0x32);
        }
    }
}

/* The list of saved games, and below it the details of the chosen one. disp: MC_SAVE, MC_LOAD, or 0 for nothing. "\h" in a text switches to
   narrow digits. The second parameter is not used. */
// XBOX 0x0016c0d0 PC 0x0056ff20
static void print_load_stat_s(int port, int unused, int cur, int disp)
{
    char str[256];
    int min;
    int i;
    int j;
    int file_1st;
    int alpha;
    int exist;
    int x;
    int save;
    sgTexData *tex;
    u32 clut;
    CommonSaveData *ptr;

    if (!disp) return;
    ptr = GetCommonSaveDataAddress(port);
    file_1st = file_start[port];

    for (i = 0; i < 10; i++) {
        j = (i + file_1st) % SAVE_LIST_NUM;
        if (j == cur) draw_cursor = i;

        /* dim: an empty place when loading, a game of another version, and during a question or a job all but the chosen one */
        alpha = 0x80;
        exist = ptr->list[j].ver.xx != 0;
        if (mc_mode == MC_LOAD && !exist) alpha -= 0x30;
        if (exist) {
            if (ptr->list[j].ver.xx != SAVE_LIST_USED) alpha -= 0x40;
            else if (ptr->list[j].ver.yy != 1) alpha -= 0x20;
        }
        if (!stat_disp && j != cur) alpha -= 0x30;
        if (alpha < 0) alpha = 0;
        McSetAlpha(alpha);
        if (exist && ptr->list[j].ending) {
            if (ptr->list[j].ending & ENDING_UFO) sfMessageSetColor(SF_MES_COLOR_GREEN);
            else if (ptr->list[j].game_mode == MC_GAME_ONE_WEAPON) sfMessageSetColor(SF_MES_COLOR_MAGENTA);
            else if (ptr->list[j].game_mode == MC_GAME_ALL_WEAPONS) sfMessageSetColor(SF_MES_COLOR_GREEN);
            else sfMessageSetColor(SF_MES_COLOR_YELLOW);
        }

        /* number, name of the place, time played as hours and minutes */
        sprintf(str, "\\h%02d.", j + 1);
        sfMessagePrint(dicSetStr(str), 36, get_y24(i) + 2);
        /* This branch never runs, because sfPadGet answers only for controller 0 (sf_pad2.c). While START is held on the second controller it would
           show the names of the 19 places in the lines, most likely a help from the making of the game. MATCH: the goto. The bytes show that this
           branch joins the last one behind its first call; with the time printed in both, or behind a flag, they differ. */
        if (sfPadGet(1) & SF_PAD_START) {
            MessagePut(MES_PACK_COMMON, j % 19 + MES_PLACE, 66, get_y24(i));
            goto print_time;
        } else if (exist) {
            if (save_now == SAVE_NOW_SAVING && j == cur) {
                MessagePut(MES_PACK_COMMON, MES_NOW_SAVING, 66, get_y24(i) + 2);
            } else if (save_now == SAVE_NOW_DELETING && j == cur) {
                MessagePut(MES_PACK_COMMON, MES_DELETING, 66, get_y24(i) + 2);
            } else if (ptr->list[j].ver.xx != SAVE_LIST_USED) {
                MessagePut(MES_PACK_COMMON, MES_DAMAGED, 66, get_y24(i) + 2);
            } else {
                MessagePut(MES_PACK_COMMON, ptr->list[j].last + MES_PLACE, 66, get_y24(i) + 2);
            print_time:
                strcpy(str, "\\h00:00");
                min = get_min(ptr->list[j].played);
                str[6] += min % 10;
                min /= 10;
                str[5] += min % 6;
                min /= 6;
                str[3] += min % 10;
                min /= 10;
                str[2] += min;
                sfMessagePrint(dicSetStr(str), 430, get_y24(i) + 2);
            }
        } else if (mc_mode == MC_LOAD) {
            if (save_now == SAVE_NOW_DELETING && j == cur) MessagePut(MES_PACK_COMMON, MES_DELETING, 66, get_y24(i) + 2);
            else MessagePut(MES_PACK_COMMON, MES_NO_DATA, 66, get_y24(i) + 2);
        } else {
            if (save_now == SAVE_NOW_DELETING && j == cur) MessagePut(MES_PACK_COMMON, MES_DELETING, 66, get_y24(i) + 2);
            else MessagePut(MES_PACK_COMMON, MES_SAVE_POSSIBLE, 66, get_y24(i) + 2);
        }
        sfMessageSetColor(SF_MES_COLOR_WHITE);
        McSetAlpha(0x80);
    }

    /* the details: how often it was saved, the level, and the endings seen */
    if (stat_disp && ptr->list[cur].ver.xx == SAVE_LIST_USED) {
        save = ptr->list[cur].save;
        x = 424;
        if (save < 10) x += 16;
        MessagePutAlign(MES_PACK_COMMON, MES_NUMBER_OF_SAVES, x, get_y24_l(0) + 2, SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_TOP);
        if (save < 10) {
            strcpy(str, ":0");
            str[1] += save;
            sfMessagePrint(dicSetStr(str), x, get_y24_l(0) + 2);
        } else {
            strcpy(str, ":00");
            str[1] += save / 10;
            str[2] += save % 10;
            sfMessagePrint(dicSetStr(str), x, get_y24_l(0) + 2);
        }
        x = 32;
        MessagePut(MES_PACK_COMMON, MES_LEVEL_TITLE, x, get_y24_l(0) + 2);
        x += sfMessageGetMaxWidth();
        sfMessagePrint(dicSetStr(":"), x, get_y24_l(0) + 2);
        x += sfMessageGetMaxWidth();
        MessagePut(MES_PACK_COMMON, ptr->list[cur].level + MES_LEVEL, x, get_y24_l(0) + 2);
        if (disp == MC_SAVE) {              /* the button that deletes a game */
            float x = 370 * 1.25f, y = get_y24_l(6) * 1.0714285f - 5.0f;

            tex = sf2dGetTex(BUTTON_TEX, 0);
            clut = sf2dGetCBP(BUTTON_TEX, 0);
            pcTexSet(tex, 0);
            pcTexSetClut(clut, 0, 0);
            pcPrimClear();
            pcPrimRect(x, y, x + 32.0f, y + 32.0f, 96.0f, 32.0f, 128.0f, 64.0f, 0x80808080, 0x80808080);
            pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 1, tex, -1.0f, -1.0f, NULL, 0.0f, 1, PC_SPACE_640);
            MessagePutAlign(MES_PACK_COMMON, MES_DELETE, 437, get_y24_l(6), SF_MES_ALIGN_MAXRIGHT, SF_MES_ALIGN_TOP);
        }
        if (ptr->list[cur].ending) {
            x = 32;
            MessagePut(MES_PACK_COMMON, MES_ENDINGS_TITLE, x, get_y24_l(2));
            x += sfMessageGetMaxWidth();
            sfMessagePrint(dicSetStr(":"), x, get_y24_l(2));
            add_change_color(ptr, cur, ENDING_ESCAPE);
            if (ptr->list[cur].ending & ENDING_ESCAPE) MessagePutAlign(MES_PACK_COMMON, MES_ENDING_ESCAPE, 126, get_y24_l(4), SF_MES_ALIGN_CENTER,
                                                                       SF_MES_ALIGN_TOP);
            add_change_color(ptr, cur, ENDING_MOTHER);
            if (ptr->list[cur].ending & ENDING_MOTHER) MessagePutAlign(MES_PACK_COMMON, MES_ENDING_MOTHER, 126, get_y24_l(6), SF_MES_ALIGN_CENTER,
                                                                       SF_MES_ALIGN_TOP);
            add_change_color(ptr, cur, ENDING_EILEEN);
            if (ptr->list[cur].ending & ENDING_EILEEN) MessagePutAlign(MES_PACK_COMMON, MES_ENDING_EILEEN, 274, get_y24_l(4), SF_MES_ALIGN_CENTER,
                                                                       SF_MES_ALIGN_TOP);
            add_change_color(ptr, cur, ENDING_SACRAMENTS);
            if (ptr->list[cur].ending & ENDING_SACRAMENTS) MessagePutAlign(MES_PACK_COMMON, MES_ENDING_SACRAMENTS, 274, get_y24_l(6),
                                                                           SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            McSetAlpha(0x80);
        }
    }
}

/* The screen's heading, and with lower the list. Unlike the PC version the Xbox has this as a function by itself and puts up the heading. */
// XBOX 0x0016c6f0
static void print_load_stat2(int port, int cur, int fn, int lower)
{
    mc_mode = fn;
    McSetAlpha(0x80);
    MessagePutAlign(MES_PACK_COMMON, MES_HARD_DISK, 256, 32, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
    if (lower) print_load_stat_s(port, 1, cur, fn);
}

// XBOX 0x0016c750 PC 0x00570490
static void McDrawTexSub(int x, int y, int w, int h, int u, int v, int page)
{
    void *tdata_addr = sfFileArcGetAddress(page);
    sgTexData *tex = sgTexArcGetTexture(tdata_addr, 0);
    unsigned int cbp = (unsigned int)sgTexArcGetClut(tdata_addr, 0);

    pcTexSet(tex, 0);
    pcTexSetClut(cbp, 0, 0);
    pcPrimClear();
    pcPrimRect(x, y, x + w / 2 * 2, y + h / 2 * 2, u, v, (float)u + w, (float)v + h, 0x80808080, 0x80808080);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX, TEST_ALL_NO_ATE, 1, tex, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
}

static void McDrawBg(void) { McDrawTexSub(0, 0, 512, 448, 0, 0, SAVE_BG_FILE); }

/* ---------------------------------------------------------------- the save screen */

/* The answer to a question: "Yes" goes to the next step, "No" back to the list. The cancel button first moves to "No", then answers. */
// XBOX 0x0016c860 PC 0x00570590
static void yn_sub(sfObj *obj)
{
    if ((sfPadGetTrigger(0) & SF_PAD_LEFT) || ana_xt == -1) {
        if (yn_cur != ANSWER_YES) sfSeSysCallEx(SE_SELECT);
        yn_cur = ANSWER_YES;
    }
    if ((sfPadGetTrigger(0) & SF_PAD_RIGHT) || ana_xt == 1) {
        if (yn_cur == ANSWER_YES) sfSeSysCallEx(SE_SELECT);
        yn_cur = ANSWER_NO;
    }
    if (GamePadChkTrg(0, KEY_CANCEL)) {
        if (yn_cur == ANSWER_YES) {
            sfSeSysCallEx(SE_SELECT);
            yn_cur = ANSWER_NO;
        } else {
            sfSeSysCallEx(SE_CANCEL);
            obj->step = SAVE_STEP_LIST;
        }
    } else if (GamePadChkTrg(0, KEY_ACTION)) {
        if (yn_cur == ANSWER_YES) {
            sfSeSysCallEx(SE_DECISION);
            obj->step++;
        } else {
            sfSeSysCallEx(SE_CANCEL);
            obj->step = SAVE_STEP_LIST;
        }
    }
}

/* One frame of the save screen; the steps are SAVE_STEP_... McSaveDraw draws the screen; only the messages are put up here. */
// XBOX 0x0016c950 PC 0x00571130
static void McSaveMain(sfObj *obj)
{
    static int selected;
    static int lack_num;                    /* blocks that are missing */
    static int space;                       /* blocks the game needs */
    static int mc_res;                      /* result of the last job; below 0 it failed */
    char str[50];
    float time;
    int ret;
    int x, y;
    CommonSaveData *cptr;

    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    McAnalogMain();
    save_timer++;
    save_now = 0;

    switch (obj->step) {
    case SAVE_STEP_BEGIN:
        obj->step++;
        break;
    case SAVE_STEP_BEGIN + 1:
        obj->step++;
        break;
    case SAVE_STEP_READ:
        sfMcCheckCommon(0, MC_JOB_START);
        obj->step++;
        break;
    case SAVE_STEP_READ + 1:
        if (sfMcCheckCommon(0, MC_JOB_GO_ON) != MC_JOB_BUSY) obj->step++;
        break;
    case SAVE_STEP_READ + 2:
        obj->step++;
        break;
    case SAVE_STEP_READ + 3:
        obj->step++;
        break;
    case SAVE_STEP_SHOW:
        save_draw = 1;
        obj->step++;
        break;

    case SAVE_STEP_LIST:
        selected = FileSelectSub(0, MC_SAVE);
        if (GamePadChkTrg(0, KEY_ACTION)) {
            switch (FreeCheck(selected, &lack_num, &space)) {
            case SAVE_PLACE_NO_ROOM:
                sfSeSysCallEx(SE_DECISION);
                yn_cur = ANSWER_NO;
                obj->step = SAVE_STEP_NO_ROOM;
                break;
            case SAVE_PLACE_FREE:
                sfSeSysCallEx(SE_DECISION);
                obj->step = SAVE_STEP_CREATE;
                break;
            case SAVE_PLACE_USED:
                sfSeSysCallEx(SE_DECISION);
                yn_cur = ANSWER_NO;
                obj->step = SAVE_STEP_OVERWRITE;
                break;
            }
        } else if (sfPadGetTrigger(0) & SF_PAD_BACK) {
            if (saveIsUsed(selected)) {
                cptr = GetCommonSaveDataAddress(0);
                if (cptr->list[selected].ver.xx) {
                    yn_cur = ANSWER_NO;
                    sfSeSysCallEx(SE_DECISION);
                    obj->step = SAVE_STEP_DELETE;
                } else {
                    sfSeSysCallEx(SE_REFUSED);
                }
            }
        } else if (GamePadChkTrg(0, KEY_CANCEL)) {
            sfSeSysCallEx(SE_CANCEL);
            if (!save_true) {
                yn_cur = ANSWER_NO;
                obj->step = SAVE_STEP_ASK_LEAVE;
            } else {
                obj->step++;
            }
        }
        break;

    case SAVE_STEP_QUIT:
        GameObjDestruct(obj);
        FreeCodedSaveData();
        if (save_mode) McSetContinueExist(0);
        save_end = 1;
        break;
    case SAVE_STEP_QUIT + 1:
        break;

    case SAVE_STEP_ASK_LEAVE:
        MessagePutAlign(MES_PACK_COMMON, MES_ASK_LEAVE, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        yn_sub(obj);
        break;
    case SAVE_STEP_ASK_LEAVE + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_ASK_LEAVE, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        obj->step = SAVE_STEP_QUIT;
        break;

    case SAVE_STEP_NO_ROOM:                 /* the number of blocks goes into the gap that the text has for it, in each language elsewhere */
        x = 142;
        y = get_y24_l(2);
        switch (miscOptionGetPtr()->language) {
        case LANGUAGE_FRENCH:
            sprintf(str, "\\h%d", lack_num);
            x = 280;
            sfMessageSetSpace(2.0f, 0.0f);
            break;
        case LANGUAGE_GERMAN:
            x = 132;
            sprintf(str, "\\h%d", lack_num);
            sfMessageSetSpace(0.5f, 0.0f);
            break;
        case LANGUAGE_ITALIAN:
            x = 58;
            y = get_y24_l(4);
            sprintf(str, "\\h%d", lack_num);
            sfMessageSetSpace(2.0f, 0.0f);
            break;
        case LANGUAGE_SPANISH:
            x = 62;
            y = get_y24_l(4);
            sprintf(str, "\\h%d", lack_num);
            sfMessageSetSpace(2.0f, 0.0f);
            break;
        case LANGUAGE_KOREAN:
            sprintf(str, "%d", lack_num);
            sfMessageSetSpace(2.0f, 0.0f);
            x = 30;
            break;
        case LANGUAGE_JAPANESE:
            sprintf(str, "%d", lack_num);
            sfMessageSetSpace(2.0f, 0.0f);
            x = 250;
            break;
        case LANGUAGE_ENGLISH:
        default:
            sprintf(str, "\\h%d", lack_num);
            break;
        }
        sfMessagePrint(dicSetStr(str), x, y);
        MessagePutAlign(MES_PACK_COMMON, MES_NO_ROOM, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (sfPadGetTrigger(0) & SF_PAD_CANCEL) {
            sfSeSysCallEx(SE_CANCEL);
            if (!xbSaveMakeRoom(space)) obj->step = SAVE_STEP_LIST;
        } else if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
            sfSeSysCallEx(SE_DECISION);
            obj->step = SAVE_STEP_LIST;
        }
        break;

    case SAVE_STEP_CREATE:
        obj->step++;
        break;
    case SAVE_STEP_CREATE + 1:
        save_now = SAVE_NOW_SAVING;
        McIncSaveNum();
        if (save_mode) {
            McAddEndingInfo();
            EventEpilogueSetCostumeChange();
            EventEpilogueSetCynthiaCostumeChange();
        }
        sfMcSaveCreate(0, MC_JOB_START, selected);
        timerStart();
        obj->step++;
        break;
    case SAVE_STEP_CREATE + 2:
        save_now = SAVE_NOW_SAVING;
        MessagePutAlign(MES_PACK_COMMON, MES_SAVING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        ret = sfMcSaveCreate(0, MC_JOB_GO_ON, selected);
        if (ret != MC_JOB_BUSY) {
            mc_res = ret;
            obj->step = SAVE_STEP_CREATE_HOLD;
        }
        break;
    case SAVE_STEP_CREATE_HOLD:
        save_now = SAVE_NOW_SAVING;
        MessagePutAlign(MES_PACK_COMMON, MES_SAVING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 3.0f) {
            if (mc_res < 0) {
                sfNMcDebugErrorCheck();
                cptr = GetCommonSaveDataAddress(0);
                cptr->list[selected].ver.xx = 0;
                McBackSaveNum();
                obj->step = SAVE_STEP_SAVE_FAILED;
            } else {
                obj->step = SAVE_STEP_SAVED;
            }
        }
        break;

    case SAVE_STEP_OVERWRITE:
        GetCommonSaveDataAddress(0);
        obj->step++;
        break;
    case SAVE_STEP_OVERWRITE + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_ASK_OVERWRITE, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        yn_sub(obj);
        break;
    case SAVE_STEP_OVERWRITE + 2:
        save_now = SAVE_NOW_SAVING;
        McIncSaveNum();
        if (save_mode) {
            McAddEndingInfo();
            EventEpilogueSetCostumeChange();
            EventEpilogueSetCynthiaCostumeChange();
        }
        sfMcSaveOverwrite(0, MC_JOB_START, selected);
        timerStart();
        obj->step++;
        break;
    case SAVE_STEP_OVERWRITE + 3:
        save_now = SAVE_NOW_SAVING;
        MessagePutAlign(MES_PACK_COMMON, MES_SAVING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        ret = sfMcSaveOverwrite(0, MC_JOB_GO_ON, selected);
        if (ret != MC_JOB_BUSY) {
            mc_res = ret;
            obj->step = SAVE_STEP_OVERWRITE_HOLD;
        }
        break;
    case SAVE_STEP_OVERWRITE_HOLD:
        save_now = SAVE_NOW_SAVING;
        MessagePutAlign(MES_PACK_COMMON, MES_SAVING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 3.0f) {
            if (mc_res < 0) {
                sfNMcDebugErrorCheck();
                cptr = GetCommonSaveDataAddress(0);
                cptr->list[selected].ver.xx = 0;
                McBackSaveNum();
                obj->step = SAVE_STEP_SAVE_FAILED;
            } else {
                obj->step = SAVE_STEP_SAVED;
            }
        }
        break;

    case SAVE_STEP_SAVED:
        MessagePutAlign(MES_PACK_COMMON, MES_SAVED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerStart();
        obj->step++;
        break;
    case SAVE_STEP_SAVED + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_SAVED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 1.0f) {
            sfNMcSetOptionFlag(1);
            save_true = 1;
            sfNMcSetFileExist(0);
            obj->step = SAVE_STEP_LIST;
        }
        break;
    case SAVE_STEP_SAVE_FAILED:
        MessagePutAlign(MES_PACK_COMMON, MES_SAVE_FAILED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (sfPadGetTrigger(0) & PAD_ANY) obj->step = SAVE_STEP_LIST;
        break;

    case SAVE_STEP_DELETE:
        MessagePutAlign(MES_PACK_COMMON, MES_ASK_DELETE, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        yn_sub(obj);
        break;
    case SAVE_STEP_DELETE + 1:
        save_now = SAVE_NOW_DELETING;
        sfMcDel(0, MC_JOB_START, selected);
        timerStart();
        obj->step++;
        break;
    case SAVE_STEP_DELETE + 2:
        save_now = SAVE_NOW_DELETING;
        MessagePutAlign(MES_PACK_COMMON, MES_DELETING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        ret = sfMcDel(0, MC_JOB_GO_ON, selected);
        if (ret != MC_JOB_BUSY) {
            mc_res = ret;
            obj->step = SAVE_STEP_DELETE_HOLD;
        }
        break;
    case SAVE_STEP_DELETE_HOLD:
        save_now = SAVE_NOW_DELETING;
        MessagePutAlign(MES_PACK_COMMON, MES_DELETING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 3.0f) {
            if (mc_res < 0) {
                sfNMcDebugErrorCheck();
                obj->step = SAVE_STEP_DELETE_FAILED;
            } else {
                obj->step = SAVE_STEP_DELETED;
            }
        }
        break;
    case SAVE_STEP_DELETED:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerStart();
        obj->step++;
        break;
    case SAVE_STEP_DELETED + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 1.0f) obj->step = SAVE_STEP_LIST;
        break;
    case SAVE_STEP_DELETE_FAILED:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETE_FAILED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (sfPadGetTrigger(0) & PAD_ANY) obj->step = SAVE_STEP_LIST;
        break;
    }

    save_step = obj->step;
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* Opens the save screen during the game. */
// XBOX 0x0016d430 PC 0x00571ac0
void McSaveSet(void)
{
    sfObj *optr = sfObjAllocate();

    sfObjConstruct(optr, McSaveMain);
    AllocateCodedSaveData();
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    sfObjSetThread(optr, GAME_THREAD_ALWAYS);
    save_mode = 0;
    save_true = 1;
    save_end = 0;
}

/* Opens it after the end of the game. The player is asked before he leaves without saving. */
// XBOX 0x0016d480 PC 0x00571b10
void McSaveSetEnding(void)
{
    sfObj *optr = sfObjAllocate();

    sfObjConstruct(optr, McSaveMain);
    AllocateCodedSaveData();
    save_mode = 1;
    save_true = 0;
    save_end = 0;
}

// XBOX 0x0016d4b0 PC 0x00570760
int McGetSaveEnd(void) { return save_end; }

// XBOX 0x0016d4c0 PC 0x00570770
static unsigned int get_disp_col(void)
{
    u8 c = PULSE(16, 4);
    return (c << 8) | 0x80;
}

// XBOX 0x0016d4f0 PC 0x005707a0
static void disp_yn_24(int cur)
{
    unsigned int col = get_disp_col();

    if (cur == ANSWER_YES) sfMessageSetColorDirect(col);
    MessagePutAlign(MES_PACK_COMMON, MES_YES, 216, get_y24_l(6), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    if (cur != ANSWER_YES) sfMessageSetColorDirect(col);
    MessagePutAlign(MES_PACK_COMMON, MES_NO, 296, get_y24_l(6), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    McDrawYN(cur, BAR_SMALL);
}

/* Draws the save screen. depth: how far it is faded out, 0 to FADE_MAX. */
// XBOX 0x0016d580 PC 0x00570830
void McSaveDraw(int depth)
{
    int lower;

    fade_depth = depth;
    if (save_draw && save_step >= SAVE_STEP_LIST) {
        /* lower: the list is shown */
        lower = save_step < MC_STEP_CARD_FIRST || save_step > MC_STEP_CARD_LAST;
        if (save_step == SAVE_STEP_FORMAT_FAILED) lower = 0;
        if (save_step == SAVE_STEP_SAVE_FAILED) lower = 0;
        if (save_step == SAVE_STEP_DELETE_FAILED) lower = 0;
        McSetAlpha(0x80);
        sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
        if (save_step == SAVE_STEP_LIST || save_step == SAVE_STEP_QUIT) stat_disp = 1;
        else stat_disp = 0;
        print_load_stat2(save_draw - 1, file_cursor[save_draw - 1], MC_SAVE, lower);
        if (save_step == SAVE_STEP_QUIT + 1) disp_yn_24(yn_cur);
        if (save_step == SAVE_STEP_ASK_LEAVE) disp_yn_24(yn_cur);
        if (save_step == SAVE_STEP_ASK_LEAVE + 1) disp_yn_24(yn_cur);
        if (save_step == SAVE_STEP_OVERWRITE + 1) disp_yn_24(yn_cur);
        if (save_step == SAVE_STEP_DELETE) disp_yn_24(yn_cur);
        sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
        if (lower) McDrawCursor();
    }
}

/* ---------------------------------------------------------------- the load screen */

/* After a finished game: which special kinds of game can be chosen? "One weapon" after a score of 100, "all weapons" once that was won on "Hard". */
// XBOX 0x0016d6b0 PC 0x00570990
static void McSaveLevelInit(void)
{
    CommonSaveData *cptr = GetCommonSaveDataAddress(0);

    temp_gm_cur = MC_GAME_NORMAL;
    temp_game_mode = 0;
    if (cptr->list[last_selected].hi_score >= 100) {
        temp_game_mode = 1;
        if (cptr->list[last_selected].clear_1wep) temp_game_mode = 2;
    }
}

/* Changes the kind of game with left and right; see McDraw3T for their order. */
// XBOX 0x0016d700 PC 0x005709e0
static void McSaveLevelChangeMode(void)
{
    if (!temp_game_mode) return;

    if ((sfPadGetRepeat(0) & SF_PAD_RIGHT) || ana_xr == 1) {
        if (temp_gm_cur == MC_GAME_NORMAL) {
            sfSeSysCallEx(SE_SELECT);
            temp_gm_cur = MC_GAME_ONE_WEAPON;
        } else if (temp_gm_cur == MC_GAME_ALL_WEAPONS) {
            sfSeSysCallEx(SE_SELECT);
            temp_gm_cur = MC_GAME_NORMAL;
        }
    }
    if ((sfPadGetRepeat(0) & SF_PAD_LEFT) || ana_xr == -1) {
        if (temp_gm_cur == MC_GAME_ONE_WEAPON) {
            sfSeSysCallEx(SE_SELECT);
            temp_gm_cur = MC_GAME_NORMAL;
        } else if (temp_gm_cur == MC_GAME_NORMAL && temp_game_mode == 2) {
            sfSeSysCallEx(SE_SELECT);
            temp_gm_cur = MC_GAME_ALL_WEAPONS;
        }
    }
}

// XBOX 0x0016d7c0 PC 0x00570b50
static void set_temp_color(void)
{
    if (temp_gm_cur == MC_GAME_ONE_WEAPON) sfMessageSetColor(SF_MES_COLOR_MAGENTA);
    if (temp_gm_cur == MC_GAME_ALL_WEAPONS) sfMessageSetColor(SF_MES_COLOR_GREEN);
}

/* One frame of the load screen, drawing included; the steps are LOAD_STEP_... A normal game is loaded and goes on. A finished one starts a new
   game: the player chooses its level and, if they are unlocked, the kind of game and Eileen's costume. */
// XBOX 0x0016d7f0 PC 0x00571b40
void McLoadMain(void)
{
    static int selected;
    static int game_mode_selected;
    static int no_data = 0;                 /* 1: the options could not be read */
    static int load_ret = 0;                /* result of the last job; below 0 it failed */
    int lower;
    int flag;                               /* how many steps to go up at the end */
    int ret;
    float time;
    CommonSaveData *cptr;

    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfStepPush();
    McAnalogMain();
    flag = 0;
    save_timer++;
    save_now = 0;

    switch (sfStepGet()) {
    case LOAD_STEP_PICTURE:
        fade_depth = FADE_MAX;
        if (!sfFileLoad(SAVE_BG_FILE)) {
            AllocateCodedSaveData();
            sfStepUp();
        }
        break;
    case LOAD_STEP_PICTURE + 1:
        sfStepUp();
        break;
    case LOAD_STEP_READ:                    /* as soon as the picture is there */
        if (sfFileWait(1) == 1) {
            sfMcCheckCommon(0, MC_JOB_START);
            sfStepUp();
        }
        break;
    case LOAD_STEP_READ + 1:
        ret = sfMcCheckCommon(0, MC_JOB_GO_ON);
        if (ret != MC_JOB_BUSY) {
            no_data = 0;
            if (ret == MC_JOB_FAILED) {
                sfStepUp();
                no_data = 1;
            } else {
                sfStepUp();
            }
        }
        break;
    case LOAD_STEP_READ + 2:
        sfStepUp();
        break;
    case LOAD_STEP_READ + 3:
        sfStepUp();
        break;
    case LOAD_STEP_CURSOR:
        selected = FileSelectSub_s(0);
        sfStepUp();
        break;

    case LOAD_STEP_LIST:                    /* fades in first */
        fade_depth -= 8;
        if (fade_depth <= 0) {
            fade_depth = 0;
            selected = FileSelectSub(0, MC_LOAD);
            if (GamePadChkTrg(0, KEY_ACTION)) {
                cptr = GetCommonSaveDataAddress(0);
                if (cptr->list[selected].ver.xx == SAVE_LIST_USED) {
                    sfSeSysCallEx(SE_DECISION);
                    sfStepSet(LOAD_STEP_LOAD);
                } else {
                    sfSeSysCallEx(SE_REFUSED);
                }
            } else if (GamePadChkTrg(0, KEY_CANCEL)) {
                sfSeSysCallEx(SE_CANCEL);
                sfStepSet(LOAD_STEP_BACK);
            }
        }
        break;

    case LOAD_STEP_LOAD:
        last_selected = selected;
        game_mode_selected = 0;
        if (McIsNewHorror()) {
            save_new_level = GAME_LEVEL_NORMAL - 1;
            McSetEileenDress(0);
            save_new_cos = 0;
            McSaveLevelInit();
            sfStepSet(LOAD_STEP_LEVEL);
        } else {
            sfStepUp();
        }
        break;
    case LOAD_STEP_LOAD + 1:
        timerStart();
        sfMcLoad(0, MC_JOB_START, selected);
        sfStepUp();
        break;
    case LOAD_STEP_LOAD + 2:
        MessagePutAlign(MES_PACK_COMMON, MES_LOADING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        ret = sfMcLoad(0, MC_JOB_GO_ON, selected);
        if (ret != MC_JOB_BUSY) {
            load_ret = ret;
            sfStepSet(LOAD_STEP_LOAD_HOLD);
        }
        break;
    case LOAD_STEP_LOAD + 3:                /* takes over the options, if that has not been done yet, and three values from the game's entry in the list */
        cptr = GetCommonSaveDataAddress(0);
        if (!sfNMcGetOptionFlag()) {
            miscOptionWorkLoad((MiscOption *)cptr->option);
            miscOptionSettingsToSystem();
            sfNMcSetOptionFlag(1);
        }
        McSetSaveNum(cptr->list[selected].save);
        McSetGameMode(cptr->list[selected].game_mode);
        McSetClear1Weapon(cptr->list[selected].clear_1wep);
        if (game_mode_selected) McSetNewGameMode();
        timerStart();
        sfStepSet(LOAD_STEP_LOADED_HOLD);
        break;

    case LOAD_STEP_LEVEL:
        McSaveLevelChangeMode();
        if ((sfPadGetRepeat(0) & SF_PAD_UP) || ana_yr == -1) {
            sfSeSysCallEx(SE_SELECT);
            save_new_level = (save_new_level + 2) % 3;
        }
        if ((sfPadGetRepeat(0) & SF_PAD_DOWN) || ana_yr == 1) {
            sfSeSysCallEx(SE_SELECT);
            save_new_level = (save_new_level + 1) % 3;
        }

        /* the three levels; the chosen one is bright and pulses */
        if (save_new_level != GAME_LEVEL_EASY - 1) {
            McSetAlpha(0x40);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            if (temp_gm_cur) set_temp_color();
        } else {
            McSetAlpha(0x80);
            sfMessageSetColorDirect(get_disp_col());
        }
        MessagePutAlign(MES_PACK_COMMON, MES_LEVEL + GAME_LEVEL_EASY, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (save_new_level != GAME_LEVEL_NORMAL - 1) {
            McSetAlpha(0x40);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            if (temp_gm_cur) set_temp_color();
        } else {
            McSetAlpha(0x80);
            sfMessageSetColorDirect(get_disp_col());
        }
        MessagePutAlign(MES_PACK_COMMON, MES_LEVEL + GAME_LEVEL_NORMAL, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (save_new_level != GAME_LEVEL_HARD - 1) {
            McSetAlpha(0x40);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            if (temp_gm_cur) set_temp_color();
        } else {
            McSetAlpha(0x80);
            sfMessageSetColorDirect(get_disp_col());
        }
        MessagePutAlign(MES_PACK_COMMON, MES_LEVEL + GAME_LEVEL_HARD, 256, get_y24_l(5), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        McSetAlpha(0x80);
        sfMessageSetColor(SF_MES_COLOR_WHITE);

        if (GamePadChkTrg(0, KEY_CANCEL)) {
            sfSeSysCallEx(SE_CANCEL);
            sfStepSet(LOAD_STEP_LIST);
        } else if (GamePadChkTrg(0, KEY_ACTION)) {
            sfSeSysCallEx(SE_DECISION);
            game_mode_selected = 1;
            if (McIsNewHorrorAndDressAvailable()) sfStepSet(LOAD_STEP_DRESS);
            else sfStepSet(LOAD_STEP_LOAD + 1);
        }
        break;

    case LOAD_STEP_DRESS:
        if ((sfPadGetRepeat(0) & SF_PAD_UP) || ana_yr == -1) {
            sfSeSysCallEx(SE_SELECT);
            save_new_cos = (save_new_cos + 1) % 2;
        }
        if ((sfPadGetRepeat(0) & SF_PAD_DOWN) || ana_yr == 1) {
            sfSeSysCallEx(SE_SELECT);
            save_new_cos = (save_new_cos + 1) % 2;
        }

        McSetAlpha(0x80);
        sfMessageSetColor(SF_MES_COLOR_WHITE);
        MessagePutAlign(MES_PACK_COMMON, MES_COSTUME, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (save_new_cos != 0) {
            McSetAlpha(0x40);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
        } else {
            McSetAlpha(0x80);
            sfMessageSetColorDirect(get_disp_col());
        }
        MessagePutAlign(MES_PACK_COMMON, MES_COSTUME_NORMAL, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (save_new_cos != 1) {
            McSetAlpha(0x40);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
        } else {
            McSetAlpha(0x80);
            sfMessageSetColorDirect(get_disp_col());
        }
        MessagePutAlign(MES_PACK_COMMON, MES_COSTUME_NURSE, 256, get_y24_l(5), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        McSetAlpha(0x80);
        sfMessageSetColor(SF_MES_COLOR_WHITE);

        if (GamePadChkTrg(0, KEY_CANCEL)) {
            sfSeSysCallEx(SE_CANCEL);
            sfStepSet(LOAD_STEP_LIST);
        } else if (GamePadChkTrg(0, KEY_ACTION)) {
            sfSeSysCallEx(SE_DECISION);
            if (save_new_cos) McSetEileenDress(1);
            sfStepSet(LOAD_STEP_LOAD + 1);
        }
        break;

    case LOAD_STEP_FAILED:
        MessagePutAlign(MES_PACK_COMMON, MES_LOAD_FAILED, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {   /* from now on the list calls it damaged */
            cptr = GetCommonSaveDataAddress(0);
            cptr->list[selected].ver.xx = SAVE_LIST_DAMAGED;
            cptr->list[selected].ver.yy = 1;
            sfStepSet(LOAD_STEP_LIST);
            sfSeSysCallEx(SE_DECISION);
        }
        break;

    case LOAD_STEP_DELETE:
        MessagePutAlign(MES_PACK_COMMON, MES_ASK_DELETE, 256, get_y24_l(1), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if ((sfPadGetTrigger(0) & SF_PAD_LEFT) || ana_xt == -1) {
            if (yn_cur != ANSWER_YES) sfSeSysCallEx(SE_SELECT);
            yn_cur = ANSWER_YES;
        }
        if ((sfPadGetTrigger(0) & SF_PAD_RIGHT) || ana_xt == 1) {
            if (yn_cur == ANSWER_YES) sfSeSysCallEx(SE_SELECT);
            yn_cur = ANSWER_NO;
        }
        if (GamePadChkTrg(0, KEY_CANCEL)) {
            if (yn_cur == ANSWER_YES) {
                sfSeSysCallEx(SE_SELECT);
                yn_cur = ANSWER_NO;
            } else {
                sfSeSysCallEx(SE_CANCEL);
                sfStepSet(LOAD_STEP_LIST);
            }
        } else if (GamePadChkTrg(0, KEY_ACTION)) {
            if (yn_cur == ANSWER_YES) {
                sfSeSysCallEx(SE_DECISION);
                sfStepUp();
            } else {
                sfSeSysCallEx(SE_CANCEL);
                sfStepSet(LOAD_STEP_LIST);
            }
        }
        break;
    case LOAD_STEP_DELETE + 1:
        save_now = SAVE_NOW_DELETING;
        sfMcDel(0, MC_JOB_START, selected);
        timerStart();
        sfStepUp();
        break;
    case LOAD_STEP_DELETE + 2:
        save_now = SAVE_NOW_DELETING;
        MessagePutAlign(MES_PACK_COMMON, MES_DELETING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        ret = sfMcDel(0, MC_JOB_GO_ON, selected);
        if (ret != MC_JOB_BUSY) {
            sfStepSet(LOAD_STEP_DELETE_HOLD);
            load_ret = ret;
        }
        break;
    case LOAD_STEP_DELETED:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerStart();
        sfStepUp();
        break;

    case LOAD_STEP_LOAD_HOLD:
        MessagePutAlign(MES_PACK_COMMON, MES_LOADING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 3.0f) {
            if (load_ret < 0) {
                sfNMcDebugErrorCheck();
                sfStepSet(LOAD_STEP_FAILED);
            } else {
                sfStepSet(LOAD_STEP_LOAD + 3);
            }
        }
        break;
    case LOAD_STEP_LOADED_HOLD:
        MessagePutAlign(MES_PACK_COMMON, MES_LOADED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 1.0f) sfStepSet(LOAD_STEP_START_GAME);
        break;
    case LOAD_STEP_DELETED + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 1.0f) sfStepSet(LOAD_STEP_LIST);
        break;
    case LOAD_STEP_DELETE_FAILED:
        MessagePutAlign(MES_PACK_COMMON, MES_DELETE_FAILED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        if (sfPadGetTrigger(0) & PAD_ANY) sfStepSet(LOAD_STEP_LIST);
        break;
    case LOAD_STEP_DELETE_HOLD:
        save_now = SAVE_NOW_DELETING;
        MessagePutAlign(MES_PACK_COMMON, MES_DELETING, 256, get_y24_l(0), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, get_y24_l(2), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 3.0f) {
            if (load_ret < 0) {
                sfNMcDebugErrorCheck();
                sfStepSet(LOAD_STEP_DELETE_FAILED);
            } else {
                sfStepSet(LOAD_STEP_DELETED);
            }
        }
        break;

    case LOAD_STEP_START_GAME:              /* fades out first */
        fade_depth += 8;
        if (fade_depth >= FADE_MAX) {
            McSetContinueExist(!McIsNewHorror());
            flag = 1;
        }
        break;
    case LOAD_STEP_BACK:
        sfStepUp();
        break;
    case LOAD_STEP_BACK + 1:
        fade_depth += 8;
        if (fade_depth >= FADE_MAX) flag = 2;
        break;
    }

    if (sfStepGet() == LOAD_STEP_LIST || sfStepGet() == LOAD_STEP_BACK || sfStepGet() == LOAD_STEP_BACK + 1) stat_disp = 1;
    else stat_disp = 0;
    if (sfStepGet() > LOAD_STEP_READ) {
        McDrawBg();
        if (sfStepGet() == LOAD_STEP_DELETE) disp_yn_24(yn_cur);
        if (sfStepGet() == LOAD_STEP_LEVEL) {
            McDraw3(save_new_level, temp_gm_cur);
            McDraw3T(temp_gm_cur);
        }
        if (sfStepGet() == LOAD_STEP_DRESS) McDraw3(save_new_cos + 1, MC_GAME_NORMAL);
    }

    McSetAlpha(0x80);
    lower = 1;                              /* the list is always shown; on the PC not in all steps */
    if (sfStepGet() >= LOAD_STEP_LIST) {
        print_load_stat2(0, selected, MC_LOAD, lower);
        if (stat_disp && no_data == 1) {
            MessagePutAlign(MES_PACK_COMMON, MES_OPTIONS_DAMAGED, 256, get_y24_l(3), SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        }
    }
    if (sfStepGet() >= LOAD_STEP_LIST && lower) McDrawCursor();

    sfFilterAutoFadeSetCurrent(fade_depth);
    sfStepPop();
    if (flag) {
        FreeCodedSaveData();
        while (flag--) sfStepUp();
    }
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
}

/* ---------------------------------------------------------------- the check of the memory card */

// XBOX 0x0016e610 PC 0x00570b80
int McCheckIsNeeded(void) { return check_needed; }

/* "Your Xbox doesn't have enough free blocks to save games. .. more blocks must be made available ...", with the number of blocks in the place that
   the text of each language leaves for it. Ours: the program has these lines in both functions below, and in each language's line it reads the
   variable `lack` anew. MATCH: a macro does that. As a small function that is given the number, forced inline, McCheckAtBoot has 1404 bytes and
   McCheckStart 600, where the program has 1460 and 656. */
#define put_no_room(lack) \
    do { \
        char str[50]; \
        int x, y; \
        \
        x = 100; \
        y = 195; \
        sfMessageSetSpace(2.0f, 0.0f); \
        switch (miscOptionGetPtr()->language) { \
        case LANGUAGE_FRENCH: \
            x = 92; \
            sprintf(str, "\\h%d", lack); \
            break; \
        case LANGUAGE_GERMAN: \
            x = 74; \
            sprintf(str, "\\h%d", lack); \
            break; \
        case LANGUAGE_ITALIAN: \
            x = 210; \
            y = 224; \
            sprintf(str, "\\h%d", lack); \
            break; \
        case LANGUAGE_SPANISH: \
            x = 186; \
            y = 224; \
            sprintf(str, "\\h%d", lack); \
            break; \
        case LANGUAGE_KOREAN: \
            x = 120; \
            sprintf(str, "%d", lack); \
            break; \
        case LANGUAGE_JAPANESE: \
            x = 134; \
            y = 225; \
            sprintf(str, "%d", lack); \
            break; \
        case LANGUAGE_ENGLISH: \
        default: \
            sfMessageSetSpace(2.5f, 0.0f); \
            sprintf(str, "\\h%d", lack); \
            break; \
        } \
        sfMessagePrint(dicSetStr(str), x, y); \
        MessagePutAlign(MES_PACK_COMMON, MES_NO_ROOM_TITLE, 256, 135, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP); \
        MessagePutAlign(MES_PACK_COMMON, MES_MORE_BLOCKS, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP); \
        MessagePutAlign(MES_PACK_COMMON, MES_NO_ROOM_KEYS, 256, 255, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP); \
    } while (0)

/* One frame of the check while Konami's logo stands (StepKonamiLogo in step.c): reads the saved options and tells the player if that fails. Goes up a
   step when it is done.
   Xbox only. The name is ours; the prototype's logo step calls its McCheckStart at this place, and the PC's McCheckStart still has these steps. */
// XBOX 0x0016e620
void McCheckAtBoot(void)
{
    /* ORDER: the names of these four and of the two in McCheckStart are ours, chosen so that they stand where the program has them */
    static int reading_answer;              /* result of reading the options */
    static int exist_state;                 /* the two bits of CheckMemoryCardExist */
    static int block_lacking;               /* blocks that are missing */
    static int space_needed;                /* blocks the game needs */
    int flag;
    float time;
    int ret;
    CommonSaveData *cptr;

    sfStepPush();
    if (sfStepGet()) McAnalogMain();
    flag = 0;
    save_timer++;
    switch (sfStepGet()) {
    case CHECK_STEP_INIT_NO_BUFFER:
        sfNMcDebugClusterCheck();
        sfFilterAutoFadeSetCurrent(0);
        save_draw = 0;
        McSetContinueExist(0);
        sfNMcSetOptionFlag(0);
        McAnalogInit();
        InitFileCursor();
        sfMcInit();
        Make1stCommonSaveData(0);
        sfStepUp();
        sfStepUp();
        break;
    case CHECK_STEP_INIT:
        AllocateCodedSaveData();
        sfNMcDebugClusterCheck();
        sfFilterAutoFadeSetCurrent(0);
        save_draw = 0;
        McSetContinueExist(0);
        sfNMcSetOptionFlag(0);
        McAnalogInit();
        InitFileCursor();
        sfMcInit();
        Make1stCommonSaveData(0);
        sfStepUp();
        break;
    case CHECK_STEP_FIND:                   /* if there is no room, McCheckStart will tell the player */
        exist_state = CheckMemoryCardExist(&block_lacking, &space_needed);
        if (exist_state & SAVE_FOUND_SYSTEM) sfStepUp();
        else if (xbSaveExists() == 1 && block_lacking == 0) sfStepUp();
        else sfStepSet(CHECK_STEP_END);
        break;
    case CHECK_STEP_READ:
        sfMcCheckCommon(0, MC_JOB_START);
        timerStart();
        sfStepUp();
        break;
    case CHECK_STEP_READ + 1:
        /* MATCH: both lines stand in each branch, here and in the next step, though only one number differs: the program has them twice
           (with the second line once behind the test, 711 bytes differ) */
        if (miscOptionGetPtr()->language == LANGUAGE_KOREAN) {
            MessagePutAlign(MES_PACK_COMMON, MES_LOADING_OPTIONS, 256, 165, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
            MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, 225, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        } else {
            MessagePutAlign(MES_PACK_COMMON, MES_LOADING_OPTIONS, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
            MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, 225, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        }
        ret = sfMcCheckCommon(0, MC_JOB_GO_ON);
        if (ret != MC_JOB_BUSY) {
            if (ret == MC_JOB_DONE) {
                cptr = GetCommonSaveDataAddress(0);
                miscOptionWorkLoad((MiscOption *)cptr->option);
                miscOptionSettingsToSystem();
                sfNMcSetOptionFlag(1);
            }
            reading_answer = ret;
            sfStepUp();
        }
        break;
    case CHECK_STEP_READ_HOLD:
        if (miscOptionGetPtr()->language == LANGUAGE_KOREAN) {
            MessagePutAlign(MES_PACK_COMMON, MES_LOADING_OPTIONS, 256, 165, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
            MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, 225, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        } else {
            MessagePutAlign(MES_PACK_COMMON, MES_LOADING_OPTIONS, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
            MessagePutAlign(MES_PACK_COMMON, MES_DONT_TURN_OFF, 256, 225, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        }
        timerGet(&time);
        if (time > 3.0f) {
            if (reading_answer) {
                sfStepSet(CHECK_STEP_READ_FAILED);
                timerStart();
            } else {
                sfStepSet(CHECK_STEP_READ_DONE);
            }
        }
        break;
    case CHECK_STEP_READ_FAILED:            /* two seconds, or until A is pressed */
        MessagePutAlign(MES_PACK_COMMON, MES_OPTIONS_FAILED, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
            sfStepSet(CHECK_STEP_ROOM);
            sfSeSysCallEx(SE_DECISION);
        } else if (time > 2.0f) {
            sfStepSet(CHECK_STEP_ROOM);
        }
        break;
    case CHECK_STEP_READ_DONE:
        MessagePutAlign(MES_PACK_COMMON, MES_LOADED, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerStart();
        sfStepUp();
        /* fall through */
    case CHECK_STEP_READ_DONE + 1:
        MessagePutAlign(MES_PACK_COMMON, MES_LOADED, 256, 195, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_TOP);
        timerGet(&time);
        if (time > 1.0f) sfStepSet(CHECK_STEP_ROOM);
        break;
    case CHECK_STEP_ROOM:
        sfStepSet(CHECK_STEP_END);
        break;
    case CHECK_STEP_NO_ROOM:                /* nothing leads here any more */
        put_no_room(block_lacking);
        if (sfPadGetTrigger(0) & SF_PAD_CANCEL) {
            sfSeSysCallEx(SE_CANCEL);
            if (!xbSaveMakeRoom(space_needed)) sfStepSet(CHECK_STEP_END);
        } else if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
            sfSeSysCallEx(SE_DECISION);
            sfStepSet(CHECK_STEP_END);
        }
        break;
    case CHECK_STEP_END:
        flag = 1;
        break;
    }

    sfStepPop();
    if (flag) {
        FreeCodedSaveData();
        sfStepUp();
    }
}

/* One frame of the check when the load screen, the options or the game is entered for the first time: is there room on the hard disk for a saved
   game? If not, the player can go on without or leave for the Xbox's own menu. Goes up a step when it is done.
   XBOX: on the PC this function also has the steps that McCheckAtBoot has here. */
// XBOX 0x0016ebe0 PC 0x00570b90
void McCheckStart(void)
{
    static int num_missing;                 /* blocks that are missing */
    static int space_required;              /* blocks the game needs */
    int flag;

    sfStepPush();
    if (sfStepGet()) McAnalogMain();
    flag = 0;
    switch (sfStepGet()) {
    case CHECK_START_STEP_ROOM:
        CheckMemoryCardExist(&num_missing, &space_required);
        if (num_missing > 0) sfStepSet(CHECK_STEP_NO_ROOM);
        else sfStepSet(CHECK_STEP_END);
        break;
    case CHECK_STEP_NO_ROOM:
        put_no_room(num_missing);
        if (sfPadGetTrigger(0) & SF_PAD_CANCEL) {
            sfSeSysCallEx(SE_CANCEL);
            if (!xbSaveMakeRoom(space_required)) sfStepSet(CHECK_STEP_END);
        } else if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
            sfSeSysCallEx(SE_DECISION);
            sfStepSet(CHECK_STEP_END);
        }
        break;
    case CHECK_STEP_END:
        flag = 1;
        break;
    }

    sfStepPop();
    if (flag) {
        sfStepUp();
        check_needed = 0;
    }
}

/* 8 unused bytes in memory, 0xf8c958 (13d1ae8 is the PC's place); not known what they were (docs/final-link.md) */
static int unused_13d1ae8[2] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
