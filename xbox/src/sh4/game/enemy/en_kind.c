/* sh4/game/enemy/en_kind.c: what differs from kind to kind and is asked for from outside.
   Not in the program: the prototype's EnemyGetSeKind (nothing calls it). */
#define NO_PC_FLOATS                        /* XBOX: this file has no copy of its own of the three numbers of sh4.h. Three copies stand in front of its
                                               first table (0x2a6bec to 0x2a6c0f), each 12 bytes; a copy of this file's would lie 16 bytes before it */
#include "enemy.h"
#include "en_buzz.h"
#include "en_cell.h"
#include "en_fat.h"
#include "en_flames.h"
#include "en_hil.h"
#include "en_hyena.h"
#include "en_jinmen.h"
#include "en_kabe.h"
#include "en_killer.h"
#include "en_mm.h"
#include "en_multi.h"
#include "en_mush.h"
#include "en_pickgirl.h"
#include "en_scratch.h"
#include "en_twins.h"
#include "en_wheel.h"

/* saves an enemy that is left behind in its scene */
static void (*preserve_func[ENEMY_KIND_MAX])(sfObj *) = {
    0, EnemyCellDataPreserve, EnemyMushDataPreserve, EnemyBuzzDataPreserve, EnemyMmDataPreserve, EnemyKabeDataPreserve,
    EnemyWheelDataPreserve, EnemyJinmenDataPreserve, EnemyTwinsDataPreserve, EnemyHilDataPreserve, EnemyHyenaDataPreserve,
    EnemyMultiDataPreserve, EnemyPickgirlDataPreserve, EnemyFlamesDataPreserve, EnemyFatDataPreserve, EnemyScratchDataPreserve,
    EnemyKillerDataPreserve, EnemyNurseDataPreserve, EnemySampleDataPreserve
};
/* the reverse, when the player comes back. Nobody uses this table: each constructor calls its own. The Xbox program has it too */
static void (*extract_func[ENEMY_KIND_MAX])(sfObj *) = {
    0, EnemyCellDataExtract, EnemyMushDataExtract, EnemyBuzzDataExtract, EnemyMmDataExtract, EnemyKabeDataExtract,
    EnemyWheelDataExtract, EnemyJinmenDataExtract, EnemyTwinsDataExtract, EnemyHilDataExtract, EnemyHyenaDataExtract,
    EnemyMultiDataExtract, EnemyPickgirlDataExtract, EnemyFlamesDataExtract, EnemyFatDataExtract, EnemyScratchDataExtract,
    EnemyKillerDataExtract, EnemyNurseDataExtract, EnemySampleDataExtract
};

/* what goes on with an enemy in a scene where the player is not. data: its EnemyManageDataOne */
// XBOX 0x00067a50 PC 0x00463890
void EnemyKindExecuteWaiting(EnemyManageDataOne *data, EnemyKind kind)
{
    if (data) {
        switch (kind) {
        case ENEMY_KIND_MULTI:
        case ENEMY_KIND_PICKGIRL:
        case ENEMY_KIND_FLAMES:
        case ENEMY_KIND_FAT:
        case ENEMY_KIND_SCRATCH:
            EnemyGhostCommonAnotherExecuteWaiting(data);
            break;
        case ENEMY_KIND_JINMEN:
        case ENEMY_KIND_TWINS:
        case ENEMY_KIND_HYENA:
            EnemyManageLeaveExec(data);
            break;
        }
    }
}

// XBOX 0x00067aa0 PC 0x004638e0
void EnemyKindDataPreserve(sfObj *obj, EnemyKind kind)
{
    if (obj && kind <= ENEMY_KIND_SAMPLE && preserve_func[kind]) preserve_func[kind](obj);
}

// XBOX 0x00067ad0 PC 0x00463910
int EnemyIsGhost(EnemyKind kind)
{
    int r = 0;

    switch (kind) {
    case ENEMY_KIND_MULTI:
    case ENEMY_KIND_PICKGIRL:
    case ENEMY_KIND_FLAMES:
    case ENEMY_KIND_FAT:
    case ENEMY_KIND_SCRATCH:
        r = 1;
        break;
    }
    return r;
}

/* does a MUSH grow out of it when it has been dead long enough (EnemyManageSceneSet)? */
// XBOX 0x00067af0 PC 0x00463930
int EnemyCanSprout(EnemyKind kind)
{
    int r = 0;

    switch (kind) {
    case ENEMY_KIND_JINMEN:
    case ENEMY_KIND_TWINS:
    case ENEMY_KIND_HYENA:
        r = 1;
        break;
    }
    return r;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
