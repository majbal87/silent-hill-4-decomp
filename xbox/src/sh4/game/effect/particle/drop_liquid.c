/* sh4/game/effect/particle/drop_liquid.c: falling drops: the rain in the hospital (scene 11), the water that drips in the water prison and in scene
   11 of the building world, and the black blood in scene 21 of the past home.

   The first functions start one of these effects; all of them end in DropLiquidParticle_Make, which gives support_particle.c the three functions
   for the drops: Generate_OnePtcl starts one, DropLiquidPtcl_Calc moves them all, DropLiquidPtcl_Draw draws them all.

   A drop is a short line. When it is below the floor it is put back onto it, jumps up a little and stays for RippleLifeTime; if RippleMaxSize is not
   0, a ring spreads on the floor in that time. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

/* DropLiquidPtcl.Step */
#define DROP_STEP_FALL   0
#define DROP_STEP_FLOOR  1                      /* it has reached the floor; for one frame */
#define DROP_STEP_BOUNCE 2

typedef struct {
    DropLiquid_MoveType MoveType;               /* 00 */
    DropLiquid_TexType TexType;                 /* 04 */
    unsigned char RGBA[4];                      /* 08 */
    float FloorY;                               /* 0c */
    float DropIntervalTime;                     /* 10 not used */
    float RippleMaxSize;                        /* 14 0: no ring */
    float RippleLifeTime;                       /* 18 how long a drop stays after it has met the floor, ring or not */
} DropLiquidCmnData;                            /* 0x1c bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    short Step;                                 /* 20 DROP_STEP_... */
    float Timer;                                /* 24 */
    float RippleTimer;                          /* 28 since it met the floor; 0 while it falls */
    int RandVal;                                /* 2c not used */
    float EndPosX, EndPosZ;                     /* 30 where it met the floor */
    int GenNo;                                  /* 38 not used */
} DropLiquidPtcl;                               /* 0x3c bytes */

static void DropLiquidParticle_MakeEasy(float *GenCenterPos, float GenXZLen, float *GenMvSpd, DropLiquid_TexType TexType, unsigned char *ColRGBA,
                                        int DropTimes, float IntervalTime, float FloorY, float RippleSize, int DemoFlag);
static void DropLiquidParticle_Make(PtclOrgData *pOrgDt, DropLiquid_MoveType MoveType, DropLiquid_TexType TexType, unsigned char *RGBA,
                                    float FloorY, float RippleMaxSize, float RippleLifeTime);
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void DropLiquidPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void DropLiquidPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_DropLiquid_Packet(DropLiquidPtcl *pPtcl, DropLiquidCmnData *pCmnDt, float Wld2ScrMat[4][4]);
static int Make_RippleLiquidOnFloor_Packet(DropLiquidPtcl *pPtcl, DropLiquidCmnData *pCmnDt, float Wld2ScrMat[4][4]);

/* Gives the corner of the parallelogram whose middle is GenCenterPos. */
/* XBOX: no place of its own (PC 0x00433ff0): it stands inside its callers, which match with it. */
static void make_GenPos_of_PtclOrgData(float *VecOrgPos, float *GenCenterPos, float *GenPlaneVec1, float *GenPlaneVec2)
{
    sgVec4 Vec;

    sgVectorCopy(VecOrgPos, GenCenterPos);
    VecOrgPos[3] = 1.0f;
    sgVector3Scale(Vec, GenPlaneVec1, 0.5f);
    sgVector3Sub(VecOrgPos, GenCenterPos, Vec);
    sgVector3Scale(Vec, GenPlaneVec2, 0.5f);
    sgVector3Sub(VecOrgPos, VecOrgPos, Vec);
}

/* Black blood that drips from one place: a single drop, or one about every IntervalTime seconds, without end. Its only caller is
   game_pasthome.c; no ghost uses it. */
// XBOX 0x0003c700 PC 0x00435030
void DropLiquid_BlackBloodFromGhost(float *GenCenterPos, float *GenMvSpd, float IntervalTime, float FloorY, int DropOneTimeFlag, int DemoFlag)
{
    unsigned char Col[4];
    int DropNum;
    static int Br = 0x34;

    Col[0] = Col[1] = Col[2] = Br;
    Col[3] = 0x78;
    if (DropOneTimeFlag) {
        DropNum = 1;
        IntervalTime = 1.0f;
    } else {
        DropNum = PTCL_NUM_ENDLESS;
    }
    DropLiquidParticle_MakeEasy(GenCenterPos, METER(0.013f), GenMvSpd, DRLQ_TEX_BLACK_LQ, Col, DropNum, IntervalTime, FloorY, METER(0.15f), DemoFlag);
}

/* Rain on 6 x 6 m around GenCenterPos, slightly slanting. It has been falling for 2 seconds when it is first seen (GenWaitSubTimer below 0). */
// XBOX 0x0003c190 PC 0x00434ba0
void DropLiquid_RainWater(float *GenCenterPos)
{
    PtclOrgData OrgDt;
    unsigned char RGBA[4] = { 0x50, 0x49, 0x43, 0x26 };
    int Times;
    static sgVec4 GenPlaneVec1 = { METER(6.0f), 0.0f, 0.0f, 0.0f };
    static sgVec4 GenPlaneVec2 = { 0.0f, 0.0f, METER(6.0f), 0.0f };

    sgVectorCopy(OrgDt.GenPlaneVec1, GenPlaneVec1);
    sgVectorCopy(OrgDt.GenPlaneVec2, GenPlaneVec2);
    make_GenPos_of_PtclOrgData(OrgDt.GenPos, GenCenterPos, GenPlaneVec1, GenPlaneVec2);
    OrgDt.GenDirVec[0] = -0.15f;
    OrgDt.GenDirVec[1] = 1.0f;
    OrgDt.GenDirVec[2] = -0.1f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.1f;
    OrgDt.GenWaitSubTimer = -2.0f;
    OrgDt.SpreadAng = RAD(4.0f);
    OrgDt.MaxGenSpd = METER(10.0f);
    OrgDt.MinGenSpd = METER(8.5f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;

    for (Times = 0; Times < 5; Times++) DropLiquidParticle_Make(&OrgDt, DRLQ_MOVE_RAIN, DRLQ_TEX_CREAR_LQ, RGBA, METER(-0.005f), METER(0.4f), 0.3f);
}

/* Drops that fall from a height of 3.5 m, on 20 x 20 m around the origin of the scene (x and z 0): in the water prison, and in scene 11 of the
   building world, where they are fainter. */
// XBOX 0x0003c370 PC 0x00434d20
void DropLiquid_MzDropWater(int MkRippleFlag)
{
    PtclOrgData OrgDt;
    sgVec4 GenCenterPos;
    unsigned char RGBA[4] = { 0x50, 0x49, 0x43, 0x36 };
    float RippleMaxSize;
    int Times;
    static sgVec4 GenPlaneVec1 = { METER(20.0f), 0.0f, 0.0f, 0.0f };
    static sgVec4 GenPlaneVec2 = { 0.0f, 0.0f, METER(20.0f), 0.0f };

    switch (gamew.stage * 0x100 + gamew.scene) {
    case GAME_STAGE_BUILDING * 0x100 + 11:      /* fainter there */
        RGBA[3] = 0x20;
        break;
    }

    sgVectorCopy(OrgDt.GenPlaneVec1, GenPlaneVec1);
    sgVectorCopy(OrgDt.GenPlaneVec2, GenPlaneVec2);
    sgVectorCopy(GenCenterPos, sg_vector_unit_w);
    GenCenterPos[1] = METER(-3.5f);
    make_GenPos_of_PtclOrgData(OrgDt.GenPos, GenCenterPos, GenPlaneVec1, GenPlaneVec2);
    OrgDt.GenDirVec[0] = 0.0f;
    OrgDt.GenDirVec[1] = 1.0f;
    OrgDt.GenDirVec[2] = 0.0f;
    OrgDt.GenPtclNum = PTCL_NUM_ENDLESS;
    OrgDt.GenIntervalTime = 0.1f;
    OrgDt.GenWaitSubTimer = -4.0f;
    OrgDt.SpreadAng = 0.0f;
    OrgDt.MaxGenSpd = METER(0.1f);
    OrgDt.MinGenSpd = METER(0.1f);
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = 0;

    if (MkRippleFlag) RippleMaxSize = METER(0.6f);
    else RippleMaxSize = 0.0f;
    for (Times = 0; Times < 3; Times++)
        DropLiquidParticle_Make(&OrgDt, DRLQ_MOVE_DROP_WATER, DRLQ_TEX_CREAR_LQ, RGBA, METER(-0.005f), RippleMaxSize, 0.6f);
}

/* Drops from a square with the side GenXZLen, in the direction and with the speed of GenMvSpd. */
// XBOX 0x0003c570 PC 0x00434f00
static void DropLiquidParticle_MakeEasy(float *GenCenterPos, float GenXZLen, float *GenMvSpd, DropLiquid_TexType TexType, unsigned char *ColRGBA,
                                        int DropTimes, float IntervalTime, float FloorY, float RippleSize, int DemoFlag)
{
    PtclOrgData OrgDt;
    float GenSpdVal;

    GenSpdVal = sgVector3Length(GenMvSpd);
    OrgDt.GenPos[0] = GenCenterPos[0] - GenXZLen * 0.5f;
    OrgDt.GenPos[1] = GenCenterPos[1];
    OrgDt.GenPos[2] = GenCenterPos[2] - GenXZLen * 0.5f;
    OrgDt.GenPos[3] = 1.0f;
    sgVectorScale(OrgDt.GenPlaneVec1, sg_vector_unit_x, GenXZLen);
    sgVectorScale(OrgDt.GenPlaneVec2, sg_vector_unit_z, GenXZLen);
    sgVectorCopy(OrgDt.GenDirVec, GenMvSpd);
    OrgDt.GenPtclNum = DropTimes;
    OrgDt.GenIntervalTime = IntervalTime;
    OrgDt.GenWaitSubTimer = 0.0f;
    OrgDt.SpreadAng = RAD(5.0f);
    OrgDt.MaxGenSpd = GenSpdVal;
    OrgDt.MinGenSpd = GenSpdVal * 0.9f;
    OrgDt.TexFileNo = PTCL_TEX_FILE;
    OrgDt.TexNo = PTCL_TEX_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    DropLiquidParticle_Make(&OrgDt, DRLQ_MOVE_DROP_WATER, TexType, ColRGBA, FloorY, RippleSize, 0.7f);
}

/* XBOX: no place of its own (PC 0x00434b20): it stands inside its callers, which match with it. */
static void DropLiquidParticle_Make(PtclOrgData *pOrgDt, DropLiquid_MoveType MoveType, DropLiquid_TexType TexType, unsigned char *RGBA,
                                    float FloorY, float RippleMaxSize, float RippleLifeTime)
{
    DropLiquidCmnData CmnDt;

    memcpy(CmnDt.RGBA, RGBA, 4);
    CmnDt.TexType = TexType;
    CmnDt.MoveType = MoveType;
    CmnDt.FloorY = FloorY;
    CmnDt.RippleMaxSize = RippleMaxSize;
    CmnDt.RippleLifeTime = RippleLifeTime;
    SupportParticle_sfObjMake(pOrgDt, sizeof(DropLiquidCmnData), &CmnDt, sizeof(DropLiquidPtcl), Generate_OnePtcl, 0, DropLiquidPtcl_Calc,
                              DropLiquidPtcl_Draw);
}

// XBOX 0x0003b720 PC 0x00434090
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    DropLiquidPtcl *pPtcl = PtclAdr;
    float Vec1Rate = sgMathRandF();
    float Vec2Rate = sgMathRandF();

    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, Vec1Rate, Vec2Rate);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->Step = DROP_STEP_FALL;
    pPtcl->Timer = 0.0f;
    pPtcl->RippleTimer = 0.0f;
    pPtcl->RandVal = rand();
}

// XBOX 0x0003b780 PC 0x00434100
static void DropLiquidPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    DropLiquidPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    DropLiquidCmnData *pCmnDt = pHeadCmn;
    float DragCoff;
    float RevDropSpdY;
    DropLiquidPtcl *pPtcl;
    sgVec4 MvVec;

    switch (pCmnDt->MoveType) {
    case DRLQ_MOVE_DROP_WATER:
        DragCoff = 0.1f;
        RevDropSpdY = -180.0f;                 /* 0.9 m a second, upwards */
        break;
    case DRLQ_MOVE_RAIN:
        DragCoff = 0.03f;
        RevDropSpdY = -194.0f;
        break;
    }

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        pPtcl = &PtclAry[PtclNo];
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        pPtcl->Timer += sfSysEnvSPF();
        if (pPtcl->Timer < 0.0f) continue;      /* never: it starts at 0 */

        pPtcl->Spd[1] += 1960.0f * sfSysEnvSPF();     /* 9.8 m a second squared */
        sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - DragCoff * sfSysEnvSPF());
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);

        switch (pPtcl->Step) {
        case DROP_STEP_FALL:
            if (pPtcl->Pos[1] > pCmnDt->FloorY) pPtcl->Step = DROP_STEP_FLOOR;
            break;
        case DROP_STEP_FLOOR:
            pPtcl->EndPosX = pPtcl->Pos[0];
            pPtcl->EndPosZ = pPtcl->Pos[2];
            pPtcl->Pos[1] = pCmnDt->FloorY;
            pPtcl->Spd[0] *= 0.13f;
            pPtcl->Spd[1] = RevDropSpdY;
            pPtcl->Spd[2] *= 0.13f;
            sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
            sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);
            pPtcl->Step = DROP_STEP_BOUNCE;
        /* fall through */
        case DROP_STEP_BOUNCE:
            pPtcl->RippleTimer += sfSysEnvSPF();
            if (pPtcl->Pos[1] >= pCmnDt->FloorY) {              /* down again: it stays on the floor and slides to a stop */
                pPtcl->Pos[1] = pCmnDt->FloorY;
                sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 0.4f);
            }
            if (pPtcl->RippleTimer > pCmnDt->RippleLifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
            break;
        }
    }
}

// XBOX 0x0003bfe0 PC 0x00434940
static void DropLiquidPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    DropLiquidPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    DropLiquidCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;
    DropLiquidPtcl *pPtcl;
    sgVec4 ScrPos;
    float inv_w;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        pPtcl = &PtclAry[PtclNo];
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        if (pPtcl->Timer < 0.0f) continue;      /* never */
        sgMatrixMulVector(ScrPos, Wld2ScrMat, pPtcl->Pos);
        if (ScrPos[3] < SCR_NEAR) continue;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) continue;
        drawn |= Make_DropLiquid_Packet(pPtcl, pCmnDt, Wld2ScrMat);
        if (pPtcl->RippleTimer > 0.0f && pCmnDt->RippleMaxSize > 0.0f) drawn |= Make_RippleLiquidOnFloor_Packet(pPtcl, pCmnDt, Wld2ScrMat);
    }
    if (drawn) {
        pTex = sf2dGetTex(pOrgDt->TexNo, 0);
        cbp = sf2dGetCBP(pOrgDt->TexNo, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        pcPrimDraw(ALPHA_MIX_80, PRIM_STRIP_TEX, TEST_NEAR_PASS, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
}

/* Drops farther than 2 m from the camera are fainter; at most by 0.3. */
static __inline float make_alpha_rate(float ScrPosW)
{
    float AlphaRate = 0.7f + METER(0.6f) / ScrPosW;
    if (AlphaRate > 1.0f) AlphaRate = 1.0f;
    return AlphaRate;
}

/* The drop: a strip, only a pixel or two wide, from its place back to where it was a frame ago (rain: 1.7 frames). Once it has met the floor the strip
   is wider and goes to the floor, 0.3 of the way back to where the drop landed. Returns 1 if there is something to draw. */
// XBOX 0x0003b970 PC 0x00434310
static int Make_DropLiquid_Packet(DropLiquidPtcl *pPtcl, DropLiquidCmnData *pCmnDt, float Wld2ScrMat[4][4])
{
    int PosNo;
    float LineLenRate;
    float FrontLineWidth;
    float AfterLineWidth;
    float TexS0;
    int VtNo;
    sgVec4 Pos;
    sgVec4 ScrPos;
    float inv_w;
    float AlphaRate;
    sgVec4 Vec;
    pcVertex v[4];
    int n;

    switch (pCmnDt->MoveType) {
    case DRLQ_MOVE_DROP_WATER:
        LineLenRate = 1.0f;
        AfterLineWidth = 1.5f;
        FrontLineWidth = 1.5f;
        break;
    case DRLQ_MOVE_RAIN:
        LineLenRate = 1.7f;
        AfterLineWidth = 1.2f;
        FrontLineWidth = 1.2f;
        break;
    }

    if (pPtcl->RippleTimer > 0.0f) {
        FrontLineWidth *= 1.8f;
        AfterLineWidth = 2.0f * FrontLineWidth;
    }

    switch (pCmnDt->TexType) {
    default:
        ;                                       /* never reached: there are only these two. MATCH: a label of its own; without it 585 bytes differ */
    /* fall through */
    case DRLQ_TEX_CREAR_LQ:
        TexS0 = 0.775f + 0.5f / 256.0f;
        break;
    case DRLQ_TEX_BLACK_LQ:
        TexS0 = 0.9f + 0.5f / 256.0f;
        break;
    }

    for (PosNo = 0; PosNo < 2; PosNo++) {       /* 0: where the drop is, 1: the end behind it */
        sgVectorCopy(Pos, pPtcl->Pos);
        if (PosNo != 0) {
            if (pPtcl->RippleTimer <= 0.0f) {
                sgVector3Scale(Vec, pPtcl->Spd, -sfSysEnvSPF() * LineLenRate);
                sgVector3Add(Pos, pPtcl->Pos, Vec);
            } else {
                Pos[0] = pPtcl->EndPosX * 0.3f + pPtcl->Pos[0] * 0.7f;
                Pos[2] = pPtcl->EndPosZ * 0.3f + pPtcl->Pos[2] * 0.7f;
                Pos[1] = pCmnDt->FloorY;
            }
        }

        sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
        if (ScrPos[3] < SCR_NEAR) return 0;
        AlphaRate = make_alpha_rate(ScrPos[3]);
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        for (VtNo = 0; VtNo < 2; VtNo++) {
            n = PosNo * 2 + VtNo;
            v[n].u = TexS0;
            if (PosNo == 0) v[n].v = 127.5f / 256.0f;
            else v[n].v = 64.5f / 256.0f;
            v[n].col = PTCL_RGBA(pCmnDt->RGBA[0], pCmnDt->RGBA[1], pCmnDt->RGBA[2], pCmnDt->RGBA[3] * AlphaRate);
            if (VtNo == 1) {
                if (PosNo == 1) ScrPos[0] += AfterLineWidth;
                else ScrPos[0] += FrontLineWidth;
            }
            v[n].x = SCR_X(ScrPos[0]);
            v[n].y = SCR_Y(ScrPos[1]);
            v[n].z = ScrPos[2];
        }
    }
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    return 1;
}

/* The ring on the floor: a flat square that grows to RippleMaxSize and fades in the last 0.4 of its time. Returns 1 if there is something to draw. */
// XBOX 0x0003bcb0 PC 0x00434660
static int Make_RippleLiquidOnFloor_Packet(DropLiquidPtcl *pPtcl, DropLiquidCmnData *pCmnDt, float Wld2ScrMat[4][4])
{
    sgVec4 CenterPos;
    float RippleSize;
    float TimeAlphaRate;
    int VtNo;
    float RRate;
    float inv_w;
    float AddX, AddZ;
    float AddS, AddT;
    sgVec4 Pos;
    sgVec4 ScrPos;
    pcVertex v[4];

    RRate = pPtcl->RippleTimer * (1.0f / pCmnDt->RippleLifeTime);
    RippleSize = RRate * pCmnDt->RippleMaxSize;
    TimeAlphaRate = (pCmnDt->RippleLifeTime - pPtcl->RippleTimer) * (1.0f / (pCmnDt->RippleLifeTime * 0.4f));
    if (TimeAlphaRate > 1.0f) TimeAlphaRate = 1.0f;
    if (TimeAlphaRate <= 0.0f) return 0;

    /* despite its name CenterPos is the first corner */
    CenterPos[0] = pPtcl->EndPosX * 0.4f + pPtcl->Pos[0] * 0.6f - RippleSize * 0.5f;
    CenterPos[2] = pPtcl->EndPosZ * 0.4f + pPtcl->Pos[2] * 0.6f - RippleSize * 0.5f;
    CenterPos[1] = pCmnDt->FloorY;
    CenterPos[3] = 1.0f;

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgVectorCopy(Pos, CenterPos);
        switch (VtNo) {
        default:
            ;                                   /* never reached: VtNo is 0 to 3. MATCH: a label of its own; without it 516 bytes differ */
        /* fall through */
        case 0:                                 /* the corner itself */
            AddS = 0.0f;
            AddT = 0.0f;
            AddX = 0.0f;
            AddZ = 0.0f;
            break;
        case 1:                                 /* along x from it */
            AddS = 63.0f / 256.0f;
            AddT = 0.0f;
            AddX = RippleSize;
            AddZ = 0.0f;
            break;
        case 2:                                 /* along z */
            AddS = 0.0f;
            AddT = 63.0f / 256.0f;
            AddX = 0.0f;
            AddZ = RippleSize;
            break;
        case 3:                                 /* along both */
            AddS = 63.0f / 256.0f;
            AddT = 63.0f / 256.0f;
            AddX = RippleSize;
            AddZ = RippleSize;
            break;
        }
        Pos[0] += AddX;
        Pos[2] += AddZ;

        sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = AddS + 0.5f / 256.0f;
        v[VtNo].v = AddT + 64.5f / 256.0f;
        v[VtNo].col = PTCL_RGBA(pCmnDt->RGBA[0], pCmnDt->RGBA[1], pCmnDt->RGBA[2], pCmnDt->RGBA[3] * TimeAlphaRate);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
