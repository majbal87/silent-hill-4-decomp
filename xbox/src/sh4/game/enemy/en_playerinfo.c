/* sh4/game/enemy/en_playerinfo.c: what the enemies know about the people they hunt. Of the three EnemyPlayerTypes, PLAYER is Henry, HEROINE
   Eileen and NPC Cynthia, who only counts in the subway. The answers about Henry come from player_ext_info[0] and playerw[0]. Eileen's place there is
   number 1, filled in only in part (player.h); where she is and looks is asked of eileen.c. For Cynthia it is cynthia.c; what that does not
   say is read from number 1 too, or answered with 0. */
#include "player.h"
#include "enemy.h"
#include "ev_subway0.h"

#define FLOAT_BIG 1.7014118e38f             /* greater than any distance */
#define EILEEN_EYE_HEIGHT METER(1.5f)       /* also Cynthia's */

/* a type's place in player_ext_info and playerw */
static int trans_to_gtype(EnemyPlayerType type)
{
    int gtype;

    switch (type) {
    case ENEMY_PLAYER_TYPE_PLAYER: gtype = 0; break;
    case ENEMY_PLAYER_TYPE_HEROINE:
    case ENEMY_PLAYER_TYPE_NPC: gtype = 1; break;
    default: gtype = 0; break;
    }
    return gtype;
}

static EnemyPlayerInfoWork en_playerinfo;               /* 0xbe76a0 */

/* everywhere but in the two stages that are seen through Henry's own eyes */
static __inline int is_another_world(void)
{
    if (gamew.stage == GAME_STAGE_3LDK || gamew.stage == GAME_STAGE_TUNNEL) return 0;
    return 1;
}

/* Once per frame. For everybody who is there: how high the eyes and the ceiling are; and Henry's weapon if it can hurt now. Nobody asks for
   ceiling_height. */
// XBOX 0x000701b0 PC 0x0046c440
void EnemyGetPlayerInfo(void)
{
    EnemyPlayerInfo *pif;
    _PLAYER_WORK *pw;
    int i;
    int cw;
    int t;
    float *ppos;
    sgVec4 vec;
    EnemyClHitResult *cres;

    cres = EnemyClHitResultTmpNew();
    pw = playerw;
    pif = en_playerinfo.pi;
    cw = is_another_world() == 1;
    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++, pw++, pif++) {
        sgVectorClear(pif->compel_move);

        if (!EnemyIsPlayerExistence(i)) continue;
        switch (i) {
        case ENEMY_PLAYER_TYPE_NPC:
            pw--;                           /* playerw has only two places: hers is Eileen's */
        /* fall through */
        case ENEMY_PLAYER_TYPE_HEROINE:
            ppos = EnemyGetPlayerPos(i);
            pif->eye_height = -EILEEN_EYE_HEIGHT;
            break;
        default:
            t = trans_to_gtype(i);
            ppos = player_ext_info[t].pos;
            sgVector3Sub(vec, player_ext_info[t].eye_pos, ppos);
            pif->eye_height = vec[1];
            break;
        }

        sgVector3Scale(vec, sg_vector_unit_y, -METER(10.0f));
        sgVector3Add(vec, ppos, vec);
        if (cw && EnemyClCheckHitOnlyWall(cres, ppos, vec)) {
            EnemyClHitResultGetPos(cres, vec);
            pif->ceiling_height = vec[1];
        } else {
            pif->ceiling_height = -FLOAT_BIG;
        }

        pif->battle_hit = 0;
        if (cw && pw->wp_cld) pif->battle_hit = BattleHitFromCldObject(pw->wp_cld);
    }
    EnemyClHitResultTmpDelete(cres);
}

/* ---------------------------------------------------------------- where they are and where they look */

/* ORDER: in EnemyGetPlayerPos, Rot, EyePos and EyeDir the statics stay inside the blocks that use them. Each holds the answer until the next call. */
// XBOX 0x0006f060 PC 0x0046b1d0
float *EnemyGetPlayerPos(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return sg_vector_zero;
    case ENEMY_PLAYER_TYPE_NPC:
        if (EnemyNowStage() == GAME_STAGE_SUBWAY) {
            static sgVec4 cynthia_pos;
            CynthiaGetPos(cynthia_pos);
            return cynthia_pos;
        }
        return sg_vector_zero;
    case ENEMY_PLAYER_TYPE_HEROINE: {
        static sgVec4 eileen_pos;
        EileenGetPos(eileen_pos);
        return eileen_pos;
    }
    }
    return player_ext_info[trans_to_gtype(type)].pos;
}

// XBOX 0x0006f0e0 PC 0x0046b250
float *EnemyGetPlayerRot(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return sg_vector_unit_w;
    case ENEMY_PLAYER_TYPE_NPC:
        if (EnemyNowStage() == GAME_STAGE_SUBWAY) {
            static sgVec4 cynthia_rot;
            CynthiaGetRot(cynthia_rot);
            return cynthia_rot;
        }
        return sg_vector_unit_w;
    case ENEMY_PLAYER_TYPE_HEROINE: {
        static sgVec4 eileen_rot;
        EileenGetRot(eileen_rot);
        return eileen_rot;
    }
    }
    return player_ext_info[trans_to_gtype(type)].rot;
}

// XBOX 0x0006f160 PC 0x0046b2d0
float EnemyGetPlayerDir(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0.0f;
    case ENEMY_PLAYER_TYPE_HEROINE:
        return EnemyQuatToAngle(EnemyGetPlayerRot(type));
    }
    return player_ext_info[trans_to_gtype(type)].dir;
}

// XBOX 0x0006f1c0 PC 0x0046b330
float *EnemyGetPlayerEyePos(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return sg_vector_zero;
    case ENEMY_PLAYER_TYPE_HEROINE: {
        static sgVec4 eileen_eye;
        EileenGetPos(eileen_eye);
        eileen_eye[1] -= EILEEN_EYE_HEIGHT;
        return eileen_eye;
    }
    }
    return player_ext_info[trans_to_gtype(type)].eye_pos;
}

/* below 0: y points down */
// XBOX 0x0006f230 PC 0x0046b3a0
float EnemyGetPlayerEyeHeight(EnemyPlayerType type)
{
    if (type == ENEMY_PLAYER_TYPE_NOTHING) return 0.0f;
    if (type < ENEMY_PLAYER_TYPE_PLAYER || type >= ENEMY_PLAYER_TYPE_MAX) return 0.0f;
    return en_playerinfo.pi[type].eye_height;
}

// XBOX 0x0006f260 PC 0x0046b3d0
float *EnemyGetPlayerEyeDir(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return sg_vector_zero;
    case ENEMY_PLAYER_TYPE_HEROINE: {
        static sgVec4 eileen_eye_dir;
        EnemyQuatToVectorZ(eileen_eye_dir, EnemyGetPlayerRot(type));
        return eileen_eye_dir;
    }
    }
    return player_ext_info[trans_to_gtype(type)].eye_dir;
}

/* for the other two it gives Henry's */
// XBOX 0x0006f2c0 PC 0x0046b440
float EnemyGetPlayerFloorHeight(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return 0.0f;
    case ENEMY_PLAYER_TYPE_HEROINE:
    case ENEMY_PLAYER_TYPE_NPC:
        type = ENEMY_PLAYER_TYPE_PLAYER;
        break;
    }
    return player_ext_info[trans_to_gtype(type)].floor_height;
}

// XBOX 0x0006f310 PC 0x0046b490
float EnemyGetPlayerHPRate(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return 100.0f;
    }
    return player_ext_info[trans_to_gtype(type)].hp_rate;
}

// XBOX 0x0006f350 PC 0x0046b4e0
float *EnemyGetPlayersWeaponPos(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return sg_vector_zero;
    case ENEMY_PLAYER_TYPE_HEROINE:
    case ENEMY_PLAYER_TYPE_NPC:
        return EnemyGetPlayerEyePos(type);
    }
    return player_ext_info[trans_to_gtype(type)].weapon_pos;
}

/* how far the enemies have pushed them in this frame */
// XBOX 0x0006f3a0 PC 0x0046b540
float *EnemyGetPlayerCompelMove(EnemyPlayerType type)
{
    if (type >= ENEMY_PLAYER_TYPE_PLAYER && type < ENEMY_PLAYER_TYPE_MAX) return en_playerinfo.pi[type].compel_move;
    return sg_vector_zero;
}

/* ---------------------------------------------------------------- what they are doing */

// XBOX 0x0006f3c0 PC 0x0046b560
int EnemyIsPlayerExistence(EnemyPlayerType type)
{
    int r = 0;

    switch (type) {
    case ENEMY_PLAYER_TYPE_PLAYER:
        r = 1;
        break;
    case ENEMY_PLAYER_TYPE_HEROINE:
        r = EileenExistence() == EILEEN_IS_HERE;
        break;
    case ENEMY_PLAYER_TYPE_NPC:
        if (EnemyNowStage() == GAME_STAGE_SUBWAY) r = CynthiaExistence() == 1;
        break;
    }
    return r;
}

/* Does he hold his weapon up? Returns an EN_FIGHT_..., and so do the next two. */
// XBOX 0x0006f400 PC 0x0046b5a0
int EnemyIsPlayerFighting(EnemyPlayerType type, sfObj *obj)
{
    int r = EN_FIGHT_NO;
    int gtype;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return EN_FIGHT_NO;
    }
    gtype = trans_to_gtype(type);
    switch (player_ext_info[gtype].status) {
    case PLAYER_STAT_READY:
    case PLAYER_STAT_LOCK:
    case PLAYER_STAT_ATTACK:
        if (PlayerInfoGetTargetEnemyObj(gtype) == obj) r = EN_FIGHT_THIS;
        else r = EN_FIGHT_OTHER;
        break;
    }
    return r;
}

// XBOX 0x0006f460 PC 0x0046b600
int EnemyIsPlayerAttacking(EnemyPlayerType type, sfObj *obj)
{
    int r = EN_FIGHT_NO;
    int gtype;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return EN_FIGHT_NO;
    }
    gtype = trans_to_gtype(type);
    if (player_ext_info[gtype].status == PLAYER_STAT_ATTACK) {
        if (PlayerInfoGetTargetEnemyObj(gtype) == obj) r = EN_FIGHT_THIS;
        else r = EN_FIGHT_OTHER;
    }
    return r;
}

/* with the strong attack; only Henry */
// XBOX 0x0006f4b0 PC 0x0046b660
int EnemyIsPlayerStrengthAttacking(EnemyPlayerType type, sfObj *obj)
{
    int r = EnemyIsPlayerAttacking(type, obj);

    if (!r) return EN_FIGHT_NO;
    if (type != ENEMY_PLAYER_TYPE_PLAYER) return EN_FIGHT_NO;
    switch (playerw[PLAYER_HENRY].anime_process) {
    case PLAYER_ANIME_ATTACK_STRONG:
    case PLAYER_ANIME_ATTACK_STRONG_CUTTER_LOW:
        return r;
    }
    return EN_FIGHT_NO;
}

// XBOX 0x0006f4e0 PC 0x0046b6a0
int EnemyIsPlayerInvincible(EnemyPlayerType type)
{
    int r = 0;
    int gtype;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    gtype = trans_to_gtype(type);
    if (player_ext_info[gtype].status == PLAYER_STAT_GODMODE) r = 1;
    return r;
}

// XBOX 0x0006f520 PC 0x0046b6e0
int EnemyIsPlayerRunning(EnemyPlayerType type)
{
    if (type != ENEMY_PLAYER_TYPE_PLAYER) return 0;
    return PlayerUIGet()->run >= 0.5f;
}

/* always 0: nothing sets PLAYER_STAT_SILENT (PlayerInfoSetHenry) */
// XBOX 0x0006f550 PC 0x0046b710
int EnemyIsPlayerStealthily(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    return player_ext_info[trans_to_gtype(type)].status == PLAYER_STAT_SILENT;
}

/* he jumps back or aside */
// XBOX 0x0006f590 PC 0x0046b750
int EnemyIsPlayerAvoiding(EnemyPlayerType type)
{
    if (type != ENEMY_PLAYER_TYPE_PLAYER) return 0;
    if (playerw[PLAYER_HENRY].anime_process >= PLAYER_ANIME_LEGS_JUMP_BACK
        && playerw[PLAYER_HENRY].anime_process <= PLAYER_ANIME_JUMP_RIGHT_CUTTER) return 1;
    if (playerw[PLAYER_HENRY].anime_sub >= PLAYER_ANIME_LEGS_JUMP_BACK && playerw[PLAYER_HENRY].anime_sub <= PLAYER_ANIME_JUMP_RIGHT_CUTTER) return 1;
    return 0;
}

// XBOX 0x0006f5c0 PC 0x0046b790
int EnemyIsPlayerInAction(EnemyPlayerType type)
{
    int r = 1;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    if (player_ext_info[trans_to_gtype(type)].status == PLAYER_STAT_ABSENT) r = 0;
    return r;
}

/* is he charging a strong attack? */
// XBOX 0x0006f600 PC 0x0046b7d0
int EnemyIsPlayerCharging(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_HEROINE:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    return playerw[trans_to_gtype(type)].power_attack > 2.0f;
}

// XBOX 0x0006f650 PC 0x0046b820
int EnemyIsPlayerInDamage(EnemyPlayerType type)
{
    int r = 0;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    switch (player_ext_info[trans_to_gtype(type)].status) {
    case PLAYER_STAT_DAMAGE:
    case PLAYER_STAT_DEAD:
        r = 1;
        break;
    }
    return r;
}

// XBOX 0x0006f6a0 PC 0x0046b870
int EnemyIsPlayerDead(EnemyPlayerType type)
{
    int r = 0;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    if (player_ext_info[trans_to_gtype(type)].status == PLAYER_STAT_DEAD) r = 1;
    return r;
}

// XBOX 0x0006f6e0 PC 0x0046b8b0
int EnemyIsPlayerInEvent(void) { return player_ext_info[0].status == PLAYER_STAT_EVENT; }

/* Returns 0 in the first 5 seconds in a scene (2 or 3 in four of the hospital's), and while he is being hurt, moved by an event, invulnerable or
   dead. */
// XBOX 0x0006f6f0 PC 0x0046b8c0
int EnemyMayAttackPlayer(EnemyPlayerType type)
{
    int r = 1;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return 0;
    }
    if (EnemyManageStayTime() < 5.0f) return 0;
    switch (player_ext_info[trans_to_gtype(type)].status) {
    case PLAYER_STAT_DAMAGE:
    case PLAYER_STAT_EVENT:
    case PLAYER_STAT_GODMODE:
    case PLAYER_STAT_DEAD:
        r = 0;
        break;
    }
    return r;
}

// XBOX 0x0006f760 PC 0x0046b940
int EnemyDoPlayerHaveSpear(void) { return GameItemPossessionNumberSum(ITEM_ALESSAS_SPEAR); }

/* is the way from him to pos free of walls, both ways? */
// XBOX 0x0006f770 PC 0x0046b950
int EnemyCheckPlayerArrival(EnemyPlayerType type, float *pos, float check_height)
{
    sgVec4 ppos;

    sgVectorCopy(ppos, EnemyGetPlayerPos(type));
    ppos[1] += check_height;
    if (!EnemyClCheckHitOnlyWall(0, pos, ppos) && !EnemyClCheckHitOnlyWall(0, ppos, pos)) return 1;
    return 0;
}

// XBOX 0x0006f7e0 PC 0x0046b9d0
int EnemyCheckPlayerInSamePartition(EnemyPlayerType type, float *pos)
{
    int pp, mp;

    if (type == ENEMY_PLAYER_TYPE_NOTHING) return 0;
    pp = EnemyGetPartitionInScene(EnemyGetPlayerPos(type));
    mp = EnemyGetPartitionInScene(pos);
    return pp == mp;
}

/* ---------------------------------------------------------------- their weapons */

/* a GameItem. For Eileen always her handbag, whatever she holds */
// XBOX 0x0006f820 PC 0x0046ba10
int EnemyGetPlayersWeapon(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return ITEM_EMPTY;
    case ENEMY_PLAYER_TYPE_HEROINE:
        return ITEM_HANDBAG;
    }
    return playerw[trans_to_gtype(type)].weapon_kind;
}

/* Never Eileen, though the submachine gun is hers: see above. */
// XBOX 0x0006f870 PC 0x0046ba60
int EnemyIsPlayerWeaponGun(EnemyPlayerType type)
{
    int r = 0;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    switch (EnemyGetPlayersWeapon(type)) {
    case ITEM_HANDGUN:
    case ITEM_REVOLVER:
    case ITEM_SUBMACHINEGUN:
        r = 1;
        break;
    }
    return r;
}

/* A gun, or a weapon that can stab, unless he is just hitting with it in another way. */
// XBOX 0x0006f8b0 PC 0x0046baa0
int EnemyIsPlayerWeaponAiming(EnemyPlayerType type)
{
    BattleHit *bh;
    int r = 0;

    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    switch (EnemyGetPlayersWeapon(type)) {
    case ITEM_HANDGUN:
    case ITEM_REVOLVER:
    case ITEM_SUBMACHINEGUN:
        r = 1;
        break;
    case ITEM_CUTTER_KNIFE:
    case ITEM_WINE_BOTTLE_BROKEN:
    case ITEM_SCOOP:
    case ITEM_PICK_OF_DESPAIR:
        bh = en_playerinfo.pi[type].battle_hit;
        if (bh) {
            switch (BattleAttackAttributeGet(BattleHitGetKind(bh))) {
            case BAA_STAB:
            case BAA_SHOOT:
            case BAA_EXORCISM_SHOOT:
                r = 1;
                break;
            }
        } else {
            r = 1;
        }
        break;
    }
    return r;
}

/* ---------------------------------------------------------------- does he look this way? 1: exactly, -1: exactly away. XZ: height not counted

   BUG (original): for Eileen and Cynthia the three read player_ext_info[1].eye_pos and eye_dir, which nobody fills in, instead of asking
   EnemyGetPlayerEyePos and EnemyGetPlayerEyeDir. So the answer is always 0, as if she stood sideways to them. Those who ask about her (BUZZ,
   WALLMAN, JINMEN, TWINS) want to know whether it is below 0 or less: for them she never looks the other way. */

// XBOX 0x0006f9a0 PC 0x0046bb90
float EnemyGetPlayerDirDiff(EnemyPlayerType type, float *pos)
{
    sgVec4 vec;
    int gtype;

    if (type < ENEMY_PLAYER_TYPE_PLAYER || type >= ENEMY_PLAYER_TYPE_MAX) return 0.0f;
    gtype = trans_to_gtype(type);
    sgVector3Sub(vec, pos, player_ext_info[gtype].eye_pos);
    sgVector3Normalize(vec, vec);
    return sgVector3Dot(player_ext_info[gtype].eye_dir, vec);
}

// XBOX 0x0006fa20 PC 0x0046bc40
float EnemyGetPlayerDirDiffXZ(EnemyPlayerType type, float *pos)
{
    sgVec4 vec, dir;
    int gtype;

    if (type < ENEMY_PLAYER_TYPE_PLAYER || type >= ENEMY_PLAYER_TYPE_MAX) return 0.0f;
    gtype = trans_to_gtype(type);
    sgVector3Sub(vec, pos, player_ext_info[gtype].eye_pos);
    vec[1] = 0.0f;
    sgVector3Normalize(vec, vec);
    sgVectorCopy(dir, player_ext_info[gtype].eye_dir);
    dir[1] = 0.0f;
    sgVector3Normalize(dir, dir);
    return sgVector3Dot(dir, vec);
}

/* against a direction instead of a place: 1 if he looks along dir. Asked only about Henry */
// XBOX 0x0006fad0 PC 0x0046bd20
float EnemyGetPlayerDirDiff2XZ(EnemyPlayerType type, float *dir)
{
    sgVec4 vec, dir2;
    int gtype;

    if (type < ENEMY_PLAYER_TYPE_PLAYER || type >= ENEMY_PLAYER_TYPE_MAX) return 0.0f;
    gtype = trans_to_gtype(type);
    sgVectorCopy(vec, dir);
    vec[1] = 0.0f;
    sgVector3Normalize(vec, vec);
    sgVectorCopy(dir2, player_ext_info[gtype].eye_dir);
    dir2[1] = 0.0f;
    sgVector3Normalize(dir2, dir2);
    return sgVector3Dot(dir2, vec);
}

/* ---------------------------------------------------------------- their objects */

static sfObj *EnemyGetPlayerObj(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
    case ENEMY_PLAYER_TYPE_NPC:
        return 0;
    }
    return playerw[trans_to_gtype(type)].ch_obj;
}

// XBOX 0x0006fb70 PC 0x0046bdf0
void *EnemyGetPlayerCharacter(EnemyPlayerType type)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_NOTHING:
        return 0;
    }
    return playerw[trans_to_gtype(type)].obj;
}

/* 0 if obj is Henry's, else -1: Eileen and Cynthia have no ch_obj */
// XBOX 0x0006fbb0 PC 0x0046be30
int EnemyCheckPlayerObj(sfObj *obj)
{
    int i;

    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++) {
        if (obj == EnemyGetPlayerObj(i)) return i;
    }
    return ENEMY_PLAYER_TYPE_NOTHING;
}

// XBOX 0x0006fc00 PC 0x0046be90
void *EnemyGetPlayerCollideObj(EnemyPlayerType type)
{
    if (!EnemyIsPlayerExistence(type)) return 0;
    return &playerw[trans_to_gtype(type)].cld_obj;
}

// XBOX 0x0006fc60 PC 0x0046bf00
EnemyPlayerType EnemyCheckPlayerCollideObj(void *cld)
{
    int i;

    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++) {
        if (cld == EnemyGetPlayerCollideObj(i)) return i;
    }
    return ENEMY_PLAYER_TYPE_NOTHING;
}

/* ---------------------------------------------------------------- the nearest one. A dead one only if none is alive */

// XBOX 0x0006fcd0 PC 0x0046bf80
EnemyPlayerType EnemySearchNearestPlayer(float *pos)
{
    int i;
    int p, p_d;
    float d, dm, dm_d;

    p = ENEMY_PLAYER_TYPE_NOTHING;
    p_d = ENEMY_PLAYER_TYPE_NOTHING;
    dm = FLOAT_BIG;
    dm_d = FLOAT_BIG;
    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++) {
        if (EnemyIsPlayerExistence(i)) {
            d = EnemyMeasureTargetDistSq(EnemyGetPlayerPos(i), pos);
            if (EnemyIsPlayerDead(i)) {
                if (d < dm_d) {
                    p_d = i;
                    dm_d = d;
                }
            } else {
                if (d < dm) {
                    p = i;
                    dm = d;
                }
            }
        }
    }
    if (p == ENEMY_PLAYER_TYPE_NOTHING) {
        p = p_d;
        if (p == ENEMY_PLAYER_TYPE_NOTHING) p = ENEMY_PLAYER_TYPE_PLAYER;
    }
    return p;
}

/* only those with no wall between pos and their eyes. None: NOTHING */
// XBOX 0x0006fde0 PC 0x0046c070
EnemyPlayerType EnemySearchNearestPlayerWithHit(float *pos)
{
    int i;
    int p, p_d;
    float d, dm, dm_d;
    float *ppos;

    p = ENEMY_PLAYER_TYPE_NOTHING;
    p_d = ENEMY_PLAYER_TYPE_NOTHING;
    dm = FLOAT_BIG;
    dm_d = FLOAT_BIG;
    for (i = 0; i < ENEMY_PLAYER_TYPE_MAX; i++) {
        if (EnemyIsPlayerExistence(i)) {
            ppos = EnemyGetPlayerEyePos(i);
            if (!EnemyClCheckHitOnlyWall(0, pos, ppos)) {
                d = EnemyMeasureTargetDistSq(ppos, pos);
                if (EnemyIsPlayerDead(i)) {
                    if (d < dm_d) {
                        p_d = i;
                        dm_d = d;
                    }
                } else {
                    if (d < dm) {
                        p = i;
                        dm = d;
                    }
                }
            }
        }
    }
    if (p == ENEMY_PLAYER_TYPE_NOTHING) p = p_d;
    return p;
}

/* ---------------------------------------------------------------- from an enemy to one of them */

// XBOX 0x0006fef0 PC 0x0046c160
float EnemyPlayerDistance(sfObj *obj, EnemyPlayerType type)
{
    if (type == ENEMY_PLAYER_TYPE_PLAYER) return EnemyObjPlayerDistance(obj);
    return EnemyMeasureTargetDist(EnemyGetPlayerPos(type), EnemyObjCharaPos(obj));
}

// XBOX 0x0006ff30 PC 0x0046c1a0
float EnemyPlayerDistanceXZ(sfObj *obj, EnemyPlayerType type)
{
    return EnemyMeasureTargetDistXZ(EnemyGetPlayerPos(type), EnemyObjCharaPos(obj));
}

// XBOX 0x0006ff60 PC 0x0046c1d0
float EnemyPlayerDistanceY(sfObj *obj, EnemyPlayerType type)
{
    return sgMathAbsF(EnemyGetPlayerPos(type)[1] - EnemyObjCharaPos(obj)[1]);
}

/* the angle about y from the enemy toward him */
// XBOX 0x0006ffb0 PC 0x0046c210
float EnemyPlayerDirection(sfObj *obj, EnemyPlayerType type)
{
    sgVec4 vec;

    sgVector3Sub(vec, EnemyGetPlayerPos(type), EnemyObjCharaPos(obj));
    return sgVu0Atan(vec);
}

/* ---------------------------------------------------------------- tests for en_eventdrive.c: is pos within `angle` of the way he looks (ThisSide),
   or outside it (OtherSide)? */

// XBOX 0x0006fff0 PC 0x0046c270
int EnemyEDPlayerDirThisSide(void *data)
{
    EnemyPlayerDirectionDifferentData *pd = data;
    float d, c;

    d = EnemyGetPlayerDirDiff(pd->type, pd->pos);
    c = EnemyCosEasy(pd->angle);
    if (c <= d) return 1;
    return 0;
}

// XBOX 0x00070030 PC 0x0046c2b0
int EnemyEDPlayerDirOtherSide(void *data)
{
    EnemyPlayerDirectionDifferentData *pd = data;
    float d, c;

    d = EnemyGetPlayerDirDiff(pd->type, pd->pos);
    c = EnemyCosEasy(pd->angle);
    if (c >= d) return 1;
    return 0;
}

/* ---------------------------------------------------------------- moving him against his will. Not while Henry uses the sword */

/* Only Henry is really pushed. For the others it is only noted in compel_move, which has no effect: EnemyCollide reads it before it pushes anybody,
   and it is cleared before the next time. */

// XBOX 0x00070070 PC 0x0046c2f0
void EnemyPlayerPush(EnemyPlayerType type, float *move)
{
    float *cm;

    switch (type) {
    case ENEMY_PLAYER_TYPE_PLAYER:
        if (playerw[PLAYER_HENRY].sword_stat) return;
        PlayerUIMoveByPush(move);
        break;
    case ENEMY_PLAYER_TYPE_HEROINE:
    case ENEMY_PLAYER_TYPE_NPC:
        break;
    default:
        return;
    }
    cm = en_playerinfo.pi[type].compel_move;
    sgVector3Add(cm, cm, move);
}

/* these two: only Henry, and at once */
// XBOX 0x000700c0 PC 0x0046c350
void EnemyPlayerTurn(EnemyPlayerType type, float *rot)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_PLAYER:
        if (playerw[PLAYER_HENRY].sword_stat) return;
        PlayerSetAngleY(EnemyQuatToAngle(rot), 0);
        break;
    }
}

// XBOX 0x000700f0 PC 0x0046c380
void EnemyPlayerTurnAngle(EnemyPlayerType type, float rot)
{
    switch (type) {
    case ENEMY_PLAYER_TYPE_PLAYER:
        if (playerw[PLAYER_HENRY].sword_stat) return;
        PlayerSetAngleY(rot, 0);
        break;
    }
}

/* ---------------------------------------------------------------- the game's level */

// XBOX 0x00070120 PC 0x0046c3b0
int EnemyActionLevelNow(void) { return GameGetGameLevel(); }

/* as a bit, for GameObjEnemyData.dif */
// XBOX 0x00070130 PC 0x0046c3c0
int EnemyActionLevelNowShift(void)
{
    int level = 0;

    switch (EnemyActionLevelNow()) {
    case ACTION_LEVEL_BEGINNER: level = 1 << ACTION_LEVEL_BEGINNER; break;
    case ACTION_LEVEL_EASY: level = 1 << ACTION_LEVEL_EASY; break;
    case ACTION_LEVEL_NORMAL: level = 1 << ACTION_LEVEL_NORMAL; break;
    case ACTION_LEVEL_HARD: level = 1 << ACTION_LEVEL_HARD; break;
    case ACTION_LEVEL_MANIA: level = 1 << ACTION_LEVEL_MANIA; break;
    }
    return level;
}

// XBOX 0x00070190 PC 0x0046c420
int EnemyActionLevelIsOverNormal(void) { return EnemyActionLevelNow() > ACTION_LEVEL_NORMAL; }
// XBOX 0x000701a0 PC 0x0046c430
int EnemyIsGameOver(void) { return gamew.gameover != 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
