/* sh4/game/message/message_load_lost.c (file and name ours): seven numbers (0x2e4870) and 1,720 bytes (0xca19a0) that nothing in the program uses,
   between the variables of message_load.c and misc_frame.c. The prototype has no file in this place, so what they were is not known.
   The PC program has them too, and there they are a file of their own, because the three numbers of sh4.h stand in front of them once more. The Xbox
   program has only one set of three in front (0x2e4864). So either this file or message_load.c did without sh4.h; which one cannot be told, and
   this file goes without. */

static int unknown[7] = { 4, 4, 18, 8, 24, 1, 2 };
/* That they are not message_load.c's: a variable of 64 bytes or more puts its file's block on a line of 8, and message_load.c's begins at 0xca199c.
   They can also have stood in front of misc_frame.c's variables. (1,720 is ten times 172, the size of a MessageHandleWork; that may be chance.) The
   name is ours. */
static char unused_ca19a0[1720] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
