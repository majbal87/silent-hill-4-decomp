/* sh4/game/eileen/eileen_event.c: what Eileen says and does of her own accord while she is with Henry, how her words are spoken and shown, and where
   she stands during some events of the game.

   What she does by herself are "event units", one of each kind:
     EIL_EVENT_CANCEL       she breaks off one of the others, with a sound if Henry has walked away from her
     EIL_EVENT_GET_LEFT     Henry gets 5 to 10 m ahead of her: "Don't go too fast..."
     EIL_EVENT_INSANE       the curse: mad talk, and the fits that hurt Henry
     EIL_EVENT_STAGE_TALK   she stands near him and says something about this world: each once, at least 30 seconds into a
                            world and five minutes apart
     EIL_EVENT_SCENE        what belongs to one place: in the forest she reads a child's diary that is written there; in the past home she goes to the
                            sketchbook; on the long escalator of the subway she comes to Henry
   EileenEventInit decides which of them there are in a scene.

   How a unit works: after major_timer frames, wakeup_check is asked in every frame. When it has said yes for a while (minor_timer_value), wakeup
   chooses what she says, and event_func runs in every frame until it calls EventFinish; then the timers begin again. Only one unit runs at a time,
   and the timers of the others stand still meanwhile. Its cancel_check can end it early.

   What she has said is remembered in EileenSaveData.flags, which is saved with the game.

   At the end of the file: her voice (EileenEventTalk), and functions for the events of the water prison, the subway and the building. */
#include "eileen.h"
#include "sys_sound.h"
#include "game_message.h"
#include "game_event.h"
#include "pc_sound.h"

typedef struct EventUnit {
    int major_timer;                            /* 00 frames until wakeup_check is asked again */
    int minor_timer;                            /* 04 frames for which it must still say yes without a break */
    int minor_timer_value;                      /* 08 where minor_timer begins */
    void (*reset)(struct EventUnit *ev);        /* 0c sets the timers */
    int (*wakeup_check)(EileenWork *eil);       /* 10 */
    int (*wakeup)(EileenWork *eil, struct EventUnit *ev);           /* 14 */
    int (*event_func)(EileenWork *eil, struct EventUnit *ev);       /* 18 0: there is no such event in this scene */
    int in_progress;                            /* 1c 1: event_func runs */
    sfWork work0;                               /* 20 these two: each unit's own, see its functions */
    sfWork work1;                               /* 24 */
    int (*cancel_check)(EileenWork *eil, struct EventUnit *ev);     /* 28 */
    int cancel_type;                            /* 2c CANCEL_... */
    EilMessage *event_message;                  /* 30 what she says; 0: nothing */
} EventUnit;                                    /* 0x34 bytes */
#define CANCEL_HENRY_LEFT 0                     /* he has walked away: she makes a sound */
#define CANCEL_HIT        1                     /* she was hit, touched by an enemy, or has an enemy to fight */

/* If several are ready in the same frame, the last of them begins. */
enum { EIL_EVENT_CANCEL, EIL_EVENT_GET_LEFT, EIL_EVENT_INSANE, EIL_EVENT_STAGE_TALK, EIL_EVENT_SCENE, EIL_EVENT_MAX };
#define EIL_EVENT_NONE          (-1)            /* event_in_progress */
typedef struct {
    EventUnit events[EIL_EVENT_MAX];            /* 000 */
    int event_in_progress;                      /* 104 EIL_EVENT_... */
} EilEventWork;                                 /* 0x108 bytes */

/* EileenSaveData.flags: two bits for each message, of which only the value EIL_FLAG_ON is ever set */
typedef struct {
    u8 hospital_words[2];                       /* 00 */
    u8 subway_words[2];                         /* 02 */
    u8 spiral_words[2];                         /* 04 */
    u8 forest_words[2];                         /* 06 */
    u8 water_words[2];                          /* 08 */
    u8 building_words[2];                       /* 0a */
    u8 apart_words[2];                          /* 0c */
    u8 forest_mystery_words[5];                 /* 0e */
    u8 eileen_events[1];                        /* 13 EIL_FLAG_LAST_DEAD */
} EilFlags;
#define EIL_FLAG_ON             1               /* the value: she has said or read it; for LAST_DEAD: it has happened */
#define EIL_FLAG_LAST_DEAD      0               /* in eileen_events: she died in the last fight */
#define FOREST_WORDS_INTRO      0               /* in forest_mystery_words: what she says before the first page */

typedef struct {                                /* a page of the diary in the forest */
    sgVec4 words_point;                         /* 00 where they are */
    sgVec4 stand_point;                         /* 10 where she stands to read them */
    int scene_no;                               /* 20 */
    int words_no;                               /* 24 which page, 1 to 16 */
} EilForestWords;                               /* 0x28 bytes */

typedef struct {
    short motion;                               /* 0 EIL_ANIME_... */
    char voice;                                 /* 2 place in eil_abnormal_messages, or INSANE_NO_WORDS */
    u8 look_henry;                              /* 3 1: she looks at him meanwhile */
    u8 insane_type;                             /* 4 a fit: EIL_INSANE_... + 1; 0: she only talks */
} EilInsaneType;                                /* 0x6 bytes */
#define INSANE_NO_WORDS         (-1)
#define INSANE_SIGNS_0          9               /* these two are only signs */
#define INSANE_SIGNS_1          10

typedef struct {
    sgVec4 pos;                                 /* 00 */
    float rot_y;                                /* 10 */
    int scene_no;                               /* 14 0: the end of the list */
} EilStandPoint;                                /* 0x18 bytes */

/* ---------------------------------------------------------------- what she says */

/* { pack, message, voice file, frames, last }. A message can have several parts, one after the other; `last` is how many more follow. With `frames`
   the part ends in that frame, counted from the beginning of the whole message; with 0, when its voice is over. The words are those of the English
   version. XBOX: the common pack (0) has 57 messages less in front of hers than the PC's, that of the apartments (11) one more. */
#define EIL_MESSAGE_END { -1, -1, 0, -1, -1 }

/* Henry goes too fast for her. Only the first eight are ever said (GetLeftWakeUp); the last even stands behind the end. */
static EilMessage eil_moving_messages[14] = {
    { MES_PACK_COMMON, 156, 30064, 0, 0 },      /* "Don't go too fast..." */
    { MES_PACK_COMMON, 157, 30065, 0, 0 },      /* "Don't go too far ahead..." */
    { MES_PACK_COMMON, 158, 30067, 0, 0 },      /* "My leg hurts..." */
    { MES_PACK_COMMON, 159, 30068, 0, 0 },      /* "I'm getting tired..." */
    { MES_PACK_COMMON, 164, 30074, 0, 0 },      /* "Henry, you're going too fast..." */
    { MES_PACK_COMMON, 165, 30076, 0, 0 },      /* "Please...don't leave me alone..." */
    { MES_PACK_COMMON, 163, 30072, 0, 0 },      /* "My leg..." */
    { MES_PACK_COMMON, 160, 30069, 0, 0 },      /* "I'm scared..." */
    { MES_PACK_COMMON, 168, 30080, 0, 0 },      /* "I'm scared... Please don't leave me..." */
    { MES_PACK_COMMON, 161, 30070, 0, 0 },      /* "Henry..." */
    { MES_PACK_COMMON, 162, 30071, 0, 0 },      /* "Where are we...?" */
    { MES_PACK_COMMON, 167, 30078, 0, 0 },      /* "I can't keep going...." */
    EIL_MESSAGE_END,
    { MES_PACK_COMMON, 166, 30077, 0, 0 }       /* "I'm feeling weak..." */
};

/* cursed; insane_types chooses among them */
static EilMessage eil_abnormal_messages[12] = {
    { MES_PACK_COMMON, 177, 30167, 0, 0 },      /* "I'm cold... Help me... It's him... He's coming in..." */
    { MES_PACK_COMMON, 178, 30168, 0, 0 },      /* "I'm scared!!" */
    { MES_PACK_COMMON, 179, 30169, 0, 0 },      /* "Where's mummy??" */
    { MES_PACK_COMMON, 180, 30170, 0, 0 },      /* "Daddy...? Where's daddy???" */
    { MES_PACK_COMMON, 181, 30171, 0, 0 },      /* "Mummy... Wake up... Let me in..." */
    { MES_PACK_COMMON, 182, 30172, 0, 0 },      /* "Jo...se...ph......" */
    { MES_PACK_COMMON, 183, 30173, 0, 0 },      /* "Hen...ry... Towns...hend..." */
    { MES_PACK_COMMON, 184, 30176, 0, 0 },      /* "And God said, thou must return to the wellspring of sin..." */
    { MES_PACK_COMMON, 185, 30181, 0, 0 },
    /* "And God said, separate from the flesh too, she who is the Mother Reborn and he who is the final Receiver of Wisdom..." */
    { MES_PACK_COMMON, 186, 30186, 0, 0 },      /* "...#*%...!$@#<..." */
    { MES_PACK_COMMON, 187, 30188, 0, 0 },      /* "...=@##%*...#!'@#$#%...*@#..." */
    EIL_MESSAGE_END
};

/* the sounds she makes when Henry walks away while she speaks; only the first three are used */
static int eil_talkquit_sounds[7] = {
    EIL_SE_TALK_QUIT, EIL_SE_PUSHED, EIL_SE_CRY_3, EIL_SE_CRY_0, EIL_SE_CRY_1, EIL_SE_CRY_2, EIL_SE_DAMAGE_LARGE
};

/* The worlds: what she says there about the place, each once and in this order. */
static EilMessage eil_hospital_messages[6] = {
    { MES_PACK_HOSPITAL, 52, 30096, 0, 0 },     /* "This is a nightmare... It can't be happening..." */
    { MES_PACK_HOSPITAL, 54, 30100, 0, 0 },     /* "The boy that helped me... I wonder if he's okay..." */
    { MES_PACK_HOSPITAL, 55, 30102, 0, 0 },     /* "How did I get into this...?" */
    { MES_PACK_HOSPITAL, 56, 30104, 0, 0 },     /* "That man with the coat... Something about him isn't right." */
    { MES_PACK_HOSPITAL, 53, 30098, 0, 0 },     /* "Down? Where could that be...?" */
    EIL_MESSAGE_END
};
static EilMessage eil_spiral_messages[5] = {
    { MES_PACK_COMMON, 173, 30106, 0, 0 },      /* "What is this place?" */
    { MES_PACK_COMMON, 174, 30107, 0, 0 },      /* "This is just horrible..." */
    { MES_PACK_COMMON, 175, 30108, 0, 0 },      /* "I wonder what could be down there..." */
    { MES_PACK_COMMON, 176, 30109, 0, 0 },      /* "This must be what Hell is like..." */
    EIL_MESSAGE_END
};
static EilMessage eil_subway_messages[6] = {
    { MES_PACK_SUBWAY, 48, 30112, 0, 0 },       /* "I wonder if Joseph is still alive..." */
    { MES_PACK_SUBWAY, 49, 30115, 0, 0 },       /* "This looks like South Ashfield Station..." */
    { MES_PACK_SUBWAY, 50, 30116, 0, 0 },       /* "This looks like the station closest to our apartment..." */
    { MES_PACK_SUBWAY, 51, 30120, 0, 1 },       /* "I used to live in North Ashfield..." */
    { MES_PACK_SUBWAY, 52, 30123, 0, 0 },       /* "I used this subway all the time when I was younger..." */
    EIL_MESSAGE_END
};
static EilMessage eil_forest_messages[5] = {
    { MES_PACK_FOREST, 77, 30126, 0, 0 },       /* "Could this be...Silent Hill woods...?" */
    { MES_PACK_FOREST, 78, 30131, 60, 1 },      /* "I'm pretty sure that somewhere in these woods," */
    { MES_PACK_FOREST, 79, 0, 170, 0 },         /* "is an orphanage called "Wish House"..." */
    { MES_PACK_FOREST, 80, 30132, 0, 0 },       /* "I studied archaeology back in college, but..." */
    EIL_MESSAGE_END
};
static EilMessage eil_water_messages[6] = {
    { MES_PACK_WATER, 18, 30135, 0, 0 },        /* "It's so damp and gross here..." */
    { MES_PACK_WATER, 19, 30136, 0, 1 },        /* "Could this be...that Silent Hill cult...?" */
    { MES_PACK_WATER, 20, 30138, 0, 0 },        /* "The place where they kept all those kids locked up...?" */
    { MES_PACK_WATER, 21, 30140, 0, 0 },        /* "I wonder if this is where that boy was kept too..." */
    { MES_PACK_WATER, 22, 30143, 0, 0 },        /* "That article that Joseph said he was writing... Was it about this place?" */
    EIL_MESSAGE_END
};
static EilMessage eil_building_messages[6] = {
    { MES_PACK_BUILDING, 37, 30146, 0, 0 },     /* "I remember this place... It looks a lot like downtown Ashfield..." */
    { MES_PACK_BUILDING, 38, 30149, 0, 0 },     /* "Are you...okay?" */
    { MES_PACK_BUILDING, 39, 30153, 0, 0 },     /* "Considering the circumstances, I guess we're doing pretty good, huh..." */
    { MES_PACK_BUILDING, 40, 30154, 0, 0 },     /* "Is this really what happened to the city...? Or are we just going insane...?" */
    { MES_PACK_BUILDING, 41, 30155, 0, 0 },     /* "I'm in too much pain for it to be a dream... Plus, I can see you so clearly..." */
    EIL_MESSAGE_END
};
static EilMessage eil_apart_messages[4] = {
    { MES_PACK_PAST_HOME, 77, 30156, 0, 0 },    /* "This is our apartment building, but...now it looks like some kind of nightmare." */
    { MES_PACK_PAST_HOME, 78, 30159, 0, 0 },    /* "We can't get out of here...?" */
    { MES_PACK_PAST_HOME, 79, 30163, 0, 0 },    /* "That boy... I feel so sorry for him." */
    EIL_MESSAGE_END
};
static EilMessage *eil_stage_words[12] = {              /* by GAME_STAGE_... */
    0, 0, eil_subway_messages, eil_forest_messages, eil_water_messages, eil_building_messages, 0, eil_hospital_messages, eil_apart_messages,
    0, 0, eil_spiral_messages
};

#define FR MES_PACK_FOREST                      /* short, for these two tables */
/* The diary of a child who is kept in a "round cell" and wants to find his mother in Ashfield. Its pages are spread over the forest. By
   EilForestWords.words_no; 0 is what she says before the first page: "I can read this writing... It looks like some kind of a diary..." The pages:
   October 1 to 6, 13 to 18, 21, 28, February 10, March 17. */
static EilMessage eil_forest_words_messages[50] = {
    { FR, 81, 30216, 0, 0 },
    { FR, 82, 30217, 130, 2 }, { FR, 83, 0, 280, 1 }, { FR, 84, 0, 400, 0 },
    { FR, 88, 30219, 90, 2 }, { FR, 89, 0, 230, 1 }, { FR, 90, 0, 300, 0 },
    { FR, 93, 30221, 100, 2 }, { FR, 94, 0, 240, 1 }, { FR, 95, 0, 320, 0 },
    { FR, 99, 30223, 100, 1 }, { FR, 100, 0, 240, 0 },
    { FR, 102, 30225, 115, 1 }, { FR, 103, 0, 300, 0 },
    { FR, 106, 30227, 70, 2 }, { FR, 107, 0, 175, 1 }, { FR, 108, 0, 310, 0 },
    { FR, 111, 30229, 100, 2 }, { FR, 112, 0, 280, 1 }, { FR, 113, 0, 360, 0 },
    { FR, 117, 30231, 115, 1 }, { FR, 118, 0, 375, 0 },
    { FR, 122, 30233, 120, 2 }, { FR, 123, 0, 275, 1 }, { FR, 124, 0, 370, 0 },
    { FR, 127, 30235, 110, 2 }, { FR, 128, 0, 190, 1 }, { FR, 129, 0, 340, 0 },
    { FR, 132, 30237, 120, 2 }, { FR, 133, 0, 245, 1 }, { FR, 134, 0, 460, 0 },
    { FR, 138, 30239, 100, 3 }, { FR, 139, 0, 220, 2 }, { FR, 140, 0, 350, 1 }, { FR, 141, 0, 495, 0 },
    { FR, 146, 30241, 110, 3 }, { FR, 147, 0, 315, 2 }, { FR, 148, 0, 530, 1 }, { FR, 149, 0, 690, 0 },
    { FR, 154, 30243, 110, 2 }, { FR, 155, 0, 240, 1 }, { FR, 156, 0, 390, 0 },
    { FR, 160, 30245, 120, 2 }, { FR, 161, 0, 315, 1 }, { FR, 162, 0, 410, 0 },
    { FR, 166, 30247, 120, 3 }, { FR, 167, 0, 245, 2 }, { FR, 168, 0, 500, 1 }, { FR, 169, 0, 560, 0 },
    EIL_MESSAGE_END
};

/* the same when she is cursed (EileenEventFRReadStyle): now she reads it as the child has written it: "He told me two rite watever" */
static EilMessage eil_forest_words_cursed_messages[46] = {
    { FR, 81, 30216, 0, 0 },
    { FR, 85, 30218, 140, 2 }, { FR, 86, 0, 200, 1 }, { FR, 87, 0, 300, 0 },
    { FR, 91, 30220, 180, 1 }, { FR, 92, 0, 300, 0 },
    { FR, 96, 30222, 130, 2 }, { FR, 97, 0, 290, 1 }, { FR, 98, 0, 430, 0 },
    { FR, 101, 30224, 175, 0 },
    { FR, 104, 30226, 135, 1 }, { FR, 105, 0, 270, 0 },
    { FR, 109, 30228, 170, 1 }, { FR, 110, 0, 350, 0 },
    { FR, 114, 30230, 150, 2 }, { FR, 115, 0, 260, 1 }, { FR, 116, 0, 345, 0 },
    { FR, 119, 30232, 130, 2 }, { FR, 120, 0, 190, 1 }, { FR, 121, 0, 330, 0 },
    { FR, 125, 30234, 140, 1 }, { FR, 126, 0, 300, 0 },
    { FR, 130, 30236, 150, 1 }, { FR, 131, 0, 250, 0 },
    { FR, 135, 30238, 70, 2 }, { FR, 136, 0, 190, 1 }, { FR, 137, 0, 430, 0 },
    { FR, 142, 30240, 65, 3 }, { FR, 143, 0, 200, 2 }, { FR, 144, 0, 320, 1 }, { FR, 145, 0, 490, 0 },
    { FR, 150, 30242, 180, 3 }, { FR, 151, 0, 330, 2 }, { FR, 152, 0, 550, 1 }, { FR, 153, 0, 760, 0 },
    { FR, 157, 30244, 80, 2 }, { FR, 158, 0, 210, 1 }, { FR, 159, 0, 400, 0 },
    { FR, 163, 30246, 80, 2 }, { FR, 164, 0, 230, 1 }, { FR, 165, 0, 480, 0 },
    { FR, 170, 30248, 165, 3 }, { FR, 171, 0, 330, 2 }, { FR, 172, 0, 500, 1 }, { FR, 173, 0, 730, 0 },
    EIL_MESSAGE_END
};

/* { where the page is }, { where she stands to read it }, scene, page. Those of one scene must stand together (ForestReadEventCreate). */
static EilForestWords forest_words[16] = {
    { { -601.6764f, -100.0f, -48.703125f, 0.0f }, { -460.0f, -52.0f, -29.0f, 0.0f }, SCENE_FR01_ARRIVAL, 6 },
    { { 410.32358f, -100.0f, 213.29688f, 0.0f }, { 370.0f, -45.0f, 72.0f, 0.0f }, SCENE_FR01_ARRIVAL, 5 },
    { { 614.3236f, -100.0f, 103.296875f, 0.0f }, { 516.0f, -48.0f, -69.0f, 0.0f }, SCENE_FR01_ARRIVAL, 4 },
    { { 845.79883f, -0.086548f, -700.25586f, 0.0f }, { 895.0f, 125.0f, -516.0f, 0.0f }, 5, 1 },
    { { 1500.0f, -150.0f, 3190.0f, 0.0f }, { 1350.0f, 0.0f, 3200.0f, 0.0f }, SCENE_FR23_BURNT_HOUSE, 12 },
    { { 4250.0f, -150.0f, 3800.0f, 0.0f }, { 4200.0f, 0.0f, 3970.0f, 0.0f }, SCENE_FR23_BURNT_HOUSE, 9 },
    { { 42.0f, -100.0f, 1226.0f, 0.0f }, { -115.0f, 0.0f, 1200.0f, 0.0f }, SCENE_FR23_BURNT_HOUSE, 16 },
    { { 294.0f, -324.0f, -580.0f, 0.0f }, { 437.0f, 0.0f, -418.0f, 0.0f }, 17, 7 },
    { { 308.0f, -60.0f, -586.0f, 0.0f }, { 266.0f, 0.0f, -358.0f, 0.0f }, 18, 8 },
    { { 36.0f, -60.0f, -586.0f, 0.0f }, { -7.0f, 0.0f, -360.0f, 0.0f }, 18, 10 },
    { { -1732.0f, -510.0f, 2058.0f, 0.0f }, { -1891.0f, -240.0f, 1780.0f, 0.0f }, 18, 11 },
    { { -748.0f, -172.0f, -696.0f, 0.0f }, { -1027.0f, 0.0f, -742.0f, 0.0f }, 19, 3 },
    { { -1076.0f, -172.0f, 1336.0f, 0.0f }, { -1095.0f, 0.0f, 1140.0f, 0.0f }, 19, 2 },
    { { 179.13281f, -52.997803f, 2670.0f, 0.0f }, { 186.13281f, 22.0f, 2525.0f, 0.0f }, 16, 15 },
    { { -362.8672f, -100.9978f, 1036.0f, 0.0f }, { -194.13281f, 0.0f, 1080.0f, 0.0f }, 16, 14 },
    { { 735.1328f, -118.9978f, -744.0f, 0.0f }, { 600.0f, 1.0f, -690.0f, 0.0f }, 16, 13 }
};

static sgVec4 cm01_book_position = { 47.0f, 0.0f, 182.0f, 0.0f };               /* the sketchbook in the past home */

/* What the curse makes her do: the more cursed she is, the further down (InsaneWakeUp). { motion, voice, look_henry, insane_type } */
static EilInsaneType insane_types[13] = {
    { EIL_ANIME_STAND_BY_5, 1, 1, 0 },          /* "I'm scared!!" */
    { EIL_ANIME_WAIT, 0, 1, 0 },                /* "I'm cold... Help me..." */
    { EIL_ANIME_STAND_BY_5, 2, 0, 0 },          /* "Where's mummy??" */
    { EIL_ANIME_STAND_BY_3, 3, 0, 0 },          /* "Daddy...?" */
    { EIL_ANIME_STAND_BY_3, 4, 0, 0 },          /* "Mummy... Wake up..." */
    { EIL_ANIME_WAIT, 5, 1, 0 },                /* "Jo...se...ph" */
    { EIL_ANIME_WAIT, 6, 1, 0 },                /* "Hen...ry... Towns...hend..." */
    { EIL_ANIME_WAIT, 7, 0, 0 },                /* "And God said ..." */
    { EIL_ANIME_WAIT, 8, 0, 0 },                /* "And God said ..." */
    { 0, INSANE_NO_WORDS, 0, EIL_INSANE_CRIES + 1 },    /* from here on fits: this one for 4 to 6 seconds */
    { 0, INSANE_NO_WORDS, 0, EIL_INSANE_ONCE + 1 },     /* its one animation, to the end */
    { 0, INSANE_SIGNS_0, 0, EIL_INSANE_WORDS + 1 },
    { 0, INSANE_SIGNS_1, 0, EIL_INSANE_WORDS + 1 }      /* it may last longer */
};
static sgVec4 cm01_stand_position = { -179.0f, 0.0f, 182.0f, 0.0f };            /* not used */

static EilEventWork eil_event_work;
static int stage_talk_long_timer;               /* frames until she may speak about the stage again */
static int stage_talk_current_stage;            /* GAME_STAGE_... for which that timer was last started */
static sfObj *stand_obj;                        /* the Eileen who is seen through a peephole; 0: none */

static int EilEventNormalTalk(EileenWork *eil, EventUnit *ev);
static int EilEventStandTalk(EileenWork *eil, EventUnit *ev);
static int EilEventInsane(EileenWork *eil, EventUnit *ev);
static int EilEventForestReadWords(EileenWork *eil, EventUnit *ev);
static int EilEventCMStand(EileenWork *eil, EventUnit *ev);
static int EilEventSubwayEscalator(EileenWork *eil, EventUnit *ev);
static int EilEventCancelTalk(EileenWork *eil, EventUnit *ev);

/* ---------------------------------------------------------------- messages and flags */

/* Returns how many messages the table has; the parts of one count as one. */
static int EilMessageCount(EilMessage *message_table)
{
    EilMessage *emes = message_table;
    int n;

    if (!emes) return 0;
    for (n = 0; emes->last >= 0; n++) emes += emes->last + 1;
    return n;
}

/* Returns the first part of message idx, or 0 if there is none. */
// XBOX 0x00051910 PC 0x0044b7e0
static EilMessage *EilMessagePickup(EilMessage *message_table, int idx)
{
    EilMessage *emes = message_table;
    int n;

    if (!emes) return 0;
    for (n = 0; ; n++) {
        if (emes->last < 0) return 0;
        if (n == idx) break;
        emes += emes->last + 1;
    }
    return emes;
}

/* Returns the flags for what she says about this stage; 0: she says nothing there. */
// XBOX 0x00051940 PC 0x0044b810
static u8 *EilEventMessageFlags(int stage_no)
{
    EilFlags *flags = (EilFlags *)EileenSaveDataFlags();

    switch (stage_no) {
    case GAME_STAGE_HOSPITAL: return flags->hospital_words;
    case GAME_STAGE_SPIRAL: return flags->spiral_words;
    case GAME_STAGE_SUBWAY: return flags->subway_words;
    case GAME_STAGE_FOREST: return flags->forest_words;
    case GAME_STAGE_WATER: return flags->water_words;
    case GAME_STAGE_BUILDING: return flags->building_words;
    case GAME_STAGE_PAST_HOME: return flags->apart_words;
    }
    return 0;
}

static u8 *EilEventMessageForestWordsFlags(void)
{
    EilFlags *flags = (EilFlags *)EileenSaveDataFlags();

    return flags->forest_mystery_words;
}

static u8 *EilEventFlags(void)
{
    EilFlags *flags = (EilFlags *)EileenSaveDataFlags();

    return flags->eileen_events;
}

/* These two read and set the two bits of number no. Bits are only set, never cleared. */
static int EilEventFlagValue(u8 *flags, int no)
{
    int offset = no / 4;
    int value = flags[offset];

    return value >> (no % 4) * 2 & 3;
}

static void EilEventFlagSetValue(u8 *flags, int no, unsigned int value)
{
    unsigned int org_value;
    int offset;

    value &= 3;
    offset = no / 4;
    org_value = flags[offset];
    org_value |= value << (no % 4) * 2;
    flags[offset] = org_value;
}

/* ---------------------------------------------------------------- event units */

static void EventUnitClear(EventUnit *ev)
{
    sgQzero(ev, sizeof(EventUnit));
}

/* One frame of waiting. Returns 1 when it is time to begin, and goes on doing so while wakeup_check says yes. */
static int EventUnitProcess(EventUnit *ev, EileenWork *eil)
{
    if (!ev->event_func) return 0;
    if (ev->in_progress) return 0;
    if (ev->major_timer > 0) {
        ev->major_timer--;
        return 0;
    }

    if (ev->wakeup_check(eil)) ev->minor_timer--;
    else ev->minor_timer = ev->minor_timer_value;
    if (ev->minor_timer < 0) return 1;
    return 0;
}

/* Returns 1 if it runs now. wakeup may still say no; if it has not set the timers again, it is asked again in the next frame. */
static int EventUnitStart(EventUnit *ev, EileenWork *eil)
{
    if (ev->wakeup(eil, ev)) ev->in_progress = 1;
    return ev->in_progress;
}

static int EventUnitCancelCheck(EventUnit *ev, EileenWork *eil)
{
    if (ev->cancel_check) return ev->cancel_check(eil, ev);
    return 0;
}

static void EventUnitDo(EventUnit *ev, EileenWork *eil)
{
    if (ev->in_progress && ev->event_func) ev->event_func(eil, ev);
}

static void EventUnitReset(EventUnit *ev)
{
    if (ev->event_func) {
        if (ev->reset) ev->reset(ev);
        ev->minor_timer = ev->minor_timer_value;
        ev->in_progress = 0;
    }
}

#define EVENT_SET_TIMER(ev, major, minor) (ev)->major_timer = (major); (ev)->minor_timer_value = (minor); (ev)->in_progress = 0

/* ---------------------------------------------------------------- GET_LEFT: Henry goes too fast for her */

/* At most twice a minute; never in the past home. */

// XBOX 0x000519a0 PC 0x0044b870
static void GetLeftTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 900, 90);
}

/* She walks after him, and he is 5 to 10 m away. */
// XBOX 0x000519c0 PC 0x0044b890
static int GetLeftWakeupCheck(EileenWork *eil)
{
    PlayerExtInfo *info = &player_ext_info[1];

    if (info->status != PLAYER_STAT_MOVE) return 0;
    if (eil->distance_to_henry < METER(5.0f)) return 0;
    if (eil->distance_to_henry > METER(10.0f)) return 0;
    return 1;
}

// XBOX 0x00051a00 PC 0x0044b8d0
static int GetLeftCancelCheck(EileenWork *eil, EventUnit *ev)
{
    if (eil->hit_status == EIL_HIT_HENRY_ATTACK || eil->hit_status == EIL_HIT_ENEMY_ATTACK) {
        ev->cancel_type = CANCEL_HIT;
        return 1;
    }
    return 0;
}

// XBOX 0x00051a30 PC 0x0044b900
static int GetLeftWakeUp(EileenWork *eil, EventUnit *ev)
{
    int mes_no;
    EilMessage *emes;

    EilMessageCount(eil_moving_messages);       /* the result is not used: she chooses among the first eight, though there are twelve */
    mes_no = sgMathRandI() & 7;
    emes = EilMessagePickup(eil_moving_messages, mes_no);
    ev->event_message = emes;
    return 1;
}

// XBOX 0x000531c0 PC 0x0044d1a0
static void GetLeftEventCreate(EventUnit *ev)
{
    ev->reset = GetLeftTimerReset;
    ev->wakeup_check = GetLeftWakeupCheck;
    ev->wakeup = GetLeftWakeUp;
    ev->cancel_check = GetLeftCancelCheck;
    ev->event_func = EilEventNormalTalk;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- STAGE_TALK: she stands near him and speaks about the place */

/* In the worlds that eil_stage_words has words for. */

// XBOX 0x00051ab0 PC 0x0044b980
static void StageTalkTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 150, 45);
}

/* She stands still, within 3 m of him, nobody threatens her, he is not about to leave, and she is not too cursed. */
// XBOX 0x00051ad0 PC 0x0044b9a0
static int StageTalkWakeUpCheck(EileenWork *eil)
{
    PlayerExtInfo *info = &player_ext_info[1];

    if (eil->battle_target) return 0;
    if (eil->hit_status) return 0;
    if (info->status) return 0;
    if (eil->distance_to_henry > METER(3.0f)) return 0;
    if (eil->henry_door_touch_timer > 0) return 0;
    if (EilStatusCursedLevel(eil) >= EIL_CURSED_SERIOUS) return 0;
    return 1;
}

// XBOX 0x00051b30 PC 0x0044ba00
static int StageTalkCancelCheck(EileenWork *eil, EventUnit *ev)
{
    if (eil->hit_status == EIL_HIT_HENRY_ATTACK || eil->hit_status == EIL_HIT_ENEMY_BODY || eil->hit_status == EIL_HIT_ENEMY_ATTACK) {
        ev->cancel_type = CANCEL_HIT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    if (eil->distance_to_henry > METER(6.0f)) {
        ev->cancel_type = CANCEL_HENRY_LEFT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    return 0;
}

/* Takes the first message of this stage that she has not said yet, if stage_talk_long_timer has run out. From now on it counts as said, also
   when she is interrupted. */
// XBOX 0x00051b90 PC 0x0044ba60
static int StageTalkWakeUp(EileenWork *eil, EventUnit *ev)
{
    int mes_no;
    int n_messages;
    EilMessage *message_table;
    EilMessage *emes;
    int stage_no;
    u8 *message_flags;

    if (stage_talk_long_timer > 0) {
        StageTalkTimerReset(ev);
        return 0;
    }

    stage_no = gamew.stage;
    message_table = eil_stage_words[stage_no];
    n_messages = EilMessageCount(message_table);
    message_flags = EilEventMessageFlags(stage_no);
    for (mes_no = 0; mes_no < n_messages; mes_no++)
        if (!EilEventFlagValue(message_flags, mes_no)) break;
    if (mes_no == n_messages) return 0;

    /* the last one, "Down? Where could that be...?", has to wait for this demo */
    if (stage_no == GAME_STAGE_HOSPITAL && mes_no == 4 && !EVENT_FLAG_CHECK(EVENT_HS06_DEMO_OVER)) return 0;

    emes = EilMessagePickup(message_table, mes_no);
    EilEventFlagSetValue(message_flags, mes_no, EIL_FLAG_ON);
    ev->event_message = emes;
    stage_talk_long_timer = 9000;
    return 1;
}

/* Makes the unit, but only if she has something left to say in this stage. */
// XBOX 0x00053210 PC 0x0044d1f0
static void StageTalkEventCreate(EventUnit *ev)
{
    int stage_no;
    EilMessage *message_table;
    u8 *message_flags;
    int mes_no;
    int n_messages;

    stage_no = gamew.stage;
    message_table = eil_stage_words[stage_no];
    if (!message_table) return;
    n_messages = EilMessageCount(message_table);
    message_flags = EilEventMessageFlags(stage_no);
    if (!message_flags) return;
    for (mes_no = 0; mes_no < n_messages; mes_no++)
        if (!EilEventFlagValue(message_flags, mes_no)) break;
    if (mes_no == n_messages) return;

    ev->reset = StageTalkTimerReset;
    ev->wakeup_check = StageTalkWakeUpCheck;
    ev->wakeup = StageTalkWakeUp;
    ev->cancel_check = StageTalkCancelCheck;
    ev->event_func = EilEventStandTalk;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- SCENE, forest: she reads the diary of a child */

/* 16 pages are spread over scenes 1, 5, 16 to 19 and 23. She goes to a page that is near, reads it aloud and never again. Henry cannot make her do
   it, only stand near her there. */

// XBOX 0x00051cc0 PC 0x0044bbb0
static void ForestReadTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 90, 30);
}

/* She stands still, within 3 m of him, and there are no enemies in the scene. In scene 16 not before the demo there is over. */
// XBOX 0x00051ce0 PC 0x0044bbd0
static int ForestReadWakeUpCheck(EileenWork *eil)
{
    PlayerExtInfo *info = &player_ext_info[1];

    if (info->status) return 0;
    if (eil->distance_to_henry > METER(3.0f)) return 0;
    if (EilBattleSceneLeftEnemyCheck(eil) > 0) return 0;
    if (eil->scene_no == 16 && !EVENT_FLAG_CHECK(EVENT_FR16_DEMO_OVER)) return 0;
    return 1;
}

// XBOX 0x00051d30 PC 0x0044bc30
static int ForestReadCancelCheck(EileenWork *eil, EventUnit *ev)
{
    if (eil->hit_status == EIL_HIT_HENRY_ATTACK) {
        ev->cancel_type = CANCEL_HIT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    if (eil->battle_target) {
        ev->cancel_type = CANCEL_HIT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    if (eil->distance_to_henry > METER(6.0f)) {
        ev->cancel_type = CANCEL_HENRY_LEFT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    return 0;
}

/* Looks for a page that she has not read, that is within 3 m of her, and with no wall in between.
   work0: how many pages this scene has, and the first of them in forest_words; work1: the page she goes to */
// XBOX 0x00051dc0 PC 0x0044bcc0
static int ForestReadWakeUp(EileenWork *eil, EventUnit *ev)
{
    int target_no = -1;
    int no;
    EilForestWords *fwords;
    u8 *words_flags;
    int i;

    words_flags = EilEventMessageForestWordsFlags();
    for (i = 0; i < ev->work0.ss[0]; i++) {
        sgVec4 v;
        float r;

        no = ev->work0.ss[1] + i;
        fwords = &forest_words[no];
        if (EilEventFlagValue(words_flags, fwords->words_no)) continue;
        sgVector3Sub(v, fwords->stand_point, eil->local_pos);
        r = sgVector3Dot(v, v);
        if (r > 600.0f * 600.0f) continue;      /* 3 m */
        if (EilCheckHurdle(eil, fwords->stand_point)) continue;
        target_no = no;
        break;
    }
    if (target_no < 0) return 0;
    ev->work1.ss[0] = target_no;
    return 1;
}

/* Makes the unit if this scene has pages that she has not read yet. */
// XBOX 0x000532e0 PC 0x0044d2e0
static void ForestReadEventCreate(EventUnit *ev)
{
    int scene = gamew.scene;
    int i;
    int start_index = -1;
    int n_words = 0;
    int n_left_words;
    u8 *words_flags;

    /* scene 23, where the wheelchair stands: not while Henry has all parts of the doll and is to put them into it */
    if (scene == SCENE_FR23_BURNT_HOUSE && EVENT_FLAG_CHECK(EVENT_DOLLS_HEAD) && EVENT_FLAG_CHECK(EVENT_DOLLS_RIGHT_ARM)
        && EVENT_FLAG_CHECK(EVENT_DOLLS_LEFT_ARM) && EVENT_FLAG_CHECK(EVENT_DOLLS_RIGHT_LEG) && EVENT_FLAG_CHECK(EVENT_DOLLS_LEFT_LEG)
        && !EVENT_FLAG_CHECK(EVENT_DOLL_PARTS_LAID)) return;

    /* BUG (original): there are only 16 pages. The 17th is made of the two variables behind the table; what then stands for its scene is 0x180000,
       which is no scene, so nothing comes of it. ORDER: but do not move those two */
    for (i = 0; i < 17; i++) {
        if (scene == forest_words[i].scene_no) {
            n_words++;
            if (start_index < 0) start_index = i;
        }
    }
    if (n_words == 0) return;

    n_left_words = 0;
    words_flags = EilEventMessageForestWordsFlags();
    for (i = 0; i < n_words; i++)
        if (!EilEventFlagValue(words_flags, forest_words[start_index + i].words_no)) n_left_words++;
    if (n_left_words == 0) return;

    ev->reset = ForestReadTimerReset;
    ev->wakeup_check = ForestReadWakeUpCheck;
    ev->wakeup = ForestReadWakeUp;
    ev->cancel_check = ForestReadCancelCheck;
    ev->event_func = EilEventForestReadWords;
    ev->work0.ss[0] = n_words;
    ev->work0.ss[1] = start_index;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- SCENE, subway, scene 13: the long escalator */

/* As soon as she is more than 2 m from Henry she goes to him, until she is within 1.5 m. */

// XBOX 0x00051ed0 PC 0x0044bde0
static void SubwayEscalatorMoveTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 0, 0);
}

// XBOX 0x00051eb0 PC 0x0044bdb0
static int SubwayEscalatorMoveWakeUpCheck(EileenWork *eil)
{
    if (eil->distance_to_henry > METER(2.0f)) return 1;
    return 0;
}

// XBOX 0x000f1bd0 PC 0x0044bdd0
static int SubwayEscalatorMoveWakeUp(EileenWork *eil, EventUnit *ev)
{
    return 1;
}

static void SubwayEscalatorMoveCreate(EventUnit *ev)
{
    ev->reset = SubwayEscalatorMoveTimerReset;
    ev->wakeup_check = SubwayEscalatorMoveWakeUpCheck;
    ev->wakeup = SubwayEscalatorMoveWakeUp;
    ev->cancel_check = 0;
    ev->event_func = EilEventSubwayEscalator;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- SCENE, past home, scene 1: the sketchbook */

/* "CM" is the past home. Until the demo with it has been shown (event 55), she goes there as soon as she comes near, and stays before it. */

// XBOX 0x00051ed0 PC 0x0044bde0
static void CMStandTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 0, 0);
}

/* She is within 6 m of the book and on the same floor. */
// XBOX 0x00051ee0 PC 0x0044bdf0
static int CMStandWakeUpCheck(EileenWork *eil)
{
    sgVec4 v;
    float r;

    sgVector3Sub(v, cm01_book_position, eil->local_pos);
    r = sgVector3Length(v);
    if (r < METER(6.0f) && sgMathAbsF(v[1]) < METER(0.1f)) return 1;
    return 0;
}

// XBOX 0x00073670 PC 0x00401010
static int CMStandCancelCheck(EileenWork *eil, EventUnit *ev)
{
    return 0;
}

// XBOX 0x000f1bd0 PC 0x0044bdd0
static int CMStandWakeUp(EileenWork *eil, EventUnit *ev)
{
    return 1;
}

// XBOX 0x00052990 PC 0x0044c930
static void CMStandCreate(EventUnit *ev)
{
    if (EVENT_FLAG_CHECK(EVENT_CM01_DEMO_OVER)) return;

    ev->reset = CMStandTimerReset;
    ev->wakeup_check = CMStandWakeUpCheck;
    ev->wakeup = CMStandWakeUp;
    ev->cancel_check = CMStandCancelCheck;
    ev->event_func = EilEventCMStand;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- INSANE: the curse */

/* From a curse of 0.25 on she talks madly, from about 0.71 on she can also have fits. Where: EileenEventInit. */

// XBOX 0x00051f50 PC 0x0044be80
static void InsaneTimerReset(EventUnit *ev)
{
    EVENT_SET_TIMER(ev, 300, 30);
}

// XBOX 0x00051f70 PC 0x0044bea0
static int InsaneWakeUpCheck(EileenWork *eil)
{
    if (EilStatusCursedLevel(eil) < EIL_CURSED_SLIGHT) return 0;
    if (eil->distance_to_henry > METER(15.0f)) return 0;
    return 1;
}

/* Lets chance decide whether something happens and what. work0: its place in insane_types */
// XBOX 0x00051fa0 PC 0x0044bee0
static int InsaneWakeUp(EileenWork *eil, EventUnit *ev)
{
    int n_messages;                             /* never read */
    EilMessage *message_table;
    EilMessage *emes;
    float r;
    EilInsaneType *insane;
    static int tp;
    int no, n;

    /* At the full curse one try in ten succeeds, with half of it one in twenty. After a failure she waits ten seconds, at the full curse only little
       more than one. */
    r = sgMathRandF() * 10.0f;
    if (r > eil->curse_value) {
        InsaneTimerReset(ev);
        if (eil->curse_value == 1.0f) ev->major_timer /= 8;
        return 0;
    }

    message_table = eil_abnormal_messages;
    n_messages = EilMessageCount(message_table);

    /* the curse from 0.2 to 1 goes over the 13 places of insane_types; then up to two places back or one on, by chance */
    r = (eil->curse_value - 0.2f) / 0.8f;
    r = sgMathClampF(r, 0.0f, 1.0f);
    r *= 12.5f;
    tp = ftoi(r);
    no = sgMathRandI() >> 8 & 3;
    /* MATCH: the clamped place goes through a local before it is stored in tp, which is static. With `tp = sgMathClampI(...)`, with the PC's
       macro, and with tp itself clamped in two or three statements, 76 or more bytes differ. The clamp written out with `if` and `else if`
       on n gives the same bytes as this. The prototype's list of locals has neither n nor no. */
    n = sgMathClampI(tp - 2 + no, 0, 12);
    tp = n;

    insane = &insane_types[tp];
    if (insane->voice >= 0) {
        emes = EilMessagePickup(message_table, insane->voice);
        ev->event_message = emes;
    } else {
        ev->event_message = 0;
    }
    ev->work0.ss[0] = tp;
    return 1;
}

/* A hit from Henry ends the mad talk, but not a fit. */
// XBOX 0x00052110 PC 0x0044c020
static int InsaneCancelCheck(EileenWork *eil, EventUnit *ev)
{
    EilInsaneType *insane = &insane_types[ev->work0.ss[0]];

    if (insane->insane_type > 0) return 0;
    if (eil->hit_status == EIL_HIT_HENRY_ATTACK) {
        ev->cancel_type = CANCEL_HIT;
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        return 1;
    }
    return 0;
}

// XBOX 0x00053410 PC 0x0044d420
static void InsaneEventCreate(EventUnit *ev)
{
    ev->reset = InsaneTimerReset;
    ev->wakeup_check = InsaneWakeUpCheck;
    ev->wakeup = InsaneWakeUp;
    ev->cancel_check = InsaneCancelCheck;
    ev->event_func = EilEventInsane;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- CANCEL: she breaks off what she was doing */

/* Never begins by itself: EileenEventCheck starts it when the cancel_check of the unit that runs says so. */

// XBOX 0x00172250 PC 0x00401000
static void CancelActionReset(EventUnit *ev)
{
}

// XBOX 0x00073670 PC 0x00401010
static int CancelActionWakeUpCheck(EileenWork *eil)
{
    return 0;
}

/* work0: the sound she makes; 0: none */
// XBOX 0x00052160 PC 0x0044c070
static int CancelActionWakeUp(EileenWork *eil, EventUnit *ev)
{
    int no = sgMathRandI() >> 9;

    if (ev->cancel_type == CANCEL_HENRY_LEFT) ev->work0.si = eil_talkquit_sounds[no % 3];
    else ev->work0.si = 0;
    return 1;
}

static void CancelActionCreate(EventUnit *ev)
{
    ev->reset = CancelActionReset;
    ev->wakeup_check = CancelActionWakeUpCheck;
    ev->wakeup = CancelActionWakeUp;
    ev->cancel_check = 0;
    ev->event_func = EilEventCancelTalk;
    EventUnitReset(ev);
}

/* ---------------------------------------------------------------- the event_func of the units: one step a frame */

/* EileenWork.event_step says where it is. They steer her by the same orders as the events of the game (EileenCommand...). The steps go on with
   event_step++, so the order counts. */
#define EVENT_STEP_BEGIN        0               /* of all units */
#define TALK_STEP_SPEAK         1               /* GET_LEFT, STAGE_TALK: until the words are over */
#define INSANE_STEP_WORDS       1               /* INSANE: until the words are over, or the time of the fit */
#define INSANE_STEP_SET_TIME    2               /* a fit without words */
#define INSANE_STEP_FIT         3
#define READ_STEP_GO            1               /* SCENE, forest: she goes to the page */
#define READ_STEP_TURN          2               /* turns to it, if it is behind her */
#define READ_STEP_INTRO         3               /* before the first page of all she says what it is */
#define READ_STEP_INTRO_WAIT    4               /* until that is over */
#define READ_STEP_PAGE          5               /* then she reads the page */
#define READ_STEP_PAGE_WAIT     6               /* until that is over */
#define CM_STEP_GO              1               /* SCENE, past home: she goes to the sketchbook */
#define CM_STEP_TURN            2
#define CM_STEP_STAY            3
#define CANCEL_STEP_SOUND       1               /* CANCEL */
#define CANCEL_STEP_END         2

/* The unit that runs is over: its timers begin again, and she stops speaking. */
// XBOX 0x000529f0 PC 0x0044c990
static void EventFinish(EileenWork *eil)
{
    EilEventWork *eev = &eil_event_work;

    if (eev->event_in_progress >= 0) EventUnitReset(&eev->events[eev->event_in_progress]);
    eev->event_in_progress = EIL_EVENT_NONE;
    eil->event_step = EVENT_STEP_BEGIN;
    EileenEventTalkCancel(eil);
}

/* GET_LEFT: she speaks and looks at him, while she walks on. */
// XBOX 0x00052a70 PC 0x0044ca10
static int EilEventNormalTalk(EileenWork *eil, EventUnit *ev)
{
    sgVec4 v;

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        EileenEventTalkSet(eil, ev->event_message);
        eil->event_step++;
        /* fall through */
    case TALK_STEP_SPEAK:
        EilGetHenryFace(eil, v);
        EileenCommandTurnFace(v);
        if (eil->words_end) EventFinish(eil);
        break;
    }
    return 0;
}

/* STAGE_TALK: she stands, turns to him if he is behind her, and speaks. */
// XBOX 0x00052b10 PC 0x0044cab0
static int EilEventStandTalk(EileenWork *eil, EventUnit *ev)
{
    sgVec4 v;
    float r;

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        EileenCommandTalk(EIL_TALK_ANY);
        EileenEventTalkSet(eil, ev->event_message);
        eil->event_step++;
        /* fall through */
    case TALK_STEP_SPEAK:
        EilGetHenryFace(eil, v);
        EileenCommandTurnFace(v);
        r = eil->to_henry_angle_y;
        r = sgMathAbsF(r);
        if (r > RAD(90.0f)) EileenCommandTurn(eil->pl_pos);
        if (eil->words_end) {
            EileenCommandTalkStop();
            EventFinish(eil);
        }
        break;
    }
    return 0;
}

/* INSANE: what InsaneWakeUp chose from insane_types. */
// XBOX 0x00052bf0 PC 0x0044cb90
static int EilEventInsane(EileenWork *eil, EventUnit *ev)
{
    EilInsaneType *insane = &insane_types[ev->work0.ss[0]];
    sgVec4 v;

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        if (insane->insane_type > 0) {
            int t;

            EileenCommandInsane(insane->insane_type - 1);
            t = 0;
            if (insane->voice == INSANE_SIGNS_0) t = 64;
            if (insane->voice == INSANE_SIGNS_1) t = 128;
            eil->insane_timer = t * (sgMathRandI() & 3) + 256;      /* the fit lasts so long at most: 8.5 to 15 or to 21 seconds */
        } else {
            EileenCommandTalk(insane->motion);
        }

        if (ev->event_message) {
            EileenEventTalkSet(eil, ev->event_message);
            eil->event_step = INSANE_STEP_WORDS;
        } else {
            eil->event_step = INSANE_STEP_SET_TIME;
        }
        break;

    case INSANE_STEP_WORDS:
        if (insane->look_henry) {
            EilGetHenryFace(eil, v);
            EileenCommandTurnFace(v);
        }
        if (insane->insane_type > 0) {
            if (eil->insane_timer-- < 0) {
                EileenCommandInsaneStop();
                EileenEventTalkCancel(eil);
            }
        }
        if (eil->words_end) {
            EileenCommandTalkStop();
            EileenCommandInsaneStop();
            EventFinish(eil);
        }
        break;

    case INSANE_STEP_SET_TIME:
        if (insane->insane_type == EIL_INSANE_CRIES + 1) eil->insane_timer = (sgMathRandI() & 63) + 128;
        else eil->insane_timer = 0;
        eil->event_step++;
        break;

    case INSANE_STEP_FIT:
        if (eil->insane_timer-- < 0) {
            EileenCommandInsaneStop();
            EventFinish(eil);
        }
        break;
    }
    return 0;
}

/* SCENE, forest: she goes to the page (ForestReadWakeUp) and reads it. */
// XBOX 0x00052da0 PC 0x0044cd60
static int EilEventForestReadWords(EileenWork *eil, EventUnit *ev)
{
    sgVec4 v;
    float r;
    EilForestWords *fwords = &forest_words[ev->work1.ss[0]];
    u8 *words_flags;
    EilMessage *emes;
    EilMessage *message_table;
    int result;

    EileenCommandTurnFace(fwords->words_point);

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        EileenCommandTalk(EIL_ANIME_WAIT);
        EileenCommandGo(fwords->stand_point);
        eil->event_step++;
        /* fall through */
    case READ_STEP_GO:
        result = EileenCommandGoResult();
        if (result == 0) break;
        if (result < 0) {
            EventFinish(eil);
            break;
        }

        /* and turns to it, if it is behind her */
        sgVector3Sub(v, fwords->words_point, eil->local_pos);
        r = sgMathAbsF(AngleZXFromVertices(eil->body_dir, v));
        if (r > RAD(90.0f)) {
            EileenCommandTurn(fwords->words_point);
            eil->event_step++;
        } else {
            eil->event_step = READ_STEP_INTRO;
        }
        break;
    case READ_STEP_TURN:
        if (EileenCommandTurnResult() == 0) break;
        eil->event_step++;
        /* fall through */
    case READ_STEP_INTRO:
        words_flags = EilEventMessageForestWordsFlags();
        if (EilEventFlagValue(words_flags, FOREST_WORDS_INTRO) == 0) {
            if (EileenEventFRReadStyle() == EIL_READ_NORMAL) message_table = eil_forest_words_messages;
            else message_table = eil_forest_words_cursed_messages;
            emes = EilMessagePickup(message_table, 0);
            EileenEventTalkSet(eil, emes);
            EilEventFlagSetValue(words_flags, FOREST_WORDS_INTRO, EIL_FLAG_ON);
            eil->event_step++;
        } else {
            eil->event_step = READ_STEP_PAGE;
        }
        break;
    case READ_STEP_INTRO_WAIT:
        if (!eil->words_end) break;
        eil->event_step = READ_STEP_PAGE;
        /* fall through */
    case READ_STEP_PAGE:
        if (EileenEventFRReadStyle() == EIL_READ_NORMAL) message_table = eil_forest_words_messages;
        else message_table = eil_forest_words_cursed_messages;
        emes = EilMessagePickup(message_table, fwords->words_no);
        EileenEventTalkSet(eil, emes);
        eil->event_step++;
        /* fall through */
    case READ_STEP_PAGE_WAIT:
        if (!eil->words_end) break;

        /* only now it counts as read: if she was interrupted she begins again next time */
        words_flags = EilEventMessageForestWordsFlags();
        EilEventFlagSetValue(words_flags, fwords->words_no, EIL_FLAG_ON);
        EileenCommandTurnFace(0);
        EileenCommandTalkStop();
        EventFinish(eil);
        break;
    }
    return 0;
}

/* SCENE, past home: she goes to within 1 m of the sketchbook, turns to it and stays there; she no longer follows Henry. The unit
   never ends by itself. */
// XBOX 0x000521a0 PC 0x0044c0c0
static int EilEventCMStand(EileenWork *eil, EventUnit *ev)
{
    sgVec4 v;
    float r;
    int result;

    EileenCommandTurnFace(cm01_book_position);

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        EileenSetAlone();
        EileenCommandTalk(EIL_ANIME_WAIT);
        sgVector3Sub(v, eil->local_pos, cm01_book_position);
        sgVector3Normalize(v, v);
        sgVector3Scale(v, v, METER(1.0f));
        sgVector3Add(v, cm01_book_position, v);
        EileenCommandGo(v);

        /* This takes the place of what EileenSetAlone wrote. So if Henry leaves the scene with her near him, she comes along after all; if she stays,
           no enemy there will hurt her. */
        eil->status_when_end = EIL_END_SAFE;
        eil->event_step++;
        /* fall through */
    case CM_STEP_GO:
        result = EileenCommandGoResult();
        if (result == 0) break;
        sgVector3Sub(v, cm01_book_position, eil->local_pos);
        r = AngleZXFromVertices(eil->body_dir, v);
        r = sgMathAbsF(r);
        if (r > RAD(60.0f)) {
            EileenCommandTurn(cm01_book_position);
            eil->event_step++;
        } else {
            eil->event_step = CM_STEP_STAY;
        }
        break;
    case CM_STEP_TURN:
        result = EileenCommandTurnResult();
        if (result == 0) break;
        eil->event_step++;
        /* fall through */
    case CM_STEP_STAY:                          /* she was pushed: she turns, or beyond 2.5 m goes, back to it */
        sgVector3Sub(v, cm01_book_position, eil->local_pos);
        r = AngleZXFromVertices(eil->body_dir, v);
        r = sgMathAbsF(r);
        if (r > RAD(60.0f)) eil->event_step = CM_STEP_GO;
        r = sgVector3Length(v);
        if (r > METER(2.5f)) eil->event_step = EVENT_STEP_BEGIN;
        break;
    }
    return 0;
}

/* SCENE, subway: she goes to where Henry is now. */
// XBOX 0x00052fa0 PC 0x0044cf70
static int EilEventSubwayEscalator(EileenWork *eil, EventUnit *ev)
{
    sgVec4 v;

    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        EilGetHenryFace(eil, v);
        EileenCommandTurnFace(v);
        EileenCommandGo(eil->pl_pos);
        if (eil->distance_to_henry < 300.0) {   /* 1.5 m: she goes to where she is, and so stops */
            EileenCommandGo(eil->local_pos);
            EileenCommandTurnFace(0);
            EventFinish(eil);
        }
        break;
    }
    return 0;
}

/* CANCEL: the sound that CancelActionWakeUp chose. */
// XBOX 0x00053020 PC 0x0044d000
static int EilEventCancelTalk(EileenWork *eil, EventUnit *ev)
{
    switch (eil->event_step) {
    case EVENT_STEP_BEGIN:
        eil->event_step++;
        break;
    case CANCEL_STEP_SOUND:
        if (ev->work0.si) EilSe(eil, ev->work0.si);
        eil->event_step++;
        /* fall through */
    case CANCEL_STEP_END:
        EventFinish(eil);
        break;
    }
    return 0;
}

/* ---------------------------------------------------------------- called by eileen.c */

/* She comes into the game (EileenCall). */
// XBOX 0x00052380 PC 0x0044c310
void EileenEventStaticInit(void)
{
    stage_talk_long_timer = 0;
    stage_talk_current_stage = 0;
}

/* A scene begins with her in it: which units there are. */
// XBOX 0x00053460 PC 0x0044d470
void EileenEventInit(EileenWork *eil)
{
    EilEventWork *eev = &eil_event_work;
    int i;

    /* in a new world she says nothing about it for the first 30 seconds */
    if (stage_talk_current_stage != gamew.stage) {
        stage_talk_long_timer = 900;
        stage_talk_current_stage = gamew.stage;
    }

    for (i = 0; i < EIL_EVENT_MAX; i++) EventUnitClear(&eev->events[i]);
    eev->event_in_progress = EIL_EVENT_NONE;
    if (gamew.stage == GAME_STAGE_SPIRAL && gamew.scene == SCENE_ST07_WALL_MEN) return;           /* a fight: nothing at all */

    CancelActionCreate(&eev->events[EIL_EVENT_CANCEL]);
    if (gamew.stage == GAME_STAGE_SUBWAY && gamew.scene == SCENE_SB13_ESCALATOR) SubwayEscalatorMoveCreate(&eev->events[EIL_EVENT_SCENE]);
    if (gamew.stage == GAME_STAGE_PAST_HOME && gamew.scene == SCENE_CM01_SKETCHBOOK) CMStandCreate(&eev->events[EIL_EVENT_SCENE]);
    if (gamew.stage == GAME_STAGE_FOREST) ForestReadEventCreate(&eev->events[EIL_EVENT_SCENE]);

    /* The others not while an event with files of its own, such as a demo, still waits in this scene, nor where the FAT is or may come. In the past
       home only outside scenes 1 to 10, after the door of room 302 has opened, and there without GET_LEFT. */
    if (!EventEileenCheckTalkingPossible()) return;
    if (EnemyCheckAppearFat()) return;
    if (gamew.stage == GAME_STAGE_PAST_HOME) {
        if (gamew.scene >= 1 && gamew.scene <= 10) return;
        if (!EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) return;
    } else {
        GetLeftEventCreate(&eev->events[EIL_EVENT_GET_LEFT]);
    }
    InsaneEventCreate(&eev->events[EIL_EVENT_INSANE]);

    /* no words about the place where there are enemies, nor in the three cells of the top floor with a hole in the floor
       (mz_hole_stand_points) */
    if (EilBattleSceneLeftEnemyCheck(eil) > 0) return;
    if (gamew.stage == GAME_STAGE_WATER
        && (gamew.scene == SCENE_MZ25_CELL_HOLE || gamew.scene == SCENE_MZ28_CELL_HOLE || gamew.scene == SCENE_MZ29_CELL_HOLE)) return;
    StageTalkEventCreate(&eev->events[EIL_EVENT_STAGE_TALK]);
}

/* One frame: ends the unit that runs, if its cancel_check says so; if none runs, lets one begin. Also keeps the curse hidden until the film in scene
   23 of the subway.

   If several units are ready only the last is asked, also when its wakeup says no again and again. So in a scene of the forest that had unread pages
   when it began she says nothing else while she stands near Henry, even with no page in reach or all of them read. */
// XBOX 0x00053070 PC 0x0044d050
void EileenEventCheck(EileenWork *eil)
{
    EilEventWork *eev = &eil_event_work;
    EventUnit *ev;
    int wakeup_event;
    int i;
    PlayerExtInfo *info = &player_ext_info[1];

    if (!EVENT_FLAG_CHECK(EVENT_SB23_FILM_OVER)) eil->curse_value_current = 0.0f;
    if (eil->out_of_scene) return;

    wakeup_event = EIL_EVENT_NONE;
    if (stage_talk_long_timer) stage_talk_long_timer--;
    if (info->status == PLAYER_STAT_DEAD) return;           /* she lies on the floor, or Henry is dead */

    if (eev->event_in_progress >= 0) {
        ev = &eev->events[eev->event_in_progress];
        if (EventUnitCancelCheck(ev, eil)) {
            eev->events[EIL_EVENT_CANCEL].cancel_type = ev->cancel_type;
            EventFinish(eil);
            if (EventUnitStart(&eev->events[EIL_EVENT_CANCEL], eil)) eev->event_in_progress = EIL_EVENT_CANCEL;
        }
        return;
    }

    for (i = 0; i < EIL_EVENT_MAX; i++)
        if (EventUnitProcess(&eev->events[i], eil)) wakeup_event = i;
    if (wakeup_event >= 0)
        if (EventUnitStart(&eev->events[wakeup_event], eil)) eev->event_in_progress = wakeup_event;
}

/* One frame of the unit that runs. */
// XBOX 0x00052390 PC 0x0044c320
void EileenEventProcess(EileenWork *eil)
{
    int i;
    EilEventWork *eev = &eil_event_work;

    for (i = 0; i < EIL_EVENT_MAX; i++) EventUnitDo(&eev->events[i], eil);
}

/* ---------------------------------------------------------------- her words: voice and subtitle, one part of a message after the other */

/* EileenWork.talk_step: the steps of EileenEventTalk */
#define SPEAK_SILENT            0
#define SPEAK_LOAD              1               /* loads the voice of this part */
#define SPEAK_START             2               /* begins when it is loaded */
#define SPEAK_GO                3
#define SPEAK_OVER              4

/* She is to say this message. Returns 0 if she is still speaking. words_end becomes 1 when it is over. */
// XBOX 0x000523d0 PC 0x0044c360
int EileenEventTalkSet(EileenWork *eil, EilMessage *emes)
{
    if (eil->current_message) return 0;
    eil->current_message = emes;
    eil->talk_step = SPEAK_SILENT;
    eil->words_end = 0;
    eil->speaking = 0;
    return 1;
}

/* She falls silent at once. */
// XBOX 0x00052410 PC 0x0044c3a0
void EileenEventTalkCancel(EileenWork *eil)
{
    if (!eil->current_message) return;
    eil->current_message = 0;
    eil->speaking = 0;
    eil->words_end = 1;
    eil->talk_step = SPEAK_SILENT;
    MessageClear();
    StreamStop(SD_FADE_AT_ONCE);
}

/* One frame of her speaking. The further the player is from her, the fainter are the subtitle and the voice: full up to 2 m, nothing from 10 m on. */
// XBOX 0x00052450 PC 0x0044c3e0
void EileenEventTalk(EileenWork *eil)
{
    EilMessage *emes;
    float alpha;
    static _SubtitleMessageData message_data;

    switch (eil->talk_step) {
    default:                                    /* SPEAK_SILENT */
        emes = eil->current_message;
        if (!emes) return;
        eil->talk_step = SPEAK_LOAD;
        eil->talk_timer = 0;
        /* fall through */
    case SPEAK_LOAD:                            /* while sound 90035 still plays, a message ends before it begins; why is not known */
        emes = eil->current_message;
        if (pcSoundIsMz35Over()) {
            if (emes->voice_no) StreamReady(emes->voice_no, SD_TRACK_AUTO);
            eil->talk_step = SPEAK_START;
        } else {
            eil->talk_step = SPEAK_OVER;
        }
        break;

    case SPEAK_START:
        emes = eil->current_message;
        if (emes->voice_no && !StreamReadyOK()) return;
        if (emes->voice_no) StreamPlay();
        eil->speaking = 1;
        eil->talk_step = SPEAK_GO;
        message_data.pack_id = emes->message_pack_id;
        message_data.msg_id = emes->message_id;
        message_data.time = 1.0f;
        /* fall through */
    case SPEAK_GO:
        PlayableSubtitleHandlerInit();
        PlayableSubtitleMessageDataInit(&message_data);
        {
            float *pos = eil->local_pos;

            alpha = SubTitleMessageAlphaFromPos(METER(2.0f), METER(10.0f), pos);
        }
        PlayableSubtitleMessageSetAlpha(ftoi(alpha * 128.0f));
        StreamSetVolume(alpha);
        PlayableSubtitleCall();

        /* is this part over? */
        eil->talk_timer++;
        emes = eil->current_message;
        if (emes->frames) {
            if (eil->talk_timer < emes->frames * 30 / 30) return;
        } else {
            if (emes->voice_no && !StreamIsPlayEnd(emes->voice_no)) return;
        }

        eil->speaking = 0;
        emes = eil->current_message;
        if (emes->last == 0) {
            eil->talk_step = SPEAK_OVER;
        } else {
            eil->current_message = emes + 1;
            eil->talk_step = SPEAK_LOAD;
        }
        break;

    case SPEAK_OVER:
        MessageClear();
        eil->current_message = 0;
        eil->speaking = 0;
        eil->words_end = 1;
        eil->talk_step = SPEAK_SILENT;
        break;
    }
}

/* ---------------------------------------------------------------- for the events of the game */

/* Returns how she reads the diary in the forest: EIL_READ_AS_CHILD if the curse on her is 0.5 or more. */
// XBOX 0x00052650 PC 0x0044c5e0
int EileenEventFRReadStyle(void)
{
    sfObj *obj = EileenObj();
    EileenWork *eil = 0;
    EilCursedLevel lv;

    if (obj) eil = EIL_WORK(obj);
    if (eil) lv = EilStatusCursedLevel(eil);
    else lv = EilStatusCursedLevelSaved();
    if (lv >= EIL_CURSED_MIDDLE) return EIL_READ_AS_CHILD;
    return EIL_READ_NORMAL;
}

/* Returns how she is in the demos of the past home, which exist in three forms (game_pasthome.c): EIL_CM_DEMO_WELL, ..._CURSED if the
   curse is above 0.4, ..._SERIOUS if it is 0.7 or more. */
// XBOX 0x00052690 PC 0x0044c620
int EileenEventCMDemoType(void)
{
    sfObj *obj = EileenObj();
    EileenWork *eil = 0;
    EilCursedLevel lv;
    float cr;

    if (obj) eil = EIL_WORK(obj);
    if (eil) {
        lv = EilStatusCursedLevel(eil);
        cr = eil->curse_value;
    } else {
        lv = EilStatusCursedLevelSaved();
        cr = EileenSaveDataGet()->cursed_ratio;
    }
    if (lv >= EIL_CURSED_SERIOUS) return EIL_CM_DEMO_SERIOUS;
    if (cr > 0.4f) return EIL_CM_DEMO_CURSED;
    return EIL_CM_DEMO_WELL;
}

/* She has died in the last fight; it is remembered for the ending. */
// XBOX 0x000526f0 PC 0x0044c680
void EileenEventLastBattleDeadSet(void)
{
    u8 *flags = EilEventFlags();

    EilEventFlagSetValue(flags, EIL_FLAG_LAST_DEAD, EIL_FLAG_ON);
}

/* Returns 1 if she died in the last fight. */
// XBOX 0x00052710 PC 0x0044c6a0
int EileenEventEndingType(void)
{
    u8 *flags = EilEventFlags();

    return EilEventFlagValue(flags, EIL_FLAG_LAST_DEAD) != 0;
}

/* ---- the water prison ("MZ"): Henry jumps through the hole in the floor of a cell. During the demo she stands beside the hole, but only in the
   three cells of the top floor; afterwards she stays in the cell (ev_water0_mz_jump_end) */
static EilStandPoint mz_hole_stand_points[4] = {
    { { -1056.0f, 0.0f, -622.0f, 1.0f }, 0.45f, SCENE_MZ25_CELL_HOLE },
    { { 1187.0f, 0.0f, -304.0f, 1.0f }, -1.9f, SCENE_MZ28_CELL_HOLE },
    { { 1031.0f, 0.0f, 643.0f, 1.0f }, -2.9f, SCENE_MZ29_CELL_HOLE },
    { { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f, 0 }
};

/* Puts her to the place for this scene; without one she stays where she is. */
// XBOX 0x00052730 PC 0x0044c6c0
static void MZHoleStandSet(int scene_no)
{
    sfObj *obj = EileenObj();
    EileenWork *eil;
    EilStandPoint *stand;
    sgVec4 q;
    sgVec4 v;

    for (stand = mz_hole_stand_points; stand->scene_no; stand++)
        if (stand->scene_no == scene_no) break;
    if (!stand->scene_no) return;

    sgQuatFromAxisAngle(q, sg_vector_unit_y, stand->rot_y);
    eil = EIL_WORK(obj);
    sfCharacterSetTrans(eil->chara, stand->pos);
    sfCharacterSetRot(eil->chara, q);
    sgQuatMulVector(v, q, sg_vector_unit_z);
    sgVectorCopy(eil->body_dir, v);
}

// XBOX 0x000527d0 PC 0x0044c770
void EileenEventMZHoleStand(void)
{
    if (EileenExistence() != EILEEN_IS_HERE) return;
    MZHoleStandSet(gamew.scene);
    EileenDemoDisplayOn();
    EileenCommandTalk(EIL_ANIME_WAIT);
    EileenCommandTurnFace(0);
}

// XBOX 0x00052800 PC 0x0044c7a0
void EileenEventMZHoleStandEnd(void)
{
    if (EileenExistence() != EILEEN_IS_HERE) return;
    EileenCommandTalkStop();
    EileenDemoDisplayOff();
}

/* ---- the water prison: Henry looks through a peephole into cell scene_no. If she waits in that cell, she is shown there, only standing */
// XBOX 0x00052820 PC 0x0044c7c0
void EileenEventMZPeepStandSet(int scene_no)
{
    sfObj *optr;

    if (!EileenExistence()) return;
    if (EileenSaveDataGet()->stay_scene != scene_no) return;
    optr = sfObjAllocate();
    if (optr) sfObjConstruct(optr, EileenStand);
    stand_obj = optr;
}

// XBOX 0x00052860 PC 0x0044c800
void EileenEventMZPeepStandEnd(void)
{
    if (stand_obj) GameObjDestruct(stand_obj);
    stand_obj = 0;
}

/* ---- the subway ("SB"), scene 20: during the demo of event 172 she turns to this place and stands */
// XBOX 0x00052880 PC 0x0044c820
void EileenEventSBStandStart(void)
{
    static sgVec4 turn_target = { 560.0f, 0.0f, 580.0f, 1.0f };

    if (EileenExistence() != EILEEN_IS_HERE) return;
    EileenCommandTurn(turn_target);
    EileenCommandTalk(EIL_ANIME_WAIT);
    EileenDemoDisplayOn();
}

// XBOX 0x00052800 PC 0x0044c7a0
void EileenEventSBStandEnd(void)
{
    if (EileenExistence() != EILEEN_IS_HERE) return;
    EileenCommandTalkStop();
    EileenDemoDisplayOff();
}

/* ---- the building ("BD"), scene 12: the two lifts. When one is made or starts, she must be on it with Henry: if no wall is between them and she
   still stands at its door, she is moved inside */
// XBOX 0x000528b0 PC 0x0044c850
void EileenEventBD12StandSet(void)
{
    static sgVec4 bd12_pos = { -177.38f, -1.248f, -852.73f, 0.0f };             /* neither of these is used */
    static sgVec4 bd12_dir = { 0.628f, 0.0f, 0.77813f, 0.0f };
    sfObj *obj = EileenObj();
    EileenWork *eil;
    sgVec4 pos;

    if (EileenExistence() != EILEEN_IS_HERE) return;
    eil = EIL_WORK(obj);
    if (EilCheckHurdle(eil, eil->pl_pos)) return;

    EilGetPos(eil, pos);
    if (pos[2] < -300.0f) {
        pos[2] = -300.0f;
        sfCharacterSetTrans(eil->chara, pos);
    }
}

/* The lift moves: she is as high as Henry, unless a wall is between them. */
// XBOX 0x00052920 PC 0x0044c8c0
void EileenEventBD12StandUpDown(void)
{
    sfObj *obj = EileenObj();
    EileenWork *eil;
    sgVec4 pos;
    sgVec4 pl_pos;

    if (EileenExistence() != EILEEN_IS_HERE) return;
    eil = EIL_WORK(obj);
    if (EilCheckHurdle(eil, eil->pl_pos)) return;

    EilGetPos(eil, pos);
    PlayerGetPos(pl_pos, PLAYER_HENRY);
    pos[1] = pl_pos[1];
    sfCharacterSetTrans(eil->chara, pos);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
