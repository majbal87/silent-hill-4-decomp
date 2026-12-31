/* sh4/game/eileen/eil_sound.c: the sounds Eileen makes: her cries and breath, her weapons, her steps. What she says in words are voice files, played
   by EileenEventTalk (eileen_event.c).

   EilSe plays a sound where she stands; without 3D sound it is silent from 23 m on. A sound that belongs to a frame of an animation can be asked for
   in two ways: EilSeFrame is called in every frame of the action, EilSeFrameSet once, and EileenSound does the rest. Both keep their state in the
   same field (se_reset_frame), so only one of them can be used at a time. EileenSound also makes her steps. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of eil_path.c and of eil_weapon.c: the files there that have them fill the sets the
                                           program has */
#include "eileen.h"
#include "sys_sound.h"

/* her weapons, whether they hit or not; the gun has SE_EILEEN_GUN */
#define EIL_SE_SWING_HANDBAG    40125
#define EIL_SE_SWING_CLUB       40127
#define EIL_SE_SWING_ROD        40126
#define EIL_SE_SWING_CHAIN      40128
/* her steps, by the ground (sfMaphitMaterialType) */
#define EIL_SE_STEP_CONCRETE    40104
#define EIL_SE_STEP_FLESH       40105
#define EIL_SE_STEP_IRON        40106
#define EIL_SE_STEP_GRASS       40107
#define EIL_SE_STEP_EARTH       40108
#define EIL_SE_STEP_WATER       40109
#define EIL_SE_STEP_WOOD        40110
#define EIL_SE_STEP_CARPET      40111
#define EIL_SE_STEP_NET         40112
#define EIL_SE_STEP_GLASS       40113
#define EIL_SE_STEP_RUBBLE      40114

/* This one is heard the same everywhere. Its only use is her death in the last fight. */
// XBOX 0x00049740 PC 0x00442be0
void EilSd(EileenWork *eil, int sd_no)
{
    sfSdCallEx(sd_no, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
}

// XBOX 0x00049760 PC 0x00442c00
void EilSe(EileenWork *eil, int se_no)
{
    sfSePosCallEx(se_no, 1.0f, eil->local_pos, 0, 0, SE_RANGE, 1);
}

/* No sound waits any more. 1000 is later than any frame: so the next look at the animation finds it at an earlier one, and a sound may come. */
// XBOX 0x00049790 PC 0x00442c30
void EilSeFrameReset(EileenWork *eil)
{
    eil->se_reset_frame = 1000;
    eil->se_no = 0;
}

/* Plays the sound once when the animation reaches frame fr_no, and again each time the animation has started over. se_reset_frame is -1 while the
   sound is still to come. */
// XBOX 0x000497b0 PC 0x00442c50
void EilSeFrame(EileenWork *eil, int se_no, int fr_no)
{
    sgAnime *anm = EilGetAnime(eil);
    int fr = sgAnimeCurrentFrame(anm);

    if (fr < eil->se_reset_frame) eil->se_reset_frame = -1;
    if (eil->se_reset_frame < 0 && fr >= fr_no) {
        EilSe(eil, se_no);
        eil->se_reset_frame = fr_no;
    }
}

/* The same for a single call: the sound is kept, and EilSeFrameExec plays it. */
// XBOX 0x00049820 PC 0x00442cc0
void EilSeFrameSet(EileenWork *eil, int se_no, int fr_no)
{
    eil->se_set_frame = fr_no;
    eil->se_reset_frame = 1000;
    eil->se_no = se_no;
}

// XBOX 0x00049850 PC 0x00442cf0
static void EilSeFrameExec(EileenWork *eil)
{
    sgAnime *anm = EilGetAnime(eil);
    int fr;

    if (eil->se_no) {
        fr = sgAnimeCurrentFrame(anm);
        if (fr < eil->se_reset_frame) eil->se_reset_frame = -1;
        if (eil->se_reset_frame < 0 && fr >= eil->se_set_frame) {
            EilSe(eil, eil->se_no);
            eil->se_reset_frame = eil->se_set_frame;
        }
    }
}

/* the sound of a swing or a shot, whether it hits or not */
// XBOX 0x000498d0 PC 0x00442d70
void EilSeArmsAttack(EileenWork *eil, EileenArmsTypeNo weapon)
{
    int se_no = 0;

    switch (weapon) {
    case EIL_ARMS_HANDBAG: se_no = EIL_SE_SWING_HANDBAG; break;
    case EIL_ARMS_CLUB:    se_no = EIL_SE_SWING_CLUB; break;
    case EIL_ARMS_ROD:     se_no = EIL_SE_SWING_ROD; break;
    case EIL_ARMS_CHAIN:   se_no = EIL_SE_SWING_CHAIN; break;
    case EIL_ARMS_GUN:     se_no = SE_EILEEN_GUN; break;
    }

    if (se_no) EilSe(eil, se_no);
}

/* the sound of a step on this ground */
// XBOX 0x00049940 PC 0x00442de0
static int GetFootSE(sfMaphitMaterialType mat)
{
    switch (mat) {
    case MH_MATERIAL_CON:    return EIL_SE_STEP_CONCRETE;
    case MH_MATERIAL_TUCHI:  return EIL_SE_STEP_EARTH;
    case MH_MATERIAL_KUSA:   return EIL_SE_STEP_GRASS;
    case MH_MATERIAL_TETU:   return EIL_SE_STEP_IRON;
    case MH_MATERIAL_MIZU:   return EIL_SE_STEP_WATER;
    case MH_MATERIAL_TREE:   return EIL_SE_STEP_WOOD;
    case MH_MATERIAL_JUUTAN: return EIL_SE_STEP_CARPET;
    case MH_MATERIAL_AMI:    return EIL_SE_STEP_NET;
    case MH_MATERIAL_GARAS:  return EIL_SE_STEP_GLASS;
    case MH_MATERIAL_NIKU:   return EIL_SE_STEP_FLESH;
    case MH_MATERIAL_GAREKI: return EIL_SE_STEP_RUBBLE;
    }
    return EIL_SE_STEP_CONCRETE;                /* any other ground sounds like concrete */
}

/* A step sounds when the foot whose turn it is comes down. When it has left the ground again, it is the other foot's turn. */
// XBOX 0x000499c0 PC 0x00442e60
static void FootSE(EileenWork *eil)
{
    static int left_right = 0;                  /* 0: it is the left foot's turn, 1: the right one's */
    static int foot_on = 0;                     /* 1: this foot is on the ground, and has sounded */
    sgPolygon *poly = eil->ground_poly;
    sfMaphitMaterialType mat;
    sgVec4 v;

    if (!poly) return;
    mat = sfMaphitPolygonMaterial(poly);
    sgVectorCopy(v, eil->local_pos);

    if (left_right == 0) {
        if (!foot_on) {
            if (eil->left_foot_on) {
                sfSePosCallEx(GetFootSE(mat), 1.0f, v, 0, 0, SE_RANGE, 1);
                foot_on = 1;
            }
        } else {
            if (!eil->left_foot_on) {
                foot_on = 0;
                left_right ^= 1;
            }
        }
    } else {
        if (!foot_on) {
            if (eil->right_foot_on) {
                sfSePosCallEx(GetFootSE(mat), 1.0f, v, 0, 0, SE_RANGE, 1);
                foot_on = 1;
            }
        } else {
            if (!eil->right_foot_on) {
                foot_on = 0;
                left_right ^= 1;
            }
        }
    }
}

// XBOX 0x00049aa0 PC 0x00442f60
void EileenSound(EileenWork *eil)
{
    FootSE(eil);
    EilSeFrameExec(eil);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
