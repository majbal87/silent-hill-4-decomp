/* sh4/game/eileen/eil_sound.c: the sounds Eileen makes: her cries and breath, her weapons, her steps. What she says in words are voice files, played
   by EileenEventTalk (eileen_event.c).

   EilSe plays a sound where she stands; without 3D sound it is silent from 23 m on. A sound that belongs to a frame of an animation can be asked for
   in two ways: EilSeFrame is called in every frame of the action, EilSeFrameSet once, and EileenSound does the rest. Both keep their state in the
   same field (se_reset_frame), so only one of them can be used at a time. EileenSound also makes her steps. */
#include "eileen.h"
#include "sys_sound.h"


/* This one is heard the same everywhere. Its only use is her death in the last fight. */
// PC 0x00442be0
void EilSd(EileenWork *eil, int sd_no)
{
    sfSdCallEx(sd_no, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
}

// PC 0x00442c00
void EilSe(EileenWork *eil, int se_no)
{
    sfSePosCallEx(se_no, 1.0f, eil->local_pos, 0, 0, SE_RANGE, 1);
}

/* No sound waits any more. 1000 is later than any frame: so the next look at the animation finds it at an earlier one, and a sound may come. */
// PC 0x00442c30
void EilSeFrameReset(EileenWork *eil)
{
    eil->se_reset_frame = 1000;
    eil->se_no = 0;
}

/* Plays the sound once when the animation reaches frame fr_no, and again each time the animation has started over. se_reset_frame is -1 while the
   sound is still to come. */
// PC 0x00442c50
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
// PC 0x00442cc0
void EilSeFrameSet(EileenWork *eil, int se_no, int fr_no)
{
    eil->se_set_frame = fr_no;
    eil->se_reset_frame = 1000;
    eil->se_no = se_no;
}

// PC 0x00442cf0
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
// PC 0x00442d70
void EilSeArmsAttack(EileenWork *eil, EileenArmsTypeNo weapon)
{
    int se_no = 0;

    switch (weapon) {
    case EIL_ARMS_HANDBAG: se_no = 40125; break;
    case EIL_ARMS_CLUB:    se_no = 40127; break;
    case EIL_ARMS_ROD:     se_no = 40126; break;
    case EIL_ARMS_CHAIN:   se_no = 40128; break;
    case EIL_ARMS_GUN:     se_no = SE_EILEEN_GUN; break;
    }

    if (se_no) EilSe(eil, se_no);
}

/* the sound of a step on this ground */
// PC 0x00442de0
static int GetFootSE(sfMaphitMaterialType mat)
{
    switch (mat) {
    case MH_MATERIAL_CON:    return 40104;      /* concrete */
    case MH_MATERIAL_TUCHI:  return 40108;      /* earth */
    case MH_MATERIAL_KUSA:   return 40107;      /* grass */
    case MH_MATERIAL_TETU:   return 40106;      /* iron */
    case MH_MATERIAL_MIZU:   return 40109;      /* water */
    case MH_MATERIAL_TREE:   return 40110;
    case MH_MATERIAL_JUUTAN: return 40111;      /* carpet */
    case MH_MATERIAL_AMI:    return 40112;      /* net */
    case MH_MATERIAL_GARAS:  return 40113;      /* glass */
    case MH_MATERIAL_NIKU:   return 40105;      /* flesh */
    case MH_MATERIAL_GAREKI: return 40114;      /* rubble */
    }
    return 40104;                               /* any other ground sounds like concrete */
}

/* A step sounds when the foot whose turn it is comes down. When it has left the ground again, it is the other foot's turn. */
// PC 0x00442e60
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

// PC 0x00442f60
void EileenSound(EileenWork *eil)
{
    FootSE(eil);
    EilSeFrameExec(eil);
}
