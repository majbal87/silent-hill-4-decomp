/* sh4/game/gamemain/access_data/doorfunc/doorfunc_rl.c: the four doors between the living room of room 302 and its other rooms. The living room is
   scene 1; the developers' names count from 0 (RL00). The functions are asked from both sides of a door. They return 1 if Henry may go through, -1
   if not. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c47b8, without the three numbers of sh4.h in front of them */
#include "gamemain.h"
#include "game_event.h"

#define EVENT_BEDROOM_SOUND     1502            /* event 64, a sound in the bedroom in the prologue */

static _EventDriver message_door = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_HardClose } };

static void hardclose_door(int scene_no)
{
    DoorSeCallKeyLock(scene_no, gamew.player_touch_door_no);
    EventDriverWakeUpEventText(&message_door, 0);
}

/* The bedroom. In the prologue it opens after a sound (event 64), later it is shut once more, from the waking of event 164 until the sound of event
   165, which waits for him at a place in the bedroom. It gives no message. */
// XBOX 0x000ff2f0 PC 0x004fcfa0
int DoorCheckAtRL00Door01(void)
{
    if (!StageInfoIsAfterPrologue()) {
        if (!EVENT_FLAG_CHECK(EVENT_BEDROOM_SOUND)) return -1;
    } else {
        if (EVENT_FLAG_CHECK(EVENT_WAKE_DEMO_164) && !EVENT_FLAG_CHECK(EVENT_RADIO_NOISE_ONLY)) return -1;
    }
    return 1;
}

/* The bathroom: shut tight in the prologue. */
// XBOX 0x000ff320 PC 0x004fcfd0
int DoorCheckAtRL00Door02(int scene_no)
{
    if (StageInfoIsAfterPrologue()) return 1;
    hardclose_door(scene_no);
    return -1;
}

/* The same for the store room. In the program the two are one function. */
// XBOX 0x000ff320 PC 0x004fcfd0
int DoorCheckAtRL00Door03(int scene_no)
{
    if (StageInfoIsAfterPrologue()) return 1;
    hardclose_door(scene_no);
    return -1;
}

/* the room behind the wall */
// XBOX 0x000ff360 PC 0x004fd010
int DoorCheckAtRL00Door04(void)
{
    int rtv = -1;
    if (EVENT_FLAG_CHECK(EVENT_PICK_OF_HOPE_USED)) rtv = 1;
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
