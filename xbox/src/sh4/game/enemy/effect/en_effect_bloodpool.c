/* sh4/game/enemy/effect/en_effect_bloodpool.c: the pool of blood under a dead enemy or a ghost pinned down by the sword, an effect object
   (en_effect_obj.c). A new one grows from
   nothing; en_manage.c remembers it, and when Henry comes back it is there at once in its full size. Dogs and leeches smell a
   pool and come to it (EnemySenseSmellOfBlood).

   It is drawn as four triangles around the middle, three times: taken off the picture, then mixed with it, then the fog over it. */
#include "gamemain.h"           /* GAME_STAGE_... */
#include "game_misc.h"          /* miscOptionGetPtr: the color of blood */
#include "game_effect.h"        /* SCR_X ... */
#include "en_hit_effect.h"
#include "en_texture.h"         /* BLOOD_POOL_TEX_FILE */
#include "sf_2d.h"
#include "sg_texture.h"
#include "sys_storage.h"

typedef struct {
    sgVec4 pos;                                 /* 00 a little above the floor */
    sgVec4 normal;                              /* 10 the floor's */
    float max_size;                             /* 20 */
    float size;                                 /* 24 */
    float ang_y;                                /* 28 how it is turned */
    float edge_col_rate;                        /* 2c 1 to 0.6: how strong the color is at the corners */
    float center_tex_q;                         /* 30 0.05 to 1: draws the picture together toward the middle */
} EnemyEffectBloodPoolData;                     /* 0x34 bytes */

/* EnemyEffectObjGetFirstType. FAST: its full size at once; GROW: from nothing; DUMMY: not drawn, only smelled (a dead leech) */
enum { BLOODPOOL_TYPE_FAST, BLOODPOOL_TYPE_GROW, BLOODPOOL_TYPE_DUMMY };

// XBOX 0x0007a780 PC 0x00476f60
sfObj *EnemyEffectSetBloodPool_Demo(float *pos, float size)
{
    sfObj *obj = EnemyEffectObjSet(ENEMY_EFFECT_BLOODPOOL, pos, size, BLOODPOOL_TYPE_GROW);

    sfObjSetThread(obj, GAME_THREAD_DEMO);
    return obj;
}

// XBOX 0x0007a7b0 PC 0x00476f90
sfObj *EnemyEffectSetBloodPool(float *pos, float size)
{
    sfObj *obj;

    if (EnemyNowStage() == GAME_STAGE_WATER && EnemyNowScene() == SCENE_MZ31_TOWER) return 0;
    obj = EnemyEffectObjSet(ENEMY_EFFECT_BLOODPOOL, pos, size, BLOODPOOL_TYPE_GROW);
    EnemyManageDataSetBloodPool(pos, size);
    return obj;
}

// XBOX 0x0007a7f0 PC 0x00476fd0
sfObj *EnemyEffectSetBloodPoolFast(float *pos, float size)
{
    sfObj *obj = EnemyEffectObjSet(ENEMY_EFFECT_BLOODPOOL, pos, size, BLOODPOOL_TYPE_FAST);

    return obj;
}

// XBOX 0x0007a810 PC 0x00476ff0
sfObj *EnemyEffectSetBloodPoolDummy(float *pos, float size)
{
    sfObj *obj = EnemyEffectObjSet(ENEMY_EFFECT_BLOODPOOL, pos, size, BLOODPOOL_TYPE_DUMMY);

    return obj;
}

// XBOX 0x0007a830 PC 0x00477010
void EnemyEffectBloodPoolConstruct(sfObj *obj)
{
    EnemyEffectBloodPoolData *pd;
    EnemyMeasureResult mres;
    sgVec4 pos, vec;
    int type, c;

    sgVu0SendMicroCode();
    EnemyEffectObjEntry(obj, ENEMY_EFFECT_BLOODPOOL, 1 << ENEMY_EFAT_BLOOD);
    pd = (EnemyEffectBloodPoolData *)EnemySubObjWorkAllocate(obj, sizeof(EnemyEffectBloodPoolData));
    EnemyEffectObjGetFirstPos(obj, pos);
    EnemyEffectObjSetPos(obj, pos);
    if (EnemyMeasureFloor(&mres, pos) && mres.pos[1] < pos[1] + 200.0f) {
        sgVector3Scale(vec, mres.normal, 4.0f);
        sgVector3Add(pd->pos, mres.pos, vec);
        sgVectorCopy(pd->normal, mres.normal);
    } else {
        sgVectorCopy(pd->pos, pos);
        sgVectorCopy(pd->normal, (float *)en_vector_unit_y_minus);
    }
    pd->max_size = EnemyEffectObjGetFirstRot(obj);                              /* EnemyEffectObjSet: the size stands there */
    type = EnemyEffectObjGetFirstType(obj);
    /* where the floor is uneven or ends: smaller, until it has room; after nine tries there is no pool. Not asked in the forest */
    if (type != BLOODPOOL_TYPE_DUMMY && EnemyNowStage() != GAME_STAGE_FOREST) {
        c = 0;
        while (EnemyClCheckTargetSpace(pd->pos, pd->normal, pd->max_size, 100.0f) <= EN_CL_SPACE_NOT_FLAT) {
            pd->max_size *= 0.8f;
            c++;
            if (c > 8) {
                EnemyEffectObjSuicide(obj);
                break;
            }
        }
    }
    switch (type) {
    case BLOODPOOL_TYPE_GROW:
        pd->size = 0.0f;
        break;
    case BLOODPOOL_TYPE_DUMMY:
        GameObjSetRenderFunc(obj, 0);
        /* fall through */
    default:
        pd->size = pd->max_size;
        break;
    }
    pd->ang_y = sgMathRandF() * (2.0f * PI);
}

// XBOX 0x0007a9b0 PC 0x004771e0
void EnemyEffectBloodPoolDestruct(sfObj *obj)
{
    EnemyEffectObjRemove(obj);
}

// XBOX 0x0007a9c0 PC 0x004771f0
void EnemyEffectBloodPoolHandle(sfObj *obj)
{
    EnemyEffectBloodPoolData *pd;
    float dt, SizeRate, q_rate;

    dt = EnemySecondPerFrame();
    pd = (EnemyEffectBloodPoolData *)obj->work_pt0;
    /* 7.5 cm a second at first, and slower the nearer it is to max_size */
    pd->size += dt * 15.0f * sgMathSqrtF((pd->max_size - pd->size) / pd->max_size);
    if (pd->size > pd->max_size) pd->size = pd->max_size;
    SizeRate = pd->size / (pd->max_size + 2.0f);
    if (SizeRate < 0.2f) {
        pd->center_tex_q = 0.05f;
    } else {
        q_rate = (SizeRate - 0.2f) / 0.8f;
        pd->center_tex_q = 0.05f + 0.95f * (q_rate * q_rate * q_rate * q_rate);
    }
    pd->edge_col_rate = 1.0f - 0.4f * SizeRate;
}

static sgTexData *blood_pool_tex_confirm_and_get_tex0(void);
static void make_packet_of_blood_pool(float *CenterPos, float *Normal, sgTexData *Tex, u64 AlphaReg, u8 *VtCol, float AngY, float Size,
                                      float CenterTexQ, float EdgeColRate, int FogUseFlag);

// XBOX 0x0007afe0 PC 0x00477760
void EnemyEffectBloodPoolDraw(sfObj *obj)
{
    EnemyEffectBloodPoolData *pd;

    EnemyObjDrawCommonHandle(obj);
    pd = (EnemyEffectBloodPoolData *)obj->work_pt0;
    if (!pcNoEffects) {
        sgTexData *tex;
        u8 FogCol[4];
        int blood_col;
        /* by the player's choice: red, green, purple */
        static u8 MinusColAry[3][4] = { { 0x20, 0x62, 0x5d, 0x80 }, { 0x5a, 0x1e, 0x5d, 0x80 }, { 0x1e, 0x62, 0x0a, 0x80 } };
        static u8 BlendColAry[3][4] = { { 0x2c, 0x23, 0x0f, 0x40 }, { 0x0a, 0x41, 0x0f, 0x40 }, { 0x2d, 0x0f, 0x46, 0x80 } };

        tex = blood_pool_tex_confirm_and_get_tex0();
        blood_col = miscOptionGetPtr()->blood_col;
        make_packet_of_blood_pool(pd->pos, pd->normal, tex, ALPHA_SUB, MinusColAry[blood_col], pd->ang_y, pd->size,
                                  0.35f + 0.65f * pd->center_tex_q, pd->edge_col_rate, 0);
        make_packet_of_blood_pool(pd->pos, pd->normal, tex, ALPHA_MIX, BlendColAry[blood_col], pd->ang_y * 1.2f, pd->size,
                                  0.8f * pd->center_tex_q, pd->edge_col_rate, 0);
        sfSceneGetFogColor(FogCol);
        FogCol[3] = (255 - sfSceneFogValue(pd->pos)) * 0.5f;
        make_packet_of_blood_pool(pd->pos, pd->normal, tex, ALPHA_MIX, FogCol, pd->ang_y, pd->size, 0.35f + 0.65f * pd->center_tex_q,
                                  pd->edge_col_rate, 1);
    }
}

/* Sets the texture for drawing. The first half sets nothing: the file has the picture only together with its colors. Returns the picture (the PS2:
   its TEX0 register). BUG (original): if the file is not loaded, nothing sets tex_data. It never happens: enemy_tex.bin belongs to every stage in
   which a pool can be. And pcPrimDraw only asks whether it is 0. */
// XBOX 0x0007aab0 PC 0x004772d0
static sgTexData *blood_pool_tex_confirm_and_get_tex0(void)
{
    sgTexData *tex_data;

    {
        sgTexArc *tex_arc = (sgTexArc *)sfFileArcGetAddress(BLOOD_POOL_TEX_FILE);
        if (tex_arc) {
            tex_data = sgTexArcGetTexture(tex_arc, 0);
            if (tex_data) pcTexSet(tex_data, 0);
        }
    }
    {
        sgTexArc *tex_arc = (sgTexArc *)sfFileArcGetAddress(BLOOD_POOL_TEX_FILE);
        sgClutData *clut_data;
        if (tex_arc) {
            clut_data = sgTexArcGetClut(tex_arc, 0);
            if (clut_data) pcTexSetClut((u32)clut_data, 0, 0);
        }
    }
    return tex_data;
}

/* Draws the pool once: a square on the floor, Size from its middle to each side, turned by AngY. It is a fan of six points: the middle, a little
   higher, and the four corners, the first corner again at the end. If one of them is too near or too far beside the picture nothing is drawn.
   FogUseFlag changes nothing: pcPrimDraw switches the fog off. */
// XBOX 0x0007ab20 PC 0x00477340
static void make_packet_of_blood_pool(float *CenterPos, float *Normal, sgTexData *Tex, u64 AlphaReg, u8 *VtCol, float AngY, float Size,
                                      float CenterTexQ, float EdgeColRate, int FogUseFlag)
{
    int VtNo;
    float C2Pos1x, C2Pos1z, C2Pos1y, C2Pos2y;   /* from the middle to the first corner; the second is that one turned by 90 degrees */
    sgMat4 wsMat;
    u64 prim;
    float inv_ny;

    sfCameraGetWorldScreenMatrix(wsMat);
    /* to the corner: Size times the root of 2. Its height follows from the floor's slope */
    C2Pos1x = sgMathSinF(AngY) * Size * 1.414f;
    C2Pos1z = sgMathCosF(AngY) * Size * 1.414f;
    inv_ny = 1.0f / Normal[1];
    C2Pos1y = -((C2Pos1x * Normal[0] + C2Pos1z * Normal[2]) * inv_ny);
    C2Pos2y = -((C2Pos1z * Normal[0] - C2Pos1x * Normal[2]) * inv_ny);
    prim = (u64)FogUseFlag << 5 | PRIM_FAN_TEX;         /* and fog, which pcPrimDraw switches off again */
    pcPrimClear();
    for (VtNo = 0; VtNo < 6; VtNo++) {
        sgVec4 WPos;
        sgVec4 ScrPos;
        float inv_w, fS, fT, fq, rgb_rate;
        float x, y, z;
        u32 col;

        WPos[0] = CenterPos[0];
        WPos[1] = CenterPos[1];
        WPos[2] = CenterPos[2];
        WPos[3] = 1.0f;
        switch (VtNo) {
        default:
            ;                                   /* MATCH: a label of its own; without it 645 bytes differ */
        /* fall through */
        case 0:                                 /* the middle */
            WPos[1] -= 4.0f;
            sfSceneFogValue(WPos);              /* nobody takes the answer */
            fq = CenterTexQ;
            fS = 0.5f;
            fT = 0.5f;
            rgb_rate = 1.0f;
            break;
        case 1:                                 /* the first corner, and again at the end */
        case 5:
            WPos[0] += C2Pos1x; WPos[1] += C2Pos1y; WPos[2] += C2Pos1z;
            fq = 1.0f;
            fS = 3.5f / 64.0f;                  /* the picture has 64 x 64 pixels; the outermost three are left out */
            fT = 3.5f / 64.0f;
            rgb_rate = EdgeColRate;
            break;
        case 2:
            WPos[0] += C2Pos1z; WPos[1] += C2Pos2y; WPos[2] -= C2Pos1x;
            fq = 1.0f;
            fS = 60.5f / 64.0f;
            fT = 3.5f / 64.0f;
            rgb_rate = EdgeColRate;
            break;
        case 3:
            WPos[0] -= C2Pos1x; WPos[1] -= C2Pos1y; WPos[2] -= C2Pos1z;
            fq = 1.0f;
            fS = 60.5f / 64.0f;
            fT = 60.5f / 64.0f;
            rgb_rate = EdgeColRate;
            break;
        case 4:
            WPos[0] -= C2Pos1z; WPos[1] -= C2Pos2y; WPos[2] += C2Pos1x;
            fq = 1.0f;
            fS = 3.5f / 64.0f;
            fT = 60.5f / 64.0f;
            rgb_rate = EdgeColRate;
            break;
        }
        sgMatrixMulVector(ScrPos, wsMat, WPos);
        if (ScrPos[3] < SCR_NEAR) return;
        inv_w = 1.0f / ScrPos[3];
        sgVector3Scale(ScrPos, ScrPos, inv_w);
        if (SCR_OUT(ScrPos)) return;
        col = PTCL_RGBA((int)(VtCol[0] * rgb_rate), (int)(VtCol[1] * rgb_rate), (int)(VtCol[2] * rgb_rate), VtCol[3]);
        x = SCR_X(ScrPos[0]);
        y = SCR_Y(ScrPos[1]);
        z = ScrPos[2];
        pcPrimSetW(1.0f / (fq * inv_w));
        pcPrimPointFan(x, y, z, fS, fT, col);
    }
    pcPrimNoZWrite = 1;
    pcPrimDraw(AlphaReg, prim, TEST_NEAR_PASS, 1, Tex, 1.0f, 1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2_W);
    pcPrimNoZWrite = 0;
}

// XBOX 0x0007afd0 PC 0x00477750
float EnemyEffectBloodPoolGetRange(sfObj *obj)
{
    return ((EnemyEffectBloodPoolData *)obj->work_pt0)->size;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
