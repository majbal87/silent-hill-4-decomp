/* sh4/game/event/subway0/ev_sb_escalator.c: the escalators of the subway world: how they look and sound, and the events that carry Henry on them.

   There is one in scene 1, which carries nobody, and a pair each in scenes 7, 13, 14 and 22 (22 is 14 after the train has moved). The long pair of
   scene 13 joins scene 7, at its upper end, with scene 14 or 22. An event starts when Henry steps on, and ends only when he has reached the next
   scene. In 7, 14 and 22 the player has no say meanwhile; in 13 he can move as he likes. */
#define NO_PC_FLOATS            /* the game's file has no copy of the three numbers of sh4.h */
#include "ev_subway0.h"

typedef struct {
    sgVec4 pos;                                 /* 000 not used */
    float rot_y;                                /* 010 written, but nothing reads it */
    sfCharacter chara;                          /* 020 */
    sgAnime *anim;                              /* 110 */
} EscalatorWork;                                /* 0x120 bytes */

/* An escalator of scene 13: one model is drawn at the places of 14 bones of another. */
typedef struct {
    sgVec4 pos;                                 /* 000 not used */
    float rot_y;                                /* 010 written, but nothing reads it */
    sfCharacter chara;                          /* 020 one step */
    sfCharacter bone;                           /* 110 the bones that move */
    sgAnime *anim;                              /* 200 */
} LongEscalatorWork;                            /* 0x210 bytes */

/* the numbers of the 14 bones, by the escalator's direction: the same for both */
static unsigned char up_skh[14] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };
static unsigned char down_skh[14] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };

/* the events' numbers. In scene 13 each escalator has one event at either end: 0 at the top, 1 at the bottom */
#define EV_SB07_DOWN  3001
#define EV_SB07_UP    3002
#define EV_SB13_DOWN0 3005
#define EV_SB13_DOWN1 3006
#define EV_SB13_UP0   3007
#define EV_SB13_UP1   3008
#define EV_SB14_DOWN  3009
#define EV_SB14_UP    3010

#define ESCALATOR_SPEED METER(0.5f)             /* in a second, along the floor */

/* sfObj.kind of the escalators, as the scenes' lists give it; the other of each pair has kind 1 */
#define SB07_KIND_UP 0
#define SB13_KIND_DOWN 0
#define SB14_KIND_DOWN 0                        /* scene 22 too */

static int dummy_trgchk(sfObj *obj) { return 1; }
static int dummy_construct(sfObj *obj) { return 1; }
static int Sb07MoveExec(sfObj *obj);
static int Sb14MoveExec(sfObj *obj);
static int Sb13MoveConstruct(sfObj *obj);
static int Sb13MoveExec(sfObj *obj);
_EventDriver ev_sb07_es_down = { EV_SB07_DOWN, dummy_trgchk, dummy_construct, Sb07MoveExec };
_EventDriver ev_sb07_es_up = { EV_SB07_UP, dummy_trgchk, dummy_construct, Sb07MoveExec };
_EventDriver ev_sb14_es_down = { EV_SB14_DOWN, dummy_trgchk, dummy_construct, Sb14MoveExec };
_EventDriver ev_sb14_es_up = { EV_SB14_UP, dummy_trgchk, dummy_construct, Sb14MoveExec };
_EventDriver ev_sb13_es_down0 = { EV_SB13_DOWN0, dummy_trgchk, Sb13MoveConstruct, Sb13MoveExec };
_EventDriver ev_sb13_es_down1 = { EV_SB13_DOWN1, dummy_trgchk, Sb13MoveConstruct, Sb13MoveExec };
_EventDriver ev_sb13_es_up0 = { EV_SB13_UP0, dummy_trgchk, Sb13MoveConstruct, Sb13MoveExec };
_EventDriver ev_sb13_es_up1 = { EV_SB13_UP1, dummy_trgchk, Sb13MoveConstruct, Sb13MoveExec };

/* Makes an escalator where the scene's table has it: its files, and the animation that moves it. */
// XBOX 0x000f06a0 PC 0x004ed880
static void EscalatorConstruct(sfObj *obj, unsigned int model_id, unsigned int emt_id, unsigned int anime_id)
{
    GameObjFigureData *fig_wk;
    EscalatorWork *wk;

    if (!obj) return;
    fig_wk = GameObjGetWorkFigure(obj);
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(EscalatorWork));
    wk = (EscalatorWork *)obj->work_pt0;
    if (!wk) return;
    sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(model_id), sfFileArcGetAddress(emt_id));
    wk->anim = sfCharacterAnime(&wk->chara);
    sgAnimeSetPlayData(wk->anim, sfFileArcGetAddress(anime_id));
    if (fig_wk) {
        sgVec4 pos;
        pos[0] = fig_wk->x;
        pos[1] = fig_wk->y;
        pos[2] = fig_wk->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->chara, pos);
        wk->rot_y = fig_wk->rot;
    }
}

// XBOX 0x000f0770 PC 0x004ed940
void Sb01EscalatorExec(sfObj *obj)
{
    if (!obj) return;
    sgAnimeProcess(((EscalatorWork *)obj->work_pt0)->anim);
}

// XBOX 0x000f0790 PC 0x004ed960
void Sb01EscalatorConstruct(sfObj *obj) { EscalatorConstruct(obj, ARC(FILE_SB01, 5), ARC(FILE_SB01, 7), ARC(FILE_SB01, 6)); }

// XBOX 0x000f07b0 PC 0x004ed980
void Sb01EscalatorDestruct(sfObj *obj)
{
    if (!obj) return;
    sfCharacterDestruct(&((EscalatorWork *)obj->work_pt0)->chara);
}

// XBOX 0x000f07d0 PC 0x004ed9a0
void Sb01EscalatorDraw(sfObj *obj)
{
    if (!obj) return;
    sfCharacterDraw(&((EscalatorWork *)obj->work_pt0)->chara);
}

/* These, for scenes 7, 14 and 22, only choose the files, by obj->kind; exec, draw and end are those of scene 1. */
// XBOX 0x000f07f0 PC 0x004ed9c0
int Sb07EscalatorConstruct(sfObj *obj)
{
    if (!obj) return 1;
    if (obj->kind == SB07_KIND_UP) EscalatorConstruct(obj, ARC(FILE_SB07, 6), ARC(FILE_SB07, 10), ARC(FILE_SB07, 8));
    else EscalatorConstruct(obj, ARC(FILE_SB07, 5), ARC(FILE_SB07, 9), ARC(FILE_SB07, 7));
    return 1;
}

/* From scene 7 down to scene 13, which lies in the direction PI / 2. On the escalator that goes down Henry stands still and is carried; on the one that
   goes up he runs down against it, by himself. Until the scene ends the player's stick is not asked. */
// XBOX 0x000f0840 PC 0x004eda10
static int Sb07MoveExec(sfObj *obj)
{
    int rtv = 0;
    float move;

    if (obj) {
        if (EventInstEventNumber(EventObjEventinst(obj)) == EV_SB07_DOWN) {
            move = 0.0f;
            PlayerUIMoveByForce(PI / 2.0f, ESCALATOR_SPEED);
        } else if (EventInstEventNumber(EventObjEventinst(obj)) == EV_SB07_UP) {
            move = 0.9f;
        }
        PlayerUIMoveOver(PI / 2.0f, move);
    }
    if (gamew.scene != SCENE_SB07_ESCALATOR_TOP) rtv = 1;
    return rtv;
}

// XBOX 0x000f08d0 PC 0x004eda90
void Sb14EscalatorConstruct(sfObj *obj)
{
    if (!obj) return;
    if (obj->kind == SB14_KIND_DOWN) EscalatorConstruct(obj, ARC(FILE_SB14, 6), ARC(FILE_SB14, 10), ARC(FILE_SB14, 8));
    else EscalatorConstruct(obj, ARC(FILE_SB14, 5), ARC(FILE_SB14, 9), ARC(FILE_SB14, 7));
}

// XBOX 0x000f0920 PC 0x004edae0
void Sb22EscalatorConstruct(sfObj *obj)
{
    if (!obj) return;
    if (obj->kind == SB14_KIND_DOWN) EscalatorConstruct(obj, ARC(FILE_SB22, 6), ARC(FILE_SB22, 10), ARC(FILE_SB22, 8));
    else EscalatorConstruct(obj, ARC(FILE_SB22, 5), ARC(FILE_SB22, 9), ARC(FILE_SB22, 7));
}

/* The same from scene 14 or 22 up to scene 13, in the direction -PI / 2: carried on the one that goes up, running on the one that goes down. */
// XBOX 0x000f0970 PC 0x004edb30
static int Sb14MoveExec(sfObj *obj)
{
    int rtv = 0;
    float move;

    if (obj) {
        if (EventInstEventNumber(EventObjEventinst(obj)) == EV_SB14_DOWN) {
            move = 0.9f;
        } else if (EventInstEventNumber(EventObjEventinst(obj)) == EV_SB14_UP) {
            move = 0.0f;
            PlayerUIMoveByForce(-PI / 2.0f, ESCALATOR_SPEED);
        }
        PlayerUIMoveOver(-PI / 2.0f, move);
    }
    if (gamew.scene == SCENE_SB13_ESCALATOR) rtv = 1;
    return rtv;
}

// XBOX 0x000f0a00 PC 0x004edbc0
static void LongEscalatorConstruct(sfObj *obj, unsigned int model_id, unsigned int bone_id, unsigned int emt_id, unsigned int anime_id)
{
    GameObjFigureData *fig_wk;
    LongEscalatorWork *wk;

    if (!obj) return;
    fig_wk = GameObjGetWorkFigure(obj);
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(LongEscalatorWork));
    wk = (LongEscalatorWork *)obj->work_pt0;
    if (!wk) return;
    sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(model_id), sfFileArcGetAddress(emt_id));
    sfCharacterSetPointLightOff(&wk->chara, 1);
    sfCharacterConstruct(&wk->bone, sfFileArcGetAddress(bone_id), sfFileArcGetAddress(emt_id));
    wk->anim = sfCharacterAnime(&wk->bone);
    sgAnimeSetPlayData(wk->anim, sfFileArcGetAddress(anime_id));
    if (fig_wk) {
        sgVec4 pos;
        pos[0] = fig_wk->x;
        pos[1] = fig_wk->y;
        pos[2] = fig_wk->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->chara, pos);
        sfCharacterSetTrans(&wk->bone, pos);
        wk->rot_y = fig_wk->rot;
    }
}

// XBOX 0x000f0b10 PC 0x004edcd0
void Sb13LongEscalatorConstruct(sfObj *obj)
{
    if (!obj) return;
    if (obj->kind == SB13_KIND_DOWN) LongEscalatorConstruct(obj, ARC(FILE_SB13, 6), ARC(FILE_SB13, 8), ARC(FILE_SB13, 14), ARC(FILE_SB13, 12));
    else LongEscalatorConstruct(obj, ARC(FILE_SB13, 5), ARC(FILE_SB13, 7), ARC(FILE_SB13, 13), ARC(FILE_SB13, 11));
}

// XBOX 0x000f0b60 PC 0x004edd20
void Sb13LongEscalatorExec(sfObj *obj)
{
    if (!obj) return;
    sgAnimeProcess(((LongEscalatorWork *)obj->work_pt0)->anim);
}

/* only the 14 steps are drawn, not the model with the bones */
// XBOX 0x000f0b80 PC 0x004edd40
void Sb13LongEscalatorDraw(sfObj *obj)
{
    unsigned char *skh;
    LongEscalatorWork *wk;
    int i, num;
    sgVec4 pos;
    sgBone *anime_bone;

    if (!obj) return;
    wk = (LongEscalatorWork *)obj->work_pt0;
    if (obj->kind == SB13_KIND_DOWN) {
        skh = down_skh;
        num = 14;
    } else {
        skh = up_skh;
        num = 14;
    }
    for (i = 0; i < num; i++) {
        anime_bone = sfCharacterBone(&wk->bone, *skh);
        sgBoneGetAbsTrans(anime_bone, pos);
        sfCharacterSetTrans(&wk->chara, pos);
        sfCharacterDraw(&wk->chara);
        skh++;
    }
}

// XBOX 0x000f0bf0 PC 0x004eddc0
void Sb13LongEscalatorDestruct(sfObj *obj)
{
    LongEscalatorWork *wk;
    if (!obj) return;
    wk = (LongEscalatorWork *)obj->work_pt0;
    sfCharacterDestruct(&wk->chara);
    sfCharacterDestruct(&wk->bone);
}

/* Does nothing: the switch is empty. (upper_pos is near the lower end, and
   lower_pos near the upper one: y points down.) */
// XBOX 0x000f0c20 PC 0x004eddf0
static int Sb13MoveConstruct(sfObj *obj)
{
    static sgVec4 upper_pos = { -400.0f, -75.0f, -180.0f, 0.0f };     /* never read, nor is the next */
    static sgVec4 lower_pos = { -16445.0f, -8100.0f, 180.0f, 0.0f };

    if (!obj) return 1;
    switch (EventInstEventNumber(EventObjEventinst(obj))) {
    case EV_SB13_DOWN0:
    case EV_SB13_DOWN1:
        break;
    }
    return 1;
}

/* On the long escalators Henry is carried while the player can go on walking, and Eileen is carried too, wherever she is in the scene. Her
   direction slants by 45 degrees, hence 141.42, the root of 2 times 100: along the floor she is as fast as Henry. */
// XBOX 0x000f0c40 PC 0x004ede10
static int Sb13MoveExec(sfObj *obj)
{
    static sgVec4 up_dir = { -1.0f, -1.0f, 0.0f, 0.0f };
    static sgVec4 down_dir = { 1.0f, 1.0f, 0.0f, 0.0f };
    int rtv = 0;
    float dir;
    int num;
    float eil_sp;
    float *eil_dir;

    if (obj) {
        eil_sp = 100.0f;                        /* never used: both directions set it again */
        num = EventInstEventNumber(EventObjEventinst(obj));
        switch (num) {
        case EV_SB13_DOWN0:
        case EV_SB13_DOWN1:
            dir = PI / 2.0f;
            eil_sp = 141.42f;
            eil_dir = down_dir;
            break;
        case EV_SB13_UP0:
        case EV_SB13_UP1:
            dir = -PI / 2.0f;
            eil_sp = 141.42f;
            eil_dir = up_dir;
            break;
        }
        PlayerUIMoveByForce(dir, ESCALATOR_SPEED);
        EileenMoveByForceV(eil_dir, eil_sp);
    }
    if (gamew.scene != SCENE_SB13_ESCALATOR) rtv = 1;
    return rtv;
}

/* ---------------------------------------------------------------- the sound: with a place, from the object's place; in scene 13 without one */

// XBOX 0x000f0d10 PC 0x004edec0
void sb_escalator_se_by_pos_init(sfObj *obj)
{
    GameObjFigureData *fig_wk = GameObjGetWorkFigure(obj);

    if (fig_wk) {
        sgVec4 pos;
        pos[0] = fig_wk->x;
        pos[1] = fig_wk->y;
        pos[2] = fig_wk->z;
        pos[3] = 0.0f;
        sfSePosCallEx(SE_ESCALATOR, 1.0f, pos, 0, 0, METER(20.0f), 1);
    }
}

// XBOX 0x000f0d80 PC 0x004edf20
void sb_escalator_se_init(void) { sfSeCallEx(SE_ESCALATOR, 1.0f, 0.0f, 0, 1); }

void sb_escalator_se_exec(void) {}

// XBOX 0x000f0da0 PC 0x004edf40
void sb_escalator_se_by_pos_exec(sfObj *obj)
{
    GameObjFigureData *fig_wk = GameObjGetWorkFigure(obj);

    if (fig_wk) {
        sgVec4 pos;
        pos[0] = fig_wk->x;
        pos[1] = fig_wk->y;
        pos[2] = fig_wk->z;
        pos[3] = 0.0f;
        sfSePosChangeEx(SE_ESCALATOR, 1.0f, pos, 0, 0, METER(20.0f), 0);
    }
}

void sb_escalator_se_draw(void) {}

// XBOX 0x000f0e10 PC 0x004edfa0
void sb_escalator_se_end(void) { sfSeStop(SE_ESCALATOR, 0); }

/* 86, the first time Henry is in scene 13. From then on the doors from scenes 2, 5 and 7 lead to scene 25 instead of 4 (doorfunc_sb.c), and that lasts
   until the second half of the game. What "f05boss" means is not known. */
// XBOX 0x000f0e20 PC 0x004edfb0
static int set_f05boss_init(sfObj *obj)
{
    EVENT_FLAG_ON(EVENT_SB13_REACHED);
    return 1;
}
_EventDriver ev_sb13_flagset = { 86, 0, set_f05boss_init };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
