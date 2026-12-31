/* sh4/game/enemy/effect/en_effect_sticky.c: sticky threads between a ghost and the wall it comes out of. Each hangs on a bone of his and tears when
   that is too far from the middle of the place he comes out of; then its two ends draw back */
#define NO_PC_FLOATS                    /* XBOX: of the files en_effect_misc.c, en_effect_sticky.c the Xbox program has the three numbers of sh4.h
                                           for 1 only. Which ones cannot be told from the program; that en_effect_misc.c has them is a guess */
#include "en_hit_effect.h"
#include "en_texture.h"
#include "gamemain.h"

struct EnemyEffectStickyWork {
    sfAllocateList work_list;                   /* 00 EnemyEffectStickyData, in the order of data_addr */
    sfObj *parent;                              /* 0c */
    EnemyEffectStickyBone *data_addr;           /* 10 */
    int data_max;                               /* 14 */
    float wall_pos[3];                          /* 18 */
    float wall_normal[3];                       /* 24 */
};                                              /* 0x30 bytes */
typedef struct {                                /* a thread */
    float wpos[3];                              /* 00 its end on the wall */
    float bpos[3];                              /* 0c its end on the ghost */
    char type;                                  /* 18 which picture */
    char dir;                                   /* 19 */
    char snap_on;                               /* 1a 1: it is torn */
    char ignore;                                /* 1b 1: it is not drawn */
    float snap_range;                           /* 1c so far from wall_pos its bone's end tears it; 80 cm to 2 m */
    float shrink_rate;                          /* 20 0 to 1: how far the ends have drawn back */
} EnemyEffectStickyData;                        /* 0x24 bytes */

void EnemyEffectStickyErase(EnemyEffectStickyWork *esw);

// XBOX 0x0007b910 PC 0x00478030
EnemyEffectStickyWork *EnemyEffectStickyConstruct(sfObj *obj, EnemyEffectStickyBone *psb, int data_max)
{
    EnemyEffectStickyWork *esw = (EnemyEffectStickyWork *)EnemyObjWorkAllocateDirect(obj, sizeof(EnemyEffectStickyWork));

    sfAllocateListConstruct(&esw->work_list, sizeof(EnemyEffectStickyData));
    esw->parent = obj;
    esw->data_addr = psb;
    esw->data_max = data_max;
    return esw;
}

// XBOX 0x0007bd30 PC 0x00478420
void EnemyEffectStickyDestruct(EnemyEffectStickyWork *esw)
{
    if (!esw) return;
    EnemyEffectStickyErase(esw);
}

// XBOX 0x0007bd50 PC 0x00478440
void EnemyEffectStickyStart(EnemyEffectStickyWork *esw, float *wall_pos, float *normal)
{
    EnemyEffectStickyData *ec;
    sgVec4 pos, vec, vertical;
    int n;
    sfAllocateList *pwl;
    sfObj *obj;
    float d;

    if (!esw) return;
    pwl = &esw->work_list;
    EnemyEffectStickyErase(esw);
    EnemyCalcVerticalVector(vertical, normal);
    obj = esw->parent;
    for (n = 0; n < esw->data_max; n++) {
        ec = (EnemyEffectStickyData *)sfAllocateListAllocate(pwl);
        if (!ec) break;
        /* the bone's place, brought straight to the wall and moved a little */
        EnemyObjGetCharaBonePos(obj, esw->data_addr[n].bone, pos);
        sgVector3Sub(vec, pos, wall_pos);
        d = sgVector3Dot(vec, normal);
        sgVector3Scale(vec, normal, d);
        sgVector3Sub(pos, pos, vec);
        sgVector3Scale(vec, vertical, esw->data_addr[n].y_deviation);
        sgVector3Sub(pos, pos, vec);
        EnemyRandomVectorWithPlane(vec, normal);
        sgVector3Scale(vec, vec, 24.0f);
        sgVector3Add(pos, pos, vec);
        sgVector3CopyXYZ(ec->wpos, pos);
        ec->type = sgMathRandI();
        ec->dir = esw->data_addr[n].direction;
        ec->snap_on = 0;
        ec->ignore = 1;
        ec->snap_range = sgMathRandF() * 240.0f + 160.0f;
        ec->shrink_rate = 0.0f;
    }
    esw->wall_pos[0] = wall_pos[0]; esw->wall_pos[1] = wall_pos[1]; esw->wall_pos[2] = wall_pos[2];
    esw->wall_normal[0] = normal[0]; esw->wall_normal[1] = normal[1]; esw->wall_normal[2] = normal[2];
}

/* tears all */
// XBOX 0x0007b950 PC 0x00478070
void EnemyEffectStickyCut(EnemyEffectStickyWork *esw)
{
    EnemyEffectStickyData *ec;

    if (!esw) return;
    for (ec = (EnemyEffectStickyData *)sfAllocateListTop(&esw->work_list); ec; ec = (EnemyEffectStickyData *)sfAllocateListNext(&esw->work_list, ec))
        ec->snap_on = 1;
}

/* only called from this file, and always put inline: not in the program by itself */
void EnemyEffectStickyErase(EnemyEffectStickyWork *esw)
{
    if (!esw) return;
    sfAllocateListAllDestruct(&esw->work_list);
}

/* 1: all are gone */
// XBOX 0x0007b980 PC 0x004780a0
int EnemyEffectStickyCheckDisappear(EnemyEffectStickyWork *esw)
{
    if (!esw) return 1;
    return sfAllocateListTop(&esw->work_list) == 0;
}

// XBOX 0x0007b9a0 PC 0x004780c0
void EnemyEffectStickyControl(EnemyEffectStickyWork *esw)
{
    EnemyEffectStickyData *ec, *nec;
    EnemyEffectStickyBone *pba;
    float d, dt;
    sgVec4 wpos, tpos, vec, nom, rot;
    sfObj *obj;
    sgBone *bone;

    if (!esw) return;
    sgVector3CopyXYZ(wpos, esw->wall_pos);
    wpos[3] = 0.0f;
    sgVector3CopyXYZ(nom, esw->wall_normal);
    nom[3] = 0.0f;
    ec = (EnemyEffectStickyData *)sfAllocateListTop(&esw->work_list);
    dt = EnemySecondPerFrame();
    pba = esw->data_addr;
    obj = esw->parent;
    for (; ec; ec = nec, pba++) {
        nec = (EnemyEffectStickyData *)sfAllocateListNext(&esw->work_list, ec);
        bone = EnemyObjGetCharaBone(obj, pba->bone);
        sgBoneGetAbsTrans(bone, tpos);
        sgBoneGetAbsRot(bone, rot);
        sgVector3CopyXYZ(vec, pba->pos);
        vec[3] = 0.0f;
        sgQuatMulVector(vec, rot, vec);
        sgVector3Add(tpos, tpos, vec);
        sgVector3CopyXYZ(ec->bpos, tpos);
        sgVector3Sub(vec, tpos, wpos);
        d = sgVector3Dot(vec, nom);
        if (d < -10.0f) {                       /* still behind the wall */
            ec->ignore = 1;
        } else {
            ec->ignore = 0;
            if (!ec->snap_on) {
                d = sgVector3Dot(vec, vec);
                if (d > ec->snap_range * ec->snap_range) ec->snap_on = 1;
            }
            if (ec->snap_on) {
                ec->shrink_rate += dt * 2.0f;
                if (ec->shrink_rate >= 1.0f) {
                    ec->ignore = 1;
                    if (!nec) sfAllocateListFree(&esw->work_list, ec);          /* only the last: the order must stay */
                }
            }
        }
    }
}

// XBOX 0x0007bbb0 PC 0x004782d0
void EnemyEffectStickyDraw(EnemyEffectStickyWork *esw)
{
    EnemyEffectStickyData *ec;
    EnemyTexParameter tex;
    sgVec4 wpos, bpos;
    float alpha, s;

    if (!esw) return;
    for (ec = (EnemyEffectStickyData *)sfAllocateListTop(&esw->work_list); ec; ec = (EnemyEffectStickyData *)sfAllocateListNext(&esw->work_list, ec)) {
        if (ec->ignore) continue;
        EnemyTexCoaltarParameterSet(&tex, ec->type);
        wpos[0] = ec->wpos[0]; wpos[1] = ec->wpos[1]; wpos[2] = ec->wpos[2]; wpos[3] = 0.0f;
        bpos[0] = ec->bpos[0]; bpos[1] = ec->bpos[1]; bpos[2] = ec->bpos[2]; bpos[3] = 0.0f;
        if (ec->snap_on) {
            s = ec->shrink_rate;
            if (s < 0.75f) {
                alpha = 1.0f;
            } else {
                alpha = (s - 0.75f) * 4.0f;
                alpha = 1.0f - alpha * alpha;
            }
            s = 1.0f - s;
            s *= s;
            s = 1.0f - s * s;
            EnemyEffectDrawSnappedString(wpos, bpos, 10.0f, ec->dir, s, alpha, &tex);
        } else {
            EnemyEffectDrawString(wpos, bpos, 10.0f, ec->dir, 1.0f, &tex);
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
