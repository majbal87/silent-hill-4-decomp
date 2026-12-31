/* sh4/game/event/water0/msg_ev_water0.c: the message programs of the water prison. The number in a name stands in the names of many of the
   events too (ev_water0_mz05_266), but the event that shows the text has it as its event number only with 224, 803 to 805, 2302 and 2303. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_water0.h"

unsigned int MsgWater0_100[] = MSG_TEXT(MES_PACK_WATER, 15);
unsigned int MsgWater0_101[] = {
    MCD_FUNC_PACK, MES_PACK_WATER, MCD_MSG_SELECT, 16, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_ANSWER_2, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_224[] = {
    MCD_FUNC_PACK, MES_PACK_WATER, MCD_MSG_SELECT, 17, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgWater0_262[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 101, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 102, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 103,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_1F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_263[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 104, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 105, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 106,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_1F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_264[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 171, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 172, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 173,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_1F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_hole[] = {
    MCD_FUNC_PACK, MES_PACK_WATER, MCD_MSG_SELECT, 23, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgWater0_266[] = MSG_TEXT(MES_PACK_WATER, 24);
unsigned int MsgWater0_267[] = MSG_TEXT(MES_PACK_WATER, 25);
unsigned int MsgWater0_268[] = MSG_TEXT(MES_PACK_WATER, 26);
unsigned int MsgWater0_269[] = MSG_TEXT(MES_PACK_WATER, 27);
unsigned int MsgWater0_270[] = MSG_TEXT(MES_PACK_WATER, 28);
unsigned int MsgWater0_271[] = MSG_TEXT(MES_PACK_WATER, 29);
unsigned int MsgWater0_272[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 119, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 120, 26, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 121,
    MCD_FUNC_GET_ITEM, ITEM_PRISONERS_DIARY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_273[] = MSG_TEXT(MES_PACK_WATER, 30);
unsigned int MsgWater0_274[] = MSG_TEXT(MES_PACK_WATER, 31);
unsigned int MsgWater0_275[] = MSG_TEXT(MES_PACK_WATER, 32);
unsigned int MsgWater0_276[] = MSG_TEXT(MES_PACK_WATER, 33);
unsigned int MsgWater0_277[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 107, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 108, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 109,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_2F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_278[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 110, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 111, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 112,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_2F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_279[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 168, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 169, 27, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 170,
    MCD_FUNC_GET_ITEM, ITEM_REPORT_2F, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_280[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 113, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 114, 28, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 115,
    MCD_FUNC_GET_ITEM, ITEM_PASSWORD_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_281_01[] = {
    MCD_FUNC_PACK, MES_PACK_WATER, MCD_MSG_SUBTITLES_PICT, 34, 3, MCD_GO_NEXT, MCD_MSG_WAIT_TIME, -2, 0, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgWater0_281_02[] = MSG_TEXT(MES_PACK_WATER, 35);
unsigned int MsgWater0_281_03[] = MSG_TEXT(MES_PACK_WATER, 36);
unsigned int MsgWater0_282_01[] = MSG_TEXT(MES_PACK_WATER, 37);
unsigned int MsgWater0_282_02[] = MSG_TEXT(MES_PACK_WATER, 38);
unsigned int MsgWater0_282_03[] = MSG_TEXT(MES_PACK_WATER, 39);
unsigned int MsgWater0_282_04[] = MSG_TEXT(MES_PACK_WATER, 40);
unsigned int MsgWater0_Locked[] = MSG_TEXT(MES_PACK_COMMON, 20);
unsigned int MsgWater0_283[] = MSG_TEXT(MES_PACK_WATER, 41);
unsigned int MsgWater0_284[] = MSG_TEXT(MES_PACK_WATER, 42);
unsigned int MsgWater0_285[] = MSG_TEXT(MES_PACK_WATER, 43);
unsigned int MsgWater0_286[] = MSG_TEXT(MES_PACK_WATER, 44);
unsigned int MsgWater0_2301[] = MSG_TEXT(MES_PACK_WATER, 45);
unsigned int MsgWater0_2302[] = MSG_GET_ITEM(MES_PACK_ITEM, 248, 249, ITEM_PRISONERS_SHIRT);
unsigned int MsgWater0_2303[] = MSG_GET_ITEM(MES_PACK_ITEM, 256, 257, ITEM_FINISHER);
unsigned int MsgWater0_plate[] = MSG_GET_ITEM(MES_PACK_ITEM, 349, 350, ITEM_PLATE_OF_SURVEILLANCE);
unsigned int MsgWater0_804[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 177, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 178, 30, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 179,
    MCD_FUNC_GET_ITEM, ITEM_EXPLORERS_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_803[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 180, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 181, 30, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 182,
    MCD_FUNC_GET_ITEM, ITEM_SENTINELS_DIARY, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END,
    MCD_LIST_END
};
unsigned int MsgWater0_805[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 195, MCD_GO_NEXT, MCD_MSG_MEMO, 196, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 197,
    MCD_FUNC_GET_ITEM, ITEM_PLATE_ABOUT_WATERWHEEL, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};
unsigned int MsgWater0_805_after[] = MSG_TEXT(MES_PACK_MEMO, 198);
unsigned int MsgWater0_use_mz_generator_rooms_key[] = MSG_TEXT(MES_PACK_ITEM, 393);
unsigned int MsgWater0_use_mz_upper_key[] = MSG_TEXT(MES_PACK_ITEM, 404);
unsigned int MsgWater0_get_mz_upper_key[] = MSG_GET_ITEM(MES_PACK_ITEM, 402, 403, ITEM_MZ_UPPER_KEY);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
