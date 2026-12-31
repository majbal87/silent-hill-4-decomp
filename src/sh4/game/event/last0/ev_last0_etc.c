/* sh4/game/event/last0/ev_last0_etc.c: the great wheel of thorns ("toge") in the ritual chamber, and the pool of blood under it.
   Not on the PC under their own names (merged with equal functions): ev_last0_ls02_toge_draw, ev_last0_ls02_toge_end. */
#include "ev_last0.h"
#include "game_demo.h"

#define TOGE_FILE(n) (FILE_LS02 + ((n) << 16))          /* file n of its archive */
#define N_RINGS 5                                       /* the wheel's rings: every second bone */

typedef struct {                                /* behind sfObj.work_pt0 */
    float rot[N_RINGS];                         /* 00 the turning of each ring */
    float r[N_RINGS];                           /* 14 ring 0: how far it turns in a frame; the others: the phase of their swinging */
    sgVec4 q[N_RINGS];                          /* 30 how each stood at the beginning */
    LastPoolSurface_PoolParam stPool;           /* 80 */
    sfObj *objPool;                             /* 90 */
} TogeWork;                                     /* 0xa0 bytes */

// PC 0x004e4b10
int ev_last0_ls02_toge_init(sfObj *obj)
{
    int i;
    sgVec4 s_toge = { 1.0f, 1.0f, 1.0f, 1.0f };
    sfCharacter *chrToge;
    sgBone *bone;
    TogeWork *wk;
    _evBgCharData dat = { TOGE_FILE(5), TOGE_FILE(6), 0, 0 };

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(TogeWork));
    wk = (TogeWork *)obj->work_pt0;
    ev_cmn_bg_char_init(obj, &dat);
    chrToge = ev_cmn_bg_char_GetInst(obj);
    for (i = 0; i < N_RINGS; i++) {
        bone = sfCharacterBone(chrToge, i * 2);
        sgBoneSetLocalScale(bone, s_toge);
        sgBoneGetLocalRot(bone, wk->q[i]);
    }
    {
        sgVec4 CenterPos = { 0.0f, 50.0f, 0.0f, 1.0f };
        int fDemo = obj->thread_no == GAME_THREAD_DEMO;
        wk->stPool.BloodSpreadRate = 1.0f;
        wk->stPool.RingRadius = 700.0f;
        wk->stPool.RingSinkDir = 0.0f;
        wk->stPool.SplashRate = 1.0f;
        wk->objPool = LastPoolSurface_Init(&wk->stPool, CenterPos, fDemo);
    }
    return 1;
}

// PC 0x004e4c50
int ev_last0_ls02_toge_exec(sfObj *obj)
{
    int i;
    sgVec4 r;
    sgBone *bone;
    sfCharacter *chrToge;
    float spd;
    TogeWork *wk;

    wk = (TogeWork *)obj->work_pt0;
    chrToge = ev_cmn_bg_char_GetInst(obj);
    for (i = 0; i < N_RINGS; i++) {
        bone = sfCharacterBone(chrToge, i * 2);
        spd = sfSysEnvSPF();
        if (i == 0) {
            wk->r[i] = spd;
            spd = -spd;
        } else {
            spd = (spd * 0.5f) / (i + 1);
            wk->r[i] = sgMathAngleRegulateF(spd + wk->r[i]);
            spd = sgMathSinF(wk->r[i]) * 0.0785;
        }
        wk->rot[i] = sgMathAngleRegulateF(wk->rot[i] + spd);
        sgQuatFromAxisAngle(r, sg_vector_unit_x, wk->rot[i]);
        sgQuatMul(r, wk->q[i], r);
        sgBoneSetLocalRot(bone, r);
    }
    ev_cmn_bg_char_exec(obj);
    /* true in the frame in which ring 0 comes to 0, and in every frame of the half turn after it */
    if (wk->rot[0] > 0.0f ? wk->rot[0] - wk->r[0] < 0.0f : wk->rot[0] - wk->r[0] < 3.1415927f) {
        LastPoolSurface_Renewal(wk->objPool, &wk->stPool);
    }
    return 1;
}

int ev_last0_ls02_toge_draw(sfObj *obj)
{
    ev_cmn_bg_char_draw(obj);
    return 1;
}

int ev_last0_ls02_toge_end(sfObj *obj)
{
    ev_cmn_bg_char_end(obj);
    return 1;
}

/* an object for a demo, which calls init, exec and the others itself */
// PC 0x004e4da0
sfObj *ev_last0_ls02_toge_construct_for_demo(void)
{
    sfObj *obj;
    GameObjFigureData *fig;

    obj = sfObjAllocate();
    sfObjConstruct(obj, sfObjFuncDummy);
    if (!GameObjConstruct(obj, GAME_OBJ_TYPE_FIGURE)) {
        sfObjDestruct(obj);
        return 0;
    }
    fig = GameObjGetWorkFigure(obj);
    fig->x = fig->y = fig->z = 0.0f;
    sfObjSetThread(obj, GAME_THREAD_DEMO);
    return obj;
}

// PC 0x004e4df0
void ev_last0_ls02_toge_destruct_for_demo(sfObj *obj)
{
    GameObjDestruct(obj);
    sfObjDestruct(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
