/* sh4/game/room/phenom_clock.c: the haunted clock: its hands turn by themselves and its animation runs, the weaker the phenomenon the slower;
   at the end it stands still. Above half of the strength the hands jump about at random. */
#include "game_room.h"

/* where the clock is; kept from room to room and in the saved game */
static int clock_last_frame;                    /* of its animation */
static float clock_last_short;                  /* the hands' angles: hours */
static float clock_last_long;                   /* minutes */
static sgVec4 cloakc_first_short;               /* the hands as the model has them */
static sgVec4 cloakc_first_long;

// PC 0x00546ca0
void PhenomClockTimeWhenSave(PhenomClockSave *sc)
{
    sc->l_hand = clock_last_long;
    sc->s_hand = clock_last_short;
    sc->frame = clock_last_frame;
}

// PC 0x00546cc0
void PhenomClockTimeWhenLoad(PhenomClockSave *sc)
{
    clock_last_long = sc->l_hand;
    clock_last_short = sc->s_hand;
    clock_last_frame = sc->frame;
}

static void PhenomClockGetFirstHand(sfCharacter *chara)
{
    sgBone *bone;
    bone = sgAnimeBone(sfCharacterAnime(chara), 1);
    sgBoneGetLocalRot(bone, cloakc_first_long);
    bone = sgAnimeBone(sfCharacterAnime(chara), 2);
    sgBoneGetLocalRot(bone, cloakc_first_short);
}

/* turns a hand. n: 1 minutes, 2 hours */
// PC 0x00546ce0
static void PhenomClockHand(sfCharacter *chara, int n, float r)
{
    sgBone *bone;
    sgVec4 rot;
    sgVec4 rot1;

    bone = sgAnimeBone(sfCharacterAnime(chara), n);
    if (n == 1) sgQuatCopy(rot1, cloakc_first_long);
    else sgQuatCopy(rot1, cloakc_first_short);
    sgQuatFromAxisAngle(rot, sg_vector_unit_x, r);
    sgQuatMul(rot1, rot, rot1);
    sgBoneSetLocalRot(bone, rot1);
}

static void PhenomClockSpeed(sfCharacter *chara, float s)
{
    sgAnime *anm = sfCharacterAnime(chara);
    sgAnimeSetPlaySpeedRatio(anm, s);
}

// PC 0x00546d60
static void PhenomClockMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;
    sfCharacter *chara = &ppptr->chara;
    float speed;

    switch (pptr->stat) {
    case PHENOM_STAT_NONE:
        clock_last_frame = 0;
        clock_last_long = 0.0f;
        clock_last_short = 0.0f;
        PhenomClockSpeed(chara, 0.0f);
        PhenomClockHand(chara, 1, 0.0f);
        PhenomClockHand(chara, 2, 0.0f);
        break;
    case PHENOM_STAT_ON:
        PhenomCallLoopSound(ppptr, 0xcac5, 0.0f);
        PhenomChangeLoopSound(ppptr);
        speed = level / 1000.0f;
        if (level > 5000) {
            clock_last_long = sgMathRandFs() * 3.1415927f;
            clock_last_short = sgMathRandFs() * 3.1415927f;
        } else {
            clock_last_long = sgMathAngleRegulateF(clock_last_long - speed);
            clock_last_short = sgMathAngleRegulateF(clock_last_short - speed / 12.0f);
        }
        PhenomClockSpeed(chara, speed);
        PhenomClockHand(chara, 1, clock_last_long);
        PhenomClockHand(chara, 2, clock_last_short);
        break;
    case PHENOM_STAT_END:
        obj->step = 0;
        PhenomStopLoopSound(ppptr);
        sgAnimeSetCurrentFrame(sfCharacterAnime(chara), clock_last_frame);
        PhenomClockSpeed(chara, 0.0f);
        PhenomClockHand(chara, 1, clock_last_long);
        PhenomClockHand(chara, 2, clock_last_short);
        break;
    }
    sgAnimeProcess(sfCharacterAnime(chara));
    clock_last_frame = sgAnimeCurrentFrame(sfCharacterAnime(chara));
}

// PC 0x00546f30
void PhenomClockInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomClockMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    PhenomMdlTexSet(optr, chara, PHENOM_FILE(21), PHENOM_FILE(3), ppptr->pos0);
    GameObjEntryCharacter(optr, chara);
    PhenomGTexSet(chara);
    PhenomAnimeSet(chara, PHENOM_FILE(35));
    PhenomClockGetFirstHand(chara);
}
