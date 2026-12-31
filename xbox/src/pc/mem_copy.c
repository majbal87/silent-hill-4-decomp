/* pc/mem_copy.c: the PC's fast copy for what goes to the graphics card and the sound. It is not in the Xbox program, so this file has no
   function here.

   Taken out (the PC source has it, src/pc/mem_copy.c): memCopyFast (PC 0x404a00).
   How it is known: the function is written in assembly around the instruction movntq, which writes past the cache. The game's own code of the
   Xbox program (0x11000 to 0x172250) was searched for that instruction's bytes (0f e7), and they do not occur. Microsoft's Direct3D behind it
   has the instruction in three stretches of its own copy loops: one in a copy routine just before D3DDevice_DrawVerticesUP, two inside
   D3DDevice_DrawIndexedVertices. None of them is this function. */

/* The file itself is still in the Xbox program: the three numbers of sh4.h stand once between gs_state.c's variables and d3d_pshader.c's
   (0x2697bc), where the PC program has this file's. Nothing points at them; the place follows from the order of the files
   (tools/xbox/make_blocks.py). */
#include "sh4.h"
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
