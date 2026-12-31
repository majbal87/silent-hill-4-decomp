/* sglib/renderer/TErender/model3_in.c: what the files of the model drawing share. In the prototype model3_env stands here too: its place in memory
   is right behind model3_junk. In the program it is among the globals without a value, which does not tell its file; here it is in model3_env.c. */
#include "sg_terender.h"

Model3Junk model3_junk = { 0 };             /* 0xfa0240 */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
