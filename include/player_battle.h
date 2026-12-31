/* sh4/game/player/battle: how Henry fights and gets hurt: his weapons and attacks, what hits him, what he aims at, and the curse of the
   ghosts. His own state (_PLAYER_WORK) is in player.h; PlayerBattleWork below is the rest of what a fight needs.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef PLAYER_BATTLE_H
#define PLAYER_BATTLE_H
#include "game_battle.h"
#include "player.h"
#include "enemy.h"
#include "eileen.h"             /* EileenArmsTypeNo */

/* GameStageIsAnotherWorld of gamemain.h written another way, which this folder's code needs. */
static __inline int PlayerStageIsAnotherWorld(int stage)
{
    int ret = 1;
    if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) ret = 0;
    return ret;
}

/* ---------------------------------------------------------------- pl_weaponadj.c: the size and place of a weapon's box in his hand */

void PlWeaponAdjustHit(sfCldObject *cld_object, GameItem weapon_type);
void PlWeaponAdjustHitEileenArms(sfCldObject *cld_object, EileenArmsTypeNo weapon_type);

/* ---------------------------------------------------------------- player_battle.c */

/* backwalk_angle: which way he jumps to get away. The developers have five words for this jump: backwalk, step, backstep, sidestep, avoidance */
#define JUMP_BACK  0
#define JUMP_LEFT  1
#define JUMP_RIGHT 2

/* _PLAYER_WORK.target_mode: how high he aims. Set by the height of the target; some attacks of a combo set their own */
#define TARGET_MODE_NONE 0
#define TARGET_MODE_HIGH 1                      /* the target's aim point is more than 75 cm above his feet */
#define TARGET_MODE_LOW  2

/* _PLAYER_WORK.sword_stat: he uses a sword on a ghost that lies on the floor (player_sword.c). 1 to 5: it is pinned down. 11 to 14: it is
   getting up already, and he misses; that never happens, see battle_anotherworld */
#define SWORD_STAT_NONE           0
#define SWORD_STAT_DRAW           1             /* puts his weapon away and draws the sword */
#define SWORD_STAT_DRAW_WAIT      2
#define SWORD_STAT_START          3
#define SWORD_STAT_STAB           4
#define SWORD_STAT_END            5             /* steps back and takes his weapon again */
#define SWORD_STAT_MISS_DRAW      11
#define SWORD_STAT_MISS_DRAW_WAIT 12
#define SWORD_STAT_MISS_START     13
#define SWORD_STAT_MISS           14

/* What a hit does to him: a row of dam_tbl in player_battle_hit.c. Which attack has which: battle_hit_type (battle_damage_table.c). STAGGER: he
   staggers, pushed by the hit. FLINCH and PECK: he only flinches. The three of a kind differ in the motion; STAGGER_3 also pushes a little
   shorter */
#define HIT_TYPE_NONE        0                  /* the weapons of Henry and Eileen */
#define HIT_TYPE_STAGGER_1   1
#define HIT_TYPE_FLINCH_1    2
#define HIT_TYPE_STAGGER_2   3
#define HIT_TYPE_FLINCH_2    4
#define HIT_TYPE_STAGGER_3   5                  /* en_hyena.c calls it HIT_TYPE_BITE */
#define HIT_TYPE_FLINCH_3    6
#define HIT_TYPE_PECK        7                  /* a Buzz pecks him or sucks his blood */
#define HIT_TYPE_BLAST       8                  /* he staggers, faster */
#define HIT_TYPE_THROWN      9                  /* 9 to 14: he is thrown to the floor */
#define HIT_TYPE_THROWN_LAST 14
#define HIT_TYPE_15          15                 /* like BLAST; no attack has it */

typedef struct {                                /* times are seconds */
    float backwalk_time;                        /* 00 since the jump began */
    int backwalk_angle;                         /* 04 JUMP_... */
    float backwalk_count;                       /* 08 until he may jump again */
    int cancel_count;                           /* 0c the attacks of a combo so far: 0, 1, 2 */
    int gun_lastshot;                           /* 10 the motion set last for the gun; -1: set the next one in any case */
    sgVec4 pos_pl;                              /* 20 where his model stood in the last frame */
    sgVec4 pos_ui;                              /* 30 the step the buttons ask for in this frame, before walls and pushes */
    sgVec4 foot_r;                              /* 40 his ankles, from pos_pl */
    sgVec4 foot_l;                              /* 50 */
    float retarget_time;                        /* 60 until he may change the target again */
    sfObj *special_obj;                         /* 64 the Buzz that sucks his blood, or 0 */
    float special_time;                         /* 68 until the next splash of blood */
    GameItem bullet;                            /* 6c what he shot last; ITEM_EMPTY after an attack without a gun */
    float spot_time;                            /* 70 how long the curse has been on him; it hurts at 5. Runs back when he is away from it */
    int cancel;                                 /* 74 1: his weapon broke and he lowers it; only walking cuts that short */
    int battle_disable;                         /* 78 1: no fighting now (PlayerBattleDisable) */
    int spray;                                  /* 7c 1: the spray's mist is on */
    float finish_time;                          /* 80 until he may hit an enemy with no health left again */
} PlayerBattleWork;                             /* 0x90 bytes */
extern PlayerBattleWork player_battle_work;

void PlayerBattleInitWork(void);
void PlayerBattleEnable(void);
void PlayerBattleDisable(void);                 /* stops the fight, and nothing starts a new one until PlayerBattleEnable */
int PlayerBattleIsDisable(void);
void PlayerBattleSetUIMove(float *pos_after);
int PlayerBattleSetTargetMode(sfObj *obj);
void PlayerBattlePowerAttackReduce(_PLAYER_WORK *p);
void PlayerBattleMain(void);
int PlayerBattleReload(void);

/* ---------------------------------------------------------------- player_battle_general.c: the parts of a fight that all weapons share */

int PlayerBattleGeneralDownBlow(void);
int PlayerBattleGeneralGetSubAnim(_PLAYER_WORK *p, PlayerUIWork *ui_work);
void PlayerBattleGeneralSetAttack(_PLAYER_WORK *p);
void PlayerBattleGeneralCheckBackstep(_PLAYER_WORK *p, PlayerUIWork *ui_work);
int PlayerBattleGeneralStart(void);
int PlayerBattleGeneralNeutral(void);
int PlayerBattleGeneralNormalAttack(void);
int PlayerBattleGeneralStrongAttack(void);
int PlayerBattleGeneralStop(void);
int PlayerBattleGeneralStopNoCancel(void);
int PlayerBattleGeneralFinish(void);
void PlayerBattleStungunEffectSet(void);

/* ---------------------------------------------------------------- player_battle_damage.c: he staggers, falls, is held */

int PlayerBattleDamageProc(void);
void PlayerBattleDamageBuzzBloodsuck(void);
void PlayerBattleDamageSetAngleForDeath(void);

/* ---------------------------------------------------------------- player_battle_hit.c: what hits him */

void PlayerBattleHitInitLWork(void);
void PlayerBattleHitSetNoHitTime(float time);
void PlayerBattleHitDecreseNoHitTime(void);
/* The Range functions: places that do damage. The game never sets one, so they always give 0 */
void PlayerBattleHitRangeClear(void);
void PlayerBattleHitRangeInit(void);
int PlayerBattleHitSearchAttack(void);
int PlayerBattleHitByType(float damage, int hit_type, float *origin);
void PlayerBattleGetHitPos(float *pos, int player_type, int pos_kind);
int PlayerBattleHitHoldSet(int player_type, int pos_kind, float hold_time, float damage);
int PlayerBattleHitSetPos(int player_type, int pos_kind, float *pos);
int PlayerBattleHitGetHoldStatus(int player_type);
int PlayerBattleHitHoldRelease(int player_type);
float PlayerBattleHitRangeProc(int player_type);
float PlayerBattleHitRangeGetTotal(int player_type);
float PlayerBattleHitGetStagDir(int player_type);
float PlayerBattleHitGetStagDist(int player_type);
float PlayerBattleHitGetStagTime(int player_type);
int PlayerBattleHitGetType(int player_type);
int PlayerBattleHitGetMotion(int player_type);

/* ---------------------------------------------------------------- player_battle_curse.c: the curse: places ("spots") that hurt him while he is
   near. Ghosts, Wheelmen, haunted places in room 302 and Eileen set them again in each frame. And the candles that work against them */

typedef enum {                                  /* one byte on the PS2, an int on the PC */
    HOLY_DATA_TYPE_NONE, HOLY_DATA_TYPE_CHRISM, HOLY_DATA_TYPE_CANDLE, HOLY_DATA_TYPE_PRAYER, HOLY_DATA_TYPE_DMY
} HolyDataType;
void PlayerCurseInitScene(void);
void PlayerCurseSpotClear(void);
void PlayerCurseHolyClear(void);
void PlayerCurseSetReduceMode(float start_dist);
float PlayerCurseSetDamageSpot(float *center, float range, float c_damage);
void PlayerCurseSetHoly(float *center, HolyDataType type, float mult, sfObj *obj);
float PlayerCurseDamageSpotProc(_PLAYER_WORK *p);
float PlayerCurseGetDamageTotal(void);
float PlayerCurseGetDamageByPos(float *pos);
float PlayerCurseGetPowerNoDistTotal(void);
int PlayerCurseGetMaxSpot(float *pos);
void PlayerCurseSetHolyAll(void);
float PlayerCurseGetHolyByPos(float *pos);
float PlayerCurseGetHolyTotal(float *center, float range, float c_damage);     /* range and c_damage are not used */
void PlayerCurseSetNoiseFilter(void);
void PlayerCurseSet2DCurrent(float current);
void PlayerCurseSet2DEffect(void);
void PlayerCurseStepSet(int step);
int PlayerCurseStepGet(void);
void PlayerCurseSetMessageEvent(void);

/* ---------------------------------------------------------------- player_battle_target.c: what he aims at */

/* mode: which enemies count. AROUND: on all sides. Without it, those farther than 3 m only within 60 degrees of straight ahead */
#define TARGET_ANY              0               /* also those that lie on the floor */
#define TARGET_FIGHTING         1               /* only those that can fight */
#define TARGET_ANY_AROUND       2
#define TARGET_FIGHTING_AROUND  3               /* and no leeches */
int PlayerBattleCheckTarget(sfObj *o, int mode);
int PlayerBattleCheckTargetInDist(sfObj *o, float dist);
sfObj *PlayerBattleSearchEnemyNear(int mode);
sfObj *PlayerBattleSearchNextEnemyByStick(void);
sfObj *PlayerBattleSearchBattleEnemyNear(void);
int PlayerBattleSearchPickgirlAttack(void);
int PlayerBattleSearchNearEnemies(void);

/* FILE_x: sys_storage_files.h. A source that uses these names includes it itself; why: docs/xbox/open-functions.md, "Ties" */
#define WEAPON_FILE(n) (FILE_WP_MODEL + ((n) << 16))    /* file n of the archive with the weapons, the candle and the sword */

/* ---------------------------------------------------------------- player_weapon.c. num: ATTACK_..., but for GetSidestepAnim: SIDESTEP_...
   Times are seconds in the motion */

#define ATTACK_NORMAL 0
#define ATTACK_LOW    1                         /* at something low or on the floor */
#define ATTACK_STRONG 2
#define SIDESTEP_LEFT  0
#define SIDESTEP_RIGHT 1
/* mode of PlayerWeaponAttack */
#define WEAPON_MODE_NORMAL 0                    /* normal or low, by target_mode */
#define WEAPON_MODE_STRONG 1

float PlayerWeaponGetStartTime(int weapon, int num);
float PlayerWeaponGetEndTime(int weapon, int num);
float PlayerWeaponGetCancelTime(int weapon, int num);
int PlayerWeaponAfterHitTime(_PLAYER_WORK *p, int num);
int PlayerWeaponAfterCancelTime(_PLAYER_WORK *p, int num);
int PlayerWeaponIsHitStart(_PLAYER_WORK *p, int num);
int PlayerWeaponGetSidestepAnim(int num);
void PlayerWeaponRemoveCldEntry(_PLAYER_WORK *p);
void PlayerWeaponSet(int player_type, int weapon);
void PlayerWeaponSetFinishCld(void);
void PlayerWeaponRelease(int player_type);
void PlayerWeaponReleaseFinishCld(void);
void PlayerWeaponHitClear(void);
int PlayerWeaponAttack(int player_type, int mode);
int PlayerWeaponAttackGun(int player_type);
int PlayerWeaponAttackFinish(int player_type);
void PlayerWeaponGetEquipNum(int player_type, int *equip);
int PlayerWeaponIsShoot(GameItem weapon);
int PlayerWeaponChargable(GameItem weapon_kind);
float PlayerWeaponChargePerFrame(GameItem weapon_kind);
int PlayerWeaponDurabilityCheck(GameItem weapon);       /* 1: he cannot fight with it */
float PlayerWeaponGetAnimSpeed(GameItem weapon);

/* ---------------------------------------------------------------- player_battle_ax.c, _cutter.c, _gun.c, _pick.c, _pipe.c: one frame of
   an attack, always 0, but for GetTime and Reload */

int PlayerBattleAxNormalAttack(void);
int PlayerBattleAxStrongAttack(void);
float PlayerBattleCutterGetTime(void);          /* seconds since the attack began */
int PlayerBattleCutterNormalAttack(void);
int PlayerBattleCutterStrongAttack(void);
int PlayerBattleBrokenBottleAttack(void);
int PlayerBattlePickNormalAttack(void);
int PlayerBattlePickStrongAttack(void);
int PlayerBattlePipeNormalAttack(void);
int PlayerBattlePipeStrongAttack(void);
int PlayerBattleGunNormalAttack(void);
int PlayerBattleGunNeutral(void);               /* he aims */
int PlayerBattleGunReload(_PLAYER_WORK *p, GameItem gun_kind);
void PlayerBattleGunSetAttack(_PLAYER_WORK *p); /* a bullet leaves the gun; if it is empty he loads it */
void PlayerBattleGunSetMotion(void);
void PlayerBattleChainVibration(void);          /* the chainsaw shakes in his hands */

/* ---------------------------------------------------------------- player_battle_holy.c: holy candles. What player.h has is not repeated */

void PlayerBattleHolyInitAtGameStart(void);
void PlayerBattleHolyRestoreData(PlayerHolyData *load_data);
void PlayerBattleHolyMakeData(PlayerHolyData *save_data);
void PlayerBattleHolySetScene(void);
void PlayerBattleHolyCandleSetBack(sfObj *obj); /* tells a candle that it works in this frame, so it burns faster */
void PlayerBattleHolyItemCharacterDraw(_PLAYER_WORK *p);
void PlayerBattleHolyItemCharacterDestruct(void);
void PlayerBattleHolyItemMain(_PLAYER_WORK *p);
void PlayerBattleHolyItemMain3LDK(_PLAYER_WORK *p);
void PlayerBattleHolyItemProceedBG(void);

/* ---------------------------------------------------------------- player_spear.c, player_sword.c */

void PlayerSpearSceneEnd(void);                 /* empty on the PC */
int PlayerSpearFinishNum(void);
void PlayerSpearDraw(void);
void PlayerSpearInit(void);
int PlayerSpearIsActive(void);
int PlayerSpearCanStab(void);
int PlayerSpearStabCheck(void);
int PlayerSpearMain(void);
void PlayerSwordInitAtGameStart(void);
void PlayerSwordRestoreData(PlayerFinishData *load_data);
void PlayerSwordMakeData(PlayerFinishData *save_data);
int PlayerSwordRemoveByID(int ghost_id);
void PlayerSwordMoveScene(int old_scene, int new_scene, int type, float *move);
int PlayerSwordAdd(float *trans, float *rot, int ghost_id);
int PlayerSwordSetScene(void);
void PlayerSwordStatMain(void);
void PlayerSwordSetTarget(sfObj *obj);
sfObj *PlayerSwordCheckGhostFinish(void);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
