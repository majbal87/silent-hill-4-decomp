/* sh4/sys/sound/sd/sd.c: master volume, output and reverb. On the PS2 these are commands to the sound processor, gathered in a queue and
   sent together. Here they go into the queue too, but nothing sends or empties it: they have no effect, and once 63 are in it every
   further one is refused. What matters here is only sdVSync, which lets the sound engine (pc/sound) do its work.
   Not in the program: everything from sdCallRpc on, the sending of the queue. Nobody calls it (docs/evidence.md). */
#include "sys_sound_sd.h"
#include "ps2_sys.h"
#include <string.h>

/* commands; the names stand in the error texts below */
#define MSD_SYS_MVOL     0x16000000
#define MSD_SYS_REVERB   0x17000000             /* | the half ("core") of the sound chip, 0 or 1 */
#define MSD_SYS2_SET     0x2a000000             /* | the block */
#define QUEUE_SIZE       64

/* kinds of call to the sound processor: SD_RPC_SEND.command */
#define SD_RPC_OPERATE   0x1000000              /* the queue */
#define SD_RPC_DATA_PATH 0x2000000

/* SifRpcData and SifClientData are the PS2 library's sceSifRpcData and sceSifClientData. */
typedef struct { int result; char core_status[24][2]; char ctl_status[48]; short vab_status; short trg_status; int res; } SD_OPERATE_RESULT;
typedef struct { void *paddr; u32 pid; int tid; u32 mode; } SifRpcData;
typedef struct { SifRpcData rpcd; u32 command; void *buff; void *gp; void (*func)(void *); void *para; void *serve; } SifClientData;

/* ORDER */
static char vsdDataPath[128];
static SD_OPERATE_RESULT vsdOperateResult;
static u32 vsdRpcBuf[256];
static SifClientData vsdClientData;
static int vsdEntryCnt;                         /* commands gathered for the next sending ... */
static SD_OPERATE vsdEntryQue[QUEUE_SIZE];
static int vsdQueSend;                          /* 1: sent, but not answered yet */
static int vsdQueCnt;                           /* ... and those that are being sent */
static SD_OPERATE vsdOperateQue[QUEUE_SIZE];
static SD_OPERATE vsdEntryOldQue[QUEUE_SIZE];   /* those before; only kept, never read */
static int vsdEntryOldCnt;
static int vsdCallResult;

/* used only by the functions that are not in the program */
int sdSendOperate(void);
static void sdInitFig(void);
static int sdInitRpc(void);
static void sdInitOperateQue(int no);
static void sdInitEntryQue(int no);
static int sdSendDataPath(void);
static int sdSetWaveBlock(void);
static void sdEndCallRpc(void *data);
static void sdEndSendOperate(void *data);

/* Puts a command into the queue; returns -1 if it is full. */
int sdEntryOperate(int command, int data1, int data2, int data3)
{
    if (vsdEntryCnt >= QUEUE_SIZE - 1) return -1;
    vsdEntryQue[vsdEntryCnt].command = command;
    vsdEntryQue[vsdEntryCnt].data[0] = data1;
    vsdEntryQue[vsdEntryCnt].data[1] = data2;
    vsdEntryQue[vsdEntryCnt].data[2] = data3;
    vsdEntryCnt++;
    return 0;
}

/* sdSetOutput (PC 0x0056eba0, mono or stereo) is not in the Xbox program: its only caller, sdOutputMono (sf_sound.c), is not there, and
   sdSetMVol at 0x16ac60 is the first function of this file's range, right behind the jump table of sound.c's last function (sfSdPause, to 0x16ac54). */

// XBOX 0x0016ac60 PC 0x0056ebb0
int sdSetMVol(int vol)
{
    int tmp = sdEntryOperate(MSD_SYS_MVOL, vol, 0, 0);

    if (tmp < 0) {
        sfPrintfEXT("!!! sdSetMVol:sdEntryOperate Error(MSD_SYS_MVOL) !!!\n");
        return -1;
    }
    return 0;
}

// XBOX 0x0016acb0 PC 0x0056ec00
int sdSetReverb(int core, int type, int depth)
{
    int tmp = sdEntryOperate(MSD_SYS_REVERB | core, type, depth << 8 | depth, 0);

    if (tmp < 0) {
        sfPrintfEXT("!!! sdSetReverb:sdEntryOperate Error(MSD_SYS_REVERB) !!!\n");
        return -1;
    }
    return 0;
}

/* once a frame, from the main loop */
// XBOX 0x0016ad20 PC 0x0056ec70
int sdVSync(void)
{
    pcSoundExec();
    return 0;
}

/* ---------------------------------------------------------------- the PS2's side */

/* The start of the sound system. Here it only returns 0; sfSdInit in sound.c still calls it. */
// XBOX 0x00073670 PC 0x00401010
int sdInit(char *data_path, SD_INIT_ENV env)
{
    return 0;
}

/* one call to the sound processor; -1 while the one before is still under way */
int sdCallRpc(SD_RPC *data)
{
    int tmp;

    if (sceSifCheckStatRpc(&vsdClientData.rpcd)) return -1;
    if (data->end_func && data->end_param == 0) data->end_param = vsdRpcBuf;

    if (data->send.data_struct) {
        tmp = sceSifCallRpc(&vsdClientData, data->send.command, data->send.mode, data->send.data, data->send.data_size,
                            vsdRpcBuf, data->rec_size, (void (*)(void *))data->end_func, data->end_param);
    } else {
        vsdRpcBuf[0] = (u32)data->send.data;
        tmp = sceSifCallRpc(&vsdClientData, data->send.command, data->send.mode, vsdRpcBuf, data->send.data_size,
                            vsdRpcBuf, data->rec_size, (void (*)(void *))data->end_func, data->end_param);
    }

    if (tmp < 0) {
        sfPrintfEXT("!! sdCallRpc:sceSifCallRpc Error !!\n");
        return -1;
    }
    return 0;
}

/* Sends the commands gathered since the last time, or the last lot again as long as the sound processor has not confirmed it. */
int sdSendOperate(void)
{
    int i;
    SD_RPC data;
    int tmp;

    if (vsdQueSend == 0) {
        vsdEntryOldCnt = vsdQueCnt;
        memcpy(vsdEntryOldQue, vsdOperateQue, sizeof(vsdOperateQue));
        for (i = 0; i < vsdEntryCnt; i++) {
            memcpy(&vsdOperateQue[i], &vsdEntryQue[i], sizeof(vsdEntryQue[i]));
            sdInitEntryQue(i);
        }
        vsdQueCnt = vsdEntryCnt;
        vsdEntryCnt = 0;
    }

    data.send.command = SD_RPC_OPERATE;
    data.send.data = vsdOperateQue;
    data.send.data_struct = 1;
    data.send.data_size = vsdQueCnt * sizeof(vsdOperateQue[0]);
    data.send.mode = 1;
    data.rec_size = sizeof(vsdOperateResult);
    data.end_func = sdEndSendOperate;
    data.end_param = 0;
    tmp = sdCallRpc(&data);
    if (tmp) return -1;
    if (vsdQueSend == 0) {
        if (data.send.mode == 1) vsdQueSend = 1;
    }
    return 0;
}

static void sdInitFig(void)
{
    int i;

    vsdOperateResult.result = 0;
    vsdOperateResult.vab_status = 0;
    vsdOperateResult.trg_status = 0;
    for (i = 0; i < QUEUE_SIZE; i++) {
        sdInitOperateQue(i);
        sdInitEntryQue(i);
    }
    vsdQueCnt = 0;
    vsdEntryCnt = 0;
    vsdQueSend = 0;
}

static int sdInitRpc(void)
{
    int tmp;

    sceSifInitRpc(0);
    while (1) {
        tmp = sceSifBindRpc(&vsdClientData, 0x12345, 0);
        if (tmp < 0) {
            sfPrintfEXT("!! sdInitRpc:sceSifBindRpc Error !!\n");
            return -1;
        }
        if (vsdClientData.serve) break;
    }
    return 0;
}

static void sdInitOperateQue(int no)
{
    vsdOperateQue[no].command = 0;
    vsdOperateQue[no].data[0] = 0;
    vsdOperateQue[no].data[1] = 0;
    vsdOperateQue[no].data[2] = 0;
}

static void sdInitEntryQue(int no)
{
    vsdEntryQue[no].command = 0;
    vsdEntryQue[no].data[0] = 0;
    vsdEntryQue[no].data[1] = 0;
    vsdEntryQue[no].data[2] = 0;
}

static int sdSendDataPath(void)
{
    SD_RPC data;
    int tmp;

    data.send.command = SD_RPC_DATA_PATH;
    data.send.data = vsdDataPath;
    data.send.data_size = sizeof(vsdDataPath);
    data.send.data_struct = 1;
    data.send.mode = 0;
    data.rec_size = 16;
    data.end_func = sdEndCallRpc;
    data.end_param = 0;
    tmp = sdCallRpc(&data);
    if (tmp) {
        sfPrintfEXT("!!! sdSendDataPath:sdCallRpc Error !!!\n");
        return -1;
    }
    return 0;
}

/* divides the sound chip's memory, it seems among the six banks (sf_sound_data.c) */
static int sdSetWaveBlock(void)
{
    int i;
    int tmp;
    int block_size[6] = { 921600, 286720, 204800, 153600, 153600, 153600 };

    for (i = 0; i < 6; i++) {
        tmp = sdEntryOperate(MSD_SYS2_SET | i, block_size[i], 0, 0);
        if (tmp) {
            sfPrintfEXT("!!! sdSetWaveBlock:sdEntryOperate Error(MSD_SYS2_SET) !!!\n");
            return -1;
        }
    }
    return 0;
}

static void sdEndCallRpc(void *data)
{
    vsdCallResult = (int)data;
}

/* the sound processor's answer has come: the next lot may go */
static void sdEndSendOperate(void *data)
{
    memcpy(&vsdOperateResult, data, sizeof(vsdOperateResult));
    if (vsdOperateResult.result == 0) vsdQueSend = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
