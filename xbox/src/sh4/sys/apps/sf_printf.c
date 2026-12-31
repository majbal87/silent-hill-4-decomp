/* sh4/sys/apps/sf_printf.c: the developers' printing of messages. In the prototype this file has this one function (40 bytes of code);
   in the Xbox game, as in the PC's, it is empty, and the linker made it one with every other empty function (0x172250). 33 places still call
   it, all but two with a message.
   The file has no copy of sh4.h's three numbers: the program has none between sf_pathfind.c's and font_dic.c's. Whether the Xbox had the
   function in a file of this name is the prototype's word; nothing in the game can show it. */
#define NO_PC_FLOATS
#include "sys_apps.h"

/* 0x172250. No address line: a file with nothing but merged functions has no place of its own in the code, and the link tools
   would take the line for one; tools/xbox/match.py checks the function all the same, through the code that calls it. */
void sfPrintfEXT(char *format, ...) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
