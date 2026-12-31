/* sh4/sys/apps/sf_memory.c: memory for small things that come and go: list nodes, menu items, the path search, some effects. It is 1 MB, handed
   out by the allocator from Kernighan and Ritchie's book "The C Programming Language" in units of 16 bytes. Files and other big things live in the
   memory stack instead (sf_memorystack.c).

   Every block begins with a header of one unit that holds its size. The free blocks form a ring in the order of their addresses; freep is
   where the next search begins. The first block that is large enough is taken, from its end. */
#define NO_PC_FLOATS                    /* see sh4.h, and docs/evidence.md */
#include "sys_apps.h"
#include <string.h>

typedef union _Header {
    struct {
        union _Header *ptr;                 /* the next free block */
        unsigned int size;                  /* in units, this header included */
    } s;
    __int64 align[2];                       /* 128-bit integer on the PS2 */
} _Header;

#define UNITS 65536
static _Header list_mem[UNITS];
static int small_use;                       /* units in use; nothing reads it */
static _Header *freep;
/* ORDER, STAND-IN: nothing uses these two; tmp_mem is only cleared. The function below keeps mem_head in the program (docs/evidence.md,
   docs/stand-ins.md). */
static __declspec(align(32)) char tmp_mem[65536];           /* Xbox: 32, not the PC's 64: it stands at 0xdb9120 */
static _Header mem_head[4];                 /* Xbox: 64 bytes, the PC has 32: list_mem stands at 0xcb9100, and the block before ends at 0xcb90b0 */

static void unused_mem_head(void) { mem_head[0].s.size = 0; }

/* Once, at the start of the program: the stack too. list_mem, but for its last unit, is one free block. */
// XBOX 0x0014f890 PC 0x00551e40
void sfMemoryInit(void)
{
    sfMemoryStackInit();
    memset(tmp_mem, 0, sizeof(tmp_mem));
    memset(list_mem, 0, sizeof(list_mem));

    small_use = 1;
    freep = list_mem;
    freep->s.ptr = freep;
    freep->s.size = UNITS - 1;
}

/* Returns size bytes, at a multiple of 16 and not cleared, or 0 if no free block is large enough. */
// XBOX 0x0014f8e0 PC 0x00551e90
void *sfMemorySmallAlloc(unsigned int size)
{
    _Header *p, *prevp;
    int nunits = (size + sizeof(_Header) - 1) / sizeof(_Header) + 1;

    small_use += nunits;
    prevp = freep;
    for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
        if (p->s.size >= nunits) {
            if (p->s.size == nunits) {
                prevp->s.ptr = p->s.ptr;
            } else {                        /* the end of the block is given out, the rest stays free */
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }
            freep = prevp;
            return p + 1;
        }
        if (p == freep) return 0;           /* once round the ring */
    }
}

/* Gives a block back and joins it with free neighbors. */
// XBOX 0x0014f950 PC 0x00551f00
void sfMemorySmallFree(void *ap)
{
    _Header *bp, *p;

    if (!ap) return;
    bp = (_Header *)ap - 1;
    small_use -= bp->s.size;

    /* p: the free block in front of it. The second test is for a block before the first or behind the last one */
    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr)) break;
    }

    if (bp + bp->s.size == p->s.ptr) {      /* joins the next one */
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else {
        bp->s.ptr = p->s.ptr;
    }
    if (p + p->s.size == bp) {              /* joins the one in front */
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else {
        p->s.ptr = bp;
    }
    freep = p;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
