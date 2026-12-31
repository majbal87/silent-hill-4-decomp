/* sh4/game/eileen/eil_move.c: moves Eileen, and Cynthia too: over the ground, along walls, up and down stairs, and finds her a place to stand.

   The actions of eileen.c only say where to (move_dir) and how fast (speed). EileenMove takes that step once a frame and keeps it possible: a ball
   that floats above her feet (EileenWork.ball) bumps into the walls in her place, she stops before deep drops, and her height comes from the ground
   around her. Afterwards hurdle_status says whether she got on; EileenThink_HurdleAvoid reads it in the next frame. The escalator of
   the subway carries her through EilMoveAddtional.

   Before EileenMove stand the questions about the map: where can she stand, is there a wall, on which side is room? eileen.c and eil_path.c ask
   them too. y points down: the higher the ground, the smaller y. */
#include "eileen.h"
#include "sg_interp.h"

#define NO_HEIGHT (-400000.0f)                  /* there is no ground: 2 km above everything */
#define VALID_HEIGHT_MIN (-380000.0f)           /* a height must be greater than this to count */
#define BALL_FLOAT METER(0.05f)                 /* between the ball and the ground */
#define BALL_RADIUS METER(0.4f)
#define HEIGHTS_SIDE 4                          /* CheckHeights looks at 4 by 4 points */

/* From the ball to her feet, and back. The last two do the same. */
static void BallToPos(EileenWork *eil, float *p)
{
    sgVectorCopy(p, eil->ball.center);
    p[1] += eil->ball.radius + BALL_FLOAT;
}

static void BallUpdate(EileenWork *eil, float *p)
{
    sgVectorCopy(eil->ball.center, p);
    eil->ball.center[1] -= eil->ball.radius + BALL_FLOAT;
}

static void BallFix(EileenWork *eil, float *p)
{
    sgVectorCopy(eil->ball.center, p);
    eil->ball.center[1] -= eil->ball.radius + BALL_FLOAT;
}

/* ---------------------------------------------------------------- where can she stand? */

/* The next four look for a place near `current` where she can stand, and write it to sc. They return 0 if there is none. Both may be the same
   vector. */

/* A point inside something solid is brought out to the nearest side, up to 10 m away, and 5 cm further. One that is not inside stays as it is. */
// PC 0x0043fe60
static int SlipOffWallSide(float *sc, float *current)
{
    static sgVec4 side_candicates[4] = {
        { -2000.0f, 0.0f, 0.0f, 0.0f }, { 2000.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -2000.0f, 0.0f }, { 0.0f, 0.0f, 2000.0f, 0.0f }
    };
    __declspec(align(16)) sgLine line;
    sgVec4 v;
    int i, candicate;
    float length[4];
    __declspec(align(16)) sgPlane planes[4];

    sgVectorCopy(sc, current);
    if (!sfMaphitBSPTestPoint(sc)) return 1;

    /* length: how far it is to the way out, 0 to 1 of the 10 m; above 1: there is none on this side */
    sgVectorCopy(line.start, sc);
    for (i = 0; i < 4; i++) {
        sgVector3Add(line.end, sc, side_candicates[i]);
        if (sfMaphitHybTestLineBackHitPlane(&line, &planes[i])) {
            sgLineIntersectPlaneRatio(&line, &planes[i], &length[i]);
        } else {
            length[i] = 10.0f;
        }
    }
    candicate = 0;
    for (i = 1; i < 4; i++) {
        if (length[i] < length[candicate]) candicate = i;
    }

    if (length[candicate] < 1.0f) {
        sgVector3Add(line.end, sc, side_candicates[candicate]);
        sgVector3Lerp(line.end, line.start, line.end, length[candicate]);
        sgVector3Scale(v, planes[candicate].abcd, METER(0.05f));
        sgVector3Add(sc, line.end, v);
        return 1;
    }
    return 0;
}

/* The ground: from half a meter above the point to 3 m below it; if there is none, from half a meter below to 2 m above. */
// PC 0x00440020
static int GetStandPositionUpDown(float *sc, float *current)
{
    static sgVec4 candicates[2] = { { 0.0f, 600.0f, 0.0f, 0.0f }, { 0.0f, -400.0f, 0.0f, 0.0f } };
    __declspec(align(16)) sgLine line;
    sgVec4 offset;
    __declspec(align(16)) sgPlane plane;

    sgVectorCopy(sc, current);
    sgVector3Scale(offset, sg_vector_unit_y, METER(0.5f));
    sgVector3Sub(line.start, current, offset);
    sgVector3Add(line.end, current, candicates[0]);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) {
        sgLineIntersectPlane(&line, &plane, sc);
        return 1;
    }

    sgVector3Add(line.start, current, offset);
    sgVector3Add(line.end, current, candicates[1]);
    if (sfMaphitHybTestLineBackHitPlane(&line, &plane)) {
        sgLineIntersectPlane(&line, &plane, sc);
        return 1;
    }
    return 0;
}

/* The same, but only half a meter down or up. */
// PC 0x00440170
static int GetStandPositionUpDownClose(float *sc, float *current)
{
    static sgVec4 candicates[2] = { { 0.0f, 100.0f, 0.0f, 0.0f }, { 0.0f, -100.0f, 0.0f, 0.0f } };
    __declspec(align(16)) sgLine line;
    sgVec4 offset;
    __declspec(align(16)) sgPlane plane;

    sgVectorCopy(sc, current);
    sgVector3Scale(offset, sg_vector_unit_y, METER(0.5f));
    sgVector3Sub(line.start, current, offset);
    sgVector3Add(line.end, current, candicates[0]);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) {
        sgLineIntersectPlane(&line, &plane, sc);
        return 1;
    }

    sgVector3Add(line.start, current, offset);
    sgVector3Add(line.end, current, candicates[1]);
    if (sfMaphitHybTestLineBackHitPlane(&line, &plane)) {
        sgLineIntersectPlane(&line, &plane, sc);
        return 1;
    }
    return 0;
}

/* All of them: the ground close by; else out of what is solid, and then the ground there. */
// PC 0x004402c0
int GetStandPosition(float *sc, float *current)
{
    if (GetStandPositionUpDownClose(sc, current)) return 1;
    if (!SlipOffWallSide(sc, current)) return 0;
    if (GetStandPositionUpDown(sc, sc)) return 1;
    return 0;
}

/* ---------------------------------------------------------------- walls and room */

/* Returns 1 if a wall stands between her and target_, half a meter above the ground. Two lines are tested, one in the middle and one 25 cm to the
   right of it. The left is not tested: the loop ends before it. */
// PC 0x00440300
int EilCheckHurdle(EileenWork *eil, float *target_)
{
    sgVec4 eil_pos;
    __declspec(align(16)) sgLine line;
    __declspec(align(16)) sgPlane plane;
    sgVec4 target, v, dh;
    float r;
    int i;

    EilGetPos(eil, eil_pos);
    eil_pos[1] -= METER(0.5f);
    sgVectorCopy(target, target_);
    target[1] -= METER(0.5f);
    sgVector3Sub(v, target, eil_pos);
    sgVector3Cross(v, v, sg_vector_unit_y);
    sgVector3Normalize(dh, v);
    for (i = 0, r = -METER(0.25f); i < 2; i++, r += METER(0.25f)) {
        sgVector3Scale(v, dh, r);
        sgVector3Add(line.start, eil_pos, v);
        sgVector3Add(line.end, target, v);
        if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) return 1;
    }
    return 0;
}

/* On which side of her is more room, up to 2 m? Returns EIL_SIDE_RIGHT, EIL_SIDE_LEFT also if they are the same, and EIL_SIDE_NONE if there is
   less than 10 cm on both. */
// PC 0x004404a0
int EilCheckSide(EileenWork *eil)
{
    __declspec(align(16)) sgLine line;
    float left, right;
    sgVec4 side, v;
    __declspec(align(16)) sgPlane plane;

    EilGetPos(eil, line.start);
    line.start[1] -= METER(0.5f);
    sgVector3Cross(side, eil->body_dir, sg_vector_unit_y);
    sgVector3Normalize(side, side);             /* to her left */

    sgVector3Scale(v, side, METER(2.0f));
    sgVector3Add(line.end, line.start, v);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) sgLineIntersectPlaneRatio(&line, &plane, &left);
    else left = 1.0f;

    sgVector3Scale(v, side, -METER(2.0f));
    sgVector3Add(line.end, line.start, v);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) sgLineIntersectPlaneRatio(&line, &plane, &right);
    else right = 1.0f;

    if (left < 0.05f && right < 0.05f) return EIL_SIDE_NONE;
    if (left < right) return EIL_SIDE_RIGHT;
    return EIL_SIDE_LEFT;
}

/* Is the way ahead free for the next 80 cm, 30 cm to the right and to the left of her? Returns an EIL_SIDE_...: on
   which of the two it is. */
// PC 0x00440690
int EilCheckFrontSide(EileenWork *eil)
{
    __declspec(align(16)) sgLine line;
    sgVec4 center, side, v;
    __declspec(align(16)) sgPlane plane;
    int left_ok = 0, right_ok = 0;

    EilGetPos(eil, center);
    center[1] -= METER(0.4f);
    sgVector3Cross(side, eil->body_dir, sg_vector_unit_y);
    sgVector3Normalize(side, side);

    sgVector3Scale(v, side, METER(0.3f));
    sgVector3Add(line.start, center, v);
    sgVector3Normalize(v, eil->body_dir);
    sgVector3Scale(v, v, METER(0.8f));
    sgVector3Add(line.end, line.start, v);
    if (!sfMaphitHybTestLineFrontHitPlane(&line, &plane)) left_ok = 1;

    sgVector3Scale(v, side, -METER(0.3f));
    sgVector3Add(line.start, center, v);
    sgVector3Normalize(v, eil->body_dir);
    sgVector3Scale(v, v, METER(0.8f));
    sgVector3Add(line.end, line.start, v);
    if (!sfMaphitHybTestLineFrontHitPlane(&line, &plane)) right_ok = 1;

    if (!left_ok && !right_ok) return EIL_SIDE_NONE;
    if (left_ok && right_ok) return EIL_SIDE_BOTH;
    if (right_ok) return EIL_SIDE_RIGHT;
    return EIL_SIDE_LEFT;
}

/* The same behind her. */
// PC 0x00440900
int EilCheckBackSide(EileenWork *eil)
{
    __declspec(align(16)) sgLine line;
    sgVec4 center, side, v;
    __declspec(align(16)) sgPlane plane;
    int left_ok = 0, right_ok = 0;

    EilGetPos(eil, center);
    center[1] -= METER(0.4f);
    sgVector3Cross(side, eil->body_dir, sg_vector_unit_y);
    sgVector3Normalize(side, side);

    sgVector3Scale(v, side, METER(0.3f));
    sgVector3Add(line.start, center, v);
    sgVector3Normalize(v, eil->body_dir);
    sgVector3Scale(v, v, -METER(0.8f));
    sgVector3Add(line.end, line.start, v);
    if (!sfMaphitHybTestLineFrontHitPlane(&line, &plane)) left_ok = 1;

    sgVector3Scale(v, side, -METER(0.3f));
    sgVector3Add(line.start, center, v);
    sgVector3Normalize(v, eil->body_dir);
    sgVector3Scale(v, v, -METER(0.8f));
    sgVector3Add(line.end, line.start, v);
    if (!sfMaphitHybTestLineFrontHitPlane(&line, &plane)) right_ok = 1;

    if (!left_ok && !right_ok) return EIL_SIDE_NONE;
    if (left_ok && right_ok) return EIL_SIDE_BOTH;
    if (right_ok) return EIL_SIDE_RIGHT;
    return EIL_SIDE_LEFT;
}

/* ---------------------------------------------------------------- the ground */

/* These three look at the ground from 1 m above pos to 1.5 m below it. This one returns its polygon, or 0. */
// PC 0x00440b70
static sgPolygon *CheckGroundPolygon(float *pos)
{
    __declspec(align(16)) sgLine line;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= METER(1.0f);
    line.end[1] += METER(1.5f);
    return sfMaphitHybTestLineFrontHit(&line);
}

/* Returns the ground's height (its y), or NO_HEIGHT if there is none or if it is as steep as a wall. */
// PC 0x00440bd0
float CheckPointHeight(float *pos)
{
    __declspec(align(16)) sgLine line;
    __declspec(align(16)) sgPlane plane;
    int hit;
    float cost;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= METER(1.0f);
    line.end[1] += METER(1.5f);
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (!hit) return NO_HEIGHT;
    cost = sgVector3Dot(plane.abcd, sg_vector_unit_y);
    cost = sgMathAbsF(cost);
    if (cost < 0.01f) return NO_HEIGHT;
    sgLineIntersectPlane(&line, &plane, line.end);
    return line.end[1];
}

/* The same, and gives the plane it lies in. */
// PC 0x00440ca0
float CheckPointSlope(float *pos, sgPlane *plane)
{
    __declspec(align(16)) sgLine line;
    int hit;
    float cost;

    sgVectorCopy(line.start, pos);
    sgVectorCopy(line.end, pos);
    line.start[1] -= METER(1.0f);
    line.end[1] += METER(1.5f);
    hit = sfMaphitHybTestLineFrontHitPlane(&line, plane);
    if (!hit) return NO_HEIGHT;
    cost = sgVector3Dot(plane->abcd, sg_vector_unit_y);
    cost = sgMathAbsF(cost);
    if (cost < 0.01f) return NO_HEIGHT;
    sgLineIntersectPlane(&line, plane, line.end);
    return line.end[1];
}

/* ORDER: it has to stand here, though only StairsMove calls it */
static __inline int height_is_valid(float h) { return h > VALID_HEIGHT_MIN; }

/* Writes the ground's height at 16 points, in a square of 0.8 m around stand_pos, to heights. One that is more than half a meter above or below
   base_height does not count (NO_HEIGHT). In scene 40 of the water prison all 16 are the height at stand_pos itself; why is not known. */
// PC 0x00440d70
static void CheckHeights(EileenWork *eil, float *stand_pos, float base_height, float *heights)
{
    int xi, zi;
    float h;
    sgVec4 dv;

    if (eil->stage_no == GAME_STAGE_WATER && eil->scene_no == SCENE_MZ40_FAT) {
        h = CheckPointHeight(stand_pos);
        if (sgMathAbsF(h - base_height) > METER(0.5f)) h = NO_HEIGHT;
        for (xi = 0; xi < HEIGHTS_SIDE * HEIGHTS_SIDE; xi++) heights[xi] = h;
        return;
    }
    for (xi = 0; xi < HEIGHTS_SIDE; xi++) {
        for (zi = 0; zi < HEIGHTS_SIDE; zi++) {
            sgVectorCopy(dv, sg_vector_unit_w);
            dv[0] = METER(0.8f) / 3.0f * (float)xi - METER(0.4f);
            dv[2] = METER(0.8f) / 3.0f * (float)zi - METER(0.4f);
            sgVector3Add(dv, stand_pos, dv);
            h = CheckPointHeight(dv);
            if (sgMathAbsF(h - base_height) > METER(0.5f)) h = NO_HEIGHT;
            heights[xi * HEIGHTS_SIDE + zi] = h;
        }
    }
}

/* The y of the highest ground, so the smallest; 400000 if none of the heights counts. */
// PC 0x00440ea0
static float MaxHeight(float *heights, int n_heights)
{
    float h = 400000.0f;
    int i;

    for (i = 0; i < n_heights; i++) {
        if (heights[i] > VALID_HEIGHT_MIN) {
            if (heights[i] < h) h = heights[i];
        }
    }
    return h;
}

/* The y of the lowest ground, or NO_HEIGHT. */
// PC 0x00440f80
static float MinHeight(float *heights, int n_heights)
{
    float h = NO_HEIGHT;
    int i;

    for (i = 0; i < n_heights; i++) {
        if (heights[i] > VALID_HEIGHT_MIN) {
            if (heights[i] > h) h = heights[i];
        }
    }
    return h;
}

/* The average of the heights that count; 0 if none does. */
// PC 0x00441060
static float AverageHeight(float *heights, int n_heights)
{
    float ah = 0.0f;
    int count = 0;
    int i;

    for (i = 0; i < n_heights; i++) {
        if (heights[i] > VALID_HEIGHT_MIN) {
            ah += heights[i];
            count++;
        }
    }
    if (count) ah /= (float)count;
    return ah;
}

/* ---------------------------------------------------------------- the step of a frame */

/* "Cliff": if the ground at the front edge of the ball is more than half a meter below her, or if there is none for 10 m, the ball goes back to where
   it was. Returns the wall before her, or 0; nobody uses that. */
// PC 0x00441120
static sgPolygon *CheckCriff(EileenWork *eil, float *last_pos)
{
    __declspec(align(16)) sgLine line;
    sgVec4 v;
    sgPolygon *wall_poly;
    __declspec(align(16)) sgPlane plane;
    float dy;

    /* to the ball's front edge, or to the wall before it. Walls that can be shot through do not count here ... */
    sgVectorCopy(line.start, eil->ball_last);
    sgVectorCopy(line.end, eil->ball.center);
    sgVector3Scale(v, eil->move_dir, eil->ball.radius);
    sgVector3Add(line.end, line.end, v);
    sfMaphitCutLineWithSpec(&line, &line, 0.0f);
    /* ... but here they do */
    wall_poly = sfMaphitHybTestLineFrontHit(&line);
    if (wall_poly) {
        sgPolygonGetPlane(wall_poly, &plane);
        sgLineIntersectPlane(&line, &plane, line.end);
    }

    /* the ground there */
    sgVectorCopy(line.start, line.end);
    line.start[1] -= METER(1.0f);
    line.end[1] += METER(10.0f);
    if (sfMaphitHybTestLineFrontHitPlane(&line, &plane)) sgLineIntersectPlane(&line, &plane, line.end);
    dy = line.end[1] - last_pos[1];
    if (dy > METER(0.5f)) {
        sgVectorCopy(eil->ball.center, eil->ball_last);
        return wall_poly;
    }
    return wall_poly;
}

/* Keeps the ball out of the walls and gives it the height of the ground: at once where that is even; on stairs and slopes along a curve, and by not
   more than 4 cm a frame. "Even" means: under the ball, now and in the last frame, no more than 20 cm between the highest and the lowest point. */
// PC 0x004412b0
static void StairsMove(EileenWork *eil)
{
    float *heights = (float *)pc_scratchpad2;
    float max_h, min_h, h, base_h, dh;
    sgVec4 v, new_pos, next_pos;
    float next_h;
    __declspec(align(16)) sgVectorCardinalKey p0, p1, p2;
    float r, u;

    base_h = eil->last_pos[1];
    CheckHeights(eil, eil->ball.center, base_h, heights);
    max_h = MaxHeight(heights, 16);
    /* BUG (original): meant to keep her where she was if there is no ground, but never true: MaxHeight returns 400000 then, not NO_HEIGHT. She goes
       on, and AverageHeight gives her the height 0. If that is far away EileenMove takes the step back; but where the ground was uneven she moves
       toward 0 by 4 cm a frame. Usually CheckCriff has stopped her before. */
    if (!height_is_valid(max_h)) {
        sgVectorCopy(eil->ball.center, eil->ball_last);
        return;
    }

    CheckHeights(eil, eil->ball_last, base_h, heights + 16);
    max_h = MaxHeight(heights, 32);
    min_h = MinHeight(heights, 32);
    if (min_h - max_h > METER(0.2f)) eil->slope_status = 1;
    else eil->slope_status = 0;

    /* onto the highest point, and there out of the walls */
    sgVectorCopy(v, eil->ball.center);
    v[1] = max_h;
    BallUpdate(eil, v);
    sgVectorCopy(v, eil->ball_last);
    v[1] = eil->ball.center[1];
    sfMaphitSphereSlipOffFromLastPosition(&eil->ball, v);

    /* the ground where it is now: the average */
    CheckHeights(eil, eil->ball.center, base_h, heights);
    h = AverageHeight(heights, 16);
    sgVectorCopy(v, eil->ball.center);
    v[1] = h;
    if (!eil->slope_status) {
        BallUpdate(eil, v);
        return;
    }

    /* Uphill or downhill: a curve through the last place, the new one, and the one that comes next if she goes on like this. She goes along it as far
       as her speed allows. */
    dh = h - eil->last_pos[1];
    if (sgMathAbsF(dh) > METER(0.02f)) {
        sgVectorCopy(new_pos, v);
        sgVector3Sub(v, new_pos, eil->last_pos);
        sgVector3Add(next_pos, new_pos, v);
        next_h = CheckPointHeight(next_pos);
        dh = next_h - h;
        if (sgMathAbsF(dh) < METER(0.7f)) {
            next_pos[1] = next_h;
            sgVector3Sub(v, new_pos, eil->last_pos);
            r = sgVector3Length(v);
            u = eil->speed / r;
            sgVectorCopy(p0.p, eil->last_pos);
            sgVectorCopy(p1.p, new_pos);
            sgVectorCopy(p2.p, next_pos);
            sgVector3Sub(p0.Tsd, p1.p, p0.p);
            sgVector3Scale(p0.Tsd, p0.Tsd, 0.25f);
            sgVector3Sub(p1.Tsd, p2.p, p0.p);
            sgVector3Scale(p1.Tsd, p1.Tsd, 0.25f);
            sgVector3Sub(p2.Tsd, p2.p, p1.p);
            sgVector3Scale(p2.Tsd, p2.Tsd, 0.25f);
            sgInterpVectorCardinal(v, &p0, &p1, u);
        }
    }

    dh = v[1] - eil->last_pos[1];
    dh = sgMathClampF(dh, -8.0f, 8.0f);
    v[1] = dh + eil->last_pos[1];
    BallUpdate(eil, v);
}

/* Puts her on the ground when her object is made: with_henry 1: 80 cm from Henry, behind him to his right; 0: where her character already is. If she
   cannot stand there, 10 cm behind Henry. Always returns 1. */
// PC 0x004416c0
int EilMoveInit(EileenWork *eil, int with_henry)
{
    static sgVec4 fr22_init_pos = { -120.0f, -646.0f, -713.0f, 0.0f };        /* forest, scene 22, when coming from 23 */
    sgVec4 pl_pos, pl_rot, q, v;
    sfCharacter *chara;
    sgVec4 d;

    eil->ball.radius = BALL_RADIUS;
    chara = eil->chara;
    sgVectorCopy(pl_pos, player_ext_info[0].pos);
    sgVectorCopy(pl_rot, player_ext_info[0].rot);
    if (with_henry) {
        sgQuatFromAxisAngle(q, sg_vector_unit_y, RAD(135.0f));
        sgQuatMul(q, q, pl_rot);
        sgQuatMulVector(v, q, sg_vector_unit_z);
        sgVector3Scale(v, v, METER(0.8f));
        sgVector3Add(v, pl_pos, v);
        if (gamew.stage == GAME_STAGE_FOREST && gamew.prev_scene == SCENE_FR23_BURNT_HOUSE && gamew.scene == 22) sgVectorCopy(v, fr22_init_pos);
        sfCharacterSetTrans(chara, v);
        sfCharacterSetRot(chara, pl_rot);
    }

    sfCharacterGetTrans(chara, v);
    if (!GetStandPosition(v, v)) {
        sgVector3Scale(d, sg_vector_unit_z, -METER(0.1f));
        sgQuatMulVector(d, pl_rot, d);
        sgVector3Add(v, pl_pos, d);
        GetStandPosition(v, v);
    }
    if (gamew.stage == GAME_STAGE_BUILDING && gamew.scene == SCENE_BD12_LIFTS) {
        if (v[1] > 0.0f) v[1] = 0.0f;           /* not below the height 0 */
    }

    BallUpdate(eil, v);
    sfMaphitSphereSlipOff2(&eil->ball);
    BallToPos(eil, v);
    sfCharacterSetTrans(chara, v);
    BallFix(eil, v);
    BallFix(eil, v);                            /* twice, without effect */

    sfCharacterGetRot(chara, q);
    sgQuatMulVector(eil->body_dir, q, sg_vector_unit_z);
    sgVectorCopy(eil->move_dir, eil->body_dir);
    sgVectorCopy(pl_pos, player_ext_info[0].pos);
    sgVector3Sub(v, pl_pos, sfCharacterTrans(chara));
    eil->distance_to_henry_last = eil->distance_to_henry = sgVector3Length(v);
    return 1;
}

/* Moves her by speed along move_dir, and by what EilMoveAddtional has added for this frame. While she is out_of_scene, on her way through scenes
   whose walls and ground are not loaded, she goes straight through everything. */
// PC 0x00441ae0
void EileenMove(EileenWork *eil)
{
    sfCharacter *chara = eil->chara;
    sgVec4 last_pos, new_pos, v, v_op, move_vector, q;
    float r, h_sp;

    sgVectorCopy(last_pos, sfCharacterTrans(chara));
    sgVector3Normalize(eil->move_dir, eil->move_dir);
    sgVector3Scale(move_vector, eil->move_dir, eil->speed);
    sgVector3Normalize(eil->op_move_dir, eil->op_move_dir);
    sgVector3Scale(v_op, eil->op_move_dir, eil->op_move_speed);
    if (eil->op_move_mode == EIL_OP_MOVE_INSTEAD) sgVectorCopy(move_vector, v_op);
    sgVector3Add(new_pos, last_pos, move_vector);

    BallUpdate(eil, new_pos);
    if (!eil->out_of_scene) {
        CheckCriff(eil, last_pos);
        StairsMove(eil);
    }
    BallToPos(eil, new_pos);
    if (eil->op_move_mode == EIL_OP_MOVE_ADD) {
        sgVector3Add(new_pos, new_pos, v_op);
        GetStandPositionUpDown(new_pos, new_pos);
    }

    /* a step of more than 11 cm is not taken at all; the way up or down counts half */
    sgVector3Sub(v, new_pos, eil->last_pos);
    v[1] *= 0.5f;
    r = sgVector3Length(v);
    if (r > 22.0f) sgVectorCopy(new_pos, eil->last_pos);
    sfCharacterSetTrans(chara, new_pos);
    BallFix(eil, new_pos);

    eil->ground_poly = CheckGroundPolygon(new_pos);
    if (sfMaphitPolygonIsNoLight(eil->ground_poly)) sfCharacterSetLightingOff(chara, 1);
    else sfCharacterSetLightingOff(chara, 0);

    /* has she got as far as she meant to? */
    eil->hurdle_status = EIL_HURDLE_NONE;
    if (sgMathAbsF(eil->speed) > 0.0001f) {
        sgVector3Sub(v, new_pos, last_pos);
        r = sgVector3Length(v);
        sgVectorCopy(v, move_vector);
        v[1] = 0.0f;
        h_sp = sgVector3Length(v);
        if (r < 0.4f * h_sp) eil->hurdle_status = EIL_HURDLE_SLOWED;
        if (r < 0.1f * h_sp) eil->hurdle_status = EIL_HURDLE_STOPPED;
    }
    sgVector3Scale(v, eil->move_dir, METER(0.5f));
    sgVector3Add(v, new_pos, v);
    eil->front_height = CheckPointHeight(v);

    /* she stands upright and faces body_dir */
    sgVectorCopy(v, eil->body_dir);
    v[1] = 0.0f;
    r = sgVector3Length(v);
    if (r > 0.001f) {
        sgVector3Normalize(v, v);
        sgVectorCopy(eil->body_dir, v);
        sgQuatFromVertices(q, sg_vector_unit_z, v);
        sfCharacterSetRot(chara, q);
    }
    eil->op_move_mode = EIL_OP_MOVE_NONE;
}

/* Adds a movement for this frame, speed units along dir. A second call in the same frame replaces the first. */
// PC 0x00441f60
void EilMoveAddtional(EileenWork *eil, float *dir, float speed)
{
    eil->op_move_mode = EIL_OP_MOVE_ADD;
    sgVectorCopy(eil->op_move_dir, dir);
    eil->op_move_speed = speed;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
