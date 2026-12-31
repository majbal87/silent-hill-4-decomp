/* sh4/game/enemy/en_modeldata.c: which files an enemy's model, its texture, its shadow and its animations are in; the same for the weapons
   that enemies hold. A kind of enemy comes in several types, some with a model of their own. What `type` means: for model, texture and shadow mostly
   EnemyObjType's number, a ..._TYPE_..., but a ..._MODEL_... where the model does not go by that; for the animations EnemyObjParameterType's number,
   for some kinds a ..._PARAM_... These names are in the headers of the kinds.
   A file is given as the number of a part of an archive, ARC(archive, part): see sys_storage_files.h. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of en_math.c and of en_packet.c: the files there that have them fill the sets the
                                           program has */
#include "enemy.h"
#include "player.h"
#include "sys_storage.h"                    /* sfFileArcGetAddress */
#include "gamemain.h"                       /* GAME_STAGE_..., SCENE_... */
/* the types and models of each kind */
#include "en_buzz.h"
#include "en_flames.h"
#include "en_hil.h"
#include "en_hyena.h"
#include "en_jinmen.h"
#include "en_kabe.h"
#include "en_killer.h"
#include "en_multi.h"
#include "en_pickgirl.h"
#include "en_twins.h"
#include "en_wheel.h"

#define ARC_WEAPONS FILE_WP_MODEL           /* the archive with the weapons */

/* the MUSH's two models, which go by the scene: check_mush_type */
#define MUSH_MODEL_USUAL 0
#define MUSH_MODEL_OTHER 1

/* the animations, by the numbers that the enemy's own code hands to EnemyAnimeSet */
static const int mush_anm[2] = { ARC(FILE_ENEMY_MUSH, 3), ARC(FILE_ENEMY_MUSH, 4) };
static const int mush2_anm[2] = { ARC(FILE_ENEMY_MUSH2, 3), ARC(FILE_ENEMY_MUSH2, 4) };
static const int buzz_anm[20] = {
    ARC(FILE_ENEMY_BUZZ, 6), ARC(FILE_ENEMY_BUZZ, 7), ARC(FILE_ENEMY_BUZZ, 8), ARC(FILE_ENEMY_BUZZ, 9), ARC(FILE_ENEMY_BUZZ, 10),
    ARC(FILE_ENEMY_BUZZ, 11), ARC(FILE_ENEMY_BUZZ, 12), ARC(FILE_ENEMY_BUZZ, 13), ARC(FILE_ENEMY_BUZZ, 14), ARC(FILE_ENEMY_BUZZ, 15),
    ARC(FILE_ENEMY_BUZZ, 16), ARC(FILE_ENEMY_BUZZ, 17), ARC(FILE_ENEMY_BUZZ, 18), ARC(FILE_ENEMY_BUZZ, 19), ARC(FILE_ENEMY_BUZZ, 20),
    ARC(FILE_ENEMY_BUZZ, 21), ARC(FILE_ENEMY_BUZZ, 22), ARC(FILE_ENEMY_BUZZ, 23), ARC(FILE_ENEMY_BUZZ, 24), ARC(FILE_ENEMY_BUZZ, 25)
};
static const int mmz_anm_sb05[5] = {
    ARC(FILE_ENEMY_MM_SB05, 0), ARC(FILE_ENEMY_MM_SB05, 1), ARC(FILE_ENEMY_MM_SB05, 2), ARC(FILE_ENEMY_MM_SB05, 3), ARC(FILE_ENEMY_MM_SB05, 4)
};
static const int mmz_anm_sb14[5] = {
    ARC(FILE_ENEMY_MM_SB14, 0), ARC(FILE_ENEMY_MM_SB14, 1), ARC(FILE_ENEMY_MM_SB14, 2), ARC(FILE_ENEMY_MM_SB14, 3), ARC(FILE_ENEMY_MM_SB14, 4)
};
static const int mmz_anm_fr03_1[5] = {
    ARC(FILE_ENEMY_MM_FR03, 0), ARC(FILE_ENEMY_MM_FR03, 1), ARC(FILE_ENEMY_MM_FR03, 2), ARC(FILE_ENEMY_MM_FR03, 3), ARC(FILE_ENEMY_MM_FR03, 4)
};
static const int mmz_anm_fr03_2[5] = {
    ARC(FILE_ENEMY_MM_FR03, 5), ARC(FILE_ENEMY_MM_FR03, 6), ARC(FILE_ENEMY_MM_FR03, 7), ARC(FILE_ENEMY_MM_FR03, 8), ARC(FILE_ENEMY_MM_FR03, 9)
};
static const int mmz_anm_mz32_1[2] = { ARC(FILE_ENEMY_MM_MZ32, 0), ARC(FILE_ENEMY_MM_MZ32, 1) };
static const int mmz_anm_mz32_2[2] = { ARC(FILE_ENEMY_MM_MZ32, 2), ARC(FILE_ENEMY_MM_MZ32, 3) };
static const int mmz_anm_mz32_3[3] = { ARC(FILE_ENEMY_MM_MZ32, 4), ARC(FILE_ENEMY_MM_MZ32, 5), ARC(FILE_ENEMY_MM_MZ32, 6) };
static const int mmz_anm_bd11[5] = {
    ARC(FILE_ENEMY_MM_BD11, 0), ARC(FILE_ENEMY_MM_BD11, 1), ARC(FILE_ENEMY_MM_BD11, 2), ARC(FILE_ENEMY_MM_BD11, 3), ARC(FILE_ENEMY_MM_BD11, 4)
};
static const int wallman_anm[28] = {
    ARC(FILE_ENEMY_KABE, 3), ARC(FILE_ENEMY_KABE, 7), ARC(FILE_ENEMY_KABE, 8), ARC(FILE_ENEMY_KABE, 9), ARC(FILE_ENEMY_KABE, 10),
    ARC(FILE_ENEMY_KABE, 11), ARC(FILE_ENEMY_KABE, 12), ARC(FILE_ENEMY_KABE, 13), ARC(FILE_ENEMY_KABE, 14), ARC(FILE_ENEMY_KABE, 15),
    ARC(FILE_ENEMY_KABE, 16), ARC(FILE_ENEMY_KABE, 17), ARC(FILE_ENEMY_KABE, 18), ARC(FILE_ENEMY_KABE, 19), ARC(FILE_ENEMY_KABE, 20),
    ARC(FILE_ENEMY_KABE, 21), ARC(FILE_ENEMY_KABE, 22), ARC(FILE_ENEMY_KABE, 23), ARC(FILE_ENEMY_KABE, 24), ARC(FILE_ENEMY_KABE, 25),
    ARC(FILE_ENEMY_KABE, 26), ARC(FILE_ENEMY_KABE, 27), ARC(FILE_ENEMY_KABE, 28), ARC(FILE_ENEMY_KABE, 4), ARC(FILE_ENEMY_KABE, 5),
    ARC(FILE_ENEMY_KABE, 30), ARC(FILE_ENEMY_KABE, 29), ARC(FILE_ENEMY_KABE, 30)
};
static const int wallman_dek_anm[27] = {
    ARC(FILE_ENEMY_KABE_DEK, 3), ARC(FILE_ENEMY_KABE_DEK, 7), ARC(FILE_ENEMY_KABE_DEK, 8), ARC(FILE_ENEMY_KABE_DEK, 9), ARC(FILE_ENEMY_KABE_DEK, 10),
    ARC(FILE_ENEMY_KABE_DEK, 11), ARC(FILE_ENEMY_KABE_DEK, 12), ARC(FILE_ENEMY_KABE_DEK, 13), ARC(FILE_ENEMY_KABE_DEK, 14),
    ARC(FILE_ENEMY_KABE_DEK, 15), ARC(FILE_ENEMY_KABE_DEK, 16), ARC(FILE_ENEMY_KABE_DEK, 17), ARC(FILE_ENEMY_KABE_DEK, 18),
    ARC(FILE_ENEMY_KABE_DEK, 19), ARC(FILE_ENEMY_KABE_DEK, 20), ARC(FILE_ENEMY_KABE_DEK, 21), ARC(FILE_ENEMY_KABE_DEK, 22),
    ARC(FILE_ENEMY_KABE_DEK, 23), ARC(FILE_ENEMY_KABE_DEK, 24), ARC(FILE_ENEMY_KABE_DEK, 25), ARC(FILE_ENEMY_KABE_DEK, 26),
    ARC(FILE_ENEMY_KABE_DEK, 27), ARC(FILE_ENEMY_KABE_DEK, 28), ARC(FILE_ENEMY_KABE_DEK, 4), ARC(FILE_ENEMY_KABE_DEK, 5), ARC(FILE_ENEMY_KABE_DEK, 6),
    ARC(FILE_ENEMY_KABE_DEK, 29)
};
static const int kabeboss_anm[23] = {
    ARC(FILE_ENEMY_KABE_BOSS, 3), ARC(FILE_ENEMY_KABE_BOSS, 7), ARC(FILE_ENEMY_KABE_BOSS, 8), ARC(FILE_ENEMY_KABE_BOSS, 9),
    ARC(FILE_ENEMY_KABE_BOSS, 10), ARC(FILE_ENEMY_KABE_BOSS, 11), ARC(FILE_ENEMY_KABE_BOSS, 12), ARC(FILE_ENEMY_KABE_BOSS, 13),
    ARC(FILE_ENEMY_KABE_BOSS, 14), ARC(FILE_ENEMY_KABE_BOSS, 15), ARC(FILE_ENEMY_KABE_BOSS, 16), ARC(FILE_ENEMY_KABE_BOSS, 17),
    ARC(FILE_ENEMY_KABE_BOSS, 18), ARC(FILE_ENEMY_KABE_BOSS, 19), ARC(FILE_ENEMY_KABE_BOSS, 20), ARC(FILE_ENEMY_KABE_BOSS, 21),
    ARC(FILE_ENEMY_KABE_BOSS, 22), ARC(FILE_ENEMY_KABE_BOSS, 23), ARC(FILE_ENEMY_KABE_BOSS, 24), ARC(FILE_ENEMY_KABE_BOSS, 25),
    ARC(FILE_ENEMY_KABE_BOSS, 26), ARC(FILE_ENEMY_KABE_BOSS, 27), ARC(FILE_ENEMY_KABE_BOSS, 28)
};
static const int wheel_anm[3] = { ARC(FILE_ENEMY_WHEEL, 6), ARC(FILE_ENEMY_WHEEL, 7), ARC(FILE_ENEMY_WHEEL, 8) };
static const int jinmen_anm[80] = {
    ARC(FILE_ENEMY_JINMEN, 6), ARC(FILE_ENEMY_JINMEN, 7), ARC(FILE_ENEMY_JINMEN, 8), ARC(FILE_ENEMY_JINMEN, 9), ARC(FILE_ENEMY_JINMEN, 10),
    ARC(FILE_ENEMY_JINMEN, 11), ARC(FILE_ENEMY_JINMEN, 12), ARC(FILE_ENEMY_JINMEN, 13), ARC(FILE_ENEMY_JINMEN, 14), ARC(FILE_ENEMY_JINMEN, 15),
    ARC(FILE_ENEMY_JINMEN, 17), ARC(FILE_ENEMY_JINMEN, 16), ARC(FILE_ENEMY_JINMEN, 18), ARC(FILE_ENEMY_JINMEN, 19), ARC(FILE_ENEMY_JINMEN, 21),
    ARC(FILE_ENEMY_JINMEN, 20), ARC(FILE_ENEMY_JINMEN, 22), ARC(FILE_ENEMY_JINMEN, 23), ARC(FILE_ENEMY_JINMEN, 25), ARC(FILE_ENEMY_JINMEN, 24),
    ARC(FILE_ENEMY_JINMEN, 26), ARC(FILE_ENEMY_JINMEN, 27), ARC(FILE_ENEMY_JINMEN, 29), ARC(FILE_ENEMY_JINMEN, 28), ARC(FILE_ENEMY_JINMEN, 33),
    ARC(FILE_ENEMY_JINMEN, 34), ARC(FILE_ENEMY_JINMEN, 35), ARC(FILE_ENEMY_JINMEN, 36), ARC(FILE_ENEMY_JINMEN, 37), ARC(FILE_ENEMY_JINMEN, 38),
    ARC(FILE_ENEMY_JINMEN, 39), ARC(FILE_ENEMY_JINMEN, 40), ARC(FILE_ENEMY_JINMEN, 41), ARC(FILE_ENEMY_JINMEN, 42), ARC(FILE_ENEMY_JINMEN, 43),
    ARC(FILE_ENEMY_JINMEN, 44), ARC(FILE_ENEMY_JINMEN, 45), ARC(FILE_ENEMY_JINMEN, 46), ARC(FILE_ENEMY_JINMEN, 47), ARC(FILE_ENEMY_JINMEN, 48),
    ARC(FILE_ENEMY_JINMEN, 48), ARC(FILE_ENEMY_JINMEN, 40), ARC(FILE_ENEMY_JINMEN, 49), ARC(FILE_ENEMY_JINMEN, 50), ARC(FILE_ENEMY_JINMEN, 51),
    ARC(FILE_ENEMY_JINMEN, 52), ARC(FILE_ENEMY_JINMEN, 53), ARC(FILE_ENEMY_JINMEN, 54), ARC(FILE_ENEMY_JINMEN, 55), ARC(FILE_ENEMY_JINMEN, 56),
    ARC(FILE_ENEMY_JINMEN, 57), ARC(FILE_ENEMY_JINMEN, 58), ARC(FILE_ENEMY_JINMEN, 59), ARC(FILE_ENEMY_JINMEN, 60), ARC(FILE_ENEMY_JINMEN, 61),
    ARC(FILE_ENEMY_JINMEN, 62), ARC(FILE_ENEMY_JINMEN, 63), ARC(FILE_ENEMY_JINMEN, 64), ARC(FILE_ENEMY_JINMEN, 64), ARC(FILE_ENEMY_JINMEN, 56),
    ARC(FILE_ENEMY_JINMEN, 65), ARC(FILE_ENEMY_JINMEN, 66), ARC(FILE_ENEMY_JINMEN, 67), ARC(FILE_ENEMY_JINMEN, 68), ARC(FILE_ENEMY_JINMEN, 69),
    ARC(FILE_ENEMY_JINMEN, 70), ARC(FILE_ENEMY_JINMEN, 30), ARC(FILE_ENEMY_JINMEN, 31), ARC(FILE_ENEMY_JINMEN, 32), ARC(FILE_ENEMY_JINMEN, 71),
    ARC(FILE_ENEMY_JINMEN, 72), ARC(FILE_ENEMY_JINMEN, 73), ARC(FILE_ENEMY_JINMEN, 74), ARC(FILE_ENEMY_JINMEN, 75), ARC(FILE_ENEMY_JINMEN, 75),
    ARC(FILE_ENEMY_JINMEN, 76), ARC(FILE_ENEMY_JINMEN, 77), ARC(FILE_ENEMY_JINMEN_EVENT, 3), ARC(FILE_ENEMY_JINMEN_EVENT, 4),
    ARC(FILE_ENEMY_JINMEN_EVENT, 5)
};
static const int twins_anm[21] = {
    ARC(FILE_ENEMY_TWINS, 6), ARC(FILE_ENEMY_TWINS, 7), ARC(FILE_ENEMY_TWINS, 8), ARC(FILE_ENEMY_TWINS, 9), ARC(FILE_ENEMY_TWINS, 10),
    ARC(FILE_ENEMY_TWINS, 11), ARC(FILE_ENEMY_TWINS, 12), ARC(FILE_ENEMY_TWINS, 13), ARC(FILE_ENEMY_TWINS, 14), ARC(FILE_ENEMY_TWINS, 15),
    ARC(FILE_ENEMY_TWINS, 16), ARC(FILE_ENEMY_TWINS, 17), ARC(FILE_ENEMY_TWINS, 18), ARC(FILE_ENEMY_TWINS, 19), ARC(FILE_ENEMY_TWINS, 20),
    ARC(FILE_ENEMY_TWINS, 21), ARC(FILE_ENEMY_TWINS, 22), ARC(FILE_ENEMY_TWINS, 23), ARC(FILE_ENEMY_TWINS, 24), ARC(FILE_ENEMY_TWINS, 25),
    ARC(FILE_ENEMY_TWINS, 26)
};
static const int hil_anm[4] = { ARC(FILE_ENEMY_HIL, 6), ARC(FILE_ENEMY_HIL, 7), ARC(FILE_ENEMY_HIL, 8), ARC(FILE_ENEMY_HIL, 9) };
static const int multi_anm[41] = {
    ARC(FILE_ENEMY_MULTI, 0), ARC(FILE_ENEMY_MULTI, 1), ARC(FILE_ENEMY_MULTI, 2), ARC(FILE_ENEMY_MULTI, 3), ARC(FILE_ENEMY_MULTI, 4),
    ARC(FILE_ENEMY_MULTI, 5), ARC(FILE_ENEMY_MULTI, 6), ARC(FILE_ENEMY_MULTI, 7), ARC(FILE_ENEMY_MULTI, 8), ARC(FILE_ENEMY_MULTI, 9),
    ARC(FILE_ENEMY_MULTI, 7), ARC(FILE_ENEMY_MULTI, 8), ARC(FILE_ENEMY_MULTI, 10), ARC(FILE_ENEMY_MULTI, 12), ARC(FILE_ENEMY_MULTI, 13),
    ARC(FILE_ENEMY_MULTI, 14), ARC(FILE_ENEMY_MULTI, 15), ARC(FILE_ENEMY_MULTI, 16), ARC(FILE_ENEMY_MULTI, 17), ARC(FILE_ENEMY_MULTI, 18),
    ARC(FILE_ENEMY_MULTI, 19), ARC(FILE_ENEMY_MULTI, 20), ARC(FILE_ENEMY_MULTI, 11), ARC(FILE_ENEMY_MULTI, 21), ARC(FILE_ENEMY_MULTI, 22),
    ARC(FILE_ENEMY_MULTI, 23), ARC(FILE_ENEMY_MULTI, 24), ARC(FILE_ENEMY_MULTI, 25), ARC(FILE_ENEMY_MULTI, 26), ARC(FILE_ENEMY_MULTI, 27),
    ARC(FILE_ENEMY_MULTI, 28), ARC(FILE_ENEMY_MULTI, 29), ARC(FILE_ENEMY_MULTI, 30), ARC(FILE_ENEMY_MULTI, 31), ARC(FILE_ENEMY_MULTI, 32),
    ARC(FILE_ENEMY_MULTI, 33), ARC(FILE_ENEMY_MULTI, 34), ARC(FILE_ENEMY_MULTI, 35), ARC(FILE_ENEMY_MULTI, 36), ARC(FILE_ENEMY_MULTI_EVENT_BD07, 0),
    ARC(FILE_ENEMY_MULTI_EVENT_BD07, 1)
};
static const int pickgirl_anm[35] = {
    ARC(FILE_ENEMY_PICKGIRL, 0), ARC(FILE_ENEMY_PICKGIRL, 1), ARC(FILE_ENEMY_PICKGIRL, 2), ARC(FILE_ENEMY_PICKGIRL, 3), ARC(FILE_ENEMY_PICKGIRL, 4),
    ARC(FILE_ENEMY_PICKGIRL, 5), ARC(FILE_ENEMY_PICKGIRL, 6), ARC(FILE_ENEMY_PICKGIRL, 7), ARC(FILE_ENEMY_PICKGIRL, 8), ARC(FILE_ENEMY_PICKGIRL, 9),
    ARC(FILE_ENEMY_PICKGIRL, 10), ARC(FILE_ENEMY_PICKGIRL, 11), ARC(FILE_ENEMY_PICKGIRL, 12), ARC(FILE_ENEMY_PICKGIRL, 13),
    ARC(FILE_ENEMY_PICKGIRL, 14), ARC(FILE_ENEMY_PICKGIRL, 15), ARC(FILE_ENEMY_PICKGIRL, 16), ARC(FILE_ENEMY_PICKGIRL, 17),
    ARC(FILE_ENEMY_PICKGIRL, 18), ARC(FILE_ENEMY_PICKGIRL, 19), ARC(FILE_ENEMY_PICKGIRL, 20), ARC(FILE_ENEMY_PICKGIRL, 21),
    ARC(FILE_ENEMY_PICKGIRL, 22), ARC(FILE_ENEMY_PICKGIRL, 23), ARC(FILE_ENEMY_PICKGIRL, 24), ARC(FILE_ENEMY_PICKGIRL, 25),
    ARC(FILE_ENEMY_PICKGIRL, 26), ARC(FILE_ENEMY_PICKGIRL, 27), ARC(FILE_ENEMY_PICKGIRL, 28), ARC(FILE_ENEMY_PICKGIRL, 29),
    ARC(FILE_ENEMY_PICKGIRL, 30), ARC(FILE_ENEMY_PICKGIRL, 31), ARC(FILE_ENEMY_PICKGIRL, 32), ARC(FILE_ENEMY_PICKGIRL, 33),
    ARC(FILE_ENEMY_PICKGIRL, 34)
};
static const int flames_anm[38] = {
    ARC(FILE_ENEMY_FLAMES, 1), ARC(FILE_ENEMY_FLAMES, 2), ARC(FILE_ENEMY_FLAMES, 3), ARC(FILE_ENEMY_FLAMES, 4), ARC(FILE_ENEMY_FLAMES, 5),
    ARC(FILE_ENEMY_FLAMES, 6), ARC(FILE_ENEMY_FLAMES, 7), ARC(FILE_ENEMY_FLAMES, 8), ARC(FILE_ENEMY_FLAMES, 9), ARC(FILE_ENEMY_FLAMES, 10),
    ARC(FILE_ENEMY_FLAMES, 8), ARC(FILE_ENEMY_FLAMES, 9), ARC(FILE_ENEMY_FLAMES, 11), ARC(FILE_ENEMY_FLAMES, 13), ARC(FILE_ENEMY_FLAMES, 14),
    ARC(FILE_ENEMY_FLAMES, 15), ARC(FILE_ENEMY_FLAMES, 16), ARC(FILE_ENEMY_FLAMES, 17), ARC(FILE_ENEMY_FLAMES, 18), ARC(FILE_ENEMY_FLAMES, 19),
    ARC(FILE_ENEMY_FLAMES, 20), ARC(FILE_ENEMY_FLAMES, 21), ARC(FILE_ENEMY_FLAMES, 12), ARC(FILE_ENEMY_FLAMES, 22), ARC(FILE_ENEMY_FLAMES, 23),
    ARC(FILE_ENEMY_FLAMES, 24), ARC(FILE_ENEMY_FLAMES, 25), ARC(FILE_ENEMY_FLAMES, 26), ARC(FILE_ENEMY_FLAMES, 27), ARC(FILE_ENEMY_FLAMES, 28),
    ARC(FILE_ENEMY_FLAMES, 29), ARC(FILE_ENEMY_FLAMES, 30), ARC(FILE_ENEMY_FLAMES, 31), ARC(FILE_ENEMY_FLAMES, 32), ARC(FILE_ENEMY_FLAMES, 33),
    ARC(FILE_ENEMY_FLAMES, 34), ARC(FILE_ENEMY_FLAMES, 35), ARC(FILE_ENEMY_FLAMES, 36)
};
static const int fat_anm[29] = {
    ARC(FILE_ENEMY_FAT, 3), ARC(FILE_ENEMY_FAT, 4), ARC(FILE_ENEMY_FAT, 5), ARC(FILE_ENEMY_FAT, 6), ARC(FILE_ENEMY_FAT, 7), ARC(FILE_ENEMY_FAT, 8),
    ARC(FILE_ENEMY_FAT, 9), ARC(FILE_ENEMY_FAT, 10), ARC(FILE_ENEMY_FAT, 11), ARC(FILE_ENEMY_FAT, 12), ARC(FILE_ENEMY_FAT, 13),
    ARC(FILE_ENEMY_FAT, 14), ARC(FILE_ENEMY_FAT, 15), ARC(FILE_ENEMY_FAT, 16), ARC(FILE_ENEMY_FAT, 17), ARC(FILE_ENEMY_FAT, 18),
    ARC(FILE_ENEMY_FAT, 19), ARC(FILE_ENEMY_FAT, 22), ARC(FILE_ENEMY_FAT, 23), ARC(FILE_ENEMY_FAT, 24), ARC(FILE_ENEMY_FAT, 25),
    ARC(FILE_ENEMY_FAT, 26), ARC(FILE_ENEMY_FAT, 27), ARC(FILE_ENEMY_FAT, 28), ARC(FILE_ENEMY_FAT, 29), ARC(FILE_ENEMY_FAT, 30),
    ARC(FILE_ENEMY_FAT, 31), ARC(FILE_ENEMY_FAT, 21), ARC(FILE_ENEMY_FAT, 20)
};
static const int scratch_anm[44] = {
    ARC(FILE_ENEMY_SCRATCH, 0), ARC(FILE_ENEMY_SCRATCH, 1), ARC(FILE_ENEMY_SCRATCH, 2), ARC(FILE_ENEMY_SCRATCH, 3), ARC(FILE_ENEMY_SCRATCH, 4),
    ARC(FILE_ENEMY_SCRATCH, 5), ARC(FILE_ENEMY_SCRATCH, 6), ARC(FILE_ENEMY_SCRATCH, 7), ARC(FILE_ENEMY_SCRATCH, 8), ARC(FILE_ENEMY_SCRATCH, 9),
    ARC(FILE_ENEMY_SCRATCH, 10), ARC(FILE_ENEMY_SCRATCH, 11), ARC(FILE_ENEMY_SCRATCH, 12), ARC(FILE_ENEMY_SCRATCH, 13), ARC(FILE_ENEMY_SCRATCH, 14),
    ARC(FILE_ENEMY_SCRATCH, 15), ARC(FILE_ENEMY_SCRATCH, 17), ARC(FILE_ENEMY_SCRATCH, 18), ARC(FILE_ENEMY_SCRATCH, 19), ARC(FILE_ENEMY_SCRATCH, 20),
    ARC(FILE_ENEMY_SCRATCH, 21), ARC(FILE_ENEMY_SCRATCH, 22), ARC(FILE_ENEMY_SCRATCH, 23), ARC(FILE_ENEMY_SCRATCH, 24), ARC(FILE_ENEMY_SCRATCH, 25),
    ARC(FILE_ENEMY_SCRATCH, 16), ARC(FILE_ENEMY_SCRATCH, 26), ARC(FILE_ENEMY_SCRATCH, 27), ARC(FILE_ENEMY_SCRATCH, 28), ARC(FILE_ENEMY_SCRATCH, 29),
    ARC(FILE_ENEMY_SCRATCH, 30), ARC(FILE_ENEMY_SCRATCH, 31), ARC(FILE_ENEMY_SCRATCH, 32), ARC(FILE_ENEMY_SCRATCH, 33), ARC(FILE_ENEMY_SCRATCH, 34),
    ARC(FILE_ENEMY_SCRATCH, 35), ARC(FILE_ENEMY_SCRATCH, 36), ARC(FILE_ENEMY_SCRATCH, 37), ARC(FILE_ENEMY_SCRATCH, 38), ARC(FILE_ENEMY_SCRATCH, 39),
    ARC(FILE_ENEMY_SCRATCH, 40), ARC(FILE_ENEMY_SCRATCH, 41), ARC(FILE_ENEMY_SCRATCH_EVENT_BD03, 0), ARC(FILE_ENEMY_SCRATCH_EVENT_BD03, 1)
};
static const int hyena_anm[39] = {
    ARC(FILE_ENEMY_HYENA, 6), ARC(FILE_ENEMY_HYENA, 7), ARC(FILE_ENEMY_HYENA, 8), ARC(FILE_ENEMY_HYENA, 9), ARC(FILE_ENEMY_HYENA, 10),
    ARC(FILE_ENEMY_HYENA, 11), ARC(FILE_ENEMY_HYENA, 12), ARC(FILE_ENEMY_HYENA, 13), ARC(FILE_ENEMY_HYENA, 14), ARC(FILE_ENEMY_HYENA, 15),
    ARC(FILE_ENEMY_HYENA, 16), ARC(FILE_ENEMY_HYENA, 17), ARC(FILE_ENEMY_HYENA, 18), ARC(FILE_ENEMY_HYENA, 19), ARC(FILE_ENEMY_HYENA, 20),
    ARC(FILE_ENEMY_HYENA, 21), ARC(FILE_ENEMY_HYENA, 22), ARC(FILE_ENEMY_HYENA, 23), ARC(FILE_ENEMY_HYENA, 24), ARC(FILE_ENEMY_HYENA, 25),
    ARC(FILE_ENEMY_HYENA, 26), ARC(FILE_ENEMY_HYENA, 27), ARC(FILE_ENEMY_HYENA, 28), ARC(FILE_ENEMY_HYENA, 29), ARC(FILE_ENEMY_HYENA, 30),
    ARC(FILE_ENEMY_HYENA, 31), ARC(FILE_ENEMY_HYENA, 32), ARC(FILE_ENEMY_HYENA, 33), ARC(FILE_ENEMY_HYENA, 34), ARC(FILE_ENEMY_HYENA, 35),
    ARC(FILE_ENEMY_HYENA, 36), ARC(FILE_ENEMY_HYENA, 44), ARC(FILE_ENEMY_HYENA, 37), ARC(FILE_ENEMY_HYENA, 38), ARC(FILE_ENEMY_HYENA, 39),
    ARC(FILE_ENEMY_HYENA, 40), ARC(FILE_ENEMY_HYENA, 41), ARC(FILE_ENEMY_HYENA, 42), ARC(FILE_ENEMY_HYENA, 43)
};
static const int killer_anm[50] = {
    ARC(FILE_ENEMY_KILLER, 9), ARC(FILE_ENEMY_KILLER, 10), ARC(FILE_ENEMY_KILLER, 11), ARC(FILE_ENEMY_KILLER, 12), ARC(FILE_ENEMY_KILLER, 13),
    ARC(FILE_ENEMY_KILLER, 14), ARC(FILE_ENEMY_KILLER, 15), ARC(FILE_ENEMY_KILLER, 17), ARC(FILE_ENEMY_KILLER, 16), ARC(FILE_ENEMY_KILLER, 18),
    ARC(FILE_ENEMY_KILLER, 19), ARC(FILE_ENEMY_KILLER, 21), ARC(FILE_ENEMY_KILLER, 20), ARC(FILE_ENEMY_KILLER, 22), ARC(FILE_ENEMY_KILLER, 23),
    ARC(FILE_ENEMY_KILLER, 25), ARC(FILE_ENEMY_KILLER, 24), ARC(FILE_ENEMY_KILLER, 26), ARC(FILE_ENEMY_KILLER, 27), ARC(FILE_ENEMY_KILLER, 29),
    ARC(FILE_ENEMY_KILLER, 28), ARC(FILE_ENEMY_KILLER, 30), ARC(FILE_ENEMY_KILLER, 31), ARC(FILE_ENEMY_KILLER, 32), ARC(FILE_ENEMY_KILLER, 33),
    ARC(FILE_ENEMY_KILLER, 34), ARC(FILE_ENEMY_KILLER, 35), ARC(FILE_ENEMY_KILLER, 36), ARC(FILE_ENEMY_KILLER, 37), ARC(FILE_ENEMY_KILLER, 38),
    ARC(FILE_ENEMY_KILLER, 39), ARC(FILE_ENEMY_KILLER, 40), ARC(FILE_ENEMY_KILLER, 41), ARC(FILE_ENEMY_KILLER, 42), ARC(FILE_ENEMY_KILLER, 43),
    ARC(FILE_ENEMY_KILLER, 44), ARC(FILE_ENEMY_KILLER, 45), ARC(FILE_ENEMY_KILLER, 46), ARC(FILE_ENEMY_KILLER, 47), ARC(FILE_ENEMY_KILLER, 48),
    ARC(FILE_ENEMY_KILLER, 49), ARC(FILE_ENEMY_KILLER, 50), ARC(FILE_ENEMY_KILLER, 51), ARC(FILE_ENEMY_KILLER, 52), ARC(FILE_ENEMY_KILLER, 53),
    ARC(FILE_ENEMY_KILLER, 54), ARC(FILE_ENEMY_KILLER, 55), ARC(FILE_ENEMY_KILLER, 56), ARC(FILE_ENEMY_KILLER, 57), 0
};
static const int killl_anm[50] = {
    ARC(FILE_ENEMY_KILLER_LAST, 11), ARC(FILE_ENEMY_KILLER_LAST, 12), ARC(FILE_ENEMY_KILLER_LAST, 13), ARC(FILE_ENEMY_KILLER_LAST, 14),
    ARC(FILE_ENEMY_KILLER_LAST, 15), ARC(FILE_ENEMY_KILLER_LAST, 16), ARC(FILE_ENEMY_KILLER_LAST, 17), ARC(FILE_ENEMY_KILLER_LAST, 19),
    ARC(FILE_ENEMY_KILLER_LAST, 18), ARC(FILE_ENEMY_KILLER_LAST, 20), ARC(FILE_ENEMY_KILLER_LAST, 21), ARC(FILE_ENEMY_KILLER_LAST, 23),
    ARC(FILE_ENEMY_KILLER_LAST, 22), ARC(FILE_ENEMY_KILLER_LAST, 24), ARC(FILE_ENEMY_KILLER_LAST, 25), ARC(FILE_ENEMY_KILLER_LAST, 27),
    ARC(FILE_ENEMY_KILLER_LAST, 26), ARC(FILE_ENEMY_KILLER_LAST, 28), ARC(FILE_ENEMY_KILLER_LAST, 29), ARC(FILE_ENEMY_KILLER_LAST, 31),
    ARC(FILE_ENEMY_KILLER_LAST, 30), ARC(FILE_ENEMY_KILLER_LAST, 32), ARC(FILE_ENEMY_KILLER_LAST, 33), ARC(FILE_ENEMY_KILLER_LAST, 34), 0, 0,
    ARC(FILE_ENEMY_KILLER_LAST, 35), 0, 0, 0, 0, 0, 0, ARC(FILE_ENEMY_KILLER_LAST, 36), ARC(FILE_ENEMY_KILLER_LAST, 37),
    ARC(FILE_ENEMY_KILLER_LAST, 38), ARC(FILE_ENEMY_KILLER_LAST, 39), 0, 0, 0, 0, ARC(FILE_ENEMY_KILLER_LAST, 40), ARC(FILE_ENEMY_KILLER_LAST, 41), 0,
    0, 0, 0, 0, 0, ARC(FILE_ENEMY_KILLER_LAST, 42)
};
static const int klsp_anm[10] = {
    ARC(FILE_ENEMY_KILLER_LAST, 43), ARC(FILE_ENEMY_KILLER_LAST, 44), ARC(FILE_ENEMY_KILLER_LAST, 45), ARC(FILE_ENEMY_KILLER_LAST, 46),
    ARC(FILE_ENEMY_KILLER_LAST, 47), ARC(FILE_ENEMY_KILLER_LAST, 48), ARC(FILE_ENEMY_KILLER_LAST, 49), ARC(FILE_ENEMY_KILLER_LAST, 50),
    ARC(FILE_ENEMY_KILLER_LAST, 51), ARC(FILE_ENEMY_KILLER_LAST, 52)
};

/* The MUSH has another model in the water prison's scenes from 35 on and in the building world's scene 11. */
// XBOX 0x0006ab30 PC 0x00466c30
static int check_mush_type(void)
{
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();

    if (stage == GAME_STAGE_WATER) {
        if (scene >= SCENE_MZ35_CELLAR_MIDDLE) return MUSH_MODEL_OTHER;
    } else if (stage == GAME_STAGE_BUILDING) {
        if (scene == 11) return MUSH_MODEL_OTHER;
    }
    return MUSH_MODEL_USUAL;
}

/* These three return 0 if there is none. */
// XBOX 0x0006ab60 PC 0x00466c60
int EnemyModelDataID(EnemyKind kind, int type)
{
    int id = 0;

    switch (kind) {
    case ENEMY_KIND_CELL:                   /* drawn without a model */
        id = 0;
        break;
    case ENEMY_KIND_MUSH:
        switch (check_mush_type()) {
        default: id = ARC(FILE_ENEMY_MUSH, 1); break;
        case MUSH_MODEL_OTHER: id = ARC(FILE_ENEMY_MUSH2, 1); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(FILE_ENEMY_BUZZ, 0); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(FILE_ENEMY_BUZZ, 3); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(FILE_ENEMY_MM, 0); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 2); break;
        case KABE_TYPE_SLANT2: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 3); break;
        case KABE_TYPE_ABOVE: id = ARC(FILE_ENEMY_KABE_DEK, 0); break;
        case KABE_MODEL_BOSS: id = ARC(FILE_ENEMY_KABE_BOSS, 0); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(FILE_ENEMY_MODEL_KBO_MZ, 1) : ARC(FILE_ENEMY_MODEL_KBO_MZ2, 1); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(FILE_ENEMY_MODEL_KBO_CM, 1) : ARC(FILE_ENEMY_MODEL_KBO_CM2, 1); break;
            default: id = ARC(FILE_ENEMY_KABE, 1); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(FILE_ENEMY_WHEEL, 2); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(FILE_ENEMY_WHEEL, 3); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(FILE_ENEMY_JINMEN, 2); break;
        case EN_JIN_TYPE_THIEF: id = ARC(FILE_ENEMY_JINMEN, 3); break;
        case EN_JIN_MODEL_JUMP: id = ARC(FILE_ENEMY_JINMEN_EVENT, 1); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(FILE_ENEMY_TWINS, 2); break;
        case EN_TWN_TYPE_STRONG: id = ARC(FILE_ENEMY_TWINS, 3); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(FILE_ENEMY_HIL, 2);
        else id = ARC(FILE_ENEMY_HIL, 3);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(FILE_ENEMY_HYENA, 1); break;
        case HYENA_TYPE_HOLD: id = ARC(FILE_ENEMY_HYENA, 4); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(FILE_ENEMY_MODEL_MLT, 1); break;
        case MULTI_TYPE_BIG: id = ARC(FILE_ENEMY_MODEL_MLN, 1); break;
        case MULTI_TYPE_KEY: id = ARC(FILE_ENEMY_MODEL_MLU, 1); break;
        case MULTI_TYPE_SUBWAY: id = ARC(FILE_ENEMY_MODEL_MLB, 1); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(FILE_ENEMY_MODEL_CYO, 2); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(FILE_ENEMY_MODEL_BAB, 1); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = ARC(FILE_ENEMY_MODEL_CYO, 3); break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = ARC(FILE_ENEMY_MODEL_FLA, 1); break;
        case EN_FLA_TYPE_OJI: id = ARC(FILE_ENEMY_MODEL_OJI, 1); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(FILE_ENEMY_FAT, 0); break;
    case ENEMY_KIND_SCRATCH: id = ARC(FILE_ENEMY_MODEL_SCR, 1); break;
    case ENEMY_KIND_NURSE: id = ARC(FILE_ENEMY_MODEL_DET, 1); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(FILE_ENEMY_KILLER_LAST, 5); break;
        case KLB_MODEL: id = ARC(FILE_ENEMY_KILLER_LAST, 6); break;
        default: id = ARC(FILE_ENEMY_KILLER, 4); break;
        }
        break;
    case ENEMY_KIND_SAMPLE:
        id = 0;
        break;
    }
    return id;
}

// XBOX 0x0006ae10 PC 0x00466f10
int EnemyModelTextureID(EnemyKind kind, int type)
{
    int id = 0;

    switch (kind) {
    case ENEMY_KIND_CELL:                   /* drawn without a model */
        id = 0;
        break;
    case ENEMY_KIND_MUSH:
        switch (check_mush_type()) {
        default: id = ARC(FILE_ENEMY_MUSH, 0); break;
        case MUSH_MODEL_OTHER: id = ARC(FILE_ENEMY_MUSH2, 0); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(FILE_ENEMY_BUZZ, 1); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(FILE_ENEMY_BUZZ, 4); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(FILE_ENEMY_MM, 1); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 0); break;
        case KABE_TYPE_SLANT2: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 1); break;
        case KABE_TYPE_ABOVE: id = ARC(FILE_ENEMY_KABE_DEK, 1); break;
        case KABE_MODEL_BOSS: id = ARC(FILE_ENEMY_KABE_BOSS, 1); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(FILE_ENEMY_MODEL_KBO_MZ, 0) : ARC(FILE_ENEMY_MODEL_KBO_MZ2, 0); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(FILE_ENEMY_MODEL_KBO_CM, 0) : ARC(FILE_ENEMY_MODEL_KBO_CM2, 0); break;
            default: id = ARC(FILE_ENEMY_KABE, 0); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(FILE_ENEMY_WHEEL, 0); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(FILE_ENEMY_WHEEL, 1); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(FILE_ENEMY_JINMEN, 0); break;
        case EN_JIN_TYPE_THIEF: id = ARC(FILE_ENEMY_JINMEN, 1); break;
        case EN_JIN_MODEL_JUMP: id = ARC(FILE_ENEMY_JINMEN_EVENT, 0); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(FILE_ENEMY_TWINS, 0); break;
        case EN_TWN_TYPE_STRONG: id = ARC(FILE_ENEMY_TWINS, 1); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(FILE_ENEMY_HIL, 0);
        else id = ARC(FILE_ENEMY_HIL, 1);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(FILE_ENEMY_HYENA, 0); break;
        case HYENA_TYPE_HOLD: id = ARC(FILE_ENEMY_HYENA, 3); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(FILE_ENEMY_MODEL_MLT, 0); break;
        case MULTI_TYPE_BIG: id = ARC(FILE_ENEMY_MODEL_MLN, 0); break;
        case MULTI_TYPE_KEY: id = ARC(FILE_ENEMY_MODEL_MLU, 0); break;
        case MULTI_TYPE_SUBWAY: id = ARC(FILE_ENEMY_MODEL_MLB, 0); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(FILE_ENEMY_MODEL_CYO, 0); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(FILE_ENEMY_MODEL_BAB, 0); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = ARC(FILE_ENEMY_MODEL_CYO, 1); break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = ARC(FILE_ENEMY_MODEL_FLA, 0); break;
        case EN_FLA_TYPE_OJI: id = ARC(FILE_ENEMY_MODEL_OJI, 0); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(FILE_ENEMY_FAT, 1); break;
    case ENEMY_KIND_SCRATCH: id = ARC(FILE_ENEMY_MODEL_SCR, 0); break;
    case ENEMY_KIND_NURSE: id = ARC(FILE_ENEMY_MODEL_DET, 0); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(FILE_ENEMY_KILLER_LAST, 0); break;
        case KLB_MODEL: id = ARC(FILE_ENEMY_KILLER_LAST, 1); break;
        default: id = ARC(FILE_ENEMY_KILLER, 0); break;
        }
        break;
    case ENEMY_KIND_SAMPLE:
        id = 0;
        break;
    }
    return id;
}

// XBOX 0x0006b0c0 PC 0x004671c0
int EnemyModelShadowID(EnemyKind kind, int type)
{
    int id = 0;

    switch (kind) {
    case ENEMY_KIND_CELL:                   /* drawn without a model */
        id = 0;
        break;
    case ENEMY_KIND_MUSH:
        switch (check_mush_type()) {
        default: id = ARC(FILE_ENEMY_MUSH, 2); break;
        case MUSH_MODEL_OTHER: id = ARC(FILE_ENEMY_MUSH2, 2); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(FILE_ENEMY_BUZZ, 2); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(FILE_ENEMY_BUZZ, 5); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(FILE_ENEMY_MM, 2); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 4); break;
        case KABE_TYPE_SLANT2: id = ARC(FILE_ENEMY_MODEL_KBO_LR, 5); break;
        case KABE_TYPE_ABOVE: id = ARC(FILE_ENEMY_KABE_DEK, 2); break;
        case KABE_MODEL_BOSS: id = ARC(FILE_ENEMY_KABE_BOSS, 2); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(FILE_ENEMY_MODEL_KBO_MZ, 2) : ARC(FILE_ENEMY_MODEL_KBO_MZ2, 2); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(FILE_ENEMY_MODEL_KBO_CM, 2) : ARC(FILE_ENEMY_MODEL_KBO_CM2, 2); break;
            default: id = ARC(FILE_ENEMY_KABE, 2); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(FILE_ENEMY_WHEEL, 4); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(FILE_ENEMY_WHEEL, 5); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(FILE_ENEMY_JINMEN, 4); break;
        case EN_JIN_TYPE_THIEF: id = ARC(FILE_ENEMY_JINMEN, 5); break;
        case EN_JIN_MODEL_JUMP: id = ARC(FILE_ENEMY_JINMEN_EVENT, 2); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(FILE_ENEMY_TWINS, 4); break;
        case EN_TWN_TYPE_STRONG: id = ARC(FILE_ENEMY_TWINS, 5); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(FILE_ENEMY_HIL, 4);
        else id = ARC(FILE_ENEMY_HIL, 5);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(FILE_ENEMY_HYENA, 2); break;
        case HYENA_TYPE_HOLD: id = ARC(FILE_ENEMY_HYENA, 5); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(FILE_ENEMY_MODEL_MLT, 2); break;
        case MULTI_TYPE_BIG: id = ARC(FILE_ENEMY_MODEL_MLN, 2); break;
        case MULTI_TYPE_KEY: id = ARC(FILE_ENEMY_MODEL_MLU, 2); break;
        case MULTI_TYPE_SUBWAY: id = ARC(FILE_ENEMY_MODEL_MLB, 2); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(FILE_ENEMY_MODEL_CYO, 4); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(FILE_ENEMY_MODEL_BAB, 2); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = 0; break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_NO_HAIR: id = 0; break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = 0; break;
        case EN_FLA_TYPE_OJI: id = ARC(FILE_ENEMY_MODEL_OJI, 2); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(FILE_ENEMY_FAT, 2); break;
    case ENEMY_KIND_SCRATCH: id = ARC(FILE_ENEMY_MODEL_SCR, 2); break;
    case ENEMY_KIND_NURSE: id = ARC(FILE_ENEMY_MODEL_DET, 2); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(FILE_ENEMY_KILLER_LAST, 10); break;
        case KLB_MODEL: id = 0; break;
        default: id = ARC(FILE_ENEMY_KILLER, 8); break;
        }
        break;
    case ENEMY_KIND_SAMPLE:
        id = 0;
        break;
    }
    return id;
}

/* the file of animation number `anime`, or 0 if the table is shorter */
#define ANIME_ID(table) (anime < 0 || anime >= sizeof(table) / sizeof(table[0]) ? 0 : table[anime])

// XBOX 0x0006b370 PC 0x00467470
int EnemyModelAnimeID(EnemyKind kind, int type, int anime)
{
    int id = 0;
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();

    switch (kind) {
    case ENEMY_KIND_MUSH:
        switch (check_mush_type()) {
        default: id = ANIME_ID(mush_anm); break;
        case MUSH_MODEL_OTHER: id = ANIME_ID(mush2_anm); break;
        }
        break;
    case ENEMY_KIND_BUZZ: id = ANIME_ID(buzz_anm); break;
    case ENEMY_KIND_MM:                     /* they only play scenes made for one place; type: which of the worms that lie there */
        switch (stage) {
        case GAME_STAGE_SUBWAY:
            switch (scene) {
            case 5: id = ANIME_ID(mmz_anm_sb05); break;
            case SCENE_SB14_TRAIN:
            case SCENE_SB22_TRAIN_MOVED: id = ANIME_ID(mmz_anm_sb14); break;
            }
            break;
        case GAME_STAGE_FOREST:
            switch (scene) {
            case 3:
                switch (type) {
                case 0: id = ANIME_ID(mmz_anm_fr03_1); break;
                case 1: id = ANIME_ID(mmz_anm_fr03_2); break;
                }
                break;
            }
            break;
        case GAME_STAGE_WATER:
            switch (scene) {
            case SCENE_MZ32_WATER_WHEEL:
                switch (type) {
                case 0: id = ANIME_ID(mmz_anm_mz32_1); break;
                case 1: id = ANIME_ID(mmz_anm_mz32_2); break;
                case 2: id = ANIME_ID(mmz_anm_mz32_3); break;
                }
                break;
            }
            break;
        case GAME_STAGE_BUILDING:
            switch (scene) {
            case 11: id = ANIME_ID(mmz_anm_bd11); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        default: id = ANIME_ID(wallman_anm); break;
        case KABE_PARAM_ABOVE: id = ANIME_ID(wallman_dek_anm); break;
        case KABE_PARAM_BOSS: id = ANIME_ID(kabeboss_anm); break;
        }
        break;
    case ENEMY_KIND_WHEEL: id = ANIME_ID(wheel_anm); break;
    case ENEMY_KIND_JINMEN: id = ANIME_ID(jinmen_anm); break;
    case ENEMY_KIND_TWINS: id = ANIME_ID(twins_anm); break;
    case ENEMY_KIND_HIL: id = ANIME_ID(hil_anm); break;
    case ENEMY_KIND_HYENA: id = ANIME_ID(hyena_anm); break;
    case ENEMY_KIND_MULTI: id = ANIME_ID(multi_anm); break;
    case ENEMY_KIND_PICKGIRL: id = ANIME_ID(pickgirl_anm); break;
    case ENEMY_KIND_FLAMES: id = ANIME_ID(flames_anm); break;
    case ENEMY_KIND_FAT: id = ANIME_ID(fat_anm); break;
    case ENEMY_KIND_SCRATCH:
    case ENEMY_KIND_NURSE: id = ANIME_ID(scratch_anm); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KIL_PARAM_LAST: id = ANIME_ID(killl_anm); break;
        case KIL_PARAM_BODY: id = ANIME_ID(klsp_anm); break;
        default: id = ANIME_ID(killer_anm); break;
        }
        break;
    }
    return id;
}

/* an item that an enemy has left behind or lost and that lies about now: for these four the file is named here, else it is the item's usual one */
// XBOX 0x0006b7c0 PC 0x004678c0
int EnemyItemModelDataID(int item_kind)
{
    int id = 0;

    switch (item_kind) {
    case ITEM_IRON_PIPE: id = ARC(ARC_WEAPONS, 0x40); break;
    case ITEM_CUTTER_KNIFE: id = ARC(ARC_WEAPONS, 0xa); break;
    case ITEM_STUN_GUN: id = ARC(ARC_WEAPONS, 0x48); break;
    case ITEM_SCOOP: id = ARC(ARC_WEAPONS, 0x44); break;
    }
    if (!id) id = GameGetItemParamModelId(item_kind);
    return id;
}

// XBOX 0x0006b840 PC 0x00467940
int EnemyItemTextureDataID(int item_kind)
{
    int id = 0;

    switch (item_kind) {
    case ITEM_IRON_PIPE: id = ARC(ARC_WEAPONS, 0x68); break;
    case ITEM_CUTTER_KNIFE: id = ARC(ARC_WEAPONS, 0x59); break;
    case ITEM_STUN_GUN: id = ARC(ARC_WEAPONS, 0x6c); break;
    case ITEM_SCOOP: id = ARC(ARC_WEAPONS, 0x6a); break;
    }
    if (!id) id = GameGetItemParamTexId(item_kind);
    return id;
}

/* a weapon in an enemy's hand; the killer has his own files in the last stage */
// XBOX 0x0006b8c0 PC 0x004679c0
int EnemyWeaponModelDataID(int item_kind)
{
    int id = 0;

    switch (item_kind) {
    case ITEM_IRON_PIPE: id = ARC(ARC_WEAPONS, 0x40); break;
    case ITEM_CUTTER_KNIFE: id = ARC(ARC_WEAPONS, 0xa); break;
    case ITEM_STUN_GUN: id = ARC(ARC_WEAPONS, 0x48); break;
    case ITEM_SCOOP: id = ARC(ARC_WEAPONS, 0x44); break;
    case ITEM_KILLER_PIPE:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 7);
        else id = ARC(FILE_ENEMY_KILLER, 5);
        break;
    case ITEM_KILLER_GUN1:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 8);
        else id = ARC(FILE_ENEMY_KILLER, 6);
        break;
    case ITEM_KILLER_GUN2:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 9);
        else id = ARC(FILE_ENEMY_KILLER, 7);
        break;
    }
    if (!id) id = GameGetItemParamModelId(item_kind);
    return id;
}

// XBOX 0x0006ba40 PC 0x00467b40
int EnemyWeaponTextureDataID(int item_kind)
{
    int id = 0;

    switch (item_kind) {
    case ITEM_IRON_PIPE: id = ARC(ARC_WEAPONS, 0x68); break;
    case ITEM_CUTTER_KNIFE: id = ARC(ARC_WEAPONS, 0x59); break;
    case ITEM_STUN_GUN: id = ARC(ARC_WEAPONS, 0x6c); break;
    case ITEM_SCOOP: id = ARC(ARC_WEAPONS, 0x6a); break;
    case ITEM_KILLER_PIPE:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 2);
        else id = ARC(FILE_ENEMY_KILLER, 1);
        break;
    case ITEM_KILLER_GUN1:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 3);
        else id = ARC(FILE_ENEMY_KILLER, 2);
        break;
    case ITEM_KILLER_GUN2:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(FILE_ENEMY_KILLER_LAST, 4);
        else id = ARC(FILE_ENEMY_KILLER, 3);
        break;
    }
    if (!id) id = GameGetItemParamTexId(item_kind);
    return id;
}

// XBOX 0x0006bbc0 PC 0x00467cc0
int EnemyWeaponShadowDataID(int item_kind)
{
    int id = 0;

    switch (item_kind) {
    case ITEM_HANDGUN: id = ARC(ARC_WEAPONS, 0xd); break;
    case ITEM_IRON_PIPE: id = ARC(ARC_WEAPONS, 0x41); break;
    case ITEM_CUTTER_KNIFE: id = ARC(ARC_WEAPONS, 0xb); break;
    case ITEM_DRIVER: id = ARC(ARC_WEAPONS, 0x10); break;
    case ITEM_DRIVER_BROKEN: id = ARC(ARC_WEAPONS, 0x11); break;
    case ITEM_SPOON: id = ARC(ARC_WEAPONS, 0x14); break;
    case ITEM_SPOON_BROKEN: id = ARC(ARC_WEAPONS, 0x15); break;
    case ITEM_MID_MASHY: id = ARC(ARC_WEAPONS, 0x18); break;
    case ITEM_MID_MASHY_BROKEN: id = ARC(ARC_WEAPONS, 0x19); break;
    case ITEM_MASHY_IRON: id = ARC(ARC_WEAPONS, 0x1c); break;
    case ITEM_MASHY_IRON_BROKEN: id = ARC(ARC_WEAPONS, 0x1d); break;
    case ITEM_MASHY: id = ARC(ARC_WEAPONS, 0x20); break;
    case ITEM_MASHY_BROKEN: id = ARC(ARC_WEAPONS, 0x21); break;
    case ITEM_SPADE_MASHY: id = ARC(ARC_WEAPONS, 0x24); break;
    case ITEM_SPADE_MASHY_BROKEN: id = ARC(ARC_WEAPONS, 0x25); break;
    case ITEM_MASHY_NIBLICK: id = ARC(ARC_WEAPONS, 0x28); break;
    case ITEM_MASHY_NIBLICK_BROKEN: id = ARC(ARC_WEAPONS, 0x29); break;
    case ITEM_PITCHER: id = ARC(ARC_WEAPONS, 0x2c); break;
    case ITEM_PITCHER_BROKEN: id = ARC(ARC_WEAPONS, 0x2d); break;
    case ITEM_NIBLICK: id = ARC(ARC_WEAPONS, 0x30); break;
    case ITEM_NIBLICK_BROKEN: id = ARC(ARC_WEAPONS, 0x31); break;
    case ITEM_PITCHING_WEDGE: id = ARC(ARC_WEAPONS, 0x34); break;
    case ITEM_PITCHING_WEDGE_BROKEN: id = ARC(ARC_WEAPONS, 0x35); break;
    case ITEM_SAND_WEDGE: id = ARC(ARC_WEAPONS, 0x38); break;
    case ITEM_SAND_WEDGE_BROKEN: id = ARC(ARC_WEAPONS, 0x39); break;
    case ITEM_PUTTER: id = ARC(ARC_WEAPONS, 0x3c); break;
    case ITEM_PUTTER_BROKEN: id = ARC(ARC_WEAPONS, 0x3d); break;
    case ITEM_WINE_BOTTLE: id = ARC(ARC_WEAPONS, 0x6); break;
    case ITEM_WINE_BOTTLE_BROKEN: id = ARC(ARC_WEAPONS, 0x7); break;
    case ITEM_SCOOP: id = ARC(ARC_WEAPONS, 0x45); break;
    case ITEM_STUN_GUN: id = ARC(ARC_WEAPONS, 0x49); break;
    case ITEM_SPRAY: id = ARC(ARC_WEAPONS, 0x47); break;
    case ITEM_CHAIN_SAW: id = ARC(ARC_WEAPONS, 0x9); break;
    case ITEM_FINISHER: id = ARC(ARC_WEAPONS, 0x4d); break;
    case ITEM_KILLER_PIPE: id = ARC(ARC_WEAPONS, 0x41); break;
    case ITEM_KILLER_GUN1:
    case ITEM_KILLER_GUN2: id = ARC(ARC_WEAPONS, 0xd); break;
    }
    return id;
}

/* the files' contents; 0 if there is no such file */
// XBOX 0x0006be20 PC 0x00467f20
void *EnemyModelDataAddress(EnemyKind kind, int type)
{
    int id = EnemyModelDataID(kind, type);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006be50 PC 0x00467f50
void *EnemyModelTextureDataAddress(EnemyKind kind, int type)
{
    int id = EnemyModelTextureID(kind, type);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006be80 PC 0x00467f80
void *EnemyModelShadowDataAddress(EnemyKind kind, int type)
{
    int id;
    int stage = EnemyNowStage();
    int scene = EnemyNowScene();

    switch (stage) {
    case GAME_STAGE_BUILDING:               /* one room without shadows */
        switch (scene) {
        case 10: return 0;
        }
        break;
    }
    id = EnemyModelShadowID(kind, type);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006bec0 PC 0x00467fc0
void *EnemyModelAnimeDataAddress(EnemyKind kind, int type, int anime)
{
    int id = EnemyModelAnimeID(kind, type, anime);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006bef0 PC 0x00467ff0
void *EnemyWeaponModelDataAddress(int item_kind)
{
    int id = EnemyWeaponModelDataID(item_kind);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006bf10 PC 0x00468010
void *EnemyWeaponTextureDataAddress(int item_kind)
{
    int id = EnemyWeaponTextureDataID(item_kind);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}

// XBOX 0x0006bf30 PC 0x00468030
void *EnemyWeaponShadowDataAddress(int item_kind)
{
    int id = EnemyWeaponShadowDataID(item_kind);
    if (!id) return 0;
    return sfFileArcGetAddress(id);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
