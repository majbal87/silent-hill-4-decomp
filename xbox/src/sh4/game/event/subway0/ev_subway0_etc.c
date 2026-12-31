/* sh4/game/event/subway0/ev_subway0_etc.c: the events of the subway world that are more than a text or a demo: Cynthia joins Henry, the way
   through the turnstiles, her voice when she has found the exit, the train that moves. Also the functions of three things in the scenes: the
   mannequin and its coin in scene 3, a lamp in scene 15. */
#include "ev_subway0.h"
#include "player_battle.h"

/* 74: from now on Cynthia comes along (cynthia.c). It never ends by itself, so CynthiaFollowingEnd comes when the scene ends. */
static int CynthiaFollowing(sfObj *obj) { return 0; }
_EventDriver ev_subway0_074 = { 74, 0, CynthiaFollowingInit, CynthiaFollowing, 0, CynthiaFollowingEnd };

/* ---------------------------------------------------------------- scene 3, after the telephone in the flat (EVENT_PHONE_OVER): a mannequin of a
   woman that holds out one hand, and the coin in it. dmy[8] and dmy[9] are what the scene's table says with IF_FLAG and IF_NOT_FLAG */

typedef struct {
    sfCharacter chara;                          /* 000 */
    sfCldObject cld_obj;                        /* 0f0 */
} ManequinWork;                                 /* 0x130 bytes */

// XBOX 0x000f1470 PC 0x004ee5f0
void Sb03ManequinConstruct(sfObj *obj)
{
    GameObjEventData *ow = GameObjGetWorkEvent(obj);
    ManequinWork *m;
    sfCldObject *cld;
    GameObjFigureData *fig;

    if (ow->dmy[OBJ_DMY_FLAG_CHECK].si) {
        if (!EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_CHECK].si)) {
            GameObjSetDestructor(obj, 0);
            GameObjDestruct(obj);
            return;
        }
    }
    if (ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si) {
        if (EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si)) {
            GameObjSetDestructor(obj, 0);
            GameObjDestruct(obj);
            return;
        }
    }
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(ManequinWork));
    m = (ManequinWork *)obj->work_pt0;
    if (m) {
        cld = &m->cld_obj;
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(&m->chara, sfFileArcGetAddress(ARC(FILE_SB03, 6)), sfFileArcGetAddress(ARC(FILE_SB03, 5)));
        sfCharacterSetShadowModel(&m->chara, sfFileArcGetAddress(ARC(FILE_SB03, 7)));
        sfCldObjectConstruct(cld);
        sfCharacterCldObjectCreate(&m->chara, cld);
        sfCldEntryObject(cld);
        if (fig) {
            sgVec4 pos;
            pos[0] = fig->x;
            pos[1] = fig->y;
            pos[2] = fig->z;
            pos[3] = 0.0f;
            sfCharacterSetTrans(&m->chara, pos);
        }
        GameObjEntryCharacter(obj, &m->chara);
    }
    EVENT_FLAG_ON(EVENT_SB03_MANNEQUIN);        /* a camera of this scene waits for it. So does event 82, but that has no driver */
}

void Sb03ManequinExec(sfObj *obj) {}
void Sb03ManequinDraw(sfObj *obj) {}

// XBOX 0x000f15c0 PC 0x004ee740
void Sb03ManequinDestruct(sfObj *obj)
{
    ManequinWork *m = (ManequinWork *)obj->work_pt0;

    if (m) {
        sfCldObjectDestruct(&m->cld_obj);
        sfCharacterDestruct(&m->chara);
        GameObjEntryCharacter(obj, 0);
    }
}

// XBOX 0x000f15f0 PC 0x004ee770
void Sb03CoinConstruct(sfObj *obj)
{
    GameObjEventData *ow = GameObjGetWorkEvent(obj);
    sfCharacter *chara;
    GameObjFigureData *fig;

    if (ow->dmy[OBJ_DMY_FLAG_CHECK].si) {
        if (!EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_CHECK].si)) {
            GameObjSetDestructor(obj, 0);
            GameObjDestruct(obj);
            return;
        }
    }
    if (ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si) {
        if (EVENT_FLAG_CHECK(ow->dmy[OBJ_DMY_FLAG_OFF_CHECK].si)) {
            GameObjSetDestructor(obj, 0);
            GameObjDestruct(obj);
            return;
        }
    }
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sfCharacter));
    chara = (sfCharacter *)obj->work_pt0;
    if (!chara) return;
    fig = GameObjGetWorkFigure(obj);
    sfCharacterConstruct(chara, sfFileArcGetAddress(ARC(FILE_EVENT_SB, 2)), sfFileArcGetAddress(ARC(FILE_EVENT_SB, 3)));
    if (fig) {
        sgVec4 pos;
        pos[0] = fig->x;
        pos[1] = fig->y;
        pos[2] = fig->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(chara, pos);
    }
}

void Sb03CoinExec(sfObj *obj) {}

// XBOX 0x000f1700 PC 0x004ee870
void Sb03CoinDraw(sfObj *obj)
{
    sfCharacter *chara = (sfCharacter *)obj->work_pt0;
    if (chara) {
        if (!EVENT_FLAG_CHECK(EVENT_SB03_COIN_TAKEN)) sfCharacterDraw(chara);
    }
}

void Sb03CoinDestruct(sfObj *obj)
{
    if (obj->work_pt0) sfCharacterDestruct((sfCharacter *)obj->work_pt0);
}

/* ---------------------------------------------------------------- the turnstiles, in scenes 4, 20 and 25. Henry uses the coin (84, 173: Lynch Street
   Line) or Cynthia's ticket (177: King Street Line) before one. A text, darkness, the sounds, and he stands on the other side; Eileen too if she is
   near. obj->kind says which turnstile and in which direction: 0 and 1 for the coin, 0 to 3 for the ticket */

typedef struct {
    sgVec4 dst;                                 /* 00 where Henry comes out */
    sgVec4 eil_dst;                             /* 10 and Eileen */
    float rot;                                  /* 20 which way they look then */
    float eil_rot;                              /* 24 */
    int bri;                                    /* 28 not used */
    int cnt;                                    /* 2c frames in this step */
} ThroughGateWork;                              /* 0x30 bytes */

/* sfObj.step_s: the text, then everything in the dark */
#define THROUGH_STEP_TEXT_INIT 0
#define THROUGH_STEP_TEXT 1
#define THROUGH_STEP_DARK 10
#define THROUGH_STEP_MOVE 11
#define THROUGH_STEP_WAIT 12
#define THROUGH_STEP_LIGHT 13
#define THROUGH_WITH_COIN 1                     /* use_coin */
#define THROUGH_WITH_TICKET 0

static void through_init(void)
{
    PlayerUIMotionStop();
    PlayerSetInvincible();
    GameGuiDispOff();
    GamePauseDisable();
}

/* use_coin: THROUGH_WITH_COIN at Lynch Street, THROUGH_WITH_TICKET, Cynthia's, at King Street. Returns 1 when it is over. */
// XBOX 0x000f1730 PC 0x004ee8a0
static int through_gate(sfObj *obj, int use_coin)
{
    int rtv = 0;
    ThroughGateWork *wk = (ThroughGateWork *)obj->work_pt0;
    _EventInst *inst;
    sgVec4 r;

    switch (obj->step_s) {
    case THROUGH_STEP_TEXT_INIT:                /* "You used the Lynch Street Line Coin."; whatever text the driver has does not count */
        inst = EventObjEventinst(obj);
        if (inst) {
            if (use_coin) EventInstSetValAddr(inst, 0, CoinOfLynchStreetLine_Use);
            else EventInstSetValAddr(inst, 0, CynthiasPass_Use);
            ev_cmn_init_mcd_val0(obj);
        }
        obj->step_s++;
    /* fall through */
    case THROUGH_STEP_TEXT:
        if (ev_cmn_exec_mcd(obj)) {
            GamePauseDisable();
            obj->step_s = THROUGH_STEP_DARK;
        }
        break;

    case THROUGH_STEP_DARK:                     /* a second until it is dark; then the coin, or at once the turnstile */
        sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
        if (wk->cnt++ >= sfSysEnvFPS()) {
            if (use_coin) {
                sfSeCallEx(SE_TURNSTILE_COIN, 1.0f, 0.0f, 0, 1);
                wk->cnt = 0;
            } else {
                sfSeCallEx(SE_TURNSTILE, 1.0f, 0.0f, 0, 1);
                wk->cnt = sfSysEnvFPS();        /* so that the next step does not wait */
            }
            obj->step_s++;
        }
        break;

    case THROUGH_STEP_MOVE:                     /* a second after the coin */
        if (wk->cnt++ >= sfSysEnvFPS()) {
            if (use_coin) sfSeCallEx(SE_TURNSTILE, 1.0f, 0.0f, 0, 1);
            PlayerSetLocalPos(wk->dst, PLAYER_HENRY);
            PlayerSetAngleY(wk->rot, PLAYER_HENRY);
            if (EileenIsWithHenry()) {
                /* BUG (original): the angle is meant for the y axis, not for z. With 0 it makes no difference; in the other direction Eileen is put
                   there upside down, and looks the wrong way */
                sgQuatFromAxisAngle(r, sg_vector_unit_z, wk->eil_rot);
                EileenWarp(gamew.stage, gamew.scene, wk->eil_dst, r);
            }
            wk->cnt = 0;
            obj->step_s++;
        }
        break;

    case THROUGH_STEP_WAIT:
        if (wk->cnt++ > sfSysEnvFPS() / 3) {
            wk->cnt = 0;
            obj->step_s++;
        }
        break;

    case THROUGH_STEP_LIGHT:
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        if (wk->cnt++ >= sfSysEnvFPS()) {
            wk->cnt = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

/* the player gets back what through_init took. Gotmode was not set there; stopping it does no harm. */
static void through_end(void)
{
    PlayerUIMotionStart();
    PlayerStopGotmode();
    PlayerStopInvincible();
    GameGuiDispOn();
    GamePauseEnable();
}

// XBOX 0x000f19b0 PC 0x004eeb20
static int ev_subway0_084_construct(sfObj *obj)
{
    static const sgVec4 lynch_pos[2] = { { 130.0f, 0.0f, 50.0f, 0.0f }, { -250.0f, 0.0f, -600.0f, 0.0f } };
    static const sgVec4 eil_lynch_pos[2] = { { 260.0f, 0.0f, -106.0f, 0.0f }, { -180.0f, 0.0f, -430.0f, 0.0f } };
    static const float lynch_rot[2] = { 0.0f, PI };
    static const float eil_lynch_rot[2] = { 0.0f, PI };
    void *adr;
    ThroughGateWork *wk;
    int kind;

    adr = sfObjWorkAllocateAlign16(obj, sizeof(ThroughGateWork));
    if (adr) {
        kind = (short)obj->kind;
        obj->work_pt0 = adr;
        wk = (ThroughGateWork *)adr;
        memset(wk, 0, sizeof(ThroughGateWork));
        sgVectorCopy(wk->dst, (float *)lynch_pos[kind]);
        wk->rot = lynch_rot[kind];
        sgVectorCopy(wk->eil_dst, (float *)eil_lynch_pos[kind]);
        wk->eil_rot = eil_lynch_rot[kind];
    }
    through_init();
    return 1;
}

// XBOX 0x000f1a60 PC 0x004eebd0
static int ev_subway0_084_exec(sfObj *obj)
{
    int rtv;
    rtv = through_gate(obj, THROUGH_WITH_COIN);
    return rtv;
}

// XBOX 0x000f1a40 PC 0x004eeca0
static int ev_subway0_084_end(sfObj *obj)
{
    through_end();
    return 1;
}
_EventDriver ev_subway0_084 = { 84, 0, ev_subway0_084_construct, ev_subway0_084_exec, 0, ev_subway0_084_end };

/* 173 is 84 for the scene that has the turnstiles in the second half of the game (20). Its own text is never shown:
   through_gate puts another in its place. */
static int ev_subway0_173_exec(sfObj *obj)
{
    int rtv;
    rtv = through_gate(obj, THROUGH_WITH_COIN);
    return rtv;
}
_EventDriver ev_subway0_173 = { 173, 0, ev_subway0_084_construct, ev_subway0_173_exec, 0, ev_subway0_084_end, 0, { (int)MsgSubway0_173 } };

// XBOX 0x000f1a70 PC 0x004eebe0
static int ev_subway0_177_construct(sfObj *obj)
{
    static const sgVec4 king_pos[4] = {
        { 130.0f, 0.0f, 50.0f, 0.0f }, { -250.0f, 0.0f, -600.0f, 0.0f }, { 150.0f, 0.0f, 1000.0f, 0.0f }, { -300.0f, 0.0f, 1600.0f, 0.0f }
    };
    static const sgVec4 eil_king_pos[4] = {
        { 260.0f, 0.0f, -106.0f, 0.0f }, { -180.0f, 0.0f, -430.0f, 0.0f }, { 25.0f, 0.0f, 1135.0f, 0.0f }, { -120.0f, 0.0f, 1490.0f, 0.0f }
    };
    static const float king_rot[4] = { 0.0f, PI, PI, 0.0f };
    static const float eil_king_rot[4] = { 0.0f, PI, PI, 0.0f };
    void *adr;
    ThroughGateWork *wk;
    int kind;

    adr = sfObjWorkAllocateAlign16(obj, sizeof(ThroughGateWork));
    if (adr) {
        kind = (short)obj->kind;
        obj->work_pt0 = adr;
        wk = (ThroughGateWork *)adr;
        memset(wk, 0, sizeof(ThroughGateWork));
        sgVectorCopy(wk->dst, (float *)king_pos[kind]);
        wk->rot = king_rot[kind];
        sgVectorCopy(wk->eil_dst, (float *)eil_king_pos[kind]);
        wk->eil_rot = eil_king_rot[kind];
    }
    through_init();
    return 1;
}

// XBOX 0x000f1b00 PC 0x004eec90
static int ev_subway0_177_exec(sfObj *obj)
{
    int rtv;
    rtv = through_gate(obj, THROUGH_WITH_TICKET);
    return rtv;
}

static int ev_subway0_177_end(sfObj *obj)
{
    through_end();
    return 1;
}
_EventDriver ev_subway0_177 = { 177, 0, ev_subway0_177_construct, ev_subway0_177_exec, 0, ev_subway0_177_end };

/* ---------------------------------------------------------------- 16, the first time in this part of scene 14: Cynthia's voice, with subtitles,
   while the player goes on */

#define VOICE_016 0x7633                        /* the stream */
#define VOICE_016_STEP_LOAD 0                   /* sfObj.step; after VOICE_016_STEP_PLAY the stream is over */
#define VOICE_016_STEP_PLAY 1

/* "...Henry, I found the exit." "Come to the turnstile..." "...Henry, I found the exit. Come to the turnstile..." "...Hurry, hurry...!" "It's
   him...!" "...He's coming!" */
static _SubtitleMessageData ev_016_mes[] = {
    { MES_PACK_SUBWAY, 22, 3.0f }, { MES_PACK_SUBWAY, 23, 2.0f }, { MES_PACK_SUBWAY, 24, 5.0f }, { MES_PACK_SUBWAY, 25, 3.0f },
    { MES_PACK_SUBWAY, 26, 2.0f }, { MES_PACK_SUBWAY, 27, 3.0f }, { -2, -1, 0.0f }
};

// XBOX 0x000f1b10 PC 0x004eecc0
static int ev_subway0_016_init(sfObj *obj)
{
    StreamReady(VOICE_016, SD_TRACK_AUTO);
    PlayableSubtitleHandlerInit();
    PlayableSubtitleMessageDataInit(ev_016_mes);
    return 1;
}

// XBOX 0x000f1b40 PC 0x004eecf0
static int ev_subway0_016_exec(sfObj *obj)
{
    int rtv = 0;
    int stream_end = 0;
    int subtitle_end = 0;

    switch (obj->step) {
    case VOICE_016_STEP_LOAD:
        if (StreamReadyOK()) {
            StreamPlay();
            obj->step++;
        }
        break;
    case VOICE_016_STEP_PLAY:
        if (StreamIsPlayEnd(VOICE_016)) obj->step++;
        break;
    default:
        stream_end = 1;
        break;
    }

    if (obj->step > VOICE_016_STEP_LOAD) subtitle_end = PlayableSubtitleCall();
    if (stream_end && subtitle_end) rtv = 1;
    return rtv;
}

// XBOX 0x000f1bb0 PC 0x004eed60
static int ev_subway0_016_end(sfObj *obj)
{
    PlayableSubtitleEnd();
    StreamStop(SD_FADE_AT_ONCE);
    return 1;
}
_EventDriver ev_subway0_016 = { 16, 0, ev_subway0_016_init, ev_subway0_016_exec, 0, ev_subway0_016_end };

/* ---------------------------------------------------------------- the train in scene 14: Henry puts the handle in its place, and the train moves on
   by one car. The station with the train there is another scene, 22; enemies and swords in the train go with it */

#define SB_TRAIN_WAY 3978.0f                    /* 19.9 m */
#define SE_TRAIN_HANDLE 50306                   /* these two are named after the moment they are played in: the handle has been put in its place */
#define SE_TRAIN_HAS_MOVED 50305                /* in the dark, before "The car moved about one car length." */

static int dummy(sfObj *obj) { return 1; }
static int ev_subway0_sb14_2224_exec(sfObj *obj) { return 1; }

// XBOX 0x000f1be0 PC 0x004eed80
static int ev_subway0_sb14_2224_end(sfObj *obj)
{
    static const sgVec4 train_move = { SB_TRAIN_WAY, 0.0f, 0.0f, 0.0f };

    sfSeCallEx(SE_TRAIN_HANDLE, 1.0f, 0.0f, 0, 1);
    GameSetNextScene(SCENE_SB22_TRAIN_MOVED);
    EnemyManageMoveScene(SCENE_SB14_TRAIN, SCENE_SB22_TRAIN_MOVED, EN_MOVESCENE_IN_SB14_TRAIN, (float *)train_move);
    PlayerSwordMoveScene(SCENE_SB14_TRAIN, SCENE_SB22_TRAIN_MOVED, EN_MOVESCENE_IN_SB14_TRAIN, (float *)train_move);
    return 1;
}
_EventDriver ev_subway0_sb14_2224 = { 2224, 0, dummy, ev_subway0_sb14_2224_exec, 0, ev_subway0_sb14_2224_end };

/* 3149, right after it, in scene 22: from the dark Henry and Eileen are put into the train, then "The car moved about one car length.", and the
   handle is gone. */
#define TRAIN_MOVED_STEP_BEGIN 0                /* sfObj.step */
#define TRAIN_MOVED_STEP_DARK 1
#define TRAIN_MOVED_STEP_LIGHT 2
#define TRAIN_MOVED_STEP_FADE_IN 3
#define TRAIN_MOVED_STEP_TEXT 4
#define TRAIN_MOVED_STEP_END 5

// XBOX 0x000f1c30 PC 0x004eedd0
static int ev_subway0_sb14_after_2224_exec(sfObj *obj)
{
    static sgVec4 pos = { 13500.0f, -10.0f, -920.0f, 0.0f };
    static sgVec4 eil_pos = { 12900.0f, -7.0f, -920.0f, 0.0f };
    int rtv = 0;

    switch (obj->step) {
    case TRAIN_MOVED_STEP_BEGIN:
        sfSeCallEx(SE_TRAIN_HAS_MOVED, 1.0f, 0.0f, 0, 1);
        sfFilterAutoFadeSetTarget(0x80, 1);     /* over at once if the picture is still dark from the change of scene, as is surely meant */
        obj->step++;
    /* fall through */
    case TRAIN_MOVED_STEP_DARK:
        if (sfFilterAutoFadeCheckEnd()) {
            PlayerSetLocalPos(pos, PLAYER_HENRY);
            if (EileenExistence() == EILEEN_IS_HERE) EileenWarp(GAME_STAGE_SUBWAY, SCENE_SB22_TRAIN_MOVED, eil_pos, sg_vector_unit_w);
            obj->step++;
        }
        break;
    case TRAIN_MOVED_STEP_LIGHT:
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        obj->step++;
        break;
    case TRAIN_MOVED_STEP_FADE_IN:
        if (sfFilterAutoFadeCheckEnd()) {
            ev_cmn_init_mcd_val0(obj);
            obj->step++;
        }
        break;
    case TRAIN_MOVED_STEP_TEXT:
        if (ev_cmn_exec_mcd(obj)) obj->step++;
        break;
    case TRAIN_MOVED_STEP_END:
        miscItemmenuEraseItemByKind(ITEM_HANDLE);
        rtv = 1;
        break;
    }
    return rtv;
}

static int ev_subway0_sb14_after_2224_end(sfObj *obj) { return 1; }
_EventDriver ev_subway0_sb14_2224_after = {
    3149, 0, dummy, ev_subway0_sb14_after_2224_exec, 0, ev_subway0_sb14_after_2224_end, 0, { (int)MsgSubway0_kings_driveroom_l_handle_used }
};

/* ---------------------------------------------------------------- the button in scene 15 that opens the train's doors: it is green once Henry has
   pressed it (event 85), for then this small lamp is drawn */

// XBOX 0x000f1d50 PC 0x004eef00
void sb15_button_init(sfObj *obj)
{
    sfCharacter *chara;
    GameObjFigureData *fig;
    sgVec4 pos;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(sfCharacter));
    chara = (sfCharacter *)obj->work_pt0;
    if (!chara) return;
    fig = GameObjGetWorkFigure(obj);
    sfCharacterConstruct(chara, sfFileArcGetAddress(ARC(FILE_SB15, 6)), sfFileArcGetAddress(ARC(FILE_SB15, 5)));
    pos[0] = fig->x;
    pos[1] = fig->y;
    pos[2] = fig->z;
    pos[3] = 0.0f;
    sfCharacterSetTrans(chara, pos);
}

void sb15_button_exec(sfObj *obj) {}

// XBOX 0x000f1de0 PC 0x004eef90
void sb15_button_draw(sfObj *obj)
{
    if (EVENT_FLAG_CHECK(EVENT_SB15_BUTTON_PRESSED)) {
        if (obj->work_pt0) sfCharacterDraw((sfCharacter *)obj->work_pt0);
    }
}

void sb15_button_end(sfObj *obj)
{
    if (obj->work_pt0) sfCharacterDestruct((sfCharacter *)obj->work_pt0);
}

/* ---------------------------------------------------------------- small ones */

/* Henry is at the train: from now on the map shows it. */
// XBOX 0x000f1e10 PC 0x004eefc0
static int train_on(sfObj *obj)
{
    if (StageInfoIsLatterHalf()) EVENT_FLAG_ON(EVENT_SB_TRAIN_ON_MAP_AGAIN);
    else EVENT_FLAG_ON(EVENT_SB_TRAIN_ON_MAP);
    return 1;
}
_EventDriver ev_sb14_map_train_on = { 0, 0, train_on };

/* for a camera in scene 7: only until Henry has got a horsewhip */
// XBOX 0x000f1e40 PC 0x004eeff0
int cam_horsewhip_trgchk(sfObj *obj) { return !GameItemFlagGet(ITEM_HORSEWHIP); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
