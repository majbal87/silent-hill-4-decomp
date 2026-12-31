/* sh4/game/enemy/ghost/en_ghost_common_control.c: how ghosts go into a wall, move about in it unseen, and come out of it again; and the ghosts that
   are in another scene, where they get up again and then come after the player (the whole way is told at the top of en_ghost.h). */
#include "en_ghost.h"
#include "gamemain.h"

typedef struct {                            /* EnemyObjCommonWork.work of a ghost that is in another scene */
    float hp;                               /* 0 */
    float down_timer;                       /* 4 seconds until it gets up */
    int type;                               /* 8 */
    int falling_direction;                  /* c */
} EnemyGhostCommonAnotherWork;

/* EnemyObjSubStep while EnemyGhostCommonThroughWall runs, after ENEMY_SUB_STEP_BEGIN */
#define WT_TO_WALL         1                /* goes to a place in front of a thick wall ... */
#define WT_TO_THIN_WALL    2                /* ... or of a thin one */
#define WT_APPROACH        3                /* the stain is there: it goes on to the wall itself */
#define WT_APPROACH_THIN   4
#define WT_ENTER           5                /* enter_anime runs: into the thick wall */
#define WT_ENTER_DEEPER    6                /* from the surface on inwards */
#define WT_THIN_ENTER      7                /* enter_anime runs: into the thin wall */
#define WT_THIN_LEAVE      8                /* it has passed the ghost point, and goes on until the animation is over */
/* ... while EnemyGhostCommonInWall runs */
#define IW_PREMOVE         1                /* follows the player slowly, until it finds a place to come out */
#define IW_TO_WALL         2                /* goes to it: a thick wall */
#define IW_TO_THIN_WALL    3
#define IW_APPEAR_AT_THIN  4                /* there it becomes solid (in_wall_appear) */
#define IW_TO_ROOM         5                /* a place in the room. This and the next never: no scene has such points */
#define IW_APPEAR_IN_ROOM  6
/* ... while EnemyGhostCommonAppearFromWall runs */
#define AW_READY           1                /* goes to its place behind the surface, not seen */
#define AW_READY2          2                /* the stain appears: it goes on to the surface */
#define AW_APPEAR          3                /* comes out, GHOST_ANIME_COMES_OUT ... */
#define AW_APPEAR_FLOAT    4                /* ... and from float_start_frame on it floats freely */
#define AW_APPEAR2         5                /* comes out, GHOST_ANIME_IN_PLACE */
#define AW_AFTER           6                /* it is out, and floats before the wall */

#define TARGET_IN_ROOM     3                /* choice_target returns this or a GHOST_WALL_... */

static EnemyGhostWallThroughParameter *wt_param;        /* 0xbe7830: these three hold the parameter of the function that is running */
static EnemyGhostInWallParameter *iw_param;             /* 0xbe782c */
static EnemyGhostAppearFromWallParameter *aw_param;     /* 0xbe7828 */

static int through_wall_init(sfObj *obj);
static int through_wall_to_wall(sfObj *obj);
static int through_wall_approach_wall(sfObj *obj);
static void through_wall_enter1(sfObj *obj);
static int through_wall_enter2(sfObj *obj);
static void through_wall_through1(sfObj *obj);
static int through_wall_through2(sfObj *obj);
static int move_and_rot1(sfObj *obj, float *target);
static void move_and_rot2(sfObj *obj, float *move, float *direction);
static void move_and_rot3(sfObj *obj);
static void in_wall_init(sfObj *obj);
static void in_wall_premove(sfObj *obj);
static int choice_target(sfObj *obj);
static int check_trap(sfObj *obj);
static int in_wall_to_target(sfObj *obj);
static int in_wall_appear(sfObj *obj);
static void appear_init(sfObj *obj);
static void appear_ready(sfObj *obj);
static void appear_ready2(sfObj *obj);
static void appear_appear(sfObj *obj);
static void appear_float(sfObj *obj);
static void appear_appear2(sfObj *obj);
static int appear_after(sfObj *obj);
static void appear_move(sfObj *obj);
static void EnemyGhostCommonAnotherControl(sfObj *obj);
static void EnemyGhostCommonAnotherShiftToNormal(sfObj *obj);

/* ---------------------------------------------------------------- through a wall. The way into a thick one: WT_TO_WALL, APPROACH, ENTER,
   ENTER_DEEPER; through a thin one: WT_TO_THIN_WALL, APPROACH_THIN, THIN_ENTER, THIN_LEAVE */
// XBOX 0x00089530 PC 0x00485e60
int EnemyGhostCommonThroughWall(sfObj *obj, EnemyGhostWallThroughParameter *pwp)
{
    int r = 0;

    /* through_wall_to_wall and through_wall_approach_wall return a GHOST_PATH_...: GHOST_PATH_NONE is handed on as GHOST_THROUGH_NO_WAY, the same
       number */
    wt_param = pwp;
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        r = through_wall_init(obj);
        if (r != GHOST_THROUGH_ON_WAY) break;
        /* fall through */
    case WT_TO_WALL:
    case WT_TO_THIN_WALL:
        r = through_wall_to_wall(obj);
        if (r != GHOST_THROUGH_NO_WAY) r = GHOST_THROUGH_ON_WAY;
        break;
    case WT_APPROACH:
    case WT_APPROACH_THIN:
        r = through_wall_approach_wall(obj);
        if (r != GHOST_THROUGH_NO_WAY) r = 0;
        break;
    case WT_ENTER:
        through_wall_enter1(obj);
        break;
    case WT_ENTER_DEEPER:
        r = through_wall_enter2(obj);
        break;
    case WT_THIN_ENTER:
        through_wall_through1(obj);
        break;
    case WT_THIN_LEAVE:
        r = through_wall_through2(obj);
        break;
    }
    return r;
}

// XBOX 0x00088000 PC 0x00484680
static int through_wall_init(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 nom;

    pos = EnemyObjCharaCenterPos(obj);
    switch (EnemyGhostCommonSearchEnterPoint(obj, epos, pos)) {
    case GHOST_WALL_NONE:
        return GHOST_THROUGH_NO_WAY;
    case GHOST_WALL_THICK:
        EnemyObjSetSubStep(obj, WT_TO_WALL);
        break;
    case GHOST_WALL_THIN:
        EnemyObjSetSubStep(obj, WT_TO_THIN_WALL);
        break;
    }
    EnemySearchPathReset(EnemyGhostCommonSearchWork(obj));
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    EnemyGhostCommonGetWallNormal(obj, nom);
    if (nom[1] < -0.70710677f) EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_INTOFLOOR);
    else if (nom[1] > 0.70710677f) EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_INTOCEILING);
    else EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_STAY);
    EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
    return GHOST_THROUGH_ON_WAY;
}

/* to a place 200 in front of the wall */
// XBOX 0x00088c20 PC 0x00485490
static int through_wall_to_wall(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 vec;

    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    EnemyGhostCommonGetWallNormal(obj, vec);
    sgVector3Scale(vec, vec, 200.0f);
    sgVector3Add(vec, epos, vec);
    if (EnemyMeasureTargetDistSq(epos, pos) < wt_param->stain_appear_range * wt_param->stain_appear_range) {
        switch (EnemyObjSubStep(obj)) {
        case WT_TO_WALL:
            EnemyGhostCommonStainAppear(obj, EN_STAIN_TYPE_NO_SPOTS);
            EnemyObjSetSubStep(obj, WT_APPROACH);
            break;
        case WT_TO_THIN_WALL:
            EnemyGhostCommonStainAppear(obj, EN_STAIN_TYPE_THIN_WALL);
            EnemyObjSetSubStep(obj, WT_APPROACH_THIN);
            break;
        }
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        EnemyGhostCommonSetHeightTarget(obj, epos[1]);
        EnemyObjSetCondition(obj, ENEMY_CONDITION_INVINCIBLE);
    }
    return move_and_rot1(obj, vec);
}

// XBOX 0x00088cf0 PC 0x00485590
static int through_wall_approach_wall(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 nom;

    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    if (EnemyMeasureTargetDistSq(epos, pos) < wt_param->through_range * wt_param->through_range) {
        EnemyGhostCommonGetWallNormal(obj, nom);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_CLOSE);
        if (nom[1] > -0.70710677f) EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL_IW);
        EnemyAnimeSet(obj, wt_param->enter_anime);
        EnemyGhostCommonWallSoundCall(obj, wt_param->enter_sound);
        switch (EnemyObjSubStep(obj)) {
        case WT_APPROACH:
            EnemyObjSetSubStep(obj, WT_ENTER);
            break;
        case WT_APPROACH_THIN:
            EnemyObjSetSubStep(obj, WT_THIN_ENTER);
            break;
        }
        EnemyGhostCommonResetHideTime(obj);
    }
    return move_and_rot1(obj, epos);
}

// XBOX 0x00088dc0 PC 0x00485670
static void through_wall_enter1(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 vec;
    sgVec4 vec2;

    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    sgVector3Sub(vec, epos, pos);
    sgVector3Normalize(vec, vec);
    EnemyGhostCommonGetWallNormal(obj, vec2);
    sgVector3Neg(vec2, vec2);
    move_and_rot2(obj, vec, vec2);
    if (EnemyMeasureTargetDistSq(epos, pos) < 20.0f * 20.0f || EnemyGhostCommonHideTime(obj) > 1.0f) {
        EnemyGhostCommonGetWallNormal(obj, vec);
        EnemyGhostCommonResetHeightTarget(obj, epos[1]);
        EnemyGhostCommonStainDisappear(obj);
        EnemyObjNextSubStep(obj);
    }
}

// XBOX 0x00088e80 PC 0x00485760
static int through_wall_enter2(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 vec;

    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    EnemyGhostCommonGetWallNormal(obj, vec);
    sgVector3Neg(vec, vec);
    move_and_rot2(obj, vec, vec);
    if (EnemyMeasureTargetDistSq(epos, pos) > wt_param->stain_disappear_range * wt_param->stain_disappear_range ||
        EnemyGhostCommonHideTime(obj) > 1.0f) {
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonEnterPointUnlock(obj);
        return GHOST_THROUGH_INSIDE;
    }
    return 0;
}

// XBOX 0x00088f30 PC 0x00485820
static void through_wall_through1(sfObj *obj)
{
    float *pos;
    sgVec4 epos;
    sgVec4 vec;
    sgVec4 nom;

    move_and_rot3(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    sgVector3Sub(vec, epos, pos);
    EnemyGhostCommonGetWallNormal(obj, nom);
    if (sgVector3Dot(vec, nom) < 0.0f || EnemyGhostCommonHideTime(obj) > 1.0f) {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL_IW);
        EnemyGhostCommonResetHeightTarget(obj, epos[1]);
        EnemyGhostCommonStainDisappear(obj);
        EnemyObjNextSubStep(obj);
    }
}

// XBOX 0x00088fd0 PC 0x004858e0
static int through_wall_through2(sfObj *obj)
{
    move_and_rot3(obj);
    if (EnemyAnimeIsEnd(obj) || (EnemyAnimeIsLoop(obj) && EnemyAnimeIsOver(obj))) {
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonEnterPointUnlock(obj);
        return GHOST_THROUGH_BEHIND;
    }
    return 0;
}

/* these three: wt_param->move_speed forward; it turns at most wt_param->rot_limit */
// XBOX 0x000880a0 PC 0x00484730
static int move_and_rot1(sfObj *obj, float *target)
{
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 rot;
    float dt;
    int r;

    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaCenterPos(obj);
    sgVectorCopy(vec, target);
    if (EnemyNowStage() == GAME_STAGE_FOREST && EnemyNowScene() == 3 && target[2] < -300.0f && target[0] > 3000.0f && pos[2] > -300.0f)
        vec[0] = 3000.0f;                   /* round a corner */
    r = EnemyGhostCommonSearchPathDirect(obj, tpos, vec, pos, EnemyClMovePartSize(obj), 400.0f);
    EnemyObjGetCharaRot(obj, rot);
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, wt_param->rot_limit * dt);
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    sgVectorScale(vec, vec, wt_param->move_speed * dt);
    EnemyClAddMove(obj, vec);
    return r;
}

// XBOX 0x000881c0 PC 0x00484870
static void move_and_rot2(sfObj *obj, float *move, float *direction)
{
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;

    dt = EnemySecondPerFrame();
    EnemyObjGetCharaRot(obj, rot);
    EnemyCalcRotFrontVector(trot, direction);
    EnemyQuatLerpLimitAngle(rot, rot, trot, wt_param->rot_limit * dt);
    EnemyObjSetCharaRot(obj, rot);
    sgVectorScale(vec, move, wt_param->move_speed * dt);
    EnemyClAddMove(obj, vec);
}

// XBOX 0x00088250 PC 0x00484910
static void move_and_rot3(sfObj *obj)
{
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;

    dt = EnemySecondPerFrame();
    EnemyObjGetCharaRot(obj, rot);
    EnemyGhostCommonGetWallNormal(obj, vec);
    EnemyCalcRotFrontVector(trot, vec);
    EnemyQuatLerpLimitAngle(rot, rot, trot, wt_param->rot_limit * dt);
    EnemyObjSetCharaRot(obj, rot);
    sgVector3Scale(vec, vec, (EnemyGhostCommonGetWallThickness(obj) + wt_param->through_range) * dt);
    EnemyClAddMove(obj, vec);
}

/* ---------------------------------------------------------------- in a wall. The sub steps: IW_... */
// XBOX 0x000895f0 PC 0x00485f20
int EnemyGhostCommonInWall(sfObj *obj, EnemyGhostInWallParameter *pip)
{
    int r = 0;

    iw_param = pip;
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        in_wall_init(obj);
        /* fall through */
    case IW_PREMOVE:
        in_wall_premove(obj);
        break;
    case IW_TO_WALL:
    case IW_TO_THIN_WALL:
    case IW_TO_ROOM:
        r = in_wall_to_target(obj);
        break;
    case IW_APPEAR_AT_THIN:
    case IW_APPEAR_IN_ROOM:
        r = in_wall_appear(obj);
        break;
    }
    return r;
}

// XBOX 0x000882f0 PC 0x004849c0
static void in_wall_init(sfObj *obj)
{
    EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
    EnemyGhostCommonSetTransparency(obj, 1.0f);
    EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_FIX);
    EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
    EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
    EnemyObjSetSubStep(obj, IW_PREMOVE);
}

/* follows the player slowly, until it finds a place to come out */
// XBOX 0x00089020 PC 0x00485930
static void in_wall_premove(sfObj *obj)
{
    float *pos;
    float *ppos;
    sgVec4 vec;
    float d;
    float dt;

    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    sgVector3Sub(vec, ppos, pos);
    vec[1] = 0.0f;
    d = sgMathSqrtF(sgSquareSum2(vec[0], vec[2]));
    sgVector3Scale(vec, vec, iw_param->move_speed * dt * 0.25f / d);
    EnemyClAddMove(obj, vec);
    if (sgMathRandF() < iw_param->awake_rate || d < iw_param->target_range) {
        switch (choice_target(obj)) {
        case GHOST_WALL_THICK:
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjSetSubStep(obj, IW_TO_WALL);
            break;
        case GHOST_WALL_THIN:
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjSetSubStep(obj, IW_TO_THIN_WALL);
            break;
        case TARGET_IN_ROOM:
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            EnemyObjSetSubStep(obj, IW_TO_ROOM);
            break;
        case GHOST_WALL_NONE:
            EnemyObjSetCondition(obj, ENEMY_CONDITION_FULLHIDDEN);
            break;
        }
    }
}

/* Where to come out: before the player, where he looks. Returns GHOST_WALL_NONE if there is no place, GHOST_WALL_THICK or GHOST_WALL_THIN for a place
   in a wall, TARGET_IN_ROOM for one in the room. */
// XBOX 0x00088330 PC 0x00484a00
static int choice_target(sfObj *obj)
{
    float *ppos;
    float *target;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 nom;
    sgVec4 epos;
    sgVec4 rot;
    int r;

    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    target = EnemyGhostCommonTargetPos(obj);
    sgVu0SinCos(vec, EnemyGetPlayerDir(ENEMY_PLAYER_TYPE_PLAYER));
    sgVector3Scale(vec, vec, iw_param->target_range);
    sgVector3Add(vec, ppos, vec);
    EnemyGhostCommonGetEnterPos(obj, epos);
    r = EnemyGhostCommonSearchAppearPoint(tpos, vec, iw_param->warp_rate, epos);
    switch (r) {
    case GHOST_POINT_IN_WALL:
        r = EnemyGhostCommonSetEnterPoint(obj, tpos);
        switch (r) {
        case GHOST_WALL_THIN:
            sgVector3Sub(vec, ppos, tpos);
            /* BUG (original): nom is not set yet; and with the normal in it, `< 0` would be right (as in EnemyGhostCommonSearchEnterPoint) */
            if (sgVector3Dot(vec, nom) > 0.0f) EnemyGhostCommonReverseWallNormal(obj);
            /* fall through */
        case GHOST_WALL_THICK:
            EnemyGhostCommonGetWallNormal(obj, nom);
            sgVector3Scale(vec, nom, iw_param->stain_appear_range);
            sgVector3Sub(target, tpos, vec);
            nom[1] = 0.0f;
            EnemyCalcRotFrontVector(rot, nom);
            EnemyObjSetCharaRot(obj, rot);
            break;
        }
        break;
    case GHOST_POINT_IN_ROOM:
        sgVectorCopy(target, tpos);
        EnemyGhostCommonWarpPointLock(obj, tpos);
        r = TARGET_IN_ROOM;
        break;
    }
    return r;
}

/* 1: the player stands at a place where ghosts like to come out at once */
// XBOX 0x000884a0 PC 0x00484c00
static int check_trap(sfObj *obj)
{
    float *pos;
    float *ppos;
    sgVec4 tpos;
    sgVec4 vec;

    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    if (EnemyCheckGhostTrap(tpos, ppos) && sgMathRandF() < iw_param->trap_rate) {
        EnemyGhostCommonSetEnterPoint(obj, tpos);
        EnemyGhostCommonGetWallNormal(obj, vec);
        sgVector3Scale(vec, vec, iw_param->stain_appear_range);
        sgVector3Sub(tpos, tpos, vec);
        sgVector3Sub(vec, tpos, pos);
        EnemyClAddMove(obj, vec);
        return 1;
    }
    return 0;
}

// XBOX 0x00088550 PC 0x00484d00
static int in_wall_to_target(sfObj *obj)
{
    float *pos;
    float *ppos;
    float *target;
    sgVec4 vec;
    sgVec4 rot;
    float d;
    float d2;
    float dt;

    pos = EnemyObjCharaCenterPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    target = EnemyGhostCommonTargetPos(obj);
    dt = EnemySecondPerFrame();
    if (check_trap(obj)) return GHOST_IN_WALL_READY;
    sgVector3Sub(vec, target, pos);
    d = sgVector3Length(vec);
    d2 = iw_param->move_speed * dt;
    if (d > d2) sgVector3Scale(vec, vec, d2 / d);
    EnemyClAddMove(obj, vec);
    d = EnemyMeasureTargetDistXZSq(target, pos);
    d2 = iw_param->appear_range;
    if (d < d2 * d2) {
        switch (EnemyObjSubStep(obj)) {
        case IW_TO_WALL:
            return GHOST_IN_WALL_READY;
        case IW_TO_THIN_WALL:
            sgVector3Sub(vec, target, pos);
            EnemyClAddMove(obj, vec);
            EnemyObjSetSubStep(obj, IW_APPEAR_AT_THIN);
            break;
        case IW_TO_ROOM:
            sgVector3Sub(vec, ppos, pos);
            vec[1] = 0.0f;
            EnemyCalcRotFrontVector(rot, vec);
            EnemyObjSetCharaRot(obj, rot);
            sgVector3Sub(vec, target, pos);
            EnemyClAddMove(obj, vec);
            EnemyObjSetSubStep(obj, IW_APPEAR_IN_ROOM);
            break;
        }
    }
    return 0;
}

/* its transparency goes to 0 in two seconds, but it is still HIDDEN, so nobody sees it */
// XBOX 0x000886c0 PC 0x00484ee0
static int in_wall_appear(sfObj *obj)
{
    float dt;
    float t;

    dt = EnemySecondPerFrame();
    t = sgMathMaxF(EnemyGhostCommonGetTransparency(obj) - 0.5f * dt, 0.0f);
    EnemyGhostCommonSetTransparency(obj, t);
    if (t <= 0.0f) {
        switch (EnemyObjSubStep(obj)) {
        case IW_APPEAR_AT_THIN:             /* BUG (original): the point stays locked, so through_wall_init does not find it and takes another */
            return GHOST_IN_WALL_THIN;
        case IW_APPEAR_IN_ROOM:
            EnemyGhostCommonEnterPointUnlock(obj);
            return GHOST_IN_WALL_ROOM;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- out of a wall. The sub steps: AW_... */
// XBOX 0x00089660 PC 0x00485f90
int EnemyGhostCommonAppearFromWall(sfObj *obj, EnemyGhostAppearFromWallParameter *paw)
{
    int r = 0;

    aw_param = paw;
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        appear_init(obj);
        /* fall through */
    case AW_READY:
        appear_ready(obj);
        break;
    case AW_READY2:
        appear_ready2(obj);
        r = GHOST_APPEAR_COMING;
        break;
    case AW_APPEAR:
        appear_appear(obj);
        r = GHOST_APPEAR_COMING;
        break;
    case AW_APPEAR_FLOAT:
        appear_float(obj);
        r = GHOST_APPEAR_OUT;
        break;
    case AW_APPEAR2:
        appear_appear2(obj);
        r = GHOST_APPEAR_COMING;
        break;
    case AW_AFTER:
        r = appear_after(obj);
        break;
    }
    return r;
}

// XBOX 0x00088750 PC 0x00484f70
static void appear_init(sfObj *obj)
{
    sgVec4 tpos;
    sgVec4 nom;

    if (EnemyObjCondition(obj) != ENEMY_CONDITION_HIDDEN) EnemyObjSetCondition(obj, ENEMY_CONDITION_SPECIAL);
    EnemyGhostCommonSetTransparency(obj, 1.0f);
    EnemyGhostCommonGetEnterPos(obj, tpos);
    EnemyGhostCommonGetWallNormal(obj, nom);
    EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NOMOVE);
    EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_FIX);
    EnemyGhostCommonResetMoveMode(obj, GHOST_MOVE_ANY);
    sgVector3Scale(nom, nom, aw_param->stain_appear_range);
    sgVector3Sub(tpos, tpos, nom);
    sgVectorCopy(EnemyGhostCommonTargetPos(obj), tpos);
    EnemyObjSetSubStep(obj, AW_READY);
}

// XBOX 0x00089180 PC 0x00485ab0
static void appear_ready(sfObj *obj)
{
    float *pos;
    float *target;
    sgVec4 epos;
    sgVec4 nom;
    sgVec4 vec;
    sgVec4 rot;

    pos = EnemyObjCharaCenterPos(obj);
    target = EnemyGhostCommonTargetPos(obj);
    EnemyGhostCommonGetEnterPos(obj, epos);
    EnemyGhostCommonGetWallNormal(obj, nom);
    sgVector3Sub(vec, pos, epos);
    if (sgVector3Dot(vec, nom) >= 0.0f) {
        EnemyObjSetCharaCenterPos(obj, target);
        pos = target;
    }
    if (EnemyMeasureTargetDistXZSq(target, pos) < 20.0f * 20.0f) {
        sgVectorCopy(target, epos);
        EnemyGhostCommonStainAppear(obj, EN_STAIN_TYPE_SPOTS);
        EnemyCalcRotFrontVector(rot, nom);
        EnemyObjSetCharaRot(obj, rot);
        EnemyObjSetSubStep(obj, AW_READY2);
    }
    appear_move(obj);
}

// XBOX 0x00089250 PC 0x00485ba0
static void appear_ready2(sfObj *obj)
{
    float *pos;
    float *target;
    sgVec4 tpos;
    sgVec4 nom;

    pos = EnemyObjCharaCenterPos(obj);
    target = EnemyGhostCommonTargetPos(obj);
    if (EnemyMeasureTargetDistXZSq(target, pos) < aw_param->appear_range * aw_param->appear_range) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGhostCommonSetTransparency(obj, 0.0f);
        EnemyGhostCommonGetEnterPos(obj, tpos);
        if (aw_param->anime_type == GHOST_ANIME_COMES_OUT) {
            EnemyGhostCommonGetWallNormal(obj, nom);
            sgVector3Scale(nom, nom, aw_param->move_range);
            sgVector3Add(tpos, tpos, nom);
            EnemyObjSetCharaCenterPos(obj, tpos);
            EnemyClResetPos(obj);
            EnemyObjSetSubStep(obj, AW_APPEAR);
        } else {
            EnemyObjSetSubStep(obj, AW_APPEAR2);
        }
        if (EnemyNowStage() == GAME_STAGE_FOREST && EnemyObjKind(obj) != ENEMY_KIND_MULTI) EnemyAnimeSetInterWithTime(obj, aw_param->appear_anime, 1.0f);
        else EnemyAnimeSetForce(obj, aw_param->appear_anime);
        EnemyGhostCommonResetHeightTarget(obj, tpos[1]);
        EnemyGhostCommonStickyAppear(obj);
        EnemyGhostCommonWallSoundCall(obj, aw_param->appear_sound);
    } else {
        appear_move(obj);
    }
}

// XBOX 0x00089390 PC 0x00485d10
static void appear_appear(sfObj *obj)
{
    int frame = EnemyAnimeNowFrame(obj);

    if (frame >= aw_param->float_start_frame) {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_SLOW);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_ONLY_FLOOR);
        EnemyGhostCommonResetHeight(obj, aw_param->normal_height);
        EnemyGhostCommonSoundStop(obj);
        EnemyObjSetSubStep(obj, AW_APPEAR_FLOAT);
    }
    appear_float(obj);
}

// XBOX 0x00088800 PC 0x00485050
static void appear_float(sfObj *obj)
{
    if (EnemyAnimeIsEnd(obj)) {
        EnemyAnimeSetForce(obj, aw_param->neutral_anime + sgMathRandI() % aw_param->neutral_anime_valiation);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClResetPos(obj);
        EnemyObjSetSubStep(obj, AW_AFTER);
    }
}

// XBOX 0x00088840 PC 0x004850a0
static void appear_appear2(sfObj *obj)
{
    sgVec4 vec;
    float dt;

    dt = EnemySecondPerFrame();
    if (EnemyAnimeIsEnd(obj)) {
        EnemyGhostCommonSoundStop(obj);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_ONLY_FLOOR);
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_SLOW);
        EnemyGhostCommonResetHeight(obj, aw_param->normal_height);
        EnemyAnimeSetForce(obj, aw_param->neutral_anime + sgMathRandI() % aw_param->neutral_anime_valiation);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyClResetPos(obj);
        EnemyObjSetSubStep(obj, AW_AFTER);
    }
    EnemyGhostCommonGetWallNormal(obj, vec);
    sgVector3Scale(vec, vec, aw_param->move_range * dt);
    EnemyClAddMove(obj, vec);
}

// XBOX 0x000888f0 PC 0x00485170
static int appear_after(sfObj *obj)
{
    if (sgMathRandF() < aw_param->awake_rate) {
        EnemyGhostCommonSetFloatMode(obj, ENEMY_GHOST_FLOAT_NORMAL);
        EnemyGhostCommonFeetSetMode(obj, ENEMY_FEET_MODE_NORMAL);
        EnemyGhostCommonStainDisappear(obj);
        EnemyGhostCommonEnterPointUnlock(obj);
        return GHOST_APPEAR_FINISHED;
    }
    return GHOST_APPEAR_OUT;
}

// XBOX 0x00088930 PC 0x004851b0
static void appear_move(sfObj *obj)
{
    float *pos;
    sgVec4 vec;
    float dt;

    pos = EnemyObjCharaCenterPos(obj);
    dt = EnemySecondPerFrame();
    sgVector3Sub(vec, EnemyGhostCommonTargetPos(obj), pos);
    EnemyLimitVector(vec, aw_param->move_speed * dt);
    EnemyClAddMove(obj, vec);
}

// XBOX 0x00088990 PC 0x00485230
int EnemyGhostCommonCheckAppearFinish(sfObj *obj) { return EnemyObjSubStep(obj) >= AW_AFTER; }

/* ---------------------------------------------------------------- ghosts in another scene */
static void EnemyGhostCommonAnotherHandle(sfObj *obj);

// XBOX 0x00089740 PC 0x00486070
static void EnemyGhostCommonAnotherConstruct(EnemyManageDataOne *pm)
{
    sfObj *obj;
    EnemyGhostCommonAnotherWork *ew;
    sgVec4 pos;
    int type;

    EnemyTransToLocalPos(pos, pm->pos);
    type = pm->type;
    obj = EnemyMakeNewObj(pm->id, pm->serial, pos, EnemyQuatToAngle(pm->rot), type << 8, EnemyGhostCommonAnotherHandle, 0,
                          EnemyGhostCommonAnotherDestruct, 0);
    if (!obj) return;
    EnemyObjConstruct(obj, pm->kind);
    EnemyObjCharaConstruct(obj, type, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyGhostCommonAnotherWork));
    EnemyObjSetCenterHeight(obj, 200.0f);
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_MIDDLE, EN_CL_TYPE_THROUGH_ALL, 100.0f);
    ew->hp = pm->hp;
    ew->down_timer = pm->work[0].f;
    ew->type = type;
    ew->falling_direction = pm->work[1].si;
    EnemyObjSetAnimeNum(obj, pm->anime);
    EnemyControlEntry(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_ANOTHERSCENE);
    EnemyManageDataEraseDirect(pm);
}

// XBOX 0x00089420 PC 0x00485d70
void EnemyGhostCommonAnotherDestruct(sfObj *obj)
{
    EnemySystemPrepare();
    EnemyGhostCommonAnotherDataPreserve(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000889b0 PC 0x00485250
void EnemyGhostCommonAnotherDataPreserve(sfObj *obj)
{
    EnemyGhostCommonAnotherWork *ew;
    EnemyManageDataOne *pm;
    sfWork td;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    ew = EnemyObjWork(obj);
    pm = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pm);
    pm->hp = ew->hp;
    pm->condition = ENEMY_CONDITION_ANOTHERSCENE;
    td.f = ew->down_timer;
    pm->work[0].si = td.si;
    td.si = ew->falling_direction;
    pm->work[1].si = td.si;
    pm->anime = EnemyObjAnimeNum(obj);
}

// XBOX 0x00089700 PC 0x00486030
static void EnemyGhostCommonAnotherHandle(sfObj *obj)
{
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    EnemyObjCommonHandle(obj);
    EnemyGhostCommonAnotherControl(obj);
    if (EnemyObjIsExistence(obj)) EnemyClExecMoveCenter(obj);
    EnemySystemPutAway();
}

/* lies on the ground, gets its hp back, comes */
// XBOX 0x00089440 PC 0x00485d90
static void EnemyGhostCommonAnotherControl(sfObj *obj)
{
    EnemyGhostCommonAnotherWork *ew;
    float max_hp;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (ew->down_timer > 0.0f) {
        ew->down_timer -= dt;
        if (ew->down_timer > 0.0f) return;
        ew->down_timer = 0.0f;
    }
    max_hp = EnemyParameterHP(EnemyObjKind(obj), ew->type);
    if (ew->hp < max_hp) ew->hp = sgMathMinF(ew->hp + itof(3 << EnemyActionLevelNow()) * dt, max_hp);
    else if (sgMathRandF() < 0.05f) EnemyGhostCommonAnotherShiftToNormal(obj);
}

/* makes the real ghost in its place */
// XBOX 0x00088a10 PC 0x004852b0
static void EnemyGhostCommonAnotherShiftToNormal(sfObj *obj)
{
    EnemyGhostCommonAnotherWork *ew;
    sfObj *obj2;
    float max_hp;
    EnemyKindTable *pt;

    EnemyControlLeave(obj);
    ew = EnemyObjWork(obj);
    pt = EnemyKindTableGetAddress(EnemyObjKind(obj));
    obj2 = EnemyMakeNewObj(EnemyObjID(obj), EnemyObjSerial(obj), EnemyObjCharaPos(obj), EnemyQuatToAngle(EnemyObjCharaRot(obj)),
                           ew->type << 8 | ENEMY_STATUS_ANOTHERSCENE, pt->func, pt->cnst, pt->dest, pt->rend);
    if (!obj2) return;
    if (EnemyObjIsExistence(obj2) && EnemyObjBattleData(obj2)) {
        max_hp = EnemyParameterHP(EnemyObjKind(obj), ew->type);
        EnemyBattleReduceHP(obj2, (max_hp - ew->hp) * 0.5f);
        EnemyBattleAddEndurance(obj2, EnemyBattleMaxEndurance(obj2));
    }
    EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
    EnemyDeleteObj(obj);
}

/* a dead ghost stays where it is */
// XBOX 0x00088b00 PC 0x004853a0
static void EnemyGhostCommonAnotherConstructDead(EnemyManageDataOne *pm)
{
    EnemyKindTable *pt;
    int type;

    type = pm->type;
    pt = EnemyKindTableGetAddress(pm->kind);
    EnemyMakeNewObj(pm->id, pm->serial, pm->pos, EnemyQuatToAngle(pm->rot), type << 8, pt->func, pt->cnst, pt->dest, pt->rend);
}

/* a ghost that the game only remembers gets better too */
// XBOX 0x00088b50 PC 0x004853f0
static void EnemyGhostCommonAnotherRecovery(EnemyManageDataOne *pm)
{
    float dt;
    float f;
    float mh;

    dt = EnemySecondPerFrame();
    f = pm->work[0].f;
    if (f > 0.0f) {
        f -= dt;
        if (f < 0.0f) f = 0.0f;
        pm->work[0].f = f;
    } else {
        f = pm->hp;
        mh = EnemyParameterHP(pm->kind, pm->type);
        if (f < mh) {
            f += itof(1 << EnemyActionLevelNow()) * dt;
            pm->hp = sgMathMinF(f, mh);
        }
    }
}

/* once per frame for every ghost the game remembers: does it come? */
// XBOX 0x00089810 PC 0x00486150
void EnemyGhostCommonAnotherExecuteWaiting(EnemyManageDataOne *data)
{
    EnemyGhostCommonAnotherRecovery(data);
    if (EnemyControlSearchObjID(data->id)) return;
    if (data->condition == ENEMY_CONDITION_DEAD) {
        if (data->stage == EnemyNowStage() && data->scene == EnemyNowScene()) EnemyGhostCommonAnotherConstructDead(data);
    } else {
        if (EnemyManageMayAppearGhost(data, EnemyNowScene()) && EnemyManageStayTime() >= EnemyGetGhostWaitTime()) EnemyGhostCommonAnotherConstruct(data);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
