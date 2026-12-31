/* sh4/game/player/battle/player_spear.c: the eight spears of the last fight (scene 2 of the last stage). They stand around the room; Henry
   pulls them out one after the other and stabs them into Walter's real body, the giant at the back of the room (en_killer_last.c).

   PlayerSpearMain runs what he is doing with a spear right now (lwork.stat), in every frame in which his weapon is down and he uses no candle. A
   spear that he has pulled out is an item in his menu; using it there calls PlayerSpearStabCheck. */
#include "player_battle.h"
#include "sf_geometry.h"
#include "game_misc_item.h"
#include "en_killer.h"
#include "game_event.h"

/* lwork.stat: what Henry is doing. The numbers are the developers' */
enum { SPEAR_NORMAL, SPEAR_PULLSTART, SPEAR_PULL, SPEAR_PULLEND, SPEAR_STABSTART, SPEAR_STAB, SPEAR_STABEND, SPEAR_CANTPULL };
/* where a spear is: SpearWork.stat */
enum { SPEAR_IS_GONE, SPEAR_IS_STANDING, SPEAR_IS_PULLED, SPEAR_IS_ITEM, SPEAR_IS_STABBING, SPEAR_IS_IN_KILLER };
#define SPEAR_MAX 8
/* files of WEAPON_FILE */
#define SPEAR_MODEL  0x4e
#define SPEAR_SHADOW 0x4f
#define SPEAR_TEX    0x6f

typedef struct { float angle, x, z; } SpearPlace;       /* where Henry must stand, and which way he must look */
typedef struct { sgVec4 trans, rot; } SpearStart;       /* where a spear stands at first; rot is a quaternion */
typedef struct {
    int stat;                                   /* 000 */
    sfCharacter chr;                            /* 010 */
    sgVec4 trans;                               /* 100 */
    sgVec4 rot;                                 /* 110 */
    sfObj *obj;                                 /* 120 */
} SpearWork;                                    /* 0x130 bytes */

static SpearPlace ev_data[SPEAR_MAX + 1] = {    /* the last one: the body itself, for the stabbing */
    { 0.2f * PI, 1763.0f, 2427.0f },
    { 0.4f * PI, 2853.0f, 927.0f },
    { 0.6f * PI, 2853.0f, -927.0f },
    { 0.8f * PI, 1763.0f, -2427.0f },
    { 1.2f * PI, -1763.0f, -2427.0f },
    { 1.4f * PI, -2853.0f, -927.0f },
    { 1.6f * PI, -2853.0f, 927.0f },
    { 1.8f * PI, -1763.0f, 2427.0f },
    { 1.0f * PI, 0.0f, -2800.0f },
};
static SpearStart start_pos[SPEAR_MAX] = {
    { { 1764.17f, -348.61f, 2434.77f, 0.0f }, { -0.15119f, -0.85869f, -0.39532f, 0.2884f } },
    { { 2858.41f, -348.61f, 932.41f, 0.0f }, { -0.26606f, -0.7275f, -0.32928f, 0.53962f } },
    { { 2860.34f, -348.61f, -926.56f, 0.0f }, { -0.35481f, -0.5251f, -0.23093f, 0.73803f } },
    { { 1767.57f, -348.6f, -2432.17f, 0.0f }, { -0.40884f, -0.27134f, -0.10997f, 0.86417f } },
    { { -1765.58f, -348.6f, -2433.62f, 0.0f }, { 0.39543f, -0.28829f, -0.15139f, -0.85864f } },
    { { -2859.46f, -348.59f, -931.02f, 0.0f }, { 0.3293f, -0.53945f, -0.26617f, -0.72757f } },
    { { -2860.48f, -348.59f, 926.02f, 0.0f }, { 0.23094f, -0.73786f, -0.35488f, -0.5253f } },
    { { -1768.72f, -348.59f, 2431.39f, 0.0f }, { 0.10999f, -0.86409f, -0.40885f, -0.27157f } },
};
static _EventDriver message_cant_get = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)MsgCommon_ItemFull } };
static sfWork cant_pull_msg[6] = { { MCD_FUNC_PACK }, { MES_PACK_LAST }, { MCD_MSG_SUBTITLES }, { 17 }, { MCD_GO_END }, { MCD_LIST_END } };
static _EventDriver message_cant_pull = { 0, 0, ev_cmn_init_mcd_val0, ev_cmn_exec_mcd, 0, 0, 0, { (int)cant_pull_msg } };

static struct {
    int stat;                                   /* 0 SPEAR_... */
    int spear_num;                              /* 4 the spear he is busy with */
    float cantpull_time;                        /* 8 seconds since he gave up pulling */
    float cantstab_time;                        /* c seconds until he may stab again */
} lwork;
static SpearWork spears[SPEAR_MAX];

/* Returns how many spears are in the killer. */
int PlayerSpearFinishNum(void)
{
    int i;
    int ret;

    if (gamew.stage != GAME_STAGE_LAST || gamew.scene != SCENE_LS02_CHAMBER) return 0;
    ret = 0;
    for (i = 0; i < SPEAR_MAX; i++) {
        if (spears[i].stat == SPEAR_IS_IN_KILLER) ret++;
    }
    return ret;
}
static void PlayerSpearFinishAll(void);

static void PlayerSpearFinishOne(void)
{
    if (PlayerSpearFinishNum() == SPEAR_MAX) PlayerSpearFinishAll();
    EnemyKillerBodyStabSpear(&spears[lwork.spear_num].chr.root);
}

/* Called when all eight are in. It is empty. */
static void PlayerSpearFinishAll(void)
{
}

/* Draws the spears in the demo of the umbilical cord (ev_last0_demo.c), which is the only caller; otherwise they are drawn as objects. The part for
   spears in the killer never runs: at that time none is in him yet. */
// XBOX 0x00140320 PC 0x00541fb0
void PlayerSpearDraw(void)
{
    sfCharacter *chr = 0;
    sgBone *par = 0;
    int i;

    if (gamew.stage != GAME_STAGE_LAST || gamew.scene != SCENE_LS02_CHAMBER) return;
    if (spears[0].stat == SPEAR_IS_IN_KILLER) {
        chr = DemoGetsfCharacter(DEMO_CHARA_KILLER_LAST);
        if (chr) par = sfCharacterBone(chr, 10);
    }
    for (i = 0; i < SPEAR_MAX; i++) {
        if (spears[i].stat == SPEAR_IS_IN_KILLER && chr && par) sgBoneReplaceParent(&spears[i].chr.root, par);
        if (spears[i].stat == SPEAR_IS_STANDING || spears[i].stat == SPEAR_IS_IN_KILLER) sfCharacterDraw(&spears[i].chr);
    }
}

// XBOX 0x001403b0 PC 0x00542040
static void PlayerSpearObjUpdate(sfObj *obj)
{
    SpearWork *dw = &spears[obj->step];
    if (dw->stat != SPEAR_IS_IN_KILLER) {
        sfCharacterSetTrans(&dw->chr, dw->trans);
        sfCharacterSetRot(&dw->chr, dw->rot);
    }
}

// XBOX 0x00140400 PC 0x00542090
static void PlayerSpearObjDestruct(sfObj *obj)
{
    SpearWork *dw = &spears[obj->step];
    GameObjEntryCharacter(dw->obj, 0);
    sfCharacterDestruct(&dw->chr);
    dw->obj = 0;
    dw->stat = SPEAR_IS_GONE;
}

/* Makes the object of spear id; the object's step holds that number. Returns 0 if there is no room for another object. */
// XBOX 0x00140450 PC 0x005420e0
static int make_obj(int id)
{
    SpearWork *dw = &spears[id];
    SpearStart *sw = &start_pos[id];
    sfObj *obj;

    obj = sfObjAllocate();
    if (!obj) return 0;
    sfObjConstruct(obj, PlayerSpearObjUpdate);
    obj->step = id;
    if (GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT)) {
        sfCharacterConstruct(&dw->chr, sfFileArcGetAddress(WEAPON_FILE(SPEAR_MODEL)), sfFileArcGetAddress(WEAPON_FILE(SPEAR_TEX)));
        sfCharacterSetTrans(&dw->chr, sw->trans);
        sfCharacterSetRot(&dw->chr, sw->rot);
        sgVectorCopy(dw->trans, sw->trans);
        sgQuatCopy(dw->rot, sw->rot);
        GameObjSetDestructor(obj, PlayerSpearObjDestruct);
        sfCharacterSetShadowModel(&dw->chr, sfFileArcGetAddress(WEAPON_FILE(SPEAR_SHADOW)));
        GameObjEntryCharacter(obj, &dw->chr);
        dw->obj = obj;
        return 1;
    }
    sfObjDestruct(obj);
    return 0;
}

// XBOX 0x00140550 PC 0x00542200
void PlayerSpearInit(void)
{
    int i;

    lwork.stat = SPEAR_NORMAL;
    lwork.spear_num = 0;
    lwork.cantstab_time = 0.0f;
    for (i = 0; i < SPEAR_MAX; i++) {
        spears[i].stat = SPEAR_IS_STANDING;
        spears[i].obj = 0;
        make_obj(i);
    }
}

// XBOX 0x001405b0 PC 0x00542250
int PlayerSpearIsActive(void) { return lwork.stat != SPEAR_NORMAL; }

/* Returns the first spear that he carries, or -1. */
static int get_item_spear(void)
{
    int i;
    int ret = -1;

    for (i = 0; i < SPEAR_MAX; i++) {
        if (spears[i].stat == SPEAR_IS_ITEM) {
            ret = i;
            break;
        }
    }
    return ret;
}

// XBOX 0x001405c0 PC 0x00542260
int PlayerSpearCanStab(void)
{
    if (lwork.cantstab_time != 0.0f) return 0;
    return 1;
}

/* The player uses a spear from the menu. Returns 1 and begins the stab if Henry stands within 3 m of the body and looks at it. */
// XBOX 0x001405e0 PC 0x00542280
int PlayerSpearStabCheck(void)
{
    int ret = 0;

    if (gamew.stage == GAME_STAGE_LAST && gamew.scene == SCENE_LS02_CHAMBER && lwork.stat == SPEAR_NORMAL) {
        float dist;
        float xx;
        float zz;
        float dig;
        xx = ev_data[SPEAR_MAX].x - playerw[0].v_pos[0];
        zz = ev_data[SPEAR_MAX].z - playerw[0].v_pos[2];
        dist = sgMathSqrtF(xx * xx + zz * zz);
        dig = sgMathAbsF(sgMathAngleRegulateF(ev_data[SPEAR_MAX].angle - playerw[0].v_rot[1]));
        if (dist < METER(3.0f) && dig < RAD(72.0f)) {
            int spnum = get_item_spear();
            if (spnum != -1) {
                ret = 1;
                PlayerSetGotmode();
                PlayerUIMotionStop();
                PlayerWeaponRelease(PLAYER_HENRY);
                lwork.stat = SPEAR_STABSTART;
                lwork.spear_num = spnum;
                spears[lwork.spear_num].stat = SPEAR_IS_STABBING;
            }
        }
    }
    return ret;
}

/* Begins to pull a spear out, if he stands at one, looks at it, and the action button is pressed. With full pockets he only says so. */
// XBOX 0x00140730 PC 0x005423c0
static void spear_normal(void)
{
    int i;

    for (i = 0; i < SPEAR_MAX; i++) {
        if (spears[i].stat == SPEAR_IS_STANDING) {
            float dist;
            float xx;
            float zz;
            float dig;
            xx = ev_data[i].x - playerw[0].v_pos[0];
            zz = ev_data[i].z - playerw[0].v_pos[2];
            dist = sgMathSqrtF(xx * xx + zz * zz);
            dig = sgMathAbsF(sgMathAngleRegulateF(ev_data[i].angle - playerw[0].v_rot[1]));
            if (dist < METER(0.4f) && dig < RAD(45.0f) && GamePadChkTrg(0, KEY_ACTION)) {
                if (GameItemCheckPossessionFull()) {
                    EventDriverWakeUpEventText(&message_cant_get, 0);
                    return;
                }
                PlayerSetGotmode();
                PlayerUIMotionStop();
                PlayerWeaponRelease(PLAYER_HENRY);
                lwork.stat = SPEAR_PULLSTART;
                spears[i].stat = SPEAR_IS_PULLED;
                lwork.spear_num = i;
            }
        }
    }
}

/* He takes hold of the spear and turns to it. Before the fight has begun (EVENT_LAST_FIGHT_START) it does not move, and he gives up. */
// XBOX 0x00140870 PC 0x005424f0
static void spear_pullstart(void)
{
    sgVec4 target;
    sgVec4 nxt;
    float sf;
    float rpf;

    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_START);
    target[0] = ev_data[lwork.spear_num].x;
    target[1] = 20.2f;
    target[2] = ev_data[lwork.spear_num].z;
    sgVector3Lerp(nxt, playerw[0].v_pos, target, 0.2f);
    playerw[0].v_pos[0] = nxt[0];
    playerw[0].v_pos[2] = nxt[2];
    playerw[0].pos[0] = nxt[0];
    playerw[0].pos[2] = nxt[2];
    sf = sgMathAngleRegulateF(ev_data[lwork.spear_num].angle - playerw[0].v_rot[1]);
    rpf = 8.0f * sfSysEnvSPF();
    if (sgMathAbsF(sf) < rpf) playerw[0].v_rot[1] = ev_data[lwork.spear_num].angle;
    else if (sf > 0.0f) playerw[0].v_rot[1] += rpf;
    else playerw[0].v_rot[1] -= rpf;
    playerw[0].rot[1] = playerw[0].v_rot[1];
    if (PlayerAnimeGetEnd(&playerw[0])) {
        if (EVENT_FLAG_CHECK(EVENT_LAST_FIGHT_START)) {
            PlayerSESetBattleGeneral(PLAYER_SE_SPEAR_PULL, &playerw[0]);
            lwork.stat = SPEAR_PULL;
        } else {
            EventDriverWakeUpEventText(&message_cant_pull, 0);
            spears[lwork.spear_num].stat = SPEAR_IS_STANDING;
            lwork.stat = SPEAR_CANTPULL;
            lwork.cantpull_time = 0.0f;
        }
    }
}

// XBOX 0x00140a20 PC 0x00542660
static void spear_pull(void)
{
    sgBone *bone;
    float ftime;

    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_PULL);
    ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    if (ftime > 0.633f) PlayerFootControlBattleSlip(SLIP_FOOT_RIGHT);
    else if (ftime > 0.266f) PlayerFootControlBattleSlip(SLIP_FOOT_LEFT);
    bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
    sgBoneGetAbsTrans(bone, spears[lwork.spear_num].trans);
    sgBoneGetAbsRot(bone, spears[lwork.spear_num].rot);

    if (ftime > 0.8f) {                         /* it is out: from now on it is an item */
        lwork.stat = SPEAR_PULLEND;
        miscItemmenuGetItem(ITEM_ALESSAS_SPEAR);
        spears[lwork.spear_num].stat = SPEAR_IS_ITEM;
        GameObjEntryCharacter(spears[lwork.spear_num].obj, 0);
    }
}

// XBOX 0x00140b00 PC 0x00542750
static void spear_pullend(void)
{
    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_PULL);
    PlayerFootControlBattleSlip(SLIP_FOOT_RIGHT);
    if (PlayerAnimeGetEnd(&playerw[0])) {
        lwork.stat = SPEAR_NORMAL;
        PlayerStopGotmode();
        PlayerUIMotionStart();
        if (playerw[0].weapon_kind != ITEM_EMPTY) PlayerWeaponSet(PLAYER_HENRY, playerw[0].weapon_kind);
    }
}

// XBOX 0x00140b50 PC 0x005427a0
static void spear_stabstart(void)
{
    sgBone *bone;

    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_STAB);
    bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
    sgBoneGetAbsTrans(bone, spears[lwork.spear_num].trans);
    sgBoneGetAbsRot(bone, spears[lwork.spear_num].rot);
    sfCharacterSetTrans(&spears[lwork.spear_num].chr, spears[lwork.spear_num].trans);
    sfCharacterSetRot(&spears[lwork.spear_num].chr, spears[lwork.spear_num].rot);
    GameObjEntryCharacter(spears[lwork.spear_num].obj, &spears[lwork.spear_num].chr);
    PlayerSESetBattleGeneral(PLAYER_SE_CHANGE, &playerw[0]);
    lwork.stat = SPEAR_STAB;
}

/* He turns to the body and stabs, and the spear stays in it. */
// XBOX 0x00140ce0 PC 0x00542920
static void spear_stab(void)
{
    sgBone *bone;
    float ftime;

    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_STAB);
    bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
    sgBoneGetAbsTrans(bone, spears[lwork.spear_num].trans);
    sgBoneGetAbsRot(bone, spears[lwork.spear_num].rot);
    ftime = sgAnimeCurrentFloatFrame(playerw[0].anim_frame) * sfSysEnvSPF();
    if (!PlayerAnimeOverByRatio(&playerw[0], 0.4f)) {
        float sf;
        float rpf;
        float target;
        float xx;
        float zz;
        rpf = 8.0f * sfSysEnvSPF();
        xx = ev_data[SPEAR_MAX].x - playerw[0].v_pos[0];
        zz = ev_data[SPEAR_MAX].z - playerw[0].v_pos[2];
        target = sgMathAtan2F(xx, zz);
        sf = sgMathAngleRegulateF(target - playerw[0].v_rot[1]);
        if (sgMathAbsF(sf) < rpf) playerw[0].v_rot[1] = target;
        else if (sf > 0.0f) playerw[0].v_rot[1] += rpf;
        else playerw[0].v_rot[1] -= rpf;
        playerw[0].rot[1] = playerw[0].v_rot[1];
    } else if (ftime > 1.03) {
        lwork.stat = SPEAR_STABEND;
        miscItemmenuEraseItemByKind(ITEM_ALESSAS_SPEAR);
        spears[lwork.spear_num].stat = SPEAR_IS_IN_KILLER;
        PlayerSpearFinishOne();
        PlayerSESetBattleGeneral(PLAYER_SE_SPEAR_STAB, &playerw[0]);

        /* BUG (original): a small random turn and shift, surely for the spear, but it hangs on the body already. They only move
           the bone his weapon hangs on, which is empty now. */
        {
            sgBone *bone;
            sgVec4 q_s;
            sgVec4 q_n;
            sgVec4 p_s;
            bone = sfCharacterBone(playerw[0].obj, PLAYER_BONE_WEAPON);
            sgBoneGetAbsRot(bone, q_s);
            sgQuatFromAxisAngle(q_n, sg_vector_unit_x, 0.1f * sgMathRandFs());
            sgQuatMul(q_s, q_s, q_n);
            sgBoneSetAbsRot(bone, q_s);
            sgBoneGetAbsTrans(bone, p_s);
            p_s[1] += 8.0f * sgMathRandFs();
            sgBoneSetAbsTrans(bone, p_s);
            sgVectorCopy(spears[lwork.spear_num].trans, p_s);
            sgQuatCopy(spears[lwork.spear_num].rot, q_s);
        }
    }
}

// XBOX 0x00140c20 PC 0x00542870
static void spear_stabend(void)
{
    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_SPEAR_STAB);
    if (PlayerAnimeGetEnd(&playerw[0])) {
        PlayerStopGotmode();
        PlayerUIMotionStart();
        lwork.cantstab_time = 2.0f;
        if (playerw[0].weapon_kind != ITEM_EMPTY) PlayerWeaponSet(PLAYER_HENRY, playerw[0].weapon_kind);
        lwork.stat = SPEAR_NORMAL;
    }
}

// XBOX 0x00140c80 PC 0x005428c0
static void spear_cantpull(void)
{
    PlayerAnimeSetNext(&playerw[0], PLAYER_ANIME_STAND);
    lwork.cantpull_time += sfSysEnvSPF();
    if (lwork.cantpull_time > 0.4f) {
        lwork.stat = SPEAR_NORMAL;
        PlayerStopGotmode();
        PlayerUIMotionStart();
        if (playerw[0].weapon_kind != ITEM_EMPTY) PlayerWeaponSet(PLAYER_HENRY, playerw[0].weapon_kind);
    }
}

/* One frame. Returns 1 while Henry is busy with a spear and nothing else may move him. */
// XBOX 0x00140f50 PC 0x00542ba0
int PlayerSpearMain(void)
{
    if (lwork.cantstab_time != 0.0f) {
        lwork.cantstab_time -= sfSysEnvSPF();
        if (lwork.cantstab_time < 0.0f) lwork.cantstab_time = 0.0f;
    }
    if (playerw[0].battle_stat > PB_STAT_NONE || playerw[0].sword_stat > SWORD_STAT_NONE || playerw[0].damage > PLAYER_DAMAGE_NONE) return 0;
    switch (lwork.stat) {
    case SPEAR_NORMAL:
        spear_normal();
        break;
    case SPEAR_PULLSTART:
        spear_pullstart();
        break;
    case SPEAR_PULL:
        spear_pull();
        break;
    case SPEAR_PULLEND:
        spear_pullend();
        break;
    case SPEAR_STABSTART:
        spear_stabstart();
        break;
    case SPEAR_STAB:
        spear_stab();
        break;
    case SPEAR_STABEND:
        spear_stabend();
        break;
    case SPEAR_CANTPULL:
        spear_cantpull();
        break;
    default:
        lwork.stat = SPEAR_NORMAL;
        break;
    }
    if (lwork.stat != SPEAR_NORMAL) return 1;
    return 0;
}

// XBOX 0x00172250 PC 0x00401000
void PlayerSpearSceneEnd(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
