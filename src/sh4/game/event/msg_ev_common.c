/* sh4/game/event/msg_ev_common.c: the message programs (see message_ctrl_dt.c) that several stages use: locked doors, ladders, "take it?" for
   many items. At the end the texts of the flats in the apartments world (home). "Qustion", "holl", "speeker" are the developers'. The words
   themselves are in the message packs: a number here is a place in a pack. */
#include "game_event.h"
#include "player_battle.h"

unsigned int MsgCommon_QustionEnterHole[] = {
    MCD_FUNC_PACK, 0, MCD_MSG_SELECT, 16, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_ItemFull[] = MSG_TEXT(0, 17);
unsigned int MsgCommon_LockedKey[] = MSG_TEXT(0, 18);
unsigned int MsgCommon_OpenKey[] = MSG_TEXT(0, 19);
unsigned int MsgCommon_BrokenKey[] = MSG_TEXT(0, 20);
unsigned int MsgCommon_HardClose[] = MSG_TEXT(0, 21);
unsigned int MsgCommon_BacksideLock[] = MSG_TEXT(0, 22);
unsigned int MsgCommon_NotWorrisome[] = MSG_TEXT(0, 23);
unsigned int MsgCommon_DontCare[] = MSG_TEXT(0, 24);
unsigned int MsgCommon_CantUse[] = MSG_TEXT(0, 25);
unsigned int MsgCommon_EileenCantPlaced[] = MSG_TEXT(0, 26);
unsigned int MsgCommon_LadderUp[] = {
    MCD_FUNC_PACK, 0, MCD_MSG_SELECT, 27, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel2,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_LadderDown[] = {
    MCD_FUNC_PACK, 0, MCD_MSG_SELECT, 28, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel2,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_LadderUpDown[] = {
    MCD_FUNC_PACK, 0, MCD_MSG_SELECT, 29, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetLadderSound_sel3,
    MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_ANSWER_2, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_DummyQustionGet[] = MSG_GET_ITEM(0, 6, 7, ITEM_HOLY_CANDLE);
unsigned int MsgCommon_QustionGetSilverBullet[] = MSG_GET_ITEM(1, 12, 13, ITEM_SILVER_BULLET);
unsigned int MsgCommon_QustionGetCandle[] = MSG_GET_ITEM(1, 20, 21, ITEM_HOLY_CANDLE);
unsigned int MsgCommon_QustionGetMedallion[] = MSG_GET_ITEM(1, 29, 30, ITEM_SAINT_MEDALLION);
unsigned int MsgCommon_QustionGetBulletS[] = MSG_GET_ITEM(1, 4, 5, ITEM_SMALL_BULLET);
unsigned int MsgCommon_QustionGetBulletL[] = MSG_GET_ITEM(1, 8, 9, ITEM_LARGE_BULLET);
unsigned int MsgCommon_QustionGetRedChrism[] = MSG_GET_ITEM(1, 16, 17, ITEM_RED_CHRISM);
unsigned int MsgCommon_QustionGetLoadsPrayer[] = MSG_GET_ITEM(1, 25, 26, ITEM_LOADS_PRAYER);
unsigned int MsgCommon_QustionGetHealthDrink[] = MSG_GET_ITEM(1, 33, 34, ITEM_HEALTH_DRINK);
unsigned int MsgCommon_QustionGetFirstAid[] = MSG_GET_ITEM(1, 37, 38, ITEM_FIRST_AID_KIT);
unsigned int MsgCommon_QustionGetAmple[] = MSG_GET_ITEM(1, 388, 389, ITEM_AMPLE);
unsigned int MsgCommon_QustionGetCutter[] = MSG_GET_ITEM(1, 51, 52, ITEM_CUTTER_KNIFE);
unsigned int MsgCommon_QustionGetBat[] = MSG_GET_ITEM(1, 55, 56, ITEM_METAL_BAT);
unsigned int MsgCommon_QustionGetDriver[] = MSG_GET_ITEM(1, 59, 60, ITEM_DRIVER);
unsigned int MsgCommon_QustionGetSpoon[] = MSG_GET_ITEM(1, 67, 68, ITEM_SPOON);
unsigned int MsgCommon_QustionGet3rdIron[] = MSG_GET_ITEM(1, 74, 75, ITEM_MID_MASHY);
unsigned int MsgCommon_QustionGet4shIron[] = MSG_GET_ITEM(1, 81, 82, ITEM_MASHY_IRON);
unsigned int MsgCommon_QustionGet5thIron[] = MSG_GET_ITEM(1, 88, 89, ITEM_MASHY);
unsigned int MsgCommon_QustionGet6thIron[] = MSG_GET_ITEM(1, 95, 96, ITEM_SPADE_MASHY);
unsigned int MsgCommon_QustionGet7thIron[] = MSG_GET_ITEM(1, 102, 103, ITEM_MASHY_NIBLICK);
unsigned int MsgCommon_QustionGet8thIron[] = MSG_GET_ITEM(1, 109, 110, ITEM_PITCHER);
unsigned int MsgCommon_QustionGet9thIron[] = MSG_GET_ITEM(1, 116, 117, ITEM_NIBLICK);
unsigned int MsgCommon_QustionGetPitchingWedge[] = MSG_GET_ITEM(1, 123, 124, ITEM_PITCHING_WEDGE);
unsigned int MsgCommon_QustionGetSandWedge[] = MSG_GET_ITEM(1, 130, 131, ITEM_SAND_WEDGE);
unsigned int MsgCommon_QustionGetPutter[] = MSG_GET_ITEM(1, 137, 138, ITEM_PUTTER);
unsigned int MsgCommon_QustionGetDriver_Broken[] = MSG_GET_ITEM(1, 63, 64, ITEM_DRIVER_BROKEN);
unsigned int MsgCommon_QustionGetSpoon_Broken[] = MSG_GET_ITEM(1, 70, 71, ITEM_SPOON_BROKEN);
unsigned int MsgCommon_QustionGet3rdIron_Broken[] = MSG_GET_ITEM(1, 77, 78, ITEM_MID_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet4shIron_Broken[] = MSG_GET_ITEM(1, 84, 85, ITEM_MASHY_IRON_BROKEN);
unsigned int MsgCommon_QustionGet5thIron_Broken[] = MSG_GET_ITEM(1, 91, 92, ITEM_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet6thIron_Broken[] = MSG_GET_ITEM(1, 98, 99, ITEM_SPADE_MASHY_BROKEN);
unsigned int MsgCommon_QustionGet7thIron_Broken[] = MSG_GET_ITEM(1, 105, 106, ITEM_MASHY_NIBLICK_BROKEN);
unsigned int MsgCommon_QustionGet8thIron_Broken[] = MSG_GET_ITEM(1, 112, 113, ITEM_PITCHER_BROKEN);
unsigned int MsgCommon_QustionGet9thIron_Broken[] = MSG_GET_ITEM(1, 119, 120, ITEM_NIBLICK_BROKEN);
unsigned int MsgCommon_QustionGetPitchingWedge_Broken[] = MSG_GET_ITEM(1, 126, 127, ITEM_PITCHING_WEDGE_BROKEN);
unsigned int MsgCommon_QustionGetSandWedge_Broken[] = MSG_GET_ITEM(1, 133, 134, ITEM_SAND_WEDGE_BROKEN);
unsigned int MsgCommon_QustionGetPutter_Broken[] = MSG_GET_ITEM(1, 140, 141, ITEM_PUTTER_BROKEN);
unsigned int MsgCommon_QustionGetWine[] = MSG_GET_ITEM(1, 144, 145, ITEM_WINE_BOTTLE);
unsigned int MsgCommon_QustionGetBrokenWine[] = MSG_GET_ITEM(1, 149, 150, ITEM_WINE_BOTTLE_BROKEN);
unsigned int MsgCommon_QustionGetStangun[] = MSG_GET_ITEM(1, 165, 166, ITEM_STUN_GUN);
unsigned int MsgCommon_QustionGetSpray[] = MSG_GET_ITEM(1, 169, 170, ITEM_SPRAY);
unsigned int MsgCommon_QustionPipe[] = MSG_GET_ITEM(1, 47, 48, ITEM_IRON_PIPE);

/* the player pulls a sword of obedience out of a ghost: the ghost is free again */
// PC 0x004d1dd0
static void MsgCommon_QustionGetFinisherEnforce_func(void)
{
    _EnforceItemWork *enforce;
    int id;
    enforce = EventObjEnforceitem(mcd_obj);
    id = GameGetItemEnforceVal(enforce, 0);
    PlayerSwordRemoveByID(id);
}
unsigned int MsgCommon_QustionGetFinisherEnforce[] = {
    MCD_FUNC_PACK, 1, MCD_MSG_SELECT, 258, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound,
    MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)MsgCommon_QustionGetFinisherEnforce_func, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 257, MCD_FUNC_GET_ITEM, ITEM_FINISHER, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgCommon_QustionGetFinisher[] = MSG_GET_ITEM(1, 256, 257, ITEM_FINISHER);
unsigned int MsgCommon_QuestionMetalBat[] = MSG_GET_ITEM(1, 55, 56, ITEM_METAL_BAT);
unsigned int MsgCommon_QuestionChainsaw[] = MSG_GET_ITEM(1, 173, 174, ITEM_CHAIN_SAW);
unsigned int MsgCommon_QuestionBrownJack[] = MSG_GET_ITEM(1, 373, 374, ITEM_BLACKJACK);
unsigned int MsgCommon_QuestionChain[] = MSG_GET_ITEM(1, 383, 384, ITEM_CHAIN);
unsigned int MsgCommon_QuestionRevolver[] = MSG_GET_ITEM(1, 43, 44, ITEM_REVOLVER);
unsigned int MsgCommon_QuestionSubMachineGun[] = MSG_GET_ITEM(1, 368, 369, ITEM_SUBMACHINEGUN);
unsigned int MsgCommon_QuestionHorseWhip[] = MSG_GET_ITEM(1, 378, 379, ITEM_HORSEWHIP);
unsigned int MsgCommon_QuestionDirtyStone1[] = MSG_GET_ITEM(1, 359, 360, ITEM_DIRTY_STONE1);
unsigned int MsgCommon_QuestionDirtyStone2[] = MSG_GET_ITEM(1, 359, 360, ITEM_DIRTY_STONE2);
unsigned int MsgCommon_QuestionDirtyStone3[] = MSG_GET_ITEM(1, 359, 360, ITEM_DIRTY_STONE3);
unsigned int MsgCommon_QuestionDirtyStone4[] = MSG_GET_ITEM(1, 359, 360, ITEM_DIRTY_STONE4);
unsigned int MsgCommon_QuestionDirtyStone5[] = MSG_GET_ITEM(1, 359, 360, ITEM_DIRTY_STONE5);

/* the home stage: rooms ie03 to ie22 */
unsigned int MsgHome0_ie22_porno[] = MSG_TEXT(9, 185);
unsigned int MsgHome0_ie22_floor[] = MSG_TEXT(9, 186);
unsigned int MsgHome0_ie22_desk[] = MSG_TEXT(9, 187);
unsigned int MsgHome0_ie22_report[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 207, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 208, 0x20, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 209, MCD_FUNC_GET_ITEM, ITEM_JOSEPHS_REPORT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_ie03_doorplate[] = MSG_TEXT(0, 245);
unsigned int MsgHome0_ie03_end_of_the_holl[] = MSG_TEXT(9, 188);
unsigned int MsgHome0_ie11_end_of_the_holl[] = MSG_TEXT(9, 189);
unsigned int MsgHome0_ie07_uniform[] = MSG_TEXT(9, 190);
unsigned int MsgHome0_ie08_speeker[] = MSG_TEXT(9, 191);
unsigned int MsgHome0_ie08_turntable[] = MSG_TEXT(9, 192);
unsigned int MsgHome0_ie08_rack[] = MSG_TEXT(9, 193);
unsigned int MsgHome0_ie04_light[] = MSG_TEXT(9, 194);
unsigned int MsgHome0_ie05_lamp[] = MSG_TEXT(9, 195);
unsigned int MsgHome0_ie06_bookrack[] = MSG_TEXT(9, 196);
unsigned int MsgHome0_ie06_gun_1st[] = MSG_TEXT(9, 183);
unsigned int MsgHome0_ie06_gun[] = MSG_TEXT(9, 184);
unsigned int MsgHome0_ie06_target[] = MSG_TEXT(9, 197);
unsigned int MsgHome0_ie18_console[] = MSG_TEXT(9, 198);
unsigned int MsgHome0_ie18_tv[] = MSG_TEXT(9, 199);
unsigned int MsgHome0_ie18_bookrack[] = MSG_TEXT(9, 200);
unsigned int MsgHome0_ie18_barbell[] = MSG_TEXT(9, 201);
unsigned int MsgHome0_ie16_toys[] = MSG_TEXT(9, 202);
unsigned int MsgHome0_ie16_bed[] = MSG_TEXT(9, 203);
unsigned int MsgHome0_ie16_wall[] = MSG_TEXT(9, 204);
unsigned int MsgHome0_ie19_kitchen[] = MSG_TEXT(9, 205);
unsigned int MsgHome0_ie19_bottle[] = MSG_TEXT(9, 206);
unsigned int MsgHome0_ie19_bottle_on_the_floor[] = MSG_TEXT(9, 207);
unsigned int MsgHome0_ie19_bottle_in_the_box[] = MSG_TEXT(9, 208);
unsigned int MsgHome0_ie15_plate[] = MSG_TEXT(9, 226);
