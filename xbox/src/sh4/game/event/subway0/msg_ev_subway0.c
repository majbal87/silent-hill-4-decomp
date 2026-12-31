/* sh4/game/event/subway0/msg_ev_subway0.c: the message programs of the subway world (see game_event.h). The words themselves are in the packs
   MES_PACK_ITEM and MES_PACK_SUBWAY: a number here is a place in a pack. "vender" and the like are the developers'. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_subway0.h"

unsigned int MsgSubway0_083[] = MSG_TEXT(MES_PACK_SUBWAY, 37);
unsigned int MsgSubway0_083_2[] = MSG_GET_ITEM(MES_PACK_SUBWAY, 38, 39, ITEM_COIN_OF_LYNCHSTREETLINE);
unsigned int MsgSubway0_after_083[] = MSG_TEXT(MES_PACK_SUBWAY, 40);
unsigned int MsgSubway0_076[] = {
    MCD_FUNC_PACK, MES_PACK_SUBWAY, MCD_MSG_SELECT, 36, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_085[] = {
    MCD_FUNC_PACK, MES_PACK_SUBWAY, MCD_MSG_SELECT, 41, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetTrainDoorSound, MCD_ANSWER_0,
    MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_WAIT_TIME, -2, 15, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 72, MCD_GO_END, MCD_LIST_END
};
unsigned int LynchStreetLine_Accs_1st[] = MSG_TEXT(MES_PACK_SUBWAY, 62);
unsigned int LynchStreetLine_Accs[] = MSG_TEXT(MES_PACK_SUBWAY, 63);
unsigned int MsgSubway0_173[] = MSG_TEXT(MES_PACK_SUBWAY, 42);
unsigned int LynchStreetLine_Exit_Accs[] = MSG_TEXT(MES_PACK_SUBWAY, 64);
unsigned int KingStreetLine_Accs[] = MSG_TEXT(MES_PACK_SUBWAY, 65);
unsigned int KingStreetLine_Exit_Accs[] = MSG_TEXT(MES_PACK_SUBWAY, 66);
unsigned int KingStreetLine_Accs_found_pass[] = MSG_TEXT(MES_PACK_SUBWAY, 73);
unsigned int CoinOfLynchStreetLine_Use[] = MSG_TEXT(MES_PACK_SUBWAY, 67);
unsigned int CynthiasPass_Use[] = MSG_TEXT(MES_PACK_SUBWAY, 68);
unsigned int MsgSubway0_175[] = MSG_TEXT(MES_PACK_SUBWAY, 43);
unsigned int MsgSubway0_176[] = MSG_GET_ITEM(MES_PACK_SUBWAY, 44, 45, ITEM_CYNTHIAS_PASS);
/* XBOX: a text before the question, where the PC's table begins with the question (MSG_GET_ITEM(MES_PACK_ITEM, 277, 278, ...)). What the texts say was
   not read from the packs. */
unsigned int MsgSubway0_2223[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 279, MCD_GO_NEXT, MCD_MSG_SELECT, 280, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_SUBTITLES, 281,
    MCD_FUNC_GET_ITEM, ITEM_HANDLE, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_2220_0[] = MSG_TEXT(MES_PACK_ITEM, 265);
unsigned int MsgSubway0_2220_1[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 266, MCD_FUNC_GET_ITEM, ITEM_1SS_COIN_DIRTY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_toybox[] = MSG_TEXT(MES_PACK_SUBWAY, 47);
/* XBOX: two texts, one after the other, where the PC's table has one (273). What the texts say was not read from the packs. */
unsigned int MsgSubway0_2221[] = {
    MCD_FUNC_PACK, MES_PACK_ITEM, MCD_MSG_SUBTITLES, 274, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 275, MCD_FUNC_GET_ITEM, ITEM_SB24_KEY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_vender[] = MSG_TEXT(MES_PACK_SUBWAY, 46);
unsigned int MsgSubway0_plate[] = MSG_GET_ITEM(MES_PACK_ITEM, 347, 348, ITEM_PLATE_OF_TEMPTATION);
unsigned int MsgSubway0_lynchs_vending_machine[] = MSG_TEXT(MES_PACK_SUBWAY, 59);
unsigned int MsgSubway0_kings_vending_machine[] = MSG_TEXT(MES_PACK_SUBWAY, 60);
unsigned int MsgSubway0_kings_articles[] = MSG_TEXT(MES_PACK_SUBWAY, 54);
unsigned int MsgSubway0_kings_articles_l[] = MSG_TEXT(MES_PACK_SUBWAY, 55);
unsigned int MsgSubway0_kings_driveroom[] = MSG_TEXT(MES_PACK_SUBWAY, 56);
unsigned int MsgSubway0_kings_driveroom_l[] = MSG_TEXT(MES_PACK_SUBWAY, 61);
unsigned int MsgSubway0_kings_driveroom_l_moved[] = MSG_TEXT(MES_PACK_SUBWAY, 58);
unsigned int MsgSubway0_kings_driveroom_l_handle_used[] = MSG_TEXT(MES_PACK_SUBWAY, 57);
unsigned int MsgBuilding0_GetNiblick[] = MSG_GET_ITEM(MES_PACK_ITEM, 116, 117, ITEM_NIBLICK);
unsigned int MsgSubway0_sb01_es[] = MSG_TEXT(MES_PACK_SUBWAY, 75);
unsigned int MsgSubway0_sb01_small_column[] = MSG_TEXT(MES_PACK_SUBWAY, 76);
unsigned int MsgSubway0_sb01_large_column[] = MSG_TEXT(MES_PACK_SUBWAY, 77);
unsigned int MsgSubway0_sb01_pipe_root[] = MSG_TEXT(MES_PACK_SUBWAY, 78);
unsigned int MsgSubway0_sb01_pipe[] = MSG_TEXT(MES_PACK_SUBWAY, 79);
unsigned int MsgSubway0_sb01_info[] = MSG_TEXT(MES_PACK_SUBWAY, 80);
unsigned int MsgSubway0_sb01_poster[] = MSG_TEXT(MES_PACK_SUBWAY, 81);
unsigned int MsgSubway0_sb01_ad[] = MSG_TEXT(MES_PACK_SUBWAY, 82);
unsigned int MsgSubway0_sb03_urinal[] = MSG_TEXT(MES_PACK_SUBWAY, 83);
unsigned int MsgSubway0_sb03_m_door[] = MSG_TEXT(MES_PACK_SUBWAY, 84);
unsigned int MsgSubway0_sb03_f_door[] = MSG_TEXT(MES_PACK_SUBWAY, 85);
unsigned int MsgSubway0_sb04_phone[] = MSG_TEXT(MES_PACK_SUBWAY, 86);
unsigned int MsgSubway0_sb04_office[] = MSG_TEXT(MES_PACK_SUBWAY, 87);
unsigned int MsgSubway0_sb04_desk[] = MSG_TEXT(MES_PACK_SUBWAY, 88);
unsigned int MsgSubway0_sb05_end[] = MSG_TEXT(MES_PACK_SUBWAY, 89);
unsigned int MsgSubway0_sb07_end[] = MSG_TEXT(MES_PACK_SUBWAY, 90);
unsigned int MsgSubway0_sb07_rubble[] = MSG_TEXT(MES_PACK_SUBWAY, 91);
unsigned int MsgSubway0_sb08_vending_machine[] = MSG_TEXT(MES_PACK_SUBWAY, 93);
unsigned int MsgSubway0_sb14_vending_machine[] = MSG_TEXT(MES_PACK_SUBWAY, 94);
unsigned int MsgSubway0_sb17_geeky_things[] = MSG_TEXT(MES_PACK_SUBWAY, 92);
unsigned int MsgSubway0_use_sb24_key[] = MSG_TEXT(MES_PACK_ITEM, 276);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
