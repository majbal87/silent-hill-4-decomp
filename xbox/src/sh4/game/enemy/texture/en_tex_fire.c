/* sh4/game/enemy/texture/en_tex_fire.c: flames, sparks, a torch. The flames are rows of pictures: id counts on and begins again by itself */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "en_texture.h"

#define FIRE_TEX_FILE  ARC(FILE_ENEMY_TEX, 3)   /* picture 0 the sparks; 1 is a light by its name, and nothing draws it */
#define FLAME_TEX_FILE ARC(FILE_FLAME_TEX, 0)   /* the two flames */
#define TOACH_TEX_FILE ARC(FILE_FLAME_TEX, 1)

// XBOX 0x000c8570 PC 0x004c4f80
void *EnemyTexFireTexData(void)
{
    return EnemyTexDataAddress(FIRE_TEX_FILE, 0);
}

// XBOX 0x000c8580 PC 0x004c4f90
void *EnemyTexFireLightTexData(void)
{
    return EnemyTexDataAddress(FIRE_TEX_FILE, 1);
}

// XBOX 0x000c8590 PC 0x004c4fa0
void *EnemyTexFlame1TexData(void)
{
    return EnemyTexDataAddress(FLAME_TEX_FILE, 0);
}

// XBOX 0x000c85a0 PC 0x004c4fb0
void *EnemyTexFlame2TexData(void)
{
    return EnemyTexDataAddress(FLAME_TEX_FILE, 1);
}

// XBOX 0x000c85b0 PC 0x004c4fc0
void *EnemyTexToachTexData(void)
{
    return EnemyTexDataAddress(TOACH_TEX_FILE, 0);
}

// XBOX 0x000c85c0 PC 0x004c4fd0
void EnemyTexFlame1ParameterSet(EnemyTexParameter *ptex, int id)
{
    int u, v;

    EnemyTexParameterConstruct(ptex, EN_TEX_ID_FLAME1);
    id %= 16;
    u = id / 8 * 32;
    v = id % 8 * 32;
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, u, v, u + 32, v + 32);
}

// XBOX 0x000c8620 PC 0x004c5030
void EnemyTexFlame2ParameterSet(EnemyTexParameter *ptex, int id)
{
    int u, v;

    EnemyTexParameterConstruct(ptex, EN_TEX_ID_FLAME2);
    id %= 16;
    u = id / 8 * 32;
    v = id % 8 * 32;
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, u, v, u + 32, v + 32);
}

/* id: 0 to 7 */
// XBOX 0x000c8680 PC 0x004c5090
void EnemyTexFireSparkParameterSet(EnemyTexParameter *ptex, int id)
{
    int v;

    if (id < 0) id = 0;
    else if (id > 7) id = 7;
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_FIRE);
    v = id * 32;
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, 224, v, 256, v + 32);
}

// XBOX 0x000c86d0 PC 0x004c50e0
void EnemyTexToachParameterSet(EnemyTexParameter *ptex, int id)
{
    int u, v;

    EnemyTexParameterConstruct(ptex, EN_TEX_ID_TOACH);
    id %= 32;
    u = id / 4 * 32;
    v = id % 4 * 64;
    EnemyTexParameterSetSTAndRegionClampByUV(ptex, u, v, u + 32, v + 64);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
