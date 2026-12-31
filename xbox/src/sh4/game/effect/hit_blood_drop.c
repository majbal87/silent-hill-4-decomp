/* sh4/game/effect/hit_blood_drop.c: the spots of blood on the floor. When somebody is hit, a drop flies out of the wound. It is never drawn;
   but where its way meets the floor a spot spreads, stays, and fades until it is taken away, at the latest 80 seconds after the hit.

   HitBloodDrop_SetDrop starts a drop. There is room for 48; if all are in use, the oldest is taken. game_anotherworld.c makes the object that calls
   HitBloodDrop_CalcAll and _DrawAll in every frame. The splash in the air is another effect (hit_blood_splash.c). */
#include "game_effect.h"
#include "game_misc.h"
#include "camera_funcs.h"
#include <string.h>

#define USE_OBJ_NUM 3                           /* the drops live in the work memory of three objects */
#define OBJ_DROP_NUM 16

/* HBDrop.Step */
#define DROP_FLIES 0                            /* where it will land is not known yet */
#define DROP_FALLS 1                            /* it is known: it waits until the drop would be there */
#define DROP_LIES  2                            /* the spot is on the floor, the only step that is drawn */

typedef struct {
    ListNode Node;                              /* 00 */
    unsigned char Step;                         /* 0c DROP_FLIES, _FALLS or _LIES */
    unsigned char ByteAngY;                     /* 0d how the spot is turned; 256: a full turn */
    unsigned char UsePicNo;                     /* 0e one of four pictures, 0 to 3 */
    unsigned char BackCamFastFadeAddDTMul;      /* 0f 0 to 6: it ages so much faster while it lies 5 m or more behind the camera */
    float Timer;                                /* 10 its age in seconds */
    float Size;                                 /* 14 of the spot, from corner to corner */
    union {
        float OrgXYZ[3];                        /* 18 at first the wound ... */
        float FloorXYZ[3];                      /*    ... and from DROP_FALLS on the place on the floor */
    };
    float SpdXYZ[3];                            /* 24 */
    float CalcFloorPosTime;                     /* 30 the age at which the place is looked for: 0 to 0.15 */
    float StartAppearTime;                      /* 34 the age at which the drop is on the floor */
} HBDrop;                                       /* 0x38 bytes */

typedef struct {
    char start_chk_str[8];                      /* 00 never read */
    sfObj *pUseObjAry[USE_OBJ_NUM];             /* 08 */
    ListInfo FreeListInfo;                      /* 14 */
    ListInfo UseListInfo;                       /* 1c the newest first */
} HBDropWork;                                   /* 0x24 bytes */

static HBDropWork DropW;

static void init_HBDropWork_list(HBDropWork *pW);
static void InitDropData(HBDrop *pDrop, float *SplashPos, float *SplashVec, float *CharaSpd, float size);
static int calc_and_set_hit_floor_pos(HBDrop *pDrop);
static void remove_drop_node(ListNode *pNode, HBDropWork *pW);
static void draw_blood_drop_on_floor(void **ppPk, HBDrop *pDrop, sgTexData *pTex);

// XBOX 0x00037910 PC 0x00430470
void HitBloodDrop_AllocObjAndInit(void)
{
    HBDropWork *pW = &DropW;
    int ObjNo;
    sfObj *pObj;

    memset(pW, 0, sizeof(HBDropWork));
    strcpy(pW->start_chk_str, "SysRun");
    for (ObjNo = 0; ObjNo < USE_OBJ_NUM; ObjNo++) {
        pObj = sfObjAllocate();
        pW->pUseObjAry[ObjNo] = pObj;
        sfObjConstruct(pObj, sfObjFuncDummy);
        GameObjConstruct(pObj, GAME_OBJ_TYPE_EFFECT);
    }
    init_HBDropWork_list(pW);
}

// XBOX 0x000370d0 PC 0x0042fc60
static void init_HBDropWork_list(HBDropWork *pW)
{
    int ObjNo;
    HBDrop *DropAry;
    HBDrop *pDrop;
    int DropNo;

    ListInit(&pW->FreeListInfo);
    ListInit(&pW->UseListInfo);
    for (ObjNo = 0; ObjNo < USE_OBJ_NUM; ObjNo++) {
        DropAry = (HBDrop *)sfObjWorkAllocate(pW->pUseObjAry[ObjNo], sizeof(HBDrop) * OBJ_DROP_NUM);
        pDrop = DropAry;
        for (DropNo = 0; DropNo < OBJ_DROP_NUM; DropNo++, pDrop++) {
            ListNodeInit(&pDrop->Node, pDrop);
            ListAddLast(&pW->FreeListInfo, &pDrop->Node);
        }
    }
}

/* SplashPos: the wound. SplashVec: the direction the blood flies in. CharaSpd: the speed of the one who bleeds; all who call this hand over 0. */
// XBOX 0x000379b0 PC 0x004304f0
void HitBloodDrop_SetDrop(float *SplashPos, float *SplashVec, float *CharaSpd, float size)
{
    HBDropWork *pW = &DropW;
    ListNode *pNode;

    if (!pW->pUseObjAry[0]) return;

    if (pW->FreeListInfo.Last) {
        pNode = pW->FreeListInfo.Last;
        ListRemove(&pW->FreeListInfo, pNode);
    } else {
        pNode = pW->UseListInfo.Last;
        ListRemove(&pW->UseListInfo, pNode);
    }

    ListAddTop(&pW->UseListInfo, pNode);
    InitDropData(pNode->DataAdr, SplashPos, SplashVec, CharaSpd, size);
}

/* Sideways it goes along SplashVec, at up to 1.2 m a second; down at about 6 m: SplashVec changes that by 5 mm at most, its y is not multiplied. The
   limits of 3 and 8 m are never reached, as CharaSpd is always 0. */
// XBOX 0x00037140 PC 0x0042fcd0
static void InitDropData(HBDrop *pDrop, float *SplashPos, float *SplashVec, float *CharaSpd, float size)
{
    sgVec4 AddVec;

    pDrop->Step = DROP_FLIES;
    pDrop->ByteAngY = rand();
    pDrop->UsePicNo = 4.0f * sgMathRandF();
    pDrop->BackCamFastFadeAddDTMul = 6.5f * sgMathRandF();

    pDrop->OrgXYZ[0] = SplashPos[0];
    pDrop->OrgXYZ[1] = SplashPos[1];
    pDrop->OrgXYZ[2] = SplashPos[2];

    sgVectorCopy(AddVec, SplashVec);
    sgVector3Normalize(AddVec, AddVec);
    pDrop->SpdXYZ[0] = CharaSpd[0] + METER(1.2f) * AddVec[0];
    pDrop->SpdXYZ[1] = METER(6.0f) + 0.7f * CharaSpd[1] + AddVec[1];
    pDrop->SpdXYZ[2] = CharaSpd[2] + METER(1.2f) * AddVec[2];
    if (pDrop->SpdXYZ[1] > METER(8.0f)) pDrop->SpdXYZ[1] = METER(8.0f);
    if (pDrop->SpdXYZ[1] < METER(3.0f)) pDrop->SpdXYZ[1] = METER(3.0f);

    pDrop->CalcFloorPosTime = 0.15f * sgMathRandF();
    pDrop->Size = size;
    pDrop->Timer = 0.0f;
}

// XBOX 0x00037a80 PC 0x004305c0
void HitBloodDrop_CalcAll(sfObj *obj)
{
    HBDropWork *pW = &DropW;
    ListNode *pNode;
    ListNode *pNext;
    HBDrop *pDrop;
    int hit_floor;

    for (pNode = pW->UseListInfo.Top; pNode; pNode = pNext) {
        pDrop = pNode->DataAdr;
        pNext = pNode->Next;
        switch (pDrop->Step) {
        default:
            ;                                   /* MATCH: a label of its own; without it 71 bytes differ */
            /* fall through */
        case DROP_FLIES:
            if (pDrop->Timer > pDrop->CalcFloorPosTime) {
                hit_floor = calc_and_set_hit_floor_pos(pDrop);
                if (hit_floor) pDrop->Step++;
                else remove_drop_node(pNode, pW);
            }
            break;
        case DROP_FALLS:
            if (pDrop->Timer < pDrop->StartAppearTime) break;
            pDrop->Step++;
            /* fall through */
        case DROP_LIES:
            if (pDrop->Timer > 80.0f) remove_drop_node(pNode, pW);
            break;
        }
        pDrop->Timer += sfSysEnvSPF();
    }
}

/* Follows the drop's way of one second, a straight line, to the first thing of the map it meets. Returns 1 if that is a floor, and sets FloorXYZ and
   StartAppearTime. Returns 0, and there will be no spot, if there is nothing, a wall, a slope of more than 26 degrees, or a polygon of the
   silent material (MH_MATERIAL_MUON). */
// XBOX 0x00037250 PC 0x0042fdd0
static int calc_and_set_hit_floor_pos(HBDrop *pDrop)
{
    sgLine Line;
    sgPlane Plane;
    sgPolygon *poly;
    sgVec4 HitPos;

    Line.start[0] = pDrop->OrgXYZ[0];
    Line.start[1] = pDrop->OrgXYZ[1];
    Line.start[2] = pDrop->OrgXYZ[2];
    Line.start[3] = 1.0f;
    Line.end[0] = pDrop->OrgXYZ[0] + pDrop->SpdXYZ[0];
    Line.end[1] = pDrop->OrgXYZ[1] + pDrop->SpdXYZ[1];
    Line.end[2] = pDrop->OrgXYZ[2] + pDrop->SpdXYZ[2];
    Line.end[3] = 1.0f;

    poly = sfMaphitHybTestLineFrontHit(&Line);
    if (poly) {
        if (sfMaphitPolygonMaterial(poly) == MH_MATERIAL_MUON) return 0;
        sgPolygonGetPlane(poly, &Plane);
        if (Plane.abcd[1] < -0.9f) {            /* flat enough; up is minus */
            sgLineIntersectPlane(&Line, &Plane, HitPos);
            pDrop->StartAppearTime = (HitPos[1] - pDrop->OrgXYZ[1]) / pDrop->SpdXYZ[1];
            /* at least so late that every drop has found its place by then */
            if (pDrop->StartAppearTime < 0.15f + sfSysEnvSPF()) pDrop->StartAppearTime = 0.15f + sfSysEnvSPF();
            pDrop->FloorXYZ[0] = HitPos[0];
            pDrop->FloorXYZ[1] = HitPos[1];
            pDrop->FloorXYZ[2] = HitPos[2];
            return 1;
        }
        return 0;
    }
    return 0;
}

// XBOX 0x00037380 PC 0x0042fee0
static void remove_drop_node(ListNode *pNode, HBDropWork *pW)
{
    ListRemove(&pW->UseListInfo, pNode);
    ListAddTop(&pW->FreeListInfo, pNode);
}

// XBOX 0x00037b00 PC 0x00430650
void HitBloodDrop_DrawAll(sfObj *obj)
{
    ListNode *pNode;
    ListNode *pNext;
    sgTexData *pTex;
    unsigned int cbp;
    HBDrop *pDrop;
    void *pPk;                                  /* the PS2's packet; nothing gives it a value */

    if (pcNoEffects) return;
    if (!DropW.UseListInfo.Top) return;

    pTex = sf2dGetTex(PTCL_TEX_BLOOD_FILE, 0);
    cbp = sf2dGetCBP(PTCL_TEX_BLOOD_FILE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    for (pNode = DropW.UseListInfo.Top; pNode; pNode = pNext) {
        pDrop = pNode->DataAdr;
        pNext = pNode->Next;
        switch (pDrop->Step) {
        case DROP_LIES:
            draw_blood_drop_on_floor(&pPk, pDrop, pTex);
            break;
        }
    }
}

/* The spot spreads by the test of alpha. PolyAlpha makes even the thickest parts of the picture no more than 80, so for the first 0.3 seconds nothing
   passes; then the thickest parts, and within 0.8 seconds nearly all. From the 8th second on it gets paler. */
// XBOX 0x000373e0 PC 0x0042ff40
static void draw_blood_drop_on_floor(void **ppPk, HBDrop *pDrop, sgTexData *pTex)
{
    int AppearModeEndFlag;
    sgMat4 Wld2ScrMat;
    sgVec4 CntrPos;
    sgVec4 ForVec;
    sgVec4 RightVec;
    int TexRowNo;
    int TexClmnNo;
    int PolyAlpha;
    u64 flags;                                  /* TEST, with the limit for alpha */
    int VtNo;
    int Red, Green, Blue;
    float sin_val, cos_val;
    float fa;
    pcVertex v[4];

    if (pDrop->UsePicNo & 2) TexClmnNo = 1;
    else TexClmnNo = 0;
    if (pDrop->UsePicNo & 1) TexRowNo = 1;
    else TexRowNo = 0;

    /* is it still spreading? */
    fa = 0.8f + pDrop->StartAppearTime;
    if (pDrop->Timer < fa) AppearModeEndFlag = 0;
    else AppearModeEndFlag = 1;

    sfCameraGetWorldScreenMatrix(Wld2ScrMat);

    /* a square on the floor, turned by ByteAngY; its corners lie half of Size before, behind and beside the middle, 3 cm above the floor */
    sin_val = sgMathSinF(pDrop->ByteAngY * (RAD(360.0f) / 256.0f));
    cos_val = sgMathCosF(pDrop->ByteAngY * (RAD(360.0f) / 256.0f));
    ForVec[0] = 0.5f * pDrop->Size * sin_val;
    ForVec[1] = 0.0f;
    ForVec[2] = 0.5f * pDrop->Size * cos_val;
    ForVec[3] = 0.0f;
    RightVec[0] = 0.5f * pDrop->Size * cos_val;
    RightVec[1] = 0.0f;
    RightVec[2] = 0.5f * -pDrop->Size * sin_val;
    RightVec[3] = 0.0f;
    CntrPos[0] = pDrop->FloorXYZ[0];
    CntrPos[1] = pDrop->FloorXYZ[1] - METER(0.03f);
    CntrPos[2] = pDrop->FloorXYZ[2];
    CntrPos[3] = 1.0f;

    /* the limit for alpha */
    if (AppearModeEndFlag) {
        fa = 5.0f;
    } else {
        fa = 128.0f - 160.0f * (pDrop->Timer - pDrop->StartAppearTime);
        if (fa > 128.0f) fa = 200.0f;           /* does not occur: Timer is never below StartAppearTime here */
        if (fa <= 5.0f) fa = 5.0f;
    }
    flags = (u64)(unsigned int)fa << 4 | TEST_NEAR_ALPHA;

    switch (miscOptionGetPtr()->blood_col) {
    case BLOOD_COLOR_NORMAL:
        Red = 20; Green = 0; Blue = 0;
        break;
    case BLOOD_COLOR_GREEN:
        Red = 0; Green = 20; Blue = 0;
        break;
    case BLOOD_COLOR_VIOLET:
        Red = 14; Green = 0; Blue = 20;
        break;
    }

    if (AppearModeEndFlag) {
        if (pDrop->Timer < 8.0f) {
            PolyAlpha = 80;
        } else {
            PolyAlpha = 80.0f * (80.0f - pDrop->Timer) / 72.0f;
            if (PolyAlpha < 0) PolyAlpha = 0;
        }
    } else {
        PolyAlpha = 80;
    }

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgVec4 WldPos;
        sgVec4 ScrPos;
        float fs, ft;
        float inv_w;

        if (VtNo & 1) fs = ((TexClmnNo + 1) * 32.0f - 0.5f) / 128.0f;
        else fs = (TexClmnNo * 32.0f + 0.5f) / 128.0f;
        if (VtNo & 2) ft = ((TexRowNo + 1) * 32.0f - 0.5f) / 64.0f;
        else ft = (TexRowNo * 32.0f + 0.5f) / 64.0f;

        switch (VtNo) {
        default:
            ;                                   /* MATCH: a label of its own; without it 39 bytes differ */
            /* fall through */
        case 0:                                 /* in front of the middle */
            sgVectorAdd(WldPos, CntrPos, ForVec);
            break;
        case 1:                                 /* to the right of it */
            sgVectorAdd(WldPos, CntrPos, RightVec);
            break;
        case 2:                                 /* to the left of it */
            sgVectorSub(WldPos, CntrPos, RightVec);
            break;
        case 3:                                 /* behind it */
            sgVectorSub(WldPos, CntrPos, ForVec);
            break;
        }

        sgMatrixMulVector(ScrPos, Wld2ScrMat, WldPos);
        if (VtNo == 0 && ScrPos[3] < METER(-5.0f)) pDrop->Timer += pDrop->BackCamFastFadeAddDTMul * sfSysEnvSPF();

        if (ScrPos[3] < SCR_NEAR) return;
        inv_w = 1.0f / ScrPos[3];
        sgVectorScale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return;

        v[VtNo].col = PTCL_RGBA(Red, Green, Blue, PolyAlpha);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
        v[VtNo].w = 1.0f / inv_w;
        v[VtNo].u = fs;
        v[VtNo].v = ft;
    }

    pcPrimClear();
    pcPrimSetW(1.0f);
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    pcPrimSetW(-1.0f);
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_MIX_80, PRIM_STRIP_TEX, flags, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
    pcPrimNoZWrite = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
