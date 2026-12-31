/* sh4/game/event/water0/ev_water0_item.c: the memos and items that lie about in the water prison, and the two doors there that need
   a key.

   Most are only a message program that also gives the item (EV_ITEM in game_event.h, msg_ev_water0.c). The scenes' lists start them; the number is for
   the event flags. The report on a floor is there three times, for the game's levels easy, normal and hard (LEVEL in the lists): one number. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2ba708, without the three numbers of sh4.h in front of them */
#include "ev_water0.h"

_EventDriver ev_water0_mz03_262 = EV_ITEM(227, MsgWater0_262);
_EventDriver ev_water0_mz03_263 = EV_ITEM(227, MsgWater0_263);
_EventDriver ev_water0_mz03_264 = EV_ITEM(227, MsgWater0_264);
_EventDriver ev_water0_mz13_277 = EV_ITEM(228, MsgWater0_277);
_EventDriver ev_water0_mz13_278 = EV_ITEM(228, MsgWater0_278);
_EventDriver ev_water0_mz13_279 = EV_ITEM(228, MsgWater0_279);
_EventDriver ev_water0_mz23_280 = EV_ITEM(229, MsgWater0_280);
_EventDriver ev_water0_mz24_272 = EV_ITEM(3208, MsgWater0_272);
_EventDriver ev_water0_mz39_2302 = EV_ITEM(2302, MsgWater0_2302);
_EventDriver ev_water0_mz16_2303 = EV_ITEM(2303, MsgWater0_2303);
_EventDriver ev_water0_mz13_brownjack = EV_ITEM(0, MsgCommon_QuestionBrownJack);            /* in scene 23, not 13 */
_EventDriver ev_water0_mz38_plate = EV_ITEM(2306, MsgWater0_plate);

/* door 42, from scene 32 to 42 */
_EventDriver ev_water_mz32_key = {
    3197, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgWater0_use_mz_generator_rooms_key, ITEM_UNDERGROUND_KEY, EVENT_MZ_DOOR42_UNLOCKED }
};

/* the key to door 2 */
static int ev_water0_mz32_upper_key_get_end();
_EventDriver ev_water0_mz32_upper_key_get = {
    3207, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_water0_mz32_upper_key_get_end, 0, { (int)MsgWater0_get_mz_upper_key }
};

// XBOX 0x000ed810 PC 0x004ea7c0
static int ev_water0_mz32_upper_key_get_end()
{
    EVENT_FLAG_ON(EVENT_MZ32_KEY_TAKEN);
    return 1;
}

/* door 2, from scene 34 to 31 */
_EventDriver ev_water_mz34_upper_key = {
    3206, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgWater0_use_mz_upper_key, ITEM_MZ_UPPER_KEY, EVENT_MZ_DOOR2_UNLOCKED }
};

_EventDriver ev_water0_mz01_804 = EV_ITEM(804, MsgWater0_804);
_EventDriver ev_water0_mz32_803 = EV_ITEM(803, MsgWater0_803);                       /* in scene 34, not 32 */
_EventDriver ev_water0_mz32_805 = EV_ITEM(805, MsgWater0_805);

/* The plate about the water wheel, when Henry looks at it again: only a text. */
// XBOX 0x000ed820 PC 0x004ea7d0
static int ev_water0_mz32_805_after_trgchk(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_MZ32_PLATE_READ)) return 0;
    return ev_cmn_trgchk_mcd(obj);
}

// XBOX 0x000ed840 PC 0x004ea7f0
static int ev_water0_mz32_805_after_init(sfObj *obj)
{
    _EventInst *inst;

    inst = EventObjEventinst(obj);
    EventInstSetSitRotMessage(inst, 1);
    return ev_cmn_init_mcd_val0(obj);
}
_EventDriver ev_water0_mz32_805_after = {
    0, ev_water0_mz32_805_after_trgchk, ev_water0_mz32_805_after_init, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgWater0_805_after }
};

/* the stun gun in scene 14. Whatever the function's name says, it does not ask how far the story is. */
int ev_3ldk0_trgchk_mcd_afterprologue() { return 1; }
_EventDriver ev_3ldk0_rl02_get_stungun = {
    0, ev_3ldk0_trgchk_mcd_afterprologue, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetStangun }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
