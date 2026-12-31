/* The state of the camera in Henry's flat. The developers had this variable in a header, as a static: so every file that includes it and has
   variables without a value of its own carries a copy of 0x80 bytes that nobody uses (the prototype's debug data lists cam3_work in the same
   files; the places of the other variables show it on the PC). Only game_camera_3ldk.c's copy is the real one.
   camera_funcs.h brings this too. Include it only where the game has it. */
#ifndef CAMERA_3LDK_WORK_H
#define CAMERA_3LDK_WORK_H
#include "game_camera.h"
static _cam3Work cam3_work;
static __inline int cam3IsForceRotate(void) { return cam3_work.forceRotate; }   /* something in the header used the variable */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
