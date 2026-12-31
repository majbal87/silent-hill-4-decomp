/* sh4/game/effect/particle/water_ripple.c: ripples on the water of the water prison: small ones on the pool at its top (scene 33), long waves far
   below, around the tower (scene 31).

   game_water.c starts them when the scene begins, demo_event_mz.c for the demos 67 and 88. Either kind is made of many particle effects at once
   (support_particle.c), because one effect has room for only 18 ripples. They have no end of their own: a ripple dies after its LifeTime, and new
   ones come as long as the object is there. A ripple is a flat picture that lies on the water; its light is added to what is behind it. All
   the ripples of one effect are turned the same way, those of the pool toward the camera. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

typedef enum { WTRP_POOL_RIPPLE, WTRP_TOWER_WAVE } WaterRippleType;

typedef struct {
    WaterRippleType Type;                       /* 00 */
    unsigned char Rgba[4];                      /* 04 alpha 0x80 is full strength */
    float LifeTime;                             /* 08 seconds */
    float RippleWidth;                          /* 0c across the direction it faces */
    float RippleLen;                            /* 10 along it */
    float WaveOmega;                            /* 14 radians a second: how fast it brightens and fades again */
} WaterRippleCmnData;                           /* 0x18 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 a second */
    float PolyWidthRate;                        /* 20 its size; always 1 */
    float LifeSubTimer;                         /* 24 seconds it has left */
    int RandVal;                                /* 28 its lowest two bits choose one of four pictures */
} WaterRipplePtcl;                              /* 0x2c bytes */

static void WaterRippleParticle_Make(WaterRippleType Type, float *GenSqrPos, float *GenSqrEdgeVec1, float *GenSqrEdgeVec2, float RippleWidth,
                                     float RippleLen, float GenSpdVal, float IntervalTime, unsigned char *Rgba, float LifeTime, float WaveOmega,
                                     int DemoFlag);
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void WaterRipplePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void WaterRipplePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_PoolRipple_Packet(WaterRipplePtcl *pPtcl, WaterRippleCmnData *pCmnDt, float Wld2ScrMat[4][4], float PolyAngY);
static int Make_TowerWave_Packet(WaterRipplePtcl *pPtcl, WaterRippleCmnData *pCmnDt, float Wld2ScrMat[4][4], float PolyAngY);

/* The pool at the top: 15 effects, each with up to 18 ripples of 1.2 x 0.4 m. They stay where they appear and flicker three times a second. */
// XBOX 0x00044430 PC 0x0043cd90
void WaterRipple_Top_mz33(int DemoFlag)
{
    int LoopNo;
    static sgVec4 GenSqrPos = { -806.0f, -30.0f, -650.0f, 1.0f };
    static sgVec4 GenSqrEdgeVec1 = { 1612.0f, 0.0f, 0.0f, 0.0f };
    static sgVec4 GenSqrEdgeVec2 = { 0.0f, 0.0f, -1600.0f, 0.0f };
    static unsigned char Rgba[4] = { 0x40, 0x40, 0x40, 0x60 };

    for (LoopNo = 0; LoopNo < 15; LoopNo++) {
        WaterRippleParticle_Make(WTRP_POOL_RIPPLE, GenSqrPos, GenSqrEdgeVec1, GenSqrEdgeVec2, METER(1.2f), METER(0.4f), 0.0f, 0.1f, Rgba, 3.0f,
                                 RAD(1080.0f), DemoFlag != 0);
    }
}

/* The water below: 35 effects over 150 x 150 m. The waves are 18 m wide and 6 m long, move at about 2 m a second, and brighten and fade once in the
   four seconds they live. */
// XBOX 0x00044490 PC 0x0043cf60
void WaterRipple_Btm_mz31(int DemoFlag)
{
    int LoopNo;
    static sgVec4 GenSqrPos = { METER(-75.0f), METER(19.0f), METER(-85.0f), 1.0f };
    static sgVec4 GenSqrEdgeVec1 = { METER(150.0f), 0.0f, 0.0f, 0.0f };
    static sgVec4 GenSqrEdgeVec2 = { 0.0f, 0.0f, METER(150.0f), 0.0f };
    static unsigned char Rgba[4] = { 0x50, 0x50, 0x50, 0x30 };

    for (LoopNo = 0; LoopNo < 35; LoopNo++) {
        WaterRippleParticle_Make(WTRP_TOWER_WAVE, GenSqrPos, GenSqrEdgeVec1, GenSqrEdgeVec2, METER(18.0f), METER(6.0f), METER(2.0f), 0.5f, Rgba, 4.0f,
                                 RAD(90.0f), DemoFlag != 0);
    }
}

/* Makes one effect. GenSqrPos is a corner of the area in which ripples appear, the two vectors are its sides. A new ripple comes after 0.8 to
   1.6 times IntervalTime, if the effect has a place free. */
// XBOX 0x00044240
static void WaterRippleParticle_Make(WaterRippleType Type, float *GenSqrPos, float *GenSqrEdgeVec1, float *GenSqrEdgeVec2, float RippleWidth,
                                     float RippleLen, float GenSpdVal, float IntervalTime, unsigned char *Rgba, float LifeTime, float WaveOmega,
                                     int DemoFlag)
{
    PtclOrgData OrgDt;
    WaterRippleCmnData CmnDt;
    int VecNo;
    float *SrcVecPtr;
    float *DestVecPtr;
    float Ang;

    /* where they appear */
    sgVectorCopy(OrgDt.GenPos, GenSqrPos);
    OrgDt.GenPos[3] = 1.0f;
    for (VecNo = 0; VecNo < 2; VecNo++) {
        if (VecNo == 0) {
            SrcVecPtr = GenSqrEdgeVec1;
            DestVecPtr = OrgDt.GenPlaneVec1;
        } else {
            SrcVecPtr = GenSqrEdgeVec2;
            DestVecPtr = OrgDt.GenPlaneVec2;
        }
        sgVectorCopy(DestVecPtr, SrcVecPtr);
        DestVecPtr[3] = 0.0f;
    }

    switch (Type) {                             /* the direction they move in */
    case WTRP_POOL_RIPPLE:                      /* at random, but without effect: these do not move */
        Ang = sgMathRandF() * RAD(360.0f);
        OrgDt.GenDirVec[0] = sgMathSinF(Ang);
        OrgDt.GenDirVec[1] = 0.0f;
        OrgDt.GenDirVec[2] = sgMathCosF(Ang);
        OrgDt.GenDirVec[3] = 0.0f;
        break;
    case WTRP_TOWER_WAVE:
        Ang = RAD(32.0f);
        OrgDt.GenDirVec[0] = sgMathSinF(Ang);
        OrgDt.GenDirVec[1] = 0.0f;
        OrgDt.GenDirVec[2] = sgMathCosF(Ang);
        OrgDt.GenDirVec[3] = 0.0f;
        break;
    }

    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = IntervalTime;
    OrgDt.GenWaitSubTimer = -4.0f;              /* the first frame calculates four seconds: the water is already in motion when it is first seen */
    OrgDt.SpreadAng = 0.0f;
    OrgDt.MaxGenSpd = GenSpdVal;
    OrgDt.MinGenSpd = GenSpdVal * 0.9f;
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;

    memcpy(CmnDt.Rgba, Rgba, 4);
    CmnDt.Type = Type;
    CmnDt.LifeTime = LifeTime;
    CmnDt.RippleWidth = RippleWidth;
    CmnDt.RippleLen = RippleLen;
    CmnDt.WaveOmega = WaveOmega;

    SupportParticle_sfObjMake(&OrgDt, sizeof(WaterRippleCmnData), &CmnDt, sizeof(WaterRipplePtcl), Generate_OnePtcl, 0, WaterRipplePtcl_Calc,
                              WaterRipplePtcl_Draw);
}

/* a new ripple, anywhere in the area */
// XBOX 0x00043670 PC 0x0043c290
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    WaterRipplePtcl *pPtcl = PtclAdr;
    WaterRippleCmnData *pCmnDt = pHeadCmn;
    float Vec1Rate = sgMathRandF();
    float Vec2Rate = sgMathRandF();

    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, Vec1Rate, Vec2Rate);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->PolyWidthRate = 1.0f;
    pPtcl->LifeSubTimer = pCmnDt->LifeTime;
    pPtcl->RandVal = rand();
}

// XBOX 0x000436e0 PC 0x0043c300
static void WaterRipplePtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    WaterRipplePtcl *PtclAry = pHeadPtcl;
    int PtclNo;

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        WaterRipplePtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 MvVec;

        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);
        pPtcl->LifeSubTimer -= sfSysEnvSPF();
        if (pPtcl->LifeSubTimer < 0.0f) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

// XBOX 0x00043ff0 PC 0x0043cb20
static void WaterRipplePtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    WaterRipplePtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    WaterRippleCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    unsigned __int64 AlphaReg;
    float PolyAngY;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);

    /* the way they are turned; AlphaReg is the same for both kinds */
    switch (pCmnDt->Type) {
    case WTRP_POOL_RIPPLE: {                    /* the way the camera looks */
        sgMat4 v2wMat;

        sfCameraGetViewWorldMatrix(v2wMat);
        if (v2wMat[2][0] == 0.0f && v2wMat[2][2] == 0.0f) PolyAngY = 0.0f;       /* straight up or down */
        else PolyAngY = sgMathAtan2F(v2wMat[2][0], v2wMat[2][2]);
        AlphaReg = ALPHA_ADD_80;
        break;
    }
    case WTRP_TOWER_WAVE:                       /* the way they move */
        PolyAngY = sgMathAtan2F(pOrgDt->GenDirVec[0], pOrgDt->GenDirVec[2]);
        AlphaReg = ALPHA_ADD_80;
        break;
    }

    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        WaterRipplePtcl *pPtcl = &PtclAry[PtclNo];
        sgVec4 ScrPos;
        float inv_w;

        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;

        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);          /* not if it is too near, or far outside the picture */
        if (ScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) continue;

        switch (pCmnDt->Type) {
        case WTRP_POOL_RIPPLE:
            drawn |= Make_PoolRipple_Packet(pPtcl, pCmnDt, Wld2ScrMat, PolyAngY);
            break;
        case WTRP_TOWER_WAVE:
            drawn |= Make_TowerWave_Packet(pPtcl, pCmnDt, Wld2ScrMat, PolyAngY);
            break;
        }
    }

    if (drawn) {
        pTex = sf2dGetTex(pOrgDt->TexNo, 0);
        cbp = sf2dGetCBP(pOrgDt->TexNo, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        pcPrimDraw(AlphaReg, PRIM_STRIP_TEX, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
}

/* A ripple of the pool: a flat rectangle on the water that goes around in a circle of 7 cm radius, and gets brighter and fainter as it does. Near the
   camera it is much fainter. Returns 1 if there is something to draw; 0 if a corner is too near or far outside the picture. */
// XBOX 0x00043770 PC 0x0043c3a0
static int Make_PoolRipple_Packet(WaterRipplePtcl *pPtcl, WaterRippleCmnData *pCmnDt, float Wld2ScrMat[4][4], float PolyAngY)
{
    float PolyHalfWidth;
    float PolyLen;
    float PolySin;
    float PolyCos;
    float WaveRate;
    float ZAlphaRate;
    float AddPosX;
    float AddPosZ;
    int VtNo;
    pcVertex v[4];

    PolyHalfWidth = 0.5f * pPtcl->PolyWidthRate * pCmnDt->RippleWidth;
    PolyLen = pPtcl->PolyWidthRate * pCmnDt->RippleLen;
    PolySin = sgMathSinF(PolyAngY);
    PolyCos = sgMathCosF(PolyAngY);
    {
        float WaveAng;
        float WaveSin;
        float WaveCos;
        WaveAng = pCmnDt->WaveOmega * pPtcl->LifeSubTimer;
        WaveSin = sgMathSinF(WaveAng);
        WaveCos = sgMathCosF(WaveAng);
        WaveRate = 0.5f - 0.5f * WaveCos;
        AddPosX = 0.12f * PolyHalfWidth * WaveSin;
        AddPosZ = 0.12f * PolyHalfWidth * WaveCos;
    }

    /* the corners: bit 0 of VtNo is the right side, bit 1 the edge nearer to the camera */
    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgVec4 Pos;
        sgVec4 ScrPos;
        float inv_w;
        float fs;
        float ft;

        sgVectorCopy(Pos, pPtcl->Pos);
        Pos[1] = pPtcl->Pos[1];
        Pos[3] = 1.0f;
        if (VtNo & 1) {
            fs = 0.25f * ((pPtcl->RandVal & 3) + 1);        /* one of the four pictures in the top row of the texture */
            Pos[0] = pPtcl->Pos[0] + AddPosX + PolyCos * PolyHalfWidth;
            Pos[2] = pPtcl->Pos[2] + AddPosZ - PolySin * PolyHalfWidth;
        } else {
            fs = 0.25f * (pPtcl->RandVal & 3);
            Pos[0] = pPtcl->Pos[0] + AddPosX - PolyCos * PolyHalfWidth;
            Pos[2] = pPtcl->Pos[2] + AddPosZ + PolySin * PolyHalfWidth;
        }
        if (VtNo & 2) {
            ft = 0.0f;
            Pos[0] -= PolySin * PolyLen;
            Pos[2] -= PolyCos * PolyLen;
        } else {
            ft = 0.25f;
        }

        sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        if (VtNo == 0) {                        /* a tenth as bright up to 4 m from the camera, in full from 8 m on */
            if (ScrPos[3] < METER(4.0f)) ZAlphaRate = 0.1f;
            else if (ScrPos[3] > METER(8.0f)) ZAlphaRate = 1.0f;
            else ZAlphaRate = 0.1f + 0.9f / METER(4.0f) * (ScrPos[3] - METER(4.0f));
        }

        v[VtNo].u = fs;
        v[VtNo].v = ft;
        v[VtNo].col = PTCL_RGBA(pCmnDt->Rgba[0], pCmnDt->Rgba[1], pCmnDt->Rgba[2], pCmnDt->Rgba[3] * ZAlphaRate * WaveRate);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }

    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    return 1;
}

/* A wave: two flat rectangles, one behind the other, that are bright only along the crest, the line between them. At first the crest lies 1.5 m in
   front of the middle, at the end of its life 0.3 m. The whole wave goes around in a circle of 9 cm radius, three times in its life. Returns 1 if
   there is something to draw; 0 if a corner is too near or far outside the picture. */
// XBOX 0x00043b20 PC 0x0043c6e0
static int Make_TowerWave_Packet(WaterRipplePtcl *pPtcl, WaterRippleCmnData *pCmnDt, float Wld2ScrMat[4][4], float PolyAngY)
{
    float PolyHalfWidth;
    float PolyHalfLen;
    float PolySin;
    float PolyCos;
    float LifeRate;                             /* 0 at birth, 1 at the end */
    float WaveRate;
    float AddPosX;
    float AddPosZ;
    int VtNo;
    pcVertex v[6];

    PolyHalfWidth = 0.5f * pPtcl->PolyWidthRate * pCmnDt->RippleWidth;
    PolyHalfLen = 0.5f * pPtcl->PolyWidthRate * pCmnDt->RippleLen;
    PolySin = sgMathSinF(PolyAngY);
    PolyCos = sgMathCosF(PolyAngY);
    LifeRate = (pCmnDt->LifeTime - pPtcl->LifeSubTimer) / pCmnDt->LifeTime;
    {
        float WaveAng;
        float WaveSin;                          /* set twice, but never used */
        float WaveCos;
        WaveAng = pCmnDt->WaveOmega * pPtcl->LifeSubTimer;
        WaveSin = sgMathSinF(WaveAng);
        WaveCos = sgMathCosF(WaveAng);
        WaveRate = sgMathSqrtF(0.5f - 0.5f * WaveCos);          /* 0 at birth, 1 in the middle of its life, 0 at the end */
        WaveSin = sgMathSinF(WaveAng);
        AddPosX = 0.01f * PolyHalfWidth * sgMathSinF(3.0f * WaveAng);
        AddPosZ = 0.01f * PolyHalfWidth * sgMathCosF(3.0f * WaveAng);
    }

    /* bit 0 of VtNo is the right side; VtNo >> 1 is 0 for the front edge, 1 for the crest, 2 for the back edge */
    for (VtNo = 0; VtNo < 6; VtNo++) {
        sgVec4 Pos;
        sgVec4 ScrPos;
        float inv_w;
        float fs;
        float ft;
        float VtAlphaRate;

        sgVectorCopy(Pos, pPtcl->Pos);
        Pos[1] = pPtcl->Pos[1];
        Pos[3] = 1.0f;
        if (VtNo & 1) {
            fs = 0.25f * ((pPtcl->RandVal & 3) + 1);
            Pos[0] = pPtcl->Pos[0] + AddPosX + PolyCos * PolyHalfWidth;
            Pos[2] = pPtcl->Pos[2] + AddPosZ - PolySin * PolyHalfWidth;
        } else {
            fs = 0.25f * (pPtcl->RandVal & 3);
            Pos[0] = pPtcl->Pos[0] + AddPosX - PolyCos * PolyHalfWidth;
            Pos[2] = pPtcl->Pos[2] + AddPosZ + PolySin * PolyHalfWidth;
        }

        switch (VtNo >> 1) {
        default:
            ;                                   /* never reached. MATCH: a label of its own; without it 603 bytes differ */
        /* fall through */
        case 0:                                 /* the front edge */
            ft = 0.25f * (0.18f - 0.17f * LifeRate);
            Pos[0] += PolySin * PolyHalfLen;
            Pos[2] += PolyCos * PolyHalfLen;
            VtAlphaRate = 0.0f;
            break;
        case 1:                                 /* the crest */
            ft = 0.25f * (0.9f - 0.6f * LifeRate);
            Pos[0] += (0.1f + 0.4f * (1.0f - LifeRate)) * PolySin * PolyHalfLen;
            Pos[2] += (0.1f + 0.4f * (1.0f - LifeRate)) * PolyCos * PolyHalfLen;
            VtAlphaRate = 1.0f;
            break;
        case 2:                                 /* the back edge */
            ft = 0.25f * (1.0f - 0.1f * LifeRate);
            Pos[0] -= PolySin * PolyHalfLen;
            Pos[2] -= PolyCos * PolyHalfLen;
            VtAlphaRate = 0.0f;
            break;
        }

        sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = fs;
        v[VtNo].v = ft;
        v[VtNo].col = PTCL_RGBA(pCmnDt->Rgba[0], pCmnDt->Rgba[1], pCmnDt->Rgba[2], pCmnDt->Rgba[3] * VtAlphaRate * WaveRate);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }

    pcPrimQuad(&v[0], &v[2], &v[3], &v[1]);
    pcPrimQuad(&v[2], &v[3], &v[5], &v[4]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
