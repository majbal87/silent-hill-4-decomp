/* sglib/texture/EHtexture/sg_textureload.c: a packet that sends a picture to the PS2's video memory. The Xbox version,
   like the PC's, still builds it, but sgDmaSend is empty. */
#include "sg_texture.h"
#include "sg_dma.h"
#include "sg_packet.h"
#include <stdio.h>


/* in words of 16 bytes */
// XBOX 0x000323f0 PC 0x0042b550
static unsigned int getTextureDataSize(int psm, int w, int h)
{
    int size = 0;

    switch (psm) {
    case GS_PSMCT32: case GS_PSMZ32:
        size = w * h >> 2;
        break;
    case GS_PSMCT24: case GS_PSMZ24:
        size = w * h * 3 >> 4;
        break;
    case GS_PSMCT16: case GS_PSMCT16S: case GS_PSMZ16: case GS_PSMZ16S:
        size = w * h >> 3;
        break;
    case GS_PSMT8: case GS_PSMT8H:
        size = w * h >> 4;
        break;
    case GS_PSMT4: case GS_PSMT4HL: case GS_PSMT4HH:
        size = w * h >> 5;
        break;
    default:
        printf("unknown:%d\n", psm);
    }
    return size;
}

/* the GS's registers for sending a picture (Sony's numbers and names), and values for them. The macros' names are ours. */
#define GS_BITBLTBUF 0x50
#define GS_TRXPOS 0x51
#define GS_TRXREG 0x52
#define GS_TRXDIR 0x53
#define SET_BITBLTBUF(dbp, dbw, dpsm) (((u64)(dbp) << 32) | ((u64)(dbw) << 48) | ((u64)(dpsm) << 56))
#define SET_TRXPOS(dsax, dsay) (((u64)(dsax) << 32) | ((u64)(dsay) << 48))
#define SET_TRXREG(rrw, rrh) ((u64)(rrw) | ((u64)(rrh) << 32))
#define PACKET_ADD(data) { u64 *p = sg_packet_cur; sg_packet_cur++; *p = (data); }

/* A picture with 8 or 4 bits per pixel may be sent as one with 32: then it has fewer pixels. */
// XBOX 0x000324a0 PC 0x0042b600
void sgTextureLoadImageVif1(sgTexture *tex, int x0, int y0, int w, int h, void *image_data)
{
    void *pk = sgDmaBufferGet(SG_DMA_VIF1);
    unsigned int size;
    int buffer_w;
    unsigned int image_addr;
    int send_size;

    buffer_w = tex->buffer_w / 64;
    size = getTextureDataSize(tex->psm, w, h);
    if (tex->psm == GS_PSMT8 && tex->data_psm == GS_PSMCT32) {
        w >>= 1;
        h >>= 1;
        buffer_w >>= 1;
    }
    if (tex->psm == GS_PSMT4 && tex->data_psm == GS_PSMCT32) {
        w >>= 1;
        h >>= 2;
        buffer_w >>= 1;
    }
    if (pk == 0) {
        sgDmaBufferFix(SG_DMA_VIF1, 0, 0);
        return;
    }
    sgPacketStart(pk);
    sgPacketDmaTagOpen(0x10000000);
    sgPacketVif1DirectHLOpen(0, 0, 0x13000000);
    sgPacketGifTagOpenPackedNoEOP();
    sgPacketGifTagSetRegs(0xe, 1);
    SG_PACKET_AD(SET_BITBLTBUF(tex->base, buffer_w, tex->data_psm), GS_BITBLTBUF)
    SG_PACKET_AD(SET_TRXPOS(x0, y0), GS_TRXPOS)
    SG_PACKET_AD(SET_TRXREG(w, h), GS_TRXREG)
    SG_PACKET_AD(0, GS_TRXDIR)
    SG_PACKET_AD(0, GS_TEXFLUSH)
    sgPacketGifTagClose();
    sgPacketVif1DirectClose();
    sgPacketDmaTagClose();

    /* the picture itself, at most 7fffh words at a time: each time a tag for the GS, then a reference to the data */
    image_addr = (unsigned int)image_data & 0xfffffff;
    while (size != 0) {
        send_size = size;
        if (send_size > 0x7fff) send_size = 0x7fff;
        sgPacketDmaTagOpen(0x10000000);
        sgPacketVif1DirectHLOpen(0, 0, 0);
        if (send_size != size) {
            PACKET_ADD((u64)send_size | ((u64)0 << 15) | ((u64)2 << 58))
        } else {
            PACKET_ADD((u64)send_size | ((u64)1 << 15) | ((u64)2 << 58))         /* bit 15: the last one */
        }
        PACKET_ADD(0)
        sgPacketVif1DirectClose();
        sgPacketDmaTagClose();
        sgPacketDmaTagOpen((u64)(send_size | 0x30000000) | ((u64)(image_addr & 0x8fffffff) << 32));
        sgPacketDmaTagSetVifCode(0, send_size | 0x51000000);
        size -= send_size;
        image_addr += send_size * 16;
    }
    sgPacketDmaTagOpen(0x70000000);
    sgPacketDmaTagClose();
    sgDmaDrawPathWait();
    sgDmaSend(SG_DMA_VIF1, pk);
    sgDmaBufferFix(SG_DMA_VIF1, pk, sgPacketSize() << 4);
}

// XBOX 0x00032770 PC 0x0042b8d0
void sgTextureLoadImageVif1Wait(void) { sgDmaWait(SG_DMA_VIF1); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
