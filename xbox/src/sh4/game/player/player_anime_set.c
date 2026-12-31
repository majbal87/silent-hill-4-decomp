/* sh4/game/player/player_anime_set.c: which motion fits what he does: standing, setting off, walking, running, and what he does when nothing
   is asked of him for a while. With the scoop, the pick or the chain saw in his hands he has motions of his own. */
#define NO_PC_FLOATS            /* see sh4.h. The Xbox program has no copy of the three numbers in front of this file's variables */
#include "player.h"

/* what he does when he is bored: numbers of motion_normal; _PLAYER_WORK.dulls goes round these eight */
static int dulls_normal[8] = { 0x35, 0x36, 0x37, 0x38, 0x35, 0x36, 0x37, 0x38 };
static int dulls_golf[8] = { 0x35, 0x36, 0x39, 0x37, 0x38, 0x39, 0x36, 0x3a };
static int dulls_bat[8] = { 0x35, 0x36, 0x37, 0x38, 0x35, 0x37, 0x38, 0x3b };
static int dulls_scoop[8] = { 0x3d, 0x3e, 0x3d, 0x3e, 0x3d, 0x3e, 0x3d, 0x3e };
static int dulls_pick[8] = { 0x35, 0x36, 0x37, 0x38, 0x35, 0x36, 0x37, 0x38 };
static int dulls_chain[8] = {
    PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN,
    PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN, PLAYER_ANIME_DULL_CHAIN
};
/* by weapon, from ITEM_HANDGUN on */
static int *dull_motions[38] = {
    dulls_normal, dulls_normal, dulls_normal, dulls_normal, dulls_bat,
    dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf,
    dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf,
    dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf, dulls_golf,
    dulls_normal, dulls_normal, dulls_scoop, dulls_normal, dulls_pick, dulls_normal, dulls_normal, dulls_normal, dulls_chain
};

/* 1: he has only just set off, or stands: the first step of a walk has a motion of its own */
// XBOX 0x0012e3a0 PC 0x0052eb40
static int start_motion_ok(void)
{
    int ret = 0;
    if (!PlayerFootIsWalkTimeOver()) {
        if (playerw[0].anime_process == PLAYER_ANIME_WALK_START || playerw[0].anime_process == PLAYER_ANIME_STAND) ret = 1;
    }
    return ret;
}

// XBOX 0x0012e3d0 PC 0x0052eb70
int PlayerAnimeGetNextMotion(PlayerUIWork *ui_work)
{
    _PLAYER_WORK *p = &playerw[0];

    if (gamew.control == CONTROL_ANOTHER_WORLD) {
        switch (p->weapon_kind) {
        default:
            if (ui_work->move != 0.0f) {
                if (start_motion_ok()) {
                    if (gamew.stage == GAME_STAGE_HOSPITAL && gamew.scene == SCENE_HS12_FLESH_FLOOR) return PLAYER_ANIME_WALK;
                    return PLAYER_ANIME_WALK_START;
                }
                return PLAYER_ANIME_WALK;
            }
            return PLAYER_ANIME_STAND;
        case ITEM_SCOOP:
            if (ui_work->move != 0.0f) return PLAYER_ANIME_WALK_SCOOP;
            return PLAYER_ANIME_STAND_SCOOP;
        case ITEM_PICK_OF_DESPAIR:
            if (ui_work->move != 0.0f) return PLAYER_ANIME_WALK_PICK;
            return PLAYER_ANIME_STAND_PICK;
        case ITEM_CHAIN_SAW:
            if (ui_work->move != 0.0f) return PLAYER_ANIME_WALK_CHAIN;
            return PLAYER_ANIME_STAND_CHAIN;
        }
    }
    return PLAYER_ANIME_STAND;
}

// XBOX 0x0012e4a0 PC 0x0052ec40
int PlayerAnimeGetNextRunMotion(PlayerUIWork *ui_work)
{
    _PLAYER_WORK *p = PLAYER_NOW;

    if (gamew.control == CONTROL_ANOTHER_WORLD) {
        switch (p->weapon_kind) {
        default:
            if (start_motion_ok()) return PLAYER_ANIME_RUN_START;
            return PLAYER_ANIME_RUN;
        case ITEM_SCOOP:
            return PLAYER_ANIME_RUN_SCOOP;
        case ITEM_PICK_OF_DESPAIR:
            return PLAYER_ANIME_RUN_PICK;
        case ITEM_CHAIN_SAW:
            return PLAYER_ANIME_RUN_CHAIN;
        }
    }
    return PLAYER_ANIME_STAND;
}

/* the motion he is bored with; a new one if he has none */
// XBOX 0x0012e500 PC 0x0052eca0
int PlayerAnimeGetDullMotion(_PLAYER_WORK *p)
{
    int wp;
    if (p->dull_motion) return p->dull_motion;
    wp = p->weapon_kind - ITEM_HANDGUN;
    p->dull_motion = (wp < 0 ? dulls_normal : dull_motions[wp])[p->dulls];
    return p->dull_motion;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
