/* sh4/game/enemy/en_ikhandle.c: a hand or foot of an enemy that stays at a place of its own while the body moves (sg_ikhandle.h).
   A handle is "free" while the animation leads it, and in use while `goal` counts. */
#define NO_PC_FLOATS                    /* XBOX: of the files en_effect_obj.c, en_event.c, en_eventdrive.c, en_external.c, en_ikhandle.c the Xbox
                                           program has the three numbers of sh4.h for 3 only. Which ones cannot be told from the program;
                                           that en_event.c, en_eventdrive.c and en_external.c have them is a guess */
#include "enemy.h"

// XBOX 0x00066cb0 PC 0x00462a80
EnemyIKHandle *EnemyIKHandleWorkAllocate(sfObj *obj) { return EnemyObjWorkAllocateDirect(obj, sizeof(EnemyIKHandle)); }

// XBOX 0x00066cc0 PC 0x00462a90
void EnemyIKHandleConstruct(EnemyIKHandle *eih, sfObj *obj, int bone_no)
{
    sgIKHandle *handle;
    sgBone *bone;
    sgVec4 pos;

    handle = sgAnimeBoneIKHandle(EnemyObjCharaAnime(obj), bone_no);
    eih->IKHandle = handle;
    eih->free_flag = 1;
    bone = sgIKHandleBone(handle);
    sgBoneGetAbsTrans(bone, pos);
    eih->goal[0] = pos[0];
    eih->goal[1] = pos[1];
    eih->goal[2] = pos[2];
    sgIKHandleSetReachConstraint(handle, 0.95f);
    sgIKHandleSetCloseConstraint(handle, 0.5f);
}

/* the character has gone over to another skeleton */
// XBOX 0x00066d40 PC 0x00462b10
void EnemyIKHandleReconstruct(EnemyIKHandle *eih, sfObj *obj, int bone_no)
{
    sgIKHandle *handle;
    sgBone *bone;
    sgVec4 pos;

    handle = sgAnimeBoneIKHandle(EnemyObjCharaAnime(obj), bone_no);
    if (!handle) return;
    eih->IKHandle = handle;
    bone = sgIKHandleBone(handle);
    if (eih->free_flag) {
        EnemyCharaBoneRelease(bone);
    } else {
        pos[0] = eih->goal[0];
        pos[1] = eih->goal[1];
        pos[2] = eih->goal[2];
        pos[3] = 0.0f;
        sgBoneSetAbsTrans(bone, pos);
    }
    sgIKHandleSetReachConstraint(handle, 0.95f);
    sgIKHandleSetCloseConstraint(handle, 0.5f);
}

// XBOX 0x00066de0 PC 0x00462bb0
void EnemyIKHandleRestore(EnemyIKHandle *eih, sgBone *goal)
{
    sgVec4 pos;                             /* pos[3] is left as it is */

    if (eih->free_flag) return;
    pos[0] = eih->goal[0];
    pos[1] = eih->goal[1];
    pos[2] = eih->goal[2];
    sgBoneSetAbsTrans(goal, pos);
}

/* gives the limb back to the animation */
// XBOX 0x00066e30 PC 0x00462bf0
void EnemyIKHandleRelease(EnemyIKHandle *eih)
{
    sgBone *bone;
    sgVec4 pos;

    eih->free_flag = 1;
    if (!EnemyCheckBoneIsGlobal(sgIKHandleBone(eih->IKHandle))) return;
    EnemyCharaBoneRelease(sgIKHandleStart(eih->IKHandle));
    bone = sgIKHandleEnd(eih->IKHandle);
    sgBoneGetAbsTrans(bone, pos);
    EnemyCharaBoneRelease(sgBoneParent(bone));
    EnemyCharaBoneRelease(bone);
    bone = sgIKHandleBone(eih->IKHandle);
    sgBoneSetAbsTrans(bone, pos);
    EnemyCharaBoneRelease(bone);
}

/* the limb stays where it is now */
// XBOX 0x00066ec0 PC 0x00462c80
void EnemyIKHandleUse(EnemyIKHandle *eih)
{
    sgBone *bone;
    sgVec4 pos;

    eih->free_flag = 0;
    bone = sgIKHandleBone(eih->IKHandle);
    sgBoneGetAbsTrans(bone, pos);
    eih->goal[0] = pos[0];
    eih->goal[1] = pos[1];
    eih->goal[2] = pos[2];
}

// XBOX 0x00066f10 PC 0x00462cd0
void EnemyIKHandleSetPos(EnemyIKHandle *eih, float *pos)
{
    sgBone *bone;

    eih->goal[0] = pos[0];
    eih->goal[1] = pos[1];
    eih->goal[2] = pos[2];
    bone = sgIKHandleBone(eih->IKHandle);
    sgBoneSetAbsTrans(bone, pos);
    eih->free_flag = 0;
}

// XBOX 0x00066f50 PC 0x00462d10
void EnemyIKHandleGetPos(EnemyIKHandle *eih, float *pos) { sgIKHandleGetGoalPosition(eih->IKHandle, pos); }

/* does not let the limb's first bone turn further than `limit` about the y axis of its parent */
// XBOX 0x00066f60 PC 0x00462d20
void EnemyIKHandleCoordinate(EnemyIKHandle *eih, float limit)
{
    sgBone *bone, *bone2;
    sgVec4 rot, trot, trot2, vec;
    float d;

    bone = sgIKHandleStart(eih->IKHandle);
    bone2 = sgBoneParent(bone);
    sgBoneGetAbsRot(bone, rot);
    sgBoneGetAbsRot(bone2, trot);
    sgQuatConjugate(trot2, trot);
    sgQuatMul(trot2, trot2, rot);
    EnemyQuatToVectorZ(vec, trot2);
    d = sgVu0Atan(vec);
    if (d < -limit) d += limit;
    else if (d > limit) d -= limit;
    else d = 0.0f;
    if (sgMathAbsF(d) < 1.0f / 65536.0f) return;
    sgQuatFromAxisAngle(trot2, sg_vector_unit_y, -d);
    sgQuatMul(rot, rot, trot2);
    sgBoneSetAbsRot(bone, rot);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
