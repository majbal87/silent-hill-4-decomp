/* sh4/game/room/rl00_fridge.c: the refrigerator of the living room, which can be opened and closed, and the ceiling fans of the flat.
   Scenes are told here by gamew.real_scene: each room of the flat has several numbers, one for each state the flat can be in. In 24 and 26 the
   refrigerator is part of the room. */
#include "game_room.h"
#include "game_event.h"
#include "sys_sound.h"

#define MODEL_FILE(arc, n) (0xf000f000 + (arc) + ((n) << 16))   /* file n of an archive */

static _FRIDGE_DATA rl00_fridge;

static int ev_frigde_open_trgchk(sfObj *obj);
static int ev_frigde_open_init(sfObj *obj);
static int ev_frigde_open_exec(sfObj *obj);
static int ev_frigde_close_trgchk(sfObj *obj);
static int ev_frigde_close_init(sfObj *obj);
static int ev_frigde_close_exec(sfObj *obj);
_EventDriver ev_frigde_open = { 0, ev_frigde_open_trgchk, ev_frigde_open_init, ev_frigde_open_exec };
_EventDriver ev_frigde_close = { 0, ev_frigde_close_trgchk, ev_frigde_close_init, ev_frigde_close_exec };

// PC 0x0054b810
int trgchk_fridge_is_open(sfObj *obj) { return RL00FridgeIsOpen(); }
int RL00FridgeIsOpen(void) { return rl00_fridge.open; }
void RL00FridgeSetOpen(void) { rl00_fridge.open = 1; }
void RL00FridgeSetClose(void) { rl00_fridge.open = 0; }

// PC 0x0054b090
void RL00FridgeModelConstruct(void)
{
    sgEMModelConstruct(&rl00_fridge.close_model);
    sgEMModelConstruct(&rl00_fridge.open_model);
    switch (gamew.real_scene) {
    case 1:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x22, 7)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x22, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x22, 8)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x22, 1)));
        break;
    case 8:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x29, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x29, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x29, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x29, 1)));
        break;
    case 15:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x30, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x30, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x30, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x30, 1)));
        break;
    case 20:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x35, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x35, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x35, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x35, 1)));
        break;
    case 22:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x38, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x38, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x38, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x38, 1)));
        break;
    case 29:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x3f, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(MODEL_FILE(0x3f, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x3f, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(MODEL_FILE(0x3f, 1)));
        break;
    }
    sgEMModelSetGlobalTexture(&rl00_fridge.close_model, sfFileArcGetAddress(FLAT_GTEX));
    sgEMModelSetGlobalTexture(&rl00_fridge.open_model, sfFileArcGetAddress(FLAT_GTEX));
}

// PC 0x0054b2f0
void RL00FridgeModelDraw(void)
{
    if (rl00_fridge.open) sgEMRenderDraw(&rl00_fridge.open_model);
    else sgEMRenderDraw(&rl00_fridge.close_model);
}

// PC 0x0054b320
void RL00FridgeConstruct(sfObj *obj)
{
    if (gamew.real_scene == 24 || gamew.real_scene == 26) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    RL00FridgeSetClose();
    RL00FridgeModelConstruct();
}

void RL00FridgeDestruct(sfObj *obj) {}
void RL00FridgeExec(sfObj *obj) {}

// PC 0x0054b360
void RL00FridgeDraw(sfObj *obj)
{
    if (pcNoEffects) return;
    RL00FridgeModelDraw();
}

/* ---------------------------------------------------------------- opening and closing: the picture goes dark, the model is changed, the picture
   comes back */

// PC 0x0054b390
static int ev_frigde_open_trgchk(sfObj *obj)
{
    _ObjHitData hitdt;

    if (gamew.real_scene == 24 || gamew.real_scene == 26) return 0;
    hitdt.type = OBJ_HIT_CUBE;
    hitdt.attr = 0;
    hitdt.rot = 0.0f;
    hitdt.check_func = 0;
    hitdt.pos[0] = 810.467f;
    hitdt.pos[1] = -10.426f;
    hitdt.pos[2] = 520.224f;
    hitdt.u.cb.w = 309.0f;
    hitdt.u.cb.h = 95.0f;
    hitdt.u.cb.d = 454.0f;
    if (!ObjHitPlayerHitCheckHitdt(&hitdt)) return 0;
    return rl00_fridge.open == 0;
}

// PC 0x0054b420
static int ev_frigde_open_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(inst, 1);
    sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
    gamew.door_move_disable = 1;
    return 1;
}

// PC 0x0054b470
static int ev_frigde_open_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case 0:
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case 1:
        sfSeCallEx(SE_FRIDGE_3LDK_OPEN, 1.0f, 0.0f, 0, 1);
        RL00FridgeSetOpen();
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        obj->step++;
        break;
    case 2:
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step++;
            ret = 1;
        }
        break;
    }
    return ret;
}

// PC 0x0054b500
static int ev_frigde_close_trgchk(sfObj *obj)
{
    if (gamew.real_scene == 24 || gamew.real_scene == 26) return 0;
    return rl00_fridge.open;
}

// PC 0x0054b520
static int ev_frigde_close_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(inst, 1);
    sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
    return 1;
}

// PC 0x0054b560
static int ev_frigde_close_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case 0:
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case 1:
        sfSeCallEx(SE_FRIDGE_3LDK_CLOSE, 1.0f, 0.0f, 0, 1);
        RL00FridgeSetClose();
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        obj->step++;
        break;
    case 2:
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.door_move_disable = 0;
            obj->step++;
            ret = 1;
        }
        break;
    }
    return ret;
}

/* ---------------------------------------------------------------- the ceiling fans: of the living room and of the bedroom */

typedef struct { sfCharacter chr; } _FanWork;

// PC 0x0054b600
void FanConstruct(sfObj *obj)
{
    _FanWork *wk;
    sgAnime *anm;

    wk = (_FanWork *)sfObjWorkAllocateAlign16(obj, sizeof(_FanWork));
    obj->work_pt0 = (sfWork *)wk;
    switch (gamew.real_scene) {
    case 1:
    case 8:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x18, 5)), sfFileArcGetAddress(MODEL_FILE(0x18, 6)));
        break;
    case 15:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x18, 7)), sfFileArcGetAddress(MODEL_FILE(0x18, 8)));
        break;
    case 20:
    case 26:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x17, 17)), sfFileArcGetAddress(MODEL_FILE(0x17, 18)));
        break;
    default:
        GameObjDestruct(obj);
        return;
    }
    anm = sfCharacterAnime(&wk->chr);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(MODEL_FILE(0x17, 19)));
    GameObjEntryCharacter(obj, &wk->chr);
}

void FanDestruct(sfObj *obj) { sfCharacterDestruct(&((_FanWork *)obj->work_pt0)->chr); }

// PC 0x0054b6f0
void FanExec(sfObj *obj)
{
    _FanWork *wk = (_FanWork *)obj->work_pt0;
    sgAnime *anm = sfCharacterAnime(&wk->chr);
    sgAnimeProcess(anm);
}

void FanDraw(sfObj *obj) {}

// PC 0x0054b710
void FanRL01Construct(sfObj *obj)
{
    _FanWork *wk;
    sgAnime *anm;

    wk = (_FanWork *)sfObjWorkAllocateAlign16(obj, sizeof(_FanWork));
    obj->work_pt0 = (sfWork *)wk;
    switch (gamew.real_scene) {
    case 2:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x1b, 2)), sfFileArcGetAddress(MODEL_FILE(0x1b, 3)));
        break;
    case 9:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x1b, 4)), sfFileArcGetAddress(MODEL_FILE(0x1b, 5)));
        break;
    case 16:
    case 30:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(MODEL_FILE(0x1a, 0)), sfFileArcGetAddress(MODEL_FILE(0x1a, 1)));
        break;
    default:
        GameObjDestruct(obj);
        return;
    }
    anm = sfCharacterAnime(&wk->chr);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(MODEL_FILE(0x1a, 2)));
    GameObjEntryCharacter(obj, &wk->chr);
}
