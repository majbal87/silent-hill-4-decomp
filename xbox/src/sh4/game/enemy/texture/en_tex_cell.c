/* sh4/game/enemy/texture/en_tex_cell.c: the surface of the enemy "cell": 64 pictures of 64 x 32 */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "en_texture.h"

#define CELL_TEX_FILE FILE_ENEMY_CELL

// XBOX 0x000c6820 PC 0x004c1ee0
void *EnemyTexCellTexData(void)
{
    return EnemyTexDataAddress(CELL_TEX_FILE, 0);
}

// XBOX 0x000c6830 PC 0x004c1ef0
void *EnemyTexCell2TexData(void)
{
    return EnemyTexDataAddress(CELL_TEX_FILE, 1);
}

/* id: counts on: the pictures run forwards, then backwards */
// XBOX 0x000c6840 PC 0x004c1f00
void EnemyTexCellParameterSet(EnemyTexParameter *ptex, int id)
{
    int u, v, r;

    EnemyTexParameterConstruct(ptex, EN_TEX_ID_CELL);
    r = id / 64 & 1;
    id %= 64;
    if (r) id = 63 - id;
    u = id % 8 * 64;
    v = id / 8 * 32;
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, u, v, u + 64, v + 32);
    EnemyTexParameterRotate(ptex, EN_TEX_ROT_RIGHT90);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
