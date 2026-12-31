/* pc/sound/sound.cpp: the door to the PC's sound engine. The game's sound files (src/sh4/sys/sound) call these functions where the PS2 version gave
   orders to its sound processor; each hands over to the one SoundEngine (sound_engine.cpp).

   Common parameters:
   - track: one of the two tracks for music, long noises, voices and demos.
   - no: the effect's number, as in the game's lists (SE_...).
   - ctl_id: the number of a single sounding effect, given out by sd_trg.c. 0: all effects with that `no`.
   - id: the PS2's sound bank; here a channel, a group of effects with a volume of its own (CHANNEL_...). CHANNEL_SEQ has functions of its own in
     the engine. The game always plays with CHANNEL_OF_EFFECT: the engine chooses the channel.
   - vol: 0 to 127. pan: 0 to 127, PAN_MIDDLE is the middle; but in pcStreamSetPan -15 to 15 (SoundStreams::setPan).
   Where a function does not ask sound_on, the engine itself knows what to do without sound. */
#include "pc_sound.h"
extern "C" {
#include "enemy.h"
#include "game_camera.h"
#include "sys_sound.h"
}

/* ORDER: do not rename or move them. */
int sound_on = 1;                               /* 0 after soundOff; it never comes on again */
static int paused_before[ADX_TRACKS];           /* pcSoundPause: 1: the track was paused already */
SoundEngine sound_engine;

extern "C" {

/* The computer has no sound device. Only checkSpec (main.c) calls it, and in the GOG build that no longer looks. */
// PC 0x0040b9d0
void soundOff(void)
{
    sound_on = 0;
    sound_engine.turnOff();
}

/* These two stand around the wait screen (pcMessageUpdate), which never comes; nothing else calls them. The ordinary pause does not use them. */
// PC 0x0040b9f0
void pcSoundPause(void)
{
    if (sound_on) {
        for (int i = 0; i < ADX_TRACKS; i++) {
            paused_before[i] = sound_engine.getPause(i);
            if (!paused_before[i]) sound_engine.setPause(i, 1);
        }
        sound_engine.pauseEffects();
    }
}

// PC 0x0040ba40
void pcSoundResume(void)
{
    if (sound_on) {
        for (int i = 0; i < ADX_TRACKS; i++) {
            if (!paused_before[i]) sound_engine.setPause(i, 0);
        }
        sound_engine.resumeEffects();
        sdTrgPlay(CHANNEL_GENERAL, SE_DECISION, (int)(sdGetMenuMaster() * sfGetSeMaster() * 126.0f), PAN_MIDDLE, 0, 1);
    }
}

// PC 0x0040bab0
void pcSoundOpen(void) { if (sound_on) sound_engine.openDevice(); }
// PC 0x0040bad0
void pcSoundStart(void) { sound_engine.start(); }

/* ---------------------------------------------------------------- the two tracks for music, long noises, voices and demos */

// PC 0x0040bae0
void pcStreamPlay(int track, int part_id, int afs_num) { sound_engine.playTrack(track, part_id, afs_num); }
// PC 0x0040bb00
void pcStreamStop(int track) { sound_engine.stopTrack(track); }
// PC 0x0040bb10
void pcStreamPause(int track, int pause) { sound_engine.setPause(track, pause); }
/* volume: tenths of a decibel, 0 the loudest */
// PC 0x0040bb30
void pcStreamSetVolume(int track, int volume) { if (sound_on) sound_engine.setTrackVolume(track, volume); }
// PC 0x0040bb50
void pcStreamSetPan(int track, int ch, int pan) { if (sound_on) sound_engine.setTrackPan(track, ch, pan); }
// PC 0x0040bb80
int pcStreamGetStat(int track) { return sound_engine.getTrackState(track); }
// PC 0x0040bb90
int pcStreamGetTime(int track) { return sound_engine.getTrackTime(track); }

/* ---------------------------------------------------------------- the effects */

/* The three ways to play an effect. They return PLAY_NEW, PLAY_FAILED, or else the ctl_id of the same effect that is playing already and
   goes on with the new volume. The engine does not use bend and overwrite.
   pcTrgPlay: with a fixed volume and pan. Only this one can start the music of seq?.pac. */
// PC 0x0040bba0
int pcTrgPlay(int no, int id, int ctl_id, int vol, int pan, int bend, int loop, int overwrite)
{
    if (!sound_on) return PLAY_FAILED;
    if (IS_SEQ(no)) return sound_engine.playSeq(no, id, ctl_id, vol);
    return sound_engine.playEffect(no, id, ctl_id, vol, pan, bend, loop, overwrite, 0);
}

/* The same for an effect at a place, when the sound is not 3D: the caller has worked out volume and pan. It gets reverb, if cpu_class allows that. */
// PC 0x0040bc10
int pcTrgPlayPan(int no, int id, int ctl_id, int vol, int pan, int bend, int loop, int overwrite)
{
    if (!sound_on) return PLAY_FAILED;
    return sound_engine.playEffect(no, id, ctl_id, vol, pan, bend, loop, overwrite, 1);
}

/* An effect at a place, for 3D sound. DirectSound counts in meters, and y points up. */
// PC 0x0040bc60
int pcTrgPlayPos(int no, int id, int ctl_id, int vol, PcVec3 pos, int bend, int loop, int overwrite)
{
    if (!sound_on) return PLAY_FAILED;
    pos.x *= TO_METERS;
    pos.y *= -TO_METERS;
    pos.z *= TO_METERS;
    return sound_engine.playEffectPos(no, id, ctl_id, vol, (D3DXVECTOR3 &)pos, bend, loop, overwrite);
}

// PC 0x0040bce0
int pcSoundIs3D(void) { return sound_engine.output == OUTPUT_3D; }

// PC 0x0040bcf0
void pcTrgStop(int id, int no, int ctl_id)
{
    if (sound_on) {
        if (ctl_id == 0) sound_engine.stopEffect(no);
        else sound_engine.stopEffectCtl(ctl_id);
    }
}

/* all effects of a channel */
// PC 0x0040bd20
void pcTrgStopVab(int id)
{
    if (sound_on) {
        if (id == CHANNEL_SEQ) sound_engine.stopSeq();
        else sound_engine.stopChannel(id);
    }
}

// PC 0x0040bd50
void pcTrgStopLoop(int id)
{
    if (sound_on) {
        if (id == CHANNEL_SEQ) sound_engine.stopSeq();
        else sound_engine.stopChannelLoops(id);
    }
}

// PC 0x0040bd80
void pcTrgStopLoopAll(void) { if (sound_on) sound_engine.stopLoops(); }
/* Stops the effects, before the Direct3D device is reset (d3d_device.c) and when a film starts (movie.cpp). Loops stay, and
   the music of seq?.pac begins again. */
// PC 0x0040bda0
void soundStopForDevice(void) { if (sound_on) sound_engine.stopForDevice(); }

// PC 0x0040bdc0
void pcTrgStopAll(void)
{
    if (sound_on) {
        sound_engine.stopSeq();
        sound_engine.stopEffects();
    }
}

// PC 0x0040bde0
void pcTrgSetVol(int id, int no, int ctl_id, int vol, int pan)
{
    if (sound_on) {
        if (ctl_id == 0) sound_engine.setEffectVolume(no, vol, pan);
        else sound_engine.setEffectVolumeCtl(ctl_id, vol, pan);
    }
}

// PC 0x0040be30
void pcTrgSetVolPos(int id, int no, int ctl_id, int vol, PcVec3 pos)
{
    if (sound_on) {
        pos.x *= TO_METERS;
        pos.y *= -TO_METERS;
        pos.z *= TO_METERS;
        if (ctl_id == 0) sound_engine.setEffectPos(no, vol, (D3DXVECTOR3 &)pos);
        else sound_engine.setEffectPosCtl(ctl_id, vol, (D3DXVECTOR3 &)pos);
    }
}

/* the volume of a channel */
// PC 0x0040bed0
void pcTrgSetVolVab(int id, int vol)
{
    if (sound_on) {
        if (id == CHANNEL_SEQ) sound_engine.setSeqVolume(vol);
        else sound_engine.setChannelVolume(id, vol);
    }
}

/* The volume of one part of the music in seq?.pac; chan counts the parts from 1. */
// PC 0x0040bf10
void pcTrgSetMidiVol(int id, int no, int ctl_id, int chan, int vol)
{
    if (sound_on) {
        if (ctl_id == 0) sound_engine.setSeqPartVolume(no, chan, vol);
        else sound_engine.setSeqPartVolumeCtl(ctl_id, chan, vol);
    }
}

/* ---------------------------------------------------------------- the engine as a whole */

/* the file with the stage's demos and their sound */
// PC 0x0040bf60
void pcStreamSetFile(char *name) { sound_engine.setStageFile(name); }
// PC 0x0040bf70
void pcSoundStageLoad(int stage) { if (sound_on) sound_engine.setStage(stage); }
// PC 0x0040bf90
void pcSoundSetReverbStage(void) { if (sound_on) sound_engine.setReverbStage(EnemyNowStage()); }
/* once in every frame */
// PC 0x0040bfb0
void pcSoundExec(void) { sound_engine.exec(); }
/* The sound option: flag is OUTPUT_MONO, OUTPUT_STEREO or OUTPUT_3D. */
// PC 0x0040bfc0
void pcSoundSetOutputMode(int flag) { if (sound_on) sound_engine.setOutput(flag); }
/* Returns 1 if the piece 90035 is not playing, number 35 of the water prison's file mz.sh4. While it plays Eileen says nothing (eileen_event.c). */
// PC 0x0040bfe0
int pcSoundIsMz35Over(void) { return sound_engine.isMz35Over(); }

/* The listener of the 3D sound is the camera. DirectSound's y points up and the game's down: hence the sign of each y. `top` is the opposite of the
   camera's second axis, which points down. */
// PC 0x0040bff0
void pcSoundSetListener(void)
{
    if (sound_on) {
        sgMat4 m;
        float *pos;
        float place[3];

        sfCameraGetWorldViewMatrix(m);
        D3DXVECTOR3 front, top;
        top.x = -m[0][1];
        top.y = m[1][1];
        top.z = -m[2][1];
        front.x = m[0][2];
        front.y = -m[1][2];
        front.z = m[2][2];
        pos = CameraGetPos();
        place[0] = pos[0] * TO_METERS;
        place[1] = pos[1] * -TO_METERS;
        place[2] = pos[2] * TO_METERS;
        sound_engine.setListener(place, front, top);
    }
}

}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
