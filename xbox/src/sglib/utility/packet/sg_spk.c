/* sglib/utility/packet/sg_spk.c: see sg_spk.h. sgSpkReset has no address of its own: nothing outside calls it, and sgSpkConstruct contains
   it. Not in the program: sgSpkCloseOpenDGiftag. */
#include "sg_spk.h"

// XBOX 0x000330f0 PC 0x0042c160
void sgSpkConstruct(sgSpkWork *pk_work, void *workarea, u32 size)
{
    pk_work->packet = workarea;
    pk_work->packet_max = size;
    sgSpkReset(pk_work);
}

void sgSpkReset(sgSpkWork *pk_work)
{
    pk_work->pk_last = pk_work->packet;
    pk_work->pos = pk_work->packet;
    pk_work->pgiftag = 0;
}

/* giftag1's length is left out: it is not known yet */
// XBOX 0x00032fd0 PC 0x0042c040
void *sgSpkOpenDGiftag(sgSpkWork *pk_work, u64 giftag1, u64 giftag2)
{
    u64 *pos = pk_work->pk_last;

    pk_work->pgiftag = pos;
    pk_work->giftag_b = giftag1 & 0xffffffffff008000;
    *pos++ = pk_work->giftag_b;
    *pos++ = giftag2;
    pk_work->pos = pos;
    return pk_work->pgiftag;
}

// XBOX 0x00033020 PC 0x0042c090
int sgSpkCloseGiftag(sgSpkWork *pk_work)
{
    u32 n;
    u32 n2;
    u32 nreg;
    u64 *pgt = pk_work->pgiftag;
    u64 tag = pk_work->giftag_b;
    u64 *pos = pk_work->pos;

    n = ((u32)pos - (u32)pgt - 16) >> 3;                 /* 64-bit words of data */
    if ((u32)pos & 15) {
        *pos++ = 0;
        pk_work->pos = pos;
    }
    n2 = ((u32)pos - (u32)pk_work->pk_last) >> 4;
    if (!n) {
        ((u16 *)pk_work->pk_last)[1] = n2 - 1;
        if (n2 > 1) pk_work->pk_last = pos - 2;
        pk_work->pgiftag = 0;
        return 1;
    }
    if (pk_work->pk_last == pk_work->pgiftag) tag |= n2 << 16;
    else ((u16 *)pk_work->pk_last)[1] = n2;
    if (!(tag & 0x0c00000000000000)) n >>= 1;            /* PACKED: 16 bytes for each register */
    nreg = (u32)(tag >> 60) & 15;
    if (!nreg) nreg = 16;
    *pgt = tag | n / nreg;
    pk_work->pgiftag = 0;
    pk_work->pk_last = pos;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
