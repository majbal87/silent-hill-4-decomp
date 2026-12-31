/* sh4/game/event/subway0/ev_subway0_text.c: what Henry says about the things he looks at in the subway world. EV_TEXT makes an event that
   only shows a text; the functions here are for those whose text depends on something. The words are in MES_PACK_SUBWAY (msg_ev_subway0.c). */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2bc0bc, without the three numbers of sh4.h in front of them */
#include "ev_subway0.h"

#define EVENT_SB_TURNSTILE_SEEN 341             /* an event flag that only this file uses */

/* The hole in the toilets of scene 3. Until he has gone into it once, "Where could this crazy hole lead to...?" comes before the question. */
// XBOX 0x000f2070 PC 0x004ef220
static int ev_subway0_sb03_076_init(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_SB03_HOLE_USED)) {
        MessageCtrlDtInit((McdData *)MsgSubway0_076);
    } else {
        MessageCtrlDtInit((McdData *)MsgCommon_QustionEnterHole);
    }
    return 1;
}

/* With the answer no the event's flag is not set. */
// XBOX 0x000f20a0 PC 0x004ef250
static int ev_subway0_sb03_076_exec(sfObj *obj)
{
    int ret = 0;
    _EventInst *evinst;

    if (ev_hole_allpurpose_exec(obj)) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_NO) {
            evinst = EventObjEventinst(obj);
            EventInstSetDisableFlagSetFinish(evinst, 1);
        }
        ret = 1;
    }
    return ret;
}
_EventDriver ev_subway0_sb03_076 = { 76, 0, ev_subway0_sb03_076_init, ev_subway0_sb03_076_exec };

/* the button in scene 15: a question, then the train's doors open. Then the mannequin in scene 3 with its coin, and without */
_EventDriver ev_subway0_sb15_085 = { 85, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_085 } };
_EventDriver ev_subway0_sb03_083 = { 83, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_083 } };
_EventDriver ev_subway0_sb03_after_083 = { 3022, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgSubway0_after_083 } };

/* 175: "I can't just leave Eileen.", when Henry wants to go from scene 22 to 23 without her (door 35, doorfunc_sb.c). The flag that the event sets is
   cleared again at once, so that the text comes each time. */
// XBOX 0x000f20e0 PC 0x004ef290
static int ev_sb25_175_destruct(sfObj *obj)
{
    EVENT_FLAG_OFF(EVENT_SB22_NO_EILEEN_TOLD);
    return 1;
}
_EventDriver ev_sb22_175 = { 175, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_sb25_175_destruct, 0, { (int)MsgSubway0_175 } };

/* ---------------------------------------------------------------- the turnstiles of the two lines, Lynch Street and King Street, when Henry only
   looks at them; with the coin or the ticket see ev_subway0_etc.c */

/* The first time: "I need a coin to get through the turnstile..."; later only which line it is, or in the second half of the game: "I could go if I
   had a Lynch Street Line Coin." */
// XBOX 0x000f20f0 PC 0x004ef2a0
static int ev_sb_lynch_access_entrance_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (inst) {
        if (!EVENT_FLAG_CHECK(EVENT_SB_TURNSTILE_SEEN)) {
            EventInstSetValAddr(inst, 0, LynchStreetLine_Accs_1st);
            EVENT_FLAG_ON(EVENT_SB_TURNSTILE_SEEN);
        } else if (!StageInfoIsLatterHalf()) {
            EventInstSetValAddr(inst, 0, LynchStreetLine_Accs);
        } else {
            EventInstSetValAddr(inst, 0, MsgSubway0_173);
        }
    }
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_sb_lynch_access_entrance = { 0, 0, ev_sb_lynch_access_entrance_init, ev_cmn_exec_mcd };
_EventDriver ev_sb_lynch_access_opposite = EV_TEXT(0, LynchStreetLine_Accs);
_EventDriver ev_sb_lynch_exit_access = EV_TEXT(0, LynchStreetLine_Exit_Accs);
_EventDriver ev_sb_king_access = EV_TEXT(0, KingStreetLine_Accs);
_EventDriver ev_sb_king_exit_access = EV_TEXT(0, KingStreetLine_Exit_Accs);

/* "It's the King Street Line entrance." Until he has Cynthia's ticket the text goes on: her things lie here, and a commuter ticket. */
// XBOX 0x000f2170 PC 0x004ef320
static int ev_sb_king_access_found_pass_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (inst) {
        if (!EVENT_FLAG_CHECK(EVENT_SB_PASS_FOUND)) EventInstSetValAddr(inst, 0, KingStreetLine_Accs_found_pass);
        else EventInstSetValAddr(inst, 0, KingStreetLine_Accs);
    }
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_sb_king_access_found_pass = { 0, 0, ev_sb_king_access_found_pass_init, ev_cmn_exec_mcd };

/* "I could go if I had a Lynch Street Line Coin.", until he has gone through with the coin. Only the list of objects for the first half of the game has
   it, for scene 20. Its end clears the flag of event 3079, for which nothing asks. */
// XBOX 0x000f21b0 PC 0x004ef360
static int ev_sb20_173_no_coin_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_SB20_COIN_USED); }

// XBOX 0x000f21c0 PC 0x004ef370
static int ev_sb20_173_no_coin_destruct(sfObj *obj)
{
    EVENT_FLAG_OFF(EVENT_SB20_NO_COIN_TOLD);
    return 1;
}
_EventDriver ev_sb20_173_no_coin = {
    3079, ev_sb20_173_no_coin_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_sb20_173_no_coin_destruct, 0, { (int)MsgSubway0_173 }
};
_EventDriver ev_sb_vender = EV_TEXT(0, MsgSubway0_vender);

/* The toy box in scene 18: "There's a toy box here... It has '1000' written on it...", and once it is open: "There's nothing interesting." */
// XBOX 0x000f21d0 PC 0x004ef380
static int ev_sb18_toybox_init(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_SB18_TOYBOX_OPEN)) MessageCtrlDtInit((McdData *)MsgCommon_NotWorrisome);
    else MessageCtrlDtInit((McdData *)MsgSubway0_toybox);
    return 1;
}
_EventDriver ev_sb18_toybox = { 0, ev_cmn_trgchk_mcd, ev_sb18_toybox_init, ev_cmn_exec_mcd };
_EventDriver ev_sb_lynchs_vending_machine = EV_TEXT(0, MsgSubway0_lynchs_vending_machine);
_EventDriver ev_sb_kings_vending_machine = EV_TEXT(0, MsgSubway0_kings_vending_machine);

/* These two have another text in the second half of the game: "_l", for "latter". */
// XBOX 0x000f2200 PC 0x004ef3b0
static int ev_sb_kings_articles_init(sfObj *obj)
{
    if (StageInfoIsLatterHalf()) MessageCtrlDtInit((McdData *)MsgSubway0_kings_articles_l);
    else MessageCtrlDtInit((McdData *)MsgSubway0_kings_articles);
    return 1;
}
_EventDriver ev_sb_kings_articles = { 0, ev_cmn_trgchk_mcd, ev_sb_kings_articles_init, ev_cmn_exec_mcd };

// XBOX 0x000f2230 PC 0x004ef3e0
static int ev_sb_kings_driveroom_init(sfObj *obj)
{
    if (StageInfoIsLatterHalf()) MessageCtrlDtInit((McdData *)MsgSubway0_kings_driveroom_l);
    else MessageCtrlDtInit((McdData *)MsgSubway0_kings_driveroom);
    return 1;
}
_EventDriver ev_sb_kings_driveroom = { 0, ev_cmn_trgchk_mcd, ev_sb_kings_driveroom_init, ev_cmn_exec_mcd };

/* ---------------------------------------------------------------- one text each */

_EventDriver ev_sb22_kings_driveroom = EV_TEXT(0, MsgSubway0_kings_driveroom_l_moved);
_EventDriver ev_sb01_es = EV_TEXT(0, MsgSubway0_sb01_es);
_EventDriver ev_sb01_small_column = EV_TEXT(0, MsgSubway0_sb01_small_column);
_EventDriver ev_sb01_large_column = EV_TEXT(0, MsgSubway0_sb01_large_column);
_EventDriver ev_sb01_pipe_root = EV_TEXT(0, MsgSubway0_sb01_pipe_root);
_EventDriver ev_sb01_pipe = EV_TEXT(0, MsgSubway0_sb01_pipe);
_EventDriver ev_sb01_info = EV_TEXT(0, MsgSubway0_sb01_info);
_EventDriver ev_sb01_poster = EV_TEXT(0, MsgSubway0_sb01_poster);
_EventDriver ev_sb01_ad = EV_TEXT(0, MsgSubway0_sb01_ad);
_EventDriver ev_sb03_urinal = EV_TEXT(0, MsgSubway0_sb03_urinal);
_EventDriver ev_sb03_m_door = EV_TEXT(0, MsgSubway0_sb03_m_door);
_EventDriver ev_sb03_f_door = EV_TEXT(0, MsgSubway0_sb03_f_door);
_EventDriver ev_sb04_phone = EV_TEXT(0, MsgSubway0_sb04_phone);
_EventDriver ev_sb04_office = EV_TEXT(0, MsgSubway0_sb04_office);
_EventDriver ev_sb04_desk = EV_TEXT(0, MsgSubway0_sb04_desk);
_EventDriver ev_sb05_end = EV_TEXT(0, MsgSubway0_sb05_end);
_EventDriver ev_sb07_end = EV_TEXT(0, MsgSubway0_sb07_end);
_EventDriver ev_sb07_rubble = EV_TEXT(0, MsgSubway0_sb07_rubble);
_EventDriver ev_sb08_vending_machine = EV_TEXT(0, MsgSubway0_sb08_vending_machine);
_EventDriver ev_sb14_vending_machine = EV_TEXT(0, MsgSubway0_sb14_vending_machine);
_EventDriver ev_sb17_geeky_things = EV_TEXT(0, MsgSubway0_sb17_geeky_things);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
