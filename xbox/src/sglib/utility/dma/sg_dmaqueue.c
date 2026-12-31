/* sglib/utility/dma/sg_dmaqueue.c: a queue of DMA transfers for each of the PS2's ten channels (see sg_dma.c). A transfer is a "task": it was
   to be taken from the list of free tasks and hung into the ring of its channel.

   Only the preparation and the end are left on the Xbox: sgDmaInit calls sgDmaQueueInit at the start of the program, sgDmaQuit calls
   sgDmaQueueQuit, and nothing uses the queue in between. What the fields of a task behind next and prev were for can only be guessed from their
   names. */
#include <string.h>
#include "sg_dma.h"
#include "ps2_sys.h"

#define TASK_MAX 1024
typedef struct _DmaTask {
    struct _DmaTask *next;              /* 00 */
    struct _DmaTask *prev;              /* 04 */
    struct _DmaTask *wait;              /* 08 */
    void *addr;                         /* 0c */
    u32 chcr;                           /* 10 */
    u32 qwc;                            /* 14 */
    int chan_no;                        /* 18 */
    int executed;                       /* 1c */
    int set_wait;                       /* 20 */
    int task_id;                        /* 24 */
} _DmaTask;                             /* 0x28 bytes */

/* the channels' control registers; nothing uses them */
static u32 *chcr_addrs[SG_DMA_CHANNEL_MAX] = {
    (u32 *)0x10008000, (u32 *)0x10009000, (u32 *)0x1000a000, (u32 *)0x1000b000, (u32 *)0x1000b400,
    (u32 *)0x1000c000, (u32 *)0x1000c400, (u32 *)0x1000c800, (u32 *)0x1000d000, (u32 *)0x1000d400
};

static struct {
    _DmaTask task_queue[TASK_MAX];      /* 0000 */
    _DmaTask *free_head;                /* a000  the free tasks, linked by `next` */
    _DmaTask remain_heads[SG_DMA_CHANNEL_MAX]; /* a004  each channel's waiting tasks: rings, empty when the head points to itself */
    int stopped[SG_DMA_CHANNEL_MAX];    /* a194 */
} dma_queue_work;                       /* 0xa1bc bytes */
static int handler_func_id[SG_DMA_CHANNEL_MAX];         /* set to 0 and never to anything else, so sgDmaQueueQuit finds no handler to remove */

// XBOX 0x000329a0 PC 0x0042bab0
void sgDmaQueueInit(void)
{
    int i;
    _DmaTask *task;

    memset(&dma_queue_work, 0, sizeof dma_queue_work);
    task = dma_queue_work.task_queue;
    dma_queue_work.free_head = task;
    for (i = 0; i < TASK_MAX - 1; i++, task++) task->next = task + 1;
    task->next = 0;

    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) {
        task = &dma_queue_work.remain_heads[i];
        task->next = task;
        task->prev = task;
    }
    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) handler_func_id[i] = 0;
}

/* Takes the channels' interrupt handlers away and empties the queue. The developers' name (prototype); the PC program does not have it. */
// XBOX 0x00032ab0
void sgDmaQueueQuit(void)
{
    int i;

    DIntr();
    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) {
        if (handler_func_id[i]) ktDmaClearInterrupt(i);
    }
    EIntr();
    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) {
        if (handler_func_id[i]) {
            RemoveDmacHandler(i, handler_func_id[i]);
            handler_func_id[i] = 0;
        }
    }
    sgDmaQueueInit();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
