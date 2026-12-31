/* sh4/game/enemy/kabe/en_kabe_boss.c: the boss fight in scene 7 of the spiral stairs, against twelve Wall Men on poles.

   They go up and down in a wave (EnemyKabeBossTargetHeight), and one timer moves all of them (EnemyKabeBossGainTimer). One of them, chosen at random,
   is the true one (kb_true_boss). When he is hit all others stagger with him (steps ..._NT), and when he dies they die too. Any other can be hit and
   killed for himself, but that does not end the fight. If the scene begins again before it is won, there is a new true one, and all who still live
   are in full health.
   Afterwards two bodies come down on poles: objects with a character and nothing else (EnemyKabeBossEvent...).

   en_kabe.c hands over to this file those with the first status ENEMY_STATUS_BOSS. EnemyKabeBossHandle runs one step from kabeboss_jump_table
   (EnemyKabeBossStep in en_kabe.h), but only after EVENT_KABEBOSS_START. */
#include "en_kabe.h"

/* heights (y points down) */
#define POLE_LOW    (-METER(0.4f))          /* where they stay below */
#define POLE_GONE   (-METER(10.0f))         /* out of sight */
#define BODY_LOW    (-METER(3.0f))          /* where the two bodies stop */
#define POLE_RISE   METER(8.0f)             /* how far they rise at an even speed */
#define ATTACK_Y    (-METER(2.0f))          /* below this he can strike */
#define ATTACK_DIST METER(3.0f)             /* his reach */

/* sub steps (EnemyObjSubStep), named after their step. EnemyObjNextSubStep goes to the next number */
#define UPDOWN_MOVE        1
#define ATTACK_STRIKE      1                /* until he has hit somebody */
#define ATTACK_HAS_HIT     2
#define DAMAGE_STAND       1                /* these three, also of DAMAGE_NT: the KABE_HIT_... plus 1 */
#define DAMAGE_LIMP        2
#define DAMAGE_CHAINSAW    3
#define DAMAGE_TRUE_STANDS 4                /* the true one, in place of STAND */
#define DOWN_HANG          1
#define DOWN_RECOVER       2
#define DOWN_HAS_BEEN_HIT  3
#define DOWN_KILLED        4
#define DOWN_NT_LIMP       1                /* until the true one is dead (ENEMY_CONDITION_DEAD) */
#define DOWN_NT_CHAINSAW   2                /* the true one was killed by the chainsaw, which still holds him */

static sfObj *set_true_boss(void);
static void EnemyKabeBossAnimeSet(sfObj *obj, int anime);
static float EnemyKabeBossTargetHeight(sfObj *obj);
static float EnemyKabeBossMoveSpeed(void);
static void EnemyKabeBossMovePole(sfObj *obj);
static int EnemyKabeBossMovePoleFast(sfObj *obj);
static void EnemyKabeBossGainTimer(sfObj *obj);
static int EnemyKabeBossCheckTrueDamage(sfObj *obj);
static void EnemyKabeBossSetTrueDamage(void);
static void EnemyKabeBossSetTrueDead(void);
static void EnemyKabeBossControl(sfObj *obj);
static void EnemyKabeBossControlAppear(sfObj *obj);
static void EnemyKabeBossControlUpDown(sfObj *obj);
static void EnemyKabeBossControlAttack(sfObj *obj);
static void EnemyKabeBossControlDamage(sfObj *obj);
static void EnemyKabeBossControlDown(sfObj *obj);
static void EnemyKabeBossControlDead(sfObj *obj);
static void EnemyKabeBossControlDamageNT(sfObj *obj);
static void EnemyKabeBossControlDownNT(sfObj *obj);
static void EnemyKabeBossControlEvent(sfObj *obj);
static void EnemyEDKabeBossAdditionalDamageDown(void *obj, int result);
static void EnemyEDKabeBossRevival(void *obj, int result);
static void EnemyKabeBossEventConstruct(sfObj *obj);
static void EnemyKabeBossEventHandle(sfObj *obj);
static void EnemyKabeBossEventDestruct(sfObj *obj);
static void EnemyKabeBossEventDraw(sfObj *obj);

/* seconds, by the game's level (EnemyActionLevelNow), of which only 1 to 3 exist */
static const float kb_move_cycle[5] = { 16.0f, 14.0f, 12.0f, 10.0f, 8.0f };     /* once up and down */
static const float kb_stay_time[5] = { 5.0f, 4.0f, 3.0f, 2.0f, 2.0f };          /* of that, below */
/* where he can be hurt */
static const sgAABB damage_size = { { -100.0f, -700.0f, -40.0f, 0.0f }, { 100.0f, -200.0f, 100.0f, 0.0f } };

static EnemyKabeBossAnime kb_damage_anime;  /* how the true one was hurt last */
static int kb_reverse_flag;                 /* 1: the wave runs the other way */
static float kb_move_timer;                 /* seconds: where the first of them is in the cycle */
static float kb_move_timer3;                /* seconds; above 0: the wave is changing its direction */
static sfObj *kb_true_boss;
static float kb_move_timer2;                /* seconds until the wave changes its direction */
static int kb_all_number;                   /* how many there were when the scene began */

/* Chooses at random one of those that still live. */
// XBOX 0x000a3630 PC 0x0049e9a0
static sfObj *set_true_boss(void)
{
    int n;
    sfObj *tobj;
    float num = itof(kb_all_number);

    n = ftoi(num * sgMathRandF());
    tobj = 0;
    do {
        tobj = EnemyControlSearchObjKind(ENEMY_KIND_WALLMAN, tobj);
    } while (!tobj || EnemyObjCondition(tobj) == ENEMY_CONDITION_DEAD || n-- > 0);
    kb_true_boss = tobj;
    return tobj;
}

// XBOX 0x000a4bc0 PC 0x0049ff00
void EnemyKabeBossConstruct(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    EnemyManageEntryType etype;
    sgVec4 tpos;
    sgOBB obb;
    int n;

    EnemyObjConstruct(obj, ENEMY_KIND_WALLMAN);
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    EnemyObjSetCharaScale(obj, 2.0f);
    EnemyObjCharaConstruct(obj, KABE_MODEL_BOSS, KABE_MODEL_BOSS);
    EnemyObjSetParameterType(obj, KABE_PARAM_BOSS);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyKabeBossWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_WALLMAN, KABE_PARAM_BOSS), EnemyParameterEndurance(ENEMY_KIND_WALLMAN, KABE_PARAM_BOSS));
    EnemyObjSetCenterHeight(obj, METER(0.5f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_S_HEAVY, EN_CL_TYPE_THROUGH_WALL, METER(0.5f));
    sgOBBFromAABB(&obb, (sgAABB *)&damage_size);
    EnemyClPartSetObbFollowBone(obj, 0, -1, &obb, EN_CL_TTYPE_ENEMY_TARGET);
    if (!EnemyAnimeConstruct(obj, EN_KABEBOSS_ANM_NT)) {
        EnemyObjCommitSuicide(obj);
        return;
    }
    sfCharacterSetLightingOff(EnemyObjChara(obj), 0);
    EnemyControlEntry(obj);

    /* The fight is won: this one waits up there and makes the two bodies (EnemyKabeBossControlEvent). Only the true one is not marked as dead for
       good (EnemyKabeBossDestruct), so it is he, whether he is still remembered or not. */
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) {
        EnemyKabeBossDataExtract(obj);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD) {
            if (EVENT_FLAG_CHECK(EVENT_KABEBOSS_DEAD)) {
                EnemyObjGetCharaPos(obj, tpos);
                tpos[1] = POLE_GONE;
                EnemyObjSetCharaPos(obj, tpos);
                EnemyClResetPos(obj);
                kb_true_boss = obj;
                EnemyObjSetStep(obj, EN_KABEBOSS_STEP_EVENT);
                return;
            }
            EnemyObjCommitSuicide(obj);
        }
    } else if (EVENT_FLAG_CHECK(EVENT_KABEBOSS_DEAD)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjGetCharaPos(obj, tpos);
        tpos[1] = POLE_GONE;
        EnemyObjSetCharaPos(obj, tpos);
        EnemyClResetPos(obj);
        kb_true_boss = obj;
        EnemyObjSetStep(obj, EN_KABEBOSS_STEP_EVENT);
        return;
    }

    EnemyObjFlagSet(obj, ENEMY_FLAG_BLOOD_ENABLE);
    EnemyObjSetStep(obj, EN_KABEBOSS_STEP_APPEAR);

    /* what holds for all: each one sets it again, so the last one that is made settles it */
    n = EnemyControlNumber();
    ew->id = n - 1;
    kb_all_number = n;
    while (!set_true_boss());
    kb_move_timer = 0.0f;
    kb_move_timer2 = sgMathRandF() * 10.0f + 20.0f;
    kb_move_timer3 = 0.0f;
    kb_reverse_flag = 0;
    ew->local_time = 0.0f;
}

/* Before the fight begins they are neither moved nor drawn. */
// XBOX 0x000a4e00 PC 0x004a0140
void EnemyKabeBossHandle(sfObj *obj)
{
    if (!EVENT_FLAG_CHECK(EVENT_KABEBOSS_START)) return;
    EnemyObjCommonHandle(obj);
    EnemyKabeBossControl(obj);
    EnemyAnimeProcess(obj);
    EnemyClExecMove(obj);
    EnemySystemPutAway();
    EnemyObjCharaDrawNormalNormalize(obj);
}

void EnemyKabeBossDraw(sfObj *obj) {}

/* The dead, and after the fight all, never come back, but for the true one: he makes the two bodies. */
// XBOX 0x000a4e40 PC 0x004a0180
void EnemyKabeBossDestruct(sfObj *obj)
{
    EnemySystemPrepare();
    if (obj != kb_true_boss && (EnemyObjCondition(obj) == ENEMY_CONDITION_DEAD || EVENT_FLAG_CHECK(EVENT_KABEBOSS_DEAD))) {
        EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
    } else {
        EnemyKabeBossDataPreserve(obj);
    }
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

/* His health is not remembered. */
// XBOX 0x000a36a0 PC 0x0049ea10
void EnemyKabeBossDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
}

// XBOX 0x000a36c0 PC 0x0049ea30
void EnemyKabeBossDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    EnemyManageDataEraseDirect(pe);
}

/* Starts an animation. Strikes play at 30 to 100% of their speed, staggering at 70 to 100%. */
// XBOX 0x000a36f0 PC 0x0049ea60
static void EnemyKabeBossAnimeSet(sfObj *obj, int anime)
{
    int old_anime;
    float s;

    old_anime = EnemyObjAnimeNum(obj);
    switch (anime) {
    case EN_KABEBOSS_ANM_DIE:
        EnemyAnimeSetForce(obj, anime);
        return;
    }
    switch (anime) {
    case EN_KABEBOSS_ANM_ROD:
        if (anime == old_anime) return;
        EnemyAnimeSet(obj, anime);
        break;
    case EN_KABEBOSS_ANM_DMH1: case EN_KABEBOSS_ANM_DMP1: case EN_KABEBOSS_ANM_DMP2: case EN_KABEBOSS_ANM_DMP3: case EN_KABEBOSS_ANM_DMS1:
    case EN_KABEBOSS_ANM_DMS2: case EN_KABEBOSS_ANM_XXP1: case EN_KABEBOSS_ANM_XXP2: case EN_KABEBOSS_ANM_XXS1: case EN_KABEBOSS_ANM_XXG1:
    case EN_KABEBOSS_ANM_XXG2: case EN_KABEBOSS_ANM_DDM:
        EnemyAnimeSetForce(obj, anime);
        break;
    case EN_KABEBOSS_ANM_ATT1: case EN_KABEBOSS_ANM_ATT2: case EN_KABEBOSS_ANM_ATT3: case EN_KABEBOSS_ANM_ATT4: case EN_KABEBOSS_ANM_ATT5:
        if (anime == old_anime) EnemyObjSetAnimeNum(obj, ANIME_RESTART);
    /* fall through */
    default:
        EnemyAnimeSet(obj, anime);
        break;
    }

    s = 1.0f;
    switch (anime) {
    case EN_KABEBOSS_ANM_DMH1: case EN_KABEBOSS_ANM_DMP1: case EN_KABEBOSS_ANM_DMP2: case EN_KABEBOSS_ANM_DMP3: case EN_KABEBOSS_ANM_DMS1:
    case EN_KABEBOSS_ANM_DMS2:
        s -= sgMathRandF() * 0.3f;
        break;
    case EN_KABEBOSS_ANM_ATT1: case EN_KABEBOSS_ANM_ATT2: case EN_KABEBOSS_ANM_ATT3:
        EnemyAnimeSetFrame(obj, 8);
    /* fall through */
    case EN_KABEBOSS_ANM_ATT4: case EN_KABEBOSS_ANM_ATT5:
        s -= sgMathRandF() * 0.7f;
        break;
    }
    EnemyAnimeSetSpeed(obj, s);
}

/* Returns the y he should have now. One cycle: he stays below, rises 8 m at an even speed, goes on rising ever slower, and comes down in the same way.
   He turns at about 16, 12 and 10 m on easy, normal and hard. The higher the level, the slower he moves but the shorter the cycle. */
// XBOX 0x000a3800 PC 0x0049eb70
static float EnemyKabeBossTargetHeight(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    float t;
    float mc;
    float tn;
    int al;

    /* t: the seconds of his cycle that are over */
    ew = EnemyObjWork(obj);
    al = EnemyActionLevelNow();
    mc = kb_move_cycle[al];
    t = kb_move_timer + mc * (itof(ew->id) / itof(kb_all_number));
    while (t >= mc) t -= mc;

    /* from here on t becomes the way he has risen, as a share of POLE_RISE */
    tn = kb_stay_time[al];
    if (t < tn) {
        t = 0.0f;
    } else {
        t -= tn;
        mc -= tn;
        if (t >= mc * 0.5f) t = mc - t;     /* on his way down: as on his way up, backwards */
        t *= 2.0f;
        mc -= tn * 2.0f;                    /* now twice the time in which he rises evenly, as t is twice the time */
        if (t > mc) {                       /* the slow part takes the time tn: added up in frames, each a little shorter than the one before */
            t = (t - mc) * 0.5f * 30.0f;
            t -= t * (1.0f / 30.0f) * (t + 1.0f) * (0.5f / tn);
            t = 1.0f / 30.0f * t / mc + 1.0f;
        } else {
            t /= mc;
        }
    }
    return POLE_LOW - t * POLE_RISE;
}

/* the speed of the even part of the way, for one second */
static float EnemyKabeBossMoveSpeed(void)
{
    float t;
    int al;
    al = EnemyActionLevelNow();
    t = POLE_RISE * 2.0f / (kb_move_cycle[al] - kb_stay_time[al] * 3.0f);
    return t;
}

/* Moves him to where the wave wants him. When he has come down there is a sound, and he bounces up by 10 cm for one frame. */
// XBOX 0x000a3930 PC 0x0049ec90
static void EnemyKabeBossMovePole(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    float *pos;
    sgVec4 vec;
    float th;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    th = EnemyKabeBossTargetHeight(obj);
    sgVectorClear(vec);
    vec[1] = th - pos[1];
    if (vec[1] < 0.0f) {
        if (pos[1] < -METER(2.0f)) ew->landing = 0;
    } else if (vec[1] == 0.0f && th >= POLE_LOW && !ew->landing) {
        EnemySoundCallTX(obj, SE_KABE_STOP);
        ew->landing = 1;
        vec[1] -= METER(0.1f);
    }
    EnemyClAddMoveDirect(obj, vec);
}

/* The same for one who has fallen behind: at most at double speed. Returns 1 when he is back in his place in the wave. */
// XBOX 0x000a3a00 PC 0x0049ed90
static int EnemyKabeBossMovePoleFast(sfObj *obj)
{
    EnemyKabeBossWork *ew;                  /* never read */
    float *pos;
    sgVec4 vec;
    float d;
    float th;
    float ms;
    int r;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaPos(obj);
    th = EnemyKabeBossTargetHeight(obj);
    ms = EnemyKabeBossMoveSpeed() * EnemySecondPerFrame() * 2.0f;
    d = th - pos[1];
    sgVectorClear(vec);
    r = 0;
    if (sgMathAbsF(d) < ms) {
        vec[1] = d;
        r = 1;
    } else if (d > 0.0f) {
        vec[1] = ms;
    } else {
        vec[1] = -ms;
    }
    EnemyClAddMoveDirect(obj, vec);
    return r;
}

/* Moves the wave on. Only the true one does it, and only in the steps APPEAR, UPDOWN and ATTACK: while he staggers the wave stands still. Every 5 to 30
   seconds it changes its direction: it gets slower, stops, and runs backwards. */
// XBOX 0x000a3b00 PC 0x0049ee70
static void EnemyKabeBossGainTimer(sfObj *obj)
{
    float dt;
    float d;
    float mc;
    float rt;

    if (obj != kb_true_boss) return;
    dt = EnemySecondPerFrame();
    mc = kb_move_cycle[EnemyActionLevelNow()];
    rt = kb_stay_time[EnemyActionLevelNow()] * 2.0f;
    d = kb_reverse_flag ? -dt : dt;
    kb_move_timer3 -= dt;
    if (kb_move_timer3 > 0.0f) d *= 1.0f - kb_move_timer3 * (2.0f / rt);        /* d turns from its old direction to the new one */
    kb_move_timer += d;
    while (kb_move_timer >= mc) kb_move_timer -= mc;
    while (kb_move_timer < 0.0f) kb_move_timer += mc;
    kb_move_timer2 -= dt;
    if (kb_move_timer2 <= 0.0f) {
        kb_reverse_flag ^= 1;
        kb_move_timer2 = sgMathRandF() * 25.0f + 5.0f;
        kb_move_timer3 = rt;
    }
}

/* For all but the true one: does what happens to him. Returns 1 if he has been hit, 2 if he has been killed, else 0; nobody asks for the result. */
// XBOX 0x000a3c30 PC 0x0049efa0
static int EnemyKabeBossCheckTrueDamage(sfObj *obj)
{
    int c;

    if (obj == kb_true_boss) return 0;
    c = EnemyCommunicationTribe(ENEMY_KIND_WALLMAN, EnemyObjCharaPos(obj));
    if (!c) return 0;
    switch (EnemyCommunicationGetCommand(c)) {
    case ENEMY_COM_DAMAGE:
        EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DAMAGE_NT);
        return 1;
    case ENEMY_COM_DEAD:
        EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DOWN_NT);
        return 2;
    }
    return 0;
}

/* These two tell the others, wherever they are: that he has been hit (heard in the next frame only), and that he has been killed (for 10 seconds). */
static void EnemyKabeBossSetTrueDamage(void)
{
    EnemyCommunicationSet(kb_true_boss, ENEMY_KIND_WALLMAN, ENEMY_COM_DAMAGE, EnemyObjCharaPos(kb_true_boss), METER(50.0f), 0.0f);
}

// XBOX 0x000a3c90 PC 0x0049f000
static void EnemyKabeBossSetTrueDead(void)
{
    EnemyCommunicationSet(kb_true_boss, ENEMY_KIND_WALLMAN, ENEMY_COM_DEAD, EnemyObjCharaPos(kb_true_boss), METER(50.0f), 10.0f);
}

/* in the order of EnemyKabeBossStep */
static void (*kabeboss_jump_table[EN_KABEBOSS_STEP_MAX])(sfObj *) = {
    EnemyKabeBossControlAppear, EnemyKabeBossControlUpDown, EnemyKabeBossControlAttack, EnemyKabeBossControlDamage, EnemyKabeBossControlDown,
    EnemyKabeBossControlDead, EnemyKabeBossControlDamageNT, EnemyKabeBossControlDownNT, EnemyKabeBossControlEvent
};

// XBOX 0x000a3cc0 PC 0x0049f030
static void EnemyKabeBossControl(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    int step;
    float h;
    float s;

    ew = EnemyObjWork(obj);
    step = EnemyObjStep(obj);

    /* interrupted in the middle of an attack */
    if (ew->on_attack && step != EN_KABEBOSS_STEP_ATTACK) {
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
    }
    kabeboss_jump_table[step](obj);
    EnemyBattleAutoRecover(obj);

    /* the higher he is, the less he is in the player's way: not at all from 1.6 m above the lowest point on.
       (480 is 2.4 m; METER(2.4f) has another last digit.) */
    h = EnemyObjCharaPos(obj)[1];
    s = 0.0f;
    if (h > -480.0f) s = (1.0f - (POLE_LOW - h) * 0.0025f) * METER(0.5f);
    if (s < 20.0f) {
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
    } else {
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_WALL);
        EnemyClMovePartChangeSize(obj, s);
    }
}

/* Goes back to his place in the wave. */
// XBOX 0x000a3d80 PC 0x0049f0e0
static void EnemyKabeBossControlAppear(sfObj *obj)
{
    EnemyKabeBossWork *ew;                  /* never read */
    sgVec4 tpos;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_NT);
        EnemyObjGetCharaPos(obj, tpos);
        tpos[1] = -METER(1.8f);             /* one aims at this height, wherever he is on his pole */
        EnemyObjSetTargetPos(obj, tpos);
        EnemyObjNextSubStep(obj);
        break;
    }
    if (EnemyKabeBossMovePoleFast(obj)) EnemyObjSetStep(obj, EN_KABEBOSS_STEP_UPDOWN);
    EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABEBOSS_STEP_DAMAGE);
    EnemyKabeBossGainTimer(obj);
}

/* Moves with the wave. When he is low enough and Henry is within reach, he strikes. */
// XBOX 0x000a3e20 PC 0x0049f180
static void EnemyKabeBossControlUpDown(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_CAUTION);
        EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_NT);
        EnemyObjNextSubStep(obj);
        break;
    case UPDOWN_MOVE:
        if (EnemyObjCharaPos(obj)[1] > ATTACK_Y && EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < ATTACK_DIST &&
            EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER)) {
            EnemyObjSetStep(obj, EN_KABEBOSS_STEP_ATTACK);
        }
        break;
    }
    EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABEBOSS_STEP_DAMAGE);
    EnemyKabeBossGainTimer(obj);
    EnemyKabeBossMovePole(obj);
    EnemyKabeBossCheckTrueDamage(obj);
}

/* Strikes while he goes on moving with the wave, and again if Henry is still within reach afterwards. The choice of the strike is that of
   EnemyKabeControlAttackA. What hurts is a ball of 1 m around his head or one hand, in frames 13 to 29 of the animation, and once at most.
   BUG (original): EnemyParameterAttackPoint wants the number of the attack, 1 to 3, but tp is 0, 1 or 2, and 0 gives the same as 1. So ATT1 and ATT2
   do as much damage as the head butt. */
// XBOX 0x000a3ed0 PC 0x0049f230
static void EnemyKabeBossControlAttack(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    sgVec4 bpos;
    BattleAttackKind ak;
    int bn;                                 /* the bone that hits */
    int tp;                                 /* which of EnemyParameterAttackPoint */
    float r;
    float d;
    int anime;

    ew = EnemyObjWork(obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_BATTLE);
        r = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
        d = EnemyQuatToAngle(EnemyObjCharaRot(obj));
        d = sgMathAngleRegulateF(r - d);
        r = sgMathRandF();
        if (sgMathAbsF(d) < RAD(15)) {
            if (r < 0.5f) anime = EN_KABEBOSS_ANM_ATT3;
            else if (r < 0.8f) anime = EN_KABEBOSS_ANM_ATT4;
            else if (r < 0.9f) anime = EN_KABEBOSS_ANM_ATT1;
            else anime = EN_KABEBOSS_ANM_ATT2;
        } else if (d < 0.0f) {
            if (r < 0.8f) anime = EN_KABEBOSS_ANM_ATT1;
            else anime = EN_KABEBOSS_ANM_ATT4;
        } else {
            if (r < 0.7f) anime = EN_KABEBOSS_ANM_ATT5;
            else if (r < 0.9f) anime = EN_KABEBOSS_ANM_ATT2;
            else anime = EN_KABEBOSS_ANM_ATT1;
        }
        EnemyKabeBossAnimeSet(obj, anime);
        EnemySoundCallT(obj, SE_KABE_ATTACK);
        EnemyObjNextSubStep(obj);
        break;
    case ATTACK_STRIKE:
    case ATTACK_HAS_HIT:
        if (EnemyAnimeIsEndSoon(obj, EnemyObjAnimeNum(obj) <= EN_KABEBOSS_ANM_ATT3 ? 0.5f : 0.2f)) {
            if (EnemyObjCharaPos(obj)[1] > ATTACK_Y && EnemyPlayerDistanceXZ(obj, ENEMY_PLAYER_TYPE_PLAYER) < ATTACK_DIST &&
                EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER)) {
                EnemyObjSetSubStep(obj, ENEMY_SUB_STEP_BEGIN);
            } else {
                EnemyObjSetStep(obj, EN_KABEBOSS_STEP_UPDOWN);
            }
        }
        break;
    }
    EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABEBOSS_STEP_DAMAGE);
    EnemyKabeBossGainTimer(obj);
    EnemyKabeBossMovePole(obj);
    EnemyKabeBossCheckTrueDamage(obj);

    if (EnemyObjSubStep(obj) == ATTACK_STRIKE) {
        switch (EnemyObjAnimeNum(obj)) {
        case EN_KABEBOSS_ANM_ATT1:
            bn = KABE_BONE_HAND1;
            ak = BAK_KABE_SIDEBLOW;
            tp = 0;
            break;
        case EN_KABEBOSS_ANM_ATT2:
            bn = KABE_BONE_HAND2;
            ak = BAK_KABE_BRINGDOWN;
            tp = 0;
            break;
        default:
            bn = KABE_BONE_HEAD;
            ak = BAK_KABE_HEADBUTT;
            tp = 1;
            break;
        case EN_KABEBOSS_ANM_ATT4:
            bn = KABE_BONE_HAND1;
            ak = BAK_KABE_BRINGDOWN;
            tp = 2;
            break;
        case EN_KABEBOSS_ANM_ATT5:
            bn = KABE_BONE_HAND2;
            ak = BAK_KABE_STRIKE;
            tp = 2;
            break;
        }

        if (EnemyAnimeNowFrame(obj) >= 13) {
            if (EnemyAnimeNowFrame(obj) >= 30) {
                if (ew->on_attack) {
                    EnemyBattleAttackEnd(obj, 0);
                    ew->on_attack = 0;
                }
            } else {
                switch (EnemyBattleAttackStart(obj, 0, ak, EnemyParameterAttackPoint(ENEMY_KIND_WALLMAN, KABE_PARAM_BOSS, tp), -1.0f,
                                               SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_MOVE)) {
                case EN_ATTACK_START_NEW:
                    ew->on_attack = 1;
                /* fall through */
                case EN_ATTACK_START_GOES_ON:
                    if (EnemyBattleAttackResultIsPlayerHit(obj, 0)) {
                        EnemyBattleAttackEnd(obj, 0);
                        ew->on_attack = 0;
                        EnemyObjNextSubStep(obj);
                    } else {
                        EnemyObjGetCharaBonePos(obj, bn, bpos);
                        EnemyBattleAttackChangePos(obj, 0, bpos, 200.0f);
                    }
                    break;
                }
            }
        }
    }
}

/* Starts the animation for a hit and returns what it does to him, a KABE_HIT_... The true one (tb) stands every hit but the chainsaw's as long as he
   lives: EnemyKabeBossControlDamage gives him his endurance back first. */
// XBOX 0x000a4250 PC 0x0049f5b0
static int set_damage_anime(sfObj *obj, EnemyBattleDamage *bd)
{
    int anime;
    int d;
    int tb;

    tb = obj == kb_true_boss;
    d = EnemyBattleEndurance(obj) <= 0.0f;
    switch (bd->type) {
    default:
        anime = d ? EN_KABEBOSS_ANM_XXP1 : EnemyBattleDamageStrength(bd->type) ? EN_KABEBOSS_ANM_DMP2 : EN_KABEBOSS_ANM_DMH1;
        break;
    case BDT_GUN:
        anime = d ? EN_KABEBOSS_ANM_XXG1 : EN_KABEBOSS_ANM_DMP1;
        break;
    case BDT_BAT:
    case BDT_CLUB:
        anime = d ? EN_KABEBOSS_ANM_XXP2 : EN_KABEBOSS_ANM_DMP3;
        break;
    case BDT_BAT_ST:
    case BDT_CLUB_ST:
        anime = d ? EN_KABEBOSS_ANM_XXS1 : EN_KABEBOSS_ANM_DMS1;
        break;
    case BDT_BOTTLE:
        anime = d ? EN_KABEBOSS_ANM_XXP1 : EN_KABEBOSS_ANM_DMP2;
        break;
    case BDT_BOTTLE_ST:
        anime = d ? EN_KABEBOSS_ANM_XXS1 : EN_KABEBOSS_ANM_DMS2;
        break;
    case BDT_SCOOP:
    case BDT_HATCHET:
        anime = d ? EN_KABEBOSS_ANM_XXP2 : EN_KABEBOSS_ANM_DMP3;
        break;
    case BDT_PICK:
        if (tb && !d) {
            anime = EN_KABEBOSS_ANM_DMP3;
        } else {
            d = KABE_HIT_LIMP;
            anime = EN_KABEBOSS_ANM_XXG2;
        }
        break;
    case BDT_REVOLVER:
    case BDT_SCOOP_ST:
    case BDT_HATCHET_ST:
    case BDT_PICK_ST:
        if (tb && !d) {
            anime = EN_KABEBOSS_ANM_DMS2;
        } else {
            d = KABE_HIT_LIMP;
            anime = EN_KABEBOSS_ANM_XXG1;
        }
        break;
    case BDT_STUNGUN:
        anime = d ? EN_KABEBOSS_ANM_XXP1 : EN_KABEBOSS_ANM_DMS2;
        break;
    case BDT_CHAINSAW:
    case BDT_CHAINSAW_ST:
        d = KABE_HIT_CHAINSAW;
        anime = EN_KABEBOSS_ANM_XXC1;
        break;
    }
    EnemyKabeBossAnimeSet(obj, anime);
    return d;
}

/* He has been hit. The true one takes only half of the damage, does not go limp before he is dead, and tells the others. */
// XBOX 0x000a4430 PC 0x0049f790
static void EnemyKabeBossControlDamage(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    float dt;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_KABE_DAMAGE);
        else EnemySoundCallTR(obj, SE_KABE_DAMAGE_S, 1.0f);
        if (obj == kb_true_boss) bd.damage *= 0.5f;
        EnemyBattleReduceHP(obj, bd.damage);
        if (obj == kb_true_boss) EnemyBattleAddEndurance(obj, EnemyBattleMaxEndurance(obj));
        EnemyObjSetSubStep(obj, set_damage_anime(obj, &bd) + DAMAGE_STAND);
        if (obj == kb_true_boss) {
            kb_damage_anime = EnemyObjAnimeNum(obj);
            if (EnemyBattleHP(obj) <= 0.0f) EnemyKabeBossSetTrueDead();
            else EnemyKabeBossSetTrueDamage();
            if (EnemyObjSubStep(obj) == DAMAGE_STAND) EnemyObjSetSubStep(obj, DAMAGE_TRUE_STANDS);
        }
        ew->timer = 0.0f;
        break;
    case DAMAGE_STAND:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABEBOSS_STEP_APPEAR);
        break;
    case DAMAGE_LIMP:                       /* meanwhile he cannot be hurt */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABEBOSS_STEP_DOWN);
        break;
    case DAMAGE_CHAINSAW:                   /* shaken by the chainsaw, until half a second after its last hit */
        ew->timer += dt;
        if (ew->timer >= 0.5f) {
            if (obj == kb_true_boss && EnemyBattleHP(obj) > 0.0f) {
                EnemyObjSetStep(obj, EN_KABEBOSS_STEP_APPEAR);
                break;
            }
            if (obj == kb_true_boss) kb_damage_anime = EN_KABEBOSS_ANM_XXC2;
            EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_XXC2);
            EnemyObjSetSubStep(obj, DAMAGE_LIMP);
        }
        break;
    case DAMAGE_TRUE_STANDS:                /* is ready again half a second sooner */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEndSoon, obj, obj, EN_KABEBOSS_STEP_APPEAR);
        break;
    }

    if (EnemyObjSubStep(obj) != DAMAGE_LIMP) EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABEBOSS_STEP_DAMAGE);
    EnemyKabeBossCheckTrueDamage(obj);
}

/* Hangs limp for 10 to 20 seconds and goes up out of reach; if he is hit meanwhile he stays at that height. Then he recovers, and gets half of his
   endurance as health. When the true one is hit in this time, he takes part in that and is back in the fight at once. */
// XBOX 0x000a4eb0 PC 0x004a01f0
static void EnemyKabeBossControlDown(sfObj *obj)
{
    EnemyKabeBossWork *ew;
    float dt;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:              /* the only way for the true one to come here: he is dead */
        if (EnemyBattleHP(obj) <= 0.0f) {
            if (obj == kb_true_boss) EVENT_FLAG_ON(EVENT_KABEBOSS_DEAD);
            EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DEAD);
            EnemyBattleKilledCountUpByLastHitKind(obj);
            return;
        }
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyObjTargetPosIsCenter(obj);
        ew->timer = sgMathRandF() * 10.0f + 10.0f;
        EnemyObjNextSubStep(obj);
        break;
    case DOWN_HANG:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_UPU);
            EnemyObjNextSubStep(obj);
        }
        break;
    case DOWN_RECOVER:                      /* now he cannot be hurt */
        EnemyEventSet(EnemyEDAnimeIsEnd, obj, EnemyEDKabeBossRevival, obj);
        break;
    case DOWN_HAS_BEEN_HIT:
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_UPU);
            EnemyObjSetSubStep(obj, DOWN_RECOVER);
        }
        if (EnemyObjAnimeNum(obj) == EN_KABEBOSS_ANM_DDM && EnemyAnimeIsEnd(obj)) EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_ROD);
        break;
    case DOWN_KILLED:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABEBOSS_STEP_DEAD);
        return;
    }

    EnemyKabeBossCheckTrueDamage(obj);
    if (EnemyObjSubStep(obj) != DOWN_RECOVER) {
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDKabeBossAdditionalDamageDown, obj);
        if (EnemyObjSubStep(obj) == DOWN_HANG && EnemyObjCharaPos(obj)[1] > POLE_LOW - POLE_RISE) {
            sgVec4 vec;
            sgVectorClear(vec);
            vec[1] = -(EnemyKabeBossMoveSpeed() * dt);
            EnemyClAddMove(obj, vec);
        }
    } else {
        EnemyKabeBossMovePoleFast(obj);
    }
}

/* Is drawn up out of sight. The others are then removed; the true one stays there and goes on to EVENT. */
// XBOX 0x000a4680 PC 0x0049f9d0
static void EnemyKabeBossControlDead(sfObj *obj)
{
    EnemyKabeBossWork *ew;                  /* never read */
    sgVec4 vec;
    float dt;
    float ms;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyObjTargetPosIsCenter(obj);
        EnemyObjNextSubStep(obj);
        break;
    }
    ms = EnemyKabeBossMoveSpeed() * dt;
    sgVectorClear(vec);
    vec[1] = -ms;
    EnemyClAddMove(obj, vec);
    if (EnemyObjCharaPos(obj)[1] < POLE_GONE) {
        if (obj == kb_true_boss) EnemyObjSetStep(obj, EN_KABEBOSS_STEP_EVENT);
        else EnemyObjCommitSuicide(obj);
    }
}

/* Staggers because the true one has been hit; it costs him nothing. */
// XBOX 0x000a4760 PC 0x0049faa0
static void EnemyKabeBossControlDamageNT(sfObj *obj)
{
    EnemyObjWork(obj);
    EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyKabeBossAnimeSet(obj, kb_damage_anime);
        switch (kb_damage_anime) {
        case EN_KABEBOSS_ANM_DMH1: case EN_KABEBOSS_ANM_DMP1: case EN_KABEBOSS_ANM_DMP2: case EN_KABEBOSS_ANM_DMP3: case EN_KABEBOSS_ANM_DMS1:
        case EN_KABEBOSS_ANM_DMS2:
            EnemyObjSetSubStep(obj, DAMAGE_STAND);
            break;
        case EN_KABEBOSS_ANM_XXP1: case EN_KABEBOSS_ANM_XXP2: case EN_KABEBOSS_ANM_XXS1: case EN_KABEBOSS_ANM_XXG1: case EN_KABEBOSS_ANM_XXG2:
        case EN_KABEBOSS_ANM_XXC2: case EN_KABEBOSS_ANM_DDM: case EN_KABEBOSS_ANM_DIE:
            EnemyObjSetSubStep(obj, DAMAGE_LIMP);
            break;
        default: ;                              /* MATCH: a label of its own; without it 1 byte differs */
        /* fall through */
        case EN_KABEBOSS_ANM_XXC1:
            EnemyObjSetSubStep(obj, DAMAGE_CHAINSAW);
            break;
        }
        break;
    case DAMAGE_STAND:
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABEBOSS_STEP_APPEAR);
        break;
    case DAMAGE_LIMP:                       /* the true one has died in the meantime */
        EnemyEventSetChangeStep(EnemyEDAnimeIsEnd, obj, obj, EN_KABEBOSS_STEP_DOWN_NT);
        break;
    case DAMAGE_CHAINSAW:                   /* as long as the true one is held by the chainsaw */
        if (EnemyObjAnimeNum(kb_true_boss) != EN_KABEBOSS_ANM_XXC1) EnemyObjSetStep(obj, EN_KABEBOSS_STEP_APPEAR);
        break;
    }
    EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_KABEBOSS_STEP_DAMAGE);
    EnemyKabeBossCheckTrueDamage(obj);
}

/* The true one has been killed: goes limp like him, and is dead when he is. */
// XBOX 0x000a4880 PC 0x0049fbc0
static void EnemyKabeBossControlDownNT(sfObj *obj)
{
    EnemyObjWork(obj);
    EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyKabeBossAnimeSet(obj, kb_damage_anime);
        if (kb_damage_anime == EN_KABEBOSS_ANM_XXC1) EnemyObjSetSubStep(obj, DOWN_NT_CHAINSAW);
        else EnemyObjNextSubStep(obj);
        break;
    case DOWN_NT_LIMP:
        if (EnemyObjCondition(kb_true_boss) == ENEMY_CONDITION_DEAD) {
            EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DEAD);
            EnemyBattleKilledCountUpByLastHitKind(obj);
        }
        break;
    case DOWN_NT_CHAINSAW:
        if (EnemyObjAnimeNum(kb_true_boss) != EN_KABEBOSS_ANM_XXC1) {
            EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_XXC2);
            EnemyObjSetSubStep(obj, DOWN_NT_LIMP);
        }
        break;
    }
}

/* The fight is over. The true one stays out of sight and makes two bodies that come down on poles, at the places of the first and the last of the
   twelve. When they are down EVENT_KABEBOSS_FALLEN is set, and event 3167 opens the door. If they came down earlier already, they hang there at
   once. */
// XBOX 0x000a5120 PC 0x004a0460
static void EnemyKabeBossControlEvent(sfObj *obj)
{
    sgVec4 tpos;
    int t;                                  /* 1: the flag is set, or a body is there that will set it */

    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        t = EVENT_FLAG_CHECK(EVENT_KABEBOSS_FALLEN) != 0;
        tpos[0] = -310.0f;
        if (t) tpos[1] = BODY_LOW;
        else tpos[1] = POLE_GONE;
        tpos[2] = 1980.0f;
        tpos[3] = 0.0f;
        /* the 1 << 12 would be the EnemyObjType2, which nobody asks of a Wall Man */
        if (EnemyMakeNewObj(0, 0, tpos, RAD(180), 1 << 12 | ENEMY_STATUS_BOSS, EnemyKabeBossEventHandle, EnemyKabeBossEventConstruct,
                            EnemyKabeBossEventDestruct, EnemyKabeBossEventDraw)) {
            t = 1;
        }
        tpos[0] = 470.0f;
        if (EnemyMakeNewObj(0, 0, tpos, RAD(180), 1 << 12 | ENEMY_STATUS_BOSS, EnemyKabeBossEventHandle, EnemyKabeBossEventConstruct,
                            EnemyKabeBossEventDestruct, EnemyKabeBossEventDraw)) {
            t = 1;
        }
        if (!t) EVENT_FLAG_ON(EVENT_KABEBOSS_FALLEN);
        EnemyObjNextSubStep(obj);
        break;
    }
}

/* Hit while he hangs limp. */
// XBOX 0x000a4950 PC 0x0049fc90
static void EnemyEDKabeBossAdditionalDamageDown(void *obj, int result)
{
    EnemyKabeBossWork *ew;
    EnemyBattleDamage bd;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    EnemyBattleReduceHP(obj, bd.damage);
    if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallT(obj, SE_KABE_DAMAGE);
    else EnemySoundCallTR(obj, SE_KABE_DAMAGE_S, 1.0f);
    if (EnemyBattleHP(obj) <= 0.0f) {
        EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_DIE);
        EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DOWN);
        EnemyObjSetSubStep(obj, DOWN_KILLED);
    } else {
        EnemyKabeBossAnimeSet(obj, EN_KABEBOSS_ANM_DDM);
        ew->timer += sgMathRandF();
        EnemyObjSetStep(obj, EN_KABEBOSS_STEP_DOWN);
        EnemyObjSetSubStep(obj, DOWN_HAS_BEEN_HIT);
    }
}

// XBOX 0x000a4a30 PC 0x0049fd70
static void EnemyEDKabeBossRevival(void *obj, int result)
{
    EnemyBattleAddHP(obj, EnemyBattleMaxEndurance(obj) * 0.5f);
    EnemyObjSetStep(obj, EN_KABEBOSS_STEP_APPEAR);
}

/* ---------------------------------------------------------------- one of the two bodies. It is not in the list of the enemies */

/* It hangs limp: the last frame of DDM. */
// XBOX 0x000a4a60 PC 0x0049fda0
static void EnemyKabeBossEventConstruct(sfObj *obj)
{
    EnemyObjConstruct(obj, ENEMY_KIND_WALLMAN);
    EnemyObjSetCharaScale(obj, 2.0f);
    EnemyObjCharaConstruct(obj, KABE_MODEL_BOSS, KABE_MODEL_BOSS);
    EnemyObjSetParameterType(obj, KABE_PARAM_BOSS);
    if (!EnemyAnimeConstruct(obj, EN_KABEBOSS_ANM_DDM)) {
        EnemyObjCommitSuicide(obj);
        return;
    }
    sfCharacterSetLightingOff(EnemyObjChara(obj), 0);
    EnemyAnimeSetFrame(obj, -1);
    EnemyAnimeProcess(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
}

/* Comes down to 3 m above the floor and stays there. */
// XBOX 0x000a4ad0 PC 0x0049fe10
static void EnemyKabeBossEventHandle(sfObj *obj)
{
    sgVec4 pos;

    EnemyObjGetCharaPos(obj, pos);
    if (pos[1] < BODY_LOW) {
        pos[1] += EnemyKabeBossMoveSpeed() * EnemySecondPerFrame();
        if (pos[1] >= BODY_LOW) {
            pos[1] = BODY_LOW;
            if (!EVENT_FLAG_CHECK(EVENT_KABEBOSS_FALLEN)) EVENT_FLAG_ON(EVENT_KABEBOSS_FALLEN);
        }
        EnemyObjSetCharaPos(obj, pos);
    }
    EnemyAnimeProcess(obj);
    EnemyObjCharaDrawNormalNormalize(obj);
}

// XBOX 0x000a4b80 PC 0x0049fec0
static void EnemyKabeBossEventDestruct(sfObj *obj)
{
    EnemySystemPrepare();
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

static void EnemyKabeBossEventDraw(sfObj *obj) {}

/* Eileen attacks only him (AttackOnCheck in eileen.c). */
// XBOX 0x000a4ba0 PC 0x0049fee0
int EnemyKabeBossIsTrue(sfObj *obj) { return obj == kb_true_boss; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
