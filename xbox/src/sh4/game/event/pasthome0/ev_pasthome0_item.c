/* sh4/game/event/pasthome0/ev_pasthome0_item.c: the things that lie about in the past's apartments world.
   Without a place of their own, because the linker made them one with equal functions: ev_3ldk0_rl02_trgchk_walldepth (returns 1, 0xf1bd0),
   ev_pasthome0_get_uniform_trgchk (one with ev_get_uniform_trgchk). */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b87c0, without the three numbers of sh4.h in front of them */
#include "ev_pasthome0.h"
#include "sys_storage_mc.h"

static int ev_pasthome0_cm09_58_Item_end(sfObj *obj);
static int ev_pasthome0_cm05_submachinegun_trgchk(sfObj *obj);
static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj);
static int ev_pasthome0_get_uniform_trgchk(sfObj *obj);
_EventDriver ev_pasthome0_cm21_193b = EV_ITEM(3084, MsgPasthome0_193);
_EventDriver ev_pasthome0_cm21_194_03 = EV_ITEM(194, MsgPasthome0_194_03);
_EventDriver ev_pasthome0_cm09_58_Item = {
    0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, ev_pasthome0_cm09_58_Item_end, 0, { (int)MsgPasthome0_58_Item }
};
_EventDriver ev_pasthome0_cm17_revolver = EV_ITEM(3168, MsgCommon_QuestionRevolver);
_EventDriver ev_pasthome0_cm05_submachinegun = {
    3169, ev_pasthome0_cm05_submachinegun_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionSubMachineGun }
};
_EventDriver ev_ph_rl02_get_spray = {
    0, ev_3ldk0_rl02_trgchk_walldepth, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetSpray }
};
_EventDriver ev_cm_GetPutter = EV_ITEM(0, MsgCM_GetPutter);
_EventDriver ev_pasthome0_cm25_2321 = EV_ITEM(2321, MsgPasthome0_195_01);
_EventDriver ev_pasthome0_cm25_2322 = EV_ITEM(2322, MsgPasthome0_195_02);
_EventDriver ev_pasthome0_cm25_2324 = EV_ITEM(2324, MsgPasthome0_195_03);
_EventDriver ev_pasthome0_cm25_2325 = EV_ITEM(2325, MsgPasthome0_195_04);
_EventDriver ev_pasthome0_get_uniform = {
    3201, ev_pasthome0_get_uniform_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgPasthome0_get_uniform }
};

// XBOX 0x000e9d60 PC 0x004e6ce0
static int ev_pasthome0_cm09_58_Item_end(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_CM_CORD_GIVEN);
    GameSetContinue();
    return 1;
}

/* the sub-machine gun lies there only for one who has had 90 points or more before, and not in a game with one weapon */
// XBOX 0x000e5840 PC 0x004e6d00
static int ev_pasthome0_cm05_submachinegun_trgchk(sfObj *obj)
{
    int rtv = 0;
    if (McGetHiScore() >= 90) rtv = 1;
    if (McGetGameMode() == MC_GAME_ONE_WEAPON) rtv = 0;
    return rtv;
}

static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj) { return 1; }

// XBOX 0x000e9d80 PC 0x004e6d30
int ev_get_uniform_trgchk(sfObj *obj)
{
    int ending;
    ending = McGetEndingInfo();
    if (!(ending & (ENDING_ESCAPE | ENDING_MOTHER))) return 0;
    if (McGetEileenDressAvailable()) return 0;
    return 1;
}

static int ev_pasthome0_get_uniform_trgchk(sfObj *obj) { return ev_get_uniform_trgchk(obj); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
