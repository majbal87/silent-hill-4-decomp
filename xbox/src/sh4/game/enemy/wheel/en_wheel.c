/* sh4/game/enemy/wheel/en_wheel.c: the Wheelmen. A chair follows the rails of its scene (en_rail.c) from junction to junction, and turns away when it
   meets another enemy or touches the player. In the hospital's corridor with the 22 doors (scene 32) it also goes through a door (INTO_DOOR) and
   comes out of another one (FROM_DOOR). It does not hunt, though it goes straight on the more often the more the player is in front of it. It hurts
   Henry when it touches him (EnemyEDWheelHitPlayer; Eileen only if she is close by then), and he loses health near it. EnemyObjType: the chair
   is empty or has somebody sitting in it (WHEEL_TYPE_...). There are five in scene 17 of the building and up to six in the corridor. The one in
   scene 31 of the hospital, a room behind one of the doors, only sits there (EVENT).

   In every frame EnemyWheelHandle runs one step from wheel_jump_table (EnemyWheelStep in en_wheel.h), or turn_main while the chair turns on the
   spot. */
#include "en_wheel.h"
#include "sys_sound.h"

#define SE_WHEEL_DAMAGE 0xed1d
#define IS_TURNING(obj) (EnemyObjAnimeNum(obj) > EN_WHEEL_ANM_NT3)

#define SQUARE(x) ((x) * (x))                           /* for distances in units of 5 mm: with METER() the last digits come out different */
#define ON_RAIL_SQ SQUARE(60.0f)                        /* 30 cm: farther away it has left the rail */

/* sub steps, after ENEMY_SUB_STEP_BEGIN: of WANDER, */
#define WANDER_TO_RAIL     1
#define WANDER_TO_JUNCTION 2
/* INTO_DOOR, */
#define INTO_DOOR_TO_POINT 1                            /* to the point of the rails that is nearest to the door */
#define INTO_DOOR_WAIT     2                            /* until the door is open; from here on it cannot be hurt */
#define INTO_DOOR_TO_DOOR  3
#define INTO_DOOR_THROUGH  4
#define INTO_DOOR_HIDDEN   5
#define INTO_DOOR_EILEEN   6                            /* to Eileen's door, and no farther */
/* FROM_DOOR, */
#define FROM_DOOR_WAIT     1
#define FROM_DOOR_THROUGH  2
#define FROM_DOOR_AWAY     3
/* and DAMAGE */
#define DAMAGE_SLIDE       1

/* EnemyWheelWork.anime_step */
#define TURN_BEGIN   0
#define TURN_GOES_ON 1

static void EnemyWheelAnimeSet(sfObj *obj, EnemyWheelAnime anime);
static void EnemyWheelRotateWheel(sfObj *obj);
static void EnemyWheelControl(sfObj *obj);
static void EnemyWheelControlInit(sfObj *obj);
static void EnemyWheelControlWander(sfObj *obj);
static void EnemyWheelControlIntoDoor(sfObj *obj);
static void EnemyWheelControlFromDoor(sfObj *obj);
static void EnemyWheelControlDamage(sfObj *obj);
static void EnemyWheelControlEvent(sfObj *obj);
static void EnemyWheelControlAnimeRightTurn(sfObj *obj);
static void EnemyWheelControlAnimeLeftTurn(sfObj *obj);
static void EnemyWheelAnimeEnd(sfObj *obj);
static int EnemyWheelCheckCharaHit(sfObj *obj);
static void EnemyWheelSetEventDamageCheck(sfObj *obj);
static void EnemyWheelSetAttack(sfObj *obj);
static void EnemyWheelSoundStart(sfObj *obj);
static void EnemyWheelSoundStop(sfObj *obj);
static void EnemyEDWheelHitPlayer(void *obj, int result);
static void EnemyEDWheelAdditionalDamage(void *obj, int result);

/* The two big wheels, seen from the chair's middle: the one that stands still while it turns. To the right it turns about the left one. */
static const sgVec4 right_point = { 60.0f, 100.0f, -60.0f, 0.0f };
static const sgVec4 left_point = { -60.0f, 100.0f, -60.0f, 0.0f };
static const int wheel_name1[4] = { 1, 2, 3, 4 };                           /* the wheels' bones, as in EnemyWheelWork.wheel: the empty chair ... */
static const int wheel_name2[4] = { 2, 3, 4, 5 };                           /* ... and the other */
static float wheel_size[4] = { 50.0f, 50.0f, 20.0f, 20.0f };                /* their radius */
/* two chairs are heard at once */
static const EnemySoundTypeControlData wheel_sound = {
    EN_SOUND_TYPE_WHEEL, 1.0f, 1.0f, { SE_WHEEL_ROLL, SE_WHEEL_ROLL } };
static const sgVec4 hitparts_localpos = { 0.0f, -100.0f, 0.0f, 0.0f };      /* the middle of its two balls, one to collide and one to be hit */

// XBOX 0x000cf780 PC 0x004cc430
void EnemyWheelConstruct(sfObj *obj)
{
    EnemyWheelWork *ew;
    EnemyManageEntryType etype;
    int type;
    sfObj *tobj;

    EnemyObjConstruct(obj, ENEMY_KIND_WHEEL);
    tobj = EnemyControlSearchObjID(EnemyObjID(obj));
    if (tobj && EnemyObjCondition(tobj) != ENEMY_CONDITION_ERASE) {         /* it is here already */
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    etype = EnemyManageEntry(obj);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ERASED || etype == ENEMY_MANAGE_ENTRY_TYPE_DIFFERENT_LEVEL ||
        etype == ENEMY_MANAGE_ENTRY_TYPE_FLAG_WAIT) {
        EnemyObjCommitSuicideDirect(obj);
        return;
    }
    type = EnemyObjType(obj);
    EnemyObjCharaConstruct(obj, type, type);
    EnemyObjSetParameterType(obj, type);
    ew = EnemyObjWorkAllocateAlign16(obj, sizeof(EnemyWheelWork));
    EnemyBattleDataConstruct(obj);
    EnemyBattleSetHP(obj, EnemyParameterHP(ENEMY_KIND_WHEEL, type), EnemyParameterEndurance(ENEMY_KIND_WHEEL, type));
    EnemyObjSetCenterHeight(obj, METER(0.5f));
    EnemyClConstruct(obj, 0, 0, EN_CL_PRIO_LIGHT, EN_CL_TYPE_NORMAL_H, METER(0.4f));
    EnemyClMovePartSetLocalPos(obj, (float *)hitparts_localpos);
    EnemyClPartSetSphereFollowBone(obj, 0, -1, (float *)hitparts_localpos, METER(0.7f), EN_CL_TTYPE_ENEMY_TARGET);
    if (type && !EnemyAnimeConstruct(obj, EN_WHEEL_ANM_NT)) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
        return;
    }
    ew->sound_control = EnemySoundTypeControlConstruct(obj, (EnemySoundTypeControlData *)&wheel_sound);
    EnemyControlEntry(obj);
    EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
    if (etype == ENEMY_MANAGE_ENTRY_TYPE_ALREADY) EnemyWheelDataExtract(obj);
    ew->target_door = WHEEL_NO_DOOR;
    if (EVENT_FLAG_CHECK(EVENT_WHEELS_GONE) && EnemyNowStage() == GAME_STAGE_HOSPITAL) {
        EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
        EnemyObjSetCondition(obj, ENEMY_CONDITION_ERASE);
        EnemyObjCommitSuicide(obj);
    }
}

// XBOX 0x000cfdb0 PC 0x004cca70
void EnemyWheelHandle(sfObj *obj)
{
    EnemyObjCommonHandle(obj);
    EnemyWheelControl(obj);
    if (EnemyObjType(obj) && EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) EnemyAnimeProcess(obj);
    EnemyWheelRotateWheel(obj);
    if (EnemySetLightingOffByFloor(obj)) EnemySetLightingOffBySphereHit(obj, 240.0f);
    /* XBOX: the PC version leaves this out in scene 31 of the hospital; the Xbox program has no such test here */
    if (EnemyClType(obj) == EN_CL_TYPE_NORMAL_H && !IS_TURNING(obj)) {
        EnemyClMoveBalanceByFloor(obj, 120.0f, 120.0f);
        if (EnemyClStickFloor(obj)) EnemyClFreeFall(obj);
    }
    EnemyClExecMove(obj);
    EnemySystemPutAway();
    if (EnemyCheckConditionForDraw(obj)) EnemyObjCharaDraw(obj);
    else EnemyObjCharaErase(obj);
}

void EnemyWheelDraw(sfObj *obj) {}

// XBOX 0x000ce500 PC 0x004cb170
void EnemyWheelDestruct(sfObj *obj)
{
    EnemyWheelWork *ew;

    EnemySystemPrepare();
    ew = EnemyObjWork(obj);
    EnemyWheelDataPreserve(obj);
    EnemySoundTypeRemoveAll(obj);
    EnemySoundTypeControlDestruct(ew->sound_control);
    EnemyObjDestruct(obj);
    EnemySystemPutAway();
}

// XBOX 0x000cdc30 PC 0x004ca7a0
void EnemyWheelDataPreserve(sfObj *obj)
{
    EnemyManageDataOne *pe;

    if (EnemyObjCondition(obj) == ENEMY_CONDITION_ERASE) return;
    if (EnemyManageFlagCheck(EnemyNowStage(), EnemyObjSerial(obj))) return;
    pe = EnemyManageDataEntry();
    EnemyManageDataPreserveCommon(obj, pe);
    pe->hp = EnemyBattleHP(obj);
}

// XBOX 0x000ce540 PC 0x004cb1b0
void EnemyWheelDataExtract(sfObj *obj)
{
    EnemyManageDataOne *pe;
    float hp;

    pe = EnemyManageDataAddress(EnemyObjID(obj));
    EnemyManageDataExtractCommon(obj, pe);
    hp = pe->hp;
    EnemyBattleResetHP(obj, hp);
    EnemyManageDataEraseDirect(pe);
    EnemyObjSetStep(obj, EN_WHEEL_STEP_INIT);
    /* BUG (original): INIT goes on to WANDER, and that makes the condition NORMAL again. So a destroyed chair rolls again when the player comes
       back */
    if (EnemyBattleHP(obj) <= 0.0f) {
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
        EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        if (EnemyObjType(obj) == WHEEL_TYPE_OCCUPIED) EnemyObjChangeShadow(obj, WHEEL_TYPE_EMPTY);
    }
}

/* Starts an animation or a turn. An empty chair only remembers the number.
   XBOX: the Xbox program has no copy of this function that stands alone (the PC's is at 0x004ca7f0): every caller has it in place, and all of
   them match; between the functions before and after it in this file, 0xcdc30 (which ends at 0xcdc7c) and 0xcdc80, nothing stands. */
static void EnemyWheelAnimeSet(sfObj *obj, EnemyWheelAnime anime)
{
    EnemyWheelWork *ew;

    ew = EnemyObjWork(obj);
    if (EnemyObjType(obj) && anime <= EN_WHEEL_ANM_NT3) {
        if (anime == EN_WHEEL_ANM_NT) EnemyAnimeSetForce(obj, anime);
        else EnemyAnimeSetInterWithTime(obj, anime, 0.5f);
    } else {
        EnemyObjSetAnimeNum(obj, anime);
    }
    ew->anime_step = TURN_BEGIN;
}

/* Turns the wheels as far as they have rolled since the last frame. While the chair turns on the spot, only one of the big ones.
   BUG (original): it is the wrong one, the one about which the chair turns, which hardly moves (see right_point). The other big wheel goes round it
   without turning. */
// XBOX 0x000cdc80 PC 0x004ca860
static void EnemyWheelRotateWheel(sfObj *obj)
{
    EnemyWheelWork *ew;
    sgBone *bone;
    float *pos;
    sgVec4 vec;
    sgVec4 trot;
    sgVec4 rrot;
    float d;
    int i;
    int nomove;                                         /* one bit for each wheel that does not turn */
    int *wheel_name;

    ew = EnemyObjWork(obj);
    nomove = 0;
    switch (EnemyObjAnimeNum(obj)) {
    case EN_WHEEL_ANM_RIGHTTURN: nomove = ~1; break;
    case EN_WHEEL_ANM_LEFTTURN: nomove = ~2; break;
    }
    sgQuatFromAxisAngle(rrot, sg_vector_unit_y, -EnemyQuatToAngle(EnemyObjCharaRot(obj)));
    wheel_name = (int *)(EnemyObjType(obj) ? wheel_name2 : wheel_name1);
    for (i = 0; i < 4; i++) {
        bone = EnemyObjGetCharaBone(obj, wheel_name[i]);
        pos = sgBoneAbsTrans(bone);
        if (!(nomove & 1 << i)) {
            sgVector3Sub(vec, pos, ew->wheel[i]);
            sgQuatMulVector(vec, rrot, vec);
            d = vec[2] / wheel_size[i];
            sgQuatFromAxisAngle(trot, sg_vector_unit_x, -d);
            sgQuatMul(ew->wheel_rot[i], ew->wheel_rot[i], trot);
        }
        sgBoneSetLocalRot(bone, ew->wheel_rot[i]);
        sgVectorCopy(ew->wheel[i], pos);
    }
}

static void (*wheel_jump_table[EN_WHEEL_STEP_MAX])(sfObj *) = {     /* 0x2a9568 */
    EnemyWheelControlInit, EnemyWheelControlWander, EnemyWheelControlIntoDoor, EnemyWheelControlFromDoor, EnemyWheelControlDamage,
    EnemyWheelControlEvent
};

// XBOX 0x000cfcc0 PC 0x004cc980
static void EnemyWheelControl(sfObj *obj)
{
    EnemyWheelWork *ew;
    int step;

    ew = EnemyObjWork(obj);
    EnemyWheelSetEventDamageCheck(obj);
    if (ew->on_attack) {
        if (--ew->on_attack == 0) EnemyBattleAttackEnd(obj, 0);
    }
    if (IS_TURNING(obj)) {
        switch (EnemyObjAnimeNum(obj)) {
        case EN_WHEEL_ANM_RIGHTTURN:
            EnemyWheelControlAnimeRightTurn(obj);
            break;
        case EN_WHEEL_ANM_LEFTTURN:
            EnemyWheelControlAnimeLeftTurn(obj);
            break;
        }
    } else {
        step = EnemyObjStep(obj);
        wheel_jump_table[step](obj);
    }
    switch (EnemyObjCondition(obj)) {
    case ENEMY_CONDITION_DAMAGE:
    case ENEMY_CONDITION_DEAD:
    case ENEMY_CONDITION_EVENT:
        break;
    default:
        EnemyBattleAttackSetDamageExtent(obj, 0, 1.0f, 1.0f);
        /* BUG (original): a bracket in the wrong place. The time stands with the type instead of the health, so the type is always 0 and the health
           is added in every frame instead of every second. On easy and normal type 0 gets nothing, so no chair recovers (type 1 was to get 1 and 1.5
           a second); on hard every chair gets 1 in each frame, 30 a second, except while it slides from a hit (planned: 1, and 2 for type 1). The
           damage above also has a fixed 0 as type: a chair with somebody in it does no more than an empty one, though it has values of its own.
           Whether that was meant is not known. */
        EnemyBattleAddHP(obj, EnemyParameterAutoRecover(ENEMY_KIND_WHEEL, (float)EnemyObjParameterType(obj) * EnemySecondPerFrame()));
        break;
    }
}

// XBOX 0x000cddd0 PC 0x004ca9d0
static void EnemyWheelControlInit(sfObj *obj)
{
    EnemyWheelWork *ew;
    sgBone *bone;
    int i;
    int *wheel_name;

    ew = EnemyObjWork(obj);
    EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
    wheel_name = (int *)(EnemyObjType(obj) ? wheel_name2 : wheel_name1);
    for (i = 0; i < 4; i++) {
        bone = EnemyObjGetCharaBone(obj, wheel_name[i]);
        sgBoneGetAbsTrans(bone, ew->wheel[i]);
        sgBoneGetLocalRot(bone, ew->wheel_rot[i]);
    }
    if ((EnemyObjFirstStatus(obj) & ENEMY_STATUS_MASK) == ENEMY_STATUS_EVENT_1) EnemyObjSetStep(obj, EN_WHEEL_STEP_EVENT);
    else EnemyObjSetStep(obj, EN_WHEEL_STEP_WANDER);
}

/* the hospital's corridor, whose 22 doors lead to other rooms in every game (GameSceneLinkhs32DoorAssignedScene) */
static int IsHs32(void)
{
    if (EnemyNowStage() == GAME_STAGE_HOSPITAL && EnemyNowScene() == SCENE_HS32_CORRIDOR) return 1;
    return 0;
}

/* where the key of Eileen's room lies */
static int IsKeyRoom(int n)
{
    if (IsHs32() && hs32_roomdata.door_num[n] == SCENE_HS14_KEY) return 1;
    return 0;
}

// XBOX 0x000cdea0 PC 0x004caaa0
static int IsEileensRoom(int n)
{
    if (IsHs32() && hs32_roomdata.door_num[n] == SCENE_HS10_EILEEN) return 1;
    return 0;
}

/* Chooses at random a closed door, never that of the key's room. Tries ten times for one that is more than 5 m away from Henry and from the camera,
   and takes the last one if there is none. */
// XBOX 0x000cded0 PC 0x004caad0
static int get_door_number(sfObj *obj)
{
    int i;
    int n;
    int m;
    float *ppos;
    sgVec4 pos;
    sgVec4 cpos;

    m = EnemyGetDoorNumber();
    ppos = EnemyGetPlayerPos(ENEMY_PLAYER_TYPE_PLAYER);
    EnemyGetCameraPos(cpos);
    for (i = 0; i < 10; i++) {
        do n = ftoi(sgMathRandF() * m); while (IsKeyRoom(n) || !EnemyIsDoorClose(n));
        EnemyGetDoorPos(n, pos);
        if (EnemyMeasureTargetDistXZSq(ppos, pos) > SQUARE(1000.0f) && EnemyMeasureTargetDistXZSq(cpos, pos) > SQUARE(1000.0f)) break;
    }
    return n;
}

/* The same for a chair at a junction, before it rolls on: returns the door only if the place on the rails that is nearest to it lies straight ahead
   on the chair's way, with no wall in between, else WHEEL_NO_DOOR. */
// XBOX 0x000cdfb0 PC 0x004cabb0
static int get_door_number_with_rail_check(sfObj *obj)
{
    EnemyWheelWork *ew;
    int n;
    sgVec4 tpos;
    sgVec4 dpos;
    int junction[2];
    float dir;

    ew = EnemyObjWork(obj);
    n = get_door_number(obj);
    EnemyGetDoorPos(n, dpos);
    EnemyRailGetNearPoint(tpos, junction, dpos);
    if (EnemyClCheckHitToWall(0, EnemyObjCharaCenterPos(obj), tpos, METER(0.1f))) return WHEEL_NO_DOOR;
    dir = EnemyMeasureTargetDir(tpos, EnemyObjCharaPos(obj));
    if (sgMathAbsF(sgMathAngleRegulateF(ew->target_dir - dir)) < RAD(1)) return n;
    return WHEEL_NO_DOOR;
}

/* The figure in the chair stirs now and then. */
// XBOX 0x000ce080 PC 0x004cac70
static void change_anime(sfObj *obj)
{
    float r;

    r = sgMathRandF();
    switch (EnemyObjAnimeNum(obj)) {
    case EN_WHEEL_ANM_NT:
        if (r < 0.002f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT2);
        else if (r < 0.004f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT3);
        break;
    case EN_WHEEL_ANM_NT2:
    case EN_WHEEL_ANM_NT3:
        if (EnemyAnimeIsOver(obj) && sgMathRandF() < 0.6f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        break;
    }
}

/* Rolls forwards: the weaker it is, the slower, down to a tenth of its speed. */
// XBOX 0x000ce1a0 PC 0x004cada0
static void move_forward(sfObj *obj)
{
    sgVec4 vec;
    float d;

    EnemyQuatToVectorZ(vec, EnemyObjCharaRot(obj));
    d = EnemyParameterMoveSpeed(ENEMY_KIND_WHEEL, EnemyObjType(obj));
    d *= EnemyBattleHPRate(obj) * 0.009f + 0.1f;
    sgVector3Scale(vec, vec, d * EnemySecondPerFrame());
    EnemyClAddMove(obj, vec);
}

/* Rolls to the nearest rail and along it, and chooses the next one at each junction. If it touches the player, WANDER_TO_RAIL begins
   again (EnemyEDWheelHitPlayer) and it goes away from him. */
// XBOX 0x000ce5e0 PC 0x004cb260
static void EnemyWheelControlWander(sfObj *obj)
{
    EnemyWheelWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 tpos;
    float dt;
    float dir;
    float tdir;
    float pdir;
    float d;
    int junction[2];
    int f;
    int m;
    int n;
    int i;
    float dm;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dir = EnemyQuatToAngle(rot);
    pdir = EnemyPlayerDirection(obj, ENEMY_PLAYER_TYPE_PLAYER);
    dt = EnemySecondPerFrame();
    EnemyEventSet(EnemyEDClCheckLastCollidePlayer, obj, EnemyEDWheelHitPlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        EnemyWheelSoundStart(obj);
        ew->jc_count = 0;
        EnemyObjNextSubStep(obj);
    /* fall through */
    case WANDER_TO_RAIL:                                /* to a rail, rather one that lies ahead */
        if (EnemyWheelCheckCharaHit(obj)) {             /* turns round */
            sgVectorCopy(ew->target, pos);
            ew->target_dir = sgMathAngleRegulateF(dir + RAD(180));
            if (sgMathRandF() < 0.5f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
            else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
            EnemyWheelSoundStop(obj);
            return;
        }
        tdir = EnemyRailGetNearPointWithDirection(tpos, junction, pos, dir);
        if (EnemyMeasureTargetDistXZSq(tpos, pos) < ON_RAIL_SQ) {       /* it is there: which way along it? */
            sgVectorCopy(ew->target, tpos);
            dir = sgMathAngleRegulateF(tdir - dir);
            f = 0;
            if (EnemyClCheckLastCollidePlayer(obj)) {
                d = sgMathAngleRegulateF(pdir - tdir);
                if (sgMathAbsF(d) < RAD(90)) {          /* not toward Henry */
                    f ^= 1;
                    dir = sgMathAngleRegulateF(dir + RAD(180));
                    tdir = sgMathAngleRegulateF(tdir + RAD(180));
                }
            }
            ew->target_jc = junction[f];
            ew->target_dir = tdir;
            if (sgMathAbsF(dir) < RAD(30)) EnemyObjNextSubStep(obj);
            else if (dir > 0.0f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
            else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
            /* Also if it does not turn: then it rolls on without a sound until its next turn. Everywhere else the sound stops only for a turn or a
               hit; whether this was meant is not known */
            EnemyWheelSoundStop(obj);
            return;
        }
        break;
    case WANDER_TO_JUNCTION:                            /* to target_jc */
        EnemyRailGetNearPoint(tpos, junction, pos);
        if (EnemyMeasureTargetDistXZSq(tpos, pos) > ON_RAIL_SQ) {
            EnemyObjSetSubStep(obj, WANDER_TO_RAIL);
            return;
        }
        if (EnemyWheelCheckCharaHit(obj)) {             /* turns round, to the other end of the rail */
            sgVectorCopy(ew->target, pos);
            if (junction[0] == ew->target_jc) ew->target_jc = junction[1];
            else ew->target_jc = junction[0];
            ew->target_dir = sgMathAngleRegulateF(ew->target_dir + RAD(180));
            if (sgMathRandF() < 0.5f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
            else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
            EnemyWheelSoundStop(obj);
            return;
        }

        EnemyRailGetJunctionPosition(ew->target_jc, tpos);
        if (EnemyMeasureTargetDistXZSq(tpos, pos) < SQUARE(20.0f)) {      /* it is there: n is the rail it takes */
            sgVectorCopy(ew->target, tpos);
            m = EnemyRailGetJunctionBranchNumber(ew->target_jc);
            n = -1;
            d = sgMathAbsF(sgMathAngleRegulateF(pdir - dir));
            dm = RAD(30);
            if (d < sgMathRandF() * RAD(180)) {         /* straight on: the more likely the more the player is in front of it */
                for (i = 0; i < m; i++) {
                    d = sgMathAbsF(sgMathAngleRegulateF(EnemyRailGetJunctionDirection(ew->target_jc, i) - dir));
                    if (d < dm) {
                        dm = d;
                        n = i;
                    }
                }
            }
            if (n < 0) {                                /* any other */
                for (i = 0; i < 2; i++) {
                    n = ftoi(sgMathRandF() * itof(m));
                    d = sgMathAngleRegulateF(EnemyRailGetJunctionDirection(ew->target_jc, n) - dir);
                    if (sgMathAbsF(d) < RAD(150)) break;        /* rather not back */
                }
            }

            tdir = EnemyRailGetJunctionDirection(ew->target_jc, n);
            ew->target_dir = tdir;
            ew->target_jc = EnemyRailGetJunctionBranch(ew->target_jc, n);
            d = sgMathAngleRegulateF(tdir - dir);
            f = 0;                                      /* 1: it does not roll on in this frame */
            if (sgMathAbsF(d) > RAD(30)) {
                f = 1;
                if (d > 0.0f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
                else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
                EnemyWheelSoundStop(obj);
            }

            ew->jc_count++;
            if (ew->jc_count >= 5) {                    /* time for a door, if the scene has some */
                m = EnemyGetDoorNumber();
                if (m) {
                    n = get_door_number_with_rail_check(obj);
                    if (n >= 0) {                       /* not WHEEL_NO_DOOR */
                        ew->target_door = n;
                        EnemyObjSetStep(obj, EN_WHEEL_STEP_INTO_DOOR);
                        f = 1;
                    }
                }
            }
            if (f) return;
        }
        break;
    }
    EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(90));
    EnemyObjSetCharaRot(obj, rot);
    move_forward(obj);
    if (EnemyObjType(obj)) change_anime(obj);
}

/* Goes through the door target_door. In the room behind it, it is out of sight until it comes out of another door. It never goes in to Eileen: at her
   door it turns back. */
// XBOX 0x000cec80 PC 0x004cb8d0
static void EnemyWheelControlIntoDoor(sfObj *obj)
{
    EnemyWheelWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 vec2;
    float dt;
    float dir;
    float tdir;
    float d;
    int junction[2];

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dir = EnemyQuatToAngle(rot);
    dt = EnemySecondPerFrame();
    EnemyEventSet(EnemyEDClCheckLastCollidePlayer, obj, EnemyEDWheelHitPlayer, obj);
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyGetDoorPos(ew->target_door, tpos);
        EnemyRailGetNearPoint(ew->target, junction, tpos);
        EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        EnemyWheelSoundStart(obj);
        EnemyObjNextSubStep(obj);
    /* fall through */
    case INTO_DOOR_TO_POINT:
        if (EnemyMeasureTargetDistXZSq(ew->target, pos) < SQUARE(20.0f)) {
            EnemyGetDoorPos(ew->target_door, tpos);
            tdir = EnemyMeasureTargetDir(tpos, pos);
            ew->target_dir = tdir;
            d = sgMathAngleRegulateF(tdir - dir);
            if (sgMathAbsF(d) > RAD(30)) {
                if (d > 0.0f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
                else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
                EnemyWheelSoundStop(obj);
            }
            EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
            if (IsEileensRoom(ew->target_door)) {
                EnemyObjSetSubStep(obj, INTO_DOOR_EILEEN);
            } else {
                EnemyDoorOpen(ew->target_door);
                EnemyObjNextSubStep(obj);
            }
            break;
        }
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        move_forward(obj);
        break;
    case INTO_DOOR_WAIT:
        EnemyGetDoorPos(ew->target_door, ew->target);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        if (EnemyIsDoorOpen(ew->target_door)) {
            EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
            EnemyObjNextSubStep(obj);
        } else if (EnemyIsDoorClose(ew->target_door)) {
            EnemyDoorOpen(ew->target_door);
        }
        break;
    case INTO_DOOR_TO_DOOR:
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        move_forward(obj);
        EnemyQuatToVectorZ(vec, rot);
        sgVector3Sub(vec2, ew->target, pos);
        if (sgVector3Dot(vec, vec2) < 0.0f) EnemyObjNextSubStep(obj);
        break;
    case INTO_DOOR_THROUGH:                             /* and on into the room */
        sgVu0SinCos(vec, ew->target[3]);
        sgVector3Scale(vec, vec, -METER(10.0f));
        sgVector3Add(tpos, ew->target, vec);
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, tpos, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        move_forward(obj);
        if (EnemyMeasureTargetDistXZSq(pos, ew->target) > SQUARE(200.0f)) {
            EnemyDoorClose(ew->target_door);
            EnemyObjSetCondition(obj, ENEMY_CONDITION_HIDDEN);
            ew->target_door = WHEEL_NO_DOOR;
            EnemyObjNextSubStep(obj);
        }
        break;
    case INTO_DOOR_HIDDEN:                              /* out of sight, on average for a third of a second */
        if (sgMathRandF() < 0.1f) {
            do ew->target_door = get_door_number(obj); while (IsEileensRoom(ew->target_door));
            EnemyObjSetStep(obj, EN_WHEEL_STEP_FROM_DOOR);
        }
        break;
    case INTO_DOOR_EILEEN:
        EnemyGetDoorPos(ew->target_door, ew->target);
        if (EnemyMeasureTargetDistXZSq(pos, ew->target) < SQUARE(90.0f)) {
            EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
            ew->target_dir = ew->target[3];
            sgVectorCopy(ew->target, pos);
            if (sgMathRandF() < 0.5f) EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_RIGHTTURN);
            else EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_LEFTTURN);
            EnemyWheelSoundStop(obj);
            EnemyObjSetStep(obj, EN_WHEEL_STEP_WANDER);
            break;
        }
        EnemyTurnToTargetHorizontalLimitAngle(rot, pos, ew->target, dt * RAD(90));
        EnemyObjSetCharaRot(obj, rot);
        move_forward(obj);
        break;
    }
}

/* Comes out of the door target_door. On the way it goes through everything, and cannot be hurt. */
// XBOX 0x000cf180 PC 0x004cbda0
static void EnemyWheelControlFromDoor(sfObj *obj)
{
    EnemyWheelWork *ew;
    float *pos;
    sgVec4 rot;
    sgVec4 tpos;
    sgVec4 vec;
    float dt;                                           /* never read */
    int i;
    int n;
    float dir;

    ew = EnemyObjWork(obj);
    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    dt = EnemySecondPerFrame();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:                          /* 1 m behind the door */
        EnemyObjSetCondition(obj, ENEMY_CONDITION_NORMAL);
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        EnemyClSetType(obj, EN_CL_TYPE_THROUGH_ALL);
        EnemyDoorOpen(ew->target_door);
        EnemyGetDoorPos(ew->target_door, ew->target);
        sgVu0SinCos(vec, ew->target[3]);
        sgVector3Scale(vec, vec, -METER(1.0f));
        sgVector3Add(tpos, ew->target, vec);
        EnemyObjSetCharaPos(obj, tpos);
        sgQuatFromAxisAngle(rot, sg_vector_unit_y, ew->target[3]);
        EnemyObjSetCharaRot(obj, rot);
        EnemyClResetPos(obj);
        EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        EnemyWheelSoundStart(obj);
        EnemyObjNextSubStep(obj);
        break;
    case FROM_DOOR_WAIT:                                /* until the door is open */
        if (EnemyIsDoorOpen(ew->target_door)) EnemyObjNextSubStep(obj);
        else if (EnemyIsDoorClose(ew->target_door)) EnemyDoorOpen(ew->target_door);
        break;
    case FROM_DOOR_THROUGH:                             /* until it is over the corridor's floor */
        move_forward(obj);
        if (EnemyMeasureMyFloor(0, obj)) {
            EnemyDoorClose(ew->target_door);
            EnemyObjNextSubStep(obj);
        }
        break;
    case FROM_DOOR_AWAY:                                /* until it is 40 cm away from the door */
        move_forward(obj);
        if (EnemyMeasureTargetDistXZSq(ew->target, pos) > SQUARE(80.0f)) {
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            for (i = 0; i < 5; i++) {                   /* perhaps straight on into a door opposite */
                n = get_door_number(obj);
                if (n == ew->target_door) continue;
                EnemyGetDoorPos(n, tpos);
                dir = sgMathAngleRegulateF(EnemyMeasureTargetDir(tpos, ew->target) - ew->target[3]);
                if (sgMathAbsF(dir) < RAD(30)) {
                    ew->target_door = n;
                    EnemyObjSetStep(obj, EN_WHEEL_STEP_INTO_DOOR);
                    return;
                }
            }
            ew->target_door = WHEEL_NO_DOOR;
            EnemyObjSetStep(obj, EN_WHEEL_STEP_WANDER);
        }
        break;
    }
}

/* It has been hit: is pushed away. A dead one stays in this step, so hits still push it. */
// XBOX 0x000cf420 PC 0x004cc060
static void EnemyWheelControlDamage(sfObj *obj)
{
    EnemyWheelWork *ew;
    sgVec4 vec;
    float dt;
    float rdt;
    sgVec4 dir;
    sgVec4 rrot;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    rdt = EnemyReverseDT();
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN: {
        EnemyBattleDamage bd;
        if (ew->target_door != WHEEL_NO_DOOR) {         /* also one from which it has turned back long ago: then a closed door is heard closing */
            EnemyDoorClose(ew->target_door);
            ew->target_door = WHEEL_NO_DOOR;
        }
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
        EnemyObjSetCondition(obj, ENEMY_CONDITION_DAMAGE);
        EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
        EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
        EnemyWheelAnimeSet(obj, EN_WHEEL_ANM_NT);
        EnemyWheelSoundStop(obj);
        EnemyBattleDamageSynthesize(&bd, obj);
        if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallTX(obj, SE_WHEEL_DAMAGE);
        sgQuatConjugate(rrot, EnemyObjCharaRot(obj));
        sgQuatMulVector(dir, rrot, bd.dir);             /* nobody reads dir */
        EnemyBattleReduceHP(obj, bd.damage);
        sgVector3Scale(ew->shock, bd.dir, bd.shock);
        ew->timer = bd.shock * 0.05f + 0.5f;
        EnemyObjNextSubStep(obj);
    }
    /* fall through */
    case DAMAGE_SLIDE:                                  /* until timer is over */
        sgVector3Scale(vec, ew->shock, dt * 20.0f);
        EnemyClAddMove(obj, vec);
        rdt *= rdt; rdt *= rdt;
        sgVector3Scale(ew->shock, ew->shock, rdt);
        ew->timer -= dt;
        if (ew->timer <= 0.0f) {
            if (EnemyBattleHP(obj) <= 0.0f) {
                if (EnemyObjCondition(obj) != ENEMY_CONDITION_DEAD) {
                    EnemyObjSetCondition(obj, ENEMY_CONDITION_DEAD);
                    EnemyBattleKilledCountUpByLastHitKind(obj);
                    if (EnemyObjType(obj) == WHEEL_TYPE_OCCUPIED) EnemyObjChangeShadow(obj, WHEEL_TYPE_EMPTY);
                }
            } else {
                EnemyObjSetStep(obj, EN_WHEEL_STEP_WANDER);
            }
        }
        break;
    }
}

/* The one in scene 31 of the hospital (ENEMY_STATUS_EVENT_1): only sits there, does no damage and takes none. When Henry has left, it does not come
   back; instead there is one more in the corridor (EVENT_WHEEL_SEEN). */
// XBOX 0x000ce210 PC 0x004cae30
static void EnemyWheelControlEvent(sfObj *obj)
{
    switch (EnemyObjSubStep(obj)) {
    case ENEMY_SUB_STEP_BEGIN:
        EVENT_FLAG_ON(EVENT_WHEEL_SEEN);
        EnemyManageFlagSet(EnemyNowStage(), EnemyObjSerial(obj));
        EnemyObjSetCondition(obj, ENEMY_CONDITION_EVENT);
        EnemyClSetPriority(obj, EN_CL_PRIO_S_HEAVY);
        EnemyObjNextSubStep(obj);
        break;
    }
    if (EnemyObjType(obj)) change_anime(obj);
}

/* One frame of a turn on the spot, to target_dir, about the big wheel at base_pos. That wheel moves only as far as needed for the chair's middle to
   end over `target`. A half turn takes 0.8 seconds; on the way the chair tilts. */
// XBOX 0x000cf920 PC 0x004cc5e0
static void turn_main(sfObj *obj, float *base_pos)
{
    EnemyWheelWork *ew;
    float *pos;
    sgVec4 tpos;
    sgVec4 bpos;
    sgVec4 vec;
    sgVec4 rot;
    sgVec4 trot;
    float dir;
    float dt;
    float rate;                                         /* how much of the turn is done, 0 to 1 */
    float orate;                                        /* ... in the last frame */
    float d;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    dt = EnemySecondPerFrame();
    EnemyEventSet(EnemyEDClCheckLastCollidePlayer, obj, EnemyEDWheelHitPlayer, obj);
    switch (ew->anime_step) {
    case TURN_BEGIN:
        dir = EnemyQuatToAngle(EnemyObjCharaRot(obj));
        ew->turn_start_dir = dir;
        d = sgMathAbsF(sgMathAngleRegulateF(ew->target_dir - dir));
        if (d < RAD(3)) {
            EnemyWheelAnimeEnd(obj);
            return;
        }
        ew->turn_time_r = 1.0f / (d * 0.8f / RAD(180));
        ew->timer = 0.0f;
        ew->anime_step = TURN_GOES_ON;
    /* fall through */
    case TURN_GOES_ON:
        rate = ew->turn_time_r;
        orate = ew->timer * rate;
        ew->timer += dt;
        rate = ew->timer * rate;
        if (rate >= 1.0f) {
            EnemyWheelAnimeEnd(obj);
            return;
        }
        break;
    }

    pos = EnemyObjCharaCenterPos(obj);
    EnemyObjGetCharaRot(obj, rot);
    if (!EnemyMeasureMyFloor(&mres, obj)) {
        sgVectorCopy(mres.pos, EnemyObjCharaPos(obj));
        sgVectorCopy(mres.normal, (float *)en_vector_unit_y_minus);
    }

    /* tpos: where that wheel stands in this frame, between where it is now (bpos) and where it has to be at the end */
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, ew->target_dir);
    sgQuatMulVector(vec, trot, base_pos);
    sgVector3Add(tpos, ew->target, vec);
    tpos[1] = mres.pos[1];
    sgQuatMulVector(vec, rot, base_pos);
    sgVector3Add(bpos, pos, vec);
    bpos[1] = mres.pos[1];
    sgVector3Lerp(tpos, bpos, tpos, (rate - orate) / (1.0f - orate));

    /* the turn, and the tilt: most in the middle of it */
    d = sgMathAngleRegulateF(ew->target_dir - ew->turn_start_dir);
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, ew->turn_start_dir + d * rate);
    sgVu0QuatAdjustToNormal(rot, trot, mres.normal);
    rate = sgMathSinF(rate * RAD(180));
    sgQuatFromAxisAngle(trot, sg_vector_unit_x, rate * (sgMathAbsF(d * (1.0f / 6.0f)) + RAD(15)));
    sgQuatMul(rot, rot, trot);
    sgQuatFromAxisAngle(trot, sg_vector_unit_z, rate * d * (-1.0f / 6.0f));
    sgQuatMul(rot, rot, trot);
    EnemyObjSetCharaRot(obj, rot);

    sgQuatMulVector(vec, rot, base_pos);
    sgVector3Sub(bpos, tpos, vec);
    sgVector3Sub(vec, bpos, pos);
    EnemyClAddMove(obj, vec);
}

static void EnemyWheelControlAnimeRightTurn(sfObj *obj) { turn_main(obj, (float *)left_point); }
static void EnemyWheelControlAnimeLeftTurn(sfObj *obj) { turn_main(obj, (float *)right_point); }

/* A turn is over: the chair gets its exact place and direction. In WANDER it now follows the rail. */
// XBOX 0x000cf660 PC 0x004cc300
static void EnemyWheelAnimeEnd(sfObj *obj)
{
    EnemyWheelWork *ew;
    sgVec4 trot;
    EnemyMeasureResult mres;

    ew = EnemyObjWork(obj);
    if (EnemyMeasureMyFloor(&mres, obj)) {
        sgVec4 pos;
        sgVectorCopy(pos, ew->target);
        pos[1] = mres.pos[1] - METER(0.5f);
        sgVector3Sub(pos, pos, EnemyObjCharaCenterPos(obj));
        EnemyClAddMove(obj, pos);
    }
    sgQuatFromAxisAngle(trot, sg_vector_unit_y, ew->target_dir);
    EnemyObjSetCharaRot(obj, trot);
    switch (EnemyObjStep(obj)) {
    case EN_WHEEL_STEP_WANDER:
        EnemyObjSetSubStep(obj, WANDER_TO_JUNCTION);
        break;
    }
    EnemyObjSetAnimeNum(obj, EN_WHEEL_ANM_NT);
    EnemyWheelSoundStart(obj);
}

/* Returns 1 if another enemy is in its way: within 70 cm, and at most 60 degrees to a side. The player and Eileen do not count. */
// XBOX 0x000ce270 PC 0x004cae90
static int EnemyWheelCheckCharaHit(sfObj *obj)
{
    EnemyClHitResult *cres;
    sgVec4 pos;
    sgVec4 tpos;
    sgVec4 vec;
    sgVec4 dir;
    int r;

    cres = EnemyClHitResultTmpNew();
    EnemyClMovePartGetPos(obj, pos);
    r = 0;
    EnemyClIgnorePlayer();
    if (EnemyClCheckHitSphereOnlyChara(cres, pos, METER(0.7f), obj)) {
        EnemyQuatToVectorZ(dir, EnemyObjCharaRot(obj));
        EnemyClHitResultGetPos(cres, tpos);
        sgVector3Sub(vec, tpos, pos);
        sgVectorNormalize(vec, vec);
        if (sgVector3Dot(vec, dir) >= 0.5f) r = 1;
    }
    EnemyClExistPlayer();
    EnemyClHitResultTmpDelete(cres);
    return r;
}

/* Registers what a hit will do to it in this frame. While it goes through a door it cannot be hurt. */
// XBOX 0x000cf730 PC 0x004cc3e0
static void EnemyWheelSetEventDamageCheck(sfObj *obj)
{
    EnemyObjWork(obj);
    switch (EnemyObjStep(obj)) {
    case EN_WHEEL_STEP_INTO_DOOR:
        if (EnemyObjSubStep(obj) >= INTO_DOOR_WAIT) break;
    /* fall through */
    case EN_WHEEL_STEP_WANDER:
        EnemyEventSetChangeStep(EnemyEDBattleDamageCheck, obj, obj, EN_WHEEL_STEP_DAMAGE);
        break;
    case EN_WHEEL_STEP_DAMAGE:
        EnemyEventSet(EnemyEDBattleDamageCheck, obj, EnemyEDWheelAdditionalDamage, obj);
        break;
    }
}

/* For two frames whoever is within 50 cm of it is hurt. */
// XBOX 0x000ce320 PC 0x004caf70
static void EnemyWheelSetAttack(sfObj *obj)
{
    EnemyWheelWork *ew;
    float d;

    ew = EnemyObjWork(obj);
    if (!EnemyMayAttackPlayer(ENEMY_PLAYER_TYPE_PLAYER)) {
        EnemyBattleAttackEnd(obj, 0);
        ew->on_attack = 0;
        return;
    }
    d = EnemyParameterAttackPoint(ENEMY_KIND_WHEEL, EnemyObjType(obj), 1);
    if (EnemyBattleAttackStart(obj, 0, BAK_WHEEL_DASH, d, 50.0f, SF_CLD_TYPE_SPHERE, EN_ATTACK_DIR_NONE)) {
        ew->on_attack = 2;
        EnemyBattleAttackChangePos(obj, 0, EnemyObjCharaCenterPos(obj), METER(0.5f));
    }
}

// XBOX 0x000ce3b0 PC 0x004cb000
static void EnemyWheelSoundStart(sfObj *obj)
{
    if (EnemySoundTypeRank(obj, EN_SOUND_TYPE_WHEEL) == EN_SOUND_RANK_NONE) EnemySoundTypeEntry(obj, EN_SOUND_TYPE_WHEEL);
}

static void EnemyWheelSoundStop(sfObj *obj) { EnemySoundTypeRemove(obj, EN_SOUND_TYPE_WHEEL); }

/* It has touched Henry (Eileen does not set this off): hurts whoever is within 50 cm, and looks for its way again. One that was on its way to a door
   gives that up. */
// XBOX 0x000ce3d0 PC 0x004cb020
static void EnemyEDWheelHitPlayer(void *obj, int result)
{
    EnemyWheelWork *ew;

    ew = EnemyObjWork(obj);
    EnemyWheelSetAttack(obj);
    if (EnemyObjCheckAndSetStepChangeFlag(obj)) return;
    switch (EnemyObjStep(obj)) {
    case EN_WHEEL_STEP_WANDER:
        EnemyObjSetSubStep(obj, WANDER_TO_RAIL);
        break;
    case EN_WHEEL_STEP_INTO_DOOR:
    case EN_WHEEL_STEP_FROM_DOOR:
        EnemyDoorClose(ew->target_door);
        if (EnemyObjCondition(obj) == ENEMY_CONDITION_NORMAL) {
            EnemyClSetPriority(obj, EN_CL_PRIO_LIGHT);
            EnemyClSetType(obj, EN_CL_TYPE_NORMAL_H);
            EnemyObjSetStep(obj, EN_WHEEL_STEP_WANDER);
        }
        break;
    }
}

/* Hit again while it still slides from the last hit, or when it is dead. */
// XBOX 0x000ce450 PC 0x004cb0a0
static void EnemyEDWheelAdditionalDamage(void *obj, int result)
{
    EnemyWheelWork *ew;
    EnemyBattleDamage bd;
    sgVec4 vec;

    ew = EnemyObjWork(obj);
    EnemyBattleDamageSynthesize(&bd, obj);
    if (EnemyBattleDamageSoundType(bd.kind)) EnemySoundCallTX(obj, SE_WHEEL_DAMAGE);
    EnemyBattleReduceHP(obj, bd.damage);
    sgVector3Scale(vec, bd.dir, bd.shock);
    sgVector3Add(ew->shock, ew->shock, vec);
    ew->timer = ew->timer * 0.5f + bd.shock * 0.05f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
