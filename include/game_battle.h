/* sh4/game/gamemain/battle: attacks. What a weapon, a claw or a shot does to the one it hits.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the PC's. */
#ifndef BATTLE_H
#define BATTLE_H
#include "sf_collision.h"

/* ---------------------------------------------------------------- battle_damage_type.c, battle_damage.c */

typedef enum {                              /* with what somebody is hurt; ST: the strong attack with the same weapon */
    BAK_NOTHING, BAK_UNDEFINED, BAK_PLAYER_TABLE_START, BAK_PLAYER_HAND_GUN = 0x2, BAK_PLAYER_REVOLVER, BAK_PLAYER_PIPE, BAK_PLAYER_PIPE_ST,
    BAK_PLAYER_CUTTER, BAK_PLAYER_CUTTER_ST, BAK_PLAYER_BAT, BAK_PLAYER_BAT_ST, BAK_PLAYER_DRIVER, BAK_PLAYER_DRIVER_ST, BAK_PLAYER_SPOON,
    BAK_PLAYER_SPOON_ST, BAK_PLAYER_MID_MASHY, BAK_PLAYER_MID_MASHY_ST, BAK_PLAYER_MASHY_IRON, BAK_PLAYER_MASHY_IRON_ST, BAK_PLAYER_MASHY,
    BAK_PLAYER_MASHY_ST, BAK_PLAYER_SPADE_MASHY, BAK_PLAYER_SPADE_MASHY_ST, BAK_PLAYER_MASHY_NIBLICK, BAK_PLAYER_MASHY_NIBLICK_ST,
    BAK_PLAYER_PITCHER, BAK_PLAYER_PITCHER_ST, BAK_PLAYER_NIBLICK, BAK_PLAYER_NIBLICK_ST, BAK_PLAYER_PITCHING_WEDGE,
    BAK_PLAYER_PITCHING_WEDGE_ST, BAK_PLAYER_SAND_WEDGE, BAK_PLAYER_SAND_WEDGE_ST, BAK_PLAYER_PUTTER, BAK_PLAYER_PUTTER_ST,
    BAK_PLAYER_BOTTLE, BAK_PLAYER_BROKEN_BOTTLE, BAK_PLAYER_SCOOP, BAK_PLAYER_SCOOP_ST, BAK_PLAYER_HATCHET, BAK_PLAYER_HATCHET_ST,
    BAK_PLAYER_PICK, BAK_PLAYER_PICK_ST, BAK_PLAYER_STUNGUN, BAK_PLAYER_SPRAY, BAK_PLAYER_CHAINSAW, BAK_PLAYER_CHAINSAW_ST,
    BAK_PLAYER_WOOD_STICK, BAK_PLAYER_SILVER_BULLET, BAK_PLAYER_FINISH, BAK_PLAYER_SCOOP_FINISH, BAK_PLAYER_PICK_FINISH,
    BAK_PLAYER_CHAINSAW_FINISH, BAK_PLAYER_EIL_HANDBAG_N, BAK_PLAYER_EIL_HANDBAG_3_1, BAK_PLAYER_EIL_HANDBAG_3_2,
    BAK_PLAYER_EIL_HANDBAG_3_3, BAK_PLAYER_EIL_HANDBAG_FINISH, BAK_PLAYER_EIL_CLUB_N, BAK_PLAYER_EIL_CLUB_3_1, BAK_PLAYER_EIL_CLUB_3_2,
    BAK_PLAYER_EIL_CLUB_3_3, BAK_PLAYER_EIL_CLUB_FINISH, BAK_PLAYER_EIL_ROD_N, BAK_PLAYER_EIL_ROD_3_1, BAK_PLAYER_EIL_ROD_3_2,
    BAK_PLAYER_EIL_ROD_3_3, BAK_PLAYER_EIL_ROD_FINISH, BAK_PLAYER_EIL_CHAIN_N, BAK_PLAYER_EIL_CHAIN_3_1, BAK_PLAYER_EIL_CHAIN_3_2,
    BAK_PLAYER_EIL_CHAIN_3_3, BAK_PLAYER_EIL_CHAIN_FINISH, BAK_PLAYER_EIL_GUN_N, BAK_PLAYER_TABLE_END = 0x48, BAK_ENEMY_TABLE_START,
    BAK_MUSH_DEATH = 0x49, BAK_BUZZ_BLOODSUCK, BAK_BUZZ_PECK, BAK_BUZZ_DIVE, BAK_KABE_STRIKE, BAK_KABE_BRINGDOWN, BAK_KABE_SIDEBLOW,
    BAK_KABE_HEADBUTT, BAK_WHEEL_DASH, BAK_JIN_SCRATCH, BAK_JIN_STRIKE, BAK_JIN_STAB, BAK_JIN_BRINGDOWN, BAK_TWN_STRIKE, BAK_TWN_JUMP,
    BAK_TWN_TURN, BAK_HIL_WALL, BAK_HIL_FLOOR, BAK_HYENA_DASH, BAK_MULTI_HEADBUTT, BAK_FLAMES_ATT1, BAK_FLAMES_ATT2, BAK_FAT_SING,
    BAK_FAT_DASH, BAK_FAT_DASH2, BAK_FAT_BOMB, BAK_SCR_ATT1, BAK_SCR_ATT2, BAK_SCR_ATT4, BAK_KILLER_SHOOT, BAK_KILLER_RAPIDFIRE,
    BAK_KILLER_PIPE, BAK_KILLER_PIPE_ST, BAK_KILLER_CHAINSAW_STAB, BAK_KILLER_CHAINSAW_SHAKE, BAK_KILLER_BLOWOFF,
    BAK_ENEMY_TABLE_END = 0x6c, BAK_OTHER_TABLE_START, BAK_GHOSTSTAIN_FLICK = 0x6d, BAK_OTHER_TABLE_END = 0x6d, BAK_MAX_NUMBER
} BattleAttackKind;
typedef enum { GB_HIT_RES_NONE, GB_HIT_RES_PLAYER_HIT, GB_HIT_RES_ENEMY_HIT, GB_HIT_RES_EILEEN_HIT, GB_HIT_RES_END } BattleHitResult;
typedef enum {
    BDT_GUN, BDT_REVOLVER, BDT_PIPE, BDT_PIPE_ST, BDT_BAT, BDT_BAT_ST, BDT_CLUB, BDT_CLUB_ST, BDT_CUTTER, BDT_CUTTER_ST, BDT_BOTTLE,
    BDT_BOTTLE_ST, BDT_SCOOP, BDT_SCOOP_ST, BDT_HATCHET, BDT_HATCHET_ST, BDT_PICK, BDT_PICK_ST, BDT_STUNGUN, BDT_CHAINSAW, BDT_CHAINSAW_ST,
    BDT_SMALL, BDT_OTHER, BDT_EIL_HANDBAG = 0xa, BDT_EIL_CLUB = 0x4, BDT_EIL_ROD = 0x4, BDT_EIL_CHAIN = 0x6, BDT_EIL_GUN = 0
} BattleDamageType;
typedef enum {
    BAA_UNDEFINED, BAA_NOTHING, BAA_STAB, BAA_HIT, BAA_CUT, BAA_SHOOT, BAA_EXORCISM, BAA_EXORCISM_SHOOT, BAA_FINISH
} BattleAttackAttribute;
enum { BATTLE_HIT_HAS_ORIGIN = 1, BATTLE_HIT_HAS_DIRECTION = 2 };       /* BattleHit.flags */
#define BATTLE_HIT_ID 0xba1e0000            /* the upper half of every BattleHit.id: tells an attack from other data */
typedef struct { float damage, shock; } BattleDamageData;
extern BattleDamageType battle_damage_type[BAK_MAX_NUMBER];             /* battle_damage_table.c */
extern int battle_hit_type[BAK_MAX_NUMBER];
extern BattleAttackAttribute battle_attack_attribute[BAK_MAX_NUMBER];
extern BattleDamageData battle_weapon_table[BAK_MAX_NUMBER];            /* battle_weapon_table.c */
typedef struct {                            /* an attack: hangs on the collision object of a weapon, a claw ... */
    BattleAttackKind attack_kind;           /* 00 */
    float damage;                           /* 04 */
    float shock;                            /* 08 */
    sfCldObject *cld_object;                /* 0c */
    sgVec4 origin_position;                 /* 10 */
    sgVec4 attack_direction;                /* 20 */
    BattleHitResult result;                 /* 30 */
    int flags;                              /* 34 */
    u32 id;                                 /* 38 */
    void *origin;                           /* 3c who strikes */
} BattleHit;                                /* 0x40 bytes */

void BattleHitConstruct(BattleHit *b_hit, sfCldObject *cld_obj, BattleAttackKind kind);
void BattleHitDestruct(BattleHit *b_hit);
BattleAttackKind BattleHitGetKind(BattleHit *b_hit);                /* 4fe160 */
void BattleHitSetDamage(BattleHit *b_hit, float damage);            /* 4fe170 */
float BattleHitGetDamage(BattleHit *b_hit);                         /* 4fe180 */
void BattleHitSetShock(BattleHit *b_hit, float shock);              /* 4fe190 */
float BattleHitGetShock(BattleHit *b_hit);                          /* 4fe1a0 */
void BattleHitSetOn(BattleHit *b_hit);                              /* 4fe1b0 */
void BattleHitSetOriginPoint(BattleHit *b_hit, float *pos);
void BattleHitGetOriginPoint(BattleHit *b_hit, float *pos);
void BattleHitSetDirection(BattleHit *b_hit, float *dir);
int BattleHitGetDirection(BattleHit *b_hit, float *pos);
void BattleHitSetOrigin(BattleHit *b_hit, void *origin);            /* 4fe2c0 */
void *BattleHitGetOrigin(BattleHit *b_hit);                         /* 4fe2d0 */
u32 BattleHitGetID(BattleHit *b_hit);                               /* 4fe2e0 */
void BattleHitSetResult(BattleHit *b_hit, BattleHitResult result);  /* 4fe2f0; merged with sgLightSetType */
BattleHitResult BattleHitGetResult(BattleHit *b_hit);               /* 4fe300; merged with sgLightGetType */
BattleHit *BattleHitFromCldObject(sfCldObject *cld_object);
BattleHit *BattleHitFromCldPart(sfCldPart *cld_part);
void BattleHitClearResult(BattleHit *b_hit);                        /* 4fe310 */

float BattleGetDamage(BattleAttackKind kind);
float BattleGetShock(BattleAttackKind kind);
BattleDamageType BattleDamageTypeGet(BattleAttackKind kind);
int BattleHitTypeGet(BattleAttackKind kind);                        /* 0 for the weapons of Henry and Eileen, 1 to 14 for the enemies' attacks */
BattleAttackAttribute BattleAttackAttributeGet(BattleAttackKind kind);
#define BATTLE_STRENGTH_NORMAL  0
#define BATTLE_STRENGTH_CHARGED 1           /* a charged attack (BDT_..._ST), or a shot of the revolver */
#define BATTLE_STRENGTH_OTHER   2           /* the stun gun and BDT_OTHER */
int BattleAttackStrength(BattleAttackKind kind);                    /* a BATTLE_STRENGTH_... */
int BattleAttackIsExorcism(BattleAttackKind kind);
int BattleAttackIsShoot(BattleAttackKind kind);
int BattleAttackIsContinuiously(BattleAttackKind kind);             /* it goes on as long as it touches; the spelling is the developers' */
int BattleAttackIsFinish(BattleAttackKind kind);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
