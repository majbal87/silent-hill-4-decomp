/* pc/sound/sound_engine.cpp: what the PS2's sound program did, on DirectSound. SoundPack plays the single
   sounds, SoundStreams what is read from the disc while it plays; SoundEngine knows the game's effects and tracks, their volumes, fading and places.
   The game's calls come in through sound.cpp; `exec` does the work of each frame.

   - An effect (effects[]) is one noise. The game asks for it by a number from 40000 on; what belongs to it is in effect_data (sound_tables.h). It has up
     to six parts, sounds that play together. Whether it loops the number says: the thousands are odd (sd_trg.c). The game finds an effect that plays by
     its number or by its ctl_id, the slot that sd_trg.c gave it.
   - The music of a stage in parts, numbers 43000 to 43006, which the game calls a sequence ("seq"). It is kept as an effect too, always on channel 1, but
     its parts come from seq?.pac, they are all loops, and the game sets the volume of each. That volume is kept in rate[], which it does not need.
   - A track (tracks[]) is music, a long noise, a voice or the sound of a demo, read from the disc while it plays. The game has two, numbers 0 and 1.

   Channels are the PS2's sound banks: general, the sequence, the stages' noises, the enemies' (CHANNEL_..., channelOf). By the volume of a channel menus turn
   down the effects that sound already: loops follow it down and up, single effects only down (setChannelVolume). The sequence and the tracks get the menus'
   share with their own volumes. An effect's volume is 0..127 from the game, hundredths of a decibel for DirectSound.

   With 3D sound (`output`; "Dolby Digital" in the options) effects have a place, in meters, y up. For some that the game calls without a place, makeEffect
   says where to put them: at Henry, or before or behind the camera. The others sound without one, as in stereo.

   In this program cpu_class stays 0 and turnOff is never called, because the check of the computer has been taken out (checkSpec in pc/main.c). So there
   is no reverb, but for a slip in setOutput, and what is written here for a game without sound is never done. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "pc_sound.h"
#include "sound_tables.h"
#include "pc_settings.h"            /* cpu_class */
extern "C" {
#include "enemy.h"
#include "en_kabe.h"                /* SE_KABE_... */
#include "en_killer.h"              /* SE_KILLER_... */
#include "game_camera.h"
#include "pc_d3d.h"
#include "pc_misc.h"
#include "sys_sound.h"
}

/* The effects that get special treatment here have their names in sys_sound.h. */

/* Others are told apart here by the range of their numbers. Their own names, given behind each, stand in the file that plays them. */
#define IS_HENRY_STEP(number)   ((number) >= 40010 && (number) <= 40020)        /* the enemies' too: foot_se (player_sound.c, en_sound.c) */
#define IS_EILEEN_STEP(number)  ((number) >= 40104 && (number) <= 40116)        /* EIL_SE_STEP_... (eil_sound.c) */
#define IS_STEP(number)         (IS_HENRY_STEP(number) || IS_EILEEN_STEP(number) || (number) == SE_CRAWL)
/* player_sound.c: from SE_PANT on his voice, his weapons and what they hit. The second is a part of the first, from SE_HURT_LIGHT on: three cries when
   he is hurt, his weapons, and SE_FALL. */
#define IS_HENRY_SOUND(number)  ((number) >= 40021 && (number) <= 40071)
#define IS_HENRY_HURT_OR_WEAPON(number) ((number) >= 40030 && (number) <= 40053)
/* the enemies. Only the sounds named behind a group are in it: most enemies make others too */
#define IS_HYENA_CRY(number)                                                    /* SE_HYENA_DAMAGE to _DAMAGE_L, _DIE */ \
    (((number) >= 60003 && (number) <= 60005) || (number) == SE_HYENA_STRUGGLE || (number) == 60008)
#define IS_HYENA_GROWL(number)  ((number) == 61007)                             /* SE_HYENA_GROWL */
#define IS_JINMEN_HURT_OR_STEP(number) ((number) >= 60103 && (number) <= 60106) /* SE_JIN_DIE, _DAMAGE, _LAND, _FOOT */
#define IS_BUZZ(number)         ((number) >= 60153 && (number) <= 60156)        /* SE_BUZZ_DAMAGE, _DIE, _DAMAGE_L, _CRASH */
#define IS_BUZZ_FLYING(number)  ((number) >= 63150 && (number) <= 63152)        /* SE_BUZZ_FLY1 to 3 */
#define IS_HIL_SINGLE(number)   ((number) >= 60201 && (number) <= 60203)        /* SE_HIL_CRUSH, _FINISH, _LAND */
#define IS_TWINS_CRY(number)    ((number) == 60501 || (number) == 60504)        /* SE_TWN_DAMAGE, _DIE */
#define IS_TWINS_FALL(number)   ((number) == 60509)                             /* SE_TWN_FALL */
#define IS_SCRATCH(number)                                                      /* SE_SCR_WARP to _SMALL, _SEIZE, _PINNED */ \
    (((number) >= 60550 && (number) <= 60562) || (number) == 61563 || (number) == 61564)
#define IS_FLAMES_HURT_OR_SEIZE(number)                                         /* SE_FLA_DAMAGE, _SEIZE, _DAMAGE_S */ \
    ((number) == 60650 || (number) == 61653 || (number) == 60656)
/* for fadesQuickly */
#define IS_WEAPON_HIT(number)   ((number) >= 40054 && (number) <= 40071)        /* Henry's weapon on a wall or in flesh: wall_pipe_se ... */
#define IS_ENEMY_STEP(number)   ((number) == 60002 || (number) == 60106 || (number) == 60502)      /* SE_HYENA_FOOT, SE_JIN_FOOT, SE_TWN_FOOT */
#define IS_SCRATCH_JERK(number) ((number) >= 60554 && (number) <= 60561)        /* SE_SCR_SCRATCH to _MOVE5 */
#define IS_NURSE_ATTACK(number) ((number) >= 60754 && (number) <= 60761)        /* SE_NURSE_ATTACK, _BACK_ATTACK; nothing asks for the six before */
#define IS_BUZZ_HURT(number)    ((number) == 60153)                             /* SE_BUZZ_DAMAGE */

static LARGE_INTEGER no_time;                   /* always 0: "now" for SoundPack::setPosition */

// PC 0x00411600
SoundEngine::SoundEngine()
{
    int i;

    is_on = 1;
    n_tracks = 0;
    n_effects = 0;
    stage = 0;
    reverb_stage = 0;
    stage_file[0] = 0;
    for (i = 0; i < ADX_TRACKS; i++) {
        track_volume[i] = 0;
        track_pan[i][0] = 0;
        track_pan[i][1] = 0;
        track_pause[i] = 0;
        track_time[i] = 0;
    }
    for (i = 0; i < CHANNELS; i++) channel_volume[i] = 127;

    no_counter = false;
    if (QueryPerformanceFrequency(&ticks_per_second)) {
        seconds_per_tick = 1.0f / ticks_per_second.QuadPart;
    } else {
        no_counter = true;
        frames.QuadPart = 0;
        seconds_per_tick = 1.0f / 30.0f;
    }

    listener_time.QuadPart = 0;
    listener_pos.x = listener_pos.y = listener_pos.z = 0.0f;
    output = OUTPUT_3D;
    CoInitialize(NULL);
}

// PC 0x0040c0c0
SoundEngine::~SoundEngine()
{
    pack.release();
    if (listener) listener->Release();
    if (direct_sound) direct_sound->Release();
    CoUninitialize();
}

// PC 0x0040c0f0
void SoundEngine::openDevice()
{
    IDirectSoundBuffer *primary;
    DSBUFFERDESC desc;

    if (FAILED(DirectSoundCreate8(NULL, &direct_sound, NULL))) return;
    direct_sound->SetCooperativeLevel(main_window, DSSCL_PRIORITY);

    primary = NULL;
    ZeroMemory(&desc, sizeof desc);
    desc.dwSize = sizeof desc;
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
    direct_sound->CreateSoundBuffer(&desc, &primary, NULL);
    primary->QueryInterface(IID_IDirectSound3DListener8, (void **)&listener);
    if (primary) primary->Release();

    listener->SetRolloffFactor(0.7f, DS3D_DEFERRED);
    listener->SetDopplerFactor(0.5f, DS3D_DEFERRED);
    listener->CommitDeferredSettings();
}

/* Once, when the program starts; openDevice has been called before. If the effects cannot be loaded nobody is told: sysError does nothing. */
// PC 0x0040c1c0
void SoundEngine::start()
{
    int i;
    char name[256];

    stage = 0;
    seq_pack = SEQ_PACK_NONE;
    reverb_stage = 0;
    stage_file[0] = 0;
    for (i = 0; i < ADX_TRACKS; i++) {
        track_volume[i] = 0;
        track_pan[i][0] = 0;
        track_pan[i][1] = 0;
        track_pause[i] = 0;
        track_time[i] = 0;
    }
    for (i = 0; i < CHANNELS; i++) channel_volume[i] = 127;
    listener_pos.x = listener_pos.y = listener_pos.z = 0.0f;

    if (is_on) {
        strcpy(name, sfFilePathSoundData());
        strcat(name, "sound.pac");
        pack.direct_sound = direct_sound;
        streams.setDirectSound(direct_sound);
        if (FAILED(pack.init(name, PACK_SOUNDS, output, seconds_per_tick))) sysError();
        streams.setOutput(output);
        quiet_scene = 0;
    }
}

/* Each file has its own range of numbers, so that a number names a piece among all of them: bgm.sh4 from 0 on, se.sh4 from 10000 on (makeTrack), and
   the stages' files as here. Returns where the range of stage_file begins. */
// PC 0x0040c300
int SoundEngine::stageFileBase()
{
    char name[256];

    strcpy(name, sfFilePathDemo());
    strcat(name, "bd.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_BD(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "cm.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_CM(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "fr.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_FR(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "gt.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_GT(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "hs.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_HS(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "ie.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_IE(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "ls.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_LS(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "mz.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_MZ(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "rl.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_RL(0);
    strcpy(name, sfFilePathDemo());
    strcat(name, "sb.sh4");
    if (strcmp(stage_file, name) == 0) return PIECE_SB(0);
    return PIECE_OTHER(0);
}

/* If another file holds the same piece (twin_data), part and file_id are changed to that one: here it is missing. The numbers in twin_data are those of
   the tables in sd_merge.c, which the PC version does not use (sfSeGetAdxInfo is asked instead), so it is not likely that one is ever found. */
// PC 0x0040c850
void SoundEngine::findTwin(int *part, int *file_id)
{
    char name[32];
    int i;

    if (*part == FILE_BGM) strcpy(name, "bgm.sh4");
    else if (*part == FILE_SE) strcpy(name, "se.sh4");
    else strcpy(name, stage_file);

    for (i = 0; i < N_TWIN_DATA; i++) {
        if (strcmp(twin_data[i].file, name) == 0 && twin_data[i].file_id == *file_id) {
            *file_id = twin_data[i].real_file_id;
            if (strcmp(twin_data[i].real_file, "bgm.sh4") == 0) *part = FILE_BGM;
            else if (strcmp(twin_data[i].real_file, "se.sh4") == 0) *part = FILE_SE;
            else *part = FILE_STAGE;
            break;
        }
    }
}

/* Fills in which piece it is: number file_id of the file that part (FILE_...) names. Returns false if there is no such part. */
// PC 0x0040c990
bool SoundEngine::makeTrack(int adx_track, int part, int file_id, SoundTrack *track)
{
    findTwin(&part, &file_id);

    if (part == FILE_BGM) {
        track->part = part;
        track->adx_track = adx_track;
        track->file_id = file_id;
        track->age = 0;
        track->number = PIECE_BGM(file_id);
        strcpy(track->name, sfFilePathDemo());
        strcat(track->name, "bgm.sh4");
        return true;
    } else if (part == FILE_SE) {
        track->part = part;
        track->adx_track = adx_track;
        track->file_id = file_id;
        track->age = 0;
        track->number = PIECE_SE(file_id);
        strcpy(track->name, sfFilePathDemo());
        strcat(track->name, "se.sh4");
        return true;
    } else if (part == FILE_STAGE) {
        track->adx_track = adx_track;
        track->part = part;
        track->file_id = file_id;
        track->age = 0;
        track->number = stageFileBase() + file_id;
        strcpy(track->name, stage_file);
        return true;
    }
    return false;
}

/* Takes track i off the list and frees its stream. keep_number: see SoundStreams::close. */
// PC 0x0040cac0
void SoundEngine::removeTrack(int i, int keep_number)
{
    if (i < n_tracks) {
        streams.close(tracks[i].stream, keep_number);
        for (int j = i; j < n_tracks - 1; j++) tracks[j] = tracks[j + 1];
        n_tracks--;
    }
}

/* 0..127 to hundredths of a decibel, 127 being 0 */
// PC 0x0040cb30
int SoundEngine::toDecibels(int volume)
{
    if (volume == 0) return SILENCE;
    return (int)(log10f(volume * (1.0f / 127.0f)) * 2000.0f);
}

/* Takes effect i off the list and frees its slot in sd_trg.c. */
// PC 0x0040cb60
void SoundEngine::removeEffect(int i)
{
    if (i < n_effects) {
        if (effects[i].ctl_id >= 0) sdTrgInitCtl(effects[i].ctl_id);
        for (int j = i; j < n_effects - 1; j++) effects[j] = effects[j + 1];
        n_effects--;
    }
}

/* The channel (the PS2's sound bank, "vab") an effect belongs to: by the group its row of effect_data is in, and in the last group by its number. */
// PC 0x0040cbd0
int SoundEngine::channelOf(int row, int number)
{
    int group;
    int end = 0;

    for (group = 0; group < GROUPS; group++) {
        end += effects_in_group[group];
        if (row < end) break;
    }

    int channel;
    if (group == 0) channel = CHANNEL_GENERAL;
    else if (group == 1) channel = CHANNEL_STAGE;
    else if (group <= 15) channel = CHANNEL_ENEMIES;
    else if (group <= 26) channel = CHANNEL_STAGE;
    else if (group == 27) channel = CHANNEL_GENERAL;
    else if (number == SE_LADDER || number == SE_PHONE_RINGS || number < 50000) channel = CHANNEL_GENERAL;
    else if (number < 60000) channel = CHANNEL_STAGE;
    else channel = CHANNEL_ENEMIES;
    return channel;
}

/* the place in sound.pac of the first sound of an effect's group */
inline int firstSoundOfGroup(int row)
{
    int group;
    int effects_before = 0;
    int sounds_before = 0;

    for (group = 0; group < GROUPS; group++) {
        effects_before += effects_in_group[group];
        if (row < effects_before) return sounds_before;
        sounds_before += sounds_in_group[group];
    }
    return 0;
}

/* Fills in what the table says of an effect, and how this version treats it. Returns its channel, or -1 if the number is unknown or the list is full.
   The caller has it filled in behind the last effect of the list, and counts it in n_effects when it really plays. */
// PC 0x0040cc50
int SoundEngine::makeEffect(int number, SoundEffect *effect)
{
    int row = 0;
    int i;

    if (n_effects >= EFFECTS) return -1;

    /* The lift's sounds are in the table twice, and the hospital takes its own: the search begins behind the first 16 groups. (50200 is there twice too,
       but both are the same.) */
    if (stage == GAME_STAGE_HOSPITAL && (number == SE_ELEVATOR_CALLED || number == SE_ELEVATOR_STOP || number == SE_ELEVATOR_MOVE)) {
        for (i = 0; i < 16; i++) row += effects_in_group[i];
    }
    for (;; row++) {
        if (row >= N_EFFECT_DATA) return -1;
        if (effect_data[row].number == number) break;
    }

    effect->n_parts = effect_data[row].n_parts;
    effect->time = 0;
    for (i = 0; i < effect_data[row].n_parts; i++) {
        effect->sound[i] = effect_data[row].sound[i] + firstSoundOfGroup(row);
        effect->delay[i] = effect_data[row].delay[i];
        effect->pan[i] = effect_data[row].pan[i];
        effect->rate[i] = effect_data[row].rate[i];
    }

    effect->base_volume = effect_data[row].volume;
    if (IS_STEP(number)) {
        effect->base_volume += 12;
    } else if (number == SE_RADIO_NOISE || number == SE_TV) {
        effect->base_volume -= 42;
    } else if (number == SE_SHOWER) {
        effect->base_volume -= 20;
    }

    /* Where it is put with 3D sound if the game gives no place. At Henry: steps, 40021 to 40071 his voice, his weapons and what they hit, and the weapons
       that loop. (40078 and 40102: nothing asks for them; SE_CANDLE_SET: player_sound.c.) Behind the camera: doors that close behind him. Before the
       camera: other doors, memos and maps, and things that he uses. */
    if (IS_STEP(number) || IS_HENRY_SOUND(number) ||
        number == SE_CHAINSAW_IDLE || number == SE_CHAINSAW_ATTACK || number == SE_SPRAY || number == 40078 || number == 40102 ||
        number == SE_CANDLE_SET) {
        effect->follows = AT_PLAYER;
    } else if (number == SE_WOOD_DOOR_CLOSE || number == SE_STEEL_DOOR_CLOSE || number == SE_LATTICE_DOOR_CLOSE || number == SE_BIG_DOOR_CLOSE ||
               number == SE_TRAIN_DOOR_CLOSE) {
        effect->follows = BEHIND_CAMERA;
    } else if ((number >= SE_WOOD_DOOR_OPEN && number <= SE_STEEL_DOOR_LOCKED) || number == SE_LATTICE_DOOR_OPEN || number == SE_BIG_DOOR_OPEN ||
               number == SE_TRAIN_DOOR_OPEN || number == SE_ELEVATOR_DOOR_OPEN || number == SE_ELEVATOR_DOOR_CLOSE ||
               number == 50008 || number == SE_FRIDGE_3LDK_OPEN || number == SE_FRIDGE_3LDK_CLOSE ||
               number == 50900 ||                               /* SE_FURNITURE_STRAIGHT (ev_3ldk0_text.c); 50008: SE_WINDOW_TEXT (ev_3ldk0.h) */
               number == SE_ITEMBOX_OPEN || number == SE_ITEMBOX_CLOSE || number == SE_TURNSTILE_COIN || number == SE_TURNSTILE ||
               number == SE_MEMO_OPEN || number == SE_MAP_OPEN || number == SE_MAP_FLOOR || number == SE_LADDER || number == SE_TRAIN_DOOR ||
               number == SE_ELEVATOR_MOVE || number == SE_ELEVATOR_CALLED || number == SE_ELEVATOR_STOP) {
        effect->follows = BEFORE_CAMERA;
    } else {
        effect->follows = AT_PLACE;
    }
    return channelOf(row, number);
}

// PC 0x0040d040
void SoundEngine::stopTrack(int adx_track)
{
    int i;

    if (!is_on) {
        pretended[adx_track] = 0;
        return;
    }

    for (i = 0; i < n_tracks; ) {
        if (tracks[i].adx_track == adx_track) {
            if (tracks[i].state == TRACK_PLAYS) streams.pause(tracks[i].stream);
            removeTrack(i, 0);
        } else {
            i++;
        }
    }
}

// PC 0x0040d0b0
int SoundEngine::getPause(int adx_track) { return track_pause[adx_track]; }

/* the time in ticks_per_second, or in frames if the computer has no counter */
#define GET_TIME(time) if (!no_counter) QueryPerformanceCounter(&(time)); else (time) = frames

/* pause 1: holds what plays on this track, 0: lets it go on. A piece that has not begun to sound yet stays, or becomes, TRACK_NEW. All that is done
   here for `timed` tracks is never done, see startTrack. */
// PC 0x0040d0c0
void SoundEngine::setPause(int adx_track, int pause)
{
    int i;
    LARGE_INTEGER now;

    track_pause[adx_track] = pause;
    if (!is_on) return;

    for (i = 0; i < n_tracks; i++) {
        if (tracks[i].adx_track != adx_track) continue;

        if (tracks[i].state == TRACK_PAUSED && pause == 1 && tracks[i].timed && tracks[i].runs) {
            tracks[i].runs = 0;
        } else if (tracks[i].state == TRACK_PAUSED && pause == 0 && tracks[i].timed && !tracks[i].runs && tracks[i].wait > 0) {
            tracks[i].runs = 1;
        } else if (tracks[i].state == TRACK_NEW && pause == 0) {
            tracks[i].state = TRACK_PLAYS;
            if (tracks[i].timed) {
                tracks[i].runs = 1;
                tracks[i].counting = 1;
                GET_TIME(tracks[i].since);
            }
        } else if (tracks[i].state == TRACK_PLAYS && pause == 1) {
            tracks[i].state = TRACK_PAUSED;
            if (tracks[i].timed) {
                tracks[i].runs = 0;
                GET_TIME(now);
                tracks[i].seconds += (float)(now.QuadPart - tracks[i].since.QuadPart) / ticks_per_second.QuadPart;
                tracks[i].counting = 0;
            }
            if (!streams.pause(tracks[i].stream)) {
                tracks[i].state = TRACK_NEW;
                if (tracks[i].timed) tracks[i].seconds = 0.0f;
            }
        } else if (tracks[i].state == TRACK_PAUSED && pause == 0) {
            tracks[i].state = TRACK_PLAYS;
            streams.resume(tracks[i].stream);
            if (tracks[i].timed) {
                tracks[i].runs = 1;
                tracks[i].counting = 1;
                GET_TIME(tracks[i].since);
            }
        }
    }
}

/* volume: tenths of a decibel (dbTable in sf_sound.c), made hundredths here */
// PC 0x0040d250
void SoundEngine::setTrackVolume(int adx_track, int volume)
{
    track_volume[adx_track] = volume * 10;
    for (int i = 0; i < n_tracks; i++) {
        if (tracks[i].adx_track == adx_track) streams.setVolume(tracks[i].stream, track_volume[adx_track]);
    }
}

/* ch: 0 the left channel, 1 the right; pan: see SoundStreams::setPan */
// PC 0x0040d2b0
void SoundEngine::setTrackPan(int adx_track, int ch, int pan)
{
    track_pan[adx_track][ch] = pan;
    for (int i = 0; i < n_tracks; i++) {
        if (tracks[i].adx_track == adx_track) streams.setPan(tracks[i].stream, track_pan[adx_track][0], track_pan[adx_track][1]);
    }
}

/* Returns 0 if nothing is on this track, else one of STREAM_PLAYS ... */
// PC 0x0040d320
int SoundEngine::getTrackState(int adx_track)
{
    int i;

    if (!is_on) return pretended[adx_track] ? STREAM_PLAYS : 0;
    if (n_tracks == 0) return 0;
    for (i = 0; i < n_tracks; i++) {
        if (tracks[i].adx_track == adx_track) return streams.getState(tracks[i].stream);
    }
    return 0;
}

/* Returns how long the track has been playing, in hundredths of a second. */
// PC 0x0040d390
int SoundEngine::getTrackTime(int adx_track)
{
    if (!is_on) return pretended[adx_track] * 100 / 30;
    return track_time[adx_track] * 100 / 30;
}

// PC 0x0040d3d0
void SoundEngine::setStageFile(char *name) { strcpy(stage_file, name); }

/* volume in hundredths of a decibel; fade 0: as it is, FADE_STEPS: nothing. Returns hundredths of a decibel. */
// PC 0x0040d3f0
int SoundEngine::fadeDecibels(int volume, int fade)
{
    float v = powf(10.0f, volume * 0.0005f) * (FADE_STEPS - fade) * (1.0f / FADE_STEPS);
    if (v < 0.001f) v = 0.001f;
    return (int)(log10f(v) * 2000.0f);
}

/* How an effect gets fainter with the distance. Of all this only min and max reach DirectSound (SoundPack::start3D): nothing reads rolloff and doppler,
   so the branches that set these do nothing. And max is where a sound stops getting fainter; at 300 meters hardly anything is left of it anyway. */
// PC 0x0040d450
void SoundEngine::setDistances(SoundEffect *effect)
{
    effect->distances.min = 1.0f;
    effect->distances.max = 1000000000.0f;
    effect->distances.rolloff = 1.0f;
    effect->distances.doppler = 1.0f;

    if (stage == GAME_STAGE_LAST && IS_HENRY_HURT_OR_WEAPON(effect->number)) {
        effect->distances.rolloff = 0.16f;
    } else if (stage == GAME_STAGE_LAST && (effect->number == SE_CHAINSAW_IDLE || effect->number == SE_CHAINSAW_ATTACK || effect->number == SE_SPRAY ||
                                            effect->number == 40102 || effect->number == 40078)) {
        effect->distances.rolloff = 0.16f;
    } else if (effect->number == SE_ESCALATOR) {
        effect->distances.rolloff = 1.5f;
    } else if (IS_HYENA_CRY(effect->number)) {
        effect->distances.max = 650.0f;
    } else if (IS_HYENA_GROWL(effect->number)) {
        effect->distances.rolloff = 5.0f;
    } else if (IS_JINMEN_HURT_OR_STEP(effect->number)) {
        effect->distances.max = 650.0f;
    } else if (IS_BUZZ(effect->number)) {
        effect->distances.max = 950.0f;
    } else if (IS_HIL_SINGLE(effect->number)) {
        effect->distances.max = 650.0f;
    } else if (effect->number == SE_CURSE) {
        effect->distances.doppler = 0.0f;
    } else if (effect->number >= SE_KABE_DAMAGE && effect->number <= SE_KABE_DAMAGE_S) {
        effect->distances.max = 1000.0f;
    } else if (effect->number >= SE_KILLER_DAMAGE && effect->number <= SE_KILLER_DAMAGE_HEAVY) {
        if (stage == GAME_STAGE_LAST) effect->distances.max = 300.0f;
        else effect->distances.max = 700.0f;
    } else if (stage == GAME_STAGE_LAST && ((effect->number >= SE_KILLER_BODY_DAMAGE && effect->number <= SE_KILLER_DIE) ||
                                            effect->number == SE_KILLER_BODY)) {
        effect->distances.rolloff = 0.16f;
    } else if (IS_TWINS_CRY(effect->number)) {
        effect->distances.rolloff = 0.1f;
    } else if (IS_TWINS_FALL(effect->number)) {
        effect->distances.rolloff = 3.0f;
        effect->distances.max = 800.0f;
    } else if (IS_SCRATCH(effect->number)) {
        effect->distances.rolloff = 0.5f;
    } else if (IS_FLAMES_HURT_OR_SEIZE(effect->number)) {
        effect->distances.max = 700.0f;
    } else if (IS_BUZZ_FLYING(effect->number)) {
        effect->distances.rolloff = 0.1f;
    } else if (effect->number == SE_LADDER || effect->number == SE_ELEVATOR_MOVE || effect->number == SE_ELEVATOR_CALLED ||
               effect->number == SE_ELEVATOR_STOP ||
               effect->number == SE_TURNSTILE_COIN || effect->number == SE_TURNSTILE ||
               (effect->number >= SE_WOOD_DOOR_OPEN && effect->number <= SE_STEEL_DOOR_LOCKED) ||
               effect->number == SE_LATTICE_DOOR_OPEN || effect->number == SE_LATTICE_DOOR_CLOSE ||
               effect->number == SE_BIG_DOOR_OPEN || effect->number == SE_BIG_DOOR_CLOSE ||
               effect->number == SE_TRAIN_DOOR_CLOSE || effect->number == SE_TRAIN_DOOR_OPEN ||
               effect->number == SE_ELEVATOR_DOOR_OPEN || effect->number == SE_ELEVATOR_DOOR_CLOSE || effect->number == SE_STEEL_DOOR_CLOSE) {
        effect->distances.doppler = 0.0f;
    }
}

/* these two take a second to begin and two seconds to end */
inline bool fadesSlowly(int number)
{
    if (number == SE_CURSE || number == SE_GHOST_WALL) return true;
    return false;
}

#define START_PART_3D(decibels, time) { \
    if (FAILED(pack.start3D(effects[i].sound[j], effects[i].loop, decibels, effects[i].pos, effects[i].rate[j], &effects[i].voice[j], \
                            effects[i].distances, time, false))) effects[i].state[j] = PART_OVER; \
    else started++; }
#define START_PART(decibels) { \
    if (FAILED(pack.start(effects[i].sound[j], effects[i].loop, decibels, effects[i].real_pan[j], effects[i].rate[j], &effects[i].voice[j], \
                          effects[i].reverb, false))) effects[i].state[j] = PART_OVER; \
    else started++; }

/* Once a frame: starts the parts of new effects whose delay is over. The voices are made first and then let go together, so that the parts begin at the
   same time. (The sequence is started by setSeqPartVolume.) */
// PC 0x0040d710
void SoundEngine::startWaiting()
{
    int i, j, volume, started;
    HRESULT result;                     /* never used */
    LARGE_INTEGER zero = { 0, 0 };

    for (i = 0; i < n_effects; i++) {
        if (effects[i].paused || effects[i].channel == CHANNEL_SEQ) continue;
        effects[i].time++;
        started = 0;

        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] != PART_WAITS || effects[i].delay[j] > effects[i].time) continue;

            if (effects[i].loop == 1) volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            else volume = effects[i].base_volume * effects[i].volume / 127;
            if (effects[i].is_3d) {
                if (effects[i].number == SE_RADIO_NOISE) {                      /* the same as for all others below */
                    effects[i].state[j] = PART_PLAYS;
                    if (!no_counter) START_PART_3D(toDecibels(volume), zero)
                    else START_PART_3D(toDecibels(volume), frames)
                } else if (fadesSlowly(effects[i].number)) {
                    effects[i].state[j] = PART_FADES_IN;
                    effects[i].fade[j] = FADE_STEPS;
                    if (!no_counter) START_PART_3D(fadeDecibels(toDecibels(volume), FADE_STEPS), zero)
                    else START_PART_3D(fadeDecibels(toDecibels(volume), FADE_STEPS), frames)
                } else {
                    effects[i].state[j] = PART_PLAYS;
                    if (!no_counter) START_PART_3D(toDecibels(volume), zero)
                    else START_PART_3D(toDecibels(volume), frames)
                }
            } else {
                if (effects[i].number != SE_RADIO_NOISE && fadesSlowly(effects[i].number)) {
                    effects[i].state[j] = PART_FADES_IN;
                    effects[i].fade[j] = FADE_STEPS;
                    START_PART(fadeDecibels(toDecibels(volume), FADE_STEPS))
                } else {
                    effects[i].state[j] = PART_PLAYS;
                    START_PART(toDecibels(volume))
                }
            }
        }

        if (started >= 1) {
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] != PART_OVER) pack.play(effects[i].voice[j]);
            }
        }
    }
}

/* Once a frame: a part that fades in is at its full volume after 30 frames. */
// PC 0x0040dbd0
void SoundEngine::fadeIn()
{
    int i, j, volume;

    for (i = 0; i < n_effects; i++) {
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].paused || effects[i].state[j] != PART_FADES_IN) continue;

            effects[i].fade[j] -= 2;
            if (effects[i].fade[j] < 0) effects[i].fade[j] = 0;
            volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            if (effects[i].is_3d) {
                if (!no_counter) pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), effects[i].pos, no_time);
                else pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), effects[i].pos, frames);
            } else {
                pack.setVolume(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), effects[i].real_pan[j]);
            }
            if (effects[i].fade[j] == 0) effects[i].state[j] = PART_PLAYS;
        }
    }
}

/* A track that is ahead of the picture waits. Never happens, like goOnTrack: see startTrack. */
// PC 0x0040ded0
void SoundEngine::holdTrack(int i)
{
    LARGE_INTEGER now;

    GET_TIME(now);
    streams.pause(tracks[i].stream);
    tracks[i].state = TRACK_PAUSED;
    tracks[i].counting = 0;
    tracks[i].seconds += (float)(now.QuadPart - tracks[i].since.QuadPart) / ticks_per_second.QuadPart;
}

// PC 0x0040df70
void SoundEngine::goOnTrack(int i)
{
    streams.resume(tracks[i].stream);
    tracks[i].state = TRACK_PLAYS;
    tracks[i].counting = 1;
    GET_TIME(tracks[i].since);
}

/* All parts of an effect: what sounds fades out (fadeOut), what has not begun yet will not begin. */
#define STOP_PARTS(e) \
    for (j = 0; j < (e).n_parts; j++) { \
        if ((e).state[j] == PART_PLAYS) { \
            (e).state[j] = PART_FADES_OUT; \
            (e).fade[j] = 0; \
        } else if ((e).state[j] == PART_FADES_IN) { \
            (e).state[j] = PART_FADES_OUT; \
        } else if ((e).state[j] != PART_FADES_OUT) { \
            (e).state[j] = PART_OVER; \
        } \
    }

// PC 0x0040dfe0
void SoundEngine::stopEffect(int number)
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].number == number) STOP_PARTS(effects[i]);
    }
}

// PC 0x0040e070
void SoundEngine::stopEffectCtl(int ctl_id)
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].ctl_id == ctl_id) STOP_PARTS(effects[i]);
    }
}

// PC 0x0040e100
void SoundEngine::stopChannel(int channel)
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel == channel) STOP_PARTS(effects[i]);
    }
}

// PC 0x0040e190
void SoundEngine::stopChannelLoops(int channel)
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel == channel && effects[i].loop == 1) STOP_PARTS(effects[i]);
    }
}

/* The sequence does not fade out, it stops at once. */
// PC 0x0040e230
void SoundEngine::stopSeq()
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel == CHANNEL_SEQ) {
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] == PART_PLAYS) pack.stop(effects[i].voice[j]);
                effects[i].state[j] = PART_OVER;
            }
        }
    }
}

// PC 0x0040e2b0
void SoundEngine::stopLoops()
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].loop == 1 && effects[i].channel != CHANNEL_SEQ) STOP_PARTS(effects[i]);
    }
}

/* When the Direct3D device is reset or a movie starts: single effects are over, loops go on. The parts of the sequence stop too, and begin again from
   the start when the game next sets their volume. */
// PC 0x0040e350
void SoundEngine::stopForDevice()
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel == CHANNEL_SEQ) {
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] == PART_PLAYS) {
                    effects[i].rate[j] = 0;
                    effects[i].state[j] = PART_WAITS;
                    pack.stop(effects[i].voice[j]);
                }
            }
        } else if (effects[i].loop == 0) {
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] != PART_WAITS && effects[i].state[j] != PART_OVER) pack.stop(effects[i].voice[j]);
                effects[i].state[j] = PART_OVER;
            }
        }
    }
}

// PC 0x0040e430
void SoundEngine::stopEffects()
{
    int i, j;

    for (i = 0; i < n_effects; i++) STOP_PARTS(effects[i]);
}

// PC 0x0040e4c0
void SoundEngine::pauseEffects()
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        effects[i].paused = 1;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS || effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN)
                pack.pause(effects[i].voice[j]);
        }
    }
}

// PC 0x0040e550
void SoundEngine::resumeEffects()
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        effects[i].paused = 0;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS || effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN)
                pack.resume(effects[i].voice[j]);
        }
    }
}

/* The volume, 0..127, and the place of an effect. The function with ...Ctl finds it by its ctl_id, the other one by its number.

   BUG (original): `volume` is overwritten with the finished product. If two effects of the same number play, the second one takes that for the game's
   volume and becomes too quiet. The same in SET_EFFECT_VOLUME; for SET_SEQ_PART_VOLUME see there.
   And it does not ask is_3d: see setOutput. */
#define SET_EFFECT_POS(field, value) \
    int i, j; \
    LARGE_INTEGER time; \
    if (no_counter) time = frames; \
    else time.QuadPart = 0; \
    \
    for (i = 0; i < n_effects; i++) { \
        if (effects[i].field != (value)) continue; \
        effects[i].volume = volume; \
        effects[i].pos = pos; \
        \
        if (effects[i].loop == 1) volume = channel_volume[effects[i].channel] * effects[i].base_volume * volume / 127 / 127; \
        else volume = effects[i].base_volume * volume / 127; \
        for (j = 0; j < effects[i].n_parts; j++) { \
            effects[i].real_pan[j] = PAN_MIDDLE; \
            if (effects[i].state[j] == PART_PLAYS) \
                pack.setVolumePosition(effects[i].voice[j], toDecibels(volume), pos, time); \
            else if (effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN) \
                pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), pos, time); \
        } \
    }

// PC 0x0040e5d0
void SoundEngine::setEffectPos(int number, int volume, D3DXVECTOR3 pos)
{
    SET_EFFECT_POS(number, number)
}

// PC 0x0040e860
void SoundEngine::setEffectPosCtl(int ctl_id, int volume, D3DXVECTOR3 pos)
{
    SET_EFFECT_POS(ctl_id, ctl_id)
}

/* These do not follow their channel's volume while they sound: they belong to menus, for which the channels are turned down. */
inline bool keepsVolume(int number)
{
    if (number == SE_PAUSE || number == SE_SAVE_BEGIN || number == SE_MEMO_OPEN || number == SE_MAP_OPEN || number == SE_ITEMBOX_OPEN) return true;
    return false;
}

/* The volume of a channel, 0..127, but for the sequence's. Loops follow it at once. A single effect that sounds follows it down, but not up again, and
   one that begins later does not ask for it. */
// PC 0x0040eaf0
void SoundEngine::setChannelVolume(int channel, int volume)
{
    int i, j, v;
    bool quieter;
    LARGE_INTEGER time;

    if (no_counter) time = frames;
    else time.QuadPart = 0;

    quieter = false;
    if (channel_volume[channel] > volume) quieter = true;

    /* At the top of the water prison's tower, if Henry came by the lift from the spiral stairs, the stage's noises get no more than a fifth here, the
       water that shoots out of the gate (SE_SLUICE) too. quiet_scene keeps it so in the next scene until that water has faded out (exec). Louder they
       get only with the next call. */
    if (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == SCENE_MZ33_TOWER_TOP && gamePrevStage() == GAME_STAGE_SPIRAL &&
        gamePrevScene() == SCENE_ST06_LIFT)
        quiet_scene = 1;
    if (quiet_scene == 1 && channel == CHANNEL_STAGE && volume > 25) volume = 25;
    channel_volume[channel] = volume;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel != channel) continue;
        if (keepsVolume(effects[i].number)) continue;
        if (effects[i].loop != 1 && !quieter) continue;

        v = effects[i].base_volume * effects[i].volume * channel_volume[channel] / 127 / 127;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS) {
                if (effects[i].is_3d) pack.setVolumePosition(effects[i].voice[j], toDecibels(v), effects[i].pos, time);
                else pack.setVolume(effects[i].voice[j], toDecibels(v), effects[i].real_pan[j]);
            } else if (effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN) {
                if (effects[i].is_3d) pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(v), effects[i].fade[j]), effects[i].pos, time);
                else pack.setVolume(effects[i].voice[j], fadeDecibels(toDecibels(v), effects[i].fade[j]), effects[i].real_pan[j]);
            }
        }
    }
}

// PC 0x0040ee30
void SoundEngine::setSeqVolume(int volume)
{
    int i, j;

    channel_volume[CHANNEL_SEQ] = volume;
    for (i = 0; i < n_effects; i++) {
        if (effects[i].channel != CHANNEL_SEQ) continue;
        volume = effects[i].volume * channel_volume[CHANNEL_SEQ] / 127;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS) pack.setVolume(effects[i].voice[j], toDecibels(effects[i].rate[j] * volume / 127), PAN_MIDDLE);
        }
    }
}

/* A part of the sequence (counted from 1) gets louder or quieter. It starts when its volume is first above 0 and stops at 0; the next time it begins
   again from the start.

   BUG (original): `volume` is overwritten here too, with the volume of the whole sequence. In the frame in which setOutput has copied the sequence it is in
   the list twice, and the copy takes that for its part's volume: after a change of the sound setting in the pause menu, where the game's volume is 0, all
   parts sound at full volume for one frame. */
#define SET_SEQ_PART_VOLUME(field, value) \
    int i; \
    part--; \
    for (i = 0; i < n_effects; i++) { \
        if (effects[i].channel != CHANNEL_SEQ || effects[i].field != (value) || part >= effects[i].n_parts) continue; \
        effects[i].rate[part] = volume; \
        volume = effects[i].volume * channel_volume[CHANNEL_SEQ] / 127; \
        \
        if (effects[i].state[part] == PART_PLAYS) { \
            if (effects[i].rate[part] > 0) { \
                pack.setVolume(effects[i].voice[part], toDecibels(effects[i].rate[part] * volume / 127), PAN_MIDDLE); \
            } else { \
                pack.stop(effects[i].voice[part]); \
                effects[i].state[part] = PART_WAITS; \
            } \
        } else if (effects[i].rate[part] > 0) { \
            if (pack.startSeq(effects[i].sound[part], 1, toDecibels(effects[i].rate[part] * volume / 127), &effects[i].voice[part]) == S_OK) \
                effects[i].state[part] = PART_PLAYS; \
        } \
    }

// PC 0x0040ef40
void SoundEngine::setSeqPartVolume(int number, int part, int volume)
{
    SET_SEQ_PART_VOLUME(number, number)
}

// PC 0x0040f110
void SoundEngine::setSeqPartVolumeCtl(int ctl_id, int part, int volume)
{
    SET_SEQ_PART_VOLUME(ctl_id, ctl_id)
}

// PC 0x0040f2e0
void SoundEngine::setReverbStage(int stage)
{
    if (stage == reverb_stage) return;
    if (stage >= 12) stage = 0;
    reverb_stage = stage;
    pack.reverb_stage = stage;
}

/* Once a frame with 3D sound: where the listener, that is the camera, is and looks. A few effects that lie before or behind the camera go along.
   In room 302, while the camera is less than a meter from the origin in each direction, the looped effects at places fade away instead, and the listener
   stays where it was. (Guess: that is the camera before a scene has placed it.) */
// PC 0x0040f310
void SoundEngine::setListener(D3DXVECTOR3 pos, D3DXVECTOR3 front, D3DXVECTOR3 top)
{
    int i, j, volume;
    LARGE_INTEGER now, passed;
    D3DXVECTOR3 speed;

    GET_TIME(now);
    passed.QuadPart = now.QuadPart - listener_time.QuadPart;
    listener_time = now;

    if (stage == GAME_STAGE_3LDK && abs((int)pos.x) < 0.001f && abs((int)pos.y) < 0.001f && abs((int)pos.z) < 0.001f) {
        for (i = 0; i < n_effects; i++) {
            if (effects[i].loop != 1 || !effects[i].is_3d || effects[i].volume <= 0) continue;

            effects[i].volume -= 10;
            if (effects[i].volume < 0) effects[i].volume = 0;
            volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            for (j = 0; j < effects[i].n_parts; j++) {
                effects[i].real_pan[j] = PAN_MIDDLE;
                if (effects[i].state[j] == PART_PLAYS)
                    pack.setVolumePosition(effects[i].voice[j], toDecibels(volume), effects[i].pos, no_time);
                else if (effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN)
                    pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), effects[i].pos, no_time);
            }
        }
        listener->CommitDeferredSettings();
        return;
    }

    /* Four doors that close stay 3.5 meters behind the camera; the ladder, the lift and the turnstile 2 meters before it. Only the first of all these
       in the list is moved, with others of its number: `break`. */
    for (i = 0; i < n_effects; i++) {
        if (effects[i].number == SE_WOOD_DOOR_CLOSE || effects[i].number == SE_STEEL_DOOR_CLOSE || effects[i].number == SE_LATTICE_DOOR_CLOSE ||
            effects[i].number == SE_BIG_DOOR_CLOSE) {
            D3DXVECTOR3 place;
            float x = front.x, y = front.y, z = front.z;
            float r = 1.0f / sqrtf(front.x * front.x + front.y * front.y + front.z * front.z);
            place.x = pos.x - x * r * 3.5f;
            place.y = pos.y - y * r * 3.5f;
            place.z = pos.z - z * r * 3.5f;
            setEffectPos(effects[i].number, effects[i].volume, place);
            break;
        }
        if (effects[i].number == SE_LADDER || effects[i].number == SE_ELEVATOR_MOVE || effects[i].number == SE_ELEVATOR_CALLED ||
            effects[i].number == SE_ELEVATOR_STOP || effects[i].number == SE_ELEVATOR_DOOR_CLOSE || effects[i].number == SE_TURNSTILE_COIN ||
            effects[i].number == SE_TURNSTILE) {
            D3DXVECTOR3 place;
            float r = 1.0f / sqrtf(front.x * front.x + front.y * front.y + front.z * front.z);
            place.x = pos.x + front.x * r * 2.0f;
            place.y = pos.y + front.y * r * 2.0f;
            place.z = pos.z + front.z * r * 2.0f;
            setEffectPos(effects[i].number, effects[i].volume, place);
            break;
        }
    }

    if (passed.QuadPart > 0) speed = (pos - listener_pos) / (passed.QuadPart * seconds_per_tick);
    else speed.x = speed.y = speed.z = 0.0f;
    listener_pos = pos;

    if (!(fabs(front.x) < 0.001f && fabs(front.y) < 0.001f && fabs(front.z) < 0.001f)) {
        listener->SetOrientation(front.x, front.y, front.z, top.x, top.y, top.z, DS3D_DEFERRED);
        listener->SetPosition(pos.x, pos.y, pos.z, DS3D_DEFERRED);
        listener->SetVelocity(speed.x, speed.y, speed.z, DS3D_DEFERRED);
        listener->CommitDeferredSettings();
    }
}

#define START_AGAIN_3D(decibels, time) \
    pack.start3D(effects[i].sound[j], 1, decibels, pos, effects[i].rate[j], &effects[i].voice[j], effects[i].distances, time, true)
#define START_AGAIN(decibels) \
    pack.start(effects[i].sound[j], 1, decibels, PAN_MIDDLE, effects[i].rate[j], &effects[i].voice[j], effects[i].reverb, true)

/* The player changed the sound setting: what sounds is stopped, and what lasts begins again in the new way: looped effects, as far as there is room in
   the list, and tracks. A track that is paused is lost.

   BUG (original): with the change to 3D the effects are put at the camera without changing its place to meters, 200 times too far away. They are hardly
   heard until the game sets their place again.
   And with the change from 3D the loops that had a place get reverb, although cpu_class is 0: playEffectPos has set `reverb` without asking for it.
   And after the change to 3D the old sounds, which have no 3D buffer, still fade out. If one of them is a door, ladder, lift or turnstile sound,
   setListener moves it in the same frame, and SoundPack::setPosition calls through buffer_3d, which is NULL: the game crashes. One gets there by
   choosing Dolby in the pause menu while the lift of the building world moves. */
// PC 0x0040f880
void SoundEngine::setOutput(int output)
{
    int i, j, volume, end;

    if (this->output == output) return;

    this->output = output;
    streams.setOutput(output);
    pack.output = output;

    /* The loops are copied behind the end of the list. The old ones fade out; they lose their ctl_id, which goes to the copies. */
    end = n_effects;
    for (i = 0; i < n_effects; i++) {
        if (effects[i].loop && end < EFFECTS) {
            effects[end] = effects[i];
            end++;
            effects[i].ctl_id = -1;
        }
    }
    stopEffects();

    if (output == OUTPUT_3D) {
        sgVec4 unused = { 0 };          /* MATCH: not used */
        float *camera = CameraGetPos();
        float pos[3];
        pos[0] = camera[0];
        pos[1] = -camera[1];
        pos[2] = camera[2];

        for (i = n_effects; i < end; i++) {
            effects[i].is_3d = true;
            effects[i].pos = pos;
            volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            setDistances(&effects[i]);
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] == PART_PLAYS) {
                    if (!no_counter) START_AGAIN_3D(toDecibels(volume), no_time);
                    else START_AGAIN_3D(toDecibels(volume), frames);
                } else if (effects[i].state[j] == PART_FADES_IN) {
                    if (!no_counter) START_AGAIN_3D(fadeDecibels(toDecibels(volume), FADE_STEPS), no_time);
                    else START_AGAIN_3D(fadeDecibels(toDecibels(volume), FADE_STEPS), frames);
                } else if (effects[i].state[j] == PART_FADES_OUT) {
                    if (!no_counter) START_AGAIN_3D(fadeDecibels(toDecibels(volume), effects[i].fade[j]), no_time);
                    else START_AGAIN_3D(fadeDecibels(toDecibels(volume), effects[i].fade[j]), frames);
                }
            }
        }
    } else {
        for (i = n_effects; i < end; i++) {
            effects[i].is_3d = false;
            volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            for (j = 0; j < effects[i].n_parts; j++) {
                effects[i].real_pan[j] = PAN_MIDDLE;
                if (effects[i].state[j] == PART_PLAYS) START_AGAIN(toDecibels(volume));
                else if (effects[i].state[j] == PART_FADES_IN) START_AGAIN(fadeDecibels(toDecibels(volume), FADE_STEPS));
                else if (effects[i].state[j] == PART_FADES_OUT) START_AGAIN(fadeDecibels(toDecibels(volume), effects[i].fade[j]));
            }
        }
    }
    n_effects = end;

    /* the tracks: from their beginning */
    for (i = 0; i < n_tracks; ) {
        if (tracks[i].state != TRACK_PAUSED) {
            streams.close(tracks[i].stream, 0);
            tracks[i].stream = streams.start(tracks[i].number, tracks[i].name, tracks[i].file_id, tracks[i].age);
            streams.setVolume(tracks[i].stream, track_volume[tracks[i].adx_track]);
            streams.setPan(tracks[i].stream, track_pan[tracks[i].adx_track][0], track_pan[tracks[i].adx_track][1]);
            i++;
        } else {
            removeTrack(i, 0);
        }
    }
}

/* Returns 1 if number 35 of the water prison's file mz.sh4 is not playing: the sound of demo 10, the jump through the hole in the floor of a cell. Eileen
   asks before she speaks (EileenEventTalk). */
// PC 0x00410200
int SoundEngine::isMz35Over()
{
    int i;

    for (i = 0; i < n_tracks; i++) {
        if (tracks[i].number == PIECE_MZ(35)) break;
    }
    return i == n_tracks;
}

// PC 0x00410230
void SoundEngine::freeSeq()
{
    stopSeq();
    pack.freeSeq();
}

/* The computer has no sound (soundOff). Never called in this program: see the head. */
// PC 0x00410250
void SoundEngine::turnOff() { pretended[0] = pretended[1] = is_on = 0; }

/* For these an earlier one with the same number fades out when a new one begins (stopSame), and faster than others, in ten frames. They are steps, shots
   and what comes in quick succession. */
// PC 0x00410270
bool SoundEngine::fadesQuickly(int number)
{
    if (IS_HENRY_STEP(number) || IS_WEAPON_HIT(number) || IS_EILEEN_STEP(number) ||
        (number >= SE_KABE_APPEAR && number <= SE_KABE_DAMAGE) || IS_SCRATCH_JERK(number) || IS_NURSE_ATTACK(number) || number == SE_SELECT ||
        IS_ENEMY_STEP(number) || number == SE_CRAWL || number == SE_PISTOL || number == SE_REVOLVER || IS_BUZZ_HURT(number) ||
        number == SE_EILEEN_GUN)
        return true;
    return false;
}

/* Before a new effect begins: earlier ones with its number fade out, if fadesQuickly says so.

   BUG (original), hardly to be noticed: fade[] is not set to 0 as in STOP_PARTS, and nothing sets it when such an effect begins. It is left over from the
   effect that had this place in the list before. If that one had faded out, it is 2 * FADE_STEPS, and fadeOut leaves the part alone: it sounds to its end. */
// PC 0x00410320
void SoundEngine::stopSame(int number)
{
    int i, j;

    if (!fadesQuickly(number)) return;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].number != number) continue;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS || effects[i].state[j] == PART_FADES_IN) effects[i].state[j] = PART_FADES_OUT;
            else if (effects[i].state[j] == PART_WAITS) effects[i].state[j] = PART_OVER;
        }
    }
}

/* SE_FALL_WATER sounds from up to four pipes at once; without 3D sound only the loudest is heard. Returns the volume for effect i: `volume`, or 0 when
   another is louder. What it would have is then kept in wanted_volume, for the comparison with the others. */
// PC 0x004103b0
int SoundEngine::onlyLoudest(int i, int volume)
{
    int k, v;
    int louder = 0;

    for (k = 0; k < n_effects; k++) {
        if (k == i || effects[k].number != SE_FALL_WATER) continue;
        v = effects[k].volume;
        if (v <= 0) v = effects[k].wanted_volume;
        if (v > volume || (v == volume && k < i)) louder++;
    }

    if (louder >= 1) {
        effects[i].wanted_volume = volume;
        return 0;
    }
    return volume;
}

/* Once a frame: a part that fades out is over after 15 frames; the radio's noise at once, for the others see fadesQuickly and fadesSlowly.
   2 * FADE_STEPS in fade[] marks one that is over. */
// PC 0x00410420
void SoundEngine::fadeOut()
{
    int i, j, fade, volume;

    for (i = 0; i < n_effects; i++) {
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].paused || effects[i].state[j] != PART_FADES_OUT || effects[i].fade[j] == 2 * FADE_STEPS) continue;

            if (effects[i].number == SE_RADIO_NOISE) effects[i].fade[j] = FADE_STEPS;
            else if (fadesQuickly(effects[i].number)) effects[i].fade[j] += 6;
            else if (fadesSlowly(effects[i].number)) effects[i].fade[j]++;
            else effects[i].fade[j] += 4;
            if (effects[i].fade[j] > FADE_STEPS) effects[i].fade[j] = FADE_STEPS;
            fade = effects[i].fade[j];

            if (fade == FADE_STEPS) {
                pack.stop(effects[i].voice[j]);
                effects[i].state[j] = PART_OVER;
                effects[i].fade[j] = 2 * FADE_STEPS;
                continue;
            }

            if (effects[i].loop == 1) volume = channel_volume[effects[i].channel] * effects[i].base_volume * effects[i].volume / 127 / 127;
            else volume = effects[i].base_volume * effects[i].volume / 127;
            if (effects[i].is_3d) {
                if (!no_counter) pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), fade), effects[i].pos, no_time);
                else pack.setVolumePosition(effects[i].voice[j], fadeDecibels(toDecibels(volume), fade), effects[i].pos, frames);
            } else {
                pack.setVolume(effects[i].voice[j], fadeDecibels(toDecibels(volume), fade), effects[i].real_pan[j]);
            }
        }
    }
}

/* Once a frame (sdVSync), also during a pause. */
// PC 0x00410700
void SoundEngine::exec()
{
    int i, j, result, a, b;
    bool over;
    LARGE_INTEGER now;
    float seconds;
    int runs[ADX_TRACKS];               /* 0: no track, 1: it plays, 2: it is paused or has not begun */

    /* without sound a track counts as playing for ten seconds (getTrackState) */
    if (!is_on) {
        for (i = 0; i < ADX_TRACKS; i++) {
            if (pretended[i] > 0) {
                pretended[i]++;
                if (pretended[i] == 300) pretended[i] = 0;
            }
        }
        return;
    }

    if (output == OUTPUT_3D) pcSoundSetListener();
    if (cpu_class > 1) pcSoundSetReverbStage();
    if (no_counter) frames.QuadPart++;
    GET_TIME(now);

    /* Never done, as no track is `timed`: every ten seconds the track's time is compared with the frames that were drawn. If the game has fallen behind
       by more than seven frames, the track waits for it. */
    for (i = 0; i < n_tracks; i++) {
        if (!tracks[i].timed || !tracks[i].runs) continue;

        tracks[i].frames++;
        if (tracks[i].wait > 0) {
            tracks[i].wait--;
            if (tracks[i].wait == 0) goOnTrack(i);
        } else if (tracks[i].frames % 300 == 0) {
            seconds = (float)(now.QuadPart - tracks[i].since.QuadPart) / ticks_per_second.QuadPart + tracks[i].seconds;
            if (30.0f * seconds > tracks[i].frames + 7) {
                tracks[i].wait = (int)(seconds * -30.0f);
                tracks[i].wait = -tracks[i].frames - tracks[i].wait;
                holdTrack(i);
            }
            tracks[i].frames = 0;
            tracks[i].seconds = 0.0f;
            GET_TIME(tracks[i].since);
        }
    }

    /* how long each track has been playing: counts while it plays, stands still in a pause, and is 0 without a track */
    for (i = 0; i < 2; i++) runs[i] = 0;
    for (i = 0; i < n_tracks; i++) {
        if (tracks[i].state == TRACK_PLAYS) runs[tracks[i].adx_track] = 1;
        else runs[tracks[i].adx_track] = 2;
    }
    for (i = 0; i < ADX_TRACKS; i++) {
        if (runs[i] == 1) track_time[i]++;
        else if (runs[i] == 0) track_time[i] = 0;
    }

    /* The forest has music and a noise that play together, both number 33 of their files: the music is put first in the list, so that it is
       handled first. */
    if (stage == GAME_STAGE_FOREST) {
        a = -1;
        b = -1;
        for (i = 0; i < n_tracks; i++) {
            if (tracks[i].number == PIECE_FOREST_NOISE) a = i;
            else if (tracks[i].number == PIECE_FOREST_MUSIC) b = i;
        }
        if (a >= 0 && b >= 0 && a < b) {
            SoundTrack track = tracks[a];
            tracks[a] = tracks[b];
            tracks[b] = track;
        }
    }

    /* Decode what has been read, and order the next reading. A track at its end is taken off the list. (process never returns -1.) */
    for (i = 0; i < n_tracks; ) {
        result = streams.checkBlock(tracks[i].stream);
        if (result != STREAM_ENDED) {
            result = streams.process(tracks[i].stream);
            if (result == 0) {
                streams.readNext(tracks[i].stream);
                i++;
                continue;
            }
        }
        if (result == STREAM_ENDED) removeTrack(i, 1);
        else if (result != -1) i++;
        else removeTrack(i, 0);
    }

    /* What is decoded goes to DirectSound. (play always returns 0, so no track ends here.) */
    for (i = 0; i < n_tracks; ) {
        if (tracks[i].state == TRACK_PLAYS) {
            result = streams.play(tracks[i].stream);
            if (result == -1) {
                removeTrack(i, 0);
                continue;
            } else if (result == 1) {
                removeTrack(i, 1);
                continue;
            }
        }
        i++;
    }

    fadeIn();
    startWaiting();
    fadeOut();

    /* Fill up the buffers of the effects. One whose parts are all over is taken off the list. PART_5 is never set: such a part would begin again. */
    for (i = 0; i < n_effects; ) {
        over = true;
        for (j = 0; j < effects[i].n_parts; j++) {
            if (effects[i].state[j] == PART_PLAYS || effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN || effects[i].state[j] == PART_5) {
                if (pack.update(effects[i].voice[j], IS_SEQ(effects[i].number)) == 0) {
                    if (effects[i].state[j] != PART_5) {
                        effects[i].state[j] = PART_OVER;
                        continue;
                    }
                    effects[i].state[j] = PART_WAITS;
                }
                over = false;
            } else if (effects[i].state[j] == PART_WAITS) {
                over = false;
            }
        }
        if (over) removeEffect(i);
        else i++;
    }

    /* see setChannelVolume */
    if (quiet_scene == 1) {
        for (i = 0; i < n_effects; i++) {
            if (effects[i].number == SE_SLUICE) break;
        }
        if (i == n_effects) quiet_scene = 0;
    }
}

/* the place of an effect that goes with the player or the camera, in meters */
#define PLACE_AT_PLAYER(pos) \
    sgVec4 player; \
    PlayerGetPos(player, 0); \
    pos.x = player[0] * TO_METERS; \
    pos.y = player[1] * -TO_METERS; \
    pos.z = player[2] * TO_METERS
#define CAMERA_START(pos) \
    sgMat4 m; \
    float x, y, z, r; \
    float *camera = CameraGetPos(); \
    pos.x = camera[0] * TO_METERS; \
    pos.y = camera[1] * -TO_METERS; \
    pos.z = camera[2] * TO_METERS; \
    sfCameraGetWorldViewMatrix(m)
#define PLACE_BEFORE_CAMERA(pos)            /* two meters before it */ \
    CAMERA_START(pos); \
    x = m[0][2]; \
    y = -m[1][2]; \
    z = m[2][2]; \
    r = 1.0f / sqrtf(x * x + y * y + z * z); \
    pos.x = pos.x + x * r * 2.0f; \
    pos.y = pos.y + y * r * 2.0f; \
    pos.z = pos.z + z * r * 2.0f
#define PLACE_BEHIND_CAMERA(pos)            /* three and a half meters behind it. MATCH: y before x */ \
    CAMERA_START(pos); \
    y = -m[1][2]; \
    x = m[0][2]; \
    z = m[2][2]; \
    r = 1.0f / sqrtf(x * x + y * y + z * z); \
    pos.x = pos.x - x * r * 3.5f; \
    pos.y = pos.y - y * r * 3.5f; \
    pos.z = pos.z - z * r * 3.5f

/* The volume, 0..127, and pan of an effect, found as in SET_EFFECT_POS. With 3D sound an effect that goes with Henry or the camera is also put at the
   place where they are now; the pan does not count then. */
#define SET_EFFECT_VOLUME(field, value, setPos) \
    int i, j; \
    for (i = 0; i < n_effects; i++) { \
        if (effects[i].field != (value)) continue; \
        if (output == OUTPUT_3D) { \
            D3DXVECTOR3 pos; \
            if (effects[i].follows == AT_PLAYER) { \
                PLACE_AT_PLAYER(pos); \
                setPos(value, volume, pos); \
                return; \
            } else if (effects[i].follows == BEFORE_CAMERA) { \
                PLACE_BEFORE_CAMERA(pos); \
                setPos(value, volume, pos); \
                return; \
            } else if (effects[i].follows == BEHIND_CAMERA) { \
                PLACE_BEHIND_CAMERA(pos); \
                setPos(value, volume, pos); \
                return; \
            } \
        } \
        \
        if (effects[i].number == SE_FALL_WATER) volume = onlyLoudest(i, volume); \
        effects[i].volume = volume; \
        if (effects[i].loop == 1) volume = channel_volume[effects[i].channel] * effects[i].base_volume * volume / 127 / 127; \
        else volume = effects[i].base_volume * volume / 127; \
        \
        for (j = 0; j < effects[i].n_parts; j++) { \
            effects[i].real_pan[j] = effects[i].pan[j] + pan - 64; \
            if (effects[i].real_pan[j] < 0) effects[i].real_pan[j] = 0; \
            else if (effects[i].real_pan[j] > 127) effects[i].real_pan[j] = 127; \
            if (effects[i].state[j] == PART_PLAYS) \
                pack.setVolume(effects[i].voice[j], toDecibels(volume), effects[i].real_pan[j]); \
            else if (effects[i].state[j] == PART_FADES_OUT || effects[i].state[j] == PART_FADES_IN) \
                pack.setVolume(effects[i].voice[j], fadeDecibels(toDecibels(volume), effects[i].fade[j]), effects[i].real_pan[j]); \
        } \
    }

/* Returns the track's place in the list, or -1 if the list is full. */
inline int SoundEngine::addTrack(SoundTrack &track)
{
    if (n_tracks >= TRACKS) return -1;
    tracks[n_tracks] = track;
    n_tracks++;
    return n_tracks - 1;
}

/* plays: 1 it begins at once, 0 the track is paused and waits for setPause. */
// PC 0x004116f0
void SoundEngine::startTrack(int adx_track, int part, int file_id, int plays)
{
    int i, n;
    SoundTrack *t;
    SoundTrack track = { 0 };

    if (!makeTrack(adx_track, part, file_id, &track)) return;
    n = addTrack(track);
    if (n == -1) return;

    /* The cassette in room 302 (SD_CASSETTE in msg_ev_3ldk0.c) silences the radio's noise. But while the radio's event runs, it sets that volume again in
       every frame (ev_radio_sound_exec). */
    if (track.number == PIECE_CASSETTE) {
        for (i = 0; i < n_effects; i++) {
            if (effects[i].number != SE_RADIO_NOISE) continue;
            if (effects[i].is_3d) setEffectPos(SE_RADIO_NOISE, 0, effects[i].pos);
            else setEffectVolume(SE_RADIO_NOISE, 0, effects[i].real_pan[0]);
        }
    }

    /* `timed` would keep the track in time with the picture. It is 0 for all, so nothing of that is ever done. MATCH: through a pointer */
    t = &tracks[n];
    t->timed = 0;
    if (tracks[n].timed && plays == 1) {
        tracks[n].runs = 1;
        tracks[n].counting = 1;
        GET_TIME(tracks[n].since);
    }

    tracks[n].state = plays;                    /* TRACK_PLAYS or TRACK_NEW */
    tracks[n].stream = streams.start(tracks[n].number, tracks[n].name, tracks[n].file_id, tracks[n].age);
    streams.setVolume(tracks[n].stream, track_volume[tracks[n].adx_track]);
    streams.setPan(tracks[n].stream, track_pan[tracks[n].adx_track][0], track_pan[tracks[n].adx_track][1]);
}

/* The game wants this piece on this track. If it is there already, it goes on; else it takes the place of what is there. It is not played on both tracks
   at once: it ends on the other one. (A piece that findTwin has changed would not be recognized here.) */
// PC 0x004118f0
void SoundEngine::playTrack(int adx_track, int part, int file_id)
{
    int i = 0;

    if (!is_on) {
        pretended[adx_track] = 1;
        return;
    }

    while (i < n_tracks) {
        if (tracks[i].adx_track == adx_track) {
            if (tracks[i].part == part && tracks[i].file_id == file_id) return;
            removeTrack(i, 0);
        } else if (tracks[i].part == part && tracks[i].file_id == file_id) {
            removeTrack(i, 0);
        } else {
            i++;
        }
    }

    startTrack(adx_track, part, file_id, 1 - track_pause[adx_track]);
}

/* Loops go on when they are asked for again, except these four, of which there may be several. A single effect is started once more, beside the one that
   sounds unless stopSame ends that; only SE_CURSE_3LDK goes on. */
#define GOES_ON(number, loop) \
    (((loop) == 1 && (number) != SE_HYENA_STRUGGLE && (number) != SE_WHEEL_ROLL && (number) != SE_CHAINSAW_ATTACK && (number) != SE_FALL_WATER) || \
     ((loop) != 1 && (number) == SE_CURSE_3LDK))

/* Plays an effect at a place. If the same one plays already and GOES_ON says so, that one gets the new volume and place, and its ctl_id is returned; else
   PLAY_NEW or PLAY_FAILED. channel: always CHANNEL_OF_EFFECT from the game. bend and overwrite are not used. */
// PC 0x004119a0
int SoundEngine::playEffectPos(int number, int channel, int ctl_id, int volume, D3DXVECTOR3 pos, int bend, int loop, int overwrite)
{
    int i, j, own_channel;

    stopSame(number);
    own_channel = makeEffect(number, &effects[n_effects]);
    if (own_channel == -1) return PLAY_FAILED;

    if (GOES_ON(number, loop)) {
        for (i = 0; i < n_effects; i++) {
            if (effects[i].number == number && (effects[i].state[0] != PART_FADES_OUT || effects[i].fade[0] != 2 * FADE_STEPS)) {
                for (j = 0; j < effects[i].n_parts; j++) {
                    if (effects[i].state[j] == PART_FADES_OUT) effects[i].state[j] = PART_PLAYS;
                }
                if (!effects[i].is_3d) setEffectVolume(number, volume, PAN_MIDDLE);
                else setEffectPos(number, volume, pos);
                return effects[i].ctl_id;
            }
        }
    }

    effects[n_effects].reverb = true;           /* not asked for by start3D; see setOutput */
    if (channel == CHANNEL_OF_EFFECT) effects[n_effects].channel = own_channel;
    else effects[n_effects].channel = channel;
    effects[n_effects].number = number;
    effects[n_effects].ctl_id = ctl_id;
    for (i = 0; i < effects[n_effects].n_parts; i++) effects[n_effects].real_pan[i] = PAN_MIDDLE;
    setDistances(&effects[n_effects]);
    effects[n_effects].is_3d = true;
    effects[n_effects].pos = pos;
    effects[n_effects].loop = loop;
    effects[n_effects].volume = volume;
    effects[n_effects].paused = 0;

    if (effects[n_effects].loop == 1) volume = channel_volume[effects[n_effects].channel] * effects[n_effects].base_volume * volume / 127 / 127;
    else volume = effects[n_effects].base_volume * volume / 127;

    /* An effect of one part without delay begins at once, the others are left to startWaiting. The radio's noise and those of fadesSlowly have two parts
       each, so of the three branches only the last is ever reached. */
    if (effects[n_effects].n_parts == 1 && effects[n_effects].delay[0] == 0) {
        if (effects[n_effects].number == SE_RADIO_NOISE) {
            effects[n_effects].state[0] = PART_PLAYS;
            if (!no_counter) {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, toDecibels(volume), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, no_time, true))) return PLAY_FAILED;
            } else {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, toDecibels(volume), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, frames, true))) return PLAY_FAILED;
            }
        } else if (fadesSlowly(effects[n_effects].number)) {
            effects[n_effects].state[0] = PART_FADES_IN;
            effects[n_effects].fade[0] = FADE_STEPS;
            if (!no_counter) {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, fadeDecibels(toDecibels(volume), FADE_STEPS), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, no_time, true))) return PLAY_FAILED;
            } else {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, fadeDecibels(toDecibels(volume), FADE_STEPS), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, frames, true))) return PLAY_FAILED;
            }
        } else {
            effects[n_effects].state[0] = PART_PLAYS;
            if (!no_counter) {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, toDecibels(volume), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, no_time, true))) return PLAY_FAILED;
            } else {
                if (FAILED(pack.start3D(effects[n_effects].sound[0], loop, toDecibels(volume), pos, effects[n_effects].rate[0],
                                         &effects[n_effects].voice[0], effects[n_effects].distances, frames, true))) return PLAY_FAILED;
            }
        }
    } else {
        for (i = 0; i < effects[n_effects].n_parts; i++) effects[n_effects].state[i] = PART_WAITS;
    }

    n_effects++;
    return PLAY_NEW;
}

/* The sequence: SEQ_WATER to SEQ_SUBWAY, if the stage's seq?.pac is the right one. It only comes into the list here, silent; its parts begin with
   setSeqPartVolume. channel is not used. Returns the same as playEffectPos. */
// PC 0x00412000
int SoundEngine::playSeq(int number, int channel, int ctl_id, int volume)
{
    int i, j;

    for (i = 0; i < n_effects; i++) {
        if (effects[i].number == number) {
            for (j = 0; j < effects[i].n_parts; j++) {
                if (effects[i].state[j] == PART_FADES_OUT) effects[i].state[j] = PART_PLAYS;
            }
            setEffectVolume(number, volume, PAN_MIDDLE);
            return effects[i].ctl_id;
        }
    }

    if (n_effects >= EFFECTS) return PLAY_FAILED;
    if (number == SEQ_WATER && seq_pack == SEQ_PACK_WATER) effects[n_effects].n_parts = 6;
    else if ((number == SEQ_HOME || number == SEQ_PAST_HOME) && seq_pack == SEQ_PACK_HOME) effects[n_effects].n_parts = 4;
    else if (number == SEQ_HOSPITAL && seq_pack == SEQ_PACK_HOSPITAL) effects[n_effects].n_parts = 5;
    else if (number == SEQ_FOREST && seq_pack == SEQ_PACK_FOREST) effects[n_effects].n_parts = 3;
    else if (number == SEQ_BUILDING && seq_pack == SEQ_PACK_BUILDING) effects[n_effects].n_parts = 4;
    else if (number == SEQ_SUBWAY && seq_pack == SEQ_PACK_SUBWAY) effects[n_effects].n_parts = 6;
    else return PLAY_FAILED;

    effects[n_effects].reverb = false;
    effects[n_effects].time = 0;
    for (i = 0; i < effects[n_effects].n_parts; i++) {
        effects[n_effects].sound[i] = i;
        effects[n_effects].pan[i] = 64;
        effects[n_effects].real_pan[i] = PAN_MIDDLE;
        effects[n_effects].delay[i] = 0;
        effects[n_effects].rate[i] = 0;
    }
    effects[n_effects].base_volume = 127;
    effects[n_effects].follows = AT_PLACE;
    effects[n_effects].channel = CHANNEL_SEQ;
    effects[n_effects].number = number;
    effects[n_effects].ctl_id = ctl_id;
    effects[n_effects].is_3d = false;
    effects[n_effects].loop = 1;
    effects[n_effects].volume = volume;
    effects[n_effects].paused = 0;
    for (i = 0; i < effects[n_effects].n_parts; i++) effects[n_effects].state[i] = PART_WAITS;
    n_effects++;
    return PLAY_NEW;
}

// PC 0x00412340
void SoundEngine::setStage(int stage)
{
    this->stage = stage;
    loadSeq();
}

/* Plays an effect without a place, or puts it, with 3D sound, where makeEffect says. The effects that have a place are called with one only if the sound
   is 3D (sfSePosCallEx); else they come in here too, with reverb 1 and the pan and volume worked out by the game. Returns the same as playEffectPos. */
// PC 0x00412360
int SoundEngine::playEffect(int number, int channel, int ctl_id, int volume, int pan, int bend, int loop, int overwrite, int reverb)
{
    int i, j, own_channel;

    stopSame(number);
    own_channel = makeEffect(number, &effects[n_effects]);
    if (own_channel == -1) return PLAY_FAILED;

    /* a wooden door that opens cuts off voice 30214: Jasper, in the forest (VOICE_027 in ev_forest0_etc.c) */
    if (number == SE_WOOD_DOOR_OPEN) {
        for (i = 0; i < n_tracks; ) {
            if (tracks[i].part == FILE_BGM && tracks[i].file_id == 214) removeTrack(i, 0);
            else i++;
        }
    }

    if (output == OUTPUT_3D) {
        D3DXVECTOR3 pos;

        if (effects[n_effects].follows == AT_PLAYER) {
            PLACE_AT_PLAYER(pos);
            return playEffectPos(number, channel, ctl_id, volume, pos, bend, loop, overwrite);
        } else if (effects[n_effects].follows == BEFORE_CAMERA) {
            PLACE_BEFORE_CAMERA(pos);
            return playEffectPos(number, channel, ctl_id, volume, pos, bend, loop, overwrite);
        } else if (effects[n_effects].follows == BEHIND_CAMERA) {
            PLACE_BEHIND_CAMERA(pos);
            return playEffectPos(number, channel, ctl_id, volume, pos, bend, loop, overwrite);
        }
    }

    if (GOES_ON(number, loop)) {
        for (i = 0; i < n_effects; i++) {
            if (effects[i].number == number && (effects[i].state[0] != PART_FADES_OUT || effects[i].fade[0] != 2 * FADE_STEPS)) {
                for (j = 0; j < effects[i].n_parts; j++) {
                    if (effects[i].state[j] == PART_FADES_OUT) effects[i].state[j] = PART_PLAYS;
                }
                setEffectVolume(number, volume, pan);
                return effects[i].ctl_id;
            }
        }
    }

    if (cpu_class > 1 && (reverb || effects[n_effects].follows > 0)) effects[n_effects].reverb = true;
    else effects[n_effects].reverb = false;
    if (channel == CHANNEL_OF_EFFECT) effects[n_effects].channel = own_channel;
    else effects[n_effects].channel = channel;
    effects[n_effects].number = number;
    effects[n_effects].ctl_id = ctl_id;
    for (i = 0; i < effects[n_effects].n_parts; i++) {
        effects[n_effects].real_pan[i] = effects[n_effects].pan[i] + pan - 64;
        if (effects[n_effects].real_pan[i] < 0) effects[n_effects].real_pan[i] = 0;
        else if (effects[n_effects].real_pan[i] > 127) effects[n_effects].real_pan[i] = 127;
    }
    effects[n_effects].is_3d = false;
    effects[n_effects].loop = loop;
    effects[n_effects].volume = volume;
    effects[n_effects].paused = 0;

    if (effects[n_effects].loop == 1) volume = channel_volume[effects[n_effects].channel] * effects[n_effects].base_volume * volume / 127 / 127;
    else volume = effects[n_effects].base_volume * volume / 127;

    /* An effect of one part without delay begins at once, the others are left to startWaiting. The radio's noise and those of fadesSlowly have two parts
       each, so of the three branches only the last is ever reached. */
    if (effects[n_effects].n_parts == 1 && effects[n_effects].delay[0] == 0) {
        if (effects[n_effects].number == SE_RADIO_NOISE) {
            effects[n_effects].state[0] = PART_PLAYS;
            if (FAILED(pack.start(effects[n_effects].sound[0], loop, toDecibels(volume), effects[n_effects].real_pan[0], effects[n_effects].rate[0],
                                &effects[n_effects].voice[0], effects[n_effects].reverb, true))) return PLAY_FAILED;
        } else if (fadesSlowly(effects[n_effects].number)) {
            effects[n_effects].state[0] = PART_FADES_IN;
            effects[n_effects].fade[0] = FADE_STEPS;
            if (FAILED(pack.start(effects[n_effects].sound[0], loop, fadeDecibels(toDecibels(volume), FADE_STEPS), effects[n_effects].real_pan[0],
                                effects[n_effects].rate[0], &effects[n_effects].voice[0], effects[n_effects].reverb, true))) return PLAY_FAILED;
        } else {
            effects[n_effects].state[0] = PART_PLAYS;
            if (FAILED(pack.start(effects[n_effects].sound[0], loop, toDecibels(volume), effects[n_effects].real_pan[0], effects[n_effects].rate[0],
                                &effects[n_effects].voice[0], effects[n_effects].reverb, true))) return PLAY_FAILED;
        }
    } else {
        for (i = 0; i < effects[n_effects].n_parts; i++) effects[n_effects].state[i] = PART_WAITS;
    }

    n_effects++;
    return PLAY_NEW;
}

// PC 0x00410c00
void SoundEngine::setEffectVolume(int number, int volume, int pan)
{
    SET_EFFECT_VOLUME(number, number, setEffectPos)
}

// PC 0x00411060
void SoundEngine::setEffectVolumeCtl(int ctl_id, int volume, int pan)
{
    SET_EFFECT_VOLUME(ctl_id, ctl_id, setEffectPosCtl)
}

/* Loads the seq?.pac of the stage, unless it is there already; HOME and PAST_HOME share one. The other stages have none, and then
   the last one stays in memory. */
// PC 0x004114d0
void SoundEngine::loadSeq()
{
    bool loaded;

    if (stage < GAME_STAGE_SUBWAY || stage > GAME_STAGE_PAST_HOME) return;
    if (stage == GAME_STAGE_WATER && seq_pack != SEQ_PACK_WATER) {
        freeSeq();
        seq_pack = SEQ_PACK_WATER;
        loaded = pack.loadSeq(seq_pack);
    } else if ((stage == GAME_STAGE_HOME || stage == GAME_STAGE_PAST_HOME) && seq_pack != SEQ_PACK_HOME) {
        freeSeq();
        seq_pack = SEQ_PACK_HOME;
        loaded = pack.loadSeq(seq_pack);
    } else if (stage == GAME_STAGE_HOSPITAL && seq_pack != SEQ_PACK_HOSPITAL) {
        freeSeq();
        seq_pack = SEQ_PACK_HOSPITAL;
        loaded = pack.loadSeq(seq_pack);
    } else if (stage == GAME_STAGE_FOREST && seq_pack != SEQ_PACK_FOREST) {
        freeSeq();
        seq_pack = SEQ_PACK_FOREST;
        loaded = pack.loadSeq(seq_pack);
    } else if (stage == GAME_STAGE_BUILDING && seq_pack != SEQ_PACK_BUILDING) {
        freeSeq();
        seq_pack = SEQ_PACK_BUILDING;
        loaded = pack.loadSeq(seq_pack);
    } else if (stage == GAME_STAGE_SUBWAY && seq_pack != SEQ_PACK_SUBWAY) {
        freeSeq();
        seq_pack = SEQ_PACK_SUBWAY;
        loaded = pack.loadSeq(seq_pack);
    } else {
        return;
    }

    if (!loaded) sysError();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
