/* sh4/game/enemy/en_modeldata.c: which files an enemy's model, its texture, its shadow and its animations are in; the same for the weapons
   that enemies hold. A kind of enemy comes in several types, some with a model of their own. What `type` means: for model, texture and shadow mostly
   EnemyObjType's number, a ..._TYPE_..., but a ..._MODEL_... where the model does not go by that; for the animations EnemyObjParameterType's number,
   for some kinds a ..._PARAM_... These names are in the headers of the kinds.
   A file is given as the number of a part of an archive, ARC(archive, part): see sys_storage.h. */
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

#define ARC_WEAPONS 0x57                    /* the archive with the weapons */

/* the MUSH's two models, which go by the scene: check_mush_type */
#define MUSH_MODEL_USUAL 0
#define MUSH_MODEL_OTHER 1

/* the animations, by the numbers that the enemy's own code hands to EnemyAnimeSet */
static const int mush_anm[2] = { ARC(0x66, 3), ARC(0x66, 4) };
static const int mush2_anm[2] = { ARC(0x67, 3), ARC(0x67, 4) };
static const int buzz_anm[20] = {
    ARC(0xb9, 6), ARC(0xb9, 7), ARC(0xb9, 8), ARC(0xb9, 9), ARC(0xb9, 10), ARC(0xb9, 11), ARC(0xb9, 12), ARC(0xb9, 13), ARC(0xb9, 14),
    ARC(0xb9, 15), ARC(0xb9, 16), ARC(0xb9, 17), ARC(0xb9, 18), ARC(0xb9, 19), ARC(0xb9, 20), ARC(0xb9, 21), ARC(0xb9, 22), ARC(0xb9, 23),
    ARC(0xb9, 24), ARC(0xb9, 25)
};
static const int mmz_anm_sb05[5] = { ARC(0x64, 0), ARC(0x64, 1), ARC(0x64, 2), ARC(0x64, 3), ARC(0x64, 4) };
static const int mmz_anm_sb14[5] = { ARC(0x65, 0), ARC(0x65, 1), ARC(0x65, 2), ARC(0x65, 3), ARC(0x65, 4) };
static const int mmz_anm_fr03_1[5] = { ARC(0xb7, 0), ARC(0xb7, 1), ARC(0xb7, 2), ARC(0xb7, 3), ARC(0xb7, 4) };
static const int mmz_anm_fr03_2[5] = { ARC(0xb7, 5), ARC(0xb7, 6), ARC(0xb7, 7), ARC(0xb7, 8), ARC(0xb7, 9) };
static const int mmz_anm_mz32_1[2] = { ARC(0x19d, 0), ARC(0x19d, 1) };
static const int mmz_anm_mz32_2[2] = { ARC(0x19d, 2), ARC(0x19d, 3) };
static const int mmz_anm_mz32_3[3] = { ARC(0x19d, 4), ARC(0x19d, 5), ARC(0x19d, 6) };
static const int mmz_anm_bd11[5] = { ARC(0x120, 0), ARC(0x120, 1), ARC(0x120, 2), ARC(0x120, 3), ARC(0x120, 4) };
static const int wallman_anm[28] = {
    ARC(0xec, 3), ARC(0xec, 7), ARC(0xec, 8), ARC(0xec, 9), ARC(0xec, 10), ARC(0xec, 11), ARC(0xec, 12), ARC(0xec, 13), ARC(0xec, 14),
    ARC(0xec, 15), ARC(0xec, 16), ARC(0xec, 17), ARC(0xec, 18), ARC(0xec, 19), ARC(0xec, 20), ARC(0xec, 21), ARC(0xec, 22), ARC(0xec, 23),
    ARC(0xec, 24), ARC(0xec, 25), ARC(0xec, 26), ARC(0xec, 27), ARC(0xec, 28), ARC(0xec, 4), ARC(0xec, 5), ARC(0xec, 30), ARC(0xec, 29),
    ARC(0xec, 30)
};
static const int wallman_dek_anm[27] = {
    ARC(0xea, 3), ARC(0xea, 7), ARC(0xea, 8), ARC(0xea, 9), ARC(0xea, 10), ARC(0xea, 11), ARC(0xea, 12), ARC(0xea, 13), ARC(0xea, 14),
    ARC(0xea, 15), ARC(0xea, 16), ARC(0xea, 17), ARC(0xea, 18), ARC(0xea, 19), ARC(0xea, 20), ARC(0xea, 21), ARC(0xea, 22), ARC(0xea, 23),
    ARC(0xea, 24), ARC(0xea, 25), ARC(0xea, 26), ARC(0xea, 27), ARC(0xea, 28), ARC(0xea, 4), ARC(0xea, 5), ARC(0xea, 6), ARC(0xea, 29)
};
static const int kabeboss_anm[23] = {
    ARC(0x1dc, 3), ARC(0x1dc, 7), ARC(0x1dc, 8), ARC(0x1dc, 9), ARC(0x1dc, 10), ARC(0x1dc, 11), ARC(0x1dc, 12), ARC(0x1dc, 13),
    ARC(0x1dc, 14), ARC(0x1dc, 15), ARC(0x1dc, 16), ARC(0x1dc, 17), ARC(0x1dc, 18), ARC(0x1dc, 19), ARC(0x1dc, 20), ARC(0x1dc, 21),
    ARC(0x1dc, 22), ARC(0x1dc, 23), ARC(0x1dc, 24), ARC(0x1dc, 25), ARC(0x1dc, 26), ARC(0x1dc, 27), ARC(0x1dc, 28)
};
static const int wheel_anm[3] = { ARC(0x20b, 6), ARC(0x20b, 7), ARC(0x20b, 8) };
static const int jinmen_anm[80] = {
    ARC(0x71, 6), ARC(0x71, 7), ARC(0x71, 8), ARC(0x71, 9), ARC(0x71, 10), ARC(0x71, 11), ARC(0x71, 12), ARC(0x71, 13), ARC(0x71, 14),
    ARC(0x71, 15), ARC(0x71, 17), ARC(0x71, 16), ARC(0x71, 18), ARC(0x71, 19), ARC(0x71, 21), ARC(0x71, 20), ARC(0x71, 22), ARC(0x71, 23),
    ARC(0x71, 25), ARC(0x71, 24), ARC(0x71, 26), ARC(0x71, 27), ARC(0x71, 29), ARC(0x71, 28), ARC(0x71, 33), ARC(0x71, 34), ARC(0x71, 35),
    ARC(0x71, 36), ARC(0x71, 37), ARC(0x71, 38), ARC(0x71, 39), ARC(0x71, 40), ARC(0x71, 41), ARC(0x71, 42), ARC(0x71, 43), ARC(0x71, 44),
    ARC(0x71, 45), ARC(0x71, 46), ARC(0x71, 47), ARC(0x71, 48), ARC(0x71, 48), ARC(0x71, 40), ARC(0x71, 49), ARC(0x71, 50), ARC(0x71, 51),
    ARC(0x71, 52), ARC(0x71, 53), ARC(0x71, 54), ARC(0x71, 55), ARC(0x71, 56), ARC(0x71, 57), ARC(0x71, 58), ARC(0x71, 59), ARC(0x71, 60),
    ARC(0x71, 61), ARC(0x71, 62), ARC(0x71, 63), ARC(0x71, 64), ARC(0x71, 64), ARC(0x71, 56), ARC(0x71, 65), ARC(0x71, 66), ARC(0x71, 67),
    ARC(0x71, 68), ARC(0x71, 69), ARC(0x71, 70), ARC(0x71, 30), ARC(0x71, 31), ARC(0x71, 32), ARC(0x71, 71), ARC(0x71, 72), ARC(0x71, 73),
    ARC(0x71, 74), ARC(0x71, 75), ARC(0x71, 75), ARC(0x71, 76), ARC(0x71, 77), ARC(0x11f, 3), ARC(0x11f, 4), ARC(0x11f, 5)
};
static const int twins_anm[21] = {
    ARC(0xbd, 6), ARC(0xbd, 7), ARC(0xbd, 8), ARC(0xbd, 9), ARC(0xbd, 10), ARC(0xbd, 11), ARC(0xbd, 12), ARC(0xbd, 13), ARC(0xbd, 14),
    ARC(0xbd, 15), ARC(0xbd, 16), ARC(0xbd, 17), ARC(0xbd, 18), ARC(0xbd, 19), ARC(0xbd, 20), ARC(0xbd, 21), ARC(0xbd, 22), ARC(0xbd, 23),
    ARC(0xbd, 24), ARC(0xbd, 25), ARC(0xbd, 26)
};
static const int hil_anm[4] = { ARC(0x6e, 6), ARC(0x6e, 7), ARC(0x6e, 8), ARC(0x6e, 9) };
static const int multi_anm[41] = {
    ARC(0xbb, 0), ARC(0xbb, 1), ARC(0xbb, 2), ARC(0xbb, 3), ARC(0xbb, 4), ARC(0xbb, 5), ARC(0xbb, 6), ARC(0xbb, 7), ARC(0xbb, 8),
    ARC(0xbb, 9), ARC(0xbb, 7), ARC(0xbb, 8), ARC(0xbb, 10), ARC(0xbb, 12), ARC(0xbb, 13), ARC(0xbb, 14), ARC(0xbb, 15), ARC(0xbb, 16),
    ARC(0xbb, 17), ARC(0xbb, 18), ARC(0xbb, 19), ARC(0xbb, 20), ARC(0xbb, 11), ARC(0xbb, 21), ARC(0xbb, 22), ARC(0xbb, 23), ARC(0xbb, 24),
    ARC(0xbb, 25), ARC(0xbb, 26), ARC(0xbb, 27), ARC(0xbb, 28), ARC(0xbb, 29), ARC(0xbb, 30), ARC(0xbb, 31), ARC(0xbb, 32), ARC(0xbb, 33),
    ARC(0xbb, 34), ARC(0xbb, 35), ARC(0xbb, 36), ARC(0x121, 0), ARC(0x121, 1)
};
static const int pickgirl_anm[35] = {
    ARC(0x6c, 0), ARC(0x6c, 1), ARC(0x6c, 2), ARC(0x6c, 3), ARC(0x6c, 4), ARC(0x6c, 5), ARC(0x6c, 6), ARC(0x6c, 7), ARC(0x6c, 8),
    ARC(0x6c, 9), ARC(0x6c, 10), ARC(0x6c, 11), ARC(0x6c, 12), ARC(0x6c, 13), ARC(0x6c, 14), ARC(0x6c, 15), ARC(0x6c, 16), ARC(0x6c, 17),
    ARC(0x6c, 18), ARC(0x6c, 19), ARC(0x6c, 20), ARC(0x6c, 21), ARC(0x6c, 22), ARC(0x6c, 23), ARC(0x6c, 24), ARC(0x6c, 25), ARC(0x6c, 26),
    ARC(0x6c, 27), ARC(0x6c, 28), ARC(0x6c, 29), ARC(0x6c, 30), ARC(0x6c, 31), ARC(0x6c, 32), ARC(0x6c, 33), ARC(0x6c, 34)
};
static const int flames_anm[38] = {
    ARC(0xb8, 1), ARC(0xb8, 2), ARC(0xb8, 3), ARC(0xb8, 4), ARC(0xb8, 5), ARC(0xb8, 6), ARC(0xb8, 7), ARC(0xb8, 8), ARC(0xb8, 9),
    ARC(0xb8, 10), ARC(0xb8, 8), ARC(0xb8, 9), ARC(0xb8, 11), ARC(0xb8, 13), ARC(0xb8, 14), ARC(0xb8, 15), ARC(0xb8, 16), ARC(0xb8, 17),
    ARC(0xb8, 18), ARC(0xb8, 19), ARC(0xb8, 20), ARC(0xb8, 21), ARC(0xb8, 12), ARC(0xb8, 22), ARC(0xb8, 23), ARC(0xb8, 24), ARC(0xb8, 25),
    ARC(0xb8, 26), ARC(0xb8, 27), ARC(0xb8, 28), ARC(0xb8, 29), ARC(0xb8, 30), ARC(0xb8, 31), ARC(0xb8, 32), ARC(0xb8, 33), ARC(0xb8, 34),
    ARC(0xb8, 35), ARC(0xb8, 36)
};
static const int fat_anm[29] = {
    ARC(0xeb, 3), ARC(0xeb, 4), ARC(0xeb, 5), ARC(0xeb, 6), ARC(0xeb, 7), ARC(0xeb, 8), ARC(0xeb, 9), ARC(0xeb, 10), ARC(0xeb, 11),
    ARC(0xeb, 12), ARC(0xeb, 13), ARC(0xeb, 14), ARC(0xeb, 15), ARC(0xeb, 16), ARC(0xeb, 17), ARC(0xeb, 18), ARC(0xeb, 19), ARC(0xeb, 22),
    ARC(0xeb, 23), ARC(0xeb, 24), ARC(0xeb, 25), ARC(0xeb, 26), ARC(0xeb, 27), ARC(0xeb, 28), ARC(0xeb, 29), ARC(0xeb, 30), ARC(0xeb, 31),
    ARC(0xeb, 21), ARC(0xeb, 20)
};
static const int scratch_anm[44] = {
    ARC(0xe7, 0), ARC(0xe7, 1), ARC(0xe7, 2), ARC(0xe7, 3), ARC(0xe7, 4), ARC(0xe7, 5), ARC(0xe7, 6), ARC(0xe7, 7), ARC(0xe7, 8),
    ARC(0xe7, 9), ARC(0xe7, 10), ARC(0xe7, 11), ARC(0xe7, 12), ARC(0xe7, 13), ARC(0xe7, 14), ARC(0xe7, 15), ARC(0xe7, 17), ARC(0xe7, 18),
    ARC(0xe7, 19), ARC(0xe7, 20), ARC(0xe7, 21), ARC(0xe7, 22), ARC(0xe7, 23), ARC(0xe7, 24), ARC(0xe7, 25), ARC(0xe7, 16), ARC(0xe7, 26),
    ARC(0xe7, 27), ARC(0xe7, 28), ARC(0xe7, 29), ARC(0xe7, 30), ARC(0xe7, 31), ARC(0xe7, 32), ARC(0xe7, 33), ARC(0xe7, 34), ARC(0xe7, 35),
    ARC(0xe7, 36), ARC(0xe7, 37), ARC(0xe7, 38), ARC(0xe7, 39), ARC(0xe7, 40), ARC(0xe7, 41), ARC(0x122, 0), ARC(0x122, 1)
};
static const int hyena_anm[39] = {
    ARC(0x68, 6), ARC(0x68, 7), ARC(0x68, 8), ARC(0x68, 9), ARC(0x68, 10), ARC(0x68, 11), ARC(0x68, 12), ARC(0x68, 13), ARC(0x68, 14),
    ARC(0x68, 15), ARC(0x68, 16), ARC(0x68, 17), ARC(0x68, 18), ARC(0x68, 19), ARC(0x68, 20), ARC(0x68, 21), ARC(0x68, 22), ARC(0x68, 23),
    ARC(0x68, 24), ARC(0x68, 25), ARC(0x68, 26), ARC(0x68, 27), ARC(0x68, 28), ARC(0x68, 29), ARC(0x68, 30), ARC(0x68, 31), ARC(0x68, 32),
    ARC(0x68, 33), ARC(0x68, 34), ARC(0x68, 35), ARC(0x68, 36), ARC(0x68, 44), ARC(0x68, 37), ARC(0x68, 38), ARC(0x68, 39), ARC(0x68, 40),
    ARC(0x68, 41), ARC(0x68, 42), ARC(0x68, 43)
};
static const int killer_anm[50] = {
    ARC(0x72, 9), ARC(0x72, 10), ARC(0x72, 11), ARC(0x72, 12), ARC(0x72, 13), ARC(0x72, 14), ARC(0x72, 15), ARC(0x72, 17), ARC(0x72, 16),
    ARC(0x72, 18), ARC(0x72, 19), ARC(0x72, 21), ARC(0x72, 20), ARC(0x72, 22), ARC(0x72, 23), ARC(0x72, 25), ARC(0x72, 24), ARC(0x72, 26),
    ARC(0x72, 27), ARC(0x72, 29), ARC(0x72, 28), ARC(0x72, 30), ARC(0x72, 31), ARC(0x72, 32), ARC(0x72, 33), ARC(0x72, 34), ARC(0x72, 35),
    ARC(0x72, 36), ARC(0x72, 37), ARC(0x72, 38), ARC(0x72, 39), ARC(0x72, 40), ARC(0x72, 41), ARC(0x72, 42), ARC(0x72, 43), ARC(0x72, 44),
    ARC(0x72, 45), ARC(0x72, 46), ARC(0x72, 47), ARC(0x72, 48), ARC(0x72, 49), ARC(0x72, 50), ARC(0x72, 51), ARC(0x72, 52), ARC(0x72, 53),
    ARC(0x72, 54), ARC(0x72, 55), ARC(0x72, 56), ARC(0x72, 57), 0
};
static const int killl_anm[50] = {
    ARC(0x193, 11), ARC(0x193, 12), ARC(0x193, 13), ARC(0x193, 14), ARC(0x193, 15), ARC(0x193, 16), ARC(0x193, 17), ARC(0x193, 19),
    ARC(0x193, 18), ARC(0x193, 20), ARC(0x193, 21), ARC(0x193, 23), ARC(0x193, 22), ARC(0x193, 24), ARC(0x193, 25), ARC(0x193, 27),
    ARC(0x193, 26), ARC(0x193, 28), ARC(0x193, 29), ARC(0x193, 31), ARC(0x193, 30), ARC(0x193, 32), ARC(0x193, 33), ARC(0x193, 34), 0, 0,
    ARC(0x193, 35), 0, 0, 0, 0, 0, 0, ARC(0x193, 36), ARC(0x193, 37), ARC(0x193, 38), ARC(0x193, 39), 0, 0, 0, 0, ARC(0x193, 40),
    ARC(0x193, 41), 0, 0, 0, 0, 0, 0, ARC(0x193, 42)
};
static const int klsp_anm[10] = {
    ARC(0x193, 43), ARC(0x193, 44), ARC(0x193, 45), ARC(0x193, 46), ARC(0x193, 47), ARC(0x193, 48), ARC(0x193, 49), ARC(0x193, 50),
    ARC(0x193, 51), ARC(0x193, 52)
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
        default: id = ARC(0x66, 1); break;
        case MUSH_MODEL_OTHER: id = ARC(0x67, 1); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(0xb9, 0); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(0xb9, 3); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(0x69, 0); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(0x6f, 2); break;
        case KABE_TYPE_SLANT2: id = ARC(0x6f, 3); break;
        case KABE_TYPE_ABOVE: id = ARC(0xea, 0); break;
        case KABE_MODEL_BOSS: id = ARC(0x1dc, 0); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(0x19f, 1) : ARC(0x1a0, 1); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(0xed, 1) : ARC(0xee, 1); break;
            default: id = ARC(0xec, 1); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(0x20b, 2); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(0x20b, 3); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(0x71, 2); break;
        case EN_JIN_TYPE_THIEF: id = ARC(0x71, 3); break;
        case EN_JIN_MODEL_JUMP: id = ARC(0x11f, 1); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(0xbd, 2); break;
        case EN_TWN_TYPE_STRONG: id = ARC(0xbd, 3); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(0x6e, 2);
        else id = ARC(0x6e, 3);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(0x68, 1); break;
        case HYENA_TYPE_HOLD: id = ARC(0x68, 4); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(0x6a, 1); break;
        case MULTI_TYPE_BIG: id = ARC(0x123, 1); break;
        case MULTI_TYPE_KEY: id = ARC(0xbe, 1); break;
        case MULTI_TYPE_SUBWAY: id = ARC(0x6b, 1); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(0x70, 2); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(0x6d, 1); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = ARC(0x70, 3); break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = ARC(0xbc, 1); break;
        case EN_FLA_TYPE_OJI: id = ARC(0xba, 1); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(0xeb, 0); break;
    case ENEMY_KIND_SCRATCH: id = ARC(0xe9, 1); break;
    case ENEMY_KIND_NURSE: id = ARC(0xe8, 1); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(0x193, 5); break;
        case KLB_MODEL: id = ARC(0x193, 6); break;
        default: id = ARC(0x72, 4); break;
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
        default: id = ARC(0x66, 0); break;
        case MUSH_MODEL_OTHER: id = ARC(0x67, 0); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(0xb9, 1); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(0xb9, 4); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(0x69, 1); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(0x6f, 0); break;
        case KABE_TYPE_SLANT2: id = ARC(0x6f, 1); break;
        case KABE_TYPE_ABOVE: id = ARC(0xea, 1); break;
        case KABE_MODEL_BOSS: id = ARC(0x1dc, 1); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(0x19f, 0) : ARC(0x1a0, 0); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(0xed, 0) : ARC(0xee, 0); break;
            default: id = ARC(0xec, 0); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(0x20b, 0); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(0x20b, 1); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(0x71, 0); break;
        case EN_JIN_TYPE_THIEF: id = ARC(0x71, 1); break;
        case EN_JIN_MODEL_JUMP: id = ARC(0x11f, 0); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(0xbd, 0); break;
        case EN_TWN_TYPE_STRONG: id = ARC(0xbd, 1); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(0x6e, 0);
        else id = ARC(0x6e, 1);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(0x68, 0); break;
        case HYENA_TYPE_HOLD: id = ARC(0x68, 3); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(0x6a, 0); break;
        case MULTI_TYPE_BIG: id = ARC(0x123, 0); break;
        case MULTI_TYPE_KEY: id = ARC(0xbe, 0); break;
        case MULTI_TYPE_SUBWAY: id = ARC(0x6b, 0); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(0x70, 0); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(0x6d, 0); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = ARC(0x70, 1); break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = ARC(0xbc, 0); break;
        case EN_FLA_TYPE_OJI: id = ARC(0xba, 0); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(0xeb, 1); break;
    case ENEMY_KIND_SCRATCH: id = ARC(0xe9, 0); break;
    case ENEMY_KIND_NURSE: id = ARC(0xe8, 0); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(0x193, 0); break;
        case KLB_MODEL: id = ARC(0x193, 1); break;
        default: id = ARC(0x72, 0); break;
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
        default: id = ARC(0x66, 2); break;
        case MUSH_MODEL_OTHER: id = ARC(0x67, 2); break;
        }
        break;
    case ENEMY_KIND_BUZZ:
        switch (type) {
        case EN_BUZZ_MODEL_SIT: id = ARC(0xb9, 2); break;
        case EN_BUZZ_MODEL_FLY: id = ARC(0xb9, 5); break;
        }
        break;
    case ENEMY_KIND_MM: id = ARC(0x69, 2); break;
    case ENEMY_KIND_WALLMAN:
        switch (type) {
        case KABE_TYPE_SLANT1: id = ARC(0x6f, 4); break;
        case KABE_TYPE_SLANT2: id = ARC(0x6f, 5); break;
        case KABE_TYPE_ABOVE: id = ARC(0xea, 2); break;
        case KABE_MODEL_BOSS: id = ARC(0x1dc, 2); break;
        default:
            switch (EnemyNowStage()) {
            case GAME_STAGE_WATER: id = EnemyNowScene() != SCENE_MZ40_FAT ? ARC(0x19f, 2) : ARC(0x1a0, 2); break;
            case GAME_STAGE_PAST_HOME: id = EnemyNowScene() != 23 ? ARC(0xed, 2) : ARC(0xee, 2); break;
            default: id = ARC(0xec, 2); break;
            }
            break;
        }
        break;
    case ENEMY_KIND_WHEEL:
        switch (type) {
        case WHEEL_TYPE_EMPTY: id = ARC(0x20b, 4); break;
        case WHEEL_TYPE_OCCUPIED: id = ARC(0x20b, 5); break;
        }
        break;
    case ENEMY_KIND_JINMEN:
        switch (type) {
        case EN_JIN_TYPE_NORMAL: id = ARC(0x71, 4); break;
        case EN_JIN_TYPE_THIEF: id = ARC(0x71, 5); break;
        case EN_JIN_MODEL_JUMP: id = ARC(0x11f, 2); break;
        }
        break;
    case ENEMY_KIND_TWINS:
        switch (type) {
        case EN_TWN_TYPE_NORMAL: id = ARC(0xbd, 4); break;
        case EN_TWN_TYPE_STRONG: id = ARC(0xbd, 5); break;
        }
        break;
    case ENEMY_KIND_HIL:
        if (type < HIL_TYPE_WATER) id = ARC(0x6e, 4);
        else id = ARC(0x6e, 5);
        break;
    case ENEMY_KIND_HYENA:
        switch (type) {
        case HYENA_TYPE_NORMAL: id = ARC(0x68, 2); break;
        case HYENA_TYPE_HOLD: id = ARC(0x68, 5); break;
        }
        break;
    case ENEMY_KIND_MULTI:
        switch (type) {
        case MULTI_TYPE_COMMON: id = ARC(0x6a, 2); break;
        case MULTI_TYPE_BIG: id = ARC(0x123, 2); break;
        case MULTI_TYPE_KEY: id = ARC(0xbe, 2); break;
        case MULTI_TYPE_SUBWAY: id = ARC(0x6b, 2); break;
        }
        break;
    case ENEMY_KIND_PICKGIRL:
        switch (type) {
        case PICKGIRL_TYPE_CYNTHIA: id = ARC(0x70, 4); break;
        case PICKGIRL_TYPE_NO_HAIR: id = ARC(0x6d, 2); break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_CYNTHIA: id = 0; break;
        case PICKGIRL_MODEL_HAIR + PICKGIRL_TYPE_NO_HAIR: id = 0; break;
        }
        break;
    case ENEMY_KIND_FLAMES:
        switch (type) {
        case EN_FLA_TYPE_FIRE: id = 0; break;
        case EN_FLA_TYPE_OJI: id = ARC(0xba, 2); break;
        }
        break;
    case ENEMY_KIND_FAT: id = ARC(0xeb, 2); break;
    case ENEMY_KIND_SCRATCH: id = ARC(0xe9, 2); break;
    case ENEMY_KIND_NURSE: id = ARC(0xe8, 2); break;
    case ENEMY_KIND_KILLER:
        switch (type) {
        case KLL_MODEL: id = ARC(0x193, 10); break;
        case KLB_MODEL: id = 0; break;
        default: id = ARC(0x72, 8); break;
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
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 7);
        else id = ARC(0x72, 5);
        break;
    case ITEM_KILLER_GUN1:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 8);
        else id = ARC(0x72, 6);
        break;
    case ITEM_KILLER_GUN2:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 9);
        else id = ARC(0x72, 7);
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
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 2);
        else id = ARC(0x72, 1);
        break;
    case ITEM_KILLER_GUN1:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 3);
        else id = ARC(0x72, 2);
        break;
    case ITEM_KILLER_GUN2:
        if (EnemyNowStage() == GAME_STAGE_LAST) id = ARC(0x193, 4);
        else id = ARC(0x72, 3);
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
