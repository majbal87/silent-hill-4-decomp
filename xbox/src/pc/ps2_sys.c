/* pc/ps2_sys.c: empty stand-ins for functions of the PS2 that the game still calls: of its kernel, of Sony's libraries and of CRI's sound library ADX.
   They do nothing, or return 0 or 1. So what depends on them never happens: scePadPortOpen never says that it has opened a socket, and
   sceCdReadClock leaves the caller's clock as it is.

   STAND-IN: in the program all functions that do nothing have become one (0x172250, the last function of the game's code), all that return 0
   another (0x73670, among an enemy's functions), all that return 1 a third (0xf1bd0, among the subway's). So it is proven where one of them is
   called, but not which: the names are those the prototype calls at the same places. That all of them stood in one file, this one, is a
   guess (docs/evidence.md), and where that file stood in the Xbox program is not known. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "ps2_sys.h"
#include "sg_math.h"

/* ---------------------------------------------------------------- the first three functions of the program
   XBOX: sg_math.h's sine, cosine and square root as functions of their own, for the callers that the compiler did not put them into. They
   are the header's functions; the program has one copy of each for all files, and it stands in front of libvu0.c's first function. Which
   file's copy the linker kept there is not known: libvu0.c itself calls none of the three. The lines stand in this file because it is the
   first file of the PC program. */
// XBOX 0x00011000
extern __inline float sgMathSinF(float r);
// XBOX 0x00011010
extern __inline float sgMathCosF(float r);
// XBOX 0x00011020
extern __inline float sgMathSqrtF(float f);

/* ---------------------------------------------------------------- the kernel */
/* XBOX: the place is read from the one call that leads here, in sfMemoryStackSaveFree (0x14fab0). */
// XBOX 0x00172250 PC 0x00401000
void FlushCache(int operation) {}
// XBOX 0x00172250 PC 0x00401000
void SyncDCache(void *begin, void *end) {}
// XBOX 0x00073670 PC 0x00401010
int AddIntcHandler(int cause, int (*handler)(int), int next) { return 0; }
/* XBOX: the next six are not in the PC program. VsyncCallbackAbrogate (raster.c), adxQuit (adx_main.c) and sgDmaQueueQuit (sg_dmaqueue.c) call them where
   the prototype calls the PS2's functions of these names (ktDmaClearInterrupt is Konami's). */
// XBOX 0x00073670
int RemoveIntcHandler(int cause, int id) { return 0; }
// XBOX 0x00073670
int DisableIntc(int cause) { return 0; }
// XBOX 0x00073670
int EIntr(void) { return 0; }
// XBOX 0x00073670
int DIntr(void) { return 0; }
// XBOX 0x00073670
int RemoveDmacHandler(int chan_no, int handler_id) { return 0; }
// XBOX 0x00172250
void ktDmaClearInterrupt(int chan_no) {}

/* ---------------------------------------------------------------- the clock of the disc drive (libcdvd) and the drawing path (libgraph) */
/* XBOX: the place is read from the one call that leads here, at 0x33dec, before sgMathSrand: so the seed of the Xbox program's random numbers is what
   happened to lie on the stack, not a time. */
// XBOX 0x00073670 PC 0x00401010
int sceCdReadClock(void *clock) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int sceGsSyncPath(int mode, unsigned short timeout) { return 0; }

/* ---------------------------------------------------------------- the start and the soft reset (ColdInit and SoftReset in main.c)
   XBOX only; the prototype calls Sony's functions of these names at the same places. The places are read from the calls: 0x172250 does
   nothing, 0x73670 returns 0, 0xf1bd0 returns 1. */
// XBOX 0x00172250
void sceSifInitRpc(unsigned int mode) {}
// XBOX 0x000f1bd0
int sceCdInit(int init_mode) { return 1; }
// XBOX 0x000f1bd0
int sceCdMmode(int media) { return 1; }
// XBOX 0x00073670
int sceSifRebootIop(const char *img) { return 0; }
// XBOX 0x00073670
int sceSifSyncIop(void) { return 0; }
// XBOX 0x00073670
int sceSifInitIopHeap(void) { return 0; }
// XBOX 0x00073670
int sceSifLoadFileReset(void) { return 0; }
// XBOX 0x00073670
int sceFsReset(void) { return 0; }
// XBOX 0x00172250
void sceDevVif0Reset(void) {}
// XBOX 0x00172250
void sceDevVu0Reset(void) {}
// XBOX 0x00172250
void sceGsResetPath(void) {}
// XBOX 0x00073670
int sceDmaReset(int mode) { return 0; }
// XBOX 0x00073670
int scePadInit(int mode) { return 0; }
// XBOX 0x000f1bd0
int sceGsSyncV(int mode) { return 1; }
// XBOX 0x00172250
void sceGsResetGraph(short mode, short inter, short omode, short ffmode) {}

/* ---------------------------------------------------------------- the controllers (libpad); pc/kt_libpad.c calls them */
// XBOX 0x00073670 PC 0x00401010
int scePadPortOpen(int port, int slot, void *addr) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadPortClose(int port, int slot) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadRead(int port, int slot, unsigned char *rdata) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadGetState(int port, int slot) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadGetReqState(int port, int slot) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadInfoAct(int port, int slot, int act, int term) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadInfoMode(int port, int slot, int term, int offs) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadSetMainMode(int port, int slot, int offs, int lock) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadSetActDirect(int port, int slot, void *data) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadSetActAlign(int port, int slot, void *data) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadInfoPressMode(int port, int slot) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadEnterPressMode(int port, int slot) { return 0; }
// XBOX 0x00073670 PC 0x00401010
int scePadExitPressMode(int port, int slot) { return 0; }

/* ---------------------------------------------------------------- talking to the sound processor (sifrpc, sifcmd)
   Only functions of sd.c and sd_load.c that are not in the program call these. So nothing shows what they give, and the 0 is our choice.
   The structures are Sony's sceSifRpcData, sceSifClientData and sceSifDmaData; sd.c and sd_load.c have them. */
int sceSifBindRpc(void *client, unsigned int number, unsigned int mode) { return 0; }
int sceSifCheckStatRpc(void *rpcd) { return 0; }
int sceSifCallRpc(void *client, unsigned int command, unsigned int mode, void *send, int send_size, void *receive, int receive_size, void (*end_func)(void *),
    void *end_param) { return 0; }
unsigned int sceSifSetDma(void *data, int num) { return 0; }
int sceSifDmaStat(unsigned int que) { return 0; }

/* ---------------------------------------------------------------- CRI's ADX library (sh4/sys/sound/adx_main.c and sound.c call these) */
// XBOX 0x00172250 PC 0x00401000
void ADXPS2_SetupHostFs(void *prm) {}
// XBOX 0x00172250 PC 0x00401000
void ADXPS2_SetupDvdFs(void *prm) {}
// XBOX 0x00073670 PC 0x00401010
int ADXPS2_LoadFcacheDvd(void *prm) { return 0; }
// XBOX 0x00172250 PC 0x00401000
void ADXM_SetupThrd(int mode) {}
// XBOX 0x00172250 PC 0x00401000
void ADXM_SetCbErr(void (*func)(void), void *obj) {}
// XBOX 0x00172250 PC 0x00401000
void ADXPS2_SetOutputDebugLevel(int num) {}
// XBOX 0x00073670 PC 0x00401010
int ADXM_ExecVint(int mode) { return 0; }
// XBOX 0x00172250 PC 0x00401000
void ADXM_Lock(void) {}
// XBOX 0x00172250 PC 0x00401000
void ADXM_Unlock(void) {}
// XBOX 0x00172250 PC 0x00401000
void ADXT_SetReloadSct(void *adxt, int sct) {}
// XBOX 0x00073670 PC 0x00401010
int ADXPS2_GetNumDataSjtmp(void *adxt, int ch) { return 0; }
/* XBOX: the next four are not in the PC program. adxExecute calls the first, adxQuit the others, as in the prototype. */
// XBOX 0x00073670
int ADXM_ExecMain(void) { return 0; }
// XBOX 0x00172250
void ADXT_DestroyAll(void) {}
// XBOX 0x00172250
void ADXT_Finish(void) {}
// XBOX 0x00172250
void ADXM_ShutdownThrd(void) {}

/* ---------------------------------------------------------------- functions whose own file is not known
   Whoever finds a function's real file moves it there.

   Konami's own library "kt". ktMtapBusy: is the adapter for four controllers at this socket busy? */
// XBOX 0x00073670 PC 0x00401010
int ktMtapBusy(int port) { return 0; }

/* XBOX: seven functions that the PC source has here are not in this file any more.
   - sysError is a real function on the Xbox, the screen that says the disc cannot be read: discErrorScreen in disc_error.c, 0x12260.
     ps2_sys.h makes the old name stand for it.
   - xbSaveMakeRoom stands in front of save_main.c's functions (0x16b510) and leads to the Xbox's own menu.
   - waitScreenNeeded asks the gamepads and stands in input.cpp (0x14fe0).
   - ktpoiPadSetActuater, ktpoiPadQuit, pcEmpty, deviceEmpty and pcSoundSetOutput (all PC 0x00401000, the PC's empty function) are not called
     in the Xbox program as far as it was followed, so nothing shows that the Xbox has them:
       ktpoiPadSetActuater: its one caller, sfPadActuatorStopAll (0x151b10), does not call the program's empty function 0x172250;
       ktpoiPadQuit: its one caller, sfPadQuit, has no place in the Xbox program, and SoftReset (main.c) lacks the prototype's call of it;
       pcEmpty: of the PC's callers, MakePauseTexture (0x157990), SwapFrameBuffer (0x157b10) and sfFilterSharpLow (0x163c30) do not call
         0x172250, the film player (0x1f030) does not either, and the two calls of the wait screen lead to pcPadForgetMissing (input.cpp);
       deviceEmpty: its one caller on the PC is d3dStart, which matches here without it;
       pcSoundSetOutput: nothing in the Xbox tree calls it.
     How the callers were looked at: `python3 -I tools/xbox/calls.py --to 0x172250`, and the instructions of each function named.
     No file of the Xbox tree calls any of the five any more, and ps2_sys.h does not declare them. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
