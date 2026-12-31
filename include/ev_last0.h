/* sh4/game/event/last0: the events of the last level: the ritual chamber (scene 2) and the way to it (scene 1). Where they stand:
   objs/scene_obj_data_laststage.c. How an event works: game_event.h. */
#ifndef EV_LAST0_H
#define EV_LAST0_H
#include "game_event.h"

/* ev_last0_demo.c */
extern _EventDriver ev_last0_ls01_218, ev_last0_ls02_050, ev_last0_ls02_2327, ev_last0_ls02_219, ev_last0_ls01_ending;
/* ev_last0_text.c */
extern _EventDriver ev_last0_ls01_goto_ls02;

/* ---------------------------------------------------------------- ev_last0_etc.c: the great wheel of thorns ("toge") in the ritual chamber; the demos
   use it too */

int ev_last0_ls02_toge_init(sfObj *obj);
int ev_last0_ls02_toge_exec(sfObj *obj);
int ev_last0_ls02_toge_draw(sfObj *obj);
int ev_last0_ls02_toge_end(sfObj *obj);
sfObj *ev_last0_ls02_toge_construct_for_demo(void);             /* its object for a demo */
void ev_last0_ls02_toge_destruct_for_demo(sfObj *obj);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
