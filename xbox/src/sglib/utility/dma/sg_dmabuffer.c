/* sglib/utility/dma/sg_dmabuffer.c: see sg_dma.h. Not in the program: sgDmaBufferSize, sgDmaBufferFullAllocate,
   sgDmaBufferFullAllocateFix, sgDmaBufferStartPileUpMode, sgDmaBufferEndPileUpMode. So pile_up is always 0. */
#include <stdio.h>
#include <string.h>
#include "sg_dma.h"

/* the fields' names are the developers', the structure's is ours */
typedef struct {
    u8 *buffer_addr[2];                 /* 00 */
    int buffer_no;                      /* 08  the one being filled */
    int size1;                          /* 0c  size of one buffer */
    int pile_up;                        /* 10  1: both buffers are used as one large one */
    int piled_size;                     /* 14 */
} DmaBufferWork;                        /* 0x18 bytes */
static DmaBufferWork buf_work[3];
static int initialized[3];

/* (clears the whole table three times over, as in the game) */
// XBOX 0x00032800 PC 0x0042b910
void sgDmaBufferInit(void)
{
    int i;
    memset(initialized, 0, sizeof initialized);
    for (i = 0; i < 3; i++) memset(buf_work, 0, sizeof buf_work);
}

// XBOX 0x00032830 PC 0x0042b940
void sgDmaBufferSet(sgDmaChanNo chan_no, void *addr, int size)
{
    int size1;
    DmaBufferWork *work;

    if (!addr) return;
    if (size < 0x1000) {
        printf("sgDmaBufferSet:too small memory size : channel %d\n", chan_no);
        return;
    }
    work = &buf_work[chan_no];
    size1 = size / 2;
    memset(addr, 0, size);
    work->buffer_addr[0] = addr;
    work->buffer_addr[1] = (u8 *)addr + size1;
    work->size1 = size1;
    work->buffer_no = 0;
    initialized[chan_no] = 1;
    printf("buffer0:%p\n", work->buffer_addr[0]);
    printf("buffer1:%p\n", work->buffer_addr[1]);
}

// XBOX 0x000328d0 PC 0x0042b9e0
void *sgDmaBufferGet(sgDmaChanNo chan_no)
{
    DmaBufferWork *work = &buf_work[chan_no];

    if (buf_work[chan_no].pile_up) {
        if (work->size1 * 2 - work->piled_size < 0x1000) return 0;
        return work->buffer_addr[0] + work->piled_size;
    }
    return work->buffer_addr[work->buffer_no];
}

/* The prototype's gets `addr` too, but does not look at it. */
// XBOX 0x00032920 PC 0x0042ba30
void sgDmaBufferFix(sgDmaChanNo chan_no, void *addr, int size)
{
    DmaBufferWork *work = &buf_work[chan_no];

    if (!buf_work[chan_no].pile_up && addr != work->buffer_addr[work->buffer_no]) printf("addr:%p  buffer:%p\n", addr, work->buffer_addr[work->buffer_no]);
    if (buf_work[chan_no].pile_up) {
        work->piled_size += (size + 15) / 16 * 16;
    } else if (size) {
        work->buffer_no++;
        work->buffer_no &= 1;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
