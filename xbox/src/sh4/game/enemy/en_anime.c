/* sh4/game/enemy/en_anime.c: the animations of the enemies: starts one, blends from the old one into the new one, plays the sounds of steps.

   An enemy has the skeleton inside its character (sfCharacter.anime_work) and, for blending, others from the pool below. A new animation gets a
   skeleton of its own, and a mixer puts the pose between the old and the new one into the skeleton that counts (sfCharacterAnime), until the blending
   is over and the new skeleton counts itself. So from one blending to the next the character's own skeleton and one from the pool take turns:
     EnemyAnimeWork.mixer        the newest mixer; its `next` are older ones that are not through yet (from their result the newer one starts)
     EnemyAnimeMixer.target      the skeleton it blends into; 0: the character's own
     EnemyAnimeWork.base         the skeleton from the pool that counts now; 0: the character's own does
     EnemyAnimeWork.use_default  1: the character's own is in use, so the next animation needs one from the pool
   EnemyAnimeWork.over_write was to be a second animation on top of the first; nothing sets it.
   Because bones change with the skeleton, whoever keeps a pointer to one needs an anime change hook (en_common.c). */
#include "enemy.h"
#include "sg_animedata.h"
#include "sg_utility.h"

#define ANIME_FPS 30.0f                     /* frames per second of the recorded animations */

typedef struct {
    sfAllocateList2 work;                   /* 00 EnemyAnimeWork */
    sfAllocateList2 mixer;                  /* 10 EnemyAnimeMixer */
    sfAllocateList2 anime;                  /* 20 sgAnime */
    sgAnimeMixer *last_mixer;               /* 30 the one EnemyAnimeSet started last; 0: it started without blending, or not at all */
    sgBone **tmp_bone_table;                /* 34 the bones of the old skeleton, then those of the new one */
    int tmp_bone_max;                       /* 38 */
} EnemyAnimeLocalWork;

static EnemyAnimeLocalWork en_anime_work;   /* 0xbe51a4 */

/* XBOX: the PC program has real copies of sgMathMaxF and sgMathEqualF (sg_math.h) with this file's functions (PC 0x44dbb0, 0x44dbd0). The Xbox
   program has neither. How that is known: none of its 161 maxss instructions stands in a small function of its own, and no function of the
   game's code begins with the instructions of sgMathEqualF (searched by bytes). */

// XBOX 0x00053a80 PC 0x0044dc00
void EnemyAnimeWorkInit(void)
{
    sfAllocateList2Construct(&en_anime_work.work, sizeof(EnemyAnimeWork));
    sfAllocateList2Construct(&en_anime_work.mixer, sizeof(EnemyAnimeMixer));
    sfAllocateList2Construct(&en_anime_work.anime, sizeof(sgAnime));
}

/* Ends the blending of pam, whether it is through or not: its target becomes the skeleton that counts, and pam and all older mixers go. Newer ones
   stay and start from that skeleton. */
// XBOX 0x00053ab0 PC 0x0044dc30
static void animemixer_destruct(sfObj *obj, EnemyAnimeMixer *pam)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    EnemyAnimeMixer *pnext;
    sfCharacter *chara;
    sgAnime *panime;

    if (!paw || !pam) return;

    chara = EnemyObjChara(obj);
    panime = pam->target ? pam->target : &chara->anime_work;
    EnemyObjCallAnimeChangeHook2(obj, sfCharacterAnime(chara), panime);
    sfCharacterSetAnime(chara, panime);
    EnemyObjCallAnimeChangeHook(obj);

    /* the skeleton that counted until now is free */
    if (paw->base) {
        sgAnimeDestruct(paw->base);
        sfAllocateList2Free(&en_anime_work.anime, paw->base);
    } else {
        sgAnimeSetRoot(&chara->anime_work, 0);
        paw->use_default = 0;
    }

    /* the newer mixers */
    if (pam->prev) {
        EnemyAnimeMixer *tpam;

        pam->prev->next = 0;
        tpam = pam->prev;
        do {
            sgAnimeMixerSetBase(&tpam->mixer, panime);
            sgAnimeMixerSetOutput(&tpam->mixer, panime);
            tpam = tpam->prev;
        } while (tpam);
    } else {
        paw->mixer = 0;
    }

    /* pam itself and the older ones, with the skeletons they were to blend into */
    paw->base = pam->target;
    pnext = pam->next;
    sfAllocateList2Free(&en_anime_work.mixer, pam);
    while ((pam = pnext)) {
        pnext = pnext->next;
        if (pam->target) {
            sgAnimeDestruct(pam->target);
            sfAllocateList2Free(&en_anime_work.anime, pam->target);
        } else {
            sgAnimeSetRoot(&chara->anime_work, 0);
            paw->use_default = 0;
        }
        sfAllocateList2Free(&en_anime_work.mixer, pam);
    }
}

/* Gives the enemy its skeleton, connected as the animation base_anime says, and starts that one. Also for a second time, after another model has been
   given to it (EnemyObjCharaChange). Returns 0 if that fails. */
// XBOX 0x00054900 PC 0x0044ea90
int EnemyAnimeConstruct(sfObj *obj, int base_anime)
{
    EnemyAnimeWork *paw;
    sgAnime *panime;
    sfCharacter *chara;
    void *animedata;

    animedata = EnemyModelAnimeDataAddress(EnemyObjKind(obj), EnemyObjParameterType(obj), base_anime);
    chara = EnemyObjChara(obj);
    if (!animedata || !chara) return 0;

    panime = &chara->anime_work;
    EnemyObjCallAnimeChangeHook2(obj, sfCharacterAnime(chara), panime);
    paw = EnemyObjAnimeWork(obj);
    if (!paw) {
        paw = sfAllocateList2Allocate(&en_anime_work.work);
        if (!paw) return 0;
    } else {
        if (paw->mixer) animemixer_destruct(obj, paw->mixer);
        if (paw->base) {
            sgAnimeDestruct(paw->base);
            sfAllocateList2Free(&en_anime_work.anime, paw->base);
        }
    }

    paw->mixer = 0;
    paw->base = 0;
    paw->base_anime_data = animedata;
    paw->use_default = 1;
    paw->over_write = 0;
    paw->footsteps = 0;
    EnemyObjSetAnimeWork(obj, paw);
    EnemyObjFlagReset(obj, ENEMY_FLAG_ANIME_STOP);

    sgAnimeBuildBonesRelation(panime, animedata);
    sgAnimeSetPlayData(panime, animedata);
    sgAnimeSetPlaySpeedRatio(panime, 1.0f);
    sfCharacterSetAnime(chara, panime);
    EnemyObjSetAnimeNum(obj, base_anime);
    if (!sgAnimeNBones(panime)) return 0;
    EnemyObjCallAnimeChangeHook(obj);
    EnemyAnimeUpdate(obj);
    return 1;
}

/* The character's own skeleton gets the pose and stays with the character. */
// XBOX 0x00053bf0 PC 0x0044dd70
void EnemyAnimeDestruct(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    sgAnime *panime;
    sfCharacter *chara;

    if (!paw) return;
    chara = EnemyObjChara(obj);
    if (!chara) return;

    EnemyObjCallAnimeChangeHook2(obj, sfCharacterAnime(chara), &chara->anime_work);
    if (paw->mixer) animemixer_destruct(obj, paw->mixer);
    panime = paw->base;
    if (panime) {
        sgAnimeCopyAll(&chara->anime_work, panime);
        sgAnimeDestruct(panime);
        sfAllocateList2Free(&en_anime_work.anime, panime);
        paw->base = 0;
        paw->use_default = 1;
    }
    if (paw->over_write) {
        sgAnimeDestruct(paw->over_write);
        sfAllocateList2Free(&en_anime_work.anime, paw->over_write);
        paw->over_write = 0;
    }
    sfCharacterSetAnime(chara, &chara->anime_work);
    EnemyObjCallAnimeChangeHook(obj);
    sfAllocateList2Free(&en_anime_work.work, paw);
    EnemyObjSetAnimeWork(obj, 0);
}

// XBOX 0x00053cd0 PC 0x0044de50
void EnemyAnimeWorkAllDestruct(void)
{
    sgAnime *panime;
    sgAnime *pnext;

    sfAllocateList2AllDestruct(&en_anime_work.work);
    sfAllocateList2AllDestruct(&en_anime_work.mixer);
    for (panime = sfAllocateList2Top(&en_anime_work.anime); panime; panime = pnext) {
        pnext = sfAllocateList2Next(&en_anime_work.anime, panime);
        sgAnimeDestruct(panime);
    }
    sfAllocateList2AllDestruct(&en_anime_work.anime);
}

/* the skeleton (an sgAnime) of the animation that was started last */
// XBOX 0x00053d30 PC 0x0044deb0
void *EnemyAnimeTarget(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    EnemyAnimeMixer *pam;

    if (paw) {
        pam = paw->mixer;
        if (pam) return pam->target ? pam->target : &EnemyObjChara(obj)->anime_work;
    }
    return EnemyObjCharaAnime(obj);
}

static int check_use_scale(sgBone *bone)
{
    return (bone->flag & SG_BONE_USE_SCALE) != 0;
}

/* makes all bones scale times as big; scale 1: takes their scales away */
// XBOX 0x00053d70 PC 0x0044def0
static void set_all_scale(sgAnime *anime, float scale)
{
    int i;
    int m;
    int f;
    sgVec4 sv;
    sgVec4 sv2;
    sgBone *bone;

    m = sgAnimeNBones(anime);
    sv[0] = sv[1] = sv[2] = scale;
    sv[3] = 0.0f;
    f = sgMathEqualF(scale, 1.0f);
    for (i = 0; i < m; i++) {
        bone = sgAnimeBone(anime, i);
        if (f) {
            sgBoneClearLocalScale(bone);
        } else if (check_use_scale(bone)) {
            sgVectorMul(sv2, sv, sgBoneLocalScale(bone));
            sgBoneSetLocalScale(bone, sv2);
        } else {
            sgBoneSetLocalScale(bone, sv);
        }
    }
    bone = sgAnimeRoot(anime);
    if (bone) {
        if (f) {
            sgBoneClearLocalScale(bone);
        } else if (check_use_scale(bone)) {
            sgVectorMul(sv2, sv, sgBoneLocalScale(bone));
            sgBoneSetLocalScale(bone, sv2);
        } else {
            sgBoneSetLocalScale(bone, sv);
        }
    }
}

/* seconds until it is at its end (played backwards: at its beginning); 0 if it stands still */
// XBOX 0x00053ea0 PC 0x0044e070
static float anime_last_time(sgAnime *panime)
{
    float speed = sgAnimePlaySpeedRatio(panime) * ANIME_FPS;
    float frame = sgAnimeCurrentFloatFrame(panime);

    if (speed < 0.0f) {
        speed = -speed;
        return frame / speed;
    }
    if (speed > 0.0f) return (itof(sgAnimeEndFrame(panime)) - frame) / speed;
    return 0.0f;
}

/* Starts an animation, unless it is the one that plays; ANIME_RESTART, set before the call, makes it start even then. Blends into it for as long as
   the shorter of the two still has to go: not at all, or for one frame, if the old one is at its end. EnemyAnimeSetInterWithTime sets the time. */
// XBOX 0x00054e00 PC 0x0044efc0
void EnemyAnimeSet(sfObj *obj, int anime)
{
    sgAnime *panime;
    sgAnime *tanime;
    EnemyAnimeWork *paw;
    EnemyAnimeMixer *pam;
    sgAnimeMixer *pmixer;
    sfCharacter *chara;
    void *animedata;
    float last_time;

    paw = EnemyObjAnimeWork(obj);
    if (!paw) return;

    EnemyObjFlagReset(obj, ENEMY_FLAG_ANIME_STOP);
    paw->prev_frame = 0;
    if (EnemyObjAnimeNum(obj) == anime) return;
    if (EnemyAnimeIsEnd(obj) && EnemyObjAnimeNum(obj) != ANIME_RESTART) {
        if (!paw->mixer || sgAnimeMixerIsOver(&paw->mixer->mixer)) {
            EnemyAnimeSetForce(obj, anime);
            return;
        }
    }
    animedata = EnemyModelAnimeDataAddress(EnemyObjKind(obj), EnemyObjParameterType(obj), anime);
    chara = EnemyObjChara(obj);
    if (!animedata || !chara) return;

    panime = sfCharacterAnime(chara);
    if (EnemyObjFlagCheck(obj, ENEMY_FLAG_SCALE_ENABLE)) set_all_scale(panime, 1.0f);

    /* a mixer and a skeleton: the character's own if it is free, else one from the pool */
    pam = sfAllocateList2Allocate(&en_anime_work.mixer);
    if (pam) {
        if (paw->use_default) {
            tanime = sfAllocateList2Allocate(&en_anime_work.anime);
            if (!tanime) {
                sfAllocateList2Free(&en_anime_work.mixer, pam);
                pam = 0;
            } else {
                pam->target = tanime;
            }
        } else {
            paw->use_default = 1;
            pam->target = 0;
            tanime = 0;
        }
    }
    if (!pam) {                             /* no room: the newest mixer gets a new target */
        pam = paw->mixer;
        if (!pam) {
            EnemyAnimeSetForce(obj, anime);
            return;
        }
        tanime = pam->target;
        if (tanime) sgAnimeDestruct(tanime);
    } else {
        pam->next = paw->mixer;
        if (paw->mixer) paw->mixer->prev = pam;
        paw->mixer = pam;
        pam->prev = 0;
    }

    /* how long the last animation still has to go */
    if (pam->next) {
        last_time = anime_last_time(pam->next->target ? pam->next->target : &chara->anime_work);
    } else {
        last_time = anime_last_time(panime);
    }

    /* the new animation, on its skeleton */
    if (tanime) {
        sfCharacterAnimeConstruct(chara, tanime);
        sgAnimeBuildBonesRelation(tanime, paw->base_anime_data);
    } else {
        tanime = &chara->anime_work;
        sgAnimeSetRoot(tanime, &chara->root);
    }
    sgAnimeSetPlayData(tanime, animedata);
    sgAnimeSetPlaySpeedRatio(tanime, 1.0f);
    sgAnimeSetSubPlayData(tanime, paw->over_write, 1);

    /* from the skeleton that counts into the new one; the result goes into the one that counts */
    if (anime_last_time(tanime) < last_time) last_time = anime_last_time(tanime);
    pmixer = &pam->mixer;
    sgAnimeMixerConstruct(pmixer);
    sgAnimeMixerSetBase(pmixer, panime);
    sgAnimeMixerSetTarget(pmixer, tanime);
    sgAnimeMixerSetOutput(pmixer, panime);
    sgAnimeMixerSetProcessTime(pmixer, sgMathMaxF(last_time, 1.0f / 65536.0f));
    en_anime_work.last_mixer = pmixer;

    EnemyObjSetAnimeNum(obj, anime);
    EnemyObjCallAnimeChangeHook(obj);
    EnemyAnimeUpdate(obj);
    if (!sgAnimeNBones(tanime)) EnemyAnimeSetForce(obj, anime);
}

/* Starts it without blending, also when it is the one that plays: from its beginning, on the character's own skeleton. */
// XBOX 0x00054a40 PC 0x0044ebc0
void EnemyAnimeSetForce(sfObj *obj, int anime)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    sgAnime *panime;
    sfCharacter *chara;
    void *animedata;

    if (!paw) return;
    EnemyObjFlagReset(obj, ENEMY_FLAG_ANIME_STOP);
    paw->prev_frame = 0;
    animedata = EnemyModelAnimeDataAddress(EnemyObjKind(obj), EnemyObjParameterType(obj), anime);
    if (!animedata) return;

    if (paw->mixer) animemixer_destruct(obj, paw->mixer);
    chara = EnemyObjChara(obj);
    panime = &chara->anime_work;
    sgAnimeSetRoot(panime, &chara->root);
    sgAnimeSetPlayData(panime, animedata);
    sgAnimeSetPlaySpeedRatio(panime, 1.0f);
    sgAnimeSetSubPlayData(panime, paw->over_write, 1);
    EnemyObjSetAnimeNum(obj, anime);
    sfCharacterSetAnime(chara, panime);
    EnemyObjCallAnimeChangeHook(obj);

    if (paw->base) {                        /* the one from the pool that counted until now */
        EnemyObjCallAnimeChangeHook2(obj, paw->base, panime);
        panime = paw->base;
        sgAnimeDestruct(panime);
        sfAllocateList2Free(&en_anime_work.anime, panime);
        paw->use_default = 1;
        paw->base = 0;
    }

    EnemyAnimeUpdate(obj);
    en_anime_work.last_mixer = 0;
}

/* As EnemyAnimeSet, but blends for `time` seconds, also out of an animation that is at its end; the same animation then begins
   again. */
// XBOX 0x000550b0 PC 0x0044f250
void EnemyAnimeSetInterWithTime(sfObj *obj, int anime, float time)
{
    en_anime_work.last_mixer = 0;
    if (EnemyAnimeIsEnd(obj)) EnemyObjSetAnimeNum(obj, ANIME_RESTART);
    EnemyAnimeSet(obj, anime);
    if (en_anime_work.last_mixer) sgAnimeMixerSetProcessTime(en_anime_work.last_mixer, time);
}

/* The steps whose sounds are to be heard, 0: none. They stay when another animation starts: the enemy's own code sets them with each one. */
// XBOX 0x00053f30 PC 0x0044e0f0
void EnemyAnimeSetFootStepsData(sfObj *obj, EnemyFootStepsData *footsteps)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    if (paw) paw->footsteps = footsteps;
}

// XBOX 0x00053f50 PC 0x0044e110
void EnemyAnimeStop(sfObj *obj) { EnemyObjFlagSet(obj, ENEMY_FLAG_ANIME_STOP); }
// XBOX 0x00053f60 PC 0x0044e120
void EnemyAnimeStart(sfObj *obj) { EnemyObjFlagReset(obj, ENEMY_FLAG_ANIME_STOP); }

/* one frame: moves the skeleton on and calls the sounds of the steps that were passed */
// XBOX 0x00054b40 PC 0x0044ecd0
void EnemyAnimeProcess(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    EnemyAnimeMixer *pam;
    EnemyAnimeMixer *pnext;
    sgAnime *panime;
    EnemyFootStepsData *pfsd;
    int old_frame;
    int new_frame;
    int f;
    float base_speed_bk;
    float target_speed_bk;

    if (!paw) return;

    /* the animation works on bones of normal size; they get chara_scale back below */
    panime = EnemyObjCharaAnime(obj);
    f = EnemyObjFlagCheck(obj, ENEMY_FLAG_SCALE_ENABLE);
    if (f) set_all_scale(panime, 1.0f);

    old_frame = EnemyAnimeNowFrame(obj);
    paw->prev_frame = old_frame;
    pam = paw->mixer;
    if (!pam) {
        if (!EnemyObjFlagCheck(obj, ENEMY_FLAG_ANIME_STOP)) sgAnimeProcess(panime);
        else sgAnimeUpdateAnimation(panime);
    } else {
        /* a stop holds only the newest animation */
        panime = pam->target ? pam->target : &EnemyObjChara(obj)->anime_work;
        target_speed_bk = sgAnimePlaySpeedRatio(panime);
        if (EnemyObjFlagCheck(obj, ENEMY_FLAG_ANIME_STOP)) sgAnimeSetPlaySpeedRatio(panime, 0.0f);

        while (pam->next) pam = pam->next;  /* the oldest first */
        pnext = pam->prev;
        sgAnimeMixerProcess(&pam->mixer);
        if (sgAnimeMixerIsOver(&pam->mixer)) animemixer_destruct(obj, pam);

        /* then the newer ones. Each would move the time of the skeleton that counts on once more, so that one stands still meanwhile */
        panime = EnemyObjCharaAnime(obj);
        base_speed_bk = sgAnimePlaySpeedRatio(panime);
        sgAnimeSetPlaySpeedRatio(panime, 0.0f);
        while ((pam = pnext)) {
            pnext = pnext->prev;
            sgAnimeUpdateAnimation(sgAnimeMixerTargetAnime(&pam->mixer));
            sgAnimeMixerMixerExecute(&pam->mixer);
            sgAnimeMixerProceedTime(&pam->mixer);
        }
        sgAnimeSetPlaySpeedRatio(panime, base_speed_bk);

        if (EnemyObjFlagCheck(obj, ENEMY_FLAG_ANIME_STOP)) {
            panime = EnemyAnimeTarget(obj);
            sgAnimeSetPlaySpeedRatio(panime, target_speed_bk);
        }
    }

    if (f) {
        panime = EnemyObjCharaAnime(obj);
        set_all_scale(panime, EnemyObjCharaScale(obj));
    }

    /* the sounds of the steps. dir says in which direction a step counts: 1 only forwards, -1 only backwards, 0 both */
    pfsd = paw->footsteps;
    if (pfsd) {
        new_frame = sgAnimeCurrentFrame(EnemyAnimeTarget(obj));
        if (new_frame != old_frame) {
            float s = sgAnimePlaySpeedRatio(EnemyAnimeTarget(obj));
            int i;
            int n = pfsd->data_number;

            for (i = 0; i < n; i++) {
                EnemyFootStepData *pfs = &pfsd->data[i];
                int frame = pfs->frame;
                /* passed forwards or backwards, also over the end of an animation that repeats */
                if ((s > 0.0f && pfs->dir >= 0
                     && ((new_frame > old_frame && old_frame < frame && new_frame >= frame)
                         || (new_frame < old_frame && (old_frame < frame || new_frame >= frame))))
                    || (s < 0.0f && pfs->dir <= 0
                        && ((new_frame < old_frame && old_frame > frame && new_frame <= frame)
                            || (new_frame > old_frame && (old_frame > frame || new_frame <= frame))))) {
                    sgVec4 pos;

                    sgBoneGetAbsTrans(EnemyObjGetTargetCharaBone(obj, pfs->bone_num), pos);
                    if (pfsd->sound) EnemySoundCall(pfsd->sound, 1.0f, pos);
                    else EnemySoundCallFootStep(pos, 1.0f);
                }
            }
        }
    }

    EnemyObjCallAnimeUpdateHook(obj);
}

/* works out the pose again; no time passes */
// XBOX 0x00053f70 PC 0x0044e130
void EnemyAnimeUpdate(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    EnemyAnimeMixer *pam;
    sgAnime *panime;
    int f;

    if (!paw) return;
    panime = EnemyObjCharaAnime(obj);
    f = EnemyObjFlagCheck(obj, ENEMY_FLAG_SCALE_ENABLE);
    if (f) set_all_scale(panime, 1.0f);
    pam = paw->mixer;
    if (!pam) {
        sgAnimeUpdateAnimation(panime);
    } else {
        while (pam->next) pam = pam->next;
        sgAnimeMixerUpdateMixer(&pam->mixer);
        for (pam = pam->prev; pam; pam = pam->prev) {
            sgAnimeUpdateAnimation(sgAnimeMixerTargetAnime(&pam->mixer));
            sgAnimeMixerMixerExecute(&pam->mixer);
        }
    }
    if (f) {
        panime = EnemyObjCharaAnime(obj);
        set_all_scale(panime, EnemyObjCharaScale(obj));
    }
    EnemyObjCallAnimeUpdateHook(obj);
}

void EnemyAnimeChangeAllScale(sfObj *obj, float scale) {}

/* 1: as recorded */
// XBOX 0x00054040 PC 0x0044e200
void EnemyAnimeSetSpeed(sfObj *obj, float speed) { sgAnimeSetPlaySpeedRatio(EnemyAnimeTarget(obj), speed); }
// XBOX 0x00054090 PC 0x0044e250
float EnemyAnimeNowSpeed(sfObj *obj) { return sgAnimePlaySpeedRatio(EnemyAnimeTarget(obj)); }

static int anime_is_loop(sgAnime *anime) { return sgAnmDataIsLoop(sgAnimePlayData(anime)); }

/* For an enemy without an animation (ANIME_NONE) IsEnd, IsOver, IsOverFrame and IsEndSoon say yes; its frames and EnemyAnimeFrameRatio are 0. */
// XBOX 0x000540e0 PC 0x0044e2a0
int EnemyAnimeIsEnd(sfObj *obj)
{
    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 1;
    return sgAnimeIsPlayEnd(EnemyAnimeTarget(obj));
}

/* 1: in this frame it started again from the beginning (or, backwards, from the end): it has jumped by more than half its length */
// XBOX 0x00054140 PC 0x0044e300
int EnemyAnimeIsOver(sfObj *obj)
{
    EnemyAnimeWork *paw;
    sgAnime *panime;
    int r;
    int f;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 1;
    paw = EnemyObjAnimeWork(obj);
    if (!paw) return 0;
    panime = EnemyAnimeTarget(obj);
    f = sgAnimeCurrentFrame(panime) - paw->prev_frame;
    r = 0;
    if ((f >= 0 ? f : -f) > sgAnimeEndFrame(panime) / 2) r = 1;
    return r;
}

/* 1: in this frame it passed that frame of the animation. Only forwards, and not if it started again in the same moment */
// XBOX 0x000541b0 PC 0x0044e370
int EnemyAnimeIsOverFrame(sfObj *obj, int frame)
{
    EnemyAnimeWork *paw;
    sgAnime *panime;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 1;
    paw = EnemyObjAnimeWork(obj);
    if (!paw) return 0;
    panime = EnemyAnimeTarget(obj);
    if (sgAnimeCurrentFrame(panime) >= frame && paw->prev_frame < frame) return 1;
    return 0;
}

/* 1: it ends in so many seconds at most; never for one that repeats */
// XBOX 0x00054210 PC 0x0044e3d0
int EnemyAnimeIsEndSoon(sfObj *obj, float second)
{
    sgAnime *panime;
    int r;
    int s;
    float as;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 1;
    panime = EnemyAnimeTarget(obj);
    if (anime_is_loop(panime)) return 0;
    as = sgAnimePlaySpeedRatio(panime);
    s = ftoi(sgMathAbsF(as) * second * ANIME_FPS);
    r = 0;
    if (as < 0.0f) {
        if (sgAnimeCurrentFrame(panime) <= s) r = 1;
    } else {
        if (sgAnimeCurrentFrame(panime) >= sgAnimeEndFrame(panime) - s) r = 1;
    }
    return r;
}

// XBOX 0x00054330 PC 0x0044e4e0
int EnemyAnimeIsLoop(sfObj *obj) { return anime_is_loop(EnemyAnimeTarget(obj)); }
// XBOX 0x00054390 PC 0x0044e540
int EnemyAnimeIsStop(sfObj *obj) { return EnemyObjFlagCheck(obj, ENEMY_FLAG_ANIME_STOP); }

/* 1: it is still blending in from the last animation */
// XBOX 0x000543a0 PC 0x0044e550
int EnemyAnimeIsSynthesizing(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    if (paw && paw->mixer) return 1;
    return 0;
}

/* how far: 0 only the old one, 1 only the new one, or no blending */
// XBOX 0x000543c0 PC 0x0044e570
float EnemyAnimeMixerRatio(sfObj *obj)
{
    EnemyAnimeWork *paw = EnemyObjAnimeWork(obj);
    if (paw && paw->mixer) return sgAnimeMixerRatio(&paw->mixer->mixer);
    return 1.0f;
}

// XBOX 0x000543f0 PC 0x0044e5a0
int EnemyAnimeNowFrame(sfObj *obj)
{
    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 0;
    return sgAnimeCurrentFrame(EnemyAnimeTarget(obj));
}

// XBOX 0x00054450 PC 0x0044e600
float EnemyAnimeNowFrameF(sfObj *obj)
{
    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 0.0f;
    return sgAnimeCurrentFloatFrame(EnemyAnimeTarget(obj));
}

// XBOX 0x000544b0 PC 0x0044e660
int EnemyAnimeEndFrame(sfObj *obj)
{
    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 0;
    return sgAnimeEndFrame(EnemyAnimeTarget(obj));
}

/* how much of it has been played, 0 to 1; backwards too */
// XBOX 0x00054510 PC 0x0044e6c0
float EnemyAnimeFrameRatio(sfObj *obj)
{
    sgAnime *panime;
    float frame;
    float eframe;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return 0.0f;
    panime = EnemyAnimeTarget(obj);
    frame = sgAnimeCurrentFloatFrame(panime);
    eframe = itof(sgAnimeEndFrame(panime));
    frame = frame / eframe;
    if (sgAnimePlaySpeedRatio(panime) < 0.0f) return 1.0f - frame;
    return frame;
}

/* a frame below 0 counts from the end: -1 is the one before its end */
// XBOX 0x000545d0 PC 0x0044e770
void EnemyAnimeSetFrame(sfObj *obj, int frame)
{
    sgAnime *panime;
    int eframe;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return;
    panime = EnemyAnimeTarget(obj);
    eframe = sgAnimeEndFrame(panime);
    while (frame < 0) frame += eframe;
    while (frame >= eframe) frame -= eframe;
    sgAnimeSetCurrentFrame(panime, frame);
    sgAnimeUpdateAnimation(panime);
    EnemyObjCallAnimeUpdateHook(obj);
}

/* moves on by so many seconds at once, at the speed it plays with */
// XBOX 0x00054660 PC 0x0044e800
void EnemyAnimeSkip(sfObj *obj, float second)
{
    sgAnime *panime;
    float frame;
    float eframe;

    if (EnemyObjAnimeNum(obj) == ANIME_NONE) return;
    panime = EnemyAnimeTarget(obj);
    frame = sgAnimeCurrentFloatFrame(panime);
    eframe = itof(sgAnimeEndFrame(panime));
    frame += sgAnimePlaySpeedRatio(panime) * second * ANIME_FPS;
    if (anime_is_loop(panime)) {
        while (frame < 0.0f) frame += eframe;
        while (frame >= eframe) frame -= eframe;
    } else {
        frame = sgMathClampF(frame, 0.0f, eframe);
    }
    sgAnimeSetCurrentFrame(panime, frame);
    sgAnimeUpdateAnimation(panime);
    EnemyObjCallAnimeUpdateHook(obj);
}

/* tests for EnemyEventSet; they get the enemy */
// XBOX 0x000547a0 PC 0x0044e930
int EnemyEDAnimeIsEnd(void *obj) { return EnemyAnimeIsEnd(obj); }
// XBOX 0x000547b0 PC 0x0044e940
int EnemyEDAnimeIsOver(void *obj) { return EnemyAnimeIsOver(obj); }
// XBOX 0x000547c0 PC 0x0044e950
int EnemyEDAnimeIsEndSoon(void *obj) { return EnemyAnimeIsEndSoon(obj, 0.5f); }
// XBOX 0x000547e0 PC 0x0044e970
int EnemyEDAnimeIsEndSoon1(void *obj) { return EnemyAnimeIsEndSoon(obj, 1.0f); }

/* For things that hang on the bones of an enemy whose skeleton is being replaced: after Pre, CheckBones gives the bone of the new skeleton
   for a bone of the old one (any other bone is given back as it is), until Post. Pre gives the number of bones they share. */
// XBOX 0x00054800 PC 0x0044e990
int EnemyAnimeCheckBonesPre(void *old_anime, void *new_anime)
{
    sgAnime *po = old_anime;
    sgAnime *pn = new_anime;
    sgBone **bone_table;
    int m = sgAnimeNBones(po);
    int nm = sgAnimeNBones(pn);
    int i;

    if (nm < m) m = nm;
    if (!m) return 0;
    bone_table = sgMalloc(0, m * 2 * sizeof(sgBone *));
    en_anime_work.tmp_bone_table = bone_table;
    en_anime_work.tmp_bone_max = m;
    for (i = 0; i < m; i++) bone_table[i] = sgAnimeBone(po, i);
    for (i = 0; i < m; i++) bone_table[m + i] = sgAnimeBone(pn, i);
    return m;
}

// XBOX 0x00054890 PC 0x0044ea20
sgBone *EnemyAnimeCheckBones(sgBone *bone)
{
    int i;
    int m;
    sgBone **pbt;

    if (!bone) return bone;
    pbt = en_anime_work.tmp_bone_table;
    m = en_anime_work.tmp_bone_max;
    for (i = 0; i < m; i++, pbt++) {
        if (bone == *pbt) return pbt[m];
    }
    return bone;
}

// XBOX 0x000548d0 PC 0x0044ea60
void EnemyAnimeCheckBonesPost(void)
{
    if (en_anime_work.tmp_bone_table) {
        sgFree(0, en_anime_work.tmp_bone_table);
        en_anime_work.tmp_bone_table = 0;
    }
    en_anime_work.tmp_bone_max = 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
