/* sh4/game/event/home0: the events of the apartments world. Where they stand: objs/scene_obj_data_home.c. How an event works: game_event.h. ie24 is
   scene 24, and the digits after it are the event's number.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data and its
   list of relocations) unless docs/our-names.tsv lists them. */
#ifndef EV_HOME0_H
#define EV_HOME0_H
#include "game_event.h"
#include "sg_math.h"
#include "sys_sound.h"

/* files of this world */
#define HOME_GLOBAL_EMT ARC(FILE_IEGB, 0)       /* the texture all rooms share */

/* ---------------------------------------------------------------- ev_home0_etc.c. init, exec, draw, end: for the scenes' tables of objects */

/* the red papers in the crack of door 21 of scene 24, which is the door of room 302 in this world; an object for each of the six */
int ev_home0_ie24_redpaper_init_0(sfObj *obj);
int ev_home0_ie24_redpaper_init_1(sfObj *obj);
int ev_home0_ie24_redpaper_init_2(sfObj *obj);
int ev_home0_ie24_redpaper_init_3(sfObj *obj);
int ev_home0_ie24_redpaper_init_4(sfObj *obj);
int ev_home0_ie24_redpaper_init_5(sfObj *obj);
int ev_home0_ie24_redpaper_exec(sfObj *obj);
int ev_home0_ie24_redpaper_draw(sfObj *obj);
int ev_home0_ie24_redpaper_end(sfObj *obj);
int ev_ie01_rocker_init(sfObj *obj);            /* the locker of scene 1; "rocker" is the developers' */
int ev_ie01_rocker_exec(sfObj *obj);
int ev_ie01_rocker_draw(sfObj *obj);
int ev_ie01_rocker_end(sfObj *obj);
int ev_ie05_refrigerator_init(sfObj *obj);      /* the refrigerator of scene 5 */
int ev_ie05_refrigerator_exec(sfObj *obj);
int ev_ie05_refrigerator_draw(sfObj *obj);
int ev_ie05_refrigerator_end(sfObj *obj);
void ev_home0_killer_init(sfObj *obj);          /* the killer in scene 17, who fades away when Henry comes near */
void ev_home0_killer_exec(sfObj *obj);
void ev_home0_killer_draw(sfObj *obj);
void ev_home0_killer_end(sfObj *obj);
int ev_ie24_footmark_init(sfObj *obj);          /* the footmarks of scene 24, seen when Henry comes with the key with the doll */
int ev_ie24_footmark_exec(sfObj *obj);
int ev_ie24_footmark_draw(sfObj *obj);
int ev_ie24_footmark_end(sfObj *obj);
/* for the scenes' cameras */
int ev_cam_ie01_man_trgchk(sfObj *obj);
int ev_cam_ie17_man_trgchk(sfObj *obj);
int ev_cam_126_127_trgchk(sfObj *obj);

/* ---------------------------------------------------------------- ev_home0_okimono.c: the telephone of scene 14 */

void ie14_tel_init(sfObj *obj);
void ie14_tel_exec(sfObj *obj);
void ie14_tel_draw(sfObj *obj);
void ie14_tel_end(sfObj *obj);

/* ---------------------------------------------------------------- the events */

extern _EventDriver ev_home0_ie24_040, ev_home0_ie01_killer, ev_home0_ie01_041, ev_home0_bell, ev_home0_ie20_042, ev_home0_ie24_2281,
                    ev_home0_ie24_141_2, ev_home0_ie24_141_3, ev_home0_ie24_141_4, ev_home0_ie24_141_5, ev_home0_ie24_141_6,
                    ev_home0_ie24_118_se, ev_home0_ie24_2280, ev_home0_ie24_144b, ev_home0_ie17_135, ev_home0_ie01_041_getdoll,
                    ev_home0_ie22_Msg_121, ev_home0_ie22_Msg_121_b, ev_home0_ie22_Msg_122_2, ev_home0_ie22_Msg_123_2,
                    ev_home0_ie22_report, ev_home0_ie09_Msg_126b, ev_home0_ie09_Msg_126c, ev_home0_ie09_Msg_127, ev_home0_ie09_Msg_128,
                    ev_home0_ie18_Msg_137, ev_home0_ie05_Msg_139b_2, ev_home0_ie13_Msg_140a_2, ev_home0_ie17_revolver,
                    ev_home0_ie05_submachinegun, ev_3ldk0_rl02_get_spray, ev_building0_GetPutter, ev_home0_ie24_key, ev_home0_ie09_key,
                    ev_home0_iexx_key_1, ev_home0_iexx_key_2, ev_home0_iexx_key_6, ev_home0_iexx_key_7, ev_home0_iexx_key_8,
                    ev_home0_iexx_key_9, ev_home0_iexx_key_10, ev_home0_iexx_key_11, ev_home0_iexx_key_12, ev_home0_iexx_key_15,
                    ev_home0_iexx_key_16, ev_home0_iexx_key_17, ev_home0_iexx_key_18, ev_home0_iexx_key_19, ev_home0_ie22_Msg_122,
                    ev_home0_ie22_Msg_122b, ev_home0_ie22_Msg_123, ev_home0_ie22_Msg_123b, ev_home0_ie01_Msg_124, ev_home0_ie01_Msg_124b,
                    ev_home0_ie01_Msg_124c, ev_home0_ie09_Msg_126, ev_home0_ie09_Msg_127b, ev_home0_ie09_Msg_127c,
                    ev_home0_ie09_Msg_127d, ev_home0_ie09_Msg_129, ev_home0_ie07_Msg_130, ev_home0_ie07_Msg_after_130,
                    ev_home0_ie14_Msg_132, ev_home0_ie14_Msg_133_0, ev_home0_ie14_Msg_133_1, ev_home0_ie14_Msg_133_2,
                    ev_home0_ie14_Msg_133_3, ev_home0_ie14_Msg_133_4, ev_home0_ie14_Msg_133_5, ev_home0_ie14_Msg_133_6,
                    ev_home0_ie14_Msg_133_7, ev_home0_ie14_Msg_133_8, ev_home0_ie14_Msg_133_9, ev_home0_ie14_Msg_133_10,
                    ev_home0_ie14_Msg_133_11, ev_home0_ie14_Msg_133_12, ev_home0_ie14_Msg_133_13, ev_home0_ie17_Msg_134,
                    ev_home0_ie12_Msg_136, ev_home0_ie05_Msg_139, ev_home0_ie05_Msg_139b, ev_home0_ie05_Msg_139c, ev_home0_ie13_Msg_140a,
                    ev_home0_ie13_Msg_140b, ev_home0_ie24_Msg_141, ev_home0_ie24_Msg_141b, ev_home0_ie24_Msg_141c,
                    ev_home0_ie24_Msg_141d, ev_home0_ie17_135b, ev_home0_ie22_porno, ev_home0_ie22_floor, ev_home0_ie22_desk,
                    ev_home0_ie03_doorplate, ev_home0_ie03_end, ev_home0_ie11_end, ev_home0_ie07_uniform, ev_home0_ie08_speeker,
                    ev_home0_ie08_turntable, ev_home0_ie08_rack, ev_home0_ie04_light, ev_home0_ie05_lamp, ev_home0_ie06_bookrack,
                    ev_home0_ie06_gun, ev_home0_ie06_target, ev_home0_ie18_console, ev_home0_ie18_tv, ev_home0_ie18_bookrack,
                    ev_home0_ie18_barbell, ev_home0_ie16_toys, ev_home0_ie16_bed, ev_home0_ie16_wall, ev_home0_ie19_kitchen,
                    ev_home0_ie13_bottle, ev_home0_ie13_bottle_floor, ev_home0_ie13_bottle_box, ev_home0_ie15_plate;

/* ---------------------------------------------------------------- msg_ev_home0.c: the message programs */

extern unsigned int MsgHome0_041[], MsgHome0_118[], MsgHome0_118_red[], MsgHome0_118_master_key[], MsgHome0_119[],
                    MsgHome0_119_addition[], MsgHome0_121_diary[], MsgHome0_121_redpaper[], MsgHome0_122[], MsgHome0_122_2[],
                    MsgHome0_122b[], MsgHome0_123[], MsgHome0_123_2[], MsgHome0_123b[], MsgHome0_124a[], MsgHome0_124b[],
                    MsgHome0_124c[], MsgHome0_126a[], MsgHome0_126b[], MsgHome0_126c[], MsgHome0_127a[], MsgHome0_127b[],
                    MsgHome0_127c[], MsgHome0_127d[], MsgHome0_128[], MsgHome0_129[], MsgHome0_130[], MsgHome0_after_130[],
                    MsgHome0_132[], MsgHome0_133_nurse[], MsgHome0_133_artist[], MsgHome0_133_porno[], MsgHome0_133_richard[],
                    MsgHome0_133_super[], MsgHome0_133_macho[], MsgHome0_133_slender[], MsgHome0_133_mature[], MsgHome0_133_whisky[],
                    MsgHome0_133_fat[], MsgHome0_133_elderlycouple[], MsgHome0_133_young[], MsgHome0_133_family[], MsgHome0_133_white[],
                    MsgHome0_134[], MsgHome0_136[], MsgHome0_137[], MsgHome0_139a[], MsgHome0_139b[], MsgHome0_139b_2[], MsgHome0_139c[],
                    MsgHome0_140a[], MsgHome0_140a_2[], MsgHome0_140b[], MsgHome0_141a[], MsgHome0_141b[], MsgHome0_135b[],
                    MsgBuilding0_GetPutter[], MsgHome0_use_key_of_superintendant[], MsgHome0_use_key_with_doll[],
                    MsgHome0_use_master_key[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
