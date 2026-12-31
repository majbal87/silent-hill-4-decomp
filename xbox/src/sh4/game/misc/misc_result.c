/* sh4/game/misc/misc_result.c: the page after an ending: difficulty, time, saves and so on, and the rank as a row of stars.

   GameOver (game.c) calls miscResult in every frame until the player leaves the page. Six of the lines give points: difficulty, time, continues, saves,
   enemies and memos. Their sum, at most 100, is the rank (miscResult_calc). All of them together would be 102, so 100 does not mean that every line is
   full; result_check_complete asks for that. When the finished game is saved afterwards, McAddEndingInfo (save_main.c) calls both again and
   keeps the score.

   The stars are objects of their own, made at the start, and draw themselves; everything else is drawn by result_draw. */
#include "game_misc.h"
#include "sf_message.h"
#include "sys_storage.h"
#include "sys_sound.h"
#include "game_event.h"
#include "sys_storage_mc.h"
#include <stdio.h>

#define SE_RESULT 0x273e                        /* the music of the page */
#define MEMO_ITEM_MAX 52
#define POINT_MAX 20                            /* the most that one line of the page can give */
#define SAVE_POINT_MAX 12                       /* these two lines give less: a point is lost with every save ... */
#define CONTINUE_POINT_MAX 10                   /* ... and with every continue */
#define COL_NORMAL 0x404040                     /* the stars' colors */
#define COL_PERFECT 0x304030                    /* for 100 points: a little green */
#define COL_SHADOW 0x202020
#define LINE_Y(id) (0x38 + (id) * 40)
/* the lines, from the top: places in id_result */
#define LINE_LEVEL     0
#define LINE_TIME      1
#define LINE_SAVES     2
#define LINE_CONTINUES 3
#define LINE_ENEMIES   4
#define LINE_MEMOS     5
#define LINE_ENDING    6
#define LINE_RANK      7

/* the picture behind the page, for each ending */
#define RESULT_TEX_ESCAPE     FILE_SNAP_RESULT01
#define RESULT_TEX_MOTHER     FILE_SNAP_RESULT02
#define RESULT_TEX_EILEEN     FILE_SNAP_RESULT03
#define RESULT_TEX_SACRAMENTS FILE_SNAP_RESULT04

/* the steps of miscResult */
#define RESULT_STEP_INIT      0
#define RESULT_STEP_LOAD_WAIT 1
#define RESULT_STEP_FADE_IN   2
#define RESULT_STEP_TEXT_IN   3
#define RESULT_STEP_SHOW      4
#define RESULT_STEP_FADE_OUT  5
#define RESULT_STEP_END       6

typedef enum { RESULT_STAR_TYPE_LARGE, RESULT_STAR_TYPE_SMALL } RESULT_STAR_TYPE;       /* ten points, one point */
typedef enum { RESULT_STAR_SIZE_NORMAL, RESULT_STAR_SIZE_MINI } RESULT_STAR_SIZE;
typedef struct {
    RESULT_STAR_TYPE type;                      /* 00 */
    RESULT_STAR_SIZE size;                      /* 04 */
    unsigned int col;                           /* 08 */
    float x, y;                                 /* 0c */
    float alpha;                                /* 14 not used: the stars have result_msg_alpha */
    sf2dQuad img;                               /* 18 */
} ResultStar;                                   /* 0x90 bytes */
typedef struct {
    unsigned int play_level;                    /* 00 GAME_LEVEL_...; 0 counts as easy, but gives no points */
    unsigned int save_count;                    /* 04 */
    unsigned int continue_count;                /* 08 */
    unsigned int killed_enemy;                  /* 0c */
    unsigned int held_ghost;                    /* 10 not used */
    unsigned int ending_type;                   /* 14 1 to 5, see EventEpilogueID */
    float play_time;                            /* 18 in seconds */
    unsigned int memo_item;                     /* 1c memos found, of MEMO_ITEM_MAX */
    unsigned int padding[3];                    /* 20 */
} MiscResult;

/* The names of the lines: "Difficulty", "Play Time", "Saves", "Continues", "Enemies Defeated", "Memo Items Found", "Ending", "Rank" */
int id_result[8] = { 0x128, 0x129, 0x12a, 0x12b, 0x12c, 0x130, 0x12e, 0x12f };
static MiscResult misc_result;
/* STAND-IN, ORDER: twice 120 bytes that nothing uses, likely two more pictures (docs/evidence.md). unused_result is never called; without it they would
   get no place. The numbers in their names are their places in the PC program. */
static sf2dQuad unused_1092318_e, unused_1092398_k;
static void unused_result(void) { unused_1092318_e.rot = unused_1092398_k.rot = 0.0f; }
static u32 g_cbp;                               /* the color table of g_tex */
static int result_msg_alpha;                    /* of the texts and the stars */
static char lstr[128];
static unsigned char bg_flag = 0;               /* 1: the picture is loaded, the page can be drawn. Xbox, ORDER: this one, g_tex and the flag of result_draw_bg with `= 0` */
static sgTexData *g_tex = 0;                    /* the picture behind the page, with the stars below the part that is shown */

static int result_star_draw(sfObj *obj);
static int miscResultBgPicDataSet(void);

int miscResult_calc_gamelevel(void)
{
    int lvpt[4] = { 0, 5, 10, 20 };
    return lvpt[misc_result.play_level];
}

/* All points up to two hours, then one less for every half hour begun; none after eleven and a half hours. */
int miscResult_calc_playtime(void)
{
    int ptw = 24.0f - 2.0f * (misc_result.play_time / 3600.0f);
    if (ptw > POINT_MAX) ptw = POINT_MAX;
    else if (ptw < 0) ptw = 0;
    return ptw;
}

int miscResult_calc_save(void)
{
    int ptw = SAVE_POINT_MAX - misc_result.save_count;
    if (ptw > SAVE_POINT_MAX) ptw = SAVE_POINT_MAX;
    else if (ptw < 0) ptw = 0;
    return ptw;
}

int miscResult_calc_continue(void)
{
    int ptw = CONTINUE_POINT_MAX - misc_result.continue_count;
    if (ptw > CONTINUE_POINT_MAX) ptw = CONTINUE_POINT_MAX;
    else if (ptw < 0) ptw = 0;
    return ptw;
}

// XBOX 0x00126b00 PC 0x00526de0
static int miscResult_calc_killed_enemy(void)
{
    int ptw = misc_result.killed_enemy / 6;
    if (ptw > POINT_MAX) ptw = POINT_MAX;
    return ptw;
}

int miscResult_calc_memo_item(void) { return misc_result.memo_item * POINT_MAX / MEMO_ITEM_MAX; }

/* the rank, 100 at most; at least 5, the points for "Easy" */
// XBOX 0x00126b20 PC 0x00526e00
int miscResult_calc(void)
{
    int point;

    point = miscResult_calc_gamelevel();
    point += miscResult_calc_playtime();
    point += miscResult_calc_save();
    point += miscResult_calc_continue();
    point += miscResult_calc_killed_enemy();
    point += miscResult_calc_memo_item();
    return point > 100 ? 100 : point;
}

// XBOX 0x001274b0 PC 0x005276d0
static sfObj *result_star_construct(void)
{
    sfObj *obj = sfObjAllocate();
    ResultStar *wk;

    sfObjConstruct(obj, result_star_draw);
    wk = (ResultStar *)sfObjWorkAllocate(obj, sizeof(ResultStar));
    obj->work = (sfWork *)wk;
    sf2dConstruct(&wk->img, SF_2D_QUAD);
    sf2dSetPrim(&wk->img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dSetPrim(&wk->img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&wk->img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetTest(&wk->img, SF_2D_QUAD, TEST_ALL_ALPHA);
    wk->col = COL_NORMAL;
    return obj;
}

/* One star with its shadow. The two kinds lie side by side at the bottom left of the page's picture. */
// XBOX 0x00127330 PC 0x00527550
static int result_star_draw(sfObj *obj)
{
    ResultStar *wk;
    sgTexData *tex;
    u32 cbp = g_cbp;
    int size_w, size_h, shift;
    float x, y;

    if (bg_flag) {
        miscResultBgPicDataSet();
        tex = g_tex;
    } else {
        tex = 0;
    }
    wk = (ResultStar *)obj->work;
    if (wk->type == RESULT_STAR_TYPE_LARGE) sf2dQuadSetUV(&wk->img, 0, 448, 24, 472);
    else sf2dQuadSetUV(&wk->img, 24, 448, 48, 472);
    if (wk->size == RESULT_STAR_SIZE_NORMAL) {
        size_w = 24;
        size_h = 24;
        shift = 3;
    } else {
        size_w = 16;
        size_h = 16;
        shift = 2;
    }

    x = wk->x + shift;
    y = wk->y + shift;
    sf2dQuadSetXYWH(&wk->img, x, y, (float)size_w, (float)size_h);
    sf2dQuadSetColor(&wk->img, result_msg_alpha << 24 | COL_SHADOW, result_msg_alpha << 24 | COL_SHADOW, result_msg_alpha << 24 | COL_SHADOW, result_msg_alpha << 24 | COL_SHADOW);
    sf2dSetTexData(&wk->img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&wk->img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&wk->img, SF_2D_QUAD);

    sf2dQuadSetXYWH(&wk->img, wk->x, wk->y, (float)size_w, (float)size_h);
    sf2dQuadSetColor(&wk->img, result_msg_alpha << 24 | wk->col, result_msg_alpha << 24 | wk->col, result_msg_alpha << 24 | wk->col, result_msg_alpha << 24 | wk->col);
    sf2dSetTexData(&wk->img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&wk->img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&wk->img, SF_2D_QUAD);
    return 1;
}

static int result_star_destruct(sfObj *obj)
{
    sfObjDestruct(obj);
    return 1;
}

static __inline void result_star_set_xy(sfObj *obj, int x, int y)
{
    ResultStar *wk = (ResultStar *)obj->work;
    wk->x = x;
    wk->y = y;
}

/* Makes the stars for val points: a large one for every ten, small ones for the rest, both from base_x to the left. If there are large ones, the small
   ones stand a little lower. */
// XBOX 0x00127530 PC 0x00527750
static int result_star_print(int base_x, int base_y, int val, RESULT_STAR_SIZE size)
{
    sfObj *obj;
    int deca = val / 10;
    int n = val % 10;
    int i, x, y;
    int size_val_l = size == RESULT_STAR_SIZE_NORMAL ? 24 : 16;
    int size_val_s = size == RESULT_STAR_SIZE_NORMAL ? 16 : 8;
    int size_val_spc = size == RESULT_STAR_SIZE_NORMAL ? 8 : 6;

    y = base_y;
    for (i = 0; i < deca; i++) {
        obj = result_star_construct();
        x = base_x - size_val_l - i * (size_val_l + size_val_spc);
        result_star_set_xy(obj, x, y);
        ((ResultStar *)obj->work)->type = RESULT_STAR_TYPE_LARGE;
        ((ResultStar *)obj->work)->size = size;
        ((ResultStar *)obj->work)->col = val >= 100 ? COL_PERFECT : COL_NORMAL;
    }
    y = deca ? base_y + size_val_s : base_y;
    for (i = 0; i < n; i++) {
        obj = result_star_construct();
        x = base_x - size_val_l - i * (size_val_s + size_val_spc);
        result_star_set_xy(obj, x, y);
        ((ResultStar *)obj->work)->type = RESULT_STAR_TYPE_SMALL;
        ((ResultStar *)obj->work)->size = size;
    }
    return 1;
}

/* The picture behind the page. A function of its own here, whose name is ours; the PC has it in result_draw. */
// XBOX 0x00126c10
static void result_draw_bg(void)
{
    static sf2dQuad img;
    static char flag = 0;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 0, 0, 512, 448);
        flag++;
    }
    sf2dSetTexData(&img, SF_2D_QUAD, g_tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, g_cbp, 0);
    sf2dDraw(&img, SF_2D_QUAD);
}

/* A line of the page, with its shadow: the name on the left, the value, a message, on the right. */
// XBOX 0x00126cf0 PC 0x00526ee0
static int result_draw_member0(int id, int msg_id, sfMessageColor col)
{
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePutAlign(MES_PACK_COMMON, id_result[id], 42, LINE_Y(id) + 2, SF_MES_ALIGN_LEFT, SF_MES_ALIGN_TOP);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePutAlign(MES_PACK_COMMON, id_result[id], 40, LINE_Y(id), SF_MES_ALIGN_LEFT, SF_MES_ALIGN_TOP);

    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePutAlign(MES_PACK_COMMON, msg_id, sfSysEnvDrawBufferWidth() - 38, LINE_Y(id) + 2, SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_TOP);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(col);
    MessagePutAlign(MES_PACK_COMMON, msg_id, sfSysEnvDrawBufferWidth() - 40, LINE_Y(id), SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_TOP);
    return 1;
}

/* the same with a string as the value; 0: only the name */
// XBOX 0x00126dd0 PC 0x00526fc0
static int result_draw_member1(int id, char *str, sfMessageColor col)
{
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(SF_MES_COLOR_GRAY);
    MessagePutAlign(MES_PACK_COMMON, id_result[id], 42, LINE_Y(id) + 2, SF_MES_ALIGN_LEFT, SF_MES_ALIGN_TOP);
    sfMessageSetAlpha(result_msg_alpha);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    MessagePutAlign(MES_PACK_COMMON, id_result[id], 40, LINE_Y(id), SF_MES_ALIGN_LEFT, SF_MES_ALIGN_TOP);
    if (str) {
        sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
        sfMessageSetAlpha(result_msg_alpha);
        sfMessageSetColor(SF_MES_COLOR_GRAY);
        sfMessagePrintAlign(dicSetStr(str), sfSysEnvDrawBufferWidth() - 38, LINE_Y(id) + 2, SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_TOP);
        sfMessageSetAlpha(result_msg_alpha);
        sfMessageSetColor(col);
        sfMessagePrintAlign(dicSetStr(str), sfSysEnvDrawBufferWidth() - 40, LINE_Y(id), SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_TOP);
    }
    return 1;
}

/* green when it can't be better */
static __inline sfMessageColor col_for(int point, int max)
{
    if (point >= max) return SF_MES_COLOR_GREEN;
    return SF_MES_COLOR_WHITE;
}

static __inline sfMessageColor col_for_level(unsigned int level)
{
    if (level == GAME_LEVEL_HARD) return SF_MES_COLOR_GREEN;
    return SF_MES_COLOR_WHITE;
}

/* The next five draw one line each. The PC's result_draw does it all by itself; the names of the five are ours. */

/* "Play Time": hours, minutes, seconds */
// XBOX 0x00126ec0
static int result_draw_time(void)
{
    float t = misc_result.play_time / 3600.0f;
    unsigned int h, m;

    h = t;
    t = (t - h) * 60.0f;
    m = t;
    sprintf(lstr, "%2d:%02d:%02d", h, m, (unsigned int)((t - m) * 60.0f));
    result_draw_member1(LINE_TIME, lstr, col_for(miscResult_calc_playtime(), POINT_MAX));
    return 1;
}

/* "Saves" */
// XBOX 0x00126f90
static int result_draw_save(void)
{
    sprintf(lstr, "%2d", misc_result.save_count);
    result_draw_member1(LINE_SAVES, lstr, col_for(miscResult_calc_save(), SAVE_POINT_MAX));
    return 1;
}

/* "Continues" */
// XBOX 0x00126ff0
static int result_draw_continue(void)
{
    sprintf(lstr, "%2d", misc_result.continue_count);
    result_draw_member1(LINE_CONTINUES, lstr, col_for(miscResult_calc_continue(), CONTINUE_POINT_MAX));
    return 1;
}

/* "Enemies Defeated" */
// XBOX 0x00127050
static int result_draw_killed_enemy(void)
{
    sprintf(lstr, "%2d", misc_result.killed_enemy);
    result_draw_member1(LINE_ENEMIES, lstr, col_for(miscResult_calc_killed_enemy(), POINT_MAX));
    return 1;
}

/* "Memo Items Found" */
// XBOX 0x001270b0
static int result_draw_memo_item(void)
{
    sprintf(lstr, "%2d / %2d", misc_result.memo_item, MEMO_ITEM_MAX);
    result_draw_member1(LINE_MEMOS, lstr, col_for(miscResult_calc_memo_item(), POINT_MAX));
    return 1;
}

// XBOX 0x00127110 PC 0x005270b0
static int result_draw(void)
{
    static int lv_id[4] = { 0x4b, 0x4b, 0x4c, 0x4d };                           /* "Easy" (twice), "Normal", "Hard" */
    static int edtype_id[6] = { 0xe6, 0xe6, 0xe7, 0xe8, 0xe9, 0xea };           /* "Escape" (twice), "Mother", "Eileen's Death", "21 Sacraments", "U.F.O." */

    result_draw_bg();
    result_draw_member0(LINE_LEVEL, lv_id[misc_result.play_level], col_for_level(misc_result.play_level));
    result_draw_time();
    result_draw_save();
    result_draw_continue();
    result_draw_killed_enemy();
    result_draw_memo_item();
    result_draw_member0(LINE_ENDING, edtype_id[misc_result.ending_type], SF_MES_COLOR_WHITE);
    result_draw_member1(LINE_RANK, 0, SF_MES_COLOR_WHITE);      /* the rank: only the name, the stars are its value */
    return 1;
}

// XBOX 0x00127190 PC 0x005273c0
static void miscResult_init(void)
{
    misc_result.play_time = GameGetPlayTimeSec();
    misc_result.play_level = GameGetGameLevel();
    misc_result.save_count = McGetSaveNum();
    misc_result.continue_count = GameGetContinueCount();
    misc_result.killed_enemy = GameGetKilledEnemy();
    misc_result.memo_item = EventMiscGetMemoNum();
    misc_result.ending_type = EventEpilogueID();
}

static void miscResult_StarEntry(void)
{
    result_star_print(sfSysEnvDrawBufferWidth() - 40, 336, miscResult_calc(), RESULT_STAR_SIZE_NORMAL);
}

/* BUG (original), here and in miscResultBgPicDataSet: there is no picture for ending 5, "U.F.O.", so the number would be read from behind the table. It
   does no harm, because that ending can never come (ev_3ldk0_demo.c). */
// XBOX 0x001271e0 PC 0x00527410
static int miscResultBgPicLoad(void)
{
    int pic_index[5] = { RESULT_TEX_ESCAPE, RESULT_TEX_ESCAPE, RESULT_TEX_MOTHER, RESULT_TEX_EILEEN, RESULT_TEX_SACRAMENTS };
    sfFileLoad(pic_index[misc_result.ending_type]);
    return 1;
}

// XBOX 0x00127220 PC 0x00527450
static int miscResultBgPicDataSet(void)
{
    int pic_emt_index[5] = { RESULT_TEX_ESCAPE, RESULT_TEX_ESCAPE, RESULT_TEX_MOTHER, RESULT_TEX_EILEEN, RESULT_TEX_SACRAMENTS };
    g_tex = sf2dGetTex(pic_emt_index[misc_result.ending_type], 0);
    g_cbp = sf2dGetCBP(pic_emt_index[misc_result.ending_type], 0);
    return 1;
}

/* One frame of the page. Returns 1 when the player has left it. */
// XBOX 0x00127690 PC 0x005278c0
int miscResult(void)
{
    static sfObj *obj;
    int rtv = 0;

    sfStepPush();
    switch (sfStepGet()) {
    case RESULT_STEP_INIT:                      /* takes the numbers, starts loading the picture */
        miscResult_init();
        miscResultBgPicLoad();
        sfStepUp();
        sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
        result_msg_alpha = 0;
        bg_flag = 0;
        miscResult_StarEntry();
    /* fall through */
    case RESULT_STEP_LOAD_WAIT:                 /* loaded: music, and the page comes out of the dark */
        if (sfFileWait(1) == 1) {
            sfSdCallEx(SE_RESULT, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
            sfStepUp();
            sfFilterAutoFadeSetTarget(0, 0x10);
            bg_flag = 1;
        }
        break;
    case RESULT_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) sfStepUp();
        break;
    case RESULT_STEP_TEXT_IN:                   /* the texts and stars come in; the player can already leave */
        if (result_msg_alpha++ == 0x80) sfStepUp();
    /* fall through */
    case RESULT_STEP_SHOW:                      /* waits for the player; then the texts and stars vanish at once and the picture fades out */
        if (GamePadChkTrg(0, KEY_ACTION)) {
            sfFilterAutoFadeSetTarget(0x80, 0x10);
            sfStepSet(RESULT_STEP_FADE_OUT);
            result_msg_alpha = 0;
        }
        break;
    case RESULT_STEP_FADE_OUT:
        if (sfFilterAutoFadeCheckEnd()) sfStepUp();
        break;
    case RESULT_STEP_END:
        while (obj = sfObjSearchFunc(result_star_draw)) result_star_destruct(obj);
        sfSdStop(SE_RESULT, SD_FADE_0_5_SEC);
        rtv = 1;
        break;
    }
    sfStepPop();
    if (bg_flag) {
        miscResultBgPicDataSet();
        result_draw();
    }
    return rtv;
}

/* Returns 1 if every line gives all its points. The numbers are those of the last time the page was shown. */
// XBOX 0x00127280 PC 0x005274b0
int result_check_complete(void)
{
    if (misc_result.play_level == GAME_LEVEL_HARD && miscResult_calc_playtime() >= POINT_MAX && miscResult_calc_save() >= SAVE_POINT_MAX
        && miscResult_calc_continue() >= CONTINUE_POINT_MAX && miscResult_calc_killed_enemy() >= POINT_MAX && miscResult_calc_memo_item() >= POINT_MAX) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
