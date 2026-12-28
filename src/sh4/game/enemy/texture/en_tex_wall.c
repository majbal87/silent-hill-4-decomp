/* sh4/game/enemy/texture/en_tex_wall.c: the wall from which an enemy of the kind "kabe" (wall) comes: another in each place */
#include "en_texture.h"
#include "gamemain.h"           /* GAME_STAGE_... */

/* the files with the picture; the names tell the stage or the scene, and the first is for all others */
#define WALL_TEX_FILE       0xf000f0ec          /* enemy_kabe.bin */
#define WALL_TEX_FILE_SB13  0xf000f06f          /* enemy_model_kbo_lr.bin */
#define WALL_TEX_FILE_MZ    0xf000f19f          /* enemy_model_kbo_mz.bin */
#define WALL_TEX_FILE_MZ40  0xf000f1a0          /* enemy_model_kbo_mz2.bin */
#define WALL_TEX_FILE_CM    0xf000f0ed          /* enemy_model_kbo_cm.bin */
#define WALL_TEX_FILE_CM23  0xf000f0ee          /* enemy_model_kbo_cm2.bin */
#define WALL_TEX_FILE_ABOVE 0xf001f0ea          /* part 1 of enemy_kabe_dek.bin: scenes 6 and 10 of the past home, whose WALLMEN are of KABE_TYPE_ABOVE */

// PC 0x004c5360
static void get_id(int *file_id, int *tex_id)
{
    int stage, scene;

    *file_id = WALL_TEX_FILE;
    *tex_id = 0;
    stage = EnemyNowStage();
    scene = EnemyNowScene();
    switch (stage) {
    case GAME_STAGE_SUBWAY:
        if (scene == SCENE_SB13_ESCALATOR) *file_id = WALL_TEX_FILE_SB13;
        break;
    case GAME_STAGE_WATER:
        if (scene == SCENE_MZ40_FAT) *file_id = WALL_TEX_FILE_MZ40;
        else *file_id = WALL_TEX_FILE_MZ;
        break;
    case GAME_STAGE_PAST_HOME:
        switch (scene) {
        case 6:
        case 10:
            *file_id = WALL_TEX_FILE_ABOVE;
            *tex_id = 1;
            break;
        case 23:
            *file_id = WALL_TEX_FILE_CM23;
            break;
        default:
            *file_id = WALL_TEX_FILE_CM;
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
