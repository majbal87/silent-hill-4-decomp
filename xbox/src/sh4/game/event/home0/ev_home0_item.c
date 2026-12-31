/* sh4/game/event/home0/ev_home0_item.c: the things that lie about in the apartments world, and the doors that a key opens.
   Without a place of their own, because the linker made them one with equal functions: ev_home0_ie05_submachinegun_trgchk (one with the past's,
   0xe5840), ev_3ldk0_rl02_trgchk_walldepth (one with others that return 1, 0xf1bd0). */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b5414, without the three numbers of sh4.h in front of them */
#include "ev_home0.h"
#include "sys_storage_mc.h"

static int ev_home0_ie01_041_getdoll_trgchk(sfObj *obj);
static int ev_home0_ie09_Msg_126c_trgchk(sfObj *obj);
static int ev_home0_ie05_submachinegun_trgchk(sfObj *obj);
static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj);
/* a door that the key to all flats opens: event number, event flag; the key is kept. */
#define EV_MASTER_KEY(no, flag) { \
    no, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_not_erase_val1_val2, 0, 0, 0, \
    { (int)MsgHome0_use_master_key, ITEM_MASTER_KEY_TO_APART, flag } }
_EventDriver ev_home0_ie01_041_getdoll = {
    3043, ev_home0_ie01_041_getdoll_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_041 }
};
_EventDriver ev_home0_ie22_Msg_121 = EV_TEXT(121, MsgHome0_121_diary);
_EventDriver ev_home0_ie22_Msg_121_b = EV_ITEM(3042, MsgHome0_121_redpaper);
_EventDriver ev_home0_ie22_Msg_122_2 = EV_ITEM(3122, MsgHome0_122_2);
_EventDriver ev_home0_ie22_Msg_123_2 = EV_ITEM(3124, MsgHome0_123_2);
_EventDriver ev_home0_ie22_report = EV_ITEM(3202, MsgHome0_ie22_report);
_EventDriver ev_home0_ie09_Msg_126b = EV_ITEM(3048, MsgHome0_126b);
_EventDriver ev_home0_ie09_Msg_126c = {
    3049, ev_home0_ie09_Msg_126c_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgHome0_126c }
};
_EventDriver ev_home0_ie09_Msg_127 = EV_ITEM(127, MsgHome0_127a);
_EventDriver ev_home0_ie09_Msg_128 = EV_TEXT(128, MsgHome0_128);
_EventDriver ev_home0_ie18_Msg_137 = EV_ITEM(137, MsgHome0_137);
_EventDriver ev_home0_ie05_Msg_139b_2 = EV_ITEM(3127, MsgHome0_139b_2);
_EventDriver ev_home0_ie13_Msg_140a_2 = EV_ITEM(3129, MsgHome0_140a_2);
_EventDriver ev_home0_ie17_revolver = EV_ITEM(3168, MsgCommon_QuestionRevolver);
_EventDriver ev_home0_ie05_submachinegun = {
    3169, ev_home0_ie05_submachinegun_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QuestionSubMachineGun }
};
_EventDriver ev_3ldk0_rl02_get_spray = {
    0, ev_3ldk0_rl02_trgchk_walldepth, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetSpray }
};
_EventDriver ev_building0_GetPutter = EV_ITEM(0, MsgBuilding0_GetPutter);
_EventDriver ev_home0_ie24_key = {
    3170, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgHome0_use_key_with_doll, ITEM_KEY_WITH_DOLL, EVENT_DOOR_20_OPEN }
};
_EventDriver ev_home0_ie09_key = {
    3171, ev_cmn_trgchk_unlock_val2, ev_cmn_init_unlock_val0, ev_cmn_exec_unlock_val1_val2, 0, 0, 0,
    { (int)MsgHome0_use_key_of_superintendant, ITEM_KEY_OF_SUPERINTENDANT, EVENT_IE_DOOR3_UNLOCKED }
};
_EventDriver ev_home0_iexx_key_1 = EV_MASTER_KEY(3172, EVENT_IE_DOOR1_UNLOCKED);
_EventDriver ev_home0_iexx_key_2 = EV_MASTER_KEY(3173, EVENT_IE_DOOR2_UNLOCKED);
_EventDriver ev_home0_iexx_key_6 = EV_MASTER_KEY(3174, EVENT_IE_DOOR6_UNLOCKED);
_EventDriver ev_home0_iexx_key_7 = EV_MASTER_KEY(3175, EVENT_IE_DOOR7_UNLOCKED);
_EventDriver ev_home0_iexx_key_8 = EV_MASTER_KEY(3176, EVENT_IE_DOOR8_UNLOCKED);
_EventDriver ev_home0_iexx_key_9 = EV_MASTER_KEY(3177, EVENT_IE_DOOR9_UNLOCKED);
_EventDriver ev_home0_iexx_key_10 = EV_MASTER_KEY(3178, EVENT_IE_DOOR10_UNLOCKED);
_EventDriver ev_home0_iexx_key_11 = EV_MASTER_KEY(3179, EVENT_IE_DOOR11_UNLOCKED);
_EventDriver ev_home0_iexx_key_12 = EV_MASTER_KEY(3180, EVENT_IE_DOOR12_UNLOCKED);
_EventDriver ev_home0_iexx_key_15 = EV_MASTER_KEY(3181, EVENT_IE_DOOR15_UNLOCKED);
_EventDriver ev_home0_iexx_key_16 = EV_MASTER_KEY(3182, EVENT_IE_DOOR16_UNLOCKED);
_EventDriver ev_home0_iexx_key_17 = EV_MASTER_KEY(3183, EVENT_IE_DOOR17_UNLOCKED);
_EventDriver ev_home0_iexx_key_18 = EV_MASTER_KEY(3184, EVENT_IE_DOOR18_UNLOCKED);
_EventDriver ev_home0_iexx_key_19 = EV_MASTER_KEY(3185, EVENT_IE_DOOR19_UNLOCKED);

// XBOX 0x000e5810 PC 0x004e2800
static int ev_home0_ie01_041_getdoll_trgchk(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_WALTER_HAS_SPOKEN) && EVENT_FLAG_CHECK(EVENT_DOLL_OFFERED) && !EVENT_FLAG_CHECK(EVENT_DOLL_TAKEN)) return 1;
    return 0;
}

// XBOX 0x000e5830 PC 0x004e2820
static int ev_home0_ie09_Msg_126c_trgchk(sfObj *obj) { return EVENT_FLAG_CHECK(EVENT_IE_RED_PAPER_TAKEN) != 0; }

/* the sub-machine gun lies there only for one who has had 90 points or more before, and not in a game with one weapon */
static int ev_home0_ie05_submachinegun_trgchk(sfObj *obj)
{
    int rtv = 0;
    if (McGetHiScore() >= 90) rtv = 1;
    if (McGetGameMode() == MC_GAME_ONE_WEAPON) rtv = 0;
    return rtv;
}

static int ev_3ldk0_rl02_trgchk_walldepth(sfObj *obj) { return 1; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
