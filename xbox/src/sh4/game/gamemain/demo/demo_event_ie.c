/* sh4/game/gamemain/demo/demo_event_ie.c: demos of the apartments ("ie"): 19 the first, 21 the last; and of the apartments of the past ("cm"): 22 to
   24 in scene 9, 25 in scene 24, 26 in scene 1, 65 in scene 21. */
#include "game_demo.h"
#include "ev_last0.h"
#include "ev_pasthome0.h"

#define HYENA_FILE(n) (FILE_ENEMY_HYENA + ((n) << 16))      /* file n of an archive, for sfFileArcGetAddress: texture, model, shadow, ... */
#define HYENA_FILE_ANM_DED 43                               /* ... and its animation EN_HYENA_ANM_DED: dead from the start */
#define DEMO022_FILE(n) (FILE_DEMO022_FLASH + ((n) << 16))  /* pictures */
#define DEMO026_FILE(n) (FILE_ST_SPI00 + ((n) << 16))       /* model, texture, animation */
#define DEMO065_FILE(n) (FILE_EVENT_CM + ((n) << 16))       /* model, texture */
#define N_WALLS 4
#define N_CANDLES 20

static void DemoEventDestructHyena019(sfObj *obj);
static void DemoEventHyena019(float *pos, float rot);
static void DemoEventInitIE019(sfObj *obj);
static void DemoEventInitIE021(sfObj *obj);
static void Demo022DrawTex(unsigned int texture);
static void DemoEventInitCM022(sfObj *obj);
static void DemoEventDrawCM022(sfObj *obj);
static void DemoEventDrawCM023(sfObj *obj);
static void DemoEventDrawCM024(sfObj *obj);
static void DemoEventInitCM025(sfObj *obj);
static void DemoEventExecCM025(sfObj *obj);
static void DemoEventEndCM025(sfObj *obj);
static void DemoEventDrawCM025(sfObj *obj);
static void DemoEventInitCM026(sfObj *obj);
static void DemoEventExecCM026(sfObj *obj);
static void DemoEventInitCM065(sfObj *obj);
static void DemoEventExecCM065(sfObj *obj);
static void DemoEventEndCM065(sfObj *obj);
static void DemoEventDrawCM065(sfObj *obj);

sfObj *wall_obj[N_WALLS];
sfObj *candle_obj[N_CANDLES];
static sfCharacter *demo026_chara;
static sgAnime *demo026_anime;

DemoEventTable demo_event_ie019 = { 19, DemoEventInitIE019, 0, DemoEventEndStageStart, (DemoEventFunc)DemoEventDrawStageStart };
DemoEventTable demo_event_ie021 = { 21, DemoEventInitIE021, 0, DemoEventEndStageFinish, (DemoEventFunc)DemoEventDrawStageFinish };
DemoEventTable demo_event_cm022 = { 22, DemoEventInitCM022, 0, 0, DemoEventDrawCM022 };
DemoEventTable demo_event_cm023 = { 23, DemoEventInitCM022, 0, 0, DemoEventDrawCM023 };
DemoEventTable demo_event_cm024 = { 24, DemoEventInitCM022, 0, 0, DemoEventDrawCM024 };
DemoEventTable demo_event_cm025 = { 25, DemoEventInitCM025, DemoEventExecCM025, DemoEventEndCM025, DemoEventDrawCM025 };
static sgVec4 demo026_pos = { 230.0f, -1670.0f, -150.0f, 1.0f };
DemoEventTable demo_event_cm026 = { 26, DemoEventInitCM026, DemoEventExecCM026, 0, 0 };
DemoEventTable demo_event_cm065 = { 65, DemoEventInitCM065, DemoEventExecCM065, DemoEventEndCM065, DemoEventDrawCM065 };

/* ---------------------------------------------------------------- 19: three of the dogs ("hyenas") lie there dead */

// XBOX 0x00108f90 PC 0x00507a20
static void DemoEventDestructHyena019(sfObj *obj) { sfCharacterDestruct(obj->work->pt); }

/* pos: where it lies, rot: turned around the vertical axis (radians) */
// XBOX 0x00108fb0 PC 0x00507a40
static void DemoEventHyena019(float *pos, float rot)
{
    sfObj *model_obj;
    sfCharacter *chara;
    sgAnime *anime;
    sgVec4 q;
    sgVec4 r = { 0.0f, rot, 0.0f, 0.0f };

    model_obj = sfObjAllocate();
    sfObjConstruct(model_obj, sfObjFuncDummy);
    model_obj->work->pt = sfObjWorkAllocateAlign16(model_obj, sizeof(sfCharacter));
    chara = model_obj->work->pt;
    sfCharacterConstruct(chara, sfFileArcGetAddress(HYENA_FILE(1)), sfFileArcGetAddress(HYENA_FILE(0)));
    sfCharacterSetShadowModel(chara, sfFileArcGetAddress(HYENA_FILE(2)));
    GameObjConstruct(model_obj, GAME_OBJ_TYPE_NONE);
    sfObjSetThread(model_obj, GAME_THREAD_DEMO);
    GameObjEntryCharacter(model_obj, chara);
    sfCharacterSetTrans(chara, pos);
    sgQuatFromEulerZYX(q, r);
    sfCharacterSetRot(chara, q);
    anime = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anime, sfFileArcGetAddress(HYENA_FILE(HYENA_FILE_ANM_DED)));
    sgAnimeProcess(anime);                      /* once: it does not move */
    GameObjSetDestructor(model_obj, DemoEventDestructHyena019);
}

// XBOX 0x001090b0 PC 0x00507b40
static void DemoEventInitIE019(sfObj *obj)
{
    sgVec4 pos0 = { -100.0f, 0.0f, 4760.0f, 0.0f };
    sgVec4 pos1 = { 200.0f, 0.0f, 4440.0f, 0.0f };
    sgVec4 pos2 = { 60.0f, 0.0f, 2450.0f, 0.0f };

    DemoEventInitStageStart(obj);
    DemoEventHyena019(pos0, 2.3f);
    DemoEventHyena019(pos1, -3.0f);
    DemoEventHyena019(pos2, -0.1f);
}

// XBOX 0x00109180 PC 0x00507bf0
static void DemoEventInitIE021(sfObj *obj) { DemoEventStageFinishSetTime(880); }

/* ---------------------------------------------------------------- 22 to 24: three pictures flash up, one after the other, for about eight
   frames each. The three demos show the same pictures at different times */

/* fills the screen with a picture, at five eighths of its brightness */
// XBOX 0x00109190 PC 0x00507c00
static void Demo022DrawTex(unsigned int texture)
{
    static sf2dQuad img;
    int width;
    int height;
    sgTexData *tex;
    u32 cbp;

    tex = sf2dGetTex(texture, 0);
    cbp = sf2dGetCBP(texture, 0);
    sf2dConstruct(&img, SF_2D_QUAD);
    width = sfSysEnvDrawBufferWidth();
    height = sfSysEnvDrawBufferHeight();
    sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)width, (float)height);
    sf2dQuadSetColor(&img, 0x80505050, 0x80505050, 0x80505050, 0x80505050);
    sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&img, 0, 0, 512, 448);
    sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&img, SF_2D_QUAD);
}

// XBOX 0x0010aa10 PC 0x00507340
static void DemoEventInitCM022(sfObj *obj) { DemoSetLightEffectPow(0); }

// XBOX 0x00109290 PC 0x00507d00
static void DemoEventDrawCM022(sfObj *obj)
{
    if (DemoEventDuringTime(331, 339)) Demo022DrawTex(DEMO022_FILE(0));
    if (DemoEventDuringTime(339, 347)) Demo022DrawTex(DEMO022_FILE(1));
    if (DemoEventDuringTime(347, 355)) Demo022DrawTex(DEMO022_FILE(2));
}

// XBOX 0x00109300 PC 0x00507d70
static void DemoEventDrawCM023(sfObj *obj)
{
    if (DemoEventDuringTime(481, 489)) Demo022DrawTex(DEMO022_FILE(0));
    if (DemoEventDuringTime(489, 497)) Demo022DrawTex(DEMO022_FILE(1));
    if (DemoEventDuringTime(497, 505)) Demo022DrawTex(DEMO022_FILE(2));
}

// XBOX 0x00109370 PC 0x00507de0
static void DemoEventDrawCM024(sfObj *obj)
{
    if (DemoEventDuringTime(347, 355)) Demo022DrawTex(DEMO022_FILE(0));
    if (DemoEventDuringTime(355, 363)) Demo022DrawTex(DEMO022_FILE(1));
    if (DemoEventDuringTime(363, 371)) Demo022DrawTex(DEMO022_FILE(2));
}

/* ---------------------------------------------------------------- 25: the four walls of scene 24 that move, see event/pasthome0/ev_pasthome0_etc.c

   While a demo plays, the scene's own walls are neither run nor drawn. So the demo makes others, and calls their functions itself. In spite of its
   name ev_last0_ls02_toge_construct_for_demo only makes an empty object for a demo; the candles of 65 use it too. */

// XBOX 0x001093e0 PC 0x00507e50
static void DemoEventInitCM025(sfObj *obj)
{
    wall_obj[0] = ev_last0_ls02_toge_construct_for_demo();
    Cm24WallConstruct1(wall_obj[0]);
    wall_obj[1] = ev_last0_ls02_toge_construct_for_demo();
    Cm24WallConstruct2(wall_obj[1]);
    wall_obj[2] = ev_last0_ls02_toge_construct_for_demo();
    Cm24WallConstruct3(wall_obj[2]);
    wall_obj[3] = ev_last0_ls02_toge_construct_for_demo();
    Cm24WallConstruct4(wall_obj[3]);
}

// XBOX 0x00109430 PC 0x00507ea0
static void DemoEventExecCM025(sfObj *obj)
{
    int i;
    for (i = 0; i < N_WALLS; i++) CmWallExec(wall_obj[i]);
}

// XBOX 0x00109450 PC 0x00507ec0
static void DemoEventEndCM025(sfObj *obj)
{
    int i;
    for (i = 0; i < N_WALLS; i++) CmWallDestruct(wall_obj[i]);
}

// XBOX 0x00109470 PC 0x00507ee0
static void DemoEventDrawCM025(sfObj *obj)
{
    int i;
    for (i = 0; i < N_WALLS; i++) CmWallDraw(wall_obj[i]);
}

/* ---------------------------------------------------------------- 26: an object that moves by an animation */

// XBOX 0x00109490 PC 0x00507f00
static void DemoEventInitCM026(sfObj *obj)
{
    sgVec4 rot = { 0.0f, -1.57f, 0.0f, 0.0f };
    sfObj *okimono_obj;

    sgQuatFromEulerZYX(rot, rot);
    okimono_obj = DemoEventSetOkimono(DEMO026_FILE(0), DEMO026_FILE(1), 0, demo026_pos, rot);
    demo026_chara = DemoEventGetOkimonoChara(okimono_obj);
    demo026_anime = sfCharacterAnime(demo026_chara);
    sgAnimeSetPlayData(demo026_anime, sfFileArcGetAddress(DEMO026_FILE(2)));
}

// XBOX 0x00109510 PC 0x00507f90
static void DemoEventExecCM026(sfObj *obj) { sgAnimeProcess(demo026_anime); }

/* ---------------------------------------------------------------- 65: twenty candles, and one object that only stands there */

// XBOX 0x00109520 PC 0x00507fa0
static void DemoEventInitCM065(sfObj *obj)
{
    sgVec4 pos = { 222.58594f, -190.48999f, 1594.97f, 1.0f };
    sgVec4 rot = { 0.420371f, 0.367143f, -0.66214f, 0.500065f };

    float candle_pos[N_CANDLES][4] = {
        { -423.54114f, -180.57837f, -254.36182f, 1.0f },
        { -651.8187f, -229.81653f, -318.6902f, 1.0f },
        { 76.93213f, -65.66272f, 786.5581f, 1.0f },
        { 77.66797f, -53.638428f, 1024.4691f, 1.0f },
        { 76.93213f, -71.32556f, 1413.7198f, 1.0f },
        { 385.3098f, -62.940796f, 1652.2368f, 1.0f },
        { 384.57397f, -70.47241f, 1414.2402f, 1.0f },
        { 385.3098f, -48.73047f, 1190.2078f, 1.0f },
        { 385.3098f, -64.28479f, 786.5581f, 1.0f },
        { 407.511f, -73.758545f, 549.14966f, 1.0f },
        { 493.04785f, -236.52747f, 1483.6769f, 1.0f },
        { -819.42676f, -199.36096f, 36.791992f, 1.0f },
        { -819.42676f, -171.45569f, 274.09216f, 1.0f },
        { -735.05676f, -369.79224f, 442.70984f, 1.0f },
        { -169.83691f, -269.13733f, 429.55273f, 1.0f },
        { -572.7953f, -178.14587f, 442.70984f, 1.0f },
        { 338.0935f, -242.7041f, 179.3457f, 1.0f },
        { -366.30676f, -153.71448f, 69.83984f, 1.0f },
        { 920.89844f, -253.11584f, -301.3723f, 1.0f },
        { -423.54114f, -180.57837f, -254.36182f, 1.0f }         /* the place of the first once more */
    };
    int i;
    GameObjFigureData *fig;

    DemoEventSetOkimono(DEMO065_FILE(0), DEMO065_FILE(1), 0, pos, rot);
    for (i = 0; i < N_CANDLES; i++) {
        candle_obj[i] = ev_last0_ls02_toge_construct_for_demo();
        fig = GameObjGetWorkFigure(candle_obj[i]);
        fig->x = candle_pos[i][0];
        fig->y = candle_pos[i][1];
        fig->z = candle_pos[i][2];
        PlayerCandleEffectObjConstruct(candle_obj[i]);
    }
}

// XBOX 0x00109a30 PC 0x00508390
static void DemoEventExecCM065(sfObj *obj)
{
    int i;
    for (i = 0; i < N_CANDLES; i++) PlayerCandleEffectObjFunc(candle_obj[i]);
}

// XBOX 0x00109a50 PC 0x005083b0
static void DemoEventEndCM065(sfObj *obj)
{
    int i;
    for (i = 0; i < N_CANDLES; i++) {
        PlayerCandleEffectObjDestruct(candle_obj[i]);
        ev_last0_ls02_toge_destruct_for_demo(candle_obj[i]);
    }
}

// XBOX 0x00109a80 PC 0x005083e0
static void DemoEventDrawCM065(sfObj *obj)
{
    int i;
    for (i = 0; i < N_CANDLES; i++) PlayerCandleEffectObjRender(candle_obj[i]);
}

/* STAND-IN: 4 bytes that nothing uses (0xc99508; the number in the name is the PC's place); whose they are is not known (docs/stand-ins.md) */
static int unused_1084b78 = 0;
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
