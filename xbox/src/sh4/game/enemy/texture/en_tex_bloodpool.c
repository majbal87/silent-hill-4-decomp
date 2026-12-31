/* sh4/game/enemy/texture/en_tex_bloodpool.c: the pool of blood under a dead enemy or a pinned ghost (effect/en_effect_bloodpool.c) */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "en_texture.h"

// XBOX 0x000c6800 PC 0x004c1ec0
void *EnemyTexBloodPoolTexData(void)
{
    return EnemyTexDataAddress(BLOOD_POOL_TEX_FILE, 0);
}

// XBOX 0x000c6810 PC 0x004c1ed0
void *EnemyTexBloodPoolClutData(void)
{
    return EnemyTexClutDataAddress(BLOOD_POOL_TEX_FILE, 0);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
