/* sh4/game/effect/particle/game_tex_fog_scene_init.c: which scenes have the drifting fog (game_tex_fog.c), and its numbers: the tower of the water
   prison, and in the second half of the game most of the forest and some scenes of the building world; in the first half also scene 13 of the forest,
   and at the end the room of the last fight, where the fog follows the course of the fight.
   TexFog_SceneInit_And_SetParam is called at the start of every scene but those of the flat and the tunnel (game_anotherworld.c) and makes
   two fogs, one for the game and one for demos; in the last fight the demo's is made only when the demo begins. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include "en_killer.h"
#include <string.h>

/* Last02Data.ChgFogStep */
#define LAST02_FOG_NONE  0                      /* before the demo with the umbilical cord */
#define LAST02_FOG_START 1                      /* it begins */
#define LAST02_FOG_DEMO  2                      /* it runs */
#define LAST02_FOG_FIGHT 3                      /* it is over, Walter fights */
#define LAST02_FOG_GONE  4

typedef struct {
    int ChgFogStep;                             /* LAST02_FOG_... */
} Last02Data;
typedef struct { Last02Data Last02; } TexFogSceneInitWork;

typedef struct {                                /* the numbers that differ from scene to scene in the forest */
    int PtclNum;                                /* 00 0: no fog */
    float LoopSqrLen;                           /* 04 the box's side */
    float PtclAlphaVal;                         /* 08 */
    float NearFogAlpha;                         /* 0c */
    float PtclRadius;                           /* 10 */
    float Spd;                                  /* 14 the wind's speed ... */
    float MoveAng;                              /* 18 ... and direction, 0 is +z */
} SceneParamData;                               /* 0x1c bytes */

TexFogSceneInitWork TfsiW;

static void water_Mz31_init_particle(int ForDemoFlag);
static void water_Mz33_init_particle(int ForDemoFlag);
static void set_TexFogParam_from_SceneParamData(TexFogParam *pFogPrm, SceneParamData *pDt, int AroundR, int AroundG, int AroundB, int NearFogR,
                                                int NearFogG, int NearFogB);
static void forest_init_particle(int ForDemoFlag, int ScnNo);
static void building_init_particle(int ForDemoFlag, int ScnNo);
static void last_init_particle(int ForDemoFlag, int ScnNo);
static void Last02_ContFogPrm_For_Demo_And_Playable(void);

// XBOX 0x0003fb80 PC 0x00438580
void TexFog_SceneInit_And_SetParam(void)
{
    int ForDemoFlag;
    int StgNo;
    int ScnNo;

    StgNo = gamew.stage;
    ScnNo = gamew.scene;
    memset(&TfsiW, 0, sizeof(TfsiW));
    for (ForDemoFlag = 0; ForDemoFlag <= 1; ForDemoFlag++) {
        switch (StgNo) {
        case GAME_STAGE_WATER:
            if (ScnNo == SCENE_MZ31_TOWER) water_Mz31_init_particle(ForDemoFlag);
            else if (ScnNo == SCENE_MZ33_TOWER_TOP) water_Mz33_init_particle(ForDemoFlag);
            break;
        case GAME_STAGE_FOREST:
            forest_init_particle(ForDemoFlag, ScnNo);
            break;
        case GAME_STAGE_BUILDING:
            building_init_particle(ForDemoFlag, ScnNo);
            break;
        case GAME_STAGE_LAST:
            if (ForDemoFlag == 0) last_init_particle(ForDemoFlag, ScnNo);
            break;
        default:
            return;
        }
    }
}

/* The foot of the water prison's tower. The second set is for the second half of the game. */
static void water_Mz31_init_particle(int ForDemoFlag)
{
    TexFogParam *pFog;
    static TexFogParam Mz31FogPrm[2] = {
        { 80, TEXFOG_ON_CAM_XYZ, 25.0f, { 0x1e, 0x00, 0x32, 0x00 }, { 0xa0, 0xa0, 0xaa, 0x37 }, { METER(5.0f), 0.0f, 0.0f, 0.0f },
          { METER(-12.0f), METER(-6.0f), METER(-12.0f), 0.0f }, { METER(12.0f), METER(8.0f), METER(12.0f), 0.0f }, METER(5.0f), 0.6f, RAD(20.0f), 1.0f },
        { 80, TEXFOG_ON_CAM_XYZ, 7.0f, { 0x1e, 0x1e, 0x3c, 0x00 }, { 0x46, 0x46, 0x5a, 0x5f }, { METER(7.0f), 0.0f, 0.0f, 0.0f },
          { METER(-12.0f), METER(-6.0f), METER(-12.0f), 0.0f }, { METER(12.0f), METER(8.0f), METER(12.0f), 0.0f }, METER(8.0f), 0.6f, RAD(20.0f), 2.0f }
    };

    pFog = &Mz31FogPrm[EVENT_FLAG_CHECK(EVENT_LATTER_HALF) != 0];
    TexFog_SceneInit(ForDemoFlag, 0);
    TexFog_InitParticle(ForDemoFlag, pFog);
}

/* The top of the tower; again the second set is for the second half. */
// XBOX 0x0003f5d0 PC 0x00437fa0
static void water_Mz33_init_particle(int ForDemoFlag)
{
    TexFogParam FogPrm;
    static TexFogParam Mz33FogPrm[2] = {
        { 80, TEXFOG_ON_CAM_NONE, 35.0f, { 0x64, 0x50, 0x96, 0x00 }, { 0x87, 0x87, 0x8c, 0x37 }, { METER(3.0f), METER(1.0f), 0.0f, 0.0f },
          { METER(-9.0f), METER(-5.0f), METER(-16.0f), 0.0f }, { METER(8.5f), METER(-3.0f), METER(1.5f), 0.0f }, METER(4.0f), 0.6f, RAD(20.0f), 1.0f },
        { 80, TEXFOG_ON_CAM_NONE, 35.0f, { 0x64, 0x50, 0x96, 0x00 }, { 0x5a, 0x5a, 0x64, 0x55 }, { METER(8.0f), METER(3.0f), 0.0f, 0.0f },
          { METER(-9.0f), METER(-6.5f), METER(-16.0f), 0.0f }, { METER(8.5f), METER(-4.0f), METER(1.5f), 0.0f }, METER(7.0f), 0.5f, RAD(25.0f), 2.0f }
    };
    static TexFogParam Mz33FogPrmDemo[2] = {
        { 80, TEXFOG_ON_CAM_NONE, 25.0f, { 0x64, 0x50, 0x96, 0x00 }, { 0x87, 0x87, 0x8c, 0x28 }, { METER(3.0f), METER(1.0f), 0.0f, 0.0f },
          { METER(-9.0f), METER(-5.0f), METER(-16.0f), 0.0f }, { METER(8.5f), METER(-3.0f), METER(1.5f), 0.0f }, METER(7.0f), 0.6f, RAD(20.0f), 1.0f },
        { 80, TEXFOG_ON_CAM_XYZ, 25.0f, { 0x14, 0x14, 0x1e, 0x00 }, { 0x46, 0x3c, 0x50, 0x55 }, { METER(3.3f), 0.0f, 0.0f, 0.0f },
          { METER(-8.0f), METER(-7.0f), METER(-8.0f), 0.0f }, { METER(8.0f), METER(15.0f), METER(8.0f), 0.0f }, METER(6.5f), 0.7f, RAD(25.0f), 1.0f }
    };

    if (ForDemoFlag == 0) FogPrm = Mz33FogPrm[EVENT_FLAG_CHECK(EVENT_LATTER_HALF) != 0];
    else FogPrm = Mz33FogPrmDemo[EVENT_FLAG_CHECK(EVENT_LATTER_HALF) != 0];
    TexFog_SceneInit(ForDemoFlag, 0);
    TexFog_InitParticle(ForDemoFlag != 0, &FogPrm);
}

/* for scene 13 in the first half of the game, if Henry has the rusty bloody key */
static TexFogParam ForestLoop13_FogPrm = {
    40, TEXFOG_ON_CAM_XYZ, 25.0f, { 0x32, 0x32, 0x3a, 0x00 }, { 0x23, 0x20, 0x25, 0x14 }, { METER(4.0f), METER(3.0f), 0.0f, 0.0f },
    { METER(-12.0f), METER(-4.0f), METER(-12.0f), 0.0f }, { METER(12.0f), METER(3.0f), METER(12.0f), 0.0f }, METER(7.0f), 0.8f, RAD(20.0f), 2.0f
};
/* one line for each scene, for the second half of the game */
static SceneParamData ForestData[25] = {
    { 0 },
    { 40, METER(24.0f), 20.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 20.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 25.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 25.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 20.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 0 },
    { 40, METER(24.0f), 25.0f, 53.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 32.0f, 60.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 40.0f, 90.0f, METER(6.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 40.0f, 90.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, 3840.0f, 45.0f, 80.0f, METER(5.5f), METER(1.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 35.0f, 80.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 28.0f, 65.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 30.0f, 70.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 27.0f, 50.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 80, METER(20.0f), 40.0f, 105.0f, 1160.0f, METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 30.0f, 65.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 25.0f, 40.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 40, METER(24.0f), 30.0f, 30.0f, METER(8.0f), METER(2.5f), RAD(-80.0f) },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 }
};

// XBOX 0x0003f640 PC 0x00438030
static void set_TexFogParam_from_SceneParamData(TexFogParam *pFogPrm, SceneParamData *pDt, int AroundR, int AroundG, int AroundB, int NearFogR,
                                                int NearFogG, int NearFogB)
{
    unsigned char FogCol[4];                    /* read, but not used */

    sfSceneGetFogColor(FogCol);
    pFogPrm->UsePtclNum = pDt->PtclNum;
    pFogPrm->OnCamCoordinateXYZFlag = TEXFOG_ON_CAM_XYZ;
    pFogPrm->PtclAlphaVal = pDt->PtclAlphaVal;
    pFogPrm->AroundRGB[0] = AroundR;
    pFogPrm->AroundRGB[1] = AroundG;
    pFogPrm->AroundRGB[2] = AroundB;
    pFogPrm->NearFogRGBA[0] = NearFogR;
    pFogPrm->NearFogRGBA[1] = NearFogG;
    pFogPrm->NearFogRGBA[2] = NearFogB;
    pFogPrm->NearFogRGBA[3] = pDt->NearFogAlpha;
    pFogPrm->PtclWldSpd[0] = pDt->Spd * sgMathSinF(pDt->MoveAng);
    pFogPrm->PtclWldSpd[1] = 0.0f;
    pFogPrm->PtclWldSpd[2] = pDt->Spd * sgMathCosF(pDt->MoveAng);
    pFogPrm->MinLclXYZ[0] = pDt->LoopSqrLen * -0.5f;
    pFogPrm->MinLclXYZ[1] = METER(-6.0f);
    pFogPrm->MinLclXYZ[2] = pDt->LoopSqrLen * -0.5f;
    pFogPrm->MaxLclXYZ[0] = pDt->LoopSqrLen * 0.5f;
    pFogPrm->MaxLclXYZ[1] = METER(4.0f);
    pFogPrm->MaxLclXYZ[2] = pDt->LoopSqrLen * 0.5f;
    pFogPrm->PtclRadius = pDt->PtclRadius;
    pFogPrm->PtclHeightRate = 0.6f;
    pFogPrm->MaxPolyOmega = RAD(20.0f);
    pFogPrm->TexS_SpdRate = 0.7f;
}

// XBOX 0x0003f780 PC 0x00438120
static void forest_init_particle(int ForDemoFlag, int ScnNo)
{
    SceneParamData *pDt;
    TexFogParam FogPrm;

    if (ScnNo >= sizeof(ForestData) / sizeof(ForestData[0])) return;
    pDt = &ForestData[ScnNo];
    if (pDt->PtclNum == 0) return;
    if (!EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) {
        if (ScnNo == SCENE_FR13_LOOP && GameItemPossessionNumberSum(ITEM_RUSTY_BLOODY_KEY)) FogPrm = ForestLoop13_FogPrm;
        else return;
    } else {
        set_TexFogParam_from_SceneParamData(&FogPrm, pDt, 0x28, 0x25, 0x2a, 0x23, 0x20, 0x25);
    }
    TexFog_SceneInit(ForDemoFlag, 0);
    TexFog_InitParticle(ForDemoFlag, &FogPrm);
}

/* Only in the second half of the game. All scenes share one set of numbers but for the wind and the speed of the texture; only the demo's fog in
   scene 4 has a set of its own. */
// XBOX 0x0003f800 PC 0x004381d0
static void building_init_particle(int ForDemoFlag, int ScnNo)
{
    float SpdAng;
    float SpdY;
    float TexS_SpdRate;
    static TexFogParam FogPrm = {               /* the wind and the texture's speed are filled in below */
        40, TEXFOG_ON_CAM_XYZ, 35.0f, { 0x0c, 0x0c, 0x0c, 0x00 }, { 0x1c, 0x1a, 0x1a, 0x5a }, { 0.0f, 0.0f, 0.0f, 0.0f },
        { METER(-10.0f), METER(-3.0f), METER(-10.0f), 0.0f }, { METER(10.0f), METER(5.0f), METER(10.0f), 0.0f }, METER(7.0f), 0.6f, RAD(30.0f), 1.3f
    };
    static TexFogParam Scn4_DemoFogPrm = {
        15, TEXFOG_ON_CAM_Y, 55.0f, { 0x22, 0x22, 0x25, 0x00 }, { 0x1e, 0x22, 0x26, 0x28 }, { METER(3.5f), METER(1.5f), METER(-4.3f), 0.0f },
        { METER(-2.0f), METER(-3.0f), METER(-4.0f), 0.0f }, { METER(8.5f), METER(3.0f), METER(8.0f), 0.0f }, METER(6.0f), 0.6f, RAD(40.0f), 1.8f
    };

    if (!EVENT_FLAG_CHECK(EVENT_LATTER_HALF)) return;
    switch (ScnNo) {
    case 1: SpdAng = RAD(120.0f); SpdY = 0.0f; TexS_SpdRate = 1.3f; break;
    case 2: SpdAng = RAD(160.0f); SpdY = METER(7.5f); TexS_SpdRate = 1.3f; break;
    case SCENE_BD03_SCRATCH: SpdAng = RAD(135.0f); SpdY = METER(2.5f); TexS_SpdRate = 1.3f; break;
    case 4: SpdAng = RAD(160.0f); SpdY = METER(5.0f); TexS_SpdRate = 1.3f; break;
    case 5: SpdAng = RAD(140.0f); SpdY = METER(2.0f); TexS_SpdRate = 1.3f; break;
    case SCENE_BD18_ARRIVAL: SpdAng = RAD(-120.0f); SpdY = METER(0.5f); TexS_SpdRate = 0.3f; break;
    default: return;
    }
    FogPrm.PtclWldSpd[0] = METER(5.0f) * sgMathSinF(SpdAng);
    FogPrm.PtclWldSpd[1] = SpdY;
    FogPrm.PtclWldSpd[2] = METER(5.0f) * sgMathCosF(SpdAng);
    FogPrm.TexS_SpdRate = TexS_SpdRate;
    TexFog_SceneInit(ForDemoFlag, 0);
    if (ScnNo == 4 && ForDemoFlag) {
        TexFog_InitParticle(ForDemoFlag, &Scn4_DemoFogPrm);
    } else if (ScnNo == SCENE_BD03_SCRATCH && !ForDemoFlag && !EVENT_FLAG_CHECK(EVENT_BD03_FILM_OVER)) {
        TexFogParam Scn3_1stFogPrm;             /* no fog at first; it comes after 2 seconds, within 3 */

        Scn3_1stFogPrm = FogPrm;
        Scn3_1stFogPrm.PtclAlphaVal = 0.0f;
        Scn3_1stFogPrm.NearFogRGBA[3] = 0;
        TexFog_InitParticle(ForDemoFlag, &Scn3_1stFogPrm);
        TexFog_ChangeParam(ForDemoFlag, &FogPrm, 2.0f, 3.0f);
    } else {
        TexFog_InitParticle(ForDemoFlag, &FogPrm);
    }
}

static void last_init_particle(int ForDemoFlag, int ScnNo)
{
    static TexFogParam Last02_FogPrm = {
        40, TEXFOG_ON_CAM_XZ, 0.0f, { 0x3c, 0x2d, 0x28, 0x00 }, { 0x22, 0x1d, 0x1a, 0x00 }, { 0.0f, METER(0.7f), METER(2.0f), 0.0f },
        { METER(-10.0f), METER(-6.0f), METER(-10.0f), 0.0f }, { METER(10.0f), METER(-1.5f), METER(10.0f), 0.0f }, METER(6.0f), 0.75f, RAD(5.0f), 0.7f
    };

    if (ScnNo != SCENE_LS02_CHAMBER) return;
    TexFog_SceneInit(ForDemoFlag, Last02_ContFogPrm_For_Demo_And_Playable);
    TexFog_InitParticle(ForDemoFlag, &Last02_FogPrm);
}

/* The demo in which Henry uses the umbilical cord begins. */
// XBOX 0x0003fa00 PC 0x004383e0
void TexFog_Last02_NavelStringDemoStart(void)
{
    TfsiW.Last02.ChgFogStep = LAST02_FOG_START;
}

/* The room of the last fight, scene 2. Called in every frame: by the game's fog, and while the demo plays, when that one stands still, by the demo's,
   which is made here. There is no fog at first, then fog in the demo and thinner fog during the fight; once all spears stick in the body it goes,
   turning red. */
// XBOX 0x0003fa10 PC 0x004383f0
static void Last02_ContFogPrm_For_Demo_And_Playable(void)
{
    TexFogParam FogPrm;
    Last02Data *pDt = &TfsiW.Last02;

    switch (pDt->ChgFogStep) {
    case LAST02_FOG_NONE:
        break;
    case LAST02_FOG_START:
        pDt->ChgFogStep = LAST02_FOG_DEMO;
        last_init_particle(1, SCENE_LS02_CHAMBER);
        TexFog_GetFogParam(&FogPrm, 1);
        FogPrm.PtclAlphaVal = 85.0f;
        FogPrm.NearFogRGBA[3] = 70;
        FogPrm.PtclWldSpd[2] = METER(15.0f);
        TexFog_ChangeParam(1, &FogPrm, 0.4f, 3.0f);
        TexFog_ChangeParam(0, &FogPrm, 0.0f, 0.0f);
        break;
    case LAST02_FOG_DEMO:
        if (EVENT_FLAG_CHECK(EVENT_LAST_FIGHT_START)) {
            pDt->ChgFogStep = LAST02_FOG_FIGHT;
            TexFog_GetFogParam(&FogPrm, 1);
            FogPrm.PtclAlphaVal = 50.0f;
            FogPrm.NearFogRGBA[3] = 30;
            FogPrm.PtclWldSpd[2] = METER(2.0f);
            TexFog_ChangeParam(0, &FogPrm, 2.0f, 3.0f);
        }
        break;
    case LAST02_FOG_FIGHT:
        if (EnemyCheckStuckAllSpears()) {
            pDt->ChgFogStep = LAST02_FOG_GONE;
            TexFog_GetFogParam(&FogPrm, 1);
            FogPrm.PtclAlphaVal = 0.0f;
            FogPrm.AroundRGB[0] = 50;
            FogPrm.AroundRGB[1] = 0;
            FogPrm.AroundRGB[2] = 0;
            FogPrm.NearFogRGBA[3] = 0;
            TexFog_ChangeParam(1, &FogPrm, 0.0f, 0.0f);
            TexFog_ChangeParam(0, &FogPrm, 1.0f, 3.5f);
        }
        break;
    case LAST02_FOG_GONE:
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
