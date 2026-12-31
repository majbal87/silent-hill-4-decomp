/* sh4/game/player/battle/player_weapon.c: the weapon in Henry's hand: its model, the times in its motions at which it can hit, and the hitting
   itself, with wear, sounds of walls and vibration of the pad.

   PlayerWeaponSet puts a weapon into his hand, PlayerWeaponRelease takes it out. During an attack the function for the weapon calls
   PlayerWeaponAttack, PlayerWeaponAttackGun or PlayerWeaponAttackFinish in every frame. While the motion is between the times start and end, a
   BattleHit (wp_hit) hangs on the shape of the weapon. The enemies find it there, take the damage and write into it that they were hit; that is
   read here in the next frame.

   A weapon is a GameItem from ITEM_HANDGUN to ITEM_CHAIN_SAW; the tables have one row for each, in that order. */
#include "player_battle.h"
#include "game_effect.h"
#include "game_misc_item.h"
#include "game_event.h"

#define WEAPON_MAX 38                            /* the tables below have one row for each weapon, in the order of the items; so have those in
                                                   pl_weaponadj.c and player_anime_proc.c (motion_battle) */
#define WEAPON_NUM(item) ((item) - ITEM_HANDGUN)                /* the row of a weapon. For ITEM_EMPTY it is below 0 */

typedef struct {                                /* seconds in the motion; at double speed (chainsaw) they pass twice as fast */
    float start, end;                           /* the weapon can hit between these two */
    float se;                                   /* its sound begins */
    float cancel;                               /* from here on something else may follow; 0: when 80% of the motion are over */
} WeaponTime;

typedef struct {                                /* WEAPON_FILE(...); _b: the broken weapon */
    int file;                                   /* not used */
    int model, model_b;
    int tex;
    int shadow, shadow_b;
} WeaponFiles;

typedef struct {
    float charge_time;                          /* seconds to charge a strong attack; 0: it has none */
    int left, right;                            /* which of the model's hands are shown while the weapon is lowered: HAND_... */
    int left_b, right_b;                        /* and while it is raised (here _b does not mean broken) */
    float anim_speed;                           /* of the attack motions. Only player_battle_pipe.c asks for it */
} WeaponParam;

typedef struct { BattleAttackKind normal, strong; } WeaponAttackKind;
typedef struct { int left, right; } WeaponSidestep;             /* PLAYER_ANIME_JUMP_... */

/* three rows for each group of weapons: ATTACK_NORMAL, ATTACK_LOW, ATTACK_STRONG */
static WeaponTime _pipe[3] = { { 0.2f, 0.367f, 0.267f, 0.8f }, { 0.367f, 0.9f, 0.567f, 1.133f }, { 0.467f, 1.0f, 0.533f, 2.366f } };
static WeaponTime _scoop[3] = { { 0.433f, 0.833f, 0.5f, 0.0f }, { 0.433f, 0.833f, 0.5f, 0.0f }, { 0.7f, 1.4f, 0.767f, 0.0f } };
static WeaponTime _ax[3] = { { 0.166f, 0.6f, 0.267f, 0.0f }, { 0.166f, 0.6f, 0.267f, 0.0f }, { 1.5f, 1.767f, 1.567f, 0.0f } };
static WeaponTime _cutter[3] = { { 0.166f, 0.366f, 0.233f, 1.0f }, { 0.166f, 0.366f, 0.233f, 1.0f }, { 0.3f, 0.733f, 0.3f, 1.2f } };
static WeaponTime _bottle_b[3] = { { 0.3f, 0.733f, 0.3f, 1.5f }, { 0.3f, 0.733f, 0.3f, 1.5f }, { 0.3f, 0.733f, 0.3f, 1.5f } };
static WeaponTime _pick[3] = { { 1.333f, 1.667f, 1.4f, 3.8f }, { 1.333f, 1.667f, 1.4f, 3.8f }, { 1.167f, 2.6f, 1.233f, 4.1f } };
static WeaponTime _stun[3] = { { 0.6f, 1.266f, 0.6f, 0.0f }, { 0.6f, 1.266f, 0.6f, 0.0f }, { 0.6f, 1.266f, 0.6f, 0.0f } };
static WeaponTime _spray[3] = { { 0.467f, 2.2f, 0.533f, 2.5f }, { 0.467f, 2.2f, 0.533f, 2.5f }, { 0.467f, 2.2f, 0.533f, 2.5f } };
static WeaponTime _chain[3] = { { 0.367f, 2.533f, 0.833f, 3.6f }, { 0.767f, 2.6f, 0.866f, 3.6f }, { 0.8f, 3.7f, 1.033f, 4.7f } };
static WeaponTime _gun[3] = { { 0.033f, 0.1f, 0.0f, 0.433f }, { 0.033f, 0.1f, 0.0f, 0.433f }, { 0.033f, 0.1f, 0.0f, 0.433f } };
static WeaponTime *wp_time_tbl[WEAPON_MAX] = {
    _gun, _gun, _pipe, _cutter, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe,
    _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe, _pipe,
    _pipe, _pipe, _pipe, _cutter, _bottle_b, _scoop, _ax, _pick, _stun, _spray, _pipe, _chain,
};
static WeaponFiles wp_table[WEAPON_MAX] = {
    { 0, WEAPON_FILE(0x0c), 0, WEAPON_FILE(0x5a), WEAPON_FILE(0x0d), 0 },     /* HANDGUN */
    { 0, WEAPON_FILE(0x42), 0, WEAPON_FILE(0x69), WEAPON_FILE(0x43), 0 },     /* REVOLVER */
    { 0, WEAPON_FILE(0x40), 0, WEAPON_FILE(0x68), WEAPON_FILE(0x41), 0 },     /* IRON_PIPE */
    { 0, WEAPON_FILE(0x0a), 0, WEAPON_FILE(0x59), WEAPON_FILE(0x0b), 0 },     /* CUTTER_KNIFE */
    { 0, WEAPON_FILE(0x02), 0, WEAPON_FILE(0x55), WEAPON_FILE(0x03), 0 },     /* METAL_BAT */
    { 0, WEAPON_FILE(0x0e), WEAPON_FILE(0x0f), WEAPON_FILE(0x5b), WEAPON_FILE(0x10), WEAPON_FILE(0x11) },     /* DRIVER */
    { 0, WEAPON_FILE(0x0f), WEAPON_FILE(0x0f), WEAPON_FILE(0x5b), WEAPON_FILE(0x11), WEAPON_FILE(0x11) },     /* DRIVER_BROKEN */
    { 0, WEAPON_FILE(0x12), WEAPON_FILE(0x13), WEAPON_FILE(0x5c), WEAPON_FILE(0x14), WEAPON_FILE(0x15) },     /* SPOON */
    { 0, WEAPON_FILE(0x13), WEAPON_FILE(0x13), WEAPON_FILE(0x5c), WEAPON_FILE(0x15), WEAPON_FILE(0x15) },     /* SPOON_BROKEN */
    { 0, WEAPON_FILE(0x16), WEAPON_FILE(0x17), WEAPON_FILE(0x5d), WEAPON_FILE(0x18), WEAPON_FILE(0x19) },     /* MID_MASHY */
    { 0, WEAPON_FILE(0x17), WEAPON_FILE(0x17), WEAPON_FILE(0x5d), WEAPON_FILE(0x19), WEAPON_FILE(0x19) },     /* MID_MASHY_BROKEN */
    { 0, WEAPON_FILE(0x1a), WEAPON_FILE(0x1b), WEAPON_FILE(0x5e), WEAPON_FILE(0x1c), WEAPON_FILE(0x1d) },     /* MASHY_IRON */
    { 0, WEAPON_FILE(0x1b), WEAPON_FILE(0x1b), WEAPON_FILE(0x5e), WEAPON_FILE(0x1d), WEAPON_FILE(0x1d) },     /* MASHY_IRON_BROKEN */
    { 0, WEAPON_FILE(0x1e), WEAPON_FILE(0x1f), WEAPON_FILE(0x5f), WEAPON_FILE(0x20), WEAPON_FILE(0x21) },     /* MASHY */
    { 0, WEAPON_FILE(0x1f), WEAPON_FILE(0x1f), WEAPON_FILE(0x5f), WEAPON_FILE(0x21), WEAPON_FILE(0x21) },     /* MASHY_BROKEN */
    { 0, WEAPON_FILE(0x22), WEAPON_FILE(0x23), WEAPON_FILE(0x60), WEAPON_FILE(0x24), WEAPON_FILE(0x25) },     /* SPADE_MASHY */
    { 0, WEAPON_FILE(0x23), WEAPON_FILE(0x23), WEAPON_FILE(0x60), WEAPON_FILE(0x25), WEAPON_FILE(0x25) },     /* SPADE_MASHY_BROKEN */
    { 0, WEAPON_FILE(0x26), WEAPON_FILE(0x27), WEAPON_FILE(0x61), WEAPON_FILE(0x28), WEAPON_FILE(0x29) },     /* MASHY_NIBLICK */
    { 0, WEAPON_FILE(0x27), WEAPON_FILE(0x27), WEAPON_FILE(0x61), WEAPON_FILE(0x29), WEAPON_FILE(0x29) },     /* MASHY_NIBLICK_BROKEN */
    { 0, WEAPON_FILE(0x2a), WEAPON_FILE(0x2b), WEAPON_FILE(0x62), WEAPON_FILE(0x2c), WEAPON_FILE(0x2d) },     /* PITCHER */
    { 0, WEAPON_FILE(0x2b), WEAPON_FILE(0x2b), WEAPON_FILE(0x62), WEAPON_FILE(0x2d), WEAPON_FILE(0x2d) },     /* PITCHER_BROKEN */
    { 0, WEAPON_FILE(0x2e), WEAPON_FILE(0x2f), WEAPON_FILE(0x63), WEAPON_FILE(0x30), WEAPON_FILE(0x31) },     /* NIBLICK */
    { 0, WEAPON_FILE(0x2f), WEAPON_FILE(0x2f), WEAPON_FILE(0x63), WEAPON_FILE(0x31), WEAPON_FILE(0x31) },     /* NIBLICK_BROKEN */
    { 0, WEAPON_FILE(0x32), WEAPON_FILE(0x33), WEAPON_FILE(0x64), WEAPON_FILE(0x34), WEAPON_FILE(0x35) },     /* PITCHING_WEDGE */
    { 0, WEAPON_FILE(0x33), WEAPON_FILE(0x33), WEAPON_FILE(0x64), WEAPON_FILE(0x35), WEAPON_FILE(0x35) },     /* PITCHING_WEDGE_BROKEN */
    { 0, WEAPON_FILE(0x36), WEAPON_FILE(0x37), WEAPON_FILE(0x65), WEAPON_FILE(0x38), WEAPON_FILE(0x39) },     /* SAND_WEDGE */
    { 0, WEAPON_FILE(0x37), WEAPON_FILE(0x37), WEAPON_FILE(0x65), WEAPON_FILE(0x39), WEAPON_FILE(0x39) },     /* SAND_WEDGE_BROKEN */
    { 0, WEAPON_FILE(0x3a), WEAPON_FILE(0x3b), WEAPON_FILE(0x66), WEAPON_FILE(0x3c), WEAPON_FILE(0x3d) },     /* PUTTER */
    { 0, WEAPON_FILE(0x3b), WEAPON_FILE(0x3b), WEAPON_FILE(0x66), WEAPON_FILE(0x3d), WEAPON_FILE(0x3d) },     /* PUTTER_BROKEN */
    { 0, WEAPON_FILE(0x04), 0, WEAPON_FILE(0x56), WEAPON_FILE(0x06), 0 },     /* WINE_BOTTLE */
    { 0, WEAPON_FILE(0x05), WEAPON_FILE(0x05), WEAPON_FILE(0x57), WEAPON_FILE(0x07), WEAPON_FILE(0x07) },     /* WINE_BOTTLE_BROKEN */
    { 0, WEAPON_FILE(0x44), 0, WEAPON_FILE(0x6a), WEAPON_FILE(0x45), 0 },     /* SCOOP */
    { 0, WEAPON_FILE(0x00), 0, WEAPON_FILE(0x54), WEAPON_FILE(0x01), 0 },     /* RUSTY_HATCHET */
    { 0, WEAPON_FILE(0x3e), 0, WEAPON_FILE(0x67), WEAPON_FILE(0x3f), 0 },     /* PICK_OF_DESPAIR */
    { 0, WEAPON_FILE(0x48), WEAPON_FILE(0x48), WEAPON_FILE(0x6c), WEAPON_FILE(0x49), WEAPON_FILE(0x49) },     /* STUN_GUN */
    { 0, WEAPON_FILE(0x46), WEAPON_FILE(0x46), WEAPON_FILE(0x6b), WEAPON_FILE(0x47), WEAPON_FILE(0x47) },     /* SPRAY */
    { 0, WEAPON_FILE(0x4a), 0, WEAPON_FILE(0x6d), WEAPON_FILE(0x4b), 0 },     /* CLUB */
    { 0, WEAPON_FILE(0x08), 0, WEAPON_FILE(0x58), WEAPON_FILE(0x09), 0 },     /* CHAIN_SAW */
};
static WeaponParam wp_param[WEAPON_MAX] = {
    { 0.0f, HAND_L_EMPTY, HAND_R_GUN, HAND_L_EMPTY, HAND_R_GUN, 1.0f },     /* HANDGUN */
    { 0.0f, HAND_L_EMPTY, HAND_R_GUN, HAND_L_EMPTY, HAND_R_GUN, 1.0f },     /* REVOLVER */
    { 1.75f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* IRON_PIPE */
    { 0.42f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 1.0f },     /* CUTTER_KNIFE */
    { 4.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.8f },     /* METAL_BAT */
    { 2.8f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.88f },     /* DRIVER */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* DRIVER_BROKEN */
    { 2.6f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.9f },     /* SPOON */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* SPOON_BROKEN */
    { 2.45f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.92f },     /* MID_MASHY */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* MID_MASHY_BROKEN */
    { 2.3f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.94f },     /* MASHY_IRON */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* MASHY_IRON_BROKEN */
    { 2.15f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.96f },     /* MASHY */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* MASHY_BROKEN */
    { 2.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.98f },     /* SPADE_MASHY */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* SPADE_MASHY_BROKEN */
    { 1.85f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* MASHY_NIBLICK */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* MASHY_NIBLICK_BROKEN */
    { 1.7f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.02f },     /* PITCHER */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* PITCHER_BROKEN */
    { 1.55f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.04f },     /* NIBLICK */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* NIBLICK_BROKEN */
    { 1.4f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.06f },     /* PITCHING_WEDGE */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* PITCHING_WEDGE_BROKEN */
    { 1.25f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.08f },     /* SAND_WEDGE */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* SAND_WEDGE_BROKEN */
    { 1.1f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.1f },     /* PUTTER */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* PUTTER_BROKEN */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 0.95f },     /* WINE_BOTTLE */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 0.8f },     /* WINE_BOTTLE_BROKEN */
    { 2.4f, HAND_L_WEAPON, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* SCOOP */
    { 3.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 1.0f },     /* RUSTY_HATCHET */
    { 6.0f, HAND_L_WEAPON, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 1.0f },     /* PICK_OF_DESPAIR */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 1.0f },     /* STUN_GUN */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_EMPTY, HAND_R_WEAPON, 1.0f },     /* SPRAY */
    { 0.0f, HAND_L_EMPTY, HAND_R_WEAPON, HAND_L_WEAPON, HAND_R_WEAPON, 0.9f },     /* CLUB */
    { 3.5f, HAND_L_WEAPON, HAND_R_CHAINSAW, HAND_L_WEAPON, HAND_R_CHAINSAW, 1.0f },     /* CHAIN_SAW */
};
static WeaponAttackKind attack_tbl[WEAPON_MAX] = {
    { BAK_PLAYER_HAND_GUN, BAK_PLAYER_HAND_GUN },     /* HANDGUN */
    { BAK_PLAYER_REVOLVER, BAK_PLAYER_REVOLVER },     /* REVOLVER */
    { BAK_PLAYER_PIPE, BAK_PLAYER_PIPE_ST },     /* IRON_PIPE */
    { BAK_PLAYER_CUTTER, BAK_PLAYER_CUTTER_ST },     /* CUTTER_KNIFE */
    { BAK_PLAYER_BAT, BAK_PLAYER_BAT_ST },     /* METAL_BAT */
    { BAK_PLAYER_DRIVER, BAK_PLAYER_DRIVER_ST },     /* DRIVER */
    { BAK_NOTHING, BAK_NOTHING },     /* DRIVER_BROKEN */
    { BAK_PLAYER_SPOON, BAK_PLAYER_SPOON_ST },     /* SPOON */
    { BAK_NOTHING, BAK_NOTHING },     /* SPOON_BROKEN */
    { BAK_PLAYER_MID_MASHY, BAK_PLAYER_MID_MASHY_ST },     /* MID_MASHY */
    { BAK_NOTHING, BAK_NOTHING },     /* MID_MASHY_BROKEN */
    { BAK_PLAYER_MASHY_IRON, BAK_PLAYER_MASHY_IRON_ST },     /* MASHY_IRON */
    { BAK_NOTHING, BAK_NOTHING },     /* MASHY_IRON_BROKEN */
    { BAK_PLAYER_MASHY, BAK_PLAYER_MASHY_ST },     /* MASHY */
    { BAK_NOTHING, BAK_NOTHING },     /* MASHY_BROKEN */
    { BAK_PLAYER_SPADE_MASHY, BAK_PLAYER_SPADE_MASHY_ST },     /* SPADE_MASHY */
    { BAK_NOTHING, BAK_NOTHING },     /* SPADE_MASHY_BROKEN */
    { BAK_PLAYER_MASHY_NIBLICK, BAK_PLAYER_MASHY_NIBLICK_ST },     /* MASHY_NIBLICK */
    { BAK_NOTHING, BAK_NOTHING },     /* MASHY_NIBLICK_BROKEN */
    { BAK_PLAYER_PITCHER, BAK_PLAYER_PITCHER_ST },     /* PITCHER */
    { BAK_NOTHING, BAK_NOTHING },     /* PITCHER_BROKEN */
    { BAK_PLAYER_NIBLICK, BAK_PLAYER_NIBLICK_ST },     /* NIBLICK */
    { BAK_NOTHING, BAK_NOTHING },     /* NIBLICK_BROKEN */
    { BAK_PLAYER_PITCHING_WEDGE, BAK_PLAYER_PITCHING_WEDGE_ST },     /* PITCHING_WEDGE */
    { BAK_NOTHING, BAK_NOTHING },     /* PITCHING_WEDGE_BROKEN */
    { BAK_PLAYER_SAND_WEDGE, BAK_PLAYER_SAND_WEDGE_ST },     /* SAND_WEDGE */
    { BAK_NOTHING, BAK_NOTHING },     /* SAND_WEDGE_BROKEN */
    { BAK_PLAYER_PUTTER, BAK_PLAYER_PUTTER_ST },     /* PUTTER */
    { BAK_NOTHING, BAK_NOTHING },     /* PUTTER_BROKEN */
    { BAK_PLAYER_BOTTLE, BAK_PLAYER_BOTTLE },     /* WINE_BOTTLE */
    { BAK_PLAYER_BROKEN_BOTTLE, BAK_PLAYER_BROKEN_BOTTLE },     /* WINE_BOTTLE_BROKEN */
    { BAK_PLAYER_SCOOP, BAK_PLAYER_SCOOP_ST },     /* SCOOP */
    { BAK_PLAYER_HATCHET, BAK_PLAYER_HATCHET_ST },     /* RUSTY_HATCHET */
    { BAK_PLAYER_PICK, BAK_PLAYER_PICK_ST },     /* PICK_OF_DESPAIR */
    { BAK_PLAYER_STUNGUN, BAK_PLAYER_STUNGUN },     /* STUN_GUN */
    { BAK_PLAYER_SPRAY, BAK_PLAYER_SPRAY },     /* SPRAY */
    { BAK_PLAYER_WOOD_STICK, BAK_PLAYER_WOOD_STICK },     /* CLUB */
    { BAK_PLAYER_CHAINSAW, BAK_PLAYER_CHAINSAW_ST },     /* CHAIN_SAW */
};
#define JUMP(weapon) { PLAYER_ANIME_JUMP_LEFT##weapon, PLAYER_ANIME_JUMP_RIGHT##weapon }
static WeaponSidestep sidestep_anim[WEAPON_MAX] = {
    JUMP(_GUN), JUMP(_GUN), JUMP(), JUMP(_CUTTER), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(),
    JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(),
    JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(), JUMP(_CUTTER),
    JUMP(_CUTTER), JUMP(_SCOOP), JUMP(_CUTTER), JUMP(_PICK), JUMP(_CUTTER), JUMP(_CUTTER), JUMP(), JUMP(_CHAIN),
};

/* "Damn, it's broken..." and, for the bottle, "It's broken..." */
static sfWork break_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_ITEM }, { MCD_MSG_SUBTITLES }, { 62 }, { MCD_GO_END }, { MCD_LIST_END } };
static _EventDriver break_event = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)break_msg } };
static sfWork bottle_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_ITEM }, { MCD_MSG_SUBTITLES }, { 148 }, { MCD_GO_END }, { MCD_LIST_END } };
static _EventDriver bottle_event = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)bottle_msg } };

static BattleHit *wp_hit;                       /* &weapon_hit while the weapon can hit, or 0 */
static sfCldObject fn_cld_obj;                  /* the box that the finishing attack hits with */
static int gun_fire_stat;                       /* how many frames of the muzzle flash have been drawn */
static float multiattack_count;                 /* the chainsaw: seconds until it can hit again */
static sfCldObject sp_cld_obj;                  /* the line of a shot, or the ball of the spray and the stun gun */
static float hit_delay_counter;                 /* counted down, but nothing sets it */
static int attack_type;                         /* not 0: the weapon could hit in this frame, or has hit already. Its values mean nothing else */
static sfCldObject *sp_cld;                     /* &sp_cld_obj, or 0 */
static sgVec4 gun_fire_pos;                     /* the muzzle at the moment of the shot */
static BattleHit weapon_hit;
static unsigned int attack_id = 0;              /* the number of this attack; see PlayerWeaponHitClear */
static unsigned int last_attack = 0;            /* the number of the last attack that hit an enemy. Equal to attack_id: this one has hit already */

static void weapon_set(int player_type, int weapon);

/* The weapon wears by one hit. If it breaks, he holds the broken one from now on, lowers it and says so. Of the weapons only the golf clubs and
   the wine bottle wear (broken_items in game_item.c). */
// XBOX 0x00143340 PC 0x005450e0
static void weapon_reduce(GameItem kind)
{
    _PLAYER_WORK *p = PLAYER_NOW;

    miscItemmenuDecreaseDurability(kind);
    if (PlayerWeaponDurabilityCheck(kind)) {
        if (kind == ITEM_WINE_BOTTLE) {
            PlayerWeaponRelease(PLAYER_HENRY);
            p->weapon_kind = ITEM_WINE_BOTTLE_BROKEN;
            weapon_set(PLAYER_HENRY, ITEM_WINE_BOTTLE_BROKEN);
            PlayerSESetBattleGeneral(PLAYER_SE_BOTTLE_BREAKS, p);
            EventDriverWakeUpEventText(&bottle_event, 0);
        } else {
            PlayerWeaponRelease(PLAYER_HENRY);
            weapon_set(PLAYER_HENRY, kind);
            PlayerSESetBattleGeneral(PLAYER_SE_WEAPON_BREAKS, p);
            EventDriverWakeUpEventText(&break_event, 0);
        }
        player_battle_work.cancel = 1;          /* he lowers it with PlayerBattleGeneralStopNoCancel */
        playerw[0].battle_stat = PB_STAT_STOP;
    }
}

static float get_start_time(int weapon, int num)
{
    int wp_num = WEAPON_NUM(weapon);
    if (wp_num >= 0) return wp_time_tbl[wp_num][num].start;
    return 0.0f;
}

// XBOX 0x00141d40 PC 0x005439e0
float PlayerWeaponGetStartTime(int weapon, int num) { return get_start_time(weapon, num); }

static float get_end_time(int weapon, int num)
{
    int wp_num = WEAPON_NUM(weapon);
    if (wp_num >= 0) return wp_time_tbl[wp_num][num].end;
    return 0.0f;
}

// XBOX 0x00141d80 PC 0x00543a10
float PlayerWeaponGetEndTime(int weapon, int num) { return get_end_time(weapon, num); }

static float get_cancel_time(int weapon, int num)
{
    int wp_num = WEAPON_NUM(weapon);
    if (wp_num >= 0) return wp_time_tbl[wp_num][num].cancel;
    return 0.0f;
}

// XBOX 0x00141dc0 PC 0x00543a40
float PlayerWeaponGetCancelTime(int weapon, int num) { return get_cancel_time(weapon, num); }

/* Returns 1 if the weapon cannot hit any more in this motion.
   In this function and the next two, `a` stretches the time when the motion runs slower. But ftime is a place in the motion and already goes
   slower with it, so at anim_speed 0.75 the moment comes a third later in the motion than the table says. PlayerWeaponAttack takes the times as
   they are. */
// XBOX 0x00141e00 PC 0x00543a70
int PlayerWeaponAfterHitTime(_PLAYER_WORK *p, int num)
{
    float ftime;
    float a;

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (p->anim_speed > 0.0f) a = 1.0f / p->anim_speed;
    else a = 1.0f;
    if (ftime > get_end_time(p->weapon_kind, num) * a) return 1;
    return 0;
}

/* Returns 1 if something else may follow the attack: another one, walking, a jump. */
// XBOX 0x00141e80 PC 0x00543af0
int PlayerWeaponAfterCancelTime(_PLAYER_WORK *p, int num)
{
    float ftime;
    float ctime;
    float a;

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (p->anim_speed > 0.0f) a = 1.0f / p->anim_speed;
    else a = 1.0f;
    ctime = get_cancel_time(p->weapon_kind, num) * a;
    if (ctime > 0.0f) {
        if (ftime > ctime) return 1;
        return 0;
    }
    if (PlayerAnimeOverByRatio(p, 0.8f)) return 1;
    return 0;
}

/* Returns 1 if the time when the weapon can hit has begun, also when it is over already. */
// XBOX 0x00141f20 PC 0x00543ba0
int PlayerWeaponIsHitStart(_PLAYER_WORK *p, int num)
{
    float ftime;
    float ctime;
    float a;

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (p->anim_speed > 0.0f) a = 1.0f / p->anim_speed;
    else a = 1.0f;
    ctime = get_start_time(p->weapon_kind, num) * a;
    if (ctime > 0.0f) {
        if (ftime > ctime) return 1;
        return 0;
    }
    if (PlayerAnimeOverByRatio(p, 0.1f)) return 1;
    return 0;
}

static __inline float get_sestart_time(int weapon, int num)
{
    int wp_num = WEAPON_NUM(weapon);
    if (wp_num >= 0) return wp_time_tbl[wp_num][num].se;
    return 0.0f;
}

/* Returns the motion for a jump to a side with this weapon. num: SIDESTEP_... */
// XBOX 0x00141fc0 PC 0x00543c50
int PlayerWeaponGetSidestepAnim(int num)
{
    int wp_num = WEAPON_NUM(playerw[0].weapon_kind);
    if (num == SIDESTEP_LEFT) return sidestep_anim[wp_num].left;
    return sidestep_anim[wp_num].right;
}

static __inline BattleAttackKind get_battle_attack_kind(int mode)
{
    int wp_num = WEAPON_NUM(playerw[0].weapon_kind);
    if (mode != WEAPON_MODE_NORMAL) return attack_tbl[wp_num].strong;
    return attack_tbl[wp_num].normal;
}

/* From now on the weapon can hit. cld: the shape it hits with; mode: WEAPON_MODE_... The hit pushes the enemy in the direction from a point 50 cm
   behind his feet and 1 m above them to the hand with the weapon. */
// XBOX 0x00141fe0 PC 0x00543c70
static void PlayerWeaponHitEntry(int mode, sfCldObject *cld)
{
    float shk;
    sgVec4 dir;
    sgVec4 pos_ct;
    sgVec4 pos_p;
    sgBone *bone;

    wp_hit = &weapon_hit;
    if (playerw[0].weapon_kind == ITEM_HANDGUN && player_battle_work.bullet == ITEM_SILVER_BULLET) {
        BattleHitConstruct(wp_hit, cld, BAK_PLAYER_SILVER_BULLET);
        wp_hit->flags = 0;
    } else {
        BattleHitConstruct(wp_hit, cld, get_battle_attack_kind(mode));
        wp_hit->flags = 0;
    }

    if (player_battle_work.cancel_count == 2) { /* the third attack of a combo pushes harder */
        shk = BattleHitGetShock(wp_hit);
        shk *= 1.2f;
        if (shk > 180.0f) shk = 180.0f;
        BattleHitSetShock(wp_hit, shk);
    }
    BattleHitSetOn(wp_hit);
    if (playerw[0].str != 1.0f) BattleHitSetDamage(wp_hit, BattleHitGetDamage(wp_hit) * playerw[0].str);

    bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
    sgBoneGetAbsTrans(bone, pos_p);
    sgVectorCopy(pos_ct, playerw[0].v_pos);
    pos_ct[0] += METER(0.5f) * sgMathSinF(playerw[0].v_rot[1] + RAD(180.0f));
    pos_ct[1] -= METER(1.0f);
    pos_ct[2] += METER(0.5f) * sgMathCosF(playerw[0].v_rot[1] + RAD(180.0f));
    sgVectorSub(dir, pos_p, pos_ct);
    sgVector3Normalize(dir, dir);
    BattleHitSetDirection(wp_hit, dir);
    BattleHitSetOrigin(wp_hit, &playerw[0]);
}

/* The same for the finishing attack, which pushes straight down. */
// XBOX 0x001421c0 PC 0x00543e70
static void PlayerWeaponHitEntryFinish(sfCldObject *cld)
{
    sgVec4 dir;

    wp_hit = &weapon_hit;
    if (playerw[0].weapon_kind == ITEM_SCOOP) BattleHitConstruct(wp_hit, cld, BAK_PLAYER_SCOOP_FINISH);
    else if (playerw[0].weapon_kind == ITEM_PICK_OF_DESPAIR) BattleHitConstruct(wp_hit, cld, BAK_PLAYER_PICK_FINISH);
    else if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) BattleHitConstruct(wp_hit, cld, BAK_PLAYER_CHAINSAW_FINISH);
    else BattleHitConstruct(wp_hit, cld, BAK_PLAYER_FINISH);
    wp_hit->flags = 0;
    BattleHitSetOn(wp_hit);

    dir[0] = 0.0f;
    dir[1] = 1.0f;
    dir[2] = 0.0f;
    dir[3] = 0.0f;
    BattleHitSetDirection(wp_hit, dir);
    BattleHitSetOrigin(wp_hit, &playerw[0]);
}

/* Turns the direction in which the hit pushes after his hand, in every frame. */
// XBOX 0x00142260 PC 0x00543f10
static void PlayerWeaponHitEntryUpdate(void)
{
    if (wp_hit) {
        sgVec4 dir;
        sgBone *bone;
        sgVec4 pos_ct;
        sgVec4 pos_p;

        bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
        sgBoneGetAbsTrans(bone, pos_p);
        sgVectorCopy(pos_ct, playerw[0].v_pos);
        pos_ct[0] += METER(0.5f) * sgMathSinF(playerw[0].v_rot[1] + RAD(180.0f));
        pos_ct[1] -= METER(1.0f);
        pos_ct[2] += METER(0.5f) * sgMathCosF(playerw[0].v_rot[1] + RAD(180.0f));
        sgVectorSub(dir, pos_p, pos_ct);
        sgVector3Normalize(dir, dir);
        BattleHitSetDirection(wp_hit, dir);
    }
}

static __inline void PlayerWeaponRemoveHitEntry(void)
{
    if (wp_hit) {
        BattleHitDestruct(wp_hit);
        wp_hit = 0;
    }
}

/* From now on the weapon hurts nobody. */
// XBOX 0x00142360 PC 0x00544020
void PlayerWeaponRemoveCldEntry(_PLAYER_WORK *p)
{
    if (p->cld_entry) PlayerWeaponRemoveHitEntry();
    p->cld_entry = 0;
}

/* Puts a weapon into his hand: the model, the shape it hits with, and the hands that fit. ITEM_EMPTY: none; then no motion of a
   fight may be set, because they are looked up by the weapon (player_anime_proc.c). The old one must be taken away first (PlayerWeaponRelease). */
// XBOX 0x00143040 PC 0x00544df0
static void weapon_set(int player_type, int weapon)
{
    _PLAYER_WORK *p = &playerw[player_type];
    sgBone *pl_bone;

    p->weapon_kind = weapon;
    if (weapon == ITEM_EMPTY) {
        PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_EMPTY);
        return;
    }

    p->wp_chr = &p->weapon_chr;
    if (!PlayerWeaponDurabilityCheck(weapon)) {
        int wp_num = WEAPON_NUM(weapon);
        sfCharacterConstruct(p->wp_chr, sfFileArcGetAddress(wp_table[wp_num].model), sfFileArcGetAddress(wp_table[wp_num].tex));
        sfCharacterSetShadowModel(p->wp_chr, sfFileArcGetAddress(wp_table[wp_num].shadow));
        GameObjEntryCharacter(p->wp_obj, p->wp_chr);
    } else {
        int wp_num = WEAPON_NUM(weapon);
        sfCharacterConstruct(p->wp_chr, sfFileArcGetAddress(wp_table[wp_num].model_b), sfFileArcGetAddress(wp_table[wp_num].tex));
        sfCharacterSetShadowModel(p->wp_chr, sfFileArcGetAddress(wp_table[wp_num].shadow_b));
        GameObjEntryCharacter(p->wp_obj, p->wp_chr);
    }

    pl_bone = &p->wp_chr->root;
    sgBoneSetParent(pl_bone, sfCharacterBone(p->obj, PLAYER_BONE_WEAPON));

    /* the shape it hits with: the box that comes with the model */
    p->wp_cld = &p->weapon_cld;
    sfCldObjectConstruct(p->wp_cld);
    sfCharacterCldObjectCreate(p->wp_chr, p->wp_cld);
    if (p->weapon_kind >= ITEM_IRON_PIPE && p->weapon_kind != ITEM_SPRAY && p->weapon_kind != ITEM_STUN_GUN) PlWeaponAdjustHit(p->wp_cld, weapon);
    if (GameGetGameLevel() <= ACTION_LEVEL_EASY) {      /* in an easy game half as big again */
        if ((weapon >= ITEM_IRON_PIPE && weapon <= ITEM_PICK_OF_DESPAIR) || weapon == ITEM_CLUB || weapon == ITEM_CHAIN_SAW) {
            if (p->wp_cld->n_parts) {
                sfCldPart *cld_part = sfCldObjectPart(p->wp_cld, 0);
                if (sfCldPartType(cld_part) == SF_CLD_TYPE_OBB) {
                    sfCldBody *body = sfCldPartLocalBody(cld_part);

                    body->obb.half_w[0] *= 1.5f;
                    body->obb.half_w[1] *= 1.5f;
                    body->obb.half_w[2] *= 1.5f;
                    body->obb.half_w[3] = 1.0f;
                }
            }
        }
    }

    /* the spray and the stun gun hit with a ball, the guns with a line */
    if (weapon == ITEM_SPRAY || weapon == ITEM_STUN_GUN) {
        sfCldPart *cld_part;

        sfCldObjectConstruct(&sp_cld_obj);
        sfCldObjectSetNParts(&sp_cld_obj, 1);
        cld_part = sfCldObjectPart(&sp_cld_obj, 0);
        if (cld_part) {
            sp_cld = &sp_cld_obj;
            sfCldPartSetType(cld_part, SF_CLD_TYPE_SPHERE);
            sfCldPartSetKind(cld_part, CLD_KIND_PLAYER_WEAPON);
            sfCldObjectUpdate(sp_cld);
        } else {
            sp_cld = 0;
            sfCldObjectDestruct(&sp_cld_obj);
        }
    } else if (weapon == ITEM_HANDGUN || weapon == ITEM_REVOLVER) {
        sfCldPart *cld_part;

        sfCldObjectConstruct(&sp_cld_obj);
        sfCldObjectSetNParts(&sp_cld_obj, 1);
        cld_part = sfCldObjectPart(&sp_cld_obj, 0);
        if (cld_part) {
            sp_cld = &sp_cld_obj;
            sfCldPartSetType(cld_part, SF_CLD_TYPE_LINE);
            sfCldPartSetKind(cld_part, CLD_KIND_PLAYER_WEAPON);
            sfCldObjectUpdate(sp_cld);
        } else {
            sp_cld = 0;
            sfCldObjectDestruct(&sp_cld_obj);
        }
    }

    PlayerEquipHandModelSet(PLAYER_HENRY, HAND_MODEL_WEAPON);
    p->wp_last = weapon;
}

// XBOX 0x00143330 PC 0x005450d0
void PlayerWeaponSet(int player_type, int weapon) { weapon_set(player_type, weapon); }

/* Makes the box of the finishing attack; PlayerWeaponAttackFinish gives it its place and size. */
// XBOX 0x001423a0 PC 0x00544060
void PlayerWeaponSetFinishCld(void)
{
    sfCldPart *cld_part;

    sfCldObjectConstruct(&fn_cld_obj);
    sfCldObjectSetNParts(&fn_cld_obj, 1);
    cld_part = sfCldObjectPart(&fn_cld_obj, 0);
    sfCldPartSetType(cld_part, SF_CLD_TYPE_AABB);
    sfCldPartSetKind(cld_part, CLD_KIND_PLAYER_WEAPON);
    sfCldObjectUpdate(&fn_cld_obj);
}

/* Takes the weapon out of his hand. weapon_kind stays as it is, so the caller can put the same one back later. */
// XBOX 0x001423f0 PC 0x005440b0
void PlayerWeaponRelease(int player_type)
{
    _PLAYER_WORK *p = &playerw[player_type];

    PlayerWeaponRemoveCldEntry(p);
    if (p->weapon_kind == ITEM_SPRAY || p->weapon_kind == ITEM_STUN_GUN || p->weapon_kind == ITEM_HANDGUN || p->weapon_kind == ITEM_REVOLVER) {
        if (sp_cld) {
            sfCldObjectDestruct(&sp_cld_obj);
            sp_cld = 0;
        }
    }
    if (p->weapon_kind != ITEM_EMPTY) {
        GameObjEntryCharacter(p->wp_obj, 0);
        sfCldObjectDestruct(p->wp_cld);
        sfCharacterDestruct(p->wp_chr);
    }
    p->wp_chr = 0;
}

// XBOX 0x001424a0 PC 0x00544160
void PlayerWeaponReleaseFinishCld(void) { sfCldObjectDestruct(&fn_cld_obj); }

/* Called in every frame before the attack. As long as attack_type was set in the last frame, it is still the same attack; otherwise the next one
   gets a new number. */
// XBOX 0x001424b0 PC 0x00544170
void PlayerWeaponHitClear(void)
{
    if (attack_type == 0) attack_id++;
    attack_type = 0;
}

/* which weapons slow down alike. The hatchet, the stun gun, the spray and the two guns do not slow down */
#define REDUCE_NONE     0
#define REDUCE_SWUNG    1
#define REDUCE_CHAINSAW 2
#define REDUCE_PICK     3

/* The weapon has hit an enemy: the motion slows down for a few frames, as if it met resistance. */
// XBOX 0x001424d0 PC 0x00544190
static void set_hit_reduce(void)
{
    if (wp_hit) {
        int f = REDUCE_NONE;

        if (playerw[0].weapon_kind == ITEM_IRON_PIPE) f = REDUCE_SWUNG;
        else if (playerw[0].weapon_kind >= ITEM_METAL_BAT && playerw[0].weapon_kind <= ITEM_SCOOP) f = REDUCE_SWUNG;
        else if (playerw[0].weapon_kind == ITEM_CLUB) f = REDUCE_SWUNG;
        else if (playerw[0].weapon_kind == ITEM_CUTTER_KNIFE) f = REDUCE_SWUNG;
        else if (playerw[0].weapon_kind == ITEM_CHAIN_SAW) f = REDUCE_CHAINSAW;
        else if (playerw[0].weapon_kind == ITEM_PICK_OF_DESPAIR) f = REDUCE_PICK;

        if (f == REDUCE_SWUNG) {
            if (playerw[0].battle_stat == PB_STAT_STRONG_ATTACK) playerw[0].hit_reduce = 4.0f;
            else playerw[0].hit_reduce = 3.0f;
        } else if (f == REDUCE_CHAINSAW) {
            playerw[0].hit_reduce = 6.0f;
        } else if (f == REDUCE_PICK) {
            if (playerw[0].battle_stat == PB_STAT_STRONG_ATTACK) playerw[0].hit_reduce = 10.0f;
            else playerw[0].hit_reduce = 3.0f;
        }
    }
}

/* Looks for the corner of a box that is farthest from pos and returns the point that lies 0.6 of the way there. In an easy game 0.4, because there
   the boxes of weapons are half as big again. */
// XBOX 0x00142550 PC 0x00544200
static float *obb_vertex(sgOBB *obb, float *pos)
{
    int i;
    sgVec4 tmp;
    sgVec4 v0;
    sgVec4 s;
    float *p;
    float vert[32];
    float max_dist;
    static sgVec4 max_vec;

    sgVector3Copy(tmp, obb->half_w);
    sgVector3Neg(v0, tmp);
    sgVector3Scale(s, tmp, 2.0f);
    p = vert;
    max_dist = 0.0f;
    sgVectorCopy(max_vec, sg_vector_zero);
    for (i = 0; i < 8; p += 4, i++) {
        sgVec4 v;
        sgVec4 sb;
        float dist;

        sgVectorCopy(v, sg_vector_unit_w);
        if (i & 1) v[0] = s[0];
        if (i & 2) v[1] = s[1];
        if (i & 4) v[2] = s[2];
        sgVectorAdd(p, v0, v);
        sgMatrixRotTransVector3(p, obb->mat, p);
        sgVector3Sub(sb, p, pos);
        dist = sgMathSqrtF(sb[0] * sb[0] + sb[1] * sb[1] + sb[2] * sb[2]);
        if (dist > max_dist) {
            max_dist = dist;
            sgVectorCopy(max_vec, p);
        }
    }

    {
        sgVec4 nom;
        float len;

        sgVector3Sub(nom, max_vec, pos);
        len = sgVector3NormalizeLen(nom, nom);
        if (GameGetGameLevel() <= ACTION_LEVEL_EASY) sgVector3Scale(nom, nom, 0.4f * len);
        else sgVector3Scale(nom, nom, 0.6f * len);
        sgVector3Add(max_vec, pos, nom);
    }
    return max_vec;
}

/* One frame of an attack with any weapon but a gun. mode: WEAPON_MODE_...

   With most weapons a normal attack hurts nobody any more once it has hit an enemy. A strong attack goes on and can hit others, and so can any
   attack with the pick, the chainsaw, the spray or the stun gun. The chainsaw hits again every 0.2 seconds.

   Returns how many things that can be hurt the weapon touches; nobody asks for it. */

// XBOX 0x001433c0 PC 0x00545160
int PlayerWeaponAttack(int player_type, int mode)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int hit;
    float ftime;

    sfCldObjectUpdate(p->wp_cld);

    {                                           /* a wall between him and his right hand: he is pushed back, 3 m per second */
        sgVec4 hand_pos;
        sgBone *bone;
        sgLine line;
        sgPolygon *pol;

        bone = sfCharacterBone(p->obj, PLAYER_BONE_HAND_R);
        sgBoneGetAbsTrans(bone, hand_pos);
        sgVectorCopy(line.start, p->v_pos);
        sgVectorCopy(line.end, hand_pos);
        line.start[1] = line.end[1];
        pol = sfMaphitHybTestLineFrontHit(&line);
        if (pol) {
            sfMaphitMaterialType mtr = sfMaphitPolygonMaterial(pol);

            if (mtr != MH_MATERIAL_MUON) {
                sgVec4 push_vec;

                push_vec[0] = p->v_pos[0] - hand_pos[0];
                push_vec[1] = 0.0f;
                push_vec[2] = p->v_pos[2] - hand_pos[2];
                push_vec[3] = 0.0f;
                sgVector3Normalize(push_vec, push_vec);
                sgVector3Scale(push_vec, push_vec, METER(3.0f) * sfSysEnvSPF());
                PlayerUIMoveByPush(push_vec);
            }
        }
    }

    /* its sound; outside the time in which it can hit there is nothing more to do */
    if (p->weapon_kind == ITEM_CUTTER_KNIFE || p->weapon_kind == ITEM_WINE_BOTTLE || p->weapon_kind == ITEM_WINE_BOTTLE_BROKEN) {
        ftime = PlayerBattleCutterGetTime();
    } else {
        ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    }
    if (mode == WEAPON_MODE_NORMAL) {
        switch (p->target_mode) {
        case TARGET_MODE_HIGH:
        default:
            if (ftime > get_sestart_time(p->weapon_kind, ATTACK_NORMAL) && ftime < get_sestart_time(p->weapon_kind, ATTACK_NORMAL) + 0.1f) {
                PlayerSESetWeapon(WEAPON_SE_NORMAL, p);
            }
            if (ftime < get_start_time(p->weapon_kind, ATTACK_NORMAL) || ftime > get_end_time(p->weapon_kind, ATTACK_NORMAL)) {
                PlayerWeaponRemoveCldEntry(p);
                return 0;
            }
            break;
        case TARGET_MODE_LOW:
            if (ftime > get_sestart_time(p->weapon_kind, ATTACK_LOW) && ftime < get_sestart_time(p->weapon_kind, ATTACK_LOW) + 0.1f) {
                PlayerSESetWeapon(WEAPON_SE_NORMAL, p);
            }
            if (ftime < get_start_time(p->weapon_kind, ATTACK_LOW) || ftime > get_end_time(p->weapon_kind, ATTACK_LOW)) {
                PlayerWeaponRemoveCldEntry(p);
                return 0;
            }
            break;
        }
    } else {
        if (ftime > get_sestart_time(p->weapon_kind, ATTACK_STRONG)) PlayerSESetWeapon(WEAPON_SE_STRONG, p);
        if (ftime < get_start_time(p->weapon_kind, ATTACK_STRONG) || ftime > get_end_time(p->weapon_kind, ATTACK_STRONG)) {
            PlayerWeaponRemoveCldEntry(p);
            return 0;
        }
    }

    /* does the weapon touch a wall? Then a sound and the pad; walls of flesh in the stage PAST_HOME bleed, once in four frames */
    if (p->weapon_kind != ITEM_HANDGUN && p->weapon_kind != ITEM_REVOLVER && p->weapon_kind != ITEM_SPRAY && p->weapon_kind != ITEM_STUN_GUN) {
        sgVec4 kp_pos;
        sgBone *bone;
        sfCldPart *cld_part;

        bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
        sgBoneGetAbsTrans(bone, kp_pos);
        cld_part = sfCldObjectPart(p->wp_cld, 0);
        if (cld_part) {
            if (sfCldPartType(cld_part) == SF_CLD_TYPE_OBB) {
                sfCldBody *body = sfCldPartWorldBody(cld_part);
                float *max_vert = obb_vertex(&body->obb, kp_pos);

                {                               /* a block of its own, as the PC program's bytes show; the Xbox's do not need it */
                    sgLine line;
                    sgPolygon *pol;

                    sgVectorCopy(line.start, kp_pos);
                    sgVectorCopy(line.end, max_vert);
                    pol = sfMaphitHybTestLineFrontHit(&line);
                    if (pol) {
                        sfMaphitMaterialType mtr = sfMaphitPolygonMaterial(pol);

                        if (attack_id != last_attack) PlayerSESetWall(mtr, p);
                        GamePadVibKindSet(PAD_VIB_TOUCH);
                        if (gamew.stage == GAME_STAGE_PAST_HOME && (step_counter & 3) == 0) {
                            if (mtr == MH_MATERIAL_NIKU) {
                                sgPlane plane;
                                sgVec4 tmp;
                                int res;

                                sgPolygonGetPlane(pol, &plane);
                                res = sgLineIntersectPlane(&line, &plane, tmp);
                                if (res) HitBloodSplash_SetSplash(tmp, plane.abcd, sg_vector_zero, 400.0f);
                            }
                        }
                    }
                }
            }
        }
    }
    if (p->wp_cld) {
        int vib_hit = sfCldTestObjectByKindAND(p->wp_cld, CLD_KIND_ENEMY_TARGET);

        if (vib_hit) GamePadVibKindSet(PAD_VIB_TOUCH);
    }

    /* it has hit an enemy already */
    if (mode == WEAPON_MODE_NORMAL) {
        if (p->weapon_kind != ITEM_CHAIN_SAW && p->weapon_kind != ITEM_SPRAY && p->weapon_kind != ITEM_STUN_GUN
            && p->weapon_kind != ITEM_PICK_OF_DESPAIR) {
            if (last_attack == attack_id) {
                attack_type = 1;
                PlayerWeaponRemoveCldEntry(p);
                return 0;
            }
        }
    }
    if (p->weapon_kind == ITEM_CHAIN_SAW) {     /* after each hit a pause; then it hits again */
        if (wp_hit && BattleHitGetResult(wp_hit)) {
            BattleHitClearResult(wp_hit);
            set_hit_reduce();
            multiattack_count = 0.2f;
        }
        if (multiattack_count > 0.0f) {
            multiattack_count -= sfSysEnvSPF();
            if (multiattack_count < 0.0f) multiattack_count = 0.0f;
            PlayerWeaponRemoveCldEntry(p);
            return 0;
        }
    }

    if (hit_delay_counter > 0.0f) hit_delay_counter -= sfSysEnvSPF();
    if (hit_delay_counter < 0.0f) hit_delay_counter = 0.0f;

    /* Hangs the BattleHit on the weapon, if it is not there yet. The spray hits with a ball, 55 cm in radius and half a meter in
       front of his hand, the stun gun with one of 17.5 cm at the hand; both are half as big again in an easy game. */
    if (p->weapon_kind == ITEM_SPRAY || p->weapon_kind == ITEM_STUN_GUN) {
        sgBone *bone;
        sfCldBody *body;
        float mult;

        if (!sp_cld) return 0;
        bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
        body = sfCldPartWorldBody(sfCldObjectPart(sp_cld, 0));
        sgBoneGetAbsTrans(bone, body->sphere.center);
        if (GameGetGameLevel() <= ACTION_LEVEL_EASY) mult = 1.5f;
        else mult = 1.0f;
        if (p->weapon_kind == ITEM_SPRAY) {
            sgVec4 rot;
            sgVec4 mulrot;
            sgVec4 addpos;

            sgBoneGetAbsRot(bone, rot);
            sgQuatFromAxisAngle(mulrot, sg_vector_unit_z, RAD(45.0f));
            sgQuatMul(rot, rot, mulrot);
            sgQuatMulVector(addpos, rot, sg_vector_unit_x);
            sgVector3Normalize(addpos, addpos);
            sgVector3Scale(addpos, addpos, METER(0.5f) * mult);
            sgVector3Add(body->sphere.center, body->sphere.center, addpos);
            body->sphere.radius = 110.0f * mult;           /* 55 cm; METER(0.55f) has another last digit */
        } else {
            body->sphere.radius = METER(0.175f) * mult;
        }
        if (!p->cld_entry) {
            p->cld_entry = 1;
            PlayerWeaponHitEntry(WEAPON_MODE_NORMAL, sp_cld);
        }
        sfCldObjectUpdate(sp_cld);
        PlayerWeaponHitEntryUpdate();
        hit = sfCldTestObjectByKindAND(sp_cld, CLD_KIND_ENEMY_TARGET);
    } else {
        if (!p->cld_entry) {
            p->cld_entry = 1;
            if (p->battle_stat == PB_STAT_STRONG_ATTACK) PlayerWeaponHitEntry(WEAPON_MODE_STRONG, p->wp_cld);
            else PlayerWeaponHitEntry(WEAPON_MODE_NORMAL, p->wp_cld);
        }
        PlayerWeaponHitEntryUpdate();
        hit = sfCldTestObjectByKindAND(p->wp_cld, CLD_KIND_ENEMY_TARGET);
    }
    attack_type = 1;

    /* An enemy was hit in the last frame. The weapon wears only once in an attack. The chainsaw never gets in here, its result is taken above. */
    if (wp_hit && BattleHitGetResult(wp_hit)) {
        BattleHitClearResult(wp_hit);
        if (last_attack != attack_id) weapon_reduce(p->weapon_kind);
        last_attack = attack_id;
        if (p->weapon_kind == ITEM_CHAIN_SAW) multiattack_count = 0.2f;
        set_hit_reduce();
    }
    return hit;
}

/* One frame of a shot with the handgun or the revolver: the flash, the sound, and the line that hits. It goes 10 m toward the target, or without one
   straight on, up to the first wall of the map (things that move stop it only if no wall is behind them on these 10 m: BUG in
   sfMaphitHybTestLineFrontHit). What can be shot through stops it with a chance of 60%, asked anew in each frame of the shot. In scene 7 of the
   stage SPIRAL nothing stops it. Always returns 0. */
// XBOX 0x00142720 PC 0x00544470
int PlayerWeaponAttackGun(int player_type)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int hit = 0;
    sgBone *pl_bone;
    sgVec4 wp_pos;
    sgVec4 wp_rot;
    sgVec4 rot_x;                               /* the way of the shot, from the gun */
    sgLine line;
    float ftime;

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (ftime > get_sestart_time(p->weapon_kind, ATTACK_NORMAL)) PlayerSESetWeapon(WEAPON_SE_NORMAL, p);
    if (ftime < get_start_time(p->weapon_kind, ATTACK_NORMAL) || ftime > get_end_time(p->weapon_kind, ATTACK_NORMAL)) {
        gun_fire_stat = 0;
        PlayerWeaponRemoveCldEntry(p);
        return 0;
    }
    if (last_attack == attack_id) {             /* the shot has hit already */
        attack_type = 1;
        PlayerWeaponRemoveCldEntry(p);
        return 0;
    }

    pl_bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
    sgBoneGetAbsTrans(pl_bone, wp_pos);
    sgBoneGetAbsRot(pl_bone, wp_rot);
    if (p->target) {
        EnemyObjGetTargetPos(p->target, rot_x);
        sgVectorSub(rot_x, rot_x, wp_pos);
        sgVector3Normalize(rot_x, rot_x);
        sgVector3Scale(rot_x, rot_x, METER(10.0f));
    } else {
        sgQuatMulVector(rot_x, wp_rot, sg_vector_unit_x);
        sgVector3Normalize(rot_x, rot_x);
        sgVector3Scale(rot_x, rot_x, METER(10.0f));
    }
    sgVectorCopy(line.start, wp_pos);
    sgVectorAdd(line.end, wp_pos, rot_x);

    if (gun_fire_stat < 3) {                    /* the flash, for three frames, where the muzzle was in the first of them */
        if (gun_fire_stat == 0) {
            sgMat4 m;
            sgVec4 lc;                          /* the muzzle, in the gun's own space */

            sgBoneGetAbsMatrix(sgAnimeRoot(sfCharacterAnime(p->wp_chr)), m);
            if (p->weapon_kind == ITEM_REVOLVER) {
                lc[0] = 84.0f;
                lc[2] = 0.0f;                   /* the PC version leaves this line out: a mistake that puts the flash beside the muzzle */
            } else {
                lc[0] = 64.0f;
                lc[2] = 12.0f;
            }
            lc[1] = 0.0f;
            lc[3] = 1.0f;
            sgMatrixRotTransVector3(gun_fire_pos, m, lc);
        }
        PlayerGunEffectDraw(gun_fire_pos, gun_fire_stat, 0x30);
        gun_fire_stat++;
    }

    if (gamew.stage != GAME_STAGE_SPIRAL || gamew.scene != SCENE_ST07_WALL_MEN) {
        sgLine tline;

        sfMaphitCutLineWithSpec(&tline, &line, 0.6f);
        sgVectorCopy(line.end, tline.end);
    }
    {
        sfCldBody *body;

        if (!sp_cld) return 0;
        body = sfCldPartWorldBody(sfCldObjectPart(sp_cld, 0));
        sgVectorCopy(body->line.start, line.start);
        sgVectorCopy(body->line.end, line.end);
    }
    if (!p->cld_entry) {
        p->cld_entry = 1;
        PlayerWeaponHitEntry(WEAPON_MODE_NORMAL, sp_cld);
    }
    sfCldObjectUpdate(sp_cld);
    PlayerWeaponHitEntryUpdate();
    BattleHitSetOriginPoint(wp_hit, line.start);
    if (p->weapon_kind == ITEM_HANDGUN && player_battle_work.bullet == ITEM_SILVER_BULLET) attack_type = 1;
    else attack_type = 1;                       /* the same */
    if (wp_hit) {
        if (BattleHitGetResult(wp_hit)) last_attack = attack_id;
        BattleHitClearResult(wp_hit);
    }
    return hit;
}

/* One frame of the finishing attack at an enemy on the floor. Before the hit, with the three heavy weapons, he is pushed back until he stands
   50 cm from it. Then a box of 30 by 30 by 60 cm hits: at the target if he has one within 1.2 m, otherwise where his weapon or his right foot is.
   Returns how many things that can be hurt the box touches; nobody asks for it. */
// XBOX 0x00142ae0 PC 0x005448c0
int PlayerWeaponAttackFinish(int player_type)
{
    _PLAYER_WORK *p = &playerw[player_type];
    int hit;
    float ftime;
    float start_time;

    ftime = sgAnimeCurrentFloatFrame(p->anim_frame) * sfSysEnvSPF();
    if (p->weapon_kind == ITEM_SCOOP) start_time = 0.9f;
    else if (p->weapon_kind == ITEM_PICK_OF_DESPAIR) start_time = 1.2f;
    else if (p->weapon_kind == ITEM_CHAIN_SAW) start_time = 0.9f;
    else start_time = 0.5f;

    if (ftime < start_time || ftime > 1.5f) {
        if (ftime < start_time && start_time > 0.5f && p->target) {
            sgVec4 sb;
            sgVec4 en;
            float len;

            EnemyObjGetTargetPos(p->target, en);
            sgVector3Sub(sb, p->v_pos, en);
            sb[1] = sb[3] = 0.0f;
            len = sgVector3NormalizeLen(sb, sb);
            if (len < METER(0.5f)) {
                float lpf = METER(0.5f) * sfSysEnvSPF();        /* at most half a meter per second */
                float df = METER(0.5f) - len;

                if (df < lpf) sgVector3Scale(sb, sb, 1.01f * df);
                else sgVector3Scale(sb, sb, lpf);
                PlayerUISetPushTarget(sb);
            }
        }
        PlayerWeaponRemoveCldEntry(p);
        return 0;
    }

    PlayerSESetBattleGeneral(PLAYER_SE_FINISH, p);
    if (attack_id == last_attack) GamePadVibKindSet(PAD_VIB_FINISH);         /* it has hit: the pad goes on shaking until the time is over */
    if (wp_hit) {
        if (BattleHitGetResult(wp_hit)) last_attack = attack_id;
        BattleHitClearResult(wp_hit);
    }
    if (last_attack == attack_id) {
        attack_type = 0xb;
        PlayerWeaponRemoveCldEntry(p);
        return 0;
    }

    sfCldObjectUpdate(&p->cld_obj);
    if (!p->cld_entry) {
        p->cld_entry = 1;
        PlayerWeaponHitEntryFinish(&fn_cld_obj);
    }

    {
        sgVec4 pos_f;                           /* the middle of the box's lower side */
        sfCldBody *body;

        if (p->target) {
            sgVec4 tpos;
            sgVec4 tsub;
            float tdiff;

            EnemyObjGetTargetPos(p->target, tpos);
            sgVector3Sub(tsub, tpos, p->v_pos);
            tdiff = sgMathSqrtF(tsub[0] * tsub[0] + tsub[1] * tsub[1] + tsub[2] * tsub[2]);
            if (tdiff > METER(1.2f)) p->target = 0;
        }
        if (p->target) {
            EnemyObjGetTargetPos(p->target, pos_f);
            if (sgMathAbsF(pos_f[1] - p->pos[1]) > 120.0f) pos_f[1] = p->pos[1];
        } else if (p->weapon_kind == ITEM_SCOOP || p->weapon_kind == ITEM_PICK_OF_DESPAIR || p->weapon_kind == ITEM_CHAIN_SAW) {
            sgBone *bone = sfCharacterBone(p->obj, PLAYER_BONE_WEAPON);
            sgBoneGetAbsTrans(bone, pos_f);
            pos_f[1] = p->pos[1];
        } else {
            sgBone *bone = sfCharacterBone(p->obj, PLAYER_BONE_ANKLE_R);
            sgBoneGetAbsTrans(bone, pos_f);
            pos_f[1] = p->pos[1];
        }

        body = sfCldPartWorldBody(sfCldObjectPart(&fn_cld_obj, 0));
        body->aabb.bmin[0] = pos_f[0] - 30.0f;
        body->aabb.bmin[1] = pos_f[1] - 120.0f;
        body->aabb.bmin[2] = pos_f[2] - 30.0f;
        body->aabb.bmin[3] = 0.0f;
        body->aabb.bmax[0] = pos_f[0] + 30.0f;
        body->aabb.bmax[1] = pos_f[1];
        body->aabb.bmax[2] = pos_f[2] + 30.0f;
        body->aabb.bmax[3] = 0.0f;
        sfCldObjectUpdate(&fn_cld_obj);
    }

    hit = sfCldTestObjectByKindAND(&fn_cld_obj, CLD_KIND_ENEMY_TARGET);
    attack_type = 1;
    return hit;
}

/* Writes which of the model's hands fit his weapon: equip[0] and [1] left and right while it is lowered, equip[2] and [3] while it is raised.
   Without a weapon the empty hands. */
// XBOX 0x00142ed0 PC 0x00544c80
void PlayerWeaponGetEquipNum(int player_type, int *equip)
{
    int wp_num = WEAPON_NUM(playerw[player_type].weapon_kind);

    if (wp_num >= 0) {
        equip[0] = wp_param[wp_num].left;
        equip[1] = wp_param[wp_num].right;
        equip[2] = wp_param[wp_num].left_b;
        equip[3] = wp_param[wp_num].right_b;
    } else {
        equip[0] = HAND_L_EMPTY;
        equip[1] = HAND_R_EMPTY;
        equip[2] = HAND_L_EMPTY;
        equip[3] = HAND_R_EMPTY;
    }
}

/* Returns 1 for the two guns. */
// XBOX 0x00142f30 PC 0x00544cf0
int PlayerWeaponIsShoot(GameItem weapon)
{
    int ret = 0;

    if (weapon == ITEM_HANDGUN || weapon == ITEM_REVOLVER) ret = 1;
    return ret;
}

/* Returns 1 if the weapon has a strong attack. */
// XBOX 0x00142f50 PC 0x00544d10
int PlayerWeaponChargable(GameItem weapon_kind)
{
    int ret = 0;

    if (weapon_kind == ITEM_EMPTY) return ret;
    if (wp_param[WEAPON_NUM(weapon_kind)].charge_time > 0.0f) ret = 1;
    return ret;
}

/* Returns by how much a strong attack is charged in one frame; at 100 it is full. Only for weapons that can be charged: with a charge_time of 0 it
   divides by 0. */
// XBOX 0x00142f80 PC 0x00544d40
float PlayerWeaponChargePerFrame(GameItem weapon_kind)
{
    int wp;
    float ret;
    float c_time;

    if (weapon_kind > ITEM_CHAIN_SAW) return 0.0f;
    if (weapon_kind == ITEM_EMPTY) return 0.0f;
    wp = WEAPON_NUM(weapon_kind);
    if (wp < 0) return 0.0f;
    c_time = wp_param[wp].charge_time;
    ret = 100.0f * sfSysEnvSPF();
    return ret / c_time;
}

/* Returns 1 if he cannot fight with this weapon: it is worn out, or not among his things, or a broken golf club, which has no attack in
   attack_tbl. Not for ITEM_EMPTY, which would read in front of the table. */
// XBOX 0x00142fc0 PC 0x00544d80
int PlayerWeaponDurabilityCheck(GameItem weapon)
{
    int ret = 0;
    int wp_num = WEAPON_NUM(weapon);

    if (GameItemDurability(weapon) < 0.0f || GameItemDurability(weapon) == 0.0f) ret = 1;
    if (attack_tbl[wp_num].normal == BAK_NOTHING) ret = 1;
    return ret;
}

// XBOX 0x00143010 PC 0x00544dd0
float PlayerWeaponGetAnimSpeed(GameItem weapon)
{
    float ret = 1.0f;

    if (weapon != ITEM_EMPTY) ret = wp_param[WEAPON_NUM(weapon)].anim_speed;
    return ret;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
