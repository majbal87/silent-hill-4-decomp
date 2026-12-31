/* sh4/game/room/phenom_doll.c: the haunted wall of the living room: 15 dolls hang on it and move now and then. When it is over they go into
   the wall one after another. */
#include "game_room.h"
#include "sys_storage_files.h"

#define DOLL_MAX 15
#define DOLL_DIST_Y 70.0f                       /* two dolls are at least so far apart, up or sideways */
#define DOLL_DIST_Z 35.0f
#define SE_DOLL                 0xcac6          /* sounds on and on until it is over; not while they go into the wall */
/* the steps of one doll (PhenomDollSub) */
#define DOLL_STEP_MAKE          0
#define DOLL_STEP_COME_OUT      1               /* never reached: see DOLL_STEP_MAKE */
#define DOLL_STEP_HANG          2               /* until it moves */
#define DOLL_STEP_MOVE          3
#define DOLL_STEP_WAIT_TURN     10              /* it is over: waits for its turn */
#define DOLL_STEP_GO_IN         11              /* goes into the wall */
#define DOLL_STEP_GONE          12

static sgVec4 lit_dirction = { 0.0f, 1.0f, 1.0f, 0.0f };        /* "dirction" is the developers' */
static sgVec4 lit_color = { 0.74f, 0.39f, 0.43f, 0.0f };
static sgVec4 lit_pos = { 430.0f, -312.0f, -216.0f, 0.0f };
static int doll_app_flag;                       /* 1: the dolls are there */
static sgLight doll_light;
static u32 doll_light_id;
static PhenomObj *PDWptr;                       /* the phenomenon's own object: its sptr holds the dolls */

/* one doll. timer: once it is over, the frames until its turn; below 0 how far it has gone into the wall, in half units */
// XBOX 0x00146960 PC 0x00548600
static void PhenomDollSub(sfObj *obj)
{
    PhenomObj *pppptr = (PhenomObj *)obj->work_pt0;
    sfCharacter *chara = &pppptr->chara;
    sgVec4 q;
    sgVec4 last_pos;
    sgAnime *anm;
    float f;

    switch (obj->step) {
    case DOLL_STEP_MAKE:
        pppptr->timer = 0;
        GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        PhenomMdlTexSet(obj, chara, PHENOM_FILE(22), PHENOM_FILE(4), pppptr->pos0);
        GameObjEntryCharacter(obj, chara);
        sgQuatFromAxisAngle(q, sg_vector_unit_y, PI / 2.0f);
        sfCharacterSetRot(chara, q);
        PhenomAnimeSet(chara, PHENOM_FILE(51));
        anm = sfCharacterAnime(chara);
        obj->step += DOLL_STEP_MOVE - DOLL_STEP_MAKE;           /* leaves out the two between them */
        break;
    case DOLL_STEP_COME_OUT:
        pppptr->timer++;
        sgVectorCopy(last_pos, pppptr->pos0);
        last_pos[0] += -40.0f;
        last_pos[0] += pppptr->timer / 2.0f;
        sfCharacterSetTrans(chara, last_pos);
        if (pppptr->timer == 80) obj->step++;
        break;
    case DOLL_STEP_HANG:
        if ((sgMathRandI() & 0xff) == 0) {
            switch (sgMathRandI() % 5) {
            case 0: PhenomAnimeSet(chara, PHENOM_FILE(46)); break;
            case 1: PhenomAnimeSet(chara, PHENOM_FILE(47)); break;
            case 2: PhenomAnimeSet(chara, PHENOM_FILE(48)); break;
            case 3: PhenomAnimeSet(chara, PHENOM_FILE(49)); break;
            case 4: PhenomAnimeSet(chara, PHENOM_FILE(50)); break;
            }
            obj->step++;
        }
        break;
    case DOLL_STEP_MOVE:
        anm = sfCharacterAnime(chara);
        f = sgAnimeCurrentFloatFrame(anm);
        if (f >= sgAnimeEndFrame(anm)) obj->step--;
        break;
    case DOLL_STEP_WAIT_TURN:
        pppptr->timer--;
        if (pppptr->timer < 0) obj->step++;
        break;
    case DOLL_STEP_GO_IN:
        sgVectorCopy(last_pos, pppptr->pos0);
        last_pos[0] += pppptr->timer / 2.0f;
        sfCharacterSetTrans(chara, last_pos);
        pppptr->timer--;
        if (pppptr->timer < -80) obj->step++;
        break;
    case DOLL_STEP_GONE:
        PDWptr->sptr[pppptr->n] = 0;
        GameObjDestruct(obj);
        return;
    }
    sgAnimeProcess(sfCharacterAnime(chara));
}

static void OrderDollDisappear(sfObj *obj, int time)
{
    PhenomObj *pppptr = (PhenomObj *)obj->work_pt0;
    pppptr->timer = time;
    obj->step = DOLL_STEP_WAIT_TURN;
}

// XBOX 0x00146be0 PC 0x005488a0
int PhenomCheckDollSub(void)
{
    if (sfObjSearchFunc(PhenomDollSub)) return 1;
    return 0;
}

// XBOX 0x00146c00 PC 0x005488c0
static void PhenomDollSetLight(void)
{
    sgVec4 v;

    sgLightConstruct(&doll_light);
    sgLightSetType(&doll_light, SG_LIGHT_POINT);
    sgLightSetPosition(&doll_light, lit_pos);
    sgLightSetFalloff(&doll_light, 86.0f, 172.0f);
    sgVectorNormalize(v, lit_dirction);
    sgLightSetDirection(&doll_light, v);
    sgLightSetColor(&doll_light, lit_color);
    doll_light_id = sfLightAdd(&doll_light);
}

static void PhenomDollRemoveLight(void)
{
    if (doll_light_id != SF_LIGHT_ID_NONE) {
        sfLightRemove(doll_light_id);
        doll_light_id = SF_LIGHT_ID_NONE;
    }
}

// XBOX 0x00146c80 PC 0x00548950
static void PhenomDollMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int i;
    int j;
    int ins;
    PhenomObj *pppptr;
    PhenomObj *ssptr;
    sfObj *optr;
    float y;
    float z;
    float r;

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        PhenomCallLoopSound(ppptr, SE_DOLL, 0.0f);
        PhenomChangeLoopSound(ppptr);
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            doll_app_flag = 1;
            for (i = 0; i < 30; i++) ppptr->sptr[i] = 0;
            ppptr->pos0[1] += 70.0f;
            ppptr->pos0[2] += 50.0f;
            for (i = 0; i < DOLL_MAX; i++) {
                optr = sfObjAllocate();
                sfObjConstruct(optr, PhenomDollSub);
                pppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
                optr->work_pt0 = (sfWork *)pppptr;
                pppptr->n = i;
                ppptr->sptr[i] = optr;
                r = 10.0f;
                ins = 200;
                while (1) {                     /* looks for a free place in a circle that gets wider with every try */
                    y = sgMathRandFs() * r;
                    z = sgMathRandFs() * r;
                    if (y * y + z * z > r * r) continue;
                    for (j = 0; j < i; j++) {
                        ssptr = (PhenomObj *)ppptr->sptr[j]->work_pt0;
                        if (sgMathAbsF(ppptr->pos0[2] + z - ssptr->pos0[2]) > DOLL_DIST_Z
                            || sgMathAbsF(ppptr->pos0[1] + y - ssptr->pos0[1]) > DOLL_DIST_Y) continue;
                        break;
                    }
                    if (i == j) break;
                    if (r < 150.0f) r += 1.0f;
                    ins--;
                    if (ins == 0) goto full;
                }
                sgVectorCopy(pppptr->pos0, ppptr->pos0);
                pppptr->pos0[1] += y;
                pppptr->pos0[2] += z;
            }
        full:
            /* BUG (original): if 200 tries were not enough, this doll stays at (0, 0, 0), behind the corridor's wall where nobody sees it, and the
               rest are not made. Calculated: about one time in 65 */
            ppptr->pos0[1] -= 70.0f;
            ppptr->pos0[2] -= 50.0f;
            obj->step++;
            break;
        }
        sfLightRemove(doll_light_id);
        doll_light_id = SF_LIGHT_ID_NONE;
        PhenomDollSetLight();
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        PhenomStopLoopSound(ppptr);
        PhenomDollRemoveLight();
        if (doll_app_flag) {
            for (i = 0; i < 30; i++) {
                if (ppptr->sptr[i]) OrderDollDisappear(ppptr->sptr[i], (29 - i) * 10);
            }
            doll_app_flag = 0;
        }
        break;
    }
}

// XBOX 0x001471d0 PC 0x00548e90
void PhenomDollInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    doll_light_id = SF_LIGHT_ID_NONE;
    doll_app_flag = 0;
    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomDollMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    PDWptr = ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
