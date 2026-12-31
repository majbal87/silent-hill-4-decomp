/* sh4/sys/apps/sf_list.c: doubly linked lists inside one array, linked by the nodes' numbers instead of pointers. Only
   sf_message.c has one: the glyphs in its texture, the last one printed first.

   Every node begins with an sfList. Node 0 is the head of the list in use, so it never holds anything, and the number 0 means "none"; its next
   is the first node and its prev the last. The free nodes hang on free_top, linked by next only; their prev is -1. */
#define NO_PC_FLOATS                    /* see sh4.h, and docs/evidence.md */
#include "sys_apps.h"

#define NODE(man, n) ((sfList *)((char *)(man)->start + (n) * (man)->size))

static void sfListUnlinkFree(sfListMan *listman, short n);

/* All nodes from 1 to max - 1 are free, the list is empty. */
// XBOX 0x0014f6b0 PC 0x00551c60
void sfListInit(sfListMan *listman, void *start, unsigned int size, int max)
{
    short n;
    sfList *p;

    listman->start = start;
    listman->size = size;
    listman->max = max;

    /* BUG (original): this clears node 1, which the loop then sets anyway. Node 0, the head, is surely meant. It does no harm: the memory is already
       cleared (sfMessageWorkInit). */
    p = (sfList *)((char *)start + size);
    p->next = 0;
    p->prev = 0;

    for (n = 1; n < max - 1; n++) {
        p->prev = -1;
        p->next = n + 1;
        p = (sfList *)((char *)p + size);
    }
    p->prev = -1;
    p->next = 0;

    listman->free_top = 1;
    listman->free_last = max - 1;
}

/* Returns the last node of the list, or 0 if it is empty. */
// XBOX 0x0014f720 PC 0x00551cd0
short sfListGetLast(sfListMan *listman)
{
    if (!listman) return 0;
    return ((sfList *)listman->start)->prev;
}

/* Makes node n the first of the list, whether it was free or stood somewhere in the list. */
// XBOX 0x0014f800 PC 0x00551db0
void sfListLinkToTop(sfListMan *listman, short n)
{
    sfList *top, *pt;

    if (!listman || n <= 0 || n >= listman->max) return;
    top = listman->start;
    if (top->next == n) return;
    pt = NODE(listman, n);
    if (pt->prev == -1) {
        sfListUnlinkFree(listman, n);
    } else {
        NODE(listman, pt->prev)->next = pt->next;
        NODE(listman, pt->next)->prev = pt->prev;
    }
    NODE(listman, top->next)->prev = n;
    pt->prev = 0;
    pt->next = top->next;
    top->next = n;
}

/* Takes a free node and makes it the first of the list. Returns its number, or 0 if none is free. */
// XBOX 0x0014f740 PC 0x00551cf0
short sfListLinkFreeTop(sfListMan *listman)
{
    short n;
    sfList *top, *pt;

    if (!listman) return 0;
    n = listman->free_top;
    if (n == 0) return 0;
    top = listman->start;
    pt = NODE(listman, n);
    listman->free_top = pt->next;
    NODE(listman, top->next)->prev = n;
    pt->next = top->next;
    top->next = n;
    pt->prev = 0;
    return n;
}

/* Takes node n out of the free ones. Never reached: sf_message.c gives sfListLinkToTop only nodes that are in use.
   BUG (original): the loop does not move on to the next node. If n is neither the first free node nor the second, it never ends. */
// XBOX 0x0014f790 PC 0x00551d40
static void sfListUnlinkFree(sfListMan *listman, short n)
{
    short t, next;

    next = NODE(listman, n)->next;
    t = listman->free_top;
    if (t == n) {
        listman->free_top = next;
        return;
    }
    while (t) {
        sfList *pt = NODE(listman, t);
        if (pt->next == n) {
            pt->next = next;
            return;
        }
    }
}

/* Returns 1 if node n is free, 0 if it is in the list, -1 for the head. */
// XBOX 0x0014f7d0 PC 0x00551d80
int sfListTellFree(sfListMan *listman, short n)
{
    if (n == 0) return -1;
    if (NODE(listman, n)->prev == -1) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
