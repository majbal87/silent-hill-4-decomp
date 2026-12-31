/* sh4/game/event/home0/ev_home0_text.c: the texts of the apartments world. */
#include "ev_home0.h"

static int ev_home0_ie01_Msg_124_trgchk(sfObj *obj);
static int ev_home0_ie01_Msg_124b_exec(sfObj *obj);
static int ev_home0_ie01_Msg_124b_end(sfObj *obj);
static int ev_home0_ie01_Msg_124c_trgchk(sfObj *obj);
static int ev_home0_ie07_Msg_130_end(sfObj *obj);
static int ev_home0_ie07_Msg_after_130_trgchk(sfObj *obj);
static int ev_home0_ie14_Msg_132_end(sfObj *obj);
static int ev_home0_ie17_135b_end(sfObj *obj);
static int ev_home0_ie06_gun_init(sfObj *obj);
_EventDriver ev_home0_ie22_Msg_122 = EV_TEXT(122, MsgHome0_122);
_EventDriver ev_home0_ie22_Msg_122b = EV_TEXT(3123, MsgHome0_122b);
_EventDriver ev_home0_ie22_Msg_123 = EV_TEXT(123, MsgHome0_123);
_EventDriver ev_home0_ie22_Msg_123b = EV_TEXT(3125, MsgHome0_123b);
_EventDriver ev_home0_ie01_Msg_124 = {
    0, ev_home0_ie01_Msg_124_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_124a }
};
_EventDriver ev_home0_ie01_Msg_124b = {
    3046, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_home0_ie01_Msg_124b_exec, 0, ev_home0_ie01_Msg_124b_end, 0, { (int)MsgHome0_124b }
};
_EventDriver ev_home0_ie01_Msg_124c = {
    0, ev_home0_ie01_Msg_124c_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_124c }
};
_EventDriver ev_home0_ie09_Msg_126 = EV_TEXT(0, MsgHome0_126a);
_EventDriver ev_home0_ie09_Msg_127b = EV_TEXT(0, MsgHome0_127b);
_EventDriver ev_home0_ie09_Msg_127c = EV_TEXT(0, MsgHome0_127c);
_EventDriver ev_home0_ie09_Msg_127d = EV_TEXT(0, MsgHome0_127d);
_EventDriver ev_home0_ie09_Msg_129 = EV_TEXT(0, MsgHome0_129);
_EventDriver ev_home0_ie07_Msg_130 = {
    130, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_home0_ie07_Msg_130_end, 0, { (int)MsgHome0_130 }
};
_EventDriver ev_home0_ie07_Msg_after_130 = {
    0, ev_home0_ie07_Msg_after_130_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_after_130 }
};
_EventDriver ev_home0_ie14_Msg_132 = {
    132, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_home0_ie14_Msg_132_end, 0, { (int)MsgHome0_132 }
};
_EventDriver ev_home0_ie14_Msg_133_0 = EV_TEXT(0, MsgHome0_133_nurse);
_EventDriver ev_home0_ie14_Msg_133_1 = EV_TEXT(0, MsgHome0_133_artist);
_EventDriver ev_home0_ie14_Msg_133_2 = EV_TEXT(0, MsgHome0_133_porno);
_EventDriver ev_home0_ie14_Msg_133_3 = EV_TEXT(0, MsgHome0_133_richard);
_EventDriver ev_home0_ie14_Msg_133_4 = EV_TEXT(0, MsgHome0_133_super);
_EventDriver ev_home0_ie14_Msg_133_5 = EV_TEXT(0, MsgHome0_133_macho);
_EventDriver ev_home0_ie14_Msg_133_6 = EV_TEXT(0, MsgHome0_133_slender);
_EventDriver ev_home0_ie14_Msg_133_7 = EV_TEXT(0, MsgHome0_133_mature);
_EventDriver ev_home0_ie14_Msg_133_8 = EV_TEXT(0, MsgHome0_133_whisky);
_EventDriver ev_home0_ie14_Msg_133_9 = EV_TEXT(0, MsgHome0_133_fat);
_EventDriver ev_home0_ie14_Msg_133_10 = EV_TEXT(0, MsgHome0_133_elderlycouple);
_EventDriver ev_home0_ie14_Msg_133_11 = EV_TEXT(0, MsgHome0_133_young);
_EventDriver ev_home0_ie14_Msg_133_12 = EV_TEXT(0, MsgHome0_133_family);
_EventDriver ev_home0_ie14_Msg_133_13 = EV_TEXT(0, MsgHome0_133_white);
_EventDriver ev_home0_ie17_Msg_134 = EV_TEXT(0, MsgHome0_134);
_EventDriver ev_home0_ie12_Msg_136 = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_136 }
};
_EventDriver ev_home0_ie05_Msg_139 = EV_TEXT(139, MsgHome0_139a);
_EventDriver ev_home0_ie05_Msg_139b = {
    3126, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_139b }
};
_EventDriver ev_home0_ie05_Msg_139c = {
    0, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0_sitrot, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_139c }
};
_EventDriver ev_home0_ie13_Msg_140a = EV_TEXT(140, MsgHome0_140a);
_EventDriver ev_home0_ie13_Msg_140b = EV_TEXT(0, MsgHome0_140b);
_EventDriver ev_home0_ie24_Msg_141 = EV_TEXT(141, MsgHome0_141a);
_EventDriver ev_home0_ie24_Msg_141b = EV_TEXT(3065, MsgHome0_141a);
_EventDriver ev_home0_ie24_Msg_141c = EV_TEXT(3066, MsgHome0_141b);
_EventDriver ev_home0_ie24_Msg_141d = EV_TEXT(3067, MsgHome0_141b);
_EventDriver ev_home0_ie17_135b = {
    3034, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_home0_ie17_135b_end, 0, { (int)MsgHome0_135b }
};
_EventDriver ev_home0_ie22_porno = EV_TEXT(0, MsgHome0_ie22_porno);
_EventDriver ev_home0_ie22_floor = EV_TEXT(0, MsgHome0_ie22_floor);
_EventDriver ev_home0_ie22_desk = EV_TEXT(0, MsgHome0_ie22_desk);
_EventDriver ev_home0_ie03_doorplate = EV_TEXT(0, MsgHome0_ie03_doorplate);
_EventDriver ev_home0_ie03_end = EV_TEXT(0, MsgHome0_ie03_end_of_the_holl);
_EventDriver ev_home0_ie11_end = EV_TEXT(0, MsgHome0_ie11_end_of_the_holl);
_EventDriver ev_home0_ie07_uniform = EV_TEXT(0, MsgHome0_ie07_uniform);
_EventDriver ev_home0_ie08_speeker = EV_TEXT(0, MsgHome0_ie08_speeker);
_EventDriver ev_home0_ie08_turntable = EV_TEXT(0, MsgHome0_ie08_turntable);
_EventDriver ev_home0_ie08_rack = EV_TEXT(0, MsgHome0_ie08_rack);
_EventDriver ev_home0_ie04_light = EV_TEXT(0, MsgHome0_ie04_light);
_EventDriver ev_home0_ie05_lamp = EV_TEXT(0, MsgHome0_ie05_lamp);
_EventDriver ev_home0_ie06_bookrack = EV_TEXT(0, MsgHome0_ie06_bookrack);
_EventDriver ev_home0_ie06_gun = { 0, ev_cmn_trgchk_mcd, ev_home0_ie06_gun_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_ie06_gun } };
_EventDriver ev_home0_ie06_target = EV_TEXT(0, MsgHome0_ie06_target);
_EventDriver ev_home0_ie18_console = EV_TEXT(0, MsgHome0_ie18_console);
_EventDriver ev_home0_ie18_tv = EV_TEXT(0, MsgHome0_ie18_tv);
_EventDriver ev_home0_ie18_bookrack = EV_TEXT(0, MsgHome0_ie18_bookrack);
_EventDriver ev_home0_ie18_barbell = EV_TEXT(0, MsgHome0_ie18_barbell);
_EventDriver ev_home0_ie16_toys = EV_TEXT(0, MsgHome0_ie16_toys);
_EventDriver ev_home0_ie16_bed = EV_TEXT(0, MsgHome0_ie16_bed);
_EventDriver ev_home0_ie16_wall = EV_TEXT(0, MsgHome0_ie16_wall);
_EventDriver ev_home0_ie19_kitchen = EV_TEXT(0, MsgHome0_ie19_kitchen);
_EventDriver ev_home0_ie13_bottle = EV_TEXT(0, MsgHome0_ie19_bottle);
_EventDriver ev_home0_ie13_bottle_floor = EV_TEXT(0, MsgHome0_ie19_bottle_on_the_floor);
_EventDriver ev_home0_ie13_bottle_box = EV_TEXT(0, MsgHome0_ie19_bottle_in_the_box);
_EventDriver ev_home0_ie15_plate = EV_TEXT(0, MsgHome0_ie15_plate);

// XBOX 0x000e5980 PC 0x004e2960
static int ev_home0_ie01_Msg_124_trgchk(sfObj *obj) { return !EVENT_FLAG_CHECK(EVENT_LOCKER_OPEN); }

#define LOCKER_TEXT_STEP_TEXT 0
#define LOCKER_TEXT_STEP_KEY  1                 /* the key is gone */

/* the locker is opened: its key is gone */
// XBOX 0x000e5990 PC 0x004e2970
static int ev_home0_ie01_Msg_124b_exec(sfObj *obj)
{
    int rtv = 0;

    switch (obj->step) {
    case LOCKER_TEXT_STEP_TEXT:
        if (ev_cmn_exec_mcd(obj)) obj->step++;
        break;
    case LOCKER_TEXT_STEP_KEY:
        miscItemmenuEraseItemByKind(ITEM_KEY_ROCKER106);
        rtv = 1;
        break;
    }
    return rtv;
}

static int ev_home0_ie01_Msg_124b_end(sfObj *obj) { return 1; }
// XBOX 0x000e59e0 PC 0x004e29c0
static int ev_home0_ie01_Msg_124c_trgchk(sfObj *obj) { return EVENT_FLAG_CHECK(EVENT_LOCKER_OPEN) != 0; }

// XBOX 0x000e59f0 PC 0x004e29d0
static int ev_home0_ie07_Msg_130_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EVENT_FLAG_ON(EVENT_FLAT202_RINGS);
    return 1;
}

// XBOX 0x000e5a10 PC 0x004e29f0
static int ev_home0_ie07_Msg_after_130_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_FLAT202_CALLED) && !EVENT_FLAG_CHECK(EVENT_FLAT202_ANSWERED)) return ev_cmn_trgchk_mcd(obj);
    return 0;
}

// XBOX 0x000e5a30 PC 0x004e2a10
static int ev_home0_ie14_Msg_132_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) EVENT_FLAG_OFF(EVENT_FLAT202_BELL);
    return 1;
}

// XBOX 0x000e5a50 PC 0x004e2a30
static int ev_home0_ie17_135b_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_NO_LOOK_AT_KILLER);
    return 1;
}

/* the first look at the gun has a text of its own */
// XBOX 0x000e5a60 PC 0x004e2a40
static int ev_home0_ie06_gun_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (inst) {
        if (!EVENT_FLAG_CHECK(EVENT_IE06_GUN_LOOKED_AT)) {
            EventInstSetValAddr(inst, 0, MsgHome0_ie06_gun_1st);
            EVENT_FLAG_ON(EVENT_IE06_GUN_LOOKED_AT);
        } else {
            EventInstSetValAddr(inst, 0, MsgHome0_ie06_gun);
        }
    }
    return ev_cmn_init_mcd_val0(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
