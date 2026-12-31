/* sh4/game/effect/particle/jasper_fire.c: Jasper burns: fires (fire.c) that follow his bones, and more of them on the floor under him.
   All of it is for demo 17 (DemoEventExecFR017): the first fires begin in its first frame, more on his body in frame 950, those on the floor in frame
   1045. From the second frame on JasperFire_FromBody_Renewal puts them in every frame where his bones are. */
#include "game_effect.h"
#include "gamemain.h"
#include "camera_funcs.h"

#define JASPER_CHARA_ID 309                     /* his model in the demo in which he burns, gei_zk in game_demo.c */
#define BONE_ON_FLOOR (-1)                      /* FireSklPos.BoneNo: on the floor under bone 8; which one that is is not known */

typedef struct {
    float LocalPos[4];                          /* 00 from the bone */
    short BoneNo;                               /* 10 the bone's number, or BONE_ON_FLOOR */
    float FireHeight;                           /* 14 */
    float FireWidth;                            /* 18 */
    float ChgColTime;                           /* 1c */
    FireWork Work;                              /* 20 */
} FireSklPos;                                   /* 0x60 bytes */

static void TransLocal2WldPos_ByCharaBoneData(float *WldPos, float *LclPos, sfCharacter *pChr, int BoneNo, float FloorY);

/* the first fires */
static FireSklPos SklPosData1[13] = {
    { { 40.0f, -15.0f, 20.0f, 1.0f }, 13, METER(0.4f), METER(0.2f), 0.0f },
    { { 25.0f, -10.0f, -10.0f, 1.0f }, 18, METER(0.5f), METER(0.2f), 0.3f },
    { { 50.0f, 0.0f, -10.0f, 1.0f }, 18, METER(0.3f), METER(0.15f), 0.2f },
    { { -10.0f, -35.0f, -30.0f, 1.0f }, 9, METER(1.0f), METER(0.3f), 0.0f },
    { { 20.0f, -25.0f, 30.0f, 1.0f }, 9, METER(0.5f), METER(0.3f), 0.3f },
    { { -10.0f, -15.0f, -30.0f, 1.0f }, 9, METER(0.7f), METER(0.45f), 0.0f },
    { { -40.0f, -10.0f, 15.0f, 1.0f }, 9, METER(0.7f), METER(0.4f), 0.0f },
    { { 40.0f, 5.0f, 15.0f, 1.0f }, 9, METER(0.7f), METER(0.25f), 0.2f },
    { { -10.0f, 0.0f, 30.0f, 1.0f }, 1, METER(1.4f), METER(0.45f), 0.05f },
    { { 10.0f, 10.0f, 30.0f, 1.0f }, 1, METER(0.7f), METER(0.3f), 0.25f },
    { { 20.0f, 25.0f, 30.0f, 1.0f }, 1, METER(0.8f), METER(0.22f), 0.0f },
    { { 0.0f, 0.0f, 30.0f, 1.0f }, 5, METER(0.8f), METER(0.15f), 0.15f },
    { { 0.0f, 40.0f, 0.0f, 1.0f }, 2, METER(0.6f), METER(0.2f), 0.15f }
};
/* when it gets worse */
static FireSklPos SklPosData2[3] = {
    { { 25.0f, -5.0f, 30.0f, 1.0f }, 9, 340.0f, METER(0.7f), 0.5f },
    { { -25.0f, 5.0f, 30.0f, 1.0f }, 9, 340.0f, METER(0.8f), 0.5f },
    { { -26.0f, 60.0f, 30.0f, 1.0f }, 1, METER(2.0f), METER(0.7f), 0.5f }
};
static FireSklPos FloorPosData[5] = {
    { { 20.0f, 0.0f, 120.0f, 1.0f }, BONE_ON_FLOOR, METER(1.6f), METER(0.8f), 0.1f },
    { { -70.0f, 0.0f, 110.0f, 1.0f }, BONE_ON_FLOOR, METER(1.0f), METER(0.6f), 0.1f },
    { { 60.0f, 0.0f, 100.0f, 1.0f }, BONE_ON_FLOOR, METER(0.8f), METER(0.3f), 0.1f },
    { { -100.0f, 0.0f, 100.0f, 1.0f }, BONE_ON_FLOOR, METER(1.2f), METER(0.5f), 0.1f },
    { { 130.0f, 0.0f, 130.0f, 1.0f }, BONE_ON_FLOOR, METER(0.4f), METER(0.2f), 0.1f }
};

#define ARRAY_NUM(a) (sizeof(a) / sizeof((a)[0]))

// XBOX 0x0003fc40 PC 0x00438650
void JasperFire_FromBody_Genarate(int DemoFlag)
{
    int No;
    FireWork *pFW;

    for (No = 0; No < ARRAY_NUM(SklPosData1); No++) {
        pFW = &SklPosData1[No].Work;
        Fire_GenerateInit(pFW, SklPosData1[No].FireHeight, DemoFlag != 0);
        pFW->BrightRate = 0.65f;
        pFW->MaxPolyWidth = SklPosData1[No].FireWidth;
        pFW->ChgColTime = SklPosData1[No].ChgColTime;
    }
}

// XBOX 0x0003fc90 PC 0x004386a0
void JasperFire_FromBody_PowerUp(int DemoFlag)
{
    sfCharacter *pChr;
    int No;
    FireWork *pFW;

    pChr = DemoGetsfCharacter(JASPER_CHARA_ID);
    if (!pChr) return;
    for (No = 0; No < ARRAY_NUM(SklPosData2); No++) {
        sfCharacterBone(pChr, SklPosData2[No].BoneNo);          /* its answer is not used */
        pFW = &SklPosData2[No].Work;
        Fire_GenerateInit(pFW, SklPosData2[No].FireHeight, DemoFlag != 0);
        pFW->BrightRate = 0.7f;                 /* replaced below */
        pFW->MaxPolyWidth = SklPosData2[No].FireWidth;
        pFW->ChgColTime = SklPosData2[No].ChgColTime;
        pFW->BrightRate = 1.3f;
    }
}

// XBOX 0x0003fd10 PC 0x00438720
void JasperFire_FromFloor_Generate(int DemoFlag)
{
    sfCharacter *pChr;
    int No;
    FireWork *pFW;

    pChr = DemoGetsfCharacter(JASPER_CHARA_ID);
    if (!pChr) return;
    for (No = 0; No < ARRAY_NUM(FloorPosData); No++) {
        sfCharacterBone(pChr, FloorPosData[No].BoneNo);         /* its answer is not used */
        pFW = &FloorPosData[No].Work;
        Fire_GenerateInit(pFW, FloorPosData[No].FireHeight, DemoFlag != 0);
        pFW->BrightRate = 0.7f;
        pFW->MaxPolyWidth = FloorPosData[No].FireWidth;
        pFW->ChgColTime = FloorPosData[No].ChgColTime;
        pFW->BrightRate = 0.7f;
    }
}

// XBOX 0x0003fd90 PC 0x004387a0
void JasperFire_FromBody_Renewal(void)
{
    sfCharacter *pChr;
    int No;

    pChr = DemoGetsfCharacter(JASPER_CHARA_ID);
    if (!pChr) return;
    for (No = 0; No < ARRAY_NUM(SklPosData1); No++) {
        FireSklPos *pSklPos = &SklPosData1[No];
        sgVec4 WldPos;
        TransLocal2WldPos_ByCharaBoneData(WldPos, pSklPos->LocalPos, pChr, pSklPos->BoneNo, 0.0f);
        FIRE_MOVE(&pSklPos->Work, WldPos);
    }
    for (No = 0; No < ARRAY_NUM(SklPosData2); No++) {
        FireSklPos *pSklPos = &SklPosData2[No];
        sgVec4 WldPos;
        TransLocal2WldPos_ByCharaBoneData(WldPos, pSklPos->LocalPos, pChr, pSklPos->BoneNo, 0.0f);
        FIRE_MOVE(&pSklPos->Work, WldPos);
    }
    for (No = 0; No < ARRAY_NUM(FloorPosData); No++) {
        FireSklPos *pSklPos = &FloorPosData[No];
        sgVec4 WldPos;
        TransLocal2WldPos_ByCharaBoneData(WldPos, pSklPos->LocalPos, pChr, pSklPos->BoneNo, 0.0f);
        FIRE_MOVE(&pSklPos->Work, WldPos);
    }
}

/* Turns a place measured from a bone into one in the world; BoneNo BONE_ON_FLOOR: from bone 8, but at the height FloorY. That a place stays as it
   is without a character is never needed: the callers stop before. */
static void TransLocal2WldPos_ByCharaBoneData(float *WldPos, float *LclPos, sfCharacter *pChr, int BoneNo, float FloorY)
{
    if (pChr == 0) {
        sgVectorCopy(WldPos, LclPos);
    } else {
        sgBone *pBone;
        if (BoneNo == BONE_ON_FLOOR) pBone = sfCharacterBone(pChr, 8);
        else pBone = sfCharacterBone(pChr, BoneNo);
        sgBoneRotTransVector3(WldPos, pBone, LclPos);
        if (BoneNo == BONE_ON_FLOOR) WldPos[1] = FloorY;
    }
    WldPos[3] = 1.0f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
