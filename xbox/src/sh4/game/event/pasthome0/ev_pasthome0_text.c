/* sh4/game/event/pasthome0/ev_pasthome0_text.c: the texts of the past's apartments world. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b89d0, without the three numbers of sh4.h in front of them */
#include "ev_pasthome0.h"
#include "game_misc_map.h"

static int ev_pasthome0_cm03_212_init(sfObj *obj);
_EventDriver ev_pasthome0_cm01_202 = {
    202, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_202 }
};
_EventDriver ev_pasthome0_cm03_213 = EV_TEXT(213, MsgPasthome0_213);
_EventDriver ev_pasthome0_cm15_215 = {
    215, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_215 }
};
_EventDriver ev_pasthome0_cm21_194_01 = EV_TEXT(0, MsgPasthome0_194_01);
_EventDriver ev_pasthome0_cm21_194_02 = EV_TEXT(0, MsgPasthome0_194_02);
_EventDriver ev_pasthome0_cm03_212 = {
    0, ev_cmn_trgchk_mcd, ev_pasthome0_cm03_212_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_212_01 }
};
_EventDriver ev_pasthome0_ItemFull = EV_TEXT(0, MsgCommon_ItemFull);
_EventDriver ev_pasthome0_msg_1101_01 = EV_TEXT(0, MsgPasthome0_msg_1101_01);
_EventDriver ev_pasthome0_msg_1104_02 = EV_TEXT(0, MsgPasthome0_msg_1104_02);
_EventDriver ev_pasthome0_msg_1117_01 = EV_TEXT(2565, MsgPasthome0_msg_1117_01);
_EventDriver ev_pasthome0_msg_1117_02 = EV_TEXT(0, MsgPasthome0_msg_1117_02);
_EventDriver ev_pasthome0_msg_1117_03 = EV_TEXT(2565, MsgPasthome0_msg_1117_03);
_EventDriver ev_pasthome0_msg_1117_04 = EV_TEXT(0, MsgPasthome0_msg_1117_04);
_EventDriver ev_pasthome0_msg_1117_05 = EV_TEXT(2565, MsgPasthome0_msg_1117_05);
_EventDriver ev_pasthome0_msg_1117_06 = EV_TEXT(0, MsgPasthome0_msg_1117_06);
_EventDriver ev_pasthome0_msg_1117_07 = EV_TEXT(2565, MsgPasthome0_msg_1117_07);
_EventDriver ev_pasthome0_msg_1117_08 = EV_TEXT(0, MsgPasthome0_msg_1117_08);
_EventDriver ev_pasthome0_msg_1117_09 = EV_TEXT(2565, MsgPasthome0_msg_1117_09);
_EventDriver ev_pasthome0_msg_1117_10 = EV_TEXT(0, MsgPasthome0_msg_1117_10);
_EventDriver ev_pasthome0_msg_1117_11 = EV_TEXT(2565, MsgPasthome0_msg_1117_11);
_EventDriver ev_pasthome0_msg_1117_12 = EV_TEXT(0, MsgPasthome0_msg_1117_12);
_EventDriver ev_pasthome0_msg_1117_13 = EV_TEXT(0, MsgPasthome0_msg_1117_13);
_EventDriver ev_pasthome0_msg_1117_14 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sit, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_msg_1117_14 }
};
_EventDriver ev_pasthome0_msg_1117_15 = EV_TEXT(0, MsgPasthome0_msg_1117_15);
_EventDriver ev_pasthome0_msg_1117_16 = EV_TEXT(0, MsgPasthome0_msg_1117_16);
_EventDriver ev_pasthome0_msg_1117_17 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_msg_1117_17 }
};
_EventDriver ev_pasthome0_msg_1117_19 = EV_TEXT(2565, MsgPasthome0_msg_1117_19);
_EventDriver ev_pasthome0_msg_1117_20 = EV_TEXT(0, MsgPasthome0_msg_1117_20);

/* the chained door of scene 3: a text for each number of figures that are gone */
// XBOX 0x000e9da0 PC 0x004e6d50
static int ev_pasthome0_cm03_212_init(sfObj *obj)
{
    unsigned int *msglist[7] = {
        MsgPasthome0_212_01, MsgPasthome0_212_02, MsgPasthome0_212_03, MsgPasthome0_212_04, MsgPasthome0_212_05, MsgPasthome0_212_06,
        MsgPasthome0_212_06
    };
    int num;

    num = (EVENT_FLAG_CHECK(FATHER_FLAG_204) != 0) + (EVENT_FLAG_CHECK(FATHER_FLAG_205) != 0)
        + (EVENT_FLAG_CHECK(FATHER_FLAG_206) != 0) + (EVENT_FLAG_CHECK(FATHER_FLAG_207) != 0)
        + (EVENT_FLAG_CHECK(FATHER_FLAG_208) != 0) + (EVENT_FLAG_CHECK(FATHER_FLAG_209) != 0);
    MessageCtrlDtInit((McdData *)msglist[num]);
    miscMapDoorSetHistory(GAME_STAGE_PAST_HOME, 3, DOOR_HISTORY_LOCKED);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
