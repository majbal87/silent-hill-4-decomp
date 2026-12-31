/* sh4/game/effect/particle/line_spark.c: a burst of sparks. Each is a short line that flies off, falls and fades. Only the electric chair uses it
   (electric_chair.c), in a demo. How particles are started and kept: support_particle.c. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"
#include <string.h>

typedef struct {
    float MaxLifeTime;                          /* 0 */
    unsigned char SparkRgba[4];                 /* 4 */
} LineSparkCmnData;                             /* 0x8 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 Spd;                                 /* 10 */
    sgVec4 AfterPos;                            /* 20 not used */
    float Timer;                                /* 30 */
    float LifeTime;                             /* 34 */
    int RandVal;                                /* 38 not used */
} LineSparkPtcl;                                /* 0x3c bytes */

static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn);
static void LineSparkPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static void LineSparkPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn);
static int Make_LineSpark_Packet(LineSparkPtcl *pPtcl, LineSparkCmnData *pCmnDt, float Wld2ScrMat[4][4]);

static unsigned char DefaultRgba[4] = { 0x78, 0x3c, 0x0a, 0x96 };        /* not used; electric_chair.c has the same color */

/* As many sparks as the memory of one object holds, which is 14, all at once from one point. GenSpdVec is the direction and the highest speed, the
   slowest have half of it. */
// XBOX 0x00040410 PC 0x00438eb0
void LineSparkPartircle_LineSparkMake(float *GenCenterPos, unsigned char *SparkRgba, float *GenSpdVec, float SpreadAng, float MaxLifeTime,
                                      unsigned int DemoFlag)
{
    PtclOrgData OrgDt;
    LineSparkCmnData CmnData;

    sgVectorCopy(OrgDt.GenPos, GenCenterPos);
    OrgDt.GenPos[3] = 1.0f;
    sgVectorCopy(OrgDt.GenPlaneVec1, sg_vector_zero);
    sgVectorCopy(OrgDt.GenPlaneVec2, sg_vector_zero);
    sgVectorCopy(OrgDt.GenDirVec, GenSpdVec);
    OrgDt.GenPtclNum = PTCL_NUM_ALL;
    OrgDt.GenIntervalTime = 0.0f;
    OrgDt.GenWaitSubTimer = 0.0f;
    OrgDt.SpreadAng = SpreadAng;
    OrgDt.MaxGenSpd = sgVector3Length(GenSpdVec);
    OrgDt.MinGenSpd = OrgDt.MaxGenSpd * 0.5f;
    OrgDt.TexFileNo = PTCL_TEX_SPARK_FILE;
    OrgDt.TexNo = PTCL_TEX_SPARK_FILE;
    OrgDt.ForDemoFlag = DemoFlag != 0;
    CmnData.MaxLifeTime = MaxLifeTime;
    CmnData.SparkRgba[0] = SparkRgba[0];
    CmnData.SparkRgba[1] = SparkRgba[1];
    CmnData.SparkRgba[2] = SparkRgba[2];
    CmnData.SparkRgba[3] = SparkRgba[3];
    SupportParticle_sfObjMake(&OrgDt, sizeof(LineSparkCmnData), &CmnData, sizeof(LineSparkPtcl), Generate_OnePtcl, 0, LineSparkPtcl_Calc,
                              LineSparkPtcl_Draw);
}

// XBOX 0x0003ff90 PC 0x00438a10
static void Generate_OnePtcl(void *PtclAdr, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    LineSparkPtcl *pPtcl = PtclAdr;
    LineSparkCmnData *pCmnDt = pHeadCmn;

    memset(pPtcl, 0, sizeof(LineSparkPtcl));
    SupportParticle_MkGeneratePos(pPtcl->Pos, pOrgDt, 0.0f, 0.0f);
    SupportParticle_MkGenerateSpd(pPtcl->Spd, pOrgDt);
    pPtcl->Timer = 0.0f;
    pPtcl->LifeTime = pCmnDt->MaxLifeTime * (0.6f + 0.4f * sgMathRandF());
    pPtcl->RandVal = rand();
}

// XBOX 0x0003fff0 PC 0x00438a80
static void LineSparkPtcl_Calc(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    LineSparkPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    LineSparkPtcl *pPtcl;
    sgVec4 MvVec;

    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        pPtcl = &PtclAry[PtclNo];
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;

        pPtcl->Timer += sfSysEnvSPF();
        pPtcl->Spd[1] += 1372.0f * sfSysEnvSPF();     /* 0.7 of the earth's 9.8 m a second squared */
        sgVector3Scale(pPtcl->Spd, pPtcl->Spd, 1.0f - 5.0f * sfSysEnvSPF());
        sgVector3Scale(MvVec, pPtcl->Spd, sfSysEnvSPF());
        sgVector3Add(pPtcl->Pos, pPtcl->Pos, MvVec);
        if (pPtcl->Timer > pPtcl->LifeTime) SupportParticle_OneParticleEnd(pOrgDt, PtclNo);
    }
}

// XBOX 0x00040320 PC 0x00438dc0
static void LineSparkPtcl_Draw(void *pHeadPtcl, int PtclNum, PtclOrgData *pOrgDt, void *pHeadCmn)
{
    LineSparkPtcl *PtclAry = pHeadPtcl;
    int PtclNo;
    LineSparkCmnData *pCmnDt = pHeadCmn;
    sgMat4 Wld2ScrMat;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn;

    drawn = 0;
    sfCameraGetWorldScreenMatrix(Wld2ScrMat);
    pcPrimClear();
    for (PtclNo = 0; PtclNo < PtclNum; PtclNo++) {
        if (!SupportParticle_OneParticleAliveFlag(pOrgDt, PtclNo)) continue;
        drawn |= Make_LineSpark_Packet(&PtclAry[PtclNo], pCmnDt, Wld2ScrMat);
    }
    if (drawn) {
        pTex = sf2dGetTex(pOrgDt->TexNo, 0);
        cbp = sf2dGetCBP(pOrgDt->TexNo, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        /* added to the picture */
        pcPrimDraw(ALPHA_ADD_80, PRIM_LINE | PRIM_GOURAUD | PRIM_BLEND, TEST_NEAR_ALPHA, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
        pcPrimNoZWrite = 0;
    }
}

/* The spark: a line from where it is to where it will be in the next frame (AfterVec points back, but is taken off instead of added). Its alpha goes
   up by half in the first fifth of its life, falls back at once, stays even until 0.4 and then goes to 0. But the only alpha used is 0x96, and
   pcGsColor cuts all above 0x80: so it shines with full strength until nearly half its life, and only its green goes up and falls back. As it fades
   it gets redder. Returns 0 if one of its ends is too near or beside the picture: then nothing is drawn. */
// XBOX 0x000400b0 PC 0x00438b60
static int Make_LineSpark_Packet(LineSparkPtcl *pPtcl, LineSparkCmnData *pCmnDt, float Wld2ScrMat[4][4])
{
    float inv_w;
    int VtNo;
    float AlphaRate;
    float GreenRate;
    float LifeRate;
    sgVec4 Pos;
    sgVec4 ScrPos;
    sgVec4 AfterVec;
    pcVertex v[2];

    LifeRate = pPtcl->Timer / pPtcl->LifeTime;
    if (LifeRate < 0.2f) AlphaRate = 1.0f + 2.5f * LifeRate;
    else if (LifeRate < 0.4f) AlphaRate = 1.0f;
    else AlphaRate = 1.6666666f * (1.0f - LifeRate);
    if (AlphaRate < 0.0f) AlphaRate = 0.0f;
    GreenRate = 0.2f + 0.8f * AlphaRate;

    for (VtNo = 0; VtNo < 2; VtNo++) {
        sgVectorCopy(Pos, pPtcl->Pos);
        if (VtNo != 0) {
            sgVector3Scale(AfterVec, pPtcl->Spd, -sfSysEnvSPF());
            sgVector3Sub(Pos, Pos, AfterVec);
        }

        sgMatrixMulVector(ScrPos, Wld2ScrMat, Pos);
        if (ScrPos[3] < SCR_NEAR) return 0;     /* XBOX: a spark with an end too near or beside the picture is left out; the PC draws all */
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = 8.0f / 256.0f;
        if (VtNo != 0) v[VtNo].v = 159.5f / 256.0f;
        else v[VtNo].v = 128.5f / 256.0f;
        /* XBOX: the color as it is; the PC doubles all four */
        v[VtNo].col = PTCL_RGBA(pCmnDt->SparkRgba[0], (unsigned int)(pCmnDt->SparkRgba[1] * GreenRate), pCmnDt->SparkRgba[2],
                                (unsigned int)(pCmnDt->SparkRgba[3] * AlphaRate));
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
    }
    pcPrimLine(&v[0], &v[1]);
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
