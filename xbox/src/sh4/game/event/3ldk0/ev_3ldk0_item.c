/* sh4/game/event/3ldk0/ev_3ldk0_item.c: the items and papers that lie about in Henry's flat. Each event shows a message program (msg_ev_3ldk0.c),
   which gives the item. Names without a room are ours: the prototype's program does not have these events, but its debug data still names them,
   as ev_3ldk0_rl00_093, ..._142_0502 and so on. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2ac41c, without the three numbers of sh4.h in front of them */
#include "ev_3ldk0.h"

_EventDriver ev_3ldk0_rl00_069 = EV_ITEM(69, Msg3ldk0_069);
_EventDriver ev_3ldk0_rl00_070 = EV_ITEM(70, Msg3ldk0_070);
_EventDriver ev_3ldk0_rl02_006 = EV_ITEM(6, Msg3ldk0_006);

// XBOX 0x000d9870 PC 0x004d66b0
static int ev_3ldk0_rl00_078_trgchk(sfObj *obj) { return gamew.real_scene != RL_MAP_LIVING_DAYTIME; }
_EventDriver ev_3ldk0_rl00_078 = { 78, ev_3ldk0_rl00_078_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_078 } };
_EventDriver ev_3ldk0_093 = { 93, trgchk_fridge_is_open, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_093 } };
_EventDriver ev_3ldk0_088 = EV_ITEM(88, Msg3ldk0_088);
_EventDriver ev_3ldk0_108 = EV_ITEM(108, Msg3ldk0_108);
_EventDriver ev_3ldk0_rl00_109 = EV_ITEM(109, Msg3ldk0_109);
_EventDriver ev_3ldk0_rl00_fridge_wine = {
    0, trgchk_fridge_is_open, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetWine }
};
// XBOX 0x000d9880 PC 0x004d66c0
static int ev_3ldk0_142_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_1); }
_EventDriver ev_3ldk0_142 = { 142, ev_3ldk0_142_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_142 } };
// XBOX 0x000d9890 PC 0x004d66d0
static int ev_3ldk0_3069_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_2); }
_EventDriver ev_3ldk0_3069 = { 3069, ev_3ldk0_3069_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_3069 } };
// XBOX 0x000d98a0 PC 0x004d66e0
static int ev_3ldk0_3070_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_3); }
_EventDriver ev_3ldk0_3070 = { 3070, ev_3ldk0_3070_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_3070 } };
// XBOX 0x000d98b0 PC 0x004d66f0
static int ev_3ldk0_3071_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_4); }
_EventDriver ev_3ldk0_3071 = { 3071, ev_3ldk0_3071_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_3071 } };
// XBOX 0x000d98c0 PC 0x004d6700
static int ev_3ldk0_3072_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_5); }
_EventDriver ev_3ldk0_3072 = { 3072, ev_3ldk0_3072_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_3072 } };
// XBOX 0x000d98d0 PC 0x004d6710
static int ev_3ldk0_3073_trgchk(sfObj *obj) { return ev_cmn_redpaper_is_disp_ok(RED_PAPER_6); }
_EventDriver ev_3ldk0_3073 = { 3073, ev_3ldk0_3073_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)Msg3ldk0_3073 } };
_EventDriver ev_3ldk0_rl01_143 = EV_ITEM(143, Msg3ldk0_143);
_EventDriver ev_3ldk0_147 = EV_ITEM(147, Msg3ldk0_147);
_EventDriver ev_3ldk0_rl00_147_card = EV_ITEM(3099, Msg3ldk0_147_card);
_EventDriver ev_3ldk0_rl00_166 = EV_ITEM(166, Msg3ldk0_166);
_EventDriver ev_3ldk0_167 = EV_ITEM(167, Msg3ldk0_167);
_EventDriver ev_3ldk0_3088 = EV_ITEM(3088, Msg3ldk0_3088);
_EventDriver ev_3ldk0_3089 = EV_ITEM(3089, Msg3ldk0_3089);
_EventDriver ev_3ldk0_rl03_196_memo = EV_ITEM(3105, Msg3ldk0_196);
_EventDriver ev_3ldk0_rl04_199 = EV_ITEM(199, Msg3ldk0_199);
_EventDriver ev_3ldk0_rl00_2211 = EV_ITEM(2211, Msg3ldk0_2211);
_EventDriver ev_3ldk0_2310 = EV_ITEM(2310, Msg3ldk0_2310);
_EventDriver ev_3ldk0_2219 = EV_ITEM(2219, Msg3ldk0_2219);
_EventDriver ev_3ldk0_2320 = EV_ITEM(2320, Msg3ldk0_2320);
_EventDriver ev_3ldk0_1331 = EV_ITEM(1331, Msg3ldk0_1331);
_EventDriver ev_3ldk0_1335 = EV_ITEM(1335, Msg3ldk0_1335);
_EventDriver ev_3ldk0_1336 = EV_ITEM(1336, Msg3ldk0_1336);
_EventDriver ev_3ldk0_1333 = EV_ITEM(1333, Msg3ldk0_1333);
_EventDriver ev_3ldk0_rl00_fridge_drink = {
    0, trgchk_fridge_is_open, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_QustionGetHealthDrink }
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
