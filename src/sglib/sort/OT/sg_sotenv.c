/* sglib/sort/OT/sg_sotenv.c: the settings that packets of the drawing order table can ask for. Not on the PC: sgSotEnvSetGifPacket, which
   enters them; so the table stays as it is made here. */
#include "sh4.h"
#include "sg_sot.h"

const sgSotEnvData init_env = { 0, 0x1000, 0, 0, 0, 0, 0 };             /* 5b7cf4 a DMA tag without data */

// PC 0x0042cc40
sgSotEnv *sgSotEnvConstruct(void *workarea, unsigned int env_max)
{
    sgSotEnv *env_work = workarea;
    unsigned int i;
    sgSotEnvData d_init_env = init_env;

    env_work->env_top = workarea;
    env_work->env_max = env_max;
    env_work->free = 1;
    for (i = 1; i < env_max; i++) ((sgSotEnvData *)env_work)[i] = d_init_env;
    return env_work;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
