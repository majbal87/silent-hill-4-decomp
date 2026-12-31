/* sglib/animation/sg_ikhandle.c and sg_ik2bsolver.c: inverse kinematics. A handle bends a chain of two bones so that its end reaches a goal:
   Henry's foot on a higher floor, Eileen's gun hand held toward an enemy. A skeleton keeps its handles in a list (sgAnimeAddIKHandle, sg_anime.h).
   The fields' names are the developers' (prototype). */
#ifndef SG_IKHANDLE_H
#define SG_IKHANDLE_H
#include "sg_bone.h"

typedef enum { SG_IK_RESULT_NONE, SG_IK_RESULT_OK, SG_IK_RESULT_BEYOND } sgIKSolveResult;   /* BEYOND: the goal is out of reach */
typedef enum { SG_IK_SOLVER_NONE, SG_IK_SOLVER_2B, SG_IK_SOLVER_MAX } sgIKHandleSolverType;

typedef struct sgIKHandle {
    sgVec4 acceleration[2];      /* 00  only with damping, so not used */
    float damping_ratio;         /* 20  never set, so always 0: no damping. Else this step's share in the mix with the last turn */
    sgBone *bone;                /* 24  stands at the goal */
    sgBone *start;               /* 28  first bone of the chain */
    sgBone *end;                 /* 2c  the chain's end; its parent is the second bone */
    sgIKSolveResult (*solver)(struct sgIKHandle *handle); /* 30 */
    sgIKSolveResult solve_result;/* 34 */
    float reach_constrain;       /* 38  how far the chain may stretch, as a share of its length */
    float close_constrain;       /* 3c  how far it may fold together, as a share of its length */
    struct sgIKHandle *next;     /* 40 */
} sgIKHandle;                    /* 0x50 bytes, rounded up like sgBone (sgAnimeWorkIKHandleSetBuffer) */
typedef char sgIKHandle_size_check[sizeof(sgIKHandle) == 0x50 ? 1 : -1];

void sgIKHandleConstruct(sgIKHandle *handle, sgBone *h_bone);
void sgIKHandleCopy(sgIKHandle *dst, sgIKHandle *src);
sgBone *sgIKHandleBone(sgIKHandle *handle);
void sgIKHandleSetStart(sgIKHandle *handle, sgBone *start);
sgBone *sgIKHandleStart(sgIKHandle *handle);
void sgIKHandleSetEnd(sgIKHandle *handle, sgBone *end);
sgBone *sgIKHandleEnd(sgIKHandle *handle);
void sgIKHandleSetSolver(sgIKHandle *handle, sgIKHandleSolverType solver_type);
void sgIKHandleSetGoalPosition(sgIKHandle *handle, float *goal);
void sgIKHandleGetGoalPosition(sgIKHandle *handle, float *goal);
void sgIKHandleSetReachConstraint(sgIKHandle *handle, float r);
void sgIKHandleSetCloseConstraint(sgIKHandle *handle, float r);
void sgIKHandleSolve(sgIKHandle *handle);

/* sg_ik2bsolver.c */
sgIKSolveResult sgIK2BSolver(sgIKHandle *handle);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
