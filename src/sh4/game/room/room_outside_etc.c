/* sh4/game/room/room_outside_etc.c: two rare sights outside the flat's window: a balloon in the shape of a pink rabbit's head that drifts over
   the street ("UsaBall": usagi is Japanese for rabbit), and a head ("Kubi": head or neck) that drops past the window at night. Chance decides on the
   balloon each time Henry goes back to the flat through a hole (HoleAnotherToHole), and on the head each time he looks out (room_outside.c). While
   the balloon is there, the head does not come. */
#include "game_room.h"
#include "sys_storage.h"

#define USABALL_FILE(n) (FILE_USABALL + ((n) << 16))    /* 0 the model, 1 its texture */
#define KUBI_FILE(n) (FILE_EVENT_RL + ((n) << 16))

/* the steps of the balloon */
#define USABALL_STEP_INIT       0
#define USABALL_STEP_DRIFT      1
/* and of the head */
#define KUBI_STEP_INIT          0
#define KUBI_STEP_WAIT          1               /* until kubi_falltime */
#define KUBI_STEP_FALL          2
#define KUBI_STEP_GONE          3

static int kubi_move;                           /* 1: it comes */
static int usaball_move;
static sgVec4 usaball_rot;
static sgVec4 usaball_pos;
static unsigned int usaball_last_access;        /* play time when it was seen last: it goes on drifting while nobody looks */
static float usaball_time;                      /* 2: once there and back */
static int kubi_falltime;                       /* it falls after so many frames */
static int kubi_time;

static void RoomOutSideUsaBallInit(void);
static void RoomOutSideUsaBallControl(sfObj *obj);
static void RoomOutSideKubiInit(void);
static void RoomOutSideKubiControl(sfObj *obj);

// PC 0x0054fcd0
void RoomOutSideEtcInit(void)
{
    RoomOutSideUsaBallInit();
    RoomOutSideKubiInit();
}

// PC 0x0054fce0
void RoomOutSideEtcControl(sfObj *obj)
{
    if (usaball_move) {
        RoomOutSideUsaBallControl(obj);
    } else if (kubi_move) {
        RoomOutSideKubiControl(obj);
    }
}

// PC 0x0054f6a0
static void RoomOutSideUsaBallInit(void)
{
    sgVec4 pos = { 12370.0f, -4500.0f, -2000.0f, 1.0f };
    sgVec4 rot = { 0.0f, 0.0f, 0.0f, 0.0f };

    usaball_move = 0;
    usaball_time = sgMathRandF() * 2.0f;
    usaball_last_access = GameGetPlayTime();
    sgVectorCopy(usaball_pos, pos);
    sgVectorCopy(usaball_rot, rot);
}

/* one time in five */
// PC 0x0054f720
int RoomOutSideUsaBallSetRand(void)
{
    usaball_move = sgMathRandI() % 100 < 20;
    return usaball_move;
}

// PC 0x0054f750
static void RoomOutSideUsaBallDestruct(sfObj *obj)
{
    sfCharacterDestruct((sfCharacter *)obj->work_pt0);
    usaball_last_access = GameGetPlayTime();
}

// PC 0x0054f770
static void RoomOutSideUsaBallControl(sfObj *obj)
{
    sfCharacter *chara;
    sgVec4 pos0 = { 26260.0f, -8460.0f, 8650.0f, 1.0f };
    sgVec4 pos1 = { 16660.0f, -4260.0f, -6230.0f, 1.0f };
    float temp;
    sgVec4 q;

    if (usaball_move == 0) return;
    switch (obj->step) {
    case USABALL_STEP_INIT:
        sfObjSetDestructor(obj, RoomOutSideUsaBallDestruct);
        obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(sfCharacter));
        chara = (sfCharacter *)obj->work_pt0;
        sfFileLoad(USABALL_FILE(0));
        sfFileWait(0);
        sfCharacterConstruct(chara, sfFileArcGetAddress(USABALL_FILE(0)), sfFileArcGetAddress(USABALL_FILE(1)));
        usaball_time += (GameGetPlayTime() - usaball_last_access) * 0.0001f;
        obj->step++;
        break;
    case USABALL_STEP_DRIFT:
        temp = (sgMathSinF(usaball_time * 3.1415927f) + 1.0f) / 2.0f;
        sgVector3Lerp(usaball_pos, pos0, pos1, temp);
        usaball_time += 0.0001f;
        chara = (sfCharacter *)obj->work_pt0;
        sfCharacterSetTrans(chara, usaball_pos);
        temp = sgMathSinF(usaball_time * 3.1415927f * 5.0f) / 100.0f;
        usaball_rot[1] += temp;
        sgQuatFromEulerZYX(q, usaball_rot);
        sfCharacterSetRot(chara, q);
        break;
    }
    sfCharacterDraw(chara);
}

static void RoomOutSideKubiInit(void) { kubi_move = 0; }

/* at night, while no scene with people can start: one time in twenty */
// PC 0x0054f940
int RoomOutSideKubiSetRand(void)
{
    if (GameGet3LDKTime() != GAME_3LDK_TIME_NIGHT || RoomOutSideMobEventCanStartCheck() == 1) {
        kubi_move = 0;
    } else {
        kubi_move = sgMathRandI() % 100 < 5;
    }
    return kubi_move;
}

static void RoomOutSideKubiDestruct(sfObj *obj) { sfCharacterDestruct((sfCharacter *)obj->work_pt0); }

// PC 0x0054f990
static void RoomOutSideKubiControl(sfObj *obj)
{
    static sgVec4 kaiten_rot;                   /* "kaiten": how it turns each frame */
    static float fall_speed = 15.0f;
    static float fall_far = 200.0f;             /* so far before the camera it falls */
    static sgMat4 mat;
    sfCharacter *chara;
    sgVec4 pos = { 0.0f, -2000.0f, 0.0f, 1.0f };
    sgVec4 temp_pos = { 0.0f, 0.0f, 0.0f, 1.0f };
    sgVec4 q0, q1, q2;
    sgVec4 rot = { 0.0f, -3.14f, 0.0f, 0.0f };

    temp_pos[2] = fall_far;
    switch (obj->step) {
    case KUBI_STEP_INIT:
        sfObjSetDestructor(obj, RoomOutSideKubiDestruct);
        obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(sfCharacter));
        chara = (sfCharacter *)obj->work_pt0;
        sfFileLoad(KUBI_FILE(0));
        sfFileWait(0);
        sfCharacterConstruct(chara, sfFileArcGetAddress(KUBI_FILE(0)), sfFileArcGetAddress(KUBI_FILE(1)));
        sfCharacterSetTrans(chara, pos);
        sgQuatFromEulerZYX(q0, rot);
        sfCharacterSetRot(chara, q0);
        kubi_falltime = sgMathRandI() % 150 + 90;
        kubi_time = 0;
        obj->step++;
        break;
    case KUBI_STEP_WAIT:
        if (kubi_time++ > kubi_falltime) {
            chara = (sfCharacter *)obj->work_pt0;
            sfCharacterGetTrans(chara, pos);
            sfCameraGetViewWorldMatrix(mat);
            sgMatrixMulVector(pos, mat, temp_pos);
            pos[1] -= 150.0f;
            sfCharacterSetTrans(chara, pos);
            sgQuatFromMatrix(q0, mat);
            sgQuatFromEulerZXY(q1, rot);
            rot[0] = sgMathRandF() * 1.8f - 0.9f;
            rot[1] = 0.0f;
            rot[2] = sgMathRandF() * 6.0f - 3.0f;
            sgQuatFromEulerZXY(q2, rot);
            sgQuatMul(q1, q1, q2);
            sgQuatMul(q0, q0, q1);
            sfCharacterSetRot(chara, q0);
            kaiten_rot[0] = kaiten_rot[1] = kaiten_rot[3] = 0.0f;
            kaiten_rot[2] = sgMathRandF() * 0.2f - 0.1f;
            obj->step++;
        }
        break;
    case KUBI_STEP_FALL:
        chara = (sfCharacter *)obj->work_pt0;
        sfCharacterGetTrans(chara, pos);
        pos[1] += fall_speed;
        sfCharacterSetTrans(chara, pos);
        sfCharacterGetRot(chara, q0);
        sgQuatFromEulerZYX(q1, kaiten_rot);
        sgQuatMul(q0, q0, q1);
        sfCharacterSetRot(chara, q0);
        if (pos[1] > -1200.0f) obj->step++;
        break;
    case KUBI_STEP_GONE:
        break;
    }
    /* BUG (original): while the head waits to fall (KUBI_STEP_WAIT) and once it is gone (KUBI_STEP_GONE) nothing has set chara in this frame. The
       program then passes on what an earlier call has left on the stack; what a player would notice is not worked out. The Xbox version asks
       if (chara) */
    sfCharacterDraw(chara);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
