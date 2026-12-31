/* sh4/game/enemy/en_realwalk.c: moves an enemy as far as its animation walks. Two ways:
   Rw ("real walk"): a list says which foot stands on the ground up to which frame; the enemy moves so that this foot stays where it is, or rather
   EnemyRwMotion.rate times as far (1.2 in all lists but PICKGIRL's).
   Fm ("frame move"): a table says how far the enemy goes in each frame of the animation.
   With each animation the enemy's own code sets the list or the table that belongs to it (EnemyRwMotionSet, EnemyFmMotionSet), or 0. No animation
   has both. One with neither is moved by the enemy's own code, if at all. */
#include "enemy.h"

/* ---------------------------------------------------------------- by the feet */

// XBOX 0x00070350 PC 0x0046c610
EnemyRwWork *EnemyRwWorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirectAlign16(obj, sizeof(EnemyRwWork)); }

// XBOX 0x00070360 PC 0x0046c620
void EnemyRwMotionSet(EnemyRwWork *pw, EnemyRwMotion *pd)
{
    pw->motion = pd;
    pw->x = 0.0f;
    pw->z = 0.0f;
    pw->frame = 0;
    pw->cond = EN_RW_NOTHING;
}

/* One frame. The first after EnemyRwMotionSet only remembers where the foot is. EN_RW_SLIDE, _X and _Z are not used in any list, so what is done for
   them here is never reached. */
// XBOX 0x00070390 PC 0x0046c640
void EnemyRwMove(sfObj *obj, EnemyRwWork *pw)
{
    int fr;
    EnemyRwMotionParameter *pmp;
    sgVec4 rpos, bpos, vec, vec2, rot, rrot;

    if (!pw->motion) {
        pw->cond = EN_RW_NOTHING;
        return;
    }

    /* the entry that counts now: the first whose frame has not passed yet */
    fr = EnemyAnimeNowFrame(obj);
    pw->frame = fr;
    pmp = pw->motion->param;
    while (pmp->frame < fr) pmp++;
    if (!pmp->cond) pw->cond = EN_RW_NOTHING;

    /* bpos: where the foot is that stood on the ground up to now; for both feet the middle between them */
    EnemyAnimeUpdate(obj);
    EnemyObjGetCharaBonePosAndRot(obj, -1, rpos, rot);
    sgQuatConjugate(rrot, rot);
    switch (pw->cond) {
    case EN_RW_RIGHT_FOOT:
        EnemyObjGetCharaBonePos(obj, pw->motion->right_foot, bpos);
        break;
    case EN_RW_LEFT_FOOT:
        EnemyObjGetCharaBonePos(obj, pw->motion->left_foot, bpos);
        break;
    case EN_RW_BOTH_FEET:
    case EN_RW_BOTH_FEET_Z:
        EnemyObjGetCharaBonePos(obj, pw->motion->right_foot, bpos);
        EnemyObjGetCharaBonePos(obj, pw->motion->left_foot, vec);
        sgVector3Lerp(bpos, bpos, vec, 0.5f);
        break;
    }

    if (pw->cond >= EN_RW_SLIDE) {          /* as far as in the last frame */
        vec2[0] = pw->x;
        vec2[1] = 0.0f;
        vec2[2] = pw->z;
        sgQuatMulVector(vec, rot, vec2);
        sgVector3Scale(vec, vec, pw->motion->rate);
        EnemyClAddMove(obj, vec);
    } else if (pw->cond) {                  /* as far as the foot has moved against the character, the other way. No height: vec2[1] becomes 0 */
        sgVector3Sub(vec, bpos, rpos);
        sgQuatMulVector(vec, rrot, vec);
        vec2[0] = pw->x;
        vec2[1] = vec[1];
        vec2[2] = pw->z;
        sgVector3Sub(vec2, vec2, vec);
        switch (pw->cond) {
        case EN_RW_BOTH_FEET_Z:
            vec2[0] = 0.0f;
            vec2[1] = 0.0f;
            break;
        }
        sgQuatMulVector(vec, rot, vec2);
        sgVector3Scale(vec, vec, pw->motion->rate);
        EnemyClAddMove(obj, vec);
    }

    /* From here on another foot. BUG (original): in the three SLIDE cases pw->cond has just been set to pmp->cond, so `!pw->cond` is never true: a
       slide that follows EN_RW_NOTHING would begin with a vec2 without a value. Never noticed, since no list has a slide. */
    if (pmp->cond != pw->cond) {
        pw->cond = pmp->cond;
        switch (pmp->cond) {
        case EN_RW_RIGHT_FOOT:
            EnemyObjGetCharaBonePos(obj, pw->motion->right_foot, bpos);
            break;
        case EN_RW_LEFT_FOOT:
            EnemyObjGetCharaBonePos(obj, pw->motion->left_foot, bpos);
            break;
        case EN_RW_BOTH_FEET:
        case EN_RW_BOTH_FEET_Z:
            EnemyObjGetCharaBonePos(obj, pw->motion->right_foot, bpos);
            EnemyObjGetCharaBonePos(obj, pw->motion->left_foot, vec);
            sgVector3Lerp(bpos, bpos, vec, 0.5f);
            break;
        case EN_RW_SLIDE:
            if (!pw->cond) {
                pw->x = 0.0f;
                pw->z = 0.0f;
            } else {
                pw->x = vec2[0];
                pw->z = vec2[2];
            }
            break;
        case EN_RW_SLIDE_X:
            if (!pw->cond) pw->x = 0.0f;
            else pw->x = vec2[0];
            pw->z = 0.0f;
            break;
        case EN_RW_SLIDE_Z:
            if (!pw->cond) pw->z = 0.0f;
            else pw->z = vec2[2];
            pw->x = 0.0f;
            break;
        }
    }

    /* for the next frame: where the foot is, seen from the character */
    if (pmp->cond < EN_RW_SLIDE) {
        sgVector3Sub(vec, bpos, rpos);
        sgQuatMulVector(vec, rrot, vec);
        pw->x = vec[0];
        pw->z = vec[2];
    }
}

/* ---------------------------------------------------------------- by a table */

// XBOX 0x00070720 PC 0x0046c9a0
EnemyFmWork *EnemyFmWorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirect(obj, sizeof(EnemyFmWork)); }

// XBOX 0x00070730 PC 0x0046c9b0
void EnemyFmMotionSet(EnemyFmWork *pw, EnemyFmMotion *pd)
{
    if (pw->motion != pd) {
        pw->motion = pd;
        pw->reset = 1;
    }
}

// XBOX 0x00070750 PC 0x0046c9d0
void EnemyFmFrameReset(EnemyFmWork *pw) { pw->reset = 1; }

/* Adds to `move` what the table says from frame start_f to end_f, which may lie in the next round of an animation of max_f frames.
   MATCH: the brackets round the quotient in the fourteen lines that end with `* d`; without one of them 2 to 505 bytes differ. */
// XBOX 0x00070760 PC 0x0046c9e0
static void add_sum(float *move, short *param, EnemyFmMotionParameterType mtype, float start_f, float end_f, float max_f)
{
    int sfi, efi, mfi;                      /* the three as whole numbers */
    int sk;                                 /* how many numbers the table has for a frame */
    float d;
    short *pp;

    if (sgMathAbsF(start_f - end_f) < 1.0f / 65536.0f || end_f < start_f) return;
    sfi = ftoi(start_f);
    efi = ftoi(end_f);
    mfi = ftoi(max_f);
    while (sfi >= mfi) {
        sfi -= mfi;
        start_f -= max_f;
        efi -= mfi;
        end_f -= max_f;
    }

    switch (mtype) {
    default:
        sk = 1;
        break;
    case ENEMY_FM_PARAM_XZ:
        sk = 2;
        break;
    case ENEMY_FM_PARAM_XYZ:
        sk = 3;
        break;
    }

    /* the rest of the first frame, unless the end lies in the same one */
    pp = param + sfi * sk;
    if (sfi == efi) {
        d = end_f - start_f;
    } else {
        d = 1.0f - (start_f - itof(sfi));
        switch (mtype) {
        case ENEMY_FM_PARAM_Z_ONLY:
            move[2] += (pp[0] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_X_ONLY:
            move[0] += (pp[0] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_XZ:
            move[0] += (pp[0] / 256.0f) * d;
            move[2] += (pp[1] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_XYZ:
            move[0] += (pp[0] / 256.0f) * d;
            move[1] += (pp[1] / 256.0f) * d;
            move[2] += (pp[2] / 256.0f) * d;
            break;
        }

        /* the whole frames */
        pp += sk;
        for (sfi++; sfi < efi; sfi++) {
            if (sfi == mfi) pp = param;
            switch (mtype) {
            case ENEMY_FM_PARAM_Z_ONLY:
                move[2] += (pp[0] / 256.0f);
                break;
            case ENEMY_FM_PARAM_X_ONLY:
                move[0] += (pp[0] / 256.0f);
                break;
            case ENEMY_FM_PARAM_XZ:
                move[0] += (pp[0] / 256.0f);
                move[2] += (pp[1] / 256.0f);
                break;
            case ENEMY_FM_PARAM_XYZ:
                move[0] += (pp[0] / 256.0f);
                move[1] += (pp[1] / 256.0f);
                move[2] += (pp[2] / 256.0f);
                break;
            }
            pp += sk;
        }
        if (sfi == mfi) pp = param;
        d = end_f - itof(efi);
    }

    /* and the part of the last one */
    if (d > 0.0f) {
        switch (mtype) {
        case ENEMY_FM_PARAM_Z_ONLY:
            move[2] += (pp[0] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_X_ONLY:
            move[0] += (pp[0] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_XZ:
            move[0] += (pp[0] / 256.0f) * d;
            move[2] += (pp[1] / 256.0f) * d;
            break;
        case ENEMY_FM_PARAM_XYZ:
            move[0] += (pp[0] / 256.0f) * d;
            move[1] += (pp[1] / 256.0f) * d;
            move[2] += (pp[2] / 256.0f) * d;
            break;
        }
    }
}

/* One frame. The first after a new table or EnemyFmFrameReset only remembers where the animation is. */
// XBOX 0x00070aa0 PC 0x0046cd80
void EnemyFmMove(sfObj *obj, EnemyFmWork *pw)
{
    float now_frame, old_frame, max_frame, speed;
    sgVec4 move;

    now_frame = EnemyAnimeNowFrameF(obj);
    speed = EnemyAnimeNowSpeed(obj);
    if (!pw->motion) return;
    if (pw->reset) {
        pw->reset = 0;
        pw->frame = now_frame;
        return;
    }

    /* if the animation is not where its direction leads, it has begun again in between: max_frame more */
    sgVectorClear(move);
    old_frame = pw->frame;
    max_frame = itof(pw->motion->max_frame);
    if (speed > 0.0f) {
        if (old_frame > now_frame) add_sum(move, pw->motion->param, pw->motion->param_type, old_frame, now_frame + max_frame, max_frame);
        else add_sum(move, pw->motion->param, pw->motion->param_type, old_frame, now_frame, max_frame);
    } else if (speed < 0.0f) {              /* backwards */
        if (old_frame < now_frame) add_sum(move, pw->motion->param, pw->motion->param_type, now_frame, old_frame + max_frame, max_frame);
        else add_sum(move, pw->motion->param, pw->motion->param_type, now_frame, old_frame, max_frame);
        sgVector3Neg(move, move);
    }

    sgQuatMulVector(move, EnemyObjCharaRot(obj), move);
    EnemyClAddMove(obj, move);
    pw->frame = now_frame;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
