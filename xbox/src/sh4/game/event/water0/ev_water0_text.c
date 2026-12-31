/* sh4/game/event/water0/ev_water0_text.c: what can be read or looked at in the water prison. */
#include "ev_water0.h"

_EventDriver ev_water0_mz05_266 = EV_TEXT(0, MsgWater0_266);
_EventDriver ev_water0_mz08_267 = EV_TEXT(0, MsgWater0_267);
_EventDriver ev_water0_mz12_268 = EV_TEXT(0, MsgWater0_268);
_EventDriver ev_water0_mz16_269 = EV_TEXT(0, MsgWater0_269);
_EventDriver ev_water0_mz17_270 = EV_TEXT(0, MsgWater0_270);
_EventDriver ev_water0_mz22_271 = EV_TEXT(0, MsgWater0_271);
_EventDriver ev_water0_mz24_273 = EV_TEXT(0, MsgWater0_273);
_EventDriver ev_water0_mz26_274 = EV_TEXT(0, MsgWater0_274);
_EventDriver ev_water0_mz27_275 = EV_TEXT(0, MsgWater0_275);
_EventDriver ev_water0_mz30_276 = EV_TEXT(0, MsgWater0_276);
_EventDriver ev_water0_mz38_password = EV_TEXT(225, MsgWater0_281_01);      /* not used: the lock is ev_water0_password (ev_water0_etc.c) */
_EventDriver ev_water0_locked = EV_TEXT(0, MsgWater0_Locked);                /* a locked cell (doorfunc_mz.c) */

/* Scenes 41 and 42: is the generator working? What Henry says of it and of the transformer depends on whether the water wheel turns. */
// XBOX 0x000ee710 PC 0x004eb660
static int ev_mz41_dynamo_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (inst) {
        if (GameWaterIsWaterTurbineOk()) EventInstSetValAddr(inst, 0, MsgWater0_282_01);
        else EventInstSetValAddr(inst, 0, MsgWater0_282_02);
    }
    ev_cmn_init_mcd_val0(obj);
    return 1;
}
_EventDriver ev_water0_mz41_dynamo = { 0, ev_cmn_trgchk_mcd, ev_mz41_dynamo_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_282_02 } };
_EventDriver ev_water0_mz42_dynamo = { 0, ev_cmn_trgchk_mcd, ev_mz41_dynamo_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_282_02 } };

// XBOX 0x000ee760 PC 0x004eb6b0
static int ev_mz41_transformer_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    if (inst) {
        if (GameWaterIsWaterTurbineOk()) EventInstSetValAddr(inst, 0, MsgWater0_282_03);
        else EventInstSetValAddr(inst, 0, MsgWater0_282_04);
    }
    ev_cmn_init_mcd_val0(obj);
    return 1;
}
_EventDriver ev_water0_mz41_transformer = {
    0, ev_cmn_trgchk_mcd, ev_mz41_transformer_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_282_04 }
};
_EventDriver ev_water0_mz42_transformer = {
    0, ev_cmn_trgchk_mcd, ev_mz41_transformer_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_282_04 }
};
_EventDriver ev_water0_mz16_bottle = EV_TEXT(0, MsgWater0_283);
_EventDriver ev_water0_mz22_shirt = EV_TEXT(0, MsgWater0_284);
_EventDriver ev_water0_mz38_door = EV_TEXT(0, MsgWater0_285);                /* not used: "There's a lock on it." */
_EventDriver ev_water0_mz41_door = EV_TEXT(0, MsgWater0_286);

/* "The handle is rusted over. I can't turn it.": the valves of scenes 13 and 23 in the second half of the game. Behind the lock the first visit ends
   (event 105), so the flag of the lock tells the second half. In the first half the same place has ev_water0_valve (ev_water0_etc.c). */
// XBOX 0x000ee7b0 PC 0x004eb700
static int ev_water0_valve_not_move_trgchk() { return EVENT_FLAG_CHECK(EVENT_MZ_LOCK_SOLVED) != 0; }
_EventDriver ev_water0_valve_not_move = {
    0, ev_water0_valve_not_move_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_2301 }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
