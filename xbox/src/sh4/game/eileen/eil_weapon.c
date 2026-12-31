/* sh4/game/eileen/eil_weapon.c: the weapon in Eileen's hand, and what swings on it and on her.

   She has at most one weapon (current_weapon). It is an object of its own: a character that hangs on her right hand, with a shape that hits. eileen.c
   gives and takes it (EileenWeaponCreate, EileenWeaponDelete), and during an attack switches its damage on and off (EileenWeaponHitSet,
   EileenWeaponHitDelete).

   Her weapons, EIL_ARMS_...: the handbag; the club, in the game "Nightstick"; the rod, "Riding Crop"; the chain; the gun, "Submachine Gun".

   Three simple simulations make things swing, one step a frame:
     Chain          for handbag and chain: a row of points, each hanging at a fixed distance from the one before; the bones are laid along them
     RodPoint       for the rod and her bust: the bone turns, with a delay, after the way it should point
     CenterSpring   for her bust: the bone itself lags behind its place and comes back
   The bust moves only in the other dress (McGetEileenDress), and Cynthia's in hers (cynthia.c); but in the demos Cynthia's moves as soon as
   Eileen has the other dress, even if she herself has not (game_demo.c).

   At the end of the file is the flash of the gun. */
#include "eileen.h"
#include "player_battle.h"      /* PlWeaponAdjustHitEileenArms */
#include "sf_2d.h"
#include "sg_animedata.h"
#include "sg_texture.h"
#include "sys_storage.h"

typedef struct {
    sgVec4 pos;                                 /* 00 */
    sgVec4 last;                                /* 10 where it was in the last frame */
    sgVec4 dpos;                                /* 20 how far it has moved since */
    float r;                                    /* 30 how far it hangs from the point above */
    float g;                                    /* 34 how strongly it is drawn down */
} ChainPoint;                                   /* 0x38 bytes */

typedef struct {
    ChainPoint chain_points[8];                 /* 000 */
    sgBone *bones[8];                           /* 1c0 */
    sgVec4 rot_offsets[8];                      /* 1e0 how the bones were turned at first; only the chain needs it */
    int n_points;                               /* 260 */
    float attenuation;                          /* 264 how much of its speed a point keeps */
    float gravity;                              /* 268 of the last point; each one further up has a tenth more */
} Chain;                                        /* 0x26c bytes */

typedef struct { Chain chain; } HandBagWork;    /* also used for the chain */

typedef struct {                                /* a point that a springy bone reaches for */
    sgVec4 last;                                /* 00 where it was in the last frame */
    sgVec4 dsp;                                 /* 10 how far it has moved since */
    sgVec4 point;                               /* 20 where it is, seen from the bone */
    sgBone *bone;                               /* 30 */
    float hardness;                             /* 34 0 to 1: how fast it gets there */
} RodPoint;                                     /* 0x38 bytes */

typedef struct {
    RodPoint rod_points[2];                     /* 00 */
    int n_points;                               /* 70 not used: there are always two */
} RodWork;                                      /* 0x74 bytes */

typedef struct {                                /* a bone that is drawn back to its place */
    sgVec4 last;                                /* 00 where it was in the last frame */
    sgVec4 def;                                 /* 10 its place, from the bone above */
    sgVec4 dsp;                                 /* 20 how far it has moved since the frame before */
    float dangle;                               /* 30 not used */
    sgBone *bone;                               /* 34 */
    float hardness;                             /* 38 0 to 1 */
} CenterSpring;                                 /* 0x3c bytes */

typedef struct {
    RodPoint rod;                               /* 00 */
    CenterSpring cs;                            /* 38 */
    sfCharacter *chara;                         /* 74 */
    sgBone *bust_bone;                          /* 78 */
    void *model_addr;                           /* 7c these two tell whether the character still has the same model */
    sgBone *character_bones;                    /* 80 */
} BustWork;                                     /* 0x84 bytes */

typedef struct {
    sfCharacter chara;                          /* 000 */
    EileenWork *eileen;                         /* 0f0 */
    sgBone *eil_hand;                           /* 0f4 not used */
    int weapon_kind;                            /* 0f8 EileenArmsTypeNo */
    sfCldObject *cld_object;                    /* 0fc what hits */
    sfCldObject *thigh_cld;                     /* 100 not used */
    BattleHit *battle_hit;                      /* 104 */
    sgVec4 pre_pos;                             /* 108 where the chain's end was in the last frame */
    int rot_hosei_on;                           /* 118 1: the weapon is to lie turned in her hand (EilWeaponRotHoseiSet) */
    float rot_hosei_ratio;                      /* 11c 0 to 1: how far it is turned */
    int fire_on;                                /* 120 1: the gun flashes */
    int fire_type;                              /* 124 which picture of the flash comes next: 0 to 2; 3: all have been shown */
    float fire_lit;                             /* 128 falls from 1.4 by 0.4 a frame; at 0 the flash is over */
    int chain_se_timer;                         /* 12c frames until the chain may clink again */
} EilWeaponWork;                                /* 0x130 bytes */

/* bones of her model; more of them in eil_anime.c */
#define EIL_BONE_THIGH_R  2
#define EIL_BONE_WEAPON_R 25                    /* hangs on the right hand: what she holds */

static sgVec4 gunfire_offset = { 34.0f, 0.0f, 14.0f, 0.0f };                    /* the muzzle, seen from the gun */

/* The attacks of each weapon by EilAttackKind: the normal one (also the middle and the lower attack), the three strikes of the special attack, and
   the one for an enemy on the floor. Never used: the second and third strike (EilAttackSpecial takes the first three times), and the club's last
   entry (TakeAttackMethod in eil_battle.c). The gun knows only one attack. */
static BattleAttackKind handbag_attack_kinds[5] = {
    BAK_PLAYER_EIL_HANDBAG_N, BAK_PLAYER_EIL_HANDBAG_3_1, BAK_PLAYER_EIL_HANDBAG_3_2, BAK_PLAYER_EIL_HANDBAG_3_3, BAK_PLAYER_EIL_HANDBAG_FINISH
};
static BattleAttackKind club_attack_kinds[5] = {
    BAK_PLAYER_EIL_CLUB_N, BAK_PLAYER_EIL_CLUB_3_1, BAK_PLAYER_EIL_CLUB_3_2, BAK_PLAYER_EIL_CLUB_3_3, BAK_PLAYER_EIL_CLUB_FINISH
};
static BattleAttackKind rod_attack_kinds[5] = {
    BAK_PLAYER_EIL_ROD_N, BAK_PLAYER_EIL_ROD_3_1, BAK_PLAYER_EIL_ROD_3_2, BAK_PLAYER_EIL_ROD_3_3, BAK_PLAYER_EIL_ROD_FINISH
};
static BattleAttackKind chain_attack_kinds[5] = {
    BAK_PLAYER_EIL_CHAIN_N, BAK_PLAYER_EIL_CHAIN_3_1, BAK_PLAYER_EIL_CHAIN_3_2, BAK_PLAYER_EIL_CHAIN_3_3, BAK_PLAYER_EIL_CHAIN_FINISH
};
static BattleAttackKind gun_attack_kinds[5] = {
    BAK_PLAYER_EIL_GUN_N, BAK_PLAYER_EIL_GUN_N, BAK_PLAYER_EIL_GUN_N, BAK_PLAYER_EIL_GUN_N, BAK_PLAYER_EIL_GUN_N
};

/* by EileenArmsTypeNo */
static int eil_arms_model_no[6] = {             /* model_type of eil_data.c */
    0, EIL_MODEL_HANDBAG, EIL_MODEL_CLUB, EIL_MODEL_ROD, EIL_MODEL_CHAIN, EIL_MODEL_GUN
};
static BattleAttackKind *eil_attack_kinds[6] = {
    0, handbag_attack_kinds, club_attack_kinds, rod_attack_kinds, chain_attack_kinds, gun_attack_kinds
};
/* How far from the enemy she attacks, 0.2 m more or less. With the gun it is the least distance: nearer than that she steps back. */
static float attack_ranges[6] = { 0.0f, METER(0.9f), METER(0.8f), METER(1.4f), METER(1.2f), METER(0.8f) };
static sgVec4 gun_shoot_range_v = { METER(8.0f), -20.0f, 0.0f, 1.0f };          /* from the muzzle: how far a shot goes */

static sfObj *current_weapon;                   /* 0: she has none */
static BattleHit arms_hit;                      /* its attack */
static sfCldObject eil_thigh_cld;               /* a box around her right thigh, which pushes the handbag away */
static sfCldObject arms_cld;                    /* the shape of the weapon that hits */

static void EilHandBag(sfObj *obj);
static void EilChain(sfObj *obj);
static void EilRod(sfObj *obj);
static void EilGunFire(sfObj *obj);

/* ---------------------------------------------------------------- the weapon */

/* Makes the weapon obj->kind (EIL_ARMS_...), puts it into her hand and gives it its shape. */
// XBOX 0x0004bbb0 PC 0x00445490
static void EilWeaponInit(sfObj *obj)
{
    sfCharacter *chara;
    sfCharacter *eil_chara;
    sgBone *eil_weapon_kp;
    sgBone *weapon_root;
    EilWeaponWork *work;
    int model_type;
    sfCldObject *cld_obj;

    work = (EilWeaponWork *)obj->work_pt0;
    work->cld_object = &arms_cld;
    work->battle_hit = &arms_hit;
    chara = &work->chara;
    work->weapon_kind = obj->kind;
    work->eileen = (EileenWork *)obj->work_pt1;
    model_type = eil_arms_model_no[work->weapon_kind];
    sfCharacterConstruct(chara, EilDataModel(model_type), EilDataTexture(model_type));
    sfCharacterSetShadowModel(chara, EilDataShadowModel(model_type));

    eil_chara = work->eileen->chara;
    eil_weapon_kp = sfCharacterBone(eil_chara, EIL_BONE_WEAPON_R);
    weapon_root = &chara->root;
    sgBoneSetParent(weapon_root, eil_weapon_kp);
    sgBoneSetLocalTrans(weapon_root, sg_vector_unit_w);
    sgBoneSetLocalRot(weapon_root, sg_vector_unit_w);

    GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
    GameObjEntryCharacter(obj, chara);
    if (work->weapon_kind == EIL_ARMS_GUN) GameObjSetPostRenderFunc(obj, EilGunFire);

    /* the shape that hits: from the model, or for the gun a line from the muzzle on */
    cld_obj = work->cld_object;
    sfCldObjectConstruct(cld_obj);
    if (work->weapon_kind != EIL_ARMS_GUN) {
        sfCharacterCldObjectCreate(chara, cld_obj);
    } else {
        sfCldPart *cld_part;
        sfCldObjectSetNParts(cld_obj, 1);
        cld_part = sfCldObjectPart(cld_obj, 0);
        if (cld_part) {
            sgLine *line;

            sfCldPartSetType(cld_part, SF_CLD_TYPE_LINE);
            line = sfCldPartLocalLine(cld_part);
            sgVectorCopy(line->start, gunfire_offset);
            sgVector3Add(line->end, line->start, gun_shoot_range_v);
            sfCldPartSetParent(cld_part, sfCharacterBone(chara, 0));
        }
    }
    PlWeaponAdjustHitEileenArms(cld_obj, work->weapon_kind);
    {
        int n, n_parts;

        n_parts = cld_obj->n_parts;
        for (n = 0; n < n_parts; n++) sfCldPartSetKind(sfCldObjectPart(cld_obj, n), CLD_KIND_EILEEN_WEAPON);
    }

    if (work->weapon_kind == EIL_ARMS_HANDBAG) {
        sfCldPart *part;

        cld_obj = &eil_thigh_cld;
        sfCldObjectConstruct(cld_obj);
        sfCldObjectSetNParts(cld_obj, 1);
        part = sfCldObjectPart(cld_obj, 0);
        if (part) {
            sgOBB *obb;

            sfCldPartSetType(part, SF_CLD_TYPE_OBB);
            obb = sfCldPartLocalOBB(part);
            sgMatrixCopy(obb->mat, sg_matrix_unit);
            obb->mat[3][1] = 50.0f;
            obb->half_w[0] = 18.0f;
            obb->half_w[1] = 30.0f;
            obb->half_w[2] = 18.0f;
            sfCldPartSetParent(part, sfCharacterBone(eil_chara, EIL_BONE_THIGH_R));
        }
    }
}

// XBOX 0x0004a5e0 PC 0x00443ac0
static void EilWeaponDestruct(sfObj *obj)
{
    EilWeaponWork *work = (EilWeaponWork *)obj->work_pt0;

    if (!work) return;
    if (work->weapon_kind == EIL_ARMS_HANDBAG) sfCldObjectDestruct(&eil_thigh_cld);
    sfCldObjectDestruct(work->cld_object);
    sfCharacterDestruct(&work->chara);
}

/* The club and the rod lie in her hand turned by 30 degrees ("hosei": correction). While she attacks, eileen.c says val 0 in every frame, and the
   weapon turns straight within ten frames; when it no longer does, the weapon turns back. */
// XBOX 0x0004a620 PC 0x00443b00
void EilWeaponRotHoseiSet(int val)
{
    EilWeaponWork *work;

    if (!current_weapon) return;
    work = (EilWeaponWork *)current_weapon->work_pt0;
    if (!work) return;
    work->rot_hosei_on = val;
}

// XBOX 0x0004a640 PC 0x00443b20
static void EilWeaponRotHosei(sfObj *obj)
{
    EilWeaponWork *work = (EilWeaponWork *)obj->work_pt0;
    sfCharacter *chara;
    sgVec4 q;
    float r;

    if (!work) return;

    chara = &work->chara;
    r = work->rot_hosei_ratio;
    if (work->rot_hosei_on) r += 0.1f;
    else r -= 0.1f;
    r = sgMathClampF(r, 0.0f, 1.0f);
    work->rot_hosei_ratio = r;
    sgQuatFromAxisAngle(q, sg_vector_unit_y, r * RAD(30.0f));
    sfCharacterSetRot(chara, q);
    work->rot_hosei_on = 1;
}

/* obj->step of a weapon: after the first it stays in the one of its kind */
#define EIL_WEAPON_STEP_INIT    0
#define EIL_WEAPON_STEP_CLUB    1
#define EIL_WEAPON_STEP_HANDBAG 2
#define EIL_WEAPON_STEP_CHAIN   3
#define EIL_WEAPON_STEP_ROD     4
#define EIL_WEAPON_STEP_GUN     5

/* The two steps of what swings: obj->step_s of EilHandBag, EilChain and EilRod, obj->step of EileenBust */
#define SWING_STEP_INIT         0
#define SWING_STEP_RUN          1

/* The function of the weapon's object. */
// XBOX 0x0004bdd0 PC 0x004456c0
static void EilWeapon(sfObj *obj)
{
    EilWeaponWork *work;
    sgVec4 v;
    sfCharacter *chara;

    work = (EilWeaponWork *)obj->work_pt0;
    switch (obj->step) {
    case EIL_WEAPON_STEP_INIT:
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EilWeaponWork));
        if (!obj->work_pt0) {
            sfObjDestruct(obj);
            return;
        }
        EilWeaponInit(obj);
        sfObjSetDestructor(obj, EilWeaponDestruct);
        obj->step++;
        work = (EilWeaponWork *)obj->work_pt0;
        if (work->weapon_kind == EIL_ARMS_HANDBAG) obj->step = EIL_WEAPON_STEP_HANDBAG;
        if (work->weapon_kind == EIL_ARMS_CHAIN) obj->step = EIL_WEAPON_STEP_CHAIN;
        if (work->weapon_kind == EIL_ARMS_ROD) obj->step = EIL_WEAPON_STEP_ROD;
        if (work->weapon_kind == EIL_ARMS_GUN) obj->step = EIL_WEAPON_STEP_GUN;
        work->chain_se_timer = 8;
        break;

    case EIL_WEAPON_STEP_CLUB:
        break;

    case EIL_WEAPON_STEP_HANDBAG:
        EilHandBag(obj);
        break;

    case EIL_WEAPON_STEP_CHAIN:
        EilChain(obj);
        {
            /* it clinks when its end moves more than 0.3 m in a frame, at most once in a second */
            sgVec4 p;
            float r;
            sgBone *bone;

            chara = &work->chara;
            bone = sfCharacterBone(chara, 8);
            sgBoneGetAbsTrans(bone, p);
            if (work->chain_se_timer <= 0) {
                sgVector3Sub(v, work->pre_pos, p);
                r = sgVector3Length(v);
                if (r > 60.0f) {
                    EilSe(work->eileen, EIL_SE_CHAIN);
                    work->chain_se_timer = 30;
                }
            } else {
                work->chain_se_timer--;
            }
            sgVectorCopy(work->pre_pos, p);
        }
        break;

    case EIL_WEAPON_STEP_ROD:
        EilRod(obj);
        break;

    case EIL_WEAPON_STEP_GUN:
        work->fire_lit -= 0.4f;
        if (work->fire_lit <= 0.0f) work->fire_on = 0;
        break;
    }

    if (work->weapon_kind == EIL_ARMS_ROD || work->weapon_kind == EIL_ARMS_CLUB) EilWeaponRotHosei(obj);
    sfCldObjectUpdate(work->cld_object);

    /* it is lit as she is */
    chara = work->eileen->chara;
    if (sfCharacterIsLightingOff(chara)) sfCharacterSetLightingOff(&work->chara, 1);
    else sfCharacterSetLightingOff(&work->chara, 0);
}

// XBOX 0x0004a700 PC 0x00443bd0
void EileenWeaponInit(void)
{
    current_weapon = 0;
}

/* Puts a weapon into her hand, in place of the old one. Returns 0 if she has none now. */
// XBOX 0x0004bfe0 PC 0x004458f0
int EileenWeaponCreate(EileenWork *eil, EileenArmsTypeNo arms_type)
{
    sfObj *optr;

    if (current_weapon) EileenWeaponDelete();
    optr = sfObjAllocate();
    if (!optr) return 0;
    if (arms_type == EIL_ARMS_NONE) return 0;

    sfObjConstruct(optr, EilWeapon);
    optr->kind = arms_type;
    optr->work_pt1 = (sfWork *)eil;
    EilWeapon(optr);
    current_weapon = optr;
    return 1;
}

// XBOX 0x0004a710 PC 0x00443be0
void EileenWeaponDelete(void)
{
    if (current_weapon) GameObjDestruct(current_weapon);
    current_weapon = 0;
}

/* An attack begins: from now on the weapon hurts what it touches, until EileenWeaponHitDelete. */
// XBOX 0x0004a730 PC 0x00443c00
void EileenWeaponHitSet(EilAttackKind sub_kind)
{
    EilWeaponWork *work;
    sfObj *optr = current_weapon;
    BattleHit *b_hit;
    BattleAttackKind at_kind;

    if (!optr) return;
    work = (EilWeaponWork *)optr->work_pt0;
    b_hit = work->battle_hit;
    at_kind = eil_attack_kinds[work->weapon_kind][sub_kind];
    BattleHitConstruct(b_hit, work->cld_object, at_kind);
    BattleHitSetOn(b_hit);

    /* a shot comes from the muzzle and goes along the line */
    if (work->weapon_kind == EIL_ARMS_GUN) {
        sgVec4 v;
        sfCldPart *cld_part = sfCldObjectPart(work->cld_object, 0);

        sfCldObjectUpdate(work->cld_object);
        if (cld_part) {
            sgLine *line = sfCldPartLine(cld_part);

            BattleHitSetOriginPoint(b_hit, line->start);
            sgVector3Sub(v, line->end, line->start);
            sgVector3Normalize(v, v);
            BattleHitSetDirection(b_hit, v);
        }
    }
}

/* Returns 1 if the attack has hit an enemy. */
// XBOX 0x0004a7e0 PC 0x00443cd0
int EileenWeaponHitCheck(void)
{
    EilWeaponWork *work;

    if (!current_weapon) return 0;
    work = (EilWeaponWork *)current_weapon->work_pt0;
    return BattleHitGetResult(work->battle_hit) == GB_HIT_RES_ENEMY_HIT;
}

/* The attack is over. Also called in every frame in which she does not attack. */
// XBOX 0x0004a810 PC 0x00443d00
void EileenWeaponHitDelete(void)
{
    EilWeaponWork *work;

    if (!current_weapon) return;
    work = (EilWeaponWork *)current_weapon->work_pt0;
    BattleHitDestruct(work->battle_hit);
}

/* The gun flashes: from now on a picture in each frame, until all three are shown. */
// XBOX 0x0004a830 PC 0x00443d20
void EileenWeaponGunfireSet(void)
{
    EilWeaponWork *work;

    if (!current_weapon) return;
    work = (EilWeaponWork *)current_weapon->work_pt0;
    work->fire_on = 1;
    work->fire_lit = 1.4f;
    work->fire_type = 0;
}

/* the distance to the enemy at which she attacks with it, see attack_ranges */
// XBOX 0x0004a870 PC 0x00443d50
float EilArmsRange(EileenArmsTypeNo arms_type)
{
    if (arms_type <= EIL_ARMS_NONE || arms_type >= EIL_ARMS_MAX) return 0.0f;
    return attack_ranges[arms_type];
}

/* ---------------------------------------------------------------- the handbag and the chain */

/* The point point_idx begins where this bone is. */
// XBOX 0x0004a890 PC 0x00443d70
static void ChainSetPoint(Chain *chain, int point_idx, sgBone *bone)
{
    ChainPoint *point;

    chain->bones[point_idx] = bone;
    point = &chain->chain_points[point_idx];
    sgBoneGetAbsTrans(bone, point->pos);
    sgBoneGetLocalRot(bone, chain->rot_offsets[point_idx]);
    sgVectorCopy(point->last, point->pos);
    sgVectorCopy(point->dpos, sg_vector_unit_w);
}

/* Called after ChainSetPoint for all points: takes the distances between them. a: how much of its speed a point keeps, g: the pull on the last
   one. */
// XBOX 0x0004a8e0 PC 0x00443df0
static void ChainCreate(Chain *chain, int n_points, float a, float g)
{
    int i;
    ChainPoint *point;
    ChainPoint *prev_point;

    chain->attenuation = a;
    chain->gravity = g;
    chain->n_points = n_points;
    chain->chain_points[0].r = 0.0f;
    for (i = 1; i < n_points; i++) {
        sgVec4 v;

        prev_point = &chain->chain_points[i - 1];
        point = &chain->chain_points[i];
        sgVector3Sub(v, point->pos, prev_point->pos);
        point->r = sgVector3Length(v);
    }

    g = chain->gravity;
    for (i = n_points - 1; i >= 0; i--) {
        point = &chain->chain_points[i];
        point->g = g;
        g *= 1.1f;
    }
}

/* One step of a point: on with its speed, and down; then back to its distance from the point above. */
// XBOX 0x0004a990 PC 0x00443eb0
static void ChainPointMove(Chain *chain, int idx)
{
    ChainPoint *point;
    ChainPoint *upper_point;
    sgVec4 pos;
    sgVec4 from_upper_dir;
    sgVec4 speed;
    sgVec4 v;

    point = &chain->chain_points[idx];
    upper_point = &chain->chain_points[idx - 1];

    sgVector3Sub(point->dpos, point->pos, point->last);
    sgVectorCopy(point->last, point->pos);
    sgVector3Scale(speed, point->dpos, chain->attenuation);
    sgVector3Add(pos, point->last, speed);
    sgVector3Scale(v, sg_vector_unit_y, point->g);      /* down: y grows downwards */
    sgVector3Add(pos, pos, v);

    sgVector3Sub(v, pos, upper_point->pos);
    sgVector3Normalize(from_upper_dir, v);
    sgVector3Scale(v, from_upper_dir, point->r);
    sgVector3Add(point->pos, upper_point->pos, v);
}

/* One step of all points. new_pos: where the first one is now. */
// XBOX 0x0004aa50 PC 0x00443ff0
static void ChainMove(Chain *chain, float *new_pos)
{
    ChainPoint *point;
    int n_points;
    int i;

    point = &chain->chain_points[0];
    sgVectorCopy(point->pos, new_pos);
    n_points = chain->n_points;
    for (i = 1; i < n_points; i++) ChainPointMove(chain, i);
}

/* Turns the bones so that each points to the next point: its x axis goes there. The last piece, the bag itself, tilts only a little to the side
   (local z at most 0.35), so its point is moved to where the bone now ends. */
// XBOX 0x0004aa90 PC 0x00444030
static void ChainToHandBag(Chain *chain)
{
    ChainPoint *point;
    ChainPoint *upper_point;
    int n_points;
    int idx;
    sgBone *bone;
    sgBone *upper_bone;
    sgVec4 q;
    sgVec4 q_inv;
    sgMat4 m;
    sgVec4 local_dir;
    sgVec4 v;
    sgVec4 vy;
    sgVec4 vz;

    n_points = chain->n_points;
    for (idx = 1; idx < n_points; idx++) {
        point = &chain->chain_points[idx];
        upper_point = &chain->chain_points[idx - 1];

        /* the direction to the next point, seen from the bone above */
        sgVector3Sub(v, point->pos, upper_point->pos);
        sgVector3Normalize(v, v);
        bone = chain->bones[idx - 1];
        upper_bone = sgBoneParent(bone);
        if (upper_bone) sgBoneGetAbsRot(upper_bone, q);
        else sgQuatCopy(q, sg_vector_unit_w);
        sgQuatConjugate(q_inv, q);
        sgQuatMulVector(local_dir, q_inv, v);
        if (idx == 2) {
            local_dir[2] = sgMathClampF(local_dir[2], -0.35f, 0.35f);
            sgVector3Normalize(local_dir, local_dir);
        }

        /* a turn whose x axis is that direction */
        sgVector3Normalize(v, local_dir);
        sgVector3Cross(vy, sg_vector_unit_z, v);
        sgVector3Normalize(vy, vy);
        sgVector3Cross(vz, v, vy);
        sgMatrixCopy(m, sg_matrix_unit);
        sgVectorCopy(m[0], v);
        sgVectorCopy(m[1], vy);
        sgVectorCopy(m[2], vz);
        sgVectorCopy(m[3], sg_vector_unit_w);
        sgQuatFromMatrix(q, m);
        sgBoneSetLocalRot(bone, q);

        if (idx == 2) {
            sgVector3Scale(v, sg_vector_unit_x, point->r);
            sgBoneRotTransVector3(v, bone, v);
            sgVectorCopy(point->pos, v);
        }
        sgBoneSetAbsTrans(chain->bones[idx], point->pos);
    }
    bone = chain->bones[n_points - 1];
    sgBoneSetLocalRot(bone, sg_vector_unit_w);
}

static HandBagWork *HandBag(sfObj *obj)
{
    return (HandBagWork *)obj->work_pt1;
}

static Chain *HandBagChain(HandBagWork *bag)
{
    return &bag->chain;
}

/* One frame of the handbag: three points, on its bones 1 to 3. */
// XBOX 0x0004acd0 PC 0x004443b0
static void EilHandBag(sfObj *obj)
{
    sfCharacter *chara;
    EilWeaponWork *work;
    HandBagWork *bag;
    Chain *chain;
    sgBone *bone;
    sgVec4 v;

    work = (EilWeaponWork *)obj->work_pt0;
    chara = &work->chara;
    switch (obj->step_s) {
    case SWING_STEP_INIT:
        obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(HandBagWork));
        if (!obj->work_pt1) return;

        bag = HandBag(obj);
        chain = HandBagChain(bag);
        ChainSetPoint(chain, 0, sfCharacterBone(chara, 1));
        ChainSetPoint(chain, 1, sfCharacterBone(chara, 2));
        ChainSetPoint(chain, 2, sfCharacterBone(chara, 3));
        ChainCreate(chain, 3, 0.95f, 5.0f);
        chain->chain_points[1].r = 24.0f;
        obj->step_s++;
        /* fall through */
    case SWING_STEP_RUN:
        bag = HandBag(obj);
        chain = HandBagChain(bag);

        /* if the bag goes through her thigh, its two lower points are pushed 2 cm to the side */
        {
            sfCldObject *cld_obj = &eil_thigh_cld;
            sfCldPart *cld_part;
            sgOBB *obb;
            sgLine line;
            sgVec4 q;

            sfCldObjectUpdate(cld_obj);
            cld_part = sfCldObjectPart(cld_obj, 0);
            if (cld_part) {
                ChainPoint *point;

                obb = sfCldPartOBB(cld_part);
                sgVectorCopy(line.start, chain->chain_points[1].pos);
                sgVectorCopy(line.end, chain->chain_points[2].pos);
                if (sgLineCollideOBB(&line, obb)) {
                    sfCharacterGetAbsRot(chara, q);
                    sgQuatMulVector(v, q, sg_vector_unit_y);
                    sgVector3Scale(v, v, -4.0f);
                    point = &chain->chain_points[1];
                    sgVector3Add(point->pos, point->pos, v);
                    point = &chain->chain_points[2];
                    sgVector3Add(point->pos, point->pos, v);
                }
            }
        }

        bone = sfCharacterBone(chara, 0);
        sgBoneGetAbsTrans(bone, v);
        ChainMove(chain, v);
        ChainToHandBag(chain);
        break;
    }
}

/* As ChainToHandBag, but each link also keeps the turn that it has in the model against the one before. */
// XBOX 0x0004ae60 PC 0x004445c0
static void ChainToChain(Chain *chain)
{
    ChainPoint *point;
    ChainPoint *upper_point;
    int n_points;
    int idx;
    sgBone *bone;
    sgBone *upper_bone;
    sgVec4 q;
    sgVec4 q_inv;
    sgMat4 m;
    sgVec4 local_dir;
    sgVec4 v;
    sgVec4 vy;
    sgVec4 vz;

    n_points = chain->n_points;
    for (idx = 1; idx < n_points; idx++) {
        point = &chain->chain_points[idx];
        upper_point = &chain->chain_points[idx - 1];

        /* the direction to the next point, seen from the bone above */
        sgVector3Sub(v, point->pos, upper_point->pos);
        sgVector3Normalize(v, v);
        bone = chain->bones[idx - 1];
        upper_bone = sgBoneParent(bone);
        if (upper_bone) sgBoneGetAbsRot(upper_bone, q);
        else sgQuatCopy(q, sg_vector_unit_w);
        sgQuatConjugate(q_inv, q);
        sgQuatMulVector(local_dir, q_inv, v);

        /* a turn whose x axis is that direction */
        sgVector3Normalize(v, local_dir);
        sgVector3Cross(vy, sg_vector_unit_z, v);
        sgVector3Normalize(vy, vy);
        sgVector3Cross(vz, v, vy);
        sgMatrixCopy(m, sg_matrix_unit);
        sgVectorCopy(m[0], v);
        sgVectorCopy(m[1], vy);
        sgVectorCopy(m[2], vz);
        sgVectorCopy(m[3], sg_vector_unit_w);
        sgQuatFromMatrix(q, m);
        sgQuatMul(q, q, chain->rot_offsets[idx - 1]);
        sgBoneSetLocalRot(bone, q);
    }
    bone = chain->bones[n_points - 1];
    sgBoneSetLocalRot(bone, sg_vector_unit_w);
}

/* One frame of the chain: eight points, on its bones 1 to 8. */
// XBOX 0x0004b020 PC 0x004448b0
static void EilChain(sfObj *obj)
{
    sfCharacter *chara;
    HandBagWork *bag;
    Chain *chain;
    sgBone *bone;
    sgVec4 v;

    chara = (sfCharacter *)obj->work_pt0;
    switch (obj->step_s) {
    case SWING_STEP_INIT:
        obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(HandBagWork));
        if (!obj->work_pt1) return;

        bag = HandBag(obj);
        chain = HandBagChain(bag);
        ChainSetPoint(chain, 0, sfCharacterBone(chara, 1));
        ChainSetPoint(chain, 1, sfCharacterBone(chara, 2));
        ChainSetPoint(chain, 2, sfCharacterBone(chara, 3));
        ChainSetPoint(chain, 3, sfCharacterBone(chara, 4));
        ChainSetPoint(chain, 4, sfCharacterBone(chara, 5));
        ChainSetPoint(chain, 5, sfCharacterBone(chara, 6));
        ChainSetPoint(chain, 6, sfCharacterBone(chara, 7));
        ChainSetPoint(chain, 7, sfCharacterBone(chara, 8));
        ChainCreate(chain, 8, 0.9f, 4.0f);
        obj->step_s++;
        /* fall through */
    case SWING_STEP_RUN:
        bag = HandBag(obj);
        chain = HandBagChain(bag);
        bone = sfCharacterBone(chara, 0);
        sgBoneGetAbsTrans(bone, v);
        ChainMove(chain, v);
        ChainToChain(chain);
        break;
    }
}

/* ---------------------------------------------------------------- the rod, and Eileen's bust */

/* One step of a springy bone. rigid_point is where rod->point would be if the bone were stiff. The point goes a part of the way there, keeps most of
   its speed, and the bone is turned toward it, by 40 degrees at most. */
// XBOX 0x0004b170 PC 0x00444a00
static void RodPointUpdate(RodPoint *rod)
{
    sgBone *bone;
    sgVec4 q;
    sgVec4 v;
    sgVec4 rigid_point;
    sgVec4 new_point;
    sgVec4 v0;
    sgVec4 v1;
    float angle;
    sgVec4 axis;

    bone = rod->bone;

    sgBoneSetLocalRot(bone, sg_vector_unit_w);
    sgBoneRotTransVector3(rigid_point, bone, rod->point);
    sgVector3Lerp(new_point, rod->last, rigid_point, rod->hardness);
    sgVector3Scale(v, rod->dsp, 0.95f);
    sgVector3Add(new_point, new_point, v);
    sgVector3Sub(v, rigid_point, new_point);
    sgVector3Scale(v, v, rod->hardness);
    sgVector3Add(new_point, new_point, v);

    sgVector3Normalize(v0, rod->point);
    sgBoneInverseVector3(v1, bone, new_point);
    sgVector3Normalize(v1, v1);
    angle = AxisAngleFromVertices(axis, v0, v1);
    if (angle > RAD(40.0f)) angle = RAD(40.0f);
    sgQuatFromAxisAngle(q, axis, angle);
    sgBoneSetLocalRot(bone, q);
    sgBoneRotTransVector3(v, bone, rod->point);
    sgVector3Sub(rod->dsp, v, rod->last);
    sgVectorCopy(rod->last, v);
}

// PC 0x00444be0. The Xbox program has it only inside EilRod and EileenBust.
static void RodPointConstruct(RodPoint *rod, sgBone *bone, float *point)
{
    rod->hardness = 0.4f;
    rod->bone = bone;
    sgVectorCopy(rod->dsp, sg_vector_unit_w);
    sgVectorCopy(rod->point, point);
    sgBoneRotTransVector3(rod->last, bone, point);
}

/* One frame of the rod: its bones 1 and 2 are springy. */
// XBOX 0x0004b2c0 PC 0x00444c40
static void EilRod(sfObj *obj)
{
    sfCharacter *chara;
    RodWork *rod_work;
    int i;
    RodPoint *rod;
    static sgVec4 rod_point_offsets[2] = { { 0.0f, 0.0f, 40.0f, 0.0f }, { 0.0f, 0.0f, 40.0f, 0.0f } };

    chara = (sfCharacter *)obj->work_pt0;
    switch (obj->step_s) {
    case SWING_STEP_INIT:
        obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(RodWork));
        rod_work = (RodWork *)obj->work_pt1;
        if (!rod_work) return;

        rod = &rod_work->rod_points[0];
        RodPointConstruct(rod, sfCharacterBone(chara, 1), rod_point_offsets[0]);
        rod = &rod_work->rod_points[1];
        RodPointConstruct(rod, sfCharacterBone(chara, 2), rod_point_offsets[1]);
        obj->step_s++;
        /* fall through */
    case SWING_STEP_RUN:
        rod_work = (RodWork *)obj->work_pt1;
        for (i = 0; i < 2; i++) {
            rod = &rod_work->rod_points[i];
            RodPointUpdate(rod);
        }
        break;
    }
}

// PC 0x00444cd0. The Xbox program has it only inside EileenBust, its one caller.
static void CenterSpringConstruct(CenterSpring *cs, sgBone *bone)
{
    cs->bone = bone;
    sgBoneGetLocalTrans(bone, cs->def);
    sgVectorCopy(cs->last, cs->def);
    sgVectorCopy(cs->dsp, sg_vector_unit_w);
    cs->dangle = 0.0f;
    cs->hardness = 0.2f;
}

/* One step of the bone: it goes a part of the way back to its place and keeps most of its speed, but stays within 3 cm of it. */
// XBOX 0x0004b3b0 PC 0x00444d30
static void CenterSpringUpdate(CenterSpring *cs)
{
    sgVec4 new_pos;
    sgVec4 center_pos;
    sgVec4 v;
    sgBone *bone;
    float r;
    sgVec4 q;
    sgVec4 q2;

    bone = cs->bone;

    sgBoneSetLocalTrans(bone, cs->def);
    sgBoneGetAbsTrans(bone, center_pos);
    sgVector3Lerp(new_pos, cs->last, center_pos, cs->hardness);
    sgVector3Scale(v, cs->dsp, 0.95f);
    sgVector3Add(new_pos, new_pos, v);
    sgVector3Sub(v, center_pos, new_pos);
    sgVector3Scale(v, v, cs->hardness);
    sgVector3Add(new_pos, new_pos, v);

    sgVector3Sub(v, new_pos, center_pos);
    r = sgVector3Dot(v, v);
    if (r > 36.0f) {
        sgVector3Normalize(v, v);
        sgVector3Scale(v, v, 6.0f);
        sgVector3Add(new_pos, center_pos, v);
    }
    sgBoneSetAbsTrans(bone, new_pos);
    sgVector3Sub(cs->dsp, new_pos, cs->last);
    sgVectorCopy(cs->last, new_pos);

    /* when it has moved to the side, it also turns, by up to 20 degrees */
    sgBoneCalcLocalCoordinate(bone);
    sgBoneGetLocalTrans(bone, new_pos);
    sgVector3Sub(v, new_pos, cs->def);
    v[2] = 0.0f;
    r = v[0] / 6.0f;
    r = sgMathClampF(r, -1.0f, 1.0f);
    sgQuatFromAxisAngle(q, sg_vector_unit_z, r * RAD(20.0f));
    sgBoneGetLocalRot(bone, q2);
    sgQuatMul(q, q2, q);
    sgBoneSetLocalRot(bone, q);
}

static sgVec4 bust_top = { 0.0f, 0.0f, 30.0f, 0.0f };

/* The function of an object that moves the bust of a character: its last bone. work[0]: the character, work[1]: EileenBustType. It ends when the
   character gets another model. */
// XBOX 0x0004b5a0 PC 0x00444fc0
static void EileenBust(sfObj *obj)
{
    sfCharacter *chara;
    sgAnime *anm;
    BustWork *work;
    CenterSpring *cs;
    int bone_no;
    int mdl_type;

    work = (BustWork *)obj->work_pt0;
    switch (obj->step) {
    case SWING_STEP_INIT:
        GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        mdl_type = obj->work[1].si;
        if (mdl_type == EILEEN_BUST_EOL || mdl_type == EILEEN_BUST_CYBL) sfObjSetThread(obj, GAME_THREAD_ETC);
        else sfObjSetThread(obj, GAME_THREAD_DEMO);     /* a character of a demo */

        chara = (sfCharacter *)obj->work[0].pt;
        anm = sfCharacterAnime(chara);
        bone_no = sgAnimeNBones(anm);
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(BustWork));
        work = (BustWork *)obj->work_pt0;
        work->chara = chara;
        work->bust_bone = sfCharacterBone(chara, bone_no - 1);
        work->model_addr = chara->model_work.model;
        work->character_bones = sfCharacterBone(chara, 0);

        /* the hardness set first has no effect, it is set again below; perhaps that was meant for cs, which keeps its 0.2 */
        RodPointConstruct(&work->rod, work->bust_bone, bust_top);
        work->rod.hardness = 0.4f;
        if (mdl_type >= EILEEN_BUST_CYBL) work->rod.hardness = 0.2f;
        cs = &work->cs;
        CenterSpringConstruct(cs, work->bust_bone);
        work->rod.hardness = 0.3f;
        if (mdl_type >= EILEEN_BUST_CYBL) work->rod.hardness = 0.15f;
        obj->step++;
        break;
    case SWING_STEP_RUN:
        chara = work->chara;
        if (work->model_addr != chara->model_work.model) {
            GameObjDestruct(obj);
            return;
        }
        if (work->character_bones != sfCharacterBone(chara, 0)) {
            GameObjDestruct(obj);
            return;
        }

        RodPointUpdate(&work->rod);
        CenterSpringUpdate(&work->cs);
        break;
    }
}

/* Moves the bust of this character from now on. type: EOL Eileen or Cynthia in the game, EOH and EOS her models in demos, CYBH Cynthia in
   demos. CYBL, by its name Cynthia in the game, is never passed. */
// XBOX 0x0004b750 PC 0x00445120
void EileenBustMoveSet(sfCharacter *eileen_chara, EileenBustType type)
{
    sfObj *optr = sfObjAllocate();

    if (!optr) return;
    sfObjConstruct(optr, EileenBust);
    optr->work[0].pt = eileen_chara;
    optr->work[1].si = type;
    EileenBust(optr);
}

/* ---------------------------------------------------------------- the flash of the gun */

/* Returns how wide a thing of width 1 at v is on the screen. */
// PC 0x0054d690. The Xbox program has it only inside EilGunFire, its one caller.
static float GetSize(float *v)
{
    sgVec4 v0;
    sgVec4 v1;
    sgMat4 wvm;
    sgMat4 vsm;

    sfCameraGetWorldViewMatrix(wvm);
    sfCameraGetViewScreenMatrix(vsm);
    sgMatrixRotTransVector3(v0, wvm, v);
    sgVectorCopy(v1, v0);
    v1[0] += 1.0f;
    sgMatrixRotTransPers(v0, vsm, v0);
    sgMatrixRotTransPers(v1, vsm, v1);
    return v1[0] - v0[0];
}

/* Gives the upper left and the lower right corner of a square around c.
   BUG (original), as on the PC: only the first corner is corrected for the shape of the pixels, and in both directions. */
// XBOX 0x0004b790 PC 0x0054d720
static void GetRect(float *c, float r, float vs[][4])
{
    float dx, dy;

    dx = dy = r * SCR_PIXEL_ASPECT;
    sgVectorCopy(vs[0], c);
    vs[0][0] -= dx;
    vs[0][1] -= dy;
    sgVectorCopy(vs[1], c);
    vs[1][0] += r;
    vs[1][1] += r;
}

static int fire_uvs[3][4] = { { 193, 193, 223, 223 }, { 225, 193, 255, 223 }, { 193, 225, 223, 255 } };     /* its three pictures */
#define FIRE_TEX_FILE ARC(FILE_WP_MODEL, 0x53)  /* in wp_model.bin, the archive of Henry's weapons */

/* Draws the flash, a different picture in each frame, at the muzzle and facing the camera. Called after the gun is drawn. */

// XBOX 0x0004b830 PC 0x00445160
static void EilGunFire(sfObj *obj)
{
    EilWeaponWork *work;
    sgVec4 v;
    sgVec4 center;
    sgBone *bone;
    sgMat4 wsm;
    sgVec4 sc;
    float r;
    sgVec4 scs[4];
    int lit;
    void *tex;
    sgClutData *clut;
    pcVertex vt[4];
    int i;
    int *uv;

    work = (EilWeaponWork *)obj->work_pt0;
    if (!work->fire_on) return;
    if (work->fire_type > 2) return;

    bone = sfCharacterBone(&work->chara, 0);
    sgBoneRotTransVector3(center, bone, gunfire_offset);
    sfCameraGetDirZ(v);
    sgVector3Scale(v, v, 20.0f);                /* a little nearer to the camera */
    sgVector3Sub(center, center, v);

    /* where it is on the screen, in the PS2's coordinates (the middle is 2048); outside it is not drawn */
    sfCameraGetWorldScreenMatrix(wsm);
    sgMatrixRotTransPers(sc, wsm, center);
    if (sc[0] < 200.0f || sc[0] >= 3800.0f) return;
    if (sc[1] < 200.0f || sc[1] >= 3800.0f) return;
    if (sc[2] < 10.0f || sc[2] >= 15360233.0f) return;

    r = GetSize(center);
    GetRect(sc, r * 35.0f, scs);

    tex = sgAnmDataNth(sfFileArcGetAddress(FIRE_TEX_FILE), 0);
    clut = sgTexArcGetClut(sfFileArcGetAddress(FIRE_TEX_FILE), 0);
    pcTexSet(tex, 0);
    pcTexSetClut((u32)clut, 0, 0);
    lit = ftoi(work->fire_lit * 80.0f);         /* never used, so the flash does not fade */
    for (i = 0; i < 2; i++) {
        scs[i][0] = SCR_X(scs[i][0]);
        scs[i][1] = SCR_Y(scs[i][1]);
    }

    /* the four corners: i % 2 is right, i / 2 is below */
    uv = fire_uvs[work->fire_type];
    pcPrimClear();
    for (i = 0; i < 4; i++) {
        if (i % 2) {
            vt[i].z = scs[1][2];
            vt[i].x = scs[1][0];
            vt[i].u = (float)uv[2];
        } else {
            vt[i].z = scs[0][2];
            vt[i].x = scs[0][0];
            vt[i].u = (float)uv[0];
        }
        if (i / 2) {
            vt[i].y = scs[1][1];
            vt[i].v = (float)uv[3];
        } else {
            vt[i].y = scs[0][1];
            vt[i].v = (float)uv[1];
        }
        vt[i].col = 0x80808080;
    }
    pcPrimQuad(&vt[0], &vt[1], &vt[3], &vt[2]);

    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX, TEST_NEAR_PASS, 1, tex, -1.0f, -1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    work->fire_type++;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
