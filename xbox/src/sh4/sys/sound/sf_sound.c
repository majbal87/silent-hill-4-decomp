/* sh4/sys/sound/sf_sound.c: what the game calls to play sound. There are three kinds:

   - Effects (sfSe...): short sounds from memory, numbers from 40000 on. sfSeCallEx starts one with a fixed volume, sfSePosCallEx one at a place;
     both return a slot, with which it can be changed and stopped. The work is done by sd/sd_trg.c.
   - Streams (sfSd..., "ADX"): long sounds, read from the disc while they play. There are only two tracks for them, so a new one can end an old one.
     Numbers below 10000 are the sound of demos, from 10000 music, from 20000 noises, from 30000 voices. What each track does stands in
     seqAdxMan.track; sound.c looks after it once a frame.
   - The sequence ("Seq", 43000 to 43006): music of up to five parts that play together (trackMan 0 to 5 has room for six). Each stage from 2 to 8
     has one; it begins silent with the stage, and the areas of sd_track.c fade its parts in and out.

   Volumes are 0 to 1 here and 0 to 127 in the functions below this file; adxSetOutVol wants tenths of a decibel (dbTable). On the way each is
   multiplied by the volumes near the end of the file: those of the options, and for most sounds that of the menu, which makes them quieter while a
   menu is open. */
#include <stdio.h>
#include "sys_sound.h"
#include "camera_funcs.h"
#include "pc_settings.h"
#include "pc_sound.h"

#define SE_CHANGE_OK     99                     /* returned by the two ...ChangeEx; nobody asks for it */

static int sdRadPan2IntPan(float rad_pan);

typedef struct { float bgm; float se; float stream; float inMenu; } SD_MASTER_VOLUME;
typedef struct { int type; int depth; } SD_REV_MANAGER;
typedef struct {
    int stage;
    int no;                                     /* the sequence's number */
    int chan[16];                               /* for each MIDI channel, which part it belongs to; -1: none */
} SD_SEQ_MANAGER;
typedef struct { int stage; int scene; int type; int depth; } SD_REV_TABLE;
typedef struct {                 /* 0x40 bytes */
    int stat;                    /* 00 */
    int no;
    int next_no;
    int vol_type;
    int next_vol_type;           /* 10 */
    int stop_type;
    int next_stop_type;
    int fade_out_type;
    float now_volume;            /* 20 */
    float next_volume;
    float radius;
    sgVec4 genPos;               /* 2c */
} SD_TRACK_PLAY_MANAGER;

static SD_MASTER_VOLUME masterVolume;
static SD_REV_MANAGER revMan;
SD_RADIO_MANAGER radioMan[4];                   /* ORDER. sound.c gives it its first values, and nothing uses them */
static SD_TRACK_PLAY_MANAGER trackReserve[3];   /* only sdInitTrackReserve sets it. Xbox: static, unlike the PC's: it stands in this file's own block */

/* Volume 0..127 to tenths of a decibel, for the streams (adxSetOutVol) and films. Close to 200 * log10((volume + 1) / 128); 0 is set to -960,
   silence. */
int dbTable[128] = {
    -960, -361, -326, -301, -281, -265, -252, -240, -230, -221, -213, -205, -198, -192, -186, -180,
    -175, -170, -165, -161, -156, -152, -149, -145, -141, -138, -135, -132, -128, -126, -123, -120,
    -117, -115, -112, -110, -107, -105, -103, -101, -98, -96, -94, -92, -90, -88, -87, -85,
    -83, -81, -79, -78, -76, -74, -73, -71, -70, -68, -67, -65, -64, -62, -61, -60,
    -58, -57, -56, -54, -53, -52, -51, -49, -48, -47, -46, -45, -44, -43, -41, -40,
    -39, -38, -37, -36, -35, -34, -33, -32, -31, -30, -29, -28, -27, -26, -25, -24,
    -24, -23, -22, -21, -20, -19, -18, -18, -17, -16, -15, -14, -13, -13, -12, -11,
    -10, -10, -9, -8, -7, -7, -6, -5, -4, -4, -3, -2, -2, -1, 0, 0,
};

/* Noises that keep their volume while a menu is open: what is heard on the telephone and the cassette in room 302. BUG (original), without
   effect: the -1 for which sdCheckMenuVolume looks is missing. It reads on into seqMan and finds one there, as the third number. */
int labelTable[4] = { 20216, 20110, 20222, 20219 };

/* The sequences. Channel n is the nth sound of the stage's seq?.xwb; the channels for which there is none do nothing. */
SD_SEQ_MANAGER seqMan[8] = {
    { GAME_STAGE_WATER, SEQ_WATER, { -1, 0, 1, 2, 2, 3, 4, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_HOME, SEQ_HOME, { -1, 0, 1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_HOSPITAL, SEQ_HOSPITAL, { -1, 0, 0, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_PAST_HOME, SEQ_PAST_HOME, { -1, 0, 0, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_FOREST, SEQ_FOREST, { -1, 0, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_BUILDING, SEQ_BUILDING, { -1, 0, 1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { GAME_STAGE_SUBWAY, SEQ_SUBWAY, { -1, 0, 1, 2, 3, 3, 4, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
    { 0, -1, { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0 } },
};

/* Reverb by stage and scene; scene -1: the rest of the stage. It goes into the PS2's queue (sd/sd.c) and is not heard: the sound engine has
   its own table by stage (reverb_by_stage, pc/sound/sound_engine.cpp). */
SD_REV_TABLE revTable[19] = {
    { GAME_STAGE_SUBWAY, SCENE_SB03_TOILETS, 3, 10 }, { GAME_STAGE_SUBWAY, SCENE_SB10_LADDER, 3, 10 },
    { GAME_STAGE_SUBWAY, SCENE_SB11_LADDER, 3, 10 }, { GAME_STAGE_SUBWAY, SCENE_SB15_TRAIN_BUTTON, 3, 10 },
    { GAME_STAGE_SUBWAY, 16, 3, 10 }, { GAME_STAGE_SUBWAY, 17, 3, 10 }, { GAME_STAGE_SUBWAY, 18, 3, 10 }, { GAME_STAGE_SUBWAY, 19, 3, 10 },
    { GAME_STAGE_SUBWAY, 24, 3, 10 }, { GAME_STAGE_SUBWAY, -1, 3, 50 }, { GAME_STAGE_WATER, SCENE_MZ31_TOWER, 3, 10 },
    { GAME_STAGE_WATER, SCENE_MZ32_WATER_WHEEL, 3, 10 }, { GAME_STAGE_WATER, SCENE_MZ33_TOWER_TOP, 3, 10 }, { GAME_STAGE_WATER, 34, 3, 10 },
    { GAME_STAGE_WATER, 41, 3, 10 }, { GAME_STAGE_WATER, 42, 3, 10 }, { GAME_STAGE_WATER, SCENE_MZ43_SECOND_START, 3, 10 },
    { GAME_STAGE_WATER, -1, 3, 50 }, { -1, -1, 3, 10 },
};
/* XBOX only: behind revTable the Xbox program has one more number, 1 (0x328b20), and then four bytes of zeros up to sf_sound_data.c's
   variables, which stand on a line of 8. No instruction of the program points at either (tools/xbox/refs.py), so what it is is not known,
   nor whether it is one number of four bytes, as here, or eight bytes. The name is ours. */
static int unknown_328b20 = 1;

static float SeCallPosDistance(float *pos, float muteMeter, int mode);
static float SeCallPosDirection(float *pos);

/* Returns 1 if the menu does not change this noise's volume. */
// XBOX 0x00167d00 PC 0x0056bd60
static int sdCheckMenuVolume(int no)
{
    int i;
    int ret = 0;

    for (i = 0; labelTable[i] != -1; i++) {
        if (labelTable[i] == no) {
            ret = 1;
            break;
        }
    }
    return ret;
}

/* ---------------------------------------------------------------- effects */

/* An effect with a fixed volume. pan: radians, 0 the middle, a quarter turn to the right, minus a quarter to the left. Returns its slot; 0 if it
   could not be played, and -1 without sound or if no slot is free. The engine (pc/sound) uses neither pitch nor overwrite. */
// XBOX 0x00168940 PC 0x0056c9b0
int sfSeCallEx(int se_no, float volume, float pan, int pitch, int overwrite)
{
    int Ivol, Ipan;

    if (!sfIsSoundOn()) return -1;
    if (se_no == 0) return -1;
    Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * volume * 127.0f);      /* the PC leaves the menu's factor out for SE_ITEMBOX_OPEN; the Xbox does not */
    Ivol = SD_LIMIT(Ivol, 0, 127);
    Ipan = sdRadPan2IntPan(pan);
    return sdTrgPlay(CHANNEL_OF_EFFECT, se_no, Ivol, Ipan, pitch, overwrite);
}

/* An effect at a place; returns the same. With 3D sound DirectSound makes it quieter with the distance, and mode and radius are not used; else they
   say how (SeCallPosDistance). A negative volume means the same volume at any distance, but only without 3D sound. */
// XBOX 0x001689e0 PC 0x0056ca70
int sfSePosCallEx(int se_no, float volume, float *pos, int pitch, int mode, float radius, int overwrite)
{
    int Ivol, Ipan;
    float distVol, radPan;

    if (!sfIsSoundOn()) return -1;
    if (se_no == 0) return -1;

    if (pcSoundIs3D()) {
        if (volume < 0.0f) volume = -volume;
        pitch = SD_LIMIT(pitch, -1024, 0x2fff);
        Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * volume * 127.0f);
        Ivol = SD_LIMIT(Ivol, 0, 127);
        return sdTrgPlayPos(CHANNEL_OF_EFFECT, se_no, Ivol, pos, pitch, overwrite);
    }

    if (volume < 0.0f) distVol = sgMathAbsF(volume);
    else distVol = SeCallPosDistance(pos, radius, mode) * volume;
    distVol = sgMathClampF(distVol, 0.0f, 1.0f);
    radPan = SeCallPosDirection(pos);
    Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * distVol * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    Ipan = sdRadPan2IntPan(radPan);
    pitch = SD_LIMIT(pitch, -1024, 0x2fff);
    return sdTrgPlay(CHANNEL_OF_EFFECT, se_no, Ivol, Ipan, pitch, overwrite);    /* the PC has sdTrgPlayPan for this; the Xbox program has none */
}

/* an effect of the menus: not made quieter by them */
// XBOX 0x00168bb0 PC 0x0056cc40
int sfSeSysCallEx(int se_no)
{
    int Ivol, Ipan;

    if (!sfIsSoundOn()) return -1;
    if (se_no == 0) return -1;
    Ivol = ftoi(sfGetSeMaster() * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    Ipan = sdRadPan2IntPan(0.0f);
    return sdTrgPlay(CHANNEL_OF_EFFECT, se_no, Ivol, Ipan, 0, 1);
}

/* New volume and pan for an effect that plays. slot 0: for all effects of this number. pitch is not used. */
// XBOX 0x00168c30 PC 0x0056ccc0
int sfSeChangeEx(int se_no, float volume, float pan, int pitch, int slot)
{
    int Ivol, Ipan;

    if (!sfIsSoundOn()) return -1;
    if (se_no == 0) return -1;
    Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    Ipan = sdRadPan2IntPan(pan);
    sdTrgSetVol(CHANNEL_OF_EFFECT, se_no, slot, Ivol, Ipan);
    return SE_CHANGE_OK;
}

/* The same for one at a place. A negative volume does not have the meaning of sfSePosCallEx here: it makes the effect silent. */
// XBOX 0x00168cd0 PC 0x0056cd50
int sfSePosChangeEx(int se_no, float volume, float *pos, int pitch, int mode, float radius, int slot)
{
    int Ivol, Ipan;
    float distVol, radPan;

    if (!sfIsSoundOn()) return -1;
    if (se_no == 0) return -1;

    if (pcSoundIs3D()) {
        Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * volume * 127.0f);
        Ivol = SD_LIMIT(Ivol, 0, 127);
        sdTrgSetVolPos(CHANNEL_OF_EFFECT, se_no, slot, Ivol, pos);
        return SE_CHANGE_OK;
    }

    distVol = SeCallPosDistance(pos, radius, mode) * volume;
    distVol = sgMathClampF(distVol, 0.0f, 1.0f);
    radPan = SeCallPosDirection(pos);
    Ivol = ftoi(sfGetSeMaster() * sdGetMenuMaster() * distVol * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    Ipan = sdRadPan2IntPan(radPan);
    sdTrgSetVol(CHANNEL_OF_EFFECT, se_no, slot, Ivol, Ipan);
    return SE_CHANGE_OK;
}

/* slot 0: all effects of this number */
// XBOX 0x00167d30 PC 0x0056bd90
void sfSeStop(int se_no, int slot)
{
    if (sfIsSoundOn() && se_no != 0) sdTrgStop(CHANNEL_OF_EFFECT, se_no, slot);
}

/* for the two halves ("cores") of the PS2's sound chip; no effect here, see revTable */
// XBOX 0x00167d60 PC 0x0056bdc0
void sdSysSetReverb(void)
{
    if (sfIsSoundOn()) {
        sdSetReverb(0, revMan.type, revMan.depth);
        sdSetReverb(1, revMan.type, revMan.depth);
    }
}

/* ---------------------------------------------------------------- the sequence, and the streams */

/* What a stream does, ADX_STATE_... Of CRI's numbers (adxGetStat) ADXT_STAT_DECINFO, _PREP and _ERROR do not come up here. */
// XBOX 0x00167da0 PC 0x0056be00
int sdSysGetAdxState(int track_no)
{
    int retState;

    switch (adxGetStat(track_no)) {
    case ADXT_STAT_STOP: retState = ADX_STATE_STOPPED; break;
    case ADXT_STAT_DECINFO: case ADXT_STAT_PREP: retState = ADX_STATE_READYING; break;
    case ADXT_STAT_PLAYING: retState = ADX_STATE_PLAYING; break;
    case ADXT_STAT_DECEND: retState = ADX_STATE_RUNS_OUT; break;
    case ADXT_STAT_PLAYEND: case ADXT_STAT_ERROR: retState = ADX_STATE_STOPPED; break;
    default: retState = ADX_STATE_STOPPED; break;
    }
    return retState;
}

/* Starts the sequence; its data must be loaded. The parts begin silent, or all with `volume` if volType is not SD_VOL_AREA.

   BUG (original), without effect: Ivol is multiplied by the volumes and by 127 here and once more in sdSequenceTrackVolume, so almost any volume
   above 0 would come out as the loudest, for one frame, until sdSequeceExec sets it right. The game only starts sequences with SD_VOL_AREA. */
// XBOX 0x001694b0 PC 0x0056d4a0
void sdSysPlaySeq(int seq_no, int volType, float volume)
{
    int i, Ivol;

    if (!sfIsSoundOn()) return;
    if (seqAdxMan.seq_now_trg != seq_no) {
        printf("SD:sdSysPlaySeq() Not Ready Seq Trg Data!\n");
        return;
    }

    if (volType == SD_VOL_AREA) volume = 0.0f;
    Ivol = ftoi(sfGetBgmMaster() * sdGetMenuMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    sdTrgPlay(CHANNEL_OF_EFFECT, seq_no, 127, PAN_MIDDLE, 0, 0);
    seqAdxMan.seq_no = seq_no;
    seqAdxMan.seq_vol_stat = volType;
    seqAdxMan.seq_stat = SD_STAT_PLAY;
    seqAdxMan.seq_next_no = -1;
    seqAdxMan.seq_vol_next_stat = SD_VOL_AREA;

    for (i = 0; i < 6; i++) {
        sdSequenceTrackVolume(i, (float)Ivol);
        trackMan[i].status = SD_TRACK_STAT_SILENT;
        trackMan[i].fade_in_type = 0;
        trackMan[i].fade_out_type = 0;
        trackMan[i].volume = volume;
    }
}

/* Loads a sequence and starts it (sdSysSeqTrgCheckLoadEnd); one that plays is faded out first. Called when a stage begins.

   BUG (original), without effect: at the end of that fade sdSysStopSeq sets seq_now_trg to -1, and then sdSysPlaySeq refuses the new sequence. In the
   game the old one is always stopped before (game_stage.c). */
// XBOX 0x001695d0 PC 0x0056d5a0
void sdSysPlaySeqWithTrgLoad(int seq_no, int fadeType, int volType, float volume)
{
    if ((seqAdxMan.seq_stat == SD_STAT_PLAY && seqAdxMan.seq_no == seq_no) ||
        (seqAdxMan.seq_stat == SD_STAT_START && seqAdxMan.seq_next_no == seq_no)) {
        printf("SD:Seq Already play!\n");
        return;
    }
    if (seqAdxMan.seq_now_trg == seq_no) {
        sdSysPlaySeq(seq_no, volType, volume);
        return;
    }

    seqAdxMan.seq_next_no = seq_no;
    seqAdxMan.seq_vol_next_stat = volType;
    seqAdxMan.seq_next_volume = volume;
    seqAdxMan.seq_now_trg = seq_no;
    seqAdxMan.seq_fLoadOnly = 0;
    if (seqAdxMan.seq_stat == SD_STAT_STOP) sdSysSeqTrgLoadStart();
    else sdSysStopSeqWithFade(fadeType, 0);
}

/* The loading of the sequence in seq_next_no begins. The other branch is never reached: nothing sets fNowSeLoading or fNowEnemySeLoading to 1. */
// XBOX 0x00168e40 PC 0x0056cea0
void sdSysSeqTrgLoadStart(void)
{
    char name[128];                             /* not used. The PC program checks its stack in this function, so there was an array; the
                                                   Xbox's bytes come out with or without it */

    if (!ssd.fNowSeLoading && !ssd.fNowEnemySeLoading) {
        seqAdxMan.seq_stat = SD_STAT_START;
        seqAdxMan.seq_no = -1;
        ssd.seqTrgLoadStep = 1;
    } else {
        sdSysStopSeq(1);
    }
}

/* Once a frame: starts the sequence when it is loaded. Here there is nothing to load, that was done with the stage (pcSoundStageLoad). */
// XBOX 0x00169670 PC 0x0056d640
void sdSysSeqTrgCheckLoadEnd(void)
{
    int ret;

    if (!ssd.seqTrgLoadStep) return;
    ret = sfSoundDataLoadSetEndCheck();
    if (ret == 1) {
        if (seqAdxMan.seq_next_no != -1 && !seqAdxMan.seq_fLoadOnly)
            sdSysPlaySeq(seqAdxMan.seq_next_no, seqAdxMan.seq_vol_next_stat, seqAdxMan.seq_next_volume);
        StreamQueueingReady();                  /* does nothing, see there */
        ssd.seqTrgLoadStep = 0;
    } else if (ret == 0) {
        printf("SD:Wait Seq Load!\n");
    } else {
        printf("SD:ERROR in Wait Seq Load!\n");
        ssd.seqTrgLoadStep = 0;
    }
}

/* at once. fNextClear 1: also forget the one that was to come after it (so in all functions here) */
// XBOX 0x00167df0 PC 0x0056be50
void sdSysStopSeq(int fNextClear)
{
    if (sfIsSoundOn()) {
        sdTrgStopVab(CHANNEL_SEQ);
        seqAdxMan.seq_stat = SD_STAT_STOP;
        seqAdxMan.seq_no = -1;
        seqAdxMan.seq_now_trg = -1;
        if (fNextClear) seqAdxMan.seq_next_no = -1;
    }
}

/* sound.c does the fading (sdSequeceExec). */
// XBOX 0x00167e30 PC 0x0056be90
void sdSysStopSeqWithFade(int fadeType, int fNextClear)
{
    switch (seqAdxMan.seq_stat) {
    case SD_STAT_START:
    case SD_STAT_PLAY:
    case SD_STAT_FADE_OUT:
        seqAdxMan.seq_stat = SD_STAT_FADE_OUT;
        if (fNextClear) seqAdxMan.seq_next_no = -1;
        seqAdxMan.seq_fade_out_type = fadeType;
        break;
    }
}

/* Plays a stream on a track, at once, whatever plays there. Demos keep their volume while a menu is open, and so do the noises of labelTable.

   stopType: what happens at a change of scene: with SD_STOP_NEVER it plays on, with SD_STOP_WITH_SCENE it fades out before it, from 2 on after it,
   with the kind of fade stopType - 1. Whatever it says, a stream with SD_VOL_DISTANCE ends before the change, and if both tracks play, one of them
   does too (sdInitBeforeSceneChange and sdInitAfterSceneChange in sound.c). */
// XBOX 0x00168ea0 PC 0x0056cf30
void sdSysPlayADX(int adx_no, int track, int volType, int stopType, float volume)
{
    int Ivol, pt, playAdxNo;

    if (adx_no < SD_NO_BGM) Ivol = ftoi(sdGetStreamMaster() * volume * 127.0f);
    else if (adx_no < SD_NO_LONG_SE) Ivol = ftoi(sfGetBgmMaster() * sdGetMenuMaster() * volume * 127.0f);
    else if (adx_no < SD_NO_VOICE) {
        if (!sdCheckMenuVolume(adx_no)) Ivol = ftoi(sdGetMenuMaster() * sfGetSeMaster() * volume * 127.0f);
        else Ivol = ftoi(sfGetSeMaster() * volume * 127.0f);
    } else Ivol = ftoi(sdGetStreamMaster() * sdGetMenuMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    adxSetOutVol(track, dbTable[Ivol]);
    adxSetPan(track, 0, SD_PAN_AS_RECORDED);
    adxSetPan(track, 1, SD_PAN_AS_RECORDED);

    if (DataPathType()) sfSeGetAdxInfo(&pt, &playAdxNo, adx_no);
    else sdMergeGetAdxNoFromBgmNo(&pt, &playAdxNo, adx_no);     /* never reached: DataPathType always returns 1 */
    adxPlay(track, pt, playAdxNo);

    seqAdxMan.track[track].adx_no = adx_no;
    seqAdxMan.track[track].stat = SD_STAT_START;
    seqAdxMan.track[track].adx_next_no = -1;
    seqAdxMan.track[track].vol_stat = volType;
    seqAdxMan.track[track].vol_next_stat = SD_VOL_FIXED;
    seqAdxMan.track[track].fade_out_type = SD_FADE_0_5_SEC;
    seqAdxMan.track[track].stop_type = stopType;
    trackMan[6 + track].volume = volume;
}

/* at once; track: 0, 1 or SD_TRACK_BOTH */
// XBOX 0x00167e70 PC 0x0056bed0
void sdSysStopADX(int track, int fNextClear)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (track == i || track == SD_TRACK_BOTH) {
            adxPause(i, 0);
            adxStop(i);
            seqAdxMan.track[i].stat = SD_STAT_STOP;
            seqAdxMan.track[i].adx_no = -1;
            if (fNextClear) seqAdxMan.track[i].adx_next_no = -1;
            trackMan[6 + i].volume = 0.0f;
        }
    }
}

/* the volume of a part of the sequence, on all channels that belong to it */
// XBOX 0x001690a0 PC 0x0056d0e0
void sdSequenceTrackVolume(int track_no, float volume)
{
    int Ivol, i, j;

    if (!sfIsSoundOn()) return;
    Ivol = ftoi(sfGetBgmMaster() * sdGetMenuMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);

    for (i = 0; seqMan[i].no >= 0; i++) {
        if (seqMan[i].no == seqAdxMan.seq_no) {
            for (j = 0; j < 16; j++)
                if (seqMan[i].chan[j] == track_no) sdTrgSetMidiVol(CHANNEL_OF_EFFECT, seqAdxMan.seq_no, 0, j, Ivol, PAN_MIDDLE);
            break;
        }
    }
}

/* the volume of a stream; which options and whether the menu count, as in sdSysPlayADX */
// XBOX 0x00169170 PC 0x0056d1a0
void sdADXTrackVolume(int adx_track_no, float volume)
{
    int Ivol;
    int adx_no = seqAdxMan.track[adx_track_no].adx_no;

    if (adx_no < SD_NO_BGM) Ivol = ftoi(sdGetStreamMaster() * volume * 127.0f);
    else if (adx_no < SD_NO_LONG_SE) Ivol = ftoi(sfGetBgmMaster() * sdGetMenuMaster() * volume * 127.0f);
    else if (adx_no < SD_NO_VOICE) {
        if (!sdCheckMenuVolume(adx_no)) Ivol = ftoi(sdGetMenuMaster() * sfGetSeMaster() * volume * 127.0f);
        else Ivol = ftoi(sfGetSeMaster() * volume * 127.0f);
    } else Ivol = ftoi(sdGetStreamMaster() * sdGetMenuMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    adxSetOutVol(adx_track_no, dbTable[Ivol]);
    trackMan[6 + adx_track_no].volume = volume;
}

/* sound.c does the fading (adxVolumeControl). A paused track goes on for it. */
// XBOX 0x00167ee0 PC 0x0056bf40
void sdSysStopADXWithFade(int track, int fadeType, int fNextClear)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (track == i || track == SD_TRACK_BOTH) {
            switch (seqAdxMan.track[i].stat) {
            case SD_STAT_PAUSE:
                adxPause(i, 0);
            /* fall through */
            case SD_STAT_START:
            case SD_STAT_PLAY:
            case SD_STAT_FADE_OUT:
                seqAdxMan.track[i].stat = SD_STAT_FADE_OUT;
                if (fNextClear) seqAdxMan.track[i].adx_next_no = -1;
                seqAdxMan.track[i].fade_out_type = fadeType;
                break;
            }
        }
    }
}

/* trackReserve is not used by anything else. */
// XBOX 0x00167f50 PC 0x0056bfb0
void sdInitTrackReserve(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        trackReserve[i].stat = SD_STAT_STOP;
        trackReserve[i].no = -1;
        trackReserve[i].next_no = -1;
        trackReserve[i].vol_type = SD_VOL_FIXED;
        trackReserve[i].next_vol_type = SD_VOL_FIXED;
        trackReserve[i].stop_type = SD_STOP_NEVER;
        trackReserve[i].next_stop_type = SD_STOP_NEVER;
        trackReserve[i].fade_out_type = SD_FADE_0_5_SEC;
        trackReserve[i].now_volume = 0.0f;
        trackReserve[i].next_volume = 0.0f;
        trackReserve[i].radius = METER(20.0f);
        sgVectorClear(trackReserve[i].genPos);
        trackReserve[i].genPos[3] = 1.0f;
    }
}

// XBOX 0x00167fd0 PC 0x0056c010
void sdInitReverb(void)
{
    revMan.type = 3;
    revMan.depth = 10;
    sdSysSetReverb();
}

/* Looks up the reverb of a scene. Returns 1 if it is another one; the caller then sets it with sdSysSetReverb. */
// XBOX 0x00168020 PC 0x0056c060
int sdChangeReverb(int stage_no, int scene_no)
{
    int type;
    int depth;
    int i;

    type = 3;
    depth = 10;
    for (i = 0; revTable[i].stage != -1; i++) {
        if (revTable[i].stage == stage_no && revTable[i].scene == -1) {
            type = revTable[i].type;
            depth = revTable[i].depth;
            break;
        }
        if (revTable[i].stage == stage_no && revTable[i].scene == scene_no) {
            type = revTable[i].type;
            depth = revTable[i].depth;
            break;
        }
    }

    if (revMan.type == type && revMan.depth == depth) return 0;
    revMan.type = type;
    revMan.depth = depth;
    return 1;
}

/* The number of the stage's sequence, or -1. For a stage without one the search runs past the end of seqMan, to the -1 that ends revTable. */
// XBOX 0x001680a0 PC 0x0056c0e0
int sdChangeStage2TrgNo(int stage_no)
{
    int ret = -1;
    int i;

    for (i = 0; seqMan[i].stage != -1; i++) {
        if (seqMan[i].stage == stage_no) {
            ret = seqMan[i].no;
            break;
        }
    }
    return ret;
}

/* Plays a stream; with SD_VOL_AREA and SD_VOL_DISTANCE it begins silent. While a film is shown it does nothing. */
// XBOX 0x001692d0 PC 0x0056d2c0
void sdSysPlayADXWithTrackMan(int adx_no, int track, int volType, int stopType, float volume)
{
    int status, fade_type;

    if (ssd.movieStart) return;

    if (volType == SD_VOL_AREA) {
        status = SD_TRACK_STAT_SILENT;
        fade_type = 0;
        volume = 0.0f;
    } else {
        status = SD_TRACK_STAT_FULL;
        fade_type = SD_FADE_0_5_SEC;
        if (volType != SD_VOL_FIXED) volume = 0.0f;
    }
    if (track == 0) {
        trackMan[6].status = status;
        trackMan[6].fade_in_type = fade_type;
        trackMan[6].fade_out_type = fade_type;
        trackMan[6].volume = volume;
    } else {
        trackMan[7].status = status;
        trackMan[7].fade_in_type = fade_type;
        trackMan[7].fade_out_type = fade_type;
        trackMan[7].volume = volume;
    }
    sdSysPlayADX(adx_no, track, volType, stopType, volume);
}

/* What the game calls to play a stream; every call gives track SD_TRACK_AUTO. Voices, from 30000 on, are not played that way: they need StreamReady
   (adx_file.c). pan is not used. SD_TRACK_SEQ would play a sequence, but nobody asks for that. */
// XBOX 0x001696f0 PC 0x0056d6c0
void sfSdCallEx(int no, int track, float volume, float pan, int volType, int stopType)
{
    int tr = track;

    if (track == SD_TRACK_AUTO && no < SD_NO_VOICE) tr = sdTrackAutoSelect(no);
    if (tr == 0 || tr == 1) sdSysPlayADXWithTrackMan(no, tr, volType, stopType, volume);
    if (tr == SD_TRACK_SEQ) sdSysPlaySeqWithTrgLoad(no, SD_FADE_0_5_SEC, volType, volume);
}

static __inline int GetPlayTrack(int no)
{
    int tr;

    for (tr = 0; tr < 2; tr++)
        if (seqAdxMan.track[tr].adx_no == no) return tr;
    return -1;
}

/* Fades out a stream. fadeType: SD_FADE_...

   BUG (original): if the stream does not play (any more), the stage's sequence is faded out instead, and it stays silent until a stage is loaded
   again. That happens at least when the fat ghost's song has come to its end (en_fat.c); in the past home when Henry leaves a scene with one of the
   figures that speak as the father (ev_pasthome_cm_father_end), or the first scene with the child's voice (ev_psthome0_203_end), and that voice is not
   playing; and in the building when he leaves scene 19 or 20 on the second visit, before he has read the newspaper (ev_building0_bd_2249_01_end). */
// XBOX 0x001680e0 PC 0x0056c120
void sfSdStop(int no, int fadeType)
{
    int tr = GetPlayTrack(no);

    if (tr == 0 || tr == 1) sdSysStopADXWithFade(tr, fadeType, 1);
    if (tr == SD_TRACK_SEQ) sdSysStopSeqWithFade(fadeType, 1);
}

/* both streams, at once and with nothing to follow. Only the title does that. */
// XBOX 0x00168160 PC 0x0056c1a0
void sfSdStopAllForce(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        adxPause(i, 0);
        adxStop(i);
        seqAdxMan.track[i].stat = SD_STAT_STOP;
        seqAdxMan.track[i].before_stat = SD_STAT_STOP;
        seqAdxMan.track[i].adx_no = -1;
        seqAdxMan.track[i].adx_next_no = -1;
        seqAdxMan.track[i].vol_stat = SD_VOL_AREA;
        seqAdxMan.track[i].fade_out_type = SD_FADE_1_5_SEC;
        seqAdxMan.track[i].next_volume = 1.0f;
    }
}

/* pan from -1, left, to 1, right; only while ssd.monoType is 0, which it always is on the Xbox (sfSoundSystemColdInit) */
// XBOX 0x001681c0 PC 0x0056c1f0
void sfSdSetPan(int no, float pan)
{
    int tr = GetPlayTrack(no);
    int adx_pan;

    if (tr >= 0) {
        adx_pan = (int)(pan * 15.0f);
        adx_pan = SD_LIMIT(adx_pan, -15, 15);
        if (!ssd.monoType) {                    /* the PC asks the opposite: there 0 is mono and gets no pan */
            adxSetPan(tr, 0, adx_pan);
            adxSetPan(tr, 1, adx_pan);
        }
    }
}

// XBOX 0x00169370 PC 0x0056d360
void sfSdSetVolume(int no, float vol)
{
    int tr = GetPlayTrack(no);

    if (tr >= 0) sdADXTrackVolume(tr, vol);
}

/* The pan by an angle in radians: 0 and half a turn are the middle, a quarter turn is left, minus a quarter right (the other way round than
   the pan of effects). */
// XBOX 0x00168230 PC 0x0056c260
void sfSdSetAngle(int no, float angle)
{
    int tr = GetPlayTrack(no);
    float pan, unused;                          /* unused: set, but never read */

    angle += RAD(90.0f);
    if (angle > RAD(180.0f)) angle -= RAD(360.0f);
    if (tr >= 0) {
        pan = sgMathCosF(angle);
        unused = sgMathSinF(angle);
        sfSdSetPan(no, pan);
    }
}

/* Gives the seconds a stream has played. Returns 0 if it does not play. */
// XBOX 0x001682b0 PC 0x0056c2d0
int sfSdGetPlayTime(float *time, int no)
{
    int playTime;
    int trackNum = -1;
    int i;

    for (i = 0; i < 2; i++) {
        if (no == seqAdxMan.track[i].adx_no) {
            trackNum = i;
            break;
        }
    }
    if (trackNum == -1) return 0;

    playTime = adxGetTime(trackNum);
    *time = playTime * 0.01f;
    return 1;
}

/* Where a stream is: in which packed file, and its number in it. Voices are in the music's file too. */
// XBOX 0x00168300 PC 0x0056c330
void sfSeGetAdxInfo(int *pt, int *adx_no, int se_no)
{
    if (se_no < SD_NO_BGM) {
        *pt = SD_PART_STAGE;
        *adx_no = se_no;
    } else if (se_no < SD_NO_LONG_SE) {
        *pt = SD_PART_BGM;
        *adx_no = se_no - SD_NO_BGM;
    } else if (se_no < SD_NO_VOICE) {
        *pt = SD_PART_SE;
        *adx_no = se_no - SD_NO_LONG_SE;
    } else if (se_no < SD_NO_SE) {
        *pt = SD_PART_BGM;
        *adx_no = se_no - SD_NO_VOICE;
    }
}

/* the track on which it plays, or -1 */
// XBOX 0x00168380 PC 0x0056c3b0
int sdGetTrackNo(int bgm_no)
{
    if (seqAdxMan.track[0].adx_no == bgm_no) return 0;
    if (seqAdxMan.track[1].adx_no == bgm_no) return 1;
    return -1;
}

/* the sequence and all effects ("Spu" is the PS2's sound chip), but not the streams */
// XBOX 0x001683b0 PC 0x0056c3e0
void sdAllStopSpu(void)
{
    if (sfIsSoundOn()) {
        sdSysStopSeq(1);
        sdTrgStopAll();
    }
}

/* sdOutputMono (PC 0x0056c420), which switched the sound to the option's mono, stereo or 3D, is not in the Xbox program: every function that
   begins between 0x167d00 and 0x169750, this file's range, is another function of this file, and miscOptionWorkColdInit (0x126060), which
   calls it on the PC after reading the options, does not call it on the Xbox. ssd.monoType stays as sfSoundSystemColdInit sets it. */

/* ---------------------------------------------------------------- the volumes everything is multiplied by, 0..1 */

/* The option for the music. It also sets the volume of voices and demos ("stream"). */
// XBOX 0x001693a0 PC 0x0056d3a0
void sfSetBgmMaster(float volume)
{
    int i;

    volume = sgMathClampF(volume, 0.0f, 1.0f);
    masterVolume.bgm = volume;
    for (i = 0; i < 6; i++) sdSequenceTrackVolume(i, trackMan[i].volume);
    sdADXTrackVolume(0, trackMan[6].volume);
    sdADXTrackVolume(1, trackMan[7].volume);
    sdSetStreamMaster(volume);
}

// XBOX 0x001683f0 PC 0x0056c460
float sfGetBgmMaster(void) { return masterVolume.bgm; }
/* the option for the effects; it counts the next time an effect's volume is set */
// XBOX 0x00168400 PC 0x0056c470
void sfSetSeMaster(float volume) { masterVolume.se = sgMathClampF(volume, 0.0f, 1.0f); }
// XBOX 0x00168450 PC 0x0056c4c0
float sfGetSeMaster(void) { return masterVolume.se; }

void sdSetStreamMaster(float volume) { masterVolume.stream = sgMathClampF(volume, 0.0f, 1.0f); }
// XBOX 0x00168460 PC 0x0056c4d0
float sdGetStreamMaster(void) { return masterVolume.stream; }

/* What a menu makes of the game's sounds: not quieter than a fifth here, down to silence with the next one. sdMenuExec in sound.c fades it. */
// XBOX 0x00168470 PC 0x0056c4e0
void sdSetMenuMaster(float volume) { masterVolume.inMenu = sgMathClampF(volume, 0.2f, 1.0f); }
// XBOX 0x001684d0 PC 0x0056c530
void sdSetMenuMasterDirect(float volume) { masterVolume.inMenu = sgMathClampF(volume, 0.0f, 1.0f); }
// XBOX 0x00168520 PC 0x0056c580
float sdGetMenuMaster(void) { return masterVolume.inMenu; }

/* no effect here, see sd/sd.c */
// XBOX 0x00168530 PC 0x0056c590
void sdSetSpuMaster(float volume)
{
    int Ivol = ftoi(volume * 127.0f);

    sdSetMVol(SD_LIMIT(Ivol, 0, 127));
}

// XBOX 0x00169480 PC 0x0056d480
float sdCalcVolumeForAdxSe(float *pos, float muteMeter, int mode) { return SeCallPosDistance(pos, muteMeter, mode); }

/* ---------------------------------------------------------------- where a sound is */

/* radians to 0, left, over 63, before or behind, to 127, right */
// XBOX 0x00168580 PC 0x0056c5e0
static int sdRadPan2IntPan(float rad_pan)
{
    float tmp = (sgMathCosF(RAD(90.0f) - rad_pan) + 1.0f) * 0.5f;
    int Ipan = ftoi(tmp * 127.0f);
    return SD_LIMIT(Ipan, 0, 127);
}

/* How loud a sound at a place is, 0..1. It gets quieter evenly with the distance, down to silence at muteMeter.
   SE_DISTANCE_CAMERA: by the distance from the sound to the player and by that from the player to the camera, the first 3 m of each for free
                       (so silence is 3 m farther off).
   SE_DISTANCE_NONE:   always 1.
   SE_DISTANCE_GROUND: by the distance from the sound to the player on the ground. */
// XBOX 0x001685f0 PC 0x0056c640
static float SeCallPosDistance(float *pos, float muteMeter, int mode)
{
    sgVec4 pos_tmp, chara_pos, cam_pos, tmp;
    float dist_cam, dist_pos, len;
    float downPerMeter = 1.0f / muteMeter;

    sgVector3Copy(pos_tmp, pos);
    pos_tmp[3] = 1.0f;
    PlayerGetPos(chara_pos, 0);
    sgVectorCopy(cam_pos, CameraGetPos());

    switch (mode) {
    case SE_DISTANCE_CAMERA:
        sgVectorSub(tmp, cam_pos, chara_pos);
        len = (sgVector3Length(tmp) - METER(3.0f)) * downPerMeter;
        dist_cam = 1.0f - sgMathClampF(len, 0.0f, 1.0f);
        sgVectorSub(tmp, pos_tmp, chara_pos);
        len = (sgVector3Length(tmp) - METER(3.0f)) * downPerMeter;
        dist_pos = 1.0f - sgMathClampF(len, 0.0f, 1.0f);
        return dist_pos * dist_cam;
    case SE_DISTANCE_NONE:
        return 1.0f;
    case SE_DISTANCE_GROUND:
        sgVectorSub(tmp, pos_tmp, chara_pos);
        len = sgLength2(tmp[0], tmp[2]) * downPerMeter;
        return 1.0f - sgMathClampF(len, 0.0f, 1.0f);
    default:
        printf("SD:ERROR! in SeCallPosDistance()\n");
        return 1.0f;
    }
}

/* the direction of a sound as seen from the camera, in radians: 0 is before it */
// XBOX 0x001687e0 PC 0x0056c860
static float SeCallPosDirection(float *pos)
{
    sgVec4 pos_tmp;
    sgMat4 wv_mat;
    float z;

    sgVector3Copy(pos_tmp, pos);
    pos_tmp[3] = 1.0f;
    sgMatrixInverse(wv_mat, gamew.current_camera_mtx);
    sgMatrixMulVector(pos_tmp, wv_mat, pos_tmp);
    z = pos_tmp[2];
    return sgMathAtan2F(pos_tmp[0], z);
}

/* everything, and the film of a demo is closed */
// XBOX 0x00168850 PC 0x0056c8d0
void sfSdStopAll(void)
{
    sdSysStopADX(SD_TRACK_BOTH, 1);
    adxDemoFileClose();
    sdAllStopSpu();
}

/* The volume for a film, in tenths of a decibel. It follows the option for the music. */
// XBOX 0x001688f0 PC 0x0056c960
int sdGetMovieVolume(float volume)
{
    int Ivol = ftoi(sfGetBgmMaster() * volume * 127.0f);
    Ivol = SD_LIMIT(Ivol, 0, 127);
    return dbTable[Ivol];
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
