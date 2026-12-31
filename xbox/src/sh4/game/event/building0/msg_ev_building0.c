/* sh4/game/event/building0/msg_ev_building0.c: the message programs of the building world (see message_ctrl_dt.c). The words themselves are in
   the message packs: a number here is a place in a pack. "elv" is the lift. */
#define NO_PC_FLOATS                            /* XBOX: no copy of the three numbers of sh4.h stands before this file's variables in the Xbox program */
#include "ev_building0.h"
#include "player_battle.h"

// XBOX 0x000e0df0 PC 0x004dddd0
static void MsgBuilding0_2231_02_func(void) { PlayerSwordRemoveByID(-0xffff); }

unsigned int MsgBuilding0_elv[] = {
    MCD_FUNC_PACK, MES_PACK_BUILDING, MCD_MSG_SELECT, 43, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetElevatorSound, MCD_ANSWER_0,
    MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_ANSWER_2, MCD_GO_END, MCD_ANSWER_3, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_elv_notmove[] = MSG_TEXT(MES_PACK_BUILDING, 44);
unsigned int MsgBuilding0_elv_notopen[] = MSG_TEXT(MES_PACK_BUILDING, 48);
unsigned int MsgBuilding0_251_01[] = MSG_TEXT(MES_PACK_BUILDING, 45);
unsigned int MsgBuilding0_251_02[] = MSG_TEXT(MES_PACK_BUILDING, 46);
unsigned int MsgBuilding0_251_03[] = MSG_TEXT(MES_PACK_BUILDING, 47);
unsigned int MsgBuilding0_2231_00[] = MSG_TEXT(MES_PACK_BUILDING, 72);
unsigned int MsgBuilding0_2231_01[] = {
    MCD_FUNC_PACK, MES_PACK_BUILDING, MCD_MSG_SELECT, 73, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 74, MCD_FUNC_GET_ITEM,
    ITEM_GHOSTS_KEY, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2231_02[] = {
    MCD_FUNC_PACK, MES_PACK_BUILDING, MCD_MSG_SELECT, 75, MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)MsgBuilding0_2231_02_func, MCD_GO_NEXT, MCD_ANSWER_1,
    MCD_GO_END, MCD_MSG_SUBTITLES, 76, MCD_FUNC_GET_ITEM, ITEM_FINISHER, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2232[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SELECT, 243, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 244, MCD_FUNC_GET_ITEM,
    ITEM_ALBERT_SPORTS_KEY, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2234[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 126, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 127, 24, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 128,
    MCD_FUNC_GET_ITEM, ITEM_BARTENDERS_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgBuilding0_2247[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 129, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 130, 24, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 131,
    MCD_FUNC_GET_ITEM, ITEM_BARTENDERS_MEMO2, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgBuilding0_2230[] = MSG_TEXT(MES_PACK_BUILDING, 78);
unsigned int MsgBuilding0_2240[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 123, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 124, 25, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 125,
    MCD_FUNC_GET_ITEM, ITEM_MEMOIRS, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2236[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 320, MCD_GO_NEXT, MCD_MSG_SELECT, 321, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 322,
    MCD_FUNC_GET_ITEM, ITEM_BILLIARD_BALL, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2237[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 326, MCD_GO_NEXT, MCD_MSG_SELECT, 327, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 328,
    MCD_FUNC_GET_ITEM, ITEM_STUFFED_CAT, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2238[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 332, MCD_GO_NEXT, MCD_MSG_SELECT, 333, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 334,
    MCD_FUNC_GET_ITEM, ITEM_VOLLEYBALL, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2239[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 338, MCD_GO_NEXT, MCD_MSG_SELECT, 339, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 340,
    MCD_FUNC_GET_ITEM, ITEM_SMALL_CANDLE_PACKED, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2241[] = MSG_TEXT(MES_PACK_ITEM, 341);
unsigned int MsgBuilding0_2242[] = MSG_TEXT(MES_PACK_ITEM, 335);
unsigned int MsgBuilding0_2243[] = MSG_TEXT(MES_PACK_ITEM, 329);
unsigned int MsgBuilding0_2244[] = MSG_TEXT(MES_PACK_ITEM, 323);
unsigned int MsgBuilding0_2564[] = MSG_TEXT(MES_PACK_BUILDING, 83);
unsigned int MsgBuilding0_2249[] = {            /* XBOX: nine texts one after the other; the PC has two */
    MCD_FUNC_PACK, MES_PACK_BUILDING, MCD_MSG_SUBTITLES, 49, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 50, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 51, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 52, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 53, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 54, MCD_GO_NEXT,
    MCD_MSG_SUBTITLES, 55, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 56, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 57, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_2252[] = MSG_TEXT(MES_PACK_BUILDING, 77);
unsigned int MsgBuilding0_2253[] = MSG_GET_ITEM(MES_PACK_ITEM, 362, 363, ITEM_PLATE_OF_CHAOS);
unsigned int MsgBuilding0_1006_01[] = MSG_TEXT(MES_PACK_BUILDING, 59);
unsigned int MsgBuilding0_1006_02[] = MSG_TEXT(MES_PACK_BUILDING, 60);
unsigned int MsgBuilding0_1006_03[] = MSG_TEXT(MES_PACK_BUILDING, 61);
unsigned int MsgBuilding0_1006_04[] = MSG_TEXT(MES_PACK_BUILDING, 62);
unsigned int MsgBuilding0_1006_05[] = MSG_TEXT(MES_PACK_BUILDING, 63);
unsigned int MsgBuilding0_1006_06[] = MSG_TEXT(MES_PACK_BUILDING, 64);
unsigned int MsgBuilding0_1006_07[] = MSG_TEXT(MES_PACK_BUILDING, 65);
unsigned int MsgBuilding0_1007_01[] = MSG_TEXT(MES_PACK_BUILDING, 66);
unsigned int MsgBuilding0_1007_02[] = MSG_TEXT(MES_PACK_BUILDING, 67);
unsigned int MsgBuilding0_1007_03[] = MSG_TEXT(MES_PACK_BUILDING, 68);
unsigned int MsgBuilding0_1007_04[] = MSG_TEXT(MES_PACK_BUILDING, 69);
unsigned int MsgBuilding0_1007_05[] = MSG_TEXT(MES_PACK_BUILDING, 70);
unsigned int MsgBuilding0_1007_06[] = MSG_TEXT(MES_PACK_BUILDING, 71);
unsigned int MsgBuilding0_1015_01[] = MSG_TEXT(MES_PACK_BUILDING, 79);
unsigned int MsgBuilding0_1015_02[] = MSG_TEXT(MES_PACK_BUILDING, 80);
unsigned int MsgBuilding0_1015_03[] = MSG_TEXT(MES_PACK_BUILDING, 81);
unsigned int MsgBuilding0_1015_04[] = MSG_TEXT(MES_PACK_BUILDING, 82);
unsigned int MsgBuilding0_1016_01[] = MSG_TEXT(MES_PACK_BUILDING, 84);
unsigned int MsgBuilding0_1016_02[] = MSG_TEXT(MES_PACK_BUILDING, 85);
unsigned int MsgBuilding0_1016_03[] = MSG_TEXT(MES_PACK_BUILDING, 86);
unsigned int MsgBuilding0_1016_04[] = MSG_TEXT(MES_PACK_BUILDING, 87);
unsigned int MsgBuilding0_1016_05[] = MSG_TEXT(MES_PACK_BUILDING, 88);
unsigned int MsgBuilding0_1016_06[] = MSG_TEXT(MES_PACK_BUILDING, 89);
unsigned int MsgBuilding0_1016_07[] = MSG_TEXT(MES_PACK_BUILDING, 90);
unsigned int MsgBuilding0_1016_08[] = MSG_TEXT(MES_PACK_BUILDING, 91);
unsigned int MsgBuilding0_GetDriver[] = MSG_GET_ITEM(MES_PACK_ITEM, 59, 60, ITEM_DRIVER);
unsigned int MsgBuilding0_GetSpoon[] = MSG_GET_ITEM(MES_PACK_ITEM, 67, 68, ITEM_SPOON);
unsigned int MsgBuilding0_GetMidMashy[] = MSG_GET_ITEM(MES_PACK_ITEM, 74, 75, ITEM_MID_MASHY);
unsigned int MsgBuilding0_GetMashy[] = MSG_GET_ITEM(MES_PACK_ITEM, 88, 89, ITEM_MASHY);
unsigned int MsgBuilding0_GetMashyNiblick[] = MSG_GET_ITEM(MES_PACK_ITEM, 102, 103, ITEM_MASHY_NIBLICK);
unsigned int MsgBuilding0_GetPitcher[] = MSG_GET_ITEM(MES_PACK_ITEM, 109, 110, ITEM_PITCHER);
unsigned int MsgBuilding0_GetPitchingWedge[] = MSG_GET_ITEM(MES_PACK_ITEM, 123, 124, ITEM_PITCHING_WEDGE);
unsigned int MsgBuilding0_GetSandWedge[] = MSG_GET_ITEM(MES_PACK_ITEM, 130, 131, ITEM_SAND_WEDGE);
unsigned int Msg3ldk0_QustionGetScoop[] = MSG_GET_ITEM(MES_PACK_ITEM, 153, 154, ITEM_SCOOP);
unsigned int MsgHospital0_GetRustyHatchet[] = MSG_GET_ITEM(MES_PACK_ITEM, 157, 158, ITEM_RUSTY_HATCHET);
unsigned int MsgBuilding0_msg_456_05[] = MSG_TEXT(MES_PACK_ITEM, 245);
unsigned int MsgBuilding0_msg_475_03[] = MSG_TEXT(MES_PACK_ITEM, 344);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
