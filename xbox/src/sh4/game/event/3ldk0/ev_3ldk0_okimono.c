/* sh4/game/event/3ldk0/ev_3ldk0_okimono.c: things that come and go in Henry's flat with the story ("okimono": what stands about): prints of hands and a
   text in the hallway, the four plates in the wall of the store room, Walter's body, two stains, the text at the front door.

   The scenes' tables (scene_obj_data_3ldk.c) make them as objects with the functions Construct, Exec, Draw and Destruct. A thing that belongs to one
   form of its room (gamew.real_scene, see game_mapset.c) removes its object again in Construct if the room has another form. Of the two things in the
   hallway the tables only call Construct and Destruct: the peephole's events draw them (ev_3ldk0_peepdoor.c). */
#include "ev_3ldk0.h"
#include "sg_dma.h"

/* --------- prints of hands in the hallway: one more each time the subway, the forest, the water prison, the building and the apartments are over (the
   last demo of each sets the flag) */

#define HAND_PRINT_MAX 5
static int hand_dt[HAND_PRINT_MAX][2] = {       /* event flag, model */
    { EVENT_HAND_PRINT_1, ARC(FILE_EVENT_RL00_CMN, 3) }, { EVENT_HAND_PRINT_2, ARC(FILE_EVENT_RL00_CMN, 4) },
    { EVENT_HAND_PRINT_3, ARC(FILE_EVENT_RL00_CMN, 5) }, { EVENT_HAND_PRINT_4, ARC(FILE_EVENT_RL00_CMN, 6) },
    { EVENT_HAND_PRINT_5, ARC(FILE_EVENT_RL00_CMN, 7) }
};
static sgEMModel hand_chr[HAND_PRINT_MAX];

/* ORDER: nothing uses these two; without the function, which nobody calls, they would get no place (docs/evidence.md) */
static float gofu_monsho_alpha;
static sfObj *cross_obj;
static void unused_okimono(void) { gofu_monsho_alpha = 0.0f; cross_obj = 0; }

// XBOX 0x000d98e0 PC 0x004d6720
void HandPrintConstruct(void)
{
    int i;

    for (i = 0; i < HAND_PRINT_MAX; i++) {
        sgEMModelConstruct(&hand_chr[i]);
        sgEMModelSetModelData(&hand_chr[i], sfFileArcGetAddress(hand_dt[i][1]));
        sgEMModelSetTexture(&hand_chr[i], sfFileArcGetAddress(ARC(FILE_EVENT_RL00_CMN, 8)));
    }
}

void HandPrintDestruct(void) {}

// XBOX 0x000d9930 PC 0x004d6770
void HandPrintDraw()
{
    int i;

    for (i = 0; i < HAND_PRINT_MAX; i++) {
        if (EVENT_FLAG_CHECK(hand_dt[i][0])) {
            sgEMRenderDraw(&hand_chr[i]);
            sgDmaDrawPathWait();
        }
    }
}

/* --------- a text in the hallway, "Better check on your neighbor soon!": there when Henry looks because of the knocking (event 2204) */

static sgEMModel text_model;

// XBOX 0x000d9990 PC 0x004d67d0
void TextPrintConstruct(void)
{
    sgEMModelConstruct(&text_model);
    sgEMModelSetModelData(&text_model, sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 11)));
    sgEMModelSetTexture(&text_model, sfFileArcGetAddress(ARC(FILE_EVENT_RL00, 12)));
}

void TextPrintDestruct(void) {}

// XBOX 0x000d99d0 PC 0x004d6810
void TextPrintDraw()
{
    sgEMRenderDraw(&text_model);
    sgDmaDrawPathWait();
}

/* --------- the plates in the store room's wall. sfObj.kind says which: PLATE_TEMPTATION to PLATE_CHAOS. Each is drawn from the moment
   ev_3ldk0_rl03_153_plate_set_exec (ev_3ldk0_etc.c) sets its flag */

static __inline short sfObjKind(sfObj *obj) { return obj->kind; }

typedef struct { sfCharacter chr; } _PlateWork;

// XBOX 0x000d99f0 PC 0x004d6830
void PlateConstruct(sfObj *obj)
{
    _PlateWork *wk;
    unsigned int model[PLATE_NUM] = {
        ARC(FILE_ITEM_MODEL, 0x12), ARC(FILE_ITEM_MODEL, 0x14), ARC(FILE_ITEM_MODEL, 0x16), ARC(FILE_ITEM_MODEL, 0x18)
    };
    unsigned int tex[PLATE_NUM] = { ARC(FILE_ITEM_MODEL, 0x13), ARC(FILE_ITEM_MODEL, 0x15), ARC(FILE_ITEM_MODEL, 0x17), ARC(FILE_ITEM_MODEL, 0x19) };

    wk = (_PlateWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_PlateWork)));
    sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(model[sfObjKind(obj)]), sfFileArcGetAddress(tex[sfObjKind(obj)]));
    GameObjEntryCharacter(obj, 0);
}

void PlateDestruct(sfObj *obj) { sfCharacterDestruct(&((_PlateWork *)obj->work_pt0)->chr); }
void PlateExec(sfObj *obj) {}

typedef struct {
    short flag;                                 /* 00 event flag: the plate is there */
    sgVec4 pos;                                 /* 04 */
} _PlatePos;                                    /* 0x14 bytes */
static const _PlatePos plate_pos[PLATE_NUM] = {
    { EVENT_PLATE_OF_TEMPTATION_SHOWN, { -448.91293f, -248.29388f, -16.448883f, 0.0f } },
    { EVENT_PLATE_OF_ORIGIN_SHOWN, { -448.91293f, -248.29388f, 282.41708f, 0.0f } },
    { EVENT_PLATE_OF_SURVEILLANCE_SHOWN, { -448.91293f, -404.7835f, 136.38666f, 0.0f } },
    { EVENT_PLATE_OF_CHAOS_SHOWN, { -448.91293f, -97.477005f, 136.38666f, 0.0f } }
};

/* The loop asks for the same flag four times. */
// XBOX 0x000d9a90 PC 0x004d68d0
void PlateDraw(sfObj *obj)
{
    _PlateWork *wk = (_PlateWork *)obj->work_pt0;
    const _PlatePos *pl = &plate_pos[sfObjKind(obj)];
    sgVec4 quat = { 0.0f, 0.0f, 0.0f, 1.0f };
    int i;

    for (i = 0; i < PLATE_NUM; i++) {
        if (EVENT_FLAG_CHECK(pl->flag)) {
            GameObjEntryCharacter(obj, &wk->chr);
            sfCharacterSetTrans(&wk->chr, (float *)pl->pos);
            sfCharacterSetRot(&wk->chr, quat);
            break;
        }
    }
}

/* --------- Walter's body, in the room of scene 5. In that room's second form, after event 61 of the past apartments, it is gone */

typedef struct { sfCharacter chr; } _WalterBody;

// XBOX 0x000d9b40 PC 0x004d6990
void WalterBodyConstruct(sfObj *obj)
{
    _WalterBody *wk;

    if (gamew.real_scene != RL_MAP_HIDDEN_ROOM) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    wk = (_WalterBody *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_WalterBody)));
    sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL04_L, 0)), sfFileArcGetAddress(ARC(FILE_EVENT_RL04_L, 1)));
    GameObjEntryCharacter(obj, &wk->chr);
}

void WalterBodyDestruct(sfObj *obj) { sfCharacterDestruct(&((_WalterBody *)obj->work_pt0)->chr); }
void WalterBodyExec(sfObj *obj) {}
void WalterBodyDraw(sfObj *obj) {}

/* --------- a stain ("shimi") in the store room, in the second half of the game: "... it also looks like an evil demon". The charm ("gofu") of the
   succubus is used on it (event 151); then it is gone */

typedef struct { sfCharacter chr; } _GofuShimiWork;

// XBOX 0x000d9bb0 PC 0x004d6a00
void GofuShimiConstruct(sfObj *obj)
{
    _GofuShimiWork *wk;

    if (!EVENT_FLAG_CHECK(EVENT_LATTER_HALF) || EVENT_FLAG_CHECK(EVENT_WALL_SEEN)) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    wk = (_GofuShimiWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_GofuShimiWork)));
    sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL03_L, 2)), sfFileArcGetAddress(ARC(FILE_EVENT_RL03_L, 3)));
}

void GofuShimiDestruct(sfObj *obj) { sfCharacterDestruct(&((_GofuShimiWork *)obj->work_pt0)->chr); }

// XBOX 0x000d9c20 PC 0x004d6a70
void GofuShimiExec(sfObj *obj)
{
    _GofuShimiWork *wk = (_GofuShimiWork *)obj->work_pt0;
    if (!EVENT_FLAG_CHECK(EVENT_WALL_SEEN)) GameObjEntryCharacter(obj, &wk->chr);
    else GameObjEntryCharacter(obj, 0);
}

void GofuShimiDraw(sfObj *obj) {}

/* --------- a stain on a wall ("kabe") of the living room, at the beginning of the second half of the game */

typedef struct { sfCharacter chr; } _KabeShimiWork;

// XBOX 0x000d9c50 PC 0x004d6aa0
void KabeShimiConstruct(sfObj *obj)
{
    _KabeShimiWork *wk;

    if (gamew.real_scene != RL_MAP_LIVING_NIGHT) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    wk = (_KabeShimiWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_KabeShimiWork)));
    sfCharacterConstruct(&wk->chr, sfFileArcGetAddress(ARC(FILE_EVENT_RL00_L, 6)), sfFileArcGetAddress(ARC(FILE_EVENT_RL00_L, 7)));
}

void KabeShimiDestruct(sfObj *obj) { sfCharacterDestruct(&((_KabeShimiWork *)obj->work_pt0)->chr); }
void KabeShimiExec(sfObj *obj) {}

// XBOX 0x000d9cc0 PC 0x004d6b10
void KabeShimiDraw(sfObj *obj)
{
    _KabeShimiWork *wk = (_KabeShimiWork *)obj->work_pt0;
    GameObjEntryCharacter(obj, 0);
    GameObjEntryCharacter(obj, &wk->chr);
}

/* --------- the text on the inside of the front door, "Don't go out!! Walter". Demo 50 writes it when Henry looks through the peephole for the first
   time (EVENT_PEEPHOLE_USED); it is there while the living room has its first form after the prologue */

typedef struct { sgEMModel chr; } _DoorTextWork;

// XBOX 0x000d9cf0 PC 0x004d6b40
void DoorTextConstruct(sfObj *obj)
{
    _DoorTextWork *wk;

    if (gamew.real_scene != RL_MAP_LIVING_DAYTIME) {
        GameObjSetDestructor(obj, 0);
        GameObjDestruct(obj);
        return;
    }
    wk = (_DoorTextWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(_DoorTextWork)));
    sgEMModelConstruct(&wk->chr);
    sgEMModelSetModelData(&wk->chr, sfFileArcGetAddress(ARC(FILE_RL00A_TEXT, 0)));
    sgEMModelSetTexture(&wk->chr, sfFileArcGetAddress(ARC(FILE_RL00A_TEXT, 1)));
}

void DoorTextDestruct(sfObj *obj) {}
void DoorTextExec(sfObj *obj) {}

// XBOX 0x000d9d60 PC 0x004d6bb0
void DoorTextDraw(sfObj *obj)
{
    _DoorTextWork *wk = (_DoorTextWork *)obj->work_pt0;

    if (EVENT_FLAG_CHECK(EVENT_PEEPHOLE_USED) && !gamew.now_peeping) {
        sgDmaDrawPathWait();
        sgEMRenderDraw(&wk->chr);
        sgDmaDrawPathWait();
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
