/* sh4/game/enemy/effect/en_effect_afterimage.c: after-images of an enemy: one that stands still and fades, and one that follows him (see
   en_hit_effect.h). The second kind is an enemy object of its own; it keeps lists of what its original did and does it delay_time later */
#include "en_hit_effect.h"
#include "gamemain.h"
#include "player.h"

typedef struct {                                /* what EnemyEffectSetAfterimage hands to EnemyEffectAfterimageConstruct */
    sgVec4 pos;                                 /* 00 */
    sgVec4 rot;                                 /* 10 */
    void *model;                                /* 20 */
    void *texture;                              /* 24 */
    void *animework;                            /* 28 a sgAnime */
    float transparency;                         /* 2c */
    float speed;                                /* 30 */
} EnemyEffectAfterimageDataBuff;                /* 0x34 bytes */
typedef struct {
    float transparency;                         /* 0 */
    float speed;                                /* 4 how much more transparent it becomes in a second */
} EnemyEffectAfterimageData;

typedef struct {
    EnemySubObjWorkList pos_list;               /* 00 EnemyEffectAAiPosData */
    EnemySubObjWorkList anime_list;             /* 0c EnemyEffectAAiAnimeData */
    sfObj *original;                            /* 18 */
    float delay_time;                           /* 1c */
    float transparency_base;                    /* 20 */
    float transparency;                         /* 24 the original's */
} EnemyEffectActiveAfterimageWork;              /* 0x28 bytes */
typedef struct {
    float pos[3];                               /* 00 */
    float rot[4];                               /* 0c */
    float transparency;                         /* 1c */
    float time;                                 /* 20 seconds until it is to be done */
} EnemyEffectAAiPosData;                        /* 0x24 bytes */
typedef enum {
    EN_EAAI_AT_ANIME_SET, EN_EAAI_AT_ANIME_SET_FORCE, EN_EAAI_AT_ANIME_SET_INTER, EN_EAAI_AT_ANIME_SET_SPEED, EN_EAAI_AT_ANIME_SET_FRAME,
    EN_EAAI_AT_ANIME_SKIP, EN_EAAI_AT_ANIME_STOP, EN_EAAI_AT_ANIME_RESTART, EN_EAAI_AT_ANIME_VOID
} EnemyEffectAAiAnimeType;
typedef struct {
    EnemyEffectAAiAnimeType type;               /* 0 */
    int param_i;                                /* 4 */
    float param_f;                              /* 8 */
    float time;                                 /* c */
} EnemyEffectAAiAnimeData;                      /* 0x10 bytes */

static EnemyEffectAfterimageDataBuff *tmp_buff; /* 0xbe7820 */

// XBOX 0x00079f10 PC 0x00476710
sfObj *EnemyEffectSetAfterimage(sfObj *obj, float *pos, float *rot, float transparency, float disappearance_time)
{
    sfObj *obj2;
    EnemyEffectAfterimageDataBuff *pdb;
    sgTEModel *pmodelwork;

    pdb = (EnemyEffectAfterimageDataBuff *)sfMemorySmallAlloc(sizeof(EnemyEffectAfterimageDataBuff));
    tmp_buff = pdb;
    if (pdb && !(transparency >= 1.0f)) {
        sgVectorCopy(pdb->pos, pos);
        sgQuatCopy(pdb->rot, rot);
        pmodelwork = (sgTEModel *)EnemyObjCharaModel(obj);
        pdb->model = pmodelwork->model;
        pdb->texture = pmodelwork->texture;
        pdb->animework = EnemyObjCharaAnime(obj);
        pdb->transparency = transparency;
        pdb->speed = (1.0f - transparency) / disappearance_time;
        obj2 = EnemyEffectObjSet(ENEMY_EFFECT_AFTERIMAGE, pos, EnemyQuatToAngle(rot), 0);
        return obj2;
    }
    return 0;
}

// XBOX 0x00079fc0 PC 0x004767c0
void EnemyEffectAfterimageConstruct(sfObj *obj)
{
    EnemyEffectAfterimageDataBuff *pdb = tmp_buff;
    sfCharacter *chara;
    EnemyEffectAfterimageData *ped;
    sgAnime *panime;

    if (!pdb) {
        EnemyEffectObjSuicide(obj);
        return;
    }
    chara = EnemySubObjCharacterAllocate(obj);
    ped = (EnemyEffectAfterimageData *)EnemySubObjWorkAllocate(obj, sizeof(EnemyEffectAfterimageData));
    sfCharacterConstruct(chara, pdb->model, pdb->texture);
    ped->transparency = pdb->transparency;
    ped->speed = pdb->speed;
    sfCharacterSetTrans(chara, pdb->pos);
    sfCharacterSetRot(chara, pdb->rot);
    panime = sfCharacterAnime(chara);
    sgAnimeCopyAll(panime, (sgAnime *)pdb->animework);
    sgAnimeUpdateAnimation(panime);
    sfMemorySmallFree(tmp_buff);
    tmp_buff = 0;
    EnemyEffectObjSetEffectType(obj);
    sfCharacterSetLightingOff(EnemyObjChara(obj), 1);
    sfCharacterSetLightingAllOff(EnemyObjChara(obj), 1);
}

// XBOX 0x0007a080 PC 0x00476890
void EnemyEffectAfterimageDestruct(sfObj *obj)
{
    sfCharacterDestruct(EnemySubObjCharacter(obj));
}

// XBOX 0x0007a0a0 PC 0x004768b0
void EnemyEffectAfterimageHandle(sfObj *obj)
{
    EnemyEffectAfterimageData *ped = (EnemyEffectAfterimageData *)obj->work_pt0;
    float dt = EnemySecondPerFrame();

    ped->transparency += ped->speed * dt;
    if (ped->transparency >= 1.0f) EnemyEffectObjSuicide(obj);
}

// XBOX 0x0007a0e0 PC 0x004768f0
void EnemyEffectAfterimageDraw(sfObj *obj)
{
    EnemyEffectAfterimageData *ped = (EnemyEffectAfterimageData *)obj->work_pt0;

    EnemyCharaDrawDirectTransparencyWZ(EnemySubObjCharacter(obj), ped->transparency);
}

// XBOX 0x0007a100 PC 0x00476910
static void EnemyEffectActiveAfterimageHandle(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemySubObjWorkList *psl;
    EnemyEffectAAiPosData *ppd, *ppdn;
    EnemyEffectAAiAnimeData *pad, *padn;
    sgVec4 pos, rot;
    float dt;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    if (!ew) return;
    dt = EnemySecondPerFrame();

    for (ppd = (EnemyEffectAAiPosData *)EnemySubObjWorkListTop(&ew->pos_list); ppd; ppd = ppdn) {
        ppd->time -= dt;
        ppdn = (EnemyEffectAAiPosData *)EnemySubObjWorkListNext(&ew->pos_list, ppd);
        if (ppd->time <= 0.0f) {
            sgVectorClear(pos);
            pos[0] = ppd->pos[0]; pos[1] = ppd->pos[1]; pos[2] = ppd->pos[2]; pos[3] = 0.0f;
            rot[0] = ppd->rot[0]; rot[1] = ppd->rot[1]; rot[2] = ppd->rot[2]; rot[3] = ppd->rot[3];
            EnemyObjSetCharaPos(obj, pos);
            EnemyObjSetCharaRot(obj, rot);
            ew->transparency = ppd->transparency;
            EnemySubObjWorkListFree(&ew->pos_list, ppd);
        }
    }

    psl = &ew->anime_list;
    for (pad = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListTop(psl); pad; pad = padn) {
        pad->time -= dt;
        padn = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListNext(psl, pad);
        if (pad->time <= 0.0f) {
            switch (pad->type) {
            case EN_EAAI_AT_ANIME_SET: EnemyAnimeSet(obj, pad->param_i); break;
            case EN_EAAI_AT_ANIME_SET_FORCE: EnemyAnimeSetForce(obj, pad->param_i); break;
            case EN_EAAI_AT_ANIME_SET_INTER: EnemyAnimeSetInterWithTime(obj, pad->param_i, pad->param_f); break;
            case EN_EAAI_AT_ANIME_SET_SPEED: EnemyAnimeSetSpeed(obj, pad->param_f); break;
            case EN_EAAI_AT_ANIME_SET_FRAME: EnemyAnimeSetFrame(obj, pad->param_i); break;
            case EN_EAAI_AT_ANIME_SKIP: EnemyAnimeSkip(obj, pad->param_f); break;
            case EN_EAAI_AT_ANIME_STOP: EnemyAnimeStop(obj); break;
            case EN_EAAI_AT_ANIME_RESTART: EnemyAnimeStart(obj); break;
            case EN_EAAI_AT_ANIME_VOID: EnemyObjSetAnimeNum(obj, ANIME_RESTART); break;
            }
            EnemySubObjWorkListFree(psl, pad);
        }
    }
    EnemyAnimeProcess(obj);
}

// XBOX 0x0007a310 PC 0x00476b30
static void EnemyEffectActiveAfterimageDrawHandle(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;
    float d;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    d = 1.0f - (1.0f - ew->transparency) * (1.0f - ew->transparency_base);
    if (d < 1.0f) EnemyCharaDrawDirectTransparency(EnemyObjChara(obj), d);
}

// XBOX 0x0007a370 PC 0x00476b90
static void EnemyEffectActiveAfterimageDestruct(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    EnemySubObjWorkListAllDestruct(&ew->pos_list);
    EnemySubObjWorkListAllDestruct(&ew->anime_list);
    EnemyObjDestruct(obj);
}

// XBOX 0x0007a3a0 PC 0x00476bc0
sfObj *EnemyEffectSetActiveAfterimage(sfObj *o_obj, float delay_time, float transparency)
{
    sfObj *obj;
    EnemyEffectActiveAfterimageWork *ew;
    int anime;

    obj = EnemyMakeNewObj(0, 0, EnemyObjCharaPos(o_obj), 0.0f, 0, EnemyEffectActiveAfterimageHandle, 0, EnemyEffectActiveAfterimageDestruct,
                          EnemyEffectActiveAfterimageDrawHandle);
    if (!obj) return 0;
    EnemyObjConstruct(obj, EnemyObjKind(o_obj));
    EnemyObjCharaConstructDirect(obj, EnemyObjModelData(o_obj), EnemyObjTexData(o_obj), 0);
    EnemyObjSetParameterType(obj, EnemyObjParameterType(o_obj));
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyEffectActiveAfterimageWork));
    anime = EnemyObjAnimeNum(o_obj);
    if (anime < 0) anime = 0;
    if (!EnemyAnimeConstruct(obj, anime)) {
        EnemyEffectObjSuicide(obj);
        return 0;
    }
    EnemyObjSetAnimeNum(obj, ANIME_NONE);
    ew->original = o_obj;
    ew->delay_time = delay_time;
    ew->transparency_base = transparency;
    ew->transparency = 1.0f;
    EnemySubObjWorkListConstruct(&ew->pos_list, sizeof(EnemyEffectAAiPosData));
    EnemySubObjWorkListConstruct(&ew->anime_list, sizeof(EnemyEffectAAiAnimeData));
    EnemyObjSetCharaPos(obj, EnemyObjCharaPos(o_obj));
    EnemyObjSetCharaRot(obj, EnemyObjCharaRot(o_obj));
    return obj;
}

// XBOX 0x0007a4b0 PC 0x00476cc0
void EnemyEffectActiveAfterimageUpdate(sfObj *obj, float transparency)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiPosData *pd;
    sgVec4 pos, rot;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiPosData *)EnemySubObjWorkListAllocate(&ew->pos_list);
    if (!pd) return;
    EnemyObjGetCharaPos(ew->original, pos);
    EnemyObjGetCharaRot(ew->original, rot);
    pd->pos[0] = pos[0]; pd->pos[1] = pos[1]; pd->pos[2] = pos[2];
    pd->rot[0] = rot[0]; pd->rot[1] = rot[1]; pd->rot[2] = rot[2]; pd->rot[3] = rot[3];
    pd->time = ew->delay_time;
    pd->transparency = transparency;
}

/* ---------------------------------------------------------------- what the original does with its animation */

// XBOX 0x0007a560 PC 0x00476d50
void EnemyEffectActiveAfterimageAnimeSet(sfObj *obj, int anime)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SET;
    pd->time = ew->delay_time;
    pd->param_i = anime;
}

// XBOX 0x0007a5a0 PC 0x00476d90
void EnemyEffectActiveAfterimageAnimeSetForce(sfObj *obj, int anime)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SET_FORCE;
    pd->time = ew->delay_time;
    pd->param_i = anime;
}

// XBOX 0x0007a5e0 PC 0x00476dd0
void EnemyEffectActiveAfterimageAnimeSetInter(sfObj *obj, int anime, float time)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SET_INTER;
    pd->time = ew->delay_time;
    pd->param_i = anime;
    pd->param_f = time;
}

// XBOX 0x0007a630 PC 0x00476e10
void EnemyEffectActiveAfterimageAnimeSetSpeed(sfObj *obj, float speed)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SET_SPEED;
    pd->time = ew->delay_time;
    pd->param_f = speed;
}

// XBOX 0x0007a670 PC 0x00476e50
void EnemyEffectActiveAfterimageAnimeSetFrame(sfObj *obj, int frame)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SET_FRAME;
    pd->time = ew->delay_time;
    pd->param_i = frame;
}

// XBOX 0x0007a6b0 PC 0x00476e90
void EnemyEffectActiveAfterimageAnimeSkip(sfObj *obj, float time)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_SKIP;
    pd->time = ew->delay_time;
    pd->param_f = time;
}

// XBOX 0x0007a6f0 PC 0x00476ed0
void EnemyEffectActiveAfterimageAnimeStop(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_STOP;
    pd->time = ew->delay_time;
}

// XBOX 0x0007a720 PC 0x00476f00
void EnemyEffectActiveAfterimageAnimeRestart(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_RESTART;
    pd->time = ew->delay_time;
}

// XBOX 0x0007a750 PC 0x00476f30
void EnemyEffectActiveAfterimageAnimeVoid(sfObj *obj)
{
    EnemyEffectActiveAfterimageWork *ew;
    EnemyEffectAAiAnimeData *pd;

    if (!obj) return;
    ew = (EnemyEffectActiveAfterimageWork *)EnemyObjWork(obj);
    pd = (EnemyEffectAAiAnimeData *)EnemySubObjWorkListAllocate(&ew->anime_list);
    if (!pd) return;
    pd->type = EN_EAAI_AT_ANIME_VOID;
    pd->time = ew->delay_time;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
