/* pc/place_mark.c (folder, file and function names ours): notes where the player is: at the title, or in which stage. Nothing in the program
   reads the number: perhaps the developers did, with a debugger. There is no prototype for this file. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_misc.h"

/* ---------------------------------------------------------------- data that nothing uses
   STAND-IN: between the disc error screen's data and d3d_device.c's the Xbox program has two more beginnings of a file: the three numbers of
   sh4.h at 0x2694b0, followed by the 340 bytes below and the table of stage_picture.h, and at 0x269760, followed by nothing. No
   instruction of the program names any of these bytes (tools/xbox/refs.py), so nothing says what they were for, and the judge cannot check
   them; they were compared apart from it: this file's data, built with the judge's settings, is equal to the program's 0x2694b0 to 0x26975f.
   That they are this file's is likely, not proven: the functions between sysError and d3dSetRefresh are this file's four, the files stand in the
   PC's order elsewhere, and the PC has place_mark.c first and then a file without functions (place_mark_lost.c). The bytes end with the
   table of stage_picture.h (0x269610), which the PC's place_mark.c has too.
   What they are is read from their form alone: the first is laid out as the pixel shaders of d3d_pshader.c are, the second and third as the
   vertex declarations and the vertex shaders of d3d_vshader.c. All names are ours. */
D3DPIXELSHADERDEF unused_ps_def = {              /* 2694c0 */
    { 0xd8d130d2, 0xddd130dd, 0, 0, 0, 0, 0, 0 },
    0x00000c00,
    0x00001c80,
    { 0xecececec, 0x1d1d1d1d, 0, 0, 0, 0, 0, 0 },
    { 0x13131313, 0, 0, 0, 0, 0, 0, 0 },
    { 0x00000d00, 0x00000c00, 0, 0, 0, 0, 0, 0 },
    { 0xc8c120c2, 0xcdc120cd, 0, 0, 0, 0, 0, 0 },
    0,
    0,
    0,
    { 0x00000d00, 0x00000c00, 0, 0, 0, 0, 0, 0 },
    0x00011102,
    0x00000001,
    0,
    0,
    0xffffff20,
    0xfffffff1,
    0x000001ff
};
DWORD unused_vs_decl[6] = { 0x20000000, 0x40320000, 0x40400001, 0x40400002, 0x40220003, 0xffffffff };       /* 2695b0 */
DWORD unused_vs_code[17] = {                     /* 2695c8  four instructions */
    0x00042078,
    0x00000000, 0x0020001b, 0x0836106c, 0x2070f800,
    0x00000000, 0x0020021b, 0x0836106c, 0x2070f818,
    0x00000000, 0x0020041b, 0x0836106c, 0x2070f820,
    0x00000000, 0x0020061b, 0x0836106c, 0x2070f849
};
int unused_26960c = 1;                  /* 26960c */
#include "stage_picture.h"             /* 269610  ORDER: here, behind the other tables, not at the top */

/* XBOX: the PC source has 8 unused bytes before place_mark (`unused_6a7d80`), whose meaning nobody knew. The Xbox program has place_mark_saved in the 4
   bytes right before place_mark, and the two functions that use it, which are not in the PC program. So 4 of the PC's 8 bytes were most likely this. */
int place_mark_saved = 0;                   /* 331098  the mark while a film plays */
int place_mark = 0;                         /* 33109c  PLACE_MARK_..., or a stage's number + 2 */

// XBOX 0x00012350 PC 0x00402590
void placeMarkSet(int place) { place_mark = place; }
// XBOX 0x00012360 PC 0x004025a0
void placeMarkSetStage(int stage) { place_mark = stage + 2; }
/* Xbox only (names ours): the film player keeps the mark before it sets PLACE_MARK_NONE (0x1f100), and puts it back when the film is over (0x1f2f1).
   Nothing else in the Xbox program reads place_mark either. */
// XBOX 0x00012370
void placeMarkSave(void) { place_mark_saved = place_mark; }
// XBOX 0x00012380
void placeMarkRestore(void) { place_mark = place_mark_saved; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
