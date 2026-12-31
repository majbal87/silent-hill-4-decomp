/* sglib/renderer/TErender/model_common.c: the two work areas of the model drawing code; each model takes the one the model before it
   did not use (on the PS2 the first was still being sent to the graphics chip). */
#include "sg_terender.h"

/* ORDER: these three, on the Xbox. `= 0`: see sg_matrix_zero (sg_matrix.c) */
ModelCommonWork model_common_work_db[2] = { 0 };
static int model_common_work_page = 0;
ModelCommonWork *model_common_work = 0;

// XBOX 0x00030740 PC 0x00429800
void ModelCommonWorkInit(void)
{
    static int initialized = 0;

    if (!initialized) {
        model_common_work_page = 0;
        model_common_work = &model_common_work_db[0];
        initialized = 1;
    }
}

// XBOX 0x00030770 PC 0x00429830
void ModelCommonWorkFlip(void)
{
    model_common_work_page ^= 1;
    model_common_work = &model_common_work_db[model_common_work_page];
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
