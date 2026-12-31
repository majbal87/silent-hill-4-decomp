/* sh4/game/event/hospital0: the events of the hospital world. Where they stand: objs/scene_obj_data_hospital.c. How an event works: game_event.h.
   hs14 is scene 14, and the digits after it are the event's number; "eil" is Eileen.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data and its
   list of relocations) unless docs/our-names.tsv lists them. */
#ifndef EV_HOSPITAL0_H
#define EV_HOSPITAL0_H
#include "game_event.h"
#include "sg_math.h"
#include "sys_sound.h"

/* files of this world; the archive of scene n is FILE_HSnn (hs01.bin for scene 1) */
#define HOSPITAL_GLOBAL_EMT ARC(FILE_HSGB, 0)           /* the texture all rooms share */
#define HS_MAP_DOOR_LIFT 99                     /* the number that the way through the lift's door in scene 4 has on the map */

/* ---------------------------------------------------------------- ev_hospital0_etc.c. init, exec, draw, end: for the scenes' tables of objects */

/* "medal": Eileen herself in scene 10, until she comes along. "eye", "wig": the huge head of scene 20, its two eyes, which follow the player, and its
   hair */
int ev_hospital0_eil_medal_init(sfObj *obj);
int ev_hospital0_eil_medal_exec(sfObj *obj);
int ev_hospital0_eil_medal_draw(sfObj *obj);
int ev_hospital0_eil_medal_end(sfObj *obj);
int ev_hospital0_eil_eye_init(sfObj *obj);
int ev_hospital0_eil_eye_exec(sfObj *obj);
int ev_hospital0_eil_eye_draw(sfObj *obj);
int ev_hospital0_eil_eye_end(sfObj *obj);
int ev_hospital0_eil_wig_init(sfObj *obj);
int ev_hospital0_eil_wig_exec(sfObj *obj);
int ev_hospital0_eil_wig_draw(sfObj *obj);
int ev_hospital0_eil_wig_end(sfObj *obj);
int ev_hospital0_hs09_photo_init(sfObj *obj);   /* the photo of Eileen, on the wall and then on the floor */
int ev_hospital0_hs09_photo_exec(sfObj *obj);
int ev_hospital0_hs09_photo_draw(sfObj *obj);
int ev_hospital0_hs09_photo_end(sfObj *obj);
int ev_hospital0_hs13_ceiling_fall_init(sfObj *obj);            /* the ceiling full of spikes */
int ev_hospital0_hs13_ceiling_fall_exec(sfObj *obj);
int ev_hospital0_hs13_ceiling_fall_draw(sfObj *obj);
int ev_hospital0_hs13_ceiling_fall_end(sfObj *obj);
int ev_hospital0_hs14_cage_fall_init(sfObj *obj);               /* the cage that falls down once Henry has taken the key */
int ev_hospital0_hs14_cage_fall_start(sfObj *obj);
int ev_hospital0_hs14_cage_fall_exec(sfObj *obj);
int ev_hospital0_hs14_cage_fall_draw(sfObj *obj);
int ev_hospital0_hs14_cage_fall_end(sfObj *obj);
/* the sliding doors of the long corridor; sfObj.kind: which. The others find one with get_obj */
int ev_hospital0_hs32_door_init(sfObj *obj);
int ev_hospital0_hs32_door_exec(sfObj *obj);
int ev_hospital0_hs32_door_draw(sfObj *obj);
int ev_hospital0_hs32_door_end(sfObj *obj);
sfObj *ev_hospital0_hs32_door_get_obj(int door_num);    /* 0: there is none */
void ev_hospital0_hs32_door_open(sfObj *obj);
void ev_hospital0_hs32_door_close(sfObj *obj);
int ev_hospital0_hs32_is_door_open(sfObj *obj);
int ev_hospital0_hs32_is_door_close(sfObj *obj);
int ev_hospital0_hs21_chain_init(sfObj *obj);   /* a tray of wire mesh that hangs on a chain and swings */
int ev_hospital0_hs21_chain_exec(sfObj *obj);
int ev_hospital0_hs21_chain_draw(sfObj *obj);
int ev_hospital0_hs21_chain_end(sfObj *obj);
int ev_hospital0_hs04_elvdoor_init(sfObj *obj);                 /* the lift's door */
int ev_hospital0_hs04_elvdoor_exec(sfObj *obj);
int ev_hospital0_hs04_elvdoor_draw(sfObj *obj);
int ev_hospital0_hs04_elvdoor_end(sfObj *obj);
int ev_hospital0_hs28_corpse_init(sfObj *obj);
int ev_hospital0_hs28_corpse_exec(sfObj *obj);
int ev_hospital0_hs28_corpse_draw(sfObj *obj);
int ev_hospital0_hs28_corpse_end(sfObj *obj);
int ev_hospital0_hs11_rain_construct(sfObj *obj);

/* ---------------------------------------------------------------- the events */

extern _EventDriver ev_hospital0_hs01_155, ev_hospital0_hs10_044, ev_hospital0_hs10_156, ev_hospital0_hs06_163, ev_hospital0_hs06_163_msg,
    ev_hospital0_hs06_163_not_near, ev_hole_hospital0_hs06, ev_hospital0_hs06_045, ev_hospital0_hs04_2290, ev_hospital0_hs14_cage_door,
    ev_hospital0_hs14_cage_door_open, ev_hospital0_hs14_cage_door_access, ev_hospital0_fr32_159_5, ev_hospital0_fr32_159_5_2,
    ev_hospital0_hs04_elv_pass, ev_hospital0_hs14_161e, ev_3ldk0_rl02_get_cutter, ev_building0_GetMashyIron, ev_hs10_bullet,
    ev_hospital0_hs07_157, ev_hospital0_hs09_158, ev_hospital0_fr32_open_eileen_room, ev_hospital0_hs04_170, ev_hospital0_hs34_1201,
    ev_hospital0_msg_1202_01, ev_hospital0_msg_1202_03, ev_hospital0_msg_1203_01, ev_hospital0_msg_1203_02, ev_hospital0_msg_1203_03,
    ev_hospital0_msg_1204_01, ev_hospital0_msg_1204_02, ev_hospital0_msg_1205_01, ev_hospital0_msg_1206_01, ev_hospital0_msg_1206_02,
    ev_hospital0_msg_1206_03, ev_hospital0_msg_1206_04, ev_hospital0_msg_1207_01, ev_hospital0_msg_1207_02, ev_hospital0_msg_1207_03,
    ev_hospital0_msg_1207_04, ev_hospital0_msg_1207_05, ev_hospital0_msg_1207_06, ev_hospital0_msg_1207_07, ev_hospital0_msg_1207_08,
    ev_hospital0_msg_1207_09, ev_hospital0_msg_1207_10, ev_hospital0_msg_1207_11, ev_hospital0_msg_1207_12, ev_hospital0_msg_1207_13,
    ev_hospital0_msg_1207_14, ev_hospital0_msg_1207_15, ev_hospital0_msg_1207_16, ev_hospital0_msg_1207_17, ev_hospital0_msg_1207_18,
    ev_hospital0_msg_1207_19, ev_hospital0_msg_1207_20, ev_hospital0_msg_1207_21, ev_hospital0_msg_1207_22, ev_hospital0_msg_1207_23,
    ev_hospital0_hs04_2291;

/* ---------------------------------------------------------------- msg_ev_hospital0.c: the message programs */

extern unsigned int MsgHospital0_161e[], MsgHospital0_161e2[], MsgHospital0_442_03[], MsgHospital0_157[], MsgHospital0_158[],
                    MsgBuilding0_GetMashyIron[], MsgHospital0_1201[], MsgHospital0_1202_01[], MsgHospital0_1202_02[],
                    MsgHospital0_1202_03[], MsgHospital0_1202_04[], MsgHospital0_1203_01[], MsgHospital0_1203_02[],
                    MsgHospital0_1203_03[], MsgHospital0_1204_01[], MsgHospital0_1204_02[], MsgHospital0_1205_01[],
                    MsgHospital0_1206_01[], MsgHospital0_1206_02[], MsgHospital0_1206_03[], MsgHospital0_1206_04[],
                    MsgHospital0_1207_01[], MsgHospital0_1207_02[], MsgHospital0_1207_03[], MsgHospital0_1207_04[],
                    MsgHospital0_1207_05[], MsgHospital0_1207_06[], MsgHospital0_1207_07[], MsgHospital0_1207_08[],
                    MsgHospital0_1207_09[], MsgHospital0_1207_10[], MsgHospital0_1207_11[], MsgHospital0_1207_12[],
                    MsgHospital0_1207_13[], MsgHospital0_1207_14[], MsgHospital0_1207_15[], MsgHospital0_1207_16[],
                    MsgHospital0_1207_17[], MsgHospital0_1207_18[], MsgHospital0_1207_19[], MsgHospital0_1207_20[],
                    MsgHospital0_1207_21[], MsgHospital0_1207_22[], MsgHospital0_1207_23[], MsgHospital0_2291[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
