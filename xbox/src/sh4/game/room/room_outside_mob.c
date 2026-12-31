/* sh4/game/room/room_outside_mob.c: the passers-by in the street outside the flat's window. They walk along one of four ways, alone or in
   pairs, and are taken away at the end of the way or 5 m before it (delete_plane). Fewer come at night. The people of the scenes one can watch there are in
   room_outside_demomob.c. */
#include "game_room.h"
#include "sg_interp.h"
#include "sg_intersect.h"
#include "sys_storage.h"

/* the steps of the object that lets the people come (RoomOutSideMobControl) */
#define MOBS_STEP_INIT          0
#define MOBS_STEP_FILL          1               /* the street is not empty at first */
#define MOBS_STEP_RUN           2
/* and of each of them (RoomOutSideMob) */
#define MOB_STEP_INIT           0
#define MOB_STEP_WALK           1
#define MOB_ACTION_RUN          4               /* MobWork.action, a place in action_table: he runs */
#define MOB_TYPE_SLOW           8               /* MobWork.type, a place in mob_table: from here on they walk slowly */

typedef struct MobWork {
    sfCharacter character;                      /* 000 */
    sgVec4 move_dir;                            /* 0f0 */
    sgVec4 pos;                                 /* 100 */
    sgVec4 dests[5];                            /* 110 it goes from the first to the last */
    sgVec4 delete_plane;                        /* 160 who comes to its front side is taken away. Not set for a pair_follower, who goes with the first */
    int n_dests;                                /* 170 */
    int current_dest;                           /* 174 */
    short way_no;                               /* 178 */
    short type;                                 /* 17a place in mob_table */
    short action;                               /* 17c place in action_table */
    short pair_follower;                        /* 17e 1: walks beside paired */
    float current_speed;                        /* 180 */
    int round_dir;                              /* 184 1: from p0 to p2, 0: the other way */
    struct MobWork *paired;                     /* 188 */
    struct MobWork *next;                       /* 18c */
    struct MobWork *prev;                       /* 190 */
    sfObj *this_obj;                            /* 194 */
    int event_end;                              /* 198 1: to be removed */
} MobWork;                                      /* 0x1a0 bytes */

/* These structures are unnamed in the prototype */
typedef struct {
    sgVec4 p0, p1, p2;                          /* 00 one end, the corner, the other end */
    sgVec4 delete_planes[2];                    /* 30 for those who go to p0, to p2: 5 m before that end, but behind it
                                                      at both ends of way 0 and at p2 of way 1, where nobody comes */
} MobWay;                                       /* 0x50 bytes */
typedef struct { int model_file; int texture_file; } MobType;
typedef struct { int anime_file; float speed; } MobAction;

static MobWay ways_table[4] = {
    { { 5938.0f, 0.0f, -2581.0f, 1.0f }, { 5938.0f, 0.0f, -7542.0f, 1.0f }, { 1383.0f, 0.0f, -7542.0f, 1.0f },
      { { 0.0f, 0.0f, 1.0f, 1590.0f }, { -1.0f, 0.0f, 0.0f, 383.0f } } },
    { { 16311.0f, 0.0f, -9489.0f, 1.0f }, { 10834.0f, 0.0f, -9489.0f, 1.0f }, { 10834.0f, 0.0f, -1936.0f, 1.0f },
      { { 1.0f, 0.0f, 0.0f, -15311.0f }, { 0.0f, 0.0f, 1.0f, 936.0f } } },
    { { 10884.0f, 0.0f, -24039.0f, 1.0f }, { 10884.0f, 0.0f, -12399.0f, 1.0f }, { 20072.0f, 0.0f, -12399.0f, 1.0f },
      { { 0.0f, 0.0f, -1.0f, -23039.0f }, { 1.0f, 0.0f, 0.0f, -19072.0f } } },
    { { -1646.0f, 0.0f, -10482.0f, 1.0f }, { 5938.0f, 0.0f, -10482.0f, 1.0f }, { 5938.0f, 0.0f, -17939.0f, 1.0f },
      { { -1.0f, 0.0f, 0.0f, -646.0f }, { 0.0f, 0.0f, -1.0f, -16939.0f } } },
};
static MobType mob_table[12] = {
    { MOB_FILE(3), MOB_FILE(0) }, { MOB_FILE(4), MOB_FILE(0) }, { MOB_FILE(5), MOB_FILE(0) }, { MOB_FILE(6), MOB_FILE(0) },
    { MOB_FILE(8), MOB_FILE(1) }, { MOB_FILE(8), MOB_FILE(1) }, { MOB_FILE(8), MOB_FILE(1) }, { MOB_FILE(10), MOB_FILE(1) },
    { MOB_FILE(11), MOB_FILE(2) }, { MOB_FILE(12), MOB_FILE(2) }, { MOB_FILE(13), MOB_FILE(2) }, { MOB_FILE(14), MOB_FILE(2) },
};
static MobAction action_table[5] = {
    { MOB_FILE(15), 7.0f }, { MOB_FILE(16), 10.0f }, { MOB_FILE(15), 6.0f }, { MOB_FILE(16), 9.0f }, { MOB_FILE(17), 24.0f },
};
static struct {
    MobWork heads[4];                           /* 000 one ring of people for each way; only next and prev are used */
    int n_mob;                                  /* 680 */
    int n_max_mob;                              /* 684 */
    int time;                                   /* 688 1: night */
} control_work;

static void RoomOutSideMobControlDestruct(sfObj *obj);
static void RoomOutSideMob(sfObj *obj);
static void RoomOutSideMobDraw(MobWork *work);

/* one more, or a pair, if there are not too many. fast_forward: so many frames ago */
// XBOX 0x0014e280 PC 0x005508a0
static void SetMobObj(int fast_forward)
{
    sfObj *optr;
    sfObj *optr2 = 0;
    MobWork *head;
    int type;
    int way_no;
    int action;
    int npair;

    if (control_work.n_mob < control_work.n_max_mob) {
        way_no = rand() >> 12 & 3;
        type = (sgMathRandI() >> 12) % 12;
        npair = sgMathRandI() >> 12 & 3;
        action = (sgMathRandI() >> 12) % 5;
        if (npair == 0) action = (sgMathRandI() >> 12) % 4;     /* pairs do not run */
        head = &control_work.heads[way_no];
        optr = sfObjAllocate();
        if (optr) {
            MobWork *work;
            sfObjConstruct(optr, RoomOutSideMob);
            sfObjSetThread(optr, GAME_THREAD_DEMO);
            optr->work_pt0 = sfObjWorkAllocate(optr, sizeof(MobWork));
            work = (MobWork *)optr->work_pt0;
            work->type = type;
            work->way_no = way_no;
            work->action = action;
            work->prev = head;
            work->next = head->next;
            head->next->prev = work;
            head->next = work;
            control_work.n_mob++;
            RoomOutSideMob(optr);
            if (npair == 0) {
                type = (sgMathRandI() >> 12) % 12;
                optr2 = sfObjAllocate();
                if (optr2) {
                    MobWork *work2;
                    sfObjConstruct(optr2, RoomOutSideMob);
                    sfObjSetThread(optr2, GAME_THREAD_DEMO);
                    optr2->work_pt0 = sfObjWorkAllocate(optr2, sizeof(MobWork));
                    work2 = (MobWork *)optr2->work_pt0;
                    work2->type = type;
                    work2->way_no = way_no;
                    work2->action = action;
                    work->paired = work2;
                    work2->paired = work;
                    work2->pair_follower = 1;
                    work2->prev = head;
                    work2->next = head->next;
                    head->next->prev = work2;
                    head->next = work2;
                    control_work.n_mob++;
                    RoomOutSideMob(optr2);
                }
            }
            while (fast_forward > 0) {
                if (optr && optr->func) RoomOutSideMob(optr);
                if (optr2 && optr2->func) RoomOutSideMob(optr2);
                fast_forward--;
            }
        }
    }
}

/* and whoever walks with him */
// XBOX 0x0014da50 PC 0x0054fd10
static void DeleteMobObj(sfObj *optr)
{
    MobWork *work = (MobWork *)optr->work_pt0;

    work->prev->next = work->next;
    work->next->prev = work->prev;
    if (work->paired) {
        work->paired->paired = 0;
        DeleteMobObj((sfObj *)work->paired);    /* its work stands at the beginning of its object: the same address */
    }
    sfObjDestruct(optr);
    control_work.n_mob--;
}

static void RoomOutSideMobDestuct(sfObj *optr) { sfCharacterDestruct((sfCharacter *)optr->work_pt0); }

/* the object that lets them come */
// XBOX 0x0014e4b0 PC 0x00550b10
void RoomOutSideMobControl(sfObj *obj)
{
    int i;
    int n;
    MobWork *head;

    switch (obj->step) {
    case MOBS_STEP_INIT:
        n = control_work.n_max_mob;
        sgQzero(&control_work, sizeof(control_work));
        control_work.n_max_mob = n;
        head = control_work.heads;
        for (i = 0; i < 4; i++, head++) {
            head->next = head;
            head->prev = head;
        }
        if (GameGet3LDKTime() == GAME_3LDK_TIME_NIGHT) control_work.time = 1; else control_work.time = 0;
        obj->work->si = rand() % 31 + 16;
        sfObjSetDestructor(obj, RoomOutSideMobControlDestruct);
        obj->step++;
    /* fall through */
    case MOBS_STEP_FILL:
        n = 1024;
        do {
            SetMobObj(n);
            if (control_work.time == 0) n -= rand() % 31 + 32;
            else n -= rand() % 63 + 48;
        } while (n > 0);
        obj->step++;
    /* fall through */
    case MOBS_STEP_RUN:
        if (obj->work->si-- <= 0) {
            if (control_work.time == 0) obj->work->si = rand() % 31 + 32;
            else obj->work->si = rand() % 63 + 32;
            SetMobObj(0);
        }
        break;
    }
}

// XBOX 0x0014dac0 PC 0x0054fd80
void RoomOutSideMobSetMax(int n) { control_work.n_max_mob = n; }

// XBOX 0x0014e610 PC 0x00550c70
void RoomOutSideMobControlDraw(void)
{
    int i;
    MobWork *head;
    MobWork *work;

    for (i = 0; i < 4; i++) {
        head = &control_work.heads[i];
        work = head->next;
        if (work) {
            while (work != head) {
                if (work->current_dest) RoomOutSideMobDraw(work);
                work = work->next;
            }
        }
    }
}

// XBOX 0x0014dad0 PC 0x0054fd90
static void RoomOutSideMobControlDestruct(sfObj *obj)
{
    int i;
    MobWork *head;
    MobWork *work;

    for (i = 0; i < 4; i++) {
        head = &control_work.heads[i];
        work = head->next;
        if (work) {
            while (work != head) {
                work->event_end = 1;
                work = work->next;
            }
        }
    }
    sgQzero(&control_work, sizeof(control_work));
}

/* moves p by up to 1 m in any direction */
// XBOX 0x0014db30 PC 0x0054fdf0
static void MakePositionBlurring(float *p)
{
    float r = sgMathRandF() * 200.0f;
    float a = sgMathRandF() * (2.0f * PI);
    p[0] += r * sgMathSinF(a);
    p[2] += r * sgMathCosF(a);
}

// XBOX 0x0014db80 PC 0x0054fe50
static int CheckArrival(MobWork *work)
{
    float r;
    sgVec4 v;

    sgVectorSub(v, work->dests[work->current_dest], work->pos);
    r = sgVector3Length(v);
    if (r < 100.0f) return 1;
    return 0;
}

// XBOX 0x0014dbd0 PC 0x0054fed0
static void InitWork(MobWork *work)
{
    sfCharacter *chara = &work->character;
    sgAnime *anm;
    sgVec4 v;
    MobWay *way;
    int i;
    float r;
    MobAction *action = &action_table[work->action];

    r = sgMathRandF() * 0.1f + 0.95f;
    anm = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(action->anime_file));
    sgAnimeSetPlaySpeedRatio(anm, r);
    if (work->type >= MOB_TYPE_SLOW) r *= 0.7f;
    work->current_speed = action->speed * r;
    way = &ways_table[work->way_no];
    work->round_dir = rand() & 1;
    if (work->round_dir) {
        sgVectorCopy(work->dests[0], way->p0);
        sgVectorCopy(work->dests[2], way->p1);
        sgVectorCopy(work->dests[4], way->p2);
        sgVectorCopy(work->delete_plane, way->delete_planes[1]);
    } else {
        sgVectorCopy(work->dests[4], way->p0);
        sgVectorCopy(work->dests[2], way->p1);
        sgVectorCopy(work->dests[0], way->p2);
        sgVectorCopy(work->delete_plane, way->delete_planes[0]);
    }
    MakePositionBlurring(work->dests[0]);
    /* the corner is taken in three steps: 10 m before it, the corner, 10 m behind it */
    sgVectorSub(v, work->dests[0], work->dests[2]);
    sgVector3Normalize(v, v);
    sgVector3Scale(v, v, 2000.0f);
    sgVector3Add(work->dests[1], work->dests[2], v);
    sgVectorSub(v, work->dests[4], work->dests[2]);
    sgVector3Normalize(v, v);
    sgVector3Scale(v, v, 2000.0f);
    sgVector3Add(work->dests[3], work->dests[2], v);
    work->n_dests = 5;
    for (i = 1; i < work->n_dests; i++) MakePositionBlurring(work->dests[i]);
}

/* the second of a pair does as the first */
// XBOX 0x0014dde0 PC 0x00550230
static void CopyWork(MobWork *work, MobWork *from)
{
    sfCharacter *chara = &work->character;
    sgAnime *anm;
    int i;
    float r;
    MobAction *action;

    work->action = from->action;
    work->way_no = from->way_no;
    work->round_dir = from->round_dir;
    action = &action_table[work->action];
    r = from->current_speed / action->speed;
    anm = sfCharacterAnime(chara);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(action->anime_file));
    sgAnimeSetPlaySpeedRatio(anm, r);
    work->current_speed = from->current_speed;
    work->n_dests = from->n_dests;
    for (i = 0; i < from->n_dests; i++) sgVectorCopy(work->dests[i], from->dests[i]);
}

// XBOX 0x0014dea0 PC 0x00550300
static void RoomOutSideMob(sfObj *obj)
{
    static sgVec4 side[2] = { { 160.0f, 0.0f, 0.0f, 1.0f }, { -160.0f, 0.0f, 0.0f, 1.0f } };    /* where the second of a pair walks */
    MobWork *work = (MobWork *)obj->work_pt0;
    sfCharacter *chara = &work->character;
    sgVec4 v;
    float r;
    int n;
    int i;

    if (work->event_end) {
        sfObjDestruct(obj);
        return;
    }
    switch (obj->step) {
    case MOB_STEP_INIT: {
        MobType *mob = &mob_table[work->type];
        void *mdl_data = sfFileArcGetAddress(mob->model_file);
        void *tex_data = sfFileArcGetAddress(mob->texture_file);
        sfCharacterConstruct(chara, mdl_data, tex_data);
        if (work->pair_follower == 0) InitWork(work);
        else CopyWork(work, work->paired);
        work->this_obj = obj;
        sgVectorCopy(work->pos, work->dests[0]);
        work->current_dest = 1;
        sgVectorSub(v, work->dests[1], work->pos);
        sgVector3Normalize(work->move_dir, v);
        if (work->pair_follower) {
            MobWork *lead = work->paired;
            sgQuatMulVector(v, sfCharacterRot(&lead->character), side[work->round_dir]);
            sgVectorAdd(work->pos, v, lead->pos);
            sgAnimeSetCurrentFrame(sfCharacterAnime(chara), rand() >> 12 & 0xf);     /* 0 to 7: rand() has 15 bits, so the fourth is always 0 */
        }
        sfObjSetDestructor(obj, RoomOutSideMobDestuct);
        obj->step++;
        break;
    }
    case MOB_STEP_WALK: {
        sgVectorCardinalKey current;
        sgVectorCardinalKey next;
        if (work->pair_follower) work->current_dest = work->paired->current_dest;
        sgVectorCopy(current.p, work->pos);
        sgVector3Scale(current.Tsd, work->move_dir, work->current_speed * 15.0f);
        if (work->pair_follower == 0) {
            sgVectorCopy(next.p, work->dests[work->current_dest]);
        } else {
            MobWork *lead = work->paired;
            sgQuatMulVector(v, sfCharacterRot(&lead->character), side[work->round_dir]);
            sgVectorAdd(next.p, v, lead->pos);
        }
        n = work->current_dest + 1;
        if (n >= work->n_dests) n = work->n_dests - 1;
        sgVectorSub(v, work->dests[n], work->pos);
        if (work->action != MOB_ACTION_RUN) {
            sgVector3Normalize(v, v);
            sgVector3Scale(next.Tsd, v, work->current_speed * 15.0f);
        } else {
            sgVector3Scale(next.Tsd, v, 0.1f);
        }
        sgVector3Sub(v, work->dests[work->current_dest], work->pos);
        r = sgVector3Length(v);
        r = work->current_speed / r;
        if (r > 0.98f) {
            work->current_dest++;
            if (work->current_dest >= work->n_dests) {
                DeleteMobObj(obj);
                return;
            }
        }
        sgInterpVectorCardinal(v, &current, &next, r);
        sgVector3Sub(v, v, work->pos);
        sgVector3Normalize(work->move_dir, v);
        if (CheckArrival(work)) {
            work->current_dest++;
            if (work->current_dest >= work->n_dests) {
                DeleteMobObj(obj);
                return;
            }
        }
        break;
    }
    }
    sgVectorScale(v, work->move_dir, work->current_speed);
    sgVector3Add(work->pos, work->pos, v);
    for (i = 0; i < 2; i++) {                   /* the same test twice */
        if (sgVector3Dot(work->pos, work->delete_plane) + work->delete_plane[3] > 0.0f) {
            DeleteMobObj(obj);
            return;
        }
    }
}

static void RoomOutSideMobDraw(MobWork *work)
{
    sfCharacter *chara = &work->character;
    sgVec4 q;

    sfCharacterSetTrans(chara, work->pos);
    sgQuatFromVertices(q, sg_vector_unit_z, work->move_dir);
    sfCharacterSetRot(chara, q);
    sgAnimeProcess(sfCharacterAnime(chara));
    sfCharacterDraw(chara);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
