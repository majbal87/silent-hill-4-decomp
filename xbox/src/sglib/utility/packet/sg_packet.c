/* sglib/utility/packet/sg_packet.c: building a packet of drawing commands for the PS2's graphics chip, the GS. The Xbox version,
   like the PC's, still builds packets (sf_2d.c, sg_textureload.c, sg_emrender_vu0.c), but nothing reads them.

   One packet is built at a time. sgPacketStart says where; then come "tags" of 16 bytes, each followed by its data. A tag is opened, the data is
   written at sg_packet_cur (SG_PACKET_AD), and closing the tag fills in its length. There are three kinds, one inside the other:
     DMA tag   how much the PS2's DMA is to send;
     DIRECTHL  a command to the input of vector unit 1 (the "VIF"): how much of that it hands on to the GS;
     GIF tag   which registers of the GS the data is for, and how often.
   sf_2d.c needs only the last: its packets go into the drawing order table, whose tags do the rest (sg_sot.c). */
#include <stdio.h>
#include "sh4.h"
#include "sg_packet.h"

#define VIF_DIRECTHL   0x51000000
#define GIFTAG_EOP     0x8000               /* the last GIF tag of the packet */
#define GIFTAG_REGLIST 0x0400000000000000   /* the data is packed closer: two registers in 16 bytes, not one */
#define NLOOP_MAX      0x7fff               /* the length in a GIF tag has 15 bits */

u64 reglist_giftag[2] = { GIFTAG_REGLIST | GIFTAG_EOP, 0 };     /* not used by anything */
u64 *sg_packet_cur;                     /* where the next 64-bit word goes */
static u128 *top_addr;                  /* the packet's beginning */
static u32 *vif1_direct_addr;           /* the tag of each kind that was opened last */
static u64 *gif_addr;
static u64 *dmatag_addr = 0;            /* 0 after sgPacketDmaTagClose */

/* A stack for putting a half-built packet aside while another one is built. STAND-IN: the variables are the developers', the two functions are not,
   and nobody calls them (docs/stand-ins.md). */
typedef struct { u64 *sg_packet_cur; u128 *top_addr; u64 *gif_addr; u64 *dmatag_addr; } sgPacketState;
static u32 stack_no;
static sgPacketState st_work[4];

static void sgPacketPush(void)
{
    st_work[stack_no].sg_packet_cur = sg_packet_cur;
    st_work[stack_no].top_addr = top_addr;
    st_work[stack_no].gif_addr = gif_addr;
    st_work[stack_no].dmatag_addr = dmatag_addr;
    stack_no++;
}

static void sgPacketPop(void)
{
    stack_no--;
    sg_packet_cur = st_work[stack_no].sg_packet_cur;
    top_addr = st_work[stack_no].top_addr;
    gif_addr = st_work[stack_no].gif_addr;
    dmatag_addr = st_work[stack_no].dmatag_addr;
}

// XBOX 0x00032d60 PC 0x0042bdd0
void sgPacketStart(void *top)
{
    if ((u32)top & 15) printf("sgPakcetSet:start addr error");
    top_addr = top;
    sg_packet_cur = top;
}

// XBOX 0x00032d90 PC 0x0042be00
void sgPacketSetCurrent(void *addr) { sg_packet_cur = addr; }
// XBOX 0x00032da0 PC 0x0042be10
void *sgPacketGetCurrent(void) { return sg_packet_cur; }

/* how much has been written since sgPacketStart, in 16-byte words */
// XBOX 0x00032db0 PC 0x0042be20
u32 sgPacketSize(void) { return (u128 *)sg_packet_cur - top_addr; }

/* Right behind a DMA tag the command goes into the second half of that tag, and code0 and code1 are dropped. Otherwise it gets 16 bytes of its own. */
// XBOX 0x00032dc0 PC 0x0042be30
void sgPacketVif1DirectHLOpen(u32 code0, u32 code1, u32 code2)
{
    if (sg_packet_cur == dmatag_addr + 2) {
        vif1_direct_addr = (u32 *)dmatag_addr;
    } else {
        vif1_direct_addr = (u32 *)sg_packet_cur;
        vif1_direct_addr[0] = code0;
        vif1_direct_addr[1] = code1;
        sg_packet_cur += 2;
    }
    vif1_direct_addr[2] = code2;
    vif1_direct_addr[3] = VIF_DIRECTHL;
}

// XBOX 0x00032e10 PC 0x0042be80
void sgPacketVif1DirectClose(void)
{
    u32 no = (u128 *)sg_packet_cur - (u128 *)vif1_direct_addr - 1;

    if (no > NLOOP_MAX) {
        printf("sgGifPkCloseVif1Drecrt: Too large nloop(%x)\n", no);
        return;
    }
    vif1_direct_addr[3] |= no;
}

// XBOX 0x00032e40 PC 0x0042beb0
void sgPacketGifTagOpenPacked(void)
{
    static u64 packed_giftag[2] = { GIFTAG_EOP, 0 };

    gif_addr = sg_packet_cur;
    gif_addr[0] = packed_giftag[0];
    gif_addr[1] = 0;
    sg_packet_cur += 2;
}

/* the same for a GIF tag that others follow */
// XBOX 0x00032e70 PC 0x0042bee0
void sgPacketGifTagOpenPackedNoEOP(void)
{
    static u64 packed_giftag_noeop[2] = { 0, 0 };

    gif_addr = sg_packet_cur;
    gif_addr[0] = packed_giftag_noeop[0];
    gif_addr[1] = 0;
    sg_packet_cur += 2;
}

/* Which registers the data is for: nb_regs numbers of 4 bits. All callers give one, 0xe: "address + data", see SG_PACKET_AD. */
// XBOX 0x00032ea0 PC 0x0042bf10
void sgPacketGifTagSetRegs(u64 regs, int nb_regs)
{
    gif_addr[1] = regs;
    gif_addr[0] |= (u64)nb_regs << 60;
}

/* The length of a GIF tag is not in words: it says how often the registers are gone through. */
// XBOX 0x00032ed0 PC 0x0042bf40
void sgPacketGifTagClose(void)
{
    int no = (u128 *)sg_packet_cur - (u128 *)gif_addr - 1;
    int nb_regs = (int)(gif_addr[0] >> 60);

    if (gif_addr[0] & GIFTAG_REGLIST) {                 /* never reached: both functions above open tags without it */
        nb_regs >>= 1;
        if (!nb_regs) nb_regs = 8;
    }
    if (nb_regs) no /= nb_regs;
    if (no > NLOOP_MAX) {
        /* BUG (original): divided a second time, so the message would name too small a number. With one register it is right. */
        printf("sgGifPkCloseGifTag: Too large nloop(%x)\n", no / nb_regs);
        return;
    }
    gif_addr[0] |= no;
}

/* A tag that already has its length in dma_tag, or needs none, does not have to be closed: the next one can be opened at once. */
// XBOX 0x00032f40 PC 0x0042bfb0
void sgPacketDmaTagOpen(u64 dma_tag)
{
    if ((u32)sg_packet_cur & 15) printf("sgGifPkSetDmaTag:addr error(%p)", sg_packet_cur);
    dmatag_addr = sg_packet_cur;
    dmatag_addr[0] = dma_tag;
    dmatag_addr[1] = 0;
    sg_packet_cur += 2;
}

/* two commands for the VIF, in the second half of the open DMA tag */
// XBOX 0x00032f80 PC 0x0042bff0
void sgPacketDmaTagSetVifCode(u32 code0, u32 code1)
{
    u32 *ip = (u32 *)dmatag_addr;

    ip[2] = code0;
    ip[3] = code1;
}

// XBOX 0x00032fa0 PC 0x0042c010
void sgPacketDmaTagClose(void)
{
    dmatag_addr[0] |= (u128 *)sg_packet_cur - (u128 *)dmatag_addr - 1;
    dmatag_addr = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
