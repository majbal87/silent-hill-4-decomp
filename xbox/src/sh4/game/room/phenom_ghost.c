/* sh4/game/room/phenom_ghost.c: a ghost hangs out of a wall, with the upper half of its body. The ghost itself is in en_wall_ghost.c. */
#include "game_room.h"
#include "en_ghost.h"

/* as in phenom_crack.c, one for each of the scenes 1 to 4 */
static sgVec4 ghost_pos_list[4] = {
    { 1279.0f, -400.0f, -140.0f, 1.0f }, { 650.0f, -400.0f, -750.0f, 1.0f }, { -30.0f, -400.0f, 300.0f, 1.0f }, { -250.0f, -260.0f, 410.0f, 1.0f }
};
static sgVec4 ghost_pop_area[4] = {
    { 0.0f, 50.0f, 240.0f, 1.0f }, { 0.0f, 50.0f, 0.0f, 1.0f }, { 50.0f, 50.0f, 0.0f, 1.0f }, { 100.0f, 0.0f, 0.0f, 1.0f }
};
static sgVec4 appear_wall[3] = { { -1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f } };
static int room_to_dir[4] = { 0, 0, 1, 1 };
static sgVec4 mark_pos;
static int ghost_app_flag;

// XBOX 0x00147640 PC 0x00549370
void PhenomCopyGhostMark(float *sv) { sgVectorCopy(sv, mark_pos); }

// XBOX 0x00147660 PC 0x005493a0
static void PhenomGhostMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    int room_no;

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            ghost_app_flag = 1;
            room_no = gamew.scene - 1;
            EnemyWallGhostConstruct();
            sgVectorCopy(pptr->pos0, ghost_pos_list[room_no]);
            pptr->pos0[0] += ghost_pop_area[room_no][0] * sgMathRandF();
            pptr->pos0[1] += ghost_pop_area[room_no][1] * sgMathRandF();
            pptr->pos0[2] += ghost_pop_area[room_no][2] * sgMathRandF();
            sgVectorCopy(mark_pos, pptr->pos0);
            EnemyWallGhostAppear(pptr->pos0, appear_wall[room_to_dir[room_no]]);
            sgVectorCopy(pptr->spot, pptr->pos0);
            pptr->spot[1] = -50.0f;
            obj->step++;
            break;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        if (ghost_app_flag) {
            EnemyWallGhostDisappear();
            ghost_app_flag = 0;
        }
        break;
    }
}

// XBOX 0x00147760 PC 0x005494e0
void PhenomGhostInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    ghost_app_flag = 0;
    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomGhostMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
