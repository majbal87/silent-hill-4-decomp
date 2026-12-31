/* pc/sound/sound.cpp: the door to the sound engine, which the Xbox has in the place of the PC's (same classes, other contents). The game's sound
   files (sh4/sys/sound) call these functions where the PS2 version gave orders to its sound processor; each hands over to the one
   SoundEngine (sound_engine.cpp).

   Common parameters:
   - track: one of the two tracks for music, long noises, voices and demos.
   - no: the effect's number, as in the game's lists (SE_...).
   - ctl_id: the number of a single sounding effect, given out by sd_trg.c. 0: all effects with that `no`.
   - id: the PS2's sound bank; here a channel, a group of effects with a volume of its own (CHANNEL_...). CHANNEL_SEQ has functions of its own in
     the engine. The game always plays with CHANNEL_OF_EFFECT: the engine chooses the channel.
   - vol: 0 to 127. pan: 0 to 127, PAN_MIDDLE is the middle; but in pcStreamSetPan -15 to 15 (SoundStreams::setPan).
   XBOX: the PC's sound_on is gone, and with it soundOff, which cleared it: no function here asks whether there is sound. */
#include "pc_sound.h"
extern "C" {
#include "enemy.h"
#include "game_camera.h"
#include "sys_sound.h"
}

static int paused_before[ADX_TRACKS];           /* pcSoundPause: 1: the track was paused already */
SoundEngine sound_engine;

extern "C" {

/* soundOff (PC 0x0040b9d0) is not in the Xbox program: at 0x18f50, the place the order of functions gave it, stands the engine's destructor
   (sound_engine.cpp), and no function of this file reads sound_on. */

/* These two hold the tracks and the effects and let them go on. XBOX: pcSoundPause is called from sysError (0x12260) and from 0x15220,
   pcSoundResume from 0x15220 only. */
// XBOX 0x00018f60 PC 0x0040b9f0
void pcSoundPause(void)
{
    for (int i = 0; i < ADX_TRACKS; i++) {
        paused_before[i] = sound_engine.getPause(i);
        if (!paused_before[i]) sound_engine.setPause(i, 1);
    }
    sound_engine.pauseEffects();
}

// XBOX 0x00018fa0 PC 0x0040ba40
void pcSoundResume(void)
{
    for (int i = 0; i < ADX_TRACKS; i++) {
        if (!paused_before[i]) sound_engine.setPause(i, 0);
    }
    sound_engine.resumeEffects();
    sdTrgPlay(CHANNEL_GENERAL, SE_DECISION, (int)(sdGetMenuMaster() * sfGetSeMaster() * 126.0f), PAN_MIDDLE, 0, 1);
}

/* XBOX: the three are called by the program's start and reset code: open once (0x33e22), start at each start of the game (0x33e44), and
   pcSoundEnd, which only the Xbox has (the name is ours), before a reset (0x3405e). */
// XBOX 0x00019010 PC 0x0040bab0
void pcSoundOpen(void) { sound_engine.openDevice(); }
// XBOX 0x00019020 PC 0x0040bad0
void pcSoundStart(void) { sound_engine.start(); }
// XBOX 0x00019030
void pcSoundEnd(void) { sound_engine.end(); }

/* ---------------------------------------------------------------- the two tracks for music, long noises, voices and demos */

// XBOX 0x00019040 PC 0x0040bae0
void pcStreamPlay(int track, int part_id, int afs_num) { sound_engine.playTrack(track, part_id, afs_num); }
// XBOX 0x00019060 PC 0x0040bb00
void pcStreamStop(int track) { sound_engine.stopTrack(track); }
// XBOX 0x00019070 PC 0x0040bb10
void pcStreamPause(int track, int pause) { sound_engine.setPause(track, pause); }
/* volume: tenths of a decibel, 0 the loudest */
// XBOX 0x00019090 PC 0x0040bb30
void pcStreamSetVolume(int track, int volume) { sound_engine.setTrackVolume(track, volume); }
// XBOX 0x000190b0 PC 0x0040bb50
void pcStreamSetPan(int track, int ch, int pan) { sound_engine.setTrackPan(track, ch, pan); }
// XBOX 0x000190d0 PC 0x0040bb80
int pcStreamGetStat(int track) { return sound_engine.getTrackState(track); }
// XBOX 0x000190e0 PC 0x0040bb90
int pcStreamGetTime(int track) { return sound_engine.getTrackTime(track); }

/* ---------------------------------------------------------------- the effects */

/* The three ways to play an effect. They return PLAY_NEW, PLAY_FAILED, or else the ctl_id of the same effect that is playing already and
   goes on with the new volume. The engine does not use bend and overwrite.
   pcTrgPlay: with a fixed volume and pan. Only this one can start the music of seq?.xwb. */
// XBOX 0x000190f0 PC 0x0040bba0
int pcTrgPlay(int no, int id, int ctl_id, int vol, int pan, int bend, int loop, int overwrite)
{
    if (IS_SEQ(no)) return sound_engine.playSeq(no, id, ctl_id, vol);
    return sound_engine.playEffect(no, id, ctl_id, vol, pan, bend, loop, overwrite);
}

/* pcTrgPlayPan (PC 0x0040bc10: the same for an effect at a place when the sound is not 3D, with reverb) is not in the Xbox program: pcTrgPlayPos
   follows pcTrgPlay directly (0x190f0, 0x19150), its caller sdTrgPlayPan is not there either, and playEffect has no reverb parameter. */

/* An effect at a place, for 3D sound. DirectSound counts in meters, and y points up. */
// XBOX 0x00019150 PC 0x0040bc60
int pcTrgPlayPos(int no, int id, int ctl_id, int vol, PcVec3 pos, int bend, int loop, int overwrite)
{
    pos.x *= TO_METERS;
    pos.y *= -TO_METERS;
    pos.z *= TO_METERS;
    return sound_engine.playEffectPos(no, id, ctl_id, vol, (D3DXVECTOR3 &)pos, bend, loop, overwrite);
}

/* XBOX: 1 unless XGetAudioFlags said mono: the console is set to mono, or the cable plugged in makes it so (xbox_dsound.h) */
// XBOX 0x000191e0 PC 0x0040bce0
int pcSoundIs3D(void) { return sound_engine.is3D(); }

// XBOX 0x000191f0 PC 0x0040bcf0
void pcTrgStop(int id, int no, int ctl_id)
{
    if (ctl_id == 0) sound_engine.stopEffect(no);
    else sound_engine.stopEffectCtl(ctl_id);
}

/* all effects of a channel */
// XBOX 0x00019210 PC 0x0040bd20
void pcTrgStopVab(int id)
{
    if (id == CHANNEL_SEQ) sound_engine.stopSeq();
    else sound_engine.stopChannel(id);
}

// XBOX 0x00019230 PC 0x0040bd50
void pcTrgStopLoop(int id)
{
    if (id == CHANNEL_SEQ) sound_engine.stopSeq();
    else sound_engine.stopChannelLoops(id);
}

// XBOX 0x00019250 PC 0x0040bd80
void pcTrgStopLoopAll(void) { sound_engine.stopLoops(); }
/* soundStopForDevice (PC 0x0040bda0: stops the effects before Direct3D's device is reset and when a film starts) is not in the Xbox program:
   0x19250 is called by sdTrgStopLoopAll alone, and the film code (0x1f030) calls pcSoundFreeSeq and pcSoundReloadSeq below. */

// XBOX 0x00019260 PC 0x0040bdc0
void pcTrgStopAll(void)
{
    sound_engine.stopSeq();
    sound_engine.stopEffects();
}

// XBOX 0x00019280 PC 0x0040bde0
void pcTrgSetVol(int id, int no, int ctl_id, int vol, int pan)
{
    if (ctl_id == 0) sound_engine.setEffectVolume(no, vol, pan);
    else sound_engine.setEffectVolumeCtl(ctl_id, vol, pan);
}

// XBOX 0x000192c0 PC 0x0040be30
void pcTrgSetVolPos(int id, int no, int ctl_id, int vol, PcVec3 pos)
{
    pos.x *= TO_METERS;
    pos.y *= -TO_METERS;
    pos.z *= TO_METERS;
    if (ctl_id == 0) sound_engine.setEffectPos(no, vol, (D3DXVECTOR3 &)pos);
    else sound_engine.setEffectPosCtl(ctl_id, vol, (D3DXVECTOR3 &)pos);
}

/* the volume of a channel */
// XBOX 0x00019360 PC 0x0040bed0
void pcTrgSetVolVab(int id, int vol)
{
    if (id == CHANNEL_SEQ) sound_engine.setSeqVolume(vol);
    else sound_engine.setChannelVolume(id, vol);
}

/* The volume of one part of the music in seq?.xwb; chan counts the parts from 1. */
// XBOX 0x00019390 PC 0x0040bf10
void pcTrgSetMidiVol(int id, int no, int ctl_id, int chan, int vol)
{
    if (ctl_id == 0) sound_engine.setSeqPartVolume(no, chan, vol);
    else sound_engine.setSeqPartVolumeCtl(ctl_id, chan, vol);
}

/* ---------------------------------------------------------------- the engine as a whole */

/* the file with the stage's demos and their sound */
// XBOX 0x000193d0 PC 0x0040bf60
void pcStreamSetFile(char *name) { sound_engine.setStageFile(name); }
// XBOX 0x000193e0 PC 0x0040bf70
void pcSoundStageLoad(int stage) { sound_engine.setStage(stage); }
// XBOX 0x000193f0 PC 0x0040bf90
void pcSoundSetReverbStage(void) { sound_engine.setReverbStage(EnemyNowStage()); }
/* once in every frame */
// XBOX 0x00019410 PC 0x0040bfb0
void pcSoundExec(void) { sound_engine.exec(); }
/* pcSoundSetOutputMode (PC 0x0040bfc0: the sound option, mono, stereo or 3D) is not in the Xbox program: the place the map gave it, 0x19060, is
   pcStreamStop, and its caller adxOutputMono is not there (adx_main.c). The Xbox takes the mode from XGetAudioFlags (SoundEngine::openDevice). */
/* Returns 1 if the piece 90035 is not playing, number 35 of the water prison's file mz.sh4. While it plays Eileen says nothing (eileen_event.c). */
// XBOX 0x00019420 PC 0x0040bfe0
int pcSoundIsMz35Over(void) { return sound_engine.isMz35Over(); }
/* XBOX only; the names are ours. The film code (0x1f030, movie.cpp) calls the first before a film and the second after it: the stage's music
   is taken out of memory and read again. */
// XBOX 0x00019430
void pcSoundFreeSeq(void) { sound_engine.freeSeq(); }
// XBOX 0x00019440
void pcSoundReloadSeq(void) { sound_engine.reloadSeq(); }

/* The listener of the 3D sound is the camera. DirectSound's y points up and the game's down: hence the sign of each y. `top` is the opposite of the
   camera's second axis, which points down. */
// XBOX 0x00019450 PC 0x0040bff0
void pcSoundSetListener(void)
{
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
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
