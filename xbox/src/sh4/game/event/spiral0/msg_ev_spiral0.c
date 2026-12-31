/* sh4/game/event/spiral0/msg_ev_spiral0.c: the message programs of the spiral stairs (see message_ctrl_dt.c). The words themselves are
   in the message packs: a number here is a place in a pack. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_spiral0.h"
#include "sys_sound.h"

/* the superintendent's diary, the page about the man with the coat */
unsigned int MsgSpiral0_1400[] = {
    MCD_FUNC_PACK, MES_PACK_MEMO, MCD_MSG_SUBTITLES, 144, MCD_GO_NEXT, MCD_MSG_MEMO_PICT, 145, 16, MCD_GO_NEXT, MCD_MSG_SUBTITLES, 146,
    MCD_FUNC_GET_ITEM, ITEM_SUPERINTENDANTS_DIARY_COUT, MCD_FUNC_CALL_DISP, (unsigned int)MessageCtrlDtDispFuncCallIgetSound,
    MCD_GO_END, MCD_LIST_END
};

/* the door of scene 7: open now, and before that, sealed */
static void MsgSpiral0_st07_OpenKey_se(void);
unsigned int MsgSpiral0_st07_OpenKey[] = {
    MCD_FUNC_PACK, MES_PACK_COMMON, MCD_MSG_SUBTITLES, 295, MCD_FUNC_CALL_DISP, (unsigned int)MsgSpiral0_st07_OpenKey_se, MCD_GO_END, MCD_LIST_END
};
unsigned int MsgSpiral0_st07_SealDoor[] = MSG_TEXT(MES_PACK_COMMON, 294);

/* the sound of a steel door that is unlocked, in the text's first frame */
// XBOX 0x000ea6b0 PC 0x004e7620
static void MsgSpiral0_st07_OpenKey_se(void)
{
    if (!MessageCtrlDtDispTimer()) sfSeCallEx(SE_STEEL_DOOR_UNLOCK, 1.0f, 0.0f, 0, 1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
