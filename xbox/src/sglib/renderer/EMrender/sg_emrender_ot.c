/* sglib/renderer/EMrender/sg_emrender_ot.c: memory for the see-through triangles of sg_emrender_vu0.c, and the list that sorts them by depth
   ("OT": ordering table).

   A leftover of the PS2. Here nobody calls sgEMRenderSotInit, which sets the list up (it is not even in the program). So sgEMRenderSot gives a
   list full of zeros, with which nothing can be done: the first sgSotReset would write to address 0. sgEMRenderSotEnv always gives 0. Why the
   game does not come that far: see sg_emrender_vu0.c. */
// TIE: sgEMRenderOtPacketBufferFix (its bytes depend on how many declarations the headers in front of it hold: docs/xbox/open-functions.md, "Ties")
#include "sg_emrender.h"
#include "sys_apps.h"       /* sg_sot.h: sgSot */
#include <stdio.h>

#define PACKET_BUFFER_SIZE 0x40000
#define OT_SIZE 0x100
#define OT_DMA_MAX 2000

static char pkbuff[PACKET_BUFFER_SIZE];
static char *single_buffer_top;               /* where the next packet goes */
static sgSot sot_work;
static sgSot *sot_ptr;
static char otbuff[0x10000];
static char envbuff[0x200];
static sgSotEnv *sot_env_work;
static int check_flag = 0;                    /* 1 from sgEMRenderOtPacketBufferGet to sgEMRenderOtPacketBufferFix */

// XBOX 0x00029c00 PC 0x00422d70
void sgEMRenderOtPacketBufferReset(void)
{
    single_buffer_top = pkbuff;
    check_flag = 0;
}

/* Returns where the next packet goes, or 0 if not more than 4 KB are left. sgEMRenderOtPacketBufferFix must follow, with the packet's size. */
// XBOX 0x00029c20 PC 0x00422d90
void *sgEMRenderOtPacketBufferGet(void)
{
    if (check_flag) printf("you need call sfOtPacketBufferFix before sfOtPacketBufferGet\n");
    check_flag = 1;
    if ((u32)(single_buffer_top - pkbuff) >= PACKET_BUFFER_SIZE - 0x1000) {
        printf("Error:SingleBuffer Capacity Over\n");
        return 0;
    }
    return single_buffer_top;
}

/* `size` bytes were written; the next packet starts at a multiple of 16. */
// XBOX 0x00029c70 PC 0x00422de0
void sgEMRenderOtPacketBufferFix(int size)
{
    char *addr;

    check_flag = 0;
    addr = (char *)((u32)(single_buffer_top + size + 15) & ~15);
    if ((u32)(addr - pkbuff) >= PACKET_BUFFER_SIZE) printf("Error:SingleBuffer Capacity Over\n");
    else single_buffer_top = addr;
}

/* never called, and not in the program; written after the prototype */
void sgEMRenderSotInit(void)
{
    int size;

    sot_ptr = &sot_work;
    size = sgSotNeedSize(OT_SIZE, OT_DMA_MAX);
    if (size > sizeof(otbuff)) printf("sgEMRender:OT packet buffer OVER\n", sizeof(otbuff), size);
    sgSotConstruct(sot_ptr, OT_SIZE, otbuff, sizeof(otbuff));
    sot_env_work = sgSotEnvConstruct(envbuff, 3);
    sgEMRenderOtPacketBufferReset();
}

// XBOX 0x00029cb0 PC 0x00422e20
sgSot *sgEMRenderSot(void) { return &sot_work; }
// XBOX 0x00029cc0 PC 0x00422e30
sgSotEnv *sgEMRenderSotEnv(void) { return sot_env_work; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
