/* sh4/game/enemy/hil/en_hil.c: the leeches. One crawls over floors, walls and ceilings and leaves a wet trail (EnemyHilMucus...); it follows the
   smell of blood (APPROACH). On a wall it hurts Henry when he comes near, from the ceiling it drops on him (FALL2), and on the floor it can be
   trodden on, by Eileen too: that hurts a little, and only a stain is left (CRUSH). A clean hit crushes it as well; any other hit makes it fall from
   its wall and lie on its back for a while (FALL); on the floor it goes on as before. The spray drives it away (ESCAPE). EnemyObjType: one of
   three sizes (HIL_TYPE_...). All are bigger the more leeches en_manage.c has forgotten, and smaller the more have died (EnemyManageHilSize).
   EnemyObjType2: the area it keeps to (limit_move), until it first falls. Every frame EnemyHilHandle runs one step (EnemyHilControl, EnemyHilStep). */
#include "en_hil.h"
#include "en_hit_effect.h"

/* sounds */
#define SE_HIL_CRUSH  0xeb29
#define SE_HIL_FINISH 0xeb2a
#define SE_HIL_LAND   0xeb2b
#define SE_HIL_MUCUS  0xef10                            /* goes on until it is stopped */

#define HIL_SIZE 24.0f                                  /* how high its middle is above the ground, at scale 1; also the size of its move part */

/* EnemyHilWork.on_attack, and which of its attacks for EnemyParameterAttackPoint */
#define HIL_ATTACK_NONE  0
#define HIL_ATTACK_FLOOR 1                              /* somebody has trodden on it */
#define HIL_ATTACK_WALL  2                              /* from the wall */

/* pictures for EnemyTexCrushHilParameterSet; 0 to 2 are the stains */
#define CRUSH_TEX_NONE (-1)
#define CRUSH_TEX_DRIP 3                                /* 3 and 4: what runs down a wall */

/* what check_clean_hit returns */
#define HIL_HIT_NONE  0
#define HIL_HIT_HURT  1
#define HIL_HIT_CLEAN 2                                 /* it is crushed */
#define HIL_HIT_SPRAY 3

/* sub steps of WANDER ... */
#define WANDER_CRAWL 0
#define WANDER_REST  1
/* ... and after ENEMY_SUB_STEP_BEGIN of FALL, FALL2 and CRUSH */
#define FALL_TURN   1
#define FALL_DROP   2
#define FALL_BOUNCE 3
#define FALL_LANDED 4
#define FALL_LIE    5
#define FALL_RISE   6
#define FALL_DIE    7
#define FALL2_DROP  1
#define CRUSH_DRIP  1
#define CRUSH_STAY  2                                   /* only a stain, nothing changes any more */

static void EnemyHilSkeletonReset(sfObj *obj);
static void EnemyHilSkeletonRelease(sfObj *obj);
static void EnemyHilMucusInit(sfObj *obj);
static void EnemyHilMucusReset(sfObj *obj);
static void EnemyHilControl(sfObj *obj);
static void EnemyHilControlInit(sfObj *obj);
static void EnemyHilControlWander(sfObj *obj);
static void EnemyHilControlApproach(sfObj *obj);
static void EnemyHilControlEscape(sfObj *obj);
static void EnemyHilControlFall(sfObj *obj);
static void EnemyHilControlFall2(sfObj *obj);
static void EnemyHilControlCrush(sfObj *obj);
static void EnemyHilControlDead(sfObj *obj);
static void EnemyHilSkeletonControl(sfObj *obj);
static void EnemyHilMucusControl(sfObj *obj);
static void EnemyHilHitCheck(sfObj *obj);
static void EnemyHilMucusDraw(sfObj *obj);
static void EnemyHilCrushDraw(sfObj *obj);

static const float crush_tex_size[3] = { 100.0f, 100.0f, 80.0f };           /* by EnemyHilWork.tex_type */
static const u8 hil_skeleton_num[3] = { 1, 2, 3 };                          /* its bones */
static float hil_skeleton_dist[4] = { -12.324028f, 14.2632856f, 13.2110777f, 14.0f };                   /* from each to the next: along */
static float hil_skeleton_tall[4] = { 0.423247993f, 0.175362006f, -0.292281985f, -0.306127995f };       /* ... and up */
static const float hil_skeleton_limit[4] = { RAD(60), RAD(60), RAD(60), RAD(60) };                      /* ... and how far it bends */

/* The areas for limit_move; the names tell the stage (sb: subway, mz: water, bd: building, ie: home) and the scene. sb10, mzx1
   and ie04 are never used: no leech in the subway, at home or in these scenes of the water prison has an area (EnemyObjType2 is 0). */
static const sgAABB limit_pos_sb10 = { { -300.0f, -450.0f, -300.0f, 0.0f }, { 100.0f, 0.0f, 50.0f, 0.0f } };
static const sgAABB limit_pos_mzx1 = { { -3000.0f, -700.0f, -3000.0f, 0.0f }, { 3000.0f, -100.0f, 3000.0f, 0.0f } };
static const sgAABB limit_pos_mz34 = { { -500.0f, -800.0f, -570.0f, 0.0f }, { 500.0f, -50.0f, 890.0f, 0.0f } };
static const sgAABB limit_pos_bd06[1] = { { { 369.0f, -1200.0f, -1100.0f, 0.0f }, { 600.0f, -850.0f, -750.0f, 0.0f } } };
static const sgAABB limit_pos_bd10[4] = {
    { { -110.0f, -450.0f, -1000.0f, 0.0f }, { 150.0f, -50.0f, -550.0f, 0.0f } },
    { { -100.0f, 10.0f, -1000.0f, 0.0f }, { 120.0f, 1600.0f, -550.0f, 0.0f } },
    { { -100.0f, 10.0f, 350.0f, 0.0f }, { 120.0f, 1600.0f, 850.0f, 0.0f } },
    { { -2080.0f, 200.0f, -1000.0f, 0.0f }, { -150.0f, 800.0f, 850.0f, 0.0f } }
};
static const sgAABB limit_pos_bd11[2] = {
    { { -1000.0f, -400.0f, -1720.0f, 0.0f }, { 0.0f, -50.0f, -1400.0f, 0.0f } },
    { { -800.0f, -400.0f, 500.0f, 0.0f }, { -200.0f, -50.0f, 800.0f, 0.0f } }
};
static const sgAABB limit_pos_bd14[4] = {
    { { -1120.0f, -700.0f, -800.0f, 0.0f }, { -700.0f, -50.0f, -50.0f, 0.0f } },
    { { -950.0f, -700.0f, -960.0f, 0.0f }, { -200.0f, -50.0f, -500.0f, 0.0f } },
    { { 250.0f, -700.0f, -960.0f, 0.0f }, { 800.0f, -50.0f, -500.0f, 0.0f } },
    { { 500.0f, -700.0f, 250.0f, 0.0f }, { 960.0f, -50.0f, 1000.0f, 0.0f } }
};
static const sgAABB limit_pos_ie04 = { { -1015.0f, -700.0f, 700.0f, 0.0f }, { -200.0f, -30.0f, 785.0f, 0.0f } };
/* only the nearest one is heard */
static const EnemySoundTypeControlData hil_sound = {
    EN_SOUND_TYPE_MUCUS, 5.0f, 5.0f, { SE_HIL_MUCUS } };

// XBOX 0x0008ee00 PC 0x0048b940
void EnemyHilConstruct(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyManageEntryType etype;
    float size;
    int type;

    EnemyObjConstruct(obj, ENEMY_KIND_HIL);
    if (EnemyNowStage() == GAME_STAGE_SUBWAY && EnemyNowScene() == SCENE_SB03_TOILETS && EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER)[2] > 150.0f) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    if (type < HIL_TYPE_WATER && EnemyNowStage() == GAME_STAGE_WATER) type += HIL_TYPE_WATER;
    EnemyObjCharaConstruct(obj, type, type);
    size = EnemyManageHilSize();
    switch (type) {
    case HIL_TYPE_MIDDLE:
    case HIL_TYPE_WATER + HIL_TYPE_MIDDLE:
        size *= 1.5f;
        break;
    case HIL_TYPE_BIG:
    case HIL_TYPE_WATER + HIL_TYPE_BIG:
        size *= 2.0f;
        break;
    }
    ew = EnemyObjWorkAllocate(obj, sizeof(EnemyHilWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_HIL, 0), EnemyParameterEndurance(ENEMY_KIND_HIL, 0));
    EnemyObjSetCharaScale(obj, size);
    EnemyObjSetCenterHeight(obj, HIL_SIZE);
    EnemyObjSetFloatHeight(obj, 1.0f);
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_S_HEAVY, EN_CL_TYPE_NORMAL_W, HIL_SIZE);
    EnemyClPartChangeRadius(obj, 0, size * 60.0f);
    EnemyClIgnorePlayerMove(obj);
    if (!EnemyAnimeConstruct(obj, EN_HIL_ANM_NT)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&hil_sound);
    ew->speed_scale = sgMathDivSqrtF(1.0f, size);
    EnemyObjRotateWithStatus(obj, EnemyObjFirstStatus(obj));
    ew->limit_type = EnemyObjType2(obj);
    EnemyControlEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyHilDataExtract(obj);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
            EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
            EnemyAnimeSetForce(obj, EN_HIL_ANM_CRUSH);
            EnemyAnimeSetFrame(obj, -1);
            EnemyAnimeProcess(obj);
            EnemyEffectSetBloodPoolDummy(EnemyObjCharaPos(obj), ew->dir * 0.25f);
            if (!EnemyClStickFloor(obj)) EnemyClGetLastHitPlane((sgPlane *)ew->wall_normal);
            EnemyClDestruct(obj);
            return;
        }
    }
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    EnemyHilSkeletonReset(obj);
    EnemyHilMucusInit(obj);
    EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUCUS);
    ew->tex_type = CRUSH_TEX_NONE;
}

// XBOX 0x0008c020 PC 0x00488880
static void EnemyHilSkeletonReset(sfObj *obj)
{
    EnemyHilWork *ew;
    int i;

    ew = EnemyObjWork(obj);
    for (i = 0; i < 3; i++) EnemyObjGetCharaBonePos(obj, hil_skeleton_num[i], ew->bpos[i]);
    sgVector3Sub(ew->bpos[i], ew->bpos[i - 1], ew->bpos[i - 2]);        /* the end: as far again as between the last two */
    sgVector3Add(ew->bpos[i], ew->bpos[i - 1], ew->bpos[i]);
    ew->viscosity = 0.0f;
}

// XBOX 0x0008c0a0 PC 0x00488920
static void EnemyHilSkeletonRelease(sfObj *obj)
{
    int i;
    for (i = 0; i < 3; i++) EnemyObjCharaBoneRelease(obj, hil_skeleton_num[i]);
}

// XBOX 0x0008e1c0 PC 0x0048ac30
static void EnemyHilMucusInit(sfObj *obj)
{
    EnemyHilWork *ew;
    sfObj *obj2;

    ew = EnemyObjWork(obj);
    if (!ew->mucus_obj) {
        obj2 = EnemySubObjAllocate();
        ew->mucus_obj = obj2;
        ew->mucus = EnemySubObjWorkAllocateAlign16(obj2, sizeof(EnemyHilMucus));
    }
    EnemyHilMucusReset(obj);
}

// XBOX 0x0008c0c0 PC 0x00488940
static void EnemyHilMucusReset(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyHilMucus *pm;
    sgVec4 ppos;
    int i;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaBonePos(obj, hil_skeleton_num[2], ppos);
    pm = ew->mucus;
    ppos[3] = 0.0f;
    for (i = 0; i < 36; i++) sgVectorCopy(pm->pos[i], ppos);
    for (i = 0; i < 13; i++) sgVectorCopy(pm->pos_m[i], ppos);
    pm->timer = 0.0f;
    pm->transparency = 0.0f;
}

// XBOX 0x0008f1e0 PC 0x0048bd30
void EnemyHilHandle(sfObj *obj)
{
    EnemyCondition cond;

    EnemyObjCommonHandle(obj);
    cond = EnemyObjCondition(obj);
    if (cond == ENEMY_CONDITION_DEAD) {
        if (EnemyObjStep(obj) == EN_HIL_STEP_CRUSH) EnemyHilControlCrush(obj);
        EnemyHilControlDead(obj);
    } else {
        EnemyHilControl(obj);
        EnemyHilSkeletonControl(obj);
        EnemyHilMucusControl(obj);
        EnemyHilHitCheck(obj);
    }
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) EnemyObjCharaDraw(obj);
    else EnemyObjCharaErase(obj);
}

// XBOX 0x0008e200 PC 0x0048ac70
void EnemyHilDraw(sfObj *obj)
{
    if (EnemyCheckConditionForDraw(obj)) {
        EnemyObjDrawCommonHandle(obj);
        if (EnemyObjAnimeNum(obj) == EN_HIL_ANM_CRUSH) EnemyHilCrushDraw(obj);
        else EnemyHilMucusDraw(obj);
        EnemySystemPutAway();
    }
}

// XBOX 0x0008e240 PC 0x0048acb0
void EnemyHilDestruct(sfObj *obj)
{
    EnemyHilWork *ew;

    EnemySystemPrepare();
    if (EnemyObjCharaPos(obj)[1] < EnemyGetAbyssHeightInScene()) {
        /* a dead one is forgotten half of the time, and then once in five times it never comes back; not if Henry leaves into the
           tunnel */
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD || sgMathRandF() < 0.5f || gamew.next_stage == GAME_STAGE_TUNNEL) {
            EnemyHilDataPreserve(obj);
        } else if (sgMathRandF() < 0.2f) {
            EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
        }
    }
    ew = EnemyObjWork(obj);
    if (ew->mucus_obj) EnemySubObjDestruct(ew->mucus_obj);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyAnimeDestruct(obj);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x0008c150 PC 0x004889f0
void EnemyHilDataPreserve(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyManageDataOne *pe;
    sfWork iu;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    ew = EnemyObjWork(obj);
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
    iu.si = ew->limit_type;
    pe->work[0] = iu;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        iu.si = ew->tex_type;
        pe->work[1] = iu;
        iu.f = ew->dir;
        pe->work[2] = iu;
        iu.f = ew->tex_rot;
        pe->work[3] = iu;
    }
}

// XBOX 0x0008c1e0 PC 0x00488a70
void EnemyHilDataExtract(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyManageDataOne *pe;
    float hp;

    ew = EnemyObjWork(obj);
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    ew->limit_type = pe->work[0].si;
    if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
        ew->tex_type = pe->work[1].si;
        ew->dir = pe->work[2].f;
        ew->tex_rot = pe->work[3].f;
        ew->dir_add = ew->dir;
        ew->drip_tex_type = 0;
    }
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_HIL_STEP_INIT);
}

/* What has it been hit by in this frame? Returns HIL_HIT_NONE if by nothing, or by a shot that is not clean, which does nothing; HIL_HIT_HURT if it
   was only hurt, HIL_HIT_CLEAN after a clean hit, which crushes it, HIL_HIT_SPRAY after the spray. Clean are: a finishing attack on the floor, a
   charged attack, any shot of the revolver, a thrust, the chainsaw, a shot of Henry's that is meant for this leech; of all other shots and attacks
   those that pass its middle at less than 15 cm, and hits that take its last health. */
// XBOX 0x0008c270 PC 0x00488b00
static int check_clean_hit(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyBattleDamage *bd;
    sgLine line;
    float *cpos;
    sgVec4 tpos;
    float d;
    int r;
    BattleAttackKind kind;
    BattleDamageType type;

    ew = EnemyObjWork(obj);
    cpos = EnemyObjCharaCenterPos(obj);
    bd = 0;
    r = HIL_HIT_NONE;
    while ((bd = EnemyBattleDamageCheckObj(obj, bd)) != 0) {
        kind = bd->kind;
        type = BattleDamageTypeGet(kind);
        if (BattleAttackIsFinish(kind)) {
            if (EnemyIsPlayerAttacking(ENEMY_PLAYER_TYPE_PLAYER, obj) == EN_FIGHT_THIS && ew->wall_normal[1] < -COS15) {
                EnemySoundCallT(obj, SE_HIL_FINISH);
                return HIL_HIT_CLEAN;
            }
        } else if (type == BDT_OTHER) {
            EnemyBattleReduceHP(obj, bd->damage);
            if (bd->kind == BAK_PLAYER_SPRAY) return HIL_HIT_SPRAY;
            return HIL_HIT_HURT;
        } else if (BattleAttackStrength(kind) == BATTLE_STRENGTH_CHARGED || BattleAttackAttributeGet(kind) == BAA_STAB || type == BDT_CHAINSAW ||
                   type == BDT_CHAINSAW_ST) {
            if (EnemySoundCheckFinish()) EnemySoundCallT(obj, SE_HIL_CRUSH);
            return HIL_HIT_CLEAN;
        } else if (type == BDT_GUN || type == BDT_REVOLVER) {
            if (EnemyIsPlayerAttacking(ENEMY_PLAYER_TYPE_PLAYER, obj) == EN_FIGHT_THIS) return HIL_HIT_CLEAN;
            sgVectorCopy(line.start, bd->pos);
            sgVector3Add(line.end, line.start, bd->dir);
            d = sgPointToInfiniteLineNearestPoint(cpos, &line, tpos);
            if (d < 30.0f) {
                if (EnemySoundCheckFinish()) EnemySoundCallT(obj, SE_HIL_CRUSH);
                return HIL_HIT_CLEAN;
            }
        } else if (kind >= BAK_PLAYER_TABLE_START && kind <= BAK_PLAYER_TABLE_END) {
            sgVectorCopy(line.start, bd->pos);
            sgVector3Add(line.end, line.start, bd->dir);
            EnemyBattleReduceHP(obj, bd->damage);
            d = sgPointToInfiniteLineNearestPoint(cpos, &line, tpos);
            if (d < 30.0f || EnemyBattleHP(obj) <= 0.0f) {
                if (EnemySoundCheckFinish()) EnemySoundCallT(obj, SE_HIL_CRUSH);
                return HIL_HIT_CLEAN;
            }
            r = HIL_HIT_HURT;
        }
    }
    return r;
}

/* keeps it in the area limit_type of its scene */
// XBOX 0x0008c4b0 PC 0x00488de0
static void limit_move(sfObj *obj)
{
    EnemyHilWork *ew;
    int type;
    const sgAABB *plp;

    ew = EnemyObjWork(obj);
    type = ew->limit_type;
    ew->is_limit = 0;
    if (type) {
        plp = 0;
        switch (EnemyNowStage()) {
        case GAME_STAGE_SUBWAY:
            plp = &limit_pos_sb10;
            break;
        case GAME_STAGE_WATER:
            switch (EnemyNowScene()) {
            case SCENE_MZ01_CORRIDOR_1F:
            case SCENE_MZ11_CORRIDOR_2F:
            case SCENE_MZ21_CORRIDOR_3F:
                plp = &limit_pos_mzx1;
                break;
            case 34:
                plp = &limit_pos_mz34;
                break;
            }
            break;
        case GAME_STAGE_BUILDING:
            switch (EnemyNowScene()) {
            case 6:
                plp = &limit_pos_bd06[type - 1];
                break;
            case 10:
                plp = &limit_pos_bd10[type - 1];
                break;
            case 11:
                plp = &limit_pos_bd11[type - 1];
                break;
            case SCENE_BD14_BAR:
                plp = &limit_pos_bd14[type - 1];
                break;
            }
            break;
        case GAME_STAGE_HOME:
            plp = &limit_pos_ie04;
            break;
        }
        if (plp) ew->is_limit = EnemyClLimitMove(obj, EnemyObjCharaCenterPos(obj), (sgAABB *)plp);
    }
}

// XBOX 0x0008f0e0 PC 0x0048bc30
static void EnemyHilControl(sfObj *obj)
{
    EnemyHilWork *ew;

    ew = EnemyObjWork(obj);
    if (ew->on_attack) {
        if (ew->on_attack == HIL_ATTACK_WALL && EnemyBattleAttackResult(obj, 0) != GB_HIT_RES_NONE) ew->attack_timer = 3.0f;
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = HIL_ATTACK_NONE;
    }
    switch (EnemyObjStep(obj)) {
    case EN_HIL_STEP_INIT:
        EnemyHilControlInit(obj);
        break;
    case EN_HIL_STEP_WANDER:
        EnemyHilControlWander(obj);
        break;
    case EN_HIL_STEP_APPROACH:
        EnemyHilControlApproach(obj);
        break;
    case EN_HIL_STEP_ESCAPE:
        EnemyHilControlEscape(obj);
        break;
    case EN_HIL_STEP_FALL:
        EnemyHilControlFall(obj);
        break;
    case EN_HIL_STEP_FALL2:
        EnemyHilControlFall2(obj);
        break;
    case EN_HIL_STEP_CRUSH:
        EnemyHilControlCrush(obj);
        break;
    }
    limit_move(obj);
}

// XBOX 0x0008c5f0 PC 0x00488f20
static void EnemyHilControlInit(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyClHitResult *cres;
    float *pos;
    float *rot;
    float scale;
    float scale2;

    ew = EnemyObjWork(obj);
    EnemyObjSetStep(obj, EN_HIL_STEP_WANDER);
    ew->dir = 0.0f;
    ew->dir_add = 0.0f;
    ew->now_speed = 0;
    ew->move_speed = 0.0f;
    ew->move_speed_add = 0.0f;
    ew->is_limit = 0;
    ew->on_attack = HIL_ATTACK_NONE;
    EnemyObjSetTargetHeight(obj, 0.0f);
    EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
    cres = EnemyClHitResultTmpNew();
    pos = EnemyObjCharaCenterPos(obj);
    rot = EnemyObjCharaRot(obj);
    scale = EnemyObjCharaScale(obj);
    scale2 = scale * 1.5f;
    if (!EnemyClCheckHitUnder(cres, pos, rot, scale2 * HIL_SIZE) && !EnemyClCheckHitUnder(cres, pos, rot, scale2 * 60.0f)) {
        EnemyObjSetStep(obj, EN_HIL_STEP_FALL2);
        sgVectorCopy(ew->wall_normal, (float *)en_vector_unit_y_minus);
    } else {
        EnemyClHitResultGetNormal(cres, ew->wall_normal);
    }
    EnemyClHitResultTmpDelete(cres);
    if (ew->wall_normal[1] < -COS75) EnemyClPartChangeRadius(obj, 0, scale * 30.0f);
    else EnemyClPartChangeRadius(obj, 0, scale * 60.0f);
}

/* What it does in all steps in which it crawls or lies: notices hits, hurts Henry from a wall, is trodden on, lets itself drop. Returns 1 if the
   caller is to do nothing more in this frame; as a rule it has another step then. */
// XBOX 0x0008c750 PC 0x00489070
static int common_control(sfObj *obj)
{
    EnemyHilWork *ew;
    float *pos;
    float *ppos;
    sgVec4 vec;
    EnemyClHitResult *cres;
    EnemyMeasureResult mres;
    float dt;
    float bsize;
    float *epos;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    bsize = EnemyObjCharaScale(obj) * HIL_SIZE;
    /* how easily it is hit. This overwrites the sizes that Init and the two falls set */
    if (EnemyIsPlayerWeaponAiming(ENEMY_PLAYER_TYPE_PLAYER)) EnemyClPartChangeRadius(obj, 0, 30.0f);
    else EnemyClPartChangeRadius(obj, 0, 60.0f);
    if (EnemyBattleDamageCheckObj(obj, 0)) {
        switch (check_clean_hit(obj)) {
        case HIL_HIT_CLEAN:
            ew->tex_type = sgMathRandF() < 0.5f ? 1 : 0;
            EnemyObjSetStep(obj, EN_HIL_STEP_CRUSH);
            return 1;
        case HIL_HIT_HURT:
            if (ew->wall_normal[1] < -COS15) break;
            if (EnemyObjStep(obj) != EN_HIL_STEP_FALL) EnemyObjSetStep(obj, EN_HIL_STEP_FALL);
            return 1;
        case HIL_HIT_SPRAY:
            if (EnemyObjStep(obj) == EN_HIL_STEP_WANDER || EnemyObjStep(obj) == EN_HIL_STEP_APPROACH) {
                EnemyObjSetStep(obj, EN_HIL_STEP_ESCAPE);
                return 1;
            }
            break;
        }
    }
    if (ew->wall_normal[1] < -COS15) {                  /* on the floor: somebody treads on it ... */
        if (EnemyMeasureTargetDistXZSq(ppos, pos) < bsize * bsize * 0.6f && sgMathAbsF(ppos[1] - pos[1]) < 10.0f &&
            EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER) && EnemyIsPlayerInAction(ENEMY_PLAYER_TYPE_PLAYER)) {
            ew->tex_type = (sgMathRandF() < 0.5f ? 1 : 0) * 2;
            if (EnemyBattleAttackStart(obj, 0, BAK_HIL_FLOOR, EnemyParameterAttackPoint(ENEMY_KIND_HIL, 0, HIL_ATTACK_FLOOR), 0.0f,
                                       SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
                EnemyBattleAttackChangePos(obj, 0, pos, bsize);
                ew->on_attack = HIL_ATTACK_FLOOR;
            }
            if (EnemySoundCheckFinish()) EnemySoundCallT(obj, SE_HIL_CRUSH);
            EnemyBattleSetLastHitKind(obj, BAK_PLAYER_FINISH);
            EnemyObjSetStep(obj, EN_HIL_STEP_CRUSH);
            return 1;
        }
        if (EnemyIsPlayerExistence(ENEMY_PLAYER_TYPE_HEROINE)) {        /* the same for Eileen */
            epos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_HEROINE);
            if (EnemyMeasureTargetDistXZSq(epos, pos) < bsize * bsize * 0.6f && sgMathAbsF(epos[1] - pos[1]) < 10.0f &&
                EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_HEROINE) && EnemyIsPlayerInAction(ENEMY_PLAYER_TYPE_HEROINE)) {
                ew->tex_type = (sgMathRandF() < 0.5f ? 1 : 0) * 2;
                if (EnemyBattleAttackStart(obj, 0, BAK_HIL_FLOOR, EnemyParameterAttackPoint(ENEMY_KIND_HIL, 0, HIL_ATTACK_FLOOR), 0.0f,
                                           SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
                    EnemyBattleAttackChangePos(obj, 0, pos, bsize);
                    ew->on_attack = HIL_ATTACK_FLOOR;
                }
                if (EnemySoundCheckFinish()) EnemySoundCallT(obj, SE_HIL_CRUSH);
                EnemyBattleSetLastHitKind(obj, BAK_PLAYER_EIL_HANDBAG_FINISH);
                EnemyObjSetStep(obj, EN_HIL_STEP_CRUSH);
                return 1;
            }
        }
        /* ... or Henry is on the floor below: it goes through to its own floor's underside and drops from there. Only one that has come to
           this floor during its step does that: WANDER makes it DYING in the next frame, APPROACH and ESCAPE only when they begin on a floor */
        if (EnemyObjCondition(obj) != ENEMY_CONDITION_DYING && sgMathRandF() < 0.1f && ppos[1] > pos[1] + 60.0f &&
            EnemyMeasureTargetDistXZSq(ppos, pos) < 300.0f * 300.0f) {
            cres = EnemyClHitResultTmpNew();
            sgVectorCopy(vec, pos);
            vec[1] += bsize * 2.0f;
            if (EnemyClCheckHitOnlyWall(cres, vec, pos)) EnemyClHitResultGetPos(cres, vec);
            EnemyClHitResultTmpDelete(cres);
            if (EnemyMeasureFloor(&mres, vec) && mres.normal[1] < -COS15 &&
                EnemyClCheckTargetSpace(mres.pos, mres.normal, bsize, 1.0f) == EN_CL_SPACE_CAN_CATCH) {
                sgVector3Sub(vec, vec, EnemyObjCharaCenterPos(obj));
                vec[1] += bsize;
                EnemyClAddMove(obj, vec);
                EnemyObjSetMode(obj, EN_HIL_MODE_THROUGH);
                EnemyObjSetStep(obj, EN_HIL_STEP_FALL2);
                return 1;
            }
        }
    } else if (ew->wall_normal[1] > COS15) {            /* on the ceiling: drops when he is below */
        if (sgMathRandF() < 0.1f && ppos[1] > pos[1] && EnemyMeasureTargetDistXZSq(ppos, pos) < 300.0f * 300.0f && EnemyMeasureFloor(&mres, pos) &&
            mres.normal[1] < -COS15 && EnemyClCheckTargetSpace(mres.pos, mres.normal, bsize, 1.0f) == EN_CL_SPACE_CAN_CATCH) {
            EnemyObjSetStep(obj, EN_HIL_STEP_FALL2);
            return 1;
        }
    } else {                                            /* on a wall */
        float d = bsize * 0.5f + 80.0f;
        if (EnemyMeasureTargetDistXZSq(ppos, pos) < d * d) {
            if (ew->attack_timer <= 0.0f) {
                if (EnemyBattleAttackStart(obj, 0, BAK_HIL_WALL, EnemyParameterAttackPoint(ENEMY_KIND_HIL, 0, HIL_ATTACK_WALL), 0.0f,
                                           SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
                    EnemyBattleAttackChangePos(obj, 0, pos, bsize * 0.5f);
                    ew->on_attack = HIL_ATTACK_WALL;
                }
            } else {
                ew->attack_timer -= dt;
            }
        } else {
            ew->attack_timer = 0.0f;
        }
    }
    return 0;
}

/* crawls on, in gentle bends; dir and move_speed wander about at random. At a wall or at its area's
   edge a bend it has begun (more than 5 degrees a frame) goes on until it is free */
// XBOX 0x0008cd70 PC 0x004896b0
static void common_move(sfObj *obj)
{
    EnemyHilWork *ew;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dt;
    float d;
    float speed;
    int f;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    f = 0;
    if (sgMathAbsF(ew->dir) < RAD(5)) {
        f = 1;
    } else if (!ew->is_limit) {
        if (!EnemyClCheckLastCollideMap(obj)) f = 1;
        else if (!EnemyClCheckHitSphereOnlyWallN(0, EnemyObjCharaPos(obj), EnemyObjCharaScale(obj) * HIL_SIZE + 10.0f, ew->wall_normal)) f = 1;
    }
    if (f) {
        d = sgMathDivSqrtF(RAD(5), EnemyObjCharaScale(obj));
        sgMathNoise1f(&ew->dir, &ew->dir_add, 0.0f, d, d, 0.1f, 0.9f);
    }
    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorY(vec, rot);
    sgQuatFromAxisAngle(trot, vec, ew->dir);
    sgQuatMul(rot, trot, rot);
    EnemyObjSetCharaRot(obj, rot);
    EnemyQuatToVectorZ(vec, rot);
    if (ew->now_speed) speed = EnemyParameterMoveSpeed2(ENEMY_KIND_HIL, 0);
    else speed = EnemyParameterMoveSpeed(ENEMY_KIND_HIL, 0);
    sgMathNoise1f(&ew->move_speed, &ew->move_speed_add, speed, speed * 0.3f, speed * 0.2f, 0.1f, 0.9f);
    ew->move_speed = sgMathMaxF(ew->move_speed, speed * 0.1f);
    if (ew->move_speed > speed) ew->viscosity = sgMathMinF(ew->viscosity + 0.05f, 0.7f);
    else ew->viscosity = sgMathMaxF(ew->viscosity - 0.05f, 0.0f);
    sgVector3Scale(vec, vec, ew->speed_scale * ew->move_speed * dt);
    EnemyClAddMove(obj, vec);
}

// XBOX 0x0008d020 PC 0x00489960
static void EnemyHilControlWander(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemySenseResult sres;

    if (common_control(obj)) return;
    ew = EnemyObjWork(obj);
    EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case WANDER_CRAWL:
        if (ew->wall_normal[1] < -COS15) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        if (sgMathRandF() < 0.002f) {                   /* rests for a while */
            EnemyHilSkeletonRelease(obj);
            EnemyObjSetAnimeNum(obj, ANIME_RESTART);
            EnemyAnimeSetInterWithTime(obj, EN_HIL_ANM_NT, 1.0f);
            EnemyAnimeSetSpeed(obj, 1.0f - sgMathRandF() * 0.5f);
            EnemyObjSetMode(obj, EN_HIL_MODE_ANIME);
            ew->timer = sgMathRandF() * 2.0f + 1.0f;
            EnemyObjNextSubStep(obj);
            return;
        }
        break;
    case WANDER_REST:
        ew->timer -= EnemySecondPerFrame();
        if (ew->timer < 0.0f && EnemyAnimeIsOver(obj)) {
            EnemyHilSkeletonReset(obj);
            EnemyAnimeStop(obj);
            EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
            ew->dir = 0.0f;
            ew->dir_add = 0.0f;
            ew->move_speed = 0.0f;
            ew->move_speed_add = 0.0f;
            if (sgMathRandF() < 0.125f) ew->now_speed = 1;
            else ew->now_speed = 0;
            EnemyObjPrevSubStep(obj);
        } else {
            EnemyAnimeProcess(obj);
        }
        return;
    }
    common_move(obj);
    if (EnemySenseSmellOfBlood(&sres, obj, 1000.0f)) EnemyObjSetStep(obj, EN_HIL_STEP_APPROACH);
}

/* to the pool of blood it smells */
// XBOX 0x0008d1e0 PC 0x00489b20
static void EnemyHilControlApproach(sfObj *obj)
{
    EnemyHilWork *ew;
    sgVec4 vec;
    float dir;
    float dt;                                           /* never read */
    EnemySenseResult sres;

    if (common_control(obj)) return;
    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
        EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
        if (ew->wall_normal[1] < -COS15) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        ew->now_speed = 0;
        EnemyObjNextSubStep(obj);
    }
    if (!EnemySenseSmellOfBlood(&sres, obj, 1000.0f)) {
        EnemyObjSetStep(obj, EN_HIL_STEP_WANDER);
        return;
    }
    sgVector3Sub(vec, sres.pos, EnemyObjCharaPos(obj));
    dir = EnemyVectorToAngleWithRot(vec, EnemyObjCharaRot(obj));
    ew->dir = EnemyCloseToTargetAngle(ew->dir, dir, RAD(3));
    common_move(obj);
}

/* away from the player and his spray */
// XBOX 0x0008d2e0 PC 0x00489c40
static void EnemyHilControlEscape(sfObj *obj)
{
    EnemyHilWork *ew;
    sgVec4 vec;
    float dir;
    float dt;

    if (common_control(obj)) return;
    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    if (EnemyObjSubStep(obj) == ENEMY_SUB_STEP_BEGIN) {
        EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
        EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
        if (ew->wall_normal[1] < -COS15) EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
        else EnemyObjSetCondition(obj, ENEMY_CONDITION_ESCAPE);
        ew->now_speed = 1;
        ew->timer = (sgMathRandF() + 1.0f) * 5.0f;
        EnemyObjNextSubStep(obj);
    }
    {
        float *ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
        sgVector3Sub(vec, EnemyObjCharaPos(obj), ppos);
    }
    dir = EnemyVectorToAngleWithRot(vec, EnemyObjCharaRot(obj));
    ew->dir = EnemyCloseToTargetAngle(ew->dir, dir, RAD(5));
    common_move(obj);
    ew->timer -= dt;
    if (ew->timer <= 0.0f) EnemyObjSetStep(obj, EN_HIL_STEP_WANDER);
}

/* Hit on a wall or a ceiling: it falls, bounces, lies on its back for up to ten seconds and turns over again. */
// XBOX 0x0008e310 PC 0x0048ad80
static void EnemyHilControlFall(sfObj *obj)
{
    EnemyHilWork *ew;
    sgVec4 rot;
    sgVec4 quat;
    sgVec4 pos;
    sgVec4 vec;
    sgVec4 vec2;
    sgVec4 nom;
    float dt;
    float d;
    float scale;
    float size;
    EnemyClHitResult *cres;

    ew = EnemyObjWork(obj);
    EnemyObjGetCharaCenterPos(obj, pos);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    scale = EnemyObjCharaScale(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyQuatToVectorY(vec, rot);
        sgVector3Scale(ew->move, vec, 200.0f);          /* against the wall: it bounces off below */
        sgVectorCopy(ew->old_pos, pos);
        EnemySoundTypeRemove(obj, EN_SOUND_TYPE_MUCUS);
        ew->move_speed = 0.0f;
        ew->limit_type = 0;
        ew->fall_sound = 0;
        cres = EnemyClHitResultTmpNew();
        if (EnemyClCheckHitUnder(cres, pos, rot, scale * 60.0f)) {
            EnemyClHitResultGetNormal(cres, nom);
            sgVector3Sub(vec, sg_vector_zero, nom);
            sgQuatFromVertices(quat, vec, sg_vector_unit_y);
            sgQuatMul(quat, quat, rot);
            EnemyQuatToVectorZ(vec, quat);
            ew->dir = sgVu0Atan(vec);
        } else {
            ew->dir = 0.0f;
        }
        EnemyClHitResultTmpDelete(cres);
        ew->dir_add = 0.0f;
        EnemyObjSetMode(obj, EN_HIL_MODE_FALL);
        EnemyHilSkeletonRelease(obj);
        EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
        EnemyAnimeSetForce(obj, EN_HIL_ANM_FALL);
        EnemyAnimeSetSpeed(obj, sgMathRandFs() * 0.5f + 1.0f);
        if (ew->mucus_obj) {
            EnemySubObjDestruct(ew->mucus_obj);
            ew->mucus_obj = 0;
            ew->mucus = 0;
        }
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyClExistPlayerMove(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case FALL_TURN:                                     /* turns level; the animation lays it on its back */
        sgQuatFromAxisAngle(quat, sg_vector_unit_y, ew->dir);
        d = ew->dir_add;
        ew->dir_add += dt * 2.0f;
        if (ew->dir_add >= 1.0f) {
            ew->dir_add = 1.0f;
            EnemyObjNextSubStep(obj);
            sgQuatCopy(rot, quat);
        } else {
            sgQuatSlerp(rot, rot, quat, (ew->dir_add - d) / (1.0f - d));
        }
        EnemyObjSetCharaRot(obj, rot);
    /* fall through */
    case FALL_DROP:                                     /* falls and bounces */
    case FALL_BOUNCE:                                   /* ... has touched the floor */
        ew->move[1] += dt * 1960.0f;
        d = EnemyGetAbyssHeightInScene() + 10.0f;
        if (pos[1] > d) {
            pos[1] = d;
            EnemyObjSetCharaCenterPos(obj, pos);
            if (ew->move[1] > 40.0f) {
                ew->move[0] *= 0.5f;
                ew->move[2] *= 0.5f;
                ew->move[1] = 40.0f;
                EnemyObjSetMode(obj, EN_HIL_MODE_BOUNCE);
            }
        }
        sgVectorCopy(vec2, ew->move);
        d = sgVector3Length(vec2);
        size = scale * HIL_SIZE;
        sgVector3Scale(vec, vec2, size / d + dt);
        sgVector3Add(vec, pos, vec);
        cres = EnemyClHitResultTmpNew();
        if (EnemyClCheckHitOnlyWall(cres, pos, vec)) {
            EnemyClHitResultGetNormal(cres, nom);
            sgVector3Abs(vec, vec2);
            sgVector3Mul(vec, vec, nom);
            sgVector3Scale(vec, vec, 2.0f);
            sgVector3Add(vec2, vec2, vec);
            sgVector3Scale(vec2, vec2, 0.3f);
            sgVectorCopy(ew->move, vec2);
            if (nom[1] < -COS45) {
                sgVectorCopy(ew->wall_normal, nom);
                EnemyObjSetMode(obj, EN_HIL_MODE_BOUNCE);
                EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                if (EnemyNowStage() == GAME_STAGE_BUILDING && EnemyNowScene() == SCENE_BD14_BAR && pos[1] < -100.0f) {
                    /* off what stands there, it seems: it is more than 100 above the floor */
                    if (EnemyObjType2(obj) == 1) ew->move[0] = 600.0f;
                    else ew->move[0] = -600.0f;
                }
                if (EnemyNowStage() == GAME_STAGE_WATER &&
                    (EnemyNowScene() == SCENE_MZ01_CORRIDOR_1F || EnemyNowScene() == SCENE_MZ11_CORRIDOR_2F ||
                     EnemyNowScene() == SCENE_MZ21_CORRIDOR_3F) &&
                    pos[1] < -100.0f) {
                    ew->move[0] = -400.0f;
                }
                if (EnemyObjSubStep(obj) == FALL_DROP) EnemyObjNextSubStep(obj);
                if (!ew->fall_sound) {
                    EnemySoundCallTX(obj, SE_HIL_LAND);
                    ew->fall_sound = 1;
                }
            }
        }
        EnemyClHitResultTmpDelete(cres);
        sgVector3Scale(vec, vec2, dt);
        EnemyClAddMove(obj, vec);
        sgVectorCopy(vec2, ew->old_pos);
        sgVectorCopy(ew->old_pos, pos);
        if (EnemyObjSubStep(obj) == FALL_BOUNCE) {
            sgVector3Sub(vec, pos, vec2);
            if (sgVector3Dot(vec, vec) < 10.0f) {
                ew->move_speed += dt;
                if (ew->move_speed >= 0.2f) {
                    EnemyClLanding(obj, size + 1.0f);
                    EnemyObjSetMode(obj, EN_HIL_MODE_ANIME);
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DYING);
                    EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
                    EnemyClIgnorePlayerMove(obj);
                    EnemyObjNextSubStep(obj);
                }
            }
        }
        break;
    case FALL_LANDED:                                   /* has come to rest */
        if (common_control(obj)) return;
        if (EnemyAnimeIsEnd(obj)) {
            EnemyAnimeStop(obj);
            if (EnemyBattleHP(obj) <= 0.0f) {           /* only the spray can have done that */
                ew->timer = sgMathRandF() * 5.0f + 3.0f;
                EnemyObjSetSubStep(obj, FALL_RISE);     /* BUG (original): FALL_DIE must have been meant. Nothing leads there, and it turns over
                                                           at once */
            } else {
                ew->timer = sgMathRandF() * 10.0f;
                EnemyObjNextSubStep(obj);
            }
        }
        break;
    case FALL_LIE:                                      /* lies on its back */
        if (common_control(obj)) return;
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyAnimeSetForce(obj, EN_HIL_ANM_RISE);
            EnemyObjNextSubStep(obj);
        }
        break;
    case FALL_RISE:                                     /* turns over again */
        if (EnemyAnimeIsEnd(obj)) {
            EnemyHilSkeletonReset(obj);
            EnemyAnimeStop(obj);
            EnemyHilMucusInit(obj);
            ew->dir = 0.0f;
            ew->dir_add = 0.0f;
            ew->move_speed = 0.0f;
            ew->move_speed_add = 0.0f;
            ew->now_speed = 0;
            EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
            EnemyObjSetStep(obj, EN_HIL_STEP_WANDER);
            EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUCUS);
            if (ew->wall_normal[1] < -COS75) EnemyClPartChangeRadius(obj, 0, scale * 30.0f);
            else EnemyClPartChangeRadius(obj, 0, scale * 60.0f);
        }
        break;
    case FALL_DIE:                                      /* dies; never reached */
        if (common_control(obj)) return;
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
            ew->tex_type = CRUSH_TEX_NONE;
            EnemyClDestruct(obj);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            EnemyManageHilDeflate();
        }
        break;
    }
    EnemyAnimeProcess(obj);
}

/* It has let itself drop, or has lost its hold: turns its feet to the floor below while it falls, and wanders on when it has landed. */
// XBOX 0x0008eb30 PC 0x0048b660
static void EnemyHilControlFall2(sfObj *obj)
{
    EnemyHilWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 trot;
    sgVec4 vec;
    float dt;
    float scale;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    scale = EnemyObjCharaScale(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CHASE);
        EnemyHilSkeletonRelease(obj);
        EnemyObjSetMode(obj, EN_HIL_MODE_FALL);
        EnemyClSetPriority(obj, EN_CL_PRIO_FEATHER);
        EnemyClExistPlayerMove(obj);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemySoundTypeRemove(obj, EN_SOUND_TYPE_MUCUS);
        if (ew->mucus_obj) {
            EnemySubObjDestruct(ew->mucus_obj);
            ew->mucus_obj = 0;
            ew->mucus = 0;
        }
        ew->limit_type = 0;
        EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
        EnemyAnimeSetFrame(obj, -1);
        EnemyAnimeProcess(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case FALL2_DROP:
        if (!EnemyMeasureMyFloor(&mres, obj)) {
            if (pos[1] > EnemyGetAbyssHeightInScene() + 60.0f) EnemyObjCommitSuicide(obj);
            else EnemyClFreeFall(obj);
            break;
        }
        sgVu0QuatAdjustToNormal(trot, rot, mres.normal);
        EnemyQuatLerpLimitAngle(rot, rot, trot, dt * RAD(720));
        EnemyObjSetCharaRot(obj, rot);
        EnemyQuatToVectorY(vec, rot);
        if (mres.dist > scale * HIL_SIZE + 10.0f || sgVector3Dot(vec, mres.normal) > -COS30 || EnemyClStickFloor(obj)) {
            sgVectorClear(vec);
            vec[1] = dt * 1960.0f;
            EnemyClAddMove(obj, vec);
        } else {
            EnemySoundCallTX(obj, SE_HIL_LAND);
            sgVectorCopy(ew->wall_normal, mres.normal);
            EnemyObjSetCharaRot(obj, trot);
            EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
            EnemyClIgnorePlayerMove(obj);
            EnemyHilSkeletonReset(obj);
            EnemyHilMucusInit(obj);
            EnemyObjSetMode(obj, EN_HIL_MODE_CRAWL);
            EnemyObjSetStep(obj, EN_HIL_STEP_WANDER);
            EnemySoundTypeEntry(obj, EN_SOUND_TYPE_MUCUS);
            if (ew->wall_normal[1] < -COS75) EnemyClPartChangeRadius(obj, 0, scale * 30.0f);
            else EnemyClPartChangeRadius(obj, 0, scale * 60.0f);
        }
        break;
    }
}

/* It is dead: a stain, which other leeches smell like a pool of blood. On a wall something runs down from it, for up to 2 m. */
// XBOX 0x0008d410 PC 0x00489d80
static void EnemyHilControlCrush(sfObj *obj)
{
    EnemyHilWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 vec;
    float s;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyBattleReduceHP(obj, EnemyBattleMaxHP(obj));
        EnemyBattleKilledCountUpByLastHitKind(obj);
        EnemyManageHilDeflate();
        EnemyHilSkeletonRelease(obj);
        EnemyObjSetMode(obj, EN_HIL_MODE_CRUSHED);
        EnemyAnimeSetForce(obj, EN_HIL_ANM_NT);
        EnemyAnimeSetForce(obj, EN_HIL_ANM_CRUSH);
        EnemySubObjDestruct(ew->mucus_obj);
        EnemySoundTypeRemove(obj, EN_SOUND_TYPE_MUCUS);
        EnemyClDestruct(obj);
        ew->mucus_obj = 0;
        ew->mucus = 0;
        ew->tex_rot = sgMathRandFs() * RAD(180);
        s = EnemyObjCharaScale(obj);
        s -= s * s * 0.1f;
        s *= crush_tex_size[ew->tex_type];
        if (EnemyNowStage() != GAME_STAGE_WATER) s = EnemyClGetTargetSpace(pos, ew->wall_normal, s, 1.0f);
        ew->dir = s;
        ew->dir_add = ew->dir * 0.25f;
        if (sgMathAbsF(ew->wall_normal[1]) < COS45) {   /* on a wall it runs down */
            ew->drip_tex_type = (sgMathRandF() < 0.5f ? 1 : 0) + CRUSH_TEX_DRIP;
            ew->drip_range = 0.0f;
            EnemyObjSetSubStep(obj, CRUSH_DRIP);
        } else {
            ew->drip_tex_type = 0;
            EnemyObjSetSubStep(obj, CRUSH_STAY);
        }
        EnemyEffectSetBloodPoolDummy(EnemyObjCharaPos(obj), ew->dir_add);
        break;
    case CRUSH_DRIP:
        ew->drip_range += EnemySecondPerFrame() * 10.0f;
        if (ew->drip_range > 400.0f) {
            ew->drip_range = 400.0f;
            EnemyObjNextSubStep(obj);
            break;
        }
        sgVector3Scale(vec, ew->wall_normal, 10.0f);
        sgVector3Add(tpos, pos, vec);
        EnemyCalcVerticalVector(vec, ew->wall_normal);
        sgVector3Neg(vec, vec);
        sgVector3Scale(vec, vec, ew->drip_range);
        sgVector3Add(vec, tpos, vec);
        if (EnemyClCheckHitOnlyWall(0, tpos, vec)) EnemyObjNextSubStep(obj);
        break;
    }
    EnemyAnimeProcess(obj);
}

static void EnemyHilControlDead(sfObj *obj) {}

/* each bone follows the one in front of it, as far as its limit lets it bend, and stays behind by `viscosity` */
// XBOX 0x0008d6b0 PC 0x0048a080
static void EnemyHilSkeletonControl(sfObj *obj)
{
    EnemyHilWork *ew;
    sgVec4 ppos;
    sgVec4 vec;
    sgVec4 uvec;
    sgVec4 rot;
    sgVec4 rrot;
    sgVec4 quat;
    sgBone *bone;
    sgBone *pbone;
    float d;
    float ang;
    float pang;
    float dist;
    float lim;
    float viscosity;
    float size;
    int i;

    if (EnemyObjMode(obj) != EN_HIL_MODE_CRAWL) return;
    ew = EnemyObjWork(obj);
    EnemyObjGetCharaPos(obj, ppos);
    EnemyObjGetCharaRot(obj, rot);
    EnemyQuatToVectorY(uvec, rot);
    sgQuatConjugate(rrot, rot);
    viscosity = ew->viscosity;
    if (ew->now_speed) viscosity *= 0.5f;
    pang = 0.0f;
    pbone = 0;
    size = EnemyObjCharaScale(obj);
    for (i = 0; i < 4; i++) {
        dist = size * hil_skeleton_dist[i];
        lim = size * hil_skeleton_limit[i];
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
        vec[1] = size * hil_skeleton_tall[i];
        sgQuatMulVector(vec, rot, vec);
        sgVector3Sub(vec, ppos, vec);
        sgVector3Lerp(ew->bpos[i], vec, ew->bpos[i], viscosity);
        if (i < 3) {
            bone = EnemyObjGetTargetCharaBone(obj, hil_skeleton_num[i]);
            sgBoneSetAbsTrans(bone, ew->bpos[i]);
        }
        if (pbone) {
            sgQuatFromAxisAngle(quat, uvec, ang);
            sgQuatMul(quat, quat, rot);
            sgBoneSetAbsRot(pbone, quat);
        }
        pbone = bone;
        sgVectorCopy(ppos, ew->bpos[i]);
        pang = ang;
    }
}

/* The trail: 20 times a second, 40 times at the faster speed, it notes where the leech's end is. */
// XBOX 0x0008d960 PC 0x0048a370
static void EnemyHilMucusControl(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyHilMucus *pm;
    sgVec4 vec;
    int i;
    float d;
    float dt;

    ew = EnemyObjWork(obj);
    if (!ew->mucus_obj) return;
    dt = EnemySecondPerFrame();
    pm = ew->mucus;
    if (EnemyObjMode(obj) > EN_HIL_MODE_ANIME) {        /* only for the one frame of MODE_THROUGH: FALL, FALL2 and CRUSH delete the trail at once */
        pm->transparency = sgMathMinF(pm->transparency + dt * 4.0f, 1.0f);
        return;
    }
    pm->timer += dt;
    if (ew->now_speed) pm->timer += dt;
    while (pm->timer >= 0.05f) {
        pm->timer -= 0.05f;
        for (i = 35; i > 0; i--) sgVectorCopy(pm->pos[i], pm->pos[i - 1]);
        sgVector3Sub(vec, ew->bpos[3], pm->pos[0]);
        d = sgVector3Dot(vec, vec);
        if (d < 1.0f / 65536.0f) {
            d = 0.0f;
        } else {
            d = sgMathSqrtF(d);
            sgVectorCopy(pm->pos[0], ew->bpos[3]);
        }
        pm->pos[0][3] = d;
    }
}

// XBOX 0x0008db20 PC 0x0048a530
static void EnemyHilHitCheck(sfObj *obj)
{
    int mode;
    EnemyHilWork *ew;
    sgPlane plane;

    mode = EnemyObjMode(obj);
    if (mode == EN_HIL_MODE_CRAWL) {
        if (!EnemyClStickFloor(obj)) {
            ew = EnemyObjWork(obj);
            EnemySetLightingOffByLasthitPolygon(obj);
            EnemyClGetLastHitPlane(&plane);
            ew->wall_normal[0] = plane.abcd[0];
            ew->wall_normal[1] = plane.abcd[1];
            ew->wall_normal[2] = plane.abcd[2];
        } else if (EnemyObjStep(obj) != EN_HIL_STEP_FALL && EnemyObjStep(obj) != EN_HIL_STEP_FALL2) {
            EnemyObjSetStep(obj, EN_HIL_STEP_FALL2);
        }
    } else {
        EnemySetLightingOffBySphereHit(obj, 60.0f);
    }
    switch (mode) {
    default:
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_W);
        break;
    case EN_HIL_MODE_CRUSHED:
    case EN_HIL_MODE_THROUGH:
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        break;
    case EN_HIL_MODE_BOUNCE:
    case EN_HIL_MODE_FALL:
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL);
        break;
    }
    EnemyClExecMoveCenter(obj);
}

/* the trail: a strip through 13 points. The first ones lie on its body, which is reckoned as 40 units (it is about 60), the others spread over the
   rest of the trail */
// XBOX 0x0008dc20 PC 0x0048a600
static void EnemyHilMucusDraw(sfObj *obj)
{
    sgVec4 pos;
    sgVec4 rot;
    EnemyHilWork *ew;
    EnemyHilMucus *pm;
    EnemyTexParameter tex;
    float scale;
    int c;
    sgVec4 ppos[5];                                     /* its body, from the head */
    int i;
    int n;
    int m;
    float d1;
    float d;                                            /* the body's share of the whole length */
    float dr1;
    float dr2;

    ew = EnemyObjWork(obj);
    if (!ew->mucus_obj) return;
    scale = EnemyObjCharaScale(obj);
    pm = ew->mucus;
    EnemyTexMucusParameterSet(&tex);
    if (pm->transparency > 0.0f) {
        if (pm->transparency >= 1.0f) return;
        c = 0x30 - ftoi(pm->transparency * 48.0f);
        EnemyEffectDrawBoardParallelWithWallSub(pm->pos_m, 13, ew->wall_normal, ew->direction, scale * 16.0f, 4.0f, &tex, c << 24 | 0x808080);
        return;
    }
    EnemyObjGetCharaPos(obj, pos);
    EnemyObjGetCharaRot(obj, rot);
    if (EnemyDotVectorWithCameraDir(pos, ew->wall_normal) < 0.0f) {
        sgVec4 vec;
        sgVec4 def;
        EnemyQuatToVectorZ(def, rot);
        sgVector3Scale(vec, def, scale * 32.0f);
        sgVector3Add(ppos[0], pos, vec);
        for (i = 0; i < 4; i++) sgVectorCopy(ppos[i + 1], ew->bpos[i]);
        n = 0;                                          /* where the trail begins: since then it has not moved */
        while (*(int *)&pm->pos[n][3] == 0) {
            n++;
            if (n >= 35) break;
        }
        d1 = 0.0f;
        for (i = n; i < 36; i++) d1 += pm->pos[i][3];
        dr1 = 4.0f;
        dr2 = itof(35 - n);
        if (d1 > 0.0f) {
            d = 40.0f / (40.0f + d1 / scale);
            dr1 = dr1 / d;
            dr2 = dr2 / (1.0f - d);
        } else {
            d = 1.0f;
        }
        sgVectorCopy(pm->pos_m[0], ppos[0]);
        for (i = 1; i <= 12; i++) {
            d1 = (float)i * (1.0f / 12.0f);
            if (d1 <= d) {
                d1 *= dr1;
                m = ftoi(d1);
                d1 -= itof(m);
                sgVector3Lerp(pm->pos_m[i], ppos[m], ppos[m + 1], d1);
            } else {
                d1 = (d1 - d) * dr2;
                m = ftoi(d1);
                d1 -= itof(m);
                m += n;
                sgVector3Lerp(pm->pos_m[i], pm->pos[m], pm->pos[m + 1], d1);
            }
        }
        /* sharp bends in three places or more: the trail runs on faster */
        if (EnemyEffectDrawBoardParallelWithWallSub(pm->pos_m, 13, ew->wall_normal, def, scale * 16.0f, 4.0f, &tex, 0x30808080) >= 3) {
            pm->timer += EnemySecondPerFrame();
        }
        sgVectorCopy(ew->direction, def);
    }
}

// XBOX 0x0008e040 PC 0x0048aa90
static void EnemyHilCrushDraw(sfObj *obj)
{
    EnemyHilWork *ew;
    EnemyTexParameter tex;
    sgVec4 pos;
    sgVec4 vec;
    float s;

    ew = EnemyObjWork(obj);
    if (ew->tex_type < 0 || ew->dir <= 0.0f) return;
    EnemyObjGetCharaPos(obj, pos);
    EnemyTexCrushHilParameterSet(&tex, ew->tex_type);
    s = sgMathMinF(ew->dir_add + ew->dir * 0.25f, ew->dir);
    ew->dir_add = s;
    EnemyEffectDrawStuckPolygonWithRot(pos, ew->wall_normal, s, s, ew->tex_rot, &tex, 0x80808080, 0);
    if (ew->drip_tex_type && ew->drip_range > 0.0f) {
        EnemyTexCrushHilParameterSet(&tex, ew->drip_tex_type);
        EnemyCalcVerticalVector(vec, ew->wall_normal);
        sgVector3Neg(vec, vec);
        sgVector3Scale(vec, vec, ew->drip_range * 0.5f);
        sgVector3Add(pos, pos, vec);
        EnemyEffectDrawStuckPolygonWithRot(pos, ew->wall_normal, 20.0f, ew->drip_range * 0.5f, 0.0f, &tex, 0x80808080, 0);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
