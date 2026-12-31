/* sh4/game/event/last0/ev_last0_text.c: the hole in scene 1 that leads into the ritual chamber: asks, then goes. */
#include "ev_last0.h"

static int ev_last0_ls01_goto_ls02_exec(sfObj *obj);
_EventDriver ev_last0_ls01_goto_ls02 = {
    3131, ev_cmn_trgchk_mcd, ev_cmn_init_mcd_val0, ev_last0_ls01_goto_ls02_exec, 0, 0, 0, { (int)MsgCommon_QustionEnterHole }
};
/* a question with text 4, a placeholder ("english dummy message. Is an item taken?"); nobody uses it.
   Not in the PS2 prototype. In the other levels such programs stand in a file msg_ev_<level>.c */
unsigned int MsgLast0_QustionGotoLs02[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SELECT, 4, MCD_ANSWER_0, MCD_GO_END, MCD_ANSWER_1, MCD_GO_END, MCD_LIST_END
};

// PC 0x004e4e10
static int ev_last0_ls01_goto_ls02_exec(sfObj *obj)
{
    if (ev_cmn_exec_mcd(obj)) {
        if (MessageCtrlDtSelectedAtLast() == MES_ANSWER_YES) GameSetNextScene(SCENE_LS02_CHAMBER);
        return 1;
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
