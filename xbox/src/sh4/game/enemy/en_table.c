/* sh4/game/enemy/en_table.c: the four functions of every kind of enemy, and of the effects that are objects of their own. The game's tables name
   an enemy by its kind; game_objset.c takes the functions from here when it makes the object. */
#define NO_PC_FLOATS                        /* XBOX: this file has no copy of the three numbers of sh4.h: other data stands in front of its tables */
#include "enemy.h"
#include "en_buzz.h"
#include "en_cell.h"
#include "en_fat.h"
#include "en_flames.h"
#include "en_hil.h"
#include "en_hit_effect.h"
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

static EnemyKindTable enemy_kind_tbl[24] = {        /* 0x2a6e08: every frame, constructor, destructor, drawing */
    { 0, 0, 0, 0 },                                     /* the places are the EnemyKind; from 19 on: EnemyEffectKind + 18 */
    { EnemyCellHandle, EnemyCellConstruct, EnemyCellDestruct, EnemyCellDraw },
    { EnemyMushHandle, EnemyMushConstruct, EnemyMushDestruct, EnemyMushDraw },
    { EnemyBuzzHandle, EnemyBuzzConstruct, EnemyBuzzDestruct, EnemyBuzzDraw },
    { EnemyMmHandle, EnemyMmConstruct, EnemyMmDestruct, EnemyMmDraw },
    { EnemyKabeHandle, EnemyKabeConstruct, EnemyKabeDestruct, EnemyKabeDraw },
    { EnemyWheelHandle, EnemyWheelConstruct, EnemyWheelDestruct, EnemyWheelDraw },
    { EnemyJinmenHandle, EnemyJinmenConstruct, EnemyJinmenDestruct, EnemyJinmenDraw },
    { EnemyTwinsHandle, EnemyTwinsConstruct, EnemyTwinsDestruct, EnemyTwinsDraw },
    { EnemyHilHandle, EnemyHilConstruct, EnemyHilDestruct, EnemyHilDraw },
    { EnemyHyenaHandle, EnemyHyenaConstruct, EnemyHyenaDestruct, EnemyHyenaDraw },
    { EnemyMultiHandle, EnemyMultiConstruct, EnemyMultiDestruct, EnemyMultiDraw },
    { EnemyPickgirlHandle, EnemyPickgirlConstruct, EnemyPickgirlDestruct, EnemyPickgirlDraw },
    { EnemyFlamesHandle, EnemyFlamesConstruct, EnemyFlamesDestruct, EnemyFlamesDraw },
    { EnemyFatHandle, EnemyFatConstruct, EnemyFatDestruct, EnemyFatDraw },
    { EnemyScratchHandle, EnemyScratchConstruct, EnemyScratchDestruct, EnemyScratchDraw },
    { EnemyKillerHandle, EnemyKillerConstruct, EnemyKillerDestruct, EnemyKillerDraw },
    { EnemyNurseHandle, EnemyNurseConstruct, EnemyNurseDestruct, EnemyNurseDraw },
    { EnemySampleHandle, EnemySampleConstruct, EnemySampleDestruct, EnemySampleDraw },
    { EnemyEffectBloodPoolHandle, EnemyEffectBloodPoolConstruct, EnemyEffectBloodPoolDestruct, EnemyEffectBloodPoolDraw },
    { EnemyEffectDummyHandle, EnemyEffectTerritoryConstruct, EnemyEffectGeneralDestruct, EnemyEffectDummyDraw },
    { EnemyEffectAfterimageHandle, EnemyEffectAfterimageConstruct, EnemyEffectAfterimageDestruct, EnemyEffectAfterimageDraw },
    { EnemyEffectFlameHandle, EnemyEffectFlameConstruct, EnemyEffectFlameDestruct, EnemyEffectFlameDraw },
    { EnemyEffectToachHandle, EnemyEffectToachConstruct, EnemyEffectToachDestruct, EnemyEffectToachDraw }
};

/* kind: an EnemyKind, or for effects EnemyEffectKind + 18 */
// XBOX 0x00073b00 PC 0x00470050
EnemyKindTable *EnemyKindTableGetAddress(int kind) { return &enemy_kind_tbl[kind]; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
