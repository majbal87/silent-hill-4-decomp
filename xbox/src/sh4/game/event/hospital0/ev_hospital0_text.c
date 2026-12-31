/* sh4/game/event/hospital0/ev_hospital0_text.c: the texts of the hospital world, and the doors that a key opens. */
#include "ev_hospital0.h"
#include "game_misc_map.h"

static int ev_hospital0_msg_1202_01_end(sfObj *obj);
_EventDriver ev_hospital0_hs07_157 = EV_TEXT(157, MsgHospital0_157);
_EventDriver ev_hospital0_hs09_158 = EV_TEXT(158, MsgHospital0_158);
_EventDriver ev_hospital0_fr32_open_eileen_room = {
    0, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgHospital0_161e2, ITEM_KEY_OF_SICKROOM, EVENT_HS_DOOR10_UNLOCKED }
};
_EventDriver ev_hospital0_hs04_170 = {
    170, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgHospital0_442_03, ITEM_SMALL_KEY, EVENT_HS_DOOR34_UNLOCKED }
};
_EventDriver ev_hospital0_hs34_1201 = EV_TEXT(0, MsgHospital0_1201);
_EventDriver ev_hospital0_msg_1202_01 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_hospital0_msg_1202_01_end, 0, { (int)MsgHospital0_1202_01 }
};
_EventDriver ev_hospital0_msg_1202_03 = EV_TEXT(0, MsgHospital0_1202_03);
_EventDriver ev_hospital0_msg_1203_01 = EV_TEXT(0, MsgHospital0_1203_01);
_EventDriver ev_hospital0_msg_1203_02 = EV_TEXT(0, MsgHospital0_1203_02);
_EventDriver ev_hospital0_msg_1203_03 = EV_TEXT(0, MsgHospital0_1203_03);
_EventDriver ev_hospital0_msg_1204_01 = EV_TEXT(0, MsgHospital0_1204_01);
_EventDriver ev_hospital0_msg_1204_02 = EV_TEXT(2561, MsgHospital0_1204_02);
_EventDriver ev_hospital0_msg_1205_01 = EV_TEXT(0, MsgHospital0_1205_01);
_EventDriver ev_hospital0_msg_1206_01 = EV_TEXT(0, MsgHospital0_1206_01);
_EventDriver ev_hospital0_msg_1206_02 = EV_TEXT(0, MsgHospital0_1206_02);
_EventDriver ev_hospital0_msg_1206_03 = EV_TEXT(0, MsgHospital0_1206_03);
_EventDriver ev_hospital0_msg_1206_04 = EV_TEXT(0, MsgHospital0_1206_04);
_EventDriver ev_hospital0_msg_1207_01 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHospital0_1207_01 }
};
_EventDriver ev_hospital0_msg_1207_02 = EV_TEXT(0, MsgHospital0_1207_02);
_EventDriver ev_hospital0_msg_1207_03 = EV_TEXT(0, MsgHospital0_1207_03);
_EventDriver ev_hospital0_msg_1207_04 = EV_TEXT(0, MsgHospital0_1207_04);
_EventDriver ev_hospital0_msg_1207_05 = EV_TEXT(0, MsgHospital0_1207_05);
_EventDriver ev_hospital0_msg_1207_06 = EV_TEXT(0, MsgHospital0_1207_06);
_EventDriver ev_hospital0_msg_1207_07 = EV_TEXT(0, MsgHospital0_1207_07);
_EventDriver ev_hospital0_msg_1207_08 = EV_TEXT(0, MsgHospital0_1207_08);
_EventDriver ev_hospital0_msg_1207_09 = EV_TEXT(0, MsgHospital0_1207_09);
_EventDriver ev_hospital0_msg_1207_10 = EV_TEXT(0, MsgHospital0_1207_10);
_EventDriver ev_hospital0_msg_1207_11 = EV_TEXT(0, MsgHospital0_1207_11);
_EventDriver ev_hospital0_msg_1207_12 = EV_TEXT(0, MsgHospital0_1207_12);
_EventDriver ev_hospital0_msg_1207_13 = EV_TEXT(0, MsgHospital0_1207_13);
_EventDriver ev_hospital0_msg_1207_14 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHospital0_1207_14 }
};
_EventDriver ev_hospital0_msg_1207_15 = EV_TEXT(0, MsgHospital0_1207_15);
_EventDriver ev_hospital0_msg_1207_16 = EV_TEXT(0, MsgHospital0_1207_16);
_EventDriver ev_hospital0_msg_1207_17 = EV_TEXT(0, MsgHospital0_1207_17);
_EventDriver ev_hospital0_msg_1207_18 = EV_TEXT(0, MsgHospital0_1207_18);
_EventDriver ev_hospital0_msg_1207_19 = EV_TEXT(0, MsgHospital0_1207_19);
_EventDriver ev_hospital0_msg_1207_20 = EV_TEXT(0, MsgHospital0_1207_20);
_EventDriver ev_hospital0_msg_1207_21 = EV_TEXT(0, MsgHospital0_1207_21);
_EventDriver ev_hospital0_msg_1207_22 = EV_TEXT(0, MsgHospital0_1207_22);
_EventDriver ev_hospital0_msg_1207_23 = EV_TEXT(0, MsgHospital0_1207_23);

// XBOX 0x000e7990 PC 0x004e4870
static int ev_hospital0_msg_1202_01_end(sfObj *obj)
{
    miscMapDoorSetHistory(gamew.stage, HS_MAP_DOOR_LIFT, DOOR_HISTORY_LOCKED);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
