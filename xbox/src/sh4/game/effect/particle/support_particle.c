/* sh4/game/effect/particle/support_particle.c: what all particle effects share: the object, the birth and death of particles, and the
   places and speeds they start with. The fog (game_tex_fog.c) has particles of its own and does not use it.

   An effect (fire.c, splay.c, water_ripple.c ...) fills a PtclOrgData and hands it to SupportParticle_sfObjMake, with functions of its own that start
   one particle, move them all and draw them all. From then on calc_regist_func and draw_regist_func run in every frame and call those when they
   are due. The particles are an array, and AlivePtclFlags tells which places of it are in use: the effect's own function ends a particle with
   SupportParticle_OneParticleEnd, and its place is free for a new one. The structures are explained in game_effect.h. */
#include "game_effect.h"
#include <string.h>

unsigned char particle_fog_order = 0;

static void calc_regist_func(sfObj *pObj);
static void draw_regist_func(sfObj *pObj);

/* the numbers the effect was made with; splay.c changes them while its effect runs */
// XBOX 0x00042e40 PC 0x0045c380
PtclOrgData *SupportParticle_OrgData(sfObj *pObj) { return (PtclOrgData *)pObj->work_pt0; }

/* the effect's own data */
// XBOX 0x00042e50 PC 0x0043b920
void *SupportParticle_CmnData(sfObj *pObj)
{
    return ((PtclInfo *)pObj->work_pt0)->pCmnDt;
}

/* Returns a random number from 0 to 1, biased toward DeflectVal. DeflectRate: how strongly, from 0 (not at all) to 1. */
// XBOX 0x00042e70 PC 0x0043b940
float DeflectRandom(float DeflectVal, float DeflectRate)
{
    float RandVal;
    float Val;
    float t, w;

    RandVal = sgMathRandF();
    if (RandVal > DeflectVal) {
        if (DeflectVal == 1.0f) {
            Val = 1.0f;
        } else {
            w = 1.0f - DeflectVal;
            t = (RandVal - DeflectVal) / w;
            Val = DeflectVal + w * (t * t * t);
        }
    } else {
        if (DeflectVal == 0.0f) {
            Val = 0.0f;
        } else {
            t = (RandVal - DeflectVal) / DeflectVal;
            Val = DeflectVal + DeflectVal * (t * t * t);
        }
    }
    return Val * DeflectRate + (1.0f - DeflectRate) * RandVal;
}

// XBOX 0x00042f30 PC 0x0043b9f0
void SupportParticle_OneParticleEnd(PtclOrgData *pOrgDt, int PtclNo)
{
    pOrgDt->AlivePtclFlags &= ~((unsigned __int64)1 << PtclNo);
    pOrgDt->EndPtclNum++;
}

/* Returns 1 if the particle is alive.
   BUG (original): the shift is done with 32 bits, so from the 32nd particle on the answer is wrong. No effect has that many (see
   SupportParticle_sfObjMake), so the player never sees it. */
// XBOX 0x00042f70 PC 0x0043ba30
int SupportParticle_OneParticleAliveFlag(PtclOrgData *pOrgDt, int PtclNo)
{
    if (pOrgDt->AlivePtclFlags & (1 << PtclNo)) return 1;
    return 0;
}

/* Makes the object of an effect and returns it, or 0 if there is none free. The particles must fit into the object's own memory of 1 KB, behind
   PtclInfo and the effect's data. An effect gets as many as fit, up to 64; with the particles of this game (0x2c to 0x58 bytes) that is never
   more than 18. */
// XBOX 0x00043510 PC 0x0043c130
sfObj *SupportParticle_sfObjMake(PtclOrgData *pInputOrgDt, int SizeOfCmnDt, void *pCmnDt, int SizeOfPtcl, PtclGenerateFunc OnePtclGenerateFunc,
                                 PtclKillFunc KillAllPtclChkFunc, PtclAllFunc CalcPtclFunc, PtclAllFunc DrawPtclFunc)
{
    sfObj *pObj;
    PtclInfo *pInfo;

    pObj = sfObjAllocate();
    if (pObj == 0) return 0;

    sfObjConstruct(pObj, calc_regist_func);
    if (!particle_fog_order) GameObjConstruct(pObj, GAME_OBJ_TYPE_EFFECT);
    else GameObjConstruct(pObj, GAME_OBJ_TYPE_FOG);
    GameObjSetRenderFunc(pObj, draw_regist_func);
    if (pInputOrgDt->ForDemoFlag) sfObjSetThread(pObj, GAME_THREAD_DEMO);

    pObj->work_pt0 = sfObjWorkAllocateAlign16(pObj, sizeof(PtclInfo));
    pInfo = (PtclInfo *)pObj->work_pt0;
    if (SizeOfCmnDt == 0) {
        pInfo->pCmnDt = 0;
    } else {
        pInfo->pCmnDt = sfObjWorkAllocateAlign16(pObj, SizeOfCmnDt);
        memcpy(pInfo->pCmnDt, pCmnDt, SizeOfCmnDt);
    }

    pInfo->SizeOfPtcl = SizeOfPtcl;
    pInfo->OnePtclGenerateFunc = OnePtclGenerateFunc;
    pInfo->KillAllPtclChkFunc = KillAllPtclChkFunc;
    pInfo->CalcPtclFunc = CalcPtclFunc;
    pInfo->DrawPtclFunc = DrawPtclFunc;

    for (pInfo->AllocPtclNum = 64; pInfo->AllocPtclNum > 0; pInfo->AllocPtclNum--) {
        pInfo->PtclAry = sfObjWorkAllocateAlign16(pObj, SizeOfPtcl * pInfo->AllocPtclNum);
        if (pInfo->PtclAry) break;
    }
    if (pInfo->AllocPtclNum <= 0) return 0;

    memcpy(&pInfo->OrgDt, pInputOrgDt, sizeof(PtclOrgData));
    pInfo->OrgDt.GenPos[3] = 1.0f;
    pInfo->OrgDt.IntervalSubTimer = 0.0f;
    pInfo->OrgDt.AlreadyGenPtclNum = 0;
    pInfo->OrgDt.EndPtclNum = 0;
    pInfo->OrgDt.AlivePtclFlags = 0;
    pInfo->OrgDt.DrawOffFlag = 0;
    return pObj;
}

/* One frame of an effect: starts new particles, moves all of them, and takes the object away when the effect is over. GenWaitSubTimer above 0: the
   effect still waits. Below 0: that many seconds are calculated in this one frame, so that the effect is in full swing when it is first seen. */
// XBOX 0x00042fa0 PC 0x0043ba60
static void calc_regist_func(sfObj *pObj)
{
    PtclInfo *pInfo = (PtclInfo *)pObj->work_pt0;
    PtclOrgData *pOrgDt = &pInfo->OrgDt;
    int PtclNo;
    unsigned __int64 ChkBit;
    unsigned __int64 AliveFlags;

    if (pOrgDt->GenWaitSubTimer > 0.0f) {
        pOrgDt->GenWaitSubTimer -= sfSysEnvSPF();
        if (pOrgDt->GenWaitSubTimer <= 0.0f) pOrgDt->GenWaitSubTimer = 0.0f;
        pOrgDt->DrawOffFlag = 1;
        return;
    }

    pOrgDt->DrawOffFlag = 0;
    if (pOrgDt->GenPtclNum == PTCL_NUM_ALL) pOrgDt->GenPtclNum = pInfo->AllocPtclNum;
    do {                                        /* more than once only while GenWaitSubTimer is below 0 */
        /* It is time for a new particle: it takes the first free place. With GenIntervalTime 0 all free places are filled at once. */
        if (pOrgDt->IntervalSubTimer <= 0.0f && (pOrgDt->GenPtclNum == PTCL_NUM_ENDLESS || pOrgDt->AlreadyGenPtclNum < pOrgDt->GenPtclNum)) {
            AliveFlags = pOrgDt->AlivePtclFlags;
            for (PtclNo = 0, ChkBit = 1; PtclNo < pInfo->AllocPtclNum; PtclNo++, ChkBit <<= 1) {
                if (!(AliveFlags & ChkBit)) {
                    pInfo->OnePtclGenerateFunc((char *)pInfo->PtclAry + PtclNo * pInfo->SizeOfPtcl, pOrgDt, pInfo->pCmnDt);
                    pOrgDt->AlivePtclFlags |= ChkBit;
                    pOrgDt->AlreadyGenPtclNum++;
                    if (pOrgDt->GenIntervalTime != 0.0f) break;
                }
            }
            pOrgDt->IntervalSubTimer = pOrgDt->GenIntervalTime * (0.8f + sgMathRandF() * 0.8);          /* 0.8 to 1.6 times */
        }

        pInfo->CalcPtclFunc(pInfo->PtclAry, pInfo->AllocPtclNum, pOrgDt, pInfo->pCmnDt);
        pOrgDt->IntervalSubTimer -= sfSysEnvSPF();

        /* The effect is over if its own function says so (only fall_water.c has one, and that never does), or if all its particles have lived. */
        if (pInfo->KillAllPtclChkFunc && pInfo->KillAllPtclChkFunc(pInfo->PtclAry, pInfo->AllocPtclNum, pOrgDt, pInfo->pCmnDt) == 1) {
            GameObjDestruct(pObj);
            return;
        }
        if (pOrgDt->GenPtclNum != PTCL_NUM_ENDLESS && pOrgDt->EndPtclNum >= pOrgDt->GenPtclNum) {
            GameObjDestruct(pObj);
            return;
        }

        pOrgDt->GenWaitSubTimer += sfSysEnvSPF();
        if (pOrgDt->GenWaitSubTimer >= 0.0f) pOrgDt->GenWaitSubTimer = 0.0f;
    } while (pOrgDt->GenWaitSubTimer < 0.0f);
}

// XBOX 0x00043180 PC 0x0043bc50
static void draw_regist_func(sfObj *pObj)
{
    PtclInfo *pInfo = (PtclInfo *)pObj->work_pt0;

    if (pInfo->OrgDt.DrawOffFlag == 0) pInfo->DrawPtclFunc(pInfo->PtclAry, pInfo->AllocPtclNum, &pInfo->OrgDt, pInfo->pCmnDt);
}

/* A point of the parallelogram the particles come from. Vec1Rate and Vec2Rate, 0 to 1: how far along each of its two sides. */
// XBOX 0x000431c0 PC 0x0043bc90
void SupportParticle_MkGeneratePos(float *Pos, PtclOrgData *pOrgDt, float Vec1Rate, float Vec2Rate)
{
    sgVec4 Vec1;
    sgVec4 Vec2;

    sgVector3Scale(Vec1, pOrgDt->GenPlaneVec1, Vec1Rate);
    sgVector3Scale(Vec2, pOrgDt->GenPlaneVec2, Vec2Rate);
    sgVector3Add(Pos, pOrgDt->GenPos, Vec1);
    sgVector3Add(Pos, Pos, Vec2);
}

/* A point of an ellipse around GenPos; GenPlaneVec1 and GenPlaneVec2 are its half axes. RadiusRate: 0 the middle, 1 the edge. */
// XBOX 0x00043220 PC 0x0043bd10
void SupportParticle_MkGeneratePos_Circuler(float *Pos, PtclOrgData *pOrgDt, float Angle, float RadiusRate)
{
    sgVec4 Vec;

    sgVectorCopy(Pos, pOrgDt->GenPos);
    Pos[3] = 1.0f;
    sgVector3Scale(Vec, pOrgDt->GenPlaneVec1, RadiusRate * sgMathCosF(Angle));
    sgVector3Add(Pos, Pos, Vec);
    sgVector3Scale(Vec, pOrgDt->GenPlaneVec2, RadiusRate * sgMathSinF(Angle));
    sgVector3Add(Pos, Pos, Vec);
}

/* A speed at random between MinGenSpd and MaxGenSpd, in the direction GenDirVec turned to any side by up to SpreadAng. */
// XBOX 0x000432c0 PC 0x0043bdc0
void SupportParticle_MkGenerateSpd(float *SpdVec, PtclOrgData *pOrgDt)
{
    float SpdVal;
    sgVec4 DirVec;
    sgVec4 RandVec;
    sgVec4 SpreadVec;
    float OfsAng;

    SpdVal = (pOrgDt->MaxGenSpd - pOrgDt->MinGenSpd) * sgMathRandF() + pOrgDt->MinGenSpd;
    sgVector3Normalize(DirVec, pOrgDt->GenDirVec);
    if (pOrgDt->SpreadAng > 0.0f) {
        OfsAng = pOrgDt->SpreadAng * sgMathRandF();
        RandVec[0] = 2.0f * (sgMathRandF() - 0.5f);
        RandVec[1] = 2.0f * (sgMathRandF() - 0.5f);
        RandVec[2] = 2.0f * (sgMathRandF() - 0.5f);
        sgVector3Cross(SpreadVec, DirVec, RandVec);
        sgVector3Normalize(SpreadVec, SpreadVec);
        sgVector3Scale(SpreadVec, SpreadVec, sgMathSinF(OfsAng));
        sgVector3Scale(DirVec, DirVec, sgMathCosF(OfsAng));
        sgVector3Add(DirVec, DirVec, SpreadVec);
    }
    sgVector3Scale(SpdVec, DirVec, SpdVal);
}

/* The acceleration that the air gives a particle at ChkPos. The places in pData are counted from DataOfsVec; AffectRate multiplies the whole. A place
   that attracts pulls the harder the farther away the particle is, but only within EffRange, and up or down with a fifth of the force. A place with
   wind gives its AccelVec anywhere within EffRange. Only the smoke of the burnt house uses this (smoke_rising.c). */
// XBOX 0x000433d0 PC 0x0043bf50
void SupportParticle_MkAirAccelVector(float *AccVec, float *ChkPos, AirData *pData, float *DataOfsVec, float AffectRate)
{
    int No;
    float Dist;
    sgVec4 ChkDataLclPos;
    sgVec4 Vec;
    AirAttractArea *pAtt;
    float AccVal;
    AirFlowArea *pFlow;

    sgVector3Sub(ChkDataLclPos, ChkPos, DataOfsVec);
    sgVectorCopy(AccVec, sg_vector_zero);

    for (No = 0; No < pData->AttractNum; No++) {
        pAtt = &pData->AttractAry[No];
        sgVector3Sub(Vec, pAtt->Pos, ChkDataLclPos);
        Dist = sgVector3Length(Vec);
        if (Dist >= pAtt->EffRange) continue;
        AccVal = pAtt->AttVal / pAtt->EffRange;
        sgVector3Scale(Vec, Vec, AccVal * AffectRate);
        Vec[1] *= 0.2f;
        sgVector3Add(AccVec, AccVec, Vec);
    }

    for (No = 0; No < pData->FlowNum; No++) {
        pFlow = &pData->FlowAry[No];
        sgVector3Sub(Vec, pFlow->Pos, ChkDataLclPos);
        Dist = sgVector3Length(Vec);
        if (Dist >= pFlow->EffRange) continue;
        sgVector3Scale(Vec, pFlow->AccelVec, AffectRate);
        sgVector3Add(AccVec, AccVec, Vec);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
