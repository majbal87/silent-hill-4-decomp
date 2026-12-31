/* sh4/game/event/3ldk0: the events of Henry's flat. Which event has which number and functions: its _EventDriver in the .c file; where it can begin:
   objs/scene_obj_data_3ldk.c. Goes with it: game_event.h (how an event works), game_room.h (the haunted places, the windows, the refrigerator).
   Names are the developers' (from the prototype's debug data and its list of relocations) unless docs/our-names.tsv lists them.
   Rooms: rl00 is the living room, rl01 the bedroom, rl02 the bathroom, rl03 the store room (scenes 1 to 4); rl04 the room behind the living room's
   wall, which Henry opens with the pick of hope (5); rl05 Eileen's room as the hole in the wall shows it (6). But the texts named rl05 belong to
   rl04, some things of the bathroom are named rl03, and the television too. */
#ifndef EV_3LDK0_H
#define EV_3LDK0_H
#include "game_event.h"
#include "sys_sound.h"
#include "sys_storage_mc.h"
#include "sg_math.h"
#include "sg_intersect.h"
#include "game_demo.h"
#include "sys_env.h"

/* sounds that more than one file uses; more of them in sys_sound.h */
#define SD_SWEEP_NOISE 20092                    /* a stream: Eileen's broom in the hallway */
#define SD_CASSETTE    20110                    /* a stream: what is on the cassette "Skinned Mike" */
#define SE_WINDOW_TEXT 50008                    /* heard when he looks at a window; what it is like is not known */

/* the radio's display: files that two files use */
#define RADIO_LCD_MODEL ARC(FILE_EVENT_RL00_CMN, 0)
#define RADIO_LCD_TEX   ARC(FILE_EVENT_RL00_CMN, 1)
#define RADIO_LCD_ANIM  ARC(FILE_EVENT_RL00_CMN, 2)

/* sfObj.kind of some events and objects of the flat, given by KIND(...) in the scenes' tables (scene_obj_data_3ldk.c) */
#define ROOM_SOUND_FRONT_DOOR 0                 /* where a noise comes from: events with ev_room_sound_init (ev_3ldk0_etc.c) */
#define ROOM_SOUND_BATHROOM   1
#define ROOM_SOUND_STORE_ROOM 2
#define ROOM_SOUND_TV         3
#define HOLE_SOUND_BATHROOM   0                 /* which hole is heard: ev_3ldk0_rl02_hole_sound, ev_3ldk0_rl03_hole_sound */
#define HOLE_SOUND_STORE_ROOM 1
#define PHONE_CALL_BEDROOM    0                 /* the room Henry is in while the telephone rings: ev_3ldk0_rl_079_calling */
#define PHONE_CALL_LIVING_ROOM 1
#define PHONE_CALL_BATHROOM   2
#define PHONE_CALL_STORE_ROOM 3
#define BATHSOUND_LIVING_ROOM 0                 /* the room he is in when he hears the noise from the bathroom: ev_3ldk0_004 */
#define BATHSOUND_BEDROOM     1
#define SWEEP_KIND_LIVING_ROOM 0                /* the room he is in while Eileen sweeps the hallway: ev_3ldk0_rl_080 */
#define SWEEP_KIND_STORE_ROOM 1
#define SWEEP_KIND_BATHROOM   2                 /* in no scene's table */
#define SWEEP_KIND_BEDROOM    3
#define TEXT_SOUND_WINDOW     0                 /* the sound before a text: events with ev_mes_exec_with_se (ev_3ldk0_text.c). None of them has this one */
#define TEXT_SOUND_FRONT      1
#define TEXT_SOUND_LOCKED     2
#define PLATE_TEMPTATION      0                 /* the four plates: PlateConstruct and its neighbors */
#define PLATE_ORIGIN          1
#define PLATE_SURVEILLANCE    2
#define PLATE_CHAOS           3
#define PLATE_NUM             4

/* ---------------------------------------------------------------- functions that more than one file uses */

int ev_rl01a_demo_init(sfObj *obj);             /* ev_3ldk0_demo.c */
int ev_rl01a_demo_draw(sfObj *obj);
int ev_3ldk0_goto_passageway(int arg);          /* arg: nobody reads it, both callers hand over 0 */
void ev_3ldk0_set_player_lookat(float rad);     /* ev_3ldk0_demowake.c */
int ev_room_sound_trgchk(sfObj *obj);           /* ev_3ldk0_etc.c */
void ev_3ldk0_021a_chaim_off(void);
void ev_3ldk0_030a_chaim_off(void);
void ev_3ldk0_034a_voice_off(void);
void ev_3ldk0_2203_knock_off(void);
void ev_3ldk0_2207_knock_off(void);
void ev_3ldk0_2209_washer_off(void);
void ev_3ldk0_rl00_knock_off(void);
void ev_3ldk0_2202_tv_off(void);
int EvIsEileenSweeping(void);
void ev_3ldk0_rl00_knock_clear(void);
void ev_3ldk0_2322_sound_end(void);
int ev_bathhole_sound_exec(sfObj *obj);
void ev_bathhole_sound_fixstep(void);
float ev_sound_angle_from_camera(float *tpos);
void ev_radio_clear(void);                      /* ev_3ldk0_radio.c */
void RadioLiquidCrystalConstruct(sfObj *obj);   /* these four: for a scene's table of objects */
void RadioLiquidCrystalExec(sfObj *obj);
void RadioLiquidCrystalDraw(sfObj *obj);
void RadioLiquidCrystalDestruct(sfObj *obj);
void ev_radio_set_allpurpose_rand(void);
void ev_radio_waittimer_update(void);
void ev_radio_end_reserved(void);
void ev_3ldk0_first5_msg_init(void);            /* ev_3ldk0_text.c */

/* ---------------------------------------------------------------- ev_3ldk0_okimono.c: things that stand about ("okimono"). For the room's own
   functions and for the scenes' tables of objects */

void HandPrintConstruct(void);
void HandPrintDestruct(void);
void HandPrintDraw();                           /* this and TextPrintDraw take nothing, but are called with an argument */
void TextPrintConstruct(void);
void TextPrintDestruct(void);
void TextPrintDraw();
void PlateConstruct(sfObj *obj);
void PlateDestruct(sfObj *obj);
void PlateExec(sfObj *obj);
void PlateDraw(sfObj *obj);
void WalterBodyConstruct(sfObj *obj);
void WalterBodyDestruct(sfObj *obj);
void WalterBodyExec(sfObj *obj);
void WalterBodyDraw(sfObj *obj);
void GofuShimiConstruct(sfObj *obj);
void GofuShimiDestruct(sfObj *obj);
void GofuShimiExec(sfObj *obj);
void GofuShimiDraw(sfObj *obj);
void KabeShimiConstruct(sfObj *obj);
void KabeShimiDestruct(sfObj *obj);
void KabeShimiExec(sfObj *obj);
void KabeShimiDraw(sfObj *obj);
void DoorTextConstruct(sfObj *obj);
void DoorTextDestruct(sfObj *obj);
void DoorTextExec(sfObj *obj);
void DoorTextDraw(sfObj *obj);

/* ---------------------------------------------------------------- ev_3ldk0_peep.c: what Eileen does in her room, seen through the hole in the
   wall */

typedef enum {
    EIL_DEMO_TELEPHONE,
    EIL_DEMO_SLEEPING,
    EIL_DEMO_R_TO_L,
    EIL_DEMO_LIE_READING,
    EIL_DEMO_WITH_SUPER,
    EIL_DEMO_MAKEUP,
    EIL_DEMO_SITTING,
    EIL_DEMO_SLEEPING2,
    EIL_DEMO_R_TO_L_FAST,
    EIL_DEMO_L_TO_R_FAST,
    EIL_DEMO_CROSS_LEGS,
    EIL_DEMO_BLANK,
    EIL_DEMO_MANICURE,
    EIL_DEMO_PEDICURE,
    EIL_DEMO_SHAVING,
    EIL_DEMO_READING,
    EIL_DEMO_EATING,
    EIL_DEMO_THINKING,
    EIL_DEMO_STRETCH,
    EIL_DEMO_NOTICE,
    EIL_DEMO_STANDUP_AND_RUNAWAY,
    EIL_DEMO_TV1,
    EIL_DEMO_TV2,
    EIL_DEMO_TV3,
    EIL_DEMO_TV4,
    EIL_DEMO_TV5,
    EIL_DEMO_TV6,
    EIL_DEMO_TV7,
    EIL_DEMO_TV8,
    EIL_DEMO_TV9,
    EIL_DEMO_TV10,
    EIL_DEMO_SLEEPING3,
    EIL_DEMO_SLEEPING4,
    EIL_DEMO_NOBODY,
    EIL_DEMO_NUM
} EilDemoIndex;
enum {                                          /* gamew.pre_demo_type. Named after the functions EileenDemoGetNextDemoIndex_... */
    EIL_DEMO_TYPE_CHANGABLE_UNDRESS,            /* goes over into others of this kind while Henry looks */
    EIL_DEMO_TYPE_SINGLE_UNDRESS,               /* goes on for as long as he looks; the next look may show another of this kind, or nobody */
    EIL_DEMO_TYPE_SINGLE_DRESSUP,               /* the same, after the end of the building */
    EIL_DEMO_TYPE_NONE
};
int EileenDemoDemoNoToDemoType(int demo_no);
int EileenDemoIndexToDemoNo(EilDemoIndex index);        /* 0: nobody there */
int ev_peep_is_loop_demo(int demo_no);          /* 1: another demo may follow while he looks, 0: it stays on its last frame. Counts
                                                   only for the first type */
void Eileen3ldkDemoSet(EilDemoIndex demo_index);
int ev_peep_next_demo_decide(void);             /* returns the demo's number */
EilDemoIndex EileenDemoGetNextDemoIndex_ChangableUndress(void);

/* ---------------------------------------------------------------- ev_3ldk0_peepdoor.c: who is seen through the front door's peephole */

/* the numbers of the demos (PeepdoorDemo.demo_num, gamew.pre_door_demo_no) */
#define PEEPDOOR_NOBODY          0
#define PEEPDOOR_EILEEN_SWEEPS   56
#define PEEPDOOR_EILEEN_RICHARD  58             /* they talk about the noises in room 302 */
#define PEEPDOOR_SUPER_KEY       59             /* the superintendent calls Henry and tries his key */
#define PEEPDOOR_SUPER_EILEEN    61             /* he and Eileen talk about the room */
#define PEEPDOOR_SUPER_MONSTER   64             /* never shown: he and character 516 (jin.bin) */
#define PEEPDOOR_FIRST           75             /* event 3: Eileen */
#define PEEPDOOR_SUPER_1         131            /* the superintendent alone, four times */
#define PEEPDOOR_SUPER_2         132
#define PEEPDOOR_SUPER_3         133
#define PEEPDOOR_SUPER_4         134
#define PEEPDOOR_RICHARD_1       135            /* Richard alone, twice */
#define PEEPDOOR_RICHARD_2       136
#define PEEPDOOR_WALTER          137
#define PEEPDOOR_EILEEN          138
#define PEEPDOOR_HAUNTED         139            /* character 322, while the front door is haunted */
#define PEEPDOOR_TEXT            999            /* no demo: nobody, but a text on the wall */

/* may this event be seen there? */
int ev_3ldk_peepdoor_check_21(void);
int ev_3ldk_peepdoor_check_34b(void);

/* how long ago that was, in frames. MATCH: a function; the program reads `time` before it calls GameGetPlayTime. As a macro 4 callers differ */
static __inline unsigned int PlayTimeSince(unsigned int time) { return GameGetPlayTime() - time; }

/* ---------------------------------------------------------------- the events */

extern _EventDriver ev_3ldk0_rl00_067, ev_3ldk0_rl00_068, ev_3ldk0_UFO, ev_3ldk0_rl01_002, ev_3ldk0_004, ev_3ldk0_rl02_005,
                    ev_3ldk0_rl00_079, ev_3ldk0_rl_079_calling, ev_3ldk0_rl01_014, ev_3ldk0_rl02_demo53, ev_3ldk0_rl04a_198,
                    ev_3ldk0_rl00_200, ev_3ldk0_rl04b_217, ev_3ldk0_rl01_063, ev_3ldk0_rl01_011, ev_3ldk0_rl01_018, ev_3ldk0_rl01_029,
                    ev_3ldk0_rl01_106, ev_3ldk0_rl01_001, ev_3ldk0_rl01_145, ev_3ldk0_rl01_164, ev_3ldk0_rl01_221,
                    ev_wakedemo_allpurpose_01, ev_3ldk0_rl01_wakedemo, ev_3ldk0_rl01_064, ev_3ldk0_021a, ev_3ldk0_021a_chaim,
                    ev_3ldk0_030a, ev_3ldk0_030a_chaim, ev_3ldk0_034a, ev_3ldk0_034a_voice, ev_3ldk0_2200, ev_3ldk0_2200_shower,
                    ev_3ldk0_2203, ev_3ldk0_2203_knock, ev_3ldk0_2207, ev_3ldk0_2207_knock, ev_3ldk0_2209, ev_3ldk0_2209_washer,
                    ev_3ldk0_2209_washer_motor, ev_3ldk0_rl00_148, ev_3ldk0_rl00_189, ev_3ldk0_rl_080, ev_3ldk0_rl03_151,
                    ev_3ldk0_rl03_153_plate_hole, ev_3ldk0_rl03_153_plate_temp, ev_3ldk0_rl03_153_plate_origin,
                    ev_3ldk0_rl03_153_plate_surveil, ev_3ldk0_rl03_153_plate_chaos, ev_3ldk0_rl01_165, ev_3ldk0_rl00_196,
                    ev_3ldk0_rl00_197, ev_3ldk0_2202, ev_3ldk0_2202_noise, ev_3ldk0_2322, ev_3ldk0_rl02_hole_sound,
                    ev_3ldk0_rl03_hole_sound, ev_3ldk0_rl00_goto_passageway, ev_3ldk0_rl00_2206, ev_3ldk0_phone, ev_3ldk0_rl00_069,
                    ev_3ldk0_rl00_070, ev_3ldk0_rl02_006, ev_3ldk0_rl00_078, ev_3ldk0_093, ev_3ldk0_088, ev_3ldk0_108, ev_3ldk0_rl00_109,
                    ev_3ldk0_rl00_fridge_wine, ev_3ldk0_142, ev_3ldk0_3069, ev_3ldk0_3070, ev_3ldk0_3071, ev_3ldk0_3072, ev_3ldk0_3073,
                    ev_3ldk0_rl01_143, ev_3ldk0_147, ev_3ldk0_rl00_147_card, ev_3ldk0_rl00_166, ev_3ldk0_167, ev_3ldk0_3088,
                    ev_3ldk0_3089, ev_3ldk0_rl03_196_memo, ev_3ldk0_rl04_199, ev_3ldk0_rl00_2211, ev_3ldk0_2310, ev_3ldk0_2219,
                    ev_3ldk0_2320, ev_3ldk0_1331, ev_3ldk0_1335, ev_3ldk0_1336, ev_3ldk0_1333, ev_3ldk0_rl00_fridge_drink,
                    ev_3ldk0_rl00_003, ev_peepdoor, ev_3ldk0_rl00_013, ev_peeproom, ev_3ldk0_radio_resumu_noise, ev_3ldk0_rl00_019_radio,
                    ev_3ldk0_rl00_038_radio, ev_3ldk0_allpurpose_radio, ev_radio_sound, ev_3ldk0_radio_off, ev_3ldk0_rl00_065,
                    ev_3ldk0_rl00_072, ev_3ldk0_rl02_007, ev_3ldk0_rl00_012, ev_3ldk0_rl00_012_yes, ev_3ldk0_rl00_077, ev_3ldk0_rl02_089,
                    ev_3ldk0_rl02_099, ev_3ldk0_rl02_110, ev_3ldk0_rl02_039, ev_3ldk0_rl03_154, ev_3ldk0_rl03_169, ev_3ldk0_rl00_138,
                    ev_3ldk0_rl00_149, ev_3ldk0_rl03_150, ev_3ldk0_rl03_152, ev_3ldk0_rl00_Msg_SmallPict_before,
                    ev_3ldk0_rl00_Msg_SmallPict_after, ev_3ldk0_rl00_Msg_MiddlePict, ev_3ldk0_rl00_Msg_Faucet,
                    ev_3ldk0_rl00_Msg_Furniture_before, ev_3ldk0_rl00_Msg_Furniture_after, ev_3ldk0_rl00_Msg_Clock,
                    ev_3ldk0_rl00_Msg_Shoes, ev_3ldk0_rl00_Msg_BookShelf, ev_3ldk0_rl00_Msg_LargePict, ev_3ldk0_rl00_Msg_Kitchen,
                    ev_3ldk0_rl00_Msg_ItemBox, ev_3ldk0_rl00_Msg_Compo, ev_3ldk0_rl00_Msg_Front, ev_3ldk0_rl00_Msg_1304_02,
                    ev_3ldk0_rl00_Msg_1304_03, ev_3ldk0_rl00_Msg_1304_04, ev_3ldk0_rl00_Msg_1304_05, ev_3ldk0_rl00_Msg_1304_06,
                    ev_3ldk0_rl01_Msg_Window, ev_3ldk0_rl03_Msg_TV, ev_3ldk0_rl00_Msg_Table, ev_3ldk0_rl00_2212,
                    ev_3ldk0_rl03_plate_temp_text, ev_3ldk0_rl03_plate_origin_text, ev_3ldk0_rl03_plate_surveil_text,
                    ev_3ldk0_rl03_plate_chaos_text, ev_3ldk0_rl00_Msg_PhenomMeat, ev_3ldk0_rl00_UseLiberationKey,
                    ev_3ldk0_rl00_HaveLiberationKey, ev_3ldk0_rl00_clushlight, ev_3ldk0_rl00_fridge, ev_3ldk0_rl00_1334,
                    ev_3ldk0_rl01_Msg_LakePict, ev_3ldk0_rl01_Msg_ChurchPict, ev_3ldk0_rl01_Msg_LightHouse, ev_3ldk0_rl01_Msg_CyclePict,
                    ev_3ldk0_rl01_Msg_Note, ev_3ldk0_rl01_Msg_SmallArticles, ev_3ldk0_rl01_Msg_Bed, ev_3ldk0_rl03_Msg_UnderHole,
                    ev_3ldk0_rl03_Msg_Shelf, ev_3ldk0_rl03_Msg_Washstand, ev_3ldk0_rl03_Msg_Toilet, ev_3ldk0_rl03_Msg_Bathtub,
                    ev_3ldk0_rl03_Msg_BathtubWall, ev_3ldk0_rl02_Msg_Shower, ev_3ldk0_rl02_2217, ev_3ldk0_rl02_Msg_CloseHole,
                    ev_3ldk0_rl03_Msg_Drier, ev_3ldk0_rl03_Msg_WashingMachine, ev_3ldk0_rl03_Msg_UpperpartShelf,
                    ev_3ldk0_rl03_Msg_ToolShelf, ev_3ldk0_rl03_Msg_LongerShelf, ev_3ldk0_rl03_Msg_Kerosene, ev_3ldk0_rl03_2216,
                    ev_3ldk0_rl05_Msg_Fridge, ev_3ldk0_rl05_Msg_Cutlery, ev_3ldk0_rl05_Msg_Oil, ev_3ldk0_rl05_Msg_Cup,
                    ev_3ldk0_rl05_Msg_Vessel, ev_3ldk0_rl05_Msg_Book, ev_3ldk0_rl05_Msg_Shelf1, ev_3ldk0_rl05_Msg_Shelf2,
                    ev_3ldk0_rl04_199_findkey, ev_3ldk0_rl04_Msg_Hollow, ev_3ldk0_rl04_Msg_Walter;
int ev_3ldk0_rl00_window_trgchk(void);          /* 0: at the living room's window while it is haunted */

/* ---------------------------------------------------------------- msg_ev_3ldk0.c: the message programs */

extern unsigned int Msg3ldk0_007[], Msg3ldk0_069[], Msg3ldk0_006[], Msg3ldk0_070[], Msg3ldk0_012[], Msg3ldk0_012_yes[], Msg3ldk0_078[],
                    Msg3ldk0_077[], Msg3ldk0_065[], Msg3ldk0_072[], Msg3ldk0_093[], Msg3ldk0_088[], Msg3ldk0_089[], Msg3ldk0_108[],
                    Msg3ldk0_109[], Msg3ldk0_099[], Msg3ldk0_110[], Msg3ldk0_014[], Msg3ldk0_014_off[], Msg3ldk0_039[], Msg3ldk0_3073[],
                    Msg3ldk0_3071[], Msg3ldk0_3072[], Msg3ldk0_142[], Msg3ldk0_3069[], Msg3ldk0_3070[], Msg3ldk0_143[], Msg3ldk0_138[],
                    Msg3ldk0_138_off[], Msg3ldk0_147[], Msg3ldk0_147_card[], Msg3ldk0_149[], Msg3ldk0_150[], Msg3ldk0_152[],
                    Msg3ldk0_152_2[], Msg3ldk0_166_first[], Msg3ldk0_166[], Msg3ldk0_167[], Msg3ldk0_3088[], Msg3ldk0_3089[],
                    Msg3ldk0_169[], Msg3ldk0_196[], Msg3ldk0_FindLiberationKey[], Msg3ldk0_199[], Msg3ldk0_UseLiberationKey[],
                    Msg3ldk0_151[], Msg_1304_02[], Msg_1324_02[], Msg_1324_03[], Msg_1324_04[], Msg_1324_05[], Msg3ldk0_2211[],
                    Msg3ldk0_2212_WASH[], Msg3ldk0_2212_GET[], Msg3ldk0_2216[], Msg3ldk0_2217[], Msg3ldk0_2310[], Msg3ldk0_2219[],
                    Msg3ldk0_2320[], Msg3ldk0_1335[], Msg3ldk0_1336[], Msg3ldk0_1333[], Msg3ldk0_1334[], Msg3ldk0_PlateOfDesire[],
                    Msg3ldk0_PlateOfOrigin[], Msg3ldk0_PlateOfObservation[], Msg3ldk0_PlateOfChaos[], Msg3ldk0_plate_361[],
                    Msg3ldk0_plate_364[], Msg3ldk0_plate_365[], Msg3ldk0_CloseHole[], Msg_1330_02[], Msg_1330_03[], Msg_1330_09[],
                    Msg_1330_11[], Msg_1330_10[], Msg_1330_19[], Msg_1330_12[], Msg_1330_16[], Msg3ldk0_1331[], Msg_first5_1[],
                    Msg_first5_2[], Msg_first5_3[], Msg_first5_4[], Msg_first5_5[], Msg_1320_01[], Msg_1302_01[], Msg_1330_85[],
                    Msg_1330_86[], Msg_1330_87[], Msg_1330_88[], Msg_1320_02[], Msg_1302_02[], Msg_1330_81[], Msg_1330_82[],
                    Msg_1330_83[], Msg_1330_84[], Msg_1320_03[], Msg_1302_03[], Msg_1330_89[], Msg_1330_90[], Msg_1330_91[],
                    Msg_1330_92[], Msg_1320_04[], Msg_1302_04[], Msg_1330_93[], Msg_1330_94[], Msg_1330_95[], Msg_1330_96[],
                    Msg_1323_01[], Msg_1305_01[], Msg_1330_97[], Msg_1330_98[], Msg_1330_99[], Msg_1332_01[], Msg_1332_02[],
                    Msg_1323_02[], Msg_1305_02[], Msg_1332_03[], Msg_1332_04[], Msg_1332_05[], Msg_1332_06[], Msg_1321_06[],
                    Msg_1303_06[], Msg_1321_01[], Msg_1303_01[], Msg_1330_43[], Msg_1330_44[], Msg_1330_45[], Msg_1330_46[],
                    Msg_1330_47[], Msg_1321_12[], Msg_1303_03[], Msg_1330_34[], Msg_1330_35[], Msg_1330_36[], Msg_1330_37[],
                    Msg_1321_07[], Msg_1303_07[], Msg_1330_26[], Msg_1330_69[], Msg_1330_70[], Msg_1330_71[], Msg_1330_72[],
                    Msg_1321_08[], Msg_1303_08[], Msg_1330_60[], Msg_1330_61[], Msg_1330_62[], Msg_1330_63[], Msg_1330_64[],
                    Msg_1321_09[], Msg_1303_09[], Msg_1330_48[], Msg_1330_49[], Msg_1330_50[], Msg_1330_51[], Msg_1321_10[],
                    Msg_1303_10[], Msg_1330_52[], Msg_1330_53[], Msg_1330_54[], Msg_1330_55[], Msg_1321_11[], Msg_1303_11[],
                    Msg_1330_38[], Msg_1330_39[], Msg_1330_40[], Msg_1330_41[], Msg_1321_03[], Msg_1303_12[], Msg_1330_56[],
                    Msg_1330_57[], Msg_1330_58[], Msg_1330_59[], Msg_1330_20[], Msg_1321_13[], Msg_1303_13[], Msg_1330_73[],
                    Msg_1330_74[], Msg_1330_75[], Msg_1330_76[], Msg_1324_01[], Msg_1322_01[], Msg_1304_01[], Msg_1304_03[],
                    Msg_1304_04[], Msg_1304_05[], Msg_1304_06[], Msg_1303_05[], Msg_1330_18[], Msg_1330_77[], Msg_1330_78[],
                    Msg_1330_79[], Msg_1330_80[], Msg_1321_04[], Msg_1303_04[], Msg_1312_01[], Msg_1330_13[], Msg_1330_65[],
                    Msg_1330_66[], Msg_1330_67[], Msg_1330_68[], Msg_1325_03[], Msg_1325_02[], Msg_1306_01[], Msg_1307_03[],
                    Msg_1332_07[], Msg_1332_08[], Msg_1332_09[], Msg_1332_10[], Msg_1332_12[], Msg_1306_02[], Msg_1307_06[],
                    Msg_1312_02[], Msg_1312_04[], Msg_1306_03[], Msg_1307_04[], Msg_1312_03[], Msg_1306_04[], Msg_1307_01[],
                    Msg_1308_01[], Msg_1332_17[], Msg_1332_18[], Msg_1332_19[], Msg_1332_20[], Msg_1306_05[], Msg_1307_05[],
                    Msg_1307_02[], Msg_1308_02[], Msg_1332_13[], Msg_1332_14[], Msg_1332_15[], Msg_1332_16[], Msg_1309_01[],
                    Msg_1314_First[], Msg_1314_02[], Msg_1309_02[], Msg_1309_03[], Msg_1309_06[], Msg_1303_02[], Msg_1309_04[],
                    Msg_1309_05[], Msg3ldk0_1330_01[], Msg3ldk0_PlateOfOrigin_Exp[], Msg3ldk0_PlateOfOrigin_AfterSet[],
                    Msg3ldk0_PlateOfChaos_Exp[], Msg3ldk0_PlateOfChaos_AfterSet[], Msg3ldk0_PlateOfDesire_Exp[],
                    Msg3ldk0_PlateOfDesire_AfterSet[], Msg3ldk0_PlateOfObservation_Exp[], Msg3ldk0_PlateOfObservation_AfterSet[],
                    Msg_1330_27[], Msg_1338_01[], Msg_1338_02[], Msg_1338_03[], Msg_1338_04[], Msg_1338_05[], Msg_1338_06[],
                    Msg_1338_07[], Msg_1338_08[], Msg_1338_09[];

/* ---------------------------------------------------------------- ev_3ldk0.c */

void ev_3ldk0_stage_init(void);
void ev_3ldk0_stage_main(void);
void ev_3ldk0_stage_end(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
