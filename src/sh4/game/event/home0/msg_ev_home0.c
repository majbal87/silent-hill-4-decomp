/* sh4/game/event/home0/msg_ev_home0.c: the message programs of the apartments world (see message_ctrl_dt.c). The words themselves are in the
   message packs: a number here is a place in a pack. */
#include "ev_home0.h"

/* the telephone of flat 202 is answered: it stops ringing */
// PC 0x004e2aa0
static void f_13_phone202_on(void)
{
    EVENT_FLAG_ON(EVENT_FLAT202_ANSWERED);
    sfSeStop(SE_TELEPHONE_HOME, 0);
}
unsigned int MsgHome0_041[] = MSG_GET_ITEM(9, 6, 7, ITEM_OLD_DOLL);
unsigned int MsgHome0_118[] = MSG_TEXT(9, 41);
unsigned int MsgHome0_118_red[] = MSG_TEXT(9, 16);
unsigned int MsgHome0_118_master_key[] = MSG_TEXT(9, 39);
unsigned int MsgHome0_119[] = MSG_TEXT(9, 17);
unsigned int MsgHome0_119_addition[] = MSG_TEXT(9, 18);
unsigned int MsgHome0_121_diary[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 48, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 49, 17, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 50,
    MCD_FUNC_GET_ITEM, ITEM_DIARY_OF_NEIGHBOUR, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgHome0_121_redpaper[] = MSG_GET_ITEM(2, 51, 52, ITEM_RED_PAPER_2);
unsigned int MsgHome0_122[] = MSG_TEXT(9, 19);
unsigned int MsgHome0_122_2[] = MSG_GET_ITEM(9, 20, 21, ITEM_KEY_ROCKER106);
unsigned int MsgHome0_122b[] = MSG_TEXT(9, 22);
unsigned int MsgHome0_123[] = MSG_TEXT(9, 23);
unsigned int MsgHome0_123_2[] = MSG_GET_ITEM(9, 24, 25, ITEM_KEY_OF_SUPERINTENDANT);
unsigned int MsgHome0_123b[] = MSG_TEXT(9, 26);
unsigned int MsgHome0_124a[] = MSG_TEXT(9, 27);
unsigned int MsgHome0_124b[] = MSG_TEXT(9, 28);
unsigned int MsgHome0_124c[] = MSG_TEXT(9, 29);
unsigned int MsgHome0_126a[] = MSG_TEXT(9, 31);
unsigned int MsgHome0_126b[] = MSG_GET_ITEM(9, 32, 33, ITEM_RED_PAPER_3);
unsigned int MsgHome0_126c[] = MSG_GET_ITEM(9, 34, 35, ITEM_TORN_RED_PAPER_1);
unsigned int MsgHome0_127a[] = MSG_GET_ITEM(9, 36, 37, ITEM_MASTER_KEY_TO_APART);
unsigned int MsgHome0_127b[] = MSG_TEXT(9, 38);
unsigned int MsgHome0_127c[] = MSG_TEXT(9, 39);
unsigned int MsgHome0_127d[] = MSG_TEXT(9, 40);
unsigned int MsgHome0_128[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 56, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 57, 8, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 58, MCD_FUNC_GET_ITEM,
    ITEM_SUPERINTENDANTS_DIARY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_129[] = MSG_TEXT(9, 42);
unsigned int MsgHome0_130[] = { MCD_FUNC_PACK, 9, MCD_MSG_SELECT, 43, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END };
unsigned int MsgHome0_after_130[] = MSG_TEXT(9, 182);
unsigned int MsgHome0_132[] = {
    MCD_FUNC_PACK, 9, MCD_MSG_SELECT, 45, MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)f_13_phone202_on, MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 46, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_133_nurse[] = MSG_TEXT(9, 47);
unsigned int MsgHome0_133_artist[] = MSG_TEXT(9, 48);
unsigned int MsgHome0_133_porno[] = MSG_TEXT(9, 49);
unsigned int MsgHome0_133_richard[] = MSG_TEXT(9, 50);
unsigned int MsgHome0_133_super[] = MSG_TEXT(9, 51);
unsigned int MsgHome0_133_macho[] = MSG_TEXT(9, 52);
unsigned int MsgHome0_133_slender[] = MSG_TEXT(9, 53);
unsigned int MsgHome0_133_mature[] = MSG_TEXT(9, 54);
unsigned int MsgHome0_133_whisky[] = MSG_TEXT(9, 55);
unsigned int MsgHome0_133_fat[] = MSG_TEXT(9, 56);
unsigned int MsgHome0_133_elderlycouple[] = MSG_TEXT(9, 57);
unsigned int MsgHome0_133_young[] = MSG_TEXT(9, 58);
unsigned int MsgHome0_133_family[] = MSG_TEXT(9, 59);
unsigned int MsgHome0_133_white[] = MSG_TEXT(9, 60);
unsigned int MsgHome0_134[] = MSG_TEXT(9, 61);
unsigned int MsgHome0_136[] = MSG_TEXT(9, 62);
unsigned int MsgHome0_137[] = MSG_GET_ITEM(9, 63, 64, ITEM_CASSETTE_TAPE);
unsigned int MsgHome0_139a[] = { MCD_FUNC_PACK, 9, MCD_MSG_SELECT, 65, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END };
unsigned int MsgHome0_139b[] = MSG_TEXT(9, 66);
unsigned int MsgHome0_139b_2[] = MSG_GET_ITEM(9, 67, 68, ITEM_TORN_RED_PAPER_2);
unsigned int MsgHome0_139c[] = MSG_TEXT(9, 69);
unsigned int MsgHome0_140a[] = MSG_TEXT(9, 70);
unsigned int MsgHome0_140a_2[] = MSG_GET_ITEM(9, 71, 72, ITEM_TORN_RED_PAPER_MISS);
unsigned int MsgHome0_140b[] = MSG_TEXT(9, 73);
unsigned int MsgHome0_141a[] = MSG_TEXT(9, 74);
unsigned int MsgHome0_141b[] = MSG_TEXT(9, 75);
unsigned int MsgHome0_135b[] = {
    MCD_FUNC_PACK, 9, MCD_MSG_SUBTITLES_PICT, 181, 7, MCD_GO_NEXT, MCD_MSG_WAIT_TIME, 4294967294, 0, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_GetPutter[] = MSG_GET_ITEM(1, 137, 138, ITEM_PUTTER);
unsigned int MsgHome0_use_key_of_superintendant[] = MSG_TEXT(9, 30);
unsigned int MsgHome0_use_key_with_doll[] = MSG_TEXT(9, 229);
unsigned int MsgHome0_use_master_key[] = MSG_TEXT(9, 38);
