/* src/pc/ps2_sys.c: what is left of the PS2's own system: functions of its kernel and of Sony's and CRI's libraries that the program still calls. On the
   PC they do nothing and return 0, so a reader can pass over the calls. The names are Sony's and CRI's.
   At the end stand small functions that are neither, also empty, and the memory that replaces the PS2's scratchpad. */
#ifndef PS2_SYS_H
#define PS2_SYS_H

/* ---------------------------------------------------------------- the kernel, the disc drive's clock, the drawing path */

void FlushCache(int operation);
void SyncDCache(void *begin, void *end);
#define INTC_VBLANK_S 2                         /* cause: the vertical blank begins */
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int EIntr(void);
int DIntr(void);
int sceCdReadClock(void *clock);                /* writes nothing */
int sceGsSyncPath(int mode, unsigned short timeout);

/* ---------------------------------------------------------------- libpad: the controllers. src/pc/kt_libpad.c calls them */

int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);              /* how the last order went: SCE_PAD_REQ_... */
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadInfoAct(int port, int slot, int act, int term);       /* act -1: how many motors there are */
int scePadInfoPressMode(int port, int slot);
int scePadPortOpen(int port, int slot, void *addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *rdata);       /* the number of bytes read */
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadSetActAlign(int port, int slot, void *data);
int scePadSetActDirect(int port, int slot, void *data);
int scePadEnterPressMode(int port, int slot);
int scePadExitPressMode(int port, int slot);

/* ---------------------------------------------------------------- sifrpc, sifcmd: talking to the sound processor
   Only functions of sd.c and sd_load.c that are not in the PC program call them. client, rpcd, data: Sony's sceSifClientData,
   sceSifRpcData, sceSifDmaData */
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(void *client, unsigned int number, unsigned int mode);
int sceSifCheckStatRpc(void *rpcd);
int sceSifCallRpc(void *client, unsigned int command, unsigned int mode, void *send, int send_size, void *receive, int receive_size,
                  void (*end_func)(void *), void *end_param);
unsigned int sceSifSetDma(void *data, int num);
int sceSifDmaStat(unsigned int que);

/* ---------------------------------------------------------------- CRI's sound library ADX */

void ADXPS2_SetupHostFs(void *prm);
void ADXPS2_SetupDvdFs(void *prm);
int ADXPS2_LoadFcacheDvd(void *prm);
void ADXPS2_SetOutputDebugLevel(int num);
int ADXPS2_GetNumDataSjtmp(void *adxt, int ch);
void ADXM_SetupThrd(int mode);
void ADXM_SetCbErr(void (*func)(void), void *obj);
int ADXM_ExecVint(int mode);
void ADXM_Lock(void);                           /* around the checks of a stream's two halves */
void ADXM_Unlock(void);
void ADXT_SetReloadSct(void *adxt, int sct);

/* ---------------------------------------------------------------- others
   That these belong to ps2_sys.c is a guess (see there). The first three are of Konami's library "kt", the rest the PC developers' own, named after the
   places that call them. */

int ktMtapBusy(int port);                       /* 1: the adapter for four controllers at this socket is busy: no controller is opened there */
void ktpoiPadSetActuater(int pad_number, int act_number, int level, int timer);
void ktpoiPadQuit(void);
void pcEmpty(void);                             /* between calls of Direct3D, in the drawing code */
void sysError();                                /* where something has gone wrong, and around a reset of the device. MATCH: no parameter list, for
                                                   d3d_device.c hands over the device once */
void deviceEmpty(void *device);
void pcSoundSetOutput(int output);
int waitScreenNeeded(int *what);                /* returns 0: the wait screen never comes */

/* ---------------------------------------------------------------- the scratchpad
   The PS2 has 16 KB of very fast memory at 0x70000000. Here ordinary memory stands in its place, two pieces of it. */

extern char pc_scratchpad[0x4000];                              /* the enemies'. MATCH: declared without the 16-byte alignment it has */
extern __declspec(align(16)) char pc_scratchpad2[0x40000];      /* everybody else's, 16 times as large (src/pc/place_mark_lost.c) */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
