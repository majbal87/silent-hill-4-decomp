/* sh4/game/room/phenom_shadow.c: the haunted bedroom: a person's shadow, and nobody there who throws it. The character's model is only a square of 10
   cm (file 3 of phe_rl02.bin); the person is in its shadow model, which moves with the animation. A light that is there only for shadows makes the
   shadow fall. */
// FLAGS /Z7
/* MATCH: built with debug information, which changes the beginning of PhenomShadowMain */
#include "game_room.h"
#include "sys_storage.h"

#define SE_SHADOW               0xcac4          /* sounds on and on while it is there */
#define SHADOW_ANIME_USUAL      PHENOM_FILE2(5)
/* the steps of PhenomShadowMain */
#define SHADOW_STEP_START       1
#define SHADOW_STEP_USUAL       2               /* its usual animation */
#define SHADOW_STEP_CHOOSE      3               /* one of two others */
#define SHADOW_STEP_OTHER       4               /* that one, once */

static sgVec4 lit_dirction = { 0.0f, 1.0f, 1.0f, 0.0f };        /* "dirction" is the developers' */
static sgVec4 lit_color = { 0.5f, 0.5f, 0.5f, 0.0f };
static sgVec4 lit_pos = { 430.0f, -100.0f, -400.0f, 0.0f };
static __declspec(align(16)) sgLight shadow_light;
static u32 shadow_light_id;

/* Sets the light, if it is not there. */
// PC 0x00549b70
static void PhenomShadowSetLight(void)
{
    sgVec4 v;

    if (shadow_light_id == SF_LIGHT_ID_NONE) {
        sgLightConstruct(&shadow_light);
        sgLightSetType(&shadow_light, SG_LIGHT_POINT);
        sgLightSetPosition(&shadow_light, lit_pos);
        sgLightSetFalloff(&shadow_light, 500.0f, 1000.0f);
        sgVectorNormalize(v, lit_dirction);
        sgLightSetDirection(&shadow_light, v);
        sgLightSetColor(&shadow_light, lit_color);
        shadow_light_id = sfLightAddForShadow(&shadow_light);
        if (shadow_light_id != SF_LIGHT_ID_NONE) sfLightSetShadowLength(shadow_light_id, 200.0f);
    }
}

// PC 0x00549c20
static void PhenomShadowRemoveLight(void)
{
    if (shadow_light_id != SF_LIGHT_ID_NONE) {
        sfLightRemove(shadow_light_id);
        shadow_light_id = SF_LIGHT_ID_NONE;
    }
}
#pragma optimize("", off)                       /* MATCH: this one function was built without optimization */

// PC 0x00549c40
static void PhenomShadowMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int level = pptr->level;                    /* never read */
    int stat = pptr->stat;
    sfCharacter *chara = &ppptr->chara;
    sgAnime *anm = sfCharacterAnime(chara);
    sgVec4 last_pos;

    sgVectorCopy(last_pos, ppptr->pos0);
    switch (stat) {
    case PHENOM_STAT_NONE:
        last_pos[1] += 10000.0f;                /* out of sight, 50 m below */
        break;
    case PHENOM_STAT_ON:
        PhenomCallLoopSound(ppptr, SE_SHADOW, 0.0f);
        PhenomChangeLoopSound(ppptr);
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            if (ppptr->timer++ >= 4) obj->step++;
            break;
        case SHADOW_STEP_START:
            obj->step++;
            break;
        case SHADOW_STEP_USUAL:                 /* at the beginning of it one frame in eight leads to another one */
            if (sgAnimeCurrentFloatFrame(anm) < 1.0f) {
                if ((sgMathRandI() & 7) == 0) {
                    obj->step++;
                    break;
                }
            }
            break;
        case SHADOW_STEP_CHOOSE:
            switch (sgMathRandI() & 1) {
            case 0: PhenomAnimeSet(chara, PHENOM_FILE2(6)); break;
            case 1: PhenomAnimeSet(chara, PHENOM_FILE2(7)); break;
            }
            obj->step++;
            break;
        case SHADOW_STEP_OTHER:                 /* when it begins again: back to the usual one */
            if (sgAnimeCurrentFloatFrame(anm) < 1.0f) {
                PhenomAnimeSet(chara, SHADOW_ANIME_USUAL);
                obj->step = SHADOW_STEP_USUAL;
            }
            break;
        }

        sfLightRemove(shadow_light_id);         /* the light is made again in every frame */
        shadow_light_id = SF_LIGHT_ID_NONE;
        PhenomShadowSetLight();
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        PhenomStopLoopSound(ppptr);
        PhenomShadowRemoveLight();
        last_pos[1] += 10000.0f;
        break;
    }
    sfCharacterSetTrans(chara, last_pos);
    sgAnimeProcess(sfCharacterAnime(chara));
}
#pragma optimize("", on)

// PC 0x00549f00
void PhenomShadowInit(int n)
{
    PhenomObj *ppptr;
    sfCharacter *chara;
    sfObj *optr;

    shadow_light_id = SF_LIGHT_ID_NONE;
    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomShadowMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    chara = &ppptr->chara;
    sfCharacterConstruct(chara, sfFileArcGetAddress(PHENOM_FILE2(3)), sfFileArcGetAddress(PHENOM_FILE2(1)));
    sfObjSetDestructor(optr, PhenomCommonDestruct);
    sfCharacterSetTrans(chara, ppptr->pos0);
    sfCharacterSetShadowModel(chara, sfFileArcGetAddress(PHENOM_FILE2(4)));
    GameObjEntryCharacter(optr, chara);
    PhenomAnimeSet(chara, SHADOW_ANIME_USUAL);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
