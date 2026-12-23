/* sh4/game/room/phenom_frige.c: the haunted refrigerator: a lump of flesh lies in it and writhes. As it gets weaker it shrinks and fades. */
#include "game_room.h"

// PC 0x00548f20
static void PhenomMeatMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    sfCharacter *chara = &ppptr->chara;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    int stat = pptr->stat;
    sgVec4 last_pos;
    sgAnime *anm;
    sgBone *ptr;
    sgVec4 sv;
    float scale;
    float f;
    int i;

    sgVectorCopy(last_pos, ppptr->pos0);
    anm = sfCharacterAnime(chara);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;                /* out of sight */
        break;
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case 0:
            if ((sgMathRandI() & 0xff) == 0) obj->step++;
            break;
        case 1:
            switch (sgMathRandI() % 2) {
            case 0: PhenomAnimeSet(chara, PHENOM_FILE(44)); break;
            case 1:
                PhenomAnimeSet(chara, PHENOM_FILE(45));
                PhenomCallNormalSound(0xc6df, ppptr->pos0);
                break;
            }
            obj->step++;
            break;
        case 2:
            f = sgAnimeCurrentFloatFrame(anm);
            if (f >= sgAnimeEndFrame(anm)) {
                PhenomAnimeSet(chara, PHENOM_FILE(43));
                obj->step = 0;
            }
            break;
        }
        scale = 1.0f;
        if (level < 5000) scale = level / 5000.0f;
        sv[0] = sv[1] = sv[2] = scale;
        sv[3] = 0.0f;
        for (i = 0; i < 6; i++) {
            ptr = sfCharacterBone(chara, i);
            sgBoneSetLocalScale(ptr, sv);
        }
        if (level < 2000) {
            GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
            GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
            ppptr->alpha = level * 128 / 2000;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = 0;
        last_pos[1] += 10000.0f;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[2] -= 900.0f;
    sfCharacterSetTrans(chara, last_pos);
    sgAnimeProcess(sfCharacterAnime(chara));
}

/* the inside of the refrigerator */
// PC 0x00549150
static void PhenomFrigeMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    sfCharacter *chara = &ppptr->chara;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    int stat = pptr->stat;
    sgVec4 last_pos;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;
        break;
    case PHENOM_STAT_ON:
        if (level < 1000) {
            GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
            GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
            ppptr->alpha = level * 128 / 1000;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = 0;
        last_pos[1] += 10000.0f;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[2] -= 900.0f;
    sfCharacterSetTrans(chara, last_pos);
}

// PC 0x00549240
void PhenomFrigeInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomFrigeMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(23), PHENOM_FILE(5), ppptr->pos0);
    PhenomGTexSet(chara);
    GameObjEntryCharacter(optr, chara);

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomMeatMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(24), PHENOM_FILE(6), ppptr->pos0);
    PhenomGTexSet(chara);
    GameObjEntryCharacter(optr, chara);
    PhenomAnimeSet(chara, PHENOM_FILE(43));
}
