/* sglib/sort/OT/sg_sot.c: the drawing order table, which brings a frame's drawing packets into order: farthest first (see sg_sot.h).

   sgSotSetGiftag enters a packet with its depth. The depth is cut into steps, and each step has a list of its entries, so the table is roughly in
   order from the start. sgSotLink then goes through the steps from the farthest to the nearest, sorts the entries of each, and writes one DMA tag
   for each packet into the chain that the PS2 sent to its graphics chip. sgSotReset empties the table for the next round.

   The Xbox version, like the PC's, draws nothing with it. The table of sf_ot.c is filled and emptied again, but nobody links it. sgSotLink has one caller,
   sgEMRenderBlockVU0SortDraw, for the table of sg_emrender_ot.c, and that one is never set up: its ot_top is 0, so sgSotReset would write to
   address 0. So everything from sgSotLink on tells how it was meant to work. */
#include "sg_sot.h"
#include "sg_utility.h"
#include "ps2_sys.h"

typedef struct { sgSotTag *od; unsigned int w; } SotPair;      /* an entry and its depth */

/* One step's entries are sorted in the memory that stands for the PS2's scratchpad (ps2_sys.h): whole entries if there are few, else pairs, of which
   twice as many fit into the same 8 KB. A step with SORT_PAIR_MAX entries or more is not sorted at all. */
#define SORT_TAG ((sgSotTag *)pc_scratchpad2)
#define SORT_PAIR ((SotPair *)pc_scratchpad2)
#define SORT_TAG_MAX  0x200
#define SORT_PAIR_MAX 0x400

/* The PS2's commands in a finished tag */
#define DMA_ID_REF  0x3000                  /* DmaId, "ref": send DmaQwc words from Addr; the next tag stands behind this one */
#define DMA_ID_CALL 0x5000                  /* DmaId, "call": go on with the tags at Addr, then come back */
#define DMA_TAG_END 7                       /* "end": send the words behind the tag, and stop */
#define VIF_DIRECT  0x50                    /* VifDirect: hand the next VifQwc words on to the graphics chip */

/* rounds x up to a multiple of n */
#define ALIGN(x, n) (x) += -(int)(x) & ((n) - 1)
#define MEDIAN(a, b, c) ((a) < (b) ? ((b) < (c) ? (b) : (a) < (c) ? (c) : (a)) : ((b) > (c) ? (b) : (a) < (c) ? (a) : (c)))

static void sgSotSetSub(sgSot *ot_work, sgSotTag *pd, unsigned int w);
static void *ot_link_main(sgSot *ot_work, sgSotEnv *env_work, unsigned int tagid);
static sgSotTag *ot_link_sub(sgSot *ot_work, sgSotEnvData *env);
static void ot_qsort_asm(sgSotTag *data, int n);
static void ot_qsort2_asm(SotPair *data, int n);
static void ot_check(sgSot *ot_work);

/* Cuts workarea up: ot_top, ot_last and ot_max, then a third of the rest for the entries and two thirds for the chain, because an entry may need a
   second tag there, for its settings. */
// XBOX 0x000336c0 PC 0x0042c730
void sgSotConstruct(sgSot *ot_work, unsigned int ot_size, void *workarea, unsigned int work_size)
{
    unsigned int tmpadr;
    unsigned int n;

    ot_work->ot_top = workarea;
    ot_work->ot_last = ot_work->ot_top + ot_size + 3;
    ot_work->ot_max = (unsigned short *)(ot_work->ot_last + ot_size + 3);

    tmpadr = (unsigned int)(ot_work->ot_max + ot_size + 3);
    ALIGN(tmpadr, 16);
    ot_work->dma_top = (sgSotTag *)tmpadr;
    n = ((unsigned int)workarea + work_size - tmpadr) / 16;
    tmpadr += n / 3 * 16;
    ALIGN(tmpadr, 64);
    ot_work->dmakick_buf = (sgSotTag *)(tmpadr & 0xfffffff);        /* the address as the PS2's DMA wants it; here wrong from 0x10000000 on */
    ot_work->dma_max = ((unsigned int)workarea + work_size - tmpadr) / 16 / 2;

    ot_work->ot_size = ot_size;
    ot_work->ot_width = sgLog2(0x10000 / ot_size);                  /* for depths up to 0xffff, until sgSotLink adapts it */
    ot_work->w_ofs = 0;
    ot_work->flag = 0;
    sgSotReset(ot_work);
}

/* 10 bytes for each step (ot_top, ot_last, ot_max), and for each entry 16 for itself and 32 for two tags in the chain */
// XBOX 0x00033110 PC 0x0042c180
unsigned int sgSotNeedSize(unsigned int ot_size, unsigned int tag_max)
{
    return ((ot_size + 3) * 10 + tag_max * 48 + 127) & ~127;
}

// XBOX 0x00033130 PC 0x0042c1a0
void sgSotReset(sgSot *ot_work)
{
    sgQzero(ot_work->ot_top, (ot_work->ot_size + 3) * 4);
    ot_work->dmabuf_pos = ot_work->dma_top;
    ot_work->w_mini = 0xffffffff;
    ot_work->w_max = 0;
    ot_work->dmatag_num = 0;
}

// XBOX 0x00033a90 PC 0x0042cb00
int sgSotSetGiftag(sgSot *ot_work, void *giftag, unsigned int w, unsigned int size)
{
    return sgSotSetGiftagWithEnv(ot_work, giftag, w, size, 0);
}

/* Enters a packet of size 16-byte words at depth w. Returns -1 if the table is full, else 0, also for an empty packet, which is not entered. Nobody
   asks for the result. envid is always 0. */
int sgSotSetGiftagWithEnv(sgSot *ot_work, void *giftag, unsigned int w, unsigned int size, unsigned short envid)
{
    sgSotTag *pd;

    if (size == 0) return 0;
    if (++ot_work->dmatag_num > ot_work->dma_max) return -1;
    pd = ot_work->dmabuf_pos++;
    pd->DmaQwc = size;
    pd->Addr = giftag;
    pd->VifQwc = size;
    pd->EnvID = envid;
    pd->VifDirect = VIF_DIRECT;
    sgSotSetSub(ot_work, pd, w);
    return 0;
}

/* Puts pd at the end of the list of its step. In ot_top and ot_last, 0 is for what goes behind all steps, 1 to ot_size + 1 are the steps, and
   ot_size + 2 is for what goes in front of them. W, by which a step is sorted later, keeps its highest byte free: the finished tag still contains it,
   and there the PS2 reads that byte as a command, 0 for "do nothing". */
// XBOX 0x00033170 PC 0x0042c1e0
static void sgSotSetSub(sgSot *ot_work, sgSotTag *pd, unsigned int w)
{
    pd->DmaId = 0;
    switch (w & 0xff000000) {
    case SG_SOT_W_FIRST:
        pd->W = ~w & 0xffff;                                /* turned round: here the smallest number comes first, not the largest */
        w = ot_work->ot_size + 2;
        break;
    case SG_SOT_W_LAST:
        pd->W = w & 0xffff;
        w = 0;
        break;
    default:
        if (w < ot_work->w_mini) ot_work->w_mini = w;
        if (w > ot_work->w_max) ot_work->w_max = w;
        pd->W = w & 0xffffff;
        /* what is too near or too far for the steps goes into the first or the last of them */
        if (w < ot_work->w_ofs) w = 0;
        else w = (w - ot_work->w_ofs) >> ot_work->ot_width;
        if (w > ot_work->ot_size) w = ot_work->ot_size;
        w++;
        break;
    }

    /* The list is linked by numbers, and 0 is its end. That works because entry 0 is the first of its list: nothing ever stands before it. */
    if (ot_work->ot_top[w] == 0) {
        ot_work->ot_top[w] = pd;
        ot_work->ot_last[w] = pd;
    } else {
        ot_work->ot_last[w]->DmaId = pd - ot_work->dma_top;
        ot_work->ot_last[w] = pd;
    }
}

// XBOX 0x00033bb0 PC 0x0042cc20
void *sgSotLink(sgSot *ot_work, sgSotEnv *env_work) { return ot_link_main(ot_work, env_work, DMA_TAG_END); }

/* Makes the chain, puts the last tag (tagid) behind it and returns its beginning. Then it fits the steps to the depths of this round, for the next
   one: ot_size steps from the smallest to the largest, and one to spare below the smallest. */
// XBOX 0x00033ae0 PC 0x0042cb50
static void *ot_link_main(sgSot *ot_work, sgSotEnv *env_work, unsigned int tagid)
{
    unsigned __int64 *pos;
    int m;

    ot_check(ot_work);
    pos = (unsigned __int64 *)ot_link_sub(ot_work, env_work ? env_work->env_top : 0);
    if (pos) {
        /* the last tag has two words of data: a packet that writes one register, 0x3f (TEXFLUSH: forget the textures in the cache) */
        *pos++ = tagid << 28 | 2;
        *pos++ = 0;
        *pos++ = 0x1000000000008001;
        *pos++ = 0xe;
        *pos++ = 0;
        *pos++ = 0x3f;

        /* w_mini is still 0xffffffff if all entries go in front of or behind the steps */
        if (ot_work->w_mini != 0xffffffff && !(ot_work->flag & SG_SOT_FIXED)) {
            ot_work->ot_width = sgLog2((ot_work->w_max - ot_work->w_mini) / ot_work->ot_size);
            m = ot_work->w_mini - (1 << ot_work->ot_width);
            if (m < 0) m = 0;
            ot_work->w_ofs = m;
        }
    } else {                                                /* an empty table: only the last tag, without data */
        pos = (unsigned __int64 *)ot_work->dmakick_buf;
        *pos++ = tagid << 28;
        *pos++ = 0;
    }
    return ot_work->dmakick_buf;
}

/* DmaId was the number of the next entry and becomes the PS2's command. It is always "ref": sgSotSetGiftag enters no packet without a size. */
#define SET_DMA_ID(dst, od) if ((od)->DmaQwc) (dst)->DmaId = DMA_ID_REF; else (dst)->DmaId = DMA_ID_CALL;
/* If the entry needs other settings than the one before, their tag comes first. Never here, where EnvID is always 0. */
#define ADD_ENV(od) \
    if ((od)->EnvID != 0 && (od)->EnvID != envid) { \
        envid = (od)->EnvID; \
        *pos++ = *(sgSotTag *)&env[envid]; \
    }

/* Writes the chain to dmakick_buf, from the last step to the first. Returns its end, or 0 if there is nothing in the table. The table itself stays as
   it is. STAND-IN: the `continue`s (docs/stand-ins.md). */
// XBOX 0x00033780 PC 0x0042c7f0
static sgSotTag *ot_link_sub(sgSot *ot_work, sgSotEnvData *env)
{
    int w, n, i;
    sgSotTag **ot_top;
    unsigned short *ot_max;
    sgSotTag *od;
    sgSotTag *pos = ot_work->dmakick_buf;
    unsigned short envid = 0, d, num;

    w = ot_work->ot_size + 2;
    ot_top = ot_work->ot_top + w;
    ot_max = ot_work->ot_max + w;
    for (; w >= 0; w--, ot_top--, ot_max--) {
        n = 0;
        od = *ot_top;
        if (od) {
            if (!(ot_work->flag & SG_SOT_NO_SORT)) {
                num = *ot_max;
                if (num < SORT_TAG_MAX) {                   /* few: copy the entries, sort the copies, write them out */
                    sgSotTag *p = SORT_TAG;
                    for (;;) {
                        *p = *od;
                        d = od->DmaId;
                        SET_DMA_ID(p, od)
                        n++;
                        if (d == 0) break;
                        p++;
                        od = ot_work->dma_top + d;
                    }
                    if (n >= 2) ot_qsort_asm(SORT_TAG, n);
                    for (i = 0, p = SORT_TAG; i < n; i++, p++) {
                        ADD_ENV(p)
                        *pos++ = *p;
                    }
                    continue;
                } else if (num < SORT_PAIR_MAX) {           /* more: sort only pointers and depths, then fetch the entries in that order */
                    SotPair *p = SORT_PAIR;
                    for (;;) {
                        p->od = od;
                        p->w = od->W;
                        d = od->DmaId;
                        n++;
                        if (d == 0) break;
                        od = ot_work->dma_top + d;
                        p++;
                    }
                    if (n >= 2) ot_qsort2_asm(SORT_PAIR, n);
                    for (i = 0, p = SORT_PAIR; i < n; i++, p++) {
                        od = p->od;
                        ADD_ENV(od)
                        *pos = *od;
                        SET_DMA_ID(pos, od)
                        pos++;
                    }
                    continue;
                }
            }

            /* too many, or not to be sorted (`flag` asks for that, but it is always 0): in the order in which they were entered */
            for (;;) {
                ADD_ENV(od)
                *pos = *od;
                d = od->DmaId;
                SET_DMA_ID(pos, od)
                pos++;
                if (d == 0) break;
                od = ot_work->dma_top + d;
            }
        }
    }
    return ((unsigned int)pos & 0xfffffff) != (unsigned int)ot_work->dmakick_buf ? pos : 0;
}

/* two entries change places; as is the type they are moved as */
#define SWAP(as, x, y) { as *p = (as *)&(x), *q = (as *)&(y); as tmp = *p; *p = *q; *q = tmp; }

/* Quicksort by depth, largest first; up to 7 entries: the largest of the rest goes to the front, again and again. Entries of the same depth may change
   places. On the PS2 this one and the next are assembly; here they are C, written like sgQsortEasy. */
// XBOX 0x00033220 PC 0x0042c290
static void ot_qsort_asm(sgSotTag *data, int n)
{
    if (n < 2) return;
    if (n == 2) {
        if (data[0].W < data[1].W) SWAP(sgSotTag, data[0], data[1]);
    } else if (n < 8) {
        int i, j, max;
        unsigned int key;

        for (i = 0; i < n - 1; i++) {
            max = i;
            key = data[i].W;
            for (j = i + 1; j < n; j++) {
                if (data[j].W > key) {
                    max = j;
                    key = data[j].W;
                }
            }
            if (max != i) SWAP(sgSotTag, data[i], data[max]);
        }
    } else {
        unsigned int a = data[0].W, b = data[n / 2].W, c = data[n - 1].W;
        unsigned int pivot = MEDIAN(a, b, c);
        sgSotTag *lo = data;                        /* nothing before it is smaller than the pivot */
        sgSotTag *hi = data + n - 1;                /* nothing after it is larger */
        int rest = n;                               /* how many are still to be looked at */
        int left = 0;                               /* how many are before lo */

        while (rest > 0) {
            while (rest > 0 && lo->W > pivot) { lo++; left++; rest--; }
            while (rest > 0 && hi->W < pivot) { hi--; rest--; }
            if (rest > 0) {
                SWAP(sgSotTag, *lo, *hi);
                lo++;
                hi--;
                left++;
                rest -= 2;
            }
        }
        if (left > 1) ot_qsort_asm(data, left);
        if (n - left > 1) ot_qsort_asm(lo, n - left);
    }
}

/* the same for pairs, which are moved as 64-bit numbers */
// XBOX 0x000334a0 PC 0x0042c510
static void ot_qsort2_asm(SotPair *data, int n)
{
    if (n < 2) return;
    if (n == 2) {
        if (data[0].w < data[1].w) SWAP(unsigned __int64, data[0], data[1]);
    } else if (n < 8) {
        int i, j, max;
        unsigned int key;

        for (i = 0; i < n - 1; i++) {
            max = i;
            key = data[i].w;
            for (j = i + 1; j < n; j++) {
                if (data[j].w > key) {
                    max = j;
                    key = data[j].w;
                }
            }
            if (max != i) SWAP(unsigned __int64, data[i], data[max]);
        }
    } else {
        unsigned int a = data[0].w, b = data[n / 2].w, c = data[n - 1].w;
        unsigned int pivot = MEDIAN(a, b, c);
        SotPair *lo = data;
        SotPair *hi = data + n - 1;
        int rest = n;
        int left = 0;

        while (rest > 0) {
            while (rest > 0 && lo->w > pivot) { lo++; left++; rest--; }
            while (rest > 0 && hi->w < pivot) { hi--; rest--; }
            if (rest > 0) {
                SWAP(unsigned __int64, *lo, *hi);
                lo++;
                hi--;
                left++;
                rest -= 2;
            }
        }
        if (left > 1) ot_qsort2_asm(data, left);
        if (n - left > 1) ot_qsort2_asm(lo, n - left);
    }
}

/* counts the entries of each step, for ot_link_sub's choice of how to sort */
// XBOX 0x00033650 PC 0x0042c6c0
static void ot_check(sgSot *ot_work)
{
    int w;
    sgSotTag **ot_top;
    sgSotTag *od;
    unsigned short *ot_max;
    int n;
    unsigned short d;

    w = ot_work->ot_size + 2;
    ot_top = ot_work->ot_top + w;
    ot_max = ot_work->ot_max + w;
    for (; w >= 0; w--) {
        n = 0;
        od = *ot_top;
        if (od) {
            for (;;) {
                d = od->DmaId;
                n++;
                if (d == 0) break;
                od = ot_work->dma_top + d;
            }
        }
        *ot_max = n;
        ot_max--;
        ot_top--;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
