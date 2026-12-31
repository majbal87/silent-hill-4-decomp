/* sglib/utility/packet/sg_packet.c: building a packet of drawing commands for the PS2's graphics chip (the GS). The PC version keeps this code,
   but nothing reads the packets it builds.
   One packet is built at a time: sgPacketStart, then tags with their data, each opened and closed, then sgPacketSize. sg_spk.h is another way to
   do the same. The function names are the developers'. */
#ifndef SG_PACKET_H
#define SG_PACKET_H
#include "sh4.h"
#include "sg_texture.h"        /* the pixel formats, GS_PSM... */

extern u64 *sg_packet_cur;                      /* where the next 64-bit word of the packet goes */

void sgPacketStart(void *top);
void sgPacketSetCurrent(void *addr);
void *sgPacketGetCurrent(void);
u32 sgPacketSize(void);                         /* of what has been written since sgPacketStart, in 16-byte words */
void sgPacketVif1DirectHLOpen(u32 code0, u32 code1, u32 code2);
void sgPacketVif1DirectClose(void);
void sgPacketGifTagOpenPacked(void);
void sgPacketGifTagOpenPackedNoEOP(void);
void sgPacketGifTagSetRegs(u64 regs, int nb_regs);                  /* the registers' numbers, 4 bits each, and how many */
void sgPacketGifTagClose(void);
void sgPacketDmaTagOpen(u64 dma_tag);
void sgPacketDmaTagSetVifCode(u32 code0, u32 code1);
void sgPacketDmaTagClose(void);

/* ---------------------------------------------------------------- the GS's registers
   Sony's numbers, their names without the SCE_GS_ prefix. Those for sending a picture are in sg_textureload.c. */
#define GS_PRIM     0x00
#define GS_RGBAQ    0x01
#define GS_UV       0x03
#define GS_XYZ2     0x05
#define GS_TEX0_1   0x06
#define GS_CLAMP_1  0x08
#define GS_TEX1_1   0x14
#define GS_TEXFLUSH 0x3f
#define GS_ALPHA_1  0x42
#define GS_COLCLAMP 0x46
#define GS_TEST_1   0x47

/* one register in "address + data" form: the value, then the register's number */
#define SG_PACKET_AD(data, reg) { u64 *p = sg_packet_cur; sg_packet_cur += 2; *p++ = (data); *p = (reg); }

/* Values for the registers, after Sony's macros SCE_GS_SET_... MATCH: the form; all parts are widened to 64 bits first. PRIM_... are in sf_2d.h,
   ALPHA_... and TEST_... in sg_texture.h. */
#define GS_SET_UV(u, v)         (((u64)(v) << 16) | (u64)(u))                               /* in 1/16 pixels */
#define GS_SET_RGBAQ(rgba, q)   ((u64)(rgba) | ((u64)(q) << 32))                            /* q: the bits of a float */
#define GS_SET_XYZ(x, y, z)     (((((u64)(z) << 16) | (u64)(y)) << 16) | (u64)(x))
/* TEX0 that only loads a color table of 256 colors at `cbp` */
#define GS_TEX0_LOAD_CLUT(cbp)  (((u64)(cbp) << 37) | ((u64)1 << 61) | ((u64)GS_PSMT8 << 20))
#define GS_CLAMP_BOTH   5       /* CLAMP: do not repeat the texture, in either direction */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
