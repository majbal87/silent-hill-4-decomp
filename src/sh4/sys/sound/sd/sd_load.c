/* sh4/sys/sound/sd/sd_load.c: loading of sound data. The PC has all effects in one file (sound\sound.pac) and loads nothing here: an entry
   only stops the sounds of the bank it would replace, and the load is over as soon as it is asked for. Not even that happens, because
   sf_sound_data.c never has anything to enter.

   Not in the PC program, because nobody calls them: sdLoadInit, sdLoadExec and the four helpers below it (docs/evidence.md). */
#include "sys_sound_sd.h"
#include "ps2_sys.h"
#include <string.h>

#define LOAD_ENTRIES 8

/* the parts of a bank's file, as sdTrgSetData knows them too. What is in each follows only from the names */
#define LOAD_PART_HD  0                         /* a table of the sounds */
#define LOAD_PART_BD  1                         /* the sounds; the memory they are sent to, trans_addr, is used for every bank */
#define LOAD_PART_TD  2                         /* the effects ("triggers") made of them */
#define LOAD_PARTS    3

/* the steps of sdLoadExec, for one entry; vsdLoadSystem.step */
#define LOAD_NONE     0
#define LOAD_NEXT     1
#define LOAD_STOP     2                         /* stop the bank's effects ... */
#define LOAD_RESET    3                         /* ... take its data out ... */
#define LOAD_GONE     4                         /* ... wait until they are gone */
#define LOAD_OPEN     5
#define LOAD_SEND     6                         /* these two for each part */
#define LOAD_SENT     10
#define LOAD_READY    11

typedef struct { int type; u32 que; char *addr; int res; } SD_LOAD_DMA;             /* the part under way: LOAD_PART_..., and where it goes */
typedef struct { u32 ver; u32 num; u32 ofs; u32 res; } SD_LOAD_BIN_HEAD;            /* the start of a bank's file; num: how many parts */
typedef struct { u32 ofs; u32 size; } SD_LOAD_BIN_DATA;                             /* a part; ofs: in the file in sectors, later an address */
typedef struct { u32 data; u32 addr; u32 size; u32 mode; } SD_SIF_DMA_DATA;         /* the PS2 library's sceSifDmaData */

/* ORDER */
static SD_LOAD_SYSTEM vsdLoadSystem;
static SD_LOAD_DATA vsdLoadData[LOAD_ENTRIES];
static SD_LOAD_DMA vsdLoadDma;
static SD_LOAD_BIN_DATA vsdLoadBinData[LOAD_PARTS];
static SD_LOAD_BIN_HEAD vsdLoadBinHead;

/* used only by the functions that are not in the PC program */
static void sdLoadInitFig(int first);
static void sdLoadInitData(int id);
static u32 sdLoadSetDma(char *ee_addr, char *iop_addr, u32 size, int wait);
static int sdLoadCheckDma(int id);

int sdLoadInit(void)
{
    sdLoadInitFig(1);
    vsdLoadSystem.trans_addr = sdHeapMalloc(0x50000);
    if (vsdLoadSystem.trans_addr == 0) return -1;
    return 0;
}

/* Enters a bank to be loaded; sdLoadStart begins with what has been entered. After eight entries it would refuse every further one: cnt is set
   back only by sdLoadInitFig, which the PC never calls. */
// PC 0x0056ec80
int sdLoadEntry(int id, char *addr)
{
    if (vsdLoadSystem.step != LOAD_NONE || vsdLoadSystem.cnt >= LOAD_ENTRIES) return -1;

    sdTrgStopVab(id);
    vsdLoadData[vsdLoadSystem.cnt].id = id;
    vsdLoadData[vsdLoadSystem.cnt].addr = addr;
    vsdLoadSystem.cnt++;
    return 0;
}

// PC 0x0056ecd0
int sdLoadStart(void)
{
    if (vsdLoadSystem.step != LOAD_NONE) return -1;
    vsdLoadSystem.step = LOAD_NEXT;
    vsdLoadSystem.id = 0;
    return 0;
}

/* Returns 0: everything is loaded. */
// PC 0x0056ed00
int sdLoadCheckStatus(void)
{
    vsdLoadSystem.step = LOAD_NONE;
    return 0;
}

/* one step of the PS2's load: stop the bank's sounds, take the old data out, send the three parts of the new data to the sound processor */
void sdLoadExec(void)
{
    int i;
    int tmp;

    switch (vsdLoadSystem.step) {
    case LOAD_NONE:
        break;
    case LOAD_NEXT:
        if (vsdLoadSystem.id >= vsdLoadSystem.cnt) {
            sdLoadInitFig(0);
            break;
        }
        vsdLoadSystem.step = LOAD_STOP;
    /* fall through */
    case LOAD_STOP:
        sdTrgStopVab(vsdLoadData[vsdLoadSystem.id].id);
        vsdLoadSystem.step = LOAD_RESET;
        break;
    case LOAD_RESET:
        if (sdTrgGetVabStatus(vsdLoadData[vsdLoadSystem.id].id)) {
            tmp = sdTrgResetData(vsdLoadData[vsdLoadSystem.id].id);
            if (tmp == 0) vsdLoadSystem.step = LOAD_GONE;
        } else {
            vsdLoadSystem.step = LOAD_OPEN;
        }
        break;
    case LOAD_GONE:
        if (sdTrgGetVabStatus(vsdLoadData[vsdLoadSystem.id].id)) break;
        vsdLoadSystem.step = LOAD_OPEN;
    /* fall through */
    case LOAD_OPEN:                             /* the table at the start of the file */
        memcpy(&vsdLoadBinHead, vsdLoadData[vsdLoadSystem.id].addr, sizeof(vsdLoadBinHead));
        memcpy(vsdLoadBinData, vsdLoadData[vsdLoadSystem.id].addr + sizeof(vsdLoadBinHead), vsdLoadBinHead.num * sizeof(vsdLoadBinData[0]));
        for (i = 0; (u32)i < vsdLoadBinHead.num; i++) {
            vsdLoadBinData[i].ofs <<= 11;
            vsdLoadBinData[i].ofs += (u32)vsdLoadData[vsdLoadSystem.id].addr;
        }
        vsdLoadDma.type = LOAD_PART_HD;
        vsdLoadDma.addr = sdHeapMalloc(vsdLoadBinData[vsdLoadDma.type].size);
        vsdLoadSystem.step = LOAD_SEND;
    /* fall through */
    case LOAD_SEND:
        vsdLoadDma.que = sdLoadSetDma((char *)vsdLoadBinData[vsdLoadDma.type].ofs, vsdLoadDma.addr, vsdLoadBinData[vsdLoadDma.type].size, 0);
        if (vsdLoadDma.que) vsdLoadSystem.step = LOAD_SENT;
        break;
    case LOAD_SENT:
        if (sdLoadCheckDma(vsdLoadDma.que) >= 0) break;
        tmp = sdTrgSetData(vsdLoadDma.type, vsdLoadData[vsdLoadSystem.id].id, vsdLoadDma.addr, vsdLoadBinData[vsdLoadDma.type].size);
        if (tmp) break;
        switch (vsdLoadDma.type) {
        case LOAD_PART_HD:
            vsdLoadDma.type = LOAD_PART_BD;
            vsdLoadDma.addr = vsdLoadSystem.trans_addr;
            vsdLoadSystem.step = LOAD_SEND;
            break;
        case LOAD_PART_BD:
            vsdLoadDma.type = LOAD_PART_TD;
            vsdLoadDma.addr = sdHeapMalloc(vsdLoadBinData[vsdLoadDma.type].size);
            vsdLoadSystem.step = LOAD_SEND;
            break;
        case LOAD_PART_TD:
            vsdLoadSystem.step = LOAD_READY;
            break;
        }
        break;
    case LOAD_READY:                            /* until the sound processor says that it knows the bank */
        if (sdTrgGetVabStatus(vsdLoadData[vsdLoadSystem.id].id) == 0) break;
        sdLoadInitData(vsdLoadSystem.id);
        vsdLoadSystem.id++;
        vsdLoadSystem.step = LOAD_NEXT;
        break;
    }
}

static void sdLoadInitFig(int first)
{
    int i;

    vsdLoadSystem.step = LOAD_NONE;
    vsdLoadSystem.cnt = 0;
    vsdLoadSystem.id = -1;
    if (first) vsdLoadSystem.trans_addr = 0;
    for (i = 0; i < LOAD_ENTRIES; i++) sdLoadInitData(i);
    vsdLoadDma.type = -1;
    vsdLoadDma.que = -1;
    vsdLoadDma.addr = 0;
}

static void sdLoadInitData(int id)
{
    vsdLoadData[id].id = -1;
    vsdLoadData[id].addr = 0;
}

/* hands a block to the sound processor; gives the number of the transfer, 0 if it could not be started */
static u32 sdLoadSetDma(char *ee_addr, char *iop_addr, u32 size, int wait)
{
    SD_SIF_DMA_DATA dma_data;
    u32 dma_que;

    if (size > 0x100000) return 0;
    dma_data.data = (u32)ee_addr;
    dma_data.addr = (u32)iop_addr;
    dma_data.size = size;
    dma_data.mode = 0;
    dma_que = sceSifSetDma(&dma_data, 1);
    if (dma_que == 0) return 0;
    if (wait) {
        while (sceSifDmaStat(dma_que) >= 0) ;
    }
    return dma_que;
}

static int sdLoadCheckDma(int id)
{
    return sceSifDmaStat(id);
}
