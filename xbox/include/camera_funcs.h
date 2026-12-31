/* The two tables of the cameras' functions, by CAMERA_KIND: the flat's camera, and the one everywhere else. They stand here because the
   developers had them in a header, as statics: each file that includes it has its own copy, right behind the three numbers of sh4.h, used or
   not (37 times in the program; the prototype's debug data lists both tables in the same files). So this header belongs in exactly those
   files, before their first variable: effects, cameras, sound and a few more. The names are the developers'. */
#ifndef CAMERA_FUNCS_H
#define CAMERA_FUNCS_H
#include "camera_3ldk_work.h"
static void (*camInitFuncs[2])(void) = { Camera3ldkInit, CameraAnotherStageInit };
static void (*camera_main_funcs[3])(sfObj *) = { Camera3ldkMain, CameraAnotherMain };      /* the third stays 0, in the prototype too */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
