/* sh4/game/event/msg_ev_common.c: the message programs (see message_ctrl_dt.c) that several stages use: locked doors, ladders, "take it?" for
   many items. At the end the texts of the flats in the apartments world (home). "Qustion", "holl", "speeker" are the developers'. The words
   themselves are in the message packs: a number here is a place in a pack. */
#define NO_PC_FLOATS                            /* XBOX: no copy of the three numbers of sh4.h stands before this file's variables in the Xbox program */
#include "game_event.h"
#include "player_battle.h"

unsigned int MsgCommon_QustionEnterHole[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, 16, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_ItemFull[] = MSG_TEXT(MES_PACK_COMMON, 17);
unsigned int MsgCommon_LockedKey[] = MSG_TEXT(MES_PACK_COMMON, 18);
unsigned int MsgCommon_OpenKey[] = MSG_TEXT(MES_PACK_COMMON, 19);
unsigned int MsgCommon_BrokenKey[] = MSG_TEXT(MES_PACK_COMMON, 20);
unsigned int MsgCommon_HardClose[] = MSG_TEXT(MES_PACK_COMMON, 21);
unsigned int MsgCommon_BacksideLock[] = MSG_TEXT(MES_PACK_COMMON, 22);
unsigned int MsgCommon_NotWorrisome[] = MSG_TEXT(MES_PACK_COMMON, 23);
unsigned int MsgCommon_DontCare[] = MSG_TEXT(MES_PACK_COMMON, 24);
unsigned int MsgCommon_CantUse[] = MSG_TEXT(MES_PACK_COMMON, 25);
unsigned int MsgCommon_EileenCantPlaced[] = MSG_TEXT(MES_PACK_COMMON, 26);
unsigned int MsgCommon_LadderUp[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, 27, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel2,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_LadderDown[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, 28, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel2,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_LadderUpDown[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, 29, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel3,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_ANSWER_2, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_DummyQustionGet[] = MSG_GET_ITEM(MES_PACK_COMMON, 6, 7, ITEM_HOLY_CANDLE);
unsigned int MsgCommon_QustionGetSilverBullet[] = MSG_GET_ITEM(MES_PACK_ITEM, 12, 13, ITEM_SILVER_BULLET);
unsigned int MsgCommon_QustionGetCandle[] = MSG_GET_ITEM(MES_PACK_ITEM, 20, 21, ITEM_HOLY_CANDLE);
unsigned int MsgCommon_QustionGetMedallion[] = MSG_GET_ITEM(MES_PACK_ITEM, 29, 30, ITEM_SAINT_MEDALLION);
unsigned int MsgCommon_QustionGetBulletS[] = MSG_GET_ITEM(MES_PACK_ITEM, 4, 5, ITEM_SMALL_BULLET);
unsigned int MsgCommon_QustionGetBulletL[] = MSG_GET_ITEM(MES_PACK_ITEM, 8, 9, ITEM_LARGE_BULLET);
unsigned int MsgCommon_QustionGetRedChrism[] = MSG_GET_ITEM(MES_PACK_ITEM, 16, 17, ITEM_RED_CHRISM);
unsigned int MsgCommon_QustionGetLoadsPrayer[] = MSG_GET_ITEM(MES_PACK_ITEM, 25, 26, ITEM_LOADS_PRAYER);
unsigned int MsgCommon_QustionGetHealthDrink[] = MSG_GET_ITEM(MES_PACK_ITEM, 33, 34, ITEM_HEALTH_DRINK);
unsigned int MsgCommon_QustionGetFirstAid[] = MSG_GET_ITEM(MES_PACK_ITEM, 37, 38, ITEM_FIRST_AID_KIT);
unsigned int MsgCommon_QustionGetAmple[] = MSG_GET_ITEM(MES_PACK_ITEM, 396, 397, ITEM_AMPLE);
unsigned int MsgCommon_QustionGetCutter[] = MSG_GET_ITEM(MES_PACK_ITEM, 51, 52, ITEM_CUTTER_KNIFE);
unsigned int MsgCommon_QustionGetBat[] = MSG_GET_ITEM(MES_PACK_ITEM, 55, 56, ITEM_METAL_BAT);
unsigned int MsgCommon_QustionGetDriver[] = MSG_GET_ITEM(MES_PACK_ITEM, 59, 60, ITEM_DRIVER);
unsigned int MsgCommon_QustionGetSpoon[] = MSG_GET_ITEM(MES_PACK_ITEM, 67, 68, ITEM_SPOON);
unsigned int MsgCommon_QustionGet3rdIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 74, 75, ITEM_MID_MASHY);
unsigned int MsgCommon_QustionGet4shIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 81, 82, ITEM_MASHY_IRON);
unsigned int MsgCommon_QustionGet5thIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 88, 89, ITEM_MASHY);
unsigned int MsgCommon_QustionGet6thIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 95, 96, ITEM_SPADE_MASHY);
unsigned int MsgCommon_QustionGet7thIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 102, 103, ITEM_MASHY_NIBLICK);
unsigned int MsgCommon_QustionGet8thIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 109, 110, ITEM_PITCHER);
unsigned int MsgCommon_QustionGet9thIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 116, 117, ITEM_NIBLICK);
unsigned int MsgCommon_QustionGetPitchingWedge[] = MSG_GET_ITEM(MES_PACK_ITEM, 123, 124, ITEM_PITCHING_WEDGE);
unsigned int MsgCommon_QustionGetSandWedge[] = MSG_GET_ITEM(MES_PACK_ITEM, 130, 131, ITEM_SAND_WEDGE);
unsigned int MsgCommon_QustionGetPutter[] = MSG_GET_ITEM(MES_PACK_ITEM, 137, 138, ITEM_PUTTER);
unsigned int MsgCommon_QustionGetDriver_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 63, 64, ITEM_DRIVER_BROKEN);
unsigned int MsgCommon_QustionGetSpoon_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 70, 71, ITEM_SPOON_BROKEN);
unsigned int MsgCommon_QustionGet3rdIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 77, 78, ITEM_MID_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet4shIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 84, 85, ITEM_MASHY_IRON_BROKEN);
unsigned int MsgCommon_QustionGet5thIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 91, 92, ITEM_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet6thIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 98, 99, ITEM_SPADE_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet7thIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 105, 106, ITEM_MASHY_NIBLICK_BROKEN);
unsigned int MsgCommon_QustionGet8thIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 112, 113, ITEM_PITCHER_BROKEN);
unsigned int MsgCommon_QustionGet9thIron_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 119, 120, ITEM_NIBLICK_BROKEN);
unsigned int MsgCommon_QustionGetPitchingWedge_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 126, 127, ITEM_PITCHING_WEDGE_BROKEN);
unsigned int MsgCommon_QustionGetSandWedge_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 133, 134, ITEM_SAND_WEDGE_BROKEN);
unsigned int MsgCommon_QustionGetPutter_Broken[] = MSG_GET_ITEM(MES_PACK_ITEM, 140, 141, ITEM_PUTTER_BROKEN);
unsigned int MsgCommon_QustionGetWine[] = MSG_GET_ITEM(MES_PACK_ITEM, 144, 145, ITEM_WINE_BOTTLE);
unsigned int MsgCommon_QustionGetBrokenWine[] = MSG_GET_ITEM(MES_PACK_ITEM, 149, 150, ITEM_WINE_BOTTLE_BROKEN);
unsigned int MsgCommon_QustionGetStangun[] = MSG_GET_ITEM(MES_PACK_ITEM, 165, 166, ITEM_STUN_GUN);
unsigned int MsgCommon_QustionGetSpray[] = MSG_GET_ITEM(MES_PACK_ITEM, 169, 170, ITEM_SPRAY);
unsigned int MsgCommon_QustionPipe[] = MSG_GET_ITEM(MES_PACK_ITEM, 47, 48, ITEM_IRON_PIPE);

/* the player pulls a sword of obedience out of a ghost: the ghost is free again */
// XBOX 0x000d50d0 PC 0x004d1dd0
static void MsgCommon_QustionGetFinisherEnforce_func(void)
{
    _EnforceItemWork *enforce;
    int id;
    enforce = EventObjEnforceitem(mcd_obj);
    id = GameGetItemEnforceVal(enforce, 0);
    PlayerSwordRemoveByID(id);
}
unsigned int MsgCommon_QustionGetFinisherEnforce[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SELECT, 259, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound,
    MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)MsgCommon_QustionGetFinisherEnforce_func, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 258, MCD_FUNC_GET_ITEM, ITEM_FINISHER, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_QustionGetFinisher[] = MSG_GET_ITEM(MES_PACK_ITEM, 257, 258, ITEM_FINISHER);
unsigned int MsgCommon_QuestionMetalBat[] = MSG_GET_ITEM(MES_PACK_ITEM, 55, 56, ITEM_METAL_BAT);
unsigned int MsgCommon_QuestionChainsaw[] = MSG_GET_ITEM(MES_PACK_ITEM, 173, 174, ITEM_CHAIN_SAW);
unsigned int MsgCommon_QuestionBrownJack[] = MSG_GET_ITEM(MES_PACK_ITEM, 381, 382, ITEM_BLACKJACK);
unsigned int MsgCommon_QuestionChain[] = MSG_GET_ITEM(MES_PACK_ITEM, 391, 392, ITEM_CHAIN);
unsigned int MsgCommon_QuestionRevolver[] = MSG_GET_ITEM(MES_PACK_ITEM, 43, 44, ITEM_REVOLVER);
unsigned int MsgCommon_QuestionSubMachineGun[] = MSG_GET_ITEM(MES_PACK_ITEM, 376, 377, ITEM_SUBMACHINEGUN);
unsigned int MsgCommon_QuestionHorseWhip[] = MSG_GET_ITEM(MES_PACK_ITEM, 386, 387, ITEM_HORSEWHIP);
unsigned int MsgCommon_QuestionDirtyStone1[] = MSG_GET_ITEM(MES_PACK_ITEM, 367, 368, ITEM_DIRTY_STONE1);
unsigned int MsgCommon_QuestionDirtyStone2[] = MSG_GET_ITEM(MES_PACK_ITEM, 367, 368, ITEM_DIRTY_STONE2);
unsigned int MsgCommon_QuestionDirtyStone3[] = MSG_GET_ITEM(MES_PACK_ITEM, 367, 368, ITEM_DIRTY_STONE3);
unsigned int MsgCommon_QuestionDirtyStone4[] = MSG_GET_ITEM(MES_PACK_ITEM, 367, 368, ITEM_DIRTY_STONE4);
unsigned int MsgCommon_QuestionDirtyStone5[] = MSG_GET_ITEM(MES_PACK_ITEM, 367, 368, ITEM_DIRTY_STONE5);

/* the home stage: rooms ie03 to ie22 */
unsigned int MsgHome0_ie22_porno[] = MSG_TEXT(MES_PACK_HOME, 186);
unsigned int MsgHome0_ie22_floor[] = MSG_TEXT(MES_PACK_HOME, 187);
unsigned int MsgHome0_ie22_desk[] = MSG_TEXT(MES_PACK_HOME, 188);
unsigned int MsgHome0_ie22_report[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 209, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 210, 0x20, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 211, MCD_FUNC_GET_ITEM, ITEM_JOSEPHS_REPORT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_ie03_doorplate[] = MSG_TEXT(MES_PACK_COMMON, 188);
unsigned int MsgHome0_ie03_end_of_the_holl[] = MSG_TEXT(MES_PACK_HOME, 189);
unsigned int MsgHome0_ie11_end_of_the_holl[] = MSG_TEXT(MES_PACK_HOME, 190);
unsigned int MsgHome0_ie07_uniform[] = MSG_TEXT(MES_PACK_HOME, 191);
unsigned int MsgHome0_ie08_speeker[] = MSG_TEXT(MES_PACK_HOME, 192);
unsigned int MsgHome0_ie08_turntable[] = MSG_TEXT(MES_PACK_HOME, 193);
unsigned int MsgHome0_ie08_rack[] = MSG_TEXT(MES_PACK_HOME, 194);
unsigned int MsgHome0_ie04_light[] = MSG_TEXT(MES_PACK_HOME, 195);
unsigned int MsgHome0_ie05_lamp[] = MSG_TEXT(MES_PACK_HOME, 196);
unsigned int MsgHome0_ie06_bookrack[] = MSG_TEXT(MES_PACK_HOME, 197);
unsigned int MsgHome0_ie06_gun_1st[] = MSG_TEXT(MES_PACK_HOME, 184);
unsigned int MsgHome0_ie06_gun[] = MSG_TEXT(MES_PACK_HOME, 185);
unsigned int MsgHome0_ie06_target[] = MSG_TEXT(MES_PACK_HOME, 198);
unsigned int MsgHome0_ie18_console[] = MSG_TEXT(MES_PACK_HOME, 199);
unsigned int MsgHome0_ie18_tv[] = MSG_TEXT(MES_PACK_HOME, 200);
unsigned int MsgHome0_ie18_bookrack[] = MSG_TEXT(MES_PACK_HOME, 201);
unsigned int MsgHome0_ie18_barbell[] = MSG_TEXT(MES_PACK_HOME, 202);
unsigned int MsgHome0_ie16_toys[] = MSG_TEXT(MES_PACK_HOME, 203);
unsigned int MsgHome0_ie16_bed[] = MSG_TEXT(MES_PACK_HOME, 204);
unsigned int MsgHome0_ie16_wall[] = MSG_TEXT(MES_PACK_HOME, 205);
unsigned int MsgHome0_ie19_kitchen[] = MSG_TEXT(MES_PACK_HOME, 206);
unsigned int MsgHome0_ie19_bottle[] = MSG_TEXT(MES_PACK_HOME, 207);
unsigned int MsgHome0_ie19_bottle_on_the_floor[] = MSG_TEXT(MES_PACK_HOME, 208);
unsigned int MsgHome0_ie19_bottle_in_the_box[] = MSG_TEXT(MES_PACK_HOME, 209);
unsigned int MsgHome0_ie15_plate[] = MSG_TEXT(MES_PACK_HOME, 227);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
