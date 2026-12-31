/* sh4/game/player/battle/player_battle_holy.c: the holy candles. Henry puts one down on the floor, in room 302 on what he looks at. While it burns it
   damages the ghosts and haunted places near it and lowers Eileen's curse (player_battle_curse.c).

   A candle burns for 100 seconds, much faster while it works against something, and a little more slowly while Henry is in another scene. candle_data
   has a row for every candle that burns anywhere; it is saved with the game. A candle in the scene he is in is also an object (HolyCandleWork). When
   he comes back into a scene, PlayerBattleHolySetScene makes the objects again.

   In _PLAYER_WORK, holy_kind is the holy item he uses and holy_stat how far he is (HOLY_STAT_...). */
#include "player_battle.h"
#include "sf_geometry.h"
#include "game_misc_item.h"
#include "game_event.h"

#define CANDLE_MODEL   WEAPON_FILE(0x50)
#define CANDLE_TEXTURE WEAPON_FILE(0x70)
#define FLAT_CANDLE_MAPHIT(scene) (FILE_RL_CANDLE + (((scene) - 1) << 16))      /* collision data for putting candles down in room 302 */

typedef struct {                                /* the memory of a candle's object */
    sfCharacter chr;                            /* 00 */
    PlayerHolyData *data;                       /* f0 its row in candle_data */
    int count;                                  /* f4 which picture of the flame is shown */
    int back;                                   /* f8 1: it works against something in this frame, and burns faster */
} HolyCandleWork;                               /* 0x100 bytes */

static sgVec4 tx_candle = { -20.8f, 10.14f, 6.6f, 1.0f };       /* where it is in his hand, and how it is turned (radians) */
static sgVec4 rx_candle = { -0.24685937f, 0.105225898f, 0.86069167f, 1.0f };

/* "I can't put it here..." */
static sfWork cant_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_ITEM }, { MCD_MSG_SUBTITLES }, { 0x16 }, { MCD_GO_END }, { MCD_LIST_END } };
static _EventDriver cant_event = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)cant_msg } };

static PlayerHolyData candle_data[PLAYER_HOLY_MAX];     /* a row with scene 0 is free */
static sfCharacter h_chr;                       /* the candle in his hand, while he puts it down */
static sfCharacter *chr;                        /* h_chr, or 0 if there is none */

static int PlayerBattleHolyItemCandleSetByData(PlayerHolyData *data);
static void PlayerBattleHolyItemCandleObj(sfObj *obj);
static void PlayerBattleHolyItemCandleRender(sfObj *obj);
static void PlayerBattleHolyItemCandleDestruct(sfObj *obj);

// XBOX 0x0013dcd0 PC 0x0053f7b0
static PlayerHolyData *get_free_data(void)
{
    int i;
    for (i = 0; i < PLAYER_HOLY_MAX; i++) {
        if (candle_data[i].scene == 0) return &candle_data[i];
    }
    return 0;
}

// XBOX 0x0013dd00
static int sfFrame30(int f);                    /* sys_env.h; this file's copy */

static void destruct_data(PlayerHolyData *data) { sgQzero(data, sizeof(PlayerHolyData)); }

// XBOX 0x0013dd70 PC 0x0053f7e0
void PlayerBattleHolyInitAtGameStart(void) { sgQzero(candle_data, sizeof(candle_data)); }

// XBOX 0x0013dd90 PC 0x0053f800
void PlayerBattleHolyRestoreData(PlayerHolyData *load_data) { memcpy(candle_data, load_data, sizeof(candle_data)); }

// XBOX 0x0013ddb0 PC 0x0053f820
void PlayerBattleHolyMakeData(PlayerHolyData *save_data) { memcpy(save_data, candle_data, sizeof(candle_data)); }

/* Henry comes into a scene: the candles he left there become objects again. On the long escalator (subway, scene 13) they are gone. */
// XBOX 0x0013ebd0 PC 0x00540780
void PlayerBattleHolySetScene(void)
{
    int i;
    int stage = gamew.stage;
    int scene = gamew.scene;

    for (i = 0; i < PLAYER_HOLY_MAX; i++) {
        if (candle_data[i].stage == stage && candle_data[i].scene == scene) {
            if (stage == GAME_STAGE_SUBWAY && scene == SCENE_SB13_ESCALATOR) destruct_data(&candle_data[i]);
            else if (!PlayerBattleHolyItemCandleSetByData(&candle_data[i])) destruct_data(&candle_data[i]);
        }
    }
}

/* Tells the candle obj that it works in this frame. */
// XBOX 0x0013ddd0 PC 0x0053f840
void PlayerBattleHolyCandleSetBack(sfObj *obj)
{
    HolyCandleWork *w;
    if (obj == 0) return;
    w = (HolyCandleWork *)obj->work_pt0;
    if (w == 0) return;
    w->back = 1;
}

/* Makes a new candle at pos_n, a point on the floor. Returns 0 if there is no object left for it. pos_n is changed: the middle of the model's axes is
   10 cm above its foot. */
// XBOX 0x0013e390 PC 0x0053fdc0
static int PlayerBattleHolyItemCandleSet(PlayerHolyData *data, float *pos_n)
{
    sfObj *obj;
    HolyCandleWork *w;
    sgVec4 q;

    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, PlayerBattleHolyItemCandleObj);
    obj->work_pt0 = sfObjWorkAllocate(obj, 0x100);
    w = (HolyCandleWork *)obj->work_pt0;
    data->time = 0.0f;
    data->time_bg = 0.0f;
    w->count = 0;
    w->data = data;
    w->back = 0;
    if (GameObjConstruct(obj, GAME_OBJ_TYPE_FOG)) {
        sfCharacterConstruct(&w->chr, sfFileArcGetAddress(CANDLE_MODEL), sfFileArcGetAddress(CANDLE_TEXTURE));
        pos_n[1] -= METER(0.1f);
        sfCharacterSetTrans(&w->chr, pos_n);
        sgVectorCopy(data->trans, pos_n);
        sgQuatFromAxisAngle(q, sg_vector_unit_x, RAD(90.0f));
        sfCharacterSetRot(&w->chr, q);
        GameObjSetRenderFunc(obj, PlayerBattleHolyItemCandleRender);
        GameObjSetDestructor(obj, PlayerBattleHolyItemCandleDestruct);
        data->stage = gamew.stage;
        data->scene = gamew.scene;
        return 1;
    }
    sfObjDestruct(obj);
    return 0;
}

/* The same for a candle that was put there before: its place and age are in data already. */
// XBOX 0x0013e4b0 PC 0x0053fee0
static int PlayerBattleHolyItemCandleSetByData(PlayerHolyData *data)
{
    sfObj *obj;
    HolyCandleWork *w;
    sgVec4 q;

    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, PlayerBattleHolyItemCandleObj);
    obj->work_pt0 = sfObjWorkAllocate(obj, 0x100);
    w = (HolyCandleWork *)obj->work_pt0;
    w->count = sgMathRandI() % 127;
    w->data = data;
    w->back = 0;
    if (GameObjConstruct(obj, GAME_OBJ_TYPE_FOG)) {
        sfCharacterConstruct(&w->chr, sfFileArcGetAddress(CANDLE_MODEL), sfFileArcGetAddress(CANDLE_TEXTURE));
        sfCharacterSetTrans(&w->chr, data->trans);
        sgQuatFromAxisAngle(q, sg_vector_unit_x, RAD(90.0f));
        sfCharacterSetRot(&w->chr, q);
        GameObjSetRenderFunc(obj, PlayerBattleHolyItemCandleRender);
        GameObjSetDestructor(obj, PlayerBattleHolyItemCandleDestruct);
        return 1;
    }
    sfObjDestruct(obj);
    return 0;
}

/* Puts a candle on the floor below pos, everywhere but in room 302. Returns 0 if it cannot: the place is forbidden (two areas in the subway, and
   scene 12 of the building), there is no floor within 50 cm below, or 30 candles burn already. */
// XBOX 0x0013e5a0 PC 0x0053ffe0
static int PlayerBattleHolyItemCandleConstruct(float *pos)
{
    sgLine line;
    sgVec4 pos_n;
    sgPlane plane;
    int hit;
    PlayerHolyData *data;
    int stage = gamew.stage;
    int scene = gamew.scene;
    int res;

    if (stage == GAME_STAGE_SUBWAY && scene == SCENE_SB07_ESCALATOR_TOP) {
        if (pos[2] > 5000.0f && pos[0] > 2350.0f) return 0;
    } else if (stage == GAME_STAGE_SUBWAY && scene == SCENE_SB14_TRAIN) {
        if (pos[2] > -200.0f && pos[2] < 500.0f && pos[0] > 5800.0f && pos[0] < 6200.0f) return 0;
    } else if (stage == GAME_STAGE_BUILDING && scene == SCENE_BD12_LIFTS) {
        return 0;
    }

    line.start[0] = pos[0];
    line.start[1] = pos[1] - METER(0.1f);
    line.start[2] = pos[2];
    line.end[0] = pos[0];
    line.end[1] = pos[1] + METER(0.5f);
    line.end[2] = pos[2];
    hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
    if (!hit) return 0;
    res = sgLineIntersectPlane(&line, &plane, pos_n);
    if (!res) return 0;

    data = get_free_data();
    if (!data) return 0;
    if (PlayerBattleHolyItemCandleSet(data, pos_n)) return 1;
    return 0;
}

/* One frame of a candle: it works, and it burns down. */
// XBOX 0x0013ddf0 PC 0x0053f860
static void PlayerBattleHolyItemCandleObj(sfObj *obj)
{
    HolyCandleWork *w = (HolyCandleWork *)obj->work_pt0;
    sgVec4 pos;

    sfCharacterGetTrans(&w->chr, pos);

    /* on the long escalator (subway, scene 13) it is carried along just as Henry is, and kept on the floor */
    if (gamew.stage == GAME_STAGE_SUBWAY && gamew.scene == SCENE_SB13_ESCALATOR && PlayerUIGet()->f_move > 0.0f) {
        int hit;
        sgPlane plane;
        sgLine line;
        sgVec4 tmp;
        float force;
        force = PlayerUIGet()->f_move * sfSysEnvSPF();
        pos[0] += force * sgMathSinF(PlayerUIGet()->f_dir);
        pos[2] += force * sgMathCosF(PlayerUIGet()->f_dir);
        sgVectorCopy(line.start, pos);
        sgVectorCopy(line.end, pos);
        line.start[1] -= METER(0.5f);
        line.end[1] += METER(0.5f);
        hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
        if (hit) {
            int res = sgLineIntersectPlane(&line, &plane, tmp);
            if (res) pos[1] = tmp[1] - METER(0.1f);
        }
        sfCharacterSetTrans(&w->chr, pos);
        sgVectorCopy(w->data->trans, pos);
    }

    /* It works from 40 cm above. time_bg makes up for the time while Henry was away, when it burned but did nothing: until that is used up it works
       twice as strongly. */
    pos[1] -= METER(0.4f);
    if (w->data->time_bg > 0.0f) {
        PlayerCurseSetHoly(pos, HOLY_DATA_TYPE_CANDLE, 2.0f, obj);
        w->data->time_bg -= 1.5f * sfSysEnvSPF();
        if (w->data->time_bg < 0.0f) w->data->time_bg = 0.0f;
    } else {
        PlayerCurseSetHoly(pos, HOLY_DATA_TYPE_CANDLE, 1.0f, obj);
    }

    if (w->back) {                              /* it works against something, and burns down faster */
        if (gamew.stage == GAME_STAGE_3LDK) w->data->time += 7.9f * sfSysEnvSPF();
        else w->data->time += 2.9f * sfSysEnvSPF();
    } else {
        w->data->time += sfSysEnvSPF();
    }
    if (w->data->time > 100.0f) {               /* burnt down */
        destruct_data(w->data);
        GameObjDestruct(obj);
    }
}

/* Draws the candle as short as it has burnt down, and its flame. */
// XBOX 0x0013e050 PC 0x0053fac0
static void PlayerBattleHolyItemCandleRender(sfObj *obj)
{
    HolyCandleWork *w = (HolyCandleWork *)obj->work_pt0;
    sgVec4 pos;
    sgBone *bone;
    sgVec4 scale;
    float perc;                                 /* how much of it is left */
    float lgt;                                  /* how bright the flame is; 128: fully */

    perc = (100.0f - w->data->time) / 100.0f;
    if (perc > 1.0f) perc = 1.0f;
    else if (perc < 0.0f) perc = 0.0f;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    scale[2] = perc;
    scale[3] = 1.0f;
    bone = sgAnimeBone(sfCharacterAnime(&w->chr), 0);
    sgBoneSetLocalScale(bone, scale);
    sgVectorCopy(pos, w->data->trans);
    pos[1] += 20.0 * (1.0 - perc);              /* keeps its foot on the floor, though it shrinks */

    if (w->data->time > 99.0f) {                /* the last second: the flame goes out */
        lgt = 100.0f - w->data->time;
        if (lgt < 0.0f) lgt = 0.0f;
        lgt *= 128.0f;
    } else {
        lgt = 128.0f;
    }
    sfCharacterSetTrans(&w->chr, pos);
    if (w->data->time < 99.6f) sfCharacterDraw(&w->chr);

    /* the flame. In room 302 one can see whether the candle works: then it flickers brightly, otherwise it has half the light */
    pos[1] -= METER(0.1f) + METER(0.25f) * perc;
    if (gamew.stage == GAME_STAGE_3LDK) {
        if (w->back) {
            float xa = 1.0f + 0.4f * sgMathRandF();
            float scl = 1.0f + 0.1f * sgMathRandF();
            PlayerCandleEffectDraw(pos, w->count, w->count, ftoi(lgt * xa), scl, scl);
        } else {
            PlayerCandleEffectDraw(pos, w->count, w->count, ftoi(0.5f * lgt), 1.0f, 1.0f);
        }
    } else {
        PlayerCandleEffectDraw(pos, w->count, w->count, ftoi(lgt), 1.0f, 1.0f);
    }
    w->count++;
    w->count = PlayerCandleEffectNextNum(w->count);
    w->back = 0;
}

// XBOX 0x000dc9e0 PC 0x0053fd10
static void PlayerBattleHolyItemCandleDestruct(sfObj *obj) { sfCharacterDestruct(&((HolyCandleWork *)obj->work_pt0)->chr); }

/* Henry puts a candle down, everywhere but in room 302. The item is used up when the candle stands; if it cannot be put there, a message says so, and
   he keeps it. */
// XBOX 0x0013e6e0 PC 0x00540110
static void set_candle(_PLAYER_WORK *p)
{
    PlayerAnimeSetNext(p, PLAYER_ANIME_SET_CANDLE);
    switch (p->holy_stat) {
    case HOLY_STAT_BEGIN:                       /* takes it in his hand */
        {
            sgBone *hand_bone;
            sgBone *h_bone;
            sgVec4 q;
            chr = &h_chr;
            sfCharacterConstruct(chr, sfFileArcGetAddress(CANDLE_MODEL), sfFileArcGetAddress(CANDLE_TEXTURE));
            hand_bone = sfCharacterBone(p->obj, PLAYER_BONE_HAND_L);
            h_bone = sgAnimeRoot(sfCharacterAnime(chr));
            sgBoneSetParent(h_bone, hand_bone);
            sgQuatFromEulerZXY(q, rx_candle);
            sgBoneSetLocalRot(h_bone, q);
            sgBoneSetLocalTrans(h_bone, tx_candle);
            p->holy_stat = HOLY_STAT_USE;
        }
        /* fall through */
    case HOLY_STAT_USE:                         /* puts it down: at frame 28 of the motion it leaves his hand */
        if (sgAnimeCurrentFrame(p->anim_frame) == sfFrame30(28)) {
            sgBone *h_bone;
            sgVec4 pos;
            h_bone = sgAnimeRoot(sfCharacterAnime(chr));
            sgBoneGetAbsTrans(h_bone, pos);
            if (PlayerBattleHolyItemCandleConstruct(pos)) {
                PlayerBattleHolyItemCharacterDestruct();
                PlayerSESetBattleGeneral(PLAYER_SE_CANDLE_SET, p);
                miscItemmenuEraseItemByKind(ITEM_HOLY_CANDLE);
            } else {
                EventDriverWakeUpEventText(&cant_event, 0);
            }
        }
        if (PlayerAnimeGetEnd(p)) p->holy_stat = HOLY_STAT_DONE;
        break;
    case HOLY_STAT_DONE:
    default:
        PlayerAnimeSetNext(p, PLAYER_ANIME_STAND);
        p->holy_stat = HOLY_STAT_NONE;
        p->holy_kind = ITEM_EMPTY;
        p->battle_stat = PB_STAT_NONE;
        PlayerBattleHolyItemCharacterDestruct();
        break;
    }
}

/* Draws the candle in his hand. */
// XBOX 0x0013e870 PC 0x005402e0
void PlayerBattleHolyItemCharacterDraw(_PLAYER_WORK *p)
{
    if (p->holy_stat) {
        if (chr) sfCharacterDraw(chr);
    } else {
        PlayerBattleHolyItemCharacterDestruct();
    }
}

/* Takes the candle out of his hand, if there is one. */
// XBOX 0x0013e290 PC 0x0053fd30
void PlayerBattleHolyItemCharacterDestruct(void)
{
    if (chr) {
        sfCharacterDestruct(chr);
        chr = 0;
    }
}

/* One frame of using a holy item, everywhere but in room 302. Only the candle does something; chrism and prayer end at once without any effect. */
// XBOX 0x0013e8b0 PC 0x00540320
void PlayerBattleHolyItemMain(_PLAYER_WORK *p)
{
    switch (p->holy_kind) {
    case ITEM_RED_CHRISM:
        p->holy_stat = HOLY_STAT_NONE;
        break;
    case ITEM_HOLY_CANDLE:
        set_candle(p);
        break;
    case ITEM_LOADS_PRAYER:
        p->holy_stat = HOLY_STAT_NONE;
        break;
    default:
        PlayerAnimeSetNext(p, PLAYER_ANIME_STAND);
        break;
    }
}

/* In room 302 a candle is put on what Henry looks at. For that the scene's collision data is changed for another set, which only four scenes
   have; in the others the message says that it cannot be put there. Returns 1 if the other data is in force: then restore_maphit must follow.
   The name is ours. */
// XBOX 0x0013e2b0
static int set_candle_maphit(void)
{
    int ret = 0;

    if (gamew.stage == GAME_STAGE_3LDK) {
        switch (gamew.scene) {
        case SCENE_RL00_LIVING_ROOM:
            sfMaphitSetTarget(sfFileArcGetAddress(FLAT_CANDLE_MAPHIT(SCENE_RL00_LIVING_ROOM)));
            ret = 1;
            break;
        case SCENE_RL01_BEDROOM:
            sfMaphitSetTarget(sfFileArcGetAddress(FLAT_CANDLE_MAPHIT(SCENE_RL01_BEDROOM)));
            ret = 1;
            break;
        case SCENE_RL02_BATHROOM:
            sfMaphitSetTarget(sfFileArcGetAddress(FLAT_CANDLE_MAPHIT(SCENE_RL02_BATHROOM)));
            ret = 1;
            break;
        case SCENE_RL03_STORE_ROOM:
            sfMaphitSetTarget(sfFileArcGetAddress(FLAT_CANDLE_MAPHIT(SCENE_RL03_STORE_ROOM)));
            ret = 1;
            break;
        default:
            EventDriverWakeUpEventText(&cant_event, 0);
            ret = 0;                            /* MATCH: ret is 0 already, but without this line 21 bytes differ, and with `return 0;` 95 */
            break;
        }
    }
    return ret;
}

/* back to the scene's own collision data */
static __inline void restore_maphit(void)
{
    GAME_MAPDATA *map = GameMapsetGetTable();
    if (map->collision) sfMaphitSetTarget(sfFileArcGetAddress(map->collision));
}

/* Room 302: puts a candle where Henry looks, at most 2.5 m away. If nothing is there it tries nine times more, each time a little further above and
   below that. Returns 0 if it cannot; then the message has been started, unless 30 candles burn already or there is no object left. */
// XBOX 0x0013e8f0 PC 0x00540360
static int PlayerBattleHolyItemCandleSet3LDK(void)
{
    sgLine line;
    sgVec4 pos_n;
    sgPlane plane;
    int hit;
    PlayerHolyData *data;

    if (!set_candle_maphit()) return 0;
    {
        sgVec4 pos_eye;
        sgVec4 cam_z, cam_y, cam_my;
        sgVec4 dir_n;
        int i;
        float prc;

        sfCameraGetPos(pos_eye);
        sfCameraGetDirZ(cam_z);
        sfCameraGetDirY(cam_y);
        sgVectorCopy(line.start, pos_eye);
        sgVector3Normalize(cam_z, cam_z);
        sgVector3Scale(cam_z, cam_z, METER(2.5f));
        sgVector3Normalize(cam_y, cam_y);
        sgVector3Scale(cam_y, cam_y, METER(2.5f));
        sgVector3Scale(cam_my, cam_y, -1.0f);

        sgVectorAdd(line.end, pos_eye, cam_z);
        hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
        if (!hit) {
            for (i = 1, prc = 0.025f; i < 10; i++, prc += 0.025f) {
                sgVector3Lerp(dir_n, cam_z, cam_y, prc);
                sgVectorAdd(line.end, pos_eye, dir_n);
                hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
                if (hit) break;
                sgVector3Lerp(dir_n, cam_z, cam_my, prc);
                sgVectorAdd(line.end, pos_eye, dir_n);
                hit = sfMaphitHybTestLineFrontHitPlane(&line, &plane);
                if (hit) break;
            }
        }
    }
    if (!hit) {
        restore_maphit();
        EventDriverWakeUpEventText(&cant_event, 0);
        return 0;
    }

    {
        int res = sgLineIntersectPlane(&line, &plane, pos_n);
        if (!res) {
            restore_maphit();
            EventDriverWakeUpEventText(&cant_event, 0);
            return 0;
        }
    }
    restore_maphit();

    data = get_free_data();
    if (!data) return 0;
    if (PlayerBattleHolyItemCandleSet(data, pos_n)) return 1;
    return 0;
}

/* Henry puts a candle down in room 302. He is not seen there, so there is no motion: it is done at once. */
// XBOX 0x0013eb40 PC 0x005406f0
static void set_candle_3ldk(_PLAYER_WORK *p)
{
    static int count = 0;                       /* never read */

    switch (p->holy_stat) {
    case HOLY_STAT_BEGIN:
        count = 0;
        if (PlayerBattleHolyItemCandleSet3LDK()) {
            p->holy_stat = HOLY_STAT_USE;
            miscItemmenuEraseItemByKind(ITEM_HOLY_CANDLE);
            PlayerSESetBattleGeneral(PLAYER_SE_CANDLE_SET, p);
        } else {
            p->holy_stat = HOLY_STAT_USE;
            PlayerSESetBattleGeneral(PLAYER_SE_CANDLE_FAILS, p);
        }
        break;
    case HOLY_STAT_USE:
    default:
        p->holy_stat = HOLY_STAT_NONE;
        p->holy_kind = ITEM_EMPTY;
        break;
    }
}

/* One frame of using a holy item in room 302. */
// XBOX 0x0013eba0 PC 0x00540750
void PlayerBattleHolyItemMain3LDK(_PLAYER_WORK *p)
{
    switch (p->holy_kind) {
    case ITEM_RED_CHRISM:
        p->holy_stat = HOLY_STAT_NONE;
        break;
    case ITEM_HOLY_CANDLE:
        set_candle_3ldk(p);
        break;
    case ITEM_LOADS_PRAYER:
        p->holy_stat = HOLY_STAT_NONE;
        break;
    default:
        p->holy_stat = HOLY_STAT_NONE;
        break;
    }
}

/* One frame for the candles in other scenes: they burn down too, by 0.8 seconds in each second. */
// XBOX 0x0013e320 PC 0x0053fd50
void PlayerBattleHolyItemProceedBG(void)
{
    int i;

    for (i = 0; i < PLAYER_HOLY_MAX; i++) {
        if (candle_data[i].scene != 0 && (candle_data[i].stage != gamew.stage || candle_data[i].scene != gamew.scene)) {
            candle_data[i].time += 0.8f * sfSysEnvSPF();
            if (candle_data[i].time > 100.0f) destruct_data(&candle_data[i]);
            else candle_data[i].time_bg += 0.8f * sfSysEnvSPF();
        }
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
