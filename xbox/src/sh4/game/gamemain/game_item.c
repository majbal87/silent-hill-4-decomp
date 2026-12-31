/* sh4/game/gamemain/game_item.c: what Henry carries and what lies in the chest in his flat ("the box"): taking, using, reloading, wearing out, moving
   things between the two. All of it is in game_item, which goes into the saved game whole.

   Henry carries up to ten things ("possession"), without gaps and in the order of item_tidy_table. A place is an ItemSlot: a kind and a number. For a
   gun the number is the bullets in it; what kind of bullets is in the handgun stands in game_item.handgun_ammo. The box is sorted in the same way.
   This file only keeps the books: the icons are moved by misc_itemmenu.c and misc_itembox.c, and what an item does to Henry is in
   player_another_ui.c. GameItemGet, the reloading and the moves between menu and box return 1 if it is not possible, and 0 if it is done. */
#define NO_PC_FLOATS                    /* XBOX: of the files game_home.c, game_hospital.c, game_init.c, game_item.c, game_laststage.c the Xbox
                                           program has the three numbers of sh4.h for 2 only. Which ones cannot be told from the program;
                                           that game_home.c and game_hospital.c have them is a guess */
#include "player.h"             /* the items (GameItem); it brings gamemain.h */
#include "sys_env.h"

/* How many come in one find, by kind and level: 1 easy, 2 normal, 3 hard. The first column is not used: there is no level 0 (GameSetGameLevel). For
   bullets it is also how many the gun holds: see GameItemGetDefaultNum. */
static const unsigned char use_item_default[12][4] = {
    { 1, 1, 1, 1 },     /* ITEM_EMPTY */
    { 12, 12, 10, 8 },  /* ITEM_SMALL_BULLET */
    { 6, 6, 6, 6 },     /* ITEM_LARGE_BULLET */
    { 1, 1, 1, 1 },     /* ITEM_SILVER_BULLET */
    { 1, 1, 1, 1 },     /* ITEM_HOLY_CANDLE */
    { 1, 1, 1, 1 },     /* ITEM_FINISHER */
    { 1, 1, 1, 1 },     /* ITEM_RED_CHRISM */
    { 1, 1, 1, 1 },     /* ITEM_LOADS_PRAYER */
    { 1, 1, 1, 1 },     /* ITEM_SAINT_MEDALLION */
    { 1, 1, 1, 1 },     /* ITEM_HEALTH_DRINK */
    { 1, 1, 1, 1 },     /* ITEM_AMPLE */
    { 1, 1, 1, 1 },     /* ITEM_FIRST_AID_KIT */
};
/* The weapons that wear out, and the medallion; ITEM_EMPTY ends the list. The next two tables and after_broken follow its order. */
static const unsigned char broken_items[15] = {
    ITEM_DRIVER, ITEM_SPOON, ITEM_MID_MASHY, ITEM_MASHY_IRON, ITEM_MASHY, ITEM_SPADE_MASHY, ITEM_MASHY_NIBLICK, ITEM_PITCHER, ITEM_NIBLICK,
    ITEM_PITCHING_WEDGE, ITEM_SAND_WEDGE, ITEM_PUTTER, ITEM_WINE_BOTTLE, ITEM_SAINT_MEDALLION, ITEM_EMPTY
};
static const float item_durability_default[14] = { 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f };
static const float item_dec_durability_default[14] = {          /* what one hit costs; the medallion's number is not used */
    10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 1.0f
};
/* How much life they give. Without effect: player_another_ui.c handles these three by name before it would ask, and no other item is of the healing
   kind (GameItemGetAttr). What they do is written there and in player.c. */
static const struct { GameItem kind; float value; } item_recovery_value[3] = {
    { ITEM_HEALTH_DRINK, 30.0f }, { ITEM_AMPLE, 100.0f }, { ITEM_FIRST_AID_KIT, 60.0f }
};
/* The order of the items in the menu and in the box. */
static const unsigned char item_tidy_table[120] = {
    ITEM_IRON_PIPE, ITEM_CUTTER_KNIFE, ITEM_METAL_BAT, ITEM_DRIVER, ITEM_DRIVER_BROKEN, ITEM_SPOON, ITEM_SPOON_BROKEN, ITEM_MID_MASHY,
    ITEM_MID_MASHY_BROKEN, ITEM_MASHY_IRON, ITEM_MASHY_IRON_BROKEN, ITEM_MASHY, ITEM_MASHY_BROKEN, ITEM_SPADE_MASHY, ITEM_SPADE_MASHY_BROKEN,
    ITEM_MASHY_NIBLICK, ITEM_MASHY_NIBLICK_BROKEN, ITEM_PITCHER, ITEM_PITCHER_BROKEN, ITEM_NIBLICK, ITEM_NIBLICK_BROKEN, ITEM_PITCHING_WEDGE,
    ITEM_PITCHING_WEDGE_BROKEN, ITEM_SAND_WEDGE, ITEM_SAND_WEDGE_BROKEN, ITEM_PUTTER, ITEM_PUTTER_BROKEN, ITEM_WINE_BOTTLE, ITEM_WINE_BOTTLE_BROKEN,
    ITEM_SCOOP, ITEM_RUSTY_HATCHET, ITEM_PICK_OF_DESPAIR, ITEM_STUN_GUN, ITEM_SPRAY, ITEM_CLUB, ITEM_CHAIN_SAW, ITEM_HANDGUN, ITEM_SMALL_BULLET,
    ITEM_SILVER_BULLET, ITEM_REVOLVER, ITEM_LARGE_BULLET, ITEM_HOLY_CANDLE, ITEM_FINISHER, ITEM_RED_CHRISM, ITEM_LOADS_PRAYER, ITEM_SAINT_MEDALLION,
    ITEM_HEALTH_DRINK, ITEM_AMPLE, ITEM_FIRST_AID_KIT, ITEM_KEY_OF_LIBERATION, ITEM_COIN_OF_LYNCHSTREETLINE, ITEM_CHOCOLATE_MILK,
    ITEM_SHOVEL_WITH_BLOOD_CHARACTER, ITEM_RUSTY_BLOODY_KEY, ITEM_RED_PAPER_1, ITEM_RED_PAPER_2, ITEM_RED_PAPER_3, ITEM_RED_PAPER_4,
    ITEM_RED_PAPER_5, ITEM_RED_PAPER_6, ITEM_TORN_RED_PAPER_1, ITEM_TORN_RED_PAPER_2, ITEM_TORN_RED_PAPER_MISS, ITEM_KEY_OF_SUPERINTENDANT,
    ITEM_KEY_ROCKER106, ITEM_CASSETTE_TAPE, ITEM_KEY_WITH_DOLL, ITEM_CHARM_OF_SUCCUBUS, ITEM_KEY_OF_SICKROOM, ITEM_RED_ENVELOPE, ITEM_SMALL_KEY,
    ITEM_CYNTHIAS_PASS, ITEM_OLD_DOLL, ITEM_MASTER_KEY_TO_APART, ITEM_ARMORIAL_MEDAL, ITEM_PICK_OF_HOPE, ITEM_NAVEL_STRING, ITEM_DIRTY_ENVELOPE,
    ITEM_TOY_KEY, ITEM_1SS_COIN_DIRTY, ITEM_1SS_COIN, ITEM_SB24_KEY, ITEM_HANDLE, ITEM_DOLLS_HEAD, ITEM_DOLLS_RIGHT_ARM, ITEM_DOLLS_LEFT_ARM,
    ITEM_DOLLS_RIGHT_LEG, ITEM_DOLLS_LEFT_LEG, ITEM_UNDERGROUND_KEY, ITEM_PRISONERS_SHIRT, ITEM_BILLIARD_BALL, ITEM_STUFFED_CAT, ITEM_VOLLEYBALL,
    ITEM_SMALL_CANDLE_PACKED, ITEM_SMALL_CANDLE, ITEM_GHOSTS_KEY, ITEM_DIRTY_STONE1, ITEM_DIRTY_STONE2, ITEM_DIRTY_STONE3, ITEM_DIRTY_STONE4,
    ITEM_DIRTY_STONE5, ITEM_CHANNELING_STONE1, ITEM_CHANNELING_STONE2, ITEM_CHANNELING_STONE3, ITEM_CHANNELING_STONE4, ITEM_CHANNELING_STONE5,
    ITEM_PLATE_OF_TEMPTATION, ITEM_PLATE_OF_ORIGIN, ITEM_PLATE_OF_SURVEILLANCE, ITEM_PLATE_OF_CHAOS, ITEM_ALBERT_SPORTS_KEY, ITEM_MZ_UPPER_KEY,
    ITEM_TRAILER_KEY, ITEM_UNIFORM, ITEM_HANDBAG, ITEM_SUBMACHINEGUN, ITEM_BLACKJACK, ITEM_HORSEWHIP, ITEM_CHAIN, ITEM_ALESSAS_SPEAR
};
#define BOX_CONSUME_MAX 999                     /* of one kind in one place of the box */

GameItemData game_item;
static ItemSlot empty_item;

/* The items' numbers stand in groups. */
#define ITEM_IS_IN(kind, first, last) ((kind) >= (first) && (kind) <= (last))

/* Returns the item's place in item_tidy_table. An empty place comes after everything else. */
// XBOX 0x000f81e0 PC 0x004f5500
int GameItemSearchTidyIndex(GameItem kind)
{
    int i;
    const unsigned char *p = item_tidy_table;

    if (kind == ITEM_EMPTY) return 0x7fffffff;
    for (i = 0; i < sizeof(item_tidy_table) / sizeof(item_tidy_table[0]); i++) {
        if (kind == *p++) return i;
    }
    return -1;
}

/* How many of this item one takes at a time: a find, or what goes from the box into the menu. For a gun: how many bullets it holds. */
// XBOX 0x000f8210 PC 0x004f5530
int GameItemGetDefaultNum(GameItem kind)
{
    int level = GameGetGameLevel();

    switch (kind) {
    case ITEM_HANDGUN: kind = ITEM_SMALL_BULLET; break;
    case ITEM_REVOLVER: kind = ITEM_LARGE_BULLET; break;
    }
    if (kind < ITEM_FIRST_AID_KIT && use_item_default[kind][level] > 1) return use_item_default[kind][level];
    return 1;
}

/* Returns the place in broken_items, -1 if the item does not wear out. */
static int broken_item_number(GameItem kind)
{
    int n = 0;

    if (kind == ITEM_EMPTY) return -1;
    while (broken_items[n] != kind) {
        n++;
        if (!broken_items[n]) return -1;
    }
    return n;
}

/* Bullets count as weapons. */
// XBOX 0x000f8250 PC 0x004f5570
int GameItemIsWeapon(GameItem kind)
{
    int rtv = 0;
    if (kind == ITEM_SMALL_BULLET || kind == ITEM_LARGE_BULLET || kind == ITEM_SILVER_BULLET || ITEM_IS_IN(kind, ITEM_HANDGUN, ITEM_CHAIN_SAW)) rtv = 1;
    return rtv;
}

// XBOX 0x000f8280 PC 0x004f55a0
int GameItemIsConsume(GameItem kind) { return ITEM_IS_IN(kind, ITEM_SMALL_BULLET, ITEM_FIRST_AID_KIT); }

int GameItemIsKey(GameItem kind) { return ITEM_IS_IN(kind, ITEM_KEY_OF_LIBERATION, ITEM_TRAILER_KEY); }

// XBOX 0x000f82a0 PC 0x004f55c0
int GameItemIsMemo(GameItem kind) { return ITEM_IS_IN(kind, ITEM_FIRST_LETTER, ITEM_PASSWORD_MEMO); }

// XBOX 0x000f82c0 PC 0x004f55e0
int GameItemIsEileensWeapon(GameItem kind) { return ITEM_IS_IN(kind, ITEM_HANDBAG, ITEM_CHAIN); }

/* Returns ITEM_ATTR_..., which decides the item's color and its ring in the box. */
// XBOX 0x000f82e0 PC 0x004f5600
int GameItemGetAttr(GameItem kind)
{
    int rtv;

    if (kind == ITEM_EMPTY) rtv = ITEM_ATTR_UNKNOWN;
    else if (GameItemIsMemo(kind)) rtv = ITEM_ATTR_MEMO;
    else if (GameItemIsKey(kind)) rtv = ITEM_ATTR_KEY;
    else if (ITEM_IS_IN(kind, ITEM_HOLY_CANDLE, ITEM_SAINT_MEDALLION)) rtv = ITEM_ATTR_JOREI;
    else if (ITEM_IS_IN(kind, ITEM_HEALTH_DRINK, ITEM_FIRST_AID_KIT)) rtv = ITEM_ATTR_RECOVERY;
    else if (GameItemIsEileensWeapon(kind)) rtv = ITEM_ATTR_EIL_WEAPON;
    else rtv = ITEM_ATTR_WEAPON;
    return rtv;
}

/* Closes the gap at empty_num. */
// XBOX 0x000f8350 PC 0x004f5670
static void item_possession_sort(int empty_num)
{
    int from_num;
    int to_num = empty_num;
    int i;

    for (from_num = empty_num + 1; from_num < ITEM_POSSESSION_MAX; from_num++) {
        if (game_item.possession[from_num].kind) {
            game_item.possession[to_num] = game_item.possession[from_num];
            to_num++;
        }
    }
    for (i = to_num; i < ITEM_POSSESSION_MAX; i++) game_item.possession[i] = empty_item;
}

// XBOX 0x000f83d0 PC 0x004f56f0
void GameItemInit(void)
{
    int i;

    sgQzero(&game_item, sizeof(game_item));
    game_item.handgun_ammo = ITEM_SMALL_BULLET;
    for (i = 0; i < ITEM_POSSESSION_MAX; i++) game_item.possession[i] = empty_item;
    for (i = 0; i < ITEM_BOX_MAX; i++) game_item.box[i] = empty_item;
}

// XBOX 0x000f8490 PC 0x004f57b0
int GameItemCheckPossessionFull(void)
{
    int i;
    for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
        if (!game_item.possession[i].kind) return 0;
    }
    return 1;
}

/* Returns 1 if the box has no room for add_num of this item. Things that are used up share one place for each kind, up to 999, and only that number
   counts; medallions do not. Everything else needs a place of its own, and for that the last ten places are never used. */
// XBOX 0x000f84b0 PC 0x004f57d0
int GameItemCheckBoxFull(GameItem kind, int add_num)
{
    int i;
    int rtv;
    int sum;

    if (kind != ITEM_SAINT_MEDALLION && GameItemIsConsume(kind)) {
        sum = 0;
        for (i = 0; i < game_item.box_max; i++) {
            if (game_item.box[i].kind == kind) sum += game_item.box[i].num;
        }
        rtv = sum + add_num > BOX_CONSUME_MAX;
    } else {
        rtv = game_item.box_max >= ITEM_BOX_MAX - ITEM_POSSESSION_MAX;
    }
    return rtv;
}

/* Returns the first place in the menu with this item, -1 if Henry has none. */
// XBOX 0x000f8510 PC 0x004f5830
int GameItemSearchItem(GameItem kind)
{
    int n;
    for (n = 0; n < ITEM_POSSESSION_MAX; n++) {
        if (game_item.possession[n].kind == kind) return n;
    }
    return -1;
}

/* Returns the place in the menu at which a new item belongs: behind the last one that does not come after it. -1: the menu is full. */
// XBOX 0x000f8540 PC 0x004f5860
int GameItemGetIndex(GameItem kind)
{
    int n = 0;
    int add_no = 0;
    int new_item = GameItemSearchTidyIndex(kind);
    int possess_item;

    while (game_item.possession[n].kind) {
        possess_item = GameItemSearchTidyIndex(game_item.possession[n].kind);
        if (new_item >= possess_item) add_no = n + 1;
        n++;
        if (n >= ITEM_POSSESSION_MAX) return -1;
    }
    return add_no;
}

/* Gives Henry the item. Returns 1 if the menu is full. For a memo it does nothing and returns 0: a memo is an event flag, and the caller sets it
   (miscItemmenuGetItem). A gun comes loaded. */
// XBOX 0x000f85e0 PC 0x004f5900
int GameItemGet(GameItem kind)
{
    int i;
    int n;
    int add_no;
    float durability = 1.0f;

    if (GameItemIsMemo(kind)) return 0;
    add_no = GameItemGetIndex(kind);
    if (add_no == -1) return 1;

    for (i = ITEM_POSSESSION_MAX - 1; i > add_no; i--) game_item.possession[i] = game_item.possession[i - 1];
    n = broken_item_number(kind);
    if (n != -1) durability = item_durability_default[n];
    game_item.possession[add_no].durability = durability;
    game_item.possession[add_no].kind = kind;
    game_item.possession[add_no].num = GameItemGetDefaultNum(kind);
    game_item.possession[add_no].work = 0;
    return 0;
}

// XBOX 0x000f86d0 PC 0x004f59f0
int GameItemPossessionNumberAll(void)
{
    int i;
    int n = 0;

    for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
        if (game_item.possession[i].kind) n++;
    }
    return n;
}

// XBOX 0x000f8750 PC 0x004f5a70
GameItem GameItemPossessionKind(int num) { return game_item.possession[num].kind; }

// XBOX 0x000f8760 PC 0x004f5a80
int GameItemPossessionNumber(int num)
{
    if (num < 0 || num >= ITEM_POSSESSION_MAX) return 0;
    return game_item.possession[num].num;
}

/* Returns how many Henry carries in all. A gun counts as one, whatever is in it. */
// XBOX 0x000f8780 PC 0x004f5aa0
int GameItemPossessionNumberSum(GameItem kind)
{
    int i;
    int n = 0;
    int num;

    if (kind) {
        for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
            if (game_item.possession[i].kind == kind) {
                num = game_item.possession[i].num;
                if (kind == ITEM_HANDGUN || kind == ITEM_REVOLVER) num = 1;
                n += num;
            }
        }
    }
    return n;
}

/* Never reached in the game, see item_recovery_value. */
// XBOX 0x000f8840 PC 0x004f5c10
float GameItemGetRecoveryValue(GameItem kind)
{
    float rtv = 0.0f;
    int i;

    for (i = 0; i < sizeof(item_recovery_value) / sizeof(item_recovery_value[0]); i++) {
        if (item_recovery_value[i].kind == kind) {
            rtv = item_recovery_value[i].value;
            break;
        }
    }
    return rtv;
}

/* What is left of the item: of the first one, of medallions the one he wears. 0 if there is none. */
// XBOX 0x000f95b0 PC 0x004f69e0
float GameItemDurability(GameItem kind)
{
    int num = GameItemSearchItem(kind);
    float rtv = 0.0f;
    int n;

    if (num != -1) {
        if (kind == ITEM_SAINT_MEDALLION) {
            n = GameItemGetEquipedSaintMedallionNumber();
            if (n != -1) rtv = game_item.possession[n].durability;
        } else {
            rtv = game_item.possession[num].durability;
        }
    }
    return rtv;
}

// XBOX 0x000f8880 PC 0x004f5c40
float GameItemDurabilityByNum(int num)
{
    if (num < 0 || num >= ITEM_POSSESSION_MAX) return 0.0f;
    return game_item.possession[num].durability;
}

/* What one use costs. The weapons of the list lose 10 with a hit. For a medallion a use is one frame against one spot of the curse: that is 1 in a
   second for each spot that reaches Henry, and four times as much in room 302 (PlayerCurseSetDamageSpot). */
// XBOX 0x000f88a0 PC 0x004f5c60
static float dec_durability_value(GameItem kind)
{
    float val = 0.0f;
    int n;

    if (kind == ITEM_SAINT_MEDALLION) {
        val = sfSysEnvSPF();
    } else {
        n = broken_item_number(kind);
        if (n >= 0 && n < sizeof(item_dec_durability_default) / sizeof(item_dec_durability_default[0])) val = item_dec_durability_default[n];
    }
    return val;
}

/* The item becomes its broken form. A medallion stays what it is, with nothing left; miscItemmenuDecreaseDurability then takes it away. */
// XBOX 0x000f9610 PC 0x004f6a30
static void Broken(int pos)
{
    int n;
    GameItem kind;
    static const unsigned char after_broken[14] = {
        ITEM_DRIVER_BROKEN, ITEM_SPOON_BROKEN, ITEM_MID_MASHY_BROKEN, ITEM_MASHY_IRON_BROKEN, ITEM_MASHY_BROKEN, ITEM_SPADE_MASHY_BROKEN,
        ITEM_MASHY_NIBLICK_BROKEN, ITEM_PITCHER_BROKEN, ITEM_NIBLICK_BROKEN, ITEM_PITCHING_WEDGE_BROKEN, ITEM_SAND_WEDGE_BROKEN, ITEM_PUTTER_BROKEN,
        ITEM_WINE_BOTTLE_BROKEN, ITEM_SAINT_MEDALLION
    };

    if (pos != -1) {
        n = broken_item_number(game_item.possession[pos].kind);
        kind = after_broken[n];
        game_item.possession[pos].kind = kind;
        if (kind == ITEM_SAINT_MEDALLION) {
            game_item.possession[pos].durability = 0.0f;
            GameItemSaintMedallionUnequip();
        } else {
            game_item.possession[pos].durability = 1.0f;
        }
    }
}

/* Wears the item out by one use. Returns what is left; a weapon that has just broken has 1. */
// XBOX 0x000f9680 PC 0x004f6aa0
float GameItemDecreaseDurability(GameItem kind)
{
    int num;
    float dec_val;

    if (kind == ITEM_SAINT_MEDALLION) num = GameItemGetEquipedSaintMedallionNumber();
    else num = GameItemSearchItem(kind);
    if (num != -1 && game_item.possession[num].durability > 0.0f) {
        dec_val = dec_durability_value(kind);
        game_item.possession[num].durability -= dec_val;
        if (game_item.possession[num].durability <= 0.0f) {
            game_item.possession[num].durability = 0.0f;
            Broken(num);
        }
        return game_item.possession[num].durability;
    }
    return 0.0f;
}

/* Changes nothing. Returns 1 if a weapon is there, but the only caller does not look at it. Which weapon he holds, player_ext_info knows. */
// XBOX 0x000f88f0 PC 0x004f5cb0
int GameItemWeaponEquip(int num)
{
    GameItem kind = game_item.possession[num].kind;
    return ITEM_IS_IN(kind, ITEM_HANDGUN, ITEM_CHAIN_SAW);
}

/* Henry puts on the medallion at num, and takes off any other. Returns 0 if it is something else. */
// XBOX 0x000f8910 PC 0x004f5cd0
int GameItemSaintMedallionEquip(int num)
{
    int rtv = 0;
    int i;

    if (game_item.possession[num].kind == ITEM_SAINT_MEDALLION) {
        game_item.is_saint_medallion_equiped = 1;
        rtv = 1;
    }
    for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
        if (game_item.possession[i].kind == ITEM_SAINT_MEDALLION) {
            if (i == num) game_item.possession[i].work = 1;
            else game_item.possession[i].work = 0;
        }
    }
    return rtv;
}

// XBOX 0x000f8960 PC 0x004f5d20
void GameItemSaintMedallionUnequip(void)
{
    int i;

    game_item.is_saint_medallion_equiped = 0;
    for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
        if (game_item.possession[i].kind == ITEM_SAINT_MEDALLION) game_item.possession[i].work = 0;
    }
}

// XBOX 0x000f8990 PC 0x004f5d50
int GameItemIsEquipSaintMedallion(void) { return game_item.is_saint_medallion_equiped; }

// XBOX 0x000f89a0 PC 0x004f5d60
int GameItemGetEquipedSaintMedallionNumber(void)
{
    int i;
    for (i = 0; i < ITEM_POSSESSION_MAX; i++) {
        if (game_item.possession[i].kind == ITEM_SAINT_MEDALLION && game_item.possession[i].work) return i;
    }
    return -1;
}

/* Empty in the prototype too. */
// XBOX 0x00172250 PC 0x00401000
void GameItemWeaponUnequip(void) {}

/* Takes one away. Returns 1 if it was the last and its place is gone; a gun stays when its last bullet is gone. */
// XBOX 0x000f89d0 PC 0x004f5d90
int GameItemErase(int num)
{
    GameItem kind;

    if (!game_item.possession[num].kind || game_item.possession[num].num <= 0) return 0;
    game_item.possession[num].num--;
    if (game_item.possession[num].num <= 0) {
        kind = game_item.possession[num].kind;
        if (kind != ITEM_HANDGUN && kind != ITEM_REVOLVER) {
            game_item.possession[num] = empty_item;
            item_possession_sort(num);
            return 1;
        }
    }
    return 0;
}

// XBOX 0x000f8a40 PC 0x004f5e00
int GameItemRob(int num) { return GameItemErase(num); }

/* Returns what choosing the item means, ITEM_RESULT_... Bullets and the medallion are "used" too. Nothing happens yet: that is the caller's part. */
// XBOX 0x000f8a50 PC 0x004f5e10
int GameItemUseItem(int num)
{
    int rtv = ITEM_RESULT_NONE;
    GameItem kind = game_item.possession[num].kind;

    if (kind) {
        if (GameItemIsConsume(kind)) rtv = ITEM_RESULT_USE;
        else if (GameItemIsKey(kind)) rtv = ITEM_RESULT_KEY;
        else if (GameItemIsEileensWeapon(kind)) rtv = ITEM_RESULT_EILEENS_WEAPON;
        else if (GameItemIsWeapon(kind)) rtv = player_ext_info[0].weapon_kind == kind ? ITEM_RESULT_ATTACK : ITEM_RESULT_WEAPONCHG;
    }
    return rtv;
}

// XBOX 0x000f8ac0 PC 0x004f5e90
GameItem GameItemHandgunAmmoKind(void) { return game_item.handgun_ammo; }

/* The handgun gets the bullets at num, of another kind, and what was in it takes their place. Returns 1 if he has no handgun. */
// XBOX 0x000f8ad0 PC 0x004f5ea0
int GameItemEquipHandgunAmmo(int num)
{
    int hn = 0;
    int n;
    int kind;

    while (game_item.possession[hn].kind != ITEM_HANDGUN) {
        hn++;
        if (hn >= ITEM_POSSESSION_MAX) return 1;
    }

    n = game_item.possession[num].num;
    kind = game_item.possession[num].kind;
    game_item.possession[num].num = game_item.possession[hn].num;
    if (game_item.possession[num].num > 0) {
        game_item.possession[num].kind = game_item.handgun_ammo;
    } else {
        game_item.possession[num] = empty_item;
        item_possession_sort(num);
    }
    game_item.possession[hn].num = n;
    game_item.handgun_ammo = kind;
    return 0;
}

/* Returns 1 if this gun can take more of these bullets. The handgun takes silver ones instead of others, and the other way round, even when it is
   full. */
// XBOX 0x000f8b80 PC 0x004f5f50
int GameItemIsReloadable(GameItem gun_kind, GameItem bullet)
{
    int rtv = 0;
    int is_silver_bullet_ok = 0;
    int menu_id = GameItemSearchItem(gun_kind);
    int bullet_sum;
    int rest;
    int def_num;

    if (menu_id == -1) return 0;
    bullet_sum = GameItemPossessionNumberSum(bullet);
    if (bullet_sum == 0) return 0;

    rest = GameItemPossessionNumber(menu_id);
    if (gun_kind == ITEM_HANDGUN && bullet == ITEM_SILVER_BULLET
        && (game_item.handgun_ammo != ITEM_SILVER_BULLET || (game_item.handgun_ammo == ITEM_SILVER_BULLET && rest == 0))) {
        is_silver_bullet_ok = 1;
    }
    if (is_silver_bullet_ok) {
        rtv = 1;
    } else {
        def_num = GameItemGetDefaultNum(gun_kind);
        if (bullet == ITEM_SILVER_BULLET) def_num = GameItemGetDefaultNum(bullet);
        if (gun_kind == ITEM_HANDGUN && bullet == ITEM_SMALL_BULLET && game_item.handgun_ammo == ITEM_SILVER_BULLET) rtv = 1;
        else if (rest < def_num) rtv = 1;
    }
    return rtv;
}

/* Returns 1 if he carries this gun and there is nothing in it. */
// XBOX 0x000f8c50 PC 0x004f6020
int GameItemIsAmmoEmpty(GameItem kind)
{
    int rtv = 0;
    int item_no;

    if (GameItemIsWeapon(kind)) {
        for (item_no = 0; item_no < ITEM_POSSESSION_MAX; item_no++) {
            if (game_item.possession[item_no].kind == kind) break;
        }
        if (item_no != ITEM_POSSESSION_MAX) rtv = game_item.possession[item_no].num == 0;
    }
    return rtv;
}

/* Loads the handgun with the bullets at num. If another kind is in it, the two change places. Returns 1 if nothing was loaded: it is full, or he has
   none. A num below 0, "find the bullets yourself", is never given: miscItemmenuReload, the only caller, asks for a real place. */
// XBOX 0x000f8ca0 PC 0x004f6070
int GameItemReloadHandgunAmmo(int num)
{
    int hn;
    int m;

    if (num < 0) {
        num = 0;
        while (game_item.possession[num].kind != game_item.handgun_ammo) {
            num++;
            if (num >= ITEM_POSSESSION_MAX) return 1;
        }
    } else {
        if (game_item.possession[num].kind != game_item.handgun_ammo) return GameItemEquipHandgunAmmo(num);
    }

    hn = 0;
    while (game_item.possession[hn].kind != ITEM_HANDGUN) {
        hn++;
        if (hn >= ITEM_POSSESSION_MAX) return 1;
    }

    m = GameItemGetDefaultNum(game_item.handgun_ammo);          /* silver bullets: 1 */
    if (game_item.possession[hn].num == m) return 1;
    if (game_item.possession[hn].num + game_item.possession[num].num <= m) {
        game_item.possession[hn].num += game_item.possession[num].num;
        game_item.possession[num] = empty_item;
        item_possession_sort(num);
    } else {
        game_item.possession[num].num -= m - game_item.possession[hn].num;
        game_item.possession[hn].num = m;
    }
    return 0;
}

/* The same for the revolver, which takes one kind only. */
// XBOX 0x000f8da0 PC 0x004f6170
int GameItemReloadRevolverAmmo(int num)
{
    int hn;
    int m;

    if (num < 0) {
        num = 0;
        while (game_item.possession[num].kind != ITEM_LARGE_BULLET) {
            num++;
            if (num >= ITEM_POSSESSION_MAX) return 1;
        }
    }

    hn = 0;
    while (game_item.possession[hn].kind != ITEM_REVOLVER) {
        hn++;
        if (hn >= ITEM_POSSESSION_MAX) return 1;
    }

    m = GameItemGetDefaultNum(ITEM_LARGE_BULLET);
    if (game_item.possession[hn].num == m) return 1;
    if (game_item.possession[hn].num + game_item.possession[num].num <= m) {
        game_item.possession[hn].num += game_item.possession[num].num;
        game_item.possession[num] = empty_item;
        item_possession_sort(num);
    } else {
        game_item.possession[num].num -= m - game_item.possession[hn].num;
        game_item.possession[hn].num = m;
    }
    return 0;
}

/* ---- the box ---- */

/* Takes the place num out of the box; those behind it move up. */
// XBOX 0x000f8e90 PC 0x004f6260
static void item_box_delete(int num)
{
    int i;
    int m = --game_item.box_max;

    for (i = num; i < m; i++) game_item.box[i] = game_item.box[i + 1];
    game_item.box[m] = empty_item;
}

/* Changes a place of the menu with one of the box, and puts the box in order again. Returns 1 if the box has no room, or both places are empty.
   The game only ever moves an item to an empty place: its two callers below see to that. The branches in which both places hold something, and
   b_num -1 (before the first of the box), are never reached. */
// XBOX 0x000f9730 PC 0x004f6b50
int GameItemExchangeWithBox(int p_num, int b_num)
{
    GameItem bkind;
    int i;
    ItemSlot tmp = game_item.possession[p_num];

    if (b_num < 0 || b_num >= game_item.box_max) bkind = ITEM_EMPTY;
    else bkind = game_item.box[b_num].kind;

    if (tmp.kind == bkind) {                    /* never reached */
        if (tmp.kind == ITEM_EMPTY) return 1;
        game_item.possession[p_num] = game_item.box[b_num];
        game_item.box[b_num] = tmp;
    } else if (tmp.kind == ITEM_EMPTY) {        /* from the box: no more than a find holds, the rest stays there */
        game_item.possession[p_num].durability = game_item.box[b_num].durability;
        game_item.possession[p_num].kind = bkind;
        game_item.possession[p_num].work = 0;
        if (game_item.box[b_num].num < GameItemGetDefaultNum(bkind)) {
            game_item.possession[p_num].num = game_item.box[b_num].num;
            game_item.box[b_num].num = 0;
        } else {
            game_item.possession[p_num].num = GameItemGetDefaultNum(bkind);
            game_item.box[b_num].num -= GameItemGetDefaultNum(bkind);
        }
        if (game_item.box[b_num].num <= 0) item_box_delete(b_num);
    } else if (bkind == ITEM_EMPTY) {           /* into the box: all of it */
        if (GameItemCheckBoxFull(tmp.kind, tmp.num)) return 1;
        if (b_num < 0) {
            for (i = game_item.box_max; i > 0; i--) game_item.box[i] = game_item.box[i - 1];
            game_item.box[0] = tmp;
        } else {
            game_item.box[game_item.box_max] = tmp;
        }
        game_item.box_max++;
        game_item.possession[p_num] = empty_item;
        item_possession_sort(p_num);
    } else {                                    /* never reached */
        if (GameItemCheckBoxFull(tmp.kind, tmp.num)) return 1;
        game_item.possession[p_num].durability = game_item.box[b_num].durability;
        game_item.possession[p_num].kind = bkind;
        game_item.possession[p_num].num = game_item.box[b_num].num;
        game_item.possession[p_num].work = 0;
        game_item.box[b_num] = tmp;
    }

    GameItemBoxTidy();
    return 0;
}

// XBOX 0x000f8ef0 PC 0x004f62c0
float GameItemBoxDurabilityByNum(int num)
{
    if (num < 0 || num >= ITEM_BOX_MAX) return 0.0f;
    return game_item.box[num].durability;
}

/* Returns the place in the menu which the item would get, -1 if there is no room. */
// XBOX 0x000f8f10 PC 0x004f62e0
int GameItemBoxToPossessionIndex(GameItem kind)
{
    if (kind == ITEM_EMPTY) return -1;
    return GameItemGetIndex(kind);
}

/* Makes a gap in the menu where the item belongs, and takes it there. Returns 1 if there is no room. */
// XBOX 0x000f9950 PC 0x004f6d70
int GameItemBoxToPossession(int box_num)
{
    GameItem kind = GameItemBoxKind(box_num);
    int index = GameItemBoxToPossessionIndex(kind);
    int i;

    if (index == -1) return 1;

    for (i = ITEM_POSSESSION_MAX - 1; i > index; i--) game_item.possession[i] = game_item.possession[i - 1];
    game_item.possession[i] = empty_item;
    return GameItemExchangeWithBox(index, box_num);
}

/* Returns the first free place of the box, -1 if there is none, or nothing to put there. */
static int GameItemPossessionToBoxIndex(int poss_num)
{
    int box_num;
    GameItem kind = GameItemPossessionKind(poss_num);

    if (kind == ITEM_EMPTY) return -1;
    for (box_num = 0; box_num < ITEM_BOX_MAX; box_num++) {
        if (!game_item.box[box_num].kind) return box_num;
    }
    return -1;
}

// XBOX 0x000f99d0 PC 0x004f6df0
int GameItemPossessionToBox(int poss_num)
{
    int box_num = GameItemPossessionToBoxIndex(poss_num);
    if (box_num == -1) return 1;
    return GameItemExchangeWithBox(poss_num, box_num);
}

/* Brings the box into the order of item_tidy_table; the empty places come last. */
// XBOX 0x000f8f30 PC 0x004f6300
static void item_box_sort(void)
{
    int i;
    int j;
    ItemSlot *a;
    int val_a;
    ItemSlot *b;
    int val_b;
    ItemSlot tmp;

    a = game_item.box;
    for (i = 0; i < ITEM_BOX_MAX - 1; i++) {
        val_a = GameItemSearchTidyIndex(a->kind);
        b = a + 1;
        for (j = i + 1; j < ITEM_BOX_MAX; j++) {
            val_b = GameItemSearchTidyIndex(b->kind);
            if (val_a > val_b) {
                tmp = *b;
                *b = *a;
                *a = tmp;
                val_a = GameItemSearchTidyIndex(a->kind);
            }
            b++;
        }
        a++;
    }
}

/* Would the bullets at menu_id fit into the box without a new place? It reckons with places that hold no more than one find. But they hold 999
   (item_box_merge), so it says no even where they do fit. The one who asks makes no use of it (misc_itembox.c). */
// XBOX 0x000f9040 PC 0x004f6410
int GameItemBoxIsAbleToMerge(int menu_id)
{
    int rtv = 0;
    GameItem kind;
    int i;
    int possession_num;
    int sum;
    int def_n;
    int n;

    if (menu_id >= 0 && menu_id < ITEM_POSSESSION_MAX) {
        kind = GameItemPossessionKind(menu_id);
        if (kind == ITEM_SMALL_BULLET || kind == ITEM_LARGE_BULLET) {
            possession_num = GameItemPossessionNumber(menu_id);
            sum = 0;
            def_n = GameItemGetDefaultNum(kind);
            n = 0;
            for (i = 0; i < ITEM_BOX_MAX; i++) {
                if (game_item.box[i].kind == kind) {
                    sum += game_item.box[i].num;
                    n++;
                }
            }
            if (sum != 0 && sum + possession_num < def_n * n) rtv = 1;
        }
    }
    return rtv;
}

/* Puts two neighbors of the same kind together, up to what one place can hold: 999 of the things that are used up, else as many as one find has.
   Two is enough, since it runs after every single item that is put into the box. */
// XBOX 0x000f9100 PC 0x004f6510
static void item_box_merge(void)
{
    int src_cnt;
    int dst_cnt;
    ItemSlot *src;
    ItemSlot *dst;
    int def_n;
    int n;
    static ItemSlot tmp[ITEM_BOX_MAX];

    memcpy(tmp, game_item.box, sizeof(tmp));
    src = tmp;
    dst = game_item.box;
    dst_cnt = 0;
    src_cnt = 0;
    do {
        def_n = GameItemGetDefaultNum(src->kind);
        if (src->kind != ITEM_SAINT_MEDALLION && GameItemIsConsume(src->kind)) def_n = BOX_CONSUME_MAX;
        *dst = *src;
        if (src->kind && src[1].kind == src->kind) {
            n = src[1].num;
            if (src->num + n <= def_n) {
                dst->num += n;
                src++;
                src_cnt++;
            } else {
                dst->num = def_n;
                src[1].num -= def_n - src->num;
            }
        }
        src++;
        src_cnt++;
        dst++;
        dst_cnt++;
    } while (src_cnt < ITEM_BOX_MAX && dst_cnt < ITEM_BOX_MAX);
}

/* Sorts the box, puts together what belongs together, and counts the places in use. */
// XBOX 0x000f9200 PC 0x004f6610
void GameItemBoxTidy(void)
{
    int i;
    int box_max = 0;

    item_box_sort();
    item_box_merge();
    for (i = 0; i < ITEM_BOX_MAX; i++) {
        if (game_item.box[i].kind) box_max++;
    }

    game_item.box_max = box_max;
    for (; box_max < ITEM_BOX_MAX; box_max++) game_item.box[box_max] = empty_item;
}

// XBOX 0x000f9280 PC 0x004f66b0
int GameItemBoxNumberAll(void) { return game_item.box_max; }

// XBOX 0x000f9290 PC 0x004f66c0
int GameItemBoxKind(int num) { return game_item.box[num].kind; }

// XBOX 0x000f92a0 PC 0x004f66d0
int GameItemBoxNumber(int num)
{
    if (num < 0 || num > ITEM_BOX_MAX) return 0;                /* BUG (original): one too many; it reads behind the box */
    return game_item.box[num].num;
}

// XBOX 0x000f92c0 PC 0x004f66f0
int GameItemBoxNumberSum(GameItem kind)
{
    int i;
    int n = 0;
    int m = game_item.box_max;

    for (i = 0; i < m; i++) {
        if (game_item.box[i].kind == kind) n += game_item.box[i].num;
    }
    return n;
}

// XBOX 0x000f9300 PC 0x004f6730
static int GameItemHaveARecoveryItemInMenu(void)
{
    return GameItemPossessionNumberSum(ITEM_HEALTH_DRINK) > 0 || GameItemPossessionNumberSum(ITEM_AMPLE) > 0
        || GameItemPossessionNumberSum(ITEM_FIRST_AID_KIT) > 0;
}

static int GameItemHaveARecoveryItemInBox(void)
{
    return GameItemBoxNumberSum(ITEM_HEALTH_DRINK) > 0 || GameItemBoxNumberSum(ITEM_AMPLE) > 0 || GameItemBoxNumberSum(ITEM_FIRST_AID_KIT) > 0;
}

// XBOX 0x000f9530 PC 0x004f6960
int GameItemHaveARecoveryItem(void) { return GameItemHaveARecoveryItemInMenu() || GameItemHaveARecoveryItemInBox(); }

/* Notes that Henry has found this kind once. The menu explains an item only the first time, and some things lie there only until then. */
// XBOX 0x000f9570 PC 0x004f69a0
void GameItemGetFlagOn(GameItem kind)
{
    if (kind > 0 && kind < ITEM_FLAG_MAX) game_item.flag_tbl[kind] = 1;
}

// XBOX 0x000f9590 PC 0x004f69c0
int GameItemFlagGet(GameItem kind)
{
    int rtv = 0;
    if (kind > 0 && kind < ITEM_FLAG_MAX) rtv = game_item.flag_tbl[kind];
    return rtv;
}

/* STAND-IN: 264 bytes that nothing uses (0xc8fd18; the number in the name is the PC's place); whose they are is not known (docs/final-link.md, "The
   rooms"). */
static char unused_107a090[264] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
