/* sglib/renderer/TErender/model_func.c: a list of functions that models may ask for by number. Nothing on the PC calls ModelFunc, so the linker left
   it out; it cannot be compared and is written after the prototype.
   The prototype has two files for this place, this one and model_ot.c (the drawing order of the models). The game has the three numbers of sh4.h
   once here (between model3_vu1.c and sg_terender.c four times from 0x611724 to 0x611748, for three files we know), and 256 bytes without a value
   between the variables of model_common.c and sg_temodel.c: the size of this file's one variable in the prototype, where model_ot.c's has 2,112.
   So it is this file; the other had no such numbers, or was gone. */
#include "sh4.h"

typedef int (*ModelFuncPtr)(void *a, void *b, int c, void *d);          /* the names in this line are ours */
static ModelFuncPtr func_table[64] = { 0 };     /* f8d0a0. Not static in the prototype */

ModelFuncPtr ModelFunc(int id) { return func_table[id]; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
