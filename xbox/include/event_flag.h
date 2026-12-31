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

/* one for each memo: he has it. Which is which: item_param_memo_flag (game_gi_para.c) */
#define EVENT_MEMO_FIRST                101
#define EVENT_MEMO_LAST                 152

/* the subway */
#define EVENT_SB_FIRST_DEMO_OVER        301     /* event 8, on arrival */
#define EVENT_SB01_DEMO_2_OVER          302     /* event 9, the second demo in scene 1: Cynthia no longer only stands there */
#define EVENT_SB02_DEMO_OVER            304     /* event 10, demos 3 and 4 in scene 2, by the doors of the toilets */
#define EVENT_SB03_HOLE_USED            305     /* event 76: Henry has gone into the hole in the toilets, scene 3 */
#define EVENT_SB03_MANNEQUIN            306     /* a camera of scene 3 waits for it (Sb03Manequin..., ev_subway0_etc.c) */
#define EVENT_SB03_MANNEQUIN_SEEN       307     /* event 83: Henry has looked at her and the coin in her hand; only now can he take it (event 3021) */
#define EVENT_SB04_COIN_USED            309     /* event 84: he has gone through the turnstile with the coin; EVENT_SB20_COIN_USED is the later one */
#define EVENT_SB15_BUTTON_PRESSED       311     /* event 85: the button in scene 15, which opens the train's doors */
#define EVENT_SB14_VOICE_OVER           312     /* event 16: Cynthia's voice in scene 14 has called him to the turnstile */
#define EVENT_SB13_REACHED              314     /* event 86: Henry has been in scene 13 */
#define EVENT_SB_LAST_DEMO_OVER         315     /* event 17: he comes back to the flat */
#define EVENT_SB_SECOND_VISIT           316     /* he has come to the subway from the spiral stairs */
#define EVENT_SB20_DEMO_OVER            318     /* event 172, the demo in scene 20: before it there is no PICKGIRL of type 0, but for the one there */
#define EVENT_SB20_COIN_USED            319     /* event 173: on the second visit he has gone through the turnstile with the coin */
#define EVENT_SB20_NO_COIN_TOLD         320     /* event 3079, a text; its end clears this flag again at once, and nobody asks for it */
#define EVENT_SB10_LADDER_DEMO_OVER     322     /* event 46: Eileen stays behind at the ladder of scene 10 ... */
#define EVENT_SB11_LADDER_DEMO_OVER     323     /* ... or, event 3081, of scene 11 */
#define EVENT_SB22_NO_EILEEN_TOLD       324     /* event 175, the text that he cannot leave Eileen; its end clears this flag again, so the text comes each time */
#define EVENT_SB_PASS_FOUND             325     /* event 176: Henry has Cynthia's ticket */
#define EVENT_SB03_COIN_TAKEN           329     /* event 3021: he has taken the coin from the mannequin's hand */
#define EVENT_CYNTHIA_BACK              330     /* she follows Henry again. Without it Cynthia() removes her once event 10 is over */
#define EVENT_CYNTHIA_GONE              331     /* event 2226, demo 14: she is gone for good (cynthia.c) */
#define EVENT_SB18_TOYBOX_OPEN          332     /* event 2220 */
#define EVENT_SB24_KEY_BOUGHT           333     /* event 2221: he has got the key for scene 24 from the vending machine in scene 21 */
#define EVENT_SB_TRAIN_MOVED            336     /* event 2224: the train of scene 14 has moved; scene 22 takes its place */
#define EVENT_PLATE_OF_TEMPTATION_TAKEN 338     /* event 2227, scene 25 */
#define EVENT_SB_TRAIN_ON_MAP           339     /* the map shows the train: Henry was there in the first half of the game ... */
#define EVENT_SB_TRAIN_ON_MAP_AGAIN     340     /* ... and in the second. Until then it has the color of an old visit */
#define EVENT_SB23_FILM_OVER            343     /* event 2701, film 9, in scene 23 of the subway: from then on her curse shows */

/* the forest */
#define EVENT_FR_SECOND_VISIT           328     /* he has come to the forest from the spiral stairs. The door there sets this one ... */
#define EVENT_FR_SECOND_VISIT_B         523     /* ... and this one together; most events wait for this one */
#define EVENT_FR_FIRST_DEMO_OVER        501     /* event 90, on arrival */
#define EVENT_FR_WRITING_SEEN           502     /* event 249: he has seen one of the places with writing on them; from now on another text */
#define EVENT_JASPER_STONE_TALK         503     /* event 20: Jasper has spoken to Henry at the stone; after it one of two short demos plays there, at random */
#define EVENT_FR09_DOOR_LOCKED          504     /* Henry has found door 20 of scene 9 locked */
#define EVENT_JASPER_HOUSE_TALK         505     /* event 22: at the stone again, after EVENT_FR09_DOOR_LOCKED, he has spoken about the building */
#define EVENT_FR19_DEMO_OVER            507     /* event 23 */
#define EVENT_JASPER_OFFERED            509     /* event 24, scene 9: thirsty, he has said that he has something good, but that it is not free ... */
#define EVENT_JASPER_WANTS_MILK         510     /* event 3027: ... that he wants chocolate milk ... */
#define EVENT_JASPER_DREAMED            511     /* event 3028: ... and that he dreams of it. The demo in which he gets it sets all three */
#define EVENT_FR17_DEMO_OVER            516     /* event 95: he has dug up the rusty bloody key */
#define EVENT_JASPER_DRUNK_TALK         517     /* event 26: Henry has come back to him with the rusty bloody key: "You found it, huh?" */
#define EVENT_FR09_DOOR_OPEN            518     /* he has opened door 20 of scene 9 */
#define EVENT_FR20_DOOR_OPEN            521     /* the door of scene 20 has opened, after EVENT_JASPER_OVER */
#define EVENT_FR_LAST_DEMO_OVER         522     /* event 28: he comes back to the flat */
#define EVENT_FR16_DEMO_OVER            532     /* event 47, a demo in scene 16 of the forest */
#define EVENT_FR16_MEDAL_TAKEN          533     /* event 184: he has the medal of scene 16 */
#define EVENT_FR_LEFT_WITH_EILEEN       534     /* on the second visit: they have left the forest for the spiral stairs */
#define EVENT_FR09_SPADE_TAKEN          537     /* event 3108: he has taken the spade that Jasper gives for the milk */
#define EVENT_FR_TEXT_701_05_SEEN       538     /* a text in scenes 3 and 4; from the second time on it is text 701_04 (ev_forest0_text.c) */
#define EVENT_FR22_MEDAL_SET            540     /* event 185: the medal is in its place in scene 22; from there he can go on to the spiral stairs */
#define EVENT_TORCH_TAKEN               541     /* event 2260: he has taken the torch (ITEM_CLUB) in scene 19 */
#define EVENT_DOLLS_HEAD                544     /* Henry has found this part of the doll in the forest; the next four too */
#define EVENT_DOLLS_RIGHT_ARM           545
#define EVENT_DOLLS_LEFT_ARM            546
#define EVENT_DOLLS_RIGHT_LEG           547
#define EVENT_DOLLS_LEFT_LEG            548
#define EVENT_DOLL_PARTS_LAID           549     /* event 2268: all five are in the wheelchair of scene 23 */
#define EVENT_DOLLS_HEAD_LAID           557     /* events 3162 to 3166: he has laid this part into the wheelchair; the next four too */
#define EVENT_DOLLS_RIGHT_ARM_LAID      558
#define EVENT_DOLLS_LEFT_ARM_LAID       559
#define EVENT_DOLLS_RIGHT_LEG_LAID      560
#define EVENT_DOLLS_LEFT_LEG_LAID       561
#define EVENT_PLATE_OF_ORIGIN_TAKEN     562     /* event 2271, scene 20 */
#define EVENT_FR05_TEXT_702_02_SEEN     565     /* event 3199, a text in scene 5; then he gets Jasper's memo there (event 709) */
#define EVENT_FR06_FILM_OVER            566     /* event 2702: before it the burning ghost is not remembered */
#define EVENT_FR_LAKE_SEEN              567     /* event 2563: he has looked at the lake ... */
#define EVENT_FR_LAKE_SEEN_LATE         568     /* ... and once more in the second half of the game; nobody asks for this one */
#define EVENT_FLAMES_WITHOUT_FIRE_MET   571     /* FLAMES of type 1 has been made once (en_flames.c) */

/* the water prison */
#define EVENT_MZ_FIRST_DEMO_OVER        701     /* event 31, on arrival */
#define EVENT_MZ_WATER_ON               711     /* event 224: the gate of scene 33 is open, water runs into the prison */
#define EVENT_MZ_LAST_DEMO_OVER         718     /* event 105: Henry comes back to the flat */
#define EVENT_MZ33_DEMO_OVER            719     /* event 186, the demo in scene 33 with which the second visit begins */
#define EVENT_MZ03_SEEN                 722     /* event 3096: Henry has been in scene 3 */
#define EVENT_MZ_FEEL_OVER              724     /* the figure of ev_water0_feel.c has been there once */
#define EVENT_MZ23_NUMBER_NOTE_TAKEN    727     /* event 229: he has the note with the number for the lock (ITEM_PASSWORD_MEMO) */
#define EVENT_PLATE_OF_SURVEILLANCE_TAKEN 735   /* event 2306, scene 38: only now can the lock there be used */
#define EVENT_MZ32_PLATE_READ           739     /* event 805: the plate about the water wheel */
#define EVENT_FAT_FILM                  740     /* event 2706, film 10 in scene 40, has been shown (en_fat.c) */
#define EVENT_MZ32_KEY_TAKEN            741     /* the key to door 2 is gone from the plate about the water wheel: only now can the plate be read */

/* the building */
#define EVENT_BD_SECOND_VISIT           721     /* Henry has come to the building from the spiral stairs */
#define EVENT_BD_FIRST_DEMO_OVER        901     /* event 111, on arrival */
#define EVENT_BD01_DEMO_OVER            905     /* event 35, a demo in scene 1; after it more Gumheads come */
#define EVENT_LIFT_USABLE               909     /* event 36, the first ride of the lift, is over */
#define EVENT_BD_LAST_DEMO_OVER         911     /* event 37: he comes back to the flat */
#define EVENT_GHOSTS_KEY_TAKEN          929     /* event 2231: Henry has taken the key from the hand of the ghost pinned down in scene 7 */
#define EVENT_SPORTS_KEY_TAKEN          931     /* event 2232, scene 23: ITEM_ALBERT_SPORTS_KEY */
#define EVENT_BARTENDERS_MEMO_TAKEN     933     /* event 2234, scene 14 */
#define EVENT_BD_LOCK_SOLVED            934     /* the lock with numbers of the bar's door is open, on the first visit ... */
#define EVENT_BD16_LOOKED_UP            935     /* event 2251: the camera has turned to a place high up in scene 16 */
#define EVENT_BD16_DOOR4_TOUCHED        936     /* event 2252, a text at door 4 of scene 16: only after it can he take the plate of chaos */
#define EVENT_BALL_TAKEN                938     /* events 2236 to 2239: he has found the billiard ball, */
#define EVENT_CAT_TAKEN                 939     /* the stuffed cat, */
#define EVENT_VOLLEYBALL_TAKEN          940
#define EVENT_CANDLE_TAKEN              941     /* and the candle */
#define EVENT_CANDLE_BACK               943     /* Henry has put this thing back in its place; the next three too */
#define EVENT_VOLLEYBALL_BACK           944
#define EVENT_CAT_BACK                  945     /* the stuffed cat */
#define EVENT_BALL_BACK                 946     /* the billiard ball */
#define EVENT_BARTENDERS_MEMO2_TAKEN    949     /* event 2247, scene 14, on the second visit: the bar's new telephone number */
#define EVENT_BD_LOCK_SOLVED_2          950     /* ... and on the second */
#define EVENT_BD_SCENE_28_OPEN          953     /* event 3153, once the newspaper is read: doors lead to scene 28 in place of 23 */
#define EVENT_BD20_NEWSPAPER_READ       954     /* event 3154 */
#define EVENT_PLATE_OF_CHAOS_TAKEN      956     /* event 2253, scene 16 */
#define EVENT_BD03_FILM_OVER            957     /* event 2703, film 13 in scene 3 */
#define EVENT_CLOCK_DOOR_PASSED         2129    /* Henry has gone through the door to the clock's room: from now on it is heard only there */

/* the apartments */
#define EVENT_IE_FIRST_DEMO_OVER        1101    /* event 40, on arrival */
#define EVENT_IE24_DOOR21_LOCKED        1102    /* event 118: Henry has found the door of his own flat locked. Only events that never begin ask for it */
#define EVENT_LOCKER_KEY_SEEN           1106    /* event 122, scene 22: the text at the place of this key; then he can take it ... */
#define EVENT_LOCKER_KEY_TAKEN          1193    /* ... event 3122: ITEM_KEY_ROCKER106 */
#define EVENT_SUPERS_KEY_SEEN           1107    /* events 123 and 3124: the same for the superintendent's key; PICKGIRL comes after the first */
#define EVENT_SUPERS_KEY_TAKEN          1195
#define EVENT_PAPER_5_SEEN              1125    /* event 3126: the text before EVENT_PAPER_5_FOUND, at the open refrigerator */
#define EVENT_TORN_PAPER_SEEN           1126    /* events 140 and 3129, scene 13: the same for ITEM_TORN_RED_PAPER_MISS */
#define EVENT_TORN_PAPER_TAKEN          1199
#define EVENT_WALTER_HAS_SPOKEN         1108    /* the man in the staircase, scene 1, for the first time */
#define EVENT_IE_ALL_KEYS_TAKEN         1112    /* event 127, scene 9: Henry has the keys to all flats */
#define EVENT_FLAT202_CALLED            1115    /* event 130: he has pressed the numbers. Set together with the next one */
#define EVENT_FLAT202_RINGS             1116    /* Henry has pressed the numbers in scene 7: the telephone of flat 202 rings, up to ... */
#define EVENT_FLAT202_ANSWERED          1117    /* ... this */
#define EVENT_KILLER_GOES               1120    /* event 135: Henry has come near the killer in scene 17 */
#define EVENT_FRIDGE_OPEN               1124    /* event 139 */
#define EVENT_DOLL_TAKEN                1145    /* Henry has taken Walter's doll (ev_home0_ie01_041_getdoll) */
#define EVENT_DOLL_OFFERED              1147    /* the doll lies there for him */
#define EVENT_LOCKER_OPEN               1148    /* event 3046, with the locker key */
#define EVENT_IE_RED_PAPER_TAKEN        1150    /* event 3048, scene 9: Henry has the paper ITEM_RED_PAPER_3 */
#define EVENT_FLAT202_BELL              1153    /* set by ev_home0_bell, which never runs, and cleared when he answers; nobody asks for it */
#define EVENT_IE24_FOOTMARKS            1127    /* event 144, which does not exist: the footmarks of scene 24 would stay */
#define EVENT_DOOR20_KEY_SOUND          1128    /* event 3035: the sound at door 20 when he comes with its key; once */
#define EVENT_PAPER_1_IN_DOOR           1167    /* this red paper is in the crack of door 21 in scene 24, so its page is in room 302 ... */
#define EVENT_PAPER_2_IN_DOOR           1168    /* ... The first is there from the start; Henry puts the others there (ev_home0_etc.c) */
#define EVENT_PAPER_3_IN_DOOR           1169
#define EVENT_PAPER_4_IN_DOOR           1170
#define EVENT_PAPER_5_IN_DOOR           1171
#define EVENT_PAPER_6_IN_DOOR           1172
#define EVENT_IE06_GUN_LOOKED_AT        1215    /* its text is another one from now on */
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
#define EVENT_CM24_DEMO_OVER            1131    /* event 201: demo 25, when he comes out of room 302 into the hallway */
#define EVENT_CM21_BOOK_TAKEN           1174    /* event 3084: he has taken the picture book and the red book in scene 21, both at once */
#define EVENT_RED_DIARY_0803_TAKEN      1210    /* events 2322, 2324, 2325, scene 25: this page; the next two too. Event 49 waits for all three */
#define EVENT_RED_DIARY_0804_TAKEN      1211
#define EVENT_RED_DIARY_0805_TAKEN      1212
#define EVENT_CM21_DEMO_OVER            1175    /* event 49, a demo in scene 21 */
#define EVENT_CM01_DEMO_OVER            1191    /* event 55, a demo in scene 1 of the past home; the sketchbook is gone */
#define EVENT_CM_CORD_TAKEN             1192    /* event 58, the demo in which Henry takes the umbilical cord; Eileen is gone */
#define EVENT_CM_CORD_GIVEN             1202    /* the event that puts it among his things is over (ev_pasthome0_cm09_58_Item) */
#define EVENT_CM_DOOR3_OPEN             1201    /* door 3 opens if this one is set and EVENT_CM_DOOR3_CHAINS_GONE (doorfunc_cm.c) */

/* the hospital */
#define EVENT_HS_FIRST_DEMO_OVER        1301    /* event 155, on arrival */
#define EVENT_HS09_PHOTO_DOWN           1302    /* event 156, demo 41: the photo of scene 9 lies on the floor; event 44 sets it too */
#define EVENT_NURSE_MEMO_TAKEN          1304    /* event 158, scene 9 */
#define EVENT_HS32_ROOMS_DEALT          1309    /* the rooms have been given to the doors of scene 32 */
#define EVENT_HS06_DEMO_OVER            1312    /* event 45, a demo in scene 6 of the hospital */
#define EVENT_HS04_LIFT_OPEN            1318    /* event 3077: he has called the lift, whose door in scene 4 is open from then on */
#define EVENT_HS13_CEILING_FELL         1323    /* this flag and the next each bring one more Wheelman into scene 32 */
#define EVENT_HS14_CAGE_FELL            1324
#define EVENT_HS14_CAGE_OPEN            1325    /* Henry has unlocked the cage's door */
#define EVENT_WHEEL_SEEN                1328    /* he has been in scene 31: from now on a Wheelman of type 1 is in scene 32 (en_wheel.c) */

/* the spiral stairs */
#define EVENT_ST02_DOOR_UNLOCKED        1852    /* event 3120: the door between scene 2 of the stairs and scene 19 of the forest is unlocked */
#define EVENT_ST05_DIARY_TAKEN          1854    /* event 1400: the superintendent's diary */
#define EVENT_ST07_DOOR_OPEN            1856    /* event 3167: the door out of scene 7 opens after the Wall Men are beaten */
#define EVENT_KABEBOSS_DEAD             1857    /* the true Wall Man is dead (en_kabe_boss.c) */
#define EVENT_KABEBOSS_START            1858    /* event 2705, the film before the fight against the Wall Men */

/* Henry's flat. ..._BEGUN: a sound has begun; ..._STOPPED: it is over for good (ev_3ldk0_etc.c) */
#define EVENT_FIRST_WAKE_OVER           1501    /* event 63, the demo in which Henry wakes up for the first time */
#define EVENT_PROLOGUE_TEXT_SEEN        1503    /* event 65, a text in the living room; after it the demo with the ghost comes (event 67) */
#define EVENT_PROLOGUE_FILM_OVER        1505    /* event 68, film 1, after the prologue */
#define EVENT_WOKE_AFTER_PROLOGUE       1506    /* event 1, the demo in the bedroom after it: only now does the game itself begin, and the gauge is shown */
#define EVENT_BEDROOM_PHONE_TRIED       1507    /* event 2: demo 49, he has tried the telephone; its cord is cut */
#define EVENT_WINDOW_CYNTHIA_SEEN       1511    /* event 71: he has seen her from the window (room_outside_demomob.c); the noise in the bathroom waits for it */
#define EVENT_IRON_PIPE_TAKEN           1515    /* event 6, in the bathroom */
#define EVENT_BATH_HOLE_ASKED           1516    /* event 7: asked whether to go into the first hole, he has said yes; a no does not set it */
#define EVENT_WOKE_AFTER_WATER          1543    /* event 106, the demo */
#define EVENT_CASSETTE_PLAYED           1555    /* event 138: the cassette in the flat */
#define EVENT_WINDOW_AMBULANCE_SEEN     1558    /* event 146: the same for the ambulance; EVENT_PEEPROOM_43_SEEN waits for it */
#define EVENT_SMALL_KEY_TAKEN           1572    /* event 166: the page of the red diary with the key ITEM_SMALL_KEY */
#define EVENT_HIDDEN_ROOM_DEMO_OVER     1578    /* event 198: demo 66, he comes into the room behind the wall for the first time */
#define EVENT_LIBERATION_KEY_SEEN       1680    /* event 3198, a question where the key is; after a yes he can take it (EVENT_LIBERATION_KEY_TAKEN) */
#define EVENT_PEEPHOLE_USED             1508    /* event 3: he has looked through the peephole of the front door */
#define EVENT_BATH_NOISE_OVER           1513    /* event 4, the noise from the bathroom: from now on there is a hole in its wall */
#define EVENT_FURNITURE_STRAIGHT        1519    /* event 12: he has put a piece of furniture straight, after his first visit to the subway */
#define EVENT_WOKE_AFTER_SUBWAY         1530    /* event 18, the demo */
#define EVENT_FOREST_HOLE_ASKED         1534    /* event 89: asked whether to go into the hole to the forest, he has said yes */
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
#define EVENT_ITEMBOX_CLOSED            1607    /* he has closed the item box in the flat, for the first time */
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
#define EVENT_PEEPROOM_2024_SEEN        1663    /* this scene with Eileen has been seen through the hole in the wall (ev_3ldk0_peeproom.c) ... */
#define EVENT_PEEPROOM_2023_SEEN        1664    /* ... and this one, which never comes */
#define EVENT_PEEPDOOR_2034_SEEN        1665    /* the second scene with Richard has been seen through the front door (ev_3ldk0_peepdoor.c) */
#define EVENT_ITEMBOX_NOTICED           1512    /* event 72: the text about the item box is over; only now can it be opened */
#define EVENT_WAKE_DEMO_11              1518    /* event 11: he wakes after his arrival in the subway; the piece of furniture has been moved */
#define EVENT_FURNITURE_TEXT_OVER       1536    /* the text that comes once the furniture is straight again */
#define EVENT_SUPER_TRIES_KEY           1540    /* event 3031: he has seen the superintendent try his key, through the peephole of the front door ... */
#define EVENT_SUPER_WITH_EILEEN         1547    /* event 3033: ... and has seen him talk with Eileen */
#define EVENT_WATER_HOLE_ASKED          1541    /* event 99: as EVENT_FOREST_HOLE_ASKED, for the water prison */
#define EVENT_BUILDING_HOLE_ASKED       1549    /* event 110: the same for the building */
#define EVENT_HOSPITAL_HOLE_ASKED       1568    /* event 154: the same for the hospital, at the hole in the store room */
#define EVENT_PEEPROOM_AFTER_BUILDING_SEEN 1553 /* event 117: he has seen Eileen through the hole in the wall, after the building */
#define EVENT_PEEPROOM_2205_SEEN        1623    /* the same for a scene that never comes */
#define EVENT_PEEPDOOR_TEXT_SEEN        1622    /* event 2204: he has seen the text on the wall of the hallway */
#define EVENT_WALL_LOOKED_AT            1566    /* event 152: the wall with places for four plates has another text from now on */
#define EVENT_STORE_ROOM_SOUND_HEARD    1576    /* event 196 */
#define EVENT_RED_PAGE_5_TAKEN          1587    /* event 3072: ITEM_SCRAP_OF_RED_DIARY_2, the page that belongs to EVENT_PAPER_5_IN_DOOR */
#define EVENT_HAND_PRINT_1              1608    /* these five: a print of a hand is in the hallway, one more when he comes back from the subway ... */
#define EVENT_HAND_PRINT_2              1609    /* ... the forest ... */
#define EVENT_HAND_PRINT_3              1610    /* ... the water prison ... */
#define EVENT_HAND_PRINT_4              1611    /* ... the building ... */
#define EVENT_HAND_PRINT_5              1612    /* ... and the apartments */
#define EVENT_PLATE_OF_TEMPTATION_SET   1643    /* events 3157 to 3160: this plate is in its place in the wall; event 3156 waits for all four */
#define EVENT_PLATE_OF_ORIGIN_SET       1644
#define EVENT_PLATE_OF_SURVEILLANCE_SET 1645
#define EVENT_PLATE_OF_CHAOS_SET        1646
#define EVENT_PLATE_OF_TEMPTATION_SHOWN 1647    /* PlateDraw draws it: set when the same event begins, before ..._SET */
#define EVENT_PLATE_OF_ORIGIN_SHOWN     1648
#define EVENT_PLATE_OF_SURVEILLANCE_SHOWN 1649
#define EVENT_PLATE_OF_CHAOS_SHOWN      1650
#define EVENT_FAN_LOOKED_AT             1681    /* the text about the ceiling fan that has fallen down, which comes once */

/* the last stage */
#define EVENT_LS01_DEMO_OVER            1901    /* event 218: demo 68, on arrival */
#define EVENT_LS02_DEMO_OVER            1903    /* event 50: demo 69, in the ritual chamber */
#define EVENT_LAST_CHAMBER_LEFT         2051    /* event 219: after the last fight Henry is out of the ritual chamber */

/* What the doors ask for (doorfunc_*.c). ..._UNLOCKED: Henry has opened this lock; the number is the door's in its stage. The tables of the locks ask
   for them, and opening the lock sets them, there or as the event of using the key. The others are set by the events that stand beside them */
#define EVENT_SB_DOOR32_UNLOCKED        2117    /* and door 56, which stands at the same place later */
#define EVENT_SB_DOOR1_UNLOCKED         2118
#define EVENT_SB_DOOR70_UNLOCKED        2127    /* with the key ITEM_SB24_KEY */
#define EVENT_FR23_DOOR21_PASSED        527     /* event 180: asked at door 21, he has said yes and gone through */
#define EVENT_FR08_SIGN_READ            570     /* he has read the sign at door 8 of scene 8, which opens only then */
#define EVENT_MZ_DOOR2_UNLOCKED         2130    /* with the key ITEM_MZ_UPPER_KEY */
#define EVENT_MZ_DOOR3_UNLOCKED         2122
#define EVENT_MZ_DOOR7_UNLOCKED         2123
#define EVENT_MZ35_DOOR_UNLOCKED        2119    /* door 8; the demo with Andrew in scene 35 opens it too (ev_water0_demo.c) */
#define EVENT_MZ_DOOR9_UNLOCKED         2120
#define EVENT_MZ_DOOR10_UNLOCKED        2121
#define EVENT_MZ_DOOR42_UNLOCKED        2128    /* with the key ITEM_UNDERGROUND_KEY */
#define EVENT_BD_DOOR3_UNLOCKED         930     /* event 3151, with the key ITEM_GHOSTS_KEY */
#define EVENT_BD_DOOR6_UNLOCKED         932     /* event 2233, with the key ITEM_ALBERT_SPORTS_KEY */
#define EVENT_BD_DOOR21_UNLOCKED        2125
#define EVENT_IE_DOOR3_UNLOCKED         2101    /* with the superintendent's key; those that follow with the key to all flats */
#define EVENT_IE_DOOR1_UNLOCKED         2102
#define EVENT_IE_DOOR2_UNLOCKED         2103
#define EVENT_IE_DOOR6_UNLOCKED         2104
#define EVENT_IE_DOOR7_UNLOCKED         2105
#define EVENT_IE_DOOR8_UNLOCKED         2106
#define EVENT_IE_DOOR9_UNLOCKED         2107
#define EVENT_IE_DOOR10_UNLOCKED        2108
#define EVENT_IE_DOOR11_UNLOCKED        2109
#define EVENT_IE_DOOR12_UNLOCKED        2110
#define EVENT_IE_DOOR15_UNLOCKED        2111
#define EVENT_IE_DOOR16_UNLOCKED        2112
#define EVENT_IE_DOOR17_UNLOCKED        2113
#define EVENT_IE_DOOR18_UNLOCKED        2114
#define EVENT_IE_DOOR19_UNLOCKED        2115
#define EVENT_IE17_EILEEN_SEEN          1121    /* event 3034: he has seen Eileen from scene 17 */
#define EVENT_HS_DOOR10_UNLOCKED        2126    /* with the key ITEM_KEY_OF_SICKROOM */
#define EVENT_HS_DOOR34_UNLOCKED        1317    /* with the key ITEM_SMALL_KEY */
#define EVENT_CM_DOOR3_CHAINS_GONE      1139    /* event 213, which can begin when the six chains before door 3 are gone, has been there once */

/* ---------------------------------------------------------------- event_flag.c */

void EventFlagInit(void);                       /* clears all: a new game */
void EventFlagDataSave(EventFlag *adr);
void EventFlagDataLoad(EventFlag *adr);

/* ---------------------------------------------------------------- event_flag_check.c */

int EventFlagCheckMayBegin(int event_no);       /* 1: the tables let it begin; also if no table has it */
void EventFlagSetFinish(int event_no);          /* sets and clears the flags of an event that is over */
int EventFlagCheckFinish(int event_no);         /* 1: its flags are as its end leaves them, 0: not, -1: not in the stage's table */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
