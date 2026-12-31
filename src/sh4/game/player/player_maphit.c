/* sh4/game/player/player_maphit.c: Henry against the walls. He is a ball at hip height; a step that would put it into a wall is bent along the
   wall or taken back, and a step to a place without a floor is taken back too. */
#include "player.h"

typedef struct _BackPolWork {                   /* a wall that the ball is in; a list, by how deep */
    sgPlane plane;                              /* 00 */
    sgPolygon *pol;                             /* 10 */
    float dist;                                 /* 14 how deep the ball is in it */
    struct _BackPolWork *next;                  /* 18 */
} _BackPolWork;                                 /* 1c bytes */
#define BACK_POL_MAX 32

static __inline void make_sphere(sgSphere *sph, float *pos)
{
    sph->radius = 70.0f;
    sph->center[0] = pos[0];
    sph->center[2] = pos[2];
    sph->center[1] = pos[1] - 72.0f;
}

/* pos_r becomes the place on the floor at pos_n, or pos_l if there is none. mode is always 0: a floor up to 100 higher or lower will do; with
   another mode only up to 20 */
// PC 0x005333c0
static void move_check(float *pos_l, float *pos_n, float *pos_r, int mode)
{
    __declspec(align(16)) sgLine line;
    int hit;
    sgVec4 pos_tmp;
    __declspec(align(16)) sgPlane plane;
    int res;

    line.start[0] = pos_n[0];
    line.start[2] = pos_n[2];
    line.end[0] = pos_n[0];
    line.end[2] = pos_n[2];
    if (mode == 0) {
        line.start[1] = pos_n[1] - 100.0f;
        line.end[1] = pos_n[1] + 100.0f;
    } else {
        line.start[1] = pos_n[1] - 20.0f;
        line.end[1] = pos_n[1] + 20.0f;
    }
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) {
        res = sgLineIntersectPlane(&line, &plane, pos_tmp);
        if (res) sgVectorCopy(pos_r, pos_tmp);
        else sgVectorCopy(pos_r, pos_l);
    } else {
        sgVectorCopy(pos_r, pos_l);
    }
}

/* takes the ball out of the num walls that the last test found, the shallowest first */
// PC 0x005334a0
static void slip_out_all(sgSphere *s, int num)
{
    int i;
    int n;
    sgVec4 vec;
    float dist;
    _BackPolWork bp[BACK_POL_MAX];
    _BackPolWork bp_start;
    _BackPolWork *bp_tree;

    bp_start.next = 0;
    bp_start.dist = 0.0f;
    for (i = 0; i < num; i++) {
        bp[i].pol = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(bp[i].pol, &bp[i].plane);
        dist = sgPlaneDistance(&bp[i].plane, s->center);
        bp[i].dist = s->radius - dist;
        bp[i].next = 0;
        bp_tree = &bp_start;
        for (n = 0; n < i; n++) {
            if (!bp_tree->next) break;
            if (bp_tree->next->dist > bp[i].dist) break;
            bp_tree = bp_tree->next;
        }
        bp[i].next = bp_tree->next;
        bp_tree->next = &bp[i];
    }
    if (!bp_start.next) return;
    bp_tree = bp_start.next;
    for (i = 0; i < num; i++) {
        if (!bp_tree) break;
        if (sgPolygonCollideSphere(bp_tree->pol, s)) {
            dist = sgPlaneDistance(&bp_tree->plane, s->center);
            vec[0] = bp_tree->plane.abcd[0];
            vec[1] = bp_tree->plane.abcd[1];
            vec[2] = bp_tree->plane.abcd[2];
            sgVector3Scale(vec, vec, s->radius - dist);
            sgVector3Add(s->center, s->center, vec);
        }
        bp_tree = bp_tree->next;
    }
}

/* the same, but only out of upright walls whose front he is at */
// PC 0x00533660
static void slip_out_all2(sgSphere *s, int num)
{
    int i;
    int n;
    sgVec4 vec;
    float dist;
    _BackPolWork bp[BACK_POL_MAX];
    _BackPolWork bp_start;
    _BackPolWork *bp_tree;

    bp_start.next = 0;
    bp_start.dist = 0.0f;
    for (i = 0; i < num; i++) {
        bp[i].pol = sfMaphitTestResultPolygon(i);
        sgPolygonGetPlane(bp[i].pol, &bp[i].plane);
        dist = sgPlaneDistance(&bp[i].plane, s->center);
        if (dist < 0.0f) continue;
        bp[i].dist = s->radius - dist;
        bp[i].next = 0;
        if (sgMathAbsF(bp[i].plane.abcd[1]) > 0.1f) continue;
        bp_tree = &bp_start;
        for (n = 0; n < i; n++) {
            if (!bp_tree->next) break;
            if (bp_tree->next->dist > bp[i].dist) break;
            bp_tree = bp_tree->next;
        }
        bp[i].next = bp_tree->next;
        bp_tree->next = &bp[i];
    }
    if (!bp_start.next) return;
    bp_tree = bp_start.next;
    for (i = 0; i < num; i++) {
        if (!bp_tree) break;
        if (sgPolygonCollideSphere(bp_tree->pol, s)) {
            dist = sgPlaneDistance(&bp_tree->plane, s->center);
            if (!(dist < 0.0f)) {
                vec[0] = bp_tree->plane.abcd[0];
                vec[1] = bp_tree->plane.abcd[1];
                vec[2] = bp_tree->plane.abcd[2];
                sgVector3Scale(vec, vec, s->radius - dist);
                sgVector3Add(s->center, s->center, vec);
            }
        }
        bp_tree = bp_tree->next;
    }
}

/* a wall that moves (a door, a turning floor) pushes him */
// PC 0x005338a0
void PlayerMaphitFromMoves(void)
{
    sgVec4 pos_l, pos_n, pos_r;
    __declspec(align(16)) sgSphere sph;
    int num;

    sgVectorCopy(pos_l, playerw[0].pos);
    sph.center[0] = pos_l[0];
    sph.center[2] = pos_l[2];
    sph.radius = 80.0f;
    sph.center[1] = pos_l[1] - 82.0f;
    sfMaphitTestResultClear();
    sfMaphitMovesTestSphere(&sph);
    num = sfMaphitTestResultNPolygons();
    if (num > 0 && num < BACK_POL_MAX) {
        slip_out_all2(&sph, num);
        sfMaphitTestResultClear();
        num = sfMaphitTestSphere(&sph);
        if (num > 0 && num < BACK_POL_MAX) slip_out_all2(&sph, num);
    }
    sgVectorCopy(pos_n, sph.center);
    pos_n[1] = playerw[0].pos[1];
    move_check(pos_l, pos_n, pos_r, 0);
    if (sgMathAbsF(playerw[0].pos[1] - pos_r[1]) < 1.0f) {
        playerw[0].pos[0] = pos_r[0];
        playerw[0].pos[1] = pos_r[1];
        playerw[0].pos[2] = pos_r[2];
    }
}

/* from pos_l he wants to go to pos_n; pos_r is where he comes to. pos_n is changed too */
// PC 0x005339d0
void PlayerMaphitSetPos(float *pos_l, float *pos_n, float *pos_r)
{
    sgVec4 pos_bak;
    sgVec4 pos_l_bak;
    __declspec(align(16)) sgSphere sph;
    int hit;
    int num;

    sgVectorCopy(pos_bak, pos_n);
    sgVectorCopy(pos_l_bak, pos_l);
    make_sphere(&sph, pos_n);
    hit = sfMaphitTestSphere(&sph);
    if (!hit) {                                 /* nothing in the way */
        move_check(pos_l_bak, pos_n, pos_r, 0);
        return;
    }
    make_sphere(&sph, pos_n);
    sph.center[1] -= 98.0f;
    hit = sfMaphitTestSphere(&sph);
    if (!hit) {                                 /* only something low: a step, a slope */
        __declspec(align(16)) sgLine line;
        __declspec(align(16)) sgPlane plane;
        int res;
        line.start[0] = pos_n[0];
        line.start[1] = pos_n[1] - 100.0f;
        line.start[2] = pos_n[2];
        line.end[0] = pos_n[0];
        line.end[1] = pos_n[1] + 100.0f;
        line.end[2] = pos_n[2];
        hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
        if (!hit) {
            sgVectorCopy(pos_r, pos_l_bak);
            return;
        }
        res = sgLineIntersectPlane(&line, &plane, pos_n);
        if (res) {
            sgQuatCopy(pos_r, pos_n);           /* sgVectorCopy would do the same, but this one is a call in the game */
            return;
        }
        sgVectorCopy(pos_r, pos_l_bak);
        return;
    }
    {                                           /* a wall: along it */
        sgVec4 pos_z;
        sgVectorCopy(pos_z, pos_l_bak);
        pos_z[1] -= 170.0f;
        sph.radius += 0.001f;
        sfMaphitSphereSlipOffFromLastPosition(&sph, pos_z);
    }
    sgVectorCopy(pos_n, sph.center);
    pos_n[1] = pos_l_bak[1];
    sph.radius = 70.0f;
    sgVectorCopy(sph.center, pos_n);
    sph.center[1] = pos_n[1] - 170.0f;
    hit = sfMaphitTestSphere(&sph);
    if (!hit) {                                 /* but not farther than he wanted to go */
        float len_p = (pos_bak[0] - pos_l_bak[0]) * (pos_bak[0] - pos_l_bak[0]) + (pos_bak[2] - pos_l_bak[2]) * (pos_bak[2] - pos_l_bak[2]);
        float len_n = (sph.center[0] - pos_l_bak[0]) * (sph.center[0] - pos_l_bak[0]) + (sph.center[2] - pos_l_bak[2]) * (sph.center[2] - pos_l_bak[2]);
        if (len_n > len_p) hit = 1;
    }
    if (gamew.stage == GAME_STAGE_BUILDING && gamew.scene == SCENE_BD07_PINNED_GHOST) hit = 0;
    if (!hit) {
        move_check(pos_l_bak, pos_n, pos_r, 0);
        return;
    }
    make_sphere(&sph, pos_bak);                 /* a corner: out of all the walls there are */
    sph.center[1] -= 98.0f;
    num = sfMaphitTestSphere(&sph);
    if (num && num < BACK_POL_MAX) {
        slip_out_all(&sph, num);
        sgVectorCopy(pos_n, sph.center);
        pos_n[1] += 170.0f;
        sph.radius = 69.999f;
        sgVectorCopy(sph.center, pos_n);
        sph.center[1] = pos_n[1] - 170.0f;
        hit = sfMaphitTestSphere(&sph);
        if (!hit) {
            float len_p, len_n;
            float mult;
            if (gamew.stage == GAME_STAGE_HOME || gamew.stage == GAME_STAGE_PAST_HOME) {
                if (gamew.scene == SCENE_IE01_STAIRCASE) mult = 1.0f;           /* the same number in both stages */
                else mult = 1.2f;
            } else {
                mult = 1.4f;
            }
            len_p = mult * sgMathSqrtF((pos_bak[0] - pos_l_bak[0]) * (pos_bak[0] - pos_l_bak[0]) + (pos_bak[2] - pos_l_bak[2]) * (pos_bak[2] - pos_l_bak[2]));
            len_n = sgMathSqrtF((sph.center[0] - pos_l_bak[0]) * (sph.center[0] - pos_l_bak[0]) + (sph.center[2] - pos_l_bak[2]) * (sph.center[2] - pos_l_bak[2]));
            if (len_n > len_p) {
                /* BUG (original), it seems: so a way that is too long is accepted everywhere in the building and in scene 1 of every stage, and the
                   1.0 above for scene 1 of the apartment house never counts */
                if (gamew.stage != GAME_STAGE_BUILDING && gamew.scene != 1) hit = 1;
            }
        }
        if (!hit) move_check(pos_l_bak, pos_n, pos_r, 0);
        else sgVectorCopy(pos_r, pos_l_bak);
    } else {
        sgVectorCopy(pos_r, pos_l_bak);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
