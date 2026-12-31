/* sh4/game/event/3ldk0/ev_3ldk0.c: what the events of Henry's flat do when the flat is entered, every frame, and when it is left. The events
   themselves are in the other files of this folder. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of text_event.c and of ev_3ldk0_demo.c: the files there that have them fill the sets the
                                           program has */
#include "ev_3ldk0.h"

// XBOX 0x000d5870 PC 0x004d2580
void ev_3ldk0_stage_init(void)
{
    ev_radio_clear();
    ev_radio_set_allpurpose_rand();

    /* The two bells and the voice at the front door (events 21, 30 and 3032, ev_3ldk0_etc.c) have not begun yet: so they come again at each visit to
       the flat, until Henry has looked through the peephole. */
    EVENT_FLAG_OFF(EVENT_BELL_BEGUN);
    EVENT_FLAG_OFF(EVENT_BELL2_BEGUN);
    EVENT_FLAG_OFF(EVENT_VOICE_BEGUN);
    ev_3ldk0_rl00_knock_clear();

    /* Where he came from, if not through a hole. The list of saved games shows it (EventMiscReturnTo3ldkStatus). */
    if (gamew.prev_stage != GAME_STAGE_DUMMY && gamew.prev_stage != GAME_STAGE_TUNNEL) {
        hr3ldk_another_data.stage = gamew.prev_stage;
        hr3ldk_another_data.scene = gamew.prev_scene;
    }

    ev_3ldk0_first5_msg_init();
}

// XBOX 0x000d58c0 PC 0x004d25d0
void ev_3ldk0_stage_main(void) { ev_radio_waittimer_update(); }

/* The flag is set by ev_tunnel0_init_common. */
// XBOX 0x000d58d0 PC 0x004d25e0
void ev_3ldk0_stage_end(void) { EVENT_FLAG_OFF(EVENT_CAME_THROUGH_HOLE); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
