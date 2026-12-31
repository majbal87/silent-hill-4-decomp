/* sh4/game/message/message_load_lost.c (file and name ours): a file of the game of which only the three numbers of sh4.h and seven more are left (0x653b08),
   between message_load.c and misc_frame.c. Nothing points at them, and the prototype has no file in this place, so what they were is not
   known. */
#include "sh4.h"

static int unknown[7] = { 4, 4, 18, 8, 24, 1, 2 };
/* 108d010: 1,720 bytes that nothing in the program uses, between the variables of message_load.c and misc_frame.c. They are not message_load.c's:
   a variable of 64 bytes or more would put that file's block on a line of 8, and it stands at 108d00c. So they are this file's, or stood in front
   of misc_frame.c's; what they were is not known. (1,720 is ten times 172, the size of a MessageHandleWork; that may be chance.) The name is a
   placeholder of ours. */
static char unused_108d010[1720] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
