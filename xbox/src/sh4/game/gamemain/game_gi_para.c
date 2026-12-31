/* sh4/game/gamemain/game_gi_para.c: what belongs to each kind of item when it lies in a scene: its model and texture, the size at which it is drawn,
   from where it can be taken, the message that asks "take it?", and for a memo the event flag that says Henry has it.

   Each of these but the place, which is the same for all, is a table with a default for the kinds that are not in it. The functions at the end look a
   kind up. event_hit.c asks for the files when it makes the item and for the size when it draws it, event_obj.c for the message, game_objhit.c for
   the place; event_hit.c, misc_itemmenu.c and misc_memo.c ask for a memo's flag, and enemy/en_modeldata.c for the files of what enemies hold or drop.
   The table of a scene can give other files or another event to an item (MODEL, TEX, EVENT); then what stands here does not count. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2be670, without the three numbers of sh4.h in front of them */
#include "gamemain.h"
#include "game_event.h"

typedef struct {
    float cl_r, cl_h;                           /* 00 a cylinder: radius, height */
    float cb_w, cb_h, cb_d;                     /* 08 a box */
    float sp_r;                                 /* 14 a sphere */
    short id;                                   /* 18 */
} _ItemParamHitDt;                              /* the place in which the player must be, see game_objhit.c */

typedef struct {
    unsigned int model_id;                      /* 0 file numbers, see sys_storage.h */
    unsigned int tex_id;                        /* 4 */
    short id;                                   /* 8 the item, ITEM_... */
} _GetItemParamFileDt;

typedef struct { unsigned int *cmd; short id; } _ItemMsgCtrlDt;         /* a message program, see game_message.h */

typedef struct {
    float sx, sy, sz;                           /* 0 1: as large as the model */
    short id;                                   /* c */
    short world;                                /* e where that holds. 0: in the flat and the tunnel, 1: elsewhere. All lines have 1 */
} _GetItemParamScaleDt;

typedef struct { short flag, id; } _ItemMemoFlagDt;

#define ITEM_ID_DEFAULT (-1)                    /* the id of the defaults; it is not asked for */

/* BUG (original): four lines of item_param_scale have this instead of an item. It is the lower half of a file number of item_model.bin (0xf0..f003),
   so the developers seem to have put in the model instead of the item. The lines are never found; which four items were meant is not known. */
#define ITEM_ID_WRONG   ((short)0xf003)

static _ItemParamHitDt item_param_hit_default = { METER(0.5f), METER(0.25f), METER(0.375f), METER(0.25f), METER(0.375f), METER(0.5f),
                                                  ITEM_ID_DEFAULT };

static _GetItemParamFileDt item_param_fileid_default = { ARC(FILE_WP_MODEL, 80), ARC(FILE_WP_MODEL, 112), ITEM_ID_DEFAULT };
static _GetItemParamFileDt item_param_fileid[153] = {
    { ARC(FILE_ITEM_MODEL, 0), ARC(FILE_ITEM_MODEL, 1), ITEM_SMALL_BULLET }, { ARC(FILE_ITEM_MODEL, 2), ARC(FILE_ITEM_MODEL, 3), ITEM_LARGE_BULLET },
    { ARC(FILE_ITEM_MODEL, 14), ARC(FILE_ITEM_MODEL, 15), ITEM_SILVER_BULLET },
    { ARC(FILE_ITEM_MODEL, 10), ARC(FILE_ITEM_MODEL, 11), ITEM_HOLY_CANDLE },
    { ARC(FILE_ITEM_MODEL, 12), ARC(FILE_ITEM_MODEL, 13), ITEM_SAINT_MEDALLION },
    { ARC(FILE_ITEM_MODEL, 4), ARC(FILE_ITEM_MODEL, 5), ITEM_HEALTH_DRINK },
    { ARC(FILE_ITEM_MODEL, 6), ARC(FILE_ITEM_MODEL, 7), ITEM_FIRST_AID_KIT }, { ARC(FILE_ITEM_MODEL, 8), ARC(FILE_ITEM_MODEL, 9), ITEM_AMPLE },
    { ARC(FILE_EVENT_LS, 0), ARC(FILE_EVENT_LS, 1), ITEM_ALESSAS_SPEAR },
    { ARC(FILE_ITEM_MODEL, 18), ARC(FILE_ITEM_MODEL, 19), ITEM_PLATE_OF_TEMPTATION },
    { ARC(FILE_ITEM_MODEL, 20), ARC(FILE_ITEM_MODEL, 21), ITEM_PLATE_OF_ORIGIN },
    { ARC(FILE_ITEM_MODEL, 22), ARC(FILE_ITEM_MODEL, 23), ITEM_PLATE_OF_SURVEILLANCE },
    { ARC(FILE_ITEM_MODEL, 24), ARC(FILE_ITEM_MODEL, 25), ITEM_PLATE_OF_CHAOS },
    { ARC(FILE_WP_MODEL, 76), ARC(FILE_WP_MODEL, 110), ITEM_FINISHER }, { ARC(FILE_ITEM_MODEL, 28), ARC(FILE_ITEM_MODEL, 29), ITEM_DIRTY_STONE1 },
    { ARC(FILE_ITEM_MODEL, 28), ARC(FILE_ITEM_MODEL, 29), ITEM_DIRTY_STONE2 },
    { ARC(FILE_ITEM_MODEL, 28), ARC(FILE_ITEM_MODEL, 29), ITEM_DIRTY_STONE3 },
    { ARC(FILE_ITEM_MODEL, 28), ARC(FILE_ITEM_MODEL, 29), ITEM_DIRTY_STONE4 },
    { ARC(FILE_ITEM_MODEL, 28), ARC(FILE_ITEM_MODEL, 29), ITEM_DIRTY_STONE5 },
    { ARC(FILE_WP_MODEL, 14), ARC(FILE_WP_MODEL, 91), ITEM_DRIVER }, { ARC(FILE_WP_MODEL, 18), ARC(FILE_WP_MODEL, 92), ITEM_SPOON },
    { ARC(FILE_WP_MODEL, 22), ARC(FILE_WP_MODEL, 93), ITEM_MID_MASHY },
    { ARC(FILE_WP_MODEL, 26), ARC(FILE_WP_MODEL, 94), ITEM_MASHY_IRON }, { ARC(FILE_WP_MODEL, 30), ARC(FILE_WP_MODEL, 95), ITEM_MASHY },
    { ARC(FILE_WP_MODEL, 34), ARC(FILE_WP_MODEL, 96), ITEM_SPADE_MASHY },
    { ARC(FILE_WP_MODEL, 38), ARC(FILE_WP_MODEL, 97), ITEM_MASHY_NIBLICK }, { ARC(FILE_WP_MODEL, 42), ARC(FILE_WP_MODEL, 98), ITEM_PITCHER },
    { ARC(FILE_WP_MODEL, 46), ARC(FILE_WP_MODEL, 99), ITEM_NIBLICK },
    { ARC(FILE_WP_MODEL, 50), ARC(FILE_WP_MODEL, 100), ITEM_PITCHING_WEDGE }, { ARC(FILE_WP_MODEL, 54), ARC(FILE_WP_MODEL, 101), ITEM_SAND_WEDGE },
    { ARC(FILE_WP_MODEL, 58), ARC(FILE_WP_MODEL, 102), ITEM_PUTTER },
    { ARC(FILE_WP_MODEL, 15), ARC(FILE_WP_MODEL, 91), ITEM_DRIVER_BROKEN }, { ARC(FILE_WP_MODEL, 19), ARC(FILE_WP_MODEL, 92), ITEM_SPOON_BROKEN },
    { ARC(FILE_WP_MODEL, 23), ARC(FILE_WP_MODEL, 93), ITEM_MID_MASHY_BROKEN },
    { ARC(FILE_WP_MODEL, 27), ARC(FILE_WP_MODEL, 94), ITEM_MASHY_IRON_BROKEN },
    { ARC(FILE_WP_MODEL, 31), ARC(FILE_WP_MODEL, 95), ITEM_MASHY_BROKEN },
    { ARC(FILE_WP_MODEL, 35), ARC(FILE_WP_MODEL, 96), ITEM_SPADE_MASHY_BROKEN },
    { ARC(FILE_WP_MODEL, 39), ARC(FILE_WP_MODEL, 97), ITEM_MASHY_NIBLICK_BROKEN },
    { ARC(FILE_WP_MODEL, 43), ARC(FILE_WP_MODEL, 98), ITEM_PITCHER_BROKEN },
    { ARC(FILE_WP_MODEL, 47), ARC(FILE_WP_MODEL, 99), ITEM_NIBLICK_BROKEN },
    { ARC(FILE_WP_MODEL, 51), ARC(FILE_WP_MODEL, 100), ITEM_PITCHING_WEDGE_BROKEN },
    { ARC(FILE_WP_MODEL, 55), ARC(FILE_WP_MODEL, 101), ITEM_SAND_WEDGE_BROKEN },
    { ARC(FILE_WP_MODEL, 59), ARC(FILE_WP_MODEL, 102), ITEM_PUTTER_BROKEN },
    { ARC(FILE_ITEM_MODEL2, 0), ARC(FILE_ITEM_MODEL2, 1), ITEM_IRON_PIPE },
    { ARC(FILE_WP_MODEL, 12), ARC(FILE_WP_MODEL, 90), ITEM_HANDGUN }, { ARC(FILE_WP_MODEL, 4), ARC(FILE_WP_MODEL, 86), ITEM_WINE_BOTTLE },
    { ARC(FILE_WP_MODEL, 5), ARC(FILE_WP_MODEL, 87), ITEM_WINE_BOTTLE_BROKEN },
    { ARC(FILE_EVENT_RL03_CMN, 0), ARC(FILE_EVENT_RL03_CMN, 1), ITEM_CUTTER_KNIFE },
    { ARC(FILE_EVENT_RL03_CMN, 2), ARC(FILE_EVENT_RL03_CMN, 3), ITEM_STUN_GUN },
    { ARC(FILE_WP_MODEL, 70), ARC(FILE_WP_MODEL, 107), ITEM_SPRAY },
    { ARC(FILE_ITEM_MODEL2, 2), ARC(FILE_ITEM_MODEL2, 3), ITEM_SCOOP }, { ARC(FILE_EVENT_RL00, 0), ARC(FILE_EVENT_RL00, 1), ITEM_CHOCOLATE_MILK },
    { ARC(FILE_EVENT_RL00_L, 0), ARC(FILE_EVENT_RL00_L, 1), ITEM_CHARM_OF_SUCCUBUS },
    { ARC(FILE_EVENT_RL00_L, 2), ARC(FILE_EVENT_RL00_L, 3), ITEM_RED_ENVELOPE },
    { ARC(FILE_EVENT_RL00_L, 4), ARC(FILE_EVENT_RL00_L, 5), ITEM_DIRTY_ENVELOPE },
    { ARC(FILE_EVENT_RL01, 0), ARC(FILE_EVENT_RL01, 1), ITEM_KEY_WITH_DOLL },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0408 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0404 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0502 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0514 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0520 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0611 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0614 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_SOMETIMEAGO },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0713 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0720 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0717 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0718 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0723 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0725 },
    { ARC(FILE_EVENT_RL00_CMN, 20), ARC(FILE_EVENT_RL00_CMN, 21), ITEM_FIRST_LETTER },
    { ARC(FILE_EVENT_RL00_CMN, 22), ARC(FILE_EVENT_RL00_CMN, 23), ITEM_SCRAP_OF_BOOK },
    { ARC(FILE_EVENT_RL00_CMN, 9), ARC(FILE_EVENT_RL00_CMN, 10), ITEM_SUPERINTENDANTS_MEMO },
    { ARC(FILE_EVENT_RL00_CMN, 11), ARC(FILE_EVENT_RL00_CMN, 12), ITEM_SCRAP_OF_RED_DIARY },
    { ARC(FILE_EVENT_RL00_CMN, 13), ARC(FILE_EVENT_RL00_CMN, 14), ITEM_SCRAP_OF_RED_DIARY_2 },
    { ARC(FILE_EVENT_RL00_CMN, 15), ARC(FILE_EVENT_RL00_CMN, 16), ITEM_MIKES_LOVELETTER },
    { ARC(FILE_EVENT_RL03_L, 0), ARC(FILE_EVENT_RL03_L, 1), ITEM_JOSEPHS_LETTER },
    { ARC(FILE_EVENT_SB, 0), ARC(FILE_EVENT_SB, 1), ITEM_HANDLE },
    { ARC(FILE_EVENT_SB, 2), ARC(FILE_EVENT_SB, 3), ITEM_COIN_OF_LYNCHSTREETLINE },
    { ARC(FILE_EVENT_SB, 4), ARC(FILE_EVENT_SB, 5), ITEM_CYNTHIAS_PASS },
    { ARC(FILE_EVENT_FR_L, 11), ARC(FILE_EVENT_FR_L, 2), ITEM_CHAIN }, { ARC(FILE_EIL_ARMS, 10), ARC(FILE_EIL_ARMS, 5), ITEM_HORSEWHIP },
    { ARC(FILE_WP_MODEL, 62), ARC(FILE_WP_MODEL, 103), ITEM_PICK_OF_DESPAIR },
    { ARC(FILE_EVENT_FR_L, 5), ARC(FILE_EVENT_FR_L, 0), ITEM_DOLLS_HEAD }, { ARC(FILE_EVENT_FR_L, 6), ARC(FILE_EVENT_FR_L, 0), ITEM_DOLLS_RIGHT_ARM },
    { ARC(FILE_EVENT_FR_L, 7), ARC(FILE_EVENT_FR_L, 0), ITEM_DOLLS_LEFT_ARM },
    { ARC(FILE_EVENT_FR_L, 8), ARC(FILE_EVENT_FR_L, 0), ITEM_DOLLS_RIGHT_LEG },
    { ARC(FILE_EVENT_FR_L, 9), ARC(FILE_EVENT_FR_L, 0), ITEM_DOLLS_LEFT_LEG },
    { ARC(FILE_EVENT_FR, 2), ARC(FILE_EVENT_FR, 0), ITEM_SHOVEL_WITH_BLOOD_CHARACTER },
    { ARC(FILE_EVENT_FR_L, 10), ARC(FILE_EVENT_FR_L, 1), ITEM_ARMORIAL_MEDAL },
    { ARC(FILE_EVENT_FR, 3), ARC(FILE_EVENT_FR, 1), ITEM_SCRAP_OF_BIBLE },
    { ARC(FILE_EVENT_FR_L, 12), ARC(FILE_EVENT_FR_L, 3), ITEM_HOLY_MOTHER_21_SACRAMENTS },
    { ARC(FILE_EVENT_FR, 4), ARC(FILE_EVENT_FR, 5), ITEM_TRAILER_KEY }, { ARC(FILE_WP_MODEL, 74), ARC(FILE_WP_MODEL, 109), ITEM_CLUB },
    { ARC(FILE_EVENT_FR_L, 13), ARC(FILE_EVENT_FR_L, 4), ITEM_BURNED_OUT_MEMO },
    { ARC(FILE_EVENT_IE, 0), ARC(FILE_EVENT_IE, 1), ITEM_OLD_DOLL }, { ARC(FILE_EVENT_IE, 2), ARC(FILE_EVENT_IE, 3), ITEM_CASSETTE_TAPE },
    { ARC(FILE_EVENT_IE, 4), ARC(FILE_EVENT_IE, 5), ITEM_MASTER_KEY_TO_APART },
    { ARC(FILE_EVENT_IE, 6), ARC(FILE_EVENT_IE, 7), ITEM_KEY_OF_SUPERINTENDANT },
    { ARC(FILE_EVENT_IE, 8), ARC(FILE_EVENT_IE, 9), ITEM_KEY_ROCKER106 },
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_1 }, { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_2 },
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_3 },
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_4 }, { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_5 },
    { ARC(FILE_EVENT_IE, 10), ARC(FILE_EVENT_IE, 11), ITEM_RED_PAPER_6 },
    { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13), ITEM_TORN_RED_PAPER_1 },
    { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13), ITEM_TORN_RED_PAPER_2 },
    { ARC(FILE_EVENT_IE, 12), ARC(FILE_EVENT_IE, 13), ITEM_TORN_RED_PAPER_MISS },
    { ARC(FILE_EVENT_IE, 14), ARC(FILE_EVENT_IE, 15), ITEM_SUPERINTENDANTS_DIARY },
    { ARC(FILE_EVENT_IE, 16), ARC(FILE_EVENT_IE, 17), ITEM_DIARY_OF_NEIGHBOUR },
    { ARC(FILE_EVENT_IE, 16), ARC(FILE_EVENT_IE, 17), ITEM_JOSEPHS_REPORT },
    { ARC(FILE_WP_MODEL, 66), ARC(FILE_WP_MODEL, 105), ITEM_REVOLVER },
    { ARC(FILE_ITEM_MODEL, 16), ARC(FILE_ITEM_MODEL, 17), ITEM_NAVEL_STRING }, { ARC(FILE_EVENT_CM, 0), ARC(FILE_EVENT_CM, 1), ITEM_PICK_OF_HOPE },
    { ARC(FILE_EVENT_CM, 2), ARC(FILE_EVENT_CM, 3), ITEM_RED_BOOK },
    { ARC(FILE_EVENT_CM, 4), ARC(FILE_EVENT_CM, 5), ITEM_PICTURE_BOOK }, { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0802 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0803 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0804 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0805 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0728 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0729 },
    { ARC(FILE_ITEM_MODEL, 26), ARC(FILE_ITEM_MODEL, 27), ITEM_RED_DIARY_0807 }, { ARC(FILE_EVENT_CM, 6), ARC(FILE_EVENT_CM, 7), ITEM_UNIFORM },
    { ARC(FILE_EVENT_HS, 0), ARC(FILE_EVENT_HS, 1), ITEM_KEY_OF_SICKROOM },
    { ARC(FILE_ITEM_MODEL, 30), ARC(FILE_ITEM_MODEL, 31), ITEM_NURSE_MEMO }, { ARC(FILE_EVENT_HS, 2), ARC(FILE_EVENT_HS, 3), ITEM_HANDBAG },
    { ARC(FILE_WP_MODEL, 0), ARC(FILE_WP_MODEL, 84), ITEM_RUSTY_HATCHET },
    { ARC(FILE_EVENT_BD_L, 0), ARC(FILE_EVENT_BD_L, 1), ITEM_BILLIARD_BALL }, { ARC(FILE_EVENT_BD_L, 2), ARC(FILE_EVENT_BD_L, 3), ITEM_STUFFED_CAT },
    { ARC(FILE_EVENT_BD_L, 4), ARC(FILE_EVENT_BD_L, 5), ITEM_VOLLEYBALL },
    { ARC(FILE_EVENT_BD_L, 6), ARC(FILE_EVENT_BD_L, 7), ITEM_SMALL_CANDLE_PACKED },
    { ARC(FILE_EVENT_BD_L, 8), ARC(FILE_EVENT_BD_L, 9), ITEM_SMALL_CANDLE },
    { ARC(FILE_EVENT_BD, 0), ARC(FILE_EVENT_BD, 1), ITEM_ALBERT_SPORTS_KEY }, { ARC(FILE_EVENT_BD_L, 10), ARC(FILE_EVENT_BD_L, 11), ITEM_MEMOIRS },
    { ARC(FILE_ITEM_MODEL, 30), ARC(FILE_ITEM_MODEL, 31), ITEM_BARTENDERS_MEMO },
    { ARC(FILE_ITEM_MODEL, 30), ARC(FILE_ITEM_MODEL, 31), ITEM_BARTENDERS_MEMO2 },
    { ARC(FILE_EVENT_BD, 2), ARC(FILE_EVENT_BD, 3), ITEM_ALBERT_SPORTS_KEY /* the second time: never found */ },
    { ARC(FILE_EIL_ARMS, 7), ARC(FILE_EIL_ARMS, 2), ITEM_SUBMACHINEGUN }, { ARC(FILE_EVENT_MZ, 2), ARC(FILE_EVENT_MZ, 3), ITEM_PASSWORD_MEMO },
    { ARC(FILE_EVENT_MZ, 0), ARC(FILE_EVENT_MZ, 1), ITEM_REPORT_1F },
    { ARC(FILE_EVENT_MZ, 0), ARC(FILE_EVENT_MZ, 1), ITEM_REPORT_2F }, { ARC(FILE_EVENT_MZ, 0), ARC(FILE_EVENT_MZ, 1), ITEM_PRISONERS_DIARY },
    { ARC(FILE_ITEM_MODEL, 32), ARC(FILE_ITEM_MODEL, 33), ITEM_SENTINELS_DIARY },
    { ARC(FILE_ITEM_MODEL, 32), ARC(FILE_ITEM_MODEL, 33), ITEM_EXPLORERS_MEMO },
    { ARC(FILE_EVENT_MZ, 4), ARC(FILE_EVENT_MZ, 5), ITEM_PRISONERS_SHIRT },
    { ARC(FILE_EVENT_MZ, 6), ARC(FILE_EVENT_MZ, 7), ITEM_BLACKJACK },
    { ARC(FILE_WP_MODEL, 2), ARC(FILE_WP_MODEL, 85), ITEM_METAL_BAT }, { ARC(FILE_WP_MODEL, 8), ARC(FILE_WP_MODEL, 88), ITEM_CHAIN_SAW },
    { ARC(FILE_EVENT_MZ, 8), ARC(FILE_EVENT_MZ, 9), ITEM_UNDERGROUND_KEY },
    { ARC(FILE_EVENT_MZ, 10), ARC(FILE_EVENT_MZ, 11), ITEM_MZ_UPPER_KEY },
    { ARC(FILE_EVENT_ST, 0), ARC(FILE_EVENT_ST, 1), ITEM_SUPERINTENDANTS_DIARY_COUT }
};

/* The default offers a holy candle, whatever the item is. An item that is not in the table must have an event of its own. */
static _ItemMsgCtrlDt item_param_msg_ctrldt_default = { MsgCommon_DummyQustionGet, ITEM_ID_DEFAULT };
static _ItemMsgCtrlDt item_param_msg_ctrldt[40] = {
    { MsgCommon_QustionGetBulletS, ITEM_SMALL_BULLET }, { MsgCommon_QustionGetBulletL, ITEM_LARGE_BULLET },
    { MsgCommon_QustionGetHealthDrink, ITEM_HEALTH_DRINK }, { MsgCommon_QustionGetFirstAid, ITEM_FIRST_AID_KIT },
    { MsgCommon_QustionGetAmple, ITEM_AMPLE }, { MsgCommon_QustionGetFinisher, ITEM_FINISHER }, { MsgCommon_QustionPipe, ITEM_IRON_PIPE },
    { MsgCommon_QustionGetCutter, ITEM_CUTTER_KNIFE }, { MsgCommon_QustionGetWine, ITEM_WINE_BOTTLE },
    { MsgCommon_QustionGetBrokenWine, ITEM_WINE_BOTTLE_BROKEN }, { MsgCommon_QustionGetStangun, ITEM_STUN_GUN },
    { MsgCommon_QustionGetSpray, ITEM_SPRAY }, { MsgCommon_QustionGetBat, ITEM_METAL_BAT }, { MsgCommon_QustionGetDriver, ITEM_DRIVER },
    { MsgCommon_QustionGetSpoon, ITEM_SPOON }, { MsgCommon_QustionGet3rdIron, ITEM_MID_MASHY }, { MsgCommon_QustionGet4shIron, ITEM_MASHY_IRON },
    { MsgCommon_QustionGet5thIron, ITEM_MASHY }, { MsgCommon_QustionGet6thIron, ITEM_SPADE_MASHY },
    { MsgCommon_QustionGet7thIron, ITEM_MASHY_NIBLICK }, { MsgCommon_QustionGet8thIron, ITEM_PITCHER },
    { MsgCommon_QustionGet9thIron, ITEM_NIBLICK }, { MsgCommon_QustionGetPitchingWedge, ITEM_PITCHING_WEDGE },
    { MsgCommon_QustionGetSandWedge, ITEM_SAND_WEDGE }, { MsgCommon_QustionGetPutter, ITEM_PUTTER },
    { MsgCommon_QustionGetDriver_Broken, ITEM_DRIVER_BROKEN }, { MsgCommon_QustionGetSpoon_Broken, ITEM_SPOON_BROKEN },
    { MsgCommon_QustionGet3rdIron_Broken, ITEM_MID_MASHY_BROKEN }, { MsgCommon_QustionGet4shIron_Broken, ITEM_MASHY_IRON_BROKEN },
    { MsgCommon_QustionGet5thIron_Broken, ITEM_MASHY_BROKEN }, { MsgCommon_QustionGet6thIron_Broken, ITEM_SPADE_MASHY_BROKEN },
    { MsgCommon_QustionGet7thIron_Broken, ITEM_MASHY_NIBLICK_BROKEN }, { MsgCommon_QustionGet8thIron_Broken, ITEM_PITCHER_BROKEN },
    { MsgCommon_QustionGet9thIron_Broken, ITEM_NIBLICK_BROKEN }, { MsgCommon_QustionGetPitchingWedge_Broken, ITEM_PITCHING_WEDGE_BROKEN },
    { MsgCommon_QustionGetSandWedge_Broken, ITEM_SAND_WEDGE_BROKEN }, { MsgCommon_QustionGetPutter_Broken, ITEM_PUTTER_BROKEN },
    { MsgCommon_QustionGetSilverBullet, ITEM_SILVER_BULLET }, { MsgCommon_QustionGetCandle, ITEM_HOLY_CANDLE },
    { MsgCommon_QustionGetMedallion, ITEM_SAINT_MEDALLION }
};

static _GetItemParamScaleDt item_param_scale_default = { 1.0f, 1.0f, 1.0f, ITEM_ID_DEFAULT, 0 };
static _GetItemParamScaleDt item_param_scale[17] = {
    { 2.0f, 2.0f, 2.0f, ITEM_SMALL_BULLET, 1 }, { 2.0f, 2.0f, 2.0f, ITEM_LARGE_BULLET, 1 },
    { 1.75f, 1.75f, 1.75f, ITEM_SILVER_BULLET, 1 }, { 0.5f, 0.5f, 0.5f, ITEM_CASSETTE_TAPE, 1 },
    { 1.75f, 1.75f, 1.75f, ITEM_HEALTH_DRINK, 1 }, { 1.5f, 1.5f, 1.5f, ITEM_AMPLE, 1 },
    { 0.85f, 0.85f, 0.85f, ITEM_FIRST_AID_KIT, 1 }, { 1.37f, 1.37f, 1.37f, ITEM_ID_WRONG, 1 },
    { 1.37f, 1.37f, 1.37f, ITEM_ID_WRONG, 1 }, { 1.37f, 1.37f, 1.37f, ITEM_ID_WRONG, 1 },
    { 1.37f, 1.37f, 1.37f, ITEM_ID_WRONG, 1 }, { 1.5f, 1.5f, 1.5f, ITEM_ALBERT_SPORTS_KEY, 1 },
    { 1.5f, 1.5f, 1.5f, ITEM_DIRTY_STONE1, 1 }, { 1.5f, 1.5f, 1.5f, ITEM_DIRTY_STONE2, 1 },
    { 1.5f, 1.5f, 1.5f, ITEM_DIRTY_STONE3, 1 }, { 1.5f, 1.5f, 1.5f, ITEM_DIRTY_STONE4, 1 },
    { 1.5f, 1.5f, 1.5f, ITEM_DIRTY_STONE5, 1 }
};

/* The event flags of the memos, 101 to 152. All memos are in the table; the default is the first one's flag. */
static _ItemMemoFlagDt item_param_memo_flag_default = { 101, ITEM_ID_DEFAULT };
static _ItemMemoFlagDt item_param_memo_flag[52] = {
    { 101, ITEM_FIRST_LETTER }, { 102, ITEM_SCRAP_OF_BOOK }, { 103, ITEM_RED_DIARY_0408 }, { 104, ITEM_RED_DIARY_0404 },
    { 105, ITEM_SCRAP_OF_BIBLE }, { 106, ITEM_DIARY_OF_NEIGHBOUR }, { 107, ITEM_SUPERINTENDANTS_MEMO }, { 108, ITEM_SUPERINTENDANTS_DIARY },
    { 109, ITEM_RED_DIARY_0502 }, { 110, ITEM_RED_DIARY_0514 }, { 111, ITEM_RED_DIARY_0520 }, { 112, ITEM_SCRAP_OF_RED_DIARY },
    { 113, ITEM_SCRAP_OF_RED_DIARY_2 }, { 114, ITEM_MIKES_LOVELETTER }, { 115, ITEM_RED_DIARY_0713 }, { 116, ITEM_RED_DIARY_0720 },
    { 134, ITEM_RED_DIARY_0717 }, { 135, ITEM_RED_DIARY_0718 }, { 137, ITEM_RED_DIARY_0723 }, { 138, ITEM_RED_DIARY_0802 },
    { 145, ITEM_RED_DIARY_0803 }, { 146, ITEM_RED_DIARY_0804 }, { 147, ITEM_RED_DIARY_0805 }, { 149, ITEM_RED_DIARY_0728 },
    { 150, ITEM_RED_DIARY_0729 }, { 151, ITEM_RED_DIARY_0807 }, { 136, ITEM_SUPERINTENDANTS_DIARY_COUT }, { 117, ITEM_HOLY_MOTHER_21_SACRAMENTS },
    { 118, ITEM_RED_BOOK }, { 119, ITEM_PICTURE_BOOK }, { 120, ITEM_RED_DIARY_0611 }, { 121, ITEM_RED_DIARY_0614 },
    { 122, ITEM_RED_DIARY_SOMETIMEAGO }, { 123, ITEM_JOSEPHS_LETTER }, { 148, ITEM_JOSEPHS_REPORT }, { 124, ITEM_NURSE_MEMO },
    { 125, ITEM_BLOODY_SHIRT }, { 126, ITEM_BARTENDERS_MEMO }, { 127, ITEM_BARTENDERS_MEMO2 }, { 128, ITEM_MEMOIRS }, { 130, ITEM_REPORT_1F },
    { 131, ITEM_REPORT_2F }, { 132, ITEM_PASSWORD_MEMO }, { 129, ITEM_PRISONERS_DIARY }, { 133, ITEM_CHILD_LETTER }, { 139, ITEM_RED_DIARY_0725 },
    { 140, ITEM_JASPERS_MEMO }, { 141, ITEM_BURNED_OUT_MEMO }, { 142, ITEM_EXPLORERS_MEMO }, { 143, ITEM_SENTINELS_DIARY },
    { 144, ITEM_PLATE_ABOUT_WATERWHEEL }, { 152, ITEM_DOLLS_TEXT }
};

static __inline _ItemParamHitDt *GameItemParamHitDt(void) { return &item_param_hit_default; }   /* the same for all items */

static __inline _GetItemParamFileDt *GameGetItemParamFileDt(int id)
{
    int i;

    for (i = 0; i < sizeof(item_param_fileid) / sizeof(item_param_fileid[0]); i++) {
        if (item_param_fileid[i].id == id) return &item_param_fileid[i];
    }
    return &item_param_fileid_default;
}

static __inline _ItemMsgCtrlDt *GameItemMsgCtrlDt(int id)
{
    int i;

    for (i = 0; i < sizeof(item_param_msg_ctrldt) / sizeof(item_param_msg_ctrldt[0]); i++) {
        if (item_param_msg_ctrldt[i].id == id) return &item_param_msg_ctrldt[i];
    }
    return &item_param_msg_ctrldt_default;
}

static __inline _ItemMemoFlagDt *GameItemParamMemoFlag(int id)
{
    int i;

    for (i = 0; i < sizeof(item_param_memo_flag) / sizeof(item_param_memo_flag[0]); i++) {
        if (item_param_memo_flag[i].id == id) return &item_param_memo_flag[i];
    }
    return &item_param_memo_flag_default;
}

/* The size of an item, in the world in which Henry is now. */
// XBOX 0x000f71e0 PC 0x004f4630
static _GetItemParamScaleDt *GameGetItemParamScaleDt(int id)
{
    int i;

    for (i = 0; i < sizeof(item_param_scale) / sizeof(item_param_scale[0]); i++) {
        if (item_param_scale[i].id != id) continue;
        if (item_param_scale[i].world == GameStageIsAnotherWorld(gamew.stage)) return &item_param_scale[i];
    }
    return &item_param_scale_default;
}

/* ---------------------------------------------------------------- what the others ask for */

// XBOX 0x000f7230 PC 0x004f4680
float GameGetItemParamClR(int id) { return GameItemParamHitDt()->cl_r; }
// XBOX 0x000f7240 PC 0x004f4690
float GameGetItemParamClH(int id) { return GameItemParamHitDt()->cl_h; }
// XBOX 0x000f7250 PC 0x004f46a0
float GameGetItemParamCbW(int id) { return GameItemParamHitDt()->cb_w; }
// XBOX 0x000f7260 PC 0x004f46b0
float GameGetItemParamCbH(int id) { return GameItemParamHitDt()->cb_h; }
// XBOX 0x000f7270 PC 0x004f46c0
float GameGetItemParamCbD(int id) { return GameItemParamHitDt()->cb_d; }
// XBOX 0x000f7280 PC 0x004f46d0
float GameGetItemParamSpR(int id) { return GameItemParamHitDt()->sp_r; }

// XBOX 0x000f7290 PC 0x004f46e0
float GameGetItemParamSx(int id) { return GameGetItemParamScaleDt(id)->sx; }
// XBOX 0x000f72a0 PC 0x004f46f0
float GameGetItemParamSy(int id) { return GameGetItemParamScaleDt(id)->sy; }
// XBOX 0x000f72b0 PC 0x004f4700
float GameGetItemParamSz(int id) { return GameGetItemParamScaleDt(id)->sz; }

// XBOX 0x000f72c0 PC 0x004f4710
unsigned int GameGetItemParamModelId(int id) { return GameGetItemParamFileDt(id)->model_id; }
// XBOX 0x000f7300 PC 0x004f4750
unsigned int GameGetItemParamTexId(int id) { return GameGetItemParamFileDt(id)->tex_id; }

// XBOX 0x000f7340 PC 0x004f4790
unsigned int *GameGetItemMsgCtrlDt(int id) { return GameItemMsgCtrlDt(id)->cmd; }
// XBOX 0x000f7380 PC 0x004f47d0
short GameGetItemParamMemoFlag(int id) { return GameItemParamMemoFlag(id)->flag; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
