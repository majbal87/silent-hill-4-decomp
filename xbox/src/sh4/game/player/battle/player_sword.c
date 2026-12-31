/* sh4/game/player/battle/player_sword.c: the sword of obedience ("finisher" in the code). Henry pins a ghost that lies on the floor with it.

   sword_all_work lists the swords that stand somewhere in the world; it is part of a saved game. When he comes into a scene, PlayerSwordSetScene
   makes the objects of the swords there, which draw themselves with a glow that comes and goes. While Henry uses a sword, player_battle.c calls
   PlayerSwordStatMain in every frame instead of the fight. The player pulls a sword out again through an item event at its place (PlayerSwordAdd
   sets it), and that ends in PlayerSwordRemoveByID. */
#include "player_battle.h"
#include "sf_geometry.h"
#include "game_misc_item.h"
#include "game_event.h"
#include "sg_terender.h"

/* files of WEAPON_FILE */
#define SWORD_MODEL  0x4c
#define SWORD_SHADOW 0x4d
#define SWORD_TEX    0x6e

typedef struct {                                /* the memory of a sword's object */
    sfCharacter chr;                            /* 000 the sword */
    sfCharacter chr_e;                          /* 0f0 the same model a little larger, drawn over it as a glow */
    sfCharacter chr_s;                          /* 1e0 only its shadow */
    sfObj *sh_obj;                              /* 2d0 the object of chr_s */
    float time;                                 /* 2d4 the phase of the glow, in radians; once round in two seconds */
} SwordWork;                                    /* 0x2e0 bytes */

static PlayerFinishData sword_all_work[PLAYER_FINISH_MAX];      /* an entry with scene 0 is free */
static sfObj *target_ghost;                     /* the ghost he is pinning */
EnemyKind target_kind;                          /* its kind */

static int PlayerSwordObjSet(int id);
static void PlayerSwordObj(sfObj *obj);
static void PlayerSwordObjDestruct(sfObj *obj);
static void PlayerSwordObjRender(sfObj *obj);

/* One ghost is pinned down from the start: the one with the id GHOST_ID(1), in scene 7 of the building world. The place is the one it
   has in scene_obj_data_building.c, 55 cm higher. */
// XBOX 0x00141030 PC 0x00542c80
void PlayerSwordInitAtGameStart(void)
{
    sgQzero(sword_all_work, sizeof(sword_all_work));
    sword_all_work[0].stage = GAME_STAGE_BUILDING;
    sword_all_work[0].scene = SCENE_BD07_PINNED_GHOST;
    sword_all_work[0].en_id = 0xffff0001;       /* GHOST_ID(1) in the scenes' tables */
    sword_all_work[0].trans[0] = -300.0f;
    sword_all_work[0].trans[1] = -110.0f;
    sword_all_work[0].trans[2] = -530.0f;
    sgQuatFromAxisAngle(sword_all_work[0].rot, sg_vector_unit_x, RAD(-90.0f));
}

// XBOX 0x001410b0 PC 0x00542cf0
void PlayerSwordRestoreData(PlayerFinishData *load_data) { memcpy(sword_all_work, load_data, sizeof(sword_all_work)); }

// XBOX 0x001410d0 PC 0x00542d10
void PlayerSwordMakeData(PlayerFinishData *save_data) { memcpy(save_data, sword_all_work, sizeof(sword_all_work)); }

static sfObj *get_enemy_obj(int id);

/* Takes a ghost's sword away and tells the ghost, which is free again. The item event at that place is not
   removed here: get_item.c does that after the player has taken the sword. Returns 1 if there was a sword. */
// XBOX 0x001415a0 PC 0x00543200
int PlayerSwordRemoveByID(int ghost_id)
{
    int i;

    for (i = 0; i < PLAYER_FINISH_MAX; i++) {
        if (sword_all_work[i].en_id == ghost_id) {
            sfObj *en_obj;

            if (sword_all_work[i].stage == gamew.stage && sword_all_work[i].scene == gamew.scene) GameObjDestruct(sword_all_work[i].obj);
            en_obj = get_enemy_obj(ghost_id);
            if (en_obj) EnemyGhostRemoveSword(en_obj);
            sgQzero(&sword_all_work[i], sizeof(PlayerFinishData));
            return 1;
        }
    }
    return 0;
}

/* Gives all swords of a scene to another scene of the same stage: to scene 99, which does not exist, when their ghosts wait there or are erased
   (type EN_MOVESCENE_ALL); or for the subway train, when scene 14 becomes scene 22 (EN_MOVESCENE_IN_SB14_TRAIN). move is added to their places,
   for the train only to those in the part of the scene where it stands. The item events that let the player pull them out go with them. */
// XBOX 0x001410f0 PC 0x00542d30
void PlayerSwordMoveScene(int old_scene, int new_scene, int type, float *move)
{
    int i;
    int now_stage = gamew.stage;

    for (i = 0; i < PLAYER_FINISH_MAX; i++) {
        if (sword_all_work[i].stage == now_stage && sword_all_work[i].scene == old_scene) {
            sword_all_work[i].scene = new_scene;
            if (type != EN_MOVESCENE_ALL && (sword_all_work[i].trans[2] > -600.0f || sword_all_work[i].trans[0] < 3000.0f)) {
                FinisherGetEventMoveScene(sword_all_work[i].en_id, old_scene, new_scene, 0, move);
            } else {
                sgVector3Add(sword_all_work[i].trans, sword_all_work[i].trans, move);
                FinisherGetEventMoveScene(sword_all_work[i].en_id, old_scene, new_scene, 1, move);
            }
        }
    }
}

static sfObj *get_enemy_obj(int id)
{
    sfObj *o = 0;
    sfObj *ret = 0;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (EnemyObjID(o) == id) {
            ret = o;
            break;
        }
    }
    return ret;
}

/* Makes the two objects of a sword, one for it and one for its shadow. id is its place in sword_all_work. Returns 1 if it worked. */
// XBOX 0x00141650 PC 0x005432b0
static int PlayerSwordObjSet(int id)
{
    PlayerFinishData *saw = &sword_all_work[id];
    SwordWork *ow;
    sfObj *obj;

    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, PlayerSwordObj);
    obj->work_pt0 = sfObjWorkAllocate(obj, sizeof(SwordWork));
    ow = (SwordWork *)obj->work_pt0;
    if (GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT)) {
        sfCharacterConstruct(&ow->chr, sfFileArcGetAddress(WEAPON_FILE(SWORD_MODEL)), sfFileArcGetAddress(WEAPON_FILE(SWORD_TEX)));
        sfCharacterSetTrans(&ow->chr, saw->trans);
        sfCharacterSetRot(&ow->chr, saw->rot);
        sfCharacterConstruct(&ow->chr_e, sfFileArcGetAddress(WEAPON_FILE(SWORD_MODEL)), sfFileArcGetAddress(WEAPON_FILE(SWORD_TEX)));
        sfCharacterSetTrans(&ow->chr_e, saw->trans);
        sfCharacterSetRot(&ow->chr_e, saw->rot);
        GameObjSetDestructor(obj, PlayerSwordObjDestruct);
        GameObjSetRenderFunc(obj, PlayerSwordObjRender);
        ow->time = 0.0f;

        ow->sh_obj = sfObjAllocate();
        sfObjConstruct(ow->sh_obj, sfObjFuncDummy);
        sfCharacterConstruct(&ow->chr_s, 0, 0);
        sfCharacterSetShadowModel(&ow->chr_s, sfFileArcGetAddress(WEAPON_FILE(SWORD_SHADOW)));
        sfCharacterSetTrans(&ow->chr_s, saw->trans);
        sfCharacterSetRot(&ow->chr_s, saw->rot);
        GameObjEntryCharacter(ow->sh_obj, &ow->chr_s);

        saw->obj = obj;
        return 1;
    }
    sfObjDestruct(obj);
    return 0;
}

// XBOX 0x00141190 PC 0x00542de0
static void PlayerSwordObj(sfObj *obj)
{
    SwordWork *w = (SwordWork *)obj->work_pt0;

    w->time += RAD(180.0f) * sfSysEnvSPF();
    w->time = sgMathAngleRegulateF(w->time);
}

// XBOX 0x001411d0 PC 0x00542e20
static void PlayerSwordObjDestruct(sfObj *obj)
{
    SwordWork *w = (SwordWork *)obj->work_pt0;

    GameObjEntryCharacter(w->sh_obj, 0);
    sfObjDestruct(w->sh_obj);
    sfCharacterDestruct(&w->chr);
    sfCharacterDestruct(&w->chr_e);
    sfCharacterDestruct(&w->chr_s);
}

/* Draws the sword, and while the glow is strong (a_i above 200) a second time, up to 11% larger and added to the picture, the stronger the glow.
   a_i is also the fixed number of the first setting (ALPHA_ONLY_FIX: color times FIX). But it is never below 128, and from 128 on gsSetAlpha
   (gs_state.c) takes the full strength: so the first drawing is always the same. */
// XBOX 0x00141220 PC 0x00542e70
static void PlayerSwordObjRender(sfObj *obj)
{
    SwordWork *w = (SwordWork *)obj->work_pt0;
    unsigned int a_i;

    a_i = ftoi(192.0f + 64.0f * sgMathSinF(w->time));
    if (a_i > 0xff) a_i = 0xff;
    sgTERenderStateSetGS_ALPHA(((u64)(u8)a_i << 32) | ALPHA_ONLY_FIX);
    sfCharacterDraw(&w->chr);

    if (a_i > 200) {
        sgBone *bone;
        float scl;
        sgVec4 wid;

        scl = 1.0f + 0.002f * itof(a_i - 200);
        wid[0] = scl;
        wid[1] = scl;
        wid[2] = scl;
        wid[3] = 1.0f;
        bone = sgAnimeBone(sfCharacterAnime(&w->chr_e), 0);
        sgBoneSetLocalScale(bone, wid);
        sgTERenderStateSetGS_ALPHA(((u64)((u8)(a_i - 200) * 2) << 32) | ALPHA_ADD_FIX);
        sfCharacterDraw(&w->chr_e);
    }
    sgTERenderStateResetGS_ALPHA();
}

/* Puts a new sword into this scene, in the ghost with this id, and half a meter below it the item event with which the player can pull it out.
   Returns 0 if there is no room for another sword or its object cannot be made. */
// XBOX 0x001417b0 PC 0x00543430
int PlayerSwordAdd(float *trans, float *rot, int ghost_id)
{
    int i = 0;
    sgVec4 tmp;

    while (sword_all_work[i].scene != 0) {
        i++;
        if (i >= PLAYER_FINISH_MAX) return 0;
    }

    sword_all_work[i].stage = gamew.stage;
    sword_all_work[i].scene = gamew.scene;
    sword_all_work[i].en_id = ghost_id;
    sgVectorCopy(sword_all_work[i].trans, trans);
    sgQuatCopy(sword_all_work[i].rot, rot);

    sgVectorCopy(tmp, trans);
    tmp[1] += METER(0.5f);
    FinisherGetEventEnforceSet(tmp, ghost_id);
    return PlayerSwordObjSet(i);
}

/* Called when Henry comes into a scene: makes the objects of the swords that stand there and returns how many. */
// XBOX 0x00141870 PC 0x00543510
int PlayerSwordSetScene(void)
{
    int i;
    int num = 0;
    int stage = gamew.stage;
    int scene = gamew.scene;

    for (i = 0; i < PLAYER_FINISH_MAX; i++) {
        if (sword_all_work[i].stage == stage && sword_all_work[i].scene == scene) {
            if (PlayerSwordObjSet(i)) num++;
        }
    }
    return num;
}

/* The sword in his hand. It takes the place of his weapon, so that has to be put away first (PlayerWeaponRelease). */
// XBOX 0x00141340 PC 0x00542f60
static void set_model(void)
{
    playerw[0].wp_chr = &playerw[0].weapon_chr;
    sfCharacterConstruct(playerw[0].wp_chr, sfFileArcGetAddress(WEAPON_FILE(SWORD_MODEL)), sfFileArcGetAddress(WEAPON_FILE(SWORD_TEX)));
    sfCharacterSetShadowModel(playerw[0].wp_chr, sfFileArcGetAddress(WEAPON_FILE(SWORD_SHADOW)));
    GameObjEntryCharacter(playerw[0].wp_obj, playerw[0].wp_chr);
}

// XBOX 0x001413a0 PC 0x00542fc0
static void remove_model(void)
{
    GameObjEntryCharacter(playerw[0].wp_obj, 0);
    sfCharacterDestruct(playerw[0].wp_chr);
}

/* moves the sword to where his hand is now */
// XBOX 0x001413c0 PC 0x00542fe0
static void sword_update(void)
{
    if (playerw[0].wp_chr) {
        sgBone *pl_bone;
        sgVec4 trans;
        sgVec4 rot;

        pl_bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
        sgBoneGetAbsTrans(pl_bone, trans);
        sgBoneGetAbsRot(pl_bone, rot);
        sfCharacterSetTrans(playerw[0].wp_chr, trans);
        sfCharacterSetRot(playerw[0].wp_chr, rot);
    }
}

// XBOX 0x00141420 PC 0x00543050
void PlayerSwordSetTarget(sfObj *obj) { target_ghost = obj; }

/* turns him to the ghost */
// XBOX 0x00141430 PC 0x00543060
static void set_angle(void)
{
    sgVec4 pos_e;
    sgVec4 sb;

    if (target_ghost) {
        EnemyObjGetTargetPos(target_ghost, pos_e);
        sgVectorSub(sb, pos_e, playerw[0].pos);
        playerw[0].rot[1] = sgMathAtan2F(sb[0], sb[2]);
    }
}

/* One frame while he uses a sword; sword_stat says how far he is (SWORD_STAT_...). Nothing can hurt him meanwhile. From DRAW to END he pins the
   ghost down. In the states from MISS_DRAW on the ghost is getting up already and he misses it. That never happens: only EnemyGhostFinish could
   say so, by returning EN_GHOST_FINISH_LATE for a ghost in ENEMY_CONDITION_RISE, but PlayerSwordCheckGhostFinish picks only ghosts in
   ENEMY_CONDITION_DYING. */
// XBOX 0x001418c0 PC 0x00543570
void PlayerSwordStatMain(void)
{
    static float g_time;                        /* set and counted down, but never asked for */
    _PLAYER_WORK *p = &playerw[0];
    float ftime;                                /* never read */

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    switch (p->sword_stat) {
    case SWORD_STAT_DRAW:                       /* puts his weapon away. If the club burns, its fire goes too and comes back after END */
    default:
        p->damage = PLAYER_DAMAGE_NONE;
        PlayerSetGotmode();
        p->sword_stat = SWORD_STAT_DRAW_WAIT;
        if (target_ghost) target_kind = EnemyObjKind(target_ghost);
        else target_kind = ENEMY_KIND_NOTHING;
        if (p->weapon_kind != ITEM_EMPTY) {
            if (PlayerStickCheckFire()) PlayerStickSuspend();
            PlayerWeaponRelease(p->type);
        }
        set_model();
        /* fall through */
    case SWORD_STAT_DRAW_WAIT:
        PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE);
        PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
        if (PlayerAnimeGetEnd(p)) {
            p->sword_stat = SWORD_STAT_START;
            set_angle();
        }
        sword_update();
        break;
    case SWORD_STAT_START:
        PlayerAnimeSetNext(p, PLAYER_ANIME_SWORD_START);
        if (PlayerAnimeGetEnd(p)) {
            p->sword_stat = SWORD_STAT_STAB;
            g_time = 0.366f + sgMathRandF();
        }
        sword_update();
        break;
    case SWORD_STAT_STAB:
        PlayerAnimeSetNext(p, PLAYER_ANIME_SWORD_STAB);
        g_time -= sfSysEnvSPF();
        if (PlayerAnimeOverByRatio(p, 0.9f)) {  /* It is in the ghost: from his hand and the menu it goes into the scene */
            sgVec4 trans;
            sgVec4 rot;

            p->sword_stat = SWORD_STAT_END;
            sfCharacterGetTrans(p->wp_chr, trans);
            trans[1] += METER(0.025f);
            sfCharacterGetRot(p->wp_chr, rot);
            remove_model();
            PlayerSwordAdd(trans, rot, EnemyObjID(target_ghost));
            miscItemmenuEraseItemByKind(ITEM_FINISHER);
        } else {
            sword_update();
        }
        break;
    case SWORD_STAT_END:
        PlayerAnimeSetNext(p, PLAYER_ANIME_SWORD_END);
        if (!PlayerAnimeOverByRatio(p, 0.1f)) { /* he steps back, at 3.5 m per second */
            sgVec4 target;
            float dig;

            dig = sgMathAngleRegulateF(p->v_rot[1] + RAD(180.0f));
            target[0] = sgMathSinF(dig);
            target[1] = target[3] = 0.0f;
            target[2] = sgMathCosF(dig);
            sgVector3Scale(target, target, METER(3.5f) * sfSysEnvSPF());
            PlayerUISetPushTarget(target);
        }
        if (PlayerAnimeGetEnd(p)) {
            p->sword_stat = SWORD_STAT_NONE;
            PlayerStopGotmode();
            PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_EMPTY);
            if (p->weapon_kind != ITEM_EMPTY) {
                PlayerWeaponSet(p->type, p->weapon_kind);
                p->battle_stat = PB_STAT_REEQUIP;
                p->target = 0;
                p->target_mode = TARGET_MODE_NONE;
                if (p->weapon_kind == ITEM_CLUB) PlayerStickRestoreFire();
            }
            if (target_kind == ENEMY_KIND_FAT) EvGetUndergroundKey();           /* that ghost had a key; only in the water prison */
            target_ghost = 0;
            target_kind = ENEMY_KIND_NOTHING;
        }
        break;

    /* ---------------------------------------------------------------- never reached: he misses */
    case SWORD_STAT_MISS_DRAW:
        p->damage = PLAYER_DAMAGE_NONE;
        PlayerSetGotmode();
        p->sword_stat = SWORD_STAT_MISS_DRAW_WAIT;
        if (p->weapon_kind != ITEM_EMPTY) {
            if (PlayerStickCheckFire()) PlayerStickSuspend();
            PlayerWeaponRelease(p->type);
        }
        set_model();
        sword_update();
        /* fall through */
    case SWORD_STAT_MISS_DRAW_WAIT:
        PlayerAnimeSetNext(p, PLAYER_ANIME_CHANGE);
        PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, p);
        if (PlayerAnimeGetEnd(p)) {
            p->sword_stat = SWORD_STAT_MISS_START;
            set_angle();
        }
        sword_update();
        break;
    case SWORD_STAT_MISS_START:
        PlayerAnimeSetNext(p, PLAYER_ANIME_SWORD_START);
        if (PlayerAnimeGetEnd(p)) p->sword_stat = SWORD_STAT_MISS;
        sword_update();
        break;
    case SWORD_STAT_MISS:
        PlayerAnimeSetNext(p, PLAYER_ANIME_SWORD_MISS);
        if (PlayerAnimeGetEnd(p)) {
            p->sword_stat = SWORD_STAT_NONE;
            remove_model();
            PlayerStopGotmode();
            PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_EMPTY);
            if (p->weapon_kind != ITEM_EMPTY) {
                PlayerWeaponSet(p->type, p->weapon_kind);
                p->battle_stat = PB_STAT_REEQUIP;
                p->target = 0;
                p->target_mode = TARGET_MODE_NONE;
                if (p->weapon_kind == ITEM_CLUB) PlayerStickRestoreFire();
            }
            target_ghost = 0;
        }
        break;
    }
}

static int enemy_is_ghost(sfObj *obj)
{
    EnemyKind kind = EnemyObjKind(obj);
    int ret = 0;

    if (kind == ENEMY_KIND_MULTI || kind == ENEMY_KIND_PICKGIRL || kind == ENEMY_KIND_FLAMES || kind == ENEMY_KIND_FAT
        || kind == ENEMY_KIND_SCRATCH) ret = 1;
    return ret;
}

/* Returns a ghost on the floor that is near enough to pin, within 75 cm, or 0. If there are several, the last one in the list. The question to
   EnemyGhostCheckFinish is really the ghost's own ("am I being pinned?") and is answered with yes only once; asked from here it could be lost. */
// XBOX 0x00141480 PC 0x005430e0
sfObj *PlayerSwordCheckGhostFinish(void)
{
    sfObj *o = 0;
    sfObj *ret = 0;

    while ((o = EnemyControlSearchObj(o)) != 0) {
        if (enemy_is_ghost(o) && EnemyIsDying(o)) {
            sgVec4 pos_e;
            sgVec4 sb;
            float dist;

            EnemyObjGetTargetPos(o, pos_e);
            sgVectorSub(sb, pos_e, playerw[0].pos);
            dist = sgMathSqrtF(sb[0] * sb[0] + sb[2] * sb[2]);
            if (sgMathAbsF(sb[1]) < METER(0.5f) && dist < METER(0.75f) && !EnemyGhostCheckFinish(o)) ret = o;
        }
    }
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
