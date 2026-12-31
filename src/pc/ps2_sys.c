/* pc/ps2_sys.c: empty stand-ins for functions of the PS2 that the game still calls: of its kernel, of Sony's libraries and of CRI's sound library ADX.
   On the PC they do nothing, or give 0. So what depends on them never happens: scePadPortOpen never says that it has opened a socket, and
   sceCdReadClock leaves the caller's clock as it is.
   At the end stand small functions that are neither Sony's nor CRI's.

   STAND-IN: in the program all empty functions have become one, and all that give 0 another. So it is proven where one of them is called, but not
   which: the names are those the prototype calls at the same places, but for the PC's own near the end. That
   all of them stood in one file, this one, is a guess (docs/evidence.md). */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "ps2_sys.h"
#include "sys_storage_mc.h"             /* xbSave... */

/* ---------------------------------------------------------------- the kernel */
// PC 0x00401000
void FlushCache(int operation) {}
// PC 0x00401000
void SyncDCache(void *begin, void *end) {}
// PC 0x00401010
int AddIntcHandler(int cause, int (*handler)(int), int next) { return 0; }

/* ---------------------------------------------------------------- the clock of the disc drive (libcdvd) and the drawing path (libgraph) */
// PC 0x00401010
int sceCdReadClock(void *clock) { return 0; }
// PC 0x00401010
int sceGsSyncPath(int mode, unsigned short timeout) { return 0; }

/* ---------------------------------------------------------------- the controllers (libpad); pc/kt_libpad.c calls them */
// PC 0x00401010
int scePadPortOpen(int port, int slot, void *addr) { return 0; }
// PC 0x00401010
int scePadPortClose(int port, int slot) { return 0; }
// PC 0x00401010
int scePadRead(int port, int slot, unsigned char *rdata) { return 0; }
// PC 0x00401010
int scePadGetState(int port, int slot) { return 0; }
// PC 0x00401010
int scePadGetReqState(int port, int slot) { return 0; }
// PC 0x00401010
int scePadInfoAct(int port, int slot, int act, int term) { return 0; }
// PC 0x00401010
int scePadInfoMode(int port, int slot, int term, int offs) { return 0; }
// PC 0x00401010
int scePadSetMainMode(int port, int slot, int offs, int lock) { return 0; }
// PC 0x00401010
int scePadSetActDirect(int port, int slot, void *data) { return 0; }
// PC 0x00401010
int scePadSetActAlign(int port, int slot, void *data) { return 0; }
// PC 0x00401010
int scePadInfoPressMode(int port, int slot) { return 0; }
// PC 0x00401010
int scePadEnterPressMode(int port, int slot) { return 0; }
// PC 0x00401010
int scePadExitPressMode(int port, int slot) { return 0; }

/* ---------------------------------------------------------------- talking to the sound processor (sifrpc, sifcmd)
   Only functions of sd.c and sd_load.c that are not in the PC program call these. So nothing shows what they give, and the 0 is our choice.
   The structures are Sony's sceSifRpcData, sceSifClientData and sceSifDmaData; sd.c and sd_load.c have them. */
void sceSifInitRpc(unsigned int mode) {}
int sceSifBindRpc(void *client, unsigned int number, unsigned int mode) { return 0; }
int sceSifCheckStatRpc(void *rpcd) { return 0; }
int sceSifCallRpc(void *client, unsigned int command, unsigned int mode, void *send, int send_size, void *receive, int receive_size, void (*end_func)(void *),
    void *end_param) { return 0; }
unsigned int sceSifSetDma(void *data, int num) { return 0; }
int sceSifDmaStat(unsigned int que) { return 0; }

/* ---------------------------------------------------------------- CRI's ADX library (sh4/sys/sound/adx_main.c and sound.c call these) */
// PC 0x00401000
void ADXPS2_SetupHostFs(void *prm) {}
// PC 0x00401000
void ADXPS2_SetupDvdFs(void *prm) {}
// PC 0x00401010
int ADXPS2_LoadFcacheDvd(void *prm) { return 0; }
// PC 0x00401000
void ADXM_SetupThrd(int mode) {}
// PC 0x00401000
void ADXM_SetCbErr(void (*func)(void), void *obj) {}
// PC 0x00401000
void ADXPS2_SetOutputDebugLevel(int num) {}
// PC 0x00401010
int ADXM_ExecVint(int mode) { return 0; }
// PC 0x00401000
void ADXM_Lock(void) {}
// PC 0x00401000
void ADXM_Unlock(void) {}
// PC 0x00401000
void ADXT_SetReloadSct(void *adxt, int sct) {}
// PC 0x00401010
int ADXPS2_GetNumDataSjtmp(void *adxt, int ch) { return 0; }

/* ---------------------------------------------------------------- functions whose own file is not known
   Whoever finds a function's real file moves it there.

   Konami's own library "kt". ktMtapBusy: is the adapter for four controllers at this socket busy? The other two belong to the PS2's code for
   controllers; sf_pad2.c calls them. */
// PC 0x00401010
int ktMtapBusy(int port) { return 0; }
// PC 0x00401000
void ktpoiPadSetActuater(int pad_number, int act_number, int level, int timer) {}
// PC 0x00401000
void ktpoiPadQuit(void) {}

/* The PC developers' own, named here after the places that call them. pcEmpty: in many places of the drawing code, between calls of Direct3D.
   deviceEmpty: gets the Direct3D device once the window is shown. sysError: where something has gone wrong (a sound pack that does not load, a file
   that does not open), but also before and after a reset of the device. pcSoundSetOutput: gets sdSetOutput's parameter. waitScreenNeeded: must the
   wait screen (wait_screen.c) be shown? */
// PC 0x00401000
void pcEmpty(void) {}
// PC 0x00401000
void deviceEmpty(void *device) {}
// PC 0x00401000
void sysError() {}
// PC 0x00401000
void pcSoundSetOutput(int output) {}
// PC 0x00401010
int waitScreenNeeded(int *what) { return 0; }

/* Left over from the Xbox version, it seems. save_main.c would call it in two places, when there is no room for a saved game and the player presses
   "cancel": perhaps it led to that console's own menu for making room. If it returned 0, save_main.c would go on to its next step; it returns 1. The
   PC version never comes to either place (FreeCheck and McCheckStart).
   STAND-IN: that it asks xbSaveHasDrive is our choice; it could be another function that returns 1. */
// PC 0x004d27b0
int xbSaveMakeRoom(int blocks) { return xbSaveHasDrive(); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
