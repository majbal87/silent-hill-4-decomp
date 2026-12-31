/* sh4/sys/env/sf_env.c: the speed the game runs at */
#include "sys_env.h"
#include "pc_d3d.h"

// PC 0x0055ae50
int sfSysEnvFPS(void) { return sys_fps; }
// PC 0x0055ae60
float sfSysEnvSPF(void) { return 1.0f / sys_fps; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
