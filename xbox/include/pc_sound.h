/* The sound engine of the Xbox version, 0x16230 to 0x1f010 (C++; its files are in pc/sound). It is the PC version's engine in its plan, on the
   Xbox's DirectSound; there is no prototype for it, and its names are ours.
   The game's side (sh4/sys/sound) calls only the functions of sound.cpp, at the end of this header. A C file sees only those and the numbers here
   at the beginning. Between them, for the engine itself: sound_pack.cpp the effects, sound_stream.cpp what is read from the disc while it plays,
   sound_engine.cpp, which decides what is played and how loud. Its head explains effects, tracks and channels. */
#ifndef PC_SOUND_H
#define PC_SOUND_H

/* ---------------------------------------------------------------- numbers for both sides */
/* channels: groups of effects with a volume of their own, the PS2's sound banks */
#define CHANNEL_GENERAL   0
#define CHANNEL_SEQ       1             /* the music of seq?.xwb */
#define CHANNEL_STAGE     2             /* the stages' noises */
#define CHANNEL_ENEMIES   3
#define CHANNEL_OF_EFFECT 15            /* the game asks for this: the effect's own one */

/* the numbers of the music in seq?.xwb, among those of the effects: each stage's (seqMan in sf_sound.c) */
#define SEQ_WATER     43000
#define SEQ_HOME      43001
#define SEQ_HOSPITAL  43002
#define SEQ_PAST_HOME 43003
#define SEQ_FOREST    43004
#define SEQ_BUILDING  43005
#define SEQ_SUBWAY    43006
#define SEQ_FIRST SEQ_WATER
#define SEQ_LAST  SEQ_SUBWAY
#define IS_SEQ(number) ((number) >= SEQ_FIRST && (number) <= SEQ_LAST)

/* what pcTrgPlay and its like return, if not the ctl_id of the same effect, which plays already */
#define PLAY_FAILED (-1)
#define PLAY_NEW    (-2)

#define PAN_MIDDLE 63                   /* 0 left, 127 right */

#ifdef __cplusplus
/* XBOX: a C++ file that says #define SOUND_FUNCTIONS_ONLY in front of this header gets only the functions of sound.cpp at its end, as a C file does.
   movie.cpp does so: the PC's D3DX vectors, which the engine's classes use, do not go together with xbox_d3d.h. */
#ifndef SOUND_FUNCTIONS_ONLY
#include "xbox_dsound.h"                /* XBOX: Microsoft's sound library as the Xbox has it, with declarations of ours; the PC includes dsound.h */
#include <d3dx8math.h>
#include "sh4.h"
#include "sg_math.h"

#define READ_U16(p) ((u16)((p)[0] | (p)[1] << 8))                       /* from bytes, wherever they lie */
#define READ_U32(p) (((READ_U16((p) + 2) << 8 | (p)[1]) << 8) | (p)[0])
#define TO_METERS 0.005f                                                /* the game's lengths to DirectSound's */

/* Which speakers the sound goes to: the value of SoundPack::output and SoundStreams::output, which SoundEngine::start works out.
   OUTPUT_SURROUND: all six. */
enum { OUTPUT_MONO, OUTPUT_STEREO, OUTPUT_SURROUND };
/* SoundEngine::output is another thing: what XGetAudioFlags says, AUDIO_FLAG_..., the console's sound setting changed by the cable that is
   plugged in (xbox_xapi.h). */

/* ---------------------------------------------------------------- sound_pack.cpp
   The sound effects (sound.xwb) and the stage's music in parts (seq?.xwb): wave banks, read whole into memory.
   XBOX: everything in this part differs from the PC's. There a pack holds WAV files and a voice is a ring of four blocks that is filled while it
   plays; here a voice plays its sound straight from the bank. Places behind the fields are the Xbox program's. */
#define PACK_SOUNDS 355                 /* in sound.xwb */
#define PACK_SEQ_SOUNDS 6               /* room for the sounds of one seq?.xwb */
/* SoundEngine::seq_pack, the number in seq?.xwb: the stage it belongs to. There is no number 3 */
#define SEQ_PACK_NONE     (-1)
#define SEQ_PACK_WATER    0
#define SEQ_PACK_HOME     1             /* the past home too */
#define SEQ_PACK_HOSPITAL 2
#define SEQ_PACK_FOREST   4
#define SEQ_PACK_BUILDING 5
#define SEQ_PACK_SUBWAY   6
#define PACK_PLAIN_VOICES 50            /* voices 0 to 49: sounds without a place (start) */
#define PACK_VOICES 100                 /* voices 50 to 99: sounds at a place (start3D) */
#define PACK_SEQ_VOICES 6               /* voices 100 to 105: the stage's music */
/* what SoundPack::state says of a voice */
enum { VOICE_OVER, VOICE_LOOPS, VOICE_PLAYS, VOICE_PAUSED };

struct PackSound {                      /* 0x14 bytes, as in the bank (the layout public readers of this bank format give) */
    u32 format;                         /* 00  bit 0: packed (Xbox ADPCM); bits 1 to 3 channels; bits 4 to 30 samples a second; bit 31: 16 bits */
    u32 start;                          /* 04  bytes from the start of the sounds */
    u32 size;                           /* 08 */
    u32 loop_start;                     /* 0c  from start */
    u32 loop_size;                      /* 10 */
};

/* DirectSound's description of a format with the one number more that packed sound has behind it. The name is ours. */
#define WAVE_FORMAT_XBOX_ADPCM 0x69
struct PackFormat { WAVEFORMATEX wfx; WORD samples_per_block; };       /* 0x14 bytes */

struct SoundVoice {                     /* 0x28 bytes: one sound that plays, a part of an effect */
    char used;                          /* 00 */
    IDirectSoundBuffer *buffer;         /* 04 */
    D3DXVECTOR3 pos;                    /* 08 */
    LARGE_INTEGER time;                 /* 18  when pos was set */
    char set_bins;                      /* 20  1 from the start of a sound until setVolume has handed DirectSound the list of six speakers */
};

struct SoundDistances {
    float min;                          /* 0  meters: nearer it does not get louder */
    float max;                          /* 4  meters: farther it does not get quieter */
    float rolloff;                      /* 8 */
    float doppler;                      /* c */
};

class SoundPack {
public:
    PackSound sounds[PACK_SOUNDS];              /* 0000 */
    PackSound seq_sounds[PACK_SEQ_SOUNDS];      /* 1bbc */
    u8 *data;                                   /* 1c34  sound.xwb's sounds */
    u8 *seq_data;                               /* 1c38  seq?.xwb's */
    u32 n_used;                                 /* 1c3c  voices in use */
    SoundVoice voices[PACK_VOICES + PACK_SEQ_VOICES];   /* 1c40 */
    u32 n_sounds;                               /* 2cd0 */
    int output;                                 /* 2cd4  which speakers: see SoundEngine::start */
    float seconds_per_tick;                     /* 2cd8 */
    int unknown_2cdc;                           /* 2cdc  not looked at */

    SoundPack();
    ~SoundPack();
    int findFreeVoice();
    int findFreeVoice3D();
    void getFormat(PackSound *sound, PackFormat *format);
    HRESULT makeVoices(u32 n, void *data, u32 bytes, int output);
    HRESULT load(char *name, int output);
    HRESULT init(char *name, int n_sounds, int output, float seconds_per_tick);
    int pause(int voice);
    int resume(int voice);
    int stop(int voice);
    int state(int voice);
    int setVolume(int voice, int volume, int pan, int speakers);
    void setPosition(int voice, D3DXVECTOR3 pos);
    int setVolume3D(int voice, int volume);
    void setVolumePosition(int voice, int volume, D3DXVECTOR3 pos);
    bool loadSeq(int number);
    void freeSeq();
    void release();
    HRESULT start(int sound, int loop, int volume, int pan, int rate, int *voice, int speakers, bool synch);
    HRESULT start3D(int sound, int loop, int volume, D3DXVECTOR3 pos, int rate, int *voice, SoundDistances distances, bool synch);
    HRESULT startSeq(int sound, int loop, int volume, int *voice);
};

/* ---------------------------------------------------------------- sound_stream.cpp
   Music, long noises, voices and the sound of demos, read while they play from the packed files in demo\ (bgm.sh4, se.sh4, the stage's). */
#define STREAMS 4
#define STREAM_BLOCKS 4                 /* decoded sound waits in four blocks, each handed to DirectSound as one packet */
#define STREAM_BLOCK_SIZE 0x20000
#define STREAM_READ_SIZE 0x96000        /* read from the disc at once */
#define STREAM_HEAD_SIZE 12
#define SECTOR_SIZE 0x800
#define FRAME_SIZE 13                   /* packed: its first two samples as they are (4 bytes), a factor (2), the errors of the other 14, 4 bits each (7) */
#define FRAME_SAMPLES 16
enum { STREAM_NEW, STREAM_AGAIN, STREAM_READ };                                 /* SoundStream::step */
enum { STREAM_PLAYS = 3, STREAM_RUNS_OUT, STREAM_OVER };        /* SoundStream::state; as CRI's ADXT_STAT_... of the PS2 version. RUNS_OUT: checkRunsOut sets it when
                                                                   all blocks are empty while the stream plays, which is also so at a piece's end */
enum { PCM_EMPTY, PCM_FULL, PCM_PLAYS };        /* SoundStream::pcm_state. XBOX: the PC has three more that the Xbox program does not set */
enum { SPREAD_ALL, SPREAD_DEMO, SPREAD_MUSIC, SPREAD_VOICE, SPREAD_FRONT, SPREAD_RL55 };        /* SoundStreams::spreadOf */

/* The pieces of all files, counted through: SoundTrack::number, SoundStream::number. n: the number in the file. PIECE_BGM and
   PIECE_SE are bgm.sh4 and se.sh4, the others the stages' files (SoundEngine::stageFileBase). */
#define PIECE_BGM(n)   (n)
#define PIECE_SE(n)    (10000 + (n))
#define PIECE_BD(n)    (20000 + (n))    /* the building */
#define PIECE_CM(n)    (30000 + (n))    /* the past home */
#define PIECE_FR(n)    (40000 + (n))    /* the forest */
#define PIECE_GT(n)    (50000 + (n))    /* the tunnel */
#define PIECE_HS(n)    (60000 + (n))    /* the hospital */
#define PIECE_IE(n)    (70000 + (n))    /* the apartments, "home" */
#define PIECE_LS(n)    (80000 + (n))    /* the last stage */
#define PIECE_MZ(n)    (90000 + (n))    /* the water prison */
#define PIECE_RL(n)    (100000 + (n))   /* Henry's flat */
#define PIECE_SB(n)    (110000 + (n))   /* the subway */
#define PIECE_OTHER(n) (200000 + (n))   /* any other file */
#define PIECE_FOREST_MUSIC PIECE_BGM(33)                                /* these two play together: SoundEngine::exec */
#define PIECE_FOREST_NOISE PIECE_SE(33)
#define PIECE_POLICEMEN    PIECE_SE(100)                                /* SD_EVENT_43 in ev_3ldk0_peeproom.c */

struct SoundStream {                    /* 0x1ac0c8 bytes */
    char used;                          /* 00 */
    char step;                          /* 01 */
    char changed;                       /* 02  volume or pan was set and has not gone to DirectSound yet (applyVolume) */
    int volume;                         /* 04 */
    int pan_left;                       /* 08  -15 left to 15 right, for the whole stream */
    int pan_right;                      /* 0c  only asked whether it is within -15 to 15 */
    char loop;                          /* 10 */
    u32 loop_start;                     /* 14 */
    int state;                          /* 18 */
    int number;                         /* 1c  which piece it is, PIECE_...; -1 none */
    char name[52];                      /* 20  file */
    int file_id;                        /* 54 */
    u8 age;                             /* 58  how many streams were opened since this one was last used, up to 0x80 */
    int channels;                       /* 5c */
    int rate;                           /* 60 */
    int length;                         /* 64  bytes of packed sound */
    u32 start[2];                       /* 68  where decoding goes on in raw[...] */
    char ended;                         /* 70  the whole piece has been read; never 1 for one that loops */
    u32 over[2];                        /* 74  bytes at the end of raw[...] that are not a whole pair of frames */
    char loaded;                        /* 7c  1: the first reading is done; not set back for the later ones */
    int file_start;                     /* 80  the piece's place in the file */
    u32 file_size;                      /* 84 */
    int file_pos;                       /* 88  where the next reading starts */
    u32 head_size;                      /* 8c */
    int half;                           /* 90  which raw[...] is decoded; 2: it is still in SoundStreams::first */
    char pcm_state[STREAM_BLOCKS];      /* 94 */
    u32 filled[2];                      /* 98  bytes in raw[...] */
    char pcm_in;                        /* a0  the block that is decoded to */
    char pcm_out;                       /* a1  the block that goes to DirectSound next */
    int pcm_filled[STREAM_BLOCKS];      /* a4 */
    DWORD packet_status[STREAM_BLOCKS]; /* b4  XBOX: DirectSound writes here what became of the packet made of each block (sendBlocks) */
    u8 pcm[STREAM_BLOCKS * STREAM_BLOCK_SIZE];                                  /* 000c4 */
    u8 raw[2][STREAM_READ_SIZE];        /* 800c4 */
    IDirectSoundStream *buffer;         /* 1ac0c4  XBOX: a stream of DirectSound, where the PC has a buffer */
};

class SoundStreams {
public:
    int output;                                     /* 000000  OUTPUT_... */
    /* XBOX: the PC has its DirectSound object here; the Xbox program has every field after it 4 bytes lower (SoundStreams::find, 0x176d0) */
    u8 first[2 * STREAM_READ_SIZE];                 /* 000004  the first reading of a stream, twice as long; if this is taken,
                                                       a normal one goes into raw[0] */
    char first_busy;                                /* 12c004 */
    SoundStream streams[STREAMS];                   /* 12c008 */

    SoundStreams();
    void setOutput(int output);
    int find(int *n, int number);
    void makeOlder();
    int createBuffer(char n);
    int readHead(int n);
    void decodeFrame(u8 *to, u8 *from);
    int decode(int n, u32 pos);
    void readNext(int n);
    int sendBlocks(int n);
    bool pause(int n);
    void resume(int n);
    void checkBlock(int n);
    void close(int n, char keep_number);
    void setVolume(int n, int volume);
    void setPan(int n, int left, int right);
    int getState(int n);
    int open(int number, char *name, int file_id, u8 age);
    int start(int number, char *name, int file_id, u8 age);
    int spreadOf(int number);   /* XBOX only */
    void applyVolume(int n);
    void checkRunsOut(int n);
    void setFilled(int n, char move);
    int process(int n);
    int play(int n);
};

/* ---------------------------------------------------------------- sound_engine.cpp */
#define EFFECTS 50                      /* XBOX; the PC has 60 */
#define EFFECT_PARTS 6                  /* an effect is made of up to six sounds */
#define TRACKS 4
#define ADX_TRACKS 2                    /* the game knows two tracks, for music, long noises, voices and demos */
#define CHANNELS 6                      /* CHANNEL_...; effects have only 0 to 3 */
enum { FILE_STAGE = 1, FILE_BGM, FILE_SE };                                     /* SoundTrack::part: demo\??.sh4 of the stage, bgm.sh4, se.sh4 */
enum { TRACK_NEW, TRACK_PLAYS, TRACK_PAUSED };                                  /* SoundTrack::state */
enum { PART_WAITS, PART_PLAYS, PART_OVER, PART_FADES_OUT, PART_FADES_IN, PART_STOPPED };        /* SoundEffect::state. PART_STOPPED: a part of the stage's
                                                                                           music at volume 0: it waits again when its voice has ended */
enum { AT_PLACE, AT_PLAYER, BEFORE_CAMERA, BEHIND_CAMERA };                     /* SoundEffect::follows */
#define SPEAKERS_MUSIC 4                /* for `speakers` of SoundPack::setVolume: the stage's music. Effects give their `follows`, all treated alike */
#define FADE_STEPS 60
#define SILENCE (-10000)                /* DSBVOLUME_MIN */

struct SoundTrack {                     /* 0x68 bytes: music, a long noise, a voice or the sound of a demo that plays */
    char state;                         /* 00 */
    char stream;                        /* 01  its number in SoundStreams */
    u8 age;                             /* 02  for SoundStreams::open; always 0 */
    int adx_track;                      /* 04  0 or 1, the game's two */
    int part;                           /* 08  FILE_... */
    int file_id;                        /* 0c  the piece's number in that file */
    int number;                         /* 10  the same made unique over all files: PIECE_... */
    char name[50];                      /* 14  of the file */
    char timed;                         /* 46  would keep it in time with the picture; always 0, so nothing from here on is ever used */
    char runs;                          /* 47 */
    int frames;                         /* 48  since the start or the last check */
    float seconds;                      /* 4c  the same in seconds, without the time since `since` */
    char counting;                      /* 50 */
    LARGE_INTEGER since;                /* 58 */
    int wait;                           /* 60  frames to hold it back, because it is ahead */
};

struct SoundEffect {                    /* 0xf8 bytes: an effect that plays */
    char state[EFFECT_PARTS];           /* 00 */
    int voice[EFFECT_PARTS];            /* 08  numbers in SoundPack::voices */
    int delay[EFFECT_PARTS];            /* 20  frames until the part starts */
    int time;                           /* 38  frames since it came into the list, without pauses */
    int paused;                         /* 3c */
    int loop;                           /* 40 */
    int volume;                         /* 44  0..127 */
    int fade[EFFECT_PARTS];             /* 48  0 full volume, FADE_STEPS silent */
    int channel;                        /* 60  CHANNEL_... */
    int number;                         /* 64 */
    int ctl_id;                         /* 68  the slot that sd_trg.c gave it */
    int sound[EFFECT_PARTS];            /* 6c  numbers in SoundPack::sounds; for music of seq?.xwb: in seq_sounds */
    int n_parts;                        /* 84 */
    int base_volume;                    /* 88  these two from effect_data */
    int pan[EFFECT_PARTS];              /* 8c */
    int rate[EFFECT_PARTS];             /* a4  samples per second; for music of seq?.xwb: the part's volume */
    int real_pan[EFFECT_PARTS];         /* bc  the pan it plays with: pan[...] and the game's together */
    bool is_3d;                         /* d4 */
    D3DXVECTOR3 pos;                    /* d8 */
    SoundDistances distances;           /* e4 */
    int follows;                        /* f4  AT_...: where it is put if the game gives no place. Also handed to SoundPack::setVolume
                                               as `speakers`, where only 4, the stage's music, means anything */
    /* XBOX: the structure ends here (0xf8 bytes, SoundEngine::removeEffect at 0x19db0); the PC has `reverb` and `wanted_volume` behind */
};

class SoundEngine {
public:
    int output;                                     /* 000000  AUDIO_FLAG_... */
    IDirectSound *direct_sound;                     /* 000004 */
    /* XBOX: no listener object (the PC has one here): the Xbox's DirectSound object takes the listener's settings itself */
    SoundStreams streams;                           /* 000008 */
    SoundTrack tracks[TRACKS];                      /* 7dc330  XBOX: the places from here on are the Xbox program's */
    int n_tracks;                                   /* 7dc4d0 */
    char stage_file[52];                            /* 7dc4d4 */
    int stage;                                      /* 7dc508 */
    int reverb_stage;                               /* 7dc50c */
    int track_volume[ADX_TRACKS];                   /* 7dc510 */
    int track_pan[ADX_TRACKS][2];                   /* 7dc518 */
    int track_pause[ADX_TRACKS];                    /* 7dc528 */
    int track_time[ADX_TRACKS];                     /* 7dc530  frames it has played */
    int channel_volume[CHANNELS];                   /* 7dc538 */
    LARGE_INTEGER ticks_per_second;                 /* 7dc550 */
    float seconds_per_tick;                         /* 7dc558 */
    LARGE_INTEGER listener_time;                    /* 7dc560 */
    D3DXVECTOR3 listener_pos;                       /* 7dc568 */
    int unknown_7dc574;                             /* 7dc574  no instruction of the engine names this place; the PC has `no_counter` and
                                                       `frames` between listener_pos and pack */
    SoundPack pack;                                 /* 7dc578 */
    SoundEffect effects[EFFECTS];                   /* 7df258 */
    int n_effects;                                  /* 7e22c8 */
    int seq_pack;                                   /* 7e22cc  SEQ_PACK_...: which seq?.xwb is in memory */
    int quiet_scene;                                /* 7e22d0  see setChannelVolume */

    SoundEngine();
    ~SoundEngine();
    int is3D() { return !(output & AUDIO_FLAG_MONO); }         /* XBOX only: effects have a place unless the output is mono */
    bool openDevice();
    bool createDevice();        /* XBOX only */
    void end();                 /* XBOX only */
    void reloadSeq();           /* XBOX only */
    void start();
    int stageFileBase();
    void findTwin(int *part, int *file_id);
    bool makeTrack(int adx_track, int part, int file_id, SoundTrack *track);
    void removeTrack(int i, int keep_number);
    int toDecibels(int volume);
    void removeEffect(int i);
    int channelOf(int row, int number);
    int makeEffect(int number, SoundEffect *effect);
    void stopTrack(int adx_track);
    int getPause(int adx_track);
    void setPause(int adx_track, int pause);
    void setTrackVolume(int adx_track, int volume);
    void setTrackPan(int adx_track, int ch, int pan);
    int getTrackState(int adx_track);
    int getTrackTime(int adx_track);
    void setStageFile(char *name);
    int fadeDecibels(int volume, int fade);
    void setDistances(SoundEffect *effect);
    void startWaiting();
    void fadeIn();
    void holdTrack(int i);
    void goOnTrack(int i);
    void stopEffect(int number);
    void stopEffectCtl(int ctl_id);
    void stopChannel(int channel);
    void stopChannelLoops(int channel);
    void stopSeq();
    void stopLoops();
    void stopEffects();
    void pauseEffects();
    void resumeEffects();
    void setEffectPos(int number, int volume, D3DXVECTOR3 pos);
    void setEffectPosCtl(int ctl_id, int volume, D3DXVECTOR3 pos);
    void setChannelVolume(int channel, int volume);
    void setSeqVolume(int volume);
    void setSeqPartVolume(int number, int part, int volume);
    void setSeqPartVolumeCtl(int ctl_id, int part, int volume);
    void setReverbStage(int stage);
    void setListener(D3DXVECTOR3 pos, D3DXVECTOR3 front, D3DXVECTOR3 top);
    int isMz35Over();
    void freeSeq();
    void fadeOut();
    void exec();
    void setEffectVolume(int number, int volume, int pan);
    void setEffectVolumeCtl(int ctl_id, int volume, int pan);
    void loadSeq();
    int addTrack(SoundTrack &track);
    void startTrack(int adx_track, int part, int file_id, int plays);
    void playTrack(int adx_track, int part, int file_id);
    int playEffectPos(int number, int channel, int ctl_id, int volume, D3DXVECTOR3 pos, int bend, int loop, int overwrite);
    int playSeq(int number, int channel, int ctl_id, int volume);
    void setStage(int stage);
    int playEffect(int number, int channel, int ctl_id, int volume, int pan, int bend, int loop, int overwrite);       /* XBOX: no reverb parameter */
};

/* its volumes are hundredths of a decibel, 0 the loudest */
extern SoundEngine sound_engine;        /* 0x331180 */
#endif                                  /* SOUND_FUNCTIONS_ONLY */

extern "C" {
#endif

/* ---------------------------------------------------------------- sound.cpp: what the game calls. The parameters: head of that file */
typedef struct { float x, y, z; } PcVec3;
void pcSoundPause(void);                        /* called from discErrorScreen (0x12260) and, as pcSoundResume is, from 0x15220 */
void pcSoundResume(void);
void pcSoundOpen(void);
void pcSoundStart(void);
void pcSoundEnd(void);                          /* XBOX only: before a reset */
void pcSoundFreeSeq(void);                      /* XBOX only: these two around a film */
void pcSoundReloadSeq(void);
/* the two tracks, for music, long noises, voices and demos */
void pcStreamPlay(int track, int part_id, int afs_num);
void pcStreamStop(int track);
void pcStreamPause(int track, int pause);
void pcStreamSetVolume(int track, int volume);
void pcStreamSetPan(int track, int ch, int pan);
int pcStreamGetStat(int track);
int pcStreamGetTime(int track);
/* the effects */
int pcTrgPlay(int no, int id, int ctl_id, int vol, int pan, int bend, int loop, int overwrite);
int pcTrgPlayPos(int no, int id, int ctl_id, int vol, PcVec3 pos, int bend, int loop, int overwrite);
int pcSoundIs3D(void);
void pcTrgStop(int id, int no, int ctl_id);
void pcTrgStopVab(int id);
void pcTrgStopLoop(int id);
void pcTrgStopLoopAll(void);
void pcTrgStopAll(void);
void pcTrgSetVol(int id, int no, int ctl_id, int vol, int pan);
void pcTrgSetVolPos(int id, int no, int ctl_id, int vol, PcVec3 pos);
void pcTrgSetVolVab(int id, int vol);
void pcTrgSetMidiVol(int id, int no, int ctl_id, int chan, int vol);
/* everything */
void pcSoundExec(void);
void pcStreamSetFile(char *name);
void pcSoundStageLoad(int stage);
void pcSoundSetReverbStage(void);
void pcSoundSetListener(void);
int pcSoundIsMz35Over(void);
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
