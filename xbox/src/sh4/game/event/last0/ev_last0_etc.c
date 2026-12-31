/* sh4/game/event/last0/ev_last0_etc.c: the great wheel of thorns ("toge") in the ritual chamber, and the pool of blood under it.
   Without a place of its own: ev_last0_ls02_toge_end (the linker made it one with equal functions of other levels, 0xdede0). */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of ev_last0_demo.c and of ev_last0_text.c: the files there that have them fill the sets
                                           the program has */
#include "ev_last0.h"
#include "game_demo.h"

#define TOGE_FILE(n) (FILE_LS02 + ((n) << 16))          /* file n of its archive */
#define N_RINGS 5                                       /* the wheel's rings: every second bone */

typedef struct {                                /* behind sfObj.work_pt0 */
    float rot[N_RINGS];                         /* 00 the turning of each ring */
    float r[N_RINGS];                           /* 14 ring 0: how far it turns in a frame; the others: the phase of their swinging */
    sgVec4 q[N_RINGS];                          /* 28 how each stood at the beginning */
    LastPoolSurface_PoolParam stPool;           /* 78 */
    sfObj *objPool;                             /* 88 */
} TogeWork;                                     /* 0x8c bytes */

// XBOX 0x000e7c50 PC 0x004e4b10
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

// XBOX 0x000e7d80 PC 0x004e4c50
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
        if (i == 0) {
            wk->r[i] = sfSysEnvSPF();
            spd = -wk->r[i];
        } else {
            /* MATCH: the brackets round the product, and the cast in the next line. Without the brackets 20 bytes differ: the division stands
               behind the push for the call, and the last sum has its two numbers the other way round. Without the cast only the sum (15). A cast to
               float in place of the brackets gives the same bytes. A bracket or a cast round a float is a step of its own for this
               compiler (docs/stand-ins.md, "Proven though it looks odd"). */
            wk->r[i] = sgMathAngleRegulateF(wk->r[i] + (sfSysEnvSPF() * 0.5f) / (i + 1));
            spd = (float)(sgMathSinF(wk->r[i]) * 0.0785);
        }
        wk->rot[i] = sgMathAngleRegulateF(wk->rot[i] + spd);
        sgQuatFromAxisAngle(r, sg_vector_unit_x, wk->rot[i]);
        sgQuatMul(r, wk->q[i], r);
        sgBoneSetLocalRot(bone, r);
    }
    ev_cmn_bg_char_exec(obj);
    /* true in the frame in which ring 0 comes to 0, and in every frame of the half turn after it */
    if (wk->rot[0] > 0.0f ? wk->rot[0] - wk->r[0] < 0.0f : wk->rot[0] - wk->r[0] < PI) {
        LastPoolSurface_Renewal(wk->objPool, &wk->stPool);
    }
    return 1;
}

// XBOX 0x000e7ed0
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
// XBOX 0x000e7ef0 PC 0x004e4da0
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

// XBOX 0x000e7f50 PC 0x004e4df0
void ev_last0_ls02_toge_destruct_for_demo(sfObj *obj)
{
    GameObjDestruct(obj);
    sfObjDestruct(obj);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
