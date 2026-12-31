/* sh4/sys/geometry/collision/sf_cldbuffer.c: 100 collision parts, handed out one by one (see sf_collision.h) */
#define NO_PC_FLOATS                    /* see sh4.h: of sf_sqtanime_dt.c, sf_cld.c and this file only two have the numbers. That it is this one is a guess */
#include <string.h>
#include "sf_collision.h"

typedef struct sfCldPartList {
    sfCldPart cld_part;                                      /* 00 */
    struct sfCldPartList *next;                              /* c0  the next free one, or CLD_PART_USED */
} sfCldPartList;                                             /* 0xd0 bytes */

#define CLD_PART_USED ((sfCldPartList *)0x50765315)
#define N_CLD_PARTS 100

static sfCldPartList *free_head;
static sfCldPartList cld_parts[N_CLD_PARTS];

// PC 0x00561420
void sfCldPartBufferReset(void)
{
    int i;
    sfCldPartList *part = cld_parts;

    for (i = 0; i < N_CLD_PARTS - 1; i++) {
        part->next = part + 1;
        part++;
    }
    part->next = 0;
    free_head = cld_parts;
}

// PC 0x00561460
void sfCldBufferInit(void)
{
    memset(cld_parts, 0, sizeof(cld_parts));
    sfCldPartBufferReset();
}

// PC 0x00561480
sfCldPart *sfCldBufferPartAllocate(void)
{
    sfCldPartList *part = free_head;
    if (part) free_head = part->next;
    if (!part) return 0;
    part->next = CLD_PART_USED;
    return &part->cld_part;
}

// PC 0x005614b0
void sfCldBufferPartFree(sfCldPart *cld_part)
{
    sfCldPartList *part = (sfCldPartList *)cld_part;
    if (part->next == CLD_PART_USED) {
        part->next = free_head;
        free_head = part;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
