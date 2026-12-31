/* sh4/game/event/building0/ev_building0_text.c: the texts of the building world, and the question "which floor?" in the lift. */
#include "ev_building0.h"
#include "game_misc_map.h"

static int ev_building0_bd12_elv_trgchk(sfObj *obj);
static int ev_building0_bd12_elv_menu_init(sfObj *obj);
static int ev_building0_bd12_elv_menu_exec(sfObj *obj);
static int ev_building0_bd24_2230_end(sfObj *obj);
_EventDriver ev_building0_bd12_elv = { 0, ev_building0_bd12_elv_trgchk, ev_building0_bd12_elv_menu_init, ev_building0_bd12_elv_menu_exec };
_EventDriver ev_building0_bd16_251_01 = EV_TEXT(0, MsgBuilding0_251_01);
_EventDriver ev_building0_bd27_251_02 = EV_TEXT(251, MsgBuilding0_251_02);
_EventDriver ev_building0_bd27_251_03 = EV_TEXT(0, MsgBuilding0_251_03);
_EventDriver ev_building0_bd24_2230 = {
    2230, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_building0_bd24_2230_end, 0, { (int)MsgBuilding0_2230 }
};
_EventDriver ev_building0_bd07_2241 = {
    2241, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_item_consume, 0, 0, 0, { (int)MsgBuilding0_2241, ITEM_SMALL_CANDLE_PACKED }
};
_EventDriver ev_building0_bd08_2242 = {
    2242, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_item_consume, 0, 0, 0, { (int)MsgBuilding0_2242, ITEM_VOLLEYBALL }
};
_EventDriver ev_building0_bd23_2243 = {
    2243, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_item_consume, 0, 0, 0, { (int)MsgBuilding0_2243, ITEM_STUFFED_CAT }
};
_EventDriver ev_building0_bd14_2244 = {
    2244, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_item_consume, 0, 0, 0, { (int)MsgBuilding0_2244, ITEM_BILLIARD_BALL }
};
_EventDriver ev_building0_msg_2564 = EV_TEXT(2564, MsgBuilding0_2564);
_EventDriver ev_building0_bd20_2249_04 = {
    3154, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgBuilding0_2249 }
};
_EventDriver ev_building0_bd16_2252 = EV_TEXT(2252, MsgBuilding0_2252);
_EventDriver ev_building0_msg_1006_01 = EV_TEXT(0, MsgBuilding0_1006_01);
_EventDriver ev_building0_msg_1006_02 = EV_TEXT(0, MsgBuilding0_1006_02);
_EventDriver ev_building0_msg_1006_03 = EV_TEXT(0, MsgBuilding0_1006_03);
_EventDriver ev_building0_msg_1006_04 = EV_TEXT(0, MsgBuilding0_1006_04);
_EventDriver ev_building0_msg_1006_05 = EV_TEXT(0, MsgBuilding0_1006_05);
_EventDriver ev_building0_msg_1006_06 = EV_TEXT(0, MsgBuilding0_1006_06);
_EventDriver ev_building0_msg_1006_07 = EV_TEXT(0, MsgBuilding0_1006_07);
_EventDriver ev_building0_msg_1007_01 = EV_TEXT(0, MsgBuilding0_1007_01);
_EventDriver ev_building0_msg_1007_02 = EV_TEXT(0, MsgBuilding0_1007_02);
_EventDriver ev_building0_msg_1007_03 = EV_TEXT(0, MsgBuilding0_1007_03);
_EventDriver ev_building0_msg_1007_04 = EV_TEXT(0, MsgBuilding0_1007_04);
_EventDriver ev_building0_msg_1007_05 = EV_TEXT(0, MsgBuilding0_1007_05);
_EventDriver ev_building0_msg_1007_06 = EV_TEXT(0, MsgBuilding0_1007_06);
_EventDriver ev_building0_msg_1015_01 = EV_TEXT(0, MsgBuilding0_1015_01);
_EventDriver ev_building0_msg_1015_02 = EV_TEXT(0, MsgBuilding0_1015_02);
_EventDriver ev_building0_msg_1015_03 = EV_TEXT(0, MsgBuilding0_1015_03);
_EventDriver ev_building0_msg_1015_04 = EV_TEXT(0, MsgBuilding0_1015_04);
_EventDriver ev_building0_msg_1016_01 = EV_TEXT(0, MsgBuilding0_1016_01);
_EventDriver ev_building0_msg_1016_02 = EV_TEXT(0, MsgBuilding0_1016_02);
_EventDriver ev_building0_msg_1016_03 = EV_TEXT(0, MsgBuilding0_1016_03);
_EventDriver ev_building0_msg_1016_04 = EV_TEXT(0, MsgBuilding0_1016_04);
_EventDriver ev_building0_msg_1016_05 = EV_TEXT(0, MsgBuilding0_1016_05);
_EventDriver ev_building0_msg_1016_06 = EV_TEXT(0, MsgBuilding0_1016_06);
_EventDriver ev_building0_msg_1016_07 = EV_TEXT(0, MsgBuilding0_1016_07);
_EventDriver ev_building0_msg_1016_08 = EV_TEXT(0, MsgBuilding0_1016_08);

/* the lift: sfObj.kind says which of the two */
#define ELV_MENU_STEP_BEGIN 0                   /* sfObj.step */
#define ELV_MENU_STEP_ASK 1
#define ELV_MENU_STEP_NOT_MOVE 2                /* the text that it does not move */
#define ELV_ANSWER_HIGHEST 0                    /* the answers; the floors count the other way, 0 is the lowest */
#define ELV_ANSWER_MIDDLE 1
#define ELV_ANSWER_LOWEST 2
#define ELV_ANSWER_NONE 3

static int ev_building0_bd12_elv_menu_init(sfObj *obj) { return 1; }

// XBOX 0x000e0c20 PC 0x004ddc00
static int ev_building0_bd12_elv_menu_exec(sfObj *obj)
{
    int ret = 0;
    int no;

    switch (obj->step) {
    case ELV_MENU_STEP_BEGIN:
        MessageCtrlDtInit((McdData *)MsgBuilding0_elv);
        obj->step++;
        break;
    case ELV_MENU_STEP_ASK:
        if (MessageCtrlDtMain()) {
            no = obj->kind;
            switch (MessageCtrlDtSelectedAtLast()) {
            case ELV_ANSWER_LOWEST:
                if (!EVENT_FLAG_CHECK(ev_building0_elvflag[no][0])) {
                    if (EVENT_FLAG_CHECK(EVENT_LIFT_USABLE)) ev_building0_bd12_elv_select_floor(no, 0);
                    else EventDriverWakeUpEvent(&ev_building0_bd12_036, 0);
                    ret = 1;
                } else {
                    MessageCtrlDtInit((McdData *)MsgBuilding0_elv_notmove);
                    obj->step = ELV_MENU_STEP_NOT_MOVE;
                }
                break;
            case ELV_ANSWER_MIDDLE:
                if (!EVENT_FLAG_CHECK(ev_building0_elvflag[no][1])) {
                    if (EVENT_FLAG_CHECK(EVENT_LIFT_USABLE)) {
                        ev_building0_bd12_elv_select_floor(no, 1);
                        ret = 1;
                    } else {
                        MessageCtrlDtInit((McdData *)MsgBuilding0_elv_notmove);
                        obj->step = ELV_MENU_STEP_NOT_MOVE;
                    }
                } else {
                    MessageCtrlDtInit((McdData *)MsgBuilding0_elv_notmove);
                    obj->step = ELV_MENU_STEP_NOT_MOVE;
                }
                break;
            case ELV_ANSWER_HIGHEST:
                if (!EVENT_FLAG_CHECK(ev_building0_elvflag[no][2])) {
                    ev_building0_bd12_elv_select_floor(no, 2);
                    ret = 1;
                } else {
                    MessageCtrlDtInit((McdData *)MsgBuilding0_elv_notmove);
                    obj->step = ELV_MENU_STEP_NOT_MOVE;
                }
                break;
            case ELV_ANSWER_NONE:
                ret = 1;
                break;
            }
        }
        break;
    case ELV_MENU_STEP_NOT_MOVE:
        ret = MessageCtrlDtMain();
        break;
    }
    return ret;
}

// XBOX 0x000e0db0 PC 0x004ddd90
static int ev_building0_bd12_elv_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_LIFT_MOVES)) return 0;        /* it moves */
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000e0dd0 PC 0x004dddb0
static int ev_building0_bd24_2230_end(sfObj *obj)
{
    miscMapDoorSetHistory(gamew.stage, 12, DOOR_HISTORY_LOCKED);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
