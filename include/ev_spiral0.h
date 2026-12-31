/* sh4/game/event/spiral0: the events of the spiral stairs between the worlds of the second half: the doors of its floors, and what floats there.
   Where they stand: objs/scene_obj_data_spiral.c. How an event works: game_event.h. */
#ifndef EV_SPIRAL0_H
#define EV_SPIRAL0_H
#include "game_event.h"

/* ev_spiral0_demo.c */
extern _EventDriver ev_spiral0_st07_2705;
/* ev_spiral0_etc.c */
extern _EventDriver ev_spiral0_door, ev_spiral0_door_boss, ev_spiral0_elevator, ev_spiral0_elevator_non_eileen, ev_spiral0_st02_under_unlock,
                    ev_spiral0_st02_under_door, ev_spiral0_1400, ev_spiral0_st07_door_open;
void EvGotoSpiral(void);                        /* from another world into the stairs */
/* ev_spiral0_setbg.c */
void ST00ControlSet(sfObj *obj);                /* puts the bodies that float in this scene into it, once */
/* msg_ev_spiral0.c */
extern unsigned int MsgSpiral0_1400[], MsgSpiral0_st07_OpenKey[], MsgSpiral0_st07_SealDoor[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
