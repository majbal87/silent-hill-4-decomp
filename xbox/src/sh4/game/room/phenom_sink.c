/* sh4/game/room/phenom_sink.c: two haunted places of the living room: "Ent" and the sink. Each model has its place in itself, so all stand at the
   origin. They grow pale when the phenomenon gets weak.

   "Ent" is at the front door; phenom_data.c calls it "superintendent". Here it is a model that does not move; what it shows is not worked out. Who
   looks through the peephole meanwhile sees PEEPDOOR_HAUNTED (ev_3ldk0_peepdoor.c).

   The sink is "blood from the tap" in phenom_data.c: two moving models, one of them with a sound. It cannot come before Henry has washed the dirty
   coin there (PhenomUpdate), so it makes no difference that event 2212, the washing, asks whether the sink is haunted (ev_3ldk0_text.c). */
#include "game_room.h"
#include "sys_storage_files.h"

#define SE_SINK 0xcac3
/* PhenomObj.kind of the sink: which of its two models */
#define SINK_SILENT             0
#define SINK_SOUND              1               /* the one with the sound */

/* ---------------------------------------------------------------- the front door */

// XBOX 0x00148440 PC 0x0054a220
static void PhenomEntMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    int stat = pptr->stat;
    sfCharacter *chara = &ppptr->chara;
    sgVec4 last_pos;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;                /* out of sight, 50 m below */
        break;
    case PHENOM_STAT_ON:
        if (level < 2000) {
            GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
            GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
            ppptr->alpha = level * 128 / 2000;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        last_pos[1] += 10000.0f;
        break;
    }
    sfCharacterSetTrans(chara, last_pos);
}

// XBOX 0x00148500 PC 0x0054a2f0
void PhenomEntInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomEntMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(34), PHENOM_FILE(17), ppptr->pos0);
    GameObjEntryCharacter(optr, chara);
    PhenomGTexSet(chara);
}

/* ---------------------------------------------------------------- the sink. SINK_SOUND grows pale earlier than the other, but does not vanish before
   the end */

// XBOX 0x00148580 PC 0x0054a380
static void PhenomSinkMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    int stat = pptr->stat;
    sfCharacter *chara = &ppptr->chara;
    sgVec4 last_pos;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;
        break;
    case PHENOM_STAT_ON:
        if (ppptr->kind == SINK_SOUND) {
            PhenomCallLoopSound(ppptr, SE_SINK, 0.0f);
            PhenomChangeLoopSound(ppptr);
            if (level < 3000) {
                GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
                GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
                if (level < 1068) ppptr->alpha = 4;
                else ppptr->alpha = (level - 1000) * 128 / 2000;
            }
        } else {
            if (level < 2000) {
                GameObjSetPreRenderFunc(obj, PhenomSetAlpha);
                GameObjSetPostRenderFunc(obj, PhenomResetAlpha);
                ppptr->alpha = level * 128 / 2000;
            }
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        if (ppptr->kind == SINK_SOUND) PhenomStopLoopSound(ppptr);
        last_pos[1] += 10000.0f;
        break;
    }
    sfCharacterSetTrans(chara, last_pos);
    sgAnimeProcess(sfCharacterAnime(chara));
}

// XBOX 0x001486d0 PC 0x0054a4f0
void PhenomSinkInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomSinkMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    ppptr->kind = SINK_SILENT;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(31), PHENOM_FILE(13), ppptr->pos0);
    GameObjEntryCharacter(optr, chara);
    PhenomAnimeSet(chara, PHENOM_FILE(36));

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomSinkMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    ppptr->kind = SINK_SOUND;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(32), PHENOM_FILE(14), ppptr->pos0);
    GameObjEntryCharacter(optr, chara);
    PhenomAnimeSet(chara, PHENOM_FILE(37));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
