/* sh4/game/event/subway0/msg_ev_subway0.c: the message programs of the subway world (see game_event.h). The words themselves are in the message
   packs 1 and 5: a number here is a place in a pack. "vender" and the like are the developers'. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_subway0.h"

unsigned int MsgSubway0_083[] = MSG_TEXT(5, 37);
unsigned int MsgSubway0_083_2[] = MSG_GET_ITEM(5, 38, 39, ITEM_COIN_OF_LYNCHSTREETLINE);
unsigned int MsgSubway0_after_083[] = MSG_TEXT(5, 40);
unsigned int MsgSubway0_076[] = {
    MCD_FUNC_PACK, 5, MCD_MSG_SELECT, 36, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_085[] = {
    MCD_FUNC_PACK, 5, MCD_MSG_SELECT, 41, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetTrainDoorSound, MCD_ANSWER_0,
    MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END, MCD_MSG_WAIT_TIME, -2, 15, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 72, MCD_GO_END, MCD_LIST_END
};
unsigned int LynchStreetLine_Accs_1st[] = MSG_TEXT(5, 62);
unsigned int LynchStreetLine_Accs[] = MSG_TEXT(5, 63);
unsigned int MsgSubway0_173[] = MSG_TEXT(5, 42);
unsigned int LynchStreetLine_Exit_Accs[] = MSG_TEXT(5, 64);
unsigned int KingStreetLine_Accs[] = MSG_TEXT(5, 65);
unsigned int KingStreetLine_Exit_Accs[] = MSG_TEXT(5, 66);
unsigned int KingStreetLine_Accs_found_pass[] = MSG_TEXT(5, 73);
unsigned int CoinOfLynchStreetLine_Use[] = MSG_TEXT(5, 67);
unsigned int CynthiasPass_Use[] = MSG_TEXT(5, 68);
unsigned int MsgSubway0_175[] = MSG_TEXT(5, 43);
unsigned int MsgSubway0_176[] = MSG_GET_ITEM(5, 44, 45, ITEM_CYNTHIAS_PASS);
unsigned int MsgSubway0_2223[] = MSG_GET_ITEM(1, 277, 278, ITEM_HANDLE);
unsigned int MsgSubway0_2220_0[] = MSG_TEXT(1, 264);
unsigned int MsgSubway0_2220_1[] = {
    MCD_FUNC_PACK, 1, MCD_MSG_SUBTITLES, 265, MCD_FUNC_GET_ITEM, ITEM_1SS_COIN_DIRTY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_toybox[] = MSG_TEXT(5, 47);
unsigned int MsgSubway0_2221[] = {
    MCD_FUNC_PACK, 1, MCD_MSG_SUBTITLES, 273, MCD_FUNC_GET_ITEM, ITEM_SB24_KEY, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSubway0_vender[] = MSG_TEXT(5, 46);
unsigned int MsgSubway0_plate[] = MSG_GET_ITEM(1, 339, 340, ITEM_PLATE_OF_TEMPTATION);
unsigned int MsgSubway0_lynchs_vending_machine[] = MSG_TEXT(5, 59);
unsigned int MsgSubway0_kings_vending_machine[] = MSG_TEXT(5, 60);
unsigned int MsgSubway0_kings_articles[] = MSG_TEXT(5, 54);
unsigned int MsgSubway0_kings_articles_l[] = MSG_TEXT(5, 55);
unsigned int MsgSubway0_kings_driveroom[] = MSG_TEXT(5, 56);
unsigned int MsgSubway0_kings_driveroom_l[] = MSG_TEXT(5, 61);
unsigned int MsgSubway0_kings_driveroom_l_moved[] = MSG_TEXT(5, 58);
unsigned int MsgSubway0_kings_driveroom_l_handle_used[] = MSG_TEXT(5, 57);
unsigned int MsgBuilding0_GetNiblick[] = MSG_GET_ITEM(1, 116, 117, ITEM_NIBLICK);
unsigned int MsgSubway0_sb01_es[] = MSG_TEXT(5, 75);
unsigned int MsgSubway0_sb01_small_column[] = MSG_TEXT(5, 76);
unsigned int MsgSubway0_sb01_large_column[] = MSG_TEXT(5, 77);
unsigned int MsgSubway0_sb01_pipe_root[] = MSG_TEXT(5, 78);
unsigned int MsgSubway0_sb01_pipe[] = MSG_TEXT(5, 79);
unsigned int MsgSubway0_sb01_info[] = MSG_TEXT(5, 80);
unsigned int MsgSubway0_sb01_poster[] = MSG_TEXT(5, 81);
unsigned int MsgSubway0_sb01_ad[] = MSG_TEXT(5, 82);
unsigned int MsgSubway0_sb03_urinal[] = MSG_TEXT(5, 83);
unsigned int MsgSubway0_sb03_m_door[] = MSG_TEXT(5, 84);
unsigned int MsgSubway0_sb03_f_door[] = MSG_TEXT(5, 85);
unsigned int MsgSubway0_sb04_phone[] = MSG_TEXT(5, 86);
unsigned int MsgSubway0_sb04_office[] = MSG_TEXT(5, 87);
unsigned int MsgSubway0_sb04_desk[] = MSG_TEXT(5, 88);
unsigned int MsgSubway0_sb05_end[] = MSG_TEXT(5, 89);
unsigned int MsgSubway0_sb07_end[] = MSG_TEXT(5, 90);
unsigned int MsgSubway0_sb07_rubble[] = MSG_TEXT(5, 91);
unsigned int MsgSubway0_sb08_vending_machine[] = MSG_TEXT(5, 93);
unsigned int MsgSubway0_sb14_vending_machine[] = MSG_TEXT(5, 94);
unsigned int MsgSubway0_sb17_geeky_things[] = MSG_TEXT(5, 92);
unsigned int MsgSubway0_use_sb24_key[] = MSG_TEXT(1, 274);
