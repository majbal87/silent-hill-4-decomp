/* sh4/game/enemy/en_parameter.c: how strong an enemy is, by its kind, its type and the game's level */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of en_packet.c and of en_particle.c: the files there that have them fill the sets the
                                           program has */
#include "enemy.h"
#include "en_scratch.h"                     /* EN_SCR_PARAM_NURSE */

#define LEVEL_MAX 5                         /* rows for each type */

/* how many types a kind has */
static const int type_tbl[21] = {
    1,  /* NOTHING */  1,  /* CELL */     1,  /* MUSH */     1,  /* BUZZ */   1,  /* MM */
    3,  /* WALLMAN */  2,  /* WHEEL */    2,  /* JINMEN */   2,  /* TWINS */  1,  /* HIL */
    2,  /* HYENA */    4,  /* MULTI */    2,  /* PICKGIRL */ 2,  /* FLAMES */ 1,  /* FAT */
    2,  /* SCRATCH */  2,  /* KILLER */   1,  /* NURSE */    1,  /* SAMPLE */ 1,  1
};

/* the row in enemy_parameter. A NURSE has a type of SCRATCH; the row of its own kind is not used */
// XBOX 0x0006d010 PC 0x00468dc0
static int EnemyParameterIndexGet(EnemyKind kind, int type, int level)
{
    int index = 0;
    int i;

    if (kind == ENEMY_KIND_NURSE) {
        kind = ENEMY_KIND_SCRATCH;
        type = EN_SCR_PARAM_NURSE;
    }
    for (i = 0; i < kind; i++) index += type_tbl[i] * LEVEL_MAX;
    index += type * LEVEL_MAX + level;
    return index;
}

static EnemyParameter *EnemyParameterPtr(EnemyKind kind, int type, int level)
{
    EnemyParameter *rtv = 0;
    int index;

    if (kind >= 0 && kind < ENEMY_KIND_MAX) {
        if (type >= 0 && type < type_tbl[kind]) {
            if (level >= 0 && level < LEVEL_MAX) {
                index = EnemyParameterIndexGet(kind, type, level);
                rtv = EnemyParameterDataPtrGet() + index;
            }
        }
    }
    return rtv;
}

// XBOX 0x0006d050 PC 0x00468e00
float EnemyParameterHP(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_HP];
    return rtv;
}

// XBOX 0x0006d0c0 PC 0x00468e70
float EnemyParameterEndurance(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_ENDURANCE];
    return rtv;
}

// XBOX 0x0006d130 PC 0x00468ee0
float EnemyParameterAutoRecover(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_AUTO_RECOVER];
    return rtv;
}

// XBOX 0x0006d1a0 PC 0x00468f50
float EnemyParameterMoveSpeed(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_MOVE_SPEED];
    return rtv;
}

// XBOX 0x0006d210 PC 0x00468fc0
float EnemyParameterMoveSpeed2(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_MOVE_SPEED2];
    return rtv;
}

/* n: which of its three attacks, 1 to 3 */
// XBOX 0x0006d280 PC 0x00469030
float EnemyParameterAttackPoint(EnemyKind kind, int type, int n)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());

    if (ep) {
        switch (n) {
        default: rtv = ep->work[EN_PARAM_ATTACK_POINT]; break;
        case 2: rtv = ep->work[EN_PARAM_ATTACK_POINT2]; break;
        case 3: rtv = ep->work[EN_PARAM_ATTACK_POINT3]; break;
        }
    }
    return rtv;
}

// XBOX 0x0006d320 PC 0x004690b0
float EnemyParameterDamageRange(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_DAMAGE_RANGE];
    return rtv;
}

// XBOX 0x0006d390 PC 0x00469120
float EnemyParameterExtentDamage(EnemyKind kind, int type)
{
    float rtv = 0.0f;
    EnemyParameter *ep = EnemyParameterPtr(kind, type, EnemyActionLevelNow());
    if (ep) rtv = ep->work[EN_PARAM_EXTENT_DAMAGE];
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
