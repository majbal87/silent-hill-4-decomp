/* sh4/game/misc/misc_itemicon.c: draws one item's icon, for the item menu (small) and the chest (large): the picture, the number of bullets, the mark
   of an item in use, and the saint medallion, which cracks as it wears out.

   misc_itemmenu.c and misc_itembox.c each keep their own MiscItemIcons and set kind, place, color and flags; ItemIconDraw draws one.
   base_alpha_ratio makes all icons fade together: the item menu lowers it when it hides. */
#include "game_misc_item.h"
#include "sys_storage_files.h"

#define SMALL_ARC ARC(FILE_SYSTEM_LOAD, 5)      /* the files with the pictures */
#define LARGE_ARC FILE_ITEM_L
#define EQUIP_MARK_TIME 8                       /* frames in which the mark of an item in use appears */

typedef struct {
    unsigned char kind;                         /* 0 GameItem */
    char no;                                    /* 1 which picture of the texture, in rows of 4 (small) or 5 (large); -1: the item has none */
    char image_no;                              /* 2 the texture in the file */
    char clut_no;                               /* 3 its set of color tables */
    char offset_no;                             /* 4 the color table in the set; the large pictures always use the first */
} MiscIconTbl;                                  /* 5 bytes */

/* the small pictures, 48 x 48 */
const MiscIconTbl small_icon_tbl[121] = {
    { ITEM_EMPTY, 0, 0, 0, 0 }, { ITEM_SMALL_BULLET, 14, 1, 1, 14 }, { ITEM_LARGE_BULLET, 13, 1, 1, 13 },
    { ITEM_SILVER_BULLET, 12, 2, 2, 12 }, { ITEM_RED_CHRISM, 10, 3, 3, 10 }, { ITEM_HOLY_CANDLE, 6, 7, 7, 6 },
    { ITEM_LOADS_PRAYER, 12, 3, 3, 12 }, { ITEM_FINISHER, 1, 5, 5, 1 }, { ITEM_SAINT_MEDALLION, 15, 1, 1, 15 },
    { ITEM_HEALTH_DRINK, 11, 2, 2, 11 }, { ITEM_AMPLE, 10, 5, 5, 10 }, { ITEM_FIRST_AID_KIT, 12, 1, 1, 12 },
    { ITEM_HANDGUN, 0, 7, 7, 0 }, { ITEM_REVOLVER, 15, 2, 2, 15 }, { ITEM_IRON_PIPE, 1, 7, 7, 1 }, { ITEM_CUTTER_KNIFE, 7, 7, 7, 7 },
    { ITEM_METAL_BAT, 2, 7, 7, 2 }, { ITEM_DRIVER, 12, 7, 7, 12 }, { ITEM_DRIVER_BROKEN, 13, 7, 7, 13 }, { ITEM_SPOON, 12, 7, 7, 14 },
    { ITEM_SPOON_BROKEN, 14, 7, 7, 13 }, { ITEM_MID_MASHY, 15, 7, 7, 15 }, { ITEM_MID_MASHY_BROKEN, 0, 1, 1, 0 },
    { ITEM_MASHY_IRON, 15, 7, 7, 15 }, { ITEM_MASHY_IRON_BROKEN, 1, 1, 1, 1 }, { ITEM_MASHY, 15, 7, 7, 15 },
    { ITEM_MASHY_BROKEN, 2, 1, 1, 2 }, { ITEM_SPADE_MASHY, 15, 7, 7, 15 }, { ITEM_SPADE_MASHY_BROKEN, 3, 1, 1, 3 },
    { ITEM_MASHY_NIBLICK, 15, 7, 7, 15 }, { ITEM_MASHY_NIBLICK_BROKEN, 4, 1, 1, 4 }, { ITEM_PITCHER, 15, 7, 7, 15 },
    { ITEM_PITCHER_BROKEN, 5, 1, 1, 5 }, { ITEM_NIBLICK, 15, 7, 7, 15 }, { ITEM_NIBLICK_BROKEN, 6, 1, 1, 6 },
    { ITEM_PITCHING_WEDGE, 15, 7, 7, 15 }, { ITEM_PITCHING_WEDGE_BROKEN, 7, 1, 1, 7 }, { ITEM_SAND_WEDGE, 15, 7, 7, 15 },
    { ITEM_SAND_WEDGE_BROKEN, 8, 1, 1, 8 }, { ITEM_PUTTER, 9, 1, 1, 9 }, { ITEM_PUTTER_BROKEN, 10, 1, 1, 10 },
    { ITEM_WINE_BOTTLE, 7, 3, 3, 7 }, { ITEM_WINE_BOTTLE_BROKEN, 8, 3, 3, 8 }, { ITEM_SCOOP, 4, 7, 7, 4 },
    { ITEM_RUSTY_HATCHET, 3, 7, 7, 3 }, { ITEM_PICK_OF_DESPAIR, 8, 7, 7, 8 }, { ITEM_STUN_GUN, 10, 7, 7, 10 },
    { ITEM_SPRAY, 9, 7, 7, 9 }, { ITEM_CLUB, 13, 4, 4, 13 }, { ITEM_CHAIN_SAW, 11, 7, 7, 11 }, { ITEM_KEY_OF_LIBERATION, 14, 4, 4, 14 },
    { ITEM_COIN_OF_LYNCHSTREETLINE, 2, 2, 2, 2 }, { ITEM_CHOCOLATE_MILK, 0, 3, 3, 0 }, { ITEM_SHOVEL_WITH_BLOOD_CHARACTER, 6, 2, 2, 6 },
    { ITEM_RUSTY_BLOODY_KEY, 0, 2, 2, 0 }, { ITEM_RED_PAPER_1, 5, 2, 2, 5 }, { ITEM_RED_PAPER_2, 5, 2, 2, 5 },
    { ITEM_RED_PAPER_3, 5, 2, 2, 5 }, { ITEM_RED_PAPER_4, 5, 2, 2, 5 }, { ITEM_RED_PAPER_5, 5, 2, 2, 5 },
    { ITEM_RED_PAPER_6, 5, 2, 2, 5 }, { ITEM_TORN_RED_PAPER_1, 9, 2, 2, 9 }, { ITEM_TORN_RED_PAPER_2, 9, 2, 2, 9 },
    { ITEM_TORN_RED_PAPER_MISS, 9, 2, 2, 9 }, { ITEM_KEY_OF_SUPERINTENDANT, 8, 2, 2, 8 }, { ITEM_KEY_ROCKER106, 13, 2, 2, 13 },
    { ITEM_CASSETTE_TAPE, 5, 7, 7, 5 }, { ITEM_KEY_WITH_DOLL, 4, 3, 3, 4 }, { ITEM_CHARM_OF_SUCCUBUS, 14, 2, 2, 14 },
    { ITEM_KEY_OF_SICKROOM, 1, 3, 3, 1 }, { ITEM_RED_ENVELOPE, -1, 0, 0, 0 }, { ITEM_SMALL_KEY, 7, 2, 2, 7 },
    { ITEM_CYNTHIAS_PASS, 10, 2, 2, 10 }, { ITEM_OLD_DOLL, 3, 3, 3, 3 }, { ITEM_MASTER_KEY_TO_APART, 5, 3, 3, 5 },
    { ITEM_ARMORIAL_MEDAL, 3, 2, 2, 3 }, { ITEM_PICK_OF_HOPE, 4, 2, 2, 4 }, { ITEM_NAVEL_STRING, 2, 3, 3, 2 },
    { ITEM_ALESSAS_SPEAR, 1, 6, 6, 1 }, { ITEM_DIRTY_ENVELOPE, -1, 0, 0, 0 }, { ITEM_TOY_KEY, 6, 5, 5, 6 },
    { ITEM_1SS_COIN_DIRTY, 8, 5, 5, 8 }, { ITEM_1SS_COIN, 7, 5, 5, 7 }, { ITEM_SB24_KEY, 0, 5, 5, 0 }, { ITEM_HANDLE, 2, 5, 5, 2 },
    { ITEM_DOLLS_HEAD, 8, 4, 4, 8 }, { ITEM_DOLLS_RIGHT_ARM, 9, 4, 4, 9 }, { ITEM_DOLLS_LEFT_ARM, 10, 4, 4, 10 },
    { ITEM_DOLLS_RIGHT_LEG, 11, 4, 4, 11 }, { ITEM_DOLLS_LEFT_LEG, 12, 4, 4, 12 }, { ITEM_UNDERGROUND_KEY, 0, 6, 6, 0 },
    { ITEM_PRISONERS_SHIRT, 3, 5, 5, 3 }, { ITEM_BILLIARD_BALL, 6, 4, 4, 6 }, { ITEM_STUFFED_CAT, 15, 4, 4, 15 },
    { ITEM_VOLLEYBALL, 7, 4, 4, 7 }, { ITEM_SMALL_CANDLE_PACKED, 5, 4, 4, 5 }, { ITEM_SMALL_CANDLE, 5, 4, 4, 5 },
    { ITEM_GHOSTS_KEY, 9, 5, 5, 9 }, { ITEM_DIRTY_STONE1, 2, 6, 6, 1 }, { ITEM_DIRTY_STONE2, 2, 6, 6, 1 },
    { ITEM_DIRTY_STONE3, 2, 6, 6, 1 }, { ITEM_DIRTY_STONE4, 2, 6, 6, 1 }, { ITEM_DIRTY_STONE5, 2, 6, 6, 1 },
    { ITEM_CHANNELING_STONE1, 4, 5, 5, 4 }, { ITEM_CHANNELING_STONE2, 4, 5, 5, 4 }, { ITEM_CHANNELING_STONE3, 4, 5, 5, 4 },
    { ITEM_CHANNELING_STONE4, 4, 5, 5, 4 }, { ITEM_CHANNELING_STONE5, 4, 5, 5, 4 }, { ITEM_PLATE_OF_TEMPTATION, 11, 5, 5, 11 },
    { ITEM_PLATE_OF_ORIGIN, 12, 5, 5, 12 }, { ITEM_PLATE_OF_SURVEILLANCE, 13, 5, 5, 13 }, { ITEM_PLATE_OF_CHAOS, 14, 5, 5, 14 },
    { ITEM_ALBERT_SPORTS_KEY, 0, 4, 4, 0 }, { ITEM_UNIFORM, 3, 6, 6, 3 }, { ITEM_MZ_UPPER_KEY, 1, 3, 3, 1 },
    { ITEM_TRAILER_KEY, 6, 3, 3, 6 }, { ITEM_HANDBAG, 9, 3, 3, 9 }, { ITEM_SUBMACHINEGUN, 4, 4, 4, 4 }, { ITEM_BLACKJACK, 3, 4, 4, 3 },
    { ITEM_HORSEWHIP, 5, 5, 5, 5 }, { ITEM_CHAIN, 15, 5, 5, 15 },
};
/* never read */
const MiscIconTbl small_broken_icon_tbl[15] = {
    { ITEM_DRIVER_BROKEN, 13, 7, 7, 13 }, { ITEM_SPOON_BROKEN, 13, 7, 7, 13 }, { ITEM_MID_MASHY_BROKEN, 0, 1, 1, 0 },
    { ITEM_MASHY_IRON_BROKEN, 1, 1, 1, 1 }, { ITEM_MASHY_BROKEN, 2, 1, 1, 2 }, { ITEM_SPADE_MASHY_BROKEN, 3, 1, 1, 3 },
    { ITEM_MASHY_NIBLICK_BROKEN, 4, 1, 1, 4 }, { ITEM_PITCHER_BROKEN, 5, 1, 1, 5 }, { ITEM_NIBLICK_BROKEN, 6, 1, 1, 6 },
    { ITEM_PITCHING_WEDGE_BROKEN, 7, 1, 1, 7 }, { ITEM_SAND_WEDGE_BROKEN, 8, 1, 1, 8 }, { ITEM_PUTTER_BROKEN, 10, 1, 1, 10 },
    { ITEM_WINE_BOTTLE_BROKEN, -1, 0, 0, 0 }, { ITEM_STUN_GUN, 10, 7, 7, 10 }, { ITEM_SPRAY, 9, 7, 7, 9 },
};
/* whole, cracked, nearly broken */
const MiscIconTbl small_breaking_saint_medallion[3] = {
    { ITEM_SAINT_MEDALLION, 15, 1, 1, 15 }, { ITEM_SAINT_MEDALLION, 1, 4, 4, 1 }, { ITEM_SAINT_MEDALLION, 2, 4, 4, 2 },
};
/* the large pictures, 96 x 96 */
const MiscIconTbl large_icon_tbl[121] = {
    { ITEM_EMPTY, 0, 0, 0, 0 }, { ITEM_SMALL_BULLET, 10, 1, 1, 0 }, { ITEM_LARGE_BULLET, 9, 1, 1, 0 },
    { ITEM_SILVER_BULLET, 4, 2, 2, 0 }, { ITEM_RED_CHRISM, 18, 2, 2, 0 }, { ITEM_HOLY_CANDLE, 6, 0, 0, 0 },
    { ITEM_LOADS_PRAYER, 0, 3, 3, 0 }, { ITEM_FINISHER, 1, 4, 4, 0 }, { ITEM_SAINT_MEDALLION, 11, 1, 1, 0 },
    { ITEM_HEALTH_DRINK, 3, 2, 2, 0 }, { ITEM_AMPLE, 10, 4, 4, 0 }, { ITEM_FIRST_AID_KIT, 8, 1, 1, 0 }, { ITEM_HANDGUN, 0, 0, 0, 0 },
    { ITEM_REVOLVER, 7, 2, 2, 0 }, { ITEM_IRON_PIPE, 1, 0, 0, 0 }, { ITEM_CUTTER_KNIFE, 7, 0, 0, 0 }, { ITEM_METAL_BAT, 2, 0, 0, 0 },
    { ITEM_DRIVER, 12, 0, 0, 0 }, { ITEM_DRIVER_BROKEN, 13, 0, 0, 0 }, { ITEM_SPOON, 12, 0, 0, 0 }, { ITEM_SPOON_BROKEN, 14, 0, 0, 0 },
    { ITEM_MID_MASHY, 15, 0, 0, 0 }, { ITEM_MID_MASHY_BROKEN, 16, 0, 0, 0 }, { ITEM_MASHY_IRON, 15, 0, 0, 0 },
    { ITEM_MASHY_IRON_BROKEN, 17, 0, 0, 0 }, { ITEM_MASHY, 15, 0, 0, 0 }, { ITEM_MASHY_BROKEN, 18, 0, 0, 0 },
    { ITEM_SPADE_MASHY, 15, 0, 0, 0 }, { ITEM_SPADE_MASHY_BROKEN, 19, 0, 0, 0 }, { ITEM_MASHY_NIBLICK, 15, 0, 0, 0 },
    { ITEM_MASHY_NIBLICK_BROKEN, 0, 1, 1, 0 }, { ITEM_PITCHER, 15, 0, 0, 0 }, { ITEM_PITCHER_BROKEN, 1, 1, 1, 0 },
    { ITEM_NIBLICK, 15, 0, 0, 0 }, { ITEM_NIBLICK_BROKEN, 2, 1, 1, 0 }, { ITEM_PITCHING_WEDGE, 15, 0, 0, 0 },
    { ITEM_PITCHING_WEDGE_BROKEN, 3, 1, 1, 0 }, { ITEM_SAND_WEDGE, 15, 0, 0, 0 }, { ITEM_SAND_WEDGE_BROKEN, 4, 1, 1, 0 },
    { ITEM_PUTTER, 5, 1, 1, 0 }, { ITEM_PUTTER_BROKEN, 6, 1, 1, 0 }, { ITEM_WINE_BOTTLE, 15, 2, 2, 0 },
    { ITEM_WINE_BOTTLE_BROKEN, 16, 2, 2, 0 }, { ITEM_SCOOP, 4, 0, 0, 0 }, { ITEM_RUSTY_HATCHET, 3, 0, 0, 0 },
    { ITEM_PICK_OF_DESPAIR, 8, 0, 0, 0 }, { ITEM_STUN_GUN, 10, 0, 0, 0 }, { ITEM_SPRAY, 9, 0, 0, 0 }, { ITEM_CLUB, 17, 3, 3, 0 },
    { ITEM_CHAIN_SAW, 11, 0, 0, 0 }, { ITEM_KEY_OF_LIBERATION, 18, 3, 3, 0 }, { ITEM_COIN_OF_LYNCHSTREETLINE, 14, 1, 1, 0 },
    { ITEM_CHOCOLATE_MILK, 8, 2, 2, 0 }, { ITEM_SHOVEL_WITH_BLOOD_CHARACTER, 18, 1, 1, 0 }, { ITEM_RUSTY_BLOODY_KEY, 12, 1, 1, 0 },
    { ITEM_RED_PAPER_1, 17, 1, 1, 0 }, { ITEM_RED_PAPER_2, 17, 1, 1, 0 }, { ITEM_RED_PAPER_3, 17, 1, 1, 0 },
    { ITEM_RED_PAPER_4, 17, 1, 1, 0 }, { ITEM_RED_PAPER_5, 17, 1, 1, 0 }, { ITEM_RED_PAPER_6, 17, 1, 1, 0 },
    { ITEM_TORN_RED_PAPER_1, 1, 2, 2, 0 }, { ITEM_TORN_RED_PAPER_2, 1, 2, 2, 0 }, { ITEM_TORN_RED_PAPER_MISS, 1, 2, 2, 0 },
    { ITEM_KEY_OF_SUPERINTENDANT, 0, 2, 2, 0 }, { ITEM_KEY_ROCKER106, 5, 2, 2, 0 }, { ITEM_CASSETTE_TAPE, 5, 0, 0, 0 },
    { ITEM_KEY_WITH_DOLL, 12, 2, 2, 0 }, { ITEM_CHARM_OF_SUCCUBUS, 6, 2, 2, 0 }, { ITEM_KEY_OF_SICKROOM, 9, 2, 2, 0 },
    { ITEM_RED_ENVELOPE, -1, 5, 5, 0 }, { ITEM_SMALL_KEY, 19, 1, 1, 0 }, { ITEM_CYNTHIAS_PASS, 2, 2, 2, 0 },
    { ITEM_OLD_DOLL, 11, 2, 2, 0 }, { ITEM_MASTER_KEY_TO_APART, 13, 2, 2, 0 }, { ITEM_ARMORIAL_MEDAL, 15, 1, 1, 0 },
    { ITEM_PICK_OF_HOPE, 16, 1, 1, 0 }, { ITEM_NAVEL_STRING, 10, 2, 2, 0 }, { ITEM_ALESSAS_SPEAR, 17, 4, 4, 0 },
    { ITEM_DIRTY_ENVELOPE, -1, 5, 5, 0 }, { ITEM_TOY_KEY, 6, 4, 4, 0 }, { ITEM_1SS_COIN_DIRTY, 8, 4, 4, 0 },
    { ITEM_1SS_COIN, 7, 4, 4, 0 }, { ITEM_SB24_KEY, 0, 4, 4, 0 }, { ITEM_HANDLE, 2, 4, 4, 0 }, { ITEM_DOLLS_HEAD, 12, 3, 3, 0 },
    { ITEM_DOLLS_RIGHT_ARM, 13, 3, 3, 0 }, { ITEM_DOLLS_LEFT_ARM, 14, 3, 3, 0 }, { ITEM_DOLLS_RIGHT_LEG, 15, 3, 3, 0 },
    { ITEM_DOLLS_LEFT_LEG, 16, 3, 3, 0 }, { ITEM_UNDERGROUND_KEY, 16, 4, 4, 0 }, { ITEM_PRISONERS_SHIRT, 3, 4, 4, 0 },
    { ITEM_BILLIARD_BALL, 10, 3, 3, 0 }, { ITEM_STUFFED_CAT, 19, 3, 3, 0 }, { ITEM_VOLLEYBALL, 11, 3, 3, 0 },
    { ITEM_SMALL_CANDLE_PACKED, 9, 3, 3, 0 }, { ITEM_SMALL_CANDLE, 9, 3, 3, 0 }, { ITEM_GHOSTS_KEY, 9, 4, 4, 0 },
    { ITEM_DIRTY_STONE1, 18, 4, 4, 0 }, { ITEM_DIRTY_STONE2, 18, 4, 4, 0 }, { ITEM_DIRTY_STONE3, 18, 4, 4, 0 },
    { ITEM_DIRTY_STONE4, 18, 4, 4, 0 }, { ITEM_DIRTY_STONE5, 18, 4, 4, 0 }, { ITEM_CHANNELING_STONE1, 4, 4, 4, 0 },
    { ITEM_CHANNELING_STONE2, 4, 4, 4, 0 }, { ITEM_CHANNELING_STONE3, 4, 4, 4, 0 }, { ITEM_CHANNELING_STONE4, 4, 4, 4, 0 },
    { ITEM_CHANNELING_STONE5, 4, 4, 4, 0 }, { ITEM_PLATE_OF_TEMPTATION, 11, 4, 4, 0 }, { ITEM_PLATE_OF_ORIGIN, 12, 4, 4, 0 },
    { ITEM_PLATE_OF_SURVEILLANCE, 13, 4, 4, 0 }, { ITEM_PLATE_OF_CHAOS, 14, 4, 4, 0 }, { ITEM_ALBERT_SPORTS_KEY, 4, 3, 3, 0 },
    { ITEM_UNIFORM, 19, 4, 4, 0 }, { ITEM_MZ_UPPER_KEY, 9, 2, 2, 0 }, { ITEM_TRAILER_KEY, 14, 2, 2, 0 }, { ITEM_HANDBAG, 17, 2, 2, 0 },
    { ITEM_SUBMACHINEGUN, 7, 3, 3, 0 }, { ITEM_BLACKJACK, 8, 3, 3, 0 }, { ITEM_HORSEWHIP, 5, 4, 4, 0 }, { ITEM_CHAIN, 15, 4, 4, 0 },
};
/* never read */
const MiscIconTbl large_broken_icon_tbl[13] = {
    { ITEM_DRIVER_BROKEN, 13, 0, 0, 0 }, { ITEM_SPOON_BROKEN, 14, 0, 0, 0 }, { ITEM_MID_MASHY_BROKEN, 16, 0, 0, 0 },
    { ITEM_MASHY_IRON_BROKEN, 17, 0, 0, 0 }, { ITEM_MASHY_BROKEN, 18, 0, 0, 0 }, { ITEM_SPADE_MASHY_BROKEN, 19, 0, 0, 0 },
    { ITEM_MASHY_NIBLICK_BROKEN, 0, 1, 1, 0 }, { ITEM_PITCHER_BROKEN, 1, 1, 1, 0 }, { ITEM_NIBLICK_BROKEN, 2, 1, 1, 0 },
    { ITEM_PITCHING_WEDGE_BROKEN, 3, 1, 1, 0 }, { ITEM_SAND_WEDGE_BROKEN, 4, 1, 1, 0 }, { ITEM_PUTTER_BROKEN, 6, 1, 1, 0 },
    { ITEM_WINE_BOTTLE_BROKEN, -1, 5, 5, 0 },
};
const MiscIconTbl large_breaking_saint_medallion[3] = {
    { ITEM_SAINT_MEDALLION, 11, 1, 1, 0 }, { ITEM_SAINT_MEDALLION, 5, 3, 3, 0 }, { ITEM_SAINT_MEDALLION, 6, 3, 3, 0 },
};
const float breaking_saint_medallion[3] = { 60.0f, 30.0f, 0.0f };           /* the lowest durability of each picture */
static float base_alpha_ratio;                  /* 0 to 1 */

/* These two set texture and colors of quad to the picture of the item id, which must be in the table. */
// XBOX 0x00115300 PC 0x00513880
void miscItemIconParamSet(sf2dQuad *quad, GameItem id)
{
    int u0, v0;
    sgTexData *tex;
    u32 cbp;
    const MiscIconTbl *d = small_icon_tbl;
    int i;

    for (i = 0; i < sizeof(small_icon_tbl) / sizeof(small_icon_tbl[0]); i++) {
        if (d->kind == id) break;
        d++;
    }
    tex = sf2dGetTex(SMALL_ARC, d->image_no);
    cbp = sf2dGetCBP(SMALL_ARC, d->clut_no);
    if (d->no == -1) {
        sf2dQuadSetUV(quad, 0, 0, 0xff, 0xff);
    } else {
        u0 = d->no % 4 * 48;
        v0 = d->no / 4 * 48;
        sf2dQuadSetUV(quad, u0, v0, u0 + 48, v0 + 48);
    }
    sf2dSetTexData(quad, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(quad, SF_2D_QUAD, cbp, d->offset_no);
}

// XBOX 0x001153c0 PC 0x00513940
void miscItemIconParamSet_Large(sf2dQuad *quad, GameItem id)
{
    int u0, v0;
    sgTexData *tex;
    u32 cbp;
    const MiscIconTbl *d = large_icon_tbl;
    int i;

    for (i = 0; i < sizeof(large_icon_tbl) / sizeof(large_icon_tbl[0]); i++) {
        if (d->kind == id) break;
        d++;
    }
    tex = sf2dGetTex(LARGE_ARC, d->image_no);
    cbp = sf2dGetCBP(LARGE_ARC, d->clut_no);
    if (d->no == -1) {
        sf2dQuadSetUV(quad, 0, 0, 0xff, 0xff);
    } else {
        u0 = d->no % 5 * 96;
        v0 = d->no / 5 * 96;
        sf2dQuadSetUV(quad, u0, v0, u0 + 96, v0 + 96);
    }
    sf2dSetTexData(quad, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(quad, SF_2D_QUAD, cbp, 0);
}

/* cnt as a part of max_cnt, 0 to 1: fast at first, then slower */
// XBOX 0x00115470 PC 0x004e25c0
static float get_ratio(int cnt, int max_cnt)
{
    float t;
    if (cnt <= 0) return 0.0f;
    if (cnt >= max_cnt) return 1.0f;
    t = itof(cnt) / itof(max_cnt) - 1.0f;
    return 1.0f - t * t;
}

// XBOX 0x001154d0 PC 0x005139f0
void ItemIconSetBaseAlphaRatio(float val)
{
    if (val <= 0.0f) val = 0.0f;
    else if (val >= 1.0f) val = 1.0f;
    base_alpha_ratio = val;
}

// XBOX 0x00115500 PC 0x00513a40
static unsigned int BaseAlphaMul(unsigned int src_col)
{
    unsigned char s_a = src_col >> 24;
    s_a = ftoi(itof(s_a) * base_alpha_ratio);
    return (src_col & 0xffffff) | s_a << 24;
}

// XBOX 0x00115550 PC 0x00513a80
void ItemIconSetColor(MiscItemIcon *wk, unsigned int argb)
{
    if (wk) sf2dQuadSetColor(&wk->img, BaseAlphaMul(argb), BaseAlphaMul(argb), BaseAlphaMul(argb), BaseAlphaMul(argb));
}

/* the item is taken into use: the mark appears */
// XBOX 0x00115670 PC 0x00513b40
void ItemIconEquipMarkInit(MiscItemIcon *wk)
{
    wk->equip_cnt = EQUIP_MARK_TIME;
    wk->flag |= ITEM_ICON_EQUIP;
}

/* The mark in the upper left corner. While it appears it narrows from 32 pixels to 8 and gets brighter. */
// XBOX 0x00115690 PC 0x00513b60
static void ItemIconEquipMarkDisp(MiscItemIcon *wk)
{
    static sf2dQuad equip;
    static int flag = 0;
    sgTexData *tex = sf2dGetTex(MISC_PARTS_TEX, 0);
    u32 cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);
    float x = wk->img.x - wk->img.ofs_x + 4.0f;
    float y = wk->img.y - wk->img.ofs_y + 4.0f;
    float w = 8.0f;
    float h = 16.0f;
    float cx;
    unsigned char alpha = 0x80;

    if (wk->equip_cnt) {
        int cnt = EQUIP_MARK_TIME - wk->equip_cnt;
        float ratio = itof(cnt) / itof(EQUIP_MARK_TIME);
        ratio = ratio * ratio;
        cx = x + 4.0f;
        w = 32.0f - 24.0f * ratio;
        x = cx - w / 2.0f;
        alpha = ftoi(16.0f + 112.0f * ratio);
        wk->equip_cnt--;
    }
    if (!flag) {
        sf2dConstruct(&equip, SF_2D_QUAD);
        sf2dSetPrim(&equip, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&equip, 0x50, 0xd8, 0x58, 0xe8);
        sf2dSetTest(&equip, SF_2D_QUAD, TEST_ALL_ALPHA);
        sf2dSetPrim(&equip, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&equip, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }
    sf2dSetTexData(&equip, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&equip, SF_2D_QUAD, cbp, 5);
    sf2dQuadSetXYWH(&equip, x, y, w, h);
    sf2dQuadSetColor(&equip, BaseAlphaMul(alpha << 24 | 0x2c4040), BaseAlphaMul(alpha << 24 | 0x2c4040),
                     BaseAlphaMul(alpha << 24 | 0x2c4040), BaseAlphaMul(alpha << 24 | 0x2c4040));
    sf2dDraw(&equip, SF_2D_QUAD);
}

/* Draws num, up to three digits of 8 x 16 pixels, without zeros in front. Below 0: nothing. */
// XBOX 0x001159c0 PC 0x00513e00
static void NumberDisp(int num, float x, float y, float scale, unsigned int argb)
{
    static sf2dQuad img;
    static int flag = 0;
    sgTexData *tex = sf2dGetTex(MISC_PARTS_TEX, 0);
    u32 cbp = sf2dGetCBP(MISC_PARTS_TEX, 0);

    if (num >= 0) {
        int n[3];                               /* the digits: hundreds, tens, ones */

        n[0] = num / 100;
        n[1] = (num - n[0] * 100) / 10;
        n[2] = num % 10;
        if (!flag) {
            sf2dConstruct(&img, SF_2D_QUAD);
            sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
            sf2dSetTest(&img, SF_2D_QUAD, TEST_ALL_ALPHA);
            sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
            sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
            flag++;
        }
        sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
        sf2dSetClutData(&img, SF_2D_QUAD, cbp, 5);
        sf2dQuadSetColor(&img, BaseAlphaMul(argb), BaseAlphaMul(argb), BaseAlphaMul(argb), BaseAlphaMul(argb));
        sf2dQuadSetScaleX(&img, scale);
        sf2dQuadSetScaleY(&img, scale);
        if (n[0]) {
            sf2dQuadSetUV(&img, n[0] * 8, 0xd8, n[0] * 8 + 8, 0xe8);
            sf2dQuadSetXYWH(&img, x + scale * 0.0f, y, 8.0f, 16.0f);
            sf2dDraw(&img, SF_2D_QUAD);
        }
        if (n[1] || n[0]) {
            sf2dQuadSetUV(&img, n[1] * 8, 0xd8, n[1] * 8 + 8, 0xe8);
            sf2dQuadSetXYWH(&img, x + scale * 8.0f, y, 8.0f, 16.0f);
            sf2dDraw(&img, SF_2D_QUAD);
        }
        sf2dQuadSetUV(&img, n[2] * 8, 0xd8, n[2] * 8 + 8, 0xe8);
        sf2dQuadSetXYWH(&img, x + scale * 16.0f, y, 8.0f, 16.0f);
        sf2dDraw(&img, SF_2D_QUAD);
    }
}

/* The number of bullets, or of things in a pile, for the kinds below. ITEM_ICON_NUMBER decides which icons show it: in the item menu the two guns and
   their bullets, but not the silver ones; in the chest the item in the middle. num_chg_cnt is counted down and has no effect.
   BUG (original): base_alpha_ratio is applied here and again in NumberDisp, so the number fades faster than the icon. */
// XBOX 0x00115d30 PC 0x005140f0
static void ItemIconWeaponInfo(MiscItemIcon *wk, float x, float y)
{
    int num = wk->poss_num;

    if (num != -1) {
        if (wk->num_chg_cnt) {
            if (wk->num_chg_cnt == 0) wk->pre_poss_num = num;          /* never reached */
            wk->num_chg_cnt--;
        }
        switch (wk->kind) {
        case ITEM_SMALL_BULLET:
        case ITEM_LARGE_BULLET:
        case ITEM_SILVER_BULLET:
        case ITEM_HANDGUN:
        case ITEM_REVOLVER:
        case ITEM_HOLY_CANDLE:
        case ITEM_LOADS_PRAYER:
        case ITEM_FINISHER:
        case ITEM_HEALTH_DRINK:
        case ITEM_AMPLE:
        case ITEM_FIRST_AID_KIT:
            NumberDisp(num, x, y, 1.0f, BaseAlphaMul(0x80608080));
            break;
        }
    }
}

// XBOX 0x00115db0 PC 0x00514190
void ItemIconConstruct(MiscItemIcon *wk, float x, float y, float w, float h)
{
    wk->pre_x = x;
    wk->pre_y = y;
    sf2dConstruct(&wk->img, SF_2D_QUAD);
    sf2dQuadUseSprite(&wk->img);
    sf2dQuadSetXYWH(&wk->img, x, y, w, h);
    sf2dQuadSetOffsetXY(&wk->img, (int)(w / 2.0f), (int)(h / 2.0f));
    sf2dSetPrim(&wk->img, SF_2D_QUAD, PRIM_GOURAUD);       /* a color of its own in each corner; they are all the same */
    sf2dQuadSetColor(&wk->img, BaseAlphaMul(0x80303030), BaseAlphaMul(0x80303030), BaseAlphaMul(0x80303030), BaseAlphaMul(0x80303030));
    sf2dSetPrim(&wk->img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dSetTest(&wk->img, SF_2D_QUAD, TEST_ALL_ALPHA);
    sf2dSetPrim(&wk->img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&wk->img, SF_2D_QUAD, ALPHA_MIX_80);
    iconSetKind(wk, ITEM_EMPTY);
    iconFlagOff(wk, ITEM_ICON_DISP);
    iconFlagOn(wk, ITEM_ICON_BURU);
    iconFlagOff(wk, ITEM_ICON_EQUIP);
    iconFlagOn(wk, ITEM_ICON_NUMBER);
    iconSetSize(wk, ICON_SIZE_SMALL);
    wk->poss_num = wk->pre_poss_num = -1;
    wk->num_chg_cnt = 0;
    wk->equip_cnt = 0;
}

/* Returns which of the medallion's three pictures belongs to this durability: 0 whole, 1 cracked, 2 nearly broken. */
static int get_saint_medallion_tex_index(float durability)
{
    int i;
    for (i = 0; i < sizeof(breaking_saint_medallion) / sizeof(breaking_saint_medallion[0]); i++) {
        if (durability >= breaking_saint_medallion[i]) return i;
    }
    return 0;
}

/* the same as miscItemIconParamSet for the medallion; size: ICON_SIZE_...; index: which of the three pictures */
// XBOX 0x00115fb0 PC 0x00514320
static void miscItemIconTexSet_SaintMedallion(sf2dQuad *quad, int size, int index)
{
    sgTexData *tex;
    u32 cbp;
    const MiscIconTbl *d;
    unsigned int emt_id;
    int u0 = 0, v0 = 0, row, w, h;              /* MATCH: u0 and v0 with their values; without them 57 bytes differ. All five with 0 give the same */

    if (size == ICON_SIZE_SMALL) {
        d = &small_breaking_saint_medallion[index];
        emt_id = SMALL_ARC;
        row = 4;
        h = w = 48;
    } else {
        d = &large_breaking_saint_medallion[index];
        emt_id = LARGE_ARC;
        row = 5;
        h = w = 96;
    }
    tex = sf2dGetTex(emt_id, d->image_no);
    cbp = sf2dGetCBP(emt_id, d->clut_no);
    if (d->no == -1) {
        sf2dQuadSetUV(quad, 0, 0, 0xff, 0xff);
    } else {
        u0 = d->no % row * w;
        v0 = d->no / row * h;
        sf2dQuadSetUV(quad, u0, v0, u0 + w, v0 + h);
    }
    sf2dSetTexData(quad, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(quad, SF_2D_QUAD, cbp, d->offset_no);
}

/* Draws the medallion. It goes over from one of its three pictures to the next as it wears out: the picture of its durability is drawn, fainter and
   fainter (blend_ratio), and over it the next one, clearer and clearer. The last one has no next, it only gets fainter, down to a quarter.
   timer: counts while the medallion works against something, 0 if it does not (miscItemmenuGetSMTimer). A copy then grows out of the one he wears and
   vanishes, again and again.
   is_buru: the medallion shakes. OneSaintMedallion draws it twice then, so each time it is fainter.
   BUG (original): base_alpha_ratio is applied more than once, so the medallion fades faster with the menu than the other icons. */
// XBOX 0x00116090 PC 0x00514400
static void OneSaintMedallion0(sf2dQuad *img, int size, int x, int y, int is_buru, int timer, int is_equip, float durability)
{
    static float val[3] = { 100.0f, 60.0f, 30.0f };             /* the highest durability of each picture */

    /* MATCH: starting values that nobody reads (but for that of v). Their number decides, not which: without any one of the six the bytes are the
       same, without two 405 differ */
    int src_index = 0, dst_index = 0;
    float blend_ratio = 0.0f;
    float v = 0.0f;
    float min = 0.0f;
    float alpha = 0.0f;
    unsigned int col = 0;
    unsigned int pre_col = img->col[0];
    unsigned int is_pause_mode = gamew.game_mode == GAME_MODE_PAUSE;

    src_index = get_saint_medallion_tex_index(durability);
    dst_index = src_index + 1;
    if (dst_index >= sizeof(val) / sizeof(val[0])) dst_index = -1;
    min = breaking_saint_medallion[src_index];
    blend_ratio = sgMathAbsF((val[src_index] - durability) / (val[src_index] - min));
    if (src_index == 2 && blend_ratio >= 0.75f) blend_ratio = 0.75f;
    miscItemIconTexSet_SaintMedallion(img, size, src_index);

    /* the copy that grows */
    if (is_equip && !is_pause_mode && timer) {
        float ratio = get_ratio(timer % 16, 16);
        float scale = 1.0f + 0.4f * ratio;
        if (is_buru) alpha = 48.0f;
        else alpha = 128.0f * base_alpha_ratio;
        sf2dQuadSetScaleX(img, scale);
        sf2dQuadSetScaleY(img, scale);
        col = ftoi(alpha * (1.0f - ratio)) << 24 | (pre_col & 0xffffff);
        col = BaseAlphaMul(col);
        sf2dQuadSetColor(img, col, col, col, col);
        sf2dQuadSetXY(img, (float)x, (float)y);
        sf2dDraw(img, SF_2D_QUAD);
        sf2dQuadSetColor(img, pre_col, pre_col, pre_col, pre_col);
    }

    /* the picture itself; v: the alpha at its lowest durability */
    if (src_index == 1) v = 32.0f;
    if (is_buru) {
        alpha = (128.0f + (v - 128.0f) * blend_ratio) * 0.375f;
    } else {
        float a = (float)(pre_col >> 24);
        alpha = (a + (v - a) * blend_ratio) * base_alpha_ratio;
    }
    sf2dQuadSetScaleX(img, 1.0f);
    sf2dQuadSetScaleY(img, 1.0f);
    col = (pre_col & 0xffffff) | ftoi(alpha) << 24;
    col = BaseAlphaMul(col);
    sf2dQuadSetColor(img, col, col, col, col);
    sf2dQuadSetXY(img, (float)x, (float)y);
    sf2dDraw(img, SF_2D_QUAD);

    /* the next picture over it */
    if (dst_index != -1) {
        float a;
        miscItemIconTexSet_SaintMedallion(img, size, dst_index);
        a = (float)(pre_col >> 24);
        alpha = (a + (0.0f - a) * (1.0f - blend_ratio)) * base_alpha_ratio;
        col = (pre_col & 0xffffff) | ftoi(alpha) << 24;
        sf2dQuadSetColor(img, col, col, col, col);
        sf2dQuadSetXY(img, (float)x, (float)y);
        sf2dDraw(img, SF_2D_QUAD);
    }
    sf2dQuadSetColor(img, pre_col, pre_col, pre_col, pre_col);
}

/* as OneIconDraw, for the medallion */
// XBOX 0x00116420 PC 0x00514720
static void OneSaintMedallion(MiscItemIcon *wk)
{
    sf2dQuad *img = &wk->img;
    unsigned int timer = miscItemmenuGetSMTimer();
    int is_equip = ICON_FLAG(wk, ITEM_ICON_EQUIP);

    if (ICON_FLAG(wk, ITEM_ICON_BURU) && iconBuruMode(wk)) {
        int i;
        float amplitude = (float)iconBuruTimer(wk);
        float y = img->y;
        float x = img->x;
        iconBuruTimerDec(wk);
        if (iconBuruTimer(wk) <= 0) iconSetBuruMode(wk, 0);
        for (i = 0; i < 2; i++) {
            OneSaintMedallion0(img, wk->size, (int)(i ? x - amplitude : x + amplitude), (int)y, 1, timer, is_equip, wk->durability);
        }
    } else {
        float durability = wk->durability;
        OneSaintMedallion0(img, wk->size, (int)img->x, (int)img->y, 0, timer, is_equip, durability);
    }
}

/* While it shakes it is drawn twice, faintly, left and right of its place; the timer is also the distance in pixels, so it calms down. */
// XBOX 0x00116520 PC 0x00514820
static void OneIconDraw(MiscItemIcon *wk)
{
    sf2dQuad *img = &wk->img;

    if (wk->size == ICON_SIZE_SMALL) miscItemIconParamSet(img, wk->kind);
    else miscItemIconParamSet_Large(img, wk->kind);
    if (iconFlag(wk, ITEM_ICON_BURU) && iconBuruMode(wk)) {
        int i;
        float amplitude = (float)iconBuruTimer(wk);
        unsigned int col = (img->col[0] & 0xffffff) | 0x30000000;
        float x = img->x;
        float y = img->y;
        iconBuruTimerDec(wk);
        if (iconBuruTimer(wk) <= 0) iconSetBuruMode(wk, 0);
        for (i = 0; i < 2; i++) {
            sf2dQuadSetXY(img, i ? x - amplitude : x + amplitude, y);
            sf2dQuadSetColor(img, col, col, col, col);
            sf2dDraw(img, SF_2D_QUAD);
        }
    } else {
        sf2dDraw(img, SF_2D_QUAD);
    }
}

// XBOX 0x00116630 PC 0x00514920
void ItemIconDraw(MiscItemIcon *wk)
{
    PlayerGetCurrentWork();                     /* the result is not used */
    if (wk->kind != ITEM_EMPTY && iconFlag(wk, ITEM_ICON_DISP)) {
        if (iconFlag(wk, ITEM_ICON_NUMBER))
            ItemIconWeaponInfo(wk, wk->img.x + wk->img.w / 2.0f - 30.0f, wk->img.y + wk->img.h / 2.0f - 20.0f);
        if (wk->kind == ITEM_SAINT_MEDALLION) OneSaintMedallion(wk);
        else OneIconDraw(wk);
        if (iconFlag(wk, ITEM_ICON_EQUIP) && wk->kind != ITEM_EMPTY) ItemIconEquipMarkDisp(wk);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
