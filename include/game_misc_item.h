/* sh4/game/misc: the items on the screen: an item's icon (misc_itemicon.c), the item menu at the lower edge (misc_itemmenu.c), the text that explains
   an item (misc_iexplanation.c), and the chest in Henry's flat (misc_itembox.c). What he carries and what an item can do: game_item.c, gamemain.h.
   Apart from game_misc.h because it brings player.h and eileen.h (EileenArmsTypeNo).
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef GAME_MISC_ITEM_H
#define GAME_MISC_ITEM_H
#include "player.h"
#include "game_misc.h"
#include "eileen.h"

/* ---------------------------------------------------------------- misc_itemicon.c */

enum {                                          /* MiscItemIcon.flag */
    ITEM_ICON_DISP = 1,                         /* it is drawn */
    ITEM_ICON_EQUIP = 2,                        /* the item is in use: it carries a mark */
    ITEM_ICON_NUMBER = 4,                       /* its number is shown: bullets, or things in a pile */
    ITEM_ICON_BURU = 8                          /* it may shake ("buruburu") */
};
#define ICON_SIZE_SMALL 0                       /* MiscItemIcon.size: 48 pixels, in the menu */
#define ICON_SIZE_LARGE 1                       /* 96 pixels, in the chest */
typedef struct {
    sf2dQuad img;                               /* 00 */
    float pre_x, pre_y;                         /* 78 never read */
    GameItem kind;                              /* 80 */
    int size;                                   /* 84 ICON_SIZE_... */
    int poss_num, pre_poss_num;                 /* 88 how many there are; of a gun: the bullets in it. -1: no number. The second is always -1 */
    int num_chg_cnt;                            /* 90 without effect */
    int buru_timer;                             /* 94 frames for which it still shakes */
    int buru_mode;                              /* 98 1: it shakes */
    int equip_cnt;                              /* 9c the mark of an equipped item appears: 8 to 0 */
    int item_index;                             /* a0 never read */
    float durability;                           /* a4 of the saint medallion: from it follows how cracked it looks */
    unsigned char flag;                         /* a8 ITEM_ICON_... */
    unsigned char id;                           /* a9 never read, nor is the next */
    unsigned char is_menu;                      /* aa */
} MiscItemIcon;                                 /* 0xb0 bytes */

/* small functions of a header, each with its own test (the prototype's code shows them). Forced into the callers:
   the game has no calls to them, and without that the compiler makes some */
static __inline int iconFlag(MiscItemIcon *wk, int bit) { if (!wk) return 0; return (wk->flag & bit) == bit; }
#define ICON_FLAG(wk, bit) ((wk) ? ((wk)->flag & (bit)) == (bit) : 0)           /* the same in the other form: OneSaintMedallion needs it */
static __inline void iconFlagOn(MiscItemIcon *wk, int bit) { if (wk) wk->flag |= bit; }
static __inline void iconFlagOff(MiscItemIcon *wk, int bit) { if (wk) wk->flag &= ~bit; }
static __inline int iconBuruMode(MiscItemIcon *wk) { return wk ? wk->buru_mode : 0; }
static __inline void iconSetBuruMode(MiscItemIcon *wk, int mode) { if (wk) wk->buru_mode = mode; }
static __inline int iconBuruTimer(MiscItemIcon *wk) { return wk ? wk->buru_timer : 0; }
static __inline void iconBuruTimerDec(MiscItemIcon *wk) { if (wk) wk->buru_timer--; }
static __inline void iconSetBuruTimer(MiscItemIcon *wk, int timer) { if (wk) wk->buru_timer = timer; }

static __inline void iconSetNumber(MiscItemIcon *wk, int num)
{
    if (wk) {
        if (wk->poss_num != wk->pre_poss_num) wk->num_chg_cnt = 8;
        wk->poss_num = num;
    }
}
static __inline void iconSetDurability(MiscItemIcon *wk, float durability) { wk->durability = durability; }       /* the only one without a test */

static __forceinline void iconSetXYWH(MiscItemIcon *wk, float x, float y, float w, float h)
{
    if (wk) {
        sf2dQuadSetXYWH(&wk->img, x, y, w, h);
        sf2dQuadSetOffsetXY(&wk->img, (int)(w / 2.0f), (int)(h / 2.0f));
        wk->pre_x = wk->img.x;
        wk->pre_y = wk->img.y;
    }
}

static __inline void iconSetKind(MiscItemIcon *wk, GameItem kind) { if (wk) wk->kind = kind; }
static __inline void iconSetSize(MiscItemIcon *wk, int size) { if (wk) wk->size = size; }

void miscItemIconParamSet(sf2dQuad *quad, GameItem id);
void miscItemIconParamSet_Large(sf2dQuad *quad, GameItem id);
void ItemIconSetBaseAlphaRatio(float val);
void ItemIconSetColor(MiscItemIcon *wk, unsigned int argb);
void ItemIconEquipMarkInit(MiscItemIcon *wk);
void ItemIconConstruct(MiscItemIcon *wk, float x, float y, float w, float h);
void ItemIconDraw(MiscItemIcon *wk);

/* ---------------------------------------------------------------- misc_itemmenu.c */

#define ITEMMENU_NUM 10
enum { ITEMMENU_DISP = 1, ITEMMENU_ACTIVE = 2 };                                /* MiscItemMenu.disp_mode */
/* what the item menu is doing (step), and what it is asked to do (flag); the functions miscItemmenuUpdate_... do it */
enum {
    ITEMMENU_IDLE, ITEMMENU_ADD, ITEMMENU_USE, ITEMMENU_HIDE, ITEMMENU_ROB, ITEMMENU_BOX_ADD, ITEMMENU_BOX_DEL
};
typedef struct {
    int num;                                    /* 000 items in it */
    unsigned short cur_id, pre_id;              /* 004 the chosen item, and the one before */
    int disp_mode;                              /* 008 ITEMMENU_DISP, _ACTIVE */
    int step;                                   /* 00c ITEMMENU_IDLE and the others */
    int sub_step;                               /* 010 */
    int timer;                                  /* 014 frames since the step began */
    int flag;                                   /* 018 the step to begin; 0: none */
    int item_index;                             /* 01c the item that comes or goes */
    GameItem used_item_kind;                    /* 020 */
    int hide_timer;                             /* 024 frames since one of the menu's keys was used; after five seconds it fades (MiscOption.hide_icon) */
    unsigned char is_hidden;                    /* 028 HIDDEN_... (misc_itemmenu.c) 0: no, 1: fading, 3: gone */
    unsigned char is_handle_ok;                 /* 029 0: locked, see miscItemmenuHandleLock */
    unsigned char is_cursor_update;             /* 02a without effect: set to 1 right before it is asked for */
    sfMenu mng;                                 /* 02c */
    MiscItemIcon items[ITEMMENU_NUM];           /* 058 */
    unsigned int saint_medallion_timer;         /* 738 counts while the medallion works against something, else 0 */
    unsigned char is_saint_medallion_use;       /* 73c 1: the medallion has worked since the last miscItemmenuUpdate */
    unsigned char is_saint_medallion_se;        /* 73d 1: its sound goes on */
    char is_eileen_weapon_equip;                /* 73e 1: the player has given her eil_weapon, but she does not hold it yet */
    GameItem eil_weapon;                        /* 740 */
    GameItem pre_weapon;                        /* 744 never used */
} MiscItemMenu;                                 /* 0x748 bytes */

GameItem miscItemmenuEileenArmToGameItem(EileenArmsTypeNo no);
void miscItemmenuDispOn(void);
void miscItemmenuDispOff(void);
int miscItemmenuIsDisp(void);
void miscItemmenuDispActive(void);
void miscItemmenuDispNotActive(void);
int miscItemmenuIsActive(void);
int miscItemmenuIsHidden(void);                 /* 1: it is fading or gone */
void miscItemmenuHandleLock(void);              /* keys and mouse do not move the cursor until ...Unlock */
void miscItemmenuHandleUnlock(void);
unsigned int miscItemmenuGetSMTimer(void);      /* "SM": saint medallion */
void miscItemmenuHideModeForceOff(void);        /* shows it; it may fade again after five seconds */
void miscItemmenuHideModeForceOn(void);         /* hides it at once */
void miscItemmenuReflectPossession(void);       /* the icons show what Henry carries */
void miscItemmenuConstruct(void);
void miscItemmenuInit(void);
void miscItemmenuSetOfsY(int ofs_y);
void miscItemmenuSetDefaultOfsY(void);
int miscItemmenuGetOfsY(void);
unsigned short miscItemmenuGetMenuId(void);     /* the place of the chosen item, 0 to 9 */
GameItem miscItemmenuGetItemKind(void);
_sfMenuObjRect miscItemmenuGetRect(unsigned short menu_id);
void miscItemmenuForceBuruburuGo(void);
void miscItemmenuHandle(void);                  /* moves the cursor */
#define ITEMMENU_SLIDE_CLOSE 0                  /* dir: to the left, the item at start_index has gone */
#define ITEMMENU_SLIDE_ROOM  1                  /* to the right, a new one comes there */
int miscItemmenuSlide(int start_index, int dir, int cur_cnt, int max_cnt);
void miscItemmenuUpdate(void);                  /* every frame */
void miscItemmenuUpdate_Box(void);              /* the same while the chest is open */
void miscItemmenuDraw(void);
void miscItemmenuEquipWeapon(int num);          /* only the mark; -1: none. PlayerWeaponSet changes the weapon */
void miscItemmenuEquipEileenWeapon(GameItem kind);
void miscItemmenuUnequipEileenWeapon(void);
void miscItemmenuEquipSaintMedallion(int menu_id);
GameItem miscItemmenuGetEquipWeaponKind(void);
void miscItemmenuGetItem(GameItem item_id);
void miscItemmenuEraseItem(int menu_id);
void miscItemmenuEraseItemByKind(GameItem kind);
void miscItemmenuRobItem(int menu_id);          /* an enemy takes one of the items at this place of the menu */
float miscItemmenuDecreaseDurability(GameItem kind);            /* one use; returns what is left */
void miscItemmenuReload(GameItem weapon, int menu_id);
void miscItemmenuBoxToMenu(GameItem kind);
void miscItemmenuMenuToBox(int menu_id);
void miscItemmenuSetIdleStep(void);
int miscItemmenuHaveAnItem(GameItem kind);
void miscItemmenuCursorForceSet(int menu_id);
void pcItemmenuDispOffNoCursor(void);           /* back to the title */

/* ---------------------------------------------------------------- misc_iexplanation.c. ..._Menu: for an item of the menu, ..._Box: for one in
   the chest */

void miscItemExplInit(void);
int miscItemExplExec_Menu(int is_itembox, int is_force_init);   /* 1: closed */
void miscItemExplDisp_Menu(void);
void miscItemExplDisp_BoxOn(void);
void miscItemExplDisp_BoxOff(void);
void miscItemExplExec_Box(GameItem item_kind, float src_x, float src_y, float src_w, float src_h, int flag);
void miscItemExplDisp_Box(void);
void miscItemExplClear(void);

/* ---------------------------------------------------------------- misc_itembox.c: the chest ("item box"). ev_cmn_itembox.c opens it */

int pcMouseRectNo(_sfMenuObjRect *rect, int num);               /* which of the areas the mouse is in; -1: none */
#define ACTIVE_BOX  0                           /* ItemBox.active: where the cursor is: in the chest ... */
#define ACTIVE_MENU 1                           /* ... or in the item menu */
int miscItemBoxGetActive(void);                 /* ACTIVE_... */
int miscItemBoxIsBoxToMenuEnd(void);            /* 1: the item from the chest has arrived in the menu */
int pcItemBoxMouseOk(void);                     /* 1: the menu's cursor may follow the mouse: only while the chest's screen handles the menu */
GameItem miscItemBoxGetKind(void);              /* the chosen item of the chest */
void miscItemBoxConstruct(void);                /* the chest opens */
void miscItemBoxDestruct(void);
int miscItemBoxExec(int mode);                  /* 1: closed */
void miscItemBoxDraw(void);
void pcItemBoxEnd(void);                        /* called once when the program starts; without effect */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
