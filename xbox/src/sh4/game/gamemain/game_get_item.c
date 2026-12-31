/* sh4/game/gamemain/game_get_item.c: which items lie in the scenes. There are two kinds, and both lists go into the saved game:

   - The items of a scene's own table (scene_obj_data_*.c). For each there is one bit, by stage, scene and serial number: set, it does not lie there.
     Taking the item sets it (get_item.c), and game_misc.c uses it for items that are there only under some condition.
   - "Enforced" items, which are put down while the game runs: what an enemy drops or has lost (enemy/en_item.c), and the place where Henry can pull a
     sword of obedience out of a ghost (player_sword.c). They have a place among 32, with all that is needed to make them again when he comes back.

   Either way the object is one of event_hit.c, which waits for the player to come and take it. */
#include "gamemain.h"
#include "game_event.h"

static _EnforceItemData enforce_item_data;
static _ObjHitData *enforce_hitdt;              /* from where the next enforced item can be taken; 0: as usual */
static _PutItemDisableData disable_put_item;

/* _EnforceItemWork.use */
#define ENFORCE_FREE    0
#define ENFORCE_STAYS   1                       /* as it is made. In the game only the swords stay so */
#define ENFORCE_DROPPED 2                       /* from an enemy: it lies there like the others, until GameGetItemReplaceLostItem collects it */

// XBOX 0x000f6ee0 PC 0x004f42c0
void GemaGetItemAllInit(void)
{
    GameGetItemDiasableDataReset();
    GameGetItemEnforceDataReset();
}

// XBOX 0x000f66b0 PC 0x004f3a90
void GameGetItemSetPutDisable(unsigned char *buff, int stage, int scene, int serial)
{
    if (stage >= PUT_ITEM_STAGE_MAX || scene >= PUT_ITEM_SCENE_MAX || serial >= PUT_ITEM_SERIAL_MAX) return;
    buff[(stage * PUT_ITEM_SCENE_MAX + scene) * (PUT_ITEM_SERIAL_MAX / 8) + serial / 8] |= 1 << serial % 8;
}

// XBOX 0x000f6700 PC 0x004f3ae0
void GameGetItemSetPutEnable(unsigned char *buff, int stage, int scene, int serial)
{
    if (stage >= PUT_ITEM_STAGE_MAX || scene >= PUT_ITEM_SCENE_MAX || serial >= PUT_ITEM_SERIAL_MAX) return;
    buff[(stage * PUT_ITEM_SCENE_MAX + scene) * (PUT_ITEM_SERIAL_MAX / 8) + serial / 8] &= ~(1 << serial % 8);
}

/* Returns 1 if the item does lie there, against the function's name. */
// XBOX 0x000f6750 PC 0x004f3b30
int GameGetItemCheckPutDisable(unsigned char *buff, int stage, int scene, int serial)
{
    if (stage >= PUT_ITEM_STAGE_MAX || scene >= PUT_ITEM_SCENE_MAX || serial >= PUT_ITEM_SERIAL_MAX) return 0;
    return !(buff[(stage * PUT_ITEM_SCENE_MAX + scene) * (PUT_ITEM_SERIAL_MAX / 8) + serial / 8] & 1 << serial % 8);
}

void GameGetItemDiasableDataReset(void) { sgQzero(GameGetItemDiasableDataPtr(), sizeof(_PutItemDisableData)); }

// XBOX 0x000f6e20 PC 0x004f4200
void GameGetItemDiasableDataLoad(_PutItemDisableData *addr) { memcpy(GameGetItemDiasableDataPtr(), addr, sizeof(_PutItemDisableData)); }

// XBOX 0x000f6e40 PC 0x004f4220
void GameGetItemDiasableDataSave(_PutItemDisableData *addr) { memcpy(addr, GameGetItemDiasableDataPtr(), sizeof(_PutItemDisableData)); }

// XBOX 0x000f67b0 PC 0x004f3b90
_PutItemDisableData *GameGetItemDiasableDataPtr(void) { return &disable_put_item; }

// XBOX 0x000f67b0 PC 0x004f3b90
unsigned char *GameGetItemDiasableDataFlagPtr(void) { return GameGetItemDiasableDataPtr()->flag; }

/* Gives an enforced item a place among the 32 and writes down all that is needed to make it again. Returns 0 if none is free; the callers do not
   reckon with that, see GameGetItemEnforceSet. no is always 0, and nobody reads it. */
// XBOX 0x000f67c0 PC 0x004f3ba0
static _EnforceItemWork *getitem_enforceitem_regist_sub(GameObjSetData *objdata, int no)
{
    int i;

    for (i = 0; i < ENFORCE_ITEM_MAX; i++) {
        if (!enforce_item_data.item_work[i].use) {
            /* BUG (original): the size should be that of the whole place, but only the first byte is cleared. finisher and val keep what the last
               item left there. It does no harm: both are asked for only where the item is a sword, and a new sword sets them. */
            memset(&enforce_item_data.item_work[i], 0, 1);
            enforce_item_data.item_work[i].use = ENFORCE_STAYS;
            enforce_item_data.item_work[i].live = 1;
            enforce_item_data.item_work[i].no = no;
            enforce_item_data.item_work[i].stage = gamew.stage;
            enforce_item_data.item_work[i].scene = gamew.scene;
            enforce_item_data.item_work[i].type = objdata->type;
            enforce_item_data.item_work[i].p[0] = objdata->x;
            enforce_item_data.item_work[i].p[1] = objdata->y;
            enforce_item_data.item_work[i].p[2] = objdata->z;
            sgQuatFromAxisAngle(enforce_item_data.item_work[i].quat, sg_vector_unit_y, objdata->rot);
            enforce_item_data.item_work[i].model_id = objdata->id1;
            enforce_item_data.item_work[i].tex_id = objdata->id2;
            enforce_item_data.item_work[i].item_id = objdata->id3;
            enforce_item_data.item_work[i].level = objdata->id4;

            sgVector3Copy(enforce_item_data.item_work[i].hitdt.pos, enforce_item_data.item_work[i].p);
            enforce_item_data.item_work[i].hitdt.type = objdata->dmy[OBJ_DMY_HIT_TYPE].si;
            enforce_item_data.item_work[i].hitdt.attr = objdata->dmy[OBJ_DMY_HIT_ATTR].ui;
            enforce_item_data.item_work[i].hitdt.rot = objdata->dmy[OBJ_DMY_HIT_ROT].f;
            if (!(enforce_item_data.item_work[i].hitdt.attr & OBJ_HIT_ATTR_ITEM_SIZE)) {
                if (enforce_item_data.item_work[i].hitdt.type == OBJ_HIT_CYLINDER) {
                    enforce_item_data.item_work[i].hitdt.u.cl.r = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
                    enforce_item_data.item_work[i].hitdt.u.cl.h = objdata->dmy[OBJ_DMY_HIT_SIZE + 1].f;
                } else if (enforce_item_data.item_work[i].hitdt.type == OBJ_HIT_CUBE) {
                    enforce_item_data.item_work[i].hitdt.u.cb.w = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
                    enforce_item_data.item_work[i].hitdt.u.cb.h = objdata->dmy[OBJ_DMY_HIT_SIZE + 1].f;
                    enforce_item_data.item_work[i].hitdt.u.cb.d = objdata->dmy[OBJ_DMY_HIT_SIZE + 2].f;
                } else if (enforce_item_data.item_work[i].hitdt.type == OBJ_HIT_SPHERE) {
                    enforce_item_data.item_work[i].hitdt.u.sp.r = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
                }
            }
            return &enforce_item_data.item_work[i];
        }
    }
    return 0;
}

static _EnforceItemWork *getitem_enforceitem_regist(GameObjSetData *objdata) { return getitem_enforceitem_regist_sub(objdata, 0); }

// XBOX 0x000f6920 PC 0x004f3d10
void GameGetItemEnforceDataDelete(_EnforceItemWork *eitem)
{
    eitem->use = ENFORCE_FREE;
    eitem->live = 0;
}

// XBOX 0x00031b40 PC 0x004f3d20
int GameGetItemEnforceDataGetLive(_EnforceItemWork *eitem) { return eitem->live; }

_EnforceItemData *GameGetItemEnforceDataPtr(void) { return &enforce_item_data; }

void GameGetItemEnforceDataReset(void) { sgQzero(GameGetItemEnforceDataPtr(), sizeof(_EnforceItemData)); }

// XBOX 0x000f6930 PC 0x004f3d30
void GameGetItemEnforceDataLoad(_EnforceItemData *addr) { memcpy(GameGetItemEnforceDataPtr(), addr, sizeof(_EnforceItemData)); }

// XBOX 0x000f6950 PC 0x004f3d50
void GameGetItemEnforceDataSave(_EnforceItemData *addr) { memcpy(addr, GameGetItemEnforceDataPtr(), sizeof(_EnforceItemData)); }

/* Makes the object of an enforced item again, when its scene begins. Returns 0 if that failed. */
// XBOX 0x000f6970 PC 0x004f3d70
static _EventHitWork *getitem_enforceitem_set_by_work(_EnforceItemWork *eitem)
{
    GameObjSetData objdata;
    sfObj *obj;

    sgQzero(&objdata, sizeof(objdata));
    objdata.type = GAME_OBJ_TYPE_ITEM;
    objdata.func = EventHitExec;
    objdata.cnst = EventHitConstruct;
    objdata.dest = EventHitDestruct;
    objdata.rend = EventHitDraw;
    objdata.x = eitem->p[0];
    objdata.y = eitem->p[1];
    objdata.z = eitem->p[2];
    objdata.rot = 0.0f;
    objdata.id1 = eitem->model_id;
    objdata.id2 = eitem->tex_id;
    objdata.id3 = eitem->item_id;
    objdata.id4 = eitem->level;
    objdata.dmy[0].si = 0;

    objdata.dmy[OBJ_DMY_HIT_TYPE].si = eitem->hitdt.type;
    if (eitem->hitdt.type == OBJ_HIT_CYLINDER) {
        objdata.dmy[OBJ_DMY_HIT_SIZE].f = eitem->hitdt.u.cl.r;
        objdata.dmy[OBJ_DMY_HIT_SIZE + 1].f = eitem->hitdt.u.cl.h;
    } else if (eitem->hitdt.type == OBJ_HIT_CUBE) {
        objdata.dmy[OBJ_DMY_HIT_SIZE].f = eitem->hitdt.u.cb.w;
        objdata.dmy[OBJ_DMY_HIT_SIZE + 1].f = eitem->hitdt.u.cb.h;
        objdata.dmy[OBJ_DMY_HIT_SIZE + 2].f = eitem->hitdt.u.cb.d;
    } else if (eitem->hitdt.type == OBJ_HIT_SPHERE) {
        objdata.dmy[OBJ_DMY_HIT_SIZE].f = eitem->hitdt.u.sp.r;
    }
    objdata.dmy[OBJ_DMY_HIT_ATTR].ui = eitem->hitdt.attr;
    objdata.dmy[OBJ_DMY_HIT_ROT].f = eitem->hitdt.rot;

    /* EventHitConstruct finds the item's place in the handler, and leaves the new object there */
    evhit_handler.lastconst_enforce_item = eitem;
    evhit_handler.enforce_itemset = 1;
    obj = GameObjAdd(&objdata, gamew.scene);
    evhit_handler.enforce_itemset = 0;
    if (!obj) {
        evhit_handler.lastconst_enforce_item = 0;
        return 0;
    }
    return evhit_handler.lastconst_item;
}

/* The same as GameGetItemEnforceSet, with a place of its own from which the item can be taken. */
_EventHitWork *GameGetItemEnforceSetWithObjHit(float *p, float rot, int model_id, int tex_id, int item_id, _ObjHitData *hitdt)
{
    _EventHitWork *item;

    enforce_hitdt = hitdt;
    item = GameGetItemEnforceSet(p, rot, model_id, tex_id, item_id);
    enforce_hitdt = 0;
    return item;
}

/* Puts an item into the scene that runs, at p. model_id and tex_id: 0: the item's own, -1: nothing is to be seen. Returns 0 if it could not be made.

   BUG (original): if all 32 places are taken, the object is made without one, and it is returned all the same. Every caller then writes into the
   missing place (GameGetItemEnforceSetLostItemFlag, FinisherGetEventEnforceSet), which would end the program. */
// XBOX 0x000f6ac0 PC 0x004f3e90
_EventHitWork *GameGetItemEnforceSet(float *p, float rot, int model_id, int tex_id, int item_id)
{
    GameObjSetData objdata;
    sfObj *obj;

    sgQzero(&objdata, sizeof(objdata));
    objdata.type = GAME_OBJ_TYPE_ITEM;
    objdata.func = EventHitExec;
    objdata.cnst = EventHitConstruct;
    objdata.dest = EventHitDestruct;
    objdata.rend = EventHitDraw;
    objdata.x = p[0];
    objdata.y = p[1];
    objdata.z = p[2];
    objdata.rot = rot;
    objdata.id1 = model_id;
    objdata.id2 = tex_id;
    objdata.id3 = item_id;
    objdata.id4 = 15;                           /* in all game levels (EventLevelSetCheck) */
    objdata.dmy[0].si = 0;

    if (enforce_hitdt) {
        objdata.dmy[OBJ_DMY_HIT_TYPE].si = enforce_hitdt->type;
        objdata.dmy[OBJ_DMY_HIT_ATTR].ui = enforce_hitdt->attr;
        memcpy(&objdata.dmy[OBJ_DMY_HIT_SIZE], &enforce_hitdt->u, sizeof(enforce_hitdt->u));
    } else {
        objdata.dmy[OBJ_DMY_HIT_TYPE].si = OBJ_HIT_CYLINDER;
        objdata.dmy[OBJ_DMY_HIT_ATTR].ui |= OBJ_HIT_ATTR_RANGE | OBJ_HIT_ATTR_BUTTON | OBJ_HIT_ATTR_ITEM_SIZE;
    }

    evhit_handler.lastconst_enforce_item = getitem_enforceitem_regist(&objdata);
    evhit_handler.enforce_itemset = 1;
    obj = GameObjAdd(&objdata, gamew.scene);
    evhit_handler.enforce_itemset = 0;
    if (!obj) {
        GameGetItemEnforceDataDelete(evhit_handler.lastconst_enforce_item);
        evhit_handler.lastconst_enforce_item = 0;
        return 0;
    }
    return evhit_handler.lastconst_item;
}

/* Turns the item, now and whenever it is made again. */
// XBOX 0x000f6c10 PC 0x004f3fd0
void GameGetItemEnforceSetQuat(_EventHitWork *item, float *quat)
{
    _EnforceItemWork *enforce = item->enforce_item_work;
    sgQuatCopy(item->item_quat, quat);
    sgQuatCopy(enforce->quat, quat);
}

/* Returns the enforced item nearest to p, 0 if there is none within range. It does not look at the scene: items of other scenes count too. */
// XBOX 0x000f6c40 PC 0x004f4000
_EnforceItemWork *GameGetItemEnforceCheckNearPos(float *p, float range)
{
    int i;
    sgVec4 v;
    float d;
    float dm;
    _EnforceItemWork *w = 0;

    dm = range;
    for (i = 0; i < ENFORCE_ITEM_MAX; i++) {
        if (enforce_item_data.item_work[i].use && enforce_item_data.item_work[i].live) {
            sgVector3Sub(v, p, enforce_item_data.item_work[i].p);
            d = sgVector3Length(v);
            if (d < dm) {
                dm = d;
                w = &enforce_item_data.item_work[i];
            }
        }
    }
    return w;
}

/* A scene begins: makes the enforced items that lie in it. */
// XBOX 0x000f6cc0 PC 0x004f40b0
void GameGetItemEnforceSetSceneInit(void)
{
    _EventHitWork *work;
    int i;
    _EnforceItemWork *eitem;

    for (i = 0; i < ENFORCE_ITEM_MAX; i++) {
        eitem = &enforce_item_data.item_work[i];
        if ((eitem->use == ENFORCE_STAYS || eitem->use == ENFORCE_DROPPED) && eitem->live && eitem->stage == gamew.stage
            && eitem->scene == gamew.scene) {
            work = getitem_enforceitem_set_by_work(eitem);
            if (work) GameGetItemEnforceSetQuat(work, eitem->quat);
        }
    }
}

/* The item comes from an enemy: if Henry does not take it, it is collected when he is back in the flat. */
// XBOX 0x000f6d30 PC 0x004f4120
void GameGetItemEnforceSetLostItemFlag(_EventHitWork *item) { item->enforce_item_work->use = ENFORCE_DROPPED; }

/* Called when the flat or the tunnel begins. What enemies dropped and Henry left lying goes into their list of lost items, as far as there is room,
   and so does what they still have of his. From that list EnemyLostItemReplace puts things down again, but only in two scenes of the building world
   (en_stage_building.c). */
// XBOX 0x000f6d40 PC 0x004f4130
void GameGetItemReplaceLostItem(void)
{
    int i;
    _EnforceItemWork *eitem;

    for (i = 0; i < ENFORCE_ITEM_MAX; i++) {
        eitem = &enforce_item_data.item_work[i];
        if (eitem->use == ENFORCE_DROPPED) {
            if (!EnemyLostItemSet(eitem->item_id)) break;
            GameGetItemEnforceDataDelete(eitem);
        }
    }
    EnemyRobbedItemAllLost();
}

/* A number that goes with the item: for a sword, which ghost it is in. There is only one, so idx is always taken as 0. */
void GameGetItemEnforceSetVal(_EnforceItemWork *enforce, int idx, int val)
{
    if (idx < 0 || idx > 0) idx = 0;
    if (enforce) enforce->val[idx] = val;
}

// XBOX 0x000f6d80 PC 0x004f4170
int GameGetItemEnforceVal(_EnforceItemWork *enforce, int idx)
{
    if (idx < 0 || idx > 0) idx = 0;
    if (!enforce) return 0;
    return enforce->val[idx];
}

/* ---------------------------------------------------------------- the swords of obedience ("finishers") that are stuck in a ghost */

/* Makes the place where Henry can pull a sword out of the ghost with this id. Nothing is to be seen of it: the sword itself is an object of
   player_sword.c. The return value, 0 if it failed, is not used; the BUG above GameGetItemEnforceSet strikes here before that. */
// XBOX 0x000f6e60 PC 0x004f4240
int FinisherGetEventEnforceSet(float *p, int id)
{
    _ObjHitData hitdt;
    _EventHitWork *evhit;
    _EnforceItemWork *enforce;

    hitdt.type = OBJ_HIT_CYLINDER;
    hitdt.u.cl.r = METER(1.0f);
    hitdt.u.cl.h = METER(0.5f);
    hitdt.attr = OBJ_HIT_ATTR_RANGE | OBJ_HIT_ATTR_BUTTON;
    evhit = GameGetItemEnforceSetWithObjHit(p, 0.0f, -1, -1, ITEM_FINISHER, &hitdt);
    enforce = EventHitEnforceItem(evhit);
    GameGetItemEnforceSetVal(enforce, 0, id);
    enforce->finisher = 1;
    return evhit != 0;
}

/* The ghost and its sword go to another scene of the stage (PlayerSwordMoveScene), and the place goes with them. If move_flag is set, move is added
   to it. */
// XBOX 0x000f6da0 PC 0x004f4190
void FinisherGetEventMoveScene(int id, int old_scene, int new_scene, int move_flag, float *move)
{
    int now_stage = gamew.stage;
    int i;
    _EnforceItemWork *eitem;

    for (i = 0; i < ENFORCE_ITEM_MAX; i++) {
        eitem = &enforce_item_data.item_work[i];
        if (eitem->use == ENFORCE_STAYS && eitem->live && eitem->stage == now_stage && eitem->scene == old_scene && eitem->finisher
            && id == GameGetItemEnforceVal(eitem, 0)) {
            eitem->scene = new_scene;
            if (move_flag) sgVectorAdd(eitem->p, eitem->p, move);
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
