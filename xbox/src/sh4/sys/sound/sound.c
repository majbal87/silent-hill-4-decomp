/* sh4/sys/sound/sound.c: what the sound system does by itself in every frame, and what happens to the sounds when the stage or the scene changes,
   during a pause and before a film. The calls that start and stop single sounds are in sf_sound.c.

   Three kinds of sound are looked after here:
   - two streams (seqAdxMan.track[0] and [1]): long pieces read from the disc while they play: music, long effects, voices, the sound of demos;
   - the sequence (seqAdxMan.seq_...): a stage's own music, made of up to five parts that are faded in and out one by one;
   - the effects, in banks (CHANNEL_... in pc_sound.h): 0 the system's, 2 the stage's, 3 to 5 the enemies' (only 3 is used here). Bank 1 is the sequence.
   trackMan[] has the volumes: 0 to 5 the parts of the sequence (there is room for six), 6 and 7 the streams.

   Each stage has a list of areas (demo\*.sdb), which say what is heard where Henry stands. ToolDataUpdate reads the list when a stage begins,
   sdGetTrackDataByCharaPos (sd_track.c) looks up the areas he is in, and soundSystemMain, which MainLoop (pc/main.c) calls in every frame, does
   the rest. */
#define PC_FLOATS_LATER                 /* XBOX: the camera tables stand in front of the three numbers of sh4.h here (0x329620, the numbers
                                           0x329634), not behind them as in the PC program */
#include <stdio.h>
#include <string.h>
#include "sys_sound.h"
#include "pc_sound.h"
#include "camera_funcs.h"
PC_FLOATS_HERE
#include "pc_settings.h"
#include "ps2_sys.h"

static int sfSdCheckVoice(int no);
int sfIsDVDUse(void);
static void sdInitAfterSdbFileLoad(void);

/* The numbers of streams, of fades (SD_FADE_...) and of what a stream does (SD_STAT_...) are in sys_sound.h. */

/* ssd.tool_update: the steps of ToolDataUpdate */
#define TOOL_UPDATE_DONE    0
#define TOOL_UPDATE_READ    1
#define TOOL_UPDATE_WAIT    2                   /* until the list has been read */
#define TOOL_UPDATE_MUSIC   3                   /* the stage's own music begins */
/* ssd.menuVolumeStatus: what happens to the menu volume, a factor for nearly all sounds (sdGetMenuMaster). The menus' own
   sounds and those of demos do without it */
#define MENU_VOL_STAYS      0
#define MENU_VOL_UP         1                   /* back to full, in half a second at most */
#define MENU_VOL_DOWN       2                   /* down to a fifth */
#define MENU_VOL_OFF        3                   /* down to nothing in 1.5 seconds */
#define MENU_VOL_SET_OFF    4                   /* it has been set to nothing, and the banks have to be told */
#define MENU_VOL_SET_FULL   5                   /* the same for full */

/* The lists of areas, by stage; 15 to 18 are those of the second visit to stages 2 to 5. 13, 14 and 19 to 23 are never asked for. The numbers are the
   same lists as files of data\, which are never read (DataPathType is always 1). On the Xbox the numbers behind four of the names (null, ls, gt
   and test) are one higher than the PC's. */
static const struct { int id; char name[32]; } ss_sdb_info[24] = {
    { FILE_NULL_SDB, "null_sdb" }, { FILE_RL_SDB, "rl.sdb" }, { FILE_SB_SDB, "sb.sdb" }, { FILE_FR_SDB, "fr.sdb" },
    { FILE_MZ_SDB, "mz.sdb" }, { FILE_BD_SDB, "bd.sdb" }, { FILE_IE_SDB, "ie.sdb" }, { FILE_HS_SDB, "hs.sdb" },
    { FILE_CM_SDB, "cm.sdb" }, { FILE_LS_SDB, "ls.sdb" }, { FILE_GT_SDB, "gt.sdb" }, { FILE_ST_SDB, "st.sdb" },
    { FILE_TEST_SDB, "test.sdb" }, { FILE_NULL_SDB, "null.sdb" }, { FILE_NULL_SDB, "null.sdb" }, { FILE_SB_LH_SDB, "sb_lh.sdb" },
    { FILE_FR_LH_SDB, "fr_lh.sdb" }, { FILE_MZ_LH_SDB, "mz_lh.sdb" }, { FILE_BD_LH_SDB, "bd_lh.sdb" }, { FILE_NULL_SDB, "null.sdb" },
    { FILE_NULL_SDB, "null.sdb" }, { FILE_CM_SDB, "cm.sdb" }, { FILE_NULL_SDB, "null.sdb" }, { FILE_TEST_SDB, "null.sdb" },
};

/* what is heard on the radio in room 302: it stops in a pause as voices do, though the numbers are those of music. Nothing starts 10052 and 10054 to
   10056. */
static int voiceTable[13] = { 10047, 10048, 10049, 10050, 10051, 10052, 10053, 10060, 10054, 10061, 10055, 10056, -1 };

/* Seconds, by kind of fade. Those of the areas are 1 to 4; 4 is at once. */
static float track_fade_time[9] = { 0.0f, 1.5f, 0.5f, 3.0f, 0.0f, 0.5f, 0.1f, 0.3f, 0.3f };
/* Where areas overlap, the kind of fade with the highest number here wins: the quickest. */
static int fade_prio[9] = { 0, 2, 3, 1, 4, 0, 0, 0, 0 };

/* ORDER: do not rename or move the variables from here to ssd, nor realPath and root_path further down (docs/evidence.md). */
#undef SOUND_SYSTEM_INFORMATION                 /* a number of Windows' has this name too */
typedef struct { int fDVDUse; int fSoundOn; } SOUND_SYSTEM_INFORMATION;
static SOUND_SYSTEM_INFORMATION ssi;

/* STAND-IN: four bytes that nothing uses. What they were is not known. The function is only there to mention them: without that they get no place. */
static int unused_13cdd40_c;
static void unused_sound(void) { unused_13cdd40_c = 0; }

static u8 sdb_buf[9600];                        /* the list of areas of the present stage */
SOUND_SYSTEM_DATA ssd;

/* Both streams fade out in half a second; adxSoundStopWait says when they have. For a new stage and before a film. */
// XBOX 0x00169b30 PC 0x0056daf0
void adxSoundStopStart(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (seqAdxMan.track[i].stat != SD_STAT_STOP) sdSysStopADXWithFade(i, SD_FADE_0_5_SEC, 1);
    }
}

/* Returns 1 when no stream plays any more. One that is queued counts as stopped, but nothing here ever queues one. */
// XBOX 0x00169b70 PC 0x0056db30
int adxSoundStopWait(void)
{
    if (seqAdxMan.track[0].stat == SD_STAT_STOP
        && (seqAdxMan.track[1].stat == SD_STAT_STOP || (StreamIsQueueing() && StreamGetTrack() == 1))) return 1;
    if (seqAdxMan.track[1].stat == SD_STAT_STOP && StreamIsQueueing() && StreamGetTrack() == 0) return 1;
    return 0;
}

/* the stage's place in ss_sdb_info */
static __inline int soundSystemToolGetStageID(int game_stage_id)
{
    if (game_stage_id >= GAME_STAGE_SUBWAY && game_stage_id <= GAME_STAGE_BUILDING && StageInfoIsLatterHalf()) game_stage_id += 13;
    return game_stage_id;
}

/* Reads the stage's list of areas, one step a frame, after soundSystemToolDataUpdate has asked for it. */
// XBOX 0x0016a1d0 PC 0x0056e1b0
static void ToolDataUpdate(void)
{
    static char realPath[128];
    int stage_no = soundSystemToolGetStageID(gamew.stage);

    switch (ssd.tool_update) {
    case TOOL_UPDATE_READ:
        strcpy(realPath, sfFilePathDemo());
        strcat(realPath, ss_sdb_info[stage_no].name);
        if (DataPathType()) sfDebugRead(realPath, ssd.sdb_buf, sizeof(sdb_buf));
        else sfFileLoad(ss_sdb_info[stage_no].id);
        ssd.tool_update++;
        break;
    case TOOL_UPDATE_WAIT:
        if (!sfFileWait(1)) break;
        if (!DataPathType()) memcpy(ssd.sdb_buf, sfFileArcGetAddress(ss_sdb_info[stage_no].id), sizeof(sdb_buf));
        ssd.nowStage = ssd.newStage;            /* both are always 0, and nothing else reads them */
        StreamQueueingReady();
        ssd.fAfterSdbLoadInit = 1;
        ssd.tool_update++;
        break;
    case TOOL_UPDATE_MUSIC:
        sdInitAfterSdbFileLoad();
        ssd.fAfterSdbLoadInit = 0;
        ssd.fAfterSdbLoadEnd = 1;
        ssd.tool_update = TOOL_UPDATE_DONE;
        break;
    }
}

/* A new stage: its list of areas is to be read. GameStageStart waits until the second function returns 1. */
// XBOX 0x00169bc0 PC 0x0056db80
void soundSystemToolDataUpdate(void) { ssd.tool_update = TOOL_UPDATE_READ; }
// XBOX 0x00169bd0 PC 0x0056db90
int soundSystemToolDataUpdateWait(void) { return ssd.tool_update == TOOL_UPDATE_DONE; }

/* Checks what the streams really do: one that was started plays now, or one has come to its end. */
// XBOX 0x00169be0 PC 0x0056dba0
static void StreamStatusCheck(void)
{
    int i, stat;

    for (i = 0; i < 2; i++) {
        stat = sdSysGetAdxState(i);
        if (seqAdxMan.track[i].stat == SD_STAT_START && stat == ADX_STATE_PLAYING) {
            if (StreamGetTrack() == i) {        /* StreamReady's: it is held until StreamPlay */
                streamMan.fPause = 1;
                seqAdxMan.track[i].stat = SD_STAT_PAUSE;
            } else {
                seqAdxMan.track[i].stat = SD_STAT_PLAY;
            }
        } else if (seqAdxMan.track[i].stat == SD_STAT_PLAY && stat == ADX_STATE_STOPPED) {
            if (StreamGetTrack() == i) {
                streamMan.fActive = 0;
                streamMan.fPause = 0;
                streamMan.fQueueing = 0;
            }
            seqAdxMan.track[i].stat = SD_STAT_STOP;
            seqAdxMan.track[i].adx_no = -1;
            trackMan[6 + i].volume = 0.0f;
        }
    }
}

/* Moves the menu volume as menuVolumeStatus says, and tells the banks, so that effects that sound already follow: loops up and down, others only down
   (setChannelVolume, pc/sound/sound_engine.cpp). The sequence and the streams get it from sdSequeceExec and adxVolumeControl. */
// XBOX 0x0016a330 PC 0x0056e310
static void sdMenuExec(void)
{
    int volume;
    float master;

    switch (ssd.menuVolumeStatus) {
    case MENU_VOL_OFF:
        master = sdGetMenuMaster();
        master -= sfSysEnvSPF() / track_fade_time[SD_FADE_1_5_SEC];
        if (master < 0.0f) ssd.menuVolumeStatus = MENU_VOL_STAYS;
        sdSetMenuMasterDirect(master);
        break;
    case MENU_VOL_DOWN:
        master = sdGetMenuMaster();
        master -= sfSysEnvSPF() / track_fade_time[SD_FADE_0_5_SEC];
        if (master < 0.2f) ssd.menuVolumeStatus = MENU_VOL_STAYS;
        sdSetMenuMaster(master);                /* never less than a fifth */
        break;
    case MENU_VOL_UP:
        master = sfSysEnvSPF() / track_fade_time[SD_FADE_0_5_SEC];
        master = sdGetMenuMaster() + master;
        if (master > 1.0f) ssd.menuVolumeStatus = MENU_VOL_STAYS;
        sdSetMenuMaster(master);
        break;
    }

    if (ssd.menuVolumeStatus != MENU_VOL_STAYS) {
        master = sdGetMenuMaster();
        volume = (int)(sfGetSeMaster() * master * 127.0f);
        if (sfIsSoundOn()) {
            sdTrgSetVolVab(CHANNEL_GENERAL, volume);
            sdTrgSetVolVab(CHANNEL_STAGE, volume);
            sdTrgSetVolVab(CHANNEL_ENEMIES, volume);
            sdTrgSetVolVab(CHANNEL_ENEMIES + 1, volume);
            sdTrgSetVolVab(CHANNEL_ENEMIES + 2, volume);
        }
    }

    switch (ssd.menuVolumeStatus) {
    case MENU_VOL_SET_OFF:
        if (sdGetMenuMaster() == 0.0f) ssd.menuVolumeStatus = MENU_VOL_STAYS;
        break;
    case MENU_VOL_SET_FULL:
        if (sdGetMenuMaster() == 1.0f) ssd.menuVolumeStatus = MENU_VOL_STAYS;
        break;
    }
}

/* The volumes of the sequence's parts. When it fades out, all of them go down; then it stops, and the next one is loaded if there is one. */
// XBOX 0x00169c80 PC 0x0056dc30
static void sdSequeceExec(void)
{
    int i;

    if (seqAdxMan.seq_stat == SD_STAT_FADE_OUT) {
        for (i = 0; i < 6; i++) {
            trackMan[i].volume -= sfSysEnvSPF() / track_fade_time[seqAdxMan.seq_fade_out_type];
            if (trackMan[i].volume < 0.0f) trackMan[i].volume = 0.0f;
            sdSequenceTrackVolume(i, trackMan[i].volume);
        }
        for (i = 0; i < 6; i++) {
            if (trackMan[i].volume > 0.0f) break;
        }
        if (i == 6) {                           /* all are silent */
            sdSysStopSeq(0);
            if (seqAdxMan.seq_next_no != -1) sdSysSeqTrgLoadStart();
        }
    } else if (seqAdxMan.seq_stat == SD_STAT_PLAY) {
        for (i = 0; i < 6; i++) {
            if (seqAdxMan.seq_vol_stat == SD_VOL_AREA) {
                if (trackMan[i].status == SD_TRACK_STAT_FADE_IN) {
                    if (trackMan[i].fade_in_type == SD_FADE_AT_ONCE) trackMan[i].volume = 1.0f;
                    else trackMan[i].volume += sfSysEnvSPF() / track_fade_time[trackMan[i].fade_in_type];
                    if (trackMan[i].volume >= 1.0f) {
                        trackMan[i].status = SD_TRACK_STAT_FULL;
                        trackMan[i].volume = 1.0f;
                    }
                } else if (trackMan[i].status == SD_TRACK_STAT_FADE_OUT) {
                    if (trackMan[i].fade_out_type == SD_FADE_AT_ONCE) trackMan[i].volume = 0.0f;
                    else trackMan[i].volume -= sfSysEnvSPF() / track_fade_time[trackMan[i].fade_out_type];
                    if (trackMan[i].volume <= 0.0f) {
                        trackMan[i].status = SD_TRACK_STAT_SILENT;
                        trackMan[i].volume = 0.0f;
                    }
                }
            }
            sdSequenceTrackVolume(i, trackMan[i].volume);
        }
    }
}

/* The volumes of the two streams. One that has faded out is stopped, and the piece that waits for its place begins. */
// XBOX 0x00169e10 PC 0x0056ddc0
static void adxVolumeControl(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (seqAdxMan.track[i].stat == SD_STAT_FADE_OUT) {
            trackMan[6 + i].volume -= sfSysEnvSPF() / track_fade_time[seqAdxMan.track[i].fade_out_type];
            if (trackMan[6 + i].volume < 0.0f) trackMan[6 + i].volume = 0.0f;
            sdADXTrackVolume(i, trackMan[6 + i].volume);
            if (trackMan[6 + i].volume <= 0.0f) {
                sdSysStopADX(i, 0);
                if (StreamGetTrack() == i) {
                    streamMan.fActive = 0;
                    streamMan.fPause = 0;
                    streamMan.fQueueing = 0;
                }
                if (seqAdxMan.track[i].adx_next_no != -1) {
                    sdSysPlayADXWithTrackMan(seqAdxMan.track[i].adx_next_no, i, seqAdxMan.track[i].vol_next_stat, seqAdxMan.track[i].stop_next_type,
                                             seqAdxMan.track[i].next_volume);
                }
            }
        } else if (seqAdxMan.track[i].stat == SD_STAT_PLAY) {
            switch (seqAdxMan.track[i].vol_stat) {
            case SD_VOL_AREA:
                if (trackMan[6 + i].status == SD_TRACK_STAT_FADE_IN) {
                    if (trackMan[6 + i].fade_in_type == SD_FADE_AT_ONCE) trackMan[6 + i].volume = 1.0f;
                    else trackMan[6 + i].volume += sfSysEnvSPF() / track_fade_time[trackMan[6 + i].fade_in_type];
                    if (trackMan[6 + i].volume >= 1.0f) {
                        trackMan[6 + i].status = SD_TRACK_STAT_FULL;
                        trackMan[6 + i].volume = 1.0f;
                    }
                } else if (trackMan[6 + i].status == SD_TRACK_STAT_FADE_OUT) {
                    if (trackMan[6 + i].fade_out_type == SD_FADE_AT_ONCE) trackMan[6 + i].volume = 0.0f;
                    else trackMan[6 + i].volume -= sfSysEnvSPF() / track_fade_time[trackMan[6 + i].fade_out_type];
                    if (trackMan[6 + i].volume <= 0.0f) {
                        trackMan[6 + i].status = SD_TRACK_STAT_SILENT;
                        trackMan[6 + i].volume = 0.0f;
                    }
                }
                break;
            case SD_VOL_DISTANCE:
                sfPrintfEXT((char *)0, &seqAdxMan.track[i].genPos[0]);
            /* fall through */
            case SD_VOL_DISTANCE2:
                trackMan[6 + i].volume = sdCalcVolumeForAdxSe(seqAdxMan.track[i].genPos, seqAdxMan.track[i].radius, SE_DISTANCE_GROUND);
                break;
            }
            sdADXTrackVolume(i, trackMan[6 + i].volume);

            /* For the PS2: if not the same amount of data waits for the left and the right channel, the piece is started again. Never here, where
               adxGetNumDataSjtmp always returns 0. Both tests are the same. */
            if (seqAdxMan.track[i].adx_no >= SD_NO_BGM && seqAdxMan.track[i].adx_no < SD_NO_VOICE) {
                ADXM_Lock();
                if (adxGetNumDataSjtmp(i, 0) != adxGetNumDataSjtmp(i, 1) || adxGetNumDataSjtmp(i, 0) != adxGetNumDataSjtmp(i, 1)) {
                    sdSysPlayADX(seqAdxMan.track[i].adx_no, i, seqAdxMan.track[i].vol_stat, seqAdxMan.track[i].stop_type, trackMan[6 + i].volume);
                    sfPrintfEXT("ADX Start Retry:%d\n", i);
                }
                ADXM_Unlock();
            }
        }
    }
}

/* The sounds' work in every frame, also during a pause. MainLoop calls it. */
// XBOX 0x0016a490 PC 0x0056e470
void soundSystemMain(void)
{
    sgVec4 chara_pos;
    int i, j, in, out, work;

    ToolDataUpdate();

    if (gamew.game_in_action) {
        PlayerGetPos(chara_pos, 0);
        sgVectorCopy(trWork.chara_pos, chara_pos);
        trWork.half_w = METER(0.2f);
        trWork.page = sdGetBgmPage();
        sdGetTrackDataByCharaPos(&trWork);      /* areas that start or stop a piece do it in here; those that fade come back in near_track_ary */

        /* Each area says for each of the eight tracks how it is to fade in and out, or 0: silent here. One area that wants it heard is enough.
           Where there is no such area, the first entry of the list counts. */
        for (i = 0; i < 8; i++) {
            out = 0;
            in = 0;
            for (j = 0; j < trWork.near_area_num; j++) {
                work = trWork.near_track_ary[j].inVol[i];
                if (fade_prio[in] < fade_prio[work]) in = work;
                work = trWork.near_track_ary[j].outVol[i];
                if (fade_prio[out] < fade_prio[work]) out = work;
            }
            if (in == 0) {
                if (trackMan[i].status != SD_TRACK_STAT_SILENT) trackMan[i].status = SD_TRACK_STAT_FADE_OUT;
            } else if (trackMan[i].status == SD_TRACK_STAT_SILENT || trackMan[i].status == SD_TRACK_STAT_FADE_OUT) {
                trackMan[i].status = SD_TRACK_STAT_FADE_IN;
                trackMan[i].fade_in_type = in;
                trackMan[i].fade_out_type = out;
            }
        }
    }

    sdManageSeChange();
    StreamStatusCheck();
    sdMenuExec();
    sdSequeceExec();
    adxVolumeControl();
    sdSysSeqTrgCheckLoadEnd();
}

/* once, when the program starts */
// XBOX 0x0016a030 PC 0x0056e010
void sfSoundSystemColdInit(void)
{
    memset(&ssd, 0, sizeof(ssd));
    ssd.sdb_buf = sdb_buf;
    trWork.td_ary = (SD_TRACK_DATA *)sdb_buf;
    ((SD_TRACK_DATA *)sdb_buf)->flags = (short)SD_AREA_LIST_END;       /* no areas yet */
    printf("SDB_BUF=%x(size=%d)\n", ssd.sdb_buf, sizeof(sdb_buf));
    ssd.monoType = 0;                           /* the PC begins with 2, 3D sound. On the Xbox it stays 0: sdOutputMono, which changed it, is gone */
    seqAdxMan.seq_now_trg = -1;
    sfSetBgmMaster(1.0f);
    sfSetSeMaster(1.0f);
    sdSetMenuMaster(1.0f);
}

/* When the program starts, and again after every soft reset (WarmInit in pc/main.c): nothing plays, and the menu volume is full. Nothing else uses
   radioMan, and about half of the fields of ssd that are set here are never read. */
// XBOX 0x0016a5b0 PC 0x0056e5b0
void sfSoundSystemHotInit(void)
{
    int volume, i;

    sdSysStopADX(SD_TRACK_BOTH, 1);
    ssd.fPlaySystemActive = 1;
    ssd.seqTrgLoadStep = 0;
    ssd.nowStage = 0;
    ssd.newStage = 0;
    ssd.nowStageForSE = 0;
    ssd.nowStageForEnemySE = 0;
    ssd.nowStageForReverb = 0;
    ssd.fAfterSdbLoadInit = 0;
    ssd.fAfterSdbLoadEnd = 0;
    ssd.tool_update = TOOL_UPDATE_DONE;
    ssd.pauseStatus = SD_PAUSE_END;
    ssd.menuVolumeStatus = MENU_VOL_STAYS;
    ssd.movieStart = 0;

    for (i = 0; i < 2; i++) {
        seqAdxMan.track[i].stat = SD_STAT_STOP;
        seqAdxMan.track[i].before_stat = SD_STAT_STOP;
        seqAdxMan.track[i].adx_no = -1;
        seqAdxMan.track[i].adx_next_no = -1;
        seqAdxMan.track[i].vol_stat = SD_VOL_AREA;
        seqAdxMan.track[i].fade_out_type = SD_FADE_1_5_SEC;
        seqAdxMan.track[i].next_volume = 1.0f;
    }
    seqAdxMan.seq_stat = SD_STAT_STOP;
    seqAdxMan.seq_no = -1;
    seqAdxMan.seq_next_no = -1;
    seqAdxMan.seq_vol_stat = SD_VOL_AREA;
    seqAdxMan.seq_fade_out_type = SD_FADE_1_5_SEC;
    seqAdxMan.seq_fLoadOnly = 0;
    sdInitTrackReserve();
    sdClearSpuSeMan();
    for (i = 0; i < 8; i++) {
        trackMan[i].status = SD_TRACK_STAT_SILENT;
        trackMan[i].fade_in_type = 0;
        trackMan[i].fade_out_type = 0;
        trackMan[i].volume = 0.0f;
    }
    for (i = 0; i < 4; i++) {
        radioMan[i].stat = 0;
        radioMan[i].fadeType = SD_FADE_0_3_SEC;
        radioMan[i].volume = 0.0f;
        radioMan[i].pan = 0.0f;
        radioMan[i].pitch = 0;
        radioMan[i].targetVolume = 0.0f;
    }

    ssd.nowStage = 0;
    ssd.newStage = 0;
    ssd.fNowSeLoading = 0;
    ssd.fNowEnemySeLoading = 0;
    ssd.fNowReverbSetting = 0;
    ssd.fNowPreProcessMcMv = 0;
    sdSetMenuMaster(1.0f);
    sdSetSpuMaster(1.0f);

    adxDownReloadSector(0);
    sdAllStopSpu();
    sdInitReverb();
    ssd.nowStageForReverb = 0;
    ssd.fNowReverbSetting = 0;

    sdSetMenuMasterDirect(1.0f);
    volume = (int)(sdGetMenuMaster() * 127.0f);
    if (sfIsSoundOn()) {
        sdTrgSetVolVab(CHANNEL_GENERAL, volume);
        sdTrgSetVolVab(CHANNEL_STAGE, volume);
        sdTrgSetVolVab(CHANNEL_ENEMIES, volume);
        sdTrgSetVolVab(CHANNEL_ENEMIES + 1, volume);
        sdTrgSetVolVab(CHANNEL_ENEMIES + 2, volume);
    }
}

/* The stage's sequence is loaded, if the stage has one. It begins silent, and the areas fade its parts in: with SD_VOL_AREA the volume given here is
   not used. */
// XBOX 0x0016a0a0 PC 0x0056e080
static void sdInitAfterSdbFileLoad(void)
{
    ssd.page = 0;
    sdAutoPlayByProgram();
    if (sdChangeStage2TrgNo(gamew.stage) != -1) {
        sdSysPlaySeqWithTrgLoad(sdChangeStage2TrgNo(gamew.stage), SD_FADE_0_5_SEC, SD_VOL_AREA, 127.0f);
    } else {
        sdSysStopSeqWithFade(SD_FADE_0_5_SEC, 1);
    }
}

/* The scene ends: its streams fade out, and all looping effects stop. */
// XBOX 0x0016a850 PC 0x0056e760
void sdInitBeforeSceneChange(void)
{
    u32 i;
    SD_TRACK_DATA *td;

    /* those that belong to a place in the scene, and those that are to end with it */
    for (i = 0; i < 2; i++) {
        if (seqAdxMan.track[i].stat != SD_STAT_STOP
            && (seqAdxMan.track[i].vol_stat >= SD_VOL_DISTANCE || seqAdxMan.track[i].stop_type == SD_STOP_WITH_SCENE)) {
            sdSysStopADXWithFade(i, SD_FADE_0_1_SEC, 1);
        }
    }

    /* if both still play, music on the first goes on; else what is on the second */
    if (seqAdxMan.track[0].stat == SD_STAT_PLAY && seqAdxMan.track[1].stat == SD_STAT_PLAY) {
        if (seqAdxMan.track[0].adx_no < SD_NO_LONG_SE) sdSysStopADXWithFade(1, SD_FADE_0_1_SEC, 1);
        else sdSysStopADXWithFade(0, SD_FADE_0_1_SEC, 1);
    }

    if (sfIsSoundOn()) {
        sdTrgStopLoop(CHANNEL_GENERAL);
        sdTrgStopLoop(CHANNEL_STAGE);
        sdTrgStopLoop(CHANNEL_ENEMIES);
        sdTrgStopLoop(CHANNEL_ENEMIES + 1);
        sdTrgStopLoop(CHANNEL_ENEMIES + 2);
        sdTrgStopLoopAll();
    }
    sdClearSpuSeMan();

    for (td = trWork.td_ary; !(td->flags & SD_AREA_LIST_END); td++) {
        if (td->kind == SD_AREA_PLAYS && (td->u.sa.spFlags & SD_AREA_TRY_AGAIN)) td->u.sa.spFlags &= ~SD_AREA_TRIED;
    }
}

/* The next scene has been set up: streams that were only to reach into it fade out, and the reverb is set for it. */
// XBOX 0x0016a100 PC 0x0056e0e0
void sdInitAfterSceneChange(void)
{
    u32 i;

    for (i = 0; i < 2; i++) {
        if (seqAdxMan.track[i].stat == SD_STAT_PLAY && seqAdxMan.track[i].stop_type >= 2) {
            sdSysStopADXWithFade(i, seqAdxMan.track[i].stop_type - 1, 1);
            seqAdxMan.track[i].stop_type = SD_STOP_WITH_SCENE;
        }
    }

    ssd.fNowReverbSetting = sdChangeReverb(gamew.stage, gamew.scene);
    if (ssd.fNowReverbSetting == 1) {
        sdSysSetReverb();
        ssd.fNowReverbSetting = 0;
    }
}

/* Tells the PS2's sound program where its data are. Here sdInit does nothing and returns 0, so this always returns 0 too. */
// XBOX 0x0016a930 PC 0x0056e840
int sfSdInit(void)
{
    SD_INIT_ENV env;
    char data[256];

    if (sfIsSoundOn()) {
        strcpy(data, sfFilePathSoundData());
        if (sfIsDVDUse()) {
            env.read_type = 0;
            env.media_type = 2;
            strcat(data, "SD.BIN;1");
        } else {
            env.read_type = 1;
            env.media_type = 2;
            strcat(data, "sd_common.bin");
        }
        env.debug = 0;
        env.res = 0;
        sfPrintfEXT("[%s]\n", data);
        if (sdInit(data, env) == -1) {
            sfPrintfEXT((char *)0);
            return -1;
        }
    }
    return 0;
}

// XBOX 0x0016aa30 PC 0x0056e950
void sfSdVSync(void) { if (sfIsSoundOn()) sdVSync(); }

/* Returns 1 if this is one of the radio's pieces. */
// XBOX 0x0016a170 PC 0x0056e150
static int sfSdCheckVoice(int no)
{
    int ret = 0;
    int i;

    for (i = 0; voiceTable[i] != -1; i++) {
        if (voiceTable[i] == no) {
            ret = 1;
            break;
        }
    }
    return ret;
}

/* What happens to the sounds while the play stands still. mode:
   SD_PAUSE_SILENT      the pause menu: the menu volume is nothing at once; voices and the radio are held
   SD_PAUSE_QUIET       down to a fifth; voices and the radio are held. Nobody asks for this one
   SD_PAUSE_NO_VOICES   items, map, events and demos: the same, and the sound of a demo is held too
   SD_PAUSE_MOVIE       before a film: everything fades out, and sdSysPlayADXWithTrackMan starts nothing until SD_PAUSE_END
   SD_PAUSE_END         the volume comes back, and every stream that is held goes on with what it did before (before_stat)
   Music and long effects are not held, only turned down.
   SD_PAUSE_END also lets a stream go that StreamReady or StreamPause holds. For such a one before_stat was not set and is an old value;
   StreamPlay puts its stat right. */
// XBOX 0x0016aa40 PC 0x0056e960
void sfSdPause(int mode)
{
    int i;

    switch (mode) {
    case SD_PAUSE_END:
        if (ssd.pauseStatus == SD_PAUSE_SILENT) {
            sfIsSoundOn();                      /* the answer is not used, here and below */
            sfSeSysCallEx(SE_PAUSE);            /* the Xbox does not ask GamePauseSeFlag as the PC does, here and below */
            sdSetMenuMasterDirect(1.0f);
            ssd.menuVolumeStatus = MENU_VOL_SET_FULL;
        } else {
            ssd.menuVolumeStatus = MENU_VOL_UP;
            if (ssd.pauseStatus == SD_PAUSE_MOVIE) ssd.movieStart = 0;
        }
        for (i = 0; i < 2; i++) {
            if (seqAdxMan.track[i].stat == SD_STAT_PAUSE) {
                adxPause(i, 0);
                seqAdxMan.track[i].stat = seqAdxMan.track[i].before_stat;
                seqAdxMan.track[i].before_stat = SD_STAT_PAUSE;
            }
        }
        break;
    case SD_PAUSE_SILENT:
        sfIsSoundOn();
        sfSeSysCallEx(SE_PAUSE);
        sdSetMenuMasterDirect(0.0f);
        ssd.menuVolumeStatus = MENU_VOL_SET_OFF;
        for (i = 0; i < 2; i++) {
            if (seqAdxMan.track[i].stat != SD_STAT_PAUSE
                && (seqAdxMan.track[i].adx_no >= SD_NO_VOICE || sfSdCheckVoice(seqAdxMan.track[i].adx_no))) {
                adxPause(i, 1);
                seqAdxMan.track[i].before_stat = seqAdxMan.track[i].stat;
                seqAdxMan.track[i].stat = SD_STAT_PAUSE;
            }
        }
        break;
    case SD_PAUSE_QUIET:
        ssd.menuVolumeStatus = MENU_VOL_DOWN;
        for (i = 0; i < 2; i++) {
            if (seqAdxMan.track[i].stat != SD_STAT_PAUSE
                && (seqAdxMan.track[i].adx_no >= SD_NO_VOICE || sfSdCheckVoice(seqAdxMan.track[i].adx_no))) {
                adxPause(i, 1);
                seqAdxMan.track[i].before_stat = seqAdxMan.track[i].stat;
                seqAdxMan.track[i].stat = SD_STAT_PAUSE;
            }
        }
        break;
    case SD_PAUSE_NO_VOICES:
        ssd.menuVolumeStatus = MENU_VOL_DOWN;
        for (i = 0; i < 2; i++) {
            if (seqAdxMan.track[i].stat != SD_STAT_PAUSE
                && ((seqAdxMan.track[i].adx_no >= 0 && seqAdxMan.track[i].adx_no < SD_NO_BGM) || seqAdxMan.track[i].adx_no >= SD_NO_VOICE
                    || sfSdCheckVoice(seqAdxMan.track[i].adx_no))) {
                adxPause(i, 1);
                seqAdxMan.track[i].before_stat = seqAdxMan.track[i].stat;
                seqAdxMan.track[i].stat = SD_STAT_PAUSE;
            }
        }
        break;
    case SD_PAUSE_MOVIE:
        ssd.movieStart = 1;
        ssd.menuVolumeStatus = MENU_VOL_OFF;
        adxSoundStopStart();
        break;
    }
    ssd.pauseStatus = mode;
}

/* Nobody calls this one. It is written here because root_path has its place in memory. */
char *sdGetRootPath(void)
{
    static char root_path[256];

    strcpy(root_path, sfFilePathData());
    return root_path;
}

/* Do the data come from packed files as on the PS2's disc (DataPathType 0)? Never here. */
int sfIsDVDUse(void) { return ssi.fDVDUse; }
// XBOX 0x0016a1a0 PC 0x0056e180
void sfTurnOnDVD(int flag) { ssi.fDVDUse = flag; }

/* Is there sound at all? Always: ColdInit (pc/main.c) switches it on, and nothing switches it off. */
// XBOX 0x0016a1b0 PC 0x0056e190
int sfIsSoundOn(void) { return ssi.fSoundOn; }
// XBOX 0x0016a1c0 PC 0x0056e1a0
void sfTurnOnSound(int flag) { ssi.fSoundOn = flag; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
