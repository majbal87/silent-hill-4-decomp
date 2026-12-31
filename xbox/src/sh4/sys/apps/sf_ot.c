/* sh4/sys/apps/sf_ot.c: left over from the PS2: the drawing order table (sg_sot.h) and the buffer in which a frame's drawing packets are built.
   On the PS2 sfOtSendAll sent the packets to the graphics chip, sorted by depth. Here it is empty, and nothing in this file reaches the screen.

   The game still goes through the motions: the main loop (pc/main.c) empties table and buffer in every frame with sfOtReset, and en_packet.c and
   sf_2d.c build packets. That takes two steps: sfOtPacketBufferGet gives the place for the next packet, and sfOtPacketBufferFix, called when it is
   written, keeps it by moving on behind it. If Fix is called with 0, the next packet overwrites this one. */
// TIE: sfOtPacketBufferFix (its bytes depend on how many declarations the headers in front of it hold: docs/xbox/open-functions.md, "Ties")
#define NO_PC_FLOATS                    /* see sh4.h, and docs/evidence.md */
#include "sys_apps.h"
#include <stdio.h>
#include <string.h>

#define OT_SIZE 32                          /* steps of depth in the table; also the number of settings, see sgSotEnv */
#define OT_DMA_MAX 8000                     /* packets the table has room for */
#define PACKET_BUFFER_SIZE 0x30000
#define PACKET_MAX 0x1000                   /* sfOtPacketBufferGet wants more room than this to be left */

typedef struct { unsigned __int64 d[2]; } sfOtQword;    /* 128-bit integer on the PS2 */

/* The types down to sfOtTexLoadCallbackAllocateList are for textures that a frame needs in the PS2's video memory. The functions that used them
   are not in the program: sfOtTexDataReset only clears the list. */
typedef enum {
    SF_OT_TEXMODE_EMPTY,
    SF_OT_TEXMODE_TEXDATA_ONLY,
    SF_OT_TEXMODE_TEXDATA_WITH_CLUT,
    SF_OT_TEXMODE_LOAD_FUNC
} sfOtTexMode;
typedef struct {
    sfOtTexMode mode;
    union {
        struct { void *texdata; void (*call_back)(unsigned int); } addr;
        struct { void *texdata; void *clutdata; void (*call_back)(unsigned int, unsigned int); } tcaddr;
        struct { void (*load_func)(unsigned int); unsigned int data; } func;
    } u;
} sfOtTexData;

typedef struct {
    void (*func)(unsigned int, unsigned int);
    unsigned int data1, data2;
} sfOtTexLoadCallback;
typedef struct sfOtTexLoadCallbackAllocateList {
    sfOtTexLoadCallback work[16];
    int use_num;
    struct sfOtTexLoadCallbackAllocateList *next;
} sfOtTexLoadCallbackAllocateList;

typedef struct {
    sfOtQword *env_packet[OT_SIZE];         /* 000 the rows of env_packet_buf */
    sgSot sot_work;                         /* 080 the table */
    sgSotEnv *sot_env_work;                 /* 0b4 */
    char *packet_buffer;                    /* 0b8 not used: single_buffer_top does this */
    char *otbuff;                           /* 0bc the table's memory, from the memory stack */
    sfOtTexData texture[16];                /* 0c0 not used, only cleared */
    sfOtTexLoadCallbackAllocateList *callback_allocatelist;     /* 1c0 not used */
} sfOtWork;

static char pkbuff[PACKET_BUFFER_SIZE];     /* the frame's packets */
static char *single_buffer_top;             /* the first free byte of pkbuff */
static sfOtQword env_packet_buf[OT_SIZE][16];
static char envbuff[512];
static sfOtWork sf_ot_work;
static int check_flag = 0;                      /* 1 between sfOtPacketBufferGet and sfOtPacketBufferFix; nothing asks for it */

// XBOX 0x001518a0 PC 0x00553ad0
static void InitWork(void)
{
    int size, i;

    memset(&sf_ot_work, 0, sizeof(sf_ot_work));
    size = sgSotNeedSize(OT_SIZE, OT_DMA_MAX);
    sf_ot_work.otbuff = sfMemoryStackAlloc(size);
    sgSotConstruct(&sf_ot_work.sot_work, OT_SIZE, sf_ot_work.otbuff, size);
    sf_ot_work.sot_env_work = sgSotEnvConstruct(envbuff, OT_SIZE);
    for (i = 0; i <= OT_SIZE - 1; i++) {        /* MATCH: "<= OT_SIZE - 1"; with "< OT_SIZE" 1 byte differs */
        sf_ot_work.env_packet[i] = env_packet_buf[i];
        *(int *)&sf_ot_work.env_packet[i][15] = 123456789;      /* a mark at the end of each row, probably to notice an overrun; nothing checks it */
    }
}

static __inline void sfOtPacketBufferReset(void)
{
    single_buffer_top = pkbuff;
    check_flag = 0;
}

/* Returns the place for the next packet, or 0 if no more than PACKET_MAX bytes are left. The packet's size is not known yet. */
// XBOX 0x00151950 PC 0x00553bc0
void *sfOtPacketBufferGet(void)
{
    check_flag = 1;
    return (unsigned int)(single_buffer_top - pkbuff) < PACKET_BUFFER_SIZE - PACKET_MAX ? single_buffer_top : 0;
}

/* Keeps the packet of size bytes that was just written there: the next one begins behind it, at a multiple of 16. Returns 1 if the packet has run
   over the end of the buffer (then it is not kept), else 0. No caller asks for that. */
// XBOX 0x00151980 PC 0x00553bf0
int sfOtPacketBufferFix(int size)
{
    void *addr;

    check_flag = 0;
    addr = single_buffer_top + size;
    addr = (void *)(((unsigned int)addr + 15) & ~15);
    if ((unsigned int)((char *)addr - pkbuff) >= PACKET_BUFFER_SIZE) {
        printf("Error:SingleBuffer Capacity Over\n");
        return 1;
    }
    single_buffer_top = addr;
    return 0;
}

// XBOX 0x001519d0 PC 0x00553c40
sgSot *sfOtSotWork(void) { return &sf_ot_work.sot_work; }

/* Once, at the start of the program. */
// XBOX 0x001519e0 PC 0x00553c50
void sfOtInit(void)
{
    InitWork();
    sfOtPacketBufferReset();
}

static __inline void sfOtTexDataReset(void) { memset(sf_ot_work.texture, 0, sizeof(sf_ot_work.texture)); }

/* Before each frame: table and buffer are empty again. */
// XBOX 0x00151a00 PC 0x00553c70
void sfOtReset(void)
{
    sfOtPacketBufferReset();
    sfOtTexDataReset();
    sgSotReset(&sf_ot_work.sot_work);
}

/* On the PS2 it sends the frame's packets. Empty on the Xbox, as on the PC, but the main loop still calls it. */
/* XBOX: the place is the program's shared empty function. MainLoop (pc/main.c, 0x34070), which matches, calls it there at 0x340c5, between
   soundSystemMain and GameExecPostdrawOt, where the text has this call. */
// XBOX 0x00172250 PC 0x00401000
void sfOtSendAll(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
