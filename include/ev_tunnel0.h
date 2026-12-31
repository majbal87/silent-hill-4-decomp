/* sh4/game/event/tunnel0: the events of the tunnel behind the holes. Each of its eleven scenes belongs to one stage, 6 to 10 also to a scene of the
   spiral stairs (hole_ctrl.c), and is a demo of Henry crawling through it. Only the first time of all, in scene 1, the player crawls himself.
   How an event works: game_event.h. */
#ifndef EV_TUNNEL0_H
#define EV_TUNNEL0_H
#include "game_event.h"

/* ev_tunnel0_demo.c */
extern _EventDriver ev_tunnel0_gt01_camera_demo, ev_tunnel0_gt02_camera_demo, ev_tunnel0_gt03_camera_demo, ev_tunnel0_gt04_camera_demo,
                    ev_tunnel0_gt05_camera_demo, ev_tunnel0_gt06_camera_demo, ev_tunnel0_gt07_camera_demo, ev_tunnel0_gt08_camera_demo,
                    ev_tunnel0_gt09_camera_demo, ev_tunnel0_gt10_camera_demo, ev_tunnel0_gt11_camera_demo;
/* ev_tunnel0_etc.c */
extern _EventDriver ev_tunnel0_gt01_first_exit;
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
