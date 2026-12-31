/* sh4/game/player/player.c: _PLAYER_WORK, the state of Henry (and of Eileen, playerw[1]): set up, moved from outside, hurt and healed. What he does
   in a frame is in player_normal.c and player_3ldk.c. */
#include "player.h"
#include "scene_access.h"
#include "player_battle.h"

/* for each stage: where the player stands when he comes into a scene. Nothing reads it any more: see scene_access.h */
SceneStartPos **start_tbl[10] = { 0, scene_start_rl, scene_start_sb, 0, 0, 0, scene_start_ie, 0, 0, 0 };

_PLAYER_WORK playerw[PLAYER_MAX];
static void *c_anim;                            /* ORDER: not used; the function below keeps its place in memory (docs/evidence.md) */
static void unused_player(void) { c_anim = 0; }

// XBOX 0x0012c6c0 PC 0x0052cc30
void PlayerInitGame(void)
{
    int i;
    for (i = 0; i < PLAYER_MAX; i++) playerw[i].pos_f = 0;
}

/* When a stage begins. Life and strength stay as they are. */
// XBOX 0x0012cd60 PC 0x0052d360
void PlayerInitStage(void)
{
    int i;

    PlayerSetType(PLAYER_HENRY);
    for (i = 0; i < PLAYER_MAX; i++) {
        playerw[i].num = i;
        playerw[i].type = i;
        playerw[i].draw_flag = 1;
        sgVectorClear(playerw[i].pos);
        sgVectorClear(playerw[i].prev_pos);
        sgVectorClear(playerw[i].rot);
        sgVectorClear(playerw[i].prev_rot);
        playerw[i].obj = &playerw[i].chara;
        playerw[i].anim_frame = playerw[i].anim;
        playerw[i].invincible = 0;
    }
    PlayerWeaponHitClear();
    PlayerStickRemoveFire();
    PlayerInfoAllClear();
}

/* A new game. */
// XBOX 0x0012c6d0 PC 0x0052cc60
void PlayerInitParam(void)
{
    playerw[0].life = 100.0f;
    playerw[0].str = 1.0f;
    playerw[0].def = 1.0f;
    playerw[0].life_max = 100.0f;
    playerw[0].str_max = 1.0f;
    playerw[0].def_max = 1.0f;
    playerw[0].ampule_time = 0.0f;
    playerw[1].life = 100.0f;                   /* Eileen */
    playerw[1].str = 0.75f;
    playerw[1].def = 0.75f;
    playerw[1].life_max = 100.0f;
    playerw[1].str_max = 0.75f;
    playerw[1].def_max = 0.75f;
    playerw[1].ampule_time = 0.0f;
    playerw[0].weapon_kind = ITEM_EMPTY;
    playerw[1].weapon_kind = ITEM_EMPTY;
    playerw[0].wp_last = ITEM_EMPTY;
    playerw[1].wp_last = ITEM_EMPTY;
    PlayerSwordInitAtGameStart();
    PlayerBattleHolyInitAtGameStart();
    PlayerCurseStepSet(0);                      /* CURSE_STEP_NONE in player_battle_curse.c */
}

/* He leaves the scene, or an event ends it: the player moves him no more, and the fight is over. */
// XBOX 0x0012c790 PC 0x0052cd20
void PlayerSetSceneChange(void)
{
    PlayerBattleDisable();
    PlayerUIMotionStop();
}

// XBOX 0x0012c7a0 PC 0x0052cd30
void PlayerSetType(int type)
{
    if (type >= PLAYER_MAX) type = PLAYER_HENRY;
    gamew.player = &playerw[type];
}

// XBOX 0x0012c7c0 PC 0x0052cd50
int PlayerGetCurrentType(void) { return PLAYER_NOW->type; }
// XBOX 0x0012c7d0 PC 0x0052cd60
_PLAYER_WORK *PlayerGetCurrentWork(void) { return PLAYER_NOW; }

// XBOX 0x0012c7e0 PC 0x0052cd70
void PlayerGetPos(float *pos, int num)
{
    _PLAYER_WORK *p = &playerw[num];
    sgVectorCopy(pos, p->pos);
}

// XBOX 0x0012c800 PC 0x0052cda0
void PlayerSetLocalPos(float *pos, int num)
{
    _PLAYER_WORK *p = &playerw[num];
    sgVectorCopy(p->pos, pos);
    sgVectorCopy(p->v_pos, pos);
}

// XBOX 0x0012c830 PC 0x0052cdf0
void PlayerSetAngleY(float angle, int num)
{
    _PLAYER_WORK *p = &playerw[num];

    p->rot[0] = 0.0f;
    p->rot[1] = angle;
    p->rot[2] = 0.0f;
    p->v_rot[0] = 0.0f;
    p->v_rot[1] = angle;
    p->v_rot[2] = 0.0f;
    p->prev_rot[0] = 0.0f;
    p->prev_rot[1] = angle;
    p->prev_rot[2] = 0.0f;
    PlayerUIInitLWork();
}

/* the height of the floor under Henry, looked for from s_upper above his feet to s_lower below them; y points down. No floor: -10000000.
   MATCH: two returns. The prototype and the PC have a local `ret` and one return at the end; so written, in three wordings, the result is
   stored and read back here (164 bytes or 156 where the program has 140). Two returns give the program's bytes, with or without `ret`. */
// XBOX 0x0012c8a0 PC 0x0052ce50
float PlayerGetFloorHeight(float s_upper, float s_lower)
{
    sgLine line;
    sgPlane plane;
    int hit;
    sgVec4 tmp;

    line.start[0] = playerw[0].pos[0];
    line.start[1] = playerw[0].pos[1] - s_upper;
    line.start[2] = playerw[0].pos[2];
    line.end[0] = playerw[0].pos[0];
    line.end[1] = playerw[0].pos[1] + s_lower;
    line.end[2] = playerw[0].pos[2];
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (hit) {
        sgLineIntersectPlane(&line, &plane, tmp);
        return tmp[1];
    }
    return -10000000.0f;
}

/* Where he stands when the next scene begins. */
// XBOX 0x0012c930 PC 0x0052cee0
void PlayerSetNextStartPos(float *pos, float y_rot)
{
    sgVectorCopy(playerw[0].pos_bak, pos);
    sgVectorCopy(playerw[0].rot_bak, sg_vector_zero);
    playerw[0].rot_bak[1] = y_rot;
    playerw[0].pos_f = 1;
}

// XBOX 0x0012c970 PC 0x0052cf40
void PlayerSetGotmode(void) { playerw[0].gotmode = 1; }
// XBOX 0x0012c980 PC 0x0052cf50
void PlayerStopGotmode(void) { playerw[0].gotmode = 0; }
// XBOX 0x0012c990 PC 0x0052cf60
void PlayerSetInvincible(void) { playerw[0].invincible = 1; }
// XBOX 0x0012c9a0 PC 0x0052cf70
void PlayerStopInvincible(void) { playerw[0].invincible = 0; }

/* Returns the angle between -pi and pi. */
// XBOX 0x0012c9b0 PC 0x0052cf80
static float rot_normalize(float f)
{
    if (f < -PI) f += PI2;
    else if (f > PI) f -= PI2;
    else return f;
    f = rot_normalize(f);
    return f;
}

// XBOX 0x0012ca00 PC 0x0052cfd0
void PlayerRotNormalize(void)
{
    int i;

    for (i = 0; i < PLAYER_MAX; i++) {
        playerw[i].rot[0] = rot_normalize(playerw[i].rot[0]);
        playerw[i].rot[1] = rot_normalize(playerw[i].rot[1]);
        playerw[i].rot[2] = rot_normalize(playerw[i].rot[2]);
    }
}

/* Takes health from him: between 90 and 110 percent of the damage, divided by his defense. Returns 1 if that killed him; what follows from it
   (PB_STAT_DEAD) is up to the caller. Nothing at ACTION_LEVEL_BEGINNER, which GameSetGameLevel never sets. */
// XBOX 0x0012caf0 PC 0x0052d0b0
int PlayerDamage(int num, float damage)
{
    float life = playerw[num].life;
    float def = playerw[num].def;
    float mult;

    if (playerw[num].invincible) return 0;
    if (GameGetGameLevel() == ACTION_LEVEL_BEGINNER) return 0;
    mult = sgMathRandF() * 0.2f + 0.9f;
    life -= damage * mult / def;
    if (life < 0.0f || life == 0.0f) {
        playerw[num].life = 0.0f;
        player_ext_info[0].status = PLAYER_STAT_DEAD;
        return 1;
    }
    playerw[num].life = life;
    return 0;
}

// XBOX 0x0012cb90 PC 0x0052d150
void PlayerSetStrengthHenry(float strength)
{
    _PLAYER_WORK *p = &playerw[0];

    if (strength > 0.0f) {
        p->str_max = strength;
        p->str = strength;
    } else {
        p->str = 1.0f;
        p->str_max = 1.0f;
    }
}

// XBOX 0x0012cbc0 PC 0x0052d190
void PlayerSetDefenseHenry(float defense)
{
    _PLAYER_WORK *p = &playerw[0];

    if (defense > 0.0f) {
        p->def_max = defense;
        p->def = defense;
    } else {
        p->def = 1.0f;
        p->def_max = 1.0f;
    }
}

// XBOX 0x0012cbf0 PC 0x0052d1d0
void PlayerRecover(int num, float recov)
{
    float life = playerw[num].life;
    float max = playerw[num].life_max;
    life += recov;
    if (life > max) life = max;
    playerw[num].life = life;
}

/* 50 at once, and then 1 more in each second for 50 to 80 seconds (ampule_time), by the level of the game */
// XBOX 0x0012cc30 PC 0x0052d210
void PlayerRecoverByAmpule(int num)
{
    PlayerRecover(num, 50.0f);
    if (GameGetGameLevel() <= ACTION_LEVEL_EASY) playerw[num].ampule_time = 80.0f;
    else if (GameGetGameLevel() >= ACTION_LEVEL_HARD) playerw[num].ampule_time = 50.0f;
    else playerw[num].ampule_time = 60.0f;
}

/* A share of what is missing, but not less than a minimum; both are smaller in a harder game. */
// XBOX 0x0012cca0 PC 0x0052d290
void PlayerRecoverByAidKit(int num)
{
    _PLAYER_WORK *p = &playerw[num];
    float lst = p->life_max - p->life;
    float minimum;
    float recov;

    if (GameGetGameLevel() <= ACTION_LEVEL_EASY) {
        minimum = 50.0f;
        recov = lst * 0.75f;
    } else if (GameGetGameLevel() >= ACTION_LEVEL_HARD) {
        minimum = 30.0f;
        recov = lst * 0.45f;
    } else {
        minimum = 35.0f;
        recov = lst * 0.6f;
    }
    if (recov > minimum) PlayerRecover(num, recov);
    else PlayerRecover(num, minimum);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
