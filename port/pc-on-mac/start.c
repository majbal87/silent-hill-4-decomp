/* The start and the main loop of the PC version, in the place of WinMain (src/pc/main.c): the same calls in the same order. Left out are the window, the messages of Windows, the wait for the next frame, and in each frame
     BeginScene and PauseTextureToDrawFrame in front of sfPadRead, and SwapFrameBuffer (raster.c) at the end: it ends the drawing, shows the frame and clears the screen for the next. A drawing layer needs all three back;
     mouseUpdate, the clearing of keys_pressed, and the way back to the title that the pause asks for (pcTitleRequest).
   How to start the program: port/shared/start.c. */
#include "gamemain.h"
#include "pc_input.h"
#include "pc_settings.h"
#include "pc_sound.h"
#include "sg_dma.h"
#include "sg_terender.h"
#include "sys_sound.h"
#include "sys_storage.h"
#include <d3d8.h>
#include "trial.h"

IDirect3DDevice8 *picture_start(void); IDirect3DSurface8 *picture_surface(UINT w, UINT h);          /* picture.c */
extern IDirect3DDevice8 *d3d_device; extern IDirect3DSurface8 *d3d_screen_target, *d3d_depth, *d3d_back_buffer;
void *sfMemoryStackAlloc(unsigned int size); char *sfFilePathData(void); void sgAnimeStateSetFramePerSec(float n), screenInit(int w, int h, int again);

static void init(void)
{
    void *addr; int size;

    /* what d3dStart leaves behind */
    d3d_device = picture_start(); d3d_screen_target = picture_surface(640, 480); d3d_depth = picture_surface(640, 480); d3d_back_buffer = picture_surface(640, 480); screenInit(640, 480, 0);
    /* the prototype's ColdInit */
    sceVu0InitPointers(); sfTurnOnDVD(DataPathType() ? 0 : 1); sfTurnOnSound(1); sfSdInit(); adxInit(); adxSoundInit(); sfSoundSystemColdInit(); sgMathSrand(0); InitScreenSetting(); GameSystemColdInit();
    /* the prototype's WarmInit */
    pcInputInit(); pcSoundOpen(); SoftResetDisable(); sfFileInit(); sfMemoryInit(); sfFileLoadSetPath(sfFilePathData()); sgDmaInit(); sgDmaBufferInit();
    addr = sfMemoryStackAlloc(0x20000); sgDmaBufferSet(2, addr, 0x20000); addr = sfMemoryStackAlloc(0x40000); sgDmaBufferSet(1, addr, 0x40000); addr = sfMemoryStackAlloc(0x10000); sgDmaBufferSet(0, addr, 0x10000);
    sgDmaSetChannel(0, 1, 1, 0); sgDmaSetChannel(1, 1, 1, 0); sgDmaSetChannel(2, 1, 1, 0);
    sgTexManageInit(); sgStaticTextureInit(); sgStaticClutInit(); sgTERenderInit(); sgEMRenderInit(); sgSVRenderInit(); sgAnimeInit(); sgAnimeStateSetFramePerSec(30.0f);
    size = sgAnimeWorkBoneNeedSize(0x580); addr = sfMemoryStackAlloc(size); sgAnimeWorkBoneSetBuffer(addr, size); size = sgAnimeWorkIKHandleNeedSize(0xa0); addr = sfMemoryStackAlloc(size); sgAnimeWorkIKHandleSetBuffer(addr, size);
    SetFrameBuffer(); adxInitWarm(); adxSoundInitWarm(); adxFileSystemColdInit(); sfSoundSystemHotInit(); adxFileSystemHotInit(); sfFileSystemLoadWarmInit(); sfStepInit(); pcSoundStart(); sfPadInit(); GamePadForceValueClear();
    sfOtInit(); sfObjInit(); sfFilterInit(); sfMaphitInit(); sfSceneInit(); sfCameraInit(); sfShadowInit(); sfLightInit(); sfCharacterInit(); GameSystemWarmInit();
}

int main(int argc, char **argv)
{
    trial_begin(argc, argv); init();
    for (trial_frame = 1; trial_frame <= trial_frames; trial_frame++) {
        trial_before_frame(); sfPadRead(); sfOtReset(); MainStep(); soundSystemMain(); sfOtSendAll(); GameExecPostdrawOt(); adxExecute(); sfSdVSync(); trial_after_frame();
    }
    trial_end();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
