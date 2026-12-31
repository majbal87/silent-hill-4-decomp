/* Goes in front of every file of a 64-bit trial (the compiler's -include): what the changed copy of the source needs and the original does not have. */
#ifndef PORT64_H
#define PORT64_H
#include <stddef.h>
#include <stdlib.h>
#include <math.h>

/* One word of a message program (game_message.h). The programs are rows of numbers, and some of the numbers are addresses of functions or of other programs. message_ctrl_dt.c reads
   them as McdData, a union with a pointer in it, so with 64-bit pointers every word of a row has to be 8 bytes wide. */
typedef unsigned long long mcd_t;

/* The game keeps many addresses in 32-bit words, some of them inside the loaded files. The word stays 32 bits wide, and this makes the address of it again. It works because everything that
   the program owns lies between 4 GB and 8 GB: on a Mac with Apple's chip the program and its stack do, and memory that it asks for at a place of its own choice. So the upper half is always 1.
   This is a makeshift of the trial. On another system the window must lie somewhere else, or the words must become numbers of a table. */
#define WINDOW 0x100000000ul
static __inline void *PTR32(unsigned int word) { return word ? (void *)(WINDOW | word) : 0; }
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
