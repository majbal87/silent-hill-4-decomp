/* sh4/game/player/battle/player_battle_curse.c: the curse, which hurts Henry only because he is near something: a ghost, a Wheelman, a haunted place
   in room 302, or Eileen in one of her fits.

   Whatever hurts in this way sets a "spot" in every frame (PlayerCurseSetDamageSpot), a place that is worse the nearer he comes. In PlayerBattleMain
   PlayerCurseDamageSpotProc adds up what the spots do to him, and empties the list. The curse shows as red and as grain over the picture.

   Two things work against it. Both damage the one who set the spot, and PlayerCurseSetDamageSpot returns how much: a haunted place loses strength by
   it, a ghost gets it as exorcism_damage. Only the saint medallion also protects Henry, while he wears it. A holy candle does not. The candles tell
   in every frame where they are (PlayerCurseSetHoly); that counts from the end of PlayerBattleMain on. There is code for chrism and prayer too, but
   nothing in the game ever sets them.

   That the medallion protects him is decided in three places: in PlayerCurseSetDamageSpot, again in PlayerBattleMain, and for the stains of a ghost
   in en_ghoststain.c. Eileen reads the same spots, so one that the medallion takes from Henry does not hurt her either. */
#include "player_battle.h"
#include "game_filter.h"
#include "game_message.h"
#include "game_event.h"

typedef struct {
    sgVec4 center;                              /* 00 */
    float range;                                /* 10 how far it reaches */
    float c_damage;                             /* 14 the damage it does in a second, at its center */
    int mode;                                   /* 18 CURSE_SPOT_... */
    float red_dist;                             /* 1c */
} CurseSpotData;                                /* 0x20 bytes */
typedef struct {
    HolyDataType type;                          /* 00 always HOLY_DATA_TYPE_CANDLE */
    sfObj *obj;                                 /* 04 the candle */
    sgVec4 center;                              /* 08 */
    float mult;                                 /* 18 how strong it is: 1 or 2 */
} HolyData;                                     /* 0x1c bytes */
#define CURSE_SPOT_MAX 32
/* CurseSpotData.mode */
#define CURSE_SPOT_POINT 0                      /* full damage only at the center, and less from there to range */
#define CURSE_SPOT_WIDE  1                      /* full damage up to red_dist, and less from there to range */
#define CURSE_HOLY_MAX 32

/* curse_step: which of the messages about the curse in room 302 have been shown */
#define CURSE_STEP_NONE      0
#define CURSE_STEP_NEAR      1                  /* scenein_event */
#define CURSE_STEP_HURT      2                  /* damage_event too */
#define CURSE_STEP_MEDALLION 3                  /* and medaluse_event ... */
#define CURSE_STEP_CANDLE    4                  /* ... or candleuse_event ... */
#define CURSE_STEP_ALL       5                  /* ... or both */

/* The messages are texts of room 302. They are shown once each: when he comes near a haunted place (scenein), when he is nearer
   still (damage), and when the medallion or a candle works against one. */
static int room_battle_message_trgchk(sfObj *obj);
static void set_event_medaluse(void);
static void set_event_candleuse(void);
/* "Maybe I've been holding something that somehow weakened this..." */
static sfWork damage_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_3LDK }, { MCD_MSG_SUBTITLES }, { 0x117 }, { MCD_GO_END }, { MCD_LIST_END } };
/* "I'm getting a very bad feeling all over..." */
static sfWork scenein_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_3LDK }, { MCD_MSG_SUBTITLES }, { 0x116 }, { MCD_GO_END }, { MCD_LIST_END } };
/* "... It must be this medallion..." */
static sfWork medaluse_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_3LDK }, { MCD_MSG_SUBTITLES }, { 0x118 }, { MCD_GO_END }, { MCD_LIST_END } };
/* "... It must be this candle..." */
static sfWork candleuse_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_3LDK }, { MCD_MSG_SUBTITLES }, { 0x119 }, { MCD_GO_END }, { MCD_LIST_END } };
static _EventDriver damage_event = { 0, room_battle_message_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)damage_msg } };
static _EventDriver scenein_event = { 0, room_battle_message_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)scenein_msg } };
static _EventDriver medaluse_event = { 0, room_battle_message_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)medaluse_msg } };
static _EventDriver candleuse_event = { 0, room_battle_message_trgchk, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)candleuse_msg } };

static CurseSpotData spot_data[CURSE_SPOT_MAX];         /* the list that is being filled ... */
static int spot_data_num;
static CurseSpotData spot_bak[CURSE_SPOT_MAX];          /* ... and the one PlayerCurseDamageSpotProc added up last */
static int spot_data_num_bak;
static HolyData holy_data[CURSE_HOLY_MAX];              /* the same for the candles: being filled ... */
static int holy_data_num;
static HolyData holy_data_real[CURSE_HOLY_MAX];         /* ... and in force */
static int holy_data_num_real;
static float spot_total;                        /* the damage all spots did to him in the last frame */
static float nodist_total;                      /* the same for a whole second, as if he stood at the center of every spot */
static float spot_max;                          /* the damage of the worst spot ... */
static sgVec4 max_pos;                          /* ... and where it is */
static int scene_cnt;                           /* in each scene the first ten frames with spots do nothing */
static int red_mode;                            /* these two are for the next spot, see CurseSpotData.mode */
static float red_dist;
static float red_current;                       /* how red the picture is, 0 to 128; right after he is hurt up to 228 */
static float red_pow;                           /* the damage in a second, from which follows how red it should be */
static float medal_total;                       /* what the medallion took away in this frame */
static int saint_pow;                           /* set to 1 when the medallion works, and never read */
static int curse_step;                          /* CURSE_STEP_...; it is saved with the game */

/* The damage of a spot in a second: the full c_damage at its center, nothing from range on. Only the distance on the floor counts; if he is more than
   2 m higher or lower the spot does nothing, except in room 302 and the tunnel, where the height does not matter. The names of this
   function and of the next two are ours. */
// XBOX 0x00138450
static float power_by_dist(float *a, float *b, float range, float c_damage)
{
    float ret = 0.0f;
    sgVec4 sub;
    float dist;

    sgVector3Sub(sub, b, a);
    dist = sgMathSqrtF(sub[0] * sub[0] + sub[2] * sub[2]);
    if (sgMathAbsF(sub[1]) > METER(2.0f) && gameInAnotherWorld() == 1) return 0.0f;
    if (dist < range) {
        float dif = range - dist;
        if (dif < 0.0f) dif = 0.0f;
        ret = c_damage * (dif / range);
    }
    return ret;
}

/* the same, for one frame */
// XBOX 0x00138290
static float damage_by_dist(float *a, float *b, float range, float c_damage)
{
    float ret = 0.0f;
    sgVec4 sub;
    float dist;

    sgVector3Sub(sub, b, a);
    dist = sgMathSqrtF(sub[0] * sub[0] + sub[2] * sub[2]);
    if (sgMathAbsF(sub[1]) > METER(2.0f) && gameInAnotherWorld() == 1) return 0.0f;
    if (dist < range) {
        float dif = range - dist;
        if (dif < 0.0f) dif = 0.0f;
        ret = (c_damage * (dif / range)) * sfSysEnvSPF();       /* MATCH: the outer brackets; without them 6 bytes differ */
    }
    return ret;
}

/* the same for one frame, and for a spot of the mode CURSE_SPOT_WIDE: full damage up to red_dist */
// XBOX 0x00138360
static float damage_by_dist_red(float *a, float *b, float range, float c_damage, float red_dist)
{
    float ret = 0.0f;
    sgVec4 sub;
    float dist;

    sgVector3Sub(sub, b, a);
    dist = sgMathSqrtF(sub[0] * sub[0] + sub[2] * sub[2]);
    if (sgMathAbsF(sub[1]) > METER(2.0f) && gameInAnotherWorld() == 1) return 0.0f;
    if (dist < range) {
        if (dist < red_dist) {
            ret = c_damage * sfSysEnvSPF();
        } else {
            float dif = range - dist;
            if (dif < 0.0f) dif = 0.0f;
            ret = c_damage * dif / (range - red_dist) * sfSysEnvSPF();
        }
    }
    return ret;
}

// XBOX 0x00138de0 PC 0x0053a650
void PlayerCurseInitScene(void)
{
    red_pow = 0.0f;
    red_current = 0.0f;
    spot_max = 0.0f;
    scene_cnt = 0;
    PlayerCurseSpotClear();
    PlayerCurseHolyClear();
}

// XBOX 0x00138250 PC 0x00539840
void PlayerCurseSpotClear(void)
{
    spot_data_num = 0;
    spot_data_num_bak = 0;
    spot_total = 0.0f;
    red_pow = 0.0f;
    red_mode = CURSE_SPOT_POINT;
    nodist_total = 0.0f;
    medal_total = 0.0f;
}

// XBOX 0x00138510 PC 0x00539870
void PlayerCurseHolyClear(void) { holy_data_num = 0; }

/* The next spot does its full damage up to start_dist. */
// XBOX 0x00138520 PC 0x00539880
void PlayerCurseSetReduceMode(float start_dist)
{
    red_mode = CURSE_SPOT_WIDE;
    red_dist = start_dist;
}

/* Sets a spot for this frame. Returns the damage that candles or the medallion do to the one who sets it. With c_damage 0 it only asks what the
   candles do (EnemyBattleCheckExorcismDamage). */
// XBOX 0x00139090 PC 0x0053a8d0
float PlayerCurseSetDamageSpot(float *center, float range, float c_damage)
{
    CurseSpotData *ds;
    _PLAYER_WORK *p;

    if (spot_data_num >= CURSE_SPOT_MAX) {
        red_mode = CURSE_SPOT_POINT;
        return 0.0f;
    }
    if (PlayerBattleIsDisable()) {
        red_mode = CURSE_SPOT_POINT;
        return 0.0f;
    }

    /* He wears the medallion: if the spot reaches him, the medallion takes the damage and wears out, in room 302 four times as fast. The spot is
       still put into the list, but without damage. What it does to the one who set it depends on how near Henry is; candles do not count then. */
    if (GameItemPossessionNumberSum(ITEM_SAINT_MEDALLION) && GameItemDurability(ITEM_SAINT_MEDALLION) != 0.0f && GameItemIsEquipSaintMedallion()) {
        float holy_damage;
        int nn;
        p = &playerw[0];
        if (red_mode == CURSE_SPOT_WIDE) holy_damage = damage_by_dist_red(center, p->pos, range, c_damage, red_dist);
        else holy_damage = damage_by_dist(center, p->pos, range, c_damage);
        medal_total += holy_damage;
        if (holy_damage > 0.0f) {
            set_event_medaluse();
            miscItemmenuDecreaseDurability(ITEM_SAINT_MEDALLION);
            if (gamew.stage == GAME_STAGE_3LDK) {
                for (nn = 0; nn < 3; nn++) miscItemmenuDecreaseDurability(ITEM_SAINT_MEDALLION);
            }
            saint_pow = 1;
            ds = &spot_data[spot_data_num];
            sgVectorCopy(ds->center, center);
            ds->range = range;
            ds->c_damage = 0.0f;                /* mode and red_dist stay as they were; without damage that does not matter */
            spot_data_num++;
            red_mode = CURSE_SPOT_POINT;
            if (holy_damage < 0.01f) holy_damage = 0.01f;
            if (gamew.stage == GAME_STAGE_3LDK) return 4.0f * holy_damage;
            else return 1.5f * holy_damage;
        }
    }

    ds = &spot_data[spot_data_num];
    sgVectorCopy(ds->center, center);
    ds->range = range;
    ds->c_damage = c_damage;
    if (red_mode == CURSE_SPOT_WIDE) {
        ds->mode = CURSE_SPOT_WIDE;
        ds->red_dist = red_dist;
    } else {
        ds->mode = CURSE_SPOT_POINT;
        ds->red_dist = 0.0f;
    }
    spot_data_num++;
    red_mode = CURSE_SPOT_POINT;
    return PlayerCurseGetHolyTotal(center, range, c_damage);
}

// PC 0x005398a0. The Xbox program has it only inside PlayerCurseSetHoly, its one caller.
static void set_holy(float *center, HolyDataType type, float mult, sfObj *obj)
{
    HolyData *hs;

    if (holy_data_num < CURSE_HOLY_MAX) {
        hs = &holy_data[holy_data_num];
        sgVectorCopy(hs->center, center);
        hs->type = type;
        hs->obj = obj;
        hs->mult = mult;
        holy_data_num++;
    }
}

/* A candle works at center in this frame. type is always HOLY_DATA_TYPE_CANDLE: the candle's object is the only caller (player_battle_holy.c). */
// XBOX 0x00138540 PC 0x005398f0
void PlayerCurseSetHoly(float *center, HolyDataType type, float mult, sfObj *obj)
{
    if (!PlayerBattleIsDisable()) set_holy(center, type, mult, obj);
}

/* Returns the damage that all spots do to him in this frame, and empties the list. He is not hurt here: that is done by PlayerBattleMain. */
// XBOX 0x001385a0 PC 0x00539920
float PlayerCurseDamageSpotProc(_PLAYER_WORK *p)
{
    int i;
    float total = 0.0f;
    float dam;
    sgPolygon *pol;

    spot_total = 0.0f;
    nodist_total = 0.0f;
    if (spot_data_num == 0) {
        red_pow = 0.0f;
        red_mode = CURSE_SPOT_POINT;
        sgQzero(spot_bak, spot_data_num * sizeof(CurseSpotData));       /* clears nothing: the size is 0, here and below */
        spot_data_num_bak = 0;
        return total;
    }
    if (scene_cnt < 10) {
        scene_cnt++;
        red_pow = 0.0f;
        red_mode = CURSE_SPOT_POINT;
        spot_max = 0.0f;
        spot_data_num = 0;
        spot_data_num_bak = 0;
        sgQzero(spot_bak, spot_data_num * sizeof(CurseSpotData));
        return total;
    }

    spot_max = 0.0f;
    red_pow = 0.0f;
    sgVectorCopy(max_pos, sg_vector_zero);
    for (i = 0; i < spot_data_num; i++) {
        if (spot_data[i].mode == CURSE_SPOT_WIDE) {
            dam = damage_by_dist_red(p->pos, spot_data[i].center, spot_data[i].range, spot_data[i].c_damage, spot_data[i].red_dist);
        } else {
            dam = damage_by_dist(p->pos, spot_data[i].center, spot_data[i].range, spot_data[i].c_damage);
        }
        if (gameInAnotherWorld() == 1) {      /* only half of it if there is a wall in between */
            sgLine line;
            sgVectorCopy(line.start, p->pos);
            sgVectorCopy(line.end, spot_data[i].center);
            pol = sfMaphitHybTestLineFrontHit(&line);
            if (pol) dam *= 0.5f;
        }
        total += dam;
        nodist_total += spot_data[i].c_damage;
        red_pow += power_by_dist(p->pos, spot_data[i].center, spot_data[i].range, spot_data[i].c_damage);
        if (dam > spot_max) {
            spot_max = dam;
            sgVectorCopy(max_pos, spot_data[i].center);
        }
    }

    sgQcopy(spot_bak, spot_data, spot_data_num * sizeof(CurseSpotData));
    spot_data_num_bak = spot_data_num;
    spot_data_num = 0;
    spot_total = total;
    red_mode = CURSE_SPOT_POINT;
    return total;
}

// XBOX 0x001387c0 PC 0x00539e30
float PlayerCurseGetDamageTotal(void) { return spot_total; }

/* What the spots of the last frame did at pos, for one frame. Eileen means to ask for her own place, but passes a
   position that has no value yet (eil_battle.c). */
// XBOX 0x001387d0 PC 0x00539e40
float PlayerCurseGetDamageByPos(float *pos)
{
    int i;
    float total = 0.0f;
    float dam;
    sgPolygon *pol;

    if (spot_data_num_bak == 0) return total;
    for (i = 0; i < spot_data_num_bak; i++) {
        if (spot_bak[i].mode == CURSE_SPOT_WIDE) {
            dam = damage_by_dist_red(pos, spot_bak[i].center, spot_bak[i].range, spot_bak[i].c_damage, spot_bak[i].red_dist);
        } else {
            dam = damage_by_dist(pos, spot_bak[i].center, spot_bak[i].range, spot_bak[i].c_damage);
        }
        if (gameInAnotherWorld() == 1) {
            sgLine line;
            sgVectorCopy(line.start, pos);
            sgVectorCopy(line.end, spot_bak[i].center);
            pol = sfMaphitHybTestLineFrontHit(&line);
            if (pol) dam *= 0.5f;
        }
        total += dam;
    }
    return total;
}

// XBOX 0x001388c0 PC 0x0053a130
float PlayerCurseGetPowerNoDistTotal(void) { return nodist_total; }

/* Gives the place of the worst spot. Returns 0 if none reached him; but when there is no spot at all, the last worst one stays. */
// XBOX 0x001388d0 PC 0x0053a140
int PlayerCurseGetMaxSpot(float *pos)
{
    if (spot_max > 0.0f) {
        sgVectorCopy(pos, max_pos);
        return 1;
    }
    return 0;
}

/* The candles that have been set since the last call are in force from now on, for one frame. */
// XBOX 0x00138900 PC 0x0053a190
void PlayerCurseSetHolyAll(void)
{
    sgQcopy(holy_data_real, holy_data, sizeof(holy_data));
    holy_data_num_real = holy_data_num;
    holy_data_num = 0;
}

// XBOX 0x00139290 PC 0x0053aca0
float PlayerCurseGetHolyByPos(float *pos) { return PlayerCurseGetHolyTotal(pos, 0.0f, 0.0f); }

/* Returns the damage that the candles do to somebody at center in this frame. A candle works within 2 m, equally strong at any distance, and more
   than twice as strongly in room 302. range and c_damage are not used. */
// XBOX 0x00138e30 PC 0x0053a6a0
float PlayerCurseGetHolyTotal(float *center, float range, float c_damage)
{
    int i;
    float total = 0.0f;
    sgVec4 vsub;
    float dist;
    float dist_r;

    if (holy_data_num_real == 0) return total;
    for (i = 0; i < holy_data_num_real; i++) {
        switch (holy_data_real[i].type) {
        case HOLY_DATA_TYPE_CHRISM:             /* never set: within 5 m, less with the distance */
            sgVector3Sub(vsub, center, holy_data_real[i].center);
            dist = sgMathSqrtF(vsub[0] * vsub[0] + vsub[1] * vsub[1] + vsub[2] * vsub[2]);
            if (dist < METER(5.0f)) {
                dist_r = METER(5.0f) - dist;
                if (dist_r < 0.0f) dist_r = 0.0f;
                total += 30.0f * dist_r * holy_data_real[i].mult / METER(5.0f);
            }
            break;
        case HOLY_DATA_TYPE_CANDLE:
            sgVector3Sub(vsub, center, holy_data_real[i].center);
            dist = sgMathSqrtF(vsub[0] * vsub[0] + vsub[1] * vsub[1] + vsub[2] * vsub[2]);
            if (dist < METER(2.0f)) {
                if (gamew.stage == GAME_STAGE_3LDK) total += holy_data_real[i].mult * sfSysEnvSPF() * 8.01;
                else total += holy_data_real[i].mult * sfSysEnvSPF() * 3.01;
                set_event_candleuse();
                PlayerBattleHolyCandleSetBack(holy_data_real[i].obj);           /* it burns down faster while it works */
            }
            break;
        case HOLY_DATA_TYPE_PRAYER:             /* never set: works once, within 2 m */
            if (holy_data_real[i].obj->work_pt0[0].si == 0) {
                sgVector3Sub(vsub, center, holy_data_real[i].center);
                dist = sgMathSqrtF(vsub[0] * vsub[0] + vsub[1] * vsub[1] + vsub[2] * vsub[2]);
                if (dist < METER(2.0f)) {
                    total += 200.0f;
                    holy_data_real[i].obj->work_pt0[0].si = 1;
                }
            }
            break;
        }
    }
    return total;
}

/* The grain over the picture while the curse hurts him, by the damage he takes in a second: from 3 on it is at its strongest. The flashes in it get
   weaker again when they would go beyond 0x60. */
// XBOX 0x00138930 PC 0x0053a1c0
void PlayerCurseSetNoiseFilter(void)
{
    float dam = PlayerCurseGetDamageTotal() * itof(sfSysEnvFPS());
    int film;
    int flash;
    int slide;

    film = ftoi(128.0f * dam / 3.0f);
    flash = ftoi(64.0f * dam / 3.0f);
    if (flash > 0x60) flash = 0x40;
    if (film > 0x80) film = 0x80;
    slide = 0;
    GameFilterNoiseSetTarget(0x80, film, flash, slide, 0);
}

/* The picture gets red at once: he has just been hurt. */
// XBOX 0x001389d0 PC 0x0053a250
void PlayerCurseSet2DCurrent(float current) { red_current = current; }

/* What the curse looks like in this frame: red, by how strong it is where he stands. If no spot reaches him, but there is one in this scene of room
   302, the picture is blurred a little instead. While the medallion protects him there is grain. */
// XBOX 0x001389e0 PC 0x0053a260
void PlayerCurseSet2DEffect(void)
{
    int ipow;
    float a;
    float fpow;
    float m_pow;
    int m_nis;
    int m_fla;

    a = 128.0f * red_pow / 3.0f;                /* how red it should be */
    if (a > 128.0f) a = 128.0f;

    /* red_current is to follow a, by 100 in a second. BUG (original): it is compared with red_pow instead of a. So when the curse begins, the picture
       does not get red slowly: after a few frames at most it jumps to a. From then on red_current goes up and down by 3 from frame to frame. Later
       changes are slow, up and down, as it was meant. */
    fpow = sgMathAbsF(red_current - red_pow);
    if (fpow < 100.0f * sfSysEnvSPF()) {
        red_current = a;
    } else if (red_current < a) {
        red_current += 100.0f * sfSysEnvSPF();
    } else {
        red_current -= 100.0f * sfSysEnvSPF();
    }

    if (red_current != 0.0f) {
        ipow = ftoi(red_current);
        if (ipow != 0) {
            GameFilterControlSet(GAME_FILTER_TYPE_BLOODEDGE, ipow);     /* the PC version takes only two thirds of it */
            GameFilterControlSet(GAME_FILTER_TYPE_REDOUT, ipow / 16);
        }
    } else if (gamew.stage == GAME_STAGE_3LDK && nodist_total > 0.0f && medal_total == 0.0f) {
        a = 3.0f * nodist_total;
        ipow = ftoi(a);
        if (ipow > 0x30) ipow = 0x30;
        if (ipow > 0) GameFilterControlSet(GAME_FILTER_TYPE_SHADE_BL, ipow);
    }
    red_pow = 0.0f;

    if (medal_total > 0.0f) {
        m_pow = 128.0f * (medal_total * itof(sfSysEnvFPS()));
        m_nis = ftoi(m_pow / 3.0f);
        if (m_nis > 0x80) m_nis = 0x80;
        m_fla = m_nis / 3;
        GameFilterNoiseSetTarget(0x80, m_nis, m_fla, 0, 0);
    }
    medal_total = 0.0f;
}

// XBOX 0x00138be0 PC 0x0053a460
void PlayerCurseStepSet(int step)
{
    if (step < CURSE_STEP_NONE) step = CURSE_STEP_NONE;
    else if (step > CURSE_STEP_ALL) step = CURSE_STEP_ALL;
    curse_step = step;
}

// XBOX 0x00138c00 PC 0x0053a480
int PlayerCurseStepGet(void) { return curse_step; }

/* Would keep the messages back in the bedroom (scene 2) while the scene in which he wakes up may still begin. Never called: the events are started
   without asking it (the 0 of EventDriverWakeUpEventText). */
// XBOX 0x00138c10 PC 0x0053a490
static int room_battle_message_trgchk(sfObj *obj)
{
    if (gamew.stage == GAME_STAGE_3LDK && gamew.scene == SCENE_RL01_BEDROOM) {
        if (WakuupDemoCheckEnable() == 1) return 0;
    }
    return ev_cmn_trgchk_mcd(obj);
}

/* The medallion works against a haunted place for the first time. Only after CURSE_STEP_HURT. */
// XBOX 0x00138c40 PC 0x0053a4c0
static void set_event_medaluse(void)
{
    if (gamew.stage == GAME_STAGE_3LDK && (curse_step == CURSE_STEP_HURT || curse_step == CURSE_STEP_CANDLE)) {
        EventDriverWakeUpEventText(&medaluse_event, 0);
        if (curse_step == CURSE_STEP_HURT) curse_step = CURSE_STEP_MEDALLION;
        else curse_step = CURSE_STEP_ALL;
    }
}

/* the same for a candle */
// XBOX 0x00138c80 PC 0x0053a500
static void set_event_candleuse(void)
{
    if (gamew.stage == GAME_STAGE_3LDK && (curse_step == CURSE_STEP_HURT || curse_step == CURSE_STEP_MEDALLION)) {
        EventDriverWakeUpEventText(&candleuse_event, 0);
        if (curse_step == CURSE_STEP_HURT) curse_step = CURSE_STEP_CANDLE;
        else curse_step = CURSE_STEP_ALL;
    }
}

/* The first two messages, in the second half of the game: when a haunted place reaches him, and when he is within 2 m of it. The 4.5 m asked for in
   the first case make no difference: no haunted place reaches further than 3 m (phenom_data.c). */
// XBOX 0x00138cc0 PC 0x0053a540
void PlayerCurseSetMessageEvent(void)
{
    if (gamew.stage != GAME_STAGE_3LDK) return;
    if (StageInfoIsLatterHalf() && nodist_total != 0.0f) {
        switch (curse_step) {
        case CURSE_STEP_NONE: {
            sgVec4 mspot_pos;
            if (PlayerCurseGetMaxSpot(mspot_pos)) {
                float xx = mspot_pos[0] - playerw[0].pos[0];
                float zz = mspot_pos[2] - playerw[0].pos[2];
                if (xx * xx + zz * zz < 900.0f * 900.0f) {
                    curse_step = CURSE_STEP_NEAR;
                    EventDriverWakeUpEventText(&scenein_event, 0);
                }
            }
            break;
        }
        case CURSE_STEP_NEAR: {
            sgVec4 mspot_pos;
            if (PlayerCurseGetMaxSpot(mspot_pos)) {
                float xx = mspot_pos[0] - playerw[0].pos[0];
                float zz = mspot_pos[2] - playerw[0].pos[2];
                if (xx * xx + zz * zz < METER(2.0f) * METER(2.0f)) {
                    curse_step = CURSE_STEP_HURT;
                    EventDriverWakeUpEventText(&damage_event, 0);
                }
            }
            break;
        }
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
