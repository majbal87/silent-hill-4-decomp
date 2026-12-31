/* sh4/game/event/hospital0/ev_hospital0_item.c: the things that lie about in the hospital world.
   Without a place of its own: ev_3ldk0_trgchk_mcd_afterprologue (the linker made it one with others that return 1, 0xf1bd0). */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b72bc, without the three numbers of sh4.h in front of them */
#include "ev_hospital0.h"

static int ev_hospital0_hs14_161e_trgchk(sfObj *obj);
static int ev_hospital0_hs14_161e_end(sfObj *obj);
static int ev_3ldk0_trgchk_mcd_afterprologue(sfObj *obj);
static int ev_hs10_bullet_check(sfObj *obj);
/* the key in scene 14: when it is taken, the cage falls */
_EventDriver ev_hospital0_hs14_161e = {
    0, ev_hospital0_hs14_161e_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_hospital0_hs14_161e_end, 0, { (int)MsgHospital0_161e }
};
_EventDriver ev_hospital0_hs04_2291 = EV_ITEM(2291, MsgHospital0_2291);         /* in the prototype it stands among the building world's */
_EventDriver ev_3ldk0_rl02_get_cutter = {
    0, ev_3ldk0_trgchk_mcd_afterprologue, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetCutter }
};
_EventDriver ev_building0_GetMashyIron = EV_ITEM(0, MsgBuilding0_GetMashyIron);
_EventDriver ev_hs10_bullet = {
    0, ev_hs10_bullet_check, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetSilverBullet }
};

// XBOX 0x000e7940 PC 0x004e4820
static int ev_hospital0_hs14_161e_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_HS14_CAGE_FELL)) return 0;
    return 1;
}

// XBOX 0x000e7960 PC 0x004e4840
static int ev_hospital0_hs14_161e_end(sfObj *obj)
{
    if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) ev_hospital0_hs14_cage_fall_start(obj);
    return 1;
}

static int ev_3ldk0_trgchk_mcd_afterprologue(sfObj *obj) { return 1; }

// XBOX 0x000e7980 PC 0x004e4860
static int ev_hs10_bullet_check(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_LIBERATION_KEY_TAKEN)) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
