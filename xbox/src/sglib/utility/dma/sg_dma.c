/* sglib/utility/dma/sg_dma.c: DMA, the PS2's hardware that moves data on its own while the program goes on: packets to the vector units and the
   graphics chip, and blocks between main memory and the fast scratchpad. It has ten channels (sgDmaChanNo), each with its own registers.

   The Xbox, like the PC, has no such hardware. The game still calls these functions, but all of them except sgDmaInit and sgDmaQuit are empty:
   nothing is sent, nothing is copied, and nobody has to wait. sgDmaQuit is in the Xbox program and the prototype, not in the PC program. */
#include "sg_dma.h"

static struct {
    u32 *chcr_addr;                     /* the channel's control register: an address in the PS2, never used here */
    int queue_mode_status;              /* set to 0 at the start, and never read */
} dma_channels[SG_DMA_CHANNEL_MAX] = {
    { (u32 *)0x10008000 }, { (u32 *)0x10009000 }, { (u32 *)0x1000a000 }, { (u32 *)0x1000b000 }, { (u32 *)0x1000b400 },
    { (u32 *)0x1000c000 }, { (u32 *)0x1000c400 }, { (u32 *)0x1000c800 }, { (u32 *)0x1000d000 }, { (u32 *)0x1000d400 }
};

/* The channels' other registers: tag address (0: the channel has none), address, length. Nothing uses them. */
static u32 *tadr_addrs[SG_DMA_CHANNEL_MAX] = {
    (u32 *)0x10008030, (u32 *)0x10009030, (u32 *)0x1000a030, 0, (u32 *)0x1000b430, 0, (u32 *)0x1000c430, 0, 0, (u32 *)0x1000d430
};
static u32 *madr_addrs[SG_DMA_CHANNEL_MAX] = {
    (u32 *)0x10008010, (u32 *)0x10009010, (u32 *)0x1000a010, (u32 *)0x1000b010, (u32 *)0x1000b410,
    (u32 *)0x1000c010, (u32 *)0x1000c410, (u32 *)0x1000c810, (u32 *)0x1000d010, (u32 *)0x1000d410
};
static u32 *qwc_addrs[SG_DMA_CHANNEL_MAX] = {
    (u32 *)0x10008020, (u32 *)0x10009020, (u32 *)0x1000a020, (u32 *)0x1000b020, (u32 *)0x1000b420,
    (u32 *)0x1000c020, (u32 *)0x1000c420, (u32 *)0x1000c820, (u32 *)0x1000d020, (u32 *)0x1000d420
};

// XBOX 0x00032780 PC 0x0042b8e0
void sgDmaInit(void)
{
    int i;

    sgDmaQueueInit();
    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) dma_channels[i].queue_mode_status = 0;
}

/* The end of the program's use of DMA. Its one caller in the Xbox program is the function at 0x33fb0, which ends everything for a soft reset
   (SoftReset in pc/main.c). The developers' name (prototype). */
// XBOX 0x000327c0
void sgDmaQuit(void)
{
    int i;

    sgDmaQueueQuit();
    for (i = 0; i < SG_DMA_CHANNEL_MAX; i++) dma_channels[i].queue_mode_status = 0;
}

/* On the PS2 the six below set a channel up, start it or wait for it. Only sg_emrender_vu0.c calls the two for the scratchpad (SPR), in code
   that would crash before it reaches them (see there). */
// XBOX 0x00172250 PC 0x00401000
void sgDmaWait(sgDmaChanNo chan_no) {}
// XBOX 0x00172250 PC 0x00401000
void sgDmaDrawPathWait(void) {}
// XBOX 0x00172250 PC 0x00401000
void sgDmaSend(sgDmaChanNo chan_no, void *addr) {}
// XBOX 0x00172250 PC 0x00401000
void sgDmaSendNToSPR(void *to_saddr, void *from_addr, int size) {}
// XBOX 0x00172250 PC 0x00401000
void sgDmaSendNFromSPR(void *to_addr, void *from_saddr, int size) {}
// XBOX 0x00172250 PC 0x00401000
void sgDmaSetChannel(sgDmaChanNo chan_no, int dir, int tte, int tie) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
