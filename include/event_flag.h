/* The event flags: one bit for each thing that has happened, saved with the game. Ask and set them with the three macros; the names of the flags
   follow, first those of an enum, then #defines by place. A new name becomes a #define.

   Goes with it: ev_flags.h, the form of the tables (event/flags/event_flag_table_*.c) that say which flags an event waits for and which its end
   sets. A flag's number is not the event's number: event 3026 sets flag 506. In the scenes' lists: IF_FLAG and IF_NOT_FLAG (scene_obj_data.h); for
   doors: LDOOR_... in gamemain.h. */
#ifndef EVENT_FLAG_H
#define EVENT_FLAG_H

/* ---------------------------------------------------------------- event_flag.c */

typedef struct { unsigned char flag[320]; } EventFlag;          /* one bit per flag */
extern EventFlag event_flag;
/* The `do ... while (0)` is in the game's bytes (Sb03ManequinConstruct); as small functions they would change others */
#define EVENT_FLAG_CHECK(no) (event_flag.flag[(no) / 8] & (1 << ((no) & 7)))
#define EVENT_FLAG_ON(no) do { event_flag.flag[(no) / 8] |= 1 << ((no) & 7); } while (0)
#define EVENT_FLAG_OFF(no) do { event_flag.flag[(no) / 8] &= ~(1 << ((no) & 7)); } while (0)

/* ---------------------------------------------------------------- the flags. Most that several files use have a name here; a few more are named
   in the file that uses them, the rest stand as numbers. Who sets a flag: the tables, or the code of the event itself. */

enum {
    EVENT_JASPER_HAS_MILK = 513,                /* he has got the chocolate milk; the bottle stands there */
    EVENT_JASPER_OVER = 520,                    /* he is gone; the door of scene 20 opens */
    EVENT_FOREST_THING_FALLEN = 535,            /* the thing of scene 7 */
    EVENT_FOREST_LOOP = 539,                    /* Henry carries the rusty bloody key: door 14 of scene 13 leads back into scene 13 */
    EVENT_WHEELCHAIR_DOLL = 550,                /* the doll is put together */
    EVENT_MUSH_GROW = 707,                      /* the MUSH with ENEMY_STATUS_EVENT_2 grow */
    EVENT_MZ_LOCK_SOLVED = 716,                 /* the lock with numbers in scene 38 of the water prison */
    EVENT_ANDREW_ESCAPED = 728,
    EVENT_MZ_GATE_OPEN = 734,                   /* scene 33: its cover has risen by 30 cm */
    EVENT_BUILDING_GHOSTS = 915,                /* pick girl and FLAMES come into scene 4 of the building */
    EVENT_LIFT_MOVES = 925,                     /* a lift of the building, while it moves */
    EVENT_SCR_MAY_STAY = 942,                   /* the SCRATCH of the building: its time stands still, it need not leave the scene */
    EVENT_CLOCK_STARTED = 947,                  /* the clock of the building, scene 24: it is heard */
    EVENT_CLOCK_GOES = 948,                     /* its hands move, and the scene is no longer upside down */
    EVENT_SCR_LEFT = 959,                       /* the SCRATCH of the building has left scene 3; it comes back there once MAY_STAY is set */
    EVENT_LATTER_HALF = 1130,                   /* the second half of the game: set by event 42, the last demo of the apartments */
    EVENT_WHEELS_GONE = 1310,                   /* event 44: Eileen is found; no more WHEELs in the hospital */
    EVENT_FLAT_HAUNTED = 1311,                  /* event 163: the phenomena begin, and the flat heals no longer */
    EVENT_AFTER_PROLOGUE = 1504,
    EVENT_PHONE_MAY_RING = 1522,                /* the telephone, up to PHONE_OVER */
    EVENT_PHONE_TO_RING = 1523,
    EVENT_PHONE_RINGS = 1524,
    EVENT_PHONE_ANSWERED = 1525,
    EVENT_PHONE_OVER = 1526,                    /* from now on Eileen may sweep the hallway */
    EVENT_EILEEN_SWEEPS = 1527,
    EVENT_EILEEN_SWEPT = 1528,
    EVENT_WALL_SEEN = 1565,                     /* the wall with places for four plates is there */
    EVENT_WALL_GONE = 1567,
    EVENT_RADIO_NOISE_ONLY = 1570,              /* the radio only makes noise from now on */
    EVENT_FRONT_DOOR_OPEN = 1580,               /* the door of room 302 */
    EVENT_NO_WAKE_DEMO = 1595,                  /* Henry comes into the flat without a demo of waking up */
    EVENT_RADIO_ON = 1600,
    EVENT_TV_ON = 1617,                         /* it has been on in one of the rooms */
    EVENT_TV_DRAWN = 1618,                      /* its picture runs */
    EVENT_TV_OFF = 1619,                        /* it is off for good: Henry has gone through a hole of the bathroom since */
    EVENT_TV_LOOKED_AT = 1682,
    EVENT_RADIO_LEFT_ON = 1687,                 /* with the noise: it goes on when Henry comes back */
    EVENT_TUNNEL_PASSED = 1801,                 /* Henry has come out of the tunnel for the first time */
    EVENT_KABEBOSS_FALLEN = 1855,               /* the bodies of the Wall Men have come down, or there were none (game_spiral.c) */
    EVENT_LAST_FIGHT_START = 1904               /* Walter gets up */
};

/* the ending, and the way back to the flat */
#define EVENT_WALTER_KNOCKED_DOWN       4       /* the last fight is won (EventWalterKnockdownSetState): the ending begins */
#define EVENT_ENDING_1                  5       /* which ending it will be (event_epi.c); the fifth is 37 */
#define EVENT_ENDING_2                  6
#define EVENT_ENDING_3                  7
#define EVENT_ENDING_4                  8
#define EVENT_CAME_THROUGH_HOLE         36      /* Henry has come into the flat through a hole; cleared when he leaves it */
#define EVENT_ENDING_5                  37

/* the subway */
#define EVENT_SB_FIRST_DEMO_OVER        301     /* event 8, on arrival */
#define EVENT_SB01_DEMO_2_OVER          302     /* event 9, the second demo in scene 1: Cynthia no longer only stands there */
#define EVENT_SB02_DEMO_OVER            304     /* event 10, demos 3 and 4 in scene 2, by the doors of the toilets */
#define EVENT_SB03_HOLE_USED            305     /* event 76: Henry has gone into the hole in the toilets, scene 3 */
#define EVENT_SB03_MANNEQUIN            306     /* a camera of scene 3 waits for it (Sb03Manequin..., ev_subway0_etc.c) */
#define EVENT_SB15_BUTTON_PRESSED       311     /* event 85: the button in scene 15, which opens the train's doors */
#define EVENT_SB13_REACHED              314     /* event 86: Henry has been in scene 13 */
#define EVENT_SB_LAST_DEMO_OVER         315     /* event 17: he comes back to the flat */
#define EVENT_SB_SECOND_VISIT           316     /* he has come to the subway from the spiral stairs */
#define EVENT_SB20_DEMO_OVER            318     /* event 172, the demo in scene 20: before it there is no PICKGIRL of type 0, but for the one there */
#define EVENT_SB10_LADDER_DEMO_OVER     322     /* event 46: Eileen stays behind at the ladder of scene 10 ... */
#define EVENT_SB11_LADDER_DEMO_OVER     323     /* ... or, event 3081, of scene 11 */
#define EVENT_SB_PASS_FOUND             325     /* event 176: Henry has Cynthia's ticket */
#define EVENT_CYNTHIA_BACK              330     /* she follows Henry again. Without it Cynthia() removes her once event 10 is over */
#define EVENT_CYNTHIA_GONE              331     /* event 2226, demo 14: she is gone for good (cynthia.c) */
#define EVENT_SB18_TOYBOX_OPEN          332     /* event 2220 */
#define EVENT_SB_TRAIN_MOVED            336     /* event 2224: the train of scene 14 has moved; scene 22 takes its place */
#define EVENT_PLATE_OF_TEMPTATION_TAKEN 338     /* event 2227, scene 25 */
#define EVENT_SB_TRAIN_ON_MAP           339     /* the map shows the train: Henry was there in the first half of the game ... */
#define EVENT_SB_TRAIN_ON_MAP_AGAIN     340     /* ... and in the second. Until then it has the color of an old visit */
#define EVENT_SB23_FILM_OVER            343     /* event 2701, film 9, in scene 23 of the subway: from then on her curse shows */

/* the forest */
#define EVENT_FR_SECOND_VISIT           328     /* he has come to the forest from the spiral stairs. The door there sets this one ... */
#define EVENT_FR_SECOND_VISIT_B         523     /* ... and this one together; most events wait for this one */
#define EVENT_FR_FIRST_DEMO_OVER        501     /* event 90, on arrival */
#define EVENT_FR09_DOOR_LOCKED          504     /* Henry has found door 20 of scene 9 locked */
#define EVENT_FR19_DEMO_OVER            507     /* event 23 */
#define EVENT_FR17_DEMO_OVER            516     /* event 95: he has dug up the rusty bloody key */
#define EVENT_FR09_DOOR_OPEN            518     /* he has opened door 20 of scene 9 */
#define EVENT_FR20_DOOR_OPEN            521     /* the door of scene 20 has opened, after EVENT_JASPER_OVER */
#define EVENT_FR_LAST_DEMO_OVER         522     /* event 28: he comes back to the flat */
#define EVENT_FR16_DEMO_OVER            532     /* event 47, a demo in scene 16 of the forest */
#define EVENT_FR_LEFT_WITH_EILEEN       534     /* on the second visit: they have left the forest for the spiral stairs */
#define EVENT_TORCH_TAKEN               541     /* event 2260: he has taken the torch (ITEM_CLUB) in scene 19 */
#define EVENT_DOLLS_HEAD                544     /* Henry has found this part of the doll in the forest; the next four too */
#define EVENT_DOLLS_RIGHT_ARM           545
#define EVENT_DOLLS_LEFT_ARM            546
#define EVENT_DOLLS_RIGHT_LEG           547
#define EVENT_DOLLS_LEFT_LEG            548
#define EVENT_DOLL_PARTS_LAID           549     /* event 2268: all five are in the wheelchair of scene 23 */
#define EVENT_PLATE_OF_ORIGIN_TAKEN     562     /* event 2271, scene 20 */
#define EVENT_FR06_FILM_OVER            566     /* event 2702: before it the burning ghost is not remembered */
#define EVENT_FLAMES_WITHOUT_FIRE_MET   571     /* FLAMES of type 1 has been made once (en_flames.c) */

/* the water prison */
#define EVENT_MZ_FIRST_DEMO_OVER        701     /* event 31, on arrival */
#define EVENT_MZ_WATER_ON               711     /* event 224: the gate of scene 33 is open, water runs into the prison */
#define EVENT_MZ_LAST_DEMO_OVER         718     /* event 105: Henry comes back to the flat */
#define EVENT_MZ33_DEMO_OVER            719     /* event 186, the demo in scene 33 with which the second visit begins */
#define EVENT_MZ03_SEEN                 722     /* event 3096: Henry has been in scene 3 */
#define EVENT_MZ32_PLATE_READ           739     /* event 805: the plate about the water wheel */
#define EVENT_FAT_FILM                  740     /* event 2706, film 10 in scene 40, has been shown (en_fat.c) */
#define EVENT_MZ32_KEY_TAKEN            741     /* the key to door 2 is gone from the plate about the water wheel: only now can the plate be read */

/* the building */
#define EVENT_BD_SECOND_VISIT           721     /* Henry has come to the building from the spiral stairs */
#define EVENT_BD_FIRST_DEMO_OVER        901     /* event 111, on arrival */
#define EVENT_BD01_DEMO_OVER            905     /* event 35, a demo in scene 1; after it more Gumheads come */
#define EVENT_LIFT_USABLE               909     /* event 36, the first ride of the lift, is over */
#define EVENT_BD_LAST_DEMO_OVER         911     /* event 37: he comes back to the flat */
#define EVENT_BD_LOCK_SOLVED            934     /* the lock with numbers of the bar's door is open, on the first visit ... */
#define EVENT_BD16_LOOKED_UP            935     /* event 2251: the camera has turned to a place high up in scene 16 */
#define EVENT_CANDLE_BACK               943     /* Henry has put this thing back in its place; the next three too */
#define EVENT_VOLLEYBALL_BACK           944
#define EVENT_CAT_BACK                  945     /* the stuffed cat */
#define EVENT_BALL_BACK                 946     /* the billiard ball */
#define EVENT_BD_LOCK_SOLVED_2          950     /* ... and on the second */
#define EVENT_BD_SCENE_28_OPEN          953     /* event 3153, once the newspaper is read: doors lead to scene 28 in place of 23 */
#define EVENT_BD20_NEWSPAPER_READ       954     /* event 3154 */
#define EVENT_PLATE_OF_CHAOS_TAKEN      956     /* event 2253, scene 16 */
#define EVENT_BD03_FILM_OVER            957     /* event 2703, film 13 in scene 3 */
#define EVENT_CLOCK_DOOR_PASSED         2129    /* Henry has gone through the door to the clock's room: from now on it is heard only there */

/* the apartments */
#define EVENT_IE_FIRST_DEMO_OVER        1101    /* event 40, on arrival */
#define EVENT_WALTER_HAS_SPOKEN         1108    /* the man in the staircase, scene 1, for the first time */
#define EVENT_FLAT202_RINGS             1116    /* Henry has pressed the numbers in scene 7: the telephone of flat 202 rings, up to ... */
#define EVENT_FLAT202_ANSWERED          1117    /* ... this */
#define EVENT_KILLER_GOES               1120    /* event 135: Henry has come near the killer in scene 17 */
#define EVENT_FRIDGE_OPEN               1124    /* event 139 */
#define EVENT_DOLL_TAKEN                1145    /* Henry has taken Walter's doll (ev_home0_ie01_041_getdoll) */
#define EVENT_DOLL_OFFERED              1147    /* the doll lies there for him */
#define EVENT_LOCKER_OPEN               1148    /* event 3046, with the locker key */
#define EVENT_PAPER_5_FOUND             1197    /* event 3127, the torn red paper in the refrigerator */
#define EVENT_DOOR20_SOUND_OVER         1203    /* event 2280, in scene 24: from then on the man in scene 1 and the killer in scene 17 are gone */
#define EVENT_NO_LOOK_AT_WALTER         1218    /* Henry no longer turns his head to the man in scene 1 (SEARCH in the scene's list) */
#define EVENT_NO_LOOK_AT_KILLER         1219    /* the same for the place in scene 17 from where one can see Eileen */
#define EVENT_DOLL_KEY_FOUND            1556    /* event 143, in the flat: he has taken the key with the doll */
#define EVENT_DOOR_20_OPEN              2116    /* he has opened door 20, with that key */

/* the past home */
#define FATHER_FLAG_204                 1136    /* one for each of the six dark figures: Henry has touched it. The numbers are the events' */
#define FATHER_FLAG_205                 1178
#define FATHER_FLAG_206                 1179
#define FATHER_FLAG_207                 1180
#define FATHER_FLAG_208                 1181
#define FATHER_FLAG_209                 1182
#define EVENT_CM_FATHER_TOUCHED         1137    /* he has touched one of them, no matter which; event 55, the demo in scene 1, waits for it */
#define EVENT_CM01_DEMO_WELL            1138    /* which form of the demo in scene 1 (event 55) is played, by Eileen's curse ... */
#define EVENT_CM01_DEMO_CURSED          1185    /* ... The scene's list has the event three times, each with IF_FLAG (game_pasthome.c) */
#define EVENT_CM01_DEMO_SERIOUS         1186
#define EVENT_CM09_DEMO_WELL            1140    /* the same for the demo in scene 9 (event 58) */
#define EVENT_CM09_DEMO_CURSED          1187
#define EVENT_CM09_DEMO_SERIOUS         1188
#define EVENT_CM_FILM_OVER              1142    /* event 61, film 12 */
#define EVENT_CM21_DEMO_OVER            1175    /* event 49, a demo in scene 21 */
#define EVENT_CM01_DEMO_OVER            1191    /* event 55, a demo in scene 1 of the past home; the sketchbook is gone */
#define EVENT_CM_CORD_TAKEN             1192    /* event 58, the demo in which Henry takes the umbilical cord; Eileen is gone */
#define EVENT_CM_DOOR3_OPEN             1201    /* door 3 opens if this one is set, and 1139 of event 213 (doorfunc_cm.c) */

/* the hospital */
#define EVENT_HS_FIRST_DEMO_OVER        1301    /* event 155, on arrival */
#define EVENT_HS09_PHOTO_DOWN           1302    /* event 156, demo 41: the photo of scene 9 lies on the floor; event 44 sets it too */
#define EVENT_HS32_ROOMS_DEALT          1309    /* the rooms have been given to the doors of scene 32 */
#define EVENT_HS06_DEMO_OVER            1312    /* event 45, a demo in scene 6 of the hospital */
#define EVENT_HS04_LIFT_OPEN            1318    /* event 3077: he has called the lift, whose door in scene 4 is open from then on */
#define EVENT_HS13_CEILING_FELL         1323    /* this flag and the next each bring one more Wheelman into scene 32 */
#define EVENT_HS14_CAGE_FELL            1324
#define EVENT_HS14_CAGE_OPEN            1325    /* Henry has unlocked the cage's door */
#define EVENT_WHEEL_SEEN                1328    /* he has been in scene 31: from now on a Wheelman of type 1 is in scene 32 (en_wheel.c) */

/* the spiral stairs */
#define EVENT_KABEBOSS_DEAD             1857    /* the true Wall Man is dead (en_kabe_boss.c) */
#define EVENT_KABEBOSS_START            1858    /* event 2705, the film before the fight against the Wall Men */

/* Henry's flat. ..._BEGUN: a sound has begun; ..._STOPPED: it is over for good (ev_3ldk0_etc.c) */
#define EVENT_FIRST_WAKE_OVER           1501    /* event 63, the demo in which Henry wakes up for the first time */
#define EVENT_PEEPHOLE_USED             1508    /* event 3: he has looked through the peephole of the front door */
#define EVENT_BATH_NOISE_OVER           1513    /* event 4, the noise from the bathroom: from now on there is a hole in its wall */
#define EVENT_FURNITURE_STRAIGHT        1519    /* event 12: he has put a piece of furniture straight, after his first visit to the subway */
#define EVENT_WOKE_AFTER_SUBWAY         1530    /* event 18, the demo */
#define EVENT_FOREST_HOLE_ASKED         1534    /* event 89: he has been asked whether to go into the hole to the forest */
#define EVENT_RICHARD_IN_HALLWAY        1535    /* event 3025: he has seen him and Eileen through the peephole of the front door */
#define EVENT_BELL_BEGUN                1537    /* event 21. This, BELL2_BEGUN and VOICE_BEGUN are cleared when he enters the flat */
#define EVENT_BELL2_BEGUN               1539    /* event 30 */
#define EVENT_VOICE_BEGUN               1546    /* event 3032 */
#define EVENT_APARTMENTS_HOLE_ASKED     1554    /* event 39: as EVENT_FOREST_HOLE_ASKED, for the apartments */
#define EVENT_PEEPROOM_43_SEEN          1559    /* event 43: what he sees through the hole in the wall; Eileen's room is empty from then on */
#define EVENT_WAKE_DEMO_164             1569    /* event 164: he wakes, and the flat is haunted already */
#define EVENT_PICK_OF_HOPE_USED         1577    /* event 197: he has used the pick of hope at door 4 of the living room */
#define EVENT_LIBERATION_KEY_TAKEN      1579    /* event 199 */
#define EVENT_BELL_STOPPED              1594
#define EVENT_BELL2_STOPPED             1597
#define EVENT_VOICE_STOPPED             1599
#define EVENT_SHOWER_BEGUN              1613    /* event 2200 */
#define EVENT_SHOWER_STOPPED            1614
#define EVENT_KNOCK_BEGUN               1620    /* event 2203 */
#define EVENT_KNOCK_STOPPED             1621
#define EVENT_KNOCK2_BEGUN              1625    /* event 2207 */
#define EVENT_KNOCK2_STOPPED            1626
#define EVENT_WASHER_BEGUN              1628    /* event 2209 */
#define EVENT_WASHER_MOTOR              1630    /* its first sound is over */
#define EVENT_WASHER_STOPPED            1631
#define EVENT_DRYER_LOOKED_AT           1636    /* after it has sprayed blood: its text is another one from now on */
#define EVENT_PRISONERS_SHIRT_USED      1637    /* event 2217: with it comes film 10 in the water prison, and the FAT (en_fat.c) */

/* ---------------------------------------------------------------- event_flag.c */

void EventFlagInit(void);                       /* clears all: a new game */
void EventFlagDataSave(EventFlag *adr);
void EventFlagDataLoad(EventFlag *adr);

/* ---------------------------------------------------------------- event_flag_check.c */

int EventFlagCheckMayBegin(int event_no);       /* 1: the tables let it begin; also if no table has it */
void EventFlagSetFinish(int event_no);          /* sets and clears the flags of an event that is over */
int EventFlagCheckFinish(int event_no);         /* 1: its flags are as its end leaves them, 0: not, -1: not in the stage's table */
#endif
