/* sh4/game/enemy/texture/en_tex_wall.c: the wall from which an enemy of the kind "kabe" (wall) comes: another in each place */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of en_tex_mucus.c and of en_texture.c: the files there that have them fill the sets the
                                           program has */
#include "en_texture.h"
#include "gamemain.h"           /* GAME_STAGE_... */

/* the files with the picture; the names tell the stage or the scene, and the first is for all others */
#define WALL_TEX_FILE       FILE_ENEMY_KABE
#define WALL_TEX_FILE_SB13  FILE_ENEMY_MODEL_KBO_LR
#define WALL_TEX_FILE_MZ    FILE_ENEMY_MODEL_KBO_MZ
#define WALL_TEX_FILE_MZ40  FILE_ENEMY_MODEL_KBO_MZ2
#define WALL_TEX_FILE_CM    FILE_ENEMY_MODEL_KBO_CM
#define WALL_TEX_FILE_CM23  FILE_ENEMY_MODEL_KBO_CM2
#define WALL_TEX_FILE_ABOVE ARC(FILE_ENEMY_KABE_DEK, 1)     /* scenes 6 and 10 of the past home, whose WALLMEN are of KABE_TYPE_ABOVE */

// XBOX 0x000c8930 PC 0x004c5360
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

// XBOX 0x000c89a0 PC 0x004c53d0
void *EnemyTexWallTexData(void)
{
    int file_id, tex_id;

    get_id(&file_id, &tex_id);
    return EnemyTexDataAddress(file_id, tex_id);
}

// XBOX 0x000c89d0 PC 0x004c5400
void *EnemyTexWallClutData(void)
{
    int file_id, tex_id;

    get_id(&file_id, &tex_id);
    return EnemyTexClutDataAddress(file_id, tex_id);
}

// XBOX 0x000c8a00 PC 0x004c5430
void EnemyTexWallParameterSet(EnemyTexParameter *ptex)
{
    EnemyTexParameterConstruct(ptex, EN_TEX_ID_WALL);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
