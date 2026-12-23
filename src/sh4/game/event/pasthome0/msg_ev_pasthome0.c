/* sh4/game/event/pasthome0/msg_ev_pasthome0.c: the message programs of the past's apartments world (see message_ctrl_dt.c). The words
   themselves are in the message packs: a number here is a place in a pack. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_pasthome0.h"

unsigned int MsgPasthome0_202[] = {
    MCD_FUNC_PACK, 11, MCD_MSG_SUBTITLES, 163, MCD_GO_NEXT, MCD_MSG_SUBTITLES_PICT, 164, 2, MCD_GO_NEXT, MCD_MSG_WAIT_TIME, 0xfffffffe, 0,
    MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_203_01[] = MSG_TEXT(11, 161);
unsigned int MsgPasthome0_203_02[] = MSG_TEXT(11, 162);
unsigned int MsgPasthome0_212_01[] = MSG_TEXT(11, 172);
unsigned int MsgPasthome0_212_02[] = MSG_TEXT(11, 173);
unsigned int MsgPasthome0_212_03[] = MSG_TEXT(11, 174);
unsigned int MsgPasthome0_212_04[] = MSG_TEXT(11, 175);
unsigned int MsgPasthome0_212_05[] = MSG_TEXT(11, 176);
unsigned int MsgPasthome0_212_06[] = MSG_TEXT(11, 177);
unsigned int MsgPasthome0_213[] = MSG_TEXT(11, 178);
unsigned int MsgPasthome0_215[] = {
    MCD_FUNC_PACK, 11, MCD_MSG_SUBTITLES_PICT, 179, 29, MCD_GO_NEXT, MCD_MSG_WAIT_TIME, 0xfffffffe, 0, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_193[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 86, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 87, 4, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 88, MCD_FUNC_GET_ITEM,
    ITEM_PICTURE_BOOK, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 89, 5,
    MCD_GO_NEXT, MCD_MSG_SUBTITLES, 90, MCD_FUNC_GET_ITEM, ITEM_RED_BOOK, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_194_01[] = MSG_TEXT(11, 154);
unsigned int MsgPasthome0_194_02[] = MSG_TEXT(11, 155);
unsigned int MsgPasthome0_194_03[] = MSG_GET_ITEM(11, 156, 157, ITEM_PICK_OF_HOPE);
unsigned int MsgPasthome0_58_Item[] = {
    MCD_FUNC_PACK, 1, MCD_MSG_SUBTITLES, 231, MCD_FUNC_GET_ITEM, ITEM_NAVEL_STRING, MCD_FUNC_CALL_DISP,
    (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_195_01[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 151, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 152, 21, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 153,
    MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0802, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_195_02[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 154, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 155, 21, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 156,
    MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0803, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_195_03[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 157, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 158, 21, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 159,
    MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0804, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_195_04[] = {
    MCD_FUNC_PACK, 2, MCD_MSG_SUBTITLES, 160, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 161, 21, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 162,
    MCD_FUNC_GET_ITEM, ITEM_RED_DIARY_0805, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgPasthome0_get_uniform[] = MSG_GET_ITEM(1, 398, 399, ITEM_UNIFORM);
unsigned int MsgCM_GetPutter[] = MSG_GET_ITEM(1, 137, 138, ITEM_PUTTER);
unsigned int MsgPasthome0_msg_1101_01[] = MSG_TEXT(0, 245);
unsigned int MsgPasthome0_msg_1104_02[] = MSG_TEXT(11, 184);
unsigned int MsgPasthome0_msg_1117_01[] = MSG_TEXT(11, 209);
unsigned int MsgPasthome0_msg_1117_02[] = MSG_TEXT(11, 210);
unsigned int MsgPasthome0_msg_1117_03[] = MSG_TEXT(11, 211);
unsigned int MsgPasthome0_msg_1117_04[] = MSG_TEXT(11, 212);
unsigned int MsgPasthome0_msg_1117_05[] = MSG_TEXT(11, 213);
unsigned int MsgPasthome0_msg_1117_06[] = MSG_TEXT(11, 214);
unsigned int MsgPasthome0_msg_1117_07[] = MSG_TEXT(11, 215);
unsigned int MsgPasthome0_msg_1117_08[] = MSG_TEXT(11, 216);
unsigned int MsgPasthome0_msg_1117_09[] = MSG_TEXT(11, 217);
unsigned int MsgPasthome0_msg_1117_10[] = MSG_TEXT(11, 218);
unsigned int MsgPasthome0_msg_1117_11[] = MSG_TEXT(11, 219);
unsigned int MsgPasthome0_msg_1117_12[] = MSG_TEXT(11, 220);
unsigned int MsgPasthome0_msg_1117_13[] = MSG_TEXT(11, 221);
unsigned int MsgPasthome0_msg_1117_14[] = MSG_TEXT(11, 222);
unsigned int MsgPasthome0_msg_1117_15[] = MSG_TEXT(11, 223);
unsigned int MsgPasthome0_msg_1117_16[] = MSG_TEXT(11, 224);
unsigned int MsgPasthome0_msg_1117_17[] = MSG_TEXT(11, 225);
unsigned int MsgPasthome0_msg_1117_19[] = MSG_TEXT(11, 227);
unsigned int MsgPasthome0_msg_1117_20[] = MSG_TEXT(11, 228);
