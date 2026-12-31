/* sh4/game/event/building0: the events of the building world: the lift, the clock, the lock with numbers, the four things that must be
   brought back, the texts. Where they stand: objs/scene_obj_data_building.c. How an event works: game_event.h. bd12 is scene 12, and the digits after
   it are the event's number.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data and its
   list of relocations) unless docs/our-names.tsv lists them. */
#ifndef EV_BUILDING0_H
#define EV_BUILDING0_H
#include "game_event.h"
#include "sg_math.h"
#include "sys_sound.h"

/* ---------------------------------------------------------------- bd18_shadow.c */

void bd18ShadowControl(sfObj *obj);             /* the function of an object of scene 18 */

/* ---------------------------------------------------------------- ev_building0_etc.c. init, exec, draw, end: for the scenes' tables of objects */

int ev_building0_stage_init(void);
/* the lift, of which there are two (sfObj.kind), each with three floors */
extern const int ev_building0_elvflag[2][3];    /* the event flags that say on which floor it stands */
int ev_building0_bd12_elv_init(sfObj *obj);
int ev_building0_bd12_elv_exec(sfObj *obj);
int ev_building0_bd12_elv_draw(sfObj *obj);
int ev_building0_bd12_elv_end(sfObj *obj);
int ev_building0_bd12_elv_select_floor(int no, int floor);      /* it goes there. 0: it is there, or on its way */
int ev_building0_bd12_elv_set_floor(int no, int floor);         /* it is there at once */
int ev_building0_bd12_elvdoor_init(sfObj *obj);
int ev_building0_bd17_fan_init(sfObj *obj);
int ev_building0_bd17_fan_exec(sfObj *obj);
int ev_building0_bd17_fan_draw(sfObj *obj);
int ev_building0_bd17_fan_end(sfObj *obj);
/* the clock of scene 24: its hands ("hari": needle), its pendulum ("furi") and the rust ("sabi") it has until it goes */
int ev_building0_bd24_mhari_init(sfObj *obj);
int ev_building0_bd24_mhari_exec(sfObj *obj);
int ev_building0_bd24_mhari_draw(sfObj *obj);
int ev_building0_bd24_mhari_end(sfObj *obj);
int ev_building0_bd24_furi_init(sfObj *obj);
int ev_building0_bd24_furi_exec(sfObj *obj);
int ev_building0_bd24_furi_draw(sfObj *obj);
int ev_building0_bd24_furi_end(sfObj *obj);
int ev_building0_bd24_sabi_init(sfObj *obj);
int ev_building0_bd24_sabi_exec(sfObj *obj);
int ev_building0_bd24_sabi_draw(sfObj *obj);
int ev_building0_bd24_sabi_end(sfObj *obj);
int ev_building0_bd24_camera_func(sfObj *obj);
/* the four things, each shown when it is back in its place */
int ev_building0_bd07_candle_init(sfObj *obj);
int ev_building0_bd07_candle_exec(sfObj *obj);
int ev_building0_bd08_valley_init(sfObj *obj);  /* the volleyball; "valley" is the developers' */
int ev_building0_bd08_valley_exec(sfObj *obj);
int ev_building0_bd23_cat_init(sfObj *obj);
int ev_building0_bd23_cat_exec(sfObj *obj);
int ev_building0_bd14_ball_init(sfObj *obj);
int ev_building0_bd14_ball_exec(sfObj *obj);
int ev_building0_bd20_kami_init(sfObj *obj);    /* "kami": paper */
int ev_building0_bd11_dropliquid_init(sfObj *obj);
int ev_building0_bd16_plate_of_chaos_init(sfObj *obj);
int ev_building0_bd16_plate_of_chaos_exec(sfObj *obj);

/* ---------------------------------------------------------------- ev_building0_item.c */

int ev_building0_bd16_2253_checkfunc(void *obj);        /* _ObjHitData.check_func */

/* ---------------------------------------------------------------- the events */

extern _EventDriver ev_building0_bd18_111, ev_building0_bd01_035, ev_building0_bd12_036, ev_building0_bd15_037, ev_building0_bd04_048,
                    ev_building0_bd03_2703, ev_building0_bd24_2246, ev_building0_bd_null, ev_building0_bd_2245,
                    ev_building0_bd20_2249_03, ev_building0_bd20_2249_01, ev_building0_bd20_2249_02, ev_building0_bd16_2251,
                    ev_building0_password_2235, ev_building0_password_2248, ev_building0_bd07_2231_1_A, ev_building0_bd07_2231_1_B,
                    ev_building0_bd07_2231_2, ev_building0_bd24_2232, ev_building0_bd08_2233, ev_building0_bd14_2234,
                    ev_building0_bd14_2247, ev_building0_bd03_2236, ev_building0_bd03_2237, ev_building0_bd03_2238,
                    ev_building0_bd03_2239, ev_building0_bd03_2240, ev_building0_bd16_2253, ev_building0_GetDriver,
                    ev_building0_GetSpoon, ev_building0_GetMidMashy, ev_building0_GetMashy, ev_building0_GetMashyNiblick,
                    ev_building0_GetPitcher, ev_building0_GetPitchingWedge, ev_building0_GetSandWedge, ev_water0_mz13_metal_bat,
                    ev_3ldk0_rl02_get_scoop, ev_hospital0_GetRustyHatchet, ev_building0_bd12_elv, ev_building0_bd16_251_01,
                    ev_building0_bd27_251_02, ev_building0_bd27_251_03, ev_building0_bd24_2230, ev_building0_bd07_2241,
                    ev_building0_bd08_2242, ev_building0_bd23_2243, ev_building0_bd14_2244, ev_building0_msg_2564,
                    ev_building0_bd20_2249_04, ev_building0_bd16_2252, ev_building0_msg_1006_01, ev_building0_msg_1006_02,
                    ev_building0_msg_1006_03, ev_building0_msg_1006_04, ev_building0_msg_1006_05, ev_building0_msg_1006_06,
                    ev_building0_msg_1006_07, ev_building0_msg_1007_01, ev_building0_msg_1007_02, ev_building0_msg_1007_03,
                    ev_building0_msg_1007_04, ev_building0_msg_1007_05, ev_building0_msg_1007_06, ev_building0_msg_1015_01,
                    ev_building0_msg_1015_02, ev_building0_msg_1015_03, ev_building0_msg_1015_04, ev_building0_msg_1016_01,
                    ev_building0_msg_1016_02, ev_building0_msg_1016_03, ev_building0_msg_1016_04, ev_building0_msg_1016_05,
                    ev_building0_msg_1016_06, ev_building0_msg_1016_07, ev_building0_msg_1016_08;

/* ---------------------------------------------------------------- msg_ev_building0.c: the message programs */

extern unsigned int MsgBuilding0_elv[], MsgBuilding0_elv_notmove[], MsgBuilding0_elv_notopen[], MsgBuilding0_251_01[],
                    MsgBuilding0_251_02[], MsgBuilding0_251_03[], MsgBuilding0_2231_00[], MsgBuilding0_2231_01[], MsgBuilding0_2231_02[],
                    MsgBuilding0_2232[], MsgBuilding0_2234[], MsgBuilding0_2247[], MsgBuilding0_2230[], MsgBuilding0_2240[],
                    MsgBuilding0_2236[], MsgBuilding0_2237[], MsgBuilding0_2238[], MsgBuilding0_2239[], MsgBuilding0_2241[],
                    MsgBuilding0_2242[], MsgBuilding0_2243[], MsgBuilding0_2244[], MsgBuilding0_2564[], MsgBuilding0_2249[],
                    MsgBuilding0_2252[], MsgBuilding0_2253[], MsgBuilding0_1006_01[], MsgBuilding0_1006_02[], MsgBuilding0_1006_03[],
                    MsgBuilding0_1006_04[], MsgBuilding0_1006_05[], MsgBuilding0_1006_06[], MsgBuilding0_1006_07[],
                    MsgBuilding0_1007_01[], MsgBuilding0_1007_02[], MsgBuilding0_1007_03[], MsgBuilding0_1007_04[],
                    MsgBuilding0_1007_05[], MsgBuilding0_1007_06[], MsgBuilding0_1015_01[], MsgBuilding0_1015_02[],
                    MsgBuilding0_1015_03[], MsgBuilding0_1015_04[], MsgBuilding0_1016_01[], MsgBuilding0_1016_02[],
                    MsgBuilding0_1016_03[], MsgBuilding0_1016_04[], MsgBuilding0_1016_05[], MsgBuilding0_1016_06[],
                    MsgBuilding0_1016_07[], MsgBuilding0_1016_08[], MsgBuilding0_GetDriver[], MsgBuilding0_GetSpoon[],
                    MsgBuilding0_GetMidMashy[], MsgBuilding0_GetMashy[], MsgBuilding0_GetMashyNiblick[], MsgBuilding0_GetPitcher[],
                    MsgBuilding0_GetPitchingWedge[], MsgBuilding0_GetSandWedge[], Msg3ldk0_QustionGetScoop[],
                    MsgHospital0_GetRustyHatchet[], MsgBuilding0_msg_456_05[], MsgBuilding0_msg_475_03[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
