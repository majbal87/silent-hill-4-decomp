/* sglib/utility/packet/sg_spk.c: another way than sg_packet.h to build a packet for the PS2's graphics chip: all its state is in a structure. Only
   en_packet.c uses it, and nothing on the PC draws these packets. The names are the developers'. */
#ifndef SG_SPK_H
#define SG_SPK_H
#include "sh4.h"

typedef struct sgSpkWork {
    void *packet;                       /* 00  the memory */
    u32 packet_max;                     /* 04  its size; the game gives 0, and nobody reads it */
    u64 *pk_last;                       /* 08  the open tag that sends data on; if none is open, where the next one will go */
    u64 *pos;                           /* 0c  where the next word goes */
    u64 *pgiftag;                       /* 10  the open tag that names the registers; 0: none */
    u64 giftag_b;                       /* 18  what will be written there */
} sgSpkWork;                            /* 0x20 bytes */

void sgSpkConstruct(sgSpkWork *pk_work, void *workarea, u32 size);
void sgSpkReset(sgSpkWork *pk_work);
void *sgSpkOpenDGiftag(sgSpkWork *pk_work, u64 giftag1, u64 giftag2);
int sgSpkCloseGiftag(sgSpkWork *pk_work);     /* 1: the tag was empty and has been taken back */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
