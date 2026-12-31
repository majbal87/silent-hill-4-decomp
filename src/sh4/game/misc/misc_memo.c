/* sh4/game/misc/misc_memo.c: Henry's scrapbook: the list of the memos he has found, ten lines at a time, and the chosen memo with its picture.

   miscMapMemoMain (misc_map_memo.c) opens it with miscMemoInit and calls miscMemoMain in every frame until that says that it is closed. In between
   memo_Exec does the work: it leads from the list (memo_Select) to a memo (memo_DispHandle) and back, and memo_BgDraw draws. A memo is Henry's
   when the event flag of its item is set (miscMemoHaveAMemo); the list is built each time the scrapbook is opened, in the order of memo_mes_tbl.

   There is code for changing directly from the scrapbook to the map. On the PC it is switched off: pcMapMemoSwitchEnabled always returns 0, so
   SELECT_MAP, NOTHING_MAP and MAP_MEMO_TO_MAP never come. */
#include "game_misc_map.h"
#include "player.h"
#include "game_objs.h"
#include "game_message.h"
#include "pc_input.h"
#include "sg_dma.h"
#include "sys_sound.h"
#include <stdlib.h>

#define MEMO_NUM 52
#define DISP_NUM 10                             /* lines one sees at once */
#define LINE_X 32                               /* the first line ... */
#define LINE_Y 48
#define LINE_H 32                               /* ... and from one to the next */
#define TITLE_W 256                             /* the area of a title, for the mouse */
#define TITLE_H 24
#define ALPHA_MAX 128.0f
#define STEP_DEPTH 7
#define FADE_SPEED 0x10                         /* a frame; FADE_MAX is all dark */
#define MES_NO_MEMO 0                           /* its text for an empty scrapbook */

/* the steps of miscMemoMain */
#define MAIN_STEP_LOAD 0
#define MAIN_STEP_RUN  1
#define MAIN_STEP_END  2                        /* tells miscMapMemoMain how it ended */

/* the steps of memo_Exec */
#define EXEC_STEP_INIT    0
#define EXEC_STEP_FADE_IN 1
#define EXEC_STEP_LIST    2
#define EXEC_STEP_MEMO    3
#define EXEC_STEP_NOTHING 4                     /* he has no memos */
#define EXEC_STEP_LEAVE   5

/* the steps of memo_DispHandle */
#define READ_STEP_LOAD      0
#define READ_STEP_FADE_OUT  1
#define READ_STEP_LOAD_WAIT 2
#define READ_STEP_FADE_IN   3
#define READ_STEP_TEXT      10
#define READ_STEP_READ      11
#define READ_STEP_LEAVE     20
#define READ_STEP_OTHER     100                 /* to the next memo or the one before */

/* the steps of memo_Select */
#define LIST_STEP_INIT 0
#define LIST_STEP_WAIT 1                        /* waits for the player */
#define LIST_STEP_MOVE 2                        /* the cursor has moved */

/* which way the list moves: MemoWork.scroll_dir, from sfMenuHandle; 0: it stands */
#define SCROLL_UP   (-1)                        /* later memos come into sight below */
#define SCROLL_DOWN 1                           /* earlier ones above */

enum { SE_CURSOR = 0x9c9c, SE_CLOSE = 0x9ca1 };
enum { SELECT_NONE, SELECT_CLOSE, SELECT_MEMO, SELECT_MAP };                    /* what memo_Select returns */
enum { NOTHING_NONE, NOTHING_CLOSE, NOTHING_MAP };                              /* memo_DispNothingHandle */

typedef struct {
    GameItem kind;                              /* 0 */
    short title_id;                             /* 4 its title in MES_PACK_MEMO */
    short mes_id[3];                            /* 6 its text: easy, normal, hard. Only the two reports, 1F and 2F, differ */
    unsigned int file_id;                       /* c the picture behind the text */
} MemoMessage;                                  /* 0x10 bytes */
typedef struct {                                /* a memo Henry has */
    short table_index;                          /* 0 in memo_mes_tbl; -1: none */
    short buru_cnt;                             /* 2 as long as this counts down, the title shakes ("buruburu") */
} MemoObject;
typedef struct { int table_index; short x, y; unsigned char alpha; } MemoDisp;  /* c bytes: a line of the list on the screen */
typedef struct {
    sfMenu menu;                                /* 000 */
    int memo_id;                                /* 02c the chosen memo: its place in memo_objects */
    int memo_num;                               /* 030 how many he has */
    unsigned int timer;                         /* 034 frames since the list began to move: 0 or 1 */
    sf2dQuad bg;                                /* 038 the scrapbook's page ... */
    sf2dQuad memo_bg;                           /* 0b0 ... and over it the picture of the memo that is read */
    unsigned int memo_file_id;                  /* 128 that picture's file */
    unsigned char memo_draw_flag;               /* 12c it is loaded and may be drawn */
    unsigned char morph_flag;                   /* 12d the scrapbook closes: bend the picture (second half of the game only) */
    unsigned char menu_disp_flag;               /* 12e draw the list */
    char scroll_dir;                            /* 12f SCROLL_UP, SCROLL_DOWN, or 0 */
} MemoWork;                                     /* 0x130 bytes */

/* all memos, in the order of the list */
const MemoMessage memo_mes_tbl[MEMO_NUM] = {
    { ITEM_FIRST_LETTER, 1, { 34, 34, 34 }, FILE_SNAP_1STLET }, { ITEM_SCRAP_OF_BOOK, 2, { 37, 37, 37 }, FILE_SNAP_REDSCP },
    { ITEM_JASPERS_MEMO, 174, { 192, 192, 192 }, FILE_SNAP_SHIROMEMO }, { ITEM_SCRAP_OF_BIBLE, 5, { 46, 46, 46 }, FILE_SNAP_KYOTEN },
    { ITEM_EXPLORERS_MEMO, 183, { 178, 178, 178 }, FILE_SNAP_SHIROMEMO }, { ITEM_SENTINELS_DIARY, 184, { 181, 181, 181 }, FILE_SNAP_SHIROMEMO },
    { ITEM_PLATE_ABOUT_WATERWHEEL, 194, { 196, 196, 196 }, FILE_SNAP_SHIROMEMO }, { ITEM_PRISONERS_DIARY, 32, { 120, 120, 120 }, FILE_SNAP_DOKUBOU },
    { ITEM_REPORT_1F, 24, { 102, 105, 172 }, FILE_SNAP_MZREPO }, { ITEM_REPORT_2F, 25, { 108, 111, 169 }, FILE_SNAP_MZREPO },
    { ITEM_PASSWORD_MEMO, 26, { 114, 114, 114 }, FILE_SNAP_CORDMZ }, { ITEM_SUPERINTENDANTS_MEMO, 7, { 54, 54, 54 }, FILE_SNAP_SPMEM },
    { ITEM_BARTENDERS_MEMO, 29, { 126, 126, 126 }, FILE_SNAP_BARMEM }, { ITEM_DIARY_OF_NEIGHBOUR, 6, { 49, 49, 49 }, FILE_SNAP_RINJIN },
    { ITEM_SUPERINTENDANTS_DIARY, 8, { 57, 57, 57 }, FILE_SNAP_SPDIAL }, { ITEM_MIKES_LOVELETTER, 14, { 72, 72, 72 }, FILE_SNAP_LOVLET },
    { ITEM_NURSE_MEMO, 27, { 117, 117, 117 }, FILE_SNAP_NURSEMEM }, { ITEM_CHILD_LETTER, 138, { 135, 135, 135 }, FILE_SNAP_CHILDENV },
    { ITEM_BURNED_OUT_MEMO, 176, { 186, 186, 186 }, FILE_SNAP_YAKEMEMO }, { ITEM_DOLLS_TEXT, 218, { 220, 220, 220 }, FILE_SNAP_SHIROMEMO },
    { ITEM_HOLY_MOTHER_21_SACRAMENTS, 17, { 84, 84, 84 }, FILE_SNAP_HISEKI }, { ITEM_BLOODY_SHIRT, 28, { 132, 132, 132 }, FILE_SNAP_SHIRT },
    { ITEM_MEMOIRS, 30, { 123, 123, 123 }, FILE_SNAP_OMOIDE }, { ITEM_BARTENDERS_MEMO2, 31, { 129, 129, 129 }, FILE_SNAP_BARMEM },
    { ITEM_SUPERINTENDANTS_DIARY_COUT, 141, { 143, 143, 143 }, FILE_SNAP_SPDIAL2 }, { ITEM_RED_BOOK, 18, { 89, 89, 89 }, FILE_SNAP_BOOKRED },
    { ITEM_PICTURE_BOOK, 19, { 87, 87, 87 }, FILE_SNAP_PICT }, { ITEM_RED_DIARY_0404, 4, { 43, 43, 43 }, FILE_SNAP_DIALRED },
    { ITEM_RED_DIARY_0408, 3, { 40, 40, 40 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0502, 9, { 61, 61, 61 }, FILE_SNAP_DIALRED },
    { ITEM_RED_DIARY_0514, 10, { 63, 63, 63 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0520, 11, { 65, 65, 65 }, FILE_SNAP_DIALRED },
    { ITEM_SCRAP_OF_RED_DIARY, 12, { 67, 67, 67 }, FILE_SNAP_SPSCP }, { ITEM_SCRAP_OF_RED_DIARY_2, 13, { 69, 69, 69 }, FILE_SNAP_REDSCP2 },
    { ITEM_RED_DIARY_0611, 20, { 92, 92, 92 }, FILE_SNAP_DIALRED2 }, { ITEM_RED_DIARY_0614, 21, { 94, 94, 94 }, FILE_SNAP_DIALRED2 },
    { ITEM_RED_DIARY_0713, 15, { 75, 75, 75 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0717, 139, { 146, 146, 146 }, FILE_SNAP_DIALRED },
    { ITEM_RED_DIARY_0718, 140, { 149, 149, 149 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0720, 16, { 80, 80, 80 }, FILE_SNAP_REDENV },
    { ITEM_RED_DIARY_0723, 167, { 164, 164, 164 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0725, 175, { 189, 189, 189 }, FILE_SNAP_DIALRED },
    { ITEM_RED_DIARY_0728, 216, { 211, 211, 211 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_0729, 217, { 214, 214, 214 }, FILE_SNAP_DIALRED },
    { ITEM_RED_DIARY_0802, 166, { 152, 152, 152 }, FILE_SNAP_DIALRED3 }, { ITEM_RED_DIARY_0803, 199, { 155, 155, 155 }, FILE_SNAP_DIALRED3 },
    { ITEM_RED_DIARY_0804, 200, { 158, 158, 158 }, FILE_SNAP_DIALRED3 }, { ITEM_RED_DIARY_0805, 201, { 161, 161, 161 }, FILE_SNAP_DIALRED3 },
    { ITEM_RED_DIARY_0807, 202, { 205, 205, 205 }, FILE_SNAP_DIALRED }, { ITEM_RED_DIARY_SOMETIMEAGO, 22, { 96, 96, 96 }, FILE_SNAP_DIALRED2 },
    { ITEM_JOSEPHS_LETTER, 23, { 99, 99, 99 }, FILE_SNAP_LETJOS }, { ITEM_JOSEPHS_REPORT, 203, { 208, 208, 208 }, FILE_SNAP_WISH },
};
static struct { int level; int step[STEP_DEPTH]; } memo_step_work;
static MemoObject memo_objects[MEMO_NUM];       /* the memos he has, without gaps; the menu's item n is the n-th of them */
static MemoWork memo_work;
static MemoDisp menu_disp_work[DISP_NUM + 1];   /* the last one: the line that comes or goes while the list moves */
static int next_step = 0;                       /* not used */
static unsigned char mes_draw_flag = 0;         /* memo_BgDraw is to draw the texts itself, so that they lie under the morph */
static int unused_1090bdc = 0;                  /* STAND-IN: four bytes that nothing uses */

/* Steps inside steps, as in misc_map_memo.c: a function that has steps goes one level down while it runs. When a step changes, those of the levels
   below begin again at 0. */
static __inline void stepPush(void) { memo_step_work.level++; }
static __inline void stepPop(void) { memo_step_work.level--; }
static __inline int stepGet(void) { return memo_step_work.step[memo_step_work.level]; }

static __forceinline void stepSet(int step)
{
    int i;
    memo_step_work.step[memo_step_work.level] = step;
    for (i = memo_step_work.level + 1; i < STEP_DEPTH; i++) memo_step_work.step[i] = 0;
}

static __forceinline void stepUp(void) { stepSet(stepGet() + 1); }

static void MemoBgDrawFlagOn(MemoWork *wk) { wk->memo_draw_flag = 1; }
static void MemoBgDrawFlagOff(MemoWork *wk) { wk->memo_draw_flag = 0; }
static int MemoBgGetDrawFlag(MemoWork *wk) { return wk->memo_draw_flag; }

/* The title of memo menu_id begins to shake, for 4 to 6 frames; all others stop. */
static void MenuObjSetBuruCnt(MemoObject *m_obj, int menu_num, int menu_id)
{
    int i;
    int cnt = 0;
    MemoObject *obj = m_obj;

    for (i = 0; i < menu_num; i++) {
        if (obj->table_index != -1) {
            if (cnt == menu_id) obj->buru_cnt = rand() % 3 + 4;
            else obj->buru_cnt = 0;
            cnt++;
        }
        obj++;
    }
}

/* the picture of a memo he has; sel_id: its place in memo_objects */
// PC 0x0051fab0
static int memo_FileIdGet(int sel_id)
{
    int rtv = 0;
    if (sel_id >= 0 && sel_id < sizeof(memo_objects) / sizeof(memo_objects[0])) rtv = memo_mes_tbl[memo_objects[sel_id].table_index].file_id;
    return rtv;
}

/* cnt / max_cnt as 0 to 1, slow at first, then faster. The only call has cnt 1 and max_cnt 1, so here it is always 1. */
static float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    t = (float)cnt / (float)max_cnt;
    return t * t;
}

// PC 0x0051fad0
int miscMemoHaveAMemo(GameItem kind)
{
    int flag = GameGetItemParamMemoFlag(kind);
    return EVENT_FLAG_CHECK(flag) != 0;
}

static int memo_TexConstruct(void) { return 1; }

/* Fills memo_objects, the menu and the lines on the screen. Returns how many memos he has. */
// PC 0x0051fb10
static int memo_MenuInit(MemoWork *work)
{
    int i;
    int item_cnt;
    MemoDisp *mwk = menu_disp_work;

    sfMenuConstruct(&work->menu);
    for (i = 0; i < sizeof(memo_objects) / sizeof(memo_objects[0]); i++) {
        memo_objects[i].table_index = -1;
        memo_objects[i].buru_cnt = 0;
    }
    for (i = 0; i < sizeof(menu_disp_work) / sizeof(menu_disp_work[0]); i++) menu_disp_work[i].table_index = -1;
    item_cnt = 0;
    for (i = 0; i < MEMO_NUM; i++) {
        if (miscMemoHaveAMemo(memo_mes_tbl[i].kind)) {
            _sfMenuObjRect rect;
            rect.x = LINE_X;
            rect.y = LINE_Y + item_cnt * LINE_H;
            rect.w = TITLE_W;
            rect.h = TITLE_H;
            sfMenuAdd(&work->menu, rect);
            memo_objects[item_cnt].table_index = i;
            if (item_cnt < DISP_NUM) {
                mwk->table_index = i;
                mwk->x = rect.x;
                mwk->y = rect.y;
                mwk->alpha = 128;
                mwk++;
            }
            item_cnt++;
        }
    }
    sfMenuSetDispNum(&work->menu, DISP_NUM);
    sfMenuOptionOff(&work->menu, SF_MENU_OPT_LOOP);
    return item_cnt;
}

// PC 0x0051fc70
static void memo_BgConstruct(MemoWork *work)
{
    sf2dQuad *img = &work->bg;

    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 448);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
}

// PC 0x0051fcf0
static void memo_MemoBgConstruct(MemoWork *work)
{
    sf2dQuad *img = &work->memo_bg;

    sf2dConstruct(img, SF_2D_QUAD);
    sf2dQuadSetXYWH(img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dSetPrim(img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(img, 0, 0, 512, 448);
    sf2dQuadSetColor(img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
}

static void memo_Init(MemoWork *work)
{
    memset(work, 0, sizeof(*work));
    work->timer = 0;
    work->memo_id = 0;
    memo_BgConstruct(work);
    memo_MemoBgConstruct(work);
    work->morph_flag = 0;
}

/* Puts the lines in their places. ratio: how far the list has moved, 0 to 1.

   When the cursor leaves the ten lines, sfMenuHandle has already made another item the first one. But while the list moves, the ten lines are still
   the old ones, shifted by d, and the new one is the eleventh (work_last). It comes in above (SCROLL_DOWN) or below (SCROLL_UP), and the line
   at the other end goes. Made for a list that glides and fades; but ratio is only ever 0 or 1, so it jumps by a whole line after one frame. */
// PC 0x0051fd70
static void memo_MenuWorkSet(MemoDisp *mwk, MemoWork *work, float ratio)
{
    int i;
    _sfMenuObj *obj = sfMenuGetTop(&work->menu);
    short top_id = sfMenuObjGetId(obj);
    MemoObject *p_memo;
    float d = 0.0f;
    MemoDisp *dst = mwk;
    MemoDisp *work_last = &mwk[DISP_NUM];
    int disp_count = 0;

    if (work->scroll_dir == SCROLL_UP || work->scroll_dir == SCROLL_DOWN) {
        d = (float)LINE_H * ratio;
        d *= work->scroll_dir;
    } else {
        work_last->table_index = -1;
        work_last->x = work_last->y = 0;
    }

    /* down: the new line is the menu's first item now; the old first one is behind it */
    if (work->scroll_dir == SCROLL_DOWN) {
        int index;
        obj = sfMenuObjGetNext(obj);
        top_id = sfMenuObjGetId(obj);
        index = top_id - 1;
        obj = sfMenuObjGetPrev(obj);
        p_memo = &memo_objects[index];
        if (p_memo->table_index != -1) {
            disp_count = -1;                    /* one place above the first line */
            work_last->table_index = p_memo->table_index;
            work_last->x = LINE_X;
            work_last->y = d + (disp_count++ * LINE_H + LINE_Y);
            work_last->alpha = ftoi(ratio * ALPHA_MAX);
        }
    }
    /* up: the old first line is the one before the menu's first item */
    if (work->scroll_dir == SCROLL_UP) {
        obj = sfMenuObjGetPrev(obj);
        top_id = sfMenuObjGetId(obj);
    }

    for (i = 0; i < DISP_NUM; i++) {
        int index = top_id + i;
        p_memo = &memo_objects[index];
        dst->table_index = p_memo->table_index;
        dst->x = dst->y = 0;
        if (dst->table_index != -1) {
            dst->x = LINE_X;
            dst->y = d + (disp_count * LINE_H + LINE_Y);
            dst->alpha = 128;
            disp_count++;
            if (work->scroll_dir == SCROLL_UP && i == 0) dst->alpha = ftoi(ALPHA_MAX - ratio * ALPHA_MAX);
            if (work->scroll_dir == SCROLL_DOWN && i == DISP_NUM - 1) dst->alpha = ftoi(ALPHA_MAX - ratio * ALPHA_MAX);
            dst++;
        }
        obj = sfMenuObjGetNext(obj);
    }

    if (work->scroll_dir == SCROLL_UP) {        /* the new line, below the last */
        int index = top_id + DISP_NUM;
        p_memo = &memo_objects[index];
        if (p_memo->table_index != -1) {
            work_last->table_index = p_memo->table_index;
            work_last->x = LINE_X;
            work_last->y = d + (disp_count++ * LINE_H + LINE_Y);
            work_last->alpha = ftoi(ratio * ALPHA_MAX);
        }
    }
}

static void memo_InitMenuWork(MemoDisp *mwk, MemoWork *work) { memo_MenuWorkSet(mwk, work, 0.0f); }

// PC 0x0051fff0
static void memo_UpdateMenuWork(MemoDisp *mwk, MemoWork *work)
{
    float ratio = 0.0f;

    if (work->scroll_dir == SCROLL_UP || work->scroll_dir == SCROLL_DOWN) {
        work->timer++;
        ratio = get_ratio(work->timer, 1);
    }
    memo_MenuWorkSet(mwk, work, ratio);
}

/* Returns 1 if the list stands, or has moved for a frame and stops now. */
static int memo_ScrollWait(MemoWork *work, int scroll_dir)
{
    int rtv;
    if (!scroll_dir) return 1;
    rtv = (int)work->timer >= 1;
    if (rtv) work->timer = 0;
    return rtv;
}

/* Draws the titles, the chosen one red, the others gray. One that shakes is drawn twice, weakly, a few pixels to the left and to the right.
   In the frames in which the list moves the lines are still the old ones (memo_MenuWorkSet), so the red stays on the line the cursor comes from. */
// PC 0x00520070
static void memo_DispMenuObjScroll(MemoDisp *mwk, MemoWork *work)
{
    int i;
    int disp_num = DISP_NUM;
    _sfMenuObj *top = sfMenuGetTop(&work->menu);
    int top_id = sfMenuObjGetId(top);

    if (work->scroll_dir) disp_num++;
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
    for (i = 0; i < disp_num; i++) {
        if (mwk->table_index != -1) {
            int index = top_id + i;
            MemoObject *p_memo = &memo_objects[index];
            int buru = p_memo->buru_cnt;
            if (index == work->memo_id) sfMessageSetColorDirect2(0x303080, 0x202020);
            else sfMessageSetColorDirect2(0x909090, 0x202020);
            if (buru) {
                int x0 = mwk->x - buru;
                int x1 = mwk->x + buru;
                sfMessageSetAlpha(ftoi(miscMMFadeStrAlphaRatioGet() * 48.0f));
                MessagePut(MES_PACK_MEMO, memo_mes_tbl[mwk->table_index].title_id, x0, mwk->y);
                MessagePut(MES_PACK_MEMO, memo_mes_tbl[mwk->table_index].title_id, x1, mwk->y);
                p_memo->buru_cnt--;
            } else {
                sfMessageSetAlpha(ftoi(miscMMFadeStrAlphaRatioGet() * mwk->alpha));
                MessagePut(MES_PACK_MEMO, memo_mes_tbl[mwk->table_index].title_id, mwk->x, mwk->y);
            }
            sfMessageSetColor(SF_MES_COLOR_DEFAULT);
        }
        mwk++;
    }
    sfMessageSetAlpha(128);
}

/* Returns 1 if there is a map to show here. miscMapMemoMain has the same list. */
// PC 0x00520200
static int CanGoToMap(void)
{
    int rtv;

    switch (gamew.stage) {
    case GAME_STAGE_3LDK:
    case GAME_STAGE_LAST:
    case GAME_STAGE_TUNNEL:
    case GAME_STAGE_SPIRAL:
    case GAME_STAGE_TEST:
        rtv = 0;
        break;
    case GAME_STAGE_PAST_HOME:
        if (gamew.scene == SCENE_CM21_OLD_ROOM_302 || gamew.scene == 25) {      /* no part of a map shows these two */
            rtv = 0;
            break;
        }
    /* fall through */
    default:
        rtv = 1;
        break;
    }
    return rtv;
}

/* The list: the keys, the wheel and the mouse move the cursor. Returns SELECT_...: what the player wants. */
// PC 0x00520250
static int memo_Select(MemoWork *work)
{
    static int tmp_id;                          /* where the cursor was before it moved */
    static int target_x;                        /* this and the next are never read */
    static int target_y;
    static char is_up;
    int rtv = SELECT_NONE;
    int id;
    unsigned int rep = GamePadGetRepForMenu(0);
    sfMenuCmd cmd;
    _sfMenuObj *obj;
    short top_id;
    short cur_id;

    stepPush();
    switch (stepGet()) {
    case LIST_STEP_INIT:
        stepSet(LIST_STEP_WAIT);
        break;
    case LIST_STEP_WAIT:                        /* waits for the player */
        tmp_id = sfMenuGetId(&work->menu);
        work->scroll_dir = 0;
        if (mouseWheelUp() || mouseWheelDown() || (rep & (SF_PAD_UP | SF_PAD_DOWN))) {
            cmd = SF_MENU_INVALID_CMD;
            if (mouseWheelUp() || (rep & SF_PAD_UP)) {
                cmd = SF_MENU_UP;
                is_up = 1;
            } else if (mouseWheelDown() || (rep & SF_PAD_DOWN)) {
                cmd = SF_MENU_DOWN;
                is_up = 0;
            }
            work->scroll_dir = sfMenuHandle(&work->menu, cmd);
            work->memo_id = sfMenuGetId(&work->menu);
            if (work->scroll_dir == 0) {
                obj = sfMenuGetTop(&work->menu);
                top_id = sfMenuObjGetId(obj);
                cur_id = sfMenuGetId(&work->menu);
                cur_id -= top_id;
                if (cur_id >= 0 && cur_id < DISP_NUM) {
                    target_x = LINE_X;
                    target_y = cur_id * LINE_H + LINE_Y + 4;
                }
            }
            stepSet(LIST_STEP_MOVE);
        } else if (mouseMoved()) {
            int i;                              /* PC only: as many steps up or down as lead to the line under the mouse */
            int num;
            int cur, sel;                       /* the line of the cursor, the line under the mouse */
            obj = sfMenuGetTop(&work->menu);
            top_id = sfMenuObjGetId(obj);
            cur_id = sfMenuGetId(&work->menu);
            num = work->memo_num;
            cur_id -= top_id;
            sel = cur = cur_id;
            {
                MouseAreaF area = { (float)LINE_X, (float)LINE_Y, (float)TITLE_W, (float)TITLE_H };
                for (i = 0; i < (num < DISP_NUM ? num : DISP_NUM); i++) {
                    if (mouseInAreaF(&area)) sel = i;
                    area.y += (float)LINE_H;
                }
            }
            if (sel != cur) {
                if (sel > cur) {
                    for (i = 0; i < sel - cur; i++) {
                        is_up = 0;
                        work->scroll_dir = sfMenuHandle(&work->menu, SF_MENU_DOWN);
                    }
                    work->memo_id = sfMenuGetId(&work->menu);
                } else if (sel < cur) {
                    for (i = 0; i < cur - sel; i++) {
                        is_up = 1;
                        work->scroll_dir = sfMenuHandle(&work->menu, SF_MENU_UP);
                    }
                    work->memo_id = sfMenuGetId(&work->menu);
                }
                if (work->scroll_dir == 0) {
                    obj = sfMenuGetTop(&work->menu);
                    top_id = sfMenuObjGetId(obj);
                    cur_id = sfMenuGetId(&work->menu);
                    cur_id -= top_id;
                    if (cur_id >= 0 && cur_id < DISP_NUM) {
                        target_x = LINE_X;
                        target_y = cur_id * LINE_H + LINE_Y + 4;
                    }
                }
                stepSet(LIST_STEP_MOVE);
            }
        } else if (mouseLeftPressed() || GamePadChkTrg(0, PC_KEY_ENTER)) {
            work->memo_id = sfMenuGetId(&work->menu);
            work->memo_file_id = memo_FileIdGet(work->memo_id);
            rtv = SELECT_MEMO;
        } else if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL) || (GamePadGetWork(PC_KEY_MEMO) & sfPadGet(0))) {
            /* BUG (original): for the scrapbook's key it is enough that it is held, here, in memo_DispNothingHandle and in GamePauseSet, which opens
               the scrapbook during play. If the player keeps holding it then, the scrapbook opens and closes again and again. */
            rtv = SELECT_CLOSE;
        } else if (pcMapMemoSwitchEnabled() && GamePadChkTrg(0, KEY_MAP) && CanGoToMap()) {
            rtv = SELECT_MAP;
        }
        memo_InitMenuWork(menu_disp_work, work);
        break;
    case LIST_STEP_MOVE:                        /* the cursor has moved: waits until the list stands, then the new title shakes */
        memo_UpdateMenuWork(menu_disp_work, work);
        if (memo_ScrollWait(work, work->scroll_dir)) {
            id = sfMenuGetId(&work->menu);
            if (id != tmp_id) {
                MenuObjSetBuruCnt(memo_objects, MEMO_NUM, id);
                if (is_up) sfSeSysCallEx(SE_CURSOR);            /* both branches are the same */
                else sfSeSysCallEx(SE_CURSOR);
            }
            work->memo_id = id;
            stepSet(LIST_STEP_WAIT);
        }
        break;
    }
    stepPop();
    return rtv;
}

/* Puts the chosen memo's text for the player's level. Returns 0 if it has none; every memo in the table has one. */
static __forceinline int memo_MesPut(MemoWork *work)
{
    int rtv = 0;

    if (work->memo_id != -1) {
        int id = memo_objects[work->memo_id].table_index;
        switch (GameGetGameLevel()) {
        case 0:
        case GAME_LEVEL_EASY:
            id = memo_mes_tbl[id].mes_id[0];
            break;
        case GAME_LEVEL_NORMAL:
            id = memo_mes_tbl[id].mes_id[1];
            break;
        case GAME_LEVEL_HARD:
        default:
            id = memo_mes_tbl[id].mes_id[2];
            break;
        }
        if (id) {
            sfMessageSetAlpha(ftoi(miscMMFadeStrAlphaRatioGet() * ALPHA_MAX));
            MessageMemoPut(MES_PACK_MEMO, id);
            sfMessageSetAlpha(128);
            rtv = 1;
        }
    }
    return rtv;
}

/* The player reads a memo. Returns 1 when it goes back to the list; the screen is dark then, and EXEC_STEP_FADE_IN brightens it again. */
// PC 0x00520680
static int memo_DispHandle(MemoWork *work)
{
    int rtv = 0;
    _sfMenuObj *obj = sfMenuGetTop(&work->menu);
    short top_id = sfMenuObjGetId(obj);
    int menu_num = work->memo_id - top_id;      /* not used */
    unsigned int trig = sfPadGetTrigger(0);

    stepPush();
    switch (stepGet()) {
    case READ_STEP_LOAD:
        MemoBgDrawFlagOff(work);
        if (work->memo_file_id) {
            sfFileLoadToAddr(work->memo_file_id, game_memory);
            stepUp();
        } else {                                /* never: every memo has a picture */
            stepSet(READ_STEP_TEXT);
        }
        break;
    case READ_STEP_FADE_OUT:
        if (miscMMFade(FADE_SPEED) == FADE_MAX) stepUp();
        break;
    case READ_STEP_LOAD_WAIT:
        if (sfFileWait(1) == 1) {
            MemoBgDrawFlagOn(work);
            stepUp();
        }
        break;
    case READ_STEP_FADE_IN:
        if (miscMMFade(-FADE_SPEED) == 0) stepSet(READ_STEP_TEXT);
        break;
    case READ_STEP_TEXT:
        if (memo_MesPut(work)) stepUp();
        else stepSet(READ_STEP_LEAVE);
        break;
    case READ_STEP_READ:
        if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
            sfSeSysCallEx(SE_CLOSE);
            MessageClear();
            stepSet(READ_STEP_LEAVE);
        } else if (mouseLeftPressed() || GamePadChkTrg(0, KEY_ACTION)) {
            if (MessageMemoNext()) {            /* the next page; 1: that was the last */
                stepSet(READ_STEP_LEAVE);
                sfSeSysCallEx(SE_CLOSE);
            }
        } else if (trig & SF_PAD_R1) {          /* the next memo; on the last one the same again */
            MessageClear();
            sfMenuHandle(&work->menu, SF_MENU_DOWN);
            work->memo_id = sfMenuGetId(&work->menu);
            stepSet(READ_STEP_OTHER);
        } else if (trig & SF_PAD_L1) {          /* the one before */
            MessageClear();
            sfMenuHandle(&work->menu, SF_MENU_UP);
            work->memo_id = sfMenuGetId(&work->menu);
            stepSet(READ_STEP_OTHER);
        } else if (MessageStatusCheck() == MES_STATUS_END) {
            stepSet(READ_STEP_LEAVE);           /* PC_KEY_ENTER turned the last page: MessageHandle does that, without the sound */
        }
        break;
    case READ_STEP_LEAVE:
        if (!work->memo_file_id) {
            rtv = 1;
        } else if (miscMMFade(FADE_SPEED) == FADE_MAX) {
            MemoBgDrawFlagOff(work);
            rtv = 1;
        }
        break;
    case READ_STEP_OTHER:
        if (miscMMFade(FADE_SPEED) == FADE_MAX) {
            sfSeSysCallEx(SE_MEMO_OPEN);
            work->memo_file_id = memo_FileIdGet(work->memo_id);
            memo_UpdateMenuWork(menu_disp_work, work);          /* the list has gone along */
            stepSet(READ_STEP_LOAD);
        }
        break;
    }
    stepPop();
    if (rtv == 1) MemoBgDrawFlagOff(work);
    return rtv;
}

/* He has no memos: the player can only close the scrapbook. Returns NOTHING_... */
// PC 0x00520ae0
static int memo_DispNothingHandle(void)
{
    int rtv = NOTHING_NONE;
    if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL) || (GamePadGetWork(PC_KEY_MEMO) & sfPadGet(0))) rtv = NOTHING_CLOSE;
    else if (pcMapMemoSwitchEnabled() && GamePadChkTrg(0, KEY_MAP) && CanGoToMap()) rtv = NOTHING_MAP;
    return rtv;
}

// PC 0x00520b50
static void memo_DispNothing(void)
{
    sfMessageSetAlpha(ftoi(miscMMFadeStrAlphaRatioGet() * ALPHA_MAX));
    MessagePutAlign(MES_PACK_MEMO, MES_NO_MEMO, sfSysEnvDrawBufferWidth() / 2, sfSysEnvDrawBufferHeight() / 2, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_MIDDLE);
    sfMessageSetAlpha(128);
}

/* Draws nothing: it only looks up the name of the map key's button. On the PC no key leads to the map from here. */
static void disp_mes_goto_map(int x, int y)
{
    int mes_id = miscOptionGetButtonMesId(GamePadGetWork(KEY_MAP));             /* never read */
}

/* Draws a frame of the scrapbook: the page, the picture of the memo, the list. The text of a memo is put by message_handle.c. */
// PC 0x00520bb0
static void memo_BgDraw(MemoWork *work)
{
    sgTexData *tex = sf2dGetTex(MAP_MEMO_TEX, PICT_MEMO_PAGE);
    unsigned int cbp = sf2dGetCBP(MAP_MEMO_TEX, PICT_MEMO_PAGE);

    sgDmaDrawPathWait();
    sf2dSetTexData(&work->bg, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&work->bg, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&work->bg, SF_2D_QUAD);
    if (work->memo_file_id && MemoBgGetDrawFlag(work)) {
        tex = sf2dGetTex(work->memo_file_id, 0);
        cbp = sf2dGetCBP(work->memo_file_id, 0);
        sf2dSetTexData(&work->memo_bg, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&work->memo_bg, SF_2D_QUAD, cbp, 0);
        sf2dDraw(&work->memo_bg, SF_2D_QUAD);
    }
    if (work->menu_disp_flag) memo_DispMenuObjScroll(menu_disp_work, work);
    if (work->memo_num == 0) memo_DispNothing();
    if (CanGoToMap()) {
        if (work->memo_num == 0 || work->menu_disp_flag) disp_mes_goto_map(384, sfSysEnvDrawBufferHeight() - 48);
    }

    /* While the scrapbook closes, the texts are drawn here and not at the end of the frame (GameExecPostdrawOt): the morph bends what is on the
       screen, and they are to be bent with it. */
    if (mes_draw_flag) {
        sgDmaWait(SG_DMA_VIF1);
        sfMessageSetFontTexture();
        sfMessageDraw();
        sfMessageBufferClear();
        sgDmaWait(SG_DMA_VIF1);
    }
    if (StageInfoIsLatterHalf() == 1 && work->morph_flag) miscMapMemoMorphDraw();
    sgDmaDrawPathWait();
}

/* A frame of the scrapbook. Returns MAP_MEMO_OPEN as long as it is open. */
// PC 0x00520cf0
static int memo_Exec(MemoWork *work)
{
    static int goto_map_flag = 0;
    int rtv = MAP_MEMO_OPEN;
    _sfMenuObj *obj = sfMenuGetTop(&work->menu);
    int fade_speed;

    sfMenuObjGetId(obj);
    stepPush();
    switch (stepGet()) {
    case EXEC_STEP_INIT:
        mes_draw_flag = 0;
        work->memo_num = memo_MenuInit(work);
        stepSet(EXEC_STEP_FADE_IN);
    /* fall through */
    case EXEC_STEP_FADE_IN:
        if (miscMMFade(-FADE_SPEED) == 0) {
            MenuObjSetBuruCnt(memo_objects, MEMO_NUM, sfMenuGetId(&work->menu));
            if (work->memo_num == 0) {
                work->menu_disp_flag = 0;
                stepSet(EXEC_STEP_NOTHING);
            } else {
                stepSet(EXEC_STEP_LIST);
                work->menu_disp_flag = 1;
            }
        }
        break;
    case EXEC_STEP_LIST:
        goto_map_flag = 0;
        switch (memo_Select(work)) {
        case SELECT_MEMO:
            sfSeSysCallEx(SE_MEMO_OPEN);
            stepSet(EXEC_STEP_MEMO);
            break;
        case SELECT_CLOSE:
            sfSeSysCallEx(SE_CLOSE);
            stepSet(EXEC_STEP_LEAVE);
            break;
        case SELECT_MAP:
            sfSeSysCallEx(SE_TO_MAP_OR_MEMO);
            goto_map_flag = 1;
            stepSet(EXEC_STEP_LEAVE);
            break;
        }
        break;
    case EXEC_STEP_MEMO:
        goto_map_flag = 0;
        work->menu_disp_flag = 0;
        if (memo_DispHandle(work)) {
            work->menu_disp_flag = 1;
            stepSet(EXEC_STEP_FADE_IN);
        }
        break;
    case EXEC_STEP_NOTHING:
        switch (memo_DispNothingHandle()) {
        case NOTHING_CLOSE:
            sfSeSysCallEx(SE_CLOSE);
            goto_map_flag = 0;
            stepSet(EXEC_STEP_LEAVE);
            break;
        case NOTHING_MAP:
            sfSeSysCallEx(SE_TO_MAP_OR_MEMO);
            goto_map_flag = 1;
            stepSet(EXEC_STEP_LEAVE);
            break;
        }
        break;
    case EXEC_STEP_LEAVE:
        if (goto_map_flag == 0) {               /* always on the PC. The scrapbook goes half as fast as everything else here */
            MessageClear();
            fade_speed = 8;
            work->morph_flag = 1;
            mes_draw_flag = 1;
        } else {
            fade_speed = FADE_SPEED;
            work->morph_flag = 0;
        }
        if (miscMMFade(fade_speed) == FADE_MAX) {
            work->menu_disp_flag = 0;
            if (goto_map_flag) rtv = MAP_MEMO_TO_MAP;
            else rtv = MAP_MEMO_CLOSED;
        }
        break;
    }
    stepPop();
    return rtv;
}

static int memo_Destruct(MemoWork *work)
{
    sfMenuDestruct(&work->menu);
    return 1;
}

// PC 0x00520fd0
void miscMemoInit(void)
{
    memset(&memo_step_work, 0, sizeof(memo_step_work));
    memo_Init(&memo_work);
}

/* A frame of the scrapbook, for miscMapMemoMain. Returns MAP_MEMO_OPEN as long as it is open, and MAP_MEMO_CLOSED one frame after memo_Exec did. */
// PC 0x00521020
int miscMemoMain(void)
{
    static int f_rtv;                           /* what memo_Exec said last */
    int rtv = MAP_MEMO_OPEN;

    stepPush();
    switch (stepGet()) {
    case MAIN_STEP_LOAD:
        if (memo_TexConstruct()) stepUp();
        break;
    case MAIN_STEP_RUN:
        f_rtv = memo_Exec(&memo_work);
        if (f_rtv) stepUp();
        memo_BgDraw(&memo_work);
        break;
    case MAIN_STEP_END:
        memo_Destruct(&memo_work);
        rtv = f_rtv;
        break;
    }
    stepPop();
    return rtv;
}

/* The same for game_pause.c: may the player open the map? */
// PC 0x00521100
int miscMapCanGo(void) { return CanGoToMap(); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
