/* pc/ps2_sys.c: what is left of the PS2's own system: functions of its kernel and of Sony's and CRI's libraries that the program still calls. They
   do nothing and return 0, a few 1 (see there), so a reader can pass over the calls. The names are Sony's and CRI's.
   At the end stand three functions that are neither, and the memory that replaces the PS2's scratchpad. */
#ifndef PS2_SYS_H
#define PS2_SYS_H

/* ---------------------------------------------------------------- the kernel, the disc drive's clock, the drawing path */

void FlushCache(int operation);
void SyncDCache(void *begin, void *end);
#define INTC_VBLANK_S 2                         /* cause: the vertical blank begins */
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int DisableIntc(int cause);
int EIntr(void);
int DIntr(void);
int RemoveDmacHandler(int chan_no, int handler_id);
void ktDmaClearInterrupt(int chan_no);          /* Konami's */
int sceCdReadClock(void *clock);                /* writes nothing */
int sceGsSyncPath(int mode, unsigned short timeout);

/* ---------------------------------------------------------------- the start and the soft reset. XBOX only: ColdInit and SoftReset in main.c. Each leads to
   one of three shared functions of the Xbox program: nothing, 0 or 1 comes back */

int sceCdInit(int init_mode);                   /* returns 1 */
int sceCdMmode(int media);                      /* returns 1 */
int sceSifRebootIop(const char *img);           /* returns 0, as the next four */
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
int sceSifLoadFileReset(void);
int sceFsReset(void);
void sceDevVif0Reset(void);
void sceDevVu0Reset(void);
void sceGsResetPath(void);
int sceDmaReset(int mode);                      /* returns 0 */
int scePadInit(int mode);                       /* returns 0 */
int sceGsSyncV(int mode);                       /* returns 1 */
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);

/* ---------------------------------------------------------------- libpad: the controllers. pc/kt_libpad.c calls them */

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
   Only functions of sd.c and sd_load.c that are not in the program call them. client, rpcd, data: Sony's sceSifClientData,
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
int ADXM_ExecMain(void);                        /* XBOX: these four are not on the PC */
void ADXT_DestroyAll(void);
void ADXT_Finish(void);
void ADXM_ShutdownThrd(void);

/* ---------------------------------------------------------------- others
   The first is of Konami's library "kt"; that it belongs to ps2_sys.c is a guess (see there). The other two stand in files of their own on the Xbox. */

int ktMtapBusy(int port);                       /* 1: the adapter for four controllers at this socket is busy: no controller is opened there */
void discErrorScreen();                         /* XBOX: what the PC source calls sysError is a real function here, the screen that says the disc
                                                   cannot be read (pc/disc_error.c, 0x12260; the name is ours). It never returns */
#define sysError discErrorScreen                /* the PC source's name for it, which the callers still write (the PC's is empty) */
int waitScreenNeeded(int *what);                /* XBOX: pc/input.cpp, 0x14fe0: 1: a gamepad that was used is missing; what: its socket */

/* ---------------------------------------------------------------- the scratchpad
   The PS2 has 16 KB of very fast memory at 0x70000000. Here ordinary memory stands in its place, two pieces of it. */

extern char pc_scratchpad[0x4000];                              /* the enemies' (en_common.c) */
extern char pc_scratchpad2[0x4000];       /* everybody else's (pc/place_mark_lost.c). XBOX: 0x4000 bytes, not the PC's 0x40000: at 0xfb52c0,
                                             and d3d_param follows at 0xfb92c0 */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
