/* sh4/sys/sound/adx_main.c: the two music tracks at their lowest level, for sf_sound.c, adx_file.c and sound.c.

   On the PS2 CRI's library ADX played them. On the PC Konami's own code does it (src/pc/sound), and the eight small functions near the end pass
   the calls on to it. The rest is what remained of the PS2 version: CRI's functions (ADXPS2_..., ADXM_..., ADXT_...) are empty here
   (src/pc/ps2_sys.c), so setting them up has no effect. What does matter is adxExecute: it keeps the reading of files going. */
#include <string.h>
#include "sys_sound.h"
#include "pc_settings.h"
#include "pc_sound.h"
#include "ps2_sys.h"

typedef struct { char *rtdir; int rdmode; int fsmode; int lkmode; } ADXPS2_SPRM_HOST;
typedef struct { char *rtdir; int rdmode; int nrtry; int speed; int dtype; } ADXPS2_SPRM_DVD;
typedef struct { char *flist; int maxflen; char *fcbuf; int fcsize; } ADXPS2_FCPRM;
typedef struct { void *adxt[2]; u8 *track_buf[2]; } SHADX;      /* CRI's players and their memory, by track */

static int vsync_callback_id;
static char dvd_cash_buf[0x7bc];
static SHADX ap_work;                           /* always empty on the PC */

/* ORDER, STAND-IN: nothing uses these two. Perhaps they belonged to a function like the next two, for a third device. */
static int unused_13cce20[4];
static char unused_13cd664[100];

static void unused_adx_statics(void) { unused_13cce20[0] = unused_13cd664[0] = 0; }

/* The PS2's files on the developers' computer. ParameterStructureHost is filled, but not even handed over: the call gets 0. */
// PC 0x005696e0
static void SetupHostFileSystem(void)
{
    static ADXPS2_SPRM_HOST ParameterStructureHost;
    static char dir_path[100];

    memset(&ParameterStructureHost, 0, sizeof(ParameterStructureHost));
    strcpy(dir_path, sfFilePathData());
    ParameterStructureHost.rtdir = dir_path;
    ParameterStructureHost.rdmode = 0;
    ADXPS2_SetupHostFs(0);
}

/* The PS2's files on the disc; the same holds for ParameterStructureDvd. */
// PC 0x00569730
static void SetupDVDFileSystem(void)
{
    static ADXPS2_SPRM_DVD ParameterStructureDvd;
    static ADXPS2_FCPRM dvd_fcprm;

    memset(&ParameterStructureDvd, 0, sizeof(ParameterStructureDvd));
    ParameterStructureDvd.rtdir = "\\";
    ADXPS2_SetupDvdFs(0);

    memset(&dvd_fcprm, 0, sizeof(dvd_fcprm));
    dvd_fcprm.flist = "\\0flist.dir";
    dvd_fcprm.maxflen = 24;
    dvd_fcprm.fcsize = sizeof(dvd_cash_buf);
    dvd_fcprm.fcbuf = dvd_cash_buf;
    ADXPS2_LoadFcacheDvd(&dvd_fcprm);
}

// PC 0x005697b0
void adxInit(void)
{
    SetupHostFileSystem();
    SetupDVDFileSystem();
}

static int SdAdxVsyncFunc(int cause);
static void SdAdxErrorFunction(void);

void adxCreateCallback(void) { vsync_callback_id = AddIntcHandler(INTC_VBLANK_S, SdAdxVsyncFunc, -1); }

// PC 0x00569900
void adxInitWarm(void)
{
    ADXM_SetupThrd(0);
    ADXM_SetCbErr(SdAdxErrorFunction, 0);
    ADXPS2_SetOutputDebugLevel(1);
    adxCreateCallback();
}

/* empty on the PS2 too */
// PC 0x00401000
void adxSoundInit(void) {}

/* On the PS2 it made the two players of ap_work. */
// PC 0x00401000
void adxSoundInitWarm(void) {}

/* once a frame, from the main loop (pc/main.c) */
// PC 0x005697c0
void adxExecute(void) { adxFileReadExecute(); }

/* Never called: AddIntcHandler does nothing on the PC. */
// PC 0x005697d0
static int SdAdxVsyncFunc(int cause)
{
    ADXM_ExecVint(0);
    return 1;
}

/* never called either */
// PC 0x005697e0
static void SdAdxErrorFunction(void)
{
    static int ErrorCnt;
    ErrorCnt++;
}

/* How early the players read on: with flag 1 later, so that the disc is free for other files. Does nothing on the PC, where ap_work is empty. */
// PC 0x005697f0
void adxDownReloadSector(int flag)
{
    int i;

    if (flag) {
        if (DataPathType()) return;
        for (i = 0; i < 2; i++)
            if (ap_work.adxt[i]) ADXT_SetReloadSct(ap_work.adxt[i], 25);
    } else {
        for (i = 0; i < 2; i++)
            if (ap_work.adxt[i]) ADXT_SetReloadSct(ap_work.adxt[i], 136);
    }
}

/* vol in tenths of a decibel, 0 the loudest (dbTable in sf_sound.c) */
// PC 0x00569860
void adxSetOutVol(int adx_track, int vol) { pcStreamSetVolume(adx_track, vol); }
/* pan from -15, left, to 15, right, or SD_PAN_AS_RECORDED. The PC plays the whole track with the pan of channel 0. */
// PC 0x00569870
void adxSetPan(int adx_track, int ch, int pan) { pcStreamSetPan(adx_track, ch, pan); }
/* part_id: SD_PART_..., the packed file; afs_num: the piece's number in it */
// PC 0x00569880
void adxPlay(int adx_track, int part_id, int afs_num) { pcStreamPlay(adx_track, part_id, afs_num); }
/* ADXT_STAT_... The PC gives only ADXT_STAT_STOP, _PLAYING and _PLAYEND. */
// PC 0x00569890
int adxGetStat(int adx_track) { return pcStreamGetStat(adx_track); }
/* the time it has played, in hundredths of a second */
// PC 0x005698a0
int adxGetTime(int adx_track) { return pcStreamGetTime(adx_track); }
// PC 0x005698b0
void adxPause(int adx_track, int pause_sw) { pcStreamPause(adx_track, pause_sw); }
// PC 0x005698c0
void adxStop(int adx_track) { pcStreamStop(adx_track); }
/* flag: 0 mono, 1 stereo, 2 3D sound, for effects too */
// PC 0x005698d0
void adxOutputMono(int flag) { pcSoundSetOutputMode(flag); }

/* Always 0 on the PC. On the PS2, by its name, how much data the player holds for a channel. */
// PC 0x005698e0
int adxGetNumDataSjtmp(int adx_track, int ch)
{
    if (ap_work.adxt[adx_track]) return ADXPS2_GetNumDataSjtmp(ap_work.adxt[adx_track], ch);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
