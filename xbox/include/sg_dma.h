/* sglib/utility/dma: on the PS2, sending data to the graphics chips (DMA) and the memory it is prepared in. This version sends nothing:
   the calls can be passed over by a reader. What is left are the preparation of the queue and the buffers. Three files still fill
   one: sg_textureload.c, sg_emrender_vu0.c and sg_emrender_vu1.c, which also reads its own back. */
#ifndef SG_DMA_H
#define SG_DMA_H
#include "sh4.h"

typedef enum sgDmaChanNo { SG_DMA_VIF0, SG_DMA_VIF1, SG_DMA_GIF, SG_DMA_FROM_SPR = 8, SG_DMA_TO_SPR } sgDmaChanNo;    /* the PS2's channels */
#define SG_DMA_CHANNEL_MAX 10

/* ---------------------------------------------------------------- sg_dma.c. All but the first and sgDmaQuit are empty here */
void sgDmaInit(void);
void sgDmaQuit(void);                                                   /* Xbox and prototype, not PC */
void sgDmaSetChannel(sgDmaChanNo chan_no, int dir, int tte, int tie);
void sgDmaWait(sgDmaChanNo chan_no);
void sgDmaDrawPathWait(void);
void sgDmaSend(sgDmaChanNo chan_no, void *addr);
void sgDmaSendNToSPR(void *to_saddr, void *from_addr, int size);        /* the PS2's scratchpad */
void sgDmaSendNFromSPR(void *to_addr, void *from_saddr, int size);

/* ---------------------------------------------------------------- sg_dmabuffer.c: two buffers for each of the first three channels
   While one was sent, the other was filled. */
void sgDmaBufferInit(void);
void sgDmaBufferSet(sgDmaChanNo chan_no, void *addr, int size);     /* cuts the memory in two buffers */
void *sgDmaBufferGet(sgDmaChanNo chan_no);                          /* the buffer to write into now; never 0 here */
void sgDmaBufferFix(sgDmaChanNo chan_no, void *addr, int size);     /* `size` bytes were written there: the other buffer is next */

/* ---------------------------------------------------------------- sg_dmaqueue.c */
void sgDmaQueueInit(void);
void sgDmaQueueQuit(void);                                              /* Xbox and prototype, not PC */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
