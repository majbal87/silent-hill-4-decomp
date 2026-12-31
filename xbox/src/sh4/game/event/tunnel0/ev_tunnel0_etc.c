/* sh4/game/event/tunnel0/ev_tunnel0_etc.c: 3017: the end of the tunnel the first time, where Henry walks into the light: the subway comes next. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2b9f20, without the three numbers of sh4.h in front of them */
#include "ev_tunnel0.h"
#include "sys_apps.h"

// XBOX 0x000eaba0 PC 0x004e7b00
static int ev_tunnel0_gt01_first_exit_trgchk()
{
    if (EVENT_FLAG_CHECK(EVENT_TUNNEL_PASSED)) return 0;
    return 1;
}

// XBOX 0x000eabb0 PC 0x004e7b10
static int ev_tunnel0_gt01_first_exit_init(sfObj *obj)
{
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(int));
    return 1;
}

/* the picture goes white in 32 frames */
// XBOX 0x000eabd0 PC 0x004e7b30
static int ev_tunnel0_gt01_first_exit_exec(sfObj *obj)
{
    int *p;
    p = (int *)obj->work_pt0;
    *p += 4;
    sfFilterFadeWhite(*p);
    return *p == 0x80;
}

// XBOX 0x000eac00 PC 0x004e7b60
static int ev_tunnel0_gt01_first_exit_end()
{
    sgVec4 start_pos = { -9800.0f, 0.0f, -50.0f, 0.0f };
    GameSetNextStage(GAME_STAGE_SUBWAY, SCENE_SB01_ARRIVAL);
    PlayerSetNextStartPos(start_pos, 1.57f);
    EVENT_FLAG_ON(EVENT_TUNNEL_PASSED);
    return 1;
}
_EventDriver ev_tunnel0_gt01_first_exit = {
    3017, ev_tunnel0_gt01_first_exit_trgchk, ev_tunnel0_gt01_first_exit_init, ev_tunnel0_gt01_first_exit_exec, 0,
    ev_tunnel0_gt01_first_exit_end
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
