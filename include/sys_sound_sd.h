/* sh4/sys/sound/sd: the lowest layer, "sd". On the PS2 it talks to the sound program on the other processor; on the PC most of it hands the
   call to Konami's DirectSound code (pc_sound.h), and what is left of the PS2's command queue is filled but never sent. Only the files of the folder
   sd/ and sound code need this header; what the rest calls from there (sdTrg..., sdSet...) is declared in sys_sound.h. */
#ifndef SYS_SOUND_SD_H
#define SYS_SOUND_SD_H
#include "sys_sound.h"
#include "pc_sound.h"

/* the parts of a bank's file (sdLoadExec), and the type of sdTrgSetData. What is in each follows only from the names */
#define LOAD_PART_HD  0                         /* a table of the sounds */
#define LOAD_PART_BD  1                         /* the sounds; the memory they are sent to, trans_addr, is used for every bank */
#define LOAD_PART_TD  2                         /* the effects ("triggers") made of them */
#define LOAD_PARTS    3

typedef struct { int command; int data[3]; } SD_OPERATE;                            /* a place in the queue (sd.c) */
typedef struct { int step; int cnt; int id; char *trans_addr; } SD_LOAD_SYSTEM;     /* loading a bank (sd_load.c) */
typedef struct { int id; char *addr; } SD_LOAD_DATA;
typedef struct { char status; char reserve; int no; } SD_TRG_CTL;                   /* a slot: one sounding effect (sd_trg.c) */
/* one call to the PS2's sound processor */
typedef struct { u32 command; void *data; u32 data_size; int data_struct; u32 mode; int res[3]; } SD_RPC_SEND;
typedef struct { SD_RPC_SEND send; u32 rec_size; void *end_func; void *end_param; int res; } SD_RPC;

extern SD_TRG_CTL vsdTrgCtl[48];

/* These have no address of their own: sdEntryOperate stands inside sdSetMVol and sdSetReverb, the others are not in the PC program */
int sdEntryOperate(int command, int data1, int data2, int data3);
int sdCallRpc(SD_RPC *data);
int sdHeapInit(u32 size);
int sdHeapFree(void *addr);
u32 sdHeapGetMaxMemorySize(void);
int sdTrgGetDataStatus(int id);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
