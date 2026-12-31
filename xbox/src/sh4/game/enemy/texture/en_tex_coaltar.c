/* sh4/game/enemy/texture/en_tex_coaltar.c: something black and thick ("coal tar") */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "en_texture.h"

#define COALTAR_TEX_FILE ARC(FILE_ENEMY_TEX, 0)

// XBOX 0x000c68c0 PC 0x004c1f80
void *EnemyTexCoaltarTexData(void)
{
    return EnemyTexDataAddress(COALTAR_TEX_FILE, 0);
}

/* type: its lowest bit chooses one of two pictures */
// XBOX 0x000c68d0 PC 0x004c1f90
void EnemyTexCoaltarParameterSet(EnemyTexParameter *ptex, int type)
{
    type &= 1;
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_COALTAR);
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, 0, type * 64 / 2, 64, (type + 1) * 64 / 2);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
