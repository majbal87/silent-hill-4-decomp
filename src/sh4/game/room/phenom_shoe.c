/* sh4/game/room/phenom_shoe.c: the haunted shoes: kind 1 is the shoes at the front door, as they are otherwise. While it lasts these are gone, and
   kind 0, a pair further into the room, is there instead. kind 2: four flat marks on the floor from the door to it (footprints, it seems), that
   fade when it gets weak. */
#include "game_room.h"

// PC 0x00549fe0
static void PhenomShoeMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    sfCharacter *chara = &ppptr->chara;
    sgVec4 last_pos;
    int level = pptr->level;
    int stat = pptr->stat;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_NONE:
        if (ppptr->kind != 1) last_pos[1] += 10000.0f;          /* out of sight */
        break;
    case PHENOM_STAT_ON:
        if (ppptr->kind == 1) last_pos[1] += 10000.0f;
        else if (ppptr->kind) {
            if (level < 2000) {
                GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
                GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
                ppptr->alpha = level * 128 / 2000 / 2;
            }
        }
        break;
    case PHENOM_STAT_END:
        obj->step = 0;
        if (ppptr->kind != 1) last_pos[1] += 10000.0f;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[2] -= 900.0f;
    sfCharacterSetTrans(chara, last_pos);
}

// PC 0x0054a0f0
static void PhenomSetOne(int n, int mdl, int tex, int fn)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomShoeMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    ppptr->kind = fn;
    if (fn == 1) GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, mdl, tex, ppptr->pos0);
    PhenomGTexSet(chara);
    GameObjEntryCharacter(optr, chara);
}

// PC 0x0054a190
void PhenomShoeInit(int n)
{
    PhenomSetOne(n, PHENOM_FILE(25), PHENOM_FILE(7), 1);
    PhenomSetOne(n, PHENOM_FILE(27), PHENOM_FILE(9), 2);
    PhenomSetOne(n, PHENOM_FILE(28), PHENOM_FILE(10), 2);
    PhenomSetOne(n, PHENOM_FILE(29), PHENOM_FILE(11), 2);
    PhenomSetOne(n, PHENOM_FILE(30), PHENOM_FILE(12), 2);
    PhenomSetOne(n, PHENOM_FILE(26), PHENOM_FILE(8), 0);
}
