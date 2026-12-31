/* sglib/sort/OT: the drawing order table ("sot": sorted order table). Drawing packets are entered with a depth and come out as one chain,
   farthest first. On the PS2 the chain was handed to its DMA hardware. The PC draws nothing with it: the table of sf_ot.c is filled and emptied
   again in every frame, but the chain is never made (sg_sot.c).
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them. */
#ifndef SG_SOT_H
#define SG_SOT_H

/* one entry: 16 bytes in the form of a DMA tag. While the table is filled, DmaId is the number of the next entry in the same
   step; 0: the last. */
typedef struct sgSotTag {
    unsigned short DmaQwc;                  /* 0 the packet's size in 16-byte words */
    unsigned short DmaId;                   /* 2 */
    void *Addr;                             /* 4 the packet */
    unsigned int W;                         /* 8 its depth */
    unsigned short VifQwc;                  /* c the same as DmaQwc */
    unsigned char EnvID;                    /* e the settings it needs, a number in the sgSotEnv; 0: any. Always 0 on the PC */
    unsigned char VifDirect;                /* f 0x50: the PS2's command DIRECT */
} sgSotTag;

typedef struct {
    sgSotTag **ot_top;                      /* 00 the first entry of each step of depth. 0: what is drawn after all steps; 1 to ot_size + 1:
                                               the steps, the largest number the farthest; ot_size + 2: what is drawn before them */
    sgSotTag **ot_last;                     /* 04 the last entry of each */
    unsigned short ot_size;                 /* 08 number of steps */
    unsigned short ot_width;                /* 0a a step is 2^ot_width deep */
    unsigned int flag;                      /* 0c SG_SOT_...; always 0 on the PC */
    unsigned int w_ofs;                     /* 10 depth of the first step */
    unsigned int w_mini;                    /* 14 smallest and */
    unsigned int w_max;                     /* 18 largest depth entered since the last reset */
    unsigned int dma_max;                   /* 1c room for entries */
    sgSotTag *dma_top;                      /* 20 all entries */
    sgSotTag *dmabuf_pos;                   /* 24 the next free one */
    sgSotTag *dmakick_buf;                  /* 28 where the finished chain goes */
    unsigned short *ot_max;                 /* 2c how many entries each step has */
    unsigned int dmatag_num;                /* 30 how many entries there are */
} sgSot;                                    /* 0x34 bytes */

/* sgSot.flag; neither is ever set on the PC */
#define SG_SOT_NO_SORT  1                   /* entries of the same step stay in the order they came in */
#define SG_SOT_FIXED    2                   /* w_ofs and ot_width are not adapted to the depths of the last round */

/* w, a packet's depth: 24 bits. With one of these in the highest byte it is drawn before or after all steps instead, and only
   its low 16 bits count. With SG_SOT_W_FIRST the smallest number is drawn first, everywhere else the largest. */
#define SG_SOT_W_FIRST  0x80000000
#define SG_SOT_W_LAST   0xff000000

/* settings that the chain switches to before a packet that needs others than the last */
typedef struct {
    unsigned short DmaQwc;                  /* 0 */
    unsigned short DmaId;                   /* 2 */
    void *Addr;                             /* 4 */
    unsigned int pad1;                      /* 8 */
    unsigned short VifQwc;                  /* c */
    unsigned char pad2;                     /* e */
    unsigned char VifDirect;                /* f */
} sgSotEnvData;
typedef struct sgSotEnv {
    sgSotEnvData *env_top;                  /* 0 the table itself: this head stands in its place 0 */
    unsigned int env_max;                   /* 4 */
    unsigned int free;                      /* 8 */
    unsigned int pad;                       /* c */
} sgSotEnv;

/* ---------------------------------------------------------------- sg_sot.c */
unsigned int sgSotNeedSize(unsigned int ot_size, unsigned int tag_max);     /* bytes of memory for that many steps and entries */
void sgSotConstruct(sgSot *ot_work, unsigned int ot_size, void *workarea, unsigned int work_size);
void sgSotReset(sgSot *ot_work);
int sgSotSetGiftag(sgSot *ot_work, void *giftag, unsigned int w, unsigned int size);        /* size: 16-byte words. -1: the table is full */
int sgSotSetGiftagWithEnv(sgSot *ot_work, void *giftag, unsigned int w, unsigned int size, unsigned short envid);
void *sgSotLink(sgSot *ot_work, sgSotEnv *env_work);                        /* the finished chain */

/* ---------------------------------------------------------------- sg_sotenv.c */
sgSotEnv *sgSotEnvConstruct(void *workarea, unsigned int env_max);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
