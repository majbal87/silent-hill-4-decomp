/* sh4/game/misc/misc_itemmenu.c: the item menu, the row of ten icons at the lower edge of the screen: the things Henry carries.

   What he carries is kept in game_item.c; an icon (MiscItemIcon, misc_itemicon.c) only shows one place of that list. The cursor's place is
   item_menu.cur_id, its lines are drawn by misc_frame.c. In the game GameGuiExec calls miscItemmenuHandle, which moves the cursor, and
   miscItemmenuUpdate in every frame; in the item box miscItemmenuUpdate_Box takes the place of the second.

   At rest the icons are set from the list in every frame (miscItemmenuReflectPossession). When an item comes or goes, the list is changed at once.
   The function that does it (miscItemmenuGetItem, _EraseItem, _RobItem ...) sets item_menu.flag, and miscItemmenuDrawUpdate then shows the movement.
   Only an item out of the box gets into the list when its movement is over (misc_itembox.c).

   Unless the player has switched that off in the options, the menu fades away when none of its keys has been used for five seconds
   (miscItemmenuHideCheck). On the PC the mouse's wheel moves the cursor too, and in the item box the pointer does. */
#include "game_misc_item.h"
#include "pc_input.h"
#include "sys_sound.h"
#include <stdlib.h>

#define ICON_SIZE 48
#define ICON_X(i) ((float)((i) * ICON_SIZE + 41))               /* the middle of an icon; its mouse area begins 24 pixels to the left and above */
#define ICON_Y0 (sfSysEnvDrawBufferHeight() - 64)              /* without itemmenu_ofs_y */
#define ICON_Y ((float)ICON_Y0 + itemmenu_ofs_y)
#define ICON_COLOR 0x80303030                   /* an icon at rest; the chosen one is brighter (miscItemmenuBlinkUpdate) */
enum { SE_CURSOR = 0x9c9b, SE_MEDALLION_BREAK = 0x9cca, SE_MEDALLION = 0xa881 };

#define SLIDE_TIME 8.0f                         /* frames; most movements have two halves, each as long as this */

/* MiscItemMenu.is_hidden. A 2 is asked for and never set. */
#define HIDDEN_NO     0
#define HIDDEN_FADING 1
#define HIDDEN_GONE   3

/* MiscItemMenu.sub_step, in ITEMMENU_ADD */
#define ADD_STEP_ROOM     0                     /* the others make room */
#define ADD_STEP_ROOM_END 1
#define ADD_STEP_DOWN     2                     /* it comes down */
/* in ITEMMENU_USE */
#define USE_STEP_RISE  0                        /* the item rises and fades */
#define USE_STEP_CLOSE 1                        /* the others close the gap */
/* in ITEMMENU_ROB */
#define ROB_STEP_RISE   0
#define ROB_STEP_CURSOR 1                       /* the cursor stays on its item */
#define ROB_STEP_CLOSE  2
/* in ITEMMENU_BOX_DEL */
#define BOX_DEL_STEP_INIT  0
#define BOX_DEL_STEP_RISE  1
#define BOX_DEL_STEP_CLOSE 2

/* Times. frames(f): the number of frames that take as long as f frames at 30 a second; the PC always runs at 30, so it is f.
   slide...: cnt has reached the end of the first or the second half of a movement. hide...: hide_timer and the five seconds after which the menu
   fades; hideAfter is how long it has been fading. MATCH: small functions, not macros (docs/evidence.md) */
static __inline int frames(float f) { return ftoi(f * (sfSysEnvFPS() / 30.0f)); }
static __inline int framesAfter(int cnt, float f) { return cnt - frames(f); }
static __forceinline int slideHalf(int cnt) { return cnt >= frames(SLIDE_TIME); }
static __forceinline int slideOver(int cnt) { return cnt >= frames(SLIDE_TIME) + frames(SLIDE_TIME); }
static __inline int hideWait(void) { return sfSysEnvFPS() * 5; } 
static __inline int hideOver(int cnt) { return cnt > hideWait(); }
static __inline int hideBefore(int cnt) { return cnt < hideWait(); }
static __inline int hideAfter(int cnt) { return cnt - hideWait(); }

/* STAND-IN (docs/stand-ins.md): the menu's timer where it is an argument beside frames() */
static __inline int menuTimer(MiscItemMenu *menu) { return menu->timer; }

const GameItem eil_weapons[EIL_ARMS_MAX] = { ITEM_EMPTY, ITEM_HANDBAG, ITEM_BLACKJACK, ITEM_HORSEWHIP, ITEM_CHAIN, ITEM_SUBMACHINEGUN };
static float base_alpha_ratio = 1.0f;
static MiscItemMenu item_menu;
static int force_draw_off_count = 0;
static float itemmenu_ofs_y = 0;
static unsigned char item_flag_tbl[256] = { 0 };        /* ORDER: nothing uses it, but it has its place in memory */

/* The menu is seen again, and the five seconds start again. Some callers set the two alpha ratios once more after it, without effect. */
static __inline void hideOff(MiscItemMenu *menu)
{
    menu->hide_timer = 0;
    menu->is_hidden = HIDDEN_NO;
    ItemIconSetBaseAlphaRatio(base_alpha_ratio);
    miscCursorSetBaseAlphaRatio(base_alpha_ratio);
}

/* BUG (original): `<=` lets EIL_ARMS_MAX through, which is one behind the table. Without effect: the only caller gives what Eileen holds. */
// PC 0x005149e0
GameItem miscItemmenuEileenArmToGameItem(EileenArmsTypeNo no)
{
    GameItem rtv = ITEM_EMPTY;
    if (no >= EIL_ARMS_NONE && no <= sizeof(eil_weapons) / sizeof(eil_weapons[0])) rtv = eil_weapons[no];
    return rtv;
}

// PC 0x00514a00
void miscItemmenuDispOn(void) { item_menu.disp_mode |= ITEMMENU_DISP; }

/* After this the menu is not drawn until miscItemmenuDispOn. With the option on it is then still hidden, until the player uses one of its keys;
   without the option the next miscItemmenuUpdate ends that. */
// PC 0x00517240
void miscItemmenuDispOff(void)
{
    item_menu.disp_mode &= ~ITEMMENU_DISP;
    miscItemmenuHideModeForceOn();
    if (miscOptionGetPtr()->hide_icon) {
        ItemIconSetBaseAlphaRatio(0.0f);
        miscCursorSetBaseAlphaRatio(0.0f);
        item_menu.is_hidden = HIDDEN_GONE;
    }
}

// PC 0x00514a10
int miscItemmenuIsDisp(void) { return item_menu.disp_mode & ITEMMENU_DISP; }
// PC 0x00514a20
void miscItemmenuDispActive(void) { item_menu.disp_mode |= ITEMMENU_ACTIVE; }
// PC 0x00514a30
void miscItemmenuDispNotActive(void) { item_menu.disp_mode &= ~ITEMMENU_ACTIVE; }
int miscItemmenuIsActive(void) { return item_menu.disp_mode & ITEMMENU_ACTIVE; }

// PC 0x00514a40
int miscItemmenuIsHidden(void)
{
    int rtv = 0;

    switch (item_menu.is_hidden) {
    case HIDDEN_NO:
        break;
    case HIDDEN_FADING:
    case 2:
    case HIDDEN_GONE:
        rtv = 1;
        break;
    }
    return rtv;
}

/* While it is locked, keys and wheel do not move the cursor. Used during events. */
// PC 0x00514a60
void miscItemmenuHandleLock(void) { item_menu.is_handle_ok = 0; }
// PC 0x00514a70
void miscItemmenuHandleUnlock(void) { item_menu.is_handle_ok = 1; }
void miscItemmenuSMTimerClear(void) { item_menu.saint_medallion_timer = 0; }
void miscItemmenuSMTimerInc(void) { item_menu.saint_medallion_timer++; }
// PC 0x00514a80
unsigned int miscItemmenuGetSMTimer(void) { return item_menu.saint_medallion_timer; }
static int miscItemmenuHideModeGet(void) { return miscOptionGetPtr()->hide_icon; }

// PC 0x00514a90
void miscItemmenuHideModeForceOff(void)
{
    hideOff(&item_menu);
    ItemIconSetBaseAlphaRatio(1.0f);
    miscCursorSetBaseAlphaRatio(1.0f);
}

/* Hides the menu at once: the timer is set behind the five seconds and the one in which it fades. */
// PC 0x00514ad0
void miscItemmenuHideModeForceOn(void)
{
    item_menu.hide_timer = sfSysEnvFPS() * 5 + sfSysEnvFPS() + 1;
    item_menu.is_hidden = HIDDEN_GONE;
}

/* Returns how far a movement of max_cnt frames has come, 0 to 1: fast at first, then slower. */
// PC 0x004e25c0
static float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt <= 0) return 0.0f;
    if (cnt >= max_cnt) return 1.0f;
    t = (float)cnt / (float)max_cnt - 1.0f;
    return 1.0f - t * t;
}

// PC 0x00514af0
static void miscItemmenuObjConstruct(MiscItemMenu *menu)
{
    MiscItemIcon *iwk = menu->items;
    int i;

    for (i = 0; i < ITEMMENU_NUM; i++) {
        _sfMenuObjRect rect;
        rect.x = i * ICON_SIZE + 17;
        rect.y = sfSysEnvDrawBufferHeight() - 88;
        rect.w = ICON_SIZE;
        rect.h = ICON_SIZE;
        sfMenuAdd(&menu->mng, rect);
        ItemIconConstruct(iwk, ICON_X(i), ICON_Y, 48.0f, 48.0f);
        iconSetNumber(iwk, GameItemPossessionNumber(i));
        iwk->id = i;
        iwk++;
    }
}

/* The weapon in Henry's hand carries the mark, but not in room 302. A golf club that breaks in his hand changes its kind in the menu, while
   weapon_kind keeps the whole club. */
static void ReflectWeapons(MiscItemIcon *iwk, GameItem kind)
{
    static struct { GameItem driver, broken_driver; } d[12] = {
        { ITEM_DRIVER, ITEM_DRIVER_BROKEN }, { ITEM_SPOON, ITEM_SPOON_BROKEN }, { ITEM_MID_MASHY, ITEM_MID_MASHY_BROKEN },
        { ITEM_MASHY_IRON, ITEM_MASHY_IRON_BROKEN }, { ITEM_MASHY, ITEM_MASHY_BROKEN }, { ITEM_SPADE_MASHY, ITEM_SPADE_MASHY_BROKEN },
        { ITEM_MASHY_NIBLICK, ITEM_MASHY_NIBLICK_BROKEN }, { ITEM_PITCHER, ITEM_PITCHER_BROKEN }, { ITEM_NIBLICK, ITEM_NIBLICK_BROKEN },
        { ITEM_PITCHING_WEDGE, ITEM_PITCHING_WEDGE_BROKEN }, { ITEM_SAND_WEDGE, ITEM_SAND_WEDGE_BROKEN },
        { ITEM_PUTTER, ITEM_PUTTER_BROKEN },
    };
    GameItem weapon = player_ext_info[PLAYER_HENRY].weapon_kind;
    int i;

    if (gamew.stage != GAME_STAGE_3LDK) {
        if (kind == weapon) {
            iconFlagOn(iwk, ITEM_ICON_EQUIP);
        } else {
            for (i = 0; i < sizeof(d) / sizeof(d[0]); i++) {
                if (kind == d[i].broken_driver && weapon == d[i].driver) {
                    iconFlagOn(iwk, ITEM_ICON_EQUIP);
                    break;
                }
            }
        }
    }
}

/* The weapon in Eileen's hand carries the mark. If the player has just given it to her (is_eileen_weapon_equip), the mark appears when she really
   has it. */
// PC 0x00514be0
static void ReflectEileensWeapons(MiscItemIcon *iwk, GameItem kind)
{
    EileenArmsTypeNo arm = EileenCurrentEquipArms();
    GameItem e_weapon = eil_weapons[arm];

    if (item_menu.is_eileen_weapon_equip) {
        if (kind != ITEM_EMPTY && kind == item_menu.eil_weapon && kind == e_weapon) {
            ItemIconEquipMarkInit(iwk);
            item_menu.is_eileen_weapon_equip = 0;
        }
    } else {
        if (kind != ITEM_EMPTY && kind == e_weapon) iconFlagOn(iwk, ITEM_ICON_EQUIP);
        else iconFlagOff(iwk, ITEM_ICON_EQUIP);
    }
}

static void ReflectSaintMedallion(MiscItemIcon *iwk, int menu_no)
{
    if (GameItemIsEquipSaintMedallion() && menu_no == GameItemGetEquipedSaintMedallionNumber()) iconFlagOn(iwk, ITEM_ICON_EQUIP);
    else iconFlagOff(iwk, ITEM_ICON_EQUIP);
}

/* The icons show what Henry carries. The number is shown for the two guns and their bullets, but not for silver ones. */
// PC 0x00514c40
void miscItemmenuReflectPossession(void)
{
    int i;
    MiscItemIcon *iwk = item_menu.items;

    item_menu.num = 0;
    for (i = 0; i < ITEMMENU_NUM; i++) {
        float x = ICON_X(i);
        float y = ICON_Y;
        GameItem kind = GameItemPossessionKind(i);
        iconSetXYWH(iwk, x, y, 48.0f, 48.0f);
        iconSetKind(iwk, kind);
        iwk->durability = GameItemDurabilityByNum(i);
        iconSetNumber(iwk, GameItemPossessionNumber(i));
        iwk->is_menu = 1;
        iwk->item_index = i;
        iconFlagOff(iwk, ITEM_ICON_EQUIP);
        iconFlagOff(iwk, ITEM_ICON_NUMBER);
        if (GameItemIsWeapon(kind)) {
            ReflectWeapons(iwk, kind);
            switch (kind) {
            case ITEM_SMALL_BULLET:
            case ITEM_LARGE_BULLET:
            case ITEM_HANDGUN:
            case ITEM_REVOLVER:
                iconFlagOn(iwk, ITEM_ICON_NUMBER);
                break;
            }
        } else if (GameItemIsEileensWeapon(kind)) {
            ReflectEileensWeapons(iwk, kind);
        } else if (kind == ITEM_SAINT_MEDALLION) {
            ReflectSaintMedallion(iwk, i);
        }
        if (kind != ITEM_EMPTY) {
            item_menu.num++;
            iconFlagOn(iwk, ITEM_ICON_DISP);
        } else {
            iconFlagOff(iwk, ITEM_ICON_DISP);
        }
        iwk++;
    }
}

/* Henry has already lost the item: the icons go back to how they were before, so that it can be seen going. The tenth icon is left as it is.
   BUG (original): `durability` of the lost item is that of the one now in its place. Only the medallion's picture depends on it: one that is used up
   looks like the next one while it fades, if that is a medallion too. */
// PC 0x00514e00
static void miscItemmenuSetIcons_at_ItemErase(int item_no, GameItem use_item)
{
    int i;
    MiscItemIcon *iwk = item_menu.items;
    float durability;
    GameItem kind;

    if (use_item == ITEM_SAINT_MEDALLION) sfSeCallEx(SE_MEDALLION_BREAK, 1.0f, 0.0f, 0, 1);

    for (i = 0; i < ITEMMENU_NUM - 1; i++) {
        int index = i;                          /* the place in the list: those behind the lost item have moved up by one */

        iconSetKind(iwk, ITEM_EMPTY);
        iconSetNumber(iwk, -1);
        iwk->durability = 0.0f;

        if (i != item_no) {
            int y;
            if (i > item_no) index--;
            kind = GameItemPossessionKind(index);
            durability = GameItemDurabilityByNum(index);
            y = ICON_Y0;
            iconSetXYWH(iwk, ICON_X(i), y + itemmenu_ofs_y, 48.0f, 48.0f);
            iconSetKind(iwk, kind);
            iwk->durability = durability;
            if (kind != ITEM_EMPTY) iconFlagOn(iwk, ITEM_ICON_DISP);
            else iconFlagOff(iwk, ITEM_ICON_DISP);
            iconSetNumber(iwk, GameItemPossessionNumber(index));
        } else {
            int y;
            durability = GameItemDurabilityByNum(item_no);
            kind = use_item;
            y = ICON_Y0;
            iconSetXYWH(iwk, ICON_X(item_no), y + itemmenu_ofs_y, 48.0f, 48.0f);
            iconSetKind(iwk, kind);
            iwk->durability = durability;
            iconFlagOn(iwk, ITEM_ICON_DISP);
            iconSetNumber(iwk, -1);
        }
        iwk++;
    }
}

// PC 0x005172a0
void miscItemmenuConstruct(void)
{
    memset(&item_menu, 0, sizeof(item_menu));
    sfMenuConstruct(&item_menu.mng);
    miscItemmenuObjConstruct(&item_menu);
    miscItemmenuInit();
}

// PC 0x00514fe0
void miscItemmenuInit(void)
{
    itemmenu_ofs_y = 0.0f;
    item_menu.cur_id = 0;
    item_menu.pre_id = 0;
    GameItemWeaponUnequip();
    sfMenuSetCurSelId(&item_menu.mng, 0);
    item_menu.timer = 0;
    miscItemmenuDispOn();
    miscItemmenuDispActive();
    item_menu.step = ITEMMENU_IDLE;
    item_menu.sub_step = 0;
    miscItemmenuReflectPossession();
    miscItemmenuHandleUnlock();
    ItemIconSetBaseAlphaRatio(1.0f);
    item_menu.is_hidden = HIDDEN_NO;
    ItemIconSetBaseAlphaRatio(base_alpha_ratio);
    miscCursorSetBaseAlphaRatio(base_alpha_ratio);
    item_menu.hide_timer = 0;
    item_menu.is_saint_medallion_use = 0;
    item_menu.is_saint_medallion_se = 0;
    item_menu.is_eileen_weapon_equip = 0;
    force_draw_off_count = 0;
    item_menu.is_cursor_update = 1;
}

/* Moves the menu; below 0: up. The item box has it 32 pixels higher. */
// PC 0x00515090
void miscItemmenuSetOfsY(int ofs_y)
{
    int i;
    MiscItemIcon *iwk = item_menu.items;

    itemmenu_ofs_y = (float)ofs_y;
    for (i = 0; i < ITEMMENU_NUM; i++) {
        float x = ICON_X(i);
        float y = ICON_Y;
        sfMenuSetXY(&item_menu.mng, i, i * ICON_SIZE + 17, sfSysEnvDrawBufferHeight() - 88 + ofs_y);
        iconSetXYWH(iwk, x, y, 48.0f, 48.0f);
        iwk++;
    }
}

// PC 0x00515160
void miscItemmenuSetDefaultOfsY(void) { miscItemmenuSetOfsY(0); }
// PC 0x00515170
int miscItemmenuGetOfsY(void) { return itemmenu_ofs_y; }
// PC 0x00515180
unsigned short miscItemmenuGetMenuId(void) { return item_menu.cur_id; }
// PC 0x00515190
GameItem miscItemmenuGetItemKind(void) { return GameItemPossessionKind(item_menu.cur_id); }
// PC 0x005151b0
_sfMenuObjRect miscItemmenuGetRect(unsigned short menu_id) { return sfMenuGetRect(&item_menu.mng, menu_id); }

/* Returns where the player wants the cursor to go. PC: the mouse's wheel counts like the two item keys. If both keys are down, nothing moves, not
   even by the wheel. */
// PC 0x005151f0
static sfMenuCmd miscItemmenuPadToCmd(void)
{
    sfMenuCmd cmd = SF_MENU_INVALID_CMD;
    unsigned int pad = GamePadGetWork(KEY_ITEM_R) | GamePadGetWork(KEY_ITEM_L);
    int is_free = 1;

    if (pad & sfPadGet(0)) is_free = 0;
    if (item_menu.is_handle_ok) {
        unsigned int rep = GamePadGetRepForMenu(0);
        if (mouseWheelDown() || ((rep & GamePadGetWork(KEY_ITEM_L)) && !is_free)) cmd = SF_MENU_LEFT;
        else if (mouseWheelUp() || ((rep & GamePadGetWork(KEY_ITEM_R)) && !is_free)) cmd = SF_MENU_RIGHT;
        if ((sfPadGet(0) & pad) == pad) return SF_MENU_INVALID_CMD;
    }
    return cmd;
}

/* "buruburu": the chosen item shakes for 6 to 8 frames */
static void BuruburuGo(MiscItemMenu *menu)
{
    MiscItemIcon *iwk = &menu->items[menu->cur_id];
    int time = rand() % 3 + 6;
    iconSetBuruMode(iwk, 1);
    iconSetBuruTimer(iwk, time);
}

// PC 0x005152a0
void miscItemmenuForceBuruburuGo(void) { BuruburuGo(&item_menu); }

static void BuruburuClear(MiscItemMenu *menu)
{
    MiscItemIcon *iwk = menu->items;
    int i;

    for (i = 0; i < ITEMMENU_NUM; i++) {
        iconSetBuruTimer(iwk, 0);
        iwk++;
    }
}

/* the cursor's color, by ITEM_ATTR_...: gray for an empty place, red for Henry's weapons and bullets, green for the rest */
static unsigned int GetAttrCol(int attr)
{
    unsigned int rtv;
    if (attr == ITEM_ATTR_UNKNOWN) rtv = 0x80505050;
    else if (attr == ITEM_ATTR_WEAPON) rtv = 0x8004047b;
    else rtv = 0x8004641b;
    return rtv;
}

/* MATCH: through a local pointer (docs/evidence.md) */
static int IsPlayerAlive(void)
{
    PlayerExtInfo *p = player_ext_info;
    return p->status != PLAYER_STAT_DEAD;
}

/* Moves the cursor. Empty places are jumped over: the step is made again until there is an item, ten times at most. A hidden menu, one that is not
   active and a dead Henry keep it where it is. */
// PC 0x005152e0
void miscItemmenuHandle(void)
{
    sfMenuCmd cmd = miscItemmenuPadToCmd();
    int rect_no = pcMouseRectNo(item_menu.mng.atari_top, item_menu.num);        /* PC only */
    int cnt, i, move;

    /* In the item box, if the mouse has moved and is on an item: as many steps as lead there. The wheel and the keys do not count then. */
    if (pcItemBoxMouseOk() && mouseMoved() && rect_no != -1) {
        move = rect_no - item_menu.cur_id;
        if (move > 0) cmd = SF_MENU_RIGHT;
        else if (move < 0) cmd = SF_MENU_LEFT;
        if (!IsPlayerAlive()) cmd = SF_MENU_INVALID_CMD;
        item_menu.pre_id = item_menu.cur_id;
        if (miscItemmenuIsActive() && !miscItemmenuIsHidden()) {
            mouseShow();
            if (cmd != SF_MENU_INVALID_CMD) {
                cnt = 0;
                do {
                    for (i = 0; i < abs(move); i++) sfMenuHandle(&item_menu.mng, cmd);
                    item_menu.cur_id = sfMenuGetId(&item_menu.mng);
                    cnt++;
                    if (GameItemPossessionKind(item_menu.cur_id) != ITEM_EMPTY) break;
                } while (cnt < ITEMMENU_NUM);
                if (cnt >= ITEMMENU_NUM) item_menu.cur_id = 0;
                sfMenuSetCurSelId(&item_menu.mng, item_menu.cur_id);
                if (item_menu.pre_id != item_menu.cur_id) {
                    switch (cmd) {              /* both cases are the same */
                    case SF_MENU_LEFT:
                        sfSeSysCallEx(SE_CURSOR);
                        break;
                    case SF_MENU_RIGHT:
                        sfSeSysCallEx(SE_CURSOR);
                        break;
                    }
                }
            }
        }
    /* else one step by a key or the wheel */
    } else {
        if (!IsPlayerAlive()) cmd = SF_MENU_INVALID_CMD;
        item_menu.pre_id = item_menu.cur_id;
        if (miscItemmenuIsActive() && !miscItemmenuIsHidden()) {
            mouseHide();
            if (cmd != SF_MENU_INVALID_CMD) {
                cnt = 0;
                do {
                    sfMenuHandle(&item_menu.mng, cmd);
                    item_menu.cur_id = sfMenuGetId(&item_menu.mng);
                    cnt++;
                    if (GameItemPossessionKind(item_menu.cur_id) != ITEM_EMPTY) break;
                } while (cnt < ITEMMENU_NUM);
                if (cnt >= ITEMMENU_NUM) item_menu.cur_id = 0;
                sfMenuSetCurSelId(&item_menu.mng, item_menu.cur_id);
                if (item_menu.pre_id != item_menu.cur_id) {
                    switch (cmd) {              /* both cases are the same */
                    case SF_MENU_LEFT:
                        sfSeSysCallEx(SE_CURSOR);
                        break;
                    case SF_MENU_RIGHT:
                        sfSeSysCallEx(SE_CURSOR);
                        break;
                    }
                }
            }
        }
    }
    item_menu.cur_id = sfMenuGetId(&item_menu.mng);
}

/* The items behind start_index move by one place. dir ITEMMENU_SLIDE_CLOSE: to the left, the item at start_index has gone; ITEMMENU_SLIDE_ROOM: to
   the right, a new one is in the list at start_index and gets room. The icon at start_index itself is not seen meanwhile. Returns 1 when they have
   arrived, 0 before, -1 if there is no such place. */
// PC 0x00515500
int miscItemmenuSlide(int start_index, int dir, int cur_cnt, int max_cnt)
{
    int rtv = 0;
    float ratio = get_ratio(cur_cnt, max_cnt);
    int i, y;
    MiscItemIcon *iwk;
    float src_x, dst_x, x;

    if (start_index < 0 || start_index >= ITEMMENU_NUM) return -1;
    iwk = &item_menu.items[start_index];
    for (i = start_index; i < ITEMMENU_NUM; i++) {
        if (dir == ITEMMENU_SLIDE_CLOSE) {
            if (i == start_index) {
                src_x = ICON_X(ITEMMENU_NUM);
                dst_x = ICON_X(ITEMMENU_NUM - 1);
                iwk->item_index = ITEMMENU_NUM - 1;
                iconSetNumber(iwk, -1);
            } else {
                src_x = ICON_X(i);
                dst_x = ICON_X(i - 1);
                iwk->item_index = i - 1;
            }
        } else {
            if (i == start_index) {
                src_x = ICON_X(ITEMMENU_NUM - 1);
                dst_x = ICON_X(ITEMMENU_NUM);
                iwk->item_index = ITEMMENU_NUM - 1;
                iconSetNumber(iwk, -1);
            } else {
                src_x = ICON_X(i - 1);
                dst_x = ICON_X(i);
                iwk->item_index = i + 1;
            }
        }
        y = ICON_Y0;
        x = src_x + (dst_x - src_x) * ratio;
        iconSetXYWH(iwk, x, y + itemmenu_ofs_y, 48.0f, 48.0f);
        ItemIconSetColor(iwk, ICON_COLOR);
        iwk++;
    }

    if (cur_cnt >= max_cnt) {
        if (dir == ITEMMENU_SLIDE_CLOSE) {      /* both branches are the same */
            int x, y;
            iwk = &item_menu.items[start_index];
            x = ICON_X(start_index);
            y = ICON_Y0;
            iconSetXYWH(iwk, (float)x, y + itemmenu_ofs_y, 48.0f, 48.0f);
        } else {
            int x, y;
            iwk = &item_menu.items[start_index];
            x = ICON_X(start_index);
            y = ICON_Y0;
            iconSetXYWH(iwk, (float)x, y + itemmenu_ofs_y, 48.0f, 48.0f);
        }
        rtv = 1;
    }
    return rtv;
}

/* The same for an item that comes out of the box: it is not in the list yet, so the one at start_index moves to the right too. dir is not used. */
// PC 0x005157b0
static int miscItemmenuSlide_box(int start_index, int dir, int cur_cnt, int max_cnt)
{
    int rtv = 0;
    float ratio = get_ratio(cur_cnt, max_cnt);
    int i, y;
    MiscItemIcon *iwk;
    float src_x, dst_x, x;

    if (start_index < 0 || start_index >= ITEMMENU_NUM) return -1;
    iwk = &item_menu.items[start_index];
    for (i = start_index; i < ITEMMENU_NUM; i++) {
        src_x = ICON_X(i);
        dst_x = ICON_X(i + 1);
        iwk->item_index = i + 1;
        y = ICON_Y0;
        x = src_x + (dst_x - src_x) * ratio;
        iconSetXYWH(iwk, x, y + itemmenu_ofs_y, 48.0f, 48.0f);
        ItemIconSetColor(iwk, ICON_COLOR);
        iwk++;
    }
    if (cur_cnt >= max_cnt) rtv = 1;
    return rtv;
}

/* Is one of these buttons (SF_PAD_...) down? Never while the menu is locked. */
// PC 0x005158f0
static int IsPad(unsigned int pad)
{
    if (item_menu.is_handle_ok) return sfPadGet(0) & pad;
    return 0;
}

/* Counts the time in which none of the menu's keys is used; walking does not count as one. Returns 1 when the menu is to fade: after five seconds,
   or at once by the right mouse button, "cancel" or down. Without the option it always stays. */
// PC 0x00515910
static int miscItemmenuHideCheck(MiscItemMenu *menu)
{
    int rtv = 0;

    if (miscItemmenuHideModeGet() == 1) {
        if (IsPlayerAlive()) {
            if (mouseMiddlePressed() || GamePadChk(0, KEY_USEITEM) || IsPad(SF_PAD_UP | SF_PAD_LEFT | SF_PAD_RIGHT)
                || mouseWheelUp() || mouseWheelDown()) {
                hideOff(menu);
            } else if (mouseRightPressed() || GamePadChk(0, KEY_CANCEL) || IsPad(SF_PAD_DOWN)) {
                menu->hide_timer = hideWait() + 1;
            } else {
                menu->hide_timer++;
            }
        }
        if (hideOver(menu->hide_timer)) rtv = 1;
    } else {
        hideOff(menu);
    }
    return rtv;
}

/* The chosen item glows, about once in a second. So does the medallion Henry wears while it works against something, but at an even brightness. */
// PC 0x00515a10
static void miscItemmenuBlinkUpdate(MiscItemMenu *menu)
{
    float v;
    MiscItemIcon *iwk = menu->items;
    int i;
    unsigned short menu_id = miscItemmenuGetMenuId();
    int cnt = menu->timer;
    unsigned char c;

    v = 103.0f + 24.0f * sgMathSinF(cnt * 6.2831855f / (32.0f * (sfSysEnvFPS() / 30.0f)));
    v = sgMathClampF(v, 0.0f, 127.0f);
    for (i = 0; i < ITEMMENU_NUM; i++) {
        GameItem item_id = iwk ? iwk->kind : ITEM_EMPTY;
        if (item_id != ITEM_EMPTY) {
            if ((i == menu_id && miscItemmenuIsActive())
                || (item_menu.is_saint_medallion_use && i == GameItemGetEquipedSaintMedallionNumber())) {
                c = ftoi(v);
                if (iwk->kind == ITEM_SAINT_MEDALLION && i == GameItemGetEquipedSaintMedallionNumber() && miscItemmenuGetSMTimer()) c = 0xa0;
                ItemIconSetColor(iwk, 0x80000000 | c << 16 | c << 8 | c);
            } else {
                ItemIconSetColor(iwk, ICON_COLOR);
            }
        }
        iwk++;
    }
}

// PC 0x00515b50
static void miscItemmenuUpdatePossession(MiscItemMenu *menu)
{
    int i;
    MiscItemIcon *iwk = menu->items;

    for (i = 0; i < ITEMMENU_NUM; i++) {
        iconSetNumber(iwk, GameItemPossessionNumber(i));
        iwk++;
    }
}

/* The following miscItemmenuUpdate_... functions are the steps of the menu (ITEMMENU_...). They return 1 when the step is over; this one returns the
   step that comes next, 0 while it stays at rest. */
// PC 0x00515ba0
static int miscItemmenuUpdate_Idle(MiscItemMenu *menu)
{
    int rtv = 0;
    int i;
    MiscItemIcon *iwk = menu->items;

    miscItemmenuUpdatePossession(menu);
    for (i = 0; i < ITEMMENU_NUM; i++) {
        int y = ICON_Y0;
        iconSetXYWH(iwk, ICON_X(i), y + itemmenu_ofs_y, 48.0f, 48.0f);
        iwk++;
    }
    if (miscItemmenuHideCheck(menu)) rtv = ITEMMENU_HIDE;
    return rtv;
}

/* A new item: the others make room, then it comes down into its place and gets clearer. */
// PC 0x00515c40
static int miscItemmenuUpdate_Add(MiscItemMenu *menu)
{
    int rtv = 0;
    MiscItemIcon *iwk;
    float ratio;
    int add_index = menu->item_index;
    float x, y;
    unsigned char a;
    unsigned int col;

    switch (menu->sub_step) {
    case ADD_STEP_ROOM:                         /* the others make room */
        iwk = &menu->items[add_index];
        iconFlagOff(iwk, ITEM_ICON_DISP);
        if (miscItemmenuSlide(add_index, ITEMMENU_SLIDE_ROOM, menuTimer(menu), frames(SLIDE_TIME))) menu->sub_step++;
        break;
    case ADD_STEP_ROOM_END:
        menu->sub_step = ADD_STEP_DOWN;
    /* fall through */
    case ADD_STEP_DOWN:                         /* it comes down */
        ratio = get_ratio(framesAfter(menu->timer, SLIDE_TIME), frames(SLIDE_TIME));
        iwk = &menu->items[add_index];
        x = ICON_X(add_index);
        y = (float)(int)(ICON_Y0 - (1.0f - ratio) * 48.0f) + itemmenu_ofs_y;
        a = ftoi(128.0f * ratio);
        col = a << 24 | 0x303030;
        iconFlagOn(iwk, ITEM_ICON_DISP);
        ItemIconSetColor(iwk, col);
        iconSetXYWH(iwk, x, y, 48.0f, 48.0f);
        break;
    }
    if (slideOver(menu->timer)) {
        miscItemmenuReflectPossession();
        menu->item_index = -1;
        rtv = 1;
    }
    return rtv;
}

/* an item is used up: it rises and fades, then the others close the gap */
// PC 0x00515ec0
static int miscItemmenuUpdate_Use(MiscItemMenu *menu)
{
    int rtv = 0;
    MiscItemIcon *iwk;
    float ratio;
    int cnt = menu->timer;
    int use_index = menu->item_index;
    int y;
    unsigned char a;
    unsigned int col;

    switch (menu->sub_step) {
    case USE_STEP_RISE:                         /* it rises */
        iwk = &menu->items[use_index];
        ratio = get_ratio(menu->timer, frames(SLIDE_TIME));
        iconSetNumber(iwk, -1);
        y = ICON_Y0 - ratio * 24.0f;
        a = ftoi((128.0f - 128.0f * ratio));
        col = a << 24 | 0x808080;
        iconSetXYWH(iwk, ICON_X(use_index), (y + itemmenu_ofs_y), 48.0f, 48.0f);
        ItemIconSetColor(iwk, col);
        /* it was the last one, and the cursor stood on it: back by one */
        if (cnt == 0 && GameItemPossessionKind(menu->cur_id) == ITEM_EMPTY) sfMenuSetCurSelId(&menu->mng, menu->cur_id - 1);
        if (slideHalf(cnt)) {
            iconSetKind(iwk, ITEM_EMPTY);
            iconSetNumber(iwk, -1);
            iwk->durability = 0.0f;
            menu->sub_step++;
        }
        break;
    case USE_STEP_CLOSE:                        /* the gap closes */
        cnt -= frames(SLIDE_TIME);
        rtv = miscItemmenuSlide(use_index, ITEMMENU_SLIDE_CLOSE, cnt, frames(SLIDE_TIME));
        break;
    }
    if (rtv) {
        menu->item_index = -1;
        miscItemmenuReflectPossession();
    }
    return rtv;
}

/* An enemy takes an item: as when it is used up, but it rises higher, and the cursor stays on the item it was on. */
// PC 0x00516160
static int miscItemmenuUpdate_Rob(MiscItemMenu *menu)
{
    int rtv = 0;
    MiscItemIcon *iwk;
    float ratio;
    int cnt = menu->timer;
    int use_index = menu->item_index;
    int y;
    unsigned char a;
    unsigned int col;

    switch (menu->sub_step) {
    case ROB_STEP_RISE:                         /* it rises */
        iwk = &menu->items[use_index];
        ratio = get_ratio(menu->timer, frames(SLIDE_TIME));
        iconSetNumber(iwk, -1);
        y = ICON_Y0 - ratio * 36.0f;
        a = ftoi((128.0f - 128.0f * ratio));
        col = a << 24 | 0x808080;
        iconSetXYWH(iwk, ICON_X(use_index), (y + itemmenu_ofs_y), 48.0f, 48.0f);
        ItemIconSetColor(iwk, col);
        if (slideHalf(cnt)) {
            iconSetKind(iwk, ITEM_EMPTY);
            iconSetNumber(iwk, -1);
            iwk->durability = 0.0f;
            menu->sub_step++;
        }
        break;
    case ROB_STEP_CURSOR: {
        int cursor_id = sfMenuGetId(&menu->mng);
        if (cursor_id > menu->item_index) sfMenuSetCurSelId(&menu->mng, cursor_id - 1);
        menu->sub_step++;
        }
    /* fall through */
    case ROB_STEP_CLOSE:                        /* the gap closes */
        cnt -= frames(SLIDE_TIME);
        rtv = miscItemmenuSlide(use_index, ITEMMENU_SLIDE_CLOSE, cnt, frames(SLIDE_TIME));
        break;
    }
    if (rtv) {
        menu->item_index = -1;
        miscItemmenuReflectPossession();
        rtv = 1;
    }
    return rtv;
}

/* The menu fades within a second and stays away until left, right, up, "use item" or the wheel is used. That press only brings it back: until then
   miscItemmenuHandle does not move the cursor, and PlayerUIItemORShoot uses no item.
   BUG (original): the middle mouse button, which uses an item too and counts in miscItemmenuHideCheck, is missing here: it does not bring the menu
   back. */
// PC 0x00516410
static int miscItemmenuUpdate_Hide(MiscItemMenu *menu)
{
    int rtv = 0;
    int i;
    MiscItemIcon *iwk = menu->items;
    int cnt = hideAfter(menu->hide_timer);
    float alpha_ratio = 0.0f;

    if (IsPlayerAlive()) {
        if (miscItemmenuHideModeGet() && !mouseWheelUp() && !mouseWheelDown() && !IsPad(SF_PAD_UP | SF_PAD_LEFT | SF_PAD_RIGHT)
            && !GamePadChk(0, KEY_USEITEM)) {
            float ratio = 1.0f - get_ratio(cnt, sfSysEnvFPS());
            menu->is_hidden = HIDDEN_FADING;
            if (cnt >= sfSysEnvFPS()) menu->is_hidden = HIDDEN_GONE;
            alpha_ratio = base_alpha_ratio * ratio;
            menu->hide_timer++;
        } else {
            alpha_ratio = base_alpha_ratio;
            hideOff(menu);
            rtv = 1;
        }
    }
    ItemIconSetBaseAlphaRatio(alpha_ratio);
    miscCursorSetBaseAlphaRatio(alpha_ratio);
    for (i = 0; i < ITEMMENU_NUM; i++) {
        int y = ICON_Y0;
        iconSetXYWH(iwk, ICON_X(i), y + itemmenu_ofs_y, 48.0f, 48.0f);
        iwk++;
    }
    return rtv;
}

/* An item comes out of the item box: the others make room. misc_itembox.c moves the item itself, and says when it is over. */
// PC 0x00516580
static int miscItemmenuUpdate_BoxAdd(MiscItemMenu *menu)
{
    int add_index = menu->item_index;
    if (miscItemBoxIsBoxToMenuEnd()) return 1;
    if (miscItemmenuSlide_box(add_index, ITEMMENU_SLIDE_ROOM, menuTimer(menu), frames(SLIDE_TIME))) menu->item_index = -1;
    return 0;
}

/* An item goes into the item box: as when it is used up. */
// PC 0x005165f0
static int miscItemmenuUpdate_BoxDel(void)
{
    static float durability = 0;                /* the item's own: it is no longer in the list */
    MiscItemMenu *p_menu = &item_menu;
    int rtv = 0;
    MiscItemIcon *iwk;
    float ratio;
    int use_index = p_menu->item_index;
    int y;
    unsigned char a;
    unsigned int col;

    switch (p_menu->sub_step) {
    case BOX_DEL_STEP_INIT:
        durability = p_menu->items[use_index].durability;
        p_menu->sub_step = BOX_DEL_STEP_RISE;
    /* fall through */
    case BOX_DEL_STEP_RISE:                     /* it rises */
        iwk = &p_menu->items[use_index];
        ratio = get_ratio(p_menu->timer, frames(SLIDE_TIME));
        iconSetKind(iwk, p_menu->used_item_kind);
        iconSetNumber(iwk, -1);
        iwk->durability = durability;
        y = ICON_Y0 - ratio * 24.0f;
        a = ftoi((128.0f - 128.0f * ratio));    /* STAND-IN: these brackets and those round y's sum below (docs/stand-ins.md) */
        col = a << 24 | 0x808080;
        iconSetXYWH(iwk, ICON_X(use_index), (y + itemmenu_ofs_y), 48.0f, 48.0f);
        ItemIconSetColor(iwk, col);
        if (p_menu->timer == 0 && GameItemPossessionKind(p_menu->cur_id) == ITEM_EMPTY)
            sfMenuSetCurSelId(&p_menu->mng, p_menu->cur_id - 1);
        if (slideHalf(p_menu->timer)) {
            iconSetKind(iwk, ITEM_EMPTY);
            iconSetNumber(iwk, -1);
            iwk->durability = 0.0f;
            p_menu->sub_step++;
        }
        break;
    case BOX_DEL_STEP_CLOSE:                    /* the gap closes */
        miscItemmenuSlide(use_index, ITEMMENU_SLIDE_CLOSE, framesAfter(p_menu->timer, SLIDE_TIME), frames(SLIDE_TIME));
        break;
    }
    if (slideOver(p_menu->timer)) {
        p_menu->item_index = -1;
        miscItemmenuReflectPossession();
        rtv = 1;
    }
    return rtv;
}

/* One frame of the menu: begins the step that flag asks for, goes over to hiding and back, and runs the step. Nothing is drawn yet. */
// PC 0x00516940
static void miscItemmenuDrawUpdate(MiscItemMenu *menu)
{
    int f_rtv;

    miscItemmenuBlinkUpdate(menu);
    if (menu->step != ITEMMENU_IDLE) BuruburuClear(menu);
    switch (menu->flag) {
    case ITEMMENU_ADD:
        menu->step = ITEMMENU_ADD;
        menu->sub_step = ADD_STEP_ROOM;
        break;
    case ITEMMENU_USE:
        miscItemmenuSetIcons_at_ItemErase(menu->item_index, menu->used_item_kind);
        menu->step = ITEMMENU_USE;
        menu->sub_step = USE_STEP_RISE;
        break;
    case ITEMMENU_ROB:
        miscItemmenuSetIcons_at_ItemErase(menu->item_index, menu->used_item_kind);
        menu->step = ITEMMENU_ROB;
        menu->sub_step = ROB_STEP_RISE;
        break;
    case ITEMMENU_BOX_ADD:
        menu->step = ITEMMENU_BOX_ADD;
        menu->sub_step = 0;
        break;
    case ITEMMENU_BOX_DEL:
        menu->step = ITEMMENU_BOX_DEL;
        menu->sub_step = BOX_DEL_STEP_INIT;
        break;
    }
    if (menu->flag) menu->flag = 0;

    /* somebody has hidden the menu, or has shown it again */
    if (menu->step != ITEMMENU_HIDE) {
        if (miscItemmenuIsHidden()) {
            menu->step = ITEMMENU_HIDE;
            menu->sub_step = 0;
        }
    } else if (hideBefore(menu->hide_timer)) {
        menu->step = ITEMMENU_IDLE;
        menu->sub_step = 0;
    }

    switch (menu->step) {
    case ITEMMENU_IDLE:
        miscItemmenuReflectPossession();
        f_rtv = miscItemmenuUpdate_Idle(menu);
        if (f_rtv) {
            menu->step = f_rtv;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_ADD:
        if (miscItemmenuUpdate_Add(menu)) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_USE:
        if (miscItemmenuUpdate_Use(menu)) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_ROB:
        if (miscItemmenuUpdate_Rob(menu)) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_HIDE:
        if (miscItemmenuUpdate_Hide(menu)) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_BOX_ADD:
        if (miscItemmenuUpdate_BoxAdd(menu)) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    case ITEMMENU_BOX_DEL:
        if (miscItemmenuUpdate_BoxDel()) {
            menu->flag = 0;
            menu->step = ITEMMENU_IDLE;
            menu->sub_step = 0;
        }
        break;
    }
}

static void miscItemmenuDrawItems(MiscItemMenu *menu)
{
    int i;
    MiscItemIcon *iwk = menu->items;

    for (i = 0; i < ITEMMENU_NUM; i++) {
        ItemIconDraw(iwk);
        iwk++;
    }
}

/* What both updates have in common: the shaking, and the sound of a medallion that works. */
// PC 0x005172d0
static void miscItemmenuUpdate0(void)
{
    int i;

    if (item_menu.cur_id != item_menu.pre_id) {
        BuruburuGo(&item_menu);
        miscCursorSetTimer(0);
    }

    /* finds nothing: only a medallion wears down to 0, and miscItemmenuDecreaseDurability erases that at once. A broken weapon has 1 left */
    for (i = 0; i < ITEMMENU_NUM; i++) {
        if (GameItemPossessionKind(i) != ITEM_EMPTY && GameItemDurabilityByNum(i) <= 0.0f) miscItemmenuEraseItem(i);
    }

    if (item_menu.is_saint_medallion_use) {     /* the medallion works: the menu is shown */
        miscItemmenuSMTimerInc();
        hideOff(&item_menu);
        if (!item_menu.is_saint_medallion_se) {
            sfSeCallEx(SE_MEDALLION, 1.0f, 0.0f, 0, 1);
            item_menu.is_saint_medallion_se = 1;
        }
    } else {
        miscItemmenuSMTimerClear();
        if (item_menu.is_saint_medallion_se) {
            sfSeStop(SE_MEDALLION, 0);
            item_menu.is_saint_medallion_se = 0;
        }
    }
}

// PC 0x005173e0
void miscItemmenuUpdate(void)
{
    miscItemmenuUpdate0();
    miscCursorSetColor(GetAttrCol(GameItemGetAttr(GameItemPossessionKind(item_menu.cur_id))));
    item_menu.is_cursor_update = 1;
    miscItemmenuDrawUpdate(&item_menu);
    item_menu.is_saint_medallion_use = 0;       /* miscItemmenuDecreaseDurability sets it again in every frame in which the medallion works */
    if (item_menu.is_cursor_update) {           /* always true: see the line above miscItemmenuDrawUpdate */
        float x = ICON_X(item_menu.cur_id);
        float cy = ICON_Y;
        miscCursorSetXYWH(x, cy, 48.0f * sfSysEnvPixelAspect(), 48.0f);
    }
    item_menu.timer++;

    /* the item at the cursor has gone: back by one */
    if (GameItemPossessionKind(item_menu.cur_id) == ITEM_EMPTY) sfMenuSetCurSelId(&item_menu.mng, item_menu.cur_id - 1);
}

/* The same while the item box is open. misc_itembox.c puts the cursor in its place; its color is that of the item chosen in the menu, or in the box,
   whichever is active. is_saint_medallion_use is not taken back here. */
// PC 0x005174e0
void miscItemmenuUpdate_Box(void)
{
    GameItem kind;

    miscItemmenuUpdate0();
    if (miscItemBoxGetActive() == ACTIVE_MENU) kind = GameItemPossessionKind(item_menu.cur_id);
    else kind = miscItemBoxGetKind();
    miscCursorSetColor(GetAttrCol(GameItemGetAttr(kind)));
    miscItemmenuDrawUpdate(&item_menu);
    item_menu.timer++;
}

// PC 0x00516ac0
void miscItemmenuDraw(void)
{
    if (miscItemmenuIsDisp()) {
        if (force_draw_off_count > 0) {
            force_draw_off_count--;
            miscCursorDispOff();
        } else {
            miscItemmenuDrawItems(&item_menu);
        }
    }
}

/* Only moves the mark to the weapon at menu_id; -1: takes it away. The weapon itself is changed by PlayerWeaponSet: the two functions called here do
   nothing. */
// PC 0x00516b10
void miscItemmenuEquipWeapon(int menu_id)
{
    int i;
    MiscItemIcon *iwk = item_menu.items;

    if (menu_id == -1) {
        GameItemWeaponUnequip();
        for (i = 0; i < ITEMMENU_NUM; i++) {
            GameItem kind = GameItemPossessionKind(i);
            if (GameItemIsWeapon(kind)) iconFlagOff(iwk, ITEM_ICON_EQUIP);
            iwk++;
        }
    } else {
        for (i = 0; i < ITEMMENU_NUM; i++) {
            GameItem kind = GameItemPossessionKind(i);
            if (GameItemIsWeapon(kind)) {
                if (i == menu_id) {
                    ItemIconEquipMarkInit(iwk);
                    GameItemWeaponEquip(menu_id);
                } else {
                    iconFlagOff(iwk, ITEM_ICON_EQUIP);
                }
            }
            iwk++;
        }
    }
}

/* The player has given Eileen this weapon. The mark follows in ReflectEileensWeapons, when she holds it. */
// PC 0x00516bb0
void miscItemmenuEquipEileenWeapon(GameItem kind)
{
    item_menu.is_eileen_weapon_equip = 1;
    item_menu.eil_weapon = kind;
}

// PC 0x00516bd0
void miscItemmenuUnequipEileenWeapon(void)
{
    item_menu.is_eileen_weapon_equip = 0;
    item_menu.eil_weapon = ITEM_EMPTY;
}

/* Henry puts on the medallion at menu_id. If he wears that one already, or with -1, he takes it off. */
// PC 0x00516be0
void miscItemmenuEquipSaintMedallion(int menu_id)
{
    MiscItemIcon *iwk;
    int i, no;

    if (menu_id == -1) {
        GameItemSaintMedallionUnequip();
        for (i = 0; i < ITEMMENU_NUM; i++) {
            iwk = &item_menu.items[i];
            if (iwk->kind == ITEM_SAINT_MEDALLION) iconFlagOff(iwk, ITEM_ICON_EQUIP);
        }
    } else {
        if (GameItemIsEquipSaintMedallion()) {
            no = GameItemGetEquipedSaintMedallionNumber();
            if (no == menu_id) {
                iwk = &item_menu.items[menu_id];
                iconFlagOff(iwk, ITEM_ICON_EQUIP);
                GameItemSaintMedallionUnequip();
            } else {
                iwk = &item_menu.items[no];
                iconFlagOff(iwk, ITEM_ICON_EQUIP);
                iwk = &item_menu.items[menu_id];
                ItemIconEquipMarkInit(iwk);
                GameItemSaintMedallionEquip(menu_id);
            }
        } else {
            iwk = &item_menu.items[menu_id];
            ItemIconEquipMarkInit(iwk);
            GameItemSaintMedallionEquip(menu_id);
        }
    }
}

// PC 0x00516d10
GameItem miscItemmenuGetEquipWeaponKind(void) { return player_ext_info[PLAYER_HENRY].weapon_kind; }

/* Returns 0 if no explanation comes up for this item. */
static int item_check_is_info_ok(GameItem kind)
{
    if (kind == ITEM_KEY_OF_SICKROOM) return 0;
    return 1;
}

/* Henry picks up an item. The first of each kind stops the game and shows its explanation. Memos only set their bit. If the menu is full, nothing
   happens. */
// PC 0x00516d20
void miscItemmenuGetItem(GameItem item_id)
{
    int item_index = GameItemGetIndex(item_id);
    MiscItemIcon *iwk;
    int flag;

    if (!GameItemGet(item_id)) {
        if (!GameItemIsMemo(item_id)) {
            iwk = &item_menu.items[item_index];
            miscItemmenuReflectPossession();
            item_menu.flag = ITEMMENU_ADD;
            item_menu.item_index = item_index;
            item_menu.timer = 0;
            iconFlagOff(iwk, ITEM_ICON_DISP);
            hideOff(&item_menu);
            ItemIconSetBaseAlphaRatio(base_alpha_ratio);
            miscCursorSetBaseAlphaRatio(base_alpha_ratio);
            if (item_check_is_info_ok(item_id) && !GameItemFlagGet(item_id)) {
                GamePauseForceItemInfoSet(item_index);
                force_draw_off_count = 2;       /* the menu is not drawn for two frames */
            }
            GameItemGetFlagOn(item_id);
        } else {
            flag = GameGetItemParamMemoFlag(item_id);
            event_flag.flag[flag / 8] |= 1 << (flag & 7);
        }
    }
}

/* Takes one of the items at menu_id away. The movement is shown only if it was the last one there. */
// PC 0x00516e30
void miscItemmenuEraseItem(int menu_id)
{
    GameItem kind = GameItemPossessionKind(menu_id);

    miscItemmenuReflectPossession();
    if (GameItemErase(menu_id)) {
        item_menu.flag = ITEMMENU_USE;
        item_menu.item_index = menu_id;
        item_menu.used_item_kind = kind;
        item_menu.timer = 0;
        hideOff(&item_menu);
        ItemIconSetBaseAlphaRatio(base_alpha_ratio);
        miscCursorSetBaseAlphaRatio(base_alpha_ratio);
    }
}

// PC 0x00516eb0
void miscItemmenuEraseItemByKind(GameItem kind)
{
    int i;

    for (i = 0; i < ITEMMENU_NUM; i++) {
        if (GameItemPossessionKind(i) == kind) {
            miscItemmenuEraseItem(i);
            return;
        }
    }
}

/* The same for an item that an enemy takes (EnemyRobItem).
   BUG (original): the icons are set after the item is gone, not before as in miscItemmenuEraseItem. If Henry carried ten items, the tenth icon is
   empty during the movement, because miscItemmenuSetIcons_at_ItemErase leaves it as it is. */
// PC 0x00516ee0
void miscItemmenuRobItem(int menu_id)
{
    GameItem kind = GameItemPossessionKind(menu_id);

    if (GameItemRob(menu_id)) {
        miscItemmenuReflectPossession();
        item_menu.flag = ITEMMENU_ROB;
        item_menu.item_index = menu_id;
        item_menu.used_item_kind = kind;
        item_menu.timer = 0;
        hideOff(&item_menu);
        ItemIconSetBaseAlphaRatio(base_alpha_ratio);
        miscCursorSetBaseAlphaRatio(base_alpha_ratio);
    }
}

/* Wears an item out by one use, and returns what is left. A saint medallion that is used up disappears. */
// PC 0x00516f60
float miscItemmenuDecreaseDurability(GameItem kind)
{
    float rtv = GameItemDecreaseDurability(kind);
    int i;
    MiscItemIcon *iwk;

    if (rtv > 0.0f && kind == ITEM_SAINT_MEDALLION) {
        miscItemmenuSMTimerInc();
        item_menu.is_saint_medallion_use = 1;
    }
    iwk = item_menu.items;
    for (i = 0; i < ITEMMENU_NUM; i++) {
        if (GameItemPossessionKind(i) == ITEM_SAINT_MEDALLION && GameItemDurabilityByNum(i) <= 0.0f) {
            iconFlagOff(iwk, ITEM_ICON_EQUIP);
            GameItemSaintMedallionUnequip();
            miscItemmenuEraseItem(i);
            item_menu.is_saint_medallion_use = 0;
        }
        iwk++;
    }
    return rtv;
}

static int miscItemmenuSearch(GameItem kind)
{
    int i;
    for (i = 0; i < ITEMMENU_NUM; i++) if (GameItemPossessionKind(i) == kind) return i;
    return -1;
}

/* Loads a gun with the bullets at menu_id; if none are left there, their icon goes. If the handgun held the other kind of bullets, the two kinds
   change places, and no icon goes. */
// PC 0x00517000
void miscItemmenuReload(GameItem weapon, int menu_id)
{
    int result = 1;
    int pre_num = item_menu.num;
    int num;
    int bullet_num = 0;
    int rest_num;
    int def_num = 0;
    int is_exchange = 0;
    GameItem kind;
    int gun_index;

    num = 0;                                    /* MATCH: a statement of its own (docs/evidence.md) */

    miscItemmenuReflectPossession();
    if (menu_id >= 0 && menu_id < ITEMMENU_NUM) {
        gun_index = GameItemSearchItem(weapon);
        kind = GameItemPossessionKind(menu_id);
        num = GameItemPossessionNumber(gun_index);
        bullet_num = GameItemPossessionNumber(menu_id);
        def_num = GameItemGetDefaultNum(kind);
        if (weapon == ITEM_HANDGUN) {
            if (num && kind != GameItemHandgunAmmoKind()) is_exchange = 1;
            result = GameItemReloadHandgunAmmo(menu_id);
        } else if (weapon == ITEM_REVOLVER) {
            result = GameItemReloadRevolverAmmo(menu_id);
        }
    }

    if (result == 0) {                          /* something was loaded */
        rest_num = pre_num;
        if (!is_exchange) {
            if (num + bullet_num <= def_num) rest_num = pre_num - 1;
        }
        if (pre_num > rest_num) {
            item_menu.flag = ITEMMENU_USE;
            item_menu.item_index = menu_id;
            item_menu.used_item_kind = kind;
            item_menu.timer = 0;
        }
        hideOff(&item_menu);
        ItemIconSetBaseAlphaRatio(base_alpha_ratio);
        miscCursorSetBaseAlphaRatio(base_alpha_ratio);
    }
}

/* An item is coming out of the box; only the movement begins here (miscItemmenuUpdate_BoxAdd). */
// PC 0x00517130
void miscItemmenuBoxToMenu(GameItem kind)
{
    int index = GameItemBoxToPossessionIndex(kind);

    if (index != -1) {
        item_menu.flag = ITEMMENU_BOX_ADD;
        item_menu.item_index = index;
        item_menu.timer = 0;
    }
}

// PC 0x00517160
void miscItemmenuMenuToBox(int menu_id)
{
    GameItem kind = GameItemPossessionKind(menu_id);

    item_menu.flag = ITEMMENU_BOX_DEL;
    item_menu.item_index = menu_id;
    item_menu.used_item_kind = kind;
    GameItemPossessionToBox(menu_id);
    item_menu.timer = 0;
}

/* Breaks off any movement. The menu is shown and at rest. */
// PC 0x005171a0
void miscItemmenuSetIdleStep(void)
{
    item_menu.flag = 0;
    item_menu.step = ITEMMENU_IDLE;
    item_menu.sub_step = 0;
    hideOff(&item_menu);
}

// PC 0x005171e0
int miscItemmenuHaveAnItem(GameItem kind) { return miscItemmenuSearch(kind) >= 0; }

// PC 0x00517210
void miscItemmenuCursorForceSet(int menu_id)
{
    if (menu_id >= 0 && menu_id < ITEMMENU_NUM && menu_id < item_menu.num) sfMenuSetCurSelId(&item_menu.mng, menu_id);
}

/* PC only: the player goes back to the title (src/pc/main.c). The last line has no effect: miscItemmenuUpdate sets is_cursor_update to 1 before it
   asks for it. */
// PC 0x00517550
void pcItemmenuDispOffNoCursor(void)
{
    miscItemmenuDispOff();
    item_menu.is_cursor_update = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
