/* sh4/game/room/phenom_window.c: the haunted windows of the living room: they jump up and fall shut, with a sound as each jump begins.
   PhenomWindowInit makes the objects of both; both go by the first's strength. power: how high; rot_y: how much it shakes; kind:
   WINDOW_JUMP_... */
#include "game_room.h"

#define SE_WINDOW               0xc6d9
/* PhenomObj.kind */
#define WINDOW_JUMP_LONG        0
#define WINDOW_JUMP_SHORT       1
/* the steps of PhenomWindowMain */
#define WINDOW_STEP_REST        1
#define WINDOW_STEP_JUMP        2

static float data_00l[8] = { -8.0f, -10.0f, -7.0f, -1.0f, -2.0f, -5.0f, -1.0f, 0.0f };          /* the height frame by frame; 0 ends it */
static float data_00s[6] = { -4.0f, -5.0f, -1.0f, -2.0f, -3.5f, 0.0f };

/* near to 1 more often than not */
// XBOX 0x00148d00 PC 0x0054ac30
static float random_near_1(void) { return 1.0f - sgMathRandF() * sgMathRandF(); }

// XBOX 0x00148d20 PC 0x0054ac50
static void PhenomWindowMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    sfCharacter *chara = &ppptr->chara;
    sgVec4 last_pos;
    sgVec4 q;
    int level = pptr->level;
    int stat = pptr->stat;
    float f;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:                 /* the stronger, the shorter it waits */
            ppptr->timer = (sgMathRandI() & 0x7f) + 0x40;
            if (level >= 2000) ppptr->timer /= 2;
            if (level >= 5000) ppptr->timer /= 2;
            if (level >= 8000) ppptr->timer /= 2;
            obj->step++;
            break;
        case WINDOW_STEP_REST:
            ppptr->timer--;
            if (ppptr->timer <= 0) {
                if (level >= 6000) {
                    ppptr->kind = WINDOW_JUMP_LONG;
                    ppptr->power = random_near_1() * (level / 10000.0f);
                } else {
                    ppptr->kind = WINDOW_JUMP_SHORT;
                    ppptr->power = (0.4f + level / 10000.0f) * random_near_1();
                }
                ppptr->timer = 0;
                PhenomCallNormalSound(SE_WINDOW, ppptr->pos0);
                obj->step++;
            }
            break;
        case WINDOW_STEP_JUMP:
            while (1) {
                if (ppptr->kind == WINDOW_JUMP_LONG) f = data_00l[ppptr->timer];
                else f = data_00s[ppptr->timer];
                if (f == 0.0f) {
                    if (level >= 6000) ppptr->kind = WINDOW_JUMP_LONG;
                    else ppptr->kind = WINDOW_JUMP_SHORT;
                    if (ppptr->kind == WINDOW_JUMP_LONG) {     /* once more? BUG (original): a division of whole numbers, always 0, so never */
                        if ((level - 2000) / 10000 > sgMathRandF()) {
                            ppptr->timer = 0;
                            ppptr->power *= random_near_1();
                            continue;
                        }
                    } else {                    /* the same mistake; the level is below 6000 here */
                        if ((level + 2000) / 10000 > sgMathRandF()) {
                            ppptr->timer = 0;
                            ppptr->power *= random_near_1();
                            continue;
                        }
                    }
                    ppptr->rot_y = 0.0f;
                    obj->step = PHENOM_STEP_BEGIN;
                    break;
                }
                last_pos[1] += f * ppptr->power;
                last_pos[0] += sgMathRandFs();
                last_pos[2] += sgMathRandFs();
                ppptr->rot_y = sgMathRandFs() * 0.0031415927f;
                ppptr->timer++;
                break;
            }
            break;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[1] += 10000.0f;
    sfCharacterSetTrans(chara, last_pos);
    sgQuatFromAxisAngle(q, sg_vector_unit_y, ppptr->rot_y);
    sfCharacterSetRot(chara, q);
}

// XBOX 0x00148ff0 PC 0x0054af40
void PhenomWindowInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomWindowMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    ppptr->timer = 0;
    ppptr->rot_y = 0.0f;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    if (phenom_data[n].para0) {
        chara = &ppptr->chara;
        PhenomMdlTexSet(optr, chara, phenom_data[n].para0, phenom_data[n].para1, ppptr->pos0);
        PhenomGTexSet(chara);
        GameObjEntryCharacter(optr, chara);

        optr = sfObjAllocate();
        sfObjConstruct(optr, PhenomWindowMain);
        ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
        optr->work_pt0 = (sfWork *)ppptr;
        sgVectorCopy(ppptr->pos0, phenom_data[n + 1].pos0);
        ppptr->n = n;
        ppptr->timer = 0;
        ppptr->rot_y = 0.0f;
        GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
        GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
        chara = &ppptr->chara;
        PhenomMdlTexSet(optr, chara, phenom_data[n + 1].para0, phenom_data[n + 1].para1, ppptr->pos0);
        PhenomGTexSet(chara);
        GameObjEntryCharacter(optr, chara);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
