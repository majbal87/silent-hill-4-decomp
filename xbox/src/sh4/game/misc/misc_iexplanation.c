/* sh4/game/misc/misc_iexplanation.c: the text that explains an item, in a frame. The frame grows out of the item's place to its full size a little
   beside its own place; then it moves the last 16 pixels, and the text fades in.

   It is used in two places. In the item menu, for which the game is paused (game_pause.c), miscItemExplExec_Menu and miscItemExplDisp_Menu are called
   every frame. The item box (misc_itembox.c) calls the same two for an item that Henry carries, and the ..._Box functions for one in the chest. All
   of them share one ItemExplanation. */
#include "game_misc_item.h"
#include "game_message.h"

#define STEP_DEPTH 7
#define APPEAR_TIME 4                           /* frames for each of the two halves: the frame grows, the text fades in */
#define MES_HOLDING_NOTHING 154                 /* "You're not holding anything.", in MES_PACK_COMMON. XBOX: 154 (the PC: 211) */

/* the steps of miscItemExplExec_Menu and miscItemExplExec_Box */
#define EXPL_STEP_INIT   0
#define EXPL_STEP_START  1                      /* the frame is where the item is, and as large */
#define EXPL_STEP_APPEAR 2
#define EXPL_STEP_STAY   3
/* what miscItemExplAppear returns */
#define EXPL_GROWING     0
#define EXPL_TEXT        1                      /* the text fades in */
#define EXPL_DONE        2

enum { EXPL_MENU, EXPL_BOX };                   /* ItemExplanation.type: called from the item menu or from the item box */

typedef struct { GameItem kind; short name; short info; } ItemMessage;          /* texts of MES_PACK_ITEM; name is never read */
typedef struct {
    int dst_cx, dst_cy, dst_w, dst_h;           /* 00 the frame at its full size: middle, width, height */
    int string_alpha;                           /* 10 the text's */
    GameItem item_kind;                         /* 14 */
    int mes_id;                                 /* 18 0: there is no text */
    int pack_id;                                /* 1c */
    int type;                                   /* 20 */
    int timer;                                  /* 24 */
    int disp_flag;                              /* 28 */
    int string_disp;                            /* 2c */
    MiscFrame frame;                            /* 30 */
} ItemExplanation;                              /* 0x74 bytes */

/* XBOX: 41 rows have other text numbers than on the PC: the numbers from 250 upwards are higher by 1 to 8. */
const ItemMessage item_message_table[121] = {
    { ITEM_EMPTY, 0, 1 }, { ITEM_SMALL_BULLET, 2, 3 }, { ITEM_LARGE_BULLET, 6, 7 }, { ITEM_SILVER_BULLET, 10, 11 }, { ITEM_RED_CHRISM, 14, 15 },
    { ITEM_HOLY_CANDLE, 18, 19 }, { ITEM_LOADS_PRAYER, 23, 24 }, { ITEM_FINISHER, 255, 256 }, { ITEM_SAINT_MEDALLION, 27, 28 },
    { ITEM_HEALTH_DRINK, 31, 32 }, { ITEM_AMPLE, 394, 395 }, { ITEM_FIRST_AID_KIT, 35, 36 }, { ITEM_HANDGUN, 39, 40 }, { ITEM_REVOLVER, 41, 42 },
    { ITEM_IRON_PIPE, 45, 46 }, { ITEM_CUTTER_KNIFE, 49, 50 }, { ITEM_METAL_BAT, 53, 54 }, { ITEM_DRIVER, 57, 58 }, { ITEM_DRIVER_BROKEN, 57, 61 },
    { ITEM_SPOON, 65, 66 }, { ITEM_SPOON_BROKEN, 65, 69 }, { ITEM_MID_MASHY, 72, 73 }, { ITEM_MID_MASHY_BROKEN, 72, 76 }, { ITEM_MASHY_IRON, 79, 80 },
    { ITEM_MASHY_IRON_BROKEN, 79, 83 }, { ITEM_MASHY, 86, 87 }, { ITEM_MASHY_BROKEN, 86, 90 }, { ITEM_SPADE_MASHY, 93, 94 },
    { ITEM_SPADE_MASHY_BROKEN, 93, 97 }, { ITEM_MASHY_NIBLICK, 100, 101 }, { ITEM_MASHY_NIBLICK_BROKEN, 100, 104 }, { ITEM_PITCHER, 107, 108 },
    { ITEM_PITCHER_BROKEN, 107, 111 }, { ITEM_NIBLICK, 114, 115 }, { ITEM_NIBLICK_BROKEN, 114, 118 }, { ITEM_PITCHING_WEDGE, 121, 122 },
    { ITEM_PITCHING_WEDGE_BROKEN, 121, 125 }, { ITEM_SAND_WEDGE, 128, 129 }, { ITEM_SAND_WEDGE_BROKEN, 128, 132 }, { ITEM_PUTTER, 135, 136 },
    { ITEM_PUTTER_BROKEN, 135, 139 }, { ITEM_WINE_BOTTLE, 142, 143 }, { ITEM_WINE_BOTTLE_BROKEN, 146, 147 }, { ITEM_SCOOP, 151, 152 },
    { ITEM_RUSTY_HATCHET, 155, 156 }, { ITEM_PICK_OF_DESPAIR, 159, 160 }, { ITEM_STUN_GUN, 163, 164 }, { ITEM_SPRAY, 167, 168 },
    { ITEM_CLUB, 251, 252 }, { ITEM_CHAIN_SAW, 171, 172 }, { ITEM_KEY_OF_LIBERATION, 175, 176 }, { ITEM_COIN_OF_LYNCHSTREETLINE, 177, 178 },
    { ITEM_CHOCOLATE_MILK, 179, 180 }, { ITEM_SHOVEL_WITH_BLOOD_CHARACTER, 181, 182 }, { ITEM_RUSTY_BLOODY_KEY, 183, 184 },
    { ITEM_RED_PAPER_1, 185, 186 }, { ITEM_RED_PAPER_2, 185, 186 }, { ITEM_RED_PAPER_3, 185, 186 }, { ITEM_RED_PAPER_4, 185, 186 },
    { ITEM_RED_PAPER_5, 185, 186 }, { ITEM_RED_PAPER_6, 185, 186 }, { ITEM_TORN_RED_PAPER_1, 197, 198 }, { ITEM_TORN_RED_PAPER_2, 197, 198 },
    { ITEM_TORN_RED_PAPER_MISS, 197, 198 }, { ITEM_KEY_OF_SUPERINTENDANT, 199, 200 }, { ITEM_KEY_ROCKER106, 201, 202 },
    { ITEM_CASSETTE_TAPE, 204, 205 }, { ITEM_KEY_WITH_DOLL, 206, 207 }, { ITEM_CHARM_OF_SUCCUBUS, 208, 209 }, { ITEM_KEY_OF_SICKROOM, 402, 403 },
    { ITEM_RED_ENVELOPE, 214, 215 }, { ITEM_SMALL_KEY, 216, 217 }, { ITEM_CYNTHIAS_PASS, 219, 220 }, { ITEM_OLD_DOLL, 221, 222 },
    { ITEM_MASTER_KEY_TO_APART, 223, 224 }, { ITEM_ARMORIAL_MEDAL, 225, 226 }, { ITEM_PICK_OF_HOPE, 227, 228 }, { ITEM_NAVEL_STRING, 229, 230 },
    { ITEM_ALESSAS_SPEAR, 210, 211 }, { ITEM_DIRTY_ENVELOPE, 0, 0 }, { ITEM_TOY_KEY, 260, 261 }, { ITEM_1SS_COIN_DIRTY, 263, 264 },
    { ITEM_1SS_COIN, 268, 269 }, { ITEM_SB24_KEY, 272, 273 }, { ITEM_HANDLE, 277, 278 }, { ITEM_DOLLS_HEAD, 283, 284 },
    { ITEM_DOLLS_RIGHT_ARM, 289, 290 }, { ITEM_DOLLS_LEFT_ARM, 300, 301 }, { ITEM_DOLLS_RIGHT_LEG, 306, 307 }, { ITEM_DOLLS_LEFT_LEG, 312, 313 },
    { ITEM_UNDERGROUND_KEY, 398, 399 }, { ITEM_PRISONERS_SHIRT, 246, 247 }, { ITEM_BILLIARD_BALL, 318, 319 }, { ITEM_STUFFED_CAT, 324, 325 },
    { ITEM_VOLLEYBALL, 330, 331 }, { ITEM_SMALL_CANDLE_PACKED, 336, 337 }, { ITEM_SMALL_CANDLE, 336, 337 }, { ITEM_GHOSTS_KEY, 342, 343 },
    { ITEM_DIRTY_STONE1, 365, 366 }, { ITEM_DIRTY_STONE2, 365, 366 }, { ITEM_DIRTY_STONE3, 365, 366 }, { ITEM_DIRTY_STONE4, 365, 366 },
    { ITEM_DIRTY_STONE5, 365, 366 }, { ITEM_CHANNELING_STONE1, 370, 371 }, { ITEM_CHANNELING_STONE2, 370, 371 }, { ITEM_CHANNELING_STONE3, 370, 371 },
    { ITEM_CHANNELING_STONE4, 370, 371 }, { ITEM_CHANNELING_STONE5, 370, 371 }, { ITEM_PLATE_OF_TEMPTATION, 345, 346 },
    { ITEM_PLATE_OF_ORIGIN, 350, 351 }, { ITEM_PLATE_OF_SURVEILLANCE, 355, 356 }, { ITEM_PLATE_OF_CHAOS, 360, 361 },
    { ITEM_ALBERT_SPORTS_KEY, 241, 242 }, { ITEM_UNIFORM, 404, 405 }, { ITEM_MZ_UPPER_KEY, 408, 409 }, { ITEM_TRAILER_KEY, 237, 238 },
    { ITEM_HANDBAG, 232, 233 }, { ITEM_SUBMACHINEGUN, 374, 375 }, { ITEM_BLACKJACK, 379, 380 }, { ITEM_HORSEWHIP, 384, 385 },
    { ITEM_CHAIN, 389, 390 },
};
static ItemExplanation explanation;
static struct { int level; int step[STEP_DEPTH]; } local_step_work;

/* steps inside steps, as in misc_map_memo.c */
static __inline void stepPush(void) { local_step_work.level++; }
static __inline void stepPop(void) { local_step_work.level--; }
static __inline int stepGet(void) { return local_step_work.step[local_step_work.level]; }

/* XBOX: a function of its own (in the PC program it went into its callers), the first of this file. */
// XBOX 0x00110630
static void stepSet(int step)
{
    int i;
    local_step_work.step[local_step_work.level] = step;
    for (i = local_step_work.level + 1; i < STEP_DEPTH; i++) local_step_work.step[i] = 0;
}

/* fast at first, then slower */
static __inline float get_ratio(int cnt, int max_cnt)
{
    float t;

    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    t = itof(cnt) / itof(max_cnt) - 1.0f;
    return 1.0f - t * t;
}

/* Returns the number of the text that explains the item, or 0. */
static int miscItemExplGetItemInfoId(GameItem id)
{
    if (id > ITEM_EMPTY && id < ITEM_KIND_MAX) {
        const ItemMessage *m = item_message_table;
        int i;
        for (i = 0; i < sizeof(item_message_table) / sizeof(item_message_table[0]); i++) {
            if (m->kind == id) return m->info;
            m++;
        }
    }
    return 0;
}

/* Darkens the screen behind the explanation. depth: 0 not at all, up to FADE_MAX. */
// XBOX 0x00110660 PC 0x0050ee30
static void miscItemExplFilter(unsigned int depth)
{
    static sf2dQuad filter;
    static int flag = 0;

    if (!flag) {
        sf2dConstruct(&filter, SF_2D_QUAD);
        sf2dQuadSetXYWH(&filter, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&filter, 0x80ffffff, 0x80ffffff, 0x80ffffff, 0x80ffffff);
        sf2dSetPrim(&filter, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetOT(&filter, SF_2D_QUAD, 0x100);
        flag++;
    }
    if (depth > FADE_MAX) depth = FADE_MAX;
    /* XBOX: white, taken away from the picture as far as depth says (the PS2's way: depth is the fixed alpha). The PC version puts depth into
       the quad's color instead. */
    sf2dSetAlpha(&filter, SF_2D_QUAD, SCE_GS_SET_ALPHA(2, 0, 2, 1, depth));
    sf2dAddOT(&filter, SF_2D_QUAD);
}

/* The frame's full size and place. Its upper edge is in the middle of the screen, or, in the item box, 50 pixels above that. */
// XBOX 0x00110730 PC 0x0050ef20
static void miscItemExplRectSet(ItemExplanation *wk, int type)
{
    wk->dst_w = MessageGetWidth() + 16;
    wk->dst_h = MessageGetHeight() + 4;
    wk->dst_cx = sfSysEnvDrawBufferWidth() / 2;
    switch (type) {
    case EXPL_MENU:
        wk->dst_cy = (float)(sfSysEnvDrawBufferHeight() / 2) + wk->dst_h * 0.5f;
        break;
    case EXPL_BOX:
        wk->dst_cy = (float)(sfSysEnvDrawBufferHeight() / 2) - 40.0f + wk->dst_h * 0.5f - 10.0f;
        break;
    }
}

/* Starts the explanation of an item. */
// XBOX 0x001107c0 PC 0x0050efb0
static void miscItemExplWorkInit(ItemExplanation *wk, GameItem item_kind, int type)
{
    wk->item_kind = item_kind;
    wk->mes_id = miscItemExplGetItemInfoId(item_kind);
    wk->pack_id = MES_PACK_ITEM;
    if (item_kind == ITEM_EMPTY && type == EXPL_MENU && !GameItemPossessionNumberAll()) {
        wk->mes_id = MES_HOLDING_NOTHING;
        wk->pack_id = MES_PACK_COMMON;
    }
    wk->type = type;
    wk->timer = 0;
    wk->disp_flag = 0;
    wk->string_disp = 0;
    MessageExplanationSetPos(0, 0x200);         /* below the screen: the text is put only to learn its size */
    MessageSetAlpha(0);
    MessageExplanationPut(wk->pack_id, wk->mes_id);
    miscItemExplRectSet(wk, type);
}

/* One frame of the appearing. src_...: the item's place. Returns EXPL_GROWING, EXPL_TEXT or EXPL_DONE.
   In the names cx0, cx1, cx2 and so on 0 is the item's place, 1 the full size, but 16 pixels below or above the end, on the item's side, 2 the end. */
// XBOX 0x00110850 PC 0x0050f040
static int miscItemExplAppear(ItemExplanation *wk, int src_x, int src_y, int src_w, int src_h)
{
    static float cx1, cy1, w1, h1, cx2, cy2, w2, h2;
    int rtv = 0;
    float rate;
    unsigned int alpha;
    float plate_cx, plate_cy, plate_w, plate_h;
    float cx0 = (float)(src_x + src_w / 2);
    float cy0 = (float)(src_y + src_h / 2);
    float w0 = (float)src_w;
    float h0 = (float)src_h;
    int mes_cx, mes_cy;

    if (wk->timer == 0) {
        cx1 = (float)wk->dst_cx;
        cy1 = (float)wk->dst_cy + (src_y > wk->dst_cy ? 16.0f : -16.0f);
        w1 = (float)wk->dst_w;
        h1 = (float)wk->dst_h;
        cx2 = (float)wk->dst_cx;
        cy2 = (float)wk->dst_cy;
        w2 = (float)wk->dst_w;                  /* w2 and h2 are not used: the size does not change any more */
        h2 = (float)wk->dst_h;
    }

    if (wk->timer <= APPEAR_TIME) {
        rate = get_ratio(wk->timer, APPEAR_TIME);
        plate_cx = cx0 + (cx1 - cx0) * rate;
        plate_cy = cy0 + (cy1 - cy0) * rate;
        plate_w = w0 + (w1 - w0) * rate;
        plate_h = h0 + (h1 - h0) * rate;
        alpha = rate * 96.0f;
        wk->string_alpha = 0;
    } else {
        rate = get_ratio(wk->timer - APPEAR_TIME, APPEAR_TIME);
        plate_cx = cx1 + (cx2 - cx1) * rate;
        plate_cy = cy1 + (cy2 - cy1) * rate;
        plate_w = w1;
        plate_h = h1;
        alpha = 0x60;
        wk->string_alpha = rate * 128.0f;
    }

    /* the alpha has no effect: misc_frame.c draws the lines opaque */
    miscFrameDispOn(&wk->frame);
    miscFrameSetRect(&wk->frame, plate_cx - plate_w / 2.0f, plate_cy - plate_h / 2.0f, plate_w, plate_h);
    miscFrameSetColor(&wk->frame, alpha << 24 | 0x808080);
    mes_cx = plate_cx - (float)(sfSysEnvDrawBufferWidth() / 2);
    mes_cy = plate_cy - (float)(sfSysEnvDrawBufferHeight() / 2);
    MessageExplanationSetPos(mes_cx, mes_cy);

    if (wk->timer > APPEAR_TIME * 2) {
        wk->timer = 0;
        rtv = EXPL_DONE;
    } else if (wk->timer > APPEAR_TIME) {
        rtv = EXPL_TEXT;
    }
    wk->timer++;
    return rtv;
}

/* Puts the text again in every frame, with the alpha of the moment. So only its first page can be seen.
   It has no place of its own on the Xbox: the compiler put it into miscItemExplDisp_Menu (0x110f00), which calls miscFrameGetRect, MessageSetAlpha
   and MessageExplanationPut itself. */
static void miscItemExplStringDisp(ItemExplanation *wk)
{
    float pos[4];

    miscFrameGetRect(pos, &wk->frame);          /* not used */
    MessageSetAlpha(wk->string_alpha);
    if (wk->mes_id) MessageExplanationPut(wk->pack_id, wk->mes_id);
}

// XBOX 0x00110bb0 PC 0x0050f330
void miscItemExplInit(void)
{
    memset(&explanation, 0, sizeof(explanation));
    memset(&local_step_work, 0, sizeof(local_step_work));
    miscFrameConstruct(&explanation.frame);
    miscFrameSetRect(&explanation.frame, 0.0f, 0.0f, 0.0f, 0.0f);
    miscFrameDispOff(&explanation.frame);
}

/* One frame of the explanation of the item that is chosen in the item menu. is_itembox 1: the item box shows the menu, and handles it itself.
   is_force_init 1: begin again, though the choice has not changed. Returns 1 if the player closes it; the item box does not ask for that. */
// XBOX 0x00110c20 PC 0x0050f380
int miscItemExplExec_Menu(int is_itembox, int is_force_init)
{
    static unsigned short pre_sel_id;
    static int filter_depth = 0;
    int rtv = 0;
    ItemExplanation *p = &explanation;
    unsigned short sel_id;
    GameItem item_kind;
    _sfMenuObjRect rect;
    int type;

    if (!is_itembox) {
        miscItemmenuHandle();
        type = EXPL_MENU;
    } else {
        type = EXPL_BOX;
    }
    sel_id = miscItemmenuGetMenuId();
    item_kind = GameItemPossessionKind(sel_id);

    stepPush();
    switch (stepGet()) {
    case EXPL_STEP_INIT:
        pre_sel_id = sel_id;
        miscItemExplWorkInit(p, item_kind, type);
        p->string_disp = 0;
        filter_depth = 0x18;
        miscCursorDispOn();
        stepSet(EXPL_STEP_START);
    /* fall through */
    case EXPL_STEP_START:
        p->disp_flag = 0;
        rect = miscItemmenuGetRect(sel_id);
        if (is_itembox) rect.y += miscItemmenuGetOfsY();
        miscFrameSetRect(&p->frame, (float)rect.x, (float)rect.y, (float)rect.w, (float)rect.h);
        stepSet(EXPL_STEP_APPEAR);
        break;
    case EXPL_STEP_APPEAR:
        p->disp_flag = 1;
        if (p->mes_id) {
            rect = miscItemmenuGetRect(sel_id);
            if (is_itembox) rect.y += miscItemmenuGetOfsY();
            switch (miscItemExplAppear(p, rect.x, rect.y, rect.w, rect.h)) {
            case EXPL_TEXT:
                p->string_disp = 1;
                break;
            case EXPL_DONE:
                stepSet(EXPL_STEP_STAY);
                break;
            }
        } else {
            miscFrameDispOff(&p->frame);
        }
        break;
    case EXPL_STEP_STAY:
        if (p->timer < 8) p->timer++;           /* no effect: nothing reads it in this step */
        break;
    }

    /* another item has been chosen */
    if (sel_id != pre_sel_id || is_force_init) {
        miscItemExplWorkInit(p, item_kind, type);
        p->disp_flag = 0;
        p->string_disp = 0;
        pre_sel_id = sel_id;
        stepSet(EXPL_STEP_START);
    }
    stepPop();

    /* closed: any of these keys */
    if (GamePadChkTrg(0, KEY_CANCEL) || GamePadChkTrg(0, KEY_ITEMINFO) || GamePadChkTrg(0, KEY_ACTION)) {
        MessageClear();
        p->disp_flag = 0;
        filter_depth = 0;
        rtv = 1;
    }
    if (!is_itembox) miscItemExplFilter(filter_depth);
    return rtv;
}

// XBOX 0x00110f00 PC 0x0050f670
void miscItemExplDisp_Menu(void)
{
    ItemExplanation *p = &explanation;

    if (p->disp_flag) {
        if (p->string_disp) miscItemExplStringDisp(p);
        else MessageClear();
        miscFrameDraw(&p->frame);
    }
}

// XBOX 0x00110f80 PC 0x0050f6b0
void miscItemExplDisp_BoxOn(void)
{
    explanation.disp_flag = 1;
    miscFrameDispOn(&explanation.frame);
}

// XBOX 0x00110fa0 PC 0x0050f6d0
void miscItemExplDisp_BoxOff(void)
{
    explanation.disp_flag = 0;
    miscFrameDispOff(&explanation.frame);
}

/* The same for an item in the chest. src_...: the place the frame grows out of. flag 1: begin again. */
// XBOX 0x00110fc0 PC 0x0050f6f0
void miscItemExplExec_Box(GameItem item_kind, float src_x, float src_y, float src_w, float src_h, int flag)
{
    ItemExplanation *p = &explanation;

    if (item_kind == ITEM_EMPTY) return;
    stepPush();
    if (flag == 1) {
        miscItemExplWorkInit(p, item_kind, EXPL_BOX);
        p->disp_flag = 1;
        p->string_disp = 0;
        stepSet(EXPL_STEP_INIT);
    }

    switch (stepGet()) {
    case EXPL_STEP_INIT:
        miscItemExplWorkInit(p, item_kind, EXPL_BOX);
        p->disp_flag = 1;
        stepSet(EXPL_STEP_START);
    /* fall through */
    case EXPL_STEP_START:
        miscFrameSetRect(&p->frame, src_x, src_y, src_w, src_h);
        stepSet(EXPL_STEP_APPEAR);
    /* fall through */
    case EXPL_STEP_APPEAR:
        switch (miscItemExplAppear(p, src_x, src_y, src_w, src_h)) {
        case EXPL_TEXT:
            p->string_disp = 1;
            break;
        case EXPL_DONE:
            stepSet(EXPL_STEP_STAY);
            break;
        }
        break;
    case EXPL_STEP_STAY:
        p->string_disp = 1;
        if (p->timer < 8) p->timer++;           /* no effect here either */
        break;
    }
    stepPop();
}

/* Word for word the same as miscItemExplDisp_Menu. */
void miscItemExplDisp_Box(void)
{
    ItemExplanation *p = &explanation;

    if (p->disp_flag) {
        if (p->string_disp) miscItemExplStringDisp(p);
        else MessageClear();
        miscFrameDraw(&p->frame);
    }
}
void miscItemExplClear(void) {}                 /* empty in the prototype too */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
