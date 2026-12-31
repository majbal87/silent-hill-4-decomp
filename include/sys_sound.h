/* sh4/sys/sound: everything the game calls to play sound, and the reading of files, which lives in the same folder.

   There are three kinds of sound, and the game calls them by number:
   - effects (sfSe...), from 40000 on: short sounds from memory. sfSeCallEx starts one, sfSePosCallEx one at a place; the menus use sfSeSysCallEx;
   - streams (sfSd..., and Stream... for one that has to begin at the right moment): long pieces that are read from the disc while they play,
     on two tracks: the sound of demos, music, noises, voices, see SD_NO_...;
   - the sequence, 43000 to 43006: the music of a stage in several parts. It starts with the stage.
   sf_sound.c starts and stops them, sound.c does the work of every frame, sd_track.c the areas in which music is heard, adx_file.c the streams and
   the files. Below that lie sd/ (sys_sound_sd.h) and the PC's own sound code (pc_sound.h). The effects are listed in src/pc/sound/sound_tables.h.
   Names of structures and fields are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them. */
#ifndef SYS_SOUND_H
#define SYS_SOUND_H
#include "sh4.h"
#include "sg_math.h"
#include "gamemain.h"
#include "sys_storage.h"

/* ---------------------------------------------------------------- numbers that several files use */

/* The number of a stream says what it is: below SD_NO_BGM the sound of a demo, then music, then noises, and from SD_NO_VOICE on voices */
#define SD_NO_BGM     10000
#define SD_NO_LONG_SE 20000
#define SD_NO_VOICE   30000
#define SD_NO_SE      40000                     /* no stream any more: from here on effects and the sequences */
#define SD_STREET     20078                     /* the noise of the street before the windows of room 302 */

/* a kind of fade, fadeType: a place in track_fade_time (sound.c) */
#define SD_FADE_1_5_SEC  1
#define SD_FADE_0_5_SEC  2
#define SD_FADE_3_SEC    3
#define SD_FADE_AT_ONCE  4
#define SD_FADE_0_5_SEC2 5                      /* as long as 2 */
#define SD_FADE_0_1_SEC  6
#define SD_FADE_0_3_SEC  7
#define SD_FADE_0_3_SEC2 8

/* volType, seqAdxMan.track[].vol_stat and .seq_vol_stat: what decides the volume */
#define SD_VOL_AREA      0                      /* the areas he stands in (sd_track.c); it begins silent */
#define SD_VOL_FIXED     1                      /* the volume it was started with */
#define SD_VOL_DISTANCE  2                      /* how far he is from genPos */
#define SD_VOL_DISTANCE2 3                      /* the same */

/* stopType, seqAdxMan.track[].stop_type: what happens when the scene changes. From 2 on: it goes on into the next scene and fades out there, with
   the kind of fade stopType - 1. Whatever it says, SD_VOL_DISTANCE ends before the change, and if both tracks play, one of them does too
   (sdInitBeforeSceneChange) */
#define SD_STOP_NEVER      0
#define SD_STOP_WITH_SCENE 1

/* `track`, where it is not just 0 or 1 */
#define SD_TRACK_SE   (-2)                      /* only of an area: an effect */
#define SD_TRACK_SEQ  (-1)                      /* the sequence */
#define SD_TRACK_BOTH 2
#define SD_TRACK_AUTO 3                         /* sdTrackAutoSelect chooses */

/* seqAdxMan.track[].stat: what a stream does. seqAdxMan.seq_stat: the same for the sequence, which is never paused */
#define SD_STAT_STOP     0
#define SD_STAT_START    1                      /* ordered, but not heard yet; the sequence: its data are being loaded */
#define SD_STAT_PLAY     2
#define SD_STAT_PAUSE    3                      /* also: got ready by StreamReady, and waiting for StreamPlay */
#define SD_STAT_FADE_OUT 4                      /* then it stops, and the next piece begins if one is waiting */

/* trackMan[].status: which way the volume goes */
#define SD_TRACK_STAT_SILENT   0
#define SD_TRACK_STAT_FADE_IN  1
#define SD_TRACK_STAT_FULL     2
#define SD_TRACK_STAT_FADE_OUT 3

/* the packed files that hold the streams: part_id of adxPlay */
#define SD_PART_STAGE 1                         /* the stage's own, demo\??.sh4 */
#define SD_PART_BGM   2                         /* bgm.sh4: music and voices */
#define SD_PART_SE    3                         /* se.sh4 */
#define SD_PART_OTR   5                         /* only from sd_merge.c, which is never reached: otr.sh4, the streams that are in no stage's own file */

/* pan of adxSetPan, if it is not -15, left, to 15, right. The PC then leaves the balance as it is (SoundStreams::setPan) */
#define SD_PAN_AS_RECORDED (-128)

/* what adxGetStat says of a stream: the names and numbers of CRI's library ADX. pc_sound.h has STREAM_PLAYS to STREAM_OVER for 3 to 5 */
#define ADXT_STAT_STOP     0
#define ADXT_STAT_DECINFO  1                    /* this and the next: getting ready */
#define ADXT_STAT_PREP     2
#define ADXT_STAT_PLAYING  3
#define ADXT_STAT_DECEND   4                    /* the last of it plays */
#define ADXT_STAT_PLAYEND  5
#define ADXT_STAT_ERROR    6
/* what sdSysGetAdxState makes of them */
#define ADX_STATE_STOPPED  0
#define ADX_STATE_READYING 1                    /* nobody asks for this one and the last */
#define ADX_STATE_PLAYING  2
#define ADX_STATE_RUNS_OUT 3

/* mode of sfSePosCallEx and sfSePosChangeEx: which distance makes the effect quieter. Without effect with 3D sound */
#define SE_DISTANCE_CAMERA 0                    /* that to the player and that from him to the camera. Silent at radius + 3 m */
#define SE_DISTANCE_NONE   1                    /* always as loud */
#define SE_DISTANCE_GROUND 2                    /* that to the player on the ground; the same number as SD_VOL_DISTANCE */

/* mode of sfSdPause */
#define SD_PAUSE_END       (-1)
#define SD_PAUSE_SILENT    0                    /* the pause menu */
#define SD_PAUSE_QUIET     1                    /* nobody asks for this one */
#define SD_PAUSE_NO_VOICES 2                    /* items, map, events, demos: quieter; voices and the sound of demos are held */
#define SD_PAUSE_MOVIE     3

/* the areas of a stage, SD_TRACK_DATA. kind: */
#define SD_AREA_VOLUMES     0                   /* the parts of the music that are heard here */
#define SD_AREA_PAGE        1                   /* sets the page; no list of the PC version has one */
#define SD_AREA_PLAYS       2                   /* a stream (or an effect) begins here */
#define SD_AREA_STOPS       3                   /* ... or ends */
#define SD_AREA_LIST_END    0x8000              /* flags */
#define SD_AREA_PAGE_ALWAYS 1                   /* spFlags: of SD_AREA_PAGE: the page may also go down */
#define SD_AREA_TRIED       4                   /* spFlags: whether it is heard is left to chance (percent), and that has been decided */
#define SD_AREA_TRY_AGAIN   8                   /* spFlags: it is decided again in every scene. In the game's lists no area with a percent has it */

#define SE_RANGE METER(20.0f)                   /* the radius of sounds with a place (sfSePosCallEx); not used with 3D sound */

/* Effects that several files name. The tables of the PC's sound code have them in decimal, many files of the game in hexadecimal. The other effects
   have their name in the file that plays them. One whose thousands are odd (41000, 51203) goes on until it is stopped (sd_trg.c) */
#define SE_SAVE_BEGIN         40009
#define SE_PISTOL             40040
#define SE_REVOLVER           40045
#define SE_REVOLVER_READY     40048             /* Henry raises it; Walter too, with his guns */
#define SE_CHAINSAW_STOP      40050             /* its motor runs down */
#define SE_MEMO_OPEN          40073
#define SE_MAP_OPEN           40074
#define SE_WOOD_DOOR_OPEN     40079             /* these doors: door_se.c */
#define SE_WOOD_DOOR_CLOSE    40080
#define SE_WOOD_DOOR_BROKEN   40081
#define SE_WOOD_DOOR_UNLOCK   40082
#define SE_WOOD_DOOR_LOCKED   40083
#define SE_STEEL_DOOR_OPEN    40084
#define SE_STEEL_DOOR_CLOSE   40085
#define SE_STEEL_DOOR_BROKEN  40086
#define SE_STEEL_DOOR_UNLOCK  40087
#define SE_STEEL_DOOR_LOCKED  40088
#define SE_PAGE_TURN          40089             /* a page of the options turns; the chest: the ring of items turns */
#define SE_TO_MAP_OR_MEMO     40094             /* from the map to the memos and back; never heard on the PC */
#define SE_MAP_FLOOR          40095             /* the map shows another floor */
#define SE_LATTICE_DOOR_OPEN  40100
#define SE_LATTICE_DOOR_CLOSE 40101
#define SE_CRAWL              40124             /* Henry crawls through the tunnel */
#define SE_EILEEN_GUN         40129
#define SE_CANDLE_SET         40137
#define SE_SPRAY              41000
#define SE_CHAINSAW_IDLE      41001
#define SE_CHAINSAW_ATTACK    41049
#define SE_LADDER             42103
#define SE_FRIDGE_3LDK_OPEN   50000             /* the refrigerator in room 302 */
#define SE_FRIDGE_3LDK_CLOSE  50001
#define SE_ELEVATOR_DOOR_OPEN  50201
#define SE_ELEVATOR_DOOR_CLOSE 50202
#define SE_ELEVATOR_CALLED    50204
#define SE_ELEVATOR_STOP      50205
#define SE_ELEVATOR_MOVE      51203
#define SE_TURNSTILE_COIN     50301             /* the coin falls in */
#define SE_TURNSTILE          50304
#define SE_TRAIN_DOOR_CLOSE   50302
#define SE_TRAIN_DOOR_OPEN    50303
#define SE_TRAIN_DOOR         50308             /* the answer yes to a question about the train's door */
#define SE_BIG_DOOR_OPEN      50600
#define SE_BIG_DOOR_CLOSE     50601
#define SE_HYENA_STRUGGLE     61006             /* the enemies: these go on until they are stopped */
#define SE_WHEEL_ROLL         61700
#define SE_GHOST_DAMAGE       60251             /* the ordinary ghosts: MULTI, and FLAMES without fire */
#define SE_GHOST_VOICE        60253
#define SE_GHOST_DAMAGE_S     60256             /* for damage that has no sound of its own, like the spray's */
#define SE_GHOST_WALL         61252             /* it goes through a wall. These three are stopped by the code */
#define SE_GHOST_SEIZE        61254
#define SE_GHOST_PINNED       61255
#define SE_ITEMBOX_OPEN       50708             /* the chest in Henry's flat */
#define SE_ITEMBOX_CLOSE      50709
#define SE_TV                 51010
#define SE_ESCALATOR          51300
#define SE_TELEPHONE_HOME     51402             /* the telephone that rings in the apartments' world */
#define SE_FALL_WATER         51602
#define SE_SLUICE             51606
#define SE_SHOWER             51710
#define SE_RADIO_NOISE        51711
#define SE_CURSE_3LDK         52901             /* the curse hurts Henry, in room 302 ... */
#define SE_CURSE              61250             /* ... and elsewhere */
#define SE_PHONE_RINGS        63251             /* the past home */

/* ---------------------------------------------------------------- adx_file.c, adx_main.c: streams, read from the disc while they play */

void StreamReady(int adx_no, int track);
void StreamQueueingReady(void);
void StreamPlay(void);
void StreamPause(void);
void StreamStop(int fadeType);
int StreamIsPlayEnd(int afs_id);
int StreamIsPerfectPlayEnd(int afs_id);
int StreamIsQueueing(void);
int StreamReadyOK(void);
int StreamGetTrack(void);
void StreamSetVolume(float volume);

void adxSetOutVol(int adx_track, int vol);
void adxSetPan(int adx_track, int ch, int pan);
void adxPlay(int adx_track, int part_id, int afs_num);
int adxGetStat(int adx_track);
int adxGetTime(int adx_track);
void adxPause(int adx_track, int pause_sw);
void adxStop(int adx_track);
void adxOutputMono(int flag);

typedef struct {                 /* 0x50 bytes: one of the two tracks */
    int stat;                    /* 00 SD_STAT_... */
    int before_stat;             /* 04 what stat was before a pause (sfSdPause) */
    int adx_no;                  /* 08 the stream that plays; -1: none */
    int adx_next_no;             /* 0c the one that begins when this one has faded out; -1: none. The fields with "next" belong to it */
    int vol_stat;                /* 10 SD_VOL_... */
    int vol_next_stat;           /* 14 */
    int fade_out_type;           /* 18 SD_FADE_... */
    int stop_type;               /* 1c SD_STOP_... */
    int stop_next_type;          /* 20 */
    float next_volume;           /* 24 */
    sgVec4 genPos;               /* 30 for SD_VOL_DISTANCE: where it is loudest ... */
    float radius;                /* 40 ... and how far away it is silent */
} SD_ADX_TRACK;
typedef struct {
    SD_ADX_TRACK track[2];       /* 00 */
    int seq_stat;                /* a0 the sequence, as above */
    int seq_no;
    int seq_next_no;
    int seq_vol_stat;            /* ac */
    int seq_vol_next_stat;
    int seq_now_trg;             /* b4 the sequence whose data are loaded; -1: none */
    int seq_fade_out_type;       /* b8 */
    int seq_fLoadOnly;           /* bc 1 would load it without starting it; always 0 */
    float seq_next_volume;       /* c0 */
} SD_SEQ_ADX_MANAGER;
/* the stream of StreamReady. fActive 1: there is one; fPause 1: it waits for StreamPlay, or is paused; fQueueing: never 1 */
typedef struct { int fActive; int fPause; int track; int fQueueing; } SD_STREAM_MANAGER;
/* status: SD_TRACK_STAT_... */
typedef struct { int status; int fade_in_type; int fade_out_type; float volume; } SD_TRACK_MANAGER;

typedef struct {                 /* 0x30 bytes: an effect that belongs to an area (sdPlayAreaSpuSe). No list of the PC version has one */
    int se_no;                   /* 00 */
    int vol_stat;                /* 04 SD_VOL_... */
    int slot;                    /* 08 */
    float volume;                /* 0c */
    float radius;                /* 10 */
    sgVec4 genPos;               /* 20 */
} SD_SPU_SE_MANAGER;

typedef struct {
    int fPlaySystemActive;       /* 00 set, never read; so with all fields that say "not read" */
    int seqTrgLoadStep;          /* 04 1: the sequence is being loaded */
    int nowStage;                /* 08 this and the next: always 0 */
    int newStage;                /* 0c */
    int nowStageForSE;           /* 10 not read, down to fAfterSdbLoadEnd */
    int nowStageForEnemySE;      /* 14 */
    int nowStageForReverb;       /* 18 */
    int fAfterSdbLoadInit;       /* 1c */
    int fAfterSdbLoadEnd;        /* 20 */
    int fNowSeLoading;           /* 24 this and the next: always 0. sdSysSeqTrgLoadStart asks for them */
    int fNowEnemySeLoading;      /* 28 */
    int fNowReverbSetting;       /* 2c */
    int fNowPreProcessMcMv;      /* 30 not read */
    int page;                    /* 34 which page of the areas counts, but see sdGetBgmPage. Always 0 in the game */
    int monoType;                /* 38 the option for the sound: 0 mono, 1 stereo, 2 3D */
    u8 *sdb_buf;                 /* 3c the stage's list of areas */
    void *sd_load_buf;           /* 40 not used */
    int tool_update;             /* 44 the step at which the list of areas is being read; 0: done */
    int pauseStatus;             /* 48 SD_PAUSE_... */
    int menuVolumeStatus;        /* 4c MENU_VOL_... (sound.c) */
    int movieStart;              /* 50 1: a film is on, no stream may begin (sdSysPlayADXWithTrackMan) */
} SOUND_SYSTEM_DATA;

/* ---------------------------------------------------------------- sd_track.c: the areas of a scene that start, stop or fade music when the player
   stands in them */

/* x0 is the smaller x, but z0 the larger z; y points down, so min_y, the lower end, is the larger y */
typedef struct { float x0, z0, x1, z1, min_y, max_y; } SD_TRACK_AREA;
typedef struct {
    int track;                   /* 00 0, 1 or SD_TRACK_... */
    int no;                      /* 04 the stream; of SD_AREA_PAGE the page */
    int percent;                 /* 08 the chance that it is heard; 0: always */
    int spFlags;                 /* 0c SD_AREA_PAGE_ALWAYS, _TRIED, _TRY_AGAIN */
    int fadeType;                /* 10 SD_FADE_... */
    int volumeType;              /* 14 SD_VOL_... */
    float volume;                /* 18 */
    int stopType;                /* 1c SD_STOP_... */
    int playPage;                /* 20 the page on which it is heard; -1: any */
    int dummy[7];
} SD_SPECIAL_AREA;
typedef struct {                 /* 0x60 bytes */
    SD_TRACK_AREA area;          /* 00 */
    int block_id;                /* 18 the scene */
    short kind;                  /* 1c SD_AREA_VOLUMES to _STOPS */
    short flags;                 /* 1e SD_AREA_LIST_END in the entry behind the last */
    union { u64 stat[8]; SD_SPECIAL_AREA sa; } u;           /* 20 stat: of SD_AREA_VOLUMES, for each of the 8 parts, five bits for each page */
} SD_TRACK_DATA;
/* for each of the 8 parts how it comes and how it goes, SD_FADE_...; 0: not heard here */
typedef struct { char inVol[8]; char outVol[8]; } NEAR_TRACK_DATA;
typedef struct {
    SD_TRACK_DATA *td_ary;       /* 00 */
    sgVec4 chara_pos;            /* 10 the player */
    float half_w;                /* 20 he counts as so wide to every side */
    int page;                    /* 24 */
    int near_area_num;           /* 28 */
    NEAR_TRACK_DATA near_track_ary[32];                     /* 2c of the areas he is in */
} SD_TRACK_WORK;

/* not used: sfSoundSystemHotInit fills it in, nothing reads it */
typedef struct { int stat; int fadeType; float volume; float pan; short pitch; float targetVolume; } SD_RADIO_MANAGER;

void sdAutoPlayByProgram(void);
extern SD_SPU_SE_MANAGER spuSeMan[4];
extern SOUND_SYSTEM_DATA ssd;
extern SD_TRACK_WORK trWork;
extern SD_SEQ_ADX_MANAGER seqAdxMan;
extern SD_STREAM_MANAGER streamMan;
extern SD_TRACK_MANAGER trackMan[8];         /* 0..5 the sequence's parts, 6 and 7 the two streams */
extern SD_RADIO_MANAGER radioMan[4];
extern int dbTable[128];         /* 0..127 to tenths of a decibel */

#define SD_LIMIT(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

static __inline float sdLimitF(float v, float lo, float hi) { if (v < lo) v = lo; else if (v > hi) v = hi; return v; }

/* the sounds of the menus. A menu's other sounds stand in its own file */
enum { SE_SELECT = 40000, SE_CANCEL = 40002, SE_REFUSED = 40004, SE_PAUSE = 40008, SE_DECISION = 42001 };

/* ---------------------------------------------------------------- sf_sound.c: what the game calls. volume: 0 to 1 */

int sfSeCallEx(int se_no, float volume, float pan, int pitch, int overwrite);           /* returns the slot, for sfSeChangeEx and sfSeStop */
int sfSeSysCallEx(int se_no);                /* of a menu: as loud as ever while one is open */
int sfSeChangeEx(int se_no, float volume, float pan, int pitch, int slot);                  /* pitch: not in the PS2 prototype, unused */
void sfSeStop(int se_no, int slot);          /* slot 0: all effects of this number */
void sdSysSetReverb(void);
int sdSysGetAdxState(int track_no);
void sdSysPlaySeq(int seq_no, int volType, float volume);
void sdSysPlaySeqWithTrgLoad(int seq_no, int fadeType, int volType, float volume);
void sdSysSeqTrgLoadStart(void);
void sdSysSeqTrgCheckLoadEnd(void);
void sdSysStopSeq(int fNextClear);
void sdSysPlayADX(int adx_no, int track, int volType, int stopType, float volume);
void sdSysStopADX(int track, int fNextClear);
void sdSequenceTrackVolume(int track_no, float volume);
void sdADXTrackVolume(int adx_track_no, float volume);
void sdInitTrackReserve(void);
void sdInitReverb(void);
int sdChangeReverb(int stage_no, int scene_no);
int sdChangeStage2TrgNo(int stage_no);
void sfSdCallEx(int no, int track, float volume, float pan, int volType, int stopType);   /* pan: not in the PS2 prototype, unused */
void sfSdStop(int no, int fadeType);
void sfSdStopAllForce(void);
void sfSdSetPan(int no, float pan);
void sfSdSetVolume(int no, float vol);
void sfSdSetAngle(int no, float angle);
int sfSdGetPlayTime(float *time, int no);
int sdGetTrackNo(int bgm_no);
void sdAllStopSpu(void);
void sdOutputMono(int flag);
void sfSetBgmMaster(float volume);
float sfGetBgmMaster(void);
void sfSetSeMaster(float volume);
float sfGetSeMaster(void);
void sdSetStreamMaster(float volume);
void sdSetMenuMaster(float volume);
void sdSetMenuMasterDirect(float volume);
float sdGetMenuMaster(void);
void sdSetSpuMaster(float volume);
void sfSdStopAll(void);
int sdGetMovieVolume(float volume);

/* ---------------------------------------------------------------- sound.c: every frame, a new stage or scene, a pause */

void soundSystemToolDataUpdate(void);
int soundSystemToolDataUpdateWait(void);
void soundSystemMain(void);
void sfSoundSystemColdInit(void);
void sfSoundSystemHotInit(void);
void sdInitBeforeSceneChange(void);
void sdInitAfterSceneChange(void);
int sfSdInit(void);
void sfSdVSync(void);
void sfSdPause(int mode);
void sfTurnOnDVD(int flag);
int sfIsSoundOn(void);
void sfTurnOnSound(int flag);

/* ---------------------------------------------------------------- sf_sound_data.c: the effects of a stage */

void sfSoundDataLoadSet(int data_no);
int sfSoundDataLoadSetEndCheck(void);
void sfSoundDataStageLoad(void);
void sfSoundDataLoadSceneData(void);         /* empty on the PC */
void sfSoundDataStageSet(void);
void sfSoundDataSetSceneData(void);
int sfSoundDataSetEndCheck(void);

/* ---------------------------------------------------------------- sd/: effects ("triggers") and the sequence, one layer lower. id: the bank,
   CHANNEL_... in pc_sound.h; vol and pan 0 to 127, 63 is the middle */

int sdTrgPlay(int id, int no, int vol, int pan, int bend, int overwrite);
int sdTrgPlayPan(int id, int no, int vol, int pan, int bend, int overwrite);                /* PC only */
int sdTrgPlayPos(int id, int no, int vol, float *pos, int bend, int overwrite);             /* not in the PS2 prototype; for 3D sound */
int sdTrgStop(int id, int no, int ctl_id);
int sdTrgStopVab(int id);
int sdTrgStopAll(void);
int sdTrgSetVol(int id, int no, int ctl_id, int vol, int pan);
int sdTrgSetVolPos(int id, int no, int ctl_id, int vol, float *pos);                         /* not in the PS2 prototype; for 3D sound */
int sdTrgSetVolVab(int id, int vol);
int sdTrgSetMidiVol(int id, int no, int ctl_id, int chan, int vol, int pan);
int sdSetMVol(int vol);
int sdSetOutput(int output);
int sdSetReverb(int core, int type, int depth);

/* ---------------------------------------------------------------- sf_sound.c, sd_track.c, sd_merge.c (never used on the PC) */

float sdGetStreamMaster(void);
int sdTrackAutoSelect(int adx_no);
void sfSeGetAdxInfo(int *pt, int *adx_no, int se_no);
int sdMergeGetAdxNoFromBgmNo(int *pt, int *id, int bgm_no);

/* ---------------------------------------------------------------- adx_file.c: a demo's file, read piece by piece, and all other files */

int adxDemoFileOpen(int id, char *name);
int adxDemoFileRead(int sector, void *buf);
int adxDemoFileSyncCheck(void);
int adxDemoFileAllReadEnd(void);                /* not in the PS2 prototype */
void adxDemoFileClose(void);
void adxFileSystemColdInit(void);
void adxFileSystemHotInit(void);
void adxFileSystemHotQuit(void);
int adxFileReadWithCallback(int id, char *name, void *addr, u32 size, void (*func)(void *, int), int partial, int *start, u32 *total, int *pos);
int adxFileRead(int id, char *name, void *addr, u32 size, void (*func)(void *, int), int partial, int *start, u32 *total, int *pos);
int adxFileReadWaitAll(int mode);
void adxFileReadExecute(void);
void adxFileReadQuitAll(void);

/* ---------------------------------------------------------------- more of sf_sound.c, sd_track.c, adx_main.c, adx_file_partition.c and sound.c */

/* mode: SE_DISTANCE_..., in nearly every call SE_DISTANCE_CAMERA (0). With 3D sound, the usual option, neither mode nor radius counts */
int sfSePosCallEx(int se_no, float volume, float *pos, int pitch, int mode, float radius, int overwrite);
int sfSePosChangeEx(int se_no, float volume, float *pos, int pitch, int mode, float radius, int slot);
void sdSysPlayADXWithTrackMan(int adx_no, int track, int volType, int stopType, float volume);
void sdSysStopADXWithFade(int track, int fadeType, int fNextClear);
void sdSysStopSeqWithFade(int fadeType, int fNextClear);
void sdClearSpuSeMan(void);
void sdManageSeChange(void);
int sdGetBgmPage(void);
void sdGetTrackDataByCharaPos(SD_TRACK_WORK *w_p);
float sdCalcVolumeForAdxSe(float *pos, float muteMeter, int mode);
void adxInit(void);
void adxInitWarm(void);
void adxExecute(void);
void adxSoundInit(void);
void adxSoundInitWarm(void);
void adxDownReloadSector(int flag);
int adxGetNumDataSjtmp(int adx_track, int ch);

void adxFilePartitionChangeStart(void);
void adxFilePartitionGameChangeStart(int stage);
int adxFilePartitionChange(void);
void adxSoundStopStart(void);
int adxSoundStopWait(void);

/* ---------------------------------------------------------------- sd/sd.c, sd_trg.c, sd_load.c: setting up the sound system and its banks */

typedef struct { int read_type; int media_type; int debug; int res; } SD_INIT_ENV;
int sdVSync(void);
int sdInit(char *data_path, SD_INIT_ENV env);
int sdTrgStopLoop(int id);
int sdTrgStopLoopAll(void);
int sdTrgGetVabStatus(int id);
int sdTrgResetData(int id);
int sdTrgSetData(int type, int id, char *addr, u32 size);
void sdTrgInitCtl(int id);
int sdLoadEntry(int id, char *addr);
int sdLoadStart(void);
int sdLoadCheckStatus(void);

/* ---------------------------------------------------------------- sd_heap.c */

char *sdHeapMalloc(u32 size);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
