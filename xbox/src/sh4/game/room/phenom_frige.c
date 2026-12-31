/* sh4/game/room/phenom_frige.c: the haunted refrigerator: a lump of flesh lies in it and writhes. As it gets weaker it shrinks and fades. */
#include "game_room.h"
#include "sys_storage_files.h"

#define SE_MEAT                 0xc6df
#define MEAT_ANIME_USUAL        PHENOM_FILE(43)
/* the steps of PhenomMeatMain */
#define MEAT_STEP_USUAL         PHENOM_STEP_BEGIN /* the usual animation, until chance ends it */
#define MEAT_STEP_CHOOSE        1               /* one of two others */
#define MEAT_STEP_PLAY          2               /* until that ends */

// XBOX 0x00147250 PC 0x00548f20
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
        case MEAT_STEP_USUAL:
            if ((sgMathRandI() & 0xff) == 0) obj->step++;
            break;
        case MEAT_STEP_CHOOSE:
            switch (sgMathRandI() % 2) {
            case 0: PhenomAnimeSet(chara, PHENOM_FILE(44)); break;
            case 1:
                PhenomAnimeSet(chara, PHENOM_FILE(45));
                PhenomCallNormalSound(SE_MEAT, ppptr->pos0);
                break;
            }
            obj->step++;
            break;
        case MEAT_STEP_PLAY:
            f = sgAnimeCurrentFloatFrame(anm);
            if (f >= sgAnimeEndFrame(anm)) {
                PhenomAnimeSet(chara, MEAT_ANIME_USUAL);
                obj->step = MEAT_STEP_USUAL;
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
        obj->step = MEAT_STEP_USUAL;
        last_pos[1] += 10000.0f;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[2] -= 900.0f;
    sfCharacterSetTrans(chara, last_pos);
    sgAnimeProcess(sfCharacterAnime(chara));
}

/* the inside of the refrigerator */
// XBOX 0x00147460 PC 0x00549150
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
        obj->step = PHENOM_STEP_BEGIN;
        last_pos[1] += 10000.0f;
        break;
    }
    if (pptr->mdl_disp == 0) last_pos[2] -= 900.0f;
    sfCharacterSetTrans(chara, last_pos);
}

// XBOX 0x00147540 PC 0x00549240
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
    PhenomAnimeSet(chara, MEAT_ANIME_USUAL);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
