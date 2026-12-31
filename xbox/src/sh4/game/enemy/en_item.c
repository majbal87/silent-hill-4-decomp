/* sh4/game/enemy/en_item.c: items and the enemies: some rob the player; what a robber had when it was destroyed for good lies about somewhere
   later. Also the weapons enemies hold in their hands. Up to 32 robbed items and 64 lost ones are remembered (EnemyManageData.item_data). */
#include "enemy.h"
#include "player.h"
#include "gamemain.h"                       /* ACTION_LEVEL_... */
#include "sg_utility.h"
#include "game_misc_item.h"

typedef struct {
    GameItem kind;                          /* 0 */
    u32 owner_id;                           /* 4 the robber's id */
} EnemyRobbedItemData;
typedef struct { GameItem kind; } EnemyLostItemData;
#define EN_ROBBED_ITEM_MAX 32
#define EN_LOST_ITEM_MAX 64
#define POSSESSION_MAX 10                   /* how many things the player can carry */
typedef struct {
    EnemyRobbedItemData robbed_item[EN_ROBBED_ITEM_MAX];    /* 000 */
    EnemyLostItemData lost_item[EN_LOST_ITEM_MAX];          /* 100 */
} EnemyItemData;                            /* 0x200 bytes */
typedef struct { GameItem item_kind; } EnemyItemWork;       /* the own data of an item's object */

static float rob_success_rate(int kind);
static void item_obj_destruct(sfObj *obj);

// XBOX 0x00067080 PC 0x00462e30
void EnemyItemInit(void)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    int i;
    EnemyRobbedItemData *pr;

    sgQzero(enemy_item, sizeof(EnemyItemData));
    pr = enemy_item->robbed_item;
    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++, pr++) pr->kind = ITEM_EMPTY;
    pr->kind = ITEM_EMPTY;                  /* already the first lost item */
}

int EnemyCanRobItem(int item_kind) { return rob_success_rate(item_kind) > 0.0f; }
// XBOX 0x000670c0 PC 0x00462e70
int EnemyIsItemWithModel(int item_kind) { return EnemyWeaponModelDataID(item_kind) != 0; }

/* what the enemy has robbed; ITEM_EMPTY: nothing */
// XBOX 0x000670e0 PC 0x00462e90
int EnemyMyItem(sfObj *obj)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    int i;
    u32 id = EnemyObjID(obj);
    EnemyRobbedItemData *p = enemy_item->robbed_item;

    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++, p++) {
        if (p->owner_id == id) return p->kind;
    }
    return ITEM_EMPTY;
}

/* 0: no room */
// XBOX 0x00067120 PC 0x00462ed0
int EnemyMyItemSet(sfObj *obj, int item)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    int i;
    EnemyRobbedItemData *p = enemy_item->robbed_item;

    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++, p++) {
        if (p->kind == ITEM_EMPTY) {
            p->kind = item;
            p->owner_id = EnemyObjID(obj);
            return 1;
        }
    }
    return 0;
}

/* it has it no longer */
// XBOX 0x00067160 PC 0x00462f10
void EnemyMyItemVanish(sfObj *obj)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    int i;
    u32 id = EnemyObjID(obj);
    EnemyRobbedItemData *p = enemy_item->robbed_item;

    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++, p++) {
        if (p->owner_id == id && p->kind != ITEM_EMPTY) {
            p->kind = ITEM_EMPTY;
            p->owner_id = 0;
        }
    }
}

/* 1: one more item can be robbed, and all that are robbed could still get lost */
// XBOX 0x000671a0 PC 0x00462f50
static int check_free(void)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    int i;
    int n;

    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++) {
        if (enemy_item->robbed_item[i].kind == ITEM_EMPTY) break;
    }
    if (i >= EN_ROBBED_ITEM_MAX) return 0;
    n = EN_ROBBED_ITEM_MAX;
    for (i = 0; i < EN_LOST_ITEM_MAX; i++) {
        if (enemy_item->lost_item[i].kind == ITEM_EMPTY) {
            n--;
            if (n <= 0) break;
        }
    }
    if (i >= EN_LOST_ITEM_MAX) return 0;
    return 1;
}

/* how likely it is that this thing is taken: 0 never, 1 surely; more so at the hardest level */
// XBOX 0x00067250 PC 0x00463080
static float rob_success_rate(int kind)
{
    float r = 0.0f;

    switch (kind) {
    case ITEM_IRON_PIPE:
    case ITEM_CUTTER_KNIFE:
        r = 1.0f / 3.0f;
        break;
    case ITEM_DRIVER: case ITEM_DRIVER_BROKEN: case ITEM_SPOON: case ITEM_SPOON_BROKEN: case ITEM_MID_MASHY: case ITEM_MID_MASHY_BROKEN:
    case ITEM_MASHY_IRON: case ITEM_MASHY_IRON_BROKEN: case ITEM_MASHY: case ITEM_MASHY_BROKEN: case ITEM_SPADE_MASHY:
    case ITEM_SPADE_MASHY_BROKEN: case ITEM_MASHY_NIBLICK: case ITEM_MASHY_NIBLICK_BROKEN: case ITEM_PITCHER: case ITEM_PITCHER_BROKEN:
    case ITEM_NIBLICK: case ITEM_NIBLICK_BROKEN: case ITEM_PITCHING_WEDGE: case ITEM_PITCHING_WEDGE_BROKEN: case ITEM_SAND_WEDGE:
    case ITEM_SAND_WEDGE_BROKEN: case ITEM_PUTTER: case ITEM_PUTTER_BROKEN:
        r = 0.5f;
        break;
    case ITEM_WINE_BOTTLE:
    case ITEM_WINE_BOTTLE_BROKEN:
    case ITEM_STUN_GUN:
    case ITEM_SPRAY:
        r = 0.1f;
        break;
    case ITEM_HOLY_CANDLE:
    case ITEM_RED_CHRISM:
    case ITEM_LOADS_PRAYER:
        r = 0.7f;
        break;
    }
    switch (EnemyActionLevelNow()) {
    case ACTION_LEVEL_BEGINNER: r *= 0.5f; break;
    case ACTION_LEVEL_EASY: r *= 0.8f; break;
    case ACTION_LEVEL_HARD: r *= 2.0f; break;
    }
    return r;
}

/* tries to take one of the player's things, but not the weapon in his hand. Gives what it is, or 0 */
// XBOX 0x00067780 PC 0x004635c0
int EnemyRobItem(sfObj *obj)
{
    int i;
    int j;
    int t;
    int pn;
    int prio[100];
    GameItem now_equip;
    GameItem kind;

    if (!check_free()) return 0;
    pn = 0;
    now_equip = miscItemmenuGetEquipWeaponKind();
    for (i = 0; i < POSSESSION_MAX; i++) {
        kind = GameItemPossessionKind(i);
        if (EnemyCanRobItem(kind) && kind != now_equip) {
            t = GameItemPossessionNumber(i);
            if (t == 0) t = 1;              /* never: only a gun can have 0, if it is empty, and guns are not robbed */
            for (j = 0; j < t; j++) prio[pn++] = i;
        }
    }
    if (!pn) return 0;
    for (i = 0; i < pn; i++) {
        j = (sgMathRandI() >> 8) % pn;
        t = prio[i];
        prio[i] = prio[j];
        prio[j] = t;
    }
    for (i = 0; i < pn; i++) {
        t = prio[i];
        kind = GameItemPossessionKind(t);
        if (sgMathRandF() < rob_success_rate(kind)) {
            if (!EnemyMyItemSet(obj, kind)) return 0;
            miscItemmenuRobItem(t);
            return kind;
        }
    }
    return 0;
}

/* all that has been robbed becomes lost, in any order, as long as there is room */
// XBOX 0x000678c0 PC 0x00463710
void EnemyRobbedItemAllLost(void)
{
    EnemyItemData *enemy_item = EnemyManageItemData();
    EnemyRobbedItemData *p = enemy_item->robbed_item;
    EnemyRobbedItemData *st[EN_ROBBED_ITEM_MAX];
    int n;
    int i;
    int j;

    n = 0;
    for (i = 0; i < EN_ROBBED_ITEM_MAX; i++, p++) {
        if (p->kind != ITEM_EMPTY) st[n++] = p;
    }
    if (!n) return;
    for (i = 0; i < n; i++) {
        j = ftoi(sgMathRandF() * itof(n));
        if (i != j) {
            p = st[i];
            st[i] = st[j];
            st[j] = p;
        }
    }
    for (i = 0; i < n; i++) {
        p = st[i];
        if (!EnemyLostItemSet(p->kind)) return;
        p->kind = ITEM_EMPTY;
        p->owner_id = 0;
    }
}

/* the enemy lets an item fall at pos. 0: there is no good floor for it, or no room. A brick only disappears (it breaks, it seems) */
// XBOX 0x00067320 PC 0x00463150
int EnemyLeftItemSet(int kind, float *pos, float *rot)
{
    sgVec4 tpos;
    int model_id;
    int tex_id;
    EnemyMeasureResult mres;
    _EventHitWork *ehit;

    if (kind == ITEM_BRICK) return 1;
    sgVectorCopy(tpos, pos);
    tpos[1] -= 4.0f;
    if (!EnemyCheckInMovableRange(tpos)) return 0;
    if (!EnemyMeasureFloor(&mres, tpos)) return 0;
    if (pos[1] + 400.0f < mres.pos[1]) return 0;
    if (EnemyClCheckTargetSpace(mres.pos, mres.normal, 60.0f, 1.0f) != EN_CL_SPACE_CAN_CATCH) return 0;
    model_id = EnemyItemModelDataID(kind);
    tex_id = EnemyItemTextureDataID(kind);
    ehit = GameGetItemEnforceSet(pos, EnemyQuatToAngle(rot), model_id, tex_id, kind);
    if (!ehit) return 0;
    GameGetItemEnforceSetLostItemFlag(ehit);
    GameGetItemEnforceSetQuat(ehit, rot);
    return 1;
}

/* the same with fewer questions */
// XBOX 0x00067420 PC 0x00463240
int EnemyLeftItemSetForce(int kind, float *pos, float *rot)
{
    sgVec4 tpos;
    int model_id;
    int tex_id;
    EnemyMeasureResult mres;
    _EventHitWork *ehit;

    if (kind == ITEM_BRICK) return 1;
    sgVectorCopy(tpos, pos);
    tpos[1] -= 4.0f;
    if (!EnemyMeasureFloor(&mres, tpos) || !EnemyMapPolygonIsExistence(mres.poly)) return 0;
    model_id = EnemyItemModelDataID(kind);
    tex_id = EnemyItemTextureDataID(kind);
    ehit = GameGetItemEnforceSet(pos, EnemyQuatToAngle(rot), model_id, tex_id, kind);
    if (!ehit) return 0;
    GameGetItemEnforceSetLostItemFlag(ehit);
    GameGetItemEnforceSetQuat(ehit, rot);
    return 1;
}

/* 0: no room */
// XBOX 0x000674f0 PC 0x00463300
int EnemyLostItemSet(int kind)
{
    EnemyItemData *enemy_item;
    int i;

    if (kind == ITEM_EMPTY || kind == ITEM_BRICK) return 1;
    enemy_item = EnemyManageItemData();
    for (i = 0; i < EN_LOST_ITEM_MAX; i++) {
        if (enemy_item->lost_item[i].kind == ITEM_EMPTY) {
            enemy_item->lost_item[i].kind = kind;
            return 1;
        }
    }
    return 0;
}

/* puts lost items, picked at random, on the scene's places for them */
// XBOX 0x00067540 PC 0x00463340
void EnemyLostItemReplace(void)
{
    EnemyItemData *enemy_item;
    int i;
    int j;
    int t;
    int pm;
    int im;
    int idx[EN_LOST_ITEM_MAX];
    sgVec4 pos;
    GameItem kind;
    int model_id;
    int tex_id;
    _EventHitWork *ehit;

    pm = EnemyGetLostItemPosNum();
    if (!pm) return;
    enemy_item = EnemyManageItemData();
    im = 0;
    for (i = 0; i < EN_LOST_ITEM_MAX; i++) {
        if (enemy_item->lost_item[i].kind != ITEM_EMPTY) idx[im++] = i;
    }
    if (!im) return;
    for (i = 0; i < im; i++) {
        j = sgMathRandI() % im;
        if (i != j) {
            t = idx[i];
            idx[i] = idx[j];
            idx[j] = t;
        }
    }
    j = 0;
    for (i = 0; i < pm; i++) {
        EnemyGetLostItemPos(i, pos);
        if (!GameGetItemEnforceCheckNearPos(pos, 60.0f)) {
            kind = enemy_item->lost_item[idx[j]].kind;
            model_id = EnemyItemModelDataID(kind);
            tex_id = EnemyItemTextureDataID(kind);
            ehit = GameGetItemEnforceSet(pos, sgMathRandFs() * PI, model_id, tex_id, kind);
            if (!ehit) break;
            GameGetItemEnforceSetLostItemFlag(ehit);
            enemy_item->lost_item[idx[j]].kind = ITEM_EMPTY;
            j++;
            if (j >= im) break;
        }
    }
}

/* a weapon to be held; 0: it has no model, or there is no room */
// XBOX 0x000679b0 PC 0x004637f0
sfObj *EnemyItemObjConstruct(int kind)
{
    sfObj *obj;
    sfCharacter *pc;
    EnemyItemWork *ew;
    void *modeldata;
    void *texdata;
    void *shadowdata;

    modeldata = EnemyWeaponModelDataAddress(kind);
    if (!modeldata) return 0;
    obj = EnemySubObjAllocate();
    if (!obj) return 0;
    if (!GameObjConstruct(obj, GAME_OBJ_TYPE_FIGURE)) {
        EnemySubObjDestruct(obj);
        return 0;
    }
    texdata = EnemyWeaponTextureDataAddress(kind);
    shadowdata = EnemyWeaponShadowDataAddress(kind);
    pc = EnemySubObjCharacterAllocate(obj);
    sfCharacterConstruct(pc, modeldata, texdata);
    sfCharacterSetShadowModel(pc, shadowdata);
    GameObjSetDestructor(obj, item_obj_destruct);
    ew = EnemySubObjWorkAllocate(obj, sizeof(EnemyItemWork));
    ew->item_kind = kind;
    return obj;
}

/* puts it into a hand; the candle is turned upright */
// XBOX 0x00067680 PC 0x00463490
void EnemyItemObjSetParentBone(sfObj *obj, sgBone *parent)
{
    sfCharacter *pc;
    EnemyItemWork *ew;
    sgVec4 trans;
    sgVec4 rot;

    if (!obj) return;
    ew = (EnemyItemWork *)obj->work_pt0;
    sgVectorClear(trans);
    sgVectorCopy(rot, sg_vector_unit_w);
    if (ew->item_kind == ITEM_HOLY_CANDLE) sgQuatFromAxisAngle(rot, sg_vector_unit_x, -(PI / 2.0f));
    pc = EnemySubObjCharacter(obj);
    sgBoneSetParent(&pc->root, parent);
    sgBoneSetLocalTrans(&pc->root, trans);
    sgBoneSetLocalRot(&pc->root, rot);
}

// XBOX 0x00067700 PC 0x00463540
static void item_obj_destruct(sfObj *obj)
{
    sfCharacter *pc;
    if (!GameObjGetExistence(obj)) return;
    pc = EnemySubObjCharacter(obj);
    sfCharacterDestruct(pc);
}

// XBOX 0x00067730 PC 0x00463570
void EnemyItemObjDestruct(sfObj *obj) { GameObjDestruct(obj); }
// XBOX 0x00067740 PC 0x00463580
void EnemyItemObjDraw(sfObj *obj) { if (obj) EnemyObjCharaDraw(obj); }
// XBOX 0x00067760 PC 0x004635a0
void EnemyItemObjHidden(sfObj *obj) { if (obj) EnemyObjCharaErase(obj); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
