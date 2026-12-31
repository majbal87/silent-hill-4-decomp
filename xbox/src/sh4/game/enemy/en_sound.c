/* sh4/game/enemy/en_sound.c: the enemies' sounds. T: at the enemy, X: without remembering it as the enemy's current sound, Fix: at volume -1.
   Only on a console set to mono does the distance then not make it quieter; else, the usual case, it does all the same (3D sound, sf_sound.c).
   Some lasting sounds (the buzzing of BUZZ, the voices of JINMEN, the wheels of WHEEL ...) would be too many if a crowd made them. For these the
   enemies of each EnemySoundType are ranked by their distance to Henry, and only sound_type_limit[] of them are heard. If one falls behind, its
   EnemySoundTypeControl is meant to fade the sound out and hand it over to one that has moved up; that does not work (see control_handle). */
#include "enemy.h"
#include "sys_sound.h"
#include "sg_utility.h"

#define SOUND_RADIUS METER(20.0f)           /* over this distance a sound fades to nothing: from 3 m on, ADX from 0. With 3D sound only the ADX ones
                                               ask for it */
#define FINISH_INTERVAL 0.1f                /* seconds in which only one of the sounds of EnemySoundCallFinishT is heard */

typedef struct {                            /* a sound for later */
    int call_no;                            /* 00 */
    float vol;                              /* 04 */
    sfObj *obj;                             /* 08 */
    void (*getfunc)(sfObj *, float *);      /* 0c gives the place */
    float delay;                            /* 10 seconds */
} EnemySoundQueue;
typedef struct {                            /* an enemy that wants to make sounds of this type */
    sfObj *obj;                             /* 0 */
    EnemySoundType type;                    /* 4 */
} EnemySoundLimitWork;
typedef struct {
    sfAllocateList queue;                   /* 00 */
    sfAllocateList limit[EN_SOUND_TYPE_MAX];                /* 0c the nearest first */
    EnemySoundTypeControl *control[EN_SOUND_TYPE_MAX];      /* 84 lists, best rank first */
    float finish_timer;                     /* ac */
} EnemySoundWork;                           /* 0xb0 bytes */

static EnemySoundWork en_sound_work;        /* 0xbe7760 */

/* how many of a type are heard at once; EnemySoundTypeControlData.call_no of that type has as many places. No enemy uses FOOTSTEPS, HYENA and
   TWINS */
static char sound_type_limit[EN_SOUND_TYPE_MAX] = { 3, 3, 1, 3, 2, 1, 1, 2, 1, 2 };
/* By what the floor is made of (sfMaphitMaterialType): nothing, concrete, earth, grass, iron, water, wood, carpet, wire netting, glass, curtain,
   flesh, rubble. 0: no sound. The same sounds as Henry's steps (foot_se in player_sound.c). */
static int footstep_sounds[13] = { 0, 40010, 40014, 40013, 40012, 40015, 40016, 40017, 40018, 40019, 0, 40011, 40020 };

// XBOX 0x00072150 PC 0x0046e730
void EnemySoundWorkInit(void)
{
    int i;

    sfAllocateListConstruct(&en_sound_work.queue, sizeof(EnemySoundQueue));
    for (i = 0; i < EN_SOUND_TYPE_MAX; i++) {
        sfAllocateListConstruct(&en_sound_work.limit[i], sizeof(EnemySoundLimitWork));
        en_sound_work.control[i] = 0;
    }
}

// XBOX 0x000721a0 PC 0x0046e780
void EnemySoundWorkAllDestruct(void)
{
    int type;

    sfAllocateListAllDestruct(&en_sound_work.queue);
    for (type = 0; type < EN_SOUND_TYPE_MAX; type++) {
        sfAllocateListAllDestruct(&en_sound_work.limit[type]);
        en_sound_work.control[type] = 0;
    }
}

/* the ...Call... functions give the slot the sound plays in, -1, or 0 if it could not be played */
// XBOX 0x000721e0 PC 0x0046e7c0
int EnemySoundCall(int call_no, float vol, float *pos)
{
    if (!call_no) return -1;
    if (EnemyManageInPause()) return -1;
    return sfSePosCallEx(call_no, vol, pos, 0, SE_DISTANCE_CAMERA, SOUND_RADIUS, 1);
}

/* the enemy's last sound stops */
// XBOX 0x00072c80 PC 0x0046f200
int EnemySoundCallT(sfObj *obj, int call_no)
{
    int slot;

    if (EnemyObjSoundSlot(obj) >= 0) EnemySoundStop(EnemyObjSoundNumber(obj), EnemyObjSoundSlot(obj));
    slot = EnemySoundCall(call_no, 1.0f, EnemyObjTargetPos(obj));
    EnemyObjSetSoundNumber(obj, call_no, slot);
    return slot;
}

// XBOX 0x00072220 PC 0x0046e800
int EnemySoundCallTX(sfObj *obj, int call_no) { return EnemySoundCall(call_no, 1.0f, EnemyObjTargetPos(obj)); }

/* not again if the same sound began less than `time` seconds ago */
// XBOX 0x00072d10 PC 0x0046f290
int EnemySoundCallTR(sfObj *obj, int call_no, float time)
{
    int slot;

    if (EnemyObjSoundSlot(obj) >= 0) {
        if (EnemyObjSoundNumber(obj) == call_no && EnemyObjSoundPastTime(obj) < time) return EnemyObjSoundSlot(obj);
        EnemySoundStop(EnemyObjSoundNumber(obj), EnemyObjSoundSlot(obj));
    }
    slot = EnemySoundCall(call_no, 1.0f, EnemyObjTargetPos(obj));
    EnemyObjSetSoundNumber(obj, call_no, slot);
    return slot;
}

// XBOX 0x00072dd0 PC 0x0046f350
int EnemySoundCallFixT(sfObj *obj, int call_no)
{
    int slot;

    if (EnemyObjSoundSlot(obj) >= 0) EnemySoundStop(EnemyObjSoundNumber(obj), EnemyObjSoundSlot(obj));
    slot = EnemySoundCall(call_no, -1.0f, EnemyObjTargetPos(obj));
    EnemyObjSetSoundNumber(obj, call_no, slot);
    return slot;
}

// XBOX 0x00072270 PC 0x0046e850
int EnemySoundCallFixTX(sfObj *obj, int call_no) { return EnemySoundCall(call_no, -1.0f, EnemyObjTargetPos(obj)); }

/* for a sound that plays: its volume and place now */
// XBOX 0x000722c0 PC 0x0046e8a0
void EnemySoundCallChange(int call_no, int slot, float vol, float *pos)
{
    if (slot >= 0 && !EnemyManageInPause()) sfSePosChangeEx(call_no, vol, pos, 0, SE_DISTANCE_CAMERA, SOUND_RADIUS, slot);
}

// XBOX 0x00072300 PC 0x0046e8e0
void EnemySoundCallChangeT(sfObj *obj, int call_no, int slot) { EnemySoundCallChange(call_no, slot, 1.0f, EnemyObjTargetPos(obj)); }

/* in `delay` seconds */
// XBOX 0x00072340 PC 0x0046e920
void EnemySoundCallDelayT(sfObj *obj, int call_no, float delay)
{
    EnemySoundQueue *que = sfAllocateListAllocate(&en_sound_work.queue);

    if (que) {
        que->call_no = call_no;
        que->vol = 1.0f;
        que->obj = obj;
        que->getfunc = EnemyObjGetTargetPos;
        que->delay = delay;
    }
}

void EnemySoundCallDelayFixT(sfObj *obj, int call_no, float delay)
{
    EnemySoundQueue *que = sfAllocateListAllocate(&en_sound_work.queue);

    if (que) {
        que->call_no = call_no;
        que->vol = -1.0f;
        que->obj = obj;
        que->getfunc = EnemyObjGetTargetPos;
        que->delay = delay;
    }
}

/* for a finishing attack; also the death cry of JINMEN and TWINS, and SCRATCH's cry at a strike. The finishing attack with the shovel is heard twice,
   the second time after EnemyBattleGetFinishSoundDelay */
// XBOX 0x00072e60 PC 0x0046f3e0
void EnemySoundCallFinishT(sfObj *obj, int call_no)
{
    float delay;

    if (en_sound_work.finish_timer > 0.0f) return;
    delay = EnemyBattleGetFinishSoundDelay(obj);
    EnemySoundCallT(obj, call_no);
    if (delay > 0.0f) EnemySoundCallDelayT(obj, call_no, delay);
    en_sound_work.finish_timer = FINISH_INTERVAL;
}

// XBOX 0x00072ef0 PC 0x0046f460
void EnemySoundCallFinishFixT(sfObj *obj, int call_no)
{
    float delay;

    if (en_sound_work.finish_timer > 0.0f) return;
    delay = EnemyBattleGetFinishSoundDelay(obj);
    EnemySoundCallFixT(obj, call_no);
    if (delay > 0.0f) EnemySoundCallDelayFixT(obj, call_no, delay);
    en_sound_work.finish_timer = FINISH_INTERVAL;
}

// XBOX 0x00072380 PC 0x0046e960
void EnemySoundStop(int call_no, int slot) { if (slot >= 0) sfSeStop(call_no, slot); }

/* ADX: long sounds that come from the disc, like music. Only the song of FAT is one. Pause just makes it silent, and Restart does nothing: the next
   EnemySoundADXChange makes it heard again */
// XBOX 0x000723a0 PC 0x0046e980
void EnemySoundADXStart(int call_no, float volume) { sfSdCallEx(call_no, SD_TRACK_AUTO, volume, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER); }
// XBOX 0x000723c0 PC 0x0046e9a0
void EnemySoundADXPause(int call_no) { sfSdSetVolume(call_no, 0.0f); }
void EnemySoundADXRestart(int call_no) {}
// XBOX 0x000723d0 PC 0x0046e9b0
void EnemySoundADXStop(int call_no) { sfSdStop(call_no, SD_FADE_0_3_SEC); }
// XBOX 0x000723e0 PC 0x0046e9c0
void EnemySoundADXStopSudden(int call_no) { sfSdStop(call_no, SD_FADE_AT_ONCE); }

// XBOX 0x000723f0 PC 0x0046e9d0
void EnemySoundADXChange(int call_no, float volume, float *pos)
{
    if (!EnemyManageInPause()) sfSdSetVolume(call_no, sdCalcVolumeForAdxSe(pos, SOUND_RADIUS, SE_DISTANCE_GROUND) * volume);
}

// XBOX 0x00072430 PC 0x0046ea10
int EnemySoundADXCheckPlayNow(int call_no) { return sdGetTrackNo(call_no) != -1; }

/* Only for the sound of a crushed leech, which shares the timer of the finishing attacks: returns 1 if it may be heard now, and starts
   FINISH_INTERVAL. */
// XBOX 0x00072450 PC 0x0046ea30
int EnemySoundCheckFinish(void)
{
    if (en_sound_work.finish_timer > 0.0f) return 0;
    en_sound_work.finish_timer = FINISH_INTERVAL;
    return 1;
}

// XBOX 0x00072480 PC 0x0046ea60
void EnemySoundCallFootStep(float *pos, float volume)
{
    int material;
    int sd;

    if (!EnemyMeasureFloor(0, pos)) return;
    material = sfMaphitPolygonMaterial(EnemyClGetLastHitPolygon());
    sd = 0;
    if (material > MH_MATERIAL_MUON && material <= MH_MATERIAL_GAREKI) sd = footstep_sounds[material];
    if (sd) EnemySoundCall(sd, volume, pos);
}

/* The enemy takes part in the sounds of that type. It is last in the list until EnemySoundHandle sorts it again. */
// XBOX 0x00072f80 PC 0x0046f4e0
void EnemySoundTypeEntry(sfObj *obj, EnemySoundType type)
{
    EnemySoundLimitWork *pw;

    if (EnemySoundTypeRank(obj, type) == EN_SOUND_RANK_NONE) {
        pw = sfAllocateListAllocate(&en_sound_work.limit[type]);
        if (pw) {
            pw->obj = obj;
            pw->type = type;
        }
    }
}

// XBOX 0x000724e0 PC 0x0046eac0
void EnemySoundTypeRemove(sfObj *obj, EnemySoundType type)
{
    EnemySoundLimitWork *pw;
    EnemySoundLimitWork *npw;
    sfAllocateList *plist = &en_sound_work.limit[type];

    for (pw = sfAllocateListTop(plist); pw; pw = npw) {
        npw = sfAllocateListNext(plist, pw);
        if (pw->obj == obj) sfAllocateListFree(plist, pw);
    }
}

// XBOX 0x00072530 PC 0x0046eb10
void EnemySoundTypeRemoveAll(sfObj *obj)
{
    int type;

    for (type = 0; type < EN_SOUND_TYPE_MAX; type++) EnemySoundTypeRemove(obj, type);
}

/* 0: the nearest; EN_SOUND_RANK_NONE: does not take part */
// XBOX 0x00072550 PC 0x0046eb30
int EnemySoundTypeRank(sfObj *obj, EnemySoundType type)
{
    EnemySoundLimitWork *pw;
    sfAllocateList *plist = &en_sound_work.limit[type];
    int r = 0;

    for (pw = sfAllocateListTop(plist); pw; pw = sfAllocateListNext(plist, pw)) {
        if (pw->obj == obj) return r;
        r++;
    }
    return EN_SOUND_RANK_NONE;
}

/* The control lies in the enemy's own memory. EnemySoundHandle runs it from now on, and it is heard only while the enemy takes part
   (EnemySoundTypeEntry). */
// XBOX 0x000725a0 PC 0x0046eb80
EnemySoundTypeControl *EnemySoundTypeControlConstruct(sfObj *obj, EnemySoundTypeControlData *data)
{
    EnemySoundTypeControl *pstc;
    EnemySoundType type;

    if (!obj || !data) return 0;
    type = data->sound_type;
    pstc = EnemyObjWorkAllocateDirect(obj, sizeof(EnemySoundTypeControl));
    pstc->obj = obj;
    pstc->data = data;
    pstc->rank = EN_SOUND_RANK_NONE;
    pstc->slot = -1;
    pstc->volume = 0.0f;
    pstc->base_volume = 1.0f;
    pstc->next = en_sound_work.control[type];
    if (pstc->next) pstc->next->prev = pstc;
    pstc->prev = 0;
    en_sound_work.control[type] = pstc;
    return pstc;
}

// XBOX 0x00072610 PC 0x0046ebf0
void EnemySoundTypeControlDestruct(EnemySoundTypeControl *pstc)
{
    if (!pstc) return;
    if (pstc->slot >= 0) {
        EnemySoundStop(pstc->data->call_no[pstc->sound_rank], pstc->slot);
        pstc->slot = -1;
    }
    if (pstc->prev) pstc->prev->next = pstc->next;
    else en_sound_work.control[pstc->data->sound_type] = pstc->next;
    if (pstc->next) pstc->next->prev = pstc->prev;
}

// XBOX 0x00072670 PC 0x0046ec50
void EnemySoundTypeChangeVolume(sfObj *obj, EnemySoundType type, float volume)
{
    EnemySoundTypeControl *pstc;

    for (pstc = en_sound_work.control[type]; pstc; pstc = pstc->next) {
        if (pstc->obj == obj && pstc->data->sound_type == type) pstc->base_volume = volume;
    }
}

/* the sounds that had to wait */
// XBOX 0x000726b0 PC 0x0046ec80
static void queue_handle(void)
{
    EnemySoundQueue *que;
    EnemySoundQueue *nque;
    sfAllocateList *plist = &en_sound_work.queue;
    sgVec4 pos;
    float dt = EnemySecondPerFrame();

    for (que = sfAllocateListTop(plist); que; que = nque) {
        nque = sfAllocateListNext(plist, que);
        que->delay -= dt;
        if (que->delay <= 0.0f) {
            que->getfunc(que->obj, pos);
            EnemySoundCall(que->call_no, que->vol, pos);
            sfAllocateListFree(plist, que);
        }
    }
}

/* The nearest to Henry first. limit is not used. */
// XBOX 0x00072770 PC 0x0046ed40
static void sort_data(EnemySoundType type, int limit)
{
    EnemySoundLimitWork *pw;
    sfAllocateList *plist = &en_sound_work.limit[type];
    sgQsortEasyData *pdata;
    sgQsortEasyData *pd;
    int n = sfAllocateListNumber(plist);

    if (n > 1) {
        pdata = sgMalloc(0, n * sizeof(sgQsortEasyData));
        pd = pdata;
        for (pw = sfAllocateListTop(plist); pw; pw = sfAllocateListNext(plist, pw)) {
            pd->data = pw;
            pd->fvalue = EnemyObjPlayerDistance(pw->obj);
            pd++;
        }
        sgQsortEasy(pdata, n);

        /* from the last but one back to the first, each to the top: the last stays where it is */
        pd--;
        n--;
        for (; n > 0; n--) {
            pd--;
            sfAllocateListMoveToTop(plist, plist, pd->data);
        }
        sgFree(0, pdata);
    }
}

/* gives all controls their ranks and puts them in that order */
// XBOX 0x00072820 PC 0x0046edf0
static void sort_control(void)
{
    EnemySoundTypeControl *pstc;
    EnemySoundTypeControl *ptop;
    sgQsortEasyData *pdata;
    sgQsortEasyData *pd;
    int type;
    int n;

    for (type = 0; type < EN_SOUND_TYPE_MAX; type++) {
        ptop = en_sound_work.control[type];
        if (ptop) {
            if (!ptop->next) {
                ptop->rank = EnemySoundTypeRank(ptop->obj, type);
            } else {
                pstc = ptop;
                n = 0;
                while (pstc) {
                    n++;
                    pstc = pstc->next;
                }
                pdata = sgMalloc(0, n * sizeof(sgQsortEasyData));
                pd = pdata;
                for (pstc = ptop; pstc; pstc = pstc->next) {
                    pd->data = pstc;
                    pstc->rank = EnemySoundTypeRank(pstc->obj, type);
                    pd->value = pstc->rank;
                    pd++;
                }
                sgQsortEasy(pdata, n);

                /* as in sort_data */
                pd--;
                n--;
                for (; n > 0; n--) {
                    pd--;
                    pstc = pd->data;
                    if (pstc->prev) {
                        pstc->prev->next = pstc->next;
                        if (pstc->next) pstc->next->prev = pstc->prev;
                        pstc->next = ptop;
                        ptop->prev = pstc;
                        pstc->prev = 0;
                        ptop = pstc;
                    }
                }
                en_sound_work.control[type] = ptop;
                sgFree(0, pdata);
            }
        }
    }
}

/* Who is heard. sound_rank says which of the type's sounds a control plays; no two of a type have the same.
   BUG (original): the third loop raises the volume of every sound by fadein_speed, also of those that the first loop has just lowered by
   fadeout_speed. The two speeds are the same in the data of all kinds, so nothing ever gets quieter, and no sound is handed over: the enemies that
   began first keep theirs until they take no part any more, however far away they are, and one that is nearer stays silent. (Only MM can get past
   this, when EnemySoundTypeChangeVolume has made it nearly silent.) */
// XBOX 0x00072970 PC 0x0046ef40
static void control_handle(void)
{
    EnemySoundTypeControl *pstc;
    EnemySoundTypeControl *ptop;
    EnemySoundTypeControl *pstc2;
    EnemySoundTypeControlData *pdata;
    int type;
    int rank;
    int limit;
    int all_num;
    int use_num;
    u32 use_flag;
    float dt = EnemySecondPerFrame();

    for (type = 0; type < EN_SOUND_TYPE_MAX; type++) {
        ptop = en_sound_work.control[type];
        if (!ptop) continue;

        /* those that play but are no longer near enough are to fade out. One that takes no part any more ends at once */
        limit = sound_type_limit[type];
        use_flag = 0;
        pstc = ptop;
        use_num = 0;
        all_num = 0;
        for (; pstc; pstc = pstc->next) {
            pdata = pstc->data;
            all_num++;
            if (pstc->slot >= 0) {
                if (pstc->rank >= limit) {
                    if (pstc->rank == EN_SOUND_RANK_NONE) {
                        EnemySoundStop(pdata->call_no[pstc->sound_rank], pstc->slot);
                        pstc->slot = -1;
                        continue;
                    }
                    pstc->volume -= dt * pdata->fadeout_speed;
                    if (pstc->volume <= 0.0f) {     /* it has faded: the best one without a sound takes it over */
                        for (pstc2 = ptop; pstc2->slot >= 0; pstc2 = pstc2->next) {}
                        pstc2->slot = pstc->slot;
                        pstc2->volume = 0.0f;
                        pstc2->sound_rank = pstc->sound_rank;
                        pstc->slot = -1;
                    }
                }
                use_flag |= 1 << pstc->sound_rank;
                use_num++;
            }
        }

        /* fewer play than are allowed: the nearest silent ones begin, at full volume at once */
        if (use_num < all_num && use_num < limit) {
            for (pstc = ptop; pstc; pstc = pstc->next) {
                if (pstc->rank == EN_SOUND_RANK_NONE) break;
                if (pstc->slot < 0) {
                    rank = 0;
                    while (use_flag & (1 << rank)) rank++;
                    pdata = pstc->data;
                    pstc->slot = EnemySoundCallTX(pstc->obj, pdata->call_no[rank]);
                    pstc->sound_rank = rank;
                    pstc->volume = pstc->base_volume;
                    use_flag |= 1 << rank;
                    use_num++;
                    if (use_num >= limit) break;
                }
            }
        }

        /* all that play get their volume and place */
        for (pstc = ptop; pstc; pstc = pstc->next) {
            if (pstc->slot >= 0) {
                pdata = pstc->data;
                pstc->volume = sgMathMinF(pstc->volume + dt * pdata->fadein_speed, pstc->base_volume);
                EnemySoundCallChange(pdata->call_no[pstc->sound_rank], pstc->slot, pstc->volume, EnemyObjTargetPos(pstc->obj));
            }
        }
    }
}

/* once per frame */
// XBOX 0x00072c10 PC 0x0046f1a0
void EnemySoundHandle(void)
{
    int type;

    queue_handle();
    for (type = 0; type < EN_SOUND_TYPE_MAX; type++) sort_data(type, sound_type_limit[type]);
    sort_control();
    control_handle();
    en_sound_work.finish_timer = sgMathMaxF(en_sound_work.finish_timer - EnemySecondPerFrame(), 0.0f);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
