/* sh4/game/enemy/texture/en_tex_ghoststain.c: the stains on walls that ghosts come out of (ghost/en_ghoststain.c) */
#define NO_PC_FLOATS            /* XBOX: the program's file has no copy of the three numbers of sh4.h (its variables show it); the PC's has */
#include "en_texture.h"

#define GHOSTSTAIN_TEX_FILE ARC(FILE_ENEMY_TEX, 1)

static EnemyTexRectangle ghoststain_tex[12] = {                                 /* 0x2a92f8 */
    { 0, 0, 0, 0 }, { 0, 0, 32, 32 }, { 0, 32, 32, 128 }, { 0, 160, 32, 96 }, { 32, 0, 96, 64 }, { 32, 64, 96, 96 },
    { 128, 0, 96, 160 }, { 32, 160, 192, 96 }, { 224, 0, 32, 64 }, { 224, 64, 32, 64 }, { 224, 128, 32, 64 }, { 224, 192, 32, 64 }
};

// XBOX 0x000c8730 PC 0x004c5140
void *EnemyTexGhostStainTexData(void)
{
    return EnemyTexDataAddress(GHOSTSTAIN_TEX_FILE, 0);
}

/* type: 1 to 11 */
// XBOX 0x000c8740 PC 0x004c5150
void EnemyTexGhostStainParameterSet(EnemyTexParameter *ptex, int type)
{
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_GHOSTSTAIN);
    EnemyTexParameterSetSTAndRegionClampByRect(ptex, &ghoststain_tex[type]);
}

// XBOX 0x000c8770 PC 0x004c5180
int EnemyTexGhostStainGetWidth(int type)
{
    return ghoststain_tex[type].w;
}

// XBOX 0x000c8780 PC 0x004c5190
int EnemyTexGhostStainGetHeight(int type)
{
    return ghoststain_tex[type].h;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
