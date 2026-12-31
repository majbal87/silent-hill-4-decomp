/* sh4/game/player/player_moveneck.c: Henry turns his head to what is worth a look: his target, an enemy near him, an item or a memo close by, a "view
   point" that a scene sets up. Each of them offers itself once a frame (PlayerViewPointSetTarget). PlayerMoveNeck turns eyerot toward the best
   offer, and player_normal.c turns the bone. */
#include "player.h"
#include "enemy.h"

#define FAR_AWAY 1000000.0f                     /* 5 m, squared: nothing farther away counts. Also min_dist when nothing has offered itself */

static int min_prio;                            /* these four: the best offer so far */
static float min_dist;                          /* how far away it is, squared, as all distances here */
static sgVec4 min_vpoint;                       /* where to look */
static sgVec4 min_vec;                          /* where the thing is */

// PC 0x00533dd0
void PlayerNeckInit(void) { min_dist = FAR_AWAY; }

/* Something offers itself: pos is where it is, v_point what to look at, often the same. prio: 0 to 3, a higher one is more important; 3 is for
   enemies near him.

   It has to be within 5 m, not more than 3 m higher or lower, in front of him, and with no wall in between. Only with VIEW_PRIO_ENEMY the whole
   way is tested: for the others something may stand in the last 75 cm before it, and nothing is tested if it is nearer than 1.5 m.

   It takes the place of the best offer so far if it is neither less important nor farther away. So one that is more important but farther away is
   lost if it comes later. */
// PC 0x00533de0
void PlayerViewPointSetTarget(float *pos, float *v_point, int prio)
{
    _PLAYER_WORK *p = &playerw[0];
    sgVec4 subvec;
    float sq;

    if (min_prio > prio) return;
    p->pos[3] = 0.0f;
    pos[3] = 0.0f;
    sgVector4Sub(subvec, pos, p->pos);
    if (subvec[1] * subvec[1] > 600.0f * 600.0f) return;
    sq = subvec[0] * subvec[0] + subvec[2] * subvec[2];
    if (sq > min_dist) return;
    if (sq > FAR_AWAY) return;
    if (prio == VIEW_PRIO_ENEMY) {
        __declspec(align(16)) sgLine line;
        int hit;
        sgVectorCopy(line.start, p->v_pos);
        line.start[1] -= METER(1.5f);
        sgVectorCopy(line.end, pos);
        hit = sfMaphitTestLine(&line);
        if (hit) return;
    } else {
        __declspec(align(16)) sgLine line;
        sgVec4 sb;
        float len;
        int hit;
        sgVectorCopy(line.start, p->v_pos);
        line.start[1] -= METER(1.5f);
        sgVector3Sub(sb, pos, line.start);
        len = sgVector3NormalizeLen(sb, sb);
        if (len > METER(1.5f)) {
            sgVector3Scale(sb, sb, len - METER(0.75f));
            sgVector3Add(line.end, line.start, sb);
            hit = sfMaphitTestLine(&line);
            if (hit) return;
        }
    }
    {                                           /* not behind him: within 90 degrees */
        sgVec4 rot_p;
        pos[3] = 0.0f;
        p->pos[3] = 0.0f;
        sgVector4Sub(subvec, pos, p->pos);
        rot_p[0] = sgMathSinF(p->v_rot[1]);
        rot_p[1] = 0.0f;
        rot_p[2] = sgMathCosF(p->v_rot[1]);
        sgVector3Normalize(subvec, subvec);
        sgVector3Normalize(rot_p, rot_p);
        if (sgVector3Dot(rot_p, subvec) < sgMathCosF(RAD(90.0f))) return;
    }
    min_dist = sq;
    sgVectorCopy(min_vec, pos);
    sgVectorCopy(min_vpoint, v_point);
    min_prio = prio;
}

// PC 0x005340b0
void PlayerMoveNeckSetTarget(float *pos) { PlayerViewPointSetTarget(pos, pos, VIEW_PRIO_NORMAL); }

// PC 0x005340d0
static void search_near_item(_PLAYER_WORK *p, GameObjType type)
{
    int i;
    int num = GameObjGetTypeN(type);
    sfObj *to;
    sgVec4 tp;

    if (num) {
        for (i = 0; i < num; i++) {
            to = GameObjGetTypeObj(type, i);
            if (to && GameObjGetExistence(to)) {
                if (GameObjGetPos(to, tp)) PlayerMoveNeckSetTarget(tp);
            }
        }
    }
}

/* Once a frame, after the fight: turns eyerot toward the best offer, a sixth of the way in each frame, 72 degrees to the side at most, and the
   farther to the side the less up or down. While he is hurt, uses a holy item or is in an idle motion he looks straight ahead; while he fights, only
   at his target.

   BUG (original): when the offers are thrown away min_prio stays. PlayerBattleSearchNearEnemies has offered the near enemies with VIEW_PRIO_ENEMY
   just before, so his target, offered with VIEW_PRIO_NORMAL, is refused: with an enemy near, visible and in front of him he looks straight
   ahead while he fights. */
// PC 0x00534150
void PlayerMoveNeck(_PLAYER_WORK *p)
{
    sgVec4 targ;
    sgVec4 sub_vec;
    sgVec4 eye_pos;
    sgBone *bone;
    float dist;
    float clp;
    float y_a;

    bone = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
    sgBoneGetAbsTrans(bone, eye_pos);
    sgMathAngleRegulateV(p->eyerot, p->eyerot);

    /* what may he look at? min_dist FAR_AWAY throws away what has offered itself so far */
    if (p->holy_stat > HOLY_STAT_NONE || p->damage > PLAYER_DAMAGE_NONE) {
        sgVectorCopy(targ, sg_vector_zero);
        min_dist = FAR_AWAY;
    } else if (p->anime_process >= PLAYER_ANIME_DULL && p->anime_process <= PLAYER_ANIME_OUT_OF_BREATH) {     /* idle, tired or out of breath: straight ahead */
        sgVectorCopy(targ, sg_vector_zero);
        min_dist = FAR_AWAY;
    } else if (p->battle_stat > PB_STAT_NONE) {
        if (p->battle_stat < PB_STAT_STEPS_END) {               /* PB_STAT_START to PB_STAT_STEP */
            min_dist = FAR_AWAY;
            if (p->target) {
                sgVec4 pos_e;
                EnemyObjGetTargetPos(p->target, pos_e);
                PlayerMoveNeckSetTarget(pos_e);
            }
        } else {
            min_dist = FAR_AWAY;
        }
    } else {
        search_near_item(p, GAME_OBJ_TYPE_MEMOITEM);
        search_near_item(p, GAME_OBJ_TYPE_ITEM);
    }

    /* the angles to it; and everything is cleared for the next frame */
    if (min_dist < FAR_AWAY) {
        sgVectorSub(sub_vec, min_vpoint, eye_pos);
        targ[1] = sgMathAngleRegulateF(sgMathAtan2F(sub_vec[0], sub_vec[2]) - p->v_rot[1]);
        dist = sgMathSqrtF(sub_vec[0] * sub_vec[0] + sub_vec[2] * sub_vec[2]);
        targ[0] = -1.0f * sgMathAtan2F(sub_vec[1], dist);
    } else {
        sgVectorCopy(targ, sg_vector_zero);
    }
    min_dist = FAR_AWAY;
    sgVectorCopy(min_vec, sg_vector_zero);
    sgVectorCopy(min_vpoint, sg_vector_zero);
    min_prio = 0;

    if (targ[1] > RAD(72.0f)) targ[1] = RAD(72.0f);
    else if (targ[1] < RAD(-72.0f)) targ[1] = RAD(-72.0f);
    y_a = sgMathAbsF(targ[1]);
    clp = (RAD(90.0f) - y_a) / 3.0f;
    if (targ[0] > clp) targ[0] = clp;
    else if (targ[0] < -clp) targ[0] = -clp;

    sgVectorSub(sub_vec, targ, p->eyerot);
    if (sub_vec[0] * sub_vec[0] + sub_vec[1] * sub_vec[1] < 0.02f) {
        p->eyerot[0] = targ[0];
        p->eyerot[1] = targ[1];
        p->eyerot[2] = 0.0f;
        p->eyerot[3] = 1.0f;
    } else {
        p->eyerot[0] = (p->eyerot[0] * 5.0f + targ[0]) / 6.0f;
        p->eyerot[1] = (p->eyerot[1] * 5.0f + targ[1]) / 6.0f;
        p->eyerot[2] = 0.0f;
        p->eyerot[3] = 1.0f;
    }
}

/* The function of an object of a scene's table that is a view point (OBJ(SEARCH) in scene_obj_data_*.c): it offers itself in every frame, if the
   level of the game and the event flags allow it. f1: its priority; f2: the levels, a bit for each (1 << ACTION_LEVEL_...), 0 or 0xf for all; vx,
   vy, vz: what to look at if it is not the place itself. */
// PC 0x00534470
void PlayerViewPointObj(sfObj *obj)
{
    GameObjSearchData *w = GameObjGetWorkSearch(obj);
    sgVec4 pos;
    sgVec4 v_point;

    if (w->f2 != 0 && w->f2 != 0xf) {
        switch (gamew.level) {
        case ACTION_LEVEL_BEGINNER:             /* does not occur: GameSetGameLevel never sets it */
            if (!(w->f2 & (1 << ACTION_LEVEL_BEGINNER))) return;
            break;
        case ACTION_LEVEL_EASY:
            if (!(w->f2 & (1 << ACTION_LEVEL_EASY))) return;
            break;
        default:
            if (!(w->f2 & (1 << ACTION_LEVEL_NORMAL))) return;
            break;
        case ACTION_LEVEL_HARD:
            if (!(w->f2 & (1 << ACTION_LEVEL_HARD))) return;
            break;
        }
    }
    if (w->flagcheck && !EVENT_FLAG_CHECK(w->flagcheck)) return;
    if (w->flagoffcheck && EVENT_FLAG_CHECK(w->flagoffcheck)) return;
    pos[0] = w->x;
    pos[1] = w->y;
    pos[2] = w->z;
    pos[3] = 0.0f;
    if (w->vx == 0.0f && w->vy == 0.0f && w->vz == 0.0f) {
        sgVectorCopy(v_point, pos);
    } else {
        v_point[0] = w->vx;
        v_point[1] = w->vy;
        v_point[2] = w->vz;
        v_point[3] = 0.0f;
    }
    PlayerViewPointSetTarget(pos, v_point, w->f1);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
