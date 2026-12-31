/* sh4/game/room/phenom_control.c: the haunted places ("phenomena") of Henry's flat in the second half of the game: when each of them starts, gets
   weaker and is over, and how that is counted. What each looks like is in its own file; phenom_data.c has the table of all.

   PhenomControlSet is an object in each of the flat's four rooms (scenes 1 to 4). When Henry comes into a room, it may start one more phenomenon
   (PhenomUpdate) and makes the objects of those that belong to this room (PhenomSetAll). In every frame it lets those that are on in this room hurt
   him (player_battle_curse.c), takes from their strength what a candle or the medallion does to them, and lets time pass for all of them.

   A phenomenon starts with the strength ("level") PHENOM_LEVEL_MAX. After PHENOM_TIME_FULL it fades by itself. When nothing is left it is over:
   driven out, if candle and medallion had enough part in it (pw_not_curse), or else not (pw_curse). Two of the endings need at least four of
   five to be driven out (PhenomGetCurseForEnding, asked by event_epi.c). */
#include "game_room.h"
#include "pc_d3d.h"
#include "player_battle.h"
#include "sg_terender.h"
#include "sys_sound.h"
#include <stdio.h>
#include <d3d8.h>

#define PHENOM_TIME_FULL 9000                   /* frames (5 minutes): so long a phenomenon keeps its strength, if nothing drives it out */
#define PHENOM_TIME_FADE 3000.0f                /* frames: then it goes down to 0 in this time */
#define PHENOM_DAMAGE_DRIVEN_OUT 3000.0f        /* with so much taken by candles and medallion it counts as driven out */
#define PHENOM_TIME_AWAY 1800                   /* frames (1 minute): so long Henry must have been away for a new one to start */
#define MARK_MAX 5

/* the steps of PhenomSetAll */
#define SET_STEP_BEGIN          0
#define SET_STEP_WAIT_FILES     1
#define SET_STEP_END            2
/* the steps of PhenomControlSet */
#define CONTROL_STEP_BEGIN      0
#define CONTROL_STEP_RUN        1
#define CONTROL_STEP_MENU       2               /* the developers' test menu; never reached */
#define CONTROL_STEP_OFF        999             /* the flat is not haunted yet: nothing more in this room */
/* pwd_proc: the pages of the test menu */
#define PAGE_FORGET             0               /* forgets everything */
#define PAGE_HAUNT              1               /* begins the haunting */
#define PAGE_LEVEL              2               /* the strength */
#define PAGE_POS_X              3               /* the place, three pages */
#define PAGE_POS_Y              4
#define PAGE_POS_Z              5
#define PAGE_RANGE              6               /* how far the curse reaches */
#define PAGE_ENDING             7               /* which ending it would be */
#define PAGE_MAX                8
/* for PhenomAddMark: which kind of mark */
#define MARK_CRACK              0
#define MARK_GHOST              1

/* event flags */
#define EVENT_COIN_WASHED 1634                  /* event 2212: he has washed the dirty coin at the sink */

typedef struct { sgVec4 pos; int room; int dir; } PhenomMark;       /* 0x20 bytes; unnamed in the prototype */

/* The names of pw_cover's values for the developers' test menu, in Japanese (Shift-JIS). Nothing shows them. */
static char *pwd_cover_str[3] = {
    "0:\x8f\x89\x8a\xfa\x89\xbb\x8d\xcf\x82\xdd",                                     /* made ready */
    "1:\x94\xad\x93\xae\x8d\xcf\x82\xdd",                                             /* begun */
    "2:\x8f\x9c\x97\xec\x83\x65\x83X\x83g\x83\x82\x81[\x83h"                          /* test mode for driving out */
};
static int pwd_test;                            /* pwd_...: the developers' test menu. This one is only set to 0 */
static int pw_curse;                            /* how many ended without being driven out */
static int pw_frame;                            /* the play time in the last frame Henry was in the flat; -1: not since it is haunted */
static PhenomWork pw[PHENOM_MAX];               /* the state of each phenomenon, PHENOM_... */
static int pwd_num;                             /* the phenomenon the menu works on */
static int pwd_proc;                            /* PAGE_...: what its buttons change */
static int pwd_timer;                           /* counted, never read */
static int pwd_now;                             /* 1: the menu is on. Always 0 in the finished game */
static struct { PhenomMark crack[MARK_MAX]; PhenomMark ghost[MARK_MAX]; int crack_no; int ghost_no; } pmw;     /* see PhenomAddMark */
static int pw_not_curse;                        /* how many were driven out */
static int pw_cover;                            /* 1: the haunting has begun */

/* ---------------------------------------------------------------- what the radio and the single phenomena ask for */

/* Returns the strength of the strongest phenomenon, 0 to 1: how loud the radio's noise is. */
// PC 0x00547010
float PhenomGetRadioVolume(void)
{
    int i;
    float level = 0.0f;

    for (i = 0; i < PHENOM_MAX; i++) {
        if (pw[i].stat == PHENOM_STAT_ON) {
            if (level < pw[i].level) level = pw[i].level;
        }
    }
    return level / PHENOM_LEVEL_MAX;
}

/* Returns how far the camera is from pos0, measured on the floor. */
// PC 0x005470c0
float PhenomGetCameraDist(float *pos0)
{
    sgVec4 cpos;
    float x, z;

    sfCameraGetPos(cpos);
    x = cpos[0] - pos0[0];
    z = cpos[2] - pos0[2];
    return sgMathSqrtF(x * x + z * z);
}

/* Returns how loud a sound at pos0 is: full up to 3 m, and less with every meter. From 13 m on it would be negative; the flat is smaller than
   that. */
static float PhenomGetVolum(float *pos0)
{
    float f = PhenomGetCameraDist(pos0);

    if (f < 600.0f) return 1.0f;
    return (2600.0f - f) / 2000.0f;
}

// PC 0x00547130
void PhenomCallNormalSound(int se, float *pos0) { sfSePosCallEx(se, PhenomGetVolum(pos0), pos0, 0, 0, 4000.0f, 1); }

/* A sound that goes on until PhenomStopLoopSound. Does nothing if one runs already, so it can be called in every frame. */
// PC 0x00547190
void PhenomCallLoopSound(PhenomObj *pptr, int se, float vol)
{
    if (pptr->se == 0) {
        pptr->se = se;
        pptr->se_slot = sfSePosCallEx(se, vol, pptr->pos0, 0, 0, 4000.0f, 1);
    }
}

/* Every frame: volume and direction follow the camera. */
// PC 0x005471d0
void PhenomChangeLoopSound(PhenomObj *pptr)
{
    sgVec4 pos0;

    if (pptr->se_slot >= 0 && pptr->se) {
        sgVectorCopy(pos0, pw[pptr->n].pos0);
        sfSePosChangeEx(pptr->se, PhenomGetVolum(pos0), pos0, 0, 0, 4000.0f, pptr->se_slot);
    }
}

// PC 0x00547280
void PhenomStopLoopSound(PhenomObj *pptr)
{
    if (pptr->se_slot >= 0 && pptr->se) {
        sfSeStop(pptr->se, pptr->se_slot);
        pptr->se = 0;
    }
}

/* ---------------------------------------------------------------- how many are over, and how they ended */

/* Returns PHENOM_STAT_... of a phenomenon. The dolls stay PHENOM_STAT_ON until the last one has gone into the wall. */
// PC 0x005472b0
int PhenomGetStatus(int no)
{
    if (no == PHENOM_DOLL && pw[no].stat == PHENOM_STAT_END) {
        if (PhenomCheckDollSub()) return PHENOM_STAT_ON;
    }
    return pw[no].stat;
}

/* How many ended without being driven out. That was to make the flat heal more slowly, but it has no effect: when there are phenomena the flat does
   not heal at all (Player3ldkRecoverLife). */
// PC 0x005472f0
int PhenomGetCurseLevel(void) { return pw_curse; }

/* Returns which part of all that have started was driven out, 0 to 1. Those that are still on count as not driven out. 1 if none has started. */
// PC 0x00547300
static float PhenomGetCurseForEndingSub(void)
{
    int i;
    int n = 0;
    float f;
    float df;

    for (i = 0; i < PHENOM_MAX; i++) {
        if (pw[i].stat == PHENOM_STAT_ON) n++;
    }
    df = pw_not_curse;
    f = pw_curse + pw_not_curse + n;
    if (f != 0.0f) return df / f;
    return 1.0f;
}

/* Returns 1 if enough were driven out for a good ending. */
// PC 0x00547380
int PhenomGetCurseForEnding(void)
{
    if (PhenomGetCurseForEndingSub() >= 0.8f) return 1;
    return 0;
}

/* ---------------------------------------------------------------- for the objects of the single phenomena */

/* Before and after the model of a phenomenon that fades is drawn (GameObjSetPreRenderFunc, GameObjSetPostRenderFunc). alpha 128: solid, 0: not to
   be seen. The two numbers are values for the PS2's drawing registers: mix with what is there by a fixed alpha; no pixels that are wholly
   transparent. */
// PC 0x005473a0
void PhenomSetAlpha(sfObj *obj)
{
    PhenomObj *pptr = (PhenomObj *)obj->work_pt0;

    pcSetFadeColor(pptr->alpha, PIXEL_SHADER_FADE_TEXTURE);
    sgTERenderStateSetGS_ALPHA((unsigned __int64)pptr->alpha << 32 | ALPHA_MIX_FIX);
    sgTERenderStateSetGS_TEST(TEST_NEAR_ALPHA);
}

// PC 0x00507240 (the linker kept the copy of another file, ev_home0_etc.c)
void PhenomResetAlpha(sfObj *obj)
{
    sgTERenderStateResetGS_ALPHA();
    sgTERenderStateResetGS_TEST();
    shaderSetPixel(PIXEL_SHADER_NONE);
}

// PC 0x00548290
void PhenomMdlTexSet(sfObj *obj, sfCharacter *chara, int mdl, int tex, float *pos)
{
    sfCharacterConstruct(chara, sfFileArcGetAddress(mdl), sfFileArcGetAddress(tex));
    sfObjSetDestructor(obj, PhenomCommonDestruct);
    sfCharacterSetTrans(chara, pos);
}

// PC 0x00547410
void PhenomGTexSet(sfCharacter *chara) { sgTEModelSetGlobalTexture(&chara->model_work, sfFileArcGetAddress(PHENOM_FILE(0))); }

// PC 0x00547430
void PhenomAnimeSet(sfCharacter *chara, int file)
{
    sgAnime *anm = sfCharacterAnime(chara);

    sgAnimeSetPlayData(anm, sfFileArcGetAddress(file));
    sgAnimeSetPlaySpeedRatio(anm, 1.0f);
}

/* ---------------------------------------------------------------- the saved game */

// PC 0x00547460
void PhenomWhenLoad(PhenomSave *ptr)
{
    int i;

    pw_frame = ptr->time;
    pw_cover = ptr->cover;
    pw_curse = ptr->curse;
    pw_not_curse = ptr->not_curse;
    for (i = 0; i < PHENOM_MAX; i++) {
        pw[i].level = ptr->ps[i].level;
        pw[i].damage = ptr->ps[i].damage;
        pw[i].stat = ptr->ps[i].stat;
        pw[i].timer = ptr->ps[i].timer;
        pw[i].mdl_disp = 1;
    }

    PhenomClockTimeWhenLoad(&ptr->clock);
    for (i = 0; i < MARK_MAX; i++) {
        sgVectorCopy(pmw.crack[i].pos, ptr->mark.crack[i].pos);
        sgVectorCopy(pmw.ghost[i].pos, ptr->mark.ghost[i].pos);
        pmw.crack[i].room = ptr->mark.crack[i].room;
        pmw.ghost[i].room = ptr->mark.ghost[i].room;
        pmw.crack[i].dir = ptr->mark.crack[i].dir;
        pmw.ghost[i].dir = ptr->mark.ghost[i].dir;
    }
    pmw.crack_no = ptr->mark.crack_no;
    pmw.ghost_no = ptr->mark.ghost_no;
    PhenomSofaWhenLoad(&ptr->sofa);
}

// PC 0x005475a0
void PhenomWhenSave(PhenomSave *ptr)
{
    int i;

    ptr->time = pw_frame;
    ptr->cover = pw_cover;
    ptr->curse = pw_curse;
    ptr->not_curse = pw_not_curse;
    for (i = 0; i < PHENOM_MAX; i++) {
        ptr->ps[i].level = pw[i].level;
        ptr->ps[i].damage = pw[i].damage;
        ptr->ps[i].stat = pw[i].stat;
        ptr->ps[i].timer = pw[i].timer;
    }

    PhenomClockTimeWhenSave(&ptr->clock);
    for (i = 0; i < MARK_MAX; i++) {
        sgVectorCopy(ptr->mark.crack[i].pos, pmw.crack[i].pos);
        sgVectorCopy(ptr->mark.ghost[i].pos, pmw.ghost[i].pos);
        ptr->mark.crack[i].room = pmw.crack[i].room;
        ptr->mark.ghost[i].room = pmw.ghost[i].room;
        ptr->mark.crack[i].dir = pmw.crack[i].dir;
        ptr->mark.ghost[i].dir = pmw.ghost[i].dir;
    }
    ptr->mark.crack_no = pmw.crack_no;
    ptr->mark.ghost_no = pmw.ghost_no;
    PhenomSofaWhenSave(&ptr->sofa);
}

/* ---------------------------------------------------------------- start and end */

static void PhenomSetFrame(void) { pw_frame = GameGetPlayTime(); }

// PC 0x005476c0
static void PhenomStartOne(int n)
{
    pw[n].damage = 0.0f;
    pw[n].timer = 0;
    pw[n].level = PHENOM_LEVEL_MAX;
    pw[n].stat = PHENOM_STAT_ON;
    pw[n].mdl_disp = 1;
    if (n == PHENOM_SOFA) PhenomSofaStart();
}

/* Remembers where a crack (MARK_CRACK) or a ghost (MARK_GHOST) was on the wall, the last five of each. They are saved with the
   game, but nothing else uses them. */
// PC 0x00547700
static void PhenomAddMark(int fn)
{
    PhenomMark *pmwptr;
    sgVec4 sv;

    if (fn == MARK_CRACK) {
        pmwptr = &pmw.crack[pmw.crack_no];
        PhenomCopyCrackMark(sv);
        pmwptr->dir = 0;
        pmw.crack_no = (pmw.crack_no + 1) % MARK_MAX;
    } else {
        pmwptr = &pmw.ghost[pmw.ghost_no];
        PhenomCopyGhostMark(sv);
        pmwptr->dir = 0;
        pmw.ghost_no = (pmw.ghost_no + 1) % MARK_MAX;
    }
    sgVectorCopy(pmwptr->pos, sv);
    pmwptr->room = gamew.scene;
}

/* A new game: nothing has started. */
// PC 0x005477b0
void PhenomSysInit(void)
{
    int i;

    pw_frame = -1;
    pw_cover = 0;
    pw_curse = 0;
    pw_not_curse = 0;
    for (i = 0; i < PHENOM_MAX; i++) {
        pw[i].level = 0.0f;
        pw[i].damage = 0.0f;
        pw[i].timer = 0;
        pw[i].stat = PHENOM_STAT_NONE;
        pw[i].mdl_disp = 1;
    }
    for (i = 0; i < MARK_MAX; i++) {
        pmw.crack[i].room = 0;
        pmw.ghost[i].room = 0;
    }
    pmw.crack_no = 0;
    pmw.ghost_no = 0;
}

/* From now on the flat is haunted. It does nothing if it is already. */
// PC 0x00547820
void PhenomSysStart(void)
{
    if (pw_cover == 0) {
        pw_frame = -1;
        pw_cover = 1;
        pw_curse = 0;
        pw_not_curse = 0;
    }
}

/* ---------------------------------------------------------------- the developers' test menu. In the finished game nothing opens it: CheckPhenomDebug
   always returns 0 */

// PC 0x00547850
int IsPhenomDebugMode(void) { return pwd_now; }
// PC 0x00547860
int GetPhenomDebugNum(void) { return pwd_num; }
// PC 0x00547870
PhenomWork *GetPhenomWork(int n) { return &pw[n]; }
// PC 0x00547880
void PhenomCommonDestruct(sfObj *obj) { sfCharacterDestruct(&((PhenomObj *)obj->work_pt0)->chara); }
void PhenomDebugDrawFunc(sfObj *obj) {}
static void DispPhenomDebug(void) {}
static __inline void PhenomDebugEnding(void) {}         /* does nothing */

/* Chooses the first phenomenon of this room. Each room has one: the ghost comes in all four. */
// PC 0x005478a0
static void SetFirstPwdNum(void)
{
    int room_no = gamew.scene;

    pwd_num = 0;
    while (1) {
        if (phenom_data[pwd_num].room_no & (1 << room_no)) break;
        pwd_num++;
    }
}

/* Left and right choose among the phenomena of this room. Returns 1 if one of them was pressed. */
// PC 0x005478e0
static int PhenomDebugCheckLR(void)
{
    int room_no = gamew.scene;

    do {
        if (sfPadGetTrigger(0) & SF_PAD_LEFT) {
            pwd_num--;
            if (pwd_num < 0) pwd_num = PHENOM_MAX - 1;
        } else if (sfPadGetTrigger(0) & SF_PAD_RIGHT) {
            pwd_num++;
            if (pwd_num == PHENOM_MAX) pwd_num = 0;
        } else return 0;
    } while (!(phenom_data[pwd_num].room_no & (1 << room_no)));
    return 1;
}

/* A frame of the menu; never reached. pwd_proc is the page. SF_PAD_CANCEL goes to the next one; SF_PAD_DECIDE does what the pages PAGE_FORGET,
   PAGE_HAUNT and PAGE_ENDING say, and on the others it hides or shows the model. */
// PC 0x00547950
static void PhenomDebug(void)
{
    PhenomWork *pptr;

    pwd_timer++;
    DispPhenomDebug();
    pptr = &pw[pwd_num];
    pwd_num = PHENOM_TV;                        /* PC only: these two lines look like somebody's test of the television, left in */
    pptr->level = 5000.0f;

    switch (pwd_proc) {
    case PAGE_LEVEL:
        if (PhenomDebugCheckLR()) return;
        if (sfPadGetTrigger(0) & SF_PAD_ITEM) PhenomStartOne(pwd_num);
        if (sfPadGet(0) & SF_PAD_DOWN) {
            pptr->level -= 100.0f;
            if (pptr->level < 0.0f) pptr->level = 0.0f;
        }
        if (sfPadGet(0) & SF_PAD_UP) {
            pptr->level += 100.0f;
            if (pptr->level > PHENOM_LEVEL_MAX) pptr->level = PHENOM_LEVEL_MAX;
        }
        break;
    case PAGE_POS_X:
    case PAGE_POS_Y:
    case PAGE_POS_Z:
        if (PhenomDebugCheckLR()) return;
        if (sfPadGet(0) & SF_PAD_DOWN) pptr->pos0[pwd_proc - PAGE_POS_X] -= 10.0f;
        if (sfPadGet(0) & SF_PAD_UP) pptr->pos0[pwd_proc - PAGE_POS_X] += 10.0f;
        break;
    case PAGE_RANGE:
        if (PhenomDebugCheckLR()) return;
        if (sfPadGet(0) & SF_PAD_DOWN) phenom_data[pwd_num].rad--;
        if (sfPadGet(0) & SF_PAD_UP) phenom_data[pwd_num].rad++;
        break;
    case PAGE_ENDING: PhenomDebugEnding(); break;
    }

    if (sfPadGetTrigger(0) & SF_PAD_CANCEL) {
        pwd_proc++;
        if (pwd_proc == PAGE_MAX) pwd_proc = PAGE_FORGET;
    }
    if (sfPadGetTrigger(0) & SF_PAD_DECIDE) {
        switch (pwd_proc) {
        case PAGE_FORGET: PhenomSysInit(); break;
        case PAGE_HAUNT: PhenomSysStart(); break;
        case PAGE_ENDING: printf("good ending? %d\n", PhenomGetCurseForEnding()); break;
        default: pptr->mdl_disp = 1 - pptr->mdl_disp; break;
        }
    }
}

/* ---------------------------------------------------------------- the flat's own object */

/* An object that waits until the room's files are there, makes the objects of all its phenomena and disappears. They are made whether the phenomenon
   is on or not; each looks at its state itself. */
// PC 0x00547b90
static void PhenomSetAll(sfObj *obj)
{
    int i;
    int room_no = gamew.scene;

    switch (obj->step) {
    case SET_STEP_BEGIN: obj->step++; break;
    case SET_STEP_WAIT_FILES:
        if (sfFileWait(1) == 1) {
            for (i = 0; i < PHENOM_MAX; i++) {
                if (phenom_data[i].room_no & (1 << room_no)) {
                    if (i == PHENOM_ENT && EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) continue;       /* it is on the front door */
                    sgVectorCopy(pw[i].pos0, phenom_data[i].pos0);
                    sgVectorCopy(pw[i].spot, phenom_data[i].spot);
                    phenom_data[i].func(i);
                }
            }
            obj->step++;
        }
        SetFirstPwdNum();
        pwd_proc = PAGE_LEVEL;
        pwd_test = 0;
        break;
    case SET_STEP_END: sfObjDestruct(obj); break;
    }
}

/* time frames pass for phenomenon n. If it fades away by that, it is over and counted. */
// PC 0x00547cb0
static void PhenomAddTimer(int n, int time)
{
    if (pw[n].stat == PHENOM_STAT_ON) {
        /* first the time in which it keeps its strength; what is left of time makes it weaker */
        if (pw[n].timer < PHENOM_TIME_FULL) {
            if (pw[n].timer + time >= PHENOM_TIME_FULL) {
                time -= PHENOM_TIME_FULL - pw[n].timer;
                pw[n].timer = PHENOM_TIME_FULL;
            } else {
                pw[n].timer += time;
                time = 0;
            }
        }
        if (pw[n].timer >= PHENOM_TIME_FULL) {
            pw[n].level -= time * (PHENOM_LEVEL_MAX / PHENOM_TIME_FADE);
            pw[n].timer += time;
        }

        if (pw[n].level <= 0.0f) {              /* also when candles or the medallion took the rest */
            if (n == PHENOM_CRACK) PhenomAddMark(MARK_CRACK);
            else if (n == PHENOM_GHOST) PhenomAddMark(MARK_GHOST);
            pw[n].stat = PHENOM_STAT_END;
            if (pw[n].damage < PHENOM_DAMAGE_DRIVEN_OUT) pw_curse++;
            else pw_not_curse++;
        }
    }
}

/* Henry comes into a room of the flat. If he was away from the flat for PHENOM_TIME_AWAY, one more phenomenon starts in at most nine of ten cases: it
   is chosen at random, and there are three tries to hit one that may start. Never more than one for each return, however long he was away. */
// PC-EDITED 0x00547d80
static void PhenomUpdate(void)
{
    int retry;
    int s_level;
    int i;
    int j;
    int diff;
    int diff2;
    int k;
    int n;

    if (pw_frame > 0) {
        diff = GameGetPlayTime() - pw_frame;
        diff2 = diff;
        if (diff2 >= 360) diff2 = 360;          /* however long he was away, for them it was 12 seconds at most */
        for (i = 0; i < PHENOM_MAX; i++) PhenomAddTimer(i, diff2);

        if (diff / PHENOM_TIME_AWAY) {
            if (sgMathRandI() % 100 < 90) {
                s_level = PHENOM_FROM_BEGINNING;                /* how far the story is */
                if (EVENT_FLAG_CHECK(EVENT_FR_SECOND_VISIT)) s_level = PHENOM_FROM_FOREST;
                if (EVENT_FLAG_CHECK(EVENT_FR_LEFT_WITH_EILEEN)) s_level = PHENOM_AFTER_FOREST;
                retry = 3;
                while (retry > 0) {
                    /* BUG (original): with this random number % 15 never gives 2, 5, 8, 11 or 14 (sg_math.h), so the superintendent at the front door,
                       the dolls, the shoes and the sink never came. In the GOG build it is repaired: the first of the two lines (docs/hand-edits.md). */
#ifdef GOG_EDITS                        /* half of the C library's number: all fifteen can come */
                    do i = (rand() >> 1) % PHENOM_MAX; while (phenom_data[i].timing > s_level);
#else
                    do i = sgMathRandI() % PHENOM_MAX; while (phenom_data[i].timing > s_level);
#endif
                    if (pw[i].stat == PHENOM_STAT_ON) {
                        retry--;
                        continue;
                    }
                    if (pw[i].stat == PHENOM_STAT_END) {            /* once driven out one does not come back, but for these */
                        if (i != PHENOM_GHOST && i != PHENOM_CRACK && i != PHENOM_DOLL) {
                            if (pw[i].damage >= PHENOM_DAMAGE_DRIVEN_OUT) {
                                retry--;
                                continue;
                            }
                        }
                    }
                    if (i == PHENOM_GHOST && pw[PHENOM_CRACK].stat == PHENOM_STAT_ON) {     /* only one of these two at a time */
                        retry--;
                        continue;
                    }
                    if (i == PHENOM_CRACK && pw[PHENOM_GHOST].stat == PHENOM_STAT_ON) {
                        retry--;
                        continue;
                    }
                    if (i == PHENOM_DOLL && !GameItemBoxNumberSum(ITEM_OLD_DOLL)) {         /* the doll lies in the chest */
                        retry--;
                        continue;
                    }
                    if (i == PHENOM_SINK && !EVENT_FLAG_CHECK(EVENT_COIN_WASHED)) {
                        retry--;
                        continue;
                    }
                    if (i == PHENOM_ENT && EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) {
                        retry--;
                        continue;
                    }

                    /* One that comes only in the bedroom must wait for those of the living room that have the same timing: until all of
                       them have started at least once, or until three have, and at most half of all phenomena so far were driven out. */
                    if (phenom_data[i].room_no == PHENOM_IN_BEDROOM) {
                        for (j = 0; j < PHENOM_MAX; j++) {
                            if (phenom_data[j].room_no & PHENOM_IN_LIVING_ROOM && phenom_data[j].timing == phenom_data[i].timing
                                && pw[j].stat == PHENOM_STAT_NONE) break;
                        }
                        if (j != PHENOM_MAX) {
                            if (PhenomGetCurseForEndingSub() > 0.5f) {
                                retry--;
                                continue;
                            }
                            n = 0;
                            for (k = 0; k < PHENOM_MAX; k++) {
                                if (phenom_data[k].room_no & PHENOM_IN_LIVING_ROOM && phenom_data[k].timing == phenom_data[i].timing
                                    && pw[k].stat != PHENOM_STAT_NONE) n++;
                            }
                            if (n < 3) {
                                retry--;
                                continue;
                            }
                        }
                    }

                    PhenomStartOne(i);
                    return;
                }
            }
        }
    }
}

static int CheckPhenomDebug(void) { return 0; }

/* The object itself: see the head of the file. Nothing sets the steps 11 and 12: they are a second pair of RUN and MENU in which nobody would be hurt
   and no time would pass. */
// PC 0x005480f0
void PhenomControlSet(sfObj *obj)
{
    sfObj *optr;
    int i;
    float dam;
    float range;
    int room_no;

    switch (obj->step) {
    case CONTROL_STEP_BEGIN:
        if (!EVENT_FLAG_CHECK(EVENT_FLAT_HAUNTED)) {
            obj->step = CONTROL_STEP_OFF;
            break;
        }
        PhenomSysStart();
        optr = sfObjAllocate();
        sfObjConstruct(optr, PhenomSetAll);
        pwd_now = 0;
        PhenomUpdate();
        obj->step++;
        break;
    case CONTROL_STEP_RUN:
    case 11:
        if (CheckPhenomDebug()) {
            pwd_now = 1;
            obj->step++;
        }
        break;
    case CONTROL_STEP_MENU:
    case 12:
        PhenomDebug();
        if (CheckPhenomDebug()) {
            pwd_now = 0;
            obj->step--;
        }
        break;
    }

    room_no = gamew.scene;
    if (pw_cover && (obj->step == CONTROL_STEP_RUN || obj->step == CONTROL_STEP_MENU)) {
        for (i = 0; i < PHENOM_MAX; i++) {
            if (phenom_data[i].room_no & (1 << room_no)) {
                if (i == PHENOM_ENT && EVENT_FLAG_CHECK(EVENT_FRONT_DOOR_OPEN)) continue;
                range = phenom_data[i].rad;
                if (pw[i].stat == PHENOM_STAT_ON) {
                    /* 10 damage in a second at full strength, all of it up to 1.25 m before the end of its range. dam is what a candle or the
                       medallion does to it */
                    PlayerCurseSetReduceMode(range - 250.0f);
                    dam = PlayerCurseSetDamageSpot(pw[i].spot, range, pw[i].level / 1000.0f);
                    if (dam != 0.0f) {
                        dam *= 100.0f;
                        pw[i].level -= dam;
                        pw[i].damage += dam;
                        if (i == PHENOM_SOFA && !PhenomSofaAccessed()) PhenomSofaAccess();
                    }
                }
            }
            PhenomAddTimer(i, 1);               /* for those of the other rooms too */
        }
    }

    PhenomSetFrame();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
