/* sglib/renderer/TErender/model3_equip.c: which parts of a model are hidden (things a character can put on or off), one bit per part. */
#include "sg_terender.h"

/* 1 if part `id` is to be drawn */
// XBOX 0x0002e550 PC 0x00427c80
int Model3WorkEquipmentFlag(void *work_, int id)
{
    ModelWork *work = work_;
    return !(((u32 *)&work->equipment_flag)[id / 32] & (1 << (id % 32)));
}

/* replaces the bits chosen by mask with those of flag. On the PS2 this is done with 128-bit instructions. */
// XBOX 0x0002e590 PC 0x00427cc0
void Model3WorkSetEquipmentFlagMulti(void *work_, u_long128 mask, u_long128 flag)
{
    ModelWork *work = work_;
    u_long128 data;
    u_long128 result;
    u_long128 tmp0;
    u_long128 tmp1;

    data.lo = work->equipment_flag.lo;
    data.hi = work->equipment_flag.hi;
    tmp0.lo = data.lo & ~mask.lo;
    tmp0.hi = data.hi & ~mask.hi;
    tmp1.lo = flag.lo & mask.lo;
    tmp1.hi = flag.hi & mask.hi;
    result.lo = tmp0.lo | tmp1.lo;
    result.hi = tmp0.hi | tmp1.hi;
    work->equipment_flag.lo = result.lo;
    work->equipment_flag.hi = result.hi;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
