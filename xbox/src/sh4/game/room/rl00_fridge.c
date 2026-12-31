/* sh4/game/room/rl00_fridge.c: the refrigerator of the living room, which can be opened and closed, and the ceiling fans of the flat.
   Scenes are told here by gamew.real_scene: each room of the flat has several numbers, one for each state the flat can be in (RL_MAP_... in
   gamemain.h). In RL_MAP_LIVING_PROLOGUE and ..._ENDING the refrigerator is part of the room. */
#define NO_PC_FLOATS                    /* XBOX: ev_frigde_open (0x3235a4) stands without sh4.h's three numbers before it */
#include "game_room.h"
#include "game_event.h"
#include "sys_sound.h"

/* The refrigerator's models lie in the archive of the room's map. */

/* the steps of both events, ev_frigde_open_exec and ev_frigde_close_exec */
#define FRIDGE_STEP_DARKEN      0               /* until the picture is dark */
#define FRIDGE_STEP_CHANGE      1
#define FRIDGE_STEP_LIGHTEN     2               /* until it is back */

static _FRIDGE_DATA rl00_fridge;

static int ev_frigde_open_trgchk(sfObj *obj);
static int ev_frigde_open_init(sfObj *obj);
static int ev_frigde_open_exec(sfObj *obj);
static int ev_frigde_close_trgchk(sfObj *obj);
static int ev_frigde_close_init(sfObj *obj);
static int ev_frigde_close_exec(sfObj *obj);
_EventDriver ev_frigde_open = { 0, ev_frigde_open_trgchk, ev_frigde_open_init, ev_frigde_open_exec };
_EventDriver ev_frigde_close = { 0, ev_frigde_close_trgchk, ev_frigde_close_init, ev_frigde_close_exec };

// XBOX 0x00149120 PC 0x0054b810
int trgchk_fridge_is_open(sfObj *obj) { return RL00FridgeIsOpen(); }
int RL00FridgeIsOpen(void) { return rl00_fridge.open; }
void RL00FridgeSetOpen(void) { rl00_fridge.open = 1; }
void RL00FridgeSetClose(void) { rl00_fridge.open = 0; }

// XBOX 0x00149130 PC 0x0054b090
void RL00FridgeModelConstruct(void)
{
    sgEMModelConstruct(&rl00_fridge.close_model);
    sgEMModelConstruct(&rl00_fridge.open_model);
    switch (gamew.real_scene) {
    case RL_MAP_LIVING_DAYTIME:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00A, 7)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00A, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00A, 8)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00A, 1)));
        break;
    case RL_MAP_LIVING_STRAIGHT:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00B, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00B, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00B, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00B, 1)));
        break;
    case RL_MAP_LIVING_EVENING:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00C, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00C, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00C, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00C, 1)));
        break;
    case RL_MAP_LIVING_NIGHT:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00D, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00D, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00D, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00D, 1)));
        break;
    case RL_MAP_LIVING_NOISE:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00E, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00E, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00E, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00E, 1)));
        break;
    case RL_MAP_LIVING_DOOR_OPEN:
        sgEMModelSetModelData(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00H, 5)));
        sgEMModelSetTexture(&rl00_fridge.close_model, sfFileArcGetAddress(ARC(FILE_RL00H, 1)));
        sgEMModelSetModelData(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00H, 6)));
        sgEMModelSetTexture(&rl00_fridge.open_model, sfFileArcGetAddress(ARC(FILE_RL00H, 1)));
        break;
    }
    sgEMModelSetGlobalTexture(&rl00_fridge.close_model, sfFileArcGetAddress(FLAT_GTEX));
    sgEMModelSetGlobalTexture(&rl00_fridge.open_model, sfFileArcGetAddress(FLAT_GTEX));
}

// XBOX 0x00149390 PC 0x0054b2f0
void RL00FridgeModelDraw(void)
{
    if (rl00_fridge.open) sgEMRenderDraw(&rl00_fridge.open_model);
    else sgEMRenderDraw(&rl00_fridge.close_model);
}

// XBOX 0x001493c0 PC 0x0054b320
void RL00FridgeConstruct(sfObj *obj)
{
    if (gamew.real_scene == RL_MAP_LIVING_ENDING || gamew.real_scene == RL_MAP_LIVING_PROLOGUE) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    RL00FridgeSetClose();
    RL00FridgeModelConstruct();
}

void RL00FridgeDestruct(sfObj *obj) {}
void RL00FridgeExec(sfObj *obj) {}

// XBOX 0x00149400 PC 0x0054b360
void RL00FridgeDraw(sfObj *obj)
{
    if (pcNoEffects) return;
    RL00FridgeModelDraw();
}

/* ---------------------------------------------------------------- opening and closing: the picture goes dark, the model is changed, the picture
   comes back */

// XBOX 0x00149430 PC 0x0054b390
static int ev_frigde_open_trgchk(sfObj *obj)
{
    _ObjHitData hitdt;

    if (gamew.real_scene == RL_MAP_LIVING_ENDING || gamew.real_scene == RL_MAP_LIVING_PROLOGUE) return 0;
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

// XBOX 0x001494f0 PC 0x0054b420
static int ev_frigde_open_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(inst, 1);
    sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
    gamew.door_move_disable = 1;
    return 1;
}

// XBOX 0x00149540 PC 0x0054b470
static int ev_frigde_open_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case FRIDGE_STEP_DARKEN:
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case FRIDGE_STEP_CHANGE:
        sfSeCallEx(SE_FRIDGE_3LDK_OPEN, 1.0f, 0.0f, 0, 1);
        RL00FridgeSetOpen();
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        obj->step++;
        break;
    case FRIDGE_STEP_LIGHTEN:
        if (sfFilterAutoFadeCheckEnd()) {
            obj->step++;
            ret = 1;
        }
        break;
    }
    return ret;
}

// XBOX 0x001495d0 PC 0x0054b500
static int ev_frigde_close_trgchk(sfObj *obj)
{
    if (gamew.real_scene == RL_MAP_LIVING_ENDING || gamew.real_scene == RL_MAP_LIVING_PROLOGUE) return 0;
    return rl00_fridge.open;
}

// XBOX 0x001495f0 PC 0x0054b520
static int ev_frigde_close_init(sfObj *obj)
{
    _EventInst *inst = EventObjEventinst(obj);
    EventInstSetPlayerStopMatchless(inst, 1);
    sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS() * 2);
    return 1;
}

// XBOX 0x00149630 PC 0x0054b560
static int ev_frigde_close_exec(sfObj *obj)
{
    int ret = 0;

    switch (obj->step) {
    case FRIDGE_STEP_DARKEN:
        if (sfFilterAutoFadeCheckEnd()) obj->step++;
        break;
    case FRIDGE_STEP_CHANGE:
        sfSeCallEx(SE_FRIDGE_3LDK_CLOSE, 1.0f, 0.0f, 0, 1);
        RL00FridgeSetClose();
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS() * 2);
        obj->step++;
        break;
    case FRIDGE_STEP_LIGHTEN:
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

// XBOX 0x001496c0 PC 0x0054b600
void FanConstruct(sfObj *obj)
{
    _FanWork *wk;
    sgAnime *anm;

    wk = (_FanWork *)sfObjWorkAllocateAlign16(obj, sizeof(_FanWork));
    obj->work_pt0 = (sfWork *)wk;
    switch (gamew.real_scene) {
    case RL_MAP_LIVING_DAYTIME:
    case RL_MAP_LIVING_STRAIGHT:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 5)), sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 6)));
        break;
    case RL_MAP_LIVING_EVENING:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 7)), sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 8)));
        break;
    case RL_MAP_LIVING_NIGHT:
    case RL_MAP_LIVING_PROLOGUE:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL00_CMN, 17)), sfFileArcGetAddress(ARC(FILE_EVENT_RL00_CMN, 18)));
        break;
    default:
        GameObjDestruct(obj);
        return;
    }
    anm = sfCharacterAnime(&wk->chr);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(ARC(FILE_EVENT_RL00_CMN, 19)));
    GameObjEntryCharacter(obj, &wk->chr);
}

void FanDestruct(sfObj *obj) { sfCharacterDestruct(&((_FanWork *)obj->work_pt0)->chr); }

// XBOX 0x001497b0 PC 0x0054b6f0
void FanExec(sfObj *obj)
{
    _FanWork *wk = (_FanWork *)obj->work_pt0;
    sgAnime *anm = sfCharacterAnime(&wk->chr);
    sgAnimeProcess(anm);
}

void FanDraw(sfObj *obj) {}

// XBOX 0x001497d0 PC 0x0054b710
void FanRL01Construct(sfObj *obj)
{
    _FanWork *wk;
    sgAnime *anm;

    wk = (_FanWork *)sfObjWorkAllocateAlign16(obj, sizeof(_FanWork));
    obj->work_pt0 = (sfWork *)wk;
    switch (gamew.real_scene) {
    case RL_MAP_BEDROOM_DAYTIME:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL01, 2)), sfFileArcGetAddress(ARC(FILE_EVENT_RL01, 3)));
        break;
    case RL_MAP_BEDROOM_EVENING:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL01, 4)), sfFileArcGetAddress(ARC(FILE_EVENT_RL01, 5)));
        break;
    case RL_MAP_BEDROOM_NIGHT:
    case RL_MAP_BEDROOM_PROLOGUE:
        sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL01_CMN, 0)), sfFileArcGetAddress(ARC(FILE_EVENT_RL01_CMN, 1)));
        break;
    default:
        GameObjDestruct(obj);
        return;
    }
    anm = sfCharacterAnime(&wk->chr);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(ARC(FILE_EVENT_RL01_CMN, 2)));
    GameObjEntryCharacter(obj, &wk->chr);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
