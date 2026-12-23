/* sh4/game/room/phenom_tv.c: the haunted television of the living room: a model with four animations that begin by chance. When it gets weak it
   flickers. */
#include "game_room.h"
#include "sys_sound.h"

// PC 0x0054a930
static void PhenomTvMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    int stat = pptr->stat;
    sfCharacter *chara = &ppptr->chara;
    sgVec4 last_pos;
    sgAnime *anm;
    float f;

    sgVectorCopy(last_pos, PhenomNullPos);
    anm = sfCharacterAnime(chara);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;                /* out of sight */
        break;
    case PHENOM_STAT_ON:
        PhenomCallLoopSound(ppptr, SE_TV, 0.0f);
        PhenomChangeLoopSound(ppptr);
        switch (obj->step) {
        case 0:
            if (sgAnimeCurrentFloatFrame(anm) >= sgAnimeEndFrame(anm)) PhenomAnimeSet(chara, PHENOM_FILE(38));
            if ((sgMathRandI() & 0xff) == 0) obj->step++;
            break;
        case 1:
            switch (sgMathRandI() % 4) {
            case 0: PhenomAnimeSet(chara, PHENOM_FILE(39)); break;
            case 1: PhenomAnimeSet(chara, PHENOM_FILE(40)); break;
            case 2: PhenomAnimeSet(chara, PHENOM_FILE(41)); break;
            case 3: PhenomAnimeSet(chara, PHENOM_FILE(42)); break;
            }
            obj->step++;
            break;
        case 2:
            f = sgAnimeCurrentFloatFrame(anm);
            if (f >= sgAnimeEndFrame(anm)) {
                PhenomAnimeSet(chara, PHENOM_FILE(38));
                obj->step = 0;
            }
            break;
        }
        if (level < 1000) {
            if (level <= sgMathRandI() % 1000) last_pos[1] += 10000.0f;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = 0;
        PhenomStopLoopSound(ppptr);
        last_pos[1] += 10000.0f;
        break;
    }
    sfCharacterSetTrans(chara, last_pos);
    sgAnimeProcess(sfCharacterAnime(chara));
}

// PC 0x0054ab90
void PhenomTvInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomTvMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(33), PHENOM_FILE(16), PhenomNullPos);
    GameObjEntryCharacter(optr, chara);
    PhenomAnimeSet(chara, PHENOM_FILE(38));
}
