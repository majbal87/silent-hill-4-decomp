/* sh4/game/player/battle/player_battle_gun.c: Henry with the handgun or the revolver: raising, aiming, shooting, reloading. The spray and the stun
   gun do not count as guns here (PlayerWeaponIsShoot). */
#include "player_battle.h"
#include "game_misc_item.h"

/* what gun_setmotion shows; also the index into the three tables below */
#define GUN_RAISE 0
#define GUN_AIM   1
#define GUN_SHOOT 2
#define GUN_LOWER 3

/* the motions for a target straight ahead, below and above him */
static int anim_nom[4] = { PLAYER_ANIME_WEAPON_UP, PLAYER_ANIME_READY, PLAYER_ANIME_ATTACK, PLAYER_ANIME_WEAPON_DOWN };
static int anim_lower[4] = { PLAYER_ANIME_WEAPON_UP_LOW, PLAYER_ANIME_READY_LOW, PLAYER_ANIME_ATTACK_LOW, PLAYER_ANIME_WEAPON_DOWN_LOW };
static int anim_upper[4] = { PLAYER_ANIME_WEAPON_UP_HIGH, PLAYER_ANIME_READY_HIGH, PLAYER_ANIME_ATTACK_HIGH, PLAYER_ANIME_WEAPON_DOWN_HIGH };

/* Sets the motion for GUN_..., by how high the target is, seen from the middle between his shoulders. Aiming blends between two motions, so
   that the gun follows the target; the others choose one of the three, and only once (gun_lastshot remembers it). */
// XBOX 0x0013c250 PC 0x0053dcb0
static void gun_setmotion(_PLAYER_WORK *p, int mode)
{
    if (player_battle_work.gun_lastshot != mode || mode == GUN_AIM) {
        sgBone *sr_bone;
        sgBone *sl_bone;
        sgVec4 tmp1;
        sgVec4 tmp2;
        sgVec4 s_point;                         /* between his shoulders */
        float dirc;                             /* the angle up to the target */

        sr_bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_R);
        sl_bone = sfCharacterBone(p->obj, PLAYER_BONE_SHOULDER_L);
        sgBoneGetAbsTrans(sr_bone, tmp1);
        sgBoneGetAbsTrans(sl_bone, tmp2);
        sgVector3Add(s_point, tmp1, tmp2);
        sgVector3Scale(s_point, s_point, 0.5f);

        if (p->target) {
            float dist_xz;
            float height_sub;
            EnemyObjGetTargetPos(p->target, tmp1);
            sgVector3Sub(tmp1, tmp1, s_point);
            dist_xz = sgMathSqrtF(tmp1[0] * tmp1[0] + tmp1[2] * tmp1[2]);
            height_sub = -tmp1[1];
            dirc = sgMathAtan2F(height_sub, dist_xz);
        } else {
            dirc = 0.0f;
        }

        if (mode != GUN_AIM) {
            float a = sgMathAbsF(dirc);
            if (a < RAD(22.5f)) PlayerAnimeSetNext(p, anim_nom[mode]);
            else if (dirc < 0.0f) PlayerAnimeSetNext(p, anim_lower[mode]);
            else PlayerAnimeSetNext(p, anim_upper[mode]);
        } else {
            float a = sgMathAbsF(dirc);
            float ratio = 4.0f * a / PI;            /* 1 from 45 degrees on */
            if (ratio > 1.0f) ratio = 1.0f;
            if (dirc < 0.0f) PlayerAnimeSetNextLinkMode(p, anim_nom[mode], anim_lower[mode], ratio);
            else PlayerAnimeSetNextLinkMode(p, anim_nom[mode], anim_upper[mode], ratio);
        }
        player_battle_work.gun_lastshot = mode;
    }
}

/* Loads the handgun with small bullets or the revolver with large ones, if Henry carries any. Silver bullets are loaded only from the menu. Returns
   0 if the gun is full or he has none of them. */
// XBOX 0x0013c440 PC 0x0053ded0
int PlayerBattleGunReload(_PLAYER_WORK *p, GameItem gun_kind)
{
    int rtv = 0;

    if (gun_kind == ITEM_HANDGUN) {
        if (GameItemIsReloadable(gun_kind, ITEM_SMALL_BULLET) == 1) {
            int n = GameItemSearchItem(ITEM_SMALL_BULLET);
            if (n >= 0) {
                miscItemmenuReload(gun_kind, n);
                rtv = 1;
            }
        }
    } else if (gun_kind == ITEM_REVOLVER) {
        if (GameItemIsReloadable(gun_kind, ITEM_LARGE_BULLET) == 1) {
            int n = GameItemSearchItem(ITEM_LARGE_BULLET);
            if (n >= 0) {
                miscItemmenuReload(gun_kind, n);
                rtv = 1;
            }
        }
    }
    return rtv;
}

/* the gun is empty: reload it, or click if there are no bullets */
static void gun_empty(_PLAYER_WORK *p)
{
    int f = 0;
    if (!PlayerBattleGunReload(p, p->weapon_kind)) f = 1;
    if (f == 1) p->battle_stat = PB_STAT_EMPTY;
    else p->battle_stat = PB_STAT_RELOAD;
}

/* Henry pulls the trigger: takes a bullet out of the gun. An empty gun is reloaded instead. */
// XBOX 0x0013c4c0 PC 0x0053df50
void PlayerBattleGunSetAttack(_PLAYER_WORK *p)
{
    if (GameItemIsAmmoEmpty(p->weapon_kind)) {
        gun_empty(&playerw[0]);
        return;
    }
    if (p->weapon_kind == ITEM_HANDGUN) player_battle_work.bullet = GameItemHandgunAmmoKind();
    else player_battle_work.bullet = ITEM_LARGE_BULLET;
    miscItemmenuEraseItemByKind(p->weapon_kind);
}

// XBOX 0x0013c540 PC 0x0053dfe0
void PlayerBattleGunSetMotion(void)
{
    int mode = playerw[0].battle_stat == PB_STAT_STOP ? GUN_LOWER : GUN_RAISE;
    gun_setmotion(&playerw[0], mode);
}

/* One frame with the gun raised. Standing he aims; walking he only holds it up. */
// XBOX 0x0013c570 PC 0x0053e010
int PlayerBattleGunNeutral(void)
{
    PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_WEAPON);
    playerw[0].hit_reduce = 0.0f;
    if (PlayerUIGet()->move == 0.0f) gun_setmotion(&playerw[0], GUN_AIM);
    else PlayerAnimeSetNextSub(&playerw[0], PLAYER_ANIME_READY_MOVE, PlayerBattleGeneralGetSubAnim(&playerw[0], PlayerUIGet()));
    if (playerw[0].target) playerw[0].gun_ikset = 1;
    return 0;
}

/* One frame of a shot. After the cancel time the player may walk on, shoot again or jump away before the motion is over. */
// XBOX 0x0013c5f0 PC 0x0053e080
int PlayerBattleGunNormalAttack(void)
{
    gun_setmotion(&playerw[0], GUN_SHOOT);
    if (PlayerAnimeGetEnd(&playerw[0])) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        return 0;
    }
    if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->move > 0.0f) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        player_battle_work.gun_lastshot = -1;
        if (playerw[0].weapon_kind == ITEM_SPRAY) PlayerSESetWeapon(WEAPON_SE_OFF, &playerw[0]);        /* never */
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->shoot) {
        playerw[0].battle_stat = PB_STAT_NEUTRAL;
        PlayerBattleGeneralSetAttack(&playerw[0]);
        playerw[0].anime_process = 0;
        return 0;
    } else if (PlayerWeaponAfterCancelTime(&playerw[0], ATTACK_NORMAL) && PlayerUIGet()->battle && player_battle_work.backwalk_count == 0.0f) {
        PlayerBattleGeneralCheckBackstep(&playerw[0], PlayerUIGet());
    }
    PlayerWeaponAttackGun(PLAYER_HENRY);
    if (playerw[0].weapon_kind == ITEM_REVOLVER) playerw[0].anim_speed = 0.4f;
    PlayerBattlePowerAttackReduce(&playerw[0]);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
