/* sh4/sys/apps/sf_menu.c: menus: items with places on the screen, and which of them is chosen. It draws nothing and reads no keys: the screens in
   game/misc and the panel of ev_panel.c do that, and tell sfMenuHandle where the player wants to go.

   sfMenuConstruct makes an empty menu, sfMenuAdd puts in items, sfMenuGetId tells the chosen one. An item's number (id) is its place in the order
   of adding, from 0. The items form a ring, and so do their rectangles. If a menu has more items than it shows (sfMenuSetDispNum), the list
   scrolls: then the rectangles stay, and the items move through them. menu->top is the first item shown.

   There are three types (sfMenuSetType): SF_MENU_LINEAR, in which the cursor goes from item to item in their order; SF_MENU_CURSOR_POS, in which
   it is a free point on the screen, only used by ev_panel.c; and SF_MENU_ATARI, in which it goes to the nearest item in a direction. No menu of
   the game has the last type, so sfMenuMoveCursor_Atari and the tests from cmp_up to is_right never run. */
#include "sys_apps.h"
#include "sg_math.h"
#include <string.h>

#define MENU_ANGLE (10.0f * 3.14159265f / 180.0f)       /* 10 degrees, see is_above */

// XBOX 0x0014fb40 PC 0x00552150
_sfMenuObj *sfMenuObjGetNext(_sfMenuObj *obj)
{
    if (obj) return obj->next;
    return 0;
}

// XBOX 0x0014fb50 PC 0x00552160
_sfMenuObj *sfMenuObjGetPrev(_sfMenuObj *obj)
{
    if (obj) return obj->prev;
    return 0;
}

// XBOX 0x0014fb60 PC 0x00552170
short sfMenuObjGetId(_sfMenuObj *obj)
{
    short rtv = -1;
    if (obj) rtv = obj->id;
    return rtv;
}

// XBOX 0x0014fb70 PC 0x00552180
static _sfMenuObj *sfMenuSearch(sfMenu *menu, short id)
{
    _sfMenuObj *rtv = 0;
    _sfMenuObj *obj;

    if (menu && menu->top) {
        obj = menu->top;
        do {
            if (obj->id == id) {
                rtv = obj;
                break;
            }
            obj = obj->next;
        } while (obj != menu->top);
    }
    return rtv;
}

static void sfMenuClear(sfMenu *menu)
{
    memset(menu, 0, sizeof(*menu));
    menu->type = SF_MENU_LINEAR;
}

/* An empty menu of the type SF_MENU_LINEAR, whose cursor goes on from the last item to the first. */
// XBOX 0x0014fba0 PC 0x005521b0
void sfMenuConstruct(sfMenu *menu)
{
    if (menu) {
        sfMenuClear(menu);
        menu->option |= SF_MENU_OPT_LOOP;
        menu->cursor_x = 0.0f;
        menu->cursor_y = 0.0f;
    }
}

/* Frees the items. */
// XBOX 0x0014fbd0 PC 0x005521e0
void sfMenuDestruct(sfMenu *menu)
{
    _sfMenuObj *obj;
    int i;
    _sfMenuObj *tmp;

    if (menu) {
        obj = menu->top;
        for (i = 0; i < menu->num; i++) {
            tmp = obj->next;
            if (obj->atari) sfMemorySmallFree(obj->atari);
            sfMemorySmallFree(obj);
            obj = tmp;
        }
        sfMenuClear(menu);
    }
}

// XBOX 0x0014fc20 PC 0x00552230
void sfMenuSetXY(sfMenu *menu, short id, int x, int y)
{
    _sfMenuObj *obj = sfMenuSearch(menu, id);
    if (obj) {
        obj->atari->x = x;
        obj->atari->y = y;
    }
}

/* Returns the rectangle an item has now, or one of zeros if there is no such item. */
// XBOX 0x0014fc60 PC 0x00552270
_sfMenuObjRect sfMenuGetRect(sfMenu *menu, short id)
{
    _sfMenuObjRect rtv = { 0, 0, 0, 0 };
    _sfMenuObj *obj;

    if (menu) {
        obj = sfMenuSearch(menu, id);
        if (obj) rtv = *obj->atari;
    }
    return rtv;
}

/* Gives the rectangles out to the items again: new_top gets the first, the next item the second, and so on. */
// XBOX 0x0014fcf0 PC 0x005522e0
static void sfMenuSwapPos(sfMenu *menu, _sfMenuObj *new_top)
{
    int i;
    _sfMenuObj *obj = new_top;
    _sfMenuObjRect *atop = menu->atari_top;

    for (i = 0; i < menu->num; i++) {
        obj->atari = atop;
        obj = obj->next;
        atop = atop->next;
    }
}

/* Scrolls the list by one if the cursor has left the part that is shown. Returns -1 if it went on to later items, 1 if it went back, else 0. */
// XBOX 0x0014fd20 PC 0x00552310
static int sfMenuScrollUpdate(sfMenu *menu, sfMenuCmd cmd)
{
    int cnt = 0;
    _sfMenuObj *top = menu->top;
    _sfMenuObj *cur = menu->cur;
    int rtv = 0;

    /* how far the chosen item is from the first one shown */
    if (top && cur) {
        while (top != cur) {
            top = top->next;
            cnt++;
        }
    }

    if (menu->scrl.flag) {
        menu->scrl.dir = 0;
        if (cnt >= menu->scrl.disp_num) {
            if (cmd == SF_MENU_DOWN || cmd == SF_MENU_RIGHT) {
                rtv = -1;
                menu->scrl.dir = rtv;
                sfMenuSwapPos(menu, menu->top->next);
                menu->top = menu->top->next;
            } else {
                rtv = 1;
                menu->scrl.dir = rtv;
                sfMenuSwapPos(menu, menu->top->prev);
                menu->top = menu->top->prev;
            }
        }
    }
    return rtv;
}

/* The chosen item, for the first two types. */
// XBOX 0x0014fdb0 PC 0x005523a0
static short get_cur_sel_id(sfMenu *menu)
{
    short rtv = -1;
    if (menu->cur && !(menu->cur->flag & SF_MENU_OBJ_OFF)) rtv = menu->cur->id;
    return rtv;
}

/* The item under the cursor, or -1: for SF_MENU_CURSOR_POS. */
// XBOX 0x0014fdd0 PC 0x005523c0
static short get_pointing_sel_id(sfMenu *menu)
{
    _sfMenuObj *obj;
    int i;
    int csr_x, csr_y;

    if (menu && menu->num) {
        obj = menu->top;
        csr_x = ftoi(menu->cursor_x);
        csr_y = ftoi(menu->cursor_y);
        for (i = 0; i < menu->num; i++) {
            if (csr_x >= obj->atari->x && csr_x <= obj->atari->x + obj->atari->w &&
                csr_y >= obj->atari->y && csr_y <= obj->atari->y + obj->atari->h) {
                return obj->id;
            }
            obj = obj->next;
        }
    }
    return -1;
}

/* Returns the number of the chosen item, or -1 if there is none. */
// XBOX 0x0014fe80 PC 0x00552470
short sfMenuGetId(sfMenu *menu)
{
    static short (*get_id[3])(sfMenu *) = { get_cur_sel_id, get_cur_sel_id, get_pointing_sel_id };
    return get_id[menu->type](menu);
}

/* Chooses an item. If the menu scrolls, that item becomes the first one shown, except near the end of a menu without SF_MENU_OPT_LOOP: there the
   last items fill the page. */
// XBOX 0x0014fea0 PC 0x00552490
void sfMenuSetCurSelId(sfMenu *menu, short id)
{
    _sfMenuObj *obj;
    int num;
    int start_id;
    _sfMenuObj *top;

    if (menu) {
        obj = sfMenuSearch(menu, id);
        if (obj) {
            menu->cur = obj;
            menu->pre = obj;
            if (menu->scrl.flag) {
                if (menu->option & SF_MENU_OPT_LOOP) {
                    sfMenuSwapPos(menu, obj);
                    menu->top = obj;
                } else {
                    num = menu->num - id;
                    start_id = obj->id;
                    if (num < menu->scrl.disp_num) start_id -= menu->scrl.disp_num - num;
                    top = sfMenuSearch(menu, start_id);
                    sfMenuSwapPos(menu, top);
                    menu->top = top;
                }
            }
        }
    }
}

/* A page on: the last item shown becomes the first. Never reached, like the next one: no screen gives SF_MENU_PAGEDOWN or SF_MENU_PAGEUP. */
// XBOX 0x0014ff20 PC 0x00552510
static void sfMenuPageDown(sfMenu *menu)
{
    short new_cur_id;

    if (menu->scrl.flag) {
        new_cur_id = menu->top->id + menu->scrl.disp_num - 1;
        if (new_cur_id >= menu->num) {
            if (menu->option & SF_MENU_OPT_LOOP) new_cur_id = new_cur_id % menu->num;
            else new_cur_id = menu->num - 1;
        }
        sfMenuSetCurSelId(menu, new_cur_id);
    }
}

// XBOX 0x0014ff70 PC 0x00552560
static void sfMenuPageUp(sfMenu *menu)
{
    short new_cur_id;

    if (menu->scrl.flag) {
        new_cur_id = menu->top->id - menu->scrl.disp_num + 1;
        if (new_cur_id < 0) {
            if (menu->option & SF_MENU_OPT_LOOP) new_cur_id += menu->num;
            else new_cur_id = 0;
        }
        sfMenuSetCurSelId(menu, new_cur_id);
    }
}

// XBOX 0x0014ffc0 PC 0x005525b0
void sfMenuSetType(sfMenu *menu, sfMenuType type)
{
    if (menu) menu->type = type;
}

// XBOX 0x0014ffd0 PC 0x005525c0
void sfMenuOptionOff(sfMenu *menu, unsigned int opt)
{
    menu->option &= ~opt;
}

/* Returns the first item shown. */
// XBOX 0x0014fb40 PC 0x00552150
_sfMenuObj *sfMenuGetTop(sfMenu *menu)
{
    if (menu) return menu->top;
    return 0;
}

/* Adds an item at the end. Returns its number, or -1 if there is no memory. */
// XBOX 0x0014ffe0 PC 0x005525d0
int sfMenuAdd(sfMenu *menu, _sfMenuObjRect rect)
{
    int id = -1;
    _sfMenuObj *obj;
    _sfMenuObjRect *atari;
    _sfMenuObjRect *atop;
    _sfMenuObj *top;

    if (menu) {
        obj = sfMemorySmallAlloc(sizeof(_sfMenuObj));
        atari = sfMemorySmallAlloc(sizeof(_sfMenuObjRect));
        if (obj && atari) {
            *atari = rect;
            memset(obj, 0, sizeof(*obj));
            obj->atari = atari;
            top = menu->top;
            if (!top) {                     /* the first: it is chosen, and the ring consists of it alone */
                menu->top = obj;
                obj->next = obj;
                obj->prev = obj;
                menu->atari_top = atari;
                atari->next = atari;
                atari->prev = atari;
                menu->cur = obj;
                menu->pre = obj;
            } else {                        /* in front of the first is the end of a ring */
                atop = menu->atari_top;
                top->prev->next = obj;
                obj->next = top;
                obj->prev = top->prev;
                top->prev = obj;
                atop->prev->next = atari;
                atari->next = atop;
                atari->prev = atop->prev;
                atop->prev = atari;
            }
            obj->id = menu->num++;
            id = obj->id;
            if (menu->scrl.disp_num && menu->num > menu->scrl.disp_num) menu->scrl.flag = 1;
        }
    }
    return id;
}

/* How many items are shown at once; with more than that the menu scrolls. */
// XBOX 0x001500d0 PC 0x005526a0
void sfMenuSetDispNum(sfMenu *menu, unsigned short num)
{
    if (menu) {
        menu->scrl.disp_num = num;
        if (menu->num > num) menu->scrl.flag = 1;
    }
}

/* ---------------------------------------------------------------- moving the cursor, one function for each type */

// XBOX 0x001500f0 PC 0x005526c0
static void sfMenuMoveCursor_Linear(sfMenu *menu, sfMenuCmd cmd)
{
    switch (cmd) {
    case SF_MENU_DOWN:
    case SF_MENU_RIGHT:
        if ((menu->option & SF_MENU_OPT_LOOP) || menu->cur->next->id != 0) menu->cur = menu->cur->next;
        break;
    case SF_MENU_UP:
    case SF_MENU_LEFT:
        if ((menu->option & SF_MENU_OPT_LOOP) || menu->cur->id != 0) menu->cur = menu->cur->prev;
        break;
    case SF_MENU_PAGEDOWN:
        sfMenuPageDown(menu);
        break;
    case SF_MENU_PAGEUP:
        sfMenuPageUp(menu);
        break;
    }
}

/* cmp_up to cmp_right return 1 if target lies wholly on that side of org. */
// XBOX 0x00150170 PC 0x00552740
static int cmp_up(_sfMenuObjRect *org, _sfMenuObjRect *target) { return target->y + target->h <= org->y; }
// XBOX 0x00150190 PC 0x00552760
static int cmp_down(_sfMenuObjRect *org, _sfMenuObjRect *target) { return target->y >= org->y + org->h; }
// XBOX 0x001501b0 PC 0x00552780
static int cmp_left(_sfMenuObjRect *org, _sfMenuObjRect *target) { return target->x + target->w <= org->x; }
// XBOX 0x001501d0 PC 0x005527a0
static int cmp_right(_sfMenuObjRect *org, _sfMenuObjRect *target) { return target->x >= org->x + org->w; }

/* is_above to is_right ask for the same, and besides that the way from the middle of org to the middle of target must be within 10 degrees of
   straight up, down, left or right.
   BUG (original): dir is not brought to length 1. So to the left and to the right every item passes that is at least one pixel away.
   BUG (original): y grows downwards on the screen, but `up` is +y here and `down` -y. So is_above and is_under never return 1, and the cursor
   falls back on cmp_up and cmp_down. The player sees nothing of either, as no menu uses them. */
// XBOX 0x001501f0 PC 0x005527c0
static int is_above(_sfMenuObjRect *org, _sfMenuObjRect *target)
{
    float o_cx, o_cy, t_cx, t_cy;

    if (target->y + target->h <= org->y) {
        o_cx = itof(org->x + org->w / 2);
        o_cy = itof(org->y + org->h / 2);
        t_cx = itof(target->x + target->w / 2);
        t_cy = itof(target->y + target->h / 2);
        {
            sgVec4 dir;
            sgVec4 up;
            sgVectorSet(dir, t_cx - o_cx, t_cy - o_cy, 0.0f, 0.0f);
            sgVectorSet(up, 0.0f, 1.0f, 0.0f, 1.0f);
            if (sgVector3Dot(dir, up) >= sgMathCosF(MENU_ANGLE)) return 1;
        }
    }
    return 0;
}

// XBOX 0x00150330 PC 0x00552890
static int is_under(_sfMenuObjRect *org, _sfMenuObjRect *target)
{
    float o_cx, o_cy, t_cx, t_cy;

    if (target->y >= org->y + org->h) {
        o_cx = itof(org->x + org->w / 2);
        o_cy = itof(org->y + org->h / 2);
        t_cx = itof(target->x + target->w / 2);
        t_cy = itof(target->y + target->h / 2);
        {
            sgVec4 dir;
            sgVec4 down;
            sgVectorSet(dir, t_cx - o_cx, t_cy - o_cy, 0.0f, 0.0f);
            sgVectorSet(down, 0.0f, -1.0f, 0.0f, 1.0f);
            if (sgVector3Dot(dir, down) >= sgMathCosF(MENU_ANGLE)) return 1;
        }
    }
    return 0;
}

// XBOX 0x00150470 PC 0x00552960
static int is_left(_sfMenuObjRect *org, _sfMenuObjRect *target)
{
    float o_cx, o_cy, t_cx, t_cy;

    if (target->x + target->w <= org->x) {
        o_cx = itof(org->x + org->w / 2);
        o_cy = itof(org->y + org->h / 2);
        t_cx = itof(target->x + target->w / 2);
        t_cy = itof(target->y + target->h / 2);
        {
            sgVec4 dir;
            sgVec4 left;
            sgVectorSet(dir, t_cx - o_cx, t_cy - o_cy, 0.0f, 0.0f);
            sgVectorSet(left, -1.0f, 0.0f, 0.0f, 1.0f);
            if (sgVector3Dot(dir, left) >= sgMathCosF(MENU_ANGLE)) return 1;
        }
    }
    return 0;
}

// XBOX 0x001505b0 PC 0x00552a30
static int is_right(_sfMenuObjRect *org, _sfMenuObjRect *target)
{
    float o_cx, o_cy, t_cx, t_cy;

    if (target->x >= org->x + org->w) {
        o_cx = itof(org->x + org->w / 2);
        o_cy = itof(org->y + org->h / 2);
        t_cx = itof(target->x + target->w / 2);
        t_cy = itof(target->y + target->h / 2);
        {
            sgVec4 dir;
            sgVec4 right;
            sgVectorSet(dir, t_cx - o_cx, t_cy - o_cy, 0.0f, 0.0f);
            sgVectorSet(right, 1.0f, 0.0f, 0.0f, 1.0f);
            if (sgVector3Dot(dir, right) >= sgMathCosF(MENU_ANGLE)) return 1;
        }
    }
    return 0;
}

/* The nearest item on that side is chosen: of those that pass the is_... test, or if there is none, the cmp_... test. The distance is that of the
   upper left corners. */
// XBOX 0x001506f0 PC 0x00552af0
static void sfMenuMoveCursor_Atari(sfMenu *menu, sfMenuCmd cmd)
{
    static int (*is_side[4])(_sfMenuObjRect *, _sfMenuObjRect *) = { is_above, is_under, is_left, is_right };
    static int (*cmp_side[4])(_sfMenuObjRect *, _sfMenuObjRect *) = { cmp_up, cmp_down, cmp_left, cmp_right };
    int rtv = 0;
    int (**p_cmp[2])(_sfMenuObjRect *, _sfMenuObjRect *) = { is_side, cmp_side };
    int i;
    int index;
    _sfMenuObj *obj, *cur;
    unsigned __int64 min_distance, distance;
    int d_x, d_y;

    switch (cmd) {
    case SF_MENU_UP: index = 0; break;
    case SF_MENU_DOWN: index = 1; break;
    case SF_MENU_LEFT: index = 2; break;
    case SF_MENU_RIGHT: index = 3; break;
    }

    for (i = 0; i < 2; i++) {
        obj = menu->top;
        cur = menu->cur;
        min_distance = 0xffffffff;
        do {
            if (cur != obj && p_cmp[i][index](cur->atari, obj->atari)) {
                d_x = cur->atari->x - obj->atari->x;
                d_y = cur->atari->y - obj->atari->y;
                distance = d_x * d_x + d_y * d_y;
                if (distance < min_distance) {
                    min_distance = distance;
                    menu->cur = obj;
                    rtv = 1;
                }
            }
            obj = obj->next;
        } while (obj != menu->top);
        if (rtv) break;
    }
}

/* SF_MENU_CURSOR_POS: commands do not move the cursor; sfMenuSetCursorXY does. */
static void sfMenuMoveNone(sfMenu *menu, sfMenuCmd cmd) {}

/* Moves the cursor as cmd says (nothing happens with SF_MENU_INVALID_CMD). Returns how the list has scrolled: see sfMenuScrollUpdate. */
// XBOX 0x00150800 PC 0x00552c00
int sfMenuHandle(sfMenu *menu, sfMenuCmd cmd)
{
    int rtv = 0;

    static void (*move_csr[3])(sfMenu *, sfMenuCmd) = { sfMenuMoveCursor_Linear, sfMenuMoveCursor_Atari, sfMenuMoveNone };
    if (menu && menu->num) {
        move_csr[menu->type](menu, cmd);
        rtv = sfMenuScrollUpdate(menu, cmd);
    }
    return rtv;
}

// XBOX 0x00150830 PC 0x00552c30
void sfMenuSetCursorXY(sfMenu *menu, float x, float y)
{
    if (menu) {
        menu->cursor_x = x;
        menu->cursor_y = y;
    }
}

// XBOX 0x00150850 PC 0x00552c50
void sfMenuGetCursorXY(sfMenu *menu, float *x, float *y)
{
    if (menu) {
        *x = menu->cursor_x;
        *y = menu->cursor_y;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
