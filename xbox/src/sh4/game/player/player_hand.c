/* sh4/game/player/player_hand.c: Henry's hands reach for a place: the arms are bent by inverse kinematics (bones 1d right and 1c left). */
#include "player.h"
#include "sg_ikhandle.h"

static struct {
    sgVec4 target_r, target_l;                  /* 00 how far the hands should be moved; added up during a frame */
    sgVec4 current_r, current_l;                /* 20 how far they are: follows target */
} lwork;

// XBOX 0x00131150 PC 0x00531ff0
void PlayerHandInitLWork(void)
{
    sgVectorCopy(lwork.target_r, sg_vector_zero);
    sgVectorCopy(lwork.target_l, sg_vector_zero);
    sgVectorCopy(lwork.current_r, sg_vector_zero);
    sgVectorCopy(lwork.current_l, sg_vector_zero);
}

// XBOX 0x00131190 PC 0x005320b0
void PlayerHandSetTarget(float *right, float *left)
{
    sgVector3Add(lwork.target_r, lwork.target_r, right);
    sgVector3Add(lwork.target_l, lwork.target_l, left);
}

// XBOX 0x001311c0 PC 0x00532120
void PlayerHandSetCurrent(float *right, float *left)
{
    sgVector3Copy(lwork.current_r, right);
    sgVector3Copy(lwork.current_l, left);
}

/* the hands go to their target at no more than 50 a second, and turn toward it a sixteenth of the way in a frame */
// XBOX 0x001311e0 PC 0x00532170
void PlayerHandSetPos(void)
{
    float len_r = sgVector3Length(lwork.target_r);
    float len_l = sgVector3Length(lwork.target_l);
    float len_c;
    sgVec4 nom_r, nom_l;

    sgVector3Normalize(nom_r, lwork.target_r);
    sgVector3Normalize(nom_l, lwork.target_l);
    if (len_r > 200.0f) len_r = 200.0f;
    if (len_l > 200.0f) len_l = 200.0f;
    {
        float sb, a;
        float rslt;
        sgVec4 nom_c;
        len_c = sgVector3Length(lwork.current_r);
        sb = len_r - len_c;
        a = sgMathAbsF(sb);
        if (a < sfSysEnvSPF() * 50.0f) rslt = len_r;
        else if (sb > 0.0f) rslt = len_c + sfSysEnvSPF() * 50.0f;
        else rslt = len_c - sfSysEnvSPF() * 50.0f;
        sgVectorNormalize(nom_c, lwork.current_r);
        nom_r[0] = (nom_c[0] * 15.0f + nom_r[0]) / 16.0f;
        nom_r[1] = (nom_c[1] * 15.0f + nom_r[1]) / 16.0f;
        nom_r[2] = (nom_c[2] * 15.0f + nom_r[2]) / 16.0f;
        sgVectorNormalize(nom_r, nom_r);
        sgVector3Scale(lwork.current_r, nom_r, rslt);
    }
    {
        float sb, a;
        float rslt;
        sgVec4 nom_c;
        len_c = sgVector3Length(lwork.current_l);
        sb = len_l - len_c;
        a = sgMathAbsF(sb);
        if (a < sfSysEnvSPF() * 50.0f) rslt = len_l;
        else if (sb > 0.0f) rslt = len_c + sfSysEnvSPF() * 50.0f;
        else rslt = len_c - sfSysEnvSPF() * 50.0f;
        sgVectorNormalize(nom_c, lwork.current_l);
        nom_l[0] = (nom_c[0] * 15.0f + nom_l[0]) / 16.0f;
        nom_l[1] = (nom_c[1] * 15.0f + nom_l[1]) / 16.0f;
        nom_l[2] = (nom_c[2] * 15.0f + nom_l[2]) / 16.0f;
        sgVectorNormalize(nom_l, nom_l);
        sgVector3Scale(lwork.current_l, nom_l, rslt);
    }
    if (sgVector3Length(lwork.current_l) > 0.1f || sgVector3Length(lwork.current_r) > 0.1f) {
        sgIKHandle *h_r = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_HAND_R);
        sgIKHandle *h_l = sgAnimeBoneIKHandle(sfCharacterAnime(playerw[0].obj), PLAYER_BONE_IK_HAND_L);
        sgBone *b_r = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_HAND_R);
        sgBone *b_l = sfCharacterBone(playerw[0].obj, PLAYER_BONE_IK_HAND_L);
        sgVec4 pos_r, pos_l;
        sgBoneGetAbsTrans(b_r, pos_r);
        sgBoneGetAbsTrans(b_l, pos_l);
        sgVector3Add(pos_r, pos_r, lwork.current_r);
        sgVector3Add(pos_l, pos_l, lwork.current_l);
        sgIKHandleSetGoalPosition(h_r, pos_r);
        sgIKHandleSetGoalPosition(h_l, pos_l);
        sgIKHandleSolve(h_r);
        sgIKHandleSolve(h_l);
    }
    sgVectorCopy(lwork.target_r, sg_vector_zero);
    sgVectorCopy(lwork.target_l, sg_vector_zero);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
