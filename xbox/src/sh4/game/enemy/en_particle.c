/* sh4/game/enemy/en_particle.c: small fires on a bone: flames, the sparks that fly from them, and the flame of a torch ("toach").
   A list (EnemyParticleList) holds the fires of one bone. The burning ghost (flames/en_flames.c) has one for each place where it burns,
   Henry's torch (effect/en_effect_flame.c) has one; the free flame there is never made. The owner calls MoveAll and DrawAll in every frame.

   A flame is a strip through five points. It appears, stays, fades and begins again at the bone, without end; several of them on one bone, each at
   another point of that circle, look like one fire. */
#include "enemy.h"
#include "en_texture.h"
#include "sg_utility.h"

/* EnemyParticleFlame.fade_mode */
#define FLAME_NOT_BEGUN (-1)
#define FLAME_APPEARS   0
#define FLAME_STAYS     1
#define FLAME_FADES     2

/* EnemyParticleFlame.textype: which row of pictures it shows */
#define FLAME_TEX_1     0
#define FLAME_TEX_2     1
#define FLAME_TEX_TOACH 2

static EnemySubObjWorkList en_particle_work;    /* 0xbe7640; EnemyParticleLocalWork in the prototype */
static float flame_div_rate[4] = { 0.0f, 0.3f, 0.35f, 0.4f };      /* 0x2a6d28: how much each of a flame's four upper points stays behind */

// XBOX 0x0006d400 PC 0x00469190
void EnemyParticleInit(void) { EnemySubObjWorkListConstruct(&en_particle_work, sizeof(EnemyParticle)); }
// XBOX 0x0006d410 PC 0x004691a0
void EnemyParticleAllDestruct(void) { EnemySubObjWorkListAllDestruct(&en_particle_work); }

// XBOX 0x0006d420 PC 0x004691b0
void EnemyParticleListConstruct(EnemyParticleList *ppl, sgBone *parent)
{
    ppl->top = 0;
    ppl->parent = parent;
}

// XBOX 0x0006d440 PC 0x004691d0
EnemyParticle *EnemyParticleAllocate(EnemyParticleList *ppl)
{
    EnemyParticle *pp, **ppb;

    ppb = &ppl->top;
    while ((pp = *ppb) != 0) ppb = &pp->next;
    pp = EnemySubObjWorkListAllocateAlign16(&en_particle_work);
    if (!pp) return 0;
    *ppb = pp;
    sgQzero(pp, sizeof(EnemyParticle));
    pp->plist = ppl;
    return pp;
}

// XBOX 0x0006d490 PC 0x00469220
void EnemyParticleRemove(EnemyParticle *pp)
{
    EnemyParticle *tpp, **ppn;

    ppn = &pp->plist->top;
    tpp = *ppn;
    while (tpp != pp && tpp) {
        ppn = &tpp->next;
        tpp = *ppn;
    }
    if (tpp) {
        *ppn = pp->next;
        pp->type = EN_PARTICLE_TYPE_UNKNOWN;
        EnemySubObjWorkListFree(&en_particle_work, pp);
    }
}

void EnemyParticleListChangeParent(EnemyParticleList *ppl, sgBone *parent) { ppl->parent = parent; }

// XBOX 0x0006dc00 PC 0x004698b0
void EnemyParticleListDestruct(EnemyParticleList *ppl)
{
    EnemyParticle *pp, *ppn;

    pp = ppl->top;
    while (pp) {
        ppn = pp->next;
        switch (pp->type) {
        case EN_PARTICLE_TYPE_FLAME:
            EnemyParticleFlameDestruct(pp);
            break;
        case EN_PARTICLE_TYPE_SPARK:
            EnemyParticleSparkDestruct(pp);
            break;
        case EN_PARTICLE_TYPE_TOACH:
            EnemyParticleToachDestruct(pp);
            break;
        default:
            EnemyParticleRemove(pp);
            break;
        }
        pp = ppn;
    }
    ppl->top = 0;
    ppl->parent = 0;
}

/* ---------------------------------------------------------------- flames */

/* draw_rate: 1: full strength; tex_rate: textype_rate; set_time: how far it is in its circle already, in seconds. The circle begins with fading, and
   the flame is not seen before EnemyParticleFlameChangeForce gives it some force. */
// XBOX 0x0006d4d0 PC 0x00469260
void EnemyParticleFlameConstruct(EnemyParticle *pp, float width, float height, float draw_rate, float tex_rate, float fade_time, float keep_time,
                                 float appear_time, float set_time)
{
    EnemyParticleFlame *ppf;
    sgVec4 tpos;
    int i;

    pp->type = EN_PARTICLE_TYPE_FLAME;
    ppf = &pp->u.flame;
    ppf->width = width;
    ppf->height = height;
    ppf->draw_alpha = draw_rate * 128.0f;
    ppf->textype_rate = tex_rate;
    ppf->appear_time = appear_time;
    ppf->keep_time = keep_time;
    ppf->fade_time = fade_time;
    ppf->time_count = set_time;
    ppf->fade_mode = FLAME_NOT_BEGUN;
    sgBoneGetAbsTrans(pp->plist->parent, tpos);
    sgVector3Set(pp->pos, tpos[0], tpos[1], tpos[2]);
    for (i = 0; i < 4; i++) sgVector3Set(ppf->pos[i], tpos[0], tpos[1], tpos[2]);
    ppf->force = 0.0f;
    ppf->transparency = 1.0f;
    ppf->tp_add = 0.0f;
    if (sgMathRandF() < tex_rate) {
        ppf->textype = FLAME_TEX_1;
        ppf->anime = sgMathRandI() % 16;
        ppf->anime_count = sgMathRandF() * (1.0f / 30.0f);
    } else {
        ppf->textype = FLAME_TEX_2;
        ppf->anime = sgMathRandI() % 16;
        ppf->anime_count = sgMathRandF() * (1.0f / 30.0f);
    }
}

// XBOX 0x0006d610 PC 0x004693a0
void EnemyParticleFlameChangeForce(EnemyParticleList *ppl, float force)
{
    EnemyParticle *pp;

    pp = ppl->top;
    while (pp) {
        if (pp->type == EN_PARTICLE_TYPE_FLAME) pp->u.flame.force = force;
        pp = pp->next;
    }
}

void EnemyParticleFlameDestruct(EnemyParticle *pp) { EnemyParticleRemove(pp); }

/* one frame, also of a torch's flame */
// XBOX 0x0006dcb0 PC 0x00469960
void EnemyParticleFlameMove(EnemyParticle *pp)
{
    EnemyParticleFlame *ppf;
    float *ppos;
    sgVec4 pos, tpos, vec;
    float d, dt;
    int m, i;
    EnemyParticle *npp;

    dt = EnemySecondPerFrame();
    ppf = &pp->u.flame;
    ppos = sgBoneAbsTrans(pp->plist->parent);

    /* where it is in its circle, and its lowest point */
    switch (ppf->fade_mode) {
    case FLAME_APPEARS:
        ppf->time_count += dt;
        if (ppf->time_count >= ppf->appear_time) {
            ppf->time_count -= ppf->appear_time;
            ppf->fade_mode = FLAME_STAYS;
        }
        pp->pos[0] = ppos[0];
        pp->pos[1] = ppos[1];
        pp->pos[2] = ppos[2];
        break;
    case FLAME_STAYS:
        ppf->time_count += dt;
        if (ppf->time_count >= ppf->keep_time) {
            ppf->time_count -= ppf->keep_time;
            ppf->fade_mode = FLAME_FADES;
        }
        if (sgMathRandF() < 0.03f) {
            npp = EnemyParticleAllocate(pp->plist);
            if (npp) {                      /* a spark flies to where the bone has come from, half as fast as that, and upwards */
                tpos[0] = pp->pos[0];
                tpos[1] = pp->pos[1];
                tpos[2] = pp->pos[2];
                tpos[3] = 0.0f;
                sgVector3Sub(vec, tpos, ppos);
                tpos[1] -= 16.0f;
                sgVector3Scale(vec, vec, EnemyFramePerSecond() * 0.5f);
                vec[0] += sgMathRandFs() * 6.0f;
                vec[1] -= sgMathRandF() * 8.0f;
                vec[2] += sgMathRandFs() * 6.0f;
                EnemyParticleSparkConstruct(npp, tpos, vec, ppf->transparency);
            }
        }
        pp->pos[0] = ppos[0];
        pp->pos[1] = ppos[1];
        pp->pos[2] = ppos[2];
        break;
    case FLAME_NOT_BEGUN:
        for (i = 0; i < 4; i++) {
            ppf->pos[i][0] = ppos[0];
            ppf->pos[i][1] = ppos[1];
            ppf->pos[i][2] = ppos[2];
        }
        pp->pos[0] = ppos[0];
        pp->pos[1] = ppos[1];
        pp->pos[2] = ppos[2];
        ppf->fade_mode = FLAME_FADES;
        /* fall through */
    case FLAME_FADES:                       /* goes only half of the way to the bone in each frame */
        tpos[0] = pp->pos[0];
        tpos[1] = pp->pos[1];
        tpos[2] = pp->pos[2];
        tpos[3] = 0.0f;
        sgVector3Lerp(tpos, tpos, ppos, 0.5f);
        pp->pos[0] = tpos[0];
        pp->pos[1] = tpos[1];
        pp->pos[2] = tpos[2];
        ppf->time_count += dt;
        if (ppf->time_count >= ppf->fade_time) {
            ppf->time_count -= ppf->fade_time;
            ppf->fade_mode = FLAME_APPEARS;
            if (ppf->textype < FLAME_TEX_TOACH) {
                ppf->textype = sgMathRandF() > ppf->textype_rate;
                if (!ppf->textype) {
                    ppf->anime = sgMathRandI() % 16;
                    ppf->anime_count = sgMathRandF() * (1.0f / 30.0f);
                } else {
                    ppf->anime = sgMathRandI() % 16;
                    ppf->anime_count = sgMathRandF() * (1.0f / 30.0f);
                }
            }
        }
        break;
    }

    /* the four points above it: each half the flame's height (as far as its force allows) above the one before, and drawn back to where
       it was itself in the last frame */
    d = 0.5f * (ppf->height * (0.25f + 0.75f * ppf->force));
    pos[0] = pp->pos[0];
    pos[1] = pp->pos[1];
    pos[2] = pp->pos[2];
    pos[3] = 0.0f;
    for (i = 0; i < 4; i++) {
        pos[1] -= d;
        ppos = ppf->pos[i];
        tpos[0] = ppos[0];
        tpos[1] = ppos[1];
        tpos[2] = ppos[2];
        tpos[3] = 0.0f;
        sgVector3Lerp(pos, pos, tpos, flame_div_rate[i]);
        ppf->pos[i][0] = pos[0];
        ppf->pos[i][1] = pos[1];
        ppf->pos[i][2] = pos[2];
    }

    /* the stronger the fire, the less it can be seen through, and the more it flickers */
    d = ppf->force;
    sgMathNoise1f(&ppf->transparency, &ppf->tp_add, 1.0f - d, 0.1f * d, 1.0f, 0.01f, 0.95f);

    /* the next picture. d: seconds for each, m: how many there are */
    ppf->anime_count = (ppf->anime_count + dt);     /* MATCH: the parentheses; without them, or with +=, the loop below has other registers */
    switch (ppf->textype) {
    default:
    case FLAME_TEX_1:
        d = 1.0f / 30.0f;
        m = 16;
        break;
    case FLAME_TEX_2:
        d = 1.0f / 30.0f;
        m = 16;
        break;
    case FLAME_TEX_TOACH:
        d = 1.0f / 15.0f;
        m = 32;
        break;
    }
    while (ppf->anime_count >= d) {
        ppf->anime_count -= d;
        ppf->anime++;
        if (ppf->anime >= m) ppf->anime -= m;
    }
}

/* also a torch's flame. When it begins to fade it drops to half its strength at once */
// XBOX 0x0006d640 PC 0x004693d0
void EnemyParticleFlameDraw(EnemyParticle *pp)
{
    EnemyParticleFlame *ppf;
    int a;
    float f;
    EnemyTexParameter tex;

    float (*pos)[4];                        /* the five points, the highest first */
    int i;
    int h;                                  /* 1: a torch */
    float d;

    ppf = &pp->u.flame;
    f = 1.0f - ppf->transparency;
    switch (ppf->fade_mode) {
    case FLAME_APPEARS:
        f *= ppf->time_count / ppf->appear_time;
        break;
    case FLAME_FADES:
        f *= 0.5 - ppf->time_count / ppf->fade_time * 0.5;
        break;
    }
    a = ftoi(f * ppf->draw_alpha);
    if (a <= 0) return;
    h = 0;
    if (a > 255) a = 255;

    switch (ppf->textype) {
    case FLAME_TEX_1:
        EnemyTexFlame1ParameterSet(&tex, ppf->anime);
        break;
    case FLAME_TEX_2:
        EnemyTexFlame2ParameterSet(&tex, ppf->anime);
        break;
    case FLAME_TEX_TOACH:
        EnemyTexToachParameterSet(&tex, ppf->anime);
        h = 1;
        break;
    }

    pos = EnemyScratchAllocate(5);
    pos[4][0] = pp->pos[0];
    pos[4][1] = pp->pos[1];
    pos[4][2] = pp->pos[2];
    pos[4][3] = 0.0f;
    for (i = 0; i < 4; i++) {
        int j = 3 - i;                      /* MATCH: with 3 - i written out, one instruction below stands two places earlier */
        pos[j][0] = ppf->pos[i][0];
        pos[j][1] = ppf->pos[i][1];
        pos[j][2] = ppf->pos[i][2];
        pos[j][3] = 0.0f;
    }

    f = 0.25f + 0.75f * ppf->force;
    if (h) {                                /* a torch's flame begins lower */
        d = ppf->height * f * 0.25f;
        for (i = 0; i < 5; i++) pos[i][1] += d;
    }
    EnemyEffectDrawBlinds(pos, ppf->width * f, 5, &tex, a << 24 | 0x808080, 2);
    EnemyScratchFree(5);
}

/* ---------------------------------------------------------------- sparks */

// XBOX 0x0006d860 PC 0x00469590
void EnemyParticleSparkConstruct(EnemyParticle *pp, float *pos, float *move, float transparency)
{
    EnemyParticleSpark *pps;

    pp->type = EN_PARTICLE_TYPE_SPARK;
    pps = &pp->u.spark;
    pp->pos[0] = pos[0];
    pp->pos[1] = pos[1];
    pp->pos[2] = pos[2];
    pps->move[0] = move[0];
    pps->move[1] = move[1];
    pps->move[2] = move[2];
    pps->transparency = transparency;
    pps->anime = 0;
    pps->anime_count = 0.0f;
}

void EnemyParticleSparkDestruct(EnemyParticle *pp) { EnemyParticleRemove(pp); }

/* Flies for about half a second, through its pictures 0 to 6; then it flies on with number 7 and fades away in at most half a second more. */
// XBOX 0x0006d8b0 PC 0x004695e0
void EnemyParticleSparkMove(EnemyParticle *pp)
{
    EnemyParticleSpark *pps;
    sgVec4 pos, vec;
    float dt;

    pps = &pp->u.spark;
    dt = EnemySecondPerFrame();
    pos[0] = pp->pos[0];
    pos[1] = pp->pos[1];
    pos[2] = pp->pos[2];
    pos[3] = 0.0f;
    vec[0] = pps->move[0];
    vec[1] = pps->move[1];
    vec[2] = pps->move[2];
    vec[3] = 0.0f;
    sgVector3Scale(vec, vec, dt);
    sgVector3Add(pos, pos, vec);
    pp->pos[0] = pos[0];
    pp->pos[1] = pos[1];
    pp->pos[2] = pos[2];
    pps->anime_count += dt;
    while (pps->anime_count >= 1.0f / 15.0f) {
        pps->anime_count -= 1.0f / 15.0f;
        pps->anime++;
    }
    if (pps->anime >= 7) {                  /* the last picture, which fades */
        pps->anime = 7;
        pps->transparency += 2.0f * dt;
        if (pps->transparency >= 1.0f) EnemyParticleSparkDestruct(pp);
    }
}

// XBOX 0x0006d9d0 PC 0x004696d0
void EnemyParticleSparkDraw(EnemyParticle *pp)
{
    EnemyParticleSpark *pps;
    EnemyTexParameter tex;
    float w, h;
    int a;
    float pos[4];

    pps = &pp->u.spark;
    EnemyTexFireSparkParameterSet(&tex, pps->anime);
    w = 16.0f;
    h = 16.0f;
    a = ftoi((1.0f - pps->transparency) * 128.0f);
    if (a > 0) {
        pos[0] = pp->pos[0];
        pos[1] = pp->pos[1];
        pos[2] = pp->pos[2];
        pos[3] = 0.0f;
        EnemyEffectDrawBillboard(pos, w, h, &tex, a << 24 | 0x808080, 2);
    }
}

/* ---------------------------------------------------------------- torches: a flame with other pictures */

/* BUG (original): keep_time is not stored, so it stays 0 and each flame of a torch stays for one frame only: it fades as soon as it has appeared.
   Sparks, which only come while a flame stays, are rare too. EnemyEffectToachConstruct asks for 0.6 seconds. */
// XBOX 0x0006da70 PC 0x00469760
void EnemyParticleToachConstruct(EnemyParticle *pp, float width, float height, float draw_rate, float fade_time, float keep_time,
                                 float appear_time, float set_time)
{
    EnemyParticleFlame *ppf;
    sgVec4 tpos;
    int i;

    pp->type = EN_PARTICLE_TYPE_TOACH;
    ppf = &pp->u.flame;
    ppf->width = width;
    ppf->height = height;
    ppf->draw_alpha = draw_rate * 128.0f;
    ppf->fade_time = fade_time;
    ppf->appear_time = appear_time;
    ppf->time_count = set_time;
    ppf->fade_mode = FLAME_NOT_BEGUN;
    sgBoneGetAbsTrans(pp->plist->parent, tpos);
    sgVector3Set(pp->pos, tpos[0], tpos[1], tpos[2]);
    for (i = 0; i < 4; i++) sgVector3Set(ppf->pos[i], tpos[0], tpos[1], tpos[2]);
    ppf->force = 0.0f;
    ppf->transparency = 1.0f;
    ppf->tp_add = 0.0f;
    ppf->textype = FLAME_TEX_TOACH;
    ppf->anime = sgMathRandI() % 32;
    ppf->anime_count = sgMathRandF() * (1.0f / 15.0f);
}

// XBOX 0x0006db90 PC 0x00469840
void EnemyParticleToachChangeForce(EnemyParticleList *ppl, float force)
{
    EnemyParticle *pp;

    pp = ppl->top;
    while (pp) {
        if (pp->type == EN_PARTICLE_TYPE_TOACH) pp->u.flame.force = force;
        pp = pp->next;
    }
}

void EnemyParticleToachDestruct(EnemyParticle *pp) { EnemyParticleRemove(pp); }

/* ---------------------------------------------------------------- once per frame */

// XBOX 0x0006e110 PC 0x00469ea0
void EnemyParticleListMoveAll(EnemyParticleList *ppl)
{
    EnemyParticle *pp, *ppn;

    pp = ppl->top;
    while (pp) {
        ppn = pp->next;
        switch (pp->type) {
        case EN_PARTICLE_TYPE_FLAME:
        case EN_PARTICLE_TYPE_TOACH:
            EnemyParticleFlameMove(pp);
            break;
        case EN_PARTICLE_TYPE_SPARK:
            EnemyParticleSparkMove(pp);
            break;
        }
        pp = ppn;
    }
}

// XBOX 0x0006dbc0 PC 0x00469870
void EnemyParticleListDrawAll(EnemyParticleList *ppl)
{
    EnemyParticle *pp, *ppn;

    pp = ppl->top;
    while (pp) {
        ppn = pp->next;
        switch (pp->type) {
        case EN_PARTICLE_TYPE_FLAME:
        case EN_PARTICLE_TYPE_TOACH:
            EnemyParticleFlameDraw(pp);
            break;
        case EN_PARTICLE_TYPE_SPARK:
            EnemyParticleSparkDraw(pp);
            break;
        }
        pp = ppn;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
