/* sh4/game/enemy/en_weakpoint.c: which kind of attack hurts which enemy more. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "game_battle.h"                    /* BattleAttackAttribute */
#include "enemy.h"

typedef struct {
    BattleAttackAttribute attr;             /* 0 BAA_UNDEFINED ends a list */
    float rate;                             /* 4 */
} EnemyWeakPoint;

static EnemyWeakPoint weak_point_mush[2] = { { BAA_CUT, 1.2f }, { BAA_UNDEFINED, 0.0f } };
static EnemyWeakPoint weak_point_jinmen[2] = { { BAA_HIT, 1.2f }, { BAA_UNDEFINED, 0.0f } };
static EnemyWeakPoint weak_point_hil[2] = { { BAA_STAB, 1.2f }, { BAA_UNDEFINED, 0.0f } };
static EnemyWeakPoint *weak_point[18] = {   /* by EnemyKind; no place for SAMPLE, which stands only in a test scene that belongs to no stage (scene_obj_data.c) */
    0, 0, weak_point_mush, 0, 0, 0, 0, weak_point_jinmen, 0, weak_point_hil, 0, 0, 0, 0, 0, 0, 0, 0
};

/* what the damage is multiplied with; 0: this cannot hurt it (exorcism, for all but ghosts) */
// XBOX 0x00073b10 PC 0x00470060
float EnemyBattleCheckWeakPoint(EnemyKind ekind, int attr)
{
    EnemyWeakPoint *pwp;

    if (attr == BAA_EXORCISM && !EnemyIsGhost(ekind)) return 0.0f;
    pwp = weak_point[ekind];
    if (!pwp) return 1.0f;
    while (pwp->attr != BAA_UNDEFINED) {
        if (pwp->attr == attr) return pwp->rate;
        pwp++;
    }
    return 1.0f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
