/* What the game asks of the files that are Windows' side (build.py, LEFT_OUT). None of them is in this trial, so this is the list of what a port still has to write, but for the picture (include/d3d8.h).
   NOTHING(name) is a function that does nothing and answers 0; at its end the program names those that were asked for. What each should do stands in its header and in the file of src/pc named here. */
#include <d3d8.h>
#include "trial.h"

/* ---------------------------------------------------------------- keys, mouse, gamepad: input.cpp (include/pc_input.h) */
NOTHING(pcInputInit) NOTHING(pcPadInit) NOTHING(pcPadQuit) NOTHING(pcPadUpdate) NOTHING(pcPadReadConfig) NOTHING(pcPadGet) NOTHING(pcPadGetTrigger) NOTHING(pcPadGetRelease) NOTHING(pcPadGetRepeat)
NOTHING(pcPadGetSubRepeat) NOTHING(pcPadSetRapid) NOTHING(pcPadWhichKey) NOTHING(pcPadWhichPad) NOTHING(pcPadRumbleStart) NOTHING(pcPadRumbleStop) NOTHING(pcPadRumblePause) NOTHING(pcPadRumbleResume)
NOTHING(padConfigDefault) NOTHING(padConfigRead) NOTHING(padConfigWrite)
NOTHING(mouseShow) NOTHING(mouseHide) NOTHING(mouseFree) NOTHING(mouseSetPlace) NOTHING(mouseMoved) NOTHING(mouseMovedX) NOTHING(mouseMovedY) NOTHING(mouseDX) NOTHING(mouseDY) NOTHING(mouseLeft) NOTHING(mouseLeftHeld)
NOTHING(mouseLeftPressed) NOTHING(mouseRight) NOTHING(mouseRightPressed) NOTHING(mouseMiddlePressed) NOTHING(mouseWheelUp) NOTHING(mouseWheelDown) NOTHING(mouseInArea) NOTHING(mouseInAreaF) NOTHING(mouseInLeftArrow)
NOTHING(mouseInRightArrow)
void mouseGetPlace(float *x, float *y) { *x = *y = 0; }
void pcPadGetStick(short *lx, short *ly, short *rx, short *ry) { trial_stick(lx, ly); *rx = *ry = 0; }

/* ---------------------------------------------------------------- sound: sound/sound.cpp (include/pc_sound.h) */
NOTHING(pcSoundOpen) NOTHING(pcSoundStart) NOTHING(pcSoundPause) NOTHING(pcSoundResume) NOTHING(pcSoundSetOutputMode) NOTHING(pcSoundIs3D) NOTHING(pcSoundStageLoad) NOTHING(pcSoundIsMz35Over)
NOTHING(pcTrgPlay) NOTHING(pcTrgPlayPan) NOTHING(pcTrgPlayPos) NOTHING(pcTrgSetVol) NOTHING(pcTrgSetVolPos) NOTHING(pcTrgSetVolVab) NOTHING(pcTrgSetMidiVol) NOTHING(pcTrgStop) NOTHING(pcTrgStopVab) NOTHING(pcTrgStopLoop)
NOTHING(pcTrgStopLoopAll) NOTHING(pcTrgStopAll) NOTHING(pcStreamSetFile) NOTHING(pcStreamPause) NOTHING(pcStreamSetVolume) NOTHING(pcStreamSetPan)
/* Music and voices: the game waits for their end. On a PC without sound the program lets each count as playing for ten seconds (sound_engine.cpp, "pretended"), and so does this. */
static int pretended[8];
#define TRACK(n) pretended[(n) & 7]
void pcSoundExec(void) { int i; for (i = 0; i < 8; i++) if (pretended[i] > 0 && ++pretended[i] == 300) pretended[i] = 0; }
void pcStreamPlay(int track, int part, int file) { TRACK(track) = 1; }
void pcStreamStop(int track) { TRACK(track) = 0; }
int pcStreamGetStat(int track) { return TRACK(track) ? 3 : 0; }          /* STREAM_PLAYS */
int pcStreamGetTime(int track) { return TRACK(track) * 100 / 30; }

/* ---------------------------------------------------------------- films: movie.cpp (include/pc_movie.h) */
NOTHING(moviePlay) NOTHING(movieSetVolume)

/* ---------------------------------------------------------------- saved games: save_file.cpp, and save_data.cpp, which needs it (include/pc_save.h) */
NOTHING(saveMakeFile) NOTHING(saveRead) NOTHING(saveWrite) NOTHING(saveDelete) NOTHING(saveIsUsed) NOTHING(saveIsAnyUsed)
NOTHING(xbSaveHasDrive) NOTHING(xbSaveCheckDrive) NOTHING(xbSaveOpen) NOTHING(xbSaveVerify) NOTHING(xbSaveGetBlocks)

/* ---------------------------------------------------------------- window, start and end: main.c, d3d_device.c */
NOTHING(DataPathType) NOTHING(SoftResetEnable) NOTHING(SoftResetDisable) NOTHING(gameRestartMemory)
IDirect3DDevice8 *d3d_device; IDirect3DSurface8 *d3d_screen_target, *d3d_depth, *d3d_back_buffer; DWORD d3d_width = 640, d3d_height = 480;          /* start.c gives them what d3dStart would */
int sys_fps = 30, pcFrameSkipEnable = 1, pcFrameSkip, pcSavedPlaceWaits, screen_size_wanted = 1, cpu_has_sse; unsigned int cpu_class = 4; HWND main_window; char movie_path[260];
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
