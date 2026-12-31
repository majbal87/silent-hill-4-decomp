/* pc/main.c: the start and the main loop of the Xbox version.

   XBOX: this is the PS2 prototype's main.c again (F:\E3\sh4\main.c), with its functions under their names: ColdInit once, then WarmInit and
   MainLoop for ever; MainLoop comes back only for a soft reset. It stands where the prototype has it, between sg_sotenv.c and step.c
   (0x33c40 to 0x3412f), not with the other files of this folder. What the PS2 needed for its second processor, its disc drive and its
   graphics chip is still called, as functions that do nothing (ps2_sys.c).
   In front of the file's own functions stand eleven of misc_option.h's small functions (see below).
   The PC's main.c is another program around the same calls: WinMain with the window, the registry, the check of the computer and the frame
   clock. None of that is in the Xbox program: settingsReadMoviePath, settingsReadSafeMode, settingsWriteSafeMode, settingsDeleteSafeMode,
   settingsReadLanguage, errorTextFind, errorTextSplit, errorTextInit, settingsInit, accessKeysOff, accessKeysRestore, cpuId, cpuHas3DNow,
   windowProc, gameFreeMemory, checkSpec, keyMessage, screenSizeApply, gameRestartMemory and WinMain. How that is known: from the last of the
   eleven (0x33ce0) to StepInit (0x34130) the program has the eight functions below and nothing else; and the functions of Windows that most
   of the twenty are made of (registry, windows, messages) are not among the library functions found in the Xbox program
   (work/xbox/libnames.tsv, which is not complete, and not there after a build: docs/xbox/library-names.md says what makes it). For cpuId,
   cpuHas3DNow, gameFreeMemory and gameRestartMemory, which call no function of Windows, the second reason does not hold: they were not searched
   for elsewhere. */
#include "gamemain.h"
#include "game_misc_item.h"
#include "misc_option.h"
#include "ps2_sys.h"
#include "sf_filter.h"
#include "sf_message.h"
#include "sys_env.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "pc_misc.h"
#include "pc_settings.h"
#include "pc_sound.h"
#include "sg_dma.h"
#include "sg_terender.h"
#include "sys_sound.h"

/* how many bones and IK handles all animations together can have */
#define ANIME_BONES      0x580
#define ANIME_IK_HANDLES 0xa0

/* ---------------------------------------------------------------- misc_option.h's functions
   The eleven small functions that say what is chosen in the options stand here in the program, 0x33c40 to 0x33ce0, in front of this file's
   own. They are the header's (`extern __inline`: the compiler writes them into every file that sees the header, and the linker keeps one
   copy). On the PC the kept copies stand in front of main.c too, in a file of two more functions that the PC source calls options.c.
   Four more on the PC, miscOptionGetSound, miscOptionGetRealtimeShadow, miscOptionGetCamReverse and miscOptionGetMoveParallel, are
   not in the Xbox program (the header here has only the first of them): the eleven are exactly those whose addresses the option menu's
   tables hold (the OptItem tables of misc_option.c), and between 0x33c40 and 0x33ce0 there is one function every 16 bytes and no room for
   another. Whether the Xbox's header had the four and the linker left them out because nothing names them, or did not have them, the program
   does not show. */
// XBOX 0x00033c40 PC 0x00413c30
extern __inline int miscOptionGetHeadMotion(void);
// XBOX 0x00033c50 PC 0x00413c40
extern __inline int miscOptionGetHideGauge(void);
// XBOX 0x00033c60 PC 0x00413c50
extern __inline int miscOptionGetHideIcon(void);
// XBOX 0x00033c70 PC 0x00413c60
extern __inline int miscOptionGetVibration(void);
// XBOX 0x00033c80 PC 0x00413c80
extern __inline int miscOptionGetBgmVol(void);
// XBOX 0x00033c90 PC 0x00413c90
extern __inline int miscOptionGetSeVol(void);
// XBOX 0x00033ca0 PC 0x00413ca0
extern __inline int miscOptionGetLanguage(void);
// XBOX 0x00033cb0 PC 0x00413cb0
extern __inline int miscOptionGetSubtitle(void);
// XBOX 0x00033cc0 PC 0x00413cc0
extern __inline int miscOptionGetBloodColor(void);
// XBOX 0x00033cd0 PC 0x00413cd0
extern __inline int miscOptionGetNoiseEffect(void);
// XBOX 0x00033ce0 PC 0x00413ce0
extern __inline int miscOptionGetIsWalk(void);

/* ---------------------------------------------------------------- the file's variables
   ORDER: do not rename or move them. */

/* How the PS2's program was started, by the letters behind its name (BootStatusInit and AnalizeBootOption of the prototype's main.c). main sets
   the four, and only data_path_type is read. */
static struct {
    int t10000_mode;                            /* bb6778  on Sony's development machine */
    int usb_boot;
    int windows_path;
    int data_path_type;                         /* where the data are read from, see DataPathType */
} boot_status = { 0 };
static int soft_reset_enable = 0;               /* bb6788 */
static u8 soft_reset_count = 0;                 /* bb678c  frames that START and BACK have been held together */
static int skip_draw = 0;                       /* bb6790  1 would leave out drawing, MainStep and GameExecPostdrawOt; nothing sets it */

/* Always DATA_PATH_FILES: the data are not read from the PS2's disc drive. */
// XBOX 0x00033cf0 PC 0x00414190
int DataPathType(void) { return boot_status.data_path_type; }

/* The game goes back to its start when START and BACK are held together for 60 frames, two seconds (MainLoop). These two say when that is
   allowed.
   XBOX: the prototype asks for four buttons or two minutes without any, and the PC never asks at all. */
// XBOX 0x00033d00 PC 0x004141a0
void SoftResetDisable(void) { soft_reset_enable = 0; }
// XBOX 0x00033d10 PC 0x004141b0
void SoftResetEnable(void) { soft_reset_enable = 1; }

/* Once, when the console starts the game: Direct3D, then what the PS2 version did for its second processor, its disc drive and its graphics
   chip, which are empty calls here, then sound, random numbers, the screen, the game's own systems and the gamepads.
   The random numbers' seed: sceCdReadClock writes nothing here (it only returns 0), so the seed is made of what happened to lie in `rtc`.
   The numbers handed to Sony's functions are the prototype's (2 for sceCdMmode; 0, 1, 2, 0 for sceGsResetGraph); what they mean was not looked up.
   XBOX: static in the prototype, as SoftReset; the Xbox program has both as functions of their own. The prototype's loading of the second
   processor's programs (LoadModule) and its FullMallocAndFree are not here. */
// XBOX 0x00033d20
void ColdInit(void)
{
    int rtc[2];

    d3dStart();
    sceSifInitRpc(0);
    sceCdInit(0);
    sceCdMmode(2);
    if (DataPathType() == DATA_PATH_DISC) {     /* never: see main */
        while (!sceSifRebootIop("cdrom0:\\MODULE\\IOPRP280.IMG")) ;
        while (!sceSifSyncIop()) ;
    }
    sceSifInitRpc(0);
    sceSifInitIopHeap();
    sceSifLoadFileReset();
    sceFsReset();
    sceSifInitRpc(0);
    sceCdInit(0);
    sceCdMmode(2);
    if (DataPathType() == DATA_PATH_DISC) sfTurnOnDVD(1);
    else sfTurnOnDVD(0);
    sfTurnOnSound(1);
    sceDevVif0Reset();
    sceDevVu0Reset();
    sceGsResetPath();
    sceDmaReset(1);
    scePadInit(0);
    sfSdInit();
    adxInit();
    adxSoundInit();
    sfSoundSystemColdInit();
    sceCdReadClock(rtc);
    sgMathSrand((rtc[0] >> 8) + rtc[1]);
    sceGsSyncV(0);
    sceGsResetGraph(0, 1, 2, 0);
    InitScreenSetting();
    GameSystemColdInit();
    pcSoundOpen();
    sfPadInit();
}

/* Starts every part of the game that a soft reset ends: memory, the lists for drawing, textures, animations, sound, the game's own systems. */
// XBOX 0x00033e30
void WarmInit(void)
{
    void *addr;
    int size;

    SoftResetDisable();
    sfFileInit();
    sfMemoryInit();
    pcSoundStart();
    sfFileLoadSetPath(sfFilePathData());
    sgDmaInit();
    sgDmaBufferInit();
    addr = sfMemoryStackAlloc(0x20000);
    sgDmaBufferSet(SG_DMA_GIF, addr, 0x20000);
    addr = sfMemoryStackAlloc(0x40000);
    sgDmaBufferSet(SG_DMA_VIF1, addr, 0x40000);
    addr = sfMemoryStackAlloc(0x10000);
    sgDmaBufferSet(SG_DMA_VIF0, addr, 0x10000);
    sgDmaSetChannel(SG_DMA_VIF0, 1, 1, 0);
    sgDmaSetChannel(SG_DMA_VIF1, 1, 1, 0);
    sgDmaSetChannel(SG_DMA_GIF, 1, 1, 0);
    sgTexManageInit();
    sgStaticTextureInit();
    sgStaticClutInit();
    sgTERenderInit();
    sgEMRenderInit();
    sgSVRenderInit();
    sgAnimeInit();
    if (!tv_60hz) sgAnimeStateSetFramePerSec(25.0f);
    else sgAnimeStateSetFramePerSec(30.0f);
    size = sgAnimeWorkBoneNeedSize(ANIME_BONES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkBoneSetBuffer(addr, size);
    size = sgAnimeWorkIKHandleNeedSize(ANIME_IK_HANDLES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkIKHandleSetBuffer(addr, size);
    SetFrameBuffer();
    adxInitWarm();
    adxSoundInitWarm();
    adxFileSystemColdInit();
    sfSoundSystemHotInit();
    adxFileSystemHotInit();
    sfFileSystemLoadWarmInit();
    sfStepInit();
    GamePadForceValueClear();
    sfOtInit();
    sfObjInit();
    sfFilterInit();
    sfMaphitInit();
    sfSceneInit();
    sfCameraInit();
    sfShadowInit();
    sfLightInit();
    sfCharacterInit();
    GameSystemWarmInit();
    placeMarkSet(PLACE_MARK_NONE);
}

/* Ends what WarmInit started, so that main can start it again: the screen goes black, sound and rumble stop, the wait screen is forbidden, and
   the memory, the sound device and three Direct3D resources of the texts' file are given back. The place of the frame on the television
   that the player chose (the options' screen_pos) is set again.
   XBOX: the prototype's sfPadQuit and the first of its two SwapFrameBuffer are not here; waitScreenForbid, sfMemoryStackQuit, pcSoundEnd and
   sfMessageFontRelease are the Xbox's own. */
// XBOX 0x00033fb0
void SoftReset(void)
{
    u8 black[4];
    int y;

    sfFilterFadeBlack(0x80);
    GameGuiBeltDispOff();
    GameSoftReset();
    adxFileSystemHotQuit();
    adxQuit();
    sdAllStopSpu();
    sfPadActuatorStopAll();
    GamePadForceValueClear();
    sfSysEnvSetPauseDraw(0);
    black[0] = 0;
    black[1] = 0;
    black[2] = 0;
    black[3] = 0;
    sfSysEnvSetClearColor(black);
    sfVSync(1);
    sfVSync(1);
    waitScreenForbid();
    SwapFrameBuffer();
    sfVSync(1);
    sceGsSyncPath(0, 0);
    VsyncCallbackAbrogate();
    sceGsSyncPath(0, 0);
    sgDmaQuit();
    sceDmaReset(1);
    /* MATCH: the program asks for the options twice and reads y after the first time, x after the second. Only this form gives that: both in
       the call, x in a local, both in locals (either order), two pointers and two small functions do not (2 to 82 bytes differ). The
       prototype has two lines with one call each here (720, 721), and the call ten lines further down. */
    y = miscOptionGetPtr()->screen_pos[1];
    sfSysEnvSetScreenAdjust(miscOptionGetPtr()->screen_pos[0], y);
    sfMemoryStackQuit();
    pcSoundEnd();
    sfMessageFontRelease();
}

/* Returns 1 when START and BACK have been held together for 60 frames, if a soft reset is allowed. */
static int SoftResetCheck(void)
{
    if (soft_reset_enable) {
        if ((sfPadGet(0) & (SF_PAD_START | SF_PAD_BACK)) == (SF_PAD_START | SF_PAD_BACK)) soft_reset_count++;
        else soft_reset_count = 0;
        if (soft_reset_count == 60) {
            soft_reset_count = 0;
            return 1;
        }
    }
    return 0;
}

/* One frame after the other, until a soft reset. */
// XBOX 0x00034070
void MainLoop(void)
{
    for (;;) {
        if (!skip_draw) SwapFrameBuffer();
        sfPadRead();
        if (SoftResetCheck()) {
            SoftReset();
            return;
        }
        sfOtReset();
        if (!skip_draw) MainStep();
        soundSystemMain();
        sfOtSendAll();
        if (!skip_draw) GameExecPostdrawOt();
        adxExecute();
        sfSdVSync();
    }
}

/* The whole program. The library's start code calls it; it never returns. */
// XBOX 0x00034100
void main(void)
{
    boot_status.t10000_mode = 1;
    boot_status.usb_boot = 0;
    boot_status.windows_path = 1;
    boot_status.data_path_type = DATA_PATH_FILES;
    ColdInit();
    for (;;) {
        WarmInit();
        MainLoop();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
