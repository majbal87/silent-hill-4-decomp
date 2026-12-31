/* sh4/game/player/effect/player_stick_effect.c: the club set on fire: a torch for the forest in the second half of the game. He lights it at a candle
   stand (ev_forest0_candlestand). It burns half a minute, or three minutes if the club has been soaked in oil, and goes on burning from scene
   to scene; other files ask PlayerStickCheckFire. Room 302 and another weapon put it out.
   Also a "general light" for other weapons: the stun gun's spark. Both use the same light. */
#include "player.h"
#include "enemy.h"
#include "sg_light.h"
#include "en_hit_effect.h"

#define EVENT_CLUB_OILED 1635                   /* event 2216 in room 302: "You soaked the end of the Torch in oil..." */

#define FIRE_KIND_DRY   0
#define FIRE_KIND_OILED 1                       /* a larger flame, which burns six times as long */
static int fire_kind;                           /* FIRE_KIND_... */
static struct {
    sgLight light;                              /* 00 */
    sgLight *l;                                 /* 48 = &light; 0: it is off */
    unsigned int id;                            /* 4c its number in sf_light.c */
} lwork;
static float fire_back;                         /* fire_time, kept by PlayerStickSuspend */
static float fire_time;                         /* seconds the fire still burns */
static sfObj *fire_obj;                         /* the flame */

static __inline void clear_light(void)
{
    if (lwork.l) {
        sfLightInactivateForBg(lwork.id);
        sfLightRemove(lwork.id);
        lwork.id = 0;
        lwork.l = 0;
    }
}

static __inline void init_lwork(void)
{
    lwork.l = 0;
    lwork.id = 0;
}

/* the flame at the end of the club, and its light on everything around, up to 5 m */
// XBOX 0x00144850 PC 0x005465c0
static void set_fire(void)
{
    float w;
    float h;
    sgBone *bone;
    sgVec4 local_pos = { 0.0f, 0.0f, 135.0f, 1.0f };        /* the club's end */
    sgVec4 pos;
    sgMat4 m;

    bone = sfCharacterBone(playerw[0].wp_chr, 0);
    if (fire_kind != FIRE_KIND_DRY) {
        w = 25.0f;
        h = 60.0f;
    } else {
        w = 17.0f;
        h = 40.0f;
    }
    fire_obj = EnemyEffectSetToach(bone, local_pos, w, h);
    lwork.l = &lwork.light;
    sgLightConstruct(lwork.l);
    sgLightSetType(lwork.l, SG_LIGHT_POINT);
    {
        sgVec4 col = { 0.89f, 0.67f, 0.542f, 1.0f };
        sgLightSetColor(lwork.l, col);
    }
    sgBoneGetAbsMatrix(bone, m);
    sgMatrixRotTransVector3(pos, m, local_pos);
    sgLightSetPosition(lwork.l, pos);
    sgLightSetFalloff(lwork.l, 100.0f, 1000.0f);
    lwork.id = sfLightAdd(lwork.l);
    sfLightActivateForBg(lwork.id);
}

// XBOX 0x001449c0 PC 0x00546700
static void remove_fire(void)
{
    if (fire_obj) {
        EnemyEffectToachChangeParent(fire_obj, 0);
        GameObjDestruct(fire_obj);
        fire_obj = 0;
    }
    clear_light();
}

/* A light at pos: full up to start, none from end on. Returns 0 if the light is in use already. */
// XBOX 0x00144a30 PC 0x00546770
int PlayerGeneralLightSet(float *pos, float *col, float start, float end)
{
    if (lwork.l) return 0;
    lwork.l = &lwork.light;
    sgLightConstruct(lwork.l);
    sgLightSetType(lwork.l, SG_LIGHT_POINT);
    sgLightSetColor(lwork.l, col);
    sgLightSetPosition(lwork.l, pos);
    sgLightSetFalloff(lwork.l, start, end);
    lwork.id = sfLightAdd(lwork.l);
    return 1;
}

// XBOX 0x00144ab0 PC 0x005467f0
void PlayerGeneralLightUpdatePos(float *pos)
{
    sgLightSetPosition(lwork.l, pos);
    sfLightUpdate(lwork.id, lwork.l);
}

// XBOX 0x00144ae0 PC 0x00546820
void PlayerGeneralLightOff(void) { clear_light(); }

// XBOX 0x00144b20 PC 0x00546860
void PlayerStickRemoveFire(void)
{
    remove_fire();
    fire_time = 0.0f;
    fire_back = 0.0f;
    fire_obj = 0;
    fire_kind = FIRE_KIND_DRY;
}

/* the same, but PlayerStickRestoreFire can bring it back: while he is busy with the sword (PlayerSwordStatMain) */
// XBOX 0x00144b50 PC 0x00546890
void PlayerStickSuspend(void)
{
    remove_fire();
    fire_back = fire_time;
    fire_time = 0.0f;
    fire_obj = 0;
    fire_kind = FIRE_KIND_DRY;
}

/* When a scene begins. The flame is made again if he holds the club in the forest; if it does not burn, PlayerStickSetEffect takes it away in the
   first frame. */
// XBOX 0x00144b80 PC 0x005468c0
void PlayerStickSetScene(void)
{
    init_lwork();
    fire_back = 0.0f;
    if (fire_obj) remove_fire();
    if (playerw[0].weapon_kind == ITEM_CLUB && StageInfoIsLatterHalf() && gamew.stage == GAME_STAGE_FOREST && playerw[0].wp_chr) {
        set_fire();
    } else {
        fire_time = 0.0f;
        fire_obj = 0;
        fire_kind = FIRE_KIND_DRY;
    }
}

// XBOX 0x00144bf0 PC 0x00546930
void PlayerStickSceneEnd(void)
{
    clear_light();
    fire_obj = 0;
}

/* Lights the club. Returns 1 if it burns now; it does only in the forest. */
// XBOX 0x00144c30 PC 0x00546970
int PlayerStickSetFire(void)
{
    int ret = 0;

    if (playerw[0].weapon_kind == ITEM_CLUB && StageInfoIsLatterHalf() && gamew.stage == GAME_STAGE_FOREST) {
        if (EVENT_FLAG_CHECK(EVENT_CLUB_OILED)) {
            fire_time = 180.0f;
            fire_kind = FIRE_KIND_OILED;
        } else {
            fire_kind = FIRE_KIND_DRY;
            fire_time = 30.0f;
        }
        ret = 1;
    }
    return ret;
}

/* The fire is back as PlayerStickSuspend found it. Returns 1 if it burns again. */
// XBOX 0x00144c90 PC 0x005469d0
int PlayerStickRestoreFire(void)
{
    int ret = 0;

    if (fire_back == 0.0f) return 0;
    if (fire_back < 0.0f) return 0;
    if (playerw[0].weapon_kind == ITEM_CLUB && StageInfoIsLatterHalf() && gamew.stage == GAME_STAGE_FOREST) {
        if (EVENT_FLAG_CHECK(EVENT_CLUB_OILED)) {
            fire_time = fire_back;
            fire_kind = FIRE_KIND_OILED;
        } else {
            fire_time = fire_back;
            fire_kind = FIRE_KIND_DRY;
        }
        ret = 1;
    }
    return ret;
}

/* Returns 1 if he holds the burning club. */
// XBOX 0x00144d00 PC 0x00546a60
int PlayerStickCheckFire(void)
{
    int ret = 0;
    if (playerw[0].weapon_kind == ITEM_CLUB && StageInfoIsLatterHalf() && gamew.stage == GAME_STAGE_FOREST) {
        if (fire_time > 0.0f) ret = 1;
    }
    return ret;
}

/* once a frame: the light goes with the club, and in the last ten seconds the fire dies down */
// XBOX 0x00144d40 PC 0x00546aa0
void PlayerStickSetEffect(void)
{
    if (playerw[0].weapon_kind == ITEM_CLUB && gamew.stage != GAME_STAGE_3LDK && gamew.stage != GAME_STAGE_TUNNEL) {
        if (fire_time > 0.0f) {
            if (!fire_obj) set_fire();
            if (lwork.l && playerw[0].wp_chr) {
                sgBone *bone;
                sgMat4 m;
                sgVec4 local_pos = { 0.0f, 0.0f, 135.0f, 1.0f };
                sgVec4 pos;
                bone = sfCharacterBone(playerw[0].wp_chr, 0);
                if (bone) {
                    sgBoneGetAbsMatrix(bone, m);
                    sgMatrixRotTransVector3(pos, m, local_pos);
                    sgLightSetPosition(lwork.l, pos);
                    sfLightUpdate(lwork.id, lwork.l);
                } else {
                    PlayerStickRemoveFire();
                    return;
                }
            }
            if (fire_time < 10.0f) {
                EnemyEffectToachChangeForce(fire_obj, fire_time / 10.0f);
                sgLightSetFalloff(lwork.l, 100.0f * (fire_time / 10.0f), 1000.0f * (fire_time / 10.0f));
                sfLightUpdate(lwork.id, lwork.l);
            } else {
                EnemyEffectToachChangeForce(fire_obj, 1.0f);
                sgLightSetFalloff(lwork.l, 100.0f, 1000.0f);
                sfLightUpdate(lwork.id, lwork.l);
            }
            fire_time -= sfSysEnvSPF();
            if (fire_time < 0.0f) {
                fire_time = 0.0f;
                if (fire_obj) remove_fire();
            }
        }
    } else {
        fire_time = 0.0f;
    }
    if (fire_time == 0.0f && fire_obj) remove_fire();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
