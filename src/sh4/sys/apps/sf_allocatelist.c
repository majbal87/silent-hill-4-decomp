/* sh4/sys/apps/sf_allocatelist.c: linked lists that take the memory for their nodes from sfMemorySmallAlloc. Only the enemies' code uses
   them: for what the enemies sense, attacks and damage, sounds, animations. A node is as many bytes as the caller asked for in ...Construct; the
   functions hand out its address, and 0 stands for "none".

   sfAllocateList: each node is allocated by itself, and a pointer to the next one lies behind the caller's bytes. New nodes go to the end.
   sfAllocateList2: 32 nodes are allocated at once, as a block. The last 8 bytes of a block are a word with a bit for each node in use (bit 0: the
   first) and the pointer to the next block. A new node takes the first gap, so the order says nothing about age.

   In the functions, s and s2 are a node's or a block's size, or that less 4 or 8: where the pointer or the bits of a block lie. db is the bits of a
   block, nb the new bit; pnext is the pointer that leads to the node being looked at, so that it can be changed when the node is taken out. */
#include "sys_apps.h"

// PC 0x00550d00
void sfAllocateListConstruct(sfAllocateList *pal, unsigned int size)
{
    pal->work_top = 0;
    pal->size = (size + 3) & ~3;
    pal->number = 0;
}

/* Returns a new node at the end of the list, or 0 if there is no memory. Its content is not cleared. */
// PC 0x00550d20
void *sfAllocateListAllocate(sfAllocateList *pal)
{
    char *pwl, *tpwl;
    char **pnext;
    int s = pal->size;

    pwl = sfMemorySmallAlloc(s + sizeof(char *));
    if (!pwl) return 0;
    pnext = &pal->work_top;
    tpwl = pal->work_top;
    while (tpwl) {
        pnext = (char **)(tpwl + s);
        tpwl = *pnext;
    }
    *pnext = pwl;
    *(char **)(pwl + s) = 0;
    pal->number++;
    return pwl;
}

// PC 0x00550d60
int sfAllocateListNumber(sfAllocateList *pal) { return pal->number; }
// PC 0x004fe160
void *sfAllocateListTop(sfAllocateList *pal) { return pal->work_top; }

/* Returns the node behind pwl, or 0 at the end. With pwl 0 it returns the first. */
// PC 0x00550d70
void *sfAllocateListNext(sfAllocateList *pal, void *pwl)
{
    if (!pwl) return pal->work_top;
    return *(char **)((char *)pwl + pal->size);
}

/* Takes a node out and frees it. Nothing happens if pwl is not in the list. */
// PC 0x00550d90
void sfAllocateListFree(sfAllocateList *pal, void *pwl)
{
    char *tpwl;
    char **pnext;
    int s;

    if (!pwl) return;
    s = pal->size;
    pnext = &pal->work_top;
    tpwl = pal->work_top;
    while (tpwl) {
        if (tpwl == pwl) {
            *pnext = *(char **)((char *)pwl + s);
            break;
        }
        pnext = (char **)(tpwl + s);
        tpwl = *pnext;
    }
    if (tpwl) {
        pal->number--;
        sfMemorySmallFree(pwl);
    }
}

// PC 0x00550de0
void sfAllocateListAllDestruct(sfAllocateList *pal)
{
    char *tpwl, *npwl;

    tpwl = pal->work_top;
    while (tpwl) {
        npwl = *(char **)(tpwl + pal->size);
        sfMemorySmallFree(tpwl);
        tpwl = npwl;
    }
    pal->work_top = 0;
    pal->number = 0;
}

/* Moves a node from one list to the beginning of another one with nodes of the same size. */
// PC 0x00550e20
void sfAllocateListMoveToTop(sfAllocateList *dst, sfAllocateList *src, void *pwl)
{
    char *tpwl;
    char **pnext;
    int s;

    if (dst->size != src->size || !pwl) return;
    s = src->size;
    pnext = &src->work_top;
    tpwl = src->work_top;
    while (tpwl) {
        if (tpwl == pwl) {
            *pnext = *(char **)((char *)pwl + s);
            break;
        }
        pnext = (char **)(tpwl + s);
        tpwl = *pnext;
    }
    if (tpwl) {
        src->number--;
        *(char **)((char *)pwl + s) = dst->work_top;
        dst->work_top = pwl;
        dst->number++;
    }
}

/* the same, to the end */
// PC 0x00550e80
void sfAllocateListMoveToLast(sfAllocateList *dst, sfAllocateList *src, void *pwl)
{
    char *tpwl;
    char **pnext;
    int s;

    if (dst->size != src->size || !pwl) return;
    s = src->size;
    pnext = &src->work_top;
    tpwl = src->work_top;
    while (tpwl) {
        if (tpwl == pwl) {
            *pnext = *(char **)((char *)pwl + s);
            break;
        }
        pnext = (char **)(tpwl + s);
        tpwl = *pnext;
    }
    if (tpwl) {
        src->number--;
        pnext = &dst->work_top;
        tpwl = dst->work_top;
        while (tpwl) {
            pnext = (char **)(tpwl + s);
            tpwl = *pnext;
        }
        *pnext = pwl;
        *(char **)((char *)pwl + s) = 0;
        dst->number++;
    }
}

/* ---------------------------------------------------------------- 32 nodes to a block */

/* Nodes are rounded up to 16 bytes. If that leaves 8 bytes or more free in the last node, the block's end goes there, otherwise behind it. */
// PC 0x00550ef0
void sfAllocateList2Construct(sfAllocateList2 *pal, unsigned int size)
{
    int n = size & 15;

    pal->work_top = 0;
    pal->size = (size + 15) & ~15;
    pal->lsize = pal->size * 32;
    if (n == 0 || n > 8) pal->lsize += 16;
    pal->number = 0;
}

/* Returns a node that is not in use, or 0 if there is no memory. Its content is not cleared. */
// PC 0x00550f30
void *sfAllocateList2Allocate(sfAllocateList2 *pal)
{
    char *pwl, *tpwl;
    char **pnext;
    int s, s2, db, nb;

    s = pal->lsize;
    pnext = &pal->work_top;
    tpwl = pal->work_top;
    while (tpwl) {
        pwl = tpwl + s;
        db = *(int *)(pwl - 8);
        if (db != -1) {                     /* not all 32 are in use: find the lowest bit that is 0 */
            s2 = pal->size;
            pwl = tpwl;
            for (nb = 1; db & 1; nb <<= 1) {
                db >>= 1;
                pwl += s2;
            }
            *(int *)(tpwl + s - 8) |= nb;
            pal->number++;
            return pwl;
        }
        pnext = (char **)(tpwl + s - 4);
        tpwl = *pnext;
    }

    /* all blocks are full: a new one, of which the first node is given out */
    pwl = sfMemorySmallAlloc(s);
    if (!pwl) return 0;
    *pnext = pwl;
    *(int *)(pwl + s - 8) = 1;
    *(char **)(pwl + s - 4) = 0;
    pal->number++;
    return pwl;
}

/* Returns the first node in use, or 0. */
// PC 0x00550fb0
void *sfAllocateList2Top(sfAllocateList2 *pal)
{
    char *pwl;
    int db, s, s2;

    pwl = pal->work_top;
    s = pal->lsize - 4;
    while (pwl) {
        db = *(int *)(pwl + s - 4);
        if (db) {
            s2 = pal->size;
            while (!(db & 1)) {
                db >>= 1;
                pwl += s2;
            }
            return pwl;
        }
        pwl = *(char **)(pwl + s);
    }
    return 0;
}

/* Returns the next node in use behind pwl, or 0 at the end. With pwl 0 it returns the first. */
// PC 0x00550ff0
void *sfAllocateList2Next(sfAllocateList2 *pal, void *pwl)
{
    char *tpwl;
    int db, s, s2;
    unsigned int n;

    if (!pwl) return sfAllocateList2Top(pal);
    tpwl = pal->work_top;
    if (!tpwl) return 0;
    s = pal->lsize;
    s2 = s - 4;

    /* the block that pwl lies in, and which of its nodes it is */
    while ((n = (char *)pwl - tpwl) >= s) {
        tpwl = *(char **)(tpwl + s2);
        if (!tpwl) return 0;
    }
    n /= pal->size;

    s -= 8;
    db = *(int *)(tpwl + s) >> (n + 1);
    if (n < 31 && db) {
        tpwl = (char *)pwl + pal->size;
    } else {                                /* it was the last of its block */
        tpwl = *(char **)(tpwl + s2);
        if (!tpwl) return 0;
        db = *(int *)(tpwl + s);
        if (!db) return 0;
    }
    s2 = pal->size;
    while (!(db & 1)) {
        db >>= 1;
        tpwl += s2;
    }
    return tpwl;
}

/* Frees a node. When it was the last one in use in its block, the block goes too. */
// PC 0x00551090
void sfAllocateList2Free(sfAllocateList2 *pal, void *pwl)
{
    char *tpwl;
    char **pptr;
    int db, s, s2;
    unsigned int n;

    if (!pwl) return;
    tpwl = pal->work_top;
    if (!tpwl) return;
    s = pal->lsize;
    s2 = s - 4;
    pptr = &pal->work_top;
    while ((n = (char *)pwl - tpwl) >= s) {
        pptr = (char **)(tpwl + s2);
        tpwl = *pptr;
        if (!tpwl) return;
    }
    n /= pal->size;
    s -= 8;
    db = *(int *)(tpwl + s) & ~(1 << n);
    if (!db) {
        *pptr = *(char **)(tpwl + s2);
        sfMemorySmallFree(tpwl);
    } else {
        *(int *)(tpwl + s) = db;
    }
    pal->number--;
}

// PC 0x00551120
void sfAllocateList2AllDestruct(sfAllocateList2 *pal)
{
    char *tpwl, *npwl;
    int s;

    tpwl = pal->work_top;
    s = pal->lsize - 4;
    while (tpwl) {
        npwl = *(char **)(tpwl + s);
        sfMemorySmallFree(tpwl);
        tpwl = npwl;
    }
    pal->work_top = 0;
    pal->number = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
