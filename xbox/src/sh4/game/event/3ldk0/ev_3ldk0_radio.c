/* sh4/game/event/3ldk0/ev_3ldk0_radio.c: the radio in the living room: news and programs with subtitles, or only noise.

   While EVENT_RADIO_ON is set, the event ev_radio_sound runs in the room Henry is in, and plays what active_radio says. The other events only switch
   the radio on or off. When he goes to another room, a program goes on there; the noise stops, and starts again when he comes back to the living room
   (EVENT_RADIO_LEFT_ON, ev_3ldk0_radio_resumu_noise). From EVENT_RADIO_NOISE_ONLY on, late in the game, there are no more programs, and the noise is
   as loud as the strongest of the haunted places: silent if there is none. */
#include "ev_3ldk0.h"

#define SE_RADIO_SWITCH 0xc356

/* the streams of the programs, named after the lists of their subtitles */
#define SD_RADIO_01  10050
#define SD_RADIO_03  10049
#define SD_RADIO_04  10053
#define SD_RADIO_06  10051
#define SD_RADIO_07  10047
#define SD_RADIO_08  10048
#define SD_RADIO_019 10060                      /* the police, about Cynthia ... */
#define SD_RADIO_038 10061                      /* ... and Richard */

static int ev_radio_poweron_init(sfObj *obj);
static void radio_sound_play(void);
static void radio_sound_stop(void);
static void radio_text_synchronize(void);

static _SubtitleMessageData *reserve_allpurpose_msg = 0;    /* the program it will play when it is switched on; 0: noise */
static short old_allpurpose_msg_no = -1;
static short rand_num = 10;                     /* nobody reads it */
static const sgVec4 switch_se_pos = { 407.09f, -240.426f, -808.275f, 0.0f };

/* How loud it is in each room, and from where it comes: living room, bedroom, bathroom, store room (gamew.scene - 1) */
static const float sd_vol[4] = { 1.0f, 0.4f, 0.25f, 0.5f };
static const float sd_pos[4][4] = {
    { 407.09f, -240.426f, -808.275f, 0.0f },
    { -10.0f, -180.0f, 60.0f, 0.0f },
    { -30.0f, -180.0f, -170.0f, 0.0f },
    { 50.0f, -180.0f, 10.0f, 0.0f }
};

/* the programs. News: shots at a demonstration for stricter gun laws ... */
static _SubtitleMessageData radio_allpurpose_01[] = {
    { MES_PACK_3LDK, 372, 5.75f }, { MES_PACK_3LDK, 373, 5.0f }, { MES_PACK_3LDK, 374, 4.5f }, { MES_PACK_3LDK, 375, 3.5f },
    { MES_PACK_3LDK, 376, 4.0f }, { -2, -1 }
};
/* ... the walrus Wally is a mother ... */
static _SubtitleMessageData radio_allpurpose_03[] = {
    { MES_PACK_3LDK, 380, 7.25f }, { MES_PACK_3LDK, 381, 6.75f }, { -2, -1 }
};
/* ... a man has been arrested */
static _SubtitleMessageData radio_allpurpose_04[] = {
    { MES_PACK_3LDK, 382, 5.25f }, { MES_PACK_3LDK, 383, 3.75f }, { -2, -1 }
};
/* an advertisement for Silent Hill */
static _SubtitleMessageData radio_allpurpose_06[] = {
    { MES_PACK_3LDK, 387, 5.5f }, { MES_PACK_3LDK, 388, 8.0f }, { -2, -1 }
};
/* the weather */
static _SubtitleMessageData radio_allpurpose_07[] = {
    { MES_PACK_3LDK, 389, 6.0f }, { MES_PACK_3LDK, 390, 5.25f }, { MES_PACK_3LDK, 391, 6.0f }, { -2, -1 }
};
/* news: a tiger is born in the zoo */
static _SubtitleMessageData radio_allpurpose_08[] = {
    { MES_PACK_3LDK, 392, 2.75f }, { MES_PACK_3LDK, 393, 7.5f }, { -2, -1 }
};
static _SubtitleMessageData *allpurpose_msg_tbl[] = {
    radio_allpurpose_01, radio_allpurpose_03, radio_allpurpose_04, radio_allpurpose_06, radio_allpurpose_07, radio_allpurpose_08
};
#define ALLPURPOSE_MSG_NUM 6
static _SubtitleMessageData radio_allpurpose_noise[] = {
    { -1, -1, 1.1e+25f }, { -2, -1 }            /* no text, without end */
};

typedef struct {
    sfObj *obj;                                 /* 00 the event ev_radio_sound */
    _SubtitleMessageData *msg_dt;               /* 04 what it plays */
    int sd_no;                                  /* 08 0: not yet to be heard */
    int sd_slot;                                /* 0c for the noise: from sfSePosCallEx */
    char demo_thread;                           /* 10 not used */
    char end_reserved;                          /* 11 1: it goes off in the next frame */
    char push_off_switch;                       /* 12 1: the player switched it off */
    char step;                                  /* 13 not used */
    short play_timer;                           /* 14 frames */
    short wait_timer;                           /* 16 frames until the player may switch it on again */
} _RADIO_DATA;                                  /* 0x18 bytes */
static _RADIO_DATA active_radio;

// XBOX 0x000dc7b0 PC 0x004d9770
void ev_radio_clear(void)
{
    memset(&active_radio, 0, sizeof(_RADIO_DATA));
    EVENT_FLAG_OFF(EVENT_RADIO_ON);
    active_radio.wait_timer = 10;
}

// XBOX 0x000dc7f0 PC 0x004d97a0
void ev_radio_set_allpurpose_rand(void) { rand_num = 10; }

/* Returns 1 for a program or the noise, 0 for one of the two messages of the story. XBOX: called without an argument; the PC program gives it
   &active_radio, which it does not take. */
// XBOX 0x000dc800 PC 0x004d97b0
static int is_active_radio_allpurpose()
{
    int ret = 0;
    int i;

    if (!active_radio.obj) return 0;
    for (i = 0; i < sizeof(allpurpose_msg_tbl) / sizeof(allpurpose_msg_tbl[0]); i++) {
        if (PlayableSubtitleMessageData() == allpurpose_msg_tbl[i]) return 1;
    }
    if (PlayableSubtitleMessageData() == radio_allpurpose_noise) ret = 1;
    return ret;
}

static int is_active_radio_noise(void)
{
    int ret = 0;
    if (!active_radio.obj) return 0;
    if (PlayableSubtitleMessageData() == radio_allpurpose_noise) ret = 1;
    return ret;
}

static int radio_is_on(void) { return EVENT_FLAG_CHECK(EVENT_RADIO_ON); }

/* --------- Henry comes back to the living room: the noise goes on. "resumu" is the developers' */

// XBOX 0x000dc850 PC 0x004d9800
static int ev_radio_resumu_noise_trgchk(sfObj *obj)
{
    if (radio_is_on()) return 0;
    if (EventFlagCheckMayBegin(19) || EventFlagCheckMayBegin(38)) return 0;    /* the police will come first (below) */
    if (EVENT_FLAG_CHECK(EVENT_RADIO_LEFT_ON)) return 1;
    return 0;
}
static int ev_radio_poweron_exec(sfObj *obj);
_EventDriver ev_3ldk0_radio_resumu_noise = {
    0, ev_radio_resumu_noise_trgchk, ev_radio_poweron_init, ev_radio_poweron_exec, 0, 0, 0, { (int)radio_allpurpose_noise }
};

// XBOX 0x000dce90 PC 0x004d9e20
static int ev_radio_poweron_init_noiseoff(sfObj *obj)
{
    EVENT_FLAG_OFF(EVENT_RADIO_LEFT_ON);
    return ev_radio_poweron_init(obj);
}

/* --------- 19 and 38: the police, once each: they have found Cynthia (after the subway) and Richard (after the building world). The radio goes on by
   itself for them */

static int ev_radio_poweron_trgchk(sfObj *obj);
static _SubtitleMessageData radio_message_019[] = {
    { MES_PACK_3LDK, 54, 3.5f }, { MES_PACK_3LDK, 55, 3.5f }, { MES_PACK_3LDK, 56, 5.5f }, { MES_PACK_3LDK, 57, 2.0f },
    { MES_PACK_3LDK, 58, 2.0f }, { MES_PACK_3LDK, 59, 2.0f }, { -2, -1 }
};
_EventDriver ev_3ldk0_rl00_019_radio = {
    19, ev_radio_poweron_trgchk, ev_radio_poweron_init_noiseoff, ev_radio_poweron_exec, 0, 0, 0, { (int)radio_message_019 }
};
static _SubtitleMessageData radio_message_038[] = {
    { MES_PACK_3LDK, 99, 0.5f }, { MES_PACK_3LDK, 100, 2.5f }, { MES_PACK_3LDK, 101, 6.0f }, { MES_PACK_3LDK, 102, 3.7f },
    { MES_PACK_3LDK, 103, 3.5f }, { MES_PACK_3LDK, 104, 5.0f }, { MES_PACK_3LDK, 105, 3.0f }, { MES_PACK_3LDK, 106, 4.0f },
    { -2, -1 }
};
_EventDriver ev_3ldk0_rl00_038_radio = {
    38, ev_radio_poweron_trgchk, ev_radio_poweron_init_noiseoff, ev_radio_poweron_exec, 0, 0, 0, { (int)radio_message_038 }
};

/* --------- the player switches it on */

// XBOX 0x000dc890 PC 0x004d9840
static int ev_allpurpose_radio_poweron_trgchk(sfObj *obj)
{
    if (active_radio.wait_timer > 0) return 0;
    if (!StageInfoIsAfterPrologue()) return 0;
    if (radio_is_on()) return 0;
    return 1;
}

// XBOX 0x000dcec0 PC 0x004d9e50
static int ev_allpurpose_radio_poweron_init(sfObj *obj)
{
    _EventInst *inst;
    _SubtitleMessageData *allpurpose_msg;

    inst = EventObjEventinst(obj);
    EventInstVal(inst, 0);
    if (EVENT_FLAG_CHECK(EVENT_RADIO_NOISE_ONLY)) reserve_allpurpose_msg = 0;
    if (reserve_allpurpose_msg) {
        allpurpose_msg = reserve_allpurpose_msg;
        reserve_allpurpose_msg = 0;
        ev_radio_set_allpurpose_rand();
    } else {
        allpurpose_msg = radio_allpurpose_noise;
    }
    EventInstSetValAddr(inst, 0, allpurpose_msg);
    ev_radio_poweron_init(obj);
    return 1;
}
static int ev_radio_poweron_exec_with_switch_se(sfObj *obj);
_EventDriver ev_3ldk0_allpurpose_radio = {
    0, ev_allpurpose_radio_poweron_trgchk, ev_allpurpose_radio_poweron_init, ev_radio_poweron_exec_with_switch_se
};

/* --------- the event that runs as long as it is on: the sound and its subtitles */

// XBOX 0x000dc8c0 PC 0x004d9870
static int ev_radio_sound_trgchk(sfObj *obj) {
    if (radio_is_on()) return 1;
    return 0;
}

// XBOX 0x000dcf40 PC 0x004d9ed0
static int ev_radio_sound_init(sfObj *obj)
{
    _EventInst *evinst;

    evinst = EventObjEventinst(obj);
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    active_radio.obj = obj;
    radio_text_synchronize();
    return 1;
}

// XBOX 0x000dcf70 PC 0x004d9f00
static int ev_radio_sound_exec(sfObj *obj)
{
    int ret;
    float angle;
    sgVec4 pos;
    float volume;

    if (!active_radio.sd_no) radio_sound_play();
    if (EVENT_FLAG_CHECK(EVENT_RADIO_NOISE_ONLY) && is_active_radio_noise()) volume = PhenomGetRadioVolume() * sd_vol[gamew.scene - 1];
    else volume = sd_vol[gamew.scene - 1];
    if (!is_active_radio_noise()) sfSdSetVolume(active_radio.sd_no, volume);
    sgVectorClear(pos);
    pos[0] = sd_pos[gamew.scene - 1][0];
    pos[1] = sd_pos[gamew.scene - 1][1];
    pos[2] = sd_pos[gamew.scene - 1][2];

    if (is_active_radio_noise()) {
        sfSePosChangeEx(active_radio.sd_no, volume, pos, 0, 0, SE_RANGE, active_radio.sd_slot);
    } else {
        angle = ev_sound_angle_from_camera(pos);
        sfSdSetAngle(active_radio.sd_no, angle);
    }

    if (active_radio.sd_no) {
        active_radio.play_timer++;
        if (active_radio.play_timer > 30000) active_radio.play_timer = 30000;     /* XBOX: the PC program lets it run on */
    }
    ret = PlayableSubtitleCall();
    if (active_radio.end_reserved) return 1;
    radio_text_synchronize();
    return ret;
}

/* Also called when Henry leaves the room. Then a program goes on: the flag stays set, and the event of the next room takes it over. */
// XBOX 0x000dd0e0 PC 0x004da050
static int ev_radio_sound_end(sfObj *obj)
{
    PlayableSubtitleEnd();
    if (PlayableSubtitleMessageIsEnd() || active_radio.push_off_switch || is_active_radio_noise() || active_radio.end_reserved) {
        radio_sound_stop();
        ev_radio_clear();
    }
    return 1;
}
_EventDriver ev_radio_sound = { 0, ev_radio_sound_trgchk, ev_radio_sound_init, ev_radio_sound_exec, 0, ev_radio_sound_end };

/* --------- its display, an object of the room */

/* Here it is also decided whether there will be a program the next time the player switches the radio on: in 3 of 10 cases, each time the living
   room is built, unless one is waiting already or the radio is on. Each of the six programs can come (on the PC two of them
   come only in place of the one before them in the table, when that would be repeated, because its random number % 6 is never 2 or 5). */
// XBOX 0x000dc8d0 PC 0x004d9880
void RadioLiquidCrystalConstruct(sfObj *obj)
{
    sfCharacter *liquid_crystal;
    sgAnime *anm;
    int i;

    liquid_crystal = (sfCharacter *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sfCharacter)));
    sfCharacterConstruct(liquid_crystal, sfFileArcGetAddress(RADIO_LCD_MODEL), sfFileArcGetAddress(RADIO_LCD_TEX));
    anm = sfCharacterAnime(liquid_crystal);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(RADIO_LCD_ANIM));
    if (!reserve_allpurpose_msg && !radio_is_on()) {
        if (sgMathRandI() % 100 < 30) {
            i = sgMathRandI() % ALLPURPOSE_MSG_NUM;
            if (old_allpurpose_msg_no == i) {           /* not the same again */
                i++;
                i = i >= ALLPURPOSE_MSG_NUM ? 0 : i;
            }
            old_allpurpose_msg_no = i;
            reserve_allpurpose_msg = allpurpose_msg_tbl[i];
        }
    }
}

// XBOX 0x000dc990 PC 0x004d9960
void RadioLiquidCrystalExec(sfObj *obj)
{
    sfCharacter *liquid_crystal = (sfCharacter *)obj->work_pt0;
    sgAnime *anm;

    if (radio_is_on()) {
        anm = sfCharacterAnime(liquid_crystal);
        sgAnimeProcess(anm);
    }
}

// XBOX 0x000dc9c0 PC 0x004d9990
void RadioLiquidCrystalDraw(sfObj *obj)
{
    sfCharacter *liquid_crystal = (sfCharacter *)obj->work_pt0;
    if (radio_is_on()) sfCharacterDraw(liquid_crystal);
}

// XBOX 0x000dc9e0 PC 0x0053fd10
void RadioLiquidCrystalDestruct(sfObj *obj) { sfCharacterDestruct((sfCharacter *)obj->work_pt0); }

/* --------- on and off */

/* A message of the story may break into a program or the noise, but not into the other message. */
// XBOX 0x000dca00 PC 0x004d99b0
static int ev_radio_poweron_trgchk(sfObj *obj)
{
    if (!radio_is_on()) return 1;
    return is_active_radio_allpurpose() != 0;
}

// XBOX 0x000dca20 PC 0x004d99e0
static int ev_radio_poweron_init(sfObj *obj)
{
    _EventInst *evinst;
    evinst = EventObjEventinst(obj);
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    active_radio.obj = 0;
    return 1;
}

/* Says what is to be heard; ev_radio_sound then starts by itself, because the flag is set. */
// XBOX 0x000dca50 PC 0x004d9a10
static int ev_radio_poweron_exec(sfObj *obj)
{
    _EventInst *evinst;
    sfWork val;

    evinst = EventObjEventinst(obj);
    val = EventInstVal(evinst, 0);
    memset(&active_radio, 0, sizeof(_RADIO_DATA));
    EVENT_FLAG_ON(EVENT_RADIO_ON);
    PlayableSubtitleHandlerInit();
    PlayableSubtitleMessageDataInit((_SubtitleMessageData *)val.pt);
    active_radio.msg_dt = (_SubtitleMessageData *)val.pt;
    return 1;
}

// XBOX 0x000dcac0 PC 0x004d9a60
static int ev_radio_poweron_exec_with_switch_se(sfObj *obj)
{
    sfSePosCallEx(SE_RADIO_SWITCH, 1.0f, (float *)switch_se_pos, 0, 0, SE_RANGE, 1);
    ev_radio_poweron_exec(obj);
    return 1;
}

/* The player switches it off: not in the first frames, and not while the police talk. */
// XBOX 0x000dcb00 PC 0x004d9aa0
static int ev_radio_poweroff_trgchk(sfObj *obj)
{
    if (!radio_is_on()) return 0;
    if (active_radio.play_timer <= 5) return 0;
    if (is_active_radio_allpurpose()) return 1;
    return 0;
}

// XBOX 0x000dcb30 PC 0x004d9ad0
static int ev_radio_poweroff_init(sfObj *obj)
{
    _EventInst *evinst;
    evinst = EventObjEventinst(obj);
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    return 1;
}

// XBOX 0x000dcb50 PC 0x004d9af0
static int ev_radio_poweroff_exec(sfObj *obj)
{
    sfSePosCallEx(SE_RADIO_SWITCH, 1.0f, (float *)switch_se_pos, 0, 0, SE_RANGE, 1);
    if (is_active_radio_noise()) EVENT_FLAG_OFF(EVENT_RADIO_LEFT_ON);
    active_radio.push_off_switch = 1;
    GameObjDestruct(active_radio.obj);
    return 1;
}
_EventDriver ev_3ldk0_radio_off = { 0, ev_radio_poweroff_trgchk, ev_radio_poweroff_init, ev_radio_poweroff_exec };

/* --------- the sound */

// XBOX 0x000dcbb0 PC 0x004d9b50
static void radio_sound_play(void)
{
    sfWork msg2sd[9][2] = {                     /* subtitles and their sound */
        { (int)radio_allpurpose_01, SD_RADIO_01 }, { (int)radio_allpurpose_03, SD_RADIO_03 }, { (int)radio_allpurpose_04, SD_RADIO_04 },
        { (int)radio_allpurpose_06, SD_RADIO_06 }, { (int)radio_allpurpose_07, SD_RADIO_07 }, { (int)radio_allpurpose_08, SD_RADIO_08 },
        { (int)radio_allpurpose_noise, SE_RADIO_NOISE }, { (int)radio_message_019, SD_RADIO_019 }, { (int)radio_message_038, SD_RADIO_038 }
    };
    int i;
    float angle;
    sgVec4 pos;

    active_radio.sd_no = 0;
    for (i = 0; i < sizeof(msg2sd) / sizeof(msg2sd[0]); i++) {
        if (active_radio.msg_dt == msg2sd[i][0].pt) {
            active_radio.sd_no = msg2sd[i][1].si;
            break;
        }
    }
    if (active_radio.sd_no) {
        sgVectorClear(pos);
        pos[0] = sd_pos[gamew.scene - 1][0];
        pos[1] = sd_pos[gamew.scene - 1][1];
        pos[2] = sd_pos[gamew.scene - 1][2];
        if (is_active_radio_noise()) {
            active_radio.sd_slot = sfSePosCallEx(active_radio.sd_no, sd_vol[gamew.scene - 1], pos, 0, 0, SE_RANGE, 1);
        } else {
            sfSdCallEx(active_radio.sd_no, SD_TRACK_AUTO, sd_vol[gamew.scene - 1], 0, SD_VOL_FIXED, SD_STOP_NEVER);
            angle = ev_sound_angle_from_camera(pos);
            sfSdSetAngle(active_radio.sd_no, angle);
        }
    }
    if (is_active_radio_noise()) EVENT_FLAG_ON(EVENT_RADIO_LEFT_ON);            /* until it is switched off */
}

// XBOX 0x000dcd70 PC 0x004d9d00
static void radio_sound_stop(void)
{
    if (active_radio.sd_no) {
        if (is_active_radio_noise()) {
            sfSeStop(active_radio.sd_no, active_radio.sd_slot);
            active_radio.sd_slot = 0;
            active_radio.sd_no = 0;
        } else {
            sfSdStop(active_radio.sd_no, SD_FADE_0_3_SEC);
            active_radio.sd_no = 0;
        }
    }
}

/* The subtitles follow the sound. When it is over, the radio goes off. The noise has no end. */
// XBOX 0x000dcde0 PC 0x004d9d70
static void radio_text_synchronize(void)
{
    float time;

    if (radio_is_on()) {
        if (active_radio.sd_no && !is_active_radio_noise()) {
            if (sfSdGetPlayTime(&time, active_radio.sd_no) == 1) {
                if (!PlayableSubtitleMessageForceSetByTime(time)) active_radio.end_reserved = 1;
            } else {
                active_radio.end_reserved = 1;
            }
        }
    }
}

// XBOX 0x000dce40 PC 0x004d9dd0
void ev_radio_waittimer_update(void)
{
    if (active_radio.wait_timer > 0) active_radio.wait_timer--;
}

/* For demos and for the looks through the holes and the window: the radio goes off, and the noise does not come back by itself. */
// XBOX 0x000dce60 PC 0x004d9df0
void ev_radio_end_reserved(void)
{
    if (radio_is_on()) {
        active_radio.end_reserved = 1;
        if (is_active_radio_noise()) EVENT_FLAG_OFF(EVENT_RADIO_LEFT_ON);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
