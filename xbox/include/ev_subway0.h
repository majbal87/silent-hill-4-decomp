/* sh4/game/event/subway0: the events of the subway world: Cynthia, who walks with Henry, the escalators, the toilets, the train, the texts.
   Where they stand: objs/scene_obj_data_subway.c. How an event works: game_event.h.
   On the PS2 this was a file of its own (an "overlay"), loaded with the level. Names are the developers' (from the prototype's debug data) unless
   docs/our-names.tsv lists them. */
#ifndef EV_SUBWAY0_H
#define EV_SUBWAY0_H
#include "game_event.h"
#include "eileen.h"
#include "sys_sound.h"

/* ---------------------------------------------------------------- cynthia.c */

/* gamew.cynthia_status */
enum { CYNTHIA_STATUS_NONE, CYNTHIA_STATUS_WITH_HENRY, CYNTHIA_STATUS_ALONE };
typedef struct CynthiaWork {                    /* what Eileen has in playerw[1] */
    sfCharacter chara;                          /* 000 */
    sfCldObject cld_object;                     /* 0f0 */
    sgVec4 local_pos;                           /* 130 */
    int in_use;                                 /* 140 not used */
    float life;                                 /* 144 */
    float life_max;                             /* 148 */
} CynthiaWork;                                  /* 0x150 bytes */
void CynthiaGameInit(void);
void CynthiaGetPos(float *v);
void CynthiaGetRot(float *q);
int CynthiaFollowingInit(sfObj *obj);           /* an event's init: from now on she comes along. obj is not used */
int CynthiaFollowingEnd(void);
void CynthiaSetWithHenry(void);
void CynthiaSetAlone(void);
int CynthiaExistence(void);                     /* 0: she is not in the game; 1: she is here; 2: she is elsewhere */
void CynthiaCheckAndCall(void);                 /* when a scene begins: is she in it? */
void CynthiaStanding(sfObj *obj);               /* the function of an object: she only stands there, until EVENT_SB01_DEMO_2_OVER */

/* ---------------------------------------------------------------- things that stand in the scenes: functions of their objects */

/* ev_sb02_okimono.c ("okimono": a thing set down somewhere): the two doors of the toilets, as scene 2 shows them, and a fan */
void SB02ToiletDoor(sfObj *obj);
void SB02ToiletDoorDraw(sfObj *obj);
void SB02ToiletDoorDestruct(sfObj *obj);
void SB02FanInit(sfObj *obj);
void SB02FanExec(sfObj *obj);
void SB02FanEnd(sfObj *obj);
/* ev_sb12_okimono.c: a wall that moves */
void Sb12WallConstruct(sfObj *obj);
void Sb12WallExec(sfObj *obj);
void Sb12WallDestruct(sfObj *obj);
void Sb12WallDraw(sfObj *obj);
/* ev_sb_escalator.c. obj->kind 0 and not 0: the two directions */
void Sb01EscalatorExec(sfObj *obj);
void Sb01EscalatorConstruct(sfObj *obj);
void Sb01EscalatorDestruct(sfObj *obj);
void Sb01EscalatorDraw(sfObj *obj);
int Sb07EscalatorConstruct(sfObj *obj);
void Sb14EscalatorConstruct(sfObj *obj);
void Sb22EscalatorConstruct(sfObj *obj);
void Sb13LongEscalatorConstruct(sfObj *obj);
void Sb13LongEscalatorExec(sfObj *obj);
void Sb13LongEscalatorDraw(sfObj *obj);
void Sb13LongEscalatorDestruct(sfObj *obj);
void sb_escalator_se_by_pos_init(sfObj *obj);
void sb_escalator_se_init(void);
void sb_escalator_se_exec(void);
void sb_escalator_se_by_pos_exec(sfObj *obj);
void sb_escalator_se_draw(void);
void sb_escalator_se_end(void);

/* ---------------------------------------------------------------- the events, file by file. The digits are the event's number, sbNN the scene */

extern _EventDriver ev_sb07_es_down, ev_sb07_es_up, ev_sb14_es_down, ev_sb14_es_up, ev_sb13_es_down0, ev_sb13_es_down1, ev_sb13_es_up0,
                    ev_sb13_es_up1, ev_sb13_flagset;
/* ev_subway0_demo.c */
extern _EventDriver ev_subway0_sb01_008, ev_subway0_sb01_009, ev_subway0_sb02_010, ev_subway0_sb09_015, ev_subway0_sb10_2226,
                   ev_subway0_sb24_017, ev_subway0_sb20_172, ev_subway0_sb10_046, ev_subway0_sb11_046, ev_subway0_sb07_2700,
                   ev_subway0_sb23_2701;
/* ev_subway0_etc.c */
extern _EventDriver ev_subway0_074, ev_subway0_084, ev_subway0_173, ev_subway0_177, ev_subway0_016, ev_subway0_sb14_2224,
                   ev_subway0_sb14_2224_after, ev_sb14_map_train_on;
/* ev_subway0_item.c */
extern _EventDriver ev_subway0_sb03_083_2, ev_subway0_sb20_176, ev_subway0_sb24_handle, ev_subway0_sb18_2220, ev_subway0_sb21_2221,
                   ev_subway0_sb19_horsewhip, ev_subway0_sb25_plate, ev_subway0_sb24_key, ev_sb14_22_check63_drink,
                   ev_building0_GetNiblick, ev_sp_bottle, ev_sp_stungun, ev_sp_bat, ev_sp_scoop, ev_sp_axe, ev_sp_spray, ev_sp_revolver,
                   ev_sp_cutter, ev_sp_pick, ev_sp_pipe, ev_sp_chainsaw, ev_sp_hundgun;
/* ev_subway0_text.c */
extern _EventDriver ev_subway0_sb03_076, ev_subway0_sb15_085, ev_subway0_sb03_083, ev_subway0_sb03_after_083, ev_sb22_175,
                   ev_sb_lynch_access_entrance, ev_sb_lynch_access_opposite, ev_sb_lynch_exit_access, ev_sb_king_access,
                   ev_sb_king_exit_access, ev_sb_king_access_found_pass, ev_sb20_173_no_coin, ev_sb_vender, ev_sb18_toybox,
                   ev_sb_lynchs_vending_machine, ev_sb_kings_vending_machine, ev_sb_kings_articles, ev_sb_kings_driveroom,
                   ev_sb22_kings_driveroom, ev_sb01_es, ev_sb01_small_column, ev_sb01_large_column, ev_sb01_pipe_root, ev_sb01_pipe,
                   ev_sb01_info, ev_sb01_poster, ev_sb01_ad, ev_sb03_urinal, ev_sb03_m_door, ev_sb03_f_door, ev_sb04_phone,
                   ev_sb04_office, ev_sb04_desk, ev_sb05_end, ev_sb07_end, ev_sb07_rubble, ev_sb08_vending_machine,
                   ev_sb14_vending_machine, ev_sb17_geeky_things;

/* ev_subway0_etc.c: functions of objects */
void Sb03ManequinConstruct(sfObj *obj);
void Sb03ManequinExec(sfObj *obj);
void Sb03ManequinDraw(sfObj *obj);
void Sb03ManequinDestruct(sfObj *obj);
void Sb03CoinConstruct(sfObj *obj);
void Sb03CoinExec(sfObj *obj);
void Sb03CoinDraw(sfObj *obj);
void Sb03CoinDestruct(sfObj *obj);
void sb15_button_init(sfObj *obj);
void sb15_button_exec(sfObj *obj);
void sb15_button_draw(sfObj *obj);
void sb15_button_end(sfObj *obj);
int cam_horsewhip_trgchk(sfObj *obj);

/* ---------------------------------------------------------------- msg_ev_subway0.c */

extern unsigned int MsgSubway0_083[], MsgSubway0_083_2[], MsgSubway0_after_083[], MsgSubway0_076[], MsgSubway0_085[],
                   LynchStreetLine_Accs_1st[], LynchStreetLine_Accs[], MsgSubway0_173[], LynchStreetLine_Exit_Accs[],
                   KingStreetLine_Accs[], KingStreetLine_Exit_Accs[], KingStreetLine_Accs_found_pass[], CoinOfLynchStreetLine_Use[],
                   CynthiasPass_Use[], MsgSubway0_175[], MsgSubway0_176[], MsgSubway0_2223[], MsgSubway0_2220_0[], MsgSubway0_2220_1[],
                   MsgSubway0_toybox[], MsgSubway0_2221[], MsgSubway0_vender[], MsgSubway0_plate[], MsgSubway0_lynchs_vending_machine[],
                   MsgSubway0_kings_vending_machine[], MsgSubway0_kings_articles[], MsgSubway0_kings_articles_l[],
                   MsgSubway0_kings_driveroom[], MsgSubway0_kings_driveroom_l[], MsgSubway0_kings_driveroom_l_moved[],
                   MsgSubway0_kings_driveroom_l_handle_used[], MsgBuilding0_GetNiblick[], MsgSubway0_sb01_es[],
                   MsgSubway0_sb01_small_column[], MsgSubway0_sb01_large_column[], MsgSubway0_sb01_pipe_root[], MsgSubway0_sb01_pipe[],
                   MsgSubway0_sb01_info[], MsgSubway0_sb01_poster[], MsgSubway0_sb01_ad[], MsgSubway0_sb03_urinal[],
                   MsgSubway0_sb03_m_door[], MsgSubway0_sb03_f_door[], MsgSubway0_sb04_phone[], MsgSubway0_sb04_office[],
                   MsgSubway0_sb04_desk[], MsgSubway0_sb05_end[], MsgSubway0_sb07_end[], MsgSubway0_sb07_rubble[],
                   MsgSubway0_sb08_vending_machine[], MsgSubway0_sb14_vending_machine[], MsgSubway0_sb17_geeky_things[],
                   MsgSubway0_use_sb24_key[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
