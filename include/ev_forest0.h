/* sh4/game/event/forest0: the events of the forest world: Jasper, who stands at his stone and wants chocolate milk, the doll that is put together,
   the texts. Where they stand: objs/scene_obj_data_forest.c. How an event works: game_event.h.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data) unless
   docs/our-names.tsv lists them. */
#ifndef EV_FOREST0_H
#define EV_FOREST0_H
#include "game_event.h"
#include "eileen.h"
#include "game_effect.h"
#include "sf_geometry.h"
#include "sf_filter.h"
#include "sys_sound.h"

#define FR20_DOOR 19                            /* the door of scene 20 that opens at EVENT_JASPER_OVER */

/* ---------------------------------------------------------------- the events, file by file. The digits are the event's number, frNN the scene */

/* ev_forest0_demo.c */
extern _EventDriver ev_forest0_fr01_090, ev_forest0_fr06_jasper, ev_forest0_fr06_020, ev_forest0_fr06_022, ev_forest0_fr19_023,
                    ev_forest0_fr09_024, ev_forest0_fr09_jasper, ev_forest0_fr09_025, ev_forest0_fr09_025_action, ev_forest0_fr09_026,
                    ev_forest0_fr09_jasper2a, ev_forest0_fr09_jasper2b, ev_forest0_fr21_028, ev_forest0_fr17_095, ev_forest0_fr17_095_2,
                    ev_forest0_fr23_2269, ev_forest0_fr16_047, ev_forest0_fr06_2702;
/* ev_forest0_etc.c */
extern _EventDriver ev_forest0_fr17_095b, ev_forest0_027;
/* ev_forest0_item.c */
extern _EventDriver ev_forest0_fr09_025_GetShovel, ev_forest0_fr16_184, ev_forest0_fr20_097, ev_forest0_fr22_181, ev_forest0_fr19_2260,
                    ev_forest0_fr15_2263, ev_forest0_fr01_2264, ev_forest0_fr07_2265, ev_forest0_fr10_2266, ev_forest0_fr18_2267,
                    ev_forest0_GetPick, ev_forest0_fr23_708, ev_building0_GetSpadeMashy, ev_subway0_sb22_chain, ev_water0_mz13_chainsaw;
int ev_forest0_fr_Stickfire_trgchk(sfObj *obj);
/* ev_forest0_text.c */
extern _EventDriver ev_forest0_fr16_092, ev_forest0_fr17_094, ev_forest0_fr09_096, ev_forest0_fr22_182_01, ev_forest0_fr22_182_02,
                    ev_forest0_fr22_183, ev_forest0_fr22_185, ev_forest0_fr22_185_move, ev_forest0_fr19_247, ev_forest0_frxx_249,
                    ev_forest0_fr23_180, ev_forest0_fr20_098_msg, ev_forest0_fr07_thing, ev_forest0_candlestand, ev_forest0_fr23_2262,
                    ev_forest0_fr23_2268, ev_forest0_fr23_2268_01, ev_forest0_fr23_2268_02, ev_forest0_fr23_2268_03,
                    ev_forest0_fr23_2268_04, ev_forest0_fr23_2268_05, ev_forest0_fr20_2270, ev_forest0_fr20_2271, ev_forest0_msg_701_01,
                    ev_forest0_msg_701_02, ev_forest0_msg_701_03, ev_forest0_msg_701_0405, ev_forest0_msg_701_04, ev_forest0_msg_701_05,
                    ev_forest0_msg_701_06, ev_forest0_msg_701_07, ev_forest0_msg_702_01, ev_forest0_msg_702_02, ev_forest0_msg_709,
                    ev_forest0_msg_702_03, ev_forest0_msg_702_04, ev_forest0_msg_702_05, ev_forest0_msg_702_05_FirstTouch,
                    ev_forest0_msg_703_01, ev_forest0_msg_703_02, ev_forest0_msg_703_03, ev_forest0_msg_703_04, ev_forest0_msg_704_01,
                    ev_forest0_msg_712_01, ev_forest0_msg_712_02, ev_forest0_msg_712_03, ev_forest0_msg_712_04, ev_forest0_msg_712_05,
                    ev_forest0_msg_712_06, ev_forest0_msg_712_07, ev_forest0_msg_712_08, ev_forest0_msg_712_09, ev_forest0_msg_712_10,
                    ev_forest0_msg_712_11, ev_forest0_msg_712_12, ev_forest0_msg_712_13, ev_forest0_msg_712_14, ev_forest0_msg_712_lake,
                    ev_forest0_msg_712_18, ev_forest0_msg_712_19, ev_forest0_msg_712_20, ev_forest0_msg_712_21, ev_forest0_msg_806_01,
                    ev_forest0_msg_712_22, ev_forest0_msg_712_23, ev_forest0_msg_712_24, ev_forest0_msg_candle_stand;

/* ---------------------------------------------------------------- things in the scenes: functions of their objects (ev_forest0_etc.c, _item.c) */

/* the door of scene 20 that opens at EVENT_JASPER_OVER */
int ev_forest0_fr20_098_init(sfObj *obj);
int ev_forest0_fr20_098_exec(sfObj *obj);
int ev_forest0_fr20_098_draw(sfObj *obj);
int ev_forest0_fr20_098_end(sfObj *obj);
/* the medal in scene 22 */
int ev_forest0_fr22_medal_init(sfObj *obj);
int ev_forest0_fr22_medal_exec(sfObj *obj);
int ev_forest0_fr22_medal_draw(sfObj *obj);
int ev_forest0_fr22_medal_end(sfObj *obj);
/* the thing that falls down in scene 7 */
int ev_forest0_fr07_thing_fall_init(sfObj *obj);
int ev_forest0_fr07_thing_fall_start(sfObj *obj);       /* now it falls */
int ev_forest0_fr07_thing_fall_exec(sfObj *obj);
int ev_forest0_fr07_thing_fall_draw(sfObj *obj);
int ev_forest0_fr07_thing_fall_end(sfObj *obj);
/* the child, in scene 19 and on the second visit in scene 16 */
int ev_forest0_fr_child_init(sfObj *obj);
int ev_forest0_fr_child_exec(sfObj *obj);
int ev_forest0_fr_child_draw(sfObj *obj);
int ev_forest0_fr_child_end(sfObj *obj);
/* the picture in scene 13 swims while EVENT_FOREST_LOOP is set */
int ev_forest0_fr13_095b_efc_exec(sfObj *obj);
int ev_forest0_fr13_095b_efc_draw(sfObj *obj);
/* scene 23: the wheelchair; the doll ("dool" is the developers') that lies beside it after demo 2269; before that, what lies in the chair: the body
   and five parts (sfObj.kind) */
int ev_forest0_fr_wheelchair_init(sfObj *obj);
int ev_forest0_fr_wheelchair_exec(sfObj *obj);
int ev_forest0_fr_wheelchair_draw(sfObj *obj);
int ev_forest0_fr_wheelchair_end(sfObj *obj);
int ev_forest0_fr_dool_init(sfObj *obj);
int ev_forest0_fr_dool_exec(sfObj *obj);
int ev_forest0_fr_dool_draw(sfObj *obj);
int ev_forest0_fr_dool_end(sfObj *obj);
int ev_forest0_fr_doolparts_init(sfObj *obj);
int ev_forest0_fr_doolparts_draw(sfObj *obj);
/* Jasper in scene 20 */
int ev_forest0_fr20_walk_jasper_init(sfObj *obj);
int ev_forest0_fr20_walk_jasper_exec(sfObj *obj);
void ev_forest0_fr20_walk_jasper_evhit_init(sfObj *obj);
void walk_jasper_touch_memo(void);                      /* Henry has read the memo: Jasper says nothing any more */
/* a candle that burns */
int ev_forest0_CandleLight_init(sfObj *obj);
int ev_forest0_fr03_futa_init(sfObj *obj);              /* "futa": a lid */
int ev_forest0_dollget_evcamera_trgchk(sfObj *obj);     /* for a camera */
int ev_subway0_chain_chk(sfObj *obj);                   /* for a camera */
/* the chain that lies in scene 23 of the forest; "Sb22" is the developers' */
void Sb22ChainConstruct(sfObj *obj);
void Sb22ChainExec(sfObj *obj);
void Sb22ChainDraw(sfObj *obj);
void Sb22ChainDestruct(sfObj *obj);
int ev_chainsaw_trgchk(sfObj *obj);

/* ev_forest0_text.c */
void ev_forest0_fr23_180_MoveExecute(void);             /* called by a message: through door 21 */

/* ---------------------------------------------------------------- msg_ev_forest0.c */

extern unsigned int MsgForest0_025[], MsgForest0_091[], MsgForest0_092[], MsgForest0_094[], MsgForest0_095[], MsgForest0_096[],
                    MsgForest0_097[], MsgForest0_180[], MsgForest0_181[], MsgForest0_182_01[], MsgForest0_182_02[], MsgForest0_183[],
                    MsgForest0_184[], MsgForest0_185[], MsgForest0_247[], MsgForest0_249_01[], MsgForest0_249_02[], MsgForest0_249_03[],
                    MsgForest0_249_04[], MsgForest0_CandleStand[], MsgForest0_2260[], MsgForest0_2261[], MsgForest0_2262[],
                    MsgForest0_2263[], MsgForest0_2264[], MsgForest0_2265[], MsgForest0_2266[], MsgForest0_2267[], MsgForest0_2268_1[],
                    MsgForest0_2268_2[], MsgForest0_2268_3[], MsgForest0_2268_4[], MsgForest0_2268_5[], MsgForest0_2270[],
                    MsgForest0_2271[], MsgForest0_GetPick[], MsgForest0_701_01[], MsgForest0_701_02[], MsgForest0_701_03[],
                    MsgForest0_701_04[], MsgForest0_701_05[], MsgForest0_701_06[], MsgForest0_701_07[], MsgForest0_702_01[],
                    MsgForest0_702_02[], MsgForest0_708[], MsgForest0_709[], MsgForest0_702_03[], MsgForest0_702_04[],
                    MsgForest0_702_05[], MsgForest0_703_01[], MsgForest0_703_02[], MsgForest0_703_03[], MsgForest0_703_04[],
                    MsgForest0_704_01[], MsgForest0_712_01[], MsgForest0_712_02[], MsgForest0_712_03[], MsgForest0_712_04[],
                    MsgForest0_712_05[], MsgForest0_712_06[], MsgForest0_712_07[], MsgForest0_712_08[], MsgForest0_712_09[],
                    MsgForest0_712_10[], MsgForest0_712_11[], MsgForest0_712_12[], MsgForest0_712_13[], MsgForest0_712_14[],
                    MsgForest0_712_15[], MsgForest0_712_16[], MsgForest0_712_17[], MsgForest0_712_18[], MsgForest0_712_19[],
                    MsgForest0_712_20[], MsgForest0_712_21[], MsgForest0_712_22[], MsgForest0_712_23[], MsgForest0_712_24[],
                    MsgForest0_806_01[], MsgBuilding0_GetSpadeMashy[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
