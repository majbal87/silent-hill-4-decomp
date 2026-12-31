/* sh4/game/event/hospital0/msg_ev_hospital0.c: the message programs of the hospital world (see message_ctrl_dt.c). The words themselves are
   in the message packs: a number here is a place in a pack. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_hospital0.h"

unsigned int MsgHospital0_161e[] = MSG_GET_ITEM(MES_PACK_HOSPITAL, 47, 48, ITEM_KEY_OF_SICKROOM);
unsigned int MsgHospital0_161e2[] = MSG_TEXT(MES_PACK_HOSPITAL, 49);
unsigned int MsgHospital0_442_03[] = MSG_TEXT(MES_PACK_ITEM, 218);
unsigned int MsgHospital0_157[] = MSG_TEXT(MES_PACK_HOSPITAL, 43);
unsigned int MsgHospital0_158[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 117, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 118, 22, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 119,
    MCD_FUNC_GET_ITEM, ITEM_NURSE_MEMO, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHospital0_2291[] = MSG_GET_ITEM(MES_PACK_ITEM, 234, 235, ITEM_HANDBAG);
unsigned int MsgBuilding0_GetMashyIron[] = MSG_GET_ITEM(MES_PACK_ITEM, 81, 82, ITEM_MASHY_IRON);
unsigned int MsgHospital0_1201[] = MSG_TEXT(MES_PACK_HOSPITAL, 57);
unsigned int MsgHospital0_1202_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 58);
unsigned int MsgHospital0_1202_02[] = {
    MCD_FUNC_PACK, MES_PACK_HOSPITAL, MCD_MSG_SELECT, 59, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncSetIgetSound, MCD_ANSWER_0, MCD_GO_END,
    MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgHospital0_1202_03[] = MSG_TEXT(MES_PACK_HOSPITAL, 60);
unsigned int MsgHospital0_1202_04[] = MSG_TEXT(MES_PACK_HOSPITAL, 61);
unsigned int MsgHospital0_1203_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 62);
unsigned int MsgHospital0_1203_02[] = MSG_TEXT(MES_PACK_HOSPITAL, 63);
unsigned int MsgHospital0_1203_03[] = MSG_TEXT(MES_PACK_HOSPITAL, 64);
unsigned int MsgHospital0_1204_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 65);
unsigned int MsgHospital0_1204_02[] = MSG_TEXT(MES_PACK_HOSPITAL, 66);
unsigned int MsgHospital0_1205_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 67);
unsigned int MsgHospital0_1206_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 68);
unsigned int MsgHospital0_1206_02[] = MSG_TEXT(MES_PACK_HOSPITAL, 69);
unsigned int MsgHospital0_1206_03[] = MSG_TEXT(MES_PACK_HOSPITAL, 70);
unsigned int MsgHospital0_1206_04[] = MSG_TEXT(MES_PACK_HOSPITAL, 71);
unsigned int MsgHospital0_1207_01[] = MSG_TEXT(MES_PACK_HOSPITAL, 72);
unsigned int MsgHospital0_1207_02[] = MSG_TEXT(MES_PACK_HOSPITAL, 73);
unsigned int MsgHospital0_1207_03[] = MSG_TEXT(MES_PACK_HOSPITAL, 74);
unsigned int MsgHospital0_1207_04[] = MSG_TEXT(MES_PACK_HOSPITAL, 75);
unsigned int MsgHospital0_1207_05[] = MSG_TEXT(MES_PACK_HOSPITAL, 76);
unsigned int MsgHospital0_1207_06[] = MSG_TEXT(MES_PACK_HOSPITAL, 77);
unsigned int MsgHospital0_1207_07[] = MSG_TEXT(MES_PACK_HOSPITAL, 78);
unsigned int MsgHospital0_1207_08[] = MSG_TEXT(MES_PACK_HOSPITAL, 79);
unsigned int MsgHospital0_1207_09[] = MSG_TEXT(MES_PACK_HOSPITAL, 80);
unsigned int MsgHospital0_1207_10[] = MSG_TEXT(MES_PACK_HOSPITAL, 81);
unsigned int MsgHospital0_1207_11[] = MSG_TEXT(MES_PACK_HOSPITAL, 82);
unsigned int MsgHospital0_1207_12[] = MSG_TEXT(MES_PACK_HOSPITAL, 83);
unsigned int MsgHospital0_1207_13[] = MSG_TEXT(MES_PACK_HOSPITAL, 84);
unsigned int MsgHospital0_1207_14[] = MSG_TEXT(MES_PACK_HOSPITAL, 85);
unsigned int MsgHospital0_1207_15[] = MSG_TEXT(MES_PACK_HOSPITAL, 86);
unsigned int MsgHospital0_1207_16[] = MSG_TEXT(MES_PACK_HOSPITAL, 87);
unsigned int MsgHospital0_1207_17[] = MSG_TEXT(MES_PACK_HOSPITAL, 88);
unsigned int MsgHospital0_1207_18[] = MSG_TEXT(MES_PACK_HOSPITAL, 89);
unsigned int MsgHospital0_1207_19[] = MSG_TEXT(MES_PACK_HOSPITAL, 90);
unsigned int MsgHospital0_1207_20[] = MSG_TEXT(MES_PACK_HOSPITAL, 91);
unsigned int MsgHospital0_1207_21[] = MSG_TEXT(MES_PACK_HOSPITAL, 92);
unsigned int MsgHospital0_1207_22[] = MSG_TEXT(MES_PACK_HOSPITAL, 93);
unsigned int MsgHospital0_1207_23[] = MSG_TEXT(MES_PACK_HOSPITAL, 94);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
