/* sh4/game/misc/misc_itembox.c: the screen of the chest in Henry's flat (the game calls it "BOX").

   In the upper half seven of the chest's items stand in a row, the large one in the middle is the chosen one. The row is part of a ring that turns
   to the left and right. There are two rings, one with Henry's weapons and bullets and one with everything else, Eileen's weapons too; only one of
   them is shown. In the lower half stands the item menu with what Henry carries. The cursor is in one of the two halves (ItemBox.active): in the
   chest it takes the chosen item out, in the menu it puts one in.

   ev_cmn_itembox.c opens the screen (miscItemBoxConstruct) and then calls miscItemBoxExec in every frame until it returns 1, and miscItemBoxDraw.
   miscItemBoxHandle is the machine of steps (BOX_...): in BOX_HANDLE it looks at keys and mouse, the others are movements on the screen, which
   end in BOX_HANDLE again (BOX_FADE_OUT closes the screen). The item changes its owner in game_item.c; the ring is only a list of the chest's
   places and is built again (ItemRingInit) when that has happened.

   The functions get the one ItemBox as `wk`, and also use it by its name, item_box. The mouse is the PC version's. */
#include "game_misc_item.h"
#include "game_message.h"
#include "pc_input.h"
#include "game_room.h"
#include "sg_dma.h"
#include "sys_sound.h"
#include <stdlib.h>

#define ICON_NUM 7                              /* items one sees at once */
#define ICON_CENTER (ICON_NUM / 2)
#define ALPHA_MAX 128.0f
#define ICON_X 256.0f                           /* the center of the middle icon */
#define ICON_Y 116.0f
#define ICON_SIZE 96.0f                         /* of the middle one */

/* times in frames */
#define SLIDE_TIME 7                            /* the icons close a gap or make room */
#define FADE_TIME 8                             /* one ring disappears, then the other appears in the same time; also an item's way to the menu */
#define ACTIVE_TIME 8                           /* the cursor's way between the chest and the menu */
#define MES_FADE_TIME 4                         /* the words of the screen appear and disappear */
#define MOVE_TIME 7                             /* the ring turns by one place ... */
#define MOVE_FAST_TIME 3                        /* ... and when the key has been held for FAST_TIME */
#define FAST_TIME 20

#define PAD_LR (SF_PAD_LEFT | SF_PAD_RIGHT)
#define BG_ARC FILE_SNAP_ITEMBOX                /* the files with the textures: the background and the bars behind the words ... */

/* the words, in the common pack of texts (0) */
#define MES_WEAPONS 168                         /* "Weapons" */
#define MES_OTHERS  169                         /* "Others" */
#define MES_BOX     170                         /* "BOX" */
#define MES_PLAYER  171                         /* "PLAYER" */

enum { SE_EXCHANGE = 0x9c9a, SE_ACTIVE = 0x9c9d, SE_ATTR = 0x9ca3 };
enum { ARROW_UP, ARROW_DOWN, ARROW_LEFT, ARROW_RIGHT };
/* ItemBoxIcons.dir: which way the ring turns */
#define RING_NEXT 1                             /* the icons move to the left and the next item is chosen */
#define RING_PREV (-1)                          /* the other way */
/* dir of Slide_Del and Slide_Add: which way the icons move */
#define SLIDE_LEFT  1
#define SLIDE_RIGHT (-1)
enum { FRAME_WEAPON, FRAME_ETC, FRAME_MENU };   /* ItemBox.frame.kind: the line goes round the chest (and ends at a ring's word) or round the menu */

/* ItemBox.step. "Attr" is an item's attribute (GameItemGetAttr), which decides its ring; the prototype's functions have the word in their names */
enum {
    BOX_FADE_IN,
    BOX_HANDLE,                                 /* nothing moves: waits for a key or the mouse */
    BOX_MOVE,                                   /* the ring turns by one place */
    BOX_MOVE_FAST,
    BOX_ATTR_CHG,                               /* the other ring comes */
    BOX_ACTIVE_CHG,                             /* the cursor goes to the other half */
    BOX_TO_MENU,                                /* an item is taken out */
    BOX_FROM_MENU,                              /* an item is put in */
    BOX_FADE_OUT
};
/* what HandleStepFunc returns: the step that is to begin */
enum {
    HANDLE_NONE, HANDLE_ATTR_CHG, HANDLE_MOVE, HANDLE_MOVE_FAST, HANDLE_ACTIVE_CHG, HANDLE_TO_MENU, HANDLE_FROM_MENU, HANDLE_QUIT
};

/* ItemBox.s_step: every step begins at 0. The steps of ActiveChange */
#define ACTIVE_STEP_BEGIN  0
#define ACTIVE_STEP_TARGET 1                    /* from where to where */
#define ACTIVE_STEP_MOVE   2
/* of BoxToPossession */
#define TO_MENU_STEP_BEGIN 0                    /* the menu makes room for the item */
#define TO_MENU_STEP_MOVE  1
#define TO_MENU_STEP_CLOSE 2                    /* the icons close the gap */
/* of PossessionToBox */
#define FROM_MENU_STEP_BEGIN 0
#define FROM_MENU_STEP_PLACE 1                  /* finds the place in the ring; the chest gets the item */
#define FROM_MENU_STEP_MOVE  2
#define FROM_MENU_STEP_ROOM  3                  /* the icons make room */
/* of MoveStepFunc */
#define MOVE_STEP_BEGIN 0
#define MOVE_STEP_MOVE  1
/* of AttrChgStepFunc */
#define ATTR_STEP_BEGIN  0
#define ATTR_STEP_CHANGE 1

/* one place of the ring */
typedef struct _IconRing {
    GameItem kind;                              /* 0 ITEM_EMPTY: nothing there; then box_number means nothing either (it is 0) */
    short box_number;                           /* 4 its place in the chest */
    short buf_id;                               /* 6 its place in ItemRing.buf. ItemRingInit takes them in order: ring_head has 1, the next one 2 ... */
    struct _IconRing *next, *prev;              /* 8 next is the one to the right */
} _IconRing;                                    /* 0x10 bytes */

typedef struct {
    _IconRing *free_head;                       /* 000 a ring too, of those not in use */
    _IconRing *ring_head;                       /* 004 the first item of the chest's order */
    _IconRing *sel;                             /* 008 in the middle: the chosen one */
    _IconRing *start;                           /* 00c the leftmost one seen */
    _IconRing buf[ITEM_BOX_MAX];                /* 010 */
    int num;                                    /* 890 places in the ring: at least ICON_NUM, empty ones count too */
} ItemRing;                                     /* 0x894 bytes */

typedef struct {
    int max_item;                               /* 000 not used */
    short cur_id;                               /* 004 not used */
    short target_id;                            /* 006 the place in the menu the item will go to */
    ItemRing icon_ring;                         /* 008 */
    int dir;                                    /* 89c RING_NEXT or RING_PREV */
    int is_weapon;                              /* 8a0 1: the ring of the weapons is shown */
} ItemBoxIcons;                                 /* 0x8a4 bytes */

typedef struct { float x, y, w, h; } ItemBoxRect;                               /* x and y are its center */
typedef struct { ItemBoxRect cur; int timer; } ItemBoxCursor;                   /* timer is counted and never read */

typedef struct {
    sf2dQuad img;                               /* 00 */
    float base_x, base_y;                       /* 78 */
    int draw_flag;                              /* 80 */
    int dir;                                    /* 84 ARROW_... */
    int timer;                                  /* 88 */
} ItemBoxArrow;                                 /* 0x90 bytes */

typedef struct { short x, y; } FramePos;

typedef struct {
    ItemBoxIcons box;                           /* 000 */
    ItemBoxCursor cursor;                       /* 8a4 */
    ItemBoxArrow arrow[3];                      /* 8b8 left, right, up */
    sfObj *bg;                                  /* a68 not used */
    struct { int timer; unsigned char step, index, count; } howtouse;           /* a6c set to 0 and never read */
    int active;                                 /* a74 ACTIVE_... */
    int disp_flag;                              /* a78 never read */
    int step;                                   /* a7c BOX_... */
    int s_step;                                 /* a80 the step within the step */
    int timer;                                  /* a84 frames since the movement began */
    struct { int kind; int timer; } frame;      /* a88 the line round the active half; it grows with the timer */
    struct { float ratio; int timer; } mes_fade;                /* a90 how visible the words are, 0 to 1 */
    unsigned char end_ok;                       /* a98 1: the screen can be closed */
    unsigned char is_box_to_possession_end;     /* a99 1: BOX_TO_MENU is over, Henry has the item; the menu's own movement waits for it */
} ItemBox;                                      /* 0xaa0 bytes */

/* PC only: where the mouse can click, in pixels of the 512 x 448 picture; x and y are the top left corner.
   side_area: the left neighbor of the middle item, then the three items to the right of it.
   BUG (original): the first of them lies 31 pixels too far to the left (the icon goes from x 135 to 202), the others 2 to 12 to the right. A click
   on the right half of the left neighbor does nothing, except on the arrow there, and a click on the right half of the item beyond it counts for the
   neighbor (unless the word of the other ring lies there, which is asked for first). */
static __declspec(align(16)) MouseAreaF center_area = { 208.0f, 68.0f, 96.0f, 96.0f };
static MouseAreaF side_area[4] = {
    { 104.0f, 68.0f, 67.2f, 96.0f }, { 312.0f, 68.0f, 67.2f, 96.0f }, { 387.2f, 68.0f, 47.039997f, 96.0f }, { 442.24f, 68.0f, 32.927998f, 96.0f },
};
/* the two words on the left: weapons, others */
static MouseAreaF attr_area[2] = { { 0.0f, 72.0f, 152.0f, 32.0f }, { 0.0f, 112.0f, 152.0f, 32.0f } };
static MouseAreaF up_arrow_area = { 244.0f, 32.0f, 24.0f, 24.0f };              /* never read: the arrow upwards does not react to the mouse */
static MouseAreaF arrow_area[2] = { { 176.0f, 104.0f, 24.0f, 24.0f }, { 312.0f, 104.0f, 24.0f, 24.0f } };
/* the two halves of the screen */
static MouseAreaF box_area = { 0.0f, 32.0f, 512.0f, 250.0f };
static MouseAreaF menu_area = { 0.0f, 288.0f, 512.0f, 100.0f };

static ItemBox item_box;

/* The nine places of the row. 1 to 7 are the icons one sees: icon_img[i] stands at place i + 1, the middle is 4. 0 and 8 lie outside of them and are
   invisible (alpha 0): there an icon comes from or goes to. */
static ItemBoxRect pos_tbl[9];
static float alpha_tbl[9];
MiscItemIcon dummy_icon_img;                    /* an eighth icon, for the one that comes in at the edge, and for the rest of a pile */
MiscItemIcon icon_img[ICON_NUM];

/* ---------------------------------------------------------------- the mouse (PC only) */

// PC 0x0050f8d0
static int pcMouseCenter(void)
{
    int rtv = 0;
    MouseAreaF area = center_area;
    if (mouseInAreaF(&area) && mouseLeftPressed()) rtv = 1;
    return rtv;
}

/* Returns 1 for a click on the word of the ring that is not shown. */
// PC 0x0050f930
static int pcMouseAttr(void)
{
    MouseAreaF weapon = attr_area[0];
    MouseAreaF etc = attr_area[1];
    int rtv = 0;

    if (item_box.box.is_weapon) {
        if (mouseInAreaF(&etc) && mouseLeftPressed()) rtv = 1;
    } else {
        if (mouseInAreaF(&weapon) && mouseLeftPressed()) rtv = 1;
    }
    return rtv;
}

/* Returns by how many places the ring has to turn to bring the item under the mouse to the middle: -1, 1, 2 or 3; 0: there is none. The mouse's button
   is not asked for. */
// PC 0x0050f9e0
static int pcMouseSide(void)
{
    int rtv = 0;
    int i;

    for (i = 1; i < 5; i++) {
        MouseAreaF area = side_area[i - 1];
        if (mouseInAreaF(&area)) rtv = i;
    }
    if (rtv) {
        switch (rtv) {                          /* from the area's number, 1 to 4, to the number of places */
        case 1:
            rtv = -1;
            break;
        case 2:
            rtv = 1;
            break;
        case 3:
            rtv = 2;
            break;
        case 4:
            rtv = 3;
            break;
        }
    }
    return rtv;
}

/* the mouse is on the left arrow: RING_PREV, on the right one: RING_NEXT; 0: on none */
// PC 0x0050fa90
static int pcMouseArrow(void)
{
    int rtv = 0;
    MouseAreaF left = arrow_area[0];
    MouseAreaF right = arrow_area[1];

    if (mouseInAreaF(&left)) rtv = RING_PREV;
    else if (mouseInAreaF(&right)) rtv = RING_NEXT;
    return rtv;
}

// PC 0x0050fb20
static int pcMouseMenu(void)
{
    int rtv = 0;
    MouseAreaF area = menu_area;
    if (mouseInAreaF(&area) && mouseLeftPressed()) rtv = 1;
    return rtv;
}

// PC 0x0050fb80
static int pcMouseBox(void)
{
    int rtv = 0;
    MouseAreaF area = box_area;
    if (mouseInAreaF(&area) && mouseLeftPressed()) rtv = 1;
    return rtv;
}

/* Returns the number of the area under the mouse, -1 if there is none. For the item menu (miscItemmenuHandle). */
// PC 0x0050fbe0
int pcMouseRectNo(_sfMenuObjRect *rect, int num)
{
    int i;
    int rtv = -1;
    _sfMenuObjRect r = *rect;

    for (i = 0; i < num; i++) {
        if (mouseInArea(&r)) rtv = i;
        r = *r.next;
    }
    return rtv;
}

/* ---------------------------------------------------------------- small things */

/* called once, when the program starts; without effect, because miscItemBoxConstruct sets end_ok to 0 */
// PC 0x0050fc50
void pcItemBoxEnd(void) { item_box.end_ok = 1; }

// PC 0x0050fc60
int miscItemBoxGetActive(void) { return item_box.active; }

/* STAND-IN (docs/stand-ins.md): the developers' get_ratio calls some small inline function here; which one is not known. MATCH: without a call in it,
   miscItemBoxDrawBox_BoxToMenu comes out differently. */
static __inline float ratio_square(float t) { return t * t; }

/* cnt as a part of max_cnt, 0 to 1, squared: slow at first, then faster. */
// PC 0x0050fc70
static float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    t = (float)cnt / max_cnt;
    return ratio_square(t);
}

static float get_ratio_linear(int cnt, int max_cnt)
{
    float t;
    if (cnt < 0) return 0.0f;
    if (cnt > max_cnt) return 1.0f;
    t = (float)cnt / max_cnt;
    return t;
}

/* These two return 1 when they are done. */
// PC 0x0050fca0
static int MesFadeIn(void)
{
    item_box.mes_fade.ratio = get_ratio(item_box.mes_fade.timer, MES_FADE_TIME);
    if (item_box.mes_fade.timer >= MES_FADE_TIME) {
        item_box.mes_fade.timer = 0;
        return 1;
    }
    item_box.mes_fade.timer++;
    return 0;
}

// PC 0x0050fd00
static int MesFadeOut(void)
{
    item_box.mes_fade.ratio = 1.0f - get_ratio(item_box.mes_fade.timer, MES_FADE_TIME);
    if (item_box.mes_fade.timer >= MES_FADE_TIME) {
        item_box.mes_fade.timer = 0;
        return 1;
    }
    item_box.mes_fade.timer++;
    return 0;
}

/* ---------------------------------------------------------------- the places of the row, and the ring */

/* Fills pos_tbl from the middle to both sides, each place seven tenths as large as the one before. */
// PC 0x0050fd60
static void MakePositionTable()
{
    int i;
    float w = ICON_SIZE;
    float h = ICON_SIZE;
    float margin = 8.0f;

    pos_tbl[4].x = ICON_X;
    pos_tbl[4].y = ICON_Y;
    pos_tbl[4].w = ICON_SIZE;
    pos_tbl[4].h = ICON_SIZE;
    for (i = 3; i >= 0; i--) {
        int n;
        w *= 0.7f;
        h *= 0.7f;
        margin *= 0.7f;
        pos_tbl[i].w = w;
        pos_tbl[i].h = h;
        pos_tbl[i].x = pos_tbl[i + 1].x - pos_tbl[i + 1].w / 2.0f - w / 2.0f - margin;
        pos_tbl[i].y = ICON_Y;
        n = 8 - i;
        pos_tbl[n].w = w;
        pos_tbl[n].h = h;
        pos_tbl[n].x = pos_tbl[n - 1].x + pos_tbl[n - 1].w / 2.0f + w / 2.0f + margin;
        pos_tbl[n].y = ICON_Y;
    }
}

/* falls with the square of the distance n from the middle */
static float calc_alpha(int n, int max)
{
    float ratio = 1.0f - 1.0f / (max * max) * (n * n);
    return ALPHA_MAX * ratio;
}

// PC 0x0050fe30
static void MakeAlphaTable(int item_num)
{
    int i;
    int n0 = (ICON_NUM + 2) / 2;
    float alpha;
    int n;

    alpha_tbl[n0] = (float)ftoi(ALPHA_MAX);
    for (i = n0 - 1; i >= 0; i--) {
        alpha = calc_alpha(n0 - i, n0);
        if (i == 0) alpha = 0.0f;
        alpha_tbl[i] = (float)ftoi(alpha);
        n = n0 * 2 - i;
        alpha_tbl[n] = (float)ftoi(alpha);
    }
}

/* puts p at the end of the ring, before head. mng is not used */
static void RingAdd(ItemRing *mng, _IconRing *head, _IconRing *p)
{
    head->prev->next = p;
    p->prev = head->prev;
    p->next = head;
    head->prev = p;
}

static void RingDel(_IconRing *p)
{
    p->next->prev = p->prev;
    p->prev->next = p->next;
    p->next = 0;
    p->prev = 0;
    p->kind = ITEM_EMPTY;
}

/* all of buf becomes the ring of the free ones; its head is buf[0] */
// PC 0x0050fed0
static void MakeFreeRing(ItemRing *mng)
{
    int i;
    _IconRing *p;

    memset(mng, 0, sizeof(*mng));
    p = mng->buf;
    mng->free_head = p;
    mng->free_head->next = p;
    mng->free_head->prev = p;
    mng->free_head->kind = ITEM_EMPTY;
    mng->free_head->box_number = -1;
    p = &mng->buf[1];
    for (i = 1; i < ITEM_BOX_MAX; i++) {
        p->buf_id = i;
        RingAdd(mng, mng->free_head, p);
        p++;
    }
}

/* Takes the free one behind the head, so buf[1], buf[2] ... in this order, and the head itself last. */
static _IconRing *RingBufAlloc(ItemRing *mng)
{
    _IconRing *rtv;

    /* MATCH: free_head is read at each use, not once into a local */
    if (mng->free_head->next != mng->free_head) {
        rtv = mng->free_head->next;
        RingDel(rtv);
    } else {
        rtv = mng->free_head;
        mng->free_head = 0;
        rtv->next = 0;
        rtv->prev = 0;
        rtv->kind = ITEM_EMPTY;
    }
    return rtv;
}

/* Builds the ring out of what lies in the chest, weapons or the rest, in the chest's order. If there are fewer than seven, empty places follow. */
// PC 0x00510030
static void MakeItemRing(ItemBoxIcons *bwk)
{
    ItemRing *mng = &bwk->icon_ring;
    int i;

    mng->ring_head = 0;
    mng->num = 0;
    for (i = 0; i < GameItemBoxNumberAll(); i++) {
        GameItem kind = GameItemBoxKind(i);

        /* while the dolls haunt the flat, the doll is not to be seen in the chest */
        if (PhenomGetStatus(PHENOM_DOLL) == PHENOM_STAT_ON && kind == ITEM_OLD_DOLL) continue;

        if ((bwk->is_weapon == 1 && GameItemGetAttr(kind) == ITEM_ATTR_WEAPON)
            || (bwk->is_weapon == 0 && GameItemGetAttr(kind) != ITEM_ATTR_WEAPON)) {
            _IconRing *buf = RingBufAlloc(mng);
            if (buf) {
                buf->kind = kind;
                buf->box_number = i;
                if (mng->num == 0) {
                    mng->ring_head = buf;
                    mng->ring_head->next = buf;
                    mng->ring_head->prev = buf;
                } else {
                    RingAdd(mng, mng->ring_head, buf);
                }
                mng->num++;
            }
        }
    }

    if (mng->num < ICON_NUM) {
        int add_num = ICON_NUM - mng->num;
        if (add_num) {
            for (i = 0; i < add_num; i++) {
                _IconRing *buf = RingBufAlloc(mng);
                if (buf) {
                    buf->kind = ITEM_EMPTY;
                    if (mng->num == 0) {
                        mng->ring_head = buf;
                        mng->ring_head->next = buf;
                        mng->ring_head->prev = buf;
                    } else {
                        RingAdd(mng, mng->ring_head, buf);
                    }
                    mng->num++;
                }
            }
        }
    }
}

/* Builds the shown ring again. The first item of the chest's order comes to the middle. */
// PC 0x00510190
static void ItemRingInit(ItemBox *wk)
{
    int i;
    ItemRing *mng = &wk->box.icon_ring;
    int num;

    MakeFreeRing(mng);
    MakeItemRing(&wk->box);
    mng->sel = mng->ring_head;
    mng->start = mng->sel;
    num = ICON_NUM;
    if (mng->num < ICON_NUM) num = mng->num;    /* never: MakeItemRing fills up to ICON_NUM */
    for (i = 0; i < num / 2; i++) mng->start = mng->start->prev;
    MakePositionTable(mng->num);                /* it takes no argument */
    MakeAlphaTable(mng->num);
}

/* turns the ring by one place, see ItemBoxIcons.dir; without any movement on the screen */
// PC 0x005101f0
static void ItemRingRoll(ItemRing *mng, int dir)
{
    if (dir == RING_NEXT) {
        mng->sel = mng->sel->next;
        mng->start = mng->start->next;
    } else if (dir == RING_PREV) {
        mng->sel = mng->sel->prev;
        mng->start = mng->start->prev;
    }
}

/* Returns how many places the head of the ring is to the right of the leftmost icon. */
static int ItemRingCountHeadN(ItemRing *mng)
{
    int rtv = 0;
    int i;
    _IconRing *b = mng->start;

    for (i = 0; i < mng->num; i++) {
        if (mng->ring_head == b) {
            rtv = i;
            break;
        }
        b = b->next;
    }
    return rtv;
}

/* Returns the place where a new item belongs in the chest's order, counted from the head of the ring (0). Behind others of its kind. */
// PC 0x00510220
static int ItemRingCountAddNth(ItemRing *mng, GameItem kind)
{
    int i = 0;                                  /* MATCH: the value is needed, though the loop sets it again */
    _IconRing *buf = mng->ring_head;

    for (i = 0; i < mng->num; i++) {
        if (buf->kind == ITEM_EMPTY) break;
        if (GameItemSearchTidyIndex(buf->kind) > GameItemSearchTidyIndex(kind)) return i;
        buf = buf->next;
    }
    return i;
}

/* ---------------------------------------------------------------- setting up: icons, arrows, background, cursor */

/* The icons have no size yet. They get their places from miscItemBoxDrawBox_Rest, in the first frame of BOX_HANDLE. */
// PC 0x00510270
static void IconImgConstruct(ItemBox *wk)
{
    int i;
    MiscItemIcon *img = icon_img;
    _IconRing *ir = wk->box.icon_ring.ring_head;

    for (i = 0; i < ICON_NUM; i++) {
        ItemIconConstruct(img, 0.0f, 0.0f, 0.0f, 0.0f);
        iconSetKind(img, ir->kind);
        iconSetNumber(img, GameItemBoxNumber(ir->box_number));
        iconSetDurability(img, GameItemBoxDurabilityByNum(ir->box_number));
        iconFlagOn(img, ITEM_ICON_DISP);
        iconSetSize(img, ICON_SIZE_LARGE);
        iconFlagOff(img, ITEM_ICON_EQUIP);
        iconFlagOff(img, ITEM_ICON_NUMBER);
        iconSetBuruTimer(img, 0);
        img->is_menu = 0;
        img->item_index = ir->box_number;
        ir = ir->next;
        img++;
    }

    ItemIconConstruct(&dummy_icon_img, 0.0f, 0.0f, 0.0f, 0.0f);
    iconSetKind(&dummy_icon_img, ITEM_EMPTY);
    iconSetNumber(&dummy_icon_img, -1);
    dummy_icon_img.durability = 0.0f;
    iconSetSize(&dummy_icon_img, ICON_SIZE_LARGE);
    iconFlagOff(&dummy_icon_img, ITEM_ICON_DISP);
    iconFlagOff(&dummy_icon_img, ITEM_ICON_EQUIP);
    iconFlagOff(&dummy_icon_img, ITEM_ICON_NUMBER);
    iconSetBuruTimer(&dummy_icon_img, 0);
    dummy_icon_img.is_menu = 0;
    dummy_icon_img.item_index = 0;
}

static void ArrowDispOn(ItemBox *wk)
{
    int i;
    ItemBoxArrow *a = wk->arrow;

    for (i = 0; i < 3; i++) {
        a->draw_flag = 1;
        a++;
    }
}

static void ArrowDispOff(ItemBox *wk)
{
    int i;
    ItemBoxArrow *a = wk->arrow;

    for (i = 0; i < 3; i++) {
        a->draw_flag = 0;
        a++;
    }
}

/* Each arrow moves outwards and shrinks to nothing within 20 frames, then it starts again. */
// PC 0x00510390
static void ArrowDraw(ItemBox *wk)
{
    int i;
    ItemBoxArrow *a = wk->arrow;

    for (i = 0; i < 3; i++) {
        if (a->draw_flag) {
            sgTexData *tex = sf2dGetTex(MISC_PARTS_TEX, 0);
            unsigned int cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
            float x, y, scale;

            if (a->timer > 20) a->timer = 0;
            switch (a->dir) {
            case ARROW_RIGHT:
                x = a->base_x + a->timer;
                y = a->base_y;
                break;
            case ARROW_LEFT:
                x = a->base_x - a->timer;
                y = a->base_y;
                break;
            case ARROW_UP:
                x = a->base_x;
                y = a->base_y - a->timer / 2;
                break;
            case ARROW_DOWN:
                x = a->base_x;
                y = a->base_y + a->timer / 2;
                break;
            }

            scale = 1.0f - a->timer * 0.05f;
            sf2dQuadSetXY(&a->img, x, y);
            sf2dQuadSetScaleX(&a->img, scale);
            sf2dQuadSetScaleY(&a->img, scale);
            sf2dSetTexData(&a->img, SF_2D_QUAD, tex, 1, 0);
            sf2dSetClutData(&a->img, SF_2D_QUAD, cbp, 4);
            sf2dDraw(&a->img, SF_2D_QUAD);
            a->timer++;
        }
        a++;
    }
}

// PC 0x00510510
static void ArrowConstruct(ItemBox *wk)
{
    int i;
    ItemBoxArrow *a = wk->arrow;

    for (i = 0; i < 3; i++) {
        a->timer = 0;
        sf2dConstruct(&a->img, SF_2D_QUAD);
        switch (i) {
        case 0:
            a->dir = ARROW_LEFT;
            a->base_x = 188.0f;
            a->base_y = ICON_Y;
            break;
        case 1:
            a->dir = ARROW_RIGHT;
            a->base_x = 324.0f;
            a->base_y = ICON_Y;
            break;
        case 2:
            a->dir = ARROW_UP;
            a->base_x = 256.0f;
            a->base_y = 44.0f;
            break;
        }

        sf2dQuadSetXYWH(&a->img, a->base_x, a->base_y, 24.0f, 24.0f);
        sf2dQuadSetColor(&a->img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dSetPrim(&a->img, SF_2D_QUAD, PRIM_TEXTURE);
        switch (a->dir) {
        case ARROW_UP:
            sf2dQuadSetUV(&a->img, 80, 232, 104, 256);
            break;
        case ARROW_DOWN:                        /* never: there is no such arrow */
            sf2dQuadSetUV(&a->img, 104, 232, 128, 256);
            break;
        case ARROW_LEFT:
            sf2dQuadSetUV(&a->img, 152, 232, 176, 256);
            break;
        case ARROW_RIGHT:
            sf2dQuadSetUV(&a->img, 128, 232, 152, 256);
            break;
        }

        sf2dQuadSetOffsetXY(&a->img, 12, 12);
        sf2dSetPrim(&a->img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&a->img, SF_2D_QUAD, ALPHA_MIX_80);
        a++;
    }
}

// PC 0x00510680
static void BgDraw(void)
{
    static sf2dQuad img;
    static int flag = 0;
    sgTexData *tex = sf2dGetTex(BG_ARC, 0);
    unsigned int cbp = sf2dGetCBP(BG_ARC, 0);

    if (!flag) {
        flag++;
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 0, 0, 512, 448);
    }
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&img, SF_2D_QUAD);
}

/* the cursor's color for an item's attribute, as in misc_itemmenu.c: gray for an empty place, red for Henry's weapons and bullets, green for the
   rest */
static __inline unsigned int GetAttrCol(int attr)
{
    unsigned int rtv;
    if (attr == ITEM_ATTR_UNKNOWN) rtv = 0x80505050;
    else if (attr == ITEM_ATTR_WEAPON) rtv = 0x8004047b;
    else rtv = 0x8004641b;
    return rtv;
}

// PC 0x00510780
static void miscItemBoxCursorSetRect(ItemBox *wk, ItemBoxRect rect)
{
    ItemBoxCursor *c = &wk->cursor;
    c->cur = rect;
    miscCursorSetXYWH(c->cur.x, c->cur.y, c->cur.w, c->cur.h);
}

/* the cursor starts on the chosen item of the menu */
// PC 0x005107c0
static void CursorConstruct(ItemBox *wk)
{
    ItemBoxCursor *c = &wk->cursor;
    int menu_id = miscItemmenuGetMenuId();
    GameItem kind = GameItemPossessionKind(menu_id);
    _sfMenuObjRect rect = miscItemmenuGetRect(menu_id);
    unsigned int col = GetAttrCol(GameItemGetAttr(kind));

    miscCursorConstruct();
    c->cur.x = (float)rect.x + (float)rect.w / 2.0f;
    c->cur.y = (float)rect.y + (float)rect.h / 2.0f;
    c->cur.w = (float)rect.w;
    c->cur.h = (float)rect.h;
    miscCursorSetXYWH(c->cur.x, c->cur.y, c->cur.w, c->cur.h);
    miscCursorSetColor(col);
}

static void CursorDestruct(void) {}

/* The chest opens: with the ring of the weapons, and with the cursor in the menu, which stands 32 pixels higher than usual. */
// PC 0x005108a0
void miscItemBoxConstruct(void)
{
    item_box.active = ACTIVE_MENU;
    item_box.disp_flag = 1;
    item_box.box.is_weapon = 1;
    item_box.step = BOX_FADE_IN;
    item_box.s_step = 0;
    item_box.timer = 0;
    item_box.end_ok = 0;
    item_box.frame.kind = FRAME_MENU;
    item_box.frame.timer = 0;
    item_box.howtouse.timer = 0;
    item_box.howtouse.index = 0;
    item_box.howtouse.step = 0;
    item_box.howtouse.count = 0;

    miscItemmenuSetOfsY(-32);
    miscItemmenuDispNotActive();
    GameItemBoxTidy();
    ItemRingInit(&item_box);
    ArrowConstruct(&item_box);
    ArrowDispOff(&item_box);
    IconImgConstruct(&item_box);
    miscItemExplInit();
    CursorConstruct(&item_box);
    item_box.mes_fade.timer = 0;
    item_box.mes_fade.ratio = 0.0f;
}

// PC 0x00510970
void miscItemBoxDestruct(void)
{
    miscItemmenuSetDefaultOfsY();
    miscItemExplClear();
    CursorDestruct();
}

/* The words that explain the chosen item. flag 1: the item is a new one, they appear from the start. */
// PC 0x00510980
static void miscItemBoxExplanationDisp(ItemBox *wk, int flag)
{
    if (wk->active == ACTIVE_BOX) {
        miscItemExplExec_Box(wk->box.icon_ring.sel->kind, 208.0f, 68.0f, 96.0f, 96.0f, flag);           /* they grow out of the middle icon */
        miscItemExplDisp_Box();
    } else {
        miscItemExplExec_Menu(1, flag);
        miscItemExplDisp_Menu();
    }
}

/* a color between src (ratio 0) and dst (1) */
// PC 0x005109d0
static unsigned int ColLerp(unsigned int src, unsigned int dst, float ratio)
{
    unsigned int rtv = 0;
    int s, d, i;

    for (i = 3; i >= 0; i--) {
        s = src >> i * 8 & 0xff;
        d = dst >> i * 8 & 0xff;
        rtv |= ftoi((float)s + (float)(d - s) * ratio) << i * 8;
    }
    return rtv;
}

/* ---------------------------------------------------------------- the movements of the icons. They only set how an icon looks in this frame; the
   ring itself is changed by the steps below */

/* An icon on its way from one place of the row to another (0 to 8). If the chest is not active, it is half as bright. */
// PC 0x00510a30
static void OneItemSlide(MiscItemIcon *img, int from, int to, float ratio, int is_active)
{
    ItemBoxRect *src = &pos_tbl[from];
    ItemBoxRect *dst = &pos_tbl[to];
    float *alpha_s = &alpha_tbl[from];
    float *alpha_d = &alpha_tbl[to];
    float alpha;
    unsigned int col, a, rgb;
    sgVec4 s, d, vec;

    s[0] = src->x;
    s[1] = src->y;
    s[2] = src->w;
    s[3] = src->h;
    d[0] = dst->x;
    d[1] = dst->y;
    d[2] = dst->w;
    d[3] = dst->h;
    sgVectorLerp(vec, s, d, ratio);

    alpha = *alpha_s + (*alpha_d - *alpha_s) * ratio;
    a = ftoi(alpha);
    rgb = a;
    if (!is_active) rgb >>= 1;
    col = a << 24 | rgb << 16 | rgb << 8 | rgb;
    iconSetXYWH(img, vec[0], vec[1], vec[2], vec[3]);
    ItemIconSetColor(img, col);
}

/* One frame of closing the gap in the middle, after its item has left. dir SLIDE_LEFT: the icons on the right move to the left, SLIDE_RIGHT:
   those on the left move to the right. Icon i goes from place i + 1 to i or i + 2. del_index is always ICON_CENTER; cnt goes from 1 to
   SLIDE_TIME.
   In a ring of just seven places the movement goes on beyond the edge: an icon that leaves the row on one side comes in on the other
   (dummy_icon_img), and so on up to an empty place or, with SLIDE_LEFT, the head of the ring. In a longer ring nothing comes in:
   the icon at the edge is just there when the ring has been built again. */
// PC 0x00510b70
static void Slide_Del(ItemBoxIcons *bw, int del_index, int dir, int cnt)
{
    _IconRing *ir;
    _IconRing *head = bw->icon_ring.ring_head;
    MiscItemIcon *img;
    int i, from, to;
    float ratio = get_ratio(cnt, SLIDE_TIME);
    int item_num = bw->icon_ring.num;

    iconFlagOff(&dummy_icon_img, ITEM_ICON_DISP);
    if (dir == SLIDE_LEFT) {
        /* right of the gap */
        ir = bw->icon_ring.start;
        for (i = 0; i < del_index + 1; i++) ir = ir->next;
        img = &icon_img[del_index + 1];
        for (i = del_index + 1; i < ICON_NUM; i++) {
            if (item_num <= ICON_NUM && ir == head) return;
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = from - 1;
            OneItemSlide(img, from, to, ratio, 1);
            ir = ir->next;
            img++;
        }
        if (bw->icon_ring.num > ICON_NUM) return;

        /* The leftmost item comes in on the right. BUG (original): also if it is the head of the ring and stays where it is (seven items, the fourth
           is taken out); then a second, faint picture of it appears at the right edge for a moment. */
        img = &dummy_icon_img;
        ir = bw->icon_ring.start;
        if (ir->kind != ITEM_EMPTY) {
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            OneItemSlide(img, 8, 7, ratio, 1);
            if (cnt >= SLIDE_TIME) iconFlagOff(img, ITEM_ICON_DISP);
            else iconFlagOn(img, ITEM_ICON_DISP);
        }

        /* left of the gap */
        ir = bw->icon_ring.start;
        img = icon_img;
        for (i = 0; i < del_index; i++) {
            if (item_num <= ICON_NUM && ir == head) return;
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = from - 1;
            OneItemSlide(img, from, to, ratio, 1);
            ir = ir->next;
            img++;
        }
    } else {
        /* left of the gap */
        ir = bw->icon_ring.start;
        for (i = 0; i < del_index - 1; i++) ir = ir->next;
        img = &icon_img[del_index - 1];
        for (i = del_index - 1; i >= 0; i--) {
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = i + 2;
            OneItemSlide(img, from, to, ratio, 1);
            ir = ir->prev;
            img--;
        }
        if (bw->icon_ring.num > ICON_NUM) return;

        /* the rightmost item comes in on the left */
        img = &dummy_icon_img;
        ir = bw->icon_ring.start->prev;
        if (ir->kind != ITEM_EMPTY) {
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            OneItemSlide(img, 0, 1, ratio, 1);
            if (cnt >= SLIDE_TIME) iconFlagOff(img, ITEM_ICON_DISP);
            else iconFlagOn(img, ITEM_ICON_DISP);
        }

        /* right of the gap */
        ir = bw->icon_ring.start->prev;
        img = &icon_img[ICON_NUM - 1];
        for (i = ICON_NUM - 1; i > del_index; i--) {
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = i + 2;
            OneItemSlide(img, from, to, ratio, 1);
            ir = ir->prev;
            img--;
        }
    }
}

/* One frame of making room for a new item: the icon add_index (0 to 6) and those to the right of it move one place to the right, up to an empty place.
   item_num: how many of the seven places are in use, counted from the head of the ring; if not all are, an icon that leaves the row on the right
   comes in on the left. The new item itself is not shown yet, the ring does not have it. */
// PC 0x00510e60
static void Slide_Add(ItemBoxIcons *bw, int add_index, int item_num, int dir, int cnt)
{
    _IconRing *ir;
    MiscItemIcon *img;
    int i, from, to;
    float ratio = get_ratio(cnt, SLIDE_TIME);

    iconFlagOff(&dummy_icon_img, ITEM_ICON_DISP);
    if (dir == SLIDE_LEFT) {                    /* never: PossessionToBox always passes SLIDE_RIGHT */
        ir = bw->icon_ring.start;
        for (i = 0; i < add_index - 1; i++) ir = ir->next;
        img = &icon_img[add_index - 1];
        for (i = add_index - 1; i >= 0; i--) {
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = i;
            OneItemSlide(img, from, to, ratio, 0);
            ir = ir->prev;
            img--;
        }
    } else {
        ir = bw->icon_ring.start;
        for (i = 0; i < add_index; i++) ir = ir->next;
        img = &icon_img[add_index];
        for (i = add_index; i < ICON_NUM; i++) {
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = i + 2;
            OneItemSlide(img, from, to, ratio, 0);
            ir = ir->next;
            img++;
        }
        if (item_num >= ICON_NUM) return;

        img = &dummy_icon_img;
        ir = bw->icon_ring.start->prev;
        if (ir->kind != ITEM_EMPTY) {
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            OneItemSlide(img, 0, 1, ratio, 0);
            if (cnt >= SLIDE_TIME) iconFlagOff(img, ITEM_ICON_DISP);
            else iconFlagOn(img, ITEM_ICON_DISP);
        }

        ir = bw->icon_ring.start;
        img = icon_img;
        for (i = 0; i < add_index; i++) {
            if (ir->kind == ITEM_EMPTY) return;
            iconSetKind(img, ir->kind);
            img->item_index = ir->box_number;
            from = i + 1;
            to = i + 2;
            OneItemSlide(img, from, to, ratio, 0);
            ir = ir->next;
            img++;
        }
    }
}

/* The item in the middle shakes for a moment ("buruburu"). */
static void CenterItemBuruburuGo(void)
{
    MiscItemIcon *icon = &icon_img[ICON_CENTER];

    if (icon->kind != ITEM_EMPTY) {
        int time = rand() % 3 + 6;
        iconSetBuruMode(icon, 1);
        iconSetBuruTimer(icon, time);
    }
}

/* The row while nothing moves: every icon at its place, with what the chest has there. Only the one in the middle shows its number. */
// PC 0x00511050
static void miscItemBoxDrawBox_Rest(ItemBoxIcons *bw, int is_active)
{
    int i;
    MiscItemIcon *img = icon_img;
    _IconRing *ir = bw->icon_ring.start;
    ItemBoxRect *pos;
    float *alpha;
    int num = bw->icon_ring.num < ICON_NUM ? bw->icon_ring.num : ICON_NUM;

    pos = &pos_tbl[1];
    alpha = &alpha_tbl[1];
    for (i = 0; i < num; i++) {
        unsigned char a = ftoi(*alpha);
        unsigned char rgb = a;
        unsigned int col;
        if (!is_active) rgb >>= 1;
        col = a << 24 | rgb << 16 | rgb << 8 | rgb;
        iconSetXYWH(img, pos->x, pos->y, pos->w, pos->h);
        iconSetKind(img, ir->kind);
        iconSetNumber(img, GameItemBoxNumber(ir->box_number));
        iconSetDurability(img, GameItemBoxDurabilityByNum(ir->box_number));
        img->item_index = ir->box_number;
        ItemIconSetColor(img, col);

        if (i != num / 2) {
            iconSetBuruMode(img, 0);
            iconSetBuruTimer(img, 0);
            iconFlagOff(img, ITEM_ICON_NUMBER);
        } else {
            iconFlagOn(img, ITEM_ICON_NUMBER);
        }
        pos++;
        alpha++;
        img++;
        ir = ir->next;
    }
}

/* The same, but numbers and wear stay as they were. PossessionToBox needs it so: there the item is in the chest already, and the box_number of the
   old ring may point to other items. */
// PC 0x005111f0
static void miscItemBoxDrawBox_Rest2(ItemBoxIcons *bw, int is_active)
{
    int i;
    MiscItemIcon *img = icon_img;
    _IconRing *ir = bw->icon_ring.start;
    ItemBoxRect *pos;
    float *alpha;
    int num = bw->icon_ring.num < ICON_NUM ? bw->icon_ring.num : ICON_NUM;

    pos = &pos_tbl[1];
    alpha = &alpha_tbl[1];
    for (i = 0; i < num; i++) {
        unsigned char a = ftoi(*alpha);
        unsigned char rgb = a;
        unsigned int col;
        if (!is_active) rgb >>= 1;
        col = a << 24 | rgb << 16 | rgb << 8 | rgb;
        iconSetXYWH(img, pos->x, pos->y, pos->w, pos->h);
        iconSetKind(img, ir->kind);
        ItemIconSetColor(img, col);
        pos++;
        alpha++;
        img++;
        ir = ir->next;
    }
}

/* the ring turns by one place, in the direction bw->dir; roll_cnt: how long it takes */
// PC 0x00511320
static void miscItemBoxDrawBox_Move(ItemBoxIcons *bw, int is_active, int roll_cnt)
{
    int i;
    MiscItemIcon *img = icon_img;
    int from, to, dmy_from, dmy_to;
    _IconRing *ir = bw->icon_ring.start;
    float ratio = get_ratio(item_box.timer, roll_cnt);

    if (bw->dir == RING_NEXT) {
        ir = ir->next->next->next->next->next->next->next;                      /* ICON_NUM places on */
        from = 1;
        to = 0;
        dmy_from = 8;
        dmy_to = 7;
    } else {
        ir = ir->prev;
        from = 1;
        to = 2;
        dmy_from = 0;
        dmy_to = 1;
    }

    for (i = 0; i < ICON_NUM; i++) {
        OneItemSlide(img, from + i, to + i, ratio, 1);
        img++;
    }

    /* the item that comes in at the edge */
    iconSetKind(&dummy_icon_img, ir->kind);
    iconSetNumber(&dummy_icon_img, GameItemBoxNumber(ir->box_number));
    iconSetDurability(&dummy_icon_img, GameItemBoxDurabilityByNum(ir->box_number));
    dummy_icon_img.item_index = ir->box_number;
    OneItemSlide(&dummy_icon_img, dmy_from, dmy_to, ratio, 1);
    if (item_box.timer >= roll_cnt) iconFlagOff(&dummy_icon_img, ITEM_ICON_DISP);
    else iconFlagOn(&dummy_icon_img, ITEM_ICON_DISP);
}

/* One ring sinks and disappears, the other one comes from above. ItemAttrChange exchanges the rings in between, at FADE_TIME. No numbers are shown. */
// PC 0x00511480
static void miscItemBoxDrawBox_AttrChg(ItemBoxIcons *bw, int is_active)
{
    int i;
    MiscItemIcon *img = icon_img;
    _IconRing *ir = bw->icon_ring.start;
    ItemBoxRect *pos;
    float *alpha;
    int num;
    int cnt = item_box.timer;
    float ratio;
    float fade_ratio = 1.0f;
    float move_y_ratio = 1.0f;
    int sign;
    int is_ring_initialized = 0;

    num = bw->icon_ring.num < ICON_NUM ? bw->icon_ring.num : ICON_NUM;
    pos = &pos_tbl[1];
    alpha = &alpha_tbl[1];
    if (cnt <= FADE_TIME) {
        ratio = get_ratio(cnt, FADE_TIME);
        sign = -1;
        fade_ratio = 1.0f - ratio;
        move_y_ratio = ratio;
    } else if (cnt <= FADE_TIME * 2) {
        cnt -= FADE_TIME;
        ratio = get_ratio(cnt, FADE_TIME);
        fade_ratio = ratio;
        sign = 1;
        move_y_ratio = 1.0f - ratio;
        is_ring_initialized = 1;
    }

    for (i = 0; i < num; i++) {
        float move_len = pos->h;
        unsigned char a = ftoi(*alpha * fade_ratio);
        unsigned char rgb = a;
        unsigned int col;
        if (!is_active) rgb >>= 1;
        col = a << 24 | rgb << 16 | rgb << 8 | rgb;
        iconSetXYWH(img, pos->x, pos->y - sign * move_len * move_y_ratio, pos->w, pos->h);
        iconSetKind(img, ir->kind);
        if (is_ring_initialized) {
            iconSetNumber(img, GameItemBoxNumber(ir->box_number));              /* without effect: it is set to -1 below */
            iconSetDurability(img, GameItemBoxDurabilityByNum(ir->box_number));
        }
        img->item_index = ir->box_number;
        ItemIconSetColor(img, col);
        iconSetNumber(img, -1);
        iconSetBuruMode(img, 0);
        iconSetBuruTimer(img, 0);
        pos++;
        alpha++;
        img++;
        ir = ir->next;
    }

    /* never reached: the timer goes up to FADE_TIME * 2, and then cnt is FADE_TIME */
    if (cnt >= FADE_TIME * 2) {
        ir = bw->icon_ring.start;
        img = icon_img;
        for (i = 0; i < num; i++) {
            iconSetNumber(img, GameItemBoxNumber(ir->box_number));
            ir = ir->next;
            img++;
        }
    }
}

/* The item in the middle flies down to its place in the menu. Henry takes no more of a pile than one find has (GameItemGetDefaultNum); if there are
   more, dummy_icon_img shows the rest in the middle. Its number is set but not drawn: it never gets the flag ITEM_ICON_NUMBER. */
// PC 0x00511740
static void miscItemBoxDrawBox_BoxToMenu(ItemBoxIcons *bw)
{
    int i;
    MiscItemIcon *img = icon_img;
    _IconRing *ir = bw->icon_ring.start;
    ItemBoxRect *pos;
    float *alpha;
    int num = bw->icon_ring.num < ICON_NUM ? bw->icon_ring.num : ICON_NUM;

    pos = &pos_tbl[1];
    alpha = &alpha_tbl[1];
    for (i = 0; i < num; i++) {
        float x = pos->x;
        float y = pos->y;
        float w = pos->w;
        float h = pos->h;
        unsigned int col;
        unsigned char a = ftoi(*alpha);
        col = a << 24 | a << 16 | a << 8 | a;

        if (i == num / 2) {
            float ratio = get_ratio(item_box.timer, FADE_TIME);
            _sfMenuObjRect r = miscItemmenuGetRect(bw->target_id);
            col = ColLerp(0x80808080, 0x80404040, ratio);
            x += ((float)r.x + (float)r.w / 2.0f - x) * ratio;
            y += ((float)r.y + (float)r.h / 2.0f - y) * ratio;
            w += ((float)r.w - w) * ratio;
            h += ((float)r.h - h) * ratio;
            iconSetNumber(img, -1);
        } else {
            iconSetNumber(img, GameItemBoxNumber(ir->box_number));
        }
        iconSetKind(img, ir->kind);
        img->item_index = ir->box_number;
        ItemIconSetColor(img, col);

        if (i == num / 2 && GameItemIsConsume(ir->kind)) {
            int n = GameItemBoxNumber(ir->box_number);
            int def_n = GameItemGetDefaultNum(ir->kind);
            if (n - def_n > 0) {
                iconFlagOn(&dummy_icon_img, ITEM_ICON_DISP);
                iconSetXYWH(&dummy_icon_img, pos->x, pos->y, pos->w, pos->h);
                iconSetNumber(&dummy_icon_img, n - def_n);
                iconSetKind(&dummy_icon_img, ir->kind);
                dummy_icon_img.item_index = ir->box_number;
                ItemIconSetColor(&dummy_icon_img, 0x80808080);
            }
        }

        iconSetXYWH(img, x, y, w, h);
        pos++;
        alpha++;
        img++;
        ir = ir->next;
    }
}

/* ---------------------------------------------------------------- the steps of miscItemBoxHandle. They return 1 when they are over */

/* BOX_ACTIVE_CHG: the cursor goes from the chest to the menu or back. The colors it gets on the way are not seen, see ItemAttrChange. */
// PC 0x00511aa0
static int ActiveChange(ItemBox *wk)
{
    static float src_x, src_y, src_w, src_h, dst_x, dst_y, dst_w, dst_h;
    static unsigned int src_col, dst_col;
    int rtv = 0;
    float ratio;
    unsigned int col;
    int menu_id;
    _sfMenuObjRect rect;
    ItemBoxRect cursor_target;
    GameItem kind_menu, kind_box;

    switch (item_box.s_step) {
    case ACTIVE_STEP_BEGIN:                     /* the line begins to grow round the other half */
        sfSeSysCallEx(SE_ACTIVE);
        item_box.s_step++;
        switch (wk->active) {
        case ACTIVE_BOX:
            item_box.frame.kind = FRAME_MENU;
            item_box.frame.timer = 0;
            break;
        case ACTIVE_MENU:
            if (wk->box.is_weapon) {
                item_box.frame.kind = FRAME_WEAPON;
                item_box.frame.timer = 0;
            } else {
                item_box.frame.kind = FRAME_ETC;
                item_box.frame.timer = 0;
            }
            break;
        }
    /* fall through */
    case ACTIVE_STEP_TARGET:                    /* from where to where */
        menu_id = miscItemmenuGetMenuId();
        kind_menu = GameItemPossessionKind(menu_id);
        kind_box = wk->box.icon_ring.sel->kind;
        rect = miscItemmenuGetRect(menu_id);
        if (wk->active == ACTIVE_BOX) {
            src_x = ICON_X;
            src_y = ICON_Y;
            src_w = ICON_SIZE;
            src_h = ICON_SIZE;
            src_col = GetAttrCol(GameItemGetAttr(kind_box));
            dst_x = (float)rect.x + (float)rect.w / 2.0f;
            dst_y = (float)rect.y + (float)rect.h / 2.0f;
            dst_w = (float)rect.w;
            dst_h = (float)rect.h;
            dst_col = GetAttrCol(GameItemGetAttr(kind_menu));
        } else {
            miscItemmenuDispNotActive();
            dst_x = ICON_X;
            dst_y = ICON_Y;
            dst_w = ICON_SIZE;
            dst_h = ICON_SIZE;
            dst_col = GetAttrCol(GameItemGetAttr(kind_box));
            src_x = (float)rect.x + (float)rect.w / 2.0f;
            src_y = (float)rect.y + (float)rect.h / 2.0f;
            src_w = (float)rect.w;
            src_h = (float)rect.h;
            src_col = GetAttrCol(GameItemGetAttr(kind_menu));
        }
        item_box.s_step++;
    /* fall through */
    case ACTIVE_STEP_MOVE:                      /* on the way */
        ratio = get_ratio(item_box.timer, ACTIVE_TIME);
        cursor_target.x = src_x + (dst_x - src_x) * ratio;
        cursor_target.y = src_y + (dst_y - src_y) * ratio;
        cursor_target.w = src_w + (dst_w - src_w) * ratio;
        cursor_target.h = src_h + (dst_h - src_h) * ratio;
        col = ColLerp(src_col, dst_col, ratio);
        miscCursorSetColor(col);
        miscItemBoxCursorSetRect(wk, cursor_target);
        break;
    }

    if (item_box.timer >= ACTIVE_TIME) {        /* it has arrived */
        wk->active = wk->active == ACTIVE_BOX;  /* the other one of the two */
        switch (wk->active) {
        case ACTIVE_BOX:
            miscItemmenuDispNotActive();
            ArrowDispOn(wk);
            miscItemBoxExplanationDisp(wk, 1);
            CenterItemBuruburuGo();
            break;
        case ACTIVE_MENU:
            miscItemmenuDispActive();
            ArrowDispOff(wk);
            miscItemmenuForceBuruburuGo();
            miscItemBoxExplanationDisp(wk, 1);
            break;
        }
        rtv = 1;
    }

    miscItemBoxDrawBox_Rest2(&wk->box, 0);
    item_box.timer++;
    return rtv;
}

static int unused_108eb50[2] = { 0 };           /* ORDER: 8 bytes that nothing in the program uses (docs/evidence.md) */

/* BOX_TO_MENU: the item in the middle goes to the menu, then the icons close the gap. Henry gets the item only at the end.
   -1, if there is nothing in the middle, is never returned: HandleStepFunc does not begin the step then. */
// PC 0x00511ec0
static int BoxToPossession(ItemBox *wk)
{
    static int sel_buf_id, dir, box_sum = 0;    /* sel_buf_id: the number (buf_id) of the place that is to be chosen; dir: see Slide_Del */
    static char tmp_box[8];                     /* filled and never read */
    int rtv = 0;
    int cnt = item_box.timer;
    GameItem kind = wk->box.icon_ring.sel->kind;

    wk->is_box_to_possession_end = 0;
    if (kind == ITEM_EMPTY) {
        rtv = -1;
    } else {
        switch (item_box.s_step) {
        case TO_MENU_STEP_BEGIN:                /* begin; the menu makes room for the item */
            sel_buf_id = wk->box.icon_ring.sel->buf_id;
            sfSeSysCallEx(SE_EXCHANGE);
            box_sum = GameItemBoxNumberAll();
            miscItemmenuBoxToMenu(kind);
            item_box.s_step++;
        /* fall through */
        case TO_MENU_STEP_MOVE:                 /* on its way */
            if (cnt >= FADE_TIME) {             /* it has arrived: from which side is the gap to be closed? */
                GameItem next_item = wk->box.icon_ring.sel->next->kind;
                GameItem prev_item = wk->box.icon_ring.sel->prev->kind;
                _IconRing *s;
                int i;

                /* how many stay in the chest */
                int result = GameItemBoxNumber(wk->box.icon_ring.sel->box_number) - GameItemGetDefaultNum(wk->box.icon_ring.sel->kind);

                if (result > 0) {               /* some do: there is no gap */
                    rtv = 1;
                } else if (next_item != ITEM_EMPTY) {
                    s = wk->box.icon_ring.start;
                    dir = SLIDE_LEFT;
                } else if (prev_item != ITEM_EMPTY) {
                    s = wk->box.icon_ring.start->prev;
                    dir = SLIDE_RIGHT;
                } else {                        /* it was the only item of the ring */
                    rtv = 1;
                }

                if (rtv == 0) {
                    for (i = 0; i < sizeof(tmp_box); i++) {
                        tmp_box[i] = s->kind;
                        s = s->next;
                    }
                    item_box.s_step++;
                }
            }
            miscItemBoxDrawBox_BoxToMenu(&wk->box);
            break;
        case TO_MENU_STEP_CLOSE:                /* the gap closes */
            cnt -= FADE_TIME;
            Slide_Del(&wk->box, ICON_CENTER, dir, cnt);
            if (cnt >= SLIDE_TIME) rtv = 1;
            break;
        }
    }
    item_box.timer++;

    if (rtv) {
        GameItemBoxToPossession(wk->box.icon_ring.sel->box_number);

        /* If a place of the chest has become free, the ring is built again, and its places get new numbers from 1 on. When the right side has moved
           up, the next item now has the number of the one taken out; if that was the last of a ring of more than seven, the first one follows. If it
           was the last of just seven, the new empty place gets its number, and nothing is in the middle. When the left side has moved up, it is
           the number before. */
        if (box_sum != GameItemBoxNumberAll()) {
            ItemRingInit(wk);
            if (dir == SLIDE_LEFT) {
                if (sel_buf_id == wk->box.icon_ring.num + 1) sel_buf_id = 1;
            } else {
                sel_buf_id--;
                if (sel_buf_id == 0) sel_buf_id = 1;
            }
            while (wk->box.icon_ring.sel->buf_id != sel_buf_id) ItemRingRoll(&wk->box.icon_ring, RING_NEXT);
        }
        miscItemmenuReflectPossession();
        miscItemBoxExplanationDisp(wk, 1);
        iconFlagOff(&dummy_icon_img, ITEM_ICON_DISP);
        wk->is_box_to_possession_end = 1;
    }
    return rtv;
}

// PC 0x005120e0
int miscItemBoxIsBoxToMenuEnd(void) { return item_box.is_box_to_possession_end; }

static void ItemAttrChange(ItemBox *wk, int cnt);

/* BOX_FROM_MENU: the menu's item goes into the chest. If it belongs to the other ring, that one comes; else the icons make room for it.
   The chest has the item from the first frame on, the ring only after ItemRingInit.

   add_index    where the item belongs in the ring, counted from its head (0)
   head_index   where the head is, counted from the leftmost icon
   total_index  so the item's place on the screen: 0 to 6 are the icons, 3 is the middle, from 7 on it is out of sight
   item_num     how many places from the head on are in use, up to 7
   sel_buf_id   the number of the place in the middle; at the end, of the one that is to be there */
// PC 0x00513290
static int PossessionToBox(ItemBox *wk)
{
    static int sel_buf_id, add_index, total_index, dir, ring_init_flag = 0, item_num = 0, slide_flag;
    static unsigned char is_attr_change = 0;    /* the item belongs to the other ring */
    static int menu_id, head_index;
    static GameItem kind;
    int rtv = 0;
    int i;
    int cnt = item_box.timer;

    switch (item_box.s_step) {
    case FROM_MENU_STEP_BEGIN:
        sel_buf_id = wk->box.icon_ring.sel->buf_id;
        sfSeSysCallEx(SE_EXCHANGE);
        item_box.s_step++;
    /* fall through */
    case FROM_MENU_STEP_PLACE:
        menu_id = miscItemmenuGetMenuId();
        kind = GameItemPossessionKind(menu_id);
        ring_init_flag = 0;
        slide_flag = 0;

        if ((wk->box.is_weapon == 1 && GameItemGetAttr(kind) == ITEM_ATTR_WEAPON)
            || (wk->box.is_weapon == 0 && GameItemGetAttr(kind) != ITEM_ATTR_WEAPON)) {
            _IconRing *ir = wk->box.icon_ring.ring_head;
            int num;
            ring_init_flag = 1;
            add_index = ItemRingCountAddNth(&wk->box.icon_ring, kind);
            num = wk->box.icon_ring.num;
            head_index = ItemRingCountHeadN(&wk->box.icon_ring);
            total_index = add_index + head_index;                               /* the places go round: % num below */
            for (item_num = 0; item_num < ICON_NUM; item_num++) {
                if (ir->kind == ITEM_EMPTY) break;
                ir = ir->next;
            }

            dir = SLIDE_RIGHT;                  /* it gets no other value */
            if (kind != ITEM_SAINT_MEDALLION && GameItemIsConsume(kind) && GameItemBoxNumberSum(kind) > 0) {
                slide_flag = 0;                 /* it is put on the pile that is there */
            } else if (num == ICON_NUM && item_num < ICON_NUM) {                /* there are empty places: the whole ring is in sight */
                total_index %= wk->box.icon_ring.num;
                slide_flag = 1;
                if (total_index <= 5) dir = SLIDE_RIGHT;
            } else {
                total_index %= wk->box.icon_ring.num;
                if (total_index >= 0 && total_index < ICON_NUM) {
                    dir = SLIDE_RIGHT;
                    slide_flag = 1;
                    if (add_index == ICON_NUM || total_index < head_index) head_index++;     /* not read any more */
                }
            }
            is_attr_change = 0;
        } else {
            is_attr_change = 1;
        }

        /* without effect: GameItemBoxIsAbleToMerge is about bullets that are in the chest already, and for those slide_flag is 0 */
        if (slide_flag && GameItemBoxIsAbleToMerge(menu_id)) slide_flag = 0;
        miscItemmenuMenuToBox(menu_id);
        item_box.s_step++;
    /* fall through */
    case FROM_MENU_STEP_MOVE:                   /* the menu shows how the item goes; that takes as long as the change of the rings */
        if (is_attr_change) {
            ItemAttrChange(wk, cnt);
            miscItemBoxDrawBox_AttrChg(&wk->box, 0);
        } else {
            miscItemBoxDrawBox_Rest2(&wk->box, 0);
        }
        if (cnt >= FADE_TIME * 2) {
            if (slide_flag) item_box.s_step++;
            else rtv = 1;
        }
        break;
    case FROM_MENU_STEP_ROOM:                   /* the icons make room */
        cnt -= FADE_TIME * 2;
        Slide_Add(&wk->box, total_index, item_num, dir, cnt);
        if (cnt >= SLIDE_TIME) rtv = 1;
        break;
    }
    item_box.timer++;

    if (rtv && ring_init_flag) {
        int box_num = wk->box.icon_ring.num;    /* how many items the ring had until now */

        if (box_num == ICON_NUM) {
            _IconRing *ir = wk->box.icon_ring.start;
            box_num = 0;
            for (i = 0; i < ICON_NUM; i++) {
                if (ir->kind != ITEM_EMPTY) box_num++;
                ir = ir->next;
            }
        }

        /* The ring is built again, and its places are numbered from 1 on. Which number has to be in the middle?
           The new item came into the middle: sel_buf_id already is its number, except at the end of the ring, where the head had been in the middle.
           It came to the left: the icon left of the middle has moved into the middle, so the number before (of the first one: the last number;
           with fewer than seven items it stays 1).
           It came to the right or out of sight: the same number.
           BUG (original): this forgets that the new item has a number too. If it comes before the chosen one in the order of the chest (and not
           into the middle; with fewer than seven items, not to the right of it either), the numbers behind it are higher by one, and sel_buf_id is
           one too low: after the movement the whole row jumps one place to the right, and another item is chosen. The same happens in three more cases:
           - it came to the left, the head was in the middle, and seven or more were in the ring (box_num is the old number);
           - it came to the left, the head was not in the middle, and an empty place stopped the movement before the middle;
           - it was put on a pile, and both this pile and the head are among the two leftmost icons. Nothing has moved then. */
        ItemRingInit(wk);
        if (dir == SLIDE_RIGHT) {
            if (total_index == ICON_CENTER) {
                if (add_index + 1 == wk->box.icon_ring.num) sel_buf_id = add_index + 1;
            } else if (total_index < ICON_CENTER) {
                sel_buf_id--;
                if (sel_buf_id == 0) {
                    if (box_num < ICON_NUM) sel_buf_id = 1;
                    else sel_buf_id = box_num;
                }
            }
        }
        while (wk->box.icon_ring.sel->buf_id != sel_buf_id) ItemRingRoll(&wk->box.icon_ring, RING_NEXT);
    }
    return rtv;
}

/* From one ring to the other: exchanges them at FADE_TIME. The cursor is to go from red to green or back on the way (EIL_WEAPON stands for the whole
   other ring). BUG (original): one never sees that, because miscItemmenuUpdate_Box gives the cursor another color before it is drawn. */
// PC 0x005120f0
static void ItemAttrChange(ItemBox *wk, int cnt)
{
    static unsigned int src_col, dst_col;
    float ratio = get_ratio(cnt, FADE_TIME * 2);

    if (cnt == 0 || cnt == FADE_TIME) {
        if (cnt == 0) {
            if (wk->box.is_weapon) {
                src_col = GetAttrCol(ITEM_ATTR_WEAPON);
                dst_col = GetAttrCol(ITEM_ATTR_EIL_WEAPON);
            } else {
                src_col = GetAttrCol(ITEM_ATTR_EIL_WEAPON);
                dst_col = GetAttrCol(ITEM_ATTR_WEAPON);
            }
        } else if (cnt == FADE_TIME) {
            wk->box.is_weapon ^= 1;
            ItemRingInit(wk);
        }
    }
    miscCursorSetColor(ColLerp(src_col, dst_col, ratio));
}

/* PC only: 1 while ItemmenuHandle calls miscItemmenuHandle. Only then does the menu's cursor follow the mouse, so never outside of this screen. */
static int mouse_ok = 0;                        /* ORDER: keep its name and place (docs/evidence.md) */

// PC 0x005121a0
int pcItemBoxMouseOk(void) { return mouse_ok; }

static int is_handlestep_switch_ok(void) { return miscCursorIsActDone(); }

/* The cursor is in the menu: moves it, and returns 1 if its item is to go into the chest. A click does that wherever the mouse is, except
   in the chest's half (pcMouseBox). Refused are an empty place, the weapon that Eileen holds, and what the chest has no room for (Eileen's
   weapons are not tested for that). */
// PC 0x005121b0
static int ItemmenuHandle(ItemBox *wk)
{
    static int pre_id = 0;
    int rtv = 0;
    int menu_id = miscItemmenuGetMenuId();
    ItemBoxRect rect;

    if (menu_id != pre_id) {
        pre_id = menu_id;
        item_box.cursor.timer = 0;
        miscCursorSetTimer(0);
    }
    miscCursorSetColor(GetAttrCol(GameItemGetAttr(GameItemPossessionKind(menu_id))));
    if (mouseLeftPressed() || GamePadChkTrg(0, PC_KEY_ENTER)) {
        GameItem kind = GameItemPossessionKind(menu_id);
        if (kind == ITEM_EMPTY) {
            sfSeSysCallEx(SE_REFUSED);
            rtv = 0;
        } else if (GameItemIsEileensWeapon(kind)) {
            EileenArmsTypeNo arm = EileenCurrentEquipArms();
            GameItem eil_weapon = miscItemmenuEileenArmToGameItem(arm);
            if (kind == eil_weapon) {
                sfSeSysCallEx(SE_REFUSED);
                rtv = 0;
            } else {
                rtv = 1;
            }
        } else {
            int poss_n;

            GameItemBoxNumberSum(kind);         /* the result is not used */
            poss_n = GameItemPossessionNumber(menu_id);
            if (GameItemCheckBoxFull(kind, poss_n) == 1) {
                sfSeSysCallEx(SE_REFUSED);
                rtv = 0;
            } else {
                /* he takes the medallion off if it is the one he wears */
                if (kind == ITEM_SAINT_MEDALLION && GameItemIsEquipSaintMedallion() && menu_id == GameItemGetEquipedSaintMedallionNumber())
                    GameItemSaintMedallionUnequip();
                rtv = 1;
            }
        }
    }

    mouse_ok = 1;
    miscItemmenuHandle();
    rect.x = (float)(menu_id * 48 + 41);
    rect.y = 352.0f;
    rect.w = 48.0f;
    rect.h = 48.0f;
    mouse_ok = 0;
    miscItemBoxCursorSetRect(wk, rect);
    return rtv;
}

/* BOX_HANDLE: nothing is moving. Looks at the keys and the mouse and returns what is to be done, HANDLE_...
   pad_cnt: for how many frames left or right has been held.
     always: cancel or the right mouse button closes the screen
     in the chest: decide or a click on the middle takes the item out; up or a click on the other word brings the other ring; left, right, a click on
     an item or holding an arrow turns the ring; down or a click below goes to the menu
     in the menu: up or a click above goes to the chest; the rest is done by ItemmenuHandle */
// PC 0x00512330
static int HandleStepFunc(ItemBox *wk, unsigned int pad_cnt)
{
    static int init_flag = 0, pre_menu_id;
    int rtv = HANDLE_NONE;
    unsigned int trig = sfPadGetTrigger(0);
    unsigned int rep = sfPadGetRepeat(0);
    unsigned int pad = sfPadGet(0);
    GameItem kind;
    unsigned int col;
    ItemBoxRect rect = { ICON_X, ICON_Y, ICON_SIZE, ICON_SIZE };
    int side = pcMouseSide();
    int arrow = pcMouseArrow();
    int menu_id, id, i;

    if (mouseRightPressed() || GamePadChkTrg(0, KEY_CANCEL)) {
        rtv = HANDLE_QUIT;
    } else {
        init_flag = 0;                          /* 1: the menu's cursor is on another item than before, its explanation starts from the beginning */
        switch (wk->active) {
        case ACTIVE_BOX:
            kind = wk->box.icon_ring.sel->kind;
            if (pcMouseCenter() || GamePadChkTrg(0, PC_KEY_ENTER)) {
                id = GameItemBoxToPossessionIndex(kind);
                if (id == -1) {                 /* no room in the menu, or nothing in the middle */
                    sfSeSysCallEx(SE_REFUSED);
                } else {
                    wk->box.target_id = id;
                    rtv = HANDLE_TO_MENU;
                }
            } else if ((pcMouseAttr() && mouseLeftPressed()) || (trig & SF_PAD_UP)) {
                rtv = HANDLE_ATTR_CHG;
            } else if (((side || arrow) && mouseLeft()) || (pad & PAD_LR)) {
                if (pad & PAD_LR) {
                    wk->box.dir = (pad & SF_PAD_LEFT) ? RING_PREV : RING_NEXT;
                    if (pad_cnt >= FAST_TIME) rtv = HANDLE_MOVE_FAST;
                    else if (rep & PAD_LR) rtv = HANDLE_MOVE;
                } else if ((side && mouseLeftPressed()) || (arrow && mouseLeftHeld())) {
                    if (side && mouseLeftPressed()) {
                        switch (side) {
                        case -1:
                            wk->box.dir = RING_PREV;
                            break;
                        case 1:
                            wk->box.dir = RING_NEXT;
                            break;
                        default:                /* 2 or 3 places: all but the last one at once, the last one visibly */
                            wk->box.dir = RING_NEXT;
                            for (i = 0; i < side - 1; i++) ItemRingRoll(&wk->box.icon_ring, wk->box.dir);
                            break;
                        }
                        rtv = pad_cnt >= FAST_TIME ? HANDLE_MOVE_FAST : HANDLE_MOVE;    /* never fast: a click sets pad_cnt to 0 */
                    } else if (arrow && mouseLeftHeld()) {
                        switch (arrow) {
                        case RING_PREV:
                            wk->box.dir = RING_PREV;
                            break;
                        case RING_NEXT:
                            wk->box.dir = RING_NEXT;
                            break;
                        }
                        if (pad_cnt >= FAST_TIME) rtv = HANDLE_MOVE_FAST;
                        else if (mouseLeftHeld()) rtv = HANDLE_MOVE;
                    }
                }
                item_box.cursor.timer = 0;
                miscCursorSetTimer(0);          /* the cursor's corners grow again */
            } else if (pcMouseMenu() || (trig & SF_PAD_DOWN)) {
                rtv = HANDLE_ACTIVE_CHG;
            }

            col = GetAttrCol(GameItemGetAttr(kind));
            miscCursorSetColor(col);
            miscItemBoxCursorSetRect(wk, rect);
            break;

        case ACTIVE_MENU:
            miscItemmenuDispActive();
            menu_id = miscItemmenuGetMenuId();
            if (item_box.s_step == 0) {         /* the first frame of this step */
                pre_menu_id = menu_id;
                init_flag = 1;
                item_box.s_step++;
            } else if (pre_menu_id != menu_id) {
                pre_menu_id = menu_id;
                init_flag = 1;
            }
            if (pcMouseBox() || (trig & SF_PAD_UP)) {
                if (is_handlestep_switch_ok()) rtv = HANDLE_ACTIVE_CHG;
            } else if (ItemmenuHandle(wk)) {
                rtv = HANDLE_FROM_MENU;
            }
            kind = GameItemPossessionKind(menu_id);
            break;
        }

        if (kind != ITEM_EMPTY && rtv != HANDLE_MOVE_FAST) {
            miscItemExplDisp_BoxOn();
            miscItemBoxExplanationDisp(wk, init_flag);
        }
    }

    if (rtv) {
        miscItemExplDisp_BoxOff();
        item_box.timer = 0;
        item_box.s_step = 0;
        init_flag = 1;                          /* without effect: the next call sets it to 0 before it reads it */
    }
    item_box.cursor.timer++;
    miscItemBoxDrawBox_Rest(&wk->box, wk->active == ACTIVE_BOX);
    return rtv;
}

/* BOX_MOVE and BOX_MOVE_FAST: the ring turns by one place. cnt: how long it takes, in frames. */
// PC 0x00512700
static int MoveStepFunc(ItemBox *wk, int cnt)
{
    int rtv = 0;

    switch (item_box.s_step) {
    case MOVE_STEP_BEGIN:
        switch (wk->box.dir) {                  /* the same sound in all three cases */
        case RING_NEXT:
            sfSeSysCallEx(SE_PAGE_TURN);
            break;
        case RING_PREV:
            sfSeSysCallEx(SE_PAGE_TURN);
            break;
        default:
            sfSeSysCallEx(SE_PAGE_TURN);
            break;
        }
        item_box.s_step++;
    /* fall through */
    case MOVE_STEP_MOVE:
        miscItemBoxDrawBox_Move(&wk->box, wk->active == ACTIVE_BOX, cnt);
        item_box.timer++;
        if (item_box.timer > cnt) {
            ItemRingRoll(&wk->box.icon_ring, wk->box.dir);
            miscItemBoxExplanationDisp(wk, 1);
            CenterItemBuruburuGo();
            rtv = 1;
        }
        break;
    }
    return rtv;
}

/* BOX_ATTR_CHG: the other ring comes. */
// PC 0x00512810
static int AttrChgStepFunc(ItemBox *wk)
{
    int rtv = 0;

    switch (item_box.s_step) {
    case ATTR_STEP_BEGIN:
        if (wk->box.is_weapon) {                /* still the old ring */
            item_box.frame.kind = FRAME_ETC;
            item_box.frame.timer = 0;
        } else {
            item_box.frame.kind = FRAME_WEAPON;
            item_box.frame.timer = 0;
        }
        item_box.timer = 0;
        sfSeSysCallEx(SE_ATTR);
        item_box.s_step++;
    /* fall through */
    case ATTR_STEP_CHANGE:
        if (item_box.timer >= FADE_TIME * 2) {
            miscItemBoxExplanationDisp(wk, 1);
            CenterItemBuruburuGo();
            rtv = 1;
        }

        ItemAttrChange(wk, item_box.timer);
        miscItemBoxDrawBox_AttrChg(&wk->box, 1);
        item_box.timer++;
        break;
    }
    return rtv;
}

/* The machine of steps, once a frame. mode and rep are not used.
   BUG (original): pad_cnt, which makes the ring turn faster, asks with the mouse only for the items (pcMouseSide), not for the arrows. The right arrow
   lies within the area of an item and works, the left one does not: the ring stays slow however long the player holds it. */
// PC 0x00513660
static void miscItemBoxHandle(ItemBox *wk, int mode)
{
    static unsigned int pad_cnt = 0;
    unsigned int trig = sfPadGetTrigger(0);
    unsigned int rep = sfPadGetRepeat(0);
    unsigned int pad = sfPadGet(0);

    miscItemmenuDispOn();
    MessageClear();

    if (mouseLeftPressed() || trig) pad_cnt = 0;
    else if ((pcMouseSide() && mouseLeft()) || (pad & PAD_LR)) pad_cnt++;

    switch (item_box.step) {
    case BOX_FADE_IN:
        if (MesFadeIn()) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_HANDLE:
        switch (HandleStepFunc(wk, pad_cnt)) {
        case HANDLE_ATTR_CHG:
            item_box.step = BOX_ATTR_CHG;
            item_box.s_step = 0;
            break;
        case HANDLE_MOVE:
            item_box.step = BOX_MOVE;
            item_box.s_step = 0;
            break;
        case HANDLE_MOVE_FAST:
            item_box.step = BOX_MOVE_FAST;
            item_box.s_step = 0;
            break;
        case HANDLE_ACTIVE_CHG:
            item_box.step = BOX_ACTIVE_CHG;
            item_box.s_step = 0;
            break;
        case HANDLE_TO_MENU:
            item_box.step = BOX_TO_MENU;
            item_box.s_step = 0;
            break;
        case HANDLE_FROM_MENU:
            item_box.step = BOX_FROM_MENU;
            item_box.s_step = 0;
            break;
        case HANDLE_QUIT:
            item_box.step = BOX_FADE_OUT;
            item_box.s_step = 0;
            break;
        }
        break;
    case BOX_MOVE:
        if (MoveStepFunc(wk, MOVE_TIME)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_MOVE_FAST:
        if (MoveStepFunc(wk, MOVE_FAST_TIME)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_ATTR_CHG:
        if (AttrChgStepFunc(wk)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_ACTIVE_CHG:
        if (ActiveChange(wk)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_TO_MENU:
        if (BoxToPossession(wk)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_FROM_MENU:
        if (PossessionToBox(wk)) {
            item_box.step = BOX_HANDLE;
            item_box.s_step = 0;
        }
        break;
    case BOX_FADE_OUT:
        if (MesFadeOut()) item_box.end_ok = 1;
        break;
    }
}

/* ---------------------------------------------------------------- drawing */

// PC 0x00512900
static void IconDraw(void)
{
    int i;
    MiscItemIcon *img;

    ItemIconDraw(&dummy_icon_img);
    img = icon_img;
    for (i = 0; i < ICON_NUM; i++) {
        ItemIconDraw(img);
        img++;
    }
}

/* The four words: "BOX" and "PLAYER" above the two halves, "Weapons" and "Others" on the left of the row. Of each
   pair only the active one has its bar and is bright. */
// PC 0x00512940
static void miscItemDrawParts(ItemBox *wk)
{
    static sf2dQuad img;
    static int flag = 0;
    sgTexData *tex = sf2dGetTex(BG_ARC, 0);
    unsigned int cbp = sf2dGetCBP(BG_ARC, 0);

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sfMessageSetColor(SF_MES_COLOR_WHITE);
    sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);

    if (wk->active == ACTIVE_BOX) {
        sf2dQuadSetUV(&img, 0, 448, 360, 480);
        sf2dQuadSetXYWH(&img, 0.0f, 32.0f, 360.0f, 32.0f);
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dDraw(&img, SF_2D_QUAD);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 128.0f));
        MessagePut(MES_PACK_COMMON, MES_BOX, 36, 36);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 64.0f));
        MessagePut(MES_PACK_COMMON, MES_PLAYER, 36, 292);
        sfMessageSetAlpha(128);
    } else {
        sf2dQuadSetUV(&img, 0, 480, 360, 512);
        sf2dQuadSetXYWH(&img, 0.0f, 288.0f, 360.0f, 32.0f);
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dDraw(&img, SF_2D_QUAD);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 64.0f));
        MessagePut(MES_PACK_COMMON, MES_BOX, 36, 36);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 128.0f));
        MessagePut(MES_PACK_COMMON, MES_PLAYER, 36, 292);
        sfMessageSetAlpha(128);
    }

    if (wk->box.is_weapon) {
        sf2dQuadSetUV(&img, 360, 448, 512, 480);
        sf2dQuadSetXYWH(&img, 0.0f, 72.0f, 152.0f, 32.0f);
        sf2dQuadSetColor(&img, 0x60808080, 0x60808080, 0x60808080, 0x60808080);
        sf2dDraw(&img, SF_2D_QUAD);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 128.0f));
        MessagePut(MES_PACK_COMMON, MES_WEAPONS, 48, 76);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 64.0f));
        MessagePut(MES_PACK_COMMON, MES_OTHERS, 48, 116);
        sfMessageSetAlpha(128);
    } else {
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 64.0f));
        MessagePut(MES_PACK_COMMON, MES_WEAPONS, 48, 76);
        sf2dQuadSetUV(&img, 360, 480, 512, 512);
        sf2dQuadSetXYWH(&img, 0.0f, 112.0f, 152.0f, 32.0f);
        sf2dQuadSetColor(&img, 0x60808080, 0x60808080, 0x60808080, 0x60808080);
        sf2dDraw(&img, SF_2D_QUAD);
        sfMessageSetAlpha(ftoi(item_box.mes_fade.ratio * 128.0f));
        MessagePut(MES_PACK_COMMON, MES_OTHERS, 48, 116);
        sfMessageSetAlpha(128);
    }
}

/* The screen closes: the cursor goes back to the chosen item of the menu. */
// PC 0x00512d70
static void miscItemBoxQuit(ItemBox *wk)
{
    int menu_id = miscItemmenuGetMenuId();
    GameItem kind = GameItemPossessionKind(menu_id);
    _sfMenuObjRect rect = miscItemmenuGetRect(menu_id);
    ItemBoxRect dst_pos;

    dst_pos.x = (float)rect.x + (float)rect.w / 2.0f;
    dst_pos.y = (float)rect.y + (float)rect.h / 2.0f;
    dst_pos.w = (float)rect.w;
    dst_pos.h = (float)rect.h;
    miscCursorSetColor(GetAttrCol(GameItemGetAttr(kind)));
    miscItemBoxCursorSetRect(wk, dst_pos);
    miscCursorUpdate();
}

/* Meant to be the length of the line through the points pos; -1 ends them.
   BUG (original): x and y stay at the first point, so it adds up how far each point is from the first one, which is more. */
// PC 0x00512e40
static int GetFrameLength(FramePos *pos)
{
    int rtv = 0;
    int x = pos->x;
    int y = pos->y;

    if (pos->x == -1 || pos->y == -1) return 0;
    pos++;
    while (pos->x != -1 && pos->y != -1) {
        rtv += (x - pos->x >= 0 ? x - pos->x : pos->x - x) + (y - pos->y >= 0 ? y - pos->y : pos->y - y);
        pos++;
    }
    return rtv;
}

/* Draws a line, two pixels thick, along the points pos, and stops after the part of max_length that ratio says.
   BUG (original): what has been drawn is not counted (len stays 0), each side is compared with the length that the whole line should have by now. So a
   side that is shorter than that is drawn at once, and with GetFrameLength's mistake on top the line is complete after about a third of a second,
   not a whole one. */
// PC 0x00512ec0
static void DrawFrame0(FramePos *pos, int max_length, float ratio)
{
    static sf2dLine frame;
    static char flag = 0;
    float x = (float)pos->x;
    float y = (float)pos->y;
    float len;                                  /* only ever 0, and never read */
    float cur_max = (float)max_length * ratio;
    float add_len;
    float xx, yy, tmp;

    if (!flag) {
        sf2dConstruct(&frame, SF_2D_LINE);
        sf2dLineSetColor(&frame, 0x80808080, 0x80808080);
        flag++;
    }
    if (pos->x == -1 || pos->y == -1) return;
    pos++;

    len = 0.0f;
    while (pos->x != -1 || pos->y != -1) {
        add_len = (float)(int)(sgMathAbsF(x - (float)pos->x) + sgMathAbsF(y - (float)pos->y));
        sgDmaDrawPathWait();
        if (add_len > cur_max) {                /* the last piece */
            tmp = cur_max / add_len;
            if (tmp < 0.0f) tmp = 0.0f;
            else if (tmp > 1.0f) tmp = 1.0f;
            xx = x + ((float)pos->x - x) * tmp;
            yy = y + ((float)pos->y - y) * tmp;
            sf2dLineSetXY(&frame, x, y, xx, yy);
            sf2dDraw(&frame, SF_2D_LINE);
            sf2dLineSetXY(&frame, x + 1.0f, y + 1.0f, xx + 1.0f, yy + 1.0f);
            sf2dDraw(&frame, SF_2D_LINE);
            return;
        }

        xx = (float)pos->x;
        yy = (float)pos->y;
        sf2dLineSetXY(&frame, x, y, xx, yy);
        sf2dDraw(&frame, SF_2D_LINE);
        sf2dLineSetXY(&frame, x + 1.0f, y + 1.0f, xx + 1.0f, yy + 1.0f);
        sf2dDraw(&frame, SF_2D_LINE);
        x = (float)pos->x;
        y = (float)pos->y;
        pos++;
    }
}

/* The line round the active half. It begins at the top left, behind the word there ("BOX" or "PLAYER"), whose length depends on the language, goes
   round clockwise and ends at the left, for the chest at the word of the shown ring.
   ORDER: frame_etc and frame_weapon have each other's name: the first ends at "Weapons". Do not rename them. */
// PC 0x00513180
static void DrawFrame(ItemBox *wk)
{
    static FramePos frame_etc[7] = { { 88, 56 }, { 504, 56 }, { 504, 280 }, { 8, 280 }, { 8, 88 }, { 40, 88 }, { -1, -1 } };
    static FramePos frame_weapon[7] = { { 88, 56 }, { 504, 56 }, { 504, 280 }, { 8, 280 }, { 8, 128 }, { 40, 128 }, { -1, -1 } };
    static FramePos frame_menu[7] = { { 120, 312 }, { 504, 312 }, { 504, 384 }, { 8, 384 }, { 8, 304 }, { 24, 304 }, { -1, -1 } };
    static FramePos *frame[3] = { frame_etc, frame_weapon, frame_menu };
    static short box_word[7] = { 88, 88, 104, 104, 136, 88, 88 };               /* where the line begins, by language (LANGUAGE_...) */
    static short menu_word[7] = { 120, 120, 120, 128, 160, 128, 120 };
    float ratio = get_ratio_linear(wk->frame.timer, sfSysEnvFPS());
    FramePos *f = frame[item_box.frame.kind];
    int language = miscOptionGetPtr()->language;

    switch (item_box.frame.kind) {
    case FRAME_ETC:
    case FRAME_WEAPON:
        f->x = box_word[language];
        break;
    case FRAME_MENU:
        f->x = menu_word[language];
        break;
    default:                                    /* never */
        f->x = 136;
        break;
    }

    DrawFrame0(f, GetFrameLength(f), ratio);
}

/* STAND-IN (docs/stand-ins.md): showed the line that explains the buttons. The program has only its variables, not the function; what
   it did is not written here. Never called. mes_id: "Toggle", "Item Select"; "Decide", "Return". */
static void HandlingInfoDisp(int y)
{
    static const u32 mes_id[2][2] = { { 167, 172 }, { 173, 174 } };
    static const u16 disp_count[2] = { 80, 120 };
    static sf2dQuad poly;
    static char flag = 0;

    if (!flag) {
        sf2dConstruct(&poly, SF_2D_QUAD);
        flag = 1;
    }
}

// PC 0x00513230
GameItem miscItemBoxGetKind(void) { return item_box.box.icon_ring.sel->kind; }

/* One frame of the screen. Returns 1 when it can be closed. mode is not used. */
// PC 0x00513840
int miscItemBoxExec(int mode)
{
    int rtv = 0;

    mouseShow();
    miscItemBoxHandle(&item_box, mode);
    mouseShow();                                /* again: miscItemmenuHandle hides it when the mouse does not move */
    if (item_box.end_ok) {
        miscItemBoxQuit(&item_box);
        rtv = 1;
    }
    return rtv;
}

// PC 0x00513240
void miscItemBoxDraw(void)
{
    BgDraw();
    miscItemDrawParts(&item_box);
    IconDraw();
    ArrowDraw(&item_box);
    item_box.cursor.timer++;
    DrawFrame(&item_box);
    item_box.frame.timer++;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
