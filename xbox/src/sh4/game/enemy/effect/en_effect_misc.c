/* sh4/game/enemy/effect/en_effect_misc.c: an invisible effect, the "territory": a mark that dogs could smell. Nothing in the game makes one */
#include "en_hit_effect.h"

// XBOX 0x0007b8c0 PC 0x00477fd0
void EnemyEffectTerritoryConstruct(sfObj *obj)
{
    sgVec4 pos;

    EnemyEffectObjEntry(obj, ENEMY_EFFECT_TERRITORY, 1 << ENEMY_EFAT_TERRITORY);
    EnemyEffectObjGetFirstPos(obj, pos);
    EnemyEffectObjSetPos(obj, pos);
}

// XBOX 0x0007b8f0 PC 0x00478010
void EnemyEffectGeneralDestruct(sfObj *obj)
{
    EnemyEffectObjRemove(obj);
    EnemySubObjDestruct(obj);
}

// XBOX 0x00172250 PC 0x00401000
void EnemyEffectDummyHandle(sfObj *obj)
{
}

// XBOX 0x00172250 PC 0x00401000
void EnemyEffectDummyDraw(sfObj *obj)
{
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
