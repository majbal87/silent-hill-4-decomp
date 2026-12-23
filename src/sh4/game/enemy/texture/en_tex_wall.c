/* sh4/game/enemy/texture/en_tex_wall.c: the wall from which an enemy of the kind "kabe" (wall) comes: another in each place */
#include "en_texture.h"
#include "gamemain.h"           /* GAME_STAGE_... */

// PC 0x004c5360
static void get_id(int *file_id, int *tex_id)
{
    int stage, scene;

    *file_id = 0xf000f0ec;
    *tex_id = 0;
    stage = EnemyNowStage();
    scene = EnemyNowScene();
    switch (stage) {
    case GAME_STAGE_SUBWAY:
        if (scene == 13) *file_id = 0xf000f06f;
        break;
    case GAME_STAGE_WATER:
        if (scene == 40) *file_id = 0xf000f1a0;
        else *file_id = 0xf000f19f;
        break;
    case GAME_STAGE_PAST_HOME:
        switch (scene) {
        case 6:
        case 10:
            *file_id = 0xf001f0ea;
            *tex_id = 1;
            break;
        case 23:
            *file_id = 0xf000f0ee;
            break;
        default:
            *file_id = 0xf000f0ed;
            break;
        }
        break;
    }
}

// PC 0x004c53d0
void *EnemyTexWallTexData(void)
{
    int file_id, tex_id;

    get_id(&file_id, &tex_id);
    return EnemyTexDataAddress(file_id, tex_id);
}

// PC 0x004c5400
void *EnemyTexWallClutData(void)
{
    int file_id, tex_id;

    get_id(&file_id, &tex_id);
    return EnemyTexClutDataAddress(file_id, tex_id);
}

// PC 0x004c5430
void EnemyTexWallParameterSet(EnemyTexParameter *ptex)
{
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_WALL);
}
