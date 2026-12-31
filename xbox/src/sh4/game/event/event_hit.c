/* sh4/game/event/event_hit.c: the places where events wait for the player, one object each: things to look at, items, memos, doors. Items and
   memos also show their model. The scene's object table gives them (GameObjEventData); items that are put down during the game are made by
   game_get_item.c ("enforced" items) and end up here too.

   All places of the scene hang in one chain, evhit_handler. event_main.c goes through it in every frame and asks each whether it is there
   (EventExistenceSet) and whether the player is at it; those that wait for an item only when he uses that item. "Existence" is the first of the
   two answers: the object itself stays; only an enforced item's goes when it is taken (get_item.c). */
#include "game_event.h"
#include "camera_3ldk_work.h"

_EventHitHandler evhit_handler;

#define LEVEL_BIT(level)    (1 << (level))
#define LEVELS_UP_TO(level) ((2 << (level)) - 1)    /* the bits of this level and of all below it */

/* Does a thing with this level_id (LEVEL_BIT) lie there at the level that is played? The game has three levels, EASY to HARD; the bit of BEGINNER
   counts as EASY too. Of the sums only those of LEVELS_UP_TO are known */
// XBOX 0x000d2430 PC 0x004cf010
int EventLevelSetCheck(int level_id)
{
    if (level_id == LEVELS_UP_TO(ACTION_LEVEL_HARD)) return 1;
    if (level_id == LEVEL_BIT(ACTION_LEVEL_BEGINNER) && GameGetGameLevel() <= ACTION_LEVEL_EASY) return 1;
    if (level_id == LEVELS_UP_TO(ACTION_LEVEL_EASY) && GameGetGameLevel() <= ACTION_LEVEL_EASY) return 1;
    if (level_id == LEVELS_UP_TO(ACTION_LEVEL_NORMAL) && GameGetGameLevel() <= ACTION_LEVEL_NORMAL) return 1;
    /* this and the next can say nothing new */
    if (level_id == LEVELS_UP_TO(ACTION_LEVEL_HARD) && GameGetGameLevel() <= ACTION_LEVEL_HARD) return 1;
    if (level_id == LEVEL_BIT(ACTION_LEVEL_BEGINNER) && GameGetGameLevel() == ACTION_LEVEL_EASY) return 1;
    if (level_id == LEVEL_BIT(ACTION_LEVEL_EASY) && GameGetGameLevel() == ACTION_LEVEL_EASY) return 1;
    if (level_id == LEVEL_BIT(ACTION_LEVEL_NORMAL) && GameGetGameLevel() == ACTION_LEVEL_NORMAL) return 1;
    if (level_id == LEVEL_BIT(ACTION_LEVEL_HARD) && GameGetGameLevel() == ACTION_LEVEL_HARD) return 1;
    return 0;
}

/* words of the scene's table: see EventHitConstruct */
// XBOX 0x000d24b0 PC 0x004cf090
int EventHitGameobjTriggerItem(sfObj *obj) { return GameObjGetWorkEHit(obj)->dmy[OBJ_DMY_TRIGGER_ITEM].si; }
static __inline int EventHitGameobjFlagCheck(sfObj *obj) { return GameObjGetWorkEHit(obj)->dmy[OBJ_DMY_FLAG_CHECK].si; }
static __inline int EventHitGameobjFlagOffCheck(sfObj *obj) { return GameObjGetWorkEHit(obj)->dmy[OBJ_DMY_FLAG_OFF_CHECK].si; }

/* takes memory for a place and hangs it at the end of the chain */
static _EventHitWork *eventhit_get_work(sfObj *obj)
{
    _EventHitWork *evhit;

    evhit = (_EventHitWork *)sfObjWorkAllocate(obj, sizeof(_EventHitWork));
    obj->work_pt0 = (sfWork *)evhit;

    if (!evhit_handler.first_evhit) {
        evhit_handler.first_evhit = evhit;
        evhit->prev = 0;
    } else {
        evhit_handler.last_evhit->next = evhit;
        evhit->prev = evhit_handler.last_evhit;
    }
    evhit->next = 0;
    evhit_handler.last_evhit = evhit;
    return evhit;
}

static void eventhit_delete_work(_EventHitWork *evhit)
{
    _EventHitWork *prev = evhit->prev;
    _EventHitWork *next = evhit->next;

    if (evhit_handler.first_evhit == evhit) evhit_handler.first_evhit = next;
    if (evhit_handler.last_evhit == evhit) evhit_handler.last_evhit = prev;
    if (prev) prev->next = next;
    if (next) next->prev = prev;
}

// XBOX 0x000d24d0 PC 0x004cf0b0
void EventHitHandlerInit(void) { sgQzero(&evhit_handler, sizeof(evhit_handler)); }

/* What the scene's table gives (GameObjEventData; in brackets the words of scene_obj_data.h that fill it in):
     x, y, z, rot          where it is, and how an item is turned if it has no quaternion (POS, ROT)
     id1, id2              an item's model and texture; 0: the item's own, -1: nothing to see (MODEL, TEX)
     id3                   the item or memo (ITEM)
     id4                   in which game levels it is there, see EventLevelSetCheck; 0: in all (LEVEL)
     dmy[1] to dmy[6]      where and how the player must stand, and dmy[10] a function that is asked too (HIT...): game_objhit.c. The numbers have
                           names, OBJ_DMY_... in game_objs.h
     dmy[7]                an item's number in the scene; under it the game remembers that it was taken (ITEM_SERIAL)
     dmy[8], dmy[9]        the event flag that must be set (IF_FLAG), and the one that must not (IF_NOT_FLAG); 0: none
     dmy[12]               the event (EVENT); only an item can do without
     dmy[13]               the item the player must use here; 0: none (TRIGGER_ITEM)
     dmy[14] to dmy[17]    an item's rotation as a quaternion; all 0: none (QUAT)
   dmy[0] is written here: the _EnforceItemWork of an enforced item. The event's object gets a copy of all this (EventObjConstruct). */
// XBOX 0x000d28c0 PC 0x004cf4b0
void EventHitConstruct(sfObj *obj)
{
    GameObjEventData *info;
    sgVec4 trans;
    _EventHitWork *evhit;
    int model_id;
    int tex_id;
    _ObjHitData *hitdt;

    info = GameObjGetWorkEHit(obj);
    trans[0] = info->x;
    trans[1] = info->y;
    trans[2] = info->z;
    trans[3] = 1.0f;

    evhit = eventhit_get_work(obj);
    evhit->obj = obj;
    sgVectorCopy(evhit->pos, trans);
    evhit->item_character = 0;
    evhit->setlevel = info->id4 ? info->id4 : LEVELS_UP_TO(ACTION_LEVEL_HARD);
    evhit->evdriver = info->dmy[OBJ_DMY_EVENT].pt;

    if (GameObjGetType(obj) != GAME_OBJ_TYPE_ITEM && !evhit->evdriver) GameObjDestruct(obj);

    /* items and memos: the model */
    if (GameObjGetType(obj) == GAME_OBJ_TYPE_MEMOITEM || GameObjGetType(obj) == GAME_OBJ_TYPE_ITEM) {
        evhit->item_id = info->id3;
        if (evhit->item_id) {
            model_id = info->id1;
            tex_id = info->id2;
            if (model_id != -1 && tex_id != -1) {
                if (model_id == 0) model_id = GameGetItemParamModelId(evhit->item_id);
                if (tex_id == 0) tex_id = GameGetItemParamTexId(evhit->item_id);
                if (model_id && tex_id) {
                    sfCharacterConstruct((sfCharacter *)evhit->obj->work, sfFileArcGetAddress(model_id), sfFileArcGetAddress(tex_id));
                    evhit->item_character = (sfCharacter *)evhit->obj->work;

                    if (info->dmy[OBJ_DMY_QUAT].f != 0.0f || info->dmy[OBJ_DMY_QUAT + 1].f != 0.0f
                        || info->dmy[OBJ_DMY_QUAT + 2].f != 0.0f || info->dmy[OBJ_DMY_QUAT + 3].f != 0.0f) {
                        evhit->item_quat[0] = info->dmy[OBJ_DMY_QUAT].f;
                        evhit->item_quat[1] = info->dmy[OBJ_DMY_QUAT + 1].f;
                        evhit->item_quat[2] = info->dmy[OBJ_DMY_QUAT + 2].f;
                        evhit->item_quat[3] = info->dmy[OBJ_DMY_QUAT + 3].f;
                    } else {
                        sgQuatFromAxisAngle(evhit->item_quat, sg_vector_unit_y, info->rot);
                    }

                    sfCharacterSetTrans(evhit->item_character, evhit->pos);
                    sfCharacterSetRot(evhit->item_character, evhit->item_quat);
                }
            }
        }

        hitdt = (_ObjHitData *)obj->objhit_work;
        if (hitdt) {
            if (!hitdt->check_func) hitdt->check_func = ev_cmn_objhit_checkfunc_item;
        }
    }

    /* an item of the scene, or an enforced one: game_get_item.c sets enforce_itemset while it makes that */
    if (GameObjGetType(obj) == GAME_OBJ_TYPE_ITEM) {
        if (!evhit_handler.enforce_itemset) {
            evhit->item_serial_no = info->dmy[OBJ_DMY_ITEM_SERIAL].si;
            evhit->is_enforce_item = 0;
            evhit->enforce_item_work = 0;
            info->dmy[0].pt = 0;
        } else {
            evhit->item_serial_no = -1;
            evhit->is_enforce_item = 1;
            evhit->enforce_item_work = evhit_handler.lastconst_enforce_item;
            info->dmy[0].pt = evhit_handler.lastconst_enforce_item;
        }
        evhit_handler.lastconst_item = evhit;
    }

    EventExistenceSet(obj);
}

// XBOX 0x000d24e0 PC 0x004cf0c0
void EventHitDestruct(sfObj *obj)
{
    _EventHitWork *evhit = (_EventHitWork *)obj->work_pt0;
    if (evhit->item_character) sfCharacterDestruct(evhit->item_character);
    eventhit_delete_work(evhit);
    GameObjSetDestructor(obj, 0);
    GameObjDestruct(obj);
}

/* Is the thing there now? Returns 0 if a flag or the game level says no, if the item or the memo was taken, or if its event may not start now.
   Whether the player is near does not matter here. */
// XBOX 0x000d2540 PC 0x004cf120
int EventExistenceCheck(sfObj *obj)
{
    _EventHitWork *evhit;
    GameObjEventData *info;

    evhit = (_EventHitWork *)obj->work_pt0;
    info = GameObjGetWorkEHit(obj);
    if (!info) return 0;

    if (EventHitGameobjFlagCheck(obj) && !EVENT_FLAG_CHECK(EventHitGameobjFlagCheck(obj))) return 0;
    if (EventHitGameobjFlagOffCheck(obj) && EVENT_FLAG_CHECK(EventHitGameobjFlagOffCheck(obj))) return 0;
    if (!EventLevelSetCheck(evhit->setlevel)) return 0;

    if (GameObjGetType(obj) == GAME_OBJ_TYPE_ITEM) {
        if (!evhit->is_enforce_item) {
            if (evhit->item_id) {               /* what can be had only once is gone everywhere */
                if (!GameItemIsConsume(evhit->item_id) && GameItemFlagGet(evhit->item_id)) return 0;
            }
            /* 1: not taken yet; its name says the opposite */
            if (!GameGetItemCheckPutDisable(GameGetItemDiasableDataFlagPtr(), gamew.stage, gamew.scene, evhit->item_serial_no)) return 0;
        } else {
            if (EV_NO_POINTER(evhit->enforce_item_work)) return 0;
            if (!GameGetItemEnforceDataGetLive(evhit->enforce_item_work)) return 0;
        }
    }
    if (GameObjGetType(obj) == GAME_OBJ_TYPE_MEMOITEM) {
        if (EVENT_FLAG_CHECK(GameGetItemParamMemoFlag(evhit->item_id))) return 0;
    }

    if (!EV_NO_POINTER(evhit->evdriver)) {
        if (!EventTriggerCheckFlag(evhit->evdriver)) return 0;
        if (!EventTriggerCheckFunc(evhit->evdriver)) return 0;
    } else {
        if (GameObjGetType(obj) != GAME_OBJ_TYPE_ITEM) return 0;
    }
    return 1;
}

// XBOX 0x000d2720 PC 0x004cf300
void EventExistenceSet(sfObj *obj)
{
    GameObjRemoveExistence(obj);
    if (EventExistenceCheck(obj)) GameObjSetExistence(obj);
}

// XBOX 0x000d2750 PC 0x004cf330
void EventHitExec(sfObj *obj)
{
    _EventHitWork *evhit = (_EventHitWork *)obj->work_pt0;
    if (evhit->item_character) sfCharacterSetRot(evhit->item_character, evhit->item_quat);
}

// XBOX 0x000d2770 PC 0x004cf350
void EventHitDraw(sfObj *obj)
{
    _EventHitWork *evhit;

    if (!GameObjGetExistence(obj)) return;
    if (GameObjGetType(obj) == GAME_OBJ_TYPE_MEMOITEM || GameObjGetType(obj) == GAME_OBJ_TYPE_ITEM) {
        evhit = (_EventHitWork *)obj->work_pt0;
        if (evhit->item_character) {
            if (EventTriggerCheckFlag(evhit->evdriver) && EventTriggerCheckFunc(evhit->evdriver)) {
                sgVec4 s;
                sgAnime *anime;
                s[0] = GameGetItemParamSx(evhit->item_id);
                s[1] = GameGetItemParamSy(evhit->item_id);
                s[2] = GameGetItemParamSz(evhit->item_id);
                anime = evhit->item_character->anime;
                sgBoneSetLocalScale(sgAnimeBone(anime, 0), s);
                sfCharacterSetLightUpOn(evhit->item_character, 1);
                sfCharacterDraw(evhit->item_character);
            }
        }
    }
}

/* In the flat: tells the camera all things here that it may turn to and focus on (afobj_entry.c). */
// XBOX 0x000d2840 PC 0x004cf430
void EventHitAfSearchListAdd(void)
{
    _EventHitWork *evhit;
    sfObj *obj;

    for (evhit = evhit_handler.first_evhit; evhit; evhit = evhit->next) {
        obj = evhit->obj;
        if (!obj) continue;
        if (ObjHitType(obj) != OBJ_HIT_FOCUS) continue;
        if (!GameObjGetExistence(obj)) continue;
        if (ObjHitAttr(obj) & OBJ_HIT_ATTR_FRONT) {
            if (!ObjHitCheckFrontFocus(obj, RAD(7.5f))) continue;           /* he does not stand in front of it */
        }
        AfObjEntryAdd(obj);
    }
}

/* the entry of an enforced item in game_get_item.c's list; 0 for others */
// XBOX 0x000d28b0 PC 0x004cf4a0
_EnforceItemWork *EventHitEnforceItem(_EventHitWork *evhit)
{
    if (!evhit) return 0;
    return evhit->enforce_item_work;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
