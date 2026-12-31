/* sh4/game/event/pasthome0: the events of the past's apartments world, where the texts and walls tell of Walter. Where they stand:
   objs/scene_obj_data_pasthome.c. How an event works: game_event.h. cm24 is scene 24, and the digits after it are the event's number.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data and its
   list of relocations) unless docs/our-names.tsv lists them. */
#ifndef EV_PASTHOME0_H
#define EV_PASTHOME0_H
#include "game_event.h"
#include "sg_math.h"
#include "sys_sound.h"

/* files of this world: the archive of scene n is FILE_CMnn (cm01.bin for scene 1); scene 22 has none */

/* ---------------------------------------------------------------- ev_pasthome0_etc.c. init, exec, draw, end: for the scenes' tables of objects */

int ev_pasthome_cm16_ch00_init(sfObj *obj);     /* a doll like a baby */
int ev_pasthome_cm16_ch00_exec(sfObj *obj);
int ev_pasthome_cm16_ch00_draw(sfObj *obj);
int ev_pasthome_cm16_ch00_end(sfObj *obj);
int ev_pasthome_cm_father_init(sfObj *obj);     /* the six dark figures on chains that speak when Henry touches them ("father" is the
                                                   developers'); sfObj.kind: which */
int ev_pasthome_cm_father_exec(sfObj *obj);
int ev_pasthome_cm_father_draw(sfObj *obj);
int ev_pasthome_cm_father_end(sfObj *obj);
int ev_pasthome_cm03_chain_init(sfObj *obj);    /* the six chains before the door of scene 3: one goes with each figure */
int ev_pasthome_cm03_chain_exec(sfObj *obj);
int ev_pasthome_cm03_chain_draw(sfObj *obj);
int ev_pasthome_cm03_chain_end(sfObj *obj);
int ev_pasthome_cm09_bdoor_init(sfObj *obj);    /* these two: the doors of flats 105 and 302 */
int ev_pasthome_cm09_bdoor_exec(sfObj *obj);
int ev_pasthome_cm09_bdoor_draw(sfObj *obj);
int ev_pasthome_cm09_bdoor_end(sfObj *obj);
int ev_pasthome_cm24_bdoor_init(sfObj *obj);
int ev_pasthome_cm24_bdoor_exec(sfObj *obj);
int ev_pasthome_cm24_bdoor_draw(sfObj *obj);
int ev_pasthome_cm24_bdoor_end(sfObj *obj);
int ev_pasthome_cm01_skbook_init(sfObj *obj);   /* the sketchbook */
int ev_pasthome_cm01_skbook_exec(sfObj *obj);
int ev_pasthome_cm01_skbook_draw(sfObj *obj);
int ev_pasthome_cm01_skbook_end(sfObj *obj);
int ev_pasthome_cm01_cls_init(sfObj *obj);      /* a locker's door */
/* th, wm, ob: wrapped bundles and wire cages in the long scenes; each is shown only while the player is on the other side of a line */
int ev_pasthome_cm11_th_init(sfObj *obj);
int ev_pasthome_cm11_th_exec(sfObj *obj);
int ev_pasthome_cm11_th_draw(sfObj *obj);
int ev_pasthome_cm11_th_end(sfObj *obj);
int ev_pasthome_cm11_wm_init(sfObj *obj);
int ev_pasthome_cm11_wm_exec(sfObj *obj);
int ev_pasthome_cm11_wm_draw(sfObj *obj);
int ev_pasthome_cm11_wm_end(sfObj *obj);
int ev_pasthome_cm15_hiseki_init(sfObj *obj);   /* a drawing on paper, in scene 3 */
int ev_pasthome_cm15_hiseki_draw(sfObj *obj);
int ev_pasthome_cm12_th_init(sfObj *obj);
int ev_pasthome_cm12_th_exec(sfObj *obj);
int ev_pasthome_cm12_th_draw(sfObj *obj);
int ev_pasthome_cm12_th_end(sfObj *obj);
int ev_pasthome_cm12_ob_init(sfObj *obj);
int ev_pasthome_cm12_ob_exec(sfObj *obj);
int ev_pasthome_cm12_ob_draw(sfObj *obj);
int ev_pasthome_cm12_ob_end(sfObj *obj);
int ev_pasthome_cm24_th_init(sfObj *obj);
int ev_pasthome_cm24_th_exec(sfObj *obj);
int ev_pasthome_cm24_th_draw(sfObj *obj);
int ev_pasthome_cm24_th_end(sfObj *obj);
int ev_pasthome_cm24_wm_init(sfObj *obj);
int ev_pasthome_cm24_wm_exec(sfObj *obj);
int ev_pasthome_cm24_wm_draw(sfObj *obj);
int ev_pasthome_cm24_wm_end(sfObj *obj);
/* the walls that move like flesh: half transparent, each with an animation */
void Cm01WallConstruct1(sfObj *obj);
void Cm01WallConstruct2(sfObj *obj);
void Cm01WallConstruct3(sfObj *obj);
void Cm01WallConstruct5(sfObj *obj);
void Cm02WallConstruct1(sfObj *obj);
void Cm02WallConstruct2(sfObj *obj);
void Cm02WallConstruct3(sfObj *obj);
void Cm02WallConstruct4(sfObj *obj);
void Cm03WallConstruct1(sfObj *obj);
void Cm03WallConstruct2(sfObj *obj);
void Cm03WallConstruct3(sfObj *obj);
void Cm11WallConstruct1(sfObj *obj);
void Cm11WallConstruct2(sfObj *obj);
void Cm11WallConstruct3(sfObj *obj);
void Cm11WallConstruct4(sfObj *obj);
void Cm12WallConstruct1(sfObj *obj);
void Cm12WallConstruct2(sfObj *obj);
void Cm12WallConstruct3(sfObj *obj);
void Cm24WallConstruct1(sfObj *obj);
void Cm24WallConstruct2(sfObj *obj);
void Cm24WallConstruct3(sfObj *obj);
void Cm24WallConstruct4(sfObj *obj);
void CmWallExec(sfObj *obj);
void CmWallDestruct(sfObj *obj);
void CmWallDraw(sfObj *obj);

/* ---------------------------------------------------------------- ev_pasthome0_item.c */

int ev_get_uniform_trgchk(sfObj *obj);          /* 1: the uniform for Eileen can be found: ending 1 or 2 was reached before, and her
                                                   other dress is not unlocked yet */

/* ---------------------------------------------------------------- the events */

extern _EventDriver ev_pasthome0_cm24_201, ev_pasthome0_cm09_58, ev_pasthome0_cm09_59, ev_pasthome0_cm09_60, ev_pasthome0_cm01_55,
                    ev_pasthome0_cm01_56, ev_pasthome0_cm01_57, ev_home0_cm24_2282, ev_pasthome0_cm21_49, ev_pasthome0_cm15_61,
                    ev_pasthome_cm24_to_3ldk, ev_pasthome_cm02_204, ev_pasthome_cm02_205, ev_pasthome_cm02_206, ev_pasthome_cm02_207,
                    ev_pasthome_cm02_208, ev_pasthome_cm02_209, ev_pasthome0_cm03_213_check, ev_psthome0_203, ev_psthome0_curse_ringing,
                    ev_pasthome0_cm21_193b, ev_pasthome0_cm21_194_03, ev_pasthome0_cm09_58_Item, ev_pasthome0_cm17_revolver,
                    ev_pasthome0_cm05_submachinegun, ev_ph_rl02_get_spray, ev_cm_GetPutter, ev_pasthome0_cm25_2321,
                    ev_pasthome0_cm25_2322, ev_pasthome0_cm25_2324, ev_pasthome0_cm25_2325, ev_pasthome0_get_uniform,
                    ev_pasthome0_cm01_202, ev_pasthome0_cm03_213, ev_pasthome0_cm15_215, ev_pasthome0_cm21_194_01,
                    ev_pasthome0_cm21_194_02, ev_pasthome0_cm03_212, ev_pasthome0_ItemFull, ev_pasthome0_msg_1101_01,
                    ev_pasthome0_msg_1104_02, ev_pasthome0_msg_1117_01, ev_pasthome0_msg_1117_02, ev_pasthome0_msg_1117_03,
                    ev_pasthome0_msg_1117_04, ev_pasthome0_msg_1117_05, ev_pasthome0_msg_1117_06, ev_pasthome0_msg_1117_07,
                    ev_pasthome0_msg_1117_08, ev_pasthome0_msg_1117_09, ev_pasthome0_msg_1117_10, ev_pasthome0_msg_1117_11,
                    ev_pasthome0_msg_1117_12, ev_pasthome0_msg_1117_13, ev_pasthome0_msg_1117_14, ev_pasthome0_msg_1117_15,
                    ev_pasthome0_msg_1117_16, ev_pasthome0_msg_1117_17, ev_pasthome0_msg_1117_19, ev_pasthome0_msg_1117_20;

/* ---------------------------------------------------------------- msg_ev_pasthome0.c: the message programs */

extern unsigned int MsgPasthome0_202[], MsgPasthome0_203_01[], MsgPasthome0_203_02[], MsgPasthome0_212_01[], MsgPasthome0_212_02[],
                    MsgPasthome0_212_03[], MsgPasthome0_212_04[], MsgPasthome0_212_05[], MsgPasthome0_212_06[], MsgPasthome0_213[],
                    MsgPasthome0_215[], MsgPasthome0_193[], MsgPasthome0_194_01[], MsgPasthome0_194_02[], MsgPasthome0_194_03[],
                    MsgPasthome0_58_Item[], MsgPasthome0_195_01[], MsgPasthome0_195_02[], MsgPasthome0_195_03[], MsgPasthome0_195_04[],
                    MsgPasthome0_get_uniform[], MsgCM_GetPutter[], MsgPasthome0_msg_1101_01[], MsgPasthome0_msg_1104_02[],
                    MsgPasthome0_msg_1117_01[], MsgPasthome0_msg_1117_02[], MsgPasthome0_msg_1117_03[], MsgPasthome0_msg_1117_04[],
                    MsgPasthome0_msg_1117_05[], MsgPasthome0_msg_1117_06[], MsgPasthome0_msg_1117_07[], MsgPasthome0_msg_1117_08[],
                    MsgPasthome0_msg_1117_09[], MsgPasthome0_msg_1117_10[], MsgPasthome0_msg_1117_11[], MsgPasthome0_msg_1117_12[],
                    MsgPasthome0_msg_1117_13[], MsgPasthome0_msg_1117_14[], MsgPasthome0_msg_1117_15[], MsgPasthome0_msg_1117_16[],
                    MsgPasthome0_msg_1117_17[], MsgPasthome0_msg_1117_19[], MsgPasthome0_msg_1117_20[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
