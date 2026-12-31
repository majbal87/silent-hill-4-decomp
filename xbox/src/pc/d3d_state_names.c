/* pc/d3d_state_names.c: four tables that nothing reads, and no function. It is the last file of the game: in the Xbox program its data ends
   at 0x32e7f8, where the data of Microsoft's library begins.

   The tables are a unit matrix, of which no more is known, two lists of -1, likely of Konami's library "kt" for the PS2, and the control
   registers of the PS2's ten DMA channels. The names ktWaitSyncV_sid, ktWaitSyncV_hid and dch are likely, not proven; what speaks for them:
   docs/evidence.md.

   XBOX: the PC's file goes on with what gave it its name: Direct3D's render states and texture stage states, once as numbers and once as
   texts (render_states, stage_states, render_state_names, stage_state_names), and 1,520 unused bytes (unused_13d4b38). None of that is in
   the Xbox program: it has no text that begins with D3DRS_ or D3DTSS_, and the four tables below are followed at once by the library's data.
   The three numbers of sh4.h stand twice in front of the unit matrix (0x32e758, 0x32e764). They are kt_scene.c's and kt_scene_lost.c's, as in
   the PC program, and not this file's: the compiler lays a table of 64 bytes on a line of 8, so this file's own numbers would stand 16 bytes in
   front of the matrix, at 0x32e760, and the second set begins at 0x32e764. So the file says NO_PC_FLOATS, as the PC's does.
   No instruction of the program names any of the four (tools/xbox/refs.py); their place follows from the order of the files
   (tools/xbox/make_blocks.py, tools/xbox/blocks.tsv), and the judge compares their bytes there. */
#define NO_PC_FLOATS
#include "sh4.h"

static float unit_matrix[4][4] = { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };   /* 32e770 */
static int ktWaitSyncV_sid[4] = { -1, -1, -1, -1 };     /* 32e7b0  the name is likely, see above */
static int ktWaitSyncV_hid[4] = { -1, -1, -1, -1 };     /* 32e7c0 */
static u32 dch[10] = {                                  /* 32e7d0  the name is likely; VIF0, VIF1, GIF, IPU from and to, SIF0, SIF1, SIF2, SPR from and to */
    0x10008000, 0x10009000, 0x1000a000, 0x1000b000, 0x1000b400, 0x1000c000, 0x1000c400, 0x1000c800, 0x1000d000, 0x1000d400
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
