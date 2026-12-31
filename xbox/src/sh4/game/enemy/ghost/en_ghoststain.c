/* sh4/game/enemy/ghost/en_ghoststain.c: the dark stain on a wall out of which a ghost comes, with spots around it, blood that runs down from
   them, and drops on the floor.

   EnemyGhostStainConstruct makes it as an object of its own; the spots, drips and drops are a second one. It appears, stays until
   EnemyGhostStainDisappear is called, and then disappears by itself.

   In the other worlds the stain also hurts Henry, in two ways: by the curse, when he is near it (player_battle_curse.c), and by an attack
   (BAK_GHOSTSTAIN_FLICK), which pushes him back when he touches it. A candle close to it stops only the attack, the saint medallion both. That
   the medallion protects him is decided in three places: here (equip_saintmedallion), in PlayerCurseSetDamageSpot and in PlayerBattleMain. */
#include "game_battle.h"
#include "en_ghost.h"
#include "gamemain.h"
#include "player.h"
#include "en_texture.h"

#define STAIN_TIME 1024.0f                  /* the unit of the short timers: this many to a second */
#define STAIN_FAR 1.7014118e38f
#define SPOT_COLOR(strength) (ftoi(96.0f * (strength)) << 24 | 0x808080)        /* neutral, and at most three quarters opaque */

/* pictures, parts of the texture (EnemyTexGhostStainParameterSet). 1 and 4 to 7 are the spots', 2 and 3 the drips' */
#define TEX_DROP  1                         /* the smallest: a drop, or a small spot */
#define TEX_STAIN 8                         /* 8 to 11: the four that lie over each other */

/* the picture of each spot */
static char spot_table[EN_STAIN_SPOT_MAX] = { 1, 1, 1, 4, 5, 1, 1, 6, 4, 7, 5, 1, 7, 4, 6, 1, 1, 6, 4, 7, 5, 1, 7, 4, 6 };
/* for each spot the number of its drip; -1: none, at first. Drip 0 is never seen: the code asks for numbers above 0.
   BUG (original): one too few. For the last spot drip_tex_table[0] is read, so it shares drip 2 with the third spot. */
static char drip_table[24] = { 0, 1, 2, -1, -1, 3, 4, -1, -1, -1, -1, 5, -1, -1, -1, 6, 7, -1, -1, -1, 8, -1, -1, -1 };
static char drip_tex_table[2] = { 2, 3 };

static void EnemyGhostStainHandle(sfObj *obj);
static void EnemyGhostStainDraw(sfObj *obj);
static void EnemyGhostSpotHandle(sfObj *obj);
static void EnemyGhostSpotDraw(sfObj *obj);
static void stain_step_appear(EnemyGhostStainWork *pgs);
static void stain_step_stagnation(EnemyGhostStainWork *pgs);
static void stain_step_disappear(EnemyGhostStainWork *pgs);
static void stain_control(EnemyGhostStainWork *pgs);
static void check_outbreak_spot(EnemyGhostStainWork *pgs);
static void outbreak_spot(EnemyGhostStainWork *pgs);
static void outbreak_drip(EnemyGhostStainWork *pgs);
static void outbreak_drop(EnemyGhostStainWork *pgs);
static void spot_disappear(EnemyGhostSpotWork *pgsp);

/* Makes a stain at center. spot is an EN_STAIN_TYPE_...; double_range counts only for a thin wall. Returns 0 if there is no memory. */
// XBOX 0x0008afb0 PC 0x00487840
EnemyGhostStainWork *EnemyGhostStainConstruct(float *center, float *normal, int spot, float double_range, EnemyGhostStainParameter *gsp)
{
    EnemyGhostStainWork *pgs;
    EnemyGhostSpotWork *pgsp;
    sfObj *myobj;
    sfObj *sobj;
    int i;
    float p;
    int stage;

    myobj = EnemySubObjAllocateWithFunc(EnemyGhostStainHandle);
    if (!myobj) return 0;
    if (!GameObjConstruct(myobj, GAME_OBJ_TYPE_ENEMY)) {
        sfObjDestruct(myobj);
        return 0;
    }
    GameObjSetRenderFunc(myobj, EnemyGhostStainDraw);
    stage = gamew.stage;
    if (stage == GAME_STAGE_FOREST) GameObjSetRenderFirst(myobj);
    pgs = EnemySubObjWorkAllocateAlign16(myobj, sizeof(EnemyGhostStainWork));
    pgs->myobj = myobj;
    pgs->parameter = *gsp;
    if (spot) {
        sobj = EnemySubObjAllocateWithFunc(EnemyGhostSpotHandle);
        if (!sobj) {
            GameObjDestruct(myobj);
            return 0;
        }
        if (!GameObjConstruct(sobj, GAME_OBJ_TYPE_ENEMY)) {
            GameObjDestruct(myobj);
            sfObjDestruct(sobj);
            return 0;
        }
        GameObjSetRenderFunc(sobj, EnemyGhostSpotDraw);
        if (stage == GAME_STAGE_FOREST) GameObjSetRenderFirst(sobj);
        pgsp = EnemySubObjWorkAllocateAlign16(sobj, sizeof(EnemyGhostSpotWork));
        pgsp->myobj = sobj;
        sgVectorCopy(pgsp->center_org, center);
        sgVectorCopy(pgsp->normal, normal);
        pgsp->appear_spot = 0;
        pgsp->appear_drip = 0;
        pgsp->appear_drop = 0;
        if (spot == EN_STAIN_TYPE_THIN_WALL) {
            pgs->double_range = double_range;
            pgsp->double_range = double_range;
        } else {
            pgs->double_range = 0.0f;
            pgsp->double_range = 0.0f;
            if (spot == EN_STAIN_TYPE_ONLY_SPOTS) pgsp->appear_drop = -1;
        }
        for (i = 0; i < EN_STAIN_DRIP_MAX; i++) {
            pgsp->drip_range[i] = 0.0f;
            pgsp->tex_type[i] = -1;
            pgsp->timer2[i] = ftoi((1.0f + 0.5f * sgMathRandFs()) * gsp->disappear_wait_time * STAIN_TIME);
        }
        for (i = 0; i < EN_STAIN_SPOT_MAX; i++) {
            pgsp->drip_table_copy[i] = drip_table[i];
            pgsp->timer[i] = ftoi((1.0f + 0.5f * sgMathRandFs()) * gsp->disappear_wait_time * STAIN_TIME);
        }
        for (i = 0; i < EN_STAIN_DROP_MAX; i++) pgsp->timer3[i] = ftoi((1.0f + 0.5f * sgMathRandFs()) * gsp->disappear_wait_time * STAIN_TIME);
        pgsp->disappear_time = gsp->disappear_time;
        pgsp->spot_type = spot;
        pgsp->step = EN_SPOT_STEP_THERE;
        pgsp->exorcism_damage = 0.0f;
    } else {
        pgsp = 0;
    }

    pgs->spot = pgsp;
    pgs->spot_type = spot;
    sgVectorCopy(pgs->center, center);
    sgVectorCopy(pgs->normal, normal);
    p = pgs->parameter.size_w * 0.25f;
    for (i = 0; i < EN_STAIN_DIV; i++) {
        pgs->width[i] = p * (itof(i) - 4.0f);
        pgs->width_add[i] = 0.0f;
    }
    p = pgs->parameter.size_h * 0.25f;
    for (i = 0; i < EN_STAIN_DIV; i++) {
        pgs->height[i] = p * (itof(i) - 4.0f);
        pgs->height_add[i] = 0.0f;
    }
    pgs->strength = 0.0f;
    for (i = 0; i < 4; i++) {
        pgs->alpha[i] = 0.0f;
        pgs->alpha_add[i] = 0.0f;
    }

    pgs->cylinder_mode = EnemyGetCylinderCenterPos(pgs->cylinder_center);       /* 1 or 0: EN_STAIN_ON_CYLINDER or EN_STAIN_ON_PLANE */
    if (pgs->cylinder_mode == EN_STAIN_ON_PLANE) {      /* never a drum: EnemyGetDrumCenterPos always returns 0 */
        if (EnemyGetDrumCenterPos(pgs->cylinder_center, pgs->drum_center_line, center)) pgs->cylinder_mode = EN_STAIN_ON_DRUM;
    }
    if (pgsp) {
        pgsp->cylinder_mode = pgs->cylinder_mode;
        sgVectorCopy(pgsp->cylinder_center, pgs->cylinder_center);
        sgVectorCopy(pgsp->drum_center_line, pgs->drum_center_line);
    }

    pgs->timer = 0.0f;
    pgs->exorcism_damage = 0.0f;
    pgs->step = EN_STAIN_STEP_APPEAR;
    pgs->attack = 0;
    pgs->attack_wait = 0.0f;
    return pgs;
}

/* Takes it away at once, with its spots. */
// XBOX 0x00089890 PC 0x004861d0
void EnemyGhostStainDestruct(EnemyGhostStainWork *pgs)
{
    if (!pgs || !pgs->myobj) return;
    if (pgs->attack) EnemyBattleAttackEndDirect(pgs->attack);
    if (pgs->spot && pgs->spot->myobj) GameObjDestruct(pgs->spot->myobj);
    GameObjDestruct(pgs->myobj);
}

/* The stain belongs to a demo: it runs and is drawn only while the demo plays. */
// XBOX 0x000898f0 PC 0x00486230
void EnemyGhostStainSetThreadDemo(EnemyGhostStainWork *pgs)
{
    if (pgs && pgs->myobj) {
        sfObjSetThread(pgs->myobj, GAME_THREAD_DEMO);
        if (pgs->spot) sfObjSetThread(pgs->spot->myobj, GAME_THREAD_DEMO);
    }
}

/* Returns 1 if Henry wears a saint medallion that is not worn out. PlayerCurseSetDamageSpot asks the same; PlayerBattleMain asks
   only whether he wears one. */
// XBOX 0x00089930 PC 0x00486270
static int equip_saintmedallion(void)
{
    if (GameItemPossessionNumberSum(ITEM_SAINT_MEDALLION) && GameItemDurability(ITEM_SAINT_MEDALLION) != 0.0f && GameItemIsEquipSaintMedallion()) return 1;
    return 0;
}

/* One frame: first what it does to Henry, from a fifth of its full strength on, then its own step. s is how far it reaches, d what candles or the
   medallion do to it: that makes it disappear sooner. For half a second after its attack has hit him it leaves him alone. */
// XBOX 0x0008adb0 PC 0x00487650
static void EnemyGhostStainHandle(sfObj *obj)
{
    EnemyGhostStainWork *pgs;
    float s;
    float d;

    EnemySystemPrepare();
    pgs = obj->work_pt0;
    if (pgs->strength > 0.2f && GameStageIsAnotherWorld(gamew.stage)) {
        if (pgs->attack_wait > 0.0f) {
            pgs->attack_wait -= EnemySecondPerFrame();
        } else {
            s = pgs->parameter.size_h * (0.25f + 0.25f * pgs->strength);
            d = EnemyBattleAttackSetCurse(pgs->center, s, BattleGetDamage(BAK_GHOSTSTAIN_FLICK) * 0.1f);
            if (d > 0.0f || equip_saintmedallion()) {               /* no attack */
                EnemyBattleAttackEndDirect(pgs->attack);
                pgs->attack = 0;
            } else if (EnemyBattleAttackResultDirect(pgs->attack)) {        /* it has hit */
                EnemyBattleAttackEndDirect(pgs->attack);
                pgs->attack = 0;
                pgs->attack_wait = 0.5f;
            } else {
                if (!pgs->attack) pgs->attack = EnemyBattleAttackStartDirect(obj, BAK_GHOSTSTAIN_FLICK, -1.0f, -1.0f, SF_CLD_TYPE_SPHERE,
                                                                             EN_ATTACK_DIR_NONE);
                if (pgs->attack) EnemyBattleAttackChangePosDirect(pgs->attack, pgs->center, s);
            }
            pgs->exorcism_damage += d * 10.0f;
            if (pgs->spot) pgs->spot->exorcism_damage += d * 10.0f;
        }
    } else {
        if (pgs->attack) {
            EnemyBattleAttackEndDirect(pgs->attack);
            pgs->attack = 0;
        }
    }

    switch (pgs->step) {
    case EN_STAIN_STEP_APPEAR:
        stain_step_appear(pgs);
        break;
    case EN_STAIN_STEP_STAY:
        stain_step_stagnation(pgs);
        break;
    case EN_STAIN_STEP_DISAPPEAR:
        stain_step_disappear(pgs);
        break;
    }
    EnemySystemPutAway();
}

// XBOX 0x0008ad30 PC 0x004875f0
static void stain_step_appear(EnemyGhostStainWork *pgs)
{
    pgs->timer += EnemySecondPerFrame();
    pgs->strength = sgMathMinF(pgs->timer / pgs->parameter.appear_time, 1.0f);
    stain_control(pgs);
    check_outbreak_spot(pgs);
    if (pgs->timer >= pgs->parameter.appear_time) pgs->step = EN_STAIN_STEP_STAY;
}

static void stain_step_stagnation(EnemyGhostStainWork *pgs)
{
    pgs->timer += EnemySecondPerFrame();
    pgs->strength = 1.0f;
    stain_control(pgs);
    check_outbreak_spot(pgs);
}

/* The time begins below 0 (EnemyGhostStainDisappear): until 0 it has its full strength, even if it was still appearing. exorcism_damage makes it go
   faster, also what has been collected before. The object ends when nothing of it can be seen any more. */
// XBOX 0x0008aa80 PC 0x00487390
static void stain_step_disappear(EnemyGhostStainWork *pgs)
{
    float d;
    int i;

    d = pgs->exorcism_damage;
    pgs->exorcism_damage = 0.0f;
    pgs->timer += EnemySecondPerFrame() + d;
    if (pgs->timer < 0.0f) pgs->strength = 1.0f;
    else pgs->strength = 1.0f - sgMathMinF(pgs->timer / pgs->parameter.disappear_time, 1.0f);
    stain_control(pgs);
    d = 0.0f;
    for (i = 0; i < 4; i++) d += pgs->alpha[i];
    d *= 0.25f;
    if (pgs->timer > pgs->parameter.disappear_time && d < 1.0f) EnemyObjCommitSuicide(pgs->myobj);
}

/* Moves the points of the net a little at random, around their places, and the darkness of the four pictures around what strength says. */
// XBOX 0x00089970 PC 0x004862b0
static void stain_control(EnemyGhostStainWork *pgs)
{
    float d;
    float p;
    float p1;
    float p2;
    int i;

    if (pgs->spot_type == EN_STAIN_TYPE_ONLY_SPOTS) return;
    d = 1.0f - pgs->strength;
    d = 128.0f * (1.0f - d * d);
    for (i = 0; i < 4; i++) sgMathNoise1f(&pgs->alpha[i], &pgs->alpha_add[i], d, 4.0f, 0.125f, 0.05f, 0.95f);
    p = pgs->parameter.size_w;
    p1 = 0.01f * p;
    p2 = 0.002f * p;
    p *= 0.25f;
    for (i = 0; i < EN_STAIN_DIV; i++) {
        d = p * (itof(i) - 4.0f);
        sgMathNoise1f(&pgs->width[i], &pgs->width_add[i], d, p1, p2, 0.03f, 0.9f);
        if (i > 0) {
            if (pgs->width[i - 1] > pgs->width[i]) pgs->width[i] = pgs->width[i - 1];
        }
    }
    p = pgs->parameter.size_h;
    p1 = 0.01f * p;
    p2 = 0.002f * p;
    p *= 0.25f;
    for (i = 0; i < EN_STAIN_DIV; i++) {
        d = p * (itof(i) - 4.0f);
        sgMathNoise1f(&pgs->height[i], &pgs->height_add[i], d, p1, p2, 0.03f, 0.9f);
        if (i > 0) {
            if (pgs->height[i - 1] > pgs->height[i]) pgs->height[i] = pgs->height[i - 1];
        }
    }
}

/* Makes new spots, drips and drops when it is time for them: spots and drops within spot_appear_time; then slowly more drips, up to
   EN_STAIN_DRIP_MAX. The drips that drip_table names come with their spots; new ones begin with number 9. */
// XBOX 0x0008ab80 PC 0x00487460
static void check_outbreak_spot(EnemyGhostStainWork *pgs)
{
    EnemyGhostSpotWork *pgsp;
    float d;
    float d2;
    int n;

    pgsp = pgs->spot;
    if (!pgsp) return;
    d = (pgs->timer - pgs->parameter.spot_appear_wait_time) / pgs->parameter.spot_appear_time;
    d2 = 0.0f;
    if (d > 1.0f) {
        d2 = (d - 1.0f) * 0.01f;
        d = 1.0f;
    }
    n = ftoi((float)EN_STAIN_SPOT_MAX * d);
    while (pgsp->appear_spot < n) outbreak_spot(pgs);
    if (d2 > 0.0f) {
        n = ftoi(25.0f * d2) + 9;
        if (n > EN_STAIN_DRIP_MAX) n = EN_STAIN_DRIP_MAX;
        while (pgsp->appear_drip < n) outbreak_drip(pgs);
    }
    if (pgsp->appear_drop >= 0) {
        n = ftoi((float)EN_STAIN_DROP_MAX * d);
        while (pgsp->appear_drop < n) outbreak_drop(pgs);
    }
}

/* A new spot at random within the net's size, with the drip that belongs to it. If the wall is not flat there, it is made smaller and put somewhere
   else, until it fits. BUG (original): it also "fits" where there is no wall at all (-1), so near an edge a spot can hang in the air. */
// XBOX 0x00089b60 PC 0x00486450
static void outbreak_spot(EnemyGhostStainWork *pgs)
{
    EnemyGhostSpotWork *pgsp;
    sgVec4 vec;
    int n;
    int nd;
    int sn;
    float d;
    float dm;

    pgsp = pgs->spot;
    n = pgsp->appear_spot;
    sn = spot_table[n];
    if (sn == TEX_DROP) d = 1.0f + 1.5f * sgMathRandF();
    else d = 1.0f + 0.1f * sgMathRandFs();
    d *= 0.65f;
    dm = sgMathSqrtF(sgSquareSum2(itof(EnemyTexGhostStainGetHeight(sn)), itof(EnemyTexGhostStainGetWidth(sn))));
    do {
        EnemyRandomVectorInCircleWithPlane(vec, pgs->normal);
        sgVector3Scale(vec, vec, pgs->parameter.size_w);
        vec[1] *= pgs->parameter.size_h / pgs->parameter.size_w;
        sgVector3Add(pgsp->center[n], pgs->center, vec);
        if (EnemyClCheckTargetSpace(pgsp->center[n], pgs->normal, dm * d, dm)) break;
        d *= 0.9f;
    } while (d > 0.01f);
    pgsp->size[n] = d;
    pgsp->center[n][3] = PI * sgMathRandFs();
    nd = pgsp->drip_table_copy[n];
    if (nd > 0) {
        pgsp->tex_type[nd] = drip_tex_table[sgMathRandI() % 2];
        pgsp->drip_limit[nd] = METER(1.2f) * (1.0f + 0.2f * sgMathRandFs());
        pgsp->appear_drip++;
    }
    pgsp->appear_spot = n + 1;
}

/* A drip for a spot, chosen at random, that has none. */
// XBOX 0x00089d60 PC 0x00486660
static void outbreak_drip(EnemyGhostStainWork *pgs)
{
    int n;
    int nd;
    EnemyGhostSpotWork *pgsp;

    pgsp = pgs->spot;
    nd = pgsp->appear_drip;
    do {
        n = sgMathRandI() % EN_STAIN_SPOT_MAX;
    } while (pgsp->drip_table_copy[n] != -1);
    pgsp->drip_table_copy[n] = nd;
    pgsp->tex_type[nd] = drip_tex_table[sgMathRandI() % 2];
    pgsp->drip_limit[nd] = METER(1.2f) * (1.0f + 0.2f * sgMathRandFs());
    pgsp->appear_drip = nd + 1;
}

/* A drop on the floor in front of the wall. If there is no floor below, it looks once more from higher up, and then does without. */
// XBOX 0x00089de0 PC 0x00486700
static void outbreak_drop(EnemyGhostStainWork *pgs)
{
    EnemyGhostSpotWork *pgsp;
    sgVec4 pos;
    sgVec4 vec;
    EnemyMeasureResult mres;
    int n;

    pgsp = pgs->spot;
    EnemyRandomVector(vec);
    sgVector3Scale(vec, vec, 140.0f);
    if (sgVector3Dot(vec, pgs->normal) < 0.0f) sgVector3Neg(vec, vec);
    sgVector3Add(pos, pgs->center, vec);
    sgVector3Scale(vec, pgs->normal, 24.0f);
    sgVector3Add(pos, pos, vec);
    n = pgsp->appear_drop;
    if (!EnemyMeasureFloor(&mres, pos)) {
        pos[1] -= pgs->parameter.size_h;
        if (!EnemyMeasureFloor(&mres, pos)) {
            pgsp->drop_pos[n][3] = STAIN_FAR;
            pgsp->appear_drop = n + 1;
            return;
        }
    }
    sgVectorCopy(pgsp->drop_pos[n], mres.pos);
    sgVectorCopy(pgsp->floor_normal, mres.normal);
    pgsp->drop_pos[n][3] = PI * sgMathRandFs();
    pgsp->appear_drop = n + 1;
}

/* Draws the net with its four pictures over each other; on a thin wall twice, on both sides, double_range from its middle. */
// XBOX 0x00089f20 PC 0x004868b0
static void EnemyGhostStainDraw(sfObj *obj)
{
    EnemyGhostStainWork *pgs;
    EnemyTexParameter tex[4];
    sgVec4 pos;
    sgVec4 nom;
    sgVec4 vec;
    float dr;
    int i;
    int n;

    pgs = obj->work_pt0;
    if (pgs->spot_type == EN_STAIN_TYPE_ONLY_SPOTS) return;
    EnemySystemPrepare();
    for (i = 0; i < 4; i++) EnemyTexGhostStainParameterSet(&tex[i], i + TEX_STAIN);
    sgVectorCopy(pos, pgs->center);
    dr = pgs->double_range;
    sgVectorCopy(nom, pgs->normal);
    n = 1;                                  /* 0: the other side is still to come */
    if (dr != 0.0f) {
        sgVectorScale(vec, nom, dr);
        sgVector3Add(pos, pos, vec);
        n = 0;
    }
    do {
        switch (pgs->cylinder_mode) {
        default:
            EnemyEffectDrawTexture(pos, nom, pgs->width, pgs->height, EN_STAIN_DIV, EN_STAIN_DIV, pgs->alpha, tex, 4);
            break;
        case EN_STAIN_ON_CYLINDER:
            EnemyEffectDrawTextureOnCylinder(pos, nom, pgs->cylinder_center, pgs->width, pgs->height, EN_STAIN_DIV, EN_STAIN_DIV, pgs->alpha, tex, 4);
            break;
        case EN_STAIN_ON_DRUM:
            EnemyEffectDrawTextureOnDrum(pos, nom, pgs->cylinder_center, pgs->drum_center_line, pgs->width, pgs->height, EN_STAIN_DIV, EN_STAIN_DIV,
                                         pgs->alpha, tex, 4);
            break;
        }
        if (n++ == 0) {
            sgVector3Sub(pos, pgs->center, vec);
            sgVector3Neg(nom, nom);
        }
    } while (n < 2);
    EnemySystemPutAway();
}

/* From now on it disappears, after about disappear_wait_time seconds. Then the object ends by itself; the caller forgets it. */
// XBOX 0x0008ace0 PC 0x004875a0
void EnemyGhostStainDisappear(EnemyGhostStainWork *pgs)
{
    if (pgs) {
        pgs->step = EN_STAIN_STEP_DISAPPEAR;
        pgs->timer = 2.0f * sgMathRandF() - pgs->parameter.disappear_wait_time;
        if (pgs->spot) spot_disappear(pgs->spot);
    }
}

/* One frame of the second object: the drips run down, 5 cm a second and slower at the end; while the stain disappears, each spot, drip and drop has
   its own time: below 0 it fades, for disappear_time. Those of EN_STAIN_TYPE_ONLY_SPOTS stay, unseen, until EnemyGhostStainDestruct. The haunting
   ghost of room 302 (en_wall_ghost.c) never calls it, so its spots stay until the scene ends; the ghost of the demo there
   (en_effect_demo_ghost.c) does. */
// XBOX 0x0008a0b0 PC 0x00486a80
static void EnemyGhostSpotHandle(sfObj *obj)
{
    EnemyGhostSpotWork *pgsp;
    float d;
    float dr;
    float dt;
    float t;
    float ed;
    int i;
    int n;
    int m;

    pgsp = obj->work_pt0;
    dt = EnemySecondPerFrame();

    for (i = 0; i < EN_STAIN_DRIP_MAX; i++) {
        if (pgsp->tex_type[i] > 0) {
            d = pgsp->drip_range[i];
            dr = 10.0f * dt;
            if (d > pgsp->drip_limit[i] - 40.0f) dr *= (pgsp->drip_limit[i] - d) * 0.025f;
            pgsp->drip_range[i] = d + dr;
        }
    }

    /* d: the longest time that any of them still has */
    ed = pgsp->exorcism_damage;
    pgsp->exorcism_damage = 0.0f;
    switch (pgsp->step) {
    case EN_SPOT_STEP_DISAPPEAR:
        d = -STAIN_FAR;
        n = pgsp->appear_spot;
        if (pgsp->spot_type == EN_STAIN_TYPE_ONLY_SPOTS && n < 1) n = 1;
        for (i = 0; i < n; i++) {
            t = itof(pgsp->timer[i]) * (1.0f / STAIN_TIME) - dt - ed;
            pgsp->timer[i] = ftoi(t * STAIN_TIME);
            d = sgMathMaxF(d, t);
        }
        n = pgsp->appear_spot;
        for (i = 0; i < n; i++) {
            m = pgsp->drip_table_copy[i];
            if (m >= 0) {
                t = itof(pgsp->timer2[m]) * (1.0f / STAIN_TIME) - dt - ed;
                pgsp->timer2[m] = ftoi(t * STAIN_TIME);
                d = sgMathMaxF(d, t);
            }
        }
        if (pgsp->spot_type != EN_STAIN_TYPE_ONLY_SPOTS) {
            n = pgsp->appear_drop;
            for (i = 0; i < n; i++) {
                t = itof(pgsp->timer3[i]) * (1.0f / STAIN_TIME) - dt - ed;
                pgsp->timer3[i] = ftoi(t * STAIN_TIME);
                d = sgMathMaxF(d, t);
            }
        }
        if (d < -pgsp->disappear_time) {
            pgsp->step = EN_SPOT_STEP_GONE;
            if (pgsp->spot_type != EN_STAIN_TYPE_ONLY_SPOTS) EnemyObjCommitSuicide(pgsp->myobj);
        }
        break;
    }
}

static void spot_disappear(EnemyGhostSpotWork *pgsp)
{
    if (pgsp->step < EN_SPOT_STEP_DISAPPEAR) pgsp->step = EN_SPOT_STEP_DISAPPEAR;
}

/* Draws the spots, each with its drip, and then the drops. Everything lies flat on the wall or the floor; on a thin wall it is on the side that
   `normal` points to, unlike the stain itself. strength goes from 1 to 0 while a thing fades. */
// XBOX 0x0008a550 PC 0x00486e80
static void EnemyGhostSpotDraw(sfObj *obj)
{
    EnemyGhostSpotWork *pgsp;
    int i;
    int m;
    int sn;
    int n;
    float w;
    float h;
    float d;
    float strength;
    float tr;
    float t;
    unsigned int color;
    EnemyTexParameter tex;
    EnemyTexParameter tex2;
    sgVec4 tpos;
    sgVec4 vec;

    pgsp = obj->work_pt0;
    EnemySystemPrepare();
    tr = 1.0f / pgsp->disappear_time;

    n = pgsp->appear_spot;
    for (i = 0; i < n; i++) {
        sn = spot_table[i];
        EnemyTexGhostStainParameterSet(&tex, sn);
        m = pgsp->drip_table_copy[i];
        if (m > 0) EnemyTexGhostStainParameterSet(&tex2, pgsp->tex_type[m]);
        sgVector3Scale(tpos, pgsp->normal, pgsp->double_range);
        sgVector3Add(tpos, pgsp->center[i], tpos);
        d = pgsp->size[i];
        w = itof(EnemyTexGhostStainGetWidth(sn)) * d;
        h = itof(EnemyTexGhostStainGetHeight(sn)) * d;

        switch (pgsp->cylinder_mode) {      /* vec: which way the wall faces there */
        default:
            sgVectorCopy(vec, pgsp->normal);
            break;
        case EN_STAIN_ON_CYLINDER:
            EnemyCalcCylinderCurvePoint(tpos, vec, tpos, pgsp->center_org, pgsp->cylinder_center);
            break;
        case EN_STAIN_ON_DRUM:
            EnemyCalcDrumCurvePoint(tpos, vec, tpos, pgsp->center_org, pgsp->cylinder_center, pgsp->drum_center_line);
            break;
        }

        if (m > 0) {                        /* the drip: a strip from the spot down to where it has run */
            d = pgsp->drip_range[m] * 0.5f;
            tpos[1] += d;
            t = itof(pgsp->timer2[m]) * (1.0f / STAIN_TIME);
            if (t >= 0.0f) {
                strength = 1.0f;
            } else if (t <= -pgsp->disappear_time) {
                strength = 0.0f;
            } else {
                strength = -t * tr;
                strength = 1.0f - strength * strength;
            }
            if (strength > 0.0f) {
                if (pgsp->drip_range[m] < 10.0f) strength *= pgsp->drip_range[m] * 0.1f;
                color = SPOT_COLOR(strength);
                EnemyEffectDrawStuckPolygonWithRot(tpos, vec, 32.0f, h + d, 0.0f, &tex2, color, 0);
            }
            tpos[1] -= d;
        }

        t = itof(pgsp->timer[i]) * (1.0f / STAIN_TIME);                    /* the spot */
        if (t >= 0.0f) {
            strength = 1.0f;
        } else {
            if (t <= -pgsp->disappear_time) continue;
            strength = -t * tr;
            strength = 1.0f - strength * strength;
        }
        color = SPOT_COLOR(strength);
        EnemyEffectDrawStuckPolygonWithRot(tpos, vec, w, h, pgsp->center[i][3], &tex, color, 0);
    }

    n = pgsp->appear_drop;
    EnemyTexGhostStainParameterSet(&tex, TEX_DROP);
    for (i = 0; i < n; i++) {
        if (pgsp->drop_pos[i][3] < STAIN_FAR) {
            t = itof(pgsp->timer3[i]) * (1.0f / STAIN_TIME);
            if (t >= 0.0f) {
                strength = 1.0f;
            } else {
                if (t <= -pgsp->disappear_time) continue;
                strength = -t * tr;
                strength = 1.0f - strength * strength;
            }
            color = SPOT_COLOR(strength);
            sgVector3Scale(vec, pgsp->normal, pgsp->double_range);
            sgVector3Add(tpos, pgsp->drop_pos[i], vec);
            EnemyEffectDrawStuckPolygonWithRot(tpos, pgsp->floor_normal, 24.0f, 24.0f, pgsp->drop_pos[i][3], &tex, color, 0);
        }
    }
    EnemySystemPutAway();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
