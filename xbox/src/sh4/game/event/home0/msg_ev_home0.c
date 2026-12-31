/* sh4/game/event/home0/msg_ev_home0.c: the message programs of the apartments world (see message_ctrl_dt.c). The words themselves are in the
   message packs: a number here is a place in a pack. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_home0.h"

/* the telephone of flat 202 is answered: it stops ringing */
// XBOX 0x000e5ac0 PC 0x004e2aa0
static void f_13_phone202_on(void)
{
    EVENT_FLAG_ON(EVENT_FLAT202_ANSWERED);
    sfSeStop(SE_TELEPHONE_HOME, 0);
}
unsigned int MsgHome0_041[] = MSG_GET_ITEM(MES_PACK_HOME, 6, 7, ITEM_OLD_DOLL);
unsigned int MsgHome0_118[] = MSG_TEXT(MES_PACK_HOME, 42);
/* XBOX: two texts, one after the other, where the PC's table has one, number 16. What the texts say was not read from the packs. */
unsigned int MsgHome0_118_red[] = {
    MCD_FUNC_PACK, MES_PACK_HOME, MCD_MSG_SUBTITLES, 16, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 17, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_118_master_key[] = MSG_TEXT(MES_PACK_HOME, 40);
unsigned int MsgHome0_119[] = MSG_TEXT(MES_PACK_HOME, 18);
unsigned int MsgHome0_119_addition[] = MSG_TEXT(MES_PACK_HOME, 19);
unsigned int MsgHome0_121_diary[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 48, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 49, 17, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 50,
    MCD_FUNC_GET_ITEM, ITEM_DIARY_OF_NEIGHBOUR, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgHome0_121_redpaper[] = MSG_GET_ITEM(MES_PACK_MEMO, 51, 52, ITEM_RED_PAPER_2);
unsigned int MsgHome0_122[] = MSG_TEXT(MES_PACK_HOME, 20);
unsigned int MsgHome0_122_2[] = MSG_GET_ITEM(MES_PACK_HOME, 21, 22, ITEM_KEY_ROCKER106);
unsigned int MsgHome0_122b[] = MSG_TEXT(MES_PACK_HOME, 23);
unsigned int MsgHome0_123[] = MSG_TEXT(MES_PACK_HOME, 24);
unsigned int MsgHome0_123_2[] = MSG_GET_ITEM(MES_PACK_HOME, 25, 26, ITEM_KEY_OF_SUPERINTENDANT);
unsigned int MsgHome0_123b[] = MSG_TEXT(MES_PACK_HOME, 27);
unsigned int MsgHome0_124a[] = MSG_TEXT(MES_PACK_HOME, 28);
unsigned int MsgHome0_124b[] = MSG_TEXT(MES_PACK_HOME, 29);
unsigned int MsgHome0_124c[] = MSG_TEXT(MES_PACK_HOME, 30);
unsigned int MsgHome0_126a[] = MSG_TEXT(MES_PACK_HOME, 32);
unsigned int MsgHome0_126b[] = MSG_GET_ITEM(MES_PACK_HOME, 33, 34, ITEM_RED_PAPER_3);
unsigned int MsgHome0_126c[] = MSG_GET_ITEM(MES_PACK_HOME, 35, 36, ITEM_TORN_RED_PAPER_1);
unsigned int MsgHome0_127a[] = MSG_GET_ITEM(MES_PACK_HOME, 37, 38, ITEM_MASTER_KEY_TO_APART);
unsigned int MsgHome0_127b[] = MSG_TEXT(MES_PACK_HOME, 39);
unsigned int MsgHome0_127c[] = MSG_TEXT(MES_PACK_HOME, 40);
unsigned int MsgHome0_127d[] = MSG_TEXT(MES_PACK_HOME, 41);
unsigned int MsgHome0_128[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 56, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 57, 8, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 58, MCD_FUNC_GET_ITEM,
    ITEM_SUPERINTENDANTS_DIARY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_129[] = MSG_TEXT(MES_PACK_HOME, 43);
unsigned int MsgHome0_130[] = { MCD_FUNC_PACK, MES_PACK_HOME, MCD_MSG_SELECT, 44, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END };
unsigned int MsgHome0_after_130[] = MSG_TEXT(MES_PACK_HOME, 183);
unsigned int MsgHome0_132[] = {
    MCD_FUNC_PACK, MES_PACK_HOME, MCD_MSG_SELECT, 46, MCD_ANSWER_0, MCD_FUNC_CALL, (unsigned int)f_13_phone202_on,
    MCD_GO_NEXT, MCD_ANSWER_1, MCD_GO_END,
    MCD_MSG_SUBTITLES, 47, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHome0_133_nurse[] = MSG_TEXT(MES_PACK_HOME, 48);
unsigned int MsgHome0_133_artist[] = MSG_TEXT(MES_PACK_HOME, 49);
unsigned int MsgHome0_133_porno[] = MSG_TEXT(MES_PACK_HOME, 50);
unsigned int MsgHome0_133_richard[] = MSG_TEXT(MES_PACK_HOME, 51);
unsigned int MsgHome0_133_super[] = MSG_TEXT(MES_PACK_HOME, 52);
unsigned int MsgHome0_133_macho[] = MSG_TEXT(MES_PACK_HOME, 53);
unsigned int MsgHome0_133_slender[] = MSG_TEXT(MES_PACK_HOME, 54);
unsigned int MsgHome0_133_mature[] = MSG_TEXT(MES_PACK_HOME, 55);
unsigned int MsgHome0_133_whisky[] = MSG_TEXT(MES_PACK_HOME, 56);
unsigned int MsgHome0_133_fat[] = MSG_TEXT(MES_PACK_HOME, 57);
unsigned int MsgHome0_133_elderlycouple[] = MSG_TEXT(MES_PACK_HOME, 58);
unsigned int MsgHome0_133_young[] = MSG_TEXT(MES_PACK_HOME, 59);
unsigned int MsgHome0_133_family[] = MSG_TEXT(MES_PACK_HOME, 60);
unsigned int MsgHome0_133_white[] = MSG_TEXT(MES_PACK_HOME, 61);
unsigned int MsgHome0_134[] = MSG_TEXT(MES_PACK_HOME, 62);
unsigned int MsgHome0_136[] = MSG_TEXT(MES_PACK_HOME, 63);
unsigned int MsgHome0_137[] = MSG_GET_ITEM(MES_PACK_HOME, 64, 65, ITEM_CASSETTE_TAPE);
unsigned int MsgHome0_139a[] = { MCD_FUNC_PACK, MES_PACK_HOME, MCD_MSG_SELECT, 66, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END };
unsigned int MsgHome0_139b[] = MSG_TEXT(MES_PACK_HOME, 67);
unsigned int MsgHome0_139b_2[] = MSG_GET_ITEM(MES_PACK_HOME, 68, 69, ITEM_TORN_RED_PAPER_2);
unsigned int MsgHome0_139c[] = MSG_TEXT(MES_PACK_HOME, 70);
unsigned int MsgHome0_140a[] = MSG_TEXT(MES_PACK_HOME, 71);
unsigned int MsgHome0_140a_2[] = MSG_GET_ITEM(MES_PACK_HOME, 72, 73, ITEM_TORN_RED_PAPER_MISS);
unsigned int MsgHome0_140b[] = MSG_TEXT(MES_PACK_HOME, 74);
unsigned int MsgHome0_141a[] = MSG_TEXT(MES_PACK_HOME, 75);
unsigned int MsgHome0_141b[] = MSG_TEXT(MES_PACK_HOME, 76);
unsigned int MsgHome0_135b[] = {
    MCD_FUNC_PACK, MES_PACK_HOME, MCD_MSG_SUBTITLES_PICT, 182, 7, MCD_GO_NEXT, MCD_MSG_WAIT_TIME, 4294967294, 0, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgBuilding0_GetPutter[] = MSG_GET_ITEM(MES_PACK_ITEM, 137, 138, ITEM_PUTTER);
unsigned int MsgHome0_use_key_of_superintendant[] = MSG_TEXT(MES_PACK_HOME, 31);
unsigned int MsgHome0_use_key_with_doll[] = MSG_TEXT(MES_PACK_HOME, 230);
unsigned int MsgHome0_use_master_key[] = MSG_TEXT(MES_PACK_HOME, 39);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
