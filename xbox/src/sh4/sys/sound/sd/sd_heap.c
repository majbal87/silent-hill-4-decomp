/* sh4/sys/sound/sd/sd_heap.c: the memory of the PS2's sound processor, handed out in blocks. vsdHeapHead lists the blocks in the order in which
   they lie in memory, free ones and those in use.

   Dead code: nobody calls it here, and no function of this file is in the program (docs/evidence.md). */
#define NO_PC_FLOATS                    /* see sh4.h: of sd.c, sd_heap.c, sd_load.c, sd_trg.c and mc_sys.c the Xbox program has the three
                                           numbers for 2 only. Which ones cannot be told from the program; that this one lacks them is a guess */
#include "sys_sound_sd.h"
#include <string.h>

#define HEAP_BLOCKS 32
#define SD_RPC_HEAP 0x3000000                   /* a call to the sound processor, as SD_RPC_OPERATE in sd.c */

typedef struct { int id; int tail; u32 size; char *addr; } SD_HEAP;                             /* what the sound processor answers */
typedef struct {
    char *top;
    char *end;
    int malloc;                                 /* 1: the sound processor has answered */
    short align;
    short block_num;                            /* how many entries of vsdHeapHead are used */
} SD_HEAP_SYSTEM;
typedef struct { char *addr; u32 size; int enable; } SD_HEAP_HEAD;                              /* a block; enable: it is in use */

/* ORDER */
static SD_HEAP vsdHeap;
static SD_HEAP_SYSTEM vsdHeapSystem;
static SD_HEAP_HEAD vsdHeapHead[HEAP_BLOCKS];

static void sdHeapInitFig(void);
static void sdHeapInitHead(int id);
static char *sdHeapAlignAddr(char *addr);
static void sdHeapEndMalloc(void *data);

/* asks the sound processor for its memory and waits until it is there */
int sdHeapInit(u32 size)
{
    SD_RPC data;

    sdHeapInitFig();
    vsdHeap.id = 0;
    vsdHeap.tail = 0;
    vsdHeap.size = size;

    data.send.command = SD_RPC_HEAP;
    data.send.data = &vsdHeap;
    data.send.data_size = sizeof(vsdHeap);
    data.send.data_struct = 1;
    data.send.mode = 1;
    data.rec_size = sizeof(vsdHeap);
    data.end_func = sdHeapEndMalloc;
    data.end_param = 0;
    if (sdCallRpc(&data)) {
        sfPrintfEXT("!!! sdHeapInit:sdCallRpc Error !!!\n");
        return -1;
    }
    while (vsdHeapSystem.malloc == 0) sdVSync();
    return 0;
}

/* the first free block that is large enough; what is left of it becomes a block of its own */
char *sdHeapMalloc(u32 size)
{
    int i;
    int id;
    char *addr;

    if (sdHeapGetMaxMemorySize() < size) {
        sfPrintfEXT("!!! sdHeapMalloc:Memory Size Over !!!\n");
        return 0;
    }
    for (id = 0; vsdHeapHead[id].size < size || vsdHeapHead[id].enable; id++) {}
    addr = vsdHeapHead[id].addr;
    if (vsdHeapSystem.block_num >= HEAP_BLOCKS) {
        sfPrintfEXT("!!! sdHeapMalloc:Memory Block Over !!!\n");
        return 0;
    }

    if (vsdHeapHead[id].size == size) {
        vsdHeapHead[id].enable = 1;
    } else {
        for (i = vsdHeapSystem.block_num; i > id + 1; i--) vsdHeapHead[i] = vsdHeapHead[i - 1];
        vsdHeapHead[i].addr = vsdHeapHead[id].addr + size;
        vsdHeapHead[i].size = vsdHeapHead[id].size - size;
        vsdHeapHead[i].enable = 0;
        vsdHeapHead[id].size = size;
        vsdHeapHead[id].enable = 1;
        vsdHeapSystem.block_num++;
    }
    return addr;
}

/* gives a block back and joins it with a free one before and behind it */
int sdHeapFree(void *addr)
{
    int i;
    int id;

    for (id = 0; ; id++) {
        if (id == HEAP_BLOCKS) {
            sfPrintfEXT("!!! sdHeapFree Error !!!\n");
            return -1;
        }
        if (vsdHeapHead[id].addr == addr) break;
    }

    if (id > 0 && !vsdHeapHead[id - 1].enable) {
        vsdHeapHead[id - 1].size += vsdHeapHead[id].size;
        for (i = id; i < vsdHeapSystem.block_num - 1; i++) vsdHeapHead[i] = vsdHeapHead[i + 1];
        sdHeapInitHead(i);
        vsdHeapSystem.block_num--;
        id--;
    }
    if (id < vsdHeapSystem.block_num - 1 && !vsdHeapHead[id + 1].enable) {
        vsdHeapHead[id].size += vsdHeapHead[id + 1].size;
        vsdHeapHead[id].enable = 0;
        for (i = id + 1; i < vsdHeapSystem.block_num - 1; i++) vsdHeapHead[i] = vsdHeapHead[i + 1];
        sdHeapInitHead(i);
        vsdHeapSystem.block_num--;
    }
    vsdHeapHead[id].enable = 0;
    return 0;
}

/* how large a block can still be had; the last of the 32 is not looked at */
u32 sdHeapGetMaxMemorySize(void)
{
    int i;
    u32 size = 0;

    for (i = 0; i < HEAP_BLOCKS - 1; i++) {
        if (vsdHeapHead[i].size >= size && !vsdHeapHead[i].enable) size = vsdHeapHead[i].size;
    }
    return size;
}

static void sdHeapInitFig(void)
{
    int i;

    vsdHeap.id = 0;
    vsdHeap.tail = 0;
    vsdHeap.size = 0;
    vsdHeapSystem.top = 0;
    vsdHeapSystem.end = 0;
    vsdHeapSystem.malloc = 0;
    vsdHeapSystem.align = 0;
    vsdHeapSystem.block_num = 0;
    for (i = 0; i < HEAP_BLOCKS; i++) sdHeapInitHead(i);
}

static void sdHeapInitHead(int id)
{
    vsdHeapHead[id].addr = 0;
    vsdHeapHead[id].size = 0;
    vsdHeapHead[id].enable = 0;
}

static char *sdHeapAlignAddr(char *addr)
{
    return (char *)(((u32)addr + vsdHeapSystem.align - 1) / vsdHeapSystem.align * vsdHeapSystem.align);
}

/* the sound processor has answered: all its memory is one free block */
static void sdHeapEndMalloc(void *data)
{
    memcpy(&vsdHeap, data, sizeof(vsdHeap));
    vsdHeapSystem.align = 64;
    vsdHeapSystem.top = sdHeapAlignAddr(vsdHeap.addr);
    vsdHeapSystem.end = sdHeapAlignAddr(vsdHeapSystem.top + vsdHeap.size);
    vsdHeapSystem.malloc = 1;
    vsdHeapSystem.block_num = 1;
    vsdHeapHead[0].addr = vsdHeapSystem.top;
    vsdHeapHead[0].size = vsdHeap.size;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
