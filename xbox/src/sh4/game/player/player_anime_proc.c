/* sh4/game/player/player_anime_proc.c: plays Henry's motions: which file each one is, how fast it runs, and how one blends into the next.

   A motion ("process") is a number, PLAYER_ANIME_... in player.h. Most are the same whatever he holds: motion_normal. Those from WEAPON_UP to
   ATTACK_STRONG depend on his weapon: motion_battle.

   Whoever wants a motion asks for it again in every frame (SetNext, SetNextSub, SetNextLinkMode). It begins only if it is another one than
   before; to begin the same one again, set anime_process to 0 first. PlayerAnimeProceed moves it on, once a frame.

   Two motions can run at the same time. With SetNextSub his legs do another one, the "subprocess", than the rest of him. With SetNextLinkMode
   both work on his whole body, mixed: so his walk turns into a run little by little. */
#include "player.h"
#include "sys_storage.h"

typedef struct {
    int motion_id;                              /* 00 the file, for sfFileArcGetAddress */
    float speed;                                /* 04 1: as fast as it was made */
    float blend_time;                           /* 08 seconds to blend into it from the last one; 0: at once */
    int link;                                   /* 0c 1 for walking and running without a heavy weapon, 2 for legs and jumps with the weapon up; nobody
                                                   asks for it */
} PlayerMotion;                                 /* 0x10 bytes */
#define MOTION(n) PLAYER_FILE(n)

/* the index is PLAYER_ANIME_..., given here in hexadecimal and without that beginning */
static PlayerMotion motion_normal[124] = {
    { MOTION(0x00), 1.0f, 0.33f, 0 },           /* 00 STAND */
    { MOTION(0x01), 1.15f, 0.33f, 1 },          /* 01 WALK */
    { MOTION(0x02), 1.15f, 0.1f, 1 },           /* 02 WALK_START */
    { MOTION(0x03), 1.15f, 0.33f, 1 },          /* 03 not asked for */
    { MOTION(0x04), 1.15f, 0.33f, 1 },          /* 04 RUN */
    { MOTION(0x05), 1.15f, 0.1f, 1 },           /* 05 RUN_START */
    { MOTION(0x06), 1.15f, 0.33f, 1 },          /* 06 not asked for */
    { MOTION(0x14), 1.0f, 0.33f, 2 },           /* 07 LEGS_FORWARD */
    { MOTION(0x15), 1.0f, 0.33f, 2 },           /* 08 LEGS_BACK */
    { MOTION(0x16), 1.0f, 0.33f, 2 },           /* 09 LEGS_LEFT */
    { MOTION(0x17), 1.0f, 0.33f, 2 },           /* 0a LEGS_RIGHT */
    { MOTION(0x19), 1.0f, 0.33f, 2 },           /* 0b LEGS_JUMP_BACK */
    { MOTION(0x1b), 1.0f, 0.33f, 2 },           /* 0c not asked for */
    { MOTION(0x1a), 1.0f, 0.33f, 2 },           /* 0d not asked for */
    { MOTION(0x14), 1.0f, 0.33f, 2 },           /* 0e not asked for */
    { MOTION(0x1d), 1.0f, 0.33f, 2 },           /* 0f JUMP_LEFT */
    { MOTION(0x1c), 1.0f, 0.33f, 2 },           /* 10 JUMP_RIGHT */
    { MOTION(0x1f), 1.0f, 0.33f, 2 },           /* 11 JUMP_LEFT_GUN */
    { MOTION(0x1e), 1.0f, 0.33f, 2 },           /* 12 JUMP_RIGHT_GUN */
    { MOTION(0x21), 1.0f, 0.33f, 2 },           /* 13 JUMP_LEFT_PICK */
    { MOTION(0x20), 1.0f, 0.33f, 2 },           /* 14 JUMP_RIGHT_PICK */
    { MOTION(0x23), 1.0f, 0.33f, 2 },           /* 15 JUMP_LEFT_SCOOP */
    { MOTION(0x22), 1.0f, 0.33f, 2 },           /* 16 JUMP_RIGHT_SCOOP */
    { MOTION(0x25), 1.0f, 0.33f, 2 },           /* 17 JUMP_LEFT_CHAIN */
    { MOTION(0x24), 1.0f, 0.33f, 2 },           /* 18 JUMP_RIGHT_CHAIN */
    { MOTION(0x27), 1.0f, 0.33f, 2 },           /* 19 JUMP_LEFT_CUTTER */
    { MOTION(0x26), 1.0f, 0.33f, 2 },           /* 1a JUMP_RIGHT_CUTTER */
    { MOTION(0x18), 1.0f, 0.33f, 2 },           /* 1b LEGS_TURN */
    { 0, 0.0f, 0.0f, 0 },                       /* 1c WEAPON_UP to ATTACK_STRONG, up to 25: in the tables below */
    { 0, 0.0f, 0.0f, 0 },                       /* 1d */
    { 0, 0.0f, 0.0f, 0 },                       /* 1e */
    { 0, 0.0f, 0.0f, 0 },                       /* 1f */
    { 0, 0.0f, 0.0f, 0 },                       /* 20 */
    { 0, 0.0f, 0.0f, 0 },                       /* 21 */
    { 0, 0.0f, 0.0f, 0 },                       /* 22 */
    { 0, 0.0f, 0.0f, 0 },                       /* 23 */
    { 0, 0.0f, 0.0f, 0 },                       /* 24 */
    { 0, 0.0f, 0.0f, 0 },                       /* 25 */
    { MOTION(0x13), 1.0f, 0.1f, 0 },            /* 26 CHANGE */
    { MOTION(0x28), 1.0f, 0.33f, 0 },           /* 27 CHANGE_SCOOP */
    { MOTION(0x2c), 1.0f, 0.33f, 0 },           /* 28 CHANGE_PICK */
    { MOTION(0x30), 1.0f, 0.33f, 0 },           /* 29 CHANGE_CHAIN */
    { MOTION(0x31), 1.0f, 0.1f, 0 },            /* 2a CHANGE_CHAIN_START */
    { MOTION(0x32), 1.0f, 0.1f, 0 },            /* 2b not asked for */
    { MOTION(0x29), 1.0f, 0.33f, 0 },           /* 2c STAND_SCOOP */
    { MOTION(0x2a), 1.15f, 0.33f, 0 },          /* 2d WALK_SCOOP */
    { MOTION(0x2b), 1.0f, 0.33f, 0 },           /* 2e RUN_SCOOP */
    { MOTION(0x2d), 1.0f, 0.33f, 0 },           /* 2f STAND_PICK */
    { MOTION(0x2e), 1.15f, 0.33f, 0 },          /* 30 WALK_PICK */
    { MOTION(0x2f), 1.0f, 0.33f, 0 },           /* 31 RUN_PICK */
    { MOTION(0x33), 1.0f, 0.33f, 0 },           /* 32 STAND_CHAIN */
    { MOTION(0x34), 1.3f, 0.33f, 0 },           /* 33 WALK_CHAIN */
    { MOTION(0x35), 1.0f, 0.33f, 0 },           /* 34 RUN_CHAIN */
    { MOTION(0x07), 1.0f, 0.33f, 0 },           /* 35 DULL: he is bored, up to 3e (player_anime_set.c) */
    { MOTION(0x08), 1.0f, 0.33f, 0 },           /* 36 */
    { MOTION(0x09), 1.0f, 0.33f, 0 },           /* 37 */
    { MOTION(0x0a), 1.0f, 0.33f, 0 },           /* 38 */
    { MOTION(0x0b), 1.0f, 0.33f, 0 },           /* 39 */
    { MOTION(0x0c), 1.0f, 0.33f, 0 },           /* 3a */
    { MOTION(0x0d), 1.0f, 0.33f, 0 },           /* 3b */
    { MOTION(0x0e), 1.0f, 0.33f, 0 },           /* 3c DULL_CHAIN */
    { MOTION(0x0f), 1.0f, 0.33f, 0 },           /* 3d */
    { MOTION(0x10), 1.0f, 0.33f, 0 },           /* 3e */
    { MOTION(0x11), 1.0f, 0.5f, 0 },            /* 3f TIRED */
    { MOTION(0x12), 1.0f, 0.5f, 0 },            /* 40 OUT_OF_BREATH */
    { MOTION(0x88), 1.0f, 0.0f, 0 },            /* 41 he is hit, up to 57 (dam_tbl in player_battle_hit.c) */
    { MOTION(0x89), 1.0f, 0.0f, 0 },            /* 42 */
    { MOTION(0x8a), 1.0f, 0.0f, 0 },            /* 43 */
    { MOTION(0x8b), 1.0f, 0.0f, 0 },            /* 44 */
    { MOTION(0x8c), 1.0f, 0.0f, 0 },            /* 45 */
    { MOTION(0x8d), 1.0f, 0.0f, 0 },            /* 46 */
    { MOTION(0x8e), 1.0f, 0.0f, 0 },            /* 47 */
    { MOTION(0x8f), 1.0f, 0.0f, 0 },            /* 48 */
    { MOTION(0x90), 1.0f, 0.0f, 0 },            /* 49 */
    { MOTION(0x91), 1.0f, 0.0f, 0 },            /* 4a */
    { MOTION(0x92), 1.0f, 0.0f, 0 },            /* 4b */
    { MOTION(0x93), 1.0f, 0.0f, 0 },            /* 4c */
    { MOTION(0x9c), 1.0f, 0.0f, 0 },            /* 4d */
    { MOTION(0x9d), 1.0f, 0.0f, 0 },            /* 4e */
    { MOTION(0x9e), 1.0f, 0.0f, 0 },            /* 4f */
    { MOTION(0x9f), 1.0f, 0.0f, 0 },            /* 50 */
    { MOTION(0xa0), 1.0f, 0.0f, 0 },            /* 51 */
    { MOTION(0xa1), 1.0f, 0.0f, 0 },            /* 52 */
    { MOTION(0xa2), 1.0f, 0.0f, 0 },            /* 53 */
    { MOTION(0xa3), 1.0f, 0.0f, 0 },            /* 54 */
    { MOTION(0xa4), 1.0f, 0.0f, 0 },            /* 55 */
    { MOTION(0xa5), 1.0f, 0.0f, 0 },            /* 56 */
    { MOTION(0xa6), 1.0f, 0.0f, 0 },            /* 57 */
    { MOTION(0x94), 1.0f, 0.33f, 0 },           /* 58 HELD_HEART */
    { MOTION(0x96), 1.0f, 0.33f, 0 },           /* 59 FREE_HEART */
    { MOTION(0x97), 1.0f, 0.33f, 0 },           /* 5a not asked for */
    { MOTION(0x95), 1.0f, 0.2f, 0 },            /* 5b HELD_NECK */
    { MOTION(0x98), 1.0f, 0.0f, 0 },            /* 5c HELD_FOOT_L */
    { MOTION(0x99), 1.0f, 0.0f, 0 },            /* 5d HELD_FOOT_R */
    { MOTION(0x9a), 1.0f, 0.0f, 0 },            /* 5e FREE_FOOT_L */
    { MOTION(0x9b), 1.0f, 0.0f, 0 },            /* 5f FREE_FOOT_R */
    { MOTION(0xa7), 1.0f, 0.33f, 0 },           /* 60 SUFFER */
    { MOTION(0xa8), 1.0f, 0.33f, 0 },           /* 61 not asked for */
    { MOTION(0xa9), 1.0f, 0.33f, 0 },           /* 62 DIE */
    { MOTION(0x36), 1.0f, 0.33f, 0 },           /* 63 FINISH */
    { MOTION(0x37), 1.0f, 0.33f, 0 },           /* 64 FINISH_SCOOP */
    { MOTION(0x38), 1.0f, 0.33f, 0 },           /* 65 FINISH_PICK */
    { MOTION(0x39), 1.0f, 0.33f, 0 },           /* 66 FINISH_CHAIN */
    { MOTION(0x3a), 1.0f, 0.33f, 0 },           /* 67 RELOAD */
    { MOTION(0x3b), 1.0f, 0.33f, 0 },           /* 68 EMPTY */
    { MOTION(0x3c), 1.0f, 0.33f, 0 },           /* 69 EMPTY_LOW */
    { MOTION(0x3d), 1.0f, 0.33f, 0 },           /* 6a SET_CANDLE */
    { MOTION(0x3e), 1.0f, 0.33f, 0 },           /* 6b not asked for */
    { MOTION(0x3f), 1.0f, 0.33f, 0 },           /* 6c not asked for */
    { MOTION(0x40), 1.0f, 0.33f, 0 },           /* 6d TAKE_ITEM */
    { MOTION(0x41), 1.0f, 0.33f, 0 },           /* 6e CROUCH */
    { MOTION(0x4b), 1.0f, 0.2f, 0 },            /* 6f WEAPON_UP_HIGH */
    { MOTION(0x4c), 1.0f, 0.2f, 0 },            /* 70 READY_HIGH */
    { MOTION(0x4e), 1.0f, 0.0f, 0 },            /* 71 ATTACK_HIGH */
    { MOTION(0x4d), 1.0f, 0.2f, 0 },            /* 72 WEAPON_DOWN_HIGH */
    { MOTION(0x61), 1.0f, 0.15f, 0 },           /* 73 ATTACK_STRONG_CUTTER */
    { MOTION(0x62), 1.0f, 0.15f, 0 },           /* 74 ATTACK_STRONG_CUTTER_LOW */
    { MOTION(0x81), 1.0f, 0.25f, 0 },           /* 75 SWORD_START */
    { MOTION(0x82), 1.0f, 0.0f, 0 },            /* 76 SWORD_STAB */
    { MOTION(0x83), 1.0f, 0.1f, 0 },            /* 77 SWORD_END */
    { MOTION(0x84), 1.0f, 0.25f, 0 },           /* 78 SWORD_MISS */
    { MOTION(0x85), 1.0f, 0.33f, 0 },           /* 79 SPEAR_START */
    { MOTION(0x86), 1.0f, 0.1f, 0 },            /* 7a SPEAR_PULL */
    { MOTION(0x87), 1.0f, 0.25f, 0 },           /* 7b SPEAR_STAB */
};

/* One table for each kind of weapon. In all of them: WEAPON_UP, WEAPON_UP_LOW, READY, READY_LOW, READY_MOVE, WEAPON_DOWN, WEAPON_DOWN_LOW, ATTACK,
   ATTACK_LOW, ATTACK_STRONG. Where a weapon has no motion of its own for something low, the same file stands twice. */
static PlayerMotion motion_handgun[10] = {
    { MOTION(0x42), 1.0f, 0.2f, 0 }, { MOTION(0x47), 1.0f, 0.2f, 0 }, { MOTION(0x43), 1.0f, 0.2f, 0 },
    { MOTION(0x48), 1.0f, 0.2f, 0 }, { MOTION(0x46), 1.0f, 0.2f, 0 }, { MOTION(0x44), 1.0f, 0.2f, 0 },
    { MOTION(0x49), 1.0f, 0.2f, 0 }, { MOTION(0x45), 1.0f, 0.0f, 0 }, { MOTION(0x4a), 1.0f, 0.0f, 0 },
    { MOTION(0x45), 1.0f, 0.0f, 0 }
};
static PlayerMotion motion_ax[10] = {
    { MOTION(0x56), 1.0f, 0.33f, 0 }, { MOTION(0x56), 1.0f, 0.33f, 0 }, { MOTION(0x57), 1.0f, 0.33f, 0 },
    { MOTION(0x57), 1.0f, 0.33f, 0 }, { MOTION(0x57), 1.0f, 0.33f, 0 }, { MOTION(0x58), 1.0f, 0.33f, 0 },
    { MOTION(0x58), 1.0f, 0.33f, 0 }, { MOTION(0x59), 1.0f, 0.15f, 0 }, { MOTION(0x59), 1.0f, 0.15f, 0 },
    { MOTION(0x5a), 1.0f, 0.15f, 0 }
};
static PlayerMotion motion_pipe[10] = {
    { MOTION(0x4f), 1.0f, 0.33f, 0 }, { MOTION(0x4f), 1.0f, 0.33f, 0 }, { MOTION(0x50), 1.0f, 0.33f, 0 },
    { MOTION(0x50), 1.0f, 0.33f, 0 }, { MOTION(0x55), 1.0f, 0.33f, 0 }, { MOTION(0x51), 1.0f, 0.33f, 0 },
    { MOTION(0x51), 1.0f, 0.33f, 0 }, { MOTION(0x52), 1.0f, 0.1f, 0 }, { MOTION(0x53), 1.0f, 0.15f, 0 },
    { MOTION(0x54), 1.0f, 0.15f, 0 }
};
static PlayerMotion motion_cutter[10] = {
    { MOTION(0x5b), 1.0f, 0.33f, 0 }, { MOTION(0x5b), 1.0f, 0.33f, 0 }, { MOTION(0x5c), 1.0f, 0.33f, 0 },
    { MOTION(0x5c), 1.0f, 0.33f, 0 }, { MOTION(0x63), 1.0f, 0.33f, 0 }, { MOTION(0x5d), 1.0f, 0.33f, 0 },
    { MOTION(0x5d), 1.0f, 0.33f, 0 }, { MOTION(0x5e), 1.0f, 0.15f, 0 }, { MOTION(0x5f), 1.0f, 0.15f, 0 },
    { MOTION(0x60), 1.0f, 0.15f, 0 }
};
static PlayerMotion motion_stun[10] = {
    { MOTION(0x64), 1.0f, 0.33f, 0 }, { MOTION(0x64), 1.0f, 0.33f, 0 }, { MOTION(0x65), 1.0f, 0.33f, 0 },
    { MOTION(0x65), 1.0f, 0.33f, 0 }, { MOTION(0x65), 1.0f, 0.33f, 0 }, { MOTION(0x66), 1.0f, 0.33f, 0 },
    { MOTION(0x66), 1.0f, 0.33f, 0 }, { MOTION(0x67), 1.0f, 0.15f, 0 }, { MOTION(0x67), 1.0f, 0.15f, 0 },
    { MOTION(0x67), 1.0f, 0.15f, 0 }
};
static PlayerMotion motion_spray[10] = {
    { MOTION(0x68), 1.0f, 0.33f, 0 }, { MOTION(0x68), 1.0f, 0.33f, 0 }, { MOTION(0x69), 1.0f, 0.33f, 0 },
    { MOTION(0x69), 1.0f, 0.33f, 0 }, { MOTION(0x6d), 1.0f, 0.33f, 0 }, { MOTION(0x6a), 1.0f, 0.33f, 0 },
    { MOTION(0x6a), 1.0f, 0.33f, 0 }, { MOTION(0x6b), 1.0f, 0.15f, 0 }, { MOTION(0x6c), 1.0f, 0.15f, 0 },
    { MOTION(0x6b), 1.0f, 0.15f, 0 }
};
static PlayerMotion motion_chain[10] = {
    { MOTION(0x6e), 1.0f, 0.33f, 0 }, { MOTION(0x6e), 1.0f, 0.33f, 0 }, { MOTION(0x6f), 1.0f, 0.33f, 0 },
    { MOTION(0x6f), 1.0f, 0.33f, 0 }, { MOTION(0x74), 1.0f, 0.33f, 0 }, { MOTION(0x70), 1.0f, 0.33f, 0 },
    { MOTION(0x70), 1.0f, 0.33f, 0 }, { MOTION(0x71), 2.0f, 0.2f, 0 }, { MOTION(0x72), 2.0f, 0.2f, 0 },
    { MOTION(0x73), 2.0f, 0.2f, 0 }
};
static PlayerMotion motion_scoop[10] = {
    { MOTION(0x75), 1.0f, 0.33f, 0 }, { MOTION(0x75), 1.0f, 0.33f, 0 }, { MOTION(0x76), 1.0f, 0.33f, 0 },
    { MOTION(0x76), 1.0f, 0.33f, 0 }, { MOTION(0x7a), 1.0f, 0.33f, 0 }, { MOTION(0x77), 1.0f, 0.33f, 0 },
    { MOTION(0x77), 1.0f, 0.33f, 0 }, { MOTION(0x79), 1.0f, 0.2f, 0 }, { MOTION(0x79), 1.0f, 0.2f, 0 },
    { MOTION(0x78), 1.0f, 0.2f, 0 }
};
static PlayerMotion motion_pick[10] = {
    { MOTION(0x7b), 1.0f, 0.33f, 0 }, { MOTION(0x7b), 1.0f, 0.33f, 0 }, { MOTION(0x7c), 1.0f, 0.33f, 0 },
    { MOTION(0x7c), 1.0f, 0.33f, 0 }, { MOTION(0x80), 1.0f, 0.33f, 0 }, { MOTION(0x7d), 1.0f, 0.33f, 0 },
    { MOTION(0x7d), 1.0f, 0.33f, 0 }, { MOTION(0x7f), 1.0f, 0.2f, 0 }, { MOTION(0x7f), 1.0f, 0.2f, 0 },
    { MOTION(0x7e), 1.0f, 0.2f, 0 }
};
static PlayerMotion motion_bottle_broken[10] = {
    { MOTION(0x5b), 1.0f, 0.33f, 0 }, { MOTION(0x5b), 1.0f, 0.33f, 0 }, { MOTION(0x5c), 1.0f, 0.33f, 0 },
    { MOTION(0x5c), 1.0f, 0.33f, 0 }, { MOTION(0x63), 1.0f, 0.33f, 0 }, { MOTION(0x5d), 1.0f, 0.33f, 0 },
    { MOTION(0x5d), 1.0f, 0.33f, 0 }, { MOTION(0x60), 1.0f, 0.15f, 0 }, { MOTION(0x60), 1.0f, 0.15f, 0 },
    { MOTION(0x60), 1.0f, 0.15f, 0 }
};
/* by weapon, from ITEM_HANDGUN to ITEM_CHAIN_SAW */
static PlayerMotion *motion_battle[38] = {
    motion_handgun, motion_handgun, motion_pipe, motion_cutter, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe,
    motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe,
    motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe, motion_pipe,
    motion_pipe, motion_pipe, motion_cutter, motion_bottle_broken, motion_scoop, motion_ax, motion_pick, motion_stun,
    motion_spray, motion_pipe, motion_chain
};

/* Only for one who holds a weapon. With empty hands (ITEM_EMPTY, 0) it reads 16 places in front of motion_battle, and nothing here tests that. It
   does not happen: nobody raises a weapon with empty hands (PB_STAT_NONE in battle_anotherworld), and weapon_kind does not become
   ITEM_EMPTY when the weapon breaks or is put away for a while. New code that asks for one of these motions has to see to it itself. */
#define MOTION_BATTLE(p, process) motion_battle[(p)->weapon_kind - ITEM_HANDGUN][(process) - PLAYER_ANIME_BATTLE]

// XBOX 0x0012db70 PC 0x0052e340
static int get_anim_id(int process)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    int ret;

    if (process >= PLAYER_ANIME_BATTLE && process < PLAYER_ANIME_BATTLE_END) ret = MOTION_BATTLE(p, process).motion_id;
    else ret = motion_normal[process].motion_id;
    return ret;
}

static __inline float get_anim_speed(int process)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float ret;

    if (process >= PLAYER_ANIME_BATTLE && process < PLAYER_ANIME_BATTLE_END) ret = MOTION_BATTLE(p, process).speed;
    else ret = motion_normal[process].speed;
    return ret;
}

// XBOX 0x0012dbb0 PC 0x0052e380
float PlayerAnimeGetSpeed(int process) { return get_anim_speed(process); }

static __inline float get_blend_time(int process)
{
    _PLAYER_WORK *p = PLAYER_NOW;
    float ret;

    if (process >= PLAYER_ANIME_BATTLE && process < PLAYER_ANIME_BATTLE_END) ret = MOTION_BATTLE(p, process).blend_time;
    else ret = motion_normal[process].blend_time;
    return ret;
}

/* The first motion of a scene. Here, in SetNext and in SetNextSub: only for Henry (num 0). Eileen has eil_anime.c. */
// XBOX 0x0012dc00 PC 0x0052e3c0
void PlayerAnimeSetStart(_PLAYER_WORK *p, int process)
{
    int id;

    if (p->num != 0) return;
    id = get_anim_id(process);
    p->anim_ctrl = sfAnimeControlAllocate(p->obj, sfFileArcGetAddress(id));
    p->slot_frame = sfAnimeControlNormal(p->anim_ctrl, sfFileArcGetAddress(id));
    p->anim = p->anim_frame = sfAnimeControlGetAnime(p->anim_ctrl, p->slot_frame);
    p->anime_process = process;
    p->anime_sub = 0;
}

/* Starts process, with his legs in subprocess; 0: his legs do the same as the rest of him. The new motion begins with the pose he is in
   (sfAnimeControlLastPose keeps it) and blends into its own. */
// XBOX 0x0012dcb0 PC 0x0052e470
static void anime_set_next(_PLAYER_WORK *p, int process, int subprocess)
{
    int id = get_anim_id(process);
    sgAnime *fanim;
    int tim;

    if (subprocess) {
        /* his legs do something else than step: they jump back or turn on the spot */
        if (subprocess != PLAYER_ANIME_LEGS_RIGHT && subprocess != PLAYER_ANIME_LEGS_LEFT && subprocess != PLAYER_ANIME_LEGS_FORWARD
            && subprocess != PLAYER_ANIME_LEGS_BACK && subprocess != PLAYER_ANIME_STAND) {
            sfAnimeControlLastPose(p->anim_ctrl);
            p->slot_frame = sfAnimeControlPL_SubLowerBody(p->anim_ctrl, sfFileArcGetAddress(id), sfFileArcGetAddress(get_anim_id(subprocess)));
            p->link_anim = 0;
        /* they step, and did something else before. Never reached: link_anim is only ever 0 or one of these four */
        } else if (p->link_anim != PLAYER_ANIME_LEGS_RIGHT && p->link_anim != PLAYER_ANIME_LEGS_LEFT && p->link_anim != PLAYER_ANIME_LEGS_FORWARD
                   && p->link_anim != PLAYER_ANIME_LEGS_BACK && p->link_anim != PLAYER_ANIME_STAND) {
            sfAnimeControlLastPose(p->anim_ctrl);
            p->slot_frame = sfAnimeControlPL_SubLowerBody(p->anim_ctrl, sfFileArcGetAddress(id), sfFileArcGetAddress(get_anim_id(subprocess)));
            p->link_anim = subprocess;
        /* they step: the new motion goes on at the time the last one had reached, so that a change of direction does not begin a new step */
        } else {
            fanim = sfAnimeControlGetAnime(p->anim_ctrl, p->slot_frame);
            tim = sgAnimeCurrentTime(fanim);
            sfAnimeControlLastPose(p->anim_ctrl);
            p->slot_frame = sfAnimeControlPL_SubLowerBody(p->anim_ctrl, sfFileArcGetAddress(id), sfFileArcGetAddress(get_anim_id(subprocess)));
            fanim = sfAnimeControlGetAnime(p->anim_ctrl, p->slot_frame);
            sgAnimeSetCurrentTime(fanim, tim);
            p->link_anim = subprocess;
        }
    } else {
        sfAnimeControlLastPose(p->anim_ctrl);
        p->slot_frame = sfAnimeControlNormal(p->anim_ctrl, sfFileArcGetAddress(id));
        p->link_anim = 0;
    }

    /* how long the blend takes. Two cases have their own time: from walking or running to standing, and from being hit or held (HIT to FREE_FOOT_R) to
       standing. The test allows walking and running too, but those begin in SetNextLinkMode. */
    if (process == PLAYER_ANIME_STAND && p->anime_process <= PLAYER_ANIME_MOVE_LAST) sfAnimeControlSetDelay(p->anim_ctrl, 0.66f);
    else if (process <= PLAYER_ANIME_MOVE_LAST && p->anime_process >= PLAYER_ANIME_HIT && p->anime_process <= PLAYER_ANIME_FREE_FOOT_R)
        sfAnimeControlSetDelay(p->anim_ctrl, 0.45f);
    else if (get_blend_time(process) != 0.0f) sfAnimeControlSetDelay(p->anim_ctrl, get_blend_time(process));

    p->anime_process = process;
    p->anime_sub = subprocess;
    p->anim_frame = sfAnimeControlGetAnime(p->anim_ctrl, p->slot_frame);
    p->anim = p->anim_frame;
}

// XBOX 0x0012df80 PC 0x0052e740
void PlayerAnimeSetNext(_PLAYER_WORK *p, int process)
{
    if (process == p->anime_process) return;
    if (p->num == 0) anime_set_next(p, process, 0);
}

// XBOX 0x0012dfb0 PC 0x0052e770
void PlayerAnimeSetNextSub(_PLAYER_WORK *p, int process, int subprocess)
{
    if (process == p->anime_process && subprocess == p->anime_sub) return;
    if (p->num == 0) anime_set_next(p, process, subprocess);
}

/* Plays both motions on his whole body. ratio says how much of each: 0 only process, 1 only subprocess. It may change in every frame without
   starting them again. The two are kept in step though one is longer (sfAnimeControlLinkMix). */
// XBOX 0x0012dfe0 PC 0x0052e7a0
void PlayerAnimeSetNextLinkMode(_PLAYER_WORK *p, int process, int subprocess, float ratio)
{
    sgAnimeMixer *mixer;
    sgBone *b;

    if (process == p->anime_process && subprocess == p->anime_sub) {
        mixer = sfAnimeControlGetMixer(p->anim_ctrl, p->slot_frame);
        sgAnimeMixerSetRatio(mixer, ratio);
        return;
    }

    /* His head as the motion held it in the last frame. The turn to what he looks at is gone already: PlayerAnimeProceed ran before this. */
    b = sfCharacterBone(p->obj, PLAYER_BONE_HEAD);
    sgBoneSetLocalRot(b, p->last_neck);
    sfAnimeControlLastPose(p->anim_ctrl);
    p->slot_frame = sfAnimeControlLinkMix(p->anim_ctrl, sfFileArcGetAddress(get_anim_id(process)), sfFileArcGetAddress(get_anim_id(subprocess)));
    p->link_anim = 0;
    mixer = sfAnimeControlGetMixer(p->anim_ctrl, p->slot_frame);
    sgAnimeMixerSetRatio(mixer, ratio);

    /* from standing or from his first step he walks on without a blend */
    if (process != PLAYER_ANIME_WALK || p->anime_process > PLAYER_ANIME_WALK_START) {
        if (get_blend_time(process) != 0.0f) sfAnimeControlSetDelay(p->anim_ctrl, get_blend_time(process));
    }

    p->anime_process = process;
    p->anime_sub = subprocess;
    p->anim_frame = sfCharacterAnime(p->obj);
    p->anim = p->anim_frame;
}

/* Moves his motion on by one frame. Its speed is the one of the table, times anim_speed, divided by hit_reduce.

   Both last only for a short time. anim_speed (0: not set) is cleared here, so whoever wants it has to set it again in every frame. hit_reduce
   falls by 1 in each frame until it is 1, where it does nothing: a 4 gives one frame at a quarter of the speed, one at a third and one at half.
   What PlayerBattleMain sets works from the next frame on, because it runs after this. */
// XBOX 0x0012e1d0 PC 0x0052e980
void PlayerAnimeProceed(_PLAYER_WORK *p)
{
    float speed = get_anim_speed(p->anime_process);
    sgAnimeMixer *mixer;
    sgAnime *t;
    sgAnime *b;

    if (p->anim_speed > 0.0f) speed *= p->anim_speed;
    p->anim_speed = 0.0f;
    if (p->hit_reduce > 1.0f) {
        speed /= p->hit_reduce;
        p->hit_reduce -= 1.0f;
        if (p->hit_reduce < 1.0f) p->hit_reduce = 1.0f;
    }

    if (p->anime_sub) {
        mixer = sfAnimeControlGetMixer(p->anim_ctrl, p->slot_frame);
        if (mixer) {                            /* link mode: both motions */
            t = sgAnimeMixerTargetAnime(mixer);
            b = sgAnimeMixerBaseAnime(mixer);
            sgAnimeSetPlaySpeedRatio(b, speed);
            sgAnimeSetPlaySpeedRatio(t, speed);
        } else {
            sgAnimeSetPlaySpeedRatio(p->anim_frame, speed);
        }
    } else {
        sgAnimeSetPlaySpeedRatio(p->anim_frame, speed);
    }
    if (p->slot_frame != SF_ANIME_SLOT_NONE) sfAnimeControlUpdate(p->anim_ctrl);
}

/* Returns 1 if the motion has reached its last frame. */
// XBOX 0x0012e310 PC 0x0052eac0
int PlayerAnimeGetEnd(_PLAYER_WORK *p) { return sgAnimeCurrentFrame(p->anim_frame) >= sgAnimeEndFrame(p->anim_frame); }

/* Returns 1 if more than this share of the motion is over: 0.9 is nine tenths. */
// XBOX 0x0012e340 PC 0x0052eaf0
int PlayerAnimeOverByRatio(_PLAYER_WORK *p, float ratio)
{
    float current = sgAnimeCurrentFloatFrame(p->anim_frame);
    float total = itof(sgAnimeEndFrame(p->anim_frame));

    if (current / total > ratio) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
