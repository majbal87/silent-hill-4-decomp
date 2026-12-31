/* sh4/game/effect: blood, fog, smoke, sparks, fire, water, the cracks in the walls and the loading screen. A section for each file. The noise and the
   filters over the whole picture: game_filter.h. The enemies' and Eileen's own effects are with them (enemy.h, eileen.h).
   DemoFlag, in many functions: 1: the effect belongs to a demo and runs with the demo's objects.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's.
   Structures the prototype leaves unnamed carry a name of ours. */
#ifndef GAME_EFFECT_H
#define GAME_EFFECT_H
#include "game_objs.h"
#include "sys_env.h"
#include "sys_storage_files.h"                  /* FILE_x: the numbers of the data files */

/* ---------------------------------------------------------------- particle/support_particle.c: what all particle effects share.
   An effect is one object (sfObj). Its work holds PtclInfo, a copy of the effect's own data (the "common data", CmnDt) and the particles.
   As many particles live at once as fit into the object's memory of 1 KB, in this game at most 17 (64 is the limit of AlivePtclFlags). Each effect
   brings functions that start one, move them all and draw them all. */

typedef struct {
    sgVec4 GenPos;                              /* 00 where the particles come from: a parallelogram of two sides ... */
    sgVec4 GenPlaneVec1;                        /* 10 */
    sgVec4 GenPlaneVec2;                        /* 20 */
    sgVec4 GenDirVec;                           /* 30 ... and the direction they leave in */
    float GenPtclWidth;                         /* 40 only fall_water.c sets and reads it */
    int GenPtclNum;                             /* 44 how many in all, or PTCL_NUM_... */
    float GenIntervalTime;                      /* 48 seconds between two; 0: all at once */
    float GenWaitSubTimer;                      /* 4c above 0: seconds until it goes on; below 0: so many seconds are calculated in its first frame */
    float SpreadAng;                            /* 50 so far they stray from GenDirVec */
    float MaxGenSpd, MinGenSpd;                 /* 54 */
    int TexFileNo;                              /* 5c never read: TexNo counts */
    int TexNo;                                  /* 60 PTCL_TEX_... */
    int ForDemoFlag;                            /* 64 */
    int DrawOffFlag;                            /* 68 from here on filled in by support_particle.c. 1: nothing is drawn while GenWaitSubTimer runs */
    float IntervalSubTimer;                     /* 6c */
    int AlreadyGenPtclNum;                      /* 70 */
    int EndPtclNum;                             /* 74 */
    u64 AlivePtclFlags;                         /* 78 a bit for each particle */
} PtclOrgData;                                  /* 0x80 bytes */

/* PtclOrgData.GenPtclNum */
#define PTCL_NUM_ENDLESS (-10)
#define PTCL_NUM_ALL     (-11)                  /* as many as there is memory for */

typedef void (*PtclGenerateFunc)(void *pPtcl, PtclOrgData *pOrgDt, void *pCmnDt);
typedef int (*PtclKillFunc)(void *PtclAry, int PtclNum, PtclOrgData *pOrgDt, void *pCmnDt);             /* 1: end the effect */
typedef void (*PtclAllFunc)(void *PtclAry, int PtclNum, PtclOrgData *pOrgDt, void *pCmnDt);

typedef struct {
    PtclOrgData OrgDt;                          /* 00 */
    void *pCmnDt;                               /* 80 */
    void *PtclAry;                              /* 84 */
    int SizeOfPtcl;                             /* 88 */
    int AllocPtclNum;                           /* 8c */
    PtclGenerateFunc OnePtclGenerateFunc;       /* 90 */
    PtclKillFunc KillAllPtclChkFunc;            /* 94 may be 0 */
    PtclAllFunc CalcPtclFunc;                   /* 98 */
    PtclAllFunc DrawPtclFunc;                   /* 9c */
} PtclInfo;                                     /* 0xa0 bytes */

/* places in the air that pull particles, and places with a wind. PalsAng is never used */
typedef struct { float Pos[3], EffRange, AttVal, PalsAng, pad[2]; } AirAttractArea;     /* 0x20 bytes */
typedef struct { float Pos[3], EffRange, AccelVec[3], PalsAng; } AirFlowArea;           /* 0x20 bytes */
typedef struct {
    AirAttractArea *AttractAry;                 /* 0 */
    int AttractNum;                             /* 4 */
    AirFlowArea *FlowAry;                       /* 8 */
    int FlowNum;                                /* c */
} AirData;

extern unsigned char particle_fog_order;        /* not in the PS2 prototype. 1: a new effect is drawn together with the fog, last of all */

PtclOrgData *SupportParticle_OrgData(sfObj *pObj);
void *SupportParticle_CmnData(sfObj *pObj);
float DeflectRandom(float DeflectVal, float DeflectRate);
void SupportParticle_OneParticleEnd(PtclOrgData *pOrgDt, int PtclNo);
int SupportParticle_OneParticleAliveFlag(PtclOrgData *pOrgDt, int PtclNo);
sfObj *SupportParticle_sfObjMake(PtclOrgData *pInputOrgDt, int SizeOfCmnDt, void *pCmnDt, int SizeOfPtcl, PtclGenerateFunc OnePtclGenerateFunc,
                                 PtclKillFunc KillAllPtclChkFunc, PtclAllFunc CalcPtclFunc, PtclAllFunc DrawPtclFunc);
void SupportParticle_MkGeneratePos(float *Pos, PtclOrgData *pOrgDt, float Vec1Rate, float Vec2Rate);
void SupportParticle_MkGeneratePos_Circuler(float *Pos, PtclOrgData *pOrgDt, float Angle, float RadiusRate);
void SupportParticle_MkGenerateSpd(float *SpdVec, PtclOrgData *pOrgDt);
void SupportParticle_MkAirAccelVector(float *AccVec, float *ChkPos, AirData *pData, float *DataOfsVec, float AffectRate);

/* ---------------------------------------------------------------- particle/drop_liquid.c: drops that fall, and their rings on the floor */

typedef enum { DRLQ_TEX_CREAR_LQ, DRLQ_TEX_BLACK_LQ } DropLiquid_TexType;
typedef enum { DRLQ_MOVE_DROP_WATER, DRLQ_MOVE_RAIN } DropLiquid_MoveType;
/* the only caller is game_pasthome.c; no ghost uses it */
void DropLiquid_BlackBloodFromGhost(float *GenCenterPos, float *GenMvSpd, float IntervalTime, float FloorY, int DropOneTimeFlag, int DemoFlag);
void DropLiquid_RainWater(float *GenCenterPos);
void DropLiquid_MzDropWater(int MkRippleFlag);

/* ---------------------------------------------------------------- electric_chair.c, and what it uses of the particle files */

typedef struct {
    float IntervalTime;                         /* 0 */
    sfObj *pObj;                                /* 4 */
} SparkSmokeWork;
void ElectricChair_SparkSmoke(void);
void ElectricChair_LineSpark_FromHenry(void);
void ElectricChair_BodySmoke_Weak(void);
void ElectricChair_BodySmoke_Strong(void);
void SparkSmokePartircle_Make(SparkSmokeWork *pSparkSmokeW, float *GenCenterPos, float *GenRadiusVec1, float *GenRadiusVec2, unsigned char *SparkRgba,
                              float SparkMainAngle, float MaxSparkSize, float MaxSmokeLifeTime, unsigned int DemoFlag);
void LineSparkPartircle_LineSparkMake(float *GenCenterPos, unsigned char *SparkRgba, float *GenSpdVec, float SpreadAng, float MaxLifeTime,
                                      unsigned int DemoFlag);
void SmokeRising_FromRichard_bd15(float *OrgPos, float OrgZWidth, float SmokeWidth, int AlphaVal, unsigned int DemoFlag);

/* ---------------------------------------------------------------- particle/: the other particle files (line_spark.c and spark_smoke.c: above) */

/* splay.c: the mist of the spray can. DemoFlag: 0 the player's, 1 the one for demos, which nothing starts */
void PlayerSplay_SceneInit(void);
void PlayerSplay_PosAndSpeedSet(float *GenPos, float *GenSpd, int DemoFlag);
void PlayerSplay_Start(int DemoFlag);
void PlayerSplay_Stop(int DemoFlag);

/* smoke_rising.c (SmokeRising_FromRichard_bd15: above) */
void SmokeRising_FromSpaceDoor(float *GenLinePos1, float *GenLinePos2, float CeilingY);
void SmokeRising_FromBurntHouse_fr23(void);

/* water_ripple.c: rings on the water of the water prison, scenes 33 and 31 */
void WaterRipple_Top_mz33(int DemoFlag);
void WaterRipple_Btm_mz31(int DemoFlag);

/* fall_water.c */
void FallWaterParticle_WalkSplash(float *OrgPos, float WalkSpd, float ManAngY, float FootLen);
void FallWaterParticle_SuimonOpen4_Demo(void);
void FallWaterParticle_SuimonOpen4(void);
void FallWaterParticle_PipeOpen(float *OrgPos, float Diameter, float FloorY);

/* fire.c. Whoever wants a fire keeps a FireWork: Fire_GenerateInit fills it and makes the effects; GenPos, BrightRate and the color times may
   be changed while it burns, and PrevGenPos is to hold the place of the frame before */
typedef struct {
    sgVec4 GenPos;                              /* 00 */
    float BrightRate;                           /* 10 */
    float AboutFireHeight;                      /* 14 not used: the height goes into the effect's own data */
    float MaxPolyWidth;                         /* 18 */
    float ChgColStartTime;                      /* 1c seconds a flame stays blue: always 0 */
    float ChgColTime;                           /* 20 seconds it takes to turn yellow */
    sgVec4 PrevGenPos;                          /* 30 */
    int PrevPosMkFlag;                          /* 40 */
    sfObj *pObj;                                /* 44 */
    float GenLifeRate;                          /* 48 flames live shorter when the fire moves fast */
} FireWork;                                     /* 0x50 bytes */
void Fire_GenerateInit(FireWork *pW, float AboutFireHeight, unsigned int DemoFlag);
/* moves a fire to a new place, given as a sgVec4; a macro stood here in the prototype too (all on one line). */
#define FIRE_MOVE(pFW, NewPos) \
    { \
        if ((pFW)->PrevPosMkFlag == 0) { \
            sgVectorCopy((pFW)->PrevGenPos, NewPos); \
            (pFW)->PrevPosMkFlag = 1; \
        } else { \
            sgVectorCopy((pFW)->PrevGenPos, (pFW)->GenPos); \
        } \
        sgVectorCopy((pFW)->GenPos, NewPos); \
    }

/* game_tex_fog.c: fog made of big flat pictures that drift through a box around the camera. ForDemoFlag: 0 the game's fog, 1 a demo's */
/* TexFogParam.OnCamCoordinateXYZFlag, sums of bits: on which axes the box follows the camera */
#define TEXFOG_ON_CAM_NONE 0
#define TEXFOG_ON_CAM_X    1
#define TEXFOG_ON_CAM_Y    2
#define TEXFOG_ON_CAM_Z    4
#define TEXFOG_ON_CAM_XZ   5
#define TEXFOG_ON_CAM_XYZ  7
typedef struct {
    int UsePtclNum;                             /* 00 up to TEXFOG_PTCL_NUM are drawn */
    unsigned int OnCamCoordinateXYZFlag;        /* 04 TEXFOG_ON_CAM_...: the box follows the camera on these axes */
    float PtclAlphaVal;                         /* 08 0: no fog */
    unsigned char AroundRGB[4];                 /* 0c the color at the edge of a picture; in the middle it is the scene's fog color */
    unsigned char NearFogRGBA[4];               /* 10 fog over the whole picture; alpha 0: none. On the PC it cannot be seen (game_tex_fog.c) */
    sgVec4 PtclWldSpd;                          /* 20 the wind */
    sgVec4 MinLclXYZ;                           /* 30 the box */
    sgVec4 MaxLclXYZ;                           /* 40 */
    float PtclRadius;                           /* 50 */
    float PtclHeightRate;                       /* 54 */
    float MaxPolyOmega;                         /* 58 */
    float TexS_SpdRate;                         /* 5c */
    float TgtNearFogAlphaRate;                  /* 60 this and the next are filled in by the fog itself */
    float NearFogAlphaRate;                     /* 64 */
} TexFogParam;                                  /* 0x70 bytes */
void TexFog_SceneInit(int ForDemoFlag, void (*ContFogPrmFunc)(void));           /* ContFogPrmFunc is called every frame; may be 0 */
void TexFog_InitParticle(int ForDemoFlag, TexFogParam *pFog);                   /* pFog is written to as well */
void TexFog_ChangeParam(int ForDemoFlag, TexFogParam *pFog, float WaitTime, float ChgTime);
void TexFog_GetFogParam(TexFogParam *pDestFog, int ForDemoFlag);

/* game_tex_fog_scene_init.c: which scene has which fog */
void TexFog_SceneInit_And_SetParam(void);
void TexFog_Last02_NavelStringDemoStart(void);

/* candlestick_fire.c. CandleNo: 0 to 4 */
void CandlestickFire_Generate(int CandleNo, float *GenPos, float FireHeight, float FireWidth, unsigned int DemoFlag);

/* jasper_fire.c: the demo in which Jasper burns. _Renewal is for every frame, after he has moved */
void JasperFire_FromBody_Genarate(int DemoFlag);
void JasperFire_FromBody_PowerUp(int DemoFlag);
void JasperFire_FromFloor_Generate(int DemoFlag);
void JasperFire_FromBody_Renewal(void);

/* ---------------------------------------------------------------- stungun.c: the spark between its poles. DemoFlag is always 0 */

typedef struct { float start[4], end[4]; } StungunSparkLine;
void Stungun_SceneInit(int DemoFlag);
void Stungun_SparkSet(int DemoFlag, StungunSparkLine SparkLine);

/* ---------------------------------------------------------------- hit_blood_drop.c, erode_crack_3ldk.c: a linked list. The game has the functions
   only inside their callers */

typedef struct ListNode {
    struct ListNode *Next;                      /* 0 */
    struct ListNode *Prev;                      /* 4 */
    void *DataAdr;                              /* 8 */
} ListNode;
typedef struct {
    ListNode *Top;                              /* 0 */
    ListNode *Last;                             /* 4 */
} ListInfo;

static __inline void ListNodeInit(ListNode *pNode, void *DataAdr) { pNode->Next = 0; pNode->Prev = 0; pNode->DataAdr = DataAdr; }
static __inline void ListInit(ListInfo *pInfo) { pInfo->Top = 0; pInfo->Last = 0; }

static __inline void ListAddTop(ListInfo *pInfo, ListNode *pNode)
{
    if (!pInfo->Top) {
        pNode->Prev = 0;
        pNode->Next = 0;
        pInfo->Top = pNode;
        pInfo->Last = pNode;
    } else {
        pNode->Prev = 0;
        pNode->Next = pInfo->Top;
        pInfo->Top->Prev = pNode;
        pInfo->Top = pNode;
    }
}

static __inline void ListAddLast(ListInfo *pInfo, ListNode *pNode)
{
    if (!pInfo->Last) {
        pNode->Prev = 0;
        pNode->Next = 0;
        pInfo->Last = pNode;
        pInfo->Top = pNode;
    } else {
        pNode->Next = 0;
        pNode->Prev = pInfo->Last;
        pInfo->Last->Next = pNode;
        pInfo->Last = pNode;
    }
}

static __inline void ListRemove(ListInfo *pInfo, ListNode *pNode)
{
    if (!pNode->Prev) pInfo->Top = pNode->Next;
    else pNode->Prev->Next = pNode->Next;
    if (!pNode->Next) pInfo->Last = pNode->Prev;
    else pNode->Next->Prev = pNode->Prev;
}

/* ---------------------------------------------------------------- erode_crack_3ldk.c: cracks in the walls of the flat */

void GroupErodeCrack3LDK_SceneInit(void);
int GroupErodeCrack3LDK_AttackMotionRate(float TgtRate, float ChgTime);
int GroupErodeCrack3LDK_EffectInstanceCreate(float *Pos, float *WallNormVec, float PolyRadiusTgt, float CoreRadiusTgt, float GrowTime);
int GroupErodeCrack3LDK_EffectInstanceRenewal(float PolyRadiusTgt, float CoreRadiusTgt, float TestArefRateTgt, float GrowTime);
void GroupErodeCrack3LDK_EffectInstanceVanish(float VanishTime);        /* 0: at once */
void ErodeCrack3LDK_ConstructObjForDemo(void);  /* one object calculates and draws all of them */
void ErodeCrack3LDK_DestructObjForDemo(void);   /* does nothing, see there */
unsigned int ErodeCrack3LDK_EffectInstanceCreate(float *Pos, float *WallNormVec, float PolyRadiusTgt, float CoreRadiusTgt, float GrowTime);
unsigned int ErodeCrack3LDK_EffectInstanceRenewal(unsigned int IDVal, float PolyRadiusTgt, float CoreRadiusTgt, float TestArefRateTgt, float GrowTime);
void ErodeCrack3LDK_CalcData(sfObj *pObj);     /* that object's two functions; also in the lists of scene_obj_data_3ldk.c */
void ErodeCrack3LDK_DrawData(sfObj *pObj);

/* ---------------------------------------------------------------- hit_blood_drop.c: drops of blood that fall from a wound and leave a spot */

void HitBloodDrop_AllocObjAndInit(void);
void HitBloodDrop_SetDrop(float *SplashPos, float *SplashVec, float *CharaSpd, float size);
void HitBloodDrop_CalcAll(sfObj *obj);          /* the functions of an object that others make; they do not use it */
void HitBloodDrop_DrawAll(sfObj *obj);

/* ---------------------------------------------------------------- hit_blood_splash.c: the splash of blood in the air where a hit lands */

void HitBloodSplash_AllocObjAndInit(void);
void HitBloodSplash_SetSplash(float *Pos, float *Vec, float *ChrSpd, float size);
void HitBloodSplash_CalcAll(sfObj *obj);        /* as in hit_blood_drop.c */
void HitBloodSplash_DrawAll(sfObj *obj);

/* ---------------------------------------------------------------- water_mz39.c: the water in scene 39 of the water prison. last_pool_surface.c: the
   pool of blood of the last fight */

sfObj *WaterFloor_SceneInit_mz39(unsigned int DemoFlag);

typedef struct {
    float BloodSpreadRate;                      /* 0 */
    float RingRadius;                           /* 4 */
    float RingSinkDir;                          /* 8 */
    float SplashRate;                           /* c */
} LastPoolSurface_PoolParam;                    /* has no effect on the PC: only a flag that nobody asks for depends on it */
/* CenterPos[3] is set to 1 */
sfObj *LastPoolSurface_Init(LastPoolSurface_PoolParam *pInputPoolPrm, float *CenterPos, unsigned int DemoFlag);
void LastPoolSurface_Stop(unsigned int DemoFlag);
void LastPoolSurface_Start(unsigned int DemoFlag);
void LastPoolSurface_Renewal(sfObj *pObj, LastPoolSurface_PoolParam *pInputPoolPrm);

/* ---------------------------------------------------------------- shared by the effects */

#define SCR_NEAR METER(0.3f)                    /* nearer than this (ScrPos[3]) nothing is drawn */
#define SCR_OUT(p) ((p)[0] < 256.0f || (p)[0] > 3840.0f || (p)[1] < 256.0f || (p)[1] > 3840.0f)     /* too far beside the picture */
/* a color in the PS2's order, 0xaabbggrr */
#define PTCL_RGBA(r, g, b, a) ((((((int)(a) << 8) | (b)) << 8 | (g)) << 8) | (r))
/* the files with the pictures of the particles: most effects, sparks, fire, blood */
#define PTCL_TEX_FILE       ARC(FILE_SYSTEM_LOAD, 2)
#define PTCL_TEX_SPARK_FILE FILE_SPARK_SMOKE
#define PTCL_TEX_FIRE_FILE  FILE_JSP_FIRE
#define PTCL_TEX_BLOOD_FILE ARC(FILE_SYSTEM_LOAD, 1)

/* ---------------------------------------------------------------- erode_crack_3ldk_data.c */

void ErodeCrack3LDK_FirstGameInit(void);        /* empty, in the prototype too */

/* ---------------------------------------------------------------- loading.c: the round seal or the figure of a man shown while the game loads */

void NowLoadingMain(sfObj *obj);
void NowLoadingDrawControl(void);
void NowLoadingByObj(void);                     /* starts it ... */
void NowLoadingKill(void);                      /* ... and ends it */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
