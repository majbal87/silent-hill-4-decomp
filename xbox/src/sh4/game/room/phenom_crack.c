/* sh4/game/room/phenom_crack.c: the haunted crack: a group of cracks that opens in a wall and throbs, the more the nearer the camera is. The cracks
   themselves are an effect (erode_crack_3ldk.c). */
#include "game_room.h"
#include "game_effect.h"

#define CRACK_STEP_THROB        1               /* the step of PhenomCrackMain after the first */

/* one for each of the scenes 1 to 4: where it can be, and how far from there by chance. phenom_data.c lets it come in 1 and 2 only */
static sgVec4 crack_pos_list[4] = {
    { 1279.0f, -350.0f, -160.0f, 1.0f }, { -163.0f, -330.0f, -700.0f, 1.0f }, { 280.0f, -300.0f, 200.0f, 1.0f }, { -250.0f, -260.0f, 410.0f, 1.0f }
};
static sgVec4 crack_pop_area[4] = {
    { 0.0f, 50.0f, 200.0f, 1.0f }, { 0.0f, 50.0f, 150.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, { 100.0f, 0.0f, 0.0f, 1.0f }
};
static sgVec4 appear_wall[3] = { { -1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f } };      /* which way the wall looks */
static int room_to_dir[4] = { 0, 2, 0, 1 };
static sgVec4 mark_pos;                         /* where it was this time */
static int crack_app_flag;                      /* 1: it is there */

// XBOX 0x00146680 PC 0x005482e0
void PhenomCopyCrackMark(float *sv) { sgVectorCopy(sv, mark_pos); }

// XBOX 0x001466a0 PC 0x00548310
static void PhenomCrackMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    float level;
    float ratio;
    float dist;
    float rad;
    float attack;
    int room_no;
    float AllRadiusRatio;
    float CoreRadiusRatio;

    level = pptr->level;
    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            crack_app_flag = 1;
            room_no = gamew.scene - 1;
            sgVectorCopy(pptr->pos0, crack_pos_list[room_no]);
            pptr->pos0[0] += crack_pop_area[room_no][0] * sgMathRandF();
            pptr->pos0[1] += crack_pop_area[room_no][1] * sgMathRandF();
            pptr->pos0[2] += crack_pop_area[room_no][2] * sgMathRandF();
            sgVectorCopy(mark_pos, pptr->pos0);
            ppptr->id = GroupErodeCrack3LDK_EffectInstanceCreate(pptr->pos0, appear_wall[room_to_dir[room_no]], 140.0f, 20.0f, 10.0f);
            sgVectorCopy(pptr->spot, pptr->pos0);
            pptr->spot[1] = -50.0f;
            obj->step++;
            break;
        case CRACK_STEP_THROB:
            ratio = level / PHENOM_LEVEL_MAX;
            AllRadiusRatio = 0.15f + 0.85f * sgMathSqrtF(sgMathSqrtF(ratio));
            CoreRadiusRatio = 0.35f + 0.65f * sgMathSqrtF(ratio);
            GroupErodeCrack3LDK_EffectInstanceRenewal(200.0f * (0.7f * AllRadiusRatio), 200.0f * (0.1f * CoreRadiusRatio), ratio, 0.0f);
            dist = PhenomGetCameraDist(pptr->pos0);
            rad = phenom_data[PHENOM_CRACK].rad;
            if (dist <= rad) attack = (rad - dist) / rad;
            else attack = 0.0f;
            GroupErodeCrack3LDK_AttackMotionRate(attack, 0.0f);
            break;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        if (crack_app_flag) {
            GroupErodeCrack3LDK_EffectInstanceVanish(20.0f);
            crack_app_flag = 0;
        }
        break;
    }
}

// XBOX 0x001468f0 PC 0x00548580
void PhenomCrackInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    crack_app_flag = 0;
    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomCrackMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
