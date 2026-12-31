/* sh4/game/effect/erode_crack_3ldk.c: the cracks through which the other world eats into the walls of the flat ("3LDK").

   A crack is a star: a core, 6 or 7 lines that go out from it, and flat pieces of flesh ("meat") between the lines. It is drawn as a dark ground,
   the lines and the meat; the lines and the meat a second time, moved a few millimeters away from the brightest light, so that they seem to stand
   out of the wall.

   Two parts of the game use it. The haunted crack in the wall (phenom_crack.c) is a group of ten cracks near each other: the functions
   GroupErodeCrack3LDK_... And in demo 47 at the end of the prologue (event 67, ev_3ldk0_demo.c) twenty single cracks open: ErodeCrack3LDK_...

   All cracks live in ecW. Creating one gives an id; with it the owner sets new sizes (Renewal), makes it throb (AttackMotionRate) or lets it go
   (Vanish). One object moves and draws them all, with ErodeCrack3LDK_CalcData and _DrawData: scenes 1 to 4 of the flat have one
   (scene_obj_data_3ldk.c), the demo makes its own. The first run of such an object empties ecW. */
#include "game_effect.h"
#include "gamemain.h"
#include "xbox_d3d.h"     /* the Xbox's Direct3D 8; it must stand in front of pc_d3d.h */
#include "pc_d3d.h"
#include "camera_funcs.h"
#include <stdlib.h>
#include <string.h>

#define GROUP_NUM 10                            /* cracks in the group */
#define INST_NUM 30                             /* room for so many cracks */
#define LINE_MAX 14                             /* room for so many lines; a crack has 6 or 7 */
#define LINE_VERT_NUM 6                         /* points on a line: three from the middle to the edge of the core, three from there to its end */
#define MEAT_MAX 12
#define NO_ID 0xffffffff                        /* GroupW.IDAry before there is a group */
#define VANISH_RADIUS 2.0f                      /* PolyRadiusTgt of a crack that is to go away */
#define EMBOSS_DIST 0.84f                       /* how far the second copy is moved: 4.2 mm */
#define ERODE_TEX_LINE ARC(FILE_CRACK_3LDK, 0)
#define ERODE_TEX_MEAT ARC(FILE_CRACK_3LDK, 2)
#define ERODE_TEX_BG ARC(FILE_CRACK_3LDK, 4)

/* ALPHA for pcPrimDraw: the new color times f / 128 is added to the picture or taken from it; the PC does not
   read f and uses the alpha of the new color. */
#define ALPHA_FIX_ADD(f) ((u64)(f) << 32 | ALPHA_ADD_FIX)
#define ALPHA_FIX_SUB(f) ((u64)(f) << 32 | 0x62)

typedef union {
    struct {
        unsigned short AppearNo;                /* 0 counts the cracks made since ecW was emptied, from 1 */
        unsigned short InstElementNo;           /* 2 its place in EffInstAry */
    } Contents;
    unsigned int Val;
} ErodeCrack_EffID;

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    sgVec4 WallNormVec;                         /* 10 */
    float Timer;                                /* 20 its age, never asked for */
    unsigned int GrowRandVal;                   /* 24 at random: from it come the number and the lengths of the lines, and a very small turn of all
                                                   of them */
    float AtkMotionRate;                        /* 28 how much it throbs, 0 to 1 ... */
    float AtkMotionRateTgt;                     /* 2c ... the value it goes to ... */
    float AtkMotionRateSpd;                     /* 30 ... and by how much in a second. The same with the others below */
    float PolyRadiusTgt;                        /* 34 how long the lines are to be */
    float CoreRadius;                           /* 38 */
    float CoreRadiusTgt;                        /* 3c */
    float CoreRadiusSpd;                        /* 40 */
    float MkTestArefRate;                       /* 44 how much of the lines can be seen, 0 to 1 */
    float MkTestArefRateSpd;                    /* 48 */
    float MkTestArefRateTgt;                    /* 4c */
    sgVec4 EmbossOfsVec;                        /* 50 how the second copy is moved */
} ErodeCrack_CoreData;                          /* 0x60 bytes */

typedef struct {
    sgVec4 Pos;                                 /* 00 */
    float TexSTQ[3];                            /* 10 place in the texture; the third is its width at this point, for the perspective */
    float AlphaRate;                            /* 1c always 1, never read */
} ErodeCrack_Vertex;                            /* 0x20 bytes */
typedef struct {
    sgVec4 WallNormVec;                         /* 00 never read */
    sgVec4 GrowDirVec;                          /* 10 the direction it goes out in, along the wall */
    short TexNo;                                /* 20 one of four pictures */
    float GrowRadius;                           /* 24 its length */
    float GrowRadiusSpd;                        /* 28 */
    float GrowRadiusTgt;                        /* 2c */
    ErodeCrack_Vertex VertAry[LINE_VERT_NUM];   /* 30 */
} ErodeCrack_Line;                              /* 0xf0 bytes */

typedef struct {
    sgVec4 PosAry[4];                           /* 00 */
    float VtTexQAry[4];                         /* 40 always 1 */
    int TexRotNo;                               /* 50 never read */
    float UseLineVtNoFloat;                     /* 54 how far along the lines it reaches, counted in points: 1.9 to 2.6 */
} ErodeCrack_MeatCore;                          /* 0x58 bytes */

typedef struct {
    ErodeCrack_EffID id;                        /* 0000 */
    ErodeCrack_CoreData Core;                   /* 0004 */
    int RadialLineNum;                          /* 0064 */
    ErodeCrack_Line LineAry[LINE_MAX];          /* 0068 */
    ErodeCrack_MeatCore MeatCoreAry[MEAT_MAX];  /* 0d88 one between each two lines, and behind them one over the core */
    ListNode InstNode;                          /* 11a8 */
} ErodeCrack_EffInstance;                       /* 0x11b4 bytes */

typedef struct {
    sfObj *pDemoObj;                            /* 00000 */
    sgMat4 Wld2ScrMat;                          /* 00004 */
    sgMat4 Wld2ViewMat;                         /* 00044 never read */
    sgMat4 View2ScrMat;                         /* 00084 */
    sgMat4 View2WldMat;                         /* 000c4 */
    sgVec4 FoodPos;                             /* 00104 where the camera is; never read */
    float Timer;                                /* 00114 not used */
    float MinitTimer;                           /* 00118 goes from 0 to 1 in a minute, and again */
    ErodeCrack_EffInstance EffInstAry[INST_NUM];    /* 0011c */
    ListInfo FreeInstList;                      /* 21434 */
    ListInfo UseInstList;                       /* 2143c */
    ErodeCrack_EffID NextEffID;                 /* 21444 */
} ErodeCrackWork;                               /* 0x21448 bytes */

typedef union { float f[4]; unsigned int ui[4]; char sc[16]; } sfWork4;
/* one crack of a group: what its sizes and its time are multiplied by */
typedef struct { float PolyRRate, CoreRRate, GrouTimeRate; } OneCrackData;
typedef struct { unsigned int IDAry[GROUP_NUM]; } GroupErodeCrack3LDKWork;

static ErodeCrackWork ecW;
static GroupErodeCrack3LDKWork GroupW;

static unsigned int ErodeCrack3LDK_AttackMotionRate(unsigned int IDVal, float TgtRate, float ChgTime);
static void ErodeCrack3LDK_EffectInstanceVanish(unsigned int IDVal, float VanishTime);
static ErodeCrack_EffInstance *get_eff_inst_by_id(unsigned int IDVal);
static void make_data_ErodeCrack_CoreData(ErodeCrack_CoreData *pCore, float *Pos, float *WallNormVec, float MkTestArefRateTgt, float PolyRadiusTgt,
                                          float CoreRadiusTgt, float GrowTime);
static void make_data_ErodeCrack_MeatCore(ErodeCrack_MeatCore *MeatCoreAry, ErodeCrack_EffInstance *pInst);
static void make_data_ErodeCrack_Line(ErodeCrack_Line *pLine, int LineNo, ErodeCrack_EffInstance *pInst, int RandVal, float GrowTime,
                                      int RenewalModeFlag);
static void make_graw_direction_vector(float *GrowDirVec, int GrowRandVal, float *WallNormVec, int LineNo, int RadialLineNum);
static void make_emboss_offset_vector_from_all_light(float *EmbossOfsVec, float *VtPos, float *WallNormVec, float EmbossOfsDist);
static float calc_light_vector_for_emboss(float *LtVec, float *VtPos, sgLight *pLight);
static void init_ErodeCrackWork(void);
static void init_InstList(ErodeCrackWork *pW);
static void delete_effect_instance(ErodeCrack_EffInstance *pInst);
static void renewal_line_data(ErodeCrack_Line *pLine, int LineNo, ErodeCrack_CoreData *pCore);
static void renewal_calc_ErodeCrack_MeatCore(ErodeCrack_MeatCore *MeatCoreAry, ErodeCrack_CoreData *pCore, ErodeCrack_Line *LineAry, int LineNum);
static int draw_erode_bg(ErodeCrack_EffInstance *pInst, u64 AlphaReg, unsigned char VtAlpha);
static int draw_data_ErodeCrack_MeatCore(ErodeCrack_EffInstance *pInst, u64 AlphaReg, unsigned char *VtCol, float *EmbossOfsVec);
static int mk_packet_of_one_meat_core(ErodeCrack_MeatCore *pMeatCore, unsigned char *VtCol, float *EmbossOfsVec);
static int draw_one_crack_line(ErodeCrack_Line *pLine0, ErodeCrack_Line *pLine1, u64 AlphaReg, float MkTestArefRate, float *EmbossOfsVec);

/* A random number that depends only on Seed (UseSeedFlag 1) or on the last number (0). So the cracks of a group lie the same way every time the group
   opens in the same place. */
static unsigned int rand_srand(int UseSeedFlag, unsigned int Seed)
{
    static unsigned int Val;
    static unsigned int SubSeedData[8] = {
        0x9a769069, 0x381c6456, 0x798e4227, 0x48828125, 0xf608394c, 0x12433252, 0xf3159346, 0x03537235
    };

    if (UseSeedFlag) Val = Seed;
    Val = SubSeedData[0] * Val;
    Val = Val + (SubSeedData[Val & 7] ^ Val);
    Val = Val << 23 | Val >> 9;
    return Val;
}

/* ---------------------------------------------------------------- the group: the haunted crack in the wall */

// XBOX 0x000347d0 PC 0x0042d380
void GroupErodeCrack3LDK_SceneInit(void)
{
    int Times;

    memset(&GroupW, 0, sizeof(GroupW));
    for (Times = 0; Times < GROUP_NUM; Times++) GroupW.IDAry[Times] = NO_ID;
}

static OneCrackData CrackDataAry[GROUP_NUM] = {
    { 1.6f, 1.3f, 1.0f },
    { 0.9f, 1.0f, 1.05f },
    { 1.1f, 0.5f, 1.15f },
    { 0.8f, 0.4f, 1.03f },
    { 1.1f, 0.8f, 1.2f },
    { 1.2f, 0.6f, 1.05f },
    { 0.9f, 0.4f, 1.15f },
    { 0.8f, 0.7f, 1.03f },
    { 1.2f, 0.9f, 1.15f },
    { 0.8f, 0.5f, 1.03f }
};

/* The group throbs: TgtRate says how much, 0 to 1, ChgTime in how many seconds it gets there. Returns 1 if the first crack is there.
   This, Renewal and Vanish must not be called before there is a group: get_eff_inst_by_id would read far outside of ecW with NO_ID. */
// XBOX 0x000362b0 PC 0x0042f140
int GroupErodeCrack3LDK_AttackMotionRate(float TgtRate, float ChgTime)
{
    int Times;
    int ok_f;
    int ret_val;

    for (Times = 0; Times < GROUP_NUM; Times++) {
        ok_f = ErodeCrack3LDK_AttackMotionRate(GroupW.IDAry[Times], TgtRate, ChgTime);
        if (Times == 0) ret_val = ok_f != 0;
    }
    return ret_val;
}

/* Opens a group. The first crack is at Pos, the others up to 64 cm higher or lower and to one side. That is always along z: right for a wall that
   faces along x. phenom_crack.c also has a place on a wall that faces along z, in scene 4, but phenom_data.c never opens the crack there.
   BUG (original): it always returns 1. A crack that finds no room gets the id 0, not NO_ID. */
// XBOX 0x00036e40 PC 0x0042f9e0
int GroupErodeCrack3LDK_EffectInstanceCreate(float *Pos, float *WallNormVec, float PolyRadiusTgt, float CoreRadiusTgt, float GrowTime)
{
    int Times;
    sgVec4 MkPos;
    unsigned int seed_y;
    unsigned int seed_z;
    unsigned int id;
    float PolyRTgt;
    float CoreRTgt;
    float GrowT;
    sfWork4 qw;

    sgVectorCopy(MkPos, Pos);

    /* the bits of the two numbers are the seeds */
    qw.f[1] = Pos[1];
    qw.f[2] = Pos[2];
    seed_y = qw.ui[1];
    seed_z = qw.ui[2];

    for (Times = 0; Times < GROUP_NUM; Times++) {
        PolyRTgt = PolyRadiusTgt * CrackDataAry[Times].PolyRRate;
        CoreRTgt = CoreRadiusTgt * CrackDataAry[Times].CoreRRate;
        GrowT = GrowTime * CrackDataAry[Times].GrouTimeRate;

        if (Times == 0) {
            sgVectorCopy(MkPos, Pos);
        } else {
            MkPos[0] = Pos[0];
            seed_y = rand_srand(1, seed_y);
            seed_z = rand_srand(1, seed_z);
            MkPos[1] = Pos[1] + ((float)(seed_y & 0xff) - 128.0f);
            MkPos[2] = Pos[2] + ((float)(seed_z & 0xff) - 128.0f);
        }
        MkPos[3] = 1.0f;

        id = ErodeCrack3LDK_EffectInstanceCreate(MkPos, WallNormVec, PolyRTgt, CoreRTgt, GrowT);
        GroupW.IDAry[Times] = id;
    }
    return GroupW.IDAry[0] != NO_ID;
}

/* New sizes for the group, reached in about GrowTime seconds; but lines that get longer do it at once (renewal_line_data). TestArefRateTgt: how much
   of the lines can be seen. Returns 1 if the first crack is there.
   phenom_crack.c calls this in every frame with GrowTime 0, so the times it gives to Create count for one frame only. */
// XBOX 0x00036fe0 PC 0x0042fb70
int GroupErodeCrack3LDK_EffectInstanceRenewal(float PolyRadiusTgt, float CoreRadiusTgt, float TestArefRateTgt, float GrowTime)
{
    int Times;
    int ok_f;
    int ret_val;
    float PolyRTgt, CoreRTgt, GrowT;

    for (Times = 0; Times < GROUP_NUM; Times++) {
        PolyRTgt = PolyRadiusTgt * CrackDataAry[Times].PolyRRate;
        CoreRTgt = CoreRadiusTgt * CrackDataAry[Times].CoreRRate;
        GrowT = GrowTime * CrackDataAry[Times].GrouTimeRate;
        ok_f = ErodeCrack3LDK_EffectInstanceRenewal(GroupW.IDAry[Times], PolyRTgt, CoreRTgt, TestArefRateTgt, GrowT);
        if (Times == 0) ret_val = ok_f != 0;
    }
    return ret_val;
}

/* The cracks shrink and are gone after about VanishTime seconds; 0: at once. */
// XBOX 0x00037060 PC 0x0042fbf0
void GroupErodeCrack3LDK_EffectInstanceVanish(float VanishTime)
{
    int Times;

    for (Times = 0; Times < GROUP_NUM; Times++) ErodeCrack3LDK_EffectInstanceVanish(GroupW.IDAry[Times], VanishTime);
}

/* ---------------------------------------------------------------- one crack */

// XBOX 0x00036b20 PC 0x0042f770
void ErodeCrack3LDK_ConstructObjForDemo(void)
{
    ecW.pDemoObj = sfObjAllocate();
    sfObjConstruct(ecW.pDemoObj, ErodeCrack3LDK_CalcData);
    GameObjConstruct(ecW.pDemoObj, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(ecW.pDemoObj, ErodeCrack3LDK_DrawData);
    sfObjSetThread(ecW.pDemoObj, GAME_THREAD_DEMO);
}

/* BUG (original): this does nothing. The object's first run (init_ErodeCrackWork) has set pDemoObj to 0. The object goes all the same, with the
   others of the demo (GameDemoObjsExecute). */
// XBOX 0x00034840 PC 0x0042d3a0
void ErodeCrack3LDK_DestructObjForDemo(void)
{
    GameObjDestruct(ecW.pDemoObj);
}

/* The same as for the group, for one crack. Returns 0 if there is none with this id. */
static unsigned int ErodeCrack3LDK_AttackMotionRate(unsigned int IDVal, float TgtRate, float ChgTime)
{
    ErodeCrack_EffInstance *pInst = get_eff_inst_by_id(IDVal);
    ErodeCrack_CoreData *pCore;

    if (!pInst) return 0;

    pCore = &pInst->Core;
    pCore->AtkMotionRateTgt = TgtRate;
    if (ChgTime != 0.0f) {
        pCore->AtkMotionRateSpd = (TgtRate - pCore->AtkMotionRate) / ChgTime;
    } else {
        pCore->AtkMotionRateSpd = 1.0f;
        pCore->AtkMotionRate = TgtRate;
    }
    return 1;
}

/* Opens a crack at Pos, on a wall or ceiling that faces to WallNormVec. PolyRadiusTgt: how long the lines are, CoreRadiusTgt: how large the core
   gets. In GrowTime seconds the core grows and the lines come into view; they have their length from the start (renewal_line_data). Returns its id,
   or 0 if there is no room. Pos is changed if the wall faces +z (make_data_ErodeCrack_CoreData). */
// XBOX 0x00036b70 PC 0x0042f7c0
unsigned int ErodeCrack3LDK_EffectInstanceCreate(float *Pos, float *WallNormVec, float PolyRadiusTgt, float CoreRadiusTgt, float GrowTime)
{
    ListNode *pNode;
    ErodeCrack_EffInstance *pInst;
    int LineNo;
    ErodeCrack_Line *pLine;
    unsigned int RandVal;
    unsigned int ret_id;

    if (!ecW.FreeInstList.Last) return 0;

    pNode = ecW.FreeInstList.Last;
    ListRemove(&ecW.FreeInstList, pNode);
    ListAddLast(&ecW.UseInstList, pNode);
    pInst = pNode->DataAdr;

    make_data_ErodeCrack_CoreData(&pInst->Core, Pos, WallNormVec, 1.0f, PolyRadiusTgt, CoreRadiusTgt, GrowTime);
    pInst->Core.Timer = 0.0f;
    pInst->RadialLineNum = 6 + (pInst->Core.GrowRandVal >> 5 & 1);

    pLine = pInst->LineAry;
    for (LineNo = 0; LineNo < pInst->RadialLineNum; LineNo++, pLine++) {
        RandVal = rand_srand(LineNo == 0, pInst->Core.GrowRandVal);
        make_data_ErodeCrack_Line(pLine, LineNo, pInst, RandVal, GrowTime, 0);
    }

    make_data_ErodeCrack_MeatCore(pInst->MeatCoreAry, pInst);

    ecW.NextEffID.Contents.InstElementNo = pInst - ecW.EffInstAry;
    ret_id = ecW.NextEffID.Val;
    pInst->id.Val = ret_id;
    ecW.NextEffID.Contents.AppearNo++;
    return ret_id;
}

/* The same as for the group, for one crack. Returns 0 if there is none with this id. */
// XBOX 0x00036cc0 PC 0x0042f910
unsigned int ErodeCrack3LDK_EffectInstanceRenewal(unsigned int IDVal, float PolyRadiusTgt, float CoreRadiusTgt, float TestArefRateTgt,
                                                         float GrowTime)
{
    ErodeCrack_EffInstance *pInst = get_eff_inst_by_id(IDVal);
    int LineNo;
    ErodeCrack_Line *pLine;

    if (!pInst) return 0;
    make_data_ErodeCrack_CoreData(&pInst->Core, 0, 0, TestArefRateTgt, PolyRadiusTgt, CoreRadiusTgt, GrowTime);

    for (LineNo = 0; LineNo < pInst->RadialLineNum; LineNo++) {
        pLine = &pInst->LineAry[LineNo];
        make_data_ErodeCrack_Line(pLine, LineNo, pInst, pInst->Core.GrowRandVal, GrowTime, 1);
    }
    return 1;
}

static void ErodeCrack3LDK_EffectInstanceVanish(unsigned int IDVal, float VanishTime)
{
    ErodeCrack_EffInstance *pInst = get_eff_inst_by_id(IDVal);

    if (pInst) {
        if (VanishTime == 0.0f) delete_effect_instance(pInst);          /* then the next line finds no crack any more */
        ErodeCrack3LDK_EffectInstanceRenewal(IDVal, VANISH_RADIUS, 0.0f, 0.0f, VanishTime);
    }
}

/* Returns the crack with this id, or 0 if it is gone. */
static ErodeCrack_EffInstance *get_eff_inst_by_id(unsigned int IDVal)
{
    ErodeCrack_EffID InputID;
    ErodeCrack_EffInstance *pInst;

    InputID.Val = IDVal;
    pInst = &ecW.EffInstAry[InputID.Contents.InstElementNo];

    if (InputID.Contents.AppearNo == pInst->id.Contents.AppearNo) return pInst;
    return 0;
}

/* Sets what a crack is to become. Pos and WallNormVec are 0 for one that is there already.
   On a wall that faces +z a new crack is moved 4 cm off it, and the caller's Pos with it. BUG (original): demo 47 hands over the table it keeps its
   places in, so these cracks stand 4 cm farther out each time the demo is played without leaving the program. */
// XBOX 0x000365c0 PC 0x0042f1d0
static void make_data_ErodeCrack_CoreData(ErodeCrack_CoreData *pCore, float *Pos, float *WallNormVec, float MkTestArefRateTgt, float PolyRadiusTgt,
                                          float CoreRadiusTgt, float GrowTime)
{
    if (Pos) {
        if (WallNormVec[2] > 0.9 && WallNormVec[2] < 1.1f) {
            sgVec4 Vec;

            sgVector3Scale(Vec, WallNormVec, METER(0.04f));
            sgVector3Add(Pos, Pos, Vec);
        }

        sgVector3Copy(pCore->Pos, Pos);
        pCore->Pos[3] = 1.0f;
        sgVector3Copy(pCore->WallNormVec, WallNormVec);
        pCore->WallNormVec[3] = 0.0f;

        pCore->AtkMotionRate = 0.0f;
        pCore->AtkMotionRateTgt = 0.0f;
        pCore->AtkMotionRateSpd = 0.0f;
    }

    pCore->MkTestArefRateTgt = MkTestArefRateTgt;
    pCore->PolyRadiusTgt = PolyRadiusTgt;
    pCore->CoreRadiusTgt = CoreRadiusTgt;

    if (Pos) {
        pCore->MkTestArefRate = 0.0f;
        pCore->CoreRadius = CoreRadiusTgt * 0.1f;
    }

    if (GrowTime >= sfSysEnvSPF()) {
        pCore->MkTestArefRateSpd = (MkTestArefRateTgt - pCore->MkTestArefRate) / GrowTime;
        pCore->CoreRadiusSpd = (CoreRadiusTgt - pCore->CoreRadius) / GrowTime;
    } else {
        pCore->MkTestArefRate = MkTestArefRateTgt;
        pCore->CoreRadius = CoreRadiusTgt;
        pCore->MkTestArefRateSpd = 0.0f;
        pCore->CoreRadiusSpd = 0.0f;
    }

    if (Pos) {
        pCore->GrowRandVal = rand();
        make_emboss_offset_vector_from_all_light(pCore->EmbossOfsVec, pCore->Pos, pCore->WallNormVec, EMBOSS_DIST);
    }
}

/* what stays the same for the pieces of flesh; where they are is worked out in every frame (renewal_calc_ErodeCrack_MeatCore) */
// XBOX 0x00034850 PC 0x0042d3b0
static void make_data_ErodeCrack_MeatCore(ErodeCrack_MeatCore *MeatCoreAry, ErodeCrack_EffInstance *pInst)
{
    int MeatNo;
    int VtNo;
    float *pTexQ;

    for (MeatNo = 0; MeatNo < pInst->RadialLineNum + 1; MeatNo++) {
        MeatCoreAry[MeatNo].TexRotNo = rand() % 4;
        MeatCoreAry[MeatNo].UseLineVtNoFloat = 1.9f + 0.7f * sgMathRandF();

        /* both branches are the same: for the two upper corners and the two lower ones */
        for (VtNo = 0, pTexQ = MeatCoreAry[MeatNo].VtTexQAry; VtNo < 4; VtNo++, pTexQ++) {
            switch (VtNo) {
            case 0:
            case 1:
                *pTexQ = 1.0f;
                break;
            case 2:
            case 3:
                *pTexQ = 1.0f;
                break;
            }
        }
    }
}

/* Sets how long a line is to become: PolyRadiusTgt and up to a fifth more. RenewalModeFlag 0: a new line, and RandVal is its own; 1: one that is
   there, and all lines of the crack get the same RandVal, so from then on they are equally long. The first length is taken from GrowRadiusTgt
   before that is set: it is left from the crack that had this place before. */
// XBOX 0x00036030 PC 0x0042ee40
static void make_data_ErodeCrack_Line(ErodeCrack_Line *pLine, int LineNo, ErodeCrack_EffInstance *pInst, int RandVal, float GrowTime,
                                      int RenewalModeFlag)
{
    ErodeCrack_CoreData *pCore = &pInst->Core;

    if (!RenewalModeFlag) {
        make_graw_direction_vector(pLine->GrowDirVec, pCore->GrowRandVal, pCore->WallNormVec, LineNo, pInst->RadialLineNum);
        sgVectorCopy(pLine->WallNormVec, pCore->WallNormVec);
        pLine->TexNo = RandVal >> 20 & 3;
        pLine->GrowRadius = 0.7f * pLine->GrowRadiusTgt;
    }

    pLine->GrowRadiusTgt = (1.0f + (RandVal & 0xfff) * (0.2f / 4096.0f)) * pCore->PolyRadiusTgt;

    if (sfSysEnvSPF() > GrowTime) {
        pLine->GrowRadius = pLine->GrowRadiusTgt;
        pLine->GrowRadiusSpd = 0.0f;
    } else {
        pLine->GrowRadiusSpd = (pLine->GrowRadiusTgt - pLine->GrowRadius) / GrowTime;
        pLine->GrowRadiusSpd *= 0.8f + 0.4f * ((float)(pCore->GrowRandVal & 0xfff) * (1.0f / 4096.0f));
    }
}

/* The lines go out like the hands of a clock, all turned by the same random angle. BUG (original): that was to be up to half the space between two,
   but rand() gives only 15 of the 20 bits asked for: it is 1/64 of the space at most, less than one degree.
   BUG (original): in DownVec x and z are exchanged. In the game it makes no difference: all cracks are on upright walls, where both are
   multiplied by 0, or on the ceiling. */
// XBOX 0x000348d0 PC 0x0042d430
static void make_graw_direction_vector(float *GrowDirVec, int GrowRandVal, float *WallNormVec, int LineNo, int RadialLineNum)
{
    float GrowAngle;
    sgVec4 Qt;
    sgVec4 Normal;
    sgVec4 DownVec;
    float CosTH, SinTH;
    float CosPHI, SinPHI;

    /* DownVec: the direction of the first line, before it is turned. On a wall straight down */
    if (WallNormVec[0] == 0.0f && WallNormVec[2] == 0.0f) {
        Normal[0] = Normal[2] = 0.0f;
        Normal[1] = WallNormVec[1] >= 0.0f ? 1.0f : -1.0f;
        sgVectorScale(DownVec, sg_vector_unit_z, -1.0f);
    } else {
        sgVector3Normalize(Normal, WallNormVec);
        CosTH = sgMathSqrtF(Normal[0] * Normal[0] + Normal[2] * Normal[2]);
        SinTH = -Normal[1];
        SinPHI = Normal[2] * (1.0f / CosTH);
        CosPHI = Normal[0] * (1.0f / CosTH);
        DownVec[1] = CosTH;
        DownVec[0] = SinPHI * SinTH;
        DownVec[2] = CosPHI * SinTH;
    }

    /* MATCH: the brackets round the first quotient; without them 83 bytes differ */
    GrowAngle = sgMathAngleRegulateF(((0.5f / RadialLineNum) * (float)(GrowRandVal & 0xfffff) * (1.0f / 0x100000) + (float)LineNo / RadialLineNum)
                                     * (2.0f * PI));
    sgQuatFromAxisAngle(Qt, Normal, GrowAngle);
    sgQuatMulVector(GrowDirVec, Qt, DownVec);
}

/* Gives a vector of the length EmbossOfsDist along the wall, away from the light that is brightest at VtPos. Without a light it is 0. */
// XBOX 0x00036110 PC 0x0042ef20
static void make_emboss_offset_vector_from_all_light(float *EmbossOfsVec, float *VtPos, float *WallNormVec, float EmbossOfsDist)
{
    int LtNum;
    int LtNo;
    float MaxLtPow;
    sgVec4 MaxLtVec;
    sgLight *pLight;
    float LtPow;

    LtNum = sfLightGetLightNum();
    sgVectorCopy(MaxLtVec, sg_vector_zero);
    MaxLtPow = 0.0f;

    for (LtNo = 0; LtNo < LtNum; LtNo++) {
        sgVec4 LtVec;

        pLight = sfLightGetNthLight(LtNo);
        LtPow = calc_light_vector_for_emboss(LtVec, VtPos, pLight);
        if (LtPow > MaxLtPow) {
            MaxLtPow = LtPow;
            sgVectorCopy(MaxLtVec, LtVec);
        }
    }

    /* only the part of the direction that lies in the wall */
    {
        sgVec4 Vec;

        sgVector3Cross(Vec, WallNormVec, MaxLtVec);
        sgVector3Cross(Vec, Vec, WallNormVec);
        sgVector3Normalize(Vec, Vec);
        sgVector3Scale(EmbossOfsVec, Vec, EmbossOfsDist);
    }
}

/* Gives the direction in which a light falls on a place, and returns how strong it is there, 0 to 1. Only point lights and spotlights count, and they
   reach four times as far as they light. */
// XBOX 0x00034a50 PC 0x0042d5b0
static float calc_light_vector_for_emboss(float *LtVec, float *VtPos, sgLight *pLight)
{
    float LtPow;
    sgVec4 L2PVec;
    sgVec4 L2PDir;
    float L2PDist;
    float StartFallOffDist;
    float EndFallOffDist;
    float DirRate;
    float PosCosVal;
    float NoLightCosVal;

    switch (sgLightGetType(pLight)) {
    default:
        ;                                       /* MATCH: a label of its own; without it 272 bytes differ */
        /* fall through */
    case SG_LIGHT_NONE:
    case SG_LIGHT_AMBIENT:
    case SG_LIGHT_DIRECTIONAL:
    case SG_LIGHT_REFRECT_DIRECTIONAL:
    case SG_LIGHT_REFRECT_POINT:
        sgVectorCopy(LtVec, sg_vector_zero);
        return 0.0f;
    case SG_LIGHT_POINT:
    case SG_LIGHT_SPOT:
        break;
    }

    /* MATCH: LPos in a block of its own. It then shares its place in the frame with LDir, as in the Xbox program (frame 0x40); declared at the
       top the frame is 0x10 larger. */
    {
        sgVec4 LPos;

        sgLightGetPosition(pLight, LPos);
        sgVectorSub(L2PVec, VtPos, LPos);
    }
    L2PDist = sgVector3Length(L2PVec);
    sgVector3Normalize(L2PDir, L2PVec);

    StartFallOffDist = pLight->start;
    EndFallOffDist = pLight->end;
    EndFallOffDist *= 4.0f;

    if (L2PDist <= StartFallOffDist) {
        LtPow = 1.0f;
    } else {
        if (L2PDist >= EndFallOffDist) {
            sgVectorCopy(LtVec, sg_vector_zero);
            return 0.0f;
        }
        LtPow = (EndFallOffDist - L2PDist) / (EndFallOffDist - StartFallOffDist);
    }

    /* inside the cone of a spotlight */
    if (sgLightGetType(pLight) == SG_LIGHT_SPOT) {
        sgVec4 LDir;

        sgLightGetDirection(pLight, LDir);
        PosCosVal = sgVector3Dot(L2PDir, LDir);

        NoLightCosVal = sgMathCosF(pLight->spot_cone_angle * 0.5f);
        if (NoLightCosVal >= 0.999f) {
            sgVectorCopy(LtVec, sg_vector_zero);
            return 0.0f;
        }

        DirRate = (PosCosVal - NoLightCosVal) * 4.0f / (1.0f - NoLightCosVal);
        if (DirRate > 1.0f) DirRate = 1.0f;
        else if (DirRate < 0.0f) DirRate = 0.0f;
        LtPow *= DirRate;
    }
    sgVectorCopy(LtVec, L2PDir);
    return LtPow;
}

/* moves val toward tgt by spd a second; diff and mv are only for the calculation */
#define MOVE_TO(diff, mv, val, tgt, spd) { \
    diff = (tgt) - (val); \
    mv = sfSysEnvSPF() * (spd); \
    if (sgMathAbsF(diff) <= sgMathAbsF(mv)) { \
        val = tgt; \
        spd = 0.0f; \
    } else { \
        val += mv; \
    } }

/* one frame of all cracks. The first run of the object only empties ecW. */
// XBOX 0x00036700 PC 0x0042f320
void ErodeCrack3LDK_CalcData(sfObj *pObj)
{
    ListNode *pInstNode;
    ListNode *pNextInstNode;
    ErodeCrack_EffInstance *pInst;
    ErodeCrack_CoreData *pCore;
    int LineNo;
    float MkTestArefRateDiff, EffRateMvVal;
    float CoreDiffTgtVal, CoreMvVal;
    float MotionDiff, MotionMv;

    if (pObj->step == 0) {
        init_ErodeCrackWork();
        pObj->step++;
    } else {
        ecW.MinitTimer += sfSysEnvSPF() * (1.0f / 60.0f);
        if (ecW.MinitTimer > 1.0f) ecW.MinitTimer -= 1.0f;
        if (ecW.MinitTimer < 0.0f) ecW.MinitTimer += 1.0f;
    }

    sfCameraGetWorldScreenMatrix(ecW.Wld2ScrMat);
    sfCameraGetWorldViewMatrix(ecW.Wld2ViewMat);
    sfCameraGetViewScreenMatrix(ecW.View2ScrMat);
    sfCameraGetViewWorldMatrix(ecW.View2WldMat);
    sgVectorCopy(ecW.FoodPos, ecW.View2WldMat[3]);

    for (pInstNode = ecW.UseInstList.Top; pInstNode; pInstNode = pNextInstNode) {
        pInst = pInstNode->DataAdr;
        pNextInstNode = pInstNode->Next;
        pCore = &pInst->Core;
        pCore->Timer += sfSysEnvSPF();

        MOVE_TO(MkTestArefRateDiff, EffRateMvVal, pCore->MkTestArefRate, pCore->MkTestArefRateTgt, pCore->MkTestArefRateSpd);
        MOVE_TO(CoreDiffTgtVal, CoreMvVal, pCore->CoreRadius, pCore->CoreRadiusTgt, pCore->CoreRadiusSpd);

        /* one that has shrunk away */
        if (pCore->PolyRadiusTgt <= VANISH_RADIUS && pCore->CoreRadiusTgt <= 0.0f && pCore->CoreRadius <= 0.0f && pCore->CoreRadiusSpd <= 0.0f) {
            delete_effect_instance(pInst);
        } else {
            MOVE_TO(MotionDiff, MotionMv, pCore->AtkMotionRate, pCore->AtkMotionRateTgt, pCore->AtkMotionRateSpd);
            if (pCore->AtkMotionRate < 0.0f) pCore->AtkMotionRate = 0.0f;

            for (LineNo = 0; LineNo < pInst->RadialLineNum; LineNo++) renewal_line_data(&pInst->LineAry[LineNo], LineNo, pCore);
            renewal_calc_ErodeCrack_MeatCore(pInst->MeatCoreAry, pCore, pInst->LineAry, pInst->RadialLineNum);
        }
    }
}

static void init_ErodeCrackWork(void)
{
    memset(&ecW, 0, sizeof(ecW));
    ecW.NextEffID.Contents.AppearNo = 1;
    init_InstList(&ecW);
}

// XBOX 0x00034be0 PC 0x0042d7f0
static void init_InstList(ErodeCrackWork *pW)
{
    int InstNo;
    ErodeCrack_EffInstance *pInst;

    ListInit(&pW->FreeInstList);
    ListInit(&pW->UseInstList);

    for (InstNo = 0; InstNo < INST_NUM; InstNo++) {
        pInst = &ecW.EffInstAry[InstNo];
        ListNodeInit(&pInst->InstNode, pInst);
        ListAddLast(&pW->FreeInstList, &pInst->InstNode);
    }
}

// XBOX 0x00034dd0 PC 0x0042db10
static void delete_effect_instance(ErodeCrack_EffInstance *pInst)
{
    pInst->id.Val = 0;
    ListRemove(&ecW.UseInstList, &pInst->InstNode);
    ListAddLast(&ecW.FreeInstList, &pInst->InstNode);
}

/* Works out where the points of a line are. While the crack throbs, waves run along the line.
   A line gets longer at once, whatever GrowTime was, and only shorter slowly; whether that was meant is not known. It goes on getting shorter below
   its goal, until the crack is taken away or gets new sizes. */
// XBOX 0x00034e50 PC 0x0042db90
static void renewal_line_data(ErodeCrack_Line *pLine, int LineNo, ErodeCrack_CoreData *pCore)
{
    int VtNo;
    ErodeCrack_Vertex *pVt;
    float VtRadius;
    float MvVal;
    float Core2LineEndRate;
    float wave_seed_len;
    float wave_add_len;
    float wave_add_q;
    float len_atk;
    float len_graw;

    MvVal = sfSysEnvSPF() * pLine->GrowRadiusSpd;
    if (MvVal > -0.00001f) pLine->GrowRadius = pLine->GrowRadiusTgt;
    else pLine->GrowRadius += MvVal;

    for (VtNo = 0, pVt = pLine->VertAry; VtNo < LINE_VERT_NUM; VtNo++, pVt++) {
        pVt->AlphaRate = 1.0f;

        /* the place in the texture: one of four pictures side by side, the core below */
        pVt->TexSTQ[0] = (1.0f / 255.0f) * (pLine->TexNo * 63.75f);
        if (VtNo == 0) pVt->TexSTQ[1] = 126.5f / 126.0f;
        else if (VtNo < 3) pVt->TexSTQ[1] = (126.5f - VtNo * 8.0f) * (1.0f / 126.0f);
        else pVt->TexSTQ[1] = (110.5f - (VtNo - 2) * (89.0f / 6.0f)) * (1.0f / 126.0f);

        /* the distance from the middle */
        if (VtNo < 3) {
            VtRadius = VtNo * pCore->CoreRadius * 0.5f;
        } else {
            Core2LineEndRate = (VtNo - 2) * (1.0f / 3.0f);
            VtRadius = Core2LineEndRate * pLine->GrowRadius + (1.0f - Core2LineEndRate) * pCore->CoreRadius;
        }

        pVt->TexSTQ[2] = (VtNo < 3 ? pCore->CoreRadius * 0.8f : pCore->CoreRadius * 0.3f) + VtRadius;

        /* the waves: outwards more than near the core. One runs along the lines once a second, wave_add_q swings four times a second */
        if (VtNo > 0) {
            len_graw = 0.0f;
            len_atk = (0.2f + VtNo * (0.8f / 6.0f)) * pCore->AtkMotionRate * pLine->GrowRadius * 0.6f;
            if (pLine->GrowRadiusSpd != 0.0f) len_graw = VtRadius * 0.0f;      /* always 0; by its name, a line that grows was to have waves too */
            wave_seed_len = len_graw > len_atk ? len_graw : len_atk;
            if (wave_seed_len > 200.0f) wave_seed_len = 200.0f;
            if (!(wave_seed_len <= 0.0001f)) {
                wave_add_len = (0.65f + 0.35f * sgMathSinF((ecW.MinitTimer * 60.0f + (LineNo + VtNo) * 0.2f) * (2.0f * PI))) * wave_seed_len;
                wave_add_q = (sgMathSinF(2.0f * PI * (ecW.MinitTimer * 240.0f)) + 1.0f) * 0.5f;
                pVt->TexSTQ[2] += wave_add_q * wave_add_len * 3.0f;
                VtRadius += wave_add_len;
            }
        }

        sgVectorScale(pVt->Pos, pLine->GrowDirVec, VtRadius);
        sgVector3Add(pVt->Pos, pVt->Pos, pCore->Pos);
        pVt->Pos[3] = 1.0f;
    }
}

/* the place on a line that lies between two of its points */
#define LINE_POS(Dst, pLine, VtNoFloat) { \
    sgVec4 TmpVec; \
    float Rate = (VtNoFloat) - (int)(VtNoFloat); \
    sgVector3Scale(TmpVec, (pLine)->VertAry[(int)(VtNoFloat)].Pos, 1.0f - Rate); \
    sgVector3Scale(Dst, (pLine)->VertAry[(int)(VtNoFloat) + 1].Pos, Rate); \
    sgVector3Add(Dst, Dst, TmpVec); }

/* works out where the four corners of each piece of flesh are */
// XBOX 0x000350f0 PC 0x0042de20
static void renewal_calc_ErodeCrack_MeatCore(ErodeCrack_MeatCore *MeatCoreAry, ErodeCrack_CoreData *pCore, ErodeCrack_Line *LineAry, int LineNum)
{
    int MeatCoreNo;
    sgVec4 SideDir;
    ErodeCrack_MeatCore *pMeat;

    /* MATCH: the two zeros before the third number. In the order 0, 1, 2, 3 the compiler copies the zero before it subtracts (3 bytes more).
       `SideDir[1] = SideDir[3] = 0.0f;` in front of the third number gives the same bytes as these lines. */
    SideDir[0] = pCore->WallNormVec[2];
    SideDir[3] = 0.0f;
    SideDir[1] = 0.0f;
    SideDir[2] = -pCore->WallNormVec[0];
    sgVector3Normalize(SideDir, SideDir);       /* not used */

    for (MeatCoreNo = 0; MeatCoreNo < LineNum + 1; MeatCoreNo++) {
        pMeat = &MeatCoreAry[MeatCoreNo];
        if (MeatCoreNo == LineNum) {            /* the piece over the core */
            LINE_POS(pMeat->PosAry[0], &LineAry[0], pMeat->UseLineVtNoFloat);
            LINE_POS(pMeat->PosAry[1], &LineAry[LineNum >> 2], pMeat->UseLineVtNoFloat);
            LINE_POS(pMeat->PosAry[2], &LineAry[LineNum * 2 >> 2], pMeat->UseLineVtNoFloat);
            LINE_POS(pMeat->PosAry[3], &LineAry[LineNum * 3 >> 2], pMeat->UseLineVtNoFloat);
        } else {
            sgVec4 Vec1;
            sgVec4 Vec2;
            sgVec4 Core2LineVec;
            sgVec4 Core2LineDir;
            sgVec4 Vec;
            int Line0No;
            int Line1No;

            Line1No = MeatCoreNo + 1 < LineNum ? MeatCoreNo + 1 : 0;
            LINE_POS(Vec1, &LineAry[MeatCoreNo], pMeat->UseLineVtNoFloat);
            sgVector3Sub(Vec1, Vec1, pCore->Pos);
            LINE_POS(Vec2, &LineAry[Line1No], pMeat->UseLineVtNoFloat);
            sgVector3Sub(Vec2, Vec2, pCore->Pos);

            /* two corners: outwards between the two lines, and a little behind the middle of the core */
            sgVector3Add(Core2LineVec, Vec1, Vec2);
            sgVector3Normalize(Core2LineDir, Core2LineVec);     /* not used */
            sgVector3Scale(Vec, Core2LineVec, 0.9f);            /* not used either */
            sgVector3Add(pMeat->PosAry[0], Core2LineVec, pCore->Pos);
            sgVector3Scale(Vec, Core2LineVec, -0.3f);
            sgVector3Add(pMeat->PosAry[3], pCore->Pos, Vec);

            /* the other two: on the next line on each side, half a point farther out */
            Line0No = MeatCoreNo - 1 >= 0 ? MeatCoreNo - 1 : MeatCoreNo - 1 + LineNum;
            Line1No = MeatCoreNo + 2 < LineNum ? MeatCoreNo + 2 : MeatCoreNo + 2 - LineNum;
            LINE_POS(pMeat->PosAry[1], &LineAry[Line0No], pMeat->UseLineVtNoFloat + 0.5f);
            LINE_POS(pMeat->PosAry[2], &LineAry[Line1No], pMeat->UseLineVtNoFloat + 0.5f);
        }
    }
}

/* Every pixel drawn from now on is marked in the stencil buffer: the second copy of the lines. The PC and the Xbox have this and the next
   function (the names are ours), the PS2 prototype has neither. The Xbox also switches off the stencil test's own culling, a state the PC does not have. */
// XBOX 0x00035690 PC 0x0042e400
static void StencilCount(void)
{
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILPASS, D3DSTENCILOP_INCR);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILWRITEMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILREF, 0);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILCULLENABLE, FALSE);
}

/* From now on only marked pixels are drawn: so the flesh can be seen on the lines and nowhere else. */
// XBOX 0x00035740 PC 0x0042e4a0
static void StencilOnlyMarked(void)
{
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFUNC, D3DCMP_LESS);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILZFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILFAIL, D3DSTENCILOP_KEEP);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILWRITEMASK, 0xffffffff);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILREF, 0);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILENABLE, TRUE);
    IDirect3DDevice8_SetRenderState(d3d_device, D3DRS_STENCILCULLENABLE, FALSE);
}

/* Each crack in five steps: the ground, the moved copy of the lines (added), the lines (taken from the picture), the flesh (mixed), and its
   moved copy (taken from the picture). */
// XBOX 0x000369d0 PC 0x0042f610
void ErodeCrack3LDK_DrawData(sfObj *pObj)
{
    static sgVec4 EmbossOfsVec = { 0.0f, EMBOSS_DIST, 0.0f, 0.0f };     /* not used: each crack has its own */
    static unsigned char ABrendVtCol[4] = { 0x73, 0x73, 0x73, 0x32 };
    static unsigned char AMinusCol[4] = { 0x64, 0x6e, 0x78, 0x1c };
    ListNode *pInstNode;
    ErodeCrack_EffInstance *pInst;
    int LineNo;

    if (pObj->step == 0) return;

    pc2dSaveStencil();
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_STENCIL, 0, 1.0f, 0);

    for (pInstNode = ecW.UseInstList.Top; pInstNode; pInstNode = pInstNode->Next) {
        pInst = pInstNode->DataAdr;

        draw_erode_bg(pInst, ALPHA_MIX, 0x20);

        StencilCount();
        for (LineNo = 0; LineNo < pInst->RadialLineNum; LineNo++) {
            draw_one_crack_line(&pInst->LineAry[LineNo], &pInst->LineAry[LineNo != pInst->RadialLineNum - 1 ? LineNo + 1 : 0],
                                ALPHA_FIX_ADD(0x58), pInst->Core.MkTestArefRate, pInst->Core.EmbossOfsVec);
        }

        pc2dStencilOff();
        for (LineNo = 0; LineNo < pInst->RadialLineNum; LineNo++) {
            draw_one_crack_line(&pInst->LineAry[LineNo], &pInst->LineAry[LineNo != pInst->RadialLineNum - 1 ? LineNo + 1 : 0],
                                ALPHA_FIX_SUB(0x68), pInst->Core.MkTestArefRate, 0);
        }

        StencilOnlyMarked();
        draw_data_ErodeCrack_MeatCore(pInst, ALPHA_MIX, ABrendVtCol, 0);
        draw_data_ErodeCrack_MeatCore(pInst, ALPHA_SUB, AMinusCol, pInst->Core.EmbossOfsVec);
        pc2dStencilOff();
    }
    pc2dRestoreStencil();
}

/* The dark ground: a fan around the core, nine tenths as wide as the lines are long. Returns 0, and draws nothing, if a point is too near the
   camera or far beside the screen. */
// XBOX 0x000357f0 PC 0x0042e540
static int draw_erode_bg(ErodeCrack_EffInstance *pInst, u64 AlphaReg, unsigned char VtAlpha)
{
    int VtNo;
    sgVec4 KeepVt0_Pos;
    sgTexData *pTex;
    unsigned int cbp;

    pcPrimClear();
    for (VtNo = -1; VtNo <= pInst->RadialLineNum; VtNo++) {
        sgVec4 Pos;
        sgVec4 ScrPos;
        sgVec4 Vec;
        float fs, ft;
        float inv_w;
        float radius;
        float ang;
        float x, y;

        if (VtNo == -1) {
            fs = 96.125f / 255.0f;
            ft = 64.0f / 126.0f;
            sgVectorCopy(Pos, pInst->Core.Pos);
        } else {
            ang = VtNo * (2.0f * PI) / pInst->RadialLineNum;
            fs = 96.125f / 255.0f + 0.12375f * sgMathSinF(ang);
            ft = 64.0f / 126.0f + 0.495f * sgMathCosF(ang);
            if (VtNo == pInst->RadialLineNum) {
                sgVectorCopy(Pos, KeepVt0_Pos);
            } else {
                radius = pInst->LineAry[VtNo].GrowRadius * 0.9f;
                sgVectorScale(Vec, pInst->LineAry[VtNo].GrowDirVec, radius);
                sgVectorAdd(Pos, Vec, pInst->Core.Pos);
                Pos[3] = 1.0f;
                if (VtNo == 0) sgVectorCopy(KeepVt0_Pos, Pos);
            }
        }

        sgMatrixMulVector(ScrPos, ecW.Wld2ScrMat, Pos);

        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVectorScale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        x = SCR_X(ScrPos[0]);
        y = SCR_Y(ScrPos[1]);
        pcPrimPointFan(x, y, ScrPos[2], fs, ft, PTCL_RGBA(0x14, 0x14, 0x0f, VtAlpha));
    }

    pTex = sf2dGetTex(ERODE_TEX_BG, 0);
    cbp = sf2dGetCBP(ERODE_TEX_BG, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    pcPrimNoZWrite = 1;
    pcPrimDraw(AlphaReg, PRIM_FAN_TEX, TEST_NEAR_PASS, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    return 1;
}

/* All pieces of flesh of a crack. EmbossOfsVec 0: in their place. Always returns 1. */
// XBOX 0x000361d0 PC 0x0042f070
static int draw_data_ErodeCrack_MeatCore(ErodeCrack_EffInstance *pInst, u64 AlphaReg, unsigned char *VtCol, float *EmbossOfsVec)
{
    int MeatCoreNo;
    sgTexData *pTex;
    unsigned int cbp;
    int drawn = 0;

    pcPrimClear();
    for (MeatCoreNo = 0; MeatCoreNo < pInst->RadialLineNum + 1; MeatCoreNo++) {
        drawn |= mk_packet_of_one_meat_core(&pInst->MeatCoreAry[MeatCoreNo], VtCol, EmbossOfsVec);
    }
    if (drawn) {
        pTex = sf2dGetTex(ERODE_TEX_MEAT, 0);
        cbp = sf2dGetCBP(ERODE_TEX_MEAT, 0);
        pcTexSet(pTex, 0);
        pcTexSetClut(cbp, 0, 0);
        pcPrimNoZWrite = 1;
        pcPrimDraw(AlphaReg, PRIM_STRIP_TEX, TEST_NEAR_PASS2, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
        pcPrimNoZWrite = 0;
    }
    return 1;
}

/* One piece. Returns 1 if there is something to draw. */
// XBOX 0x00035ac0 PC 0x0042e860
static int mk_packet_of_one_meat_core(ErodeCrack_MeatCore *pMeatCore, unsigned char *VtCol, float *EmbossOfsVec)
{
    int VtNo;
    pcVertex v[4];

    for (VtNo = 0; VtNo < 4; VtNo++) {
        sgVec4 Pos;
        sgVec4 ScrPos;
        float fs, ft;
        float inv_w;

        sgVectorCopy(Pos, pMeatCore->PosAry[VtNo]);

        switch (VtNo) {
        default:
            ;                                   /* MATCH: a label of its own; without it 41 bytes differ */
            /* fall through */
        case 0:                                 /* the left upper corner of the picture */
            fs = 1.0f / 62.0f;
            ft = 1.0f / 62.0f;
            break;
        case 1:                                 /* right upper */
            fs = 63.0f / 62.0f;
            ft = 1.0f / 62.0f;
            break;
        case 2:                                 /* left lower */
            fs = 1.0f / 62.0f;
            ft = 63.0f / 62.0f;
            break;
        case 3:                                 /* right lower */
            fs = 63.0f / 62.0f;
            ft = 63.0f / 62.0f;
            break;
        }

        if (EmbossOfsVec) sgVector3Add(Pos, Pos, EmbossOfsVec);
        sgMatrixMulVector(ScrPos, ecW.Wld2ScrMat, Pos);

        if (ScrPos[3] < SCR_NEAR) return 0;
        inv_w = 1.0f / ScrPos[3];
        sgVectorScale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return 0;

        v[VtNo].u = fs;
        v[VtNo].v = ft;
        v[VtNo].col = PTCL_RGBA(VtCol[0], VtCol[1], VtCol[2], VtCol[3]);
        v[VtNo].x = SCR_X(ScrPos[0]);
        v[VtNo].y = SCR_Y(ScrPos[1]);
        v[VtNo].z = ScrPos[2];
        v[VtNo].w = 1.0f / (inv_w * pMeatCore->VtTexQAry[VtNo]);
    }

    pcPrimSetW(1.0f);
    pcPrimQuad(&v[0], &v[1], &v[3], &v[2]);
    pcPrimSetW(-1.0f);
    return 1;
}

/* The strip between two lines, from the middle outwards, with the picture of pLine0. EmbossOfsVec 0: in its place. Always returns 1. */
// XBOX 0x00035d10 PC 0x0042eac0
static int draw_one_crack_line(ErodeCrack_Line *pLine0, ErodeCrack_Line *pLine1, u64 AlphaReg, float MkTestArefRate, float *EmbossOfsVec)
{
    int VtNo;
    ErodeCrack_Vertex *pVt0;
    ErodeCrack_Vertex *pVt1;
    u64 flags;
    sgTexData *pTex;
    unsigned int cbp;
    float rate;
    float aref;
    int AryNo;
    unsigned char VtCol[4] = { 0x1c, 0x20, 0x20, 0xff };

    /* the limit for alpha: the higher MkTestArefRate, the more of the picture passes */
    rate = (1.0f + MkTestArefRate) * MkTestArefRate * 0.5f;
    aref = (250.0f - 128.0f * (0.05f + 0.95f * sgMathSinF(rate * RAD(90.0f))
                               + 0.025f * (1.0f + sgMathSinF(rate * (8.0f * PI))))) * 0.5f;
    if (aref < 64.0f) aref = 64.0f;
    else if (aref > 127.5f) aref = 127.5f;

    flags = (u64)aref << 4 | TEST_NEAR_ALPHA;

    pcPrimClear();
    pVt0 = pLine0->VertAry;
    pVt1 = pLine1->VertAry;
    for (VtNo = 0; VtNo < LINE_VERT_NUM; VtNo++, pVt0++, pVt1++) {
        for (AryNo = 0; AryNo < 2; AryNo++) {
            ErodeCrack_Vertex *pVt;
            sgVec4 Pos;
            sgVec4 ScrPos;
            float inv_w;
            float TexS, TexT;
            float x, y, z;

            if (AryNo == 0) pVt = pVt0;
            else pVt = pVt1;

            if (EmbossOfsVec) sgVector3Add(Pos, pVt->Pos, EmbossOfsVec);
            else sgVectorCopy(Pos, pVt->Pos);

            sgMatrixMulVector(ScrPos, ecW.Wld2ScrMat, Pos);
            if (ScrPos[3] < SCR_NEAR) continue;
            inv_w = 1.0f / ScrPos[3];
            sgVectorScale(ScrPos, ScrPos, inv_w);
            if (SCR_OUT(ScrPos)) continue;

            if (VtNo == 0) TexS = pVt0->TexSTQ[0] + 0.25f * 0.3f;
            else TexS = pVt0->TexSTQ[0] + 0.25f * AryNo;
            TexT = pVt->TexSTQ[1];

            x = SCR_X(ScrPos[0]);
            y = SCR_Y(ScrPos[1]);
            z = ScrPos[2];
            pcPrimSetW(1.0f / (inv_w * pVt->TexSTQ[2]));
            pcPrimPoint(x, y, z, TexS, TexT, PTCL_RGBA(VtCol[0], VtCol[1], VtCol[2], VtCol[3]));
        }
    }

    pTex = sf2dGetTex(ERODE_TEX_LINE, 0);
    cbp = sf2dGetCBP(ERODE_TEX_LINE, 0);
    pcTexSet(pTex, 0);
    pcTexSetClut(cbp, 0, 0);

    pcPrimNoZWrite = 1;
    pcPrimDraw(AlphaReg, PRIM_STRIP_TEX, flags, 1, pTex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
    pcPrimNoZWrite = 0;
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
