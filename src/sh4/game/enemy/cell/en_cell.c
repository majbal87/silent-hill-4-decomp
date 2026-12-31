/* sh4/game/enemy/cell/en_cell.c: the cells. They wander about at random, and follow Henry or Walter when these come near. EnemyObjType is
   a CELL_TYPE_... (en_cell.h).
   All move to one rhythm: speed_now, which wanders between 0.1 and 3; the cell speed_master changes it. */
#include "en_cell.h"

/* sub steps of WANDER, after ENEMY_SUB_STEP_BEGIN */
#define WANDER_CRAWL 1                                  /* until chance ends it */
#define WANDER_REST  2                                  /* meant as a rest; but see the BUG there */

static void EnemyCellSkeletonReset(sfObj *obj);
static void EnemyCellControl(sfObj *obj);
static void EnemyCellControlInit(sfObj *obj);
static void EnemyCellControlWander(sfObj *obj);
static void EnemyCellControlApproach(sfObj *obj);
static void EnemyCellControlEscape(sfObj *obj);
static void EnemyCellControlDead(sfObj *obj);
static void EnemyCellSkeletonControl(sfObj *obj);
static void EnemyCellHitCheck(sfObj *obj);
static void EnemyCellCheckLimit(sfObj *obj);
static void EnemyCellTexAnime(sfObj *obj);

/* The areas they keep to (EnemyCellCheckLimit); the names tell the stage (sb: subway, mz: water) and the scene. */
static const __declspec(align(16)) sgAABB limit_sb01[5] = {
    { { -4400.0f, -480.0f, 590.0f, 0.0f }, { -3080.0f, -70.0f, 600.0f, 0.0f } },
    { { -7620.0f, -480.0f, -690.0f, 0.0f }, { -7250.0f, -70.0f, -680.0f, 0.0f } },
    { { -7500.0f, -480.0f, 590.0f, 0.0f }, { -7080.0f, -70.0f, 600.0f, 0.0f } },
    { { -10300.0f, -480.0f, 590.0f, 0.0f }, { -9800.0f, -70.0f, 600.0f, 0.0f } },
    { { -1100.0f, -480.0f, -690.0f, 0.0f }, { -30.0f, -70.0f, -680.0f, 0.0f } }
};
static const __declspec(align(16)) sgAABB limit_mz05 = { { -650.0f, -700.0f, -400.0f, 0.0f }, { -550.0f, -50.0f, -70.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz09 = { { 1100.0f, -700.0f, 0.0f, 0.0f }, { 1500.0f, -50.0f, 1000.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz10 = { { 90.0f, -700.0f, 450.0f, 0.0f }, { 420.0f, -50.0f, 800.0f, 0.0f } };          /* not used */
static const __declspec(align(16)) sgAABB limit_mz16 = { { -900.0f, -700.0f, -900.0f, 0.0f }, { -500.0f, -50.0f, -500.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz18 = { { 1000.0f, -700.0f, -1000.0f, 0.0f }, { 1450.0f, -50.0f, -200.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz20 = { { 150.0f, -700.0f, 1050.0f, 0.0f }, { 1000.0f, -50.0f, 1450.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz25 = { { -1450.0f, -700.0f, -950.0f, 0.0f }, { -1100.0f, -50.0f, -50.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz30a = { { 500.0f, -700.0f, 500.0f, 0.0f }, { 950.0f, -50.0f, 950.0f, 0.0f } };
static const __declspec(align(16)) sgAABB limit_mz30b = { { 0.0f, -700.0f, 700.0f, 0.0f }, { 0.0f, -50.0f, 1350.0f, 0.0f } };
static const __declspec(align(16)) float cell_skeleton_dist[4] = { -12.324028f, 14.2632856f, 13.2110777f, 14.0f };  /* from one point to the next */
static const __declspec(align(16)) float cell_skeleton_dist2[4] = { -123.24028f, 142.632858f, 132.110779f, 140.0f };     /* for CELL_TYPE_BIG */
static const __declspec(align(16)) float cell_skeleton_limit[4] = { RAD(60), RAD(60), RAD(60), RAD(60) };                /* how far it bends */

/* the common rhythm; see the top */
static float speed_accel;
static float speed_now;
static sfObj *speed_master;

// PC 0x00475fc0
void EnemyCellConstruct(sfObj *obj)
{
    EnemyManageEntryType etype;

    EnemyObjConstruct(obj, ENEMY_KIND_CELL);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjCharaConstruct(obj, 0, 0);
    EnemyObjRotateWithStatus(obj, EnemyObjFirstStatus(obj));
    EnemyObjWorkAllocate(obj, sizeof(EnemyCellWork));
    EnemyObjSetCenterHeight(obj, 25.0f);
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_FEATHER, EN_CL_TYPE_NORMAL_W, 24.0f);
    EnemyClPartSetSphereFollowBone(obj, 0, -1, sg_vector_zero, 0.0f, EN_CL_TTYPE_THROUGH);
    EnemyClIgnorePlayerMove(obj);
    if (EnemyObjType(obj) == CELL_TYPE_BIG) {
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_CHARA_W);
        EnemyClMovePartChangeSize(obj, 240.0f);
        EnemyObjSetCenterHeight(obj, 241.0f);
    }
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemyCellDataExtract(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    EnemyCellSkeletonReset(obj);
    if (!speed_master) {
        speed_master = obj;
        speed_now = 1.0f;
        speed_accel = 0.0f;
    }
}

// PC 0x00474fc0
static void EnemyCellSkeletonReset(sfObj *obj)
{
    EnemyCellWork *ew;
    float *pos;
    int i;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    for (i = 0; i < 4; i++) sgVectorCopy(ew->bpos[i], pos);
    ew->viscosity = 0.0f;
}

// PC 0x00476170
void EnemyCellHandle(sfObj *obj)
{
    EnemyCondition cond;

    EnemyObjCommonHandle(obj);
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        EnemyCellControlDead(obj);
    } else {
        EnemyCellControl(obj);
        EnemyCellCheckLimit(obj);
        EnemyCellSkeletonControl(obj);
        EnemyCellHitCheck(obj);
        EnemyCellTexAnime(obj);
    }
    if (obj == speed_master) {
        sgMathNoise1f(&speed_now, &speed_accel, 1.0f, 0.05f, 0.01f, 0.001f, 0.999f);
        speed_now = sgMathClampF(speed_now, 0.1f, 3.0f);
    }
    EnemySystemPutAway();
}

/* Draws it as a picture just above the surface below it: a strip through ppos, or a square (CELL_TYPE_SQUARE). Not if that surface faces away from the
   camera. */
// PC 0x00475040
void EnemyCellDraw(sfObj *obj)
{
    float *pos;
    float *rot;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 def;
    sgVec4 ppos[9];                                     /* its body: the five points and those halfway between them */
    sgVec4 nom;
    sgVec4 light;
    EnemyClHitResult *cres;
    EnemyCellWork *ew;
    EnemyTexParameter tex;
    int i;
    float d;                                            /* minus its height above the surface; y points down */
    int f;

    if (!EnemyCheckConditionForDraw(obj)) return;
    EnemyObjDrawCommonHandle(obj);
    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    rot = EnemyObjCharaRot(obj);
    EnemyQuatToVectorY(vec, rot);
    sgVector3Neg(nom, vec);
    EnemyCalcLightColor(light, pos, nom);
    light[0] = sgMathMinF(light[0] + 0.25f, 1.0f);
    light[1] = sgMathMinF(light[1] + 0.25f, 1.0f);
    light[2] = sgMathMinF(light[2] + 0.25f, 1.0f);
    light[3] = 0.8f;

    d = -4.0f;
    switch (EnemyObjType(obj)) {
    case CELL_TYPE_STRIP:
    case CELL_TYPE_SQUARE:
        switch (EnemyNowStage()) {
        case GAME_STAGE_SUBWAY:
            d = -10.0f;
            break;
        case GAME_STAGE_WATER:
            switch (EnemyNowScene()) {
            case SCENE_MZ09_CELL_HOLE:
            case SCENE_MZ18_CELL_HOLE:
            case SCENE_MZ20_CELL_HOLE:
            case SCENE_MZ25_CELL_HOLE:
                d = -10.0f;
                break;
            case SCENE_MZ03_MIDDLE_1F:
            case SCENE_MZ13_MIDDLE_2F:
            case SCENE_MZ23_MIDDLE_3F:
                switch (EnemyManageAdditionalSceneNumber()) {       /* it belongs to one of the prison's cells, seen through a peephole */
                case SCENE_MZ09_CELL_HOLE:
                case SCENE_MZ18_CELL_HOLE:
                case SCENE_MZ20_CELL_HOLE:
                case SCENE_MZ25_CELL_HOLE:
                    light[0] *= 0.5f;
                    light[1] *= 0.5f;
                    light[2] *= 0.5f;
                    d = -200.0f;
                    break;
                }
                break;
            }
            break;
        }
        break;
    }

    /* nom: which way the surface faces. f: 1 if there is one; through the peephole that is not asked */
    sgVector3Scale(vec, vec, d);
    sgVector3Add(tpos, pos, vec);
    cres = EnemyClHitResultTmpNew();
    f = 0;
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) {
        EnemyQuatToVectorY(nom, rot);
        sgVector3Neg(nom, nom);
        f = 1;
    } else if (EnemyClCheckHitUnder(cres, pos, rot, 10.0f)) {
        EnemyClHitResultGetNormal(cres, nom);
        f = 1;
    }

    if (f && EnemyDotVectorWithCameraDir(tpos, nom) < 0.0f) {
        EnemyTexCellParameterSet(&tex, ew->texanime_count);
        sgVectorCopy(ew->wall_normal, nom);
        switch (EnemyObjType(obj)) {
        default:
            EnemyQuatToVectorZ(def, rot);
            sgVector3Scale(vec, def, 30.0f);
            sgVector3Add(ppos[0], pos, vec);
            for (i = 0; i < 4; i++) {
                sgVectorCopy(ppos[i * 2 + 2], ew->bpos[i]);
                sgQuatLerp(ppos[i * 2 + 1], ppos[i * 2], ppos[i * 2 + 2], 0.5f);
            }
            EnemyEffectDrawBoardParallelWithWall(ppos, 9, nom, def, 24.0f, -d, &tex, EnemyCalcColor(light, 0x80808080));
            break;
        case CELL_TYPE_SQUARE:
            EnemyEffectDrawBoard(tpos, rot, 24.0f, 24.0f, &tex, EnemyCalcColor(light, 0x80808080));
            break;
        case CELL_TYPE_BIG:
            EnemyQuatToVectorZ(def, rot);
            sgVector3Scale(vec, def, 300.0f);
            sgVector3Add(ppos[0], pos, vec);
            for (i = 0; i < 4; i++) {
                sgVectorCopy(ppos[i * 2 + 2], ew->bpos[i]);
                sgQuatLerp(ppos[i * 2 + 1], ppos[i * 2], ppos[i * 2 + 2], 0.5f);
            }
            EnemyEffectDrawBoardParallelWithWall(ppos, 9, nom, def, 240.0f, -d, &tex, EnemyCalcColor(light, 0x20808080));
            break;
        }
    }
    EnemyClHitResultTmpDelete(cres);
    EnemySystemPutAway();
}

/* Nothing is remembered: when the player comes back the cells begin again. EnemyCellDataPreserve only runs when the game is saved. */
// PC 0x00475550
void EnemyCellDestruct(sfObj *obj)
{
    EnemySystemPrepare();
    if (speed_master == obj) speed_master = 0;
    EnemyObjFirstStatus(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// PC 0x00475590
void EnemyCellDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = 1.0f;
}

// PC 0x004755b0
void EnemyCellDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_CELL_STEP_INIT);
}

// PC 0x004760e0
static void EnemyCellControl(sfObj *obj)
{
    switch (EnemyObjStep(obj)) {
    case EN_CELL_STEP_INIT:
        EnemyCellControlInit(obj);
        break;
    case EN_CELL_STEP_WANDER:
        EnemyCellControlWander(obj);
        break;
    case EN_CELL_STEP_APPROACH:
    case EN_CELL_STEP_APPROACH_KILLER:
        EnemyCellControlApproach(obj);
        break;
    case EN_CELL_STEP_ESCAPE:
        EnemyCellControlEscape(obj);
        break;
    }
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1 && EnemyCheckEventHappen(ENEMY_EVENT_PEEP_END)) {
        EnemyObjCommitSuicide(obj);
    }
}

static void EnemyCellControlInit(sfObj *obj)
{
    EnemyCellWork *ew;

    ew = EnemyObjWork(obj);
    EnemyObjSetStep(obj, EN_CELL_STEP_WANDER);
    ew->dir = 0.0f;
    ew->dir_add = 0.0f;
    ew->move_speed = 0.0f;
    ew->move_speed_add = 0.0f;
}

// PC 0x004755e0
static void EnemyCellControlWander(sfObj *obj)
{
    EnemyCellWork *ew;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 rot2;
    float speed;
    float dt;
    sfObj *eobj;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_CRAWL:
        if (sgMathRandF() < 0.002f) {
            ew->move_speed = sgMathRandF() * 2.0f + 1.0f;
            EnemyObjNextSubStep(obj);
        }
        break;
    case WANDER_REST:
        /* BUG (original): meant as a rest of one to three seconds. But it crawls on, for move_speed gets its speed again below; so this never
           becomes less than 0, and it stays in this sub step */
        ew->move_speed -= dt;
        if (ew->move_speed < 0.0f) {
            ew->dir = 0.0f;
            ew->dir_add = 0.0f;
            ew->move_speed = 0.0f;
            ew->move_speed_add = 0.0f;
            EnemyObjPrevSubStep(obj);
        }
        break;
    }
    if (EnemyClCheckLastCollideMap(obj)) {              /* along a wall it keeps turning */
        if (sgMathAbsF(ew->dir) < RAD(5)) {
            if (ew->dir < 0.0f) ew->dir = -RAD(5);
            else ew->dir = RAD(5);
        }
    } else if (EnemyObjType(obj) != CELL_TYPE_BIG) {
        sgMathNoise1f(&ew->dir, &ew->dir_add, 0.0f, RAD(5), RAD(5), 0.1f, 0.9f);
    } else {
        sgMathNoise1f(&ew->dir, &ew->dir_add, 0.0f, RAD(1), RAD(0.1f), 0.05f, 0.95f);
    }
    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorY(vec, rot);
    sgQuatFromAxisAngle(rot2, vec, ew->dir * sgMathMinF(speed_now, 1.0f));
    sgQuatMul(rot, rot2, rot);
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    speed = EnemyParameterMoveSpeed(ENEMY_KIND_CELL, 0) * speed_now;
    sgMathNoise1f(&ew->move_speed, &ew->move_speed_add, speed, speed * 0.3f, speed * 0.2f, 0.1f, 0.9f);
    ew->move_speed = sgMathMaxF(ew->move_speed, speed * 0.1f);
    if (ew->move_speed > speed) ew->viscosity = sgMathMinF(ew->viscosity + 0.05f, 0.7f);
    else ew->viscosity = sgMathMaxF(ew->viscosity - 0.05f, 0.0f);
    sgVector3Scale(vec, vec, ew->move_speed * dt);
    EnemyClAddMove(obj, vec);
    if (EnemyPlayerDistance(obj, ENEMY_PLAYER_TYPE_PLAYER) < 1000.0f) {
        EnemyObjSetStep(obj, EN_CELL_STEP_APPROACH);
    } else {
        eobj = EnemyControlSearchObjKind(ENEMY_KIND_KILLER, 0);
        if (eobj && EnemyMeasureTargetDist(EnemyObjTargetPos(eobj), EnemyObjCharaPos(obj)) < 1000.0f) {
            EnemyObjSetStep(obj, EN_CELL_STEP_APPROACH_KILLER);
        }
    }
}

// PC 0x00475900
static void EnemyCellControlApproach(sfObj *obj)
{
    EnemyCellWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 rot2;
    float dir;
    float speed;
    float dt;
    sfObj *eobj;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    pos = EnemyObjCharaPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    if (EnemyObjStep(obj) == EN_CELL_STEP_APPROACH) {
        ppos = EnemyGetPlayerEyePos(ENEMY_PLAYER_TYPE_PLAYER);
    } else {
        eobj = EnemyControlSearchObjKind(ENEMY_KIND_KILLER, 0);
        if (!eobj) {
            EnemyObjSetStep(obj, EN_CELL_STEP_WANDER);
            return;
        }
        ppos = EnemyObjTargetPos(eobj);
    }
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyObjNextSubStep(obj);
        break;
    }
    sgVector3Sub(vec, ppos, pos);
    dir = EnemyVectorToAngleWithRot(vec, rot);
    ew->dir = EnemyCloseToTargetAngle(ew->dir, dir, dt * RAD(90));
    sgMathNoise1f(&ew->dir, &ew->dir_add, 0.0f, RAD(5), RAD(5), 0.1f, 0.9f);
    EnemyQuatToVectorY(vec, rot);
    sgQuatFromAxisAngle(rot2, vec, ew->dir * sgMathMinF(speed_now, 1.0f));
    sgQuatMul(rot, rot2, rot);
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    speed = EnemyParameterMoveSpeed(ENEMY_KIND_CELL, 0) * speed_now;
    sgMathNoise1f(&ew->move_speed, &ew->move_speed_add, speed, speed * 0.3f, speed * 0.2f, 0.1f, 0.9f);
    ew->move_speed = sgMathMaxF(ew->move_speed, speed * 0.1f);
    if (ew->move_speed > speed) ew->viscosity = sgMathMinF(ew->viscosity + 0.05f, 0.7f);
    else ew->viscosity = sgMathMaxF(ew->viscosity - 0.05f, 0.0f);
    sgVector3Scale(vec, vec, ew->move_speed * dt);
    EnemyClAddMove(obj, vec);
    if (EnemyMeasureTargetDist(ppos, pos) > 1600.0f) EnemyObjSetStep(obj, EN_CELL_STEP_WANDER);
}

static void EnemyCellControlEscape(sfObj *obj) {}
static void EnemyCellControlDead(sfObj *obj) {}

/* as EnemyHilSkeletonControl (en_hil.c), but there are no bones to move */
// PC 0x00475bc0
static void EnemyCellSkeletonControl(sfObj *obj)
{
    EnemyCellWork *ew;
    sgVec4 ppos;
    sgVec4 vec;
    sgVec4 uvec;
    sgVec4 rot;
    sgVec4 rrot;
    float d;
    float ang;
    float pang;
    float dist;
    float lim;
    float *psd;
    float *psl;
    int i;

    if (EnemyObjType(obj) == CELL_TYPE_SQUARE) return;
    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, ppos);
    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorY(uvec, rot);
    sgQuatConjugate(rrot, rot);
    pang = 0.0f;
    switch (EnemyObjType(obj)) {
    default:
        psd = (float *)cell_skeleton_dist;
        break;
    case CELL_TYPE_BIG:
        psd = (float *)cell_skeleton_dist2;
        break;
    }
    psl = (float *)cell_skeleton_limit;
    for (i = 0; i < 4; i++) {
        dist = *psd++;
        lim = *psl++;
        if (i == 0) {
            ang = 0.0f;
        } else {
            sgVector3Sub(vec, ppos, ew->bpos[i]);
            sgQuatMulVector(vec, rrot, vec);
            d = sgVu0Atan(vec);
            d = sgMathClampF(sgMathAngleRegulateF(d - pang), -lim, lim);
            ang = sgMathAngleRegulateF(pang + d);
        }
        sgVu0SinCos(vec, ang);
        sgVector3Scale(vec, vec, dist);
        sgQuatMulVector(vec, rot, vec);
        sgVector3Sub(vec, ppos, vec);
        sgVector3Lerp(ew->bpos[i], vec, ew->bpos[i], ew->viscosity);
        sgVectorCopy(ppos, ew->bpos[i]);
        pang = ang;
    }
}

static void EnemyCellHitCheck(sfObj *obj)
{
    EnemyClStickFloor(obj);
    EnemyClExecMoveCenter(obj);
}

// PC 0x00475e10
static void EnemyCellCheckLimit(sfObj *obj)
{
    float *pos;
    int stage;
    int scene;
    const sgAABB *limit;

    stage = EnemyNowStage();
    scene = EnemyNowScene();
    pos = EnemyObjCharaPos(obj);
    if (EnemyObjType(obj) == CELL_TYPE_BIG) return;
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) scene = EnemyManageAdditionalSceneNumber();
    limit = 0;
    switch (stage) {                                    /* the scenes of the prison here are all cells for prisoners */
    case GAME_STAGE_SUBWAY:
        switch (scene) {
        case SCENE_SB01_ARRIVAL:
            limit = &limit_sb01[EnemyObjType2(obj)];
            break;
        }
        break;
    case GAME_STAGE_WATER:
        switch (scene) {
        case 5:
            limit = &limit_mz05;
            break;
        case SCENE_MZ09_CELL_HOLE:
            limit = &limit_mz09;
            break;
        case 16:
            limit = &limit_mz16;
            break;
        case SCENE_MZ18_CELL_HOLE:
            limit = &limit_mz18;
            break;
        case SCENE_MZ20_CELL_HOLE:
            limit = &limit_mz20;
            break;
        case SCENE_MZ25_CELL_HOLE:
            limit = &limit_mz25;
            break;
        case 30:
            if (EnemyObjType2(obj) == 0) limit = &limit_mz30a;
            else limit = &limit_mz30b;
            break;
        }
        break;
    }
    if (limit) EnemyClLimitMove(obj, pos, (sgAABB *)limit);
}

static void EnemyCellTexAnime(sfObj *obj)
{
    EnemyCellWork *ew;

    ew = EnemyObjWork(obj);
    ew->texanime_count2 += EnemySecondPerFrame();
    if (ew->texanime_count2 >= 0.05f) {
        ew->texanime_count2 -= 0.05f;
        ew->texanime_count++;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
