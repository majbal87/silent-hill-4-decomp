/* sh4/game/event/spiral0/ev_spiral0_setbg.c: the bodies that float beside the spiral stairs. A table says which stand in which scene; those of
   scene 2, figures in wire cages, have no animation: they fall past the stairs again and again, or, one time in four, rise.
   Without a place of its own: StSpiDraw (the linker made it one with a function of room_outside_demomob.c, 0x14c9f0). */
#include "ev_spiral0.h"

typedef struct {                                /* behind sfObj.work_pt0 */
    sgVec4 pos0;                                /* 000 */
    sfCharacter chara;                          /* 010 */
    int n;                                      /* 100 place in st_set_data */
    int timer;                                  /* 104 frames until it moves */
    float h;                                    /* 108 height */
    float v;                                    /* 10c speed: units in a frame */
    float dv;                                   /* 110 */
} StSpiWork;                                    /* 0x120 bytes */
typedef struct {
    void (*func)(int n);                        /* 00 */
    sgVec4 pos0;                                /* 04 */
    sgVec4 rot;                                 /* 14 */
    int emb;                                    /* 24 files: model, texture, animation (0: none) */
    int emt;                                    /* 28 */
    int anm;                                    /* 2c */
    int room_no;                                /* 30 the scene; 0: none, never made; -1: the table's end */
} StSetData;                                    /* 0x34 bytes */
#define ST_FILE(n) (FILE_ST_ALL + ((n) << 16))  /* file n of the stairs' archive */

/* sfObj.step of a body: with an animation it stays in the first */
#define ST_SPI_STEP_BEGIN 0
#define ST_SPI_STEP_PLACE 1                     /* the figures of scene 2: above, */
#define ST_SPI_STEP_WAIT 2                      /* a while of nothing, */
#define ST_SPI_STEP_MOVE 3                      /* down or up, then again a while of nothing */
#define ST00_STEP_SET 0                         /* sfObj.step of ST00ControlSet: only once */

void StSpiDraw(sfObj *obj);
static void StSpiInit(int n);
static StSetData st_set_data[] = {
    { StSpiInit, { -949.4151f, -1800.0f, 2172.5615f, 1.0f }, { 0.0f, 0.999857f, 0.0f, 0.01689f }, ST_FILE(15), ST_FILE(3), 0, 2 },
    { StSpiInit, { -2395.647f, -1800.0f, 2508.0225f, 1.0f }, { 0.0f, 0.956283f, 0.0f, 0.292442f }, ST_FILE(16), ST_FILE(4), 0, 2 },
    { StSpiInit, { -2938.4932f, -1800.0f, 1228.2675f, 1.0f }, { 0.0f, 0.887611f, 0.0f, 0.460594f }, ST_FILE(17), ST_FILE(5), 0, 2 },
    { StSpiInit, { 379.20752f, 1171.6403f, 101.99397f, 1.0f }, { 0.0f, 0.937088f, 0.0f, -0.349094f }, ST_FILE(12), ST_FILE(0), ST_FILE(24), 0 },
    { StSpiInit, { -2009.796f, 3341.5752f, -1290.5172f, 1.0f }, { 0.0f, 0.291002f, 0.0f, 0.956722f }, ST_FILE(13), ST_FILE(1), ST_FILE(25), 0 },
    { StSpiInit, { -1986.6335f, 3354.7485f, -1253.4734f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, ST_FILE(14), ST_FILE(2), ST_FILE(26), 0 },
    { StSpiInit, { -1986.9207f, 3320.6624f, -1248.1156f, 1.0f }, { 0.0f, 0.300078f, 0.0f, 0.953915f }, ST_FILE(18), ST_FILE(6), ST_FILE(27), 3 },
    { StSpiInit, { 441.86206f, 956.03625f, 95.723976f, 1.0f }, { -0.00746f, -0.744333f, 0.010521f, 0.667685f }, ST_FILE(19), ST_FILE(7), ST_FILE(28), 4 },
    { StSpiInit, { -1975.4604f, 541.26764f, -1220.7249f, 1.0f }, { 0.0f, 0.320662f, 0.0f, 0.947194f }, ST_FILE(20), ST_FILE(8), ST_FILE(29), 0 },
    { StSpiInit, { -1831.981f, 3167.693f, -1363.4082f, 1.0f }, { 0.0f, 0.387829f, 0.0f, 0.921732f }, ST_FILE(21), ST_FILE(9), ST_FILE(30), 0 },
    { StSpiInit, { -1961.9846f, 3348.0864f, -1264.1755f, 1.0f }, { 0.0f, 0.295793f, 0.0f, 0.955252f }, ST_FILE(21), ST_FILE(9), ST_FILE(31), 0 },
    { StSpiInit, { -1986.2217f, 2995.4668f, -1266.5449f, 1.0f }, { 0.0f, 0.309307f, 0.0f, 0.950962f }, ST_FILE(21), ST_FILE(9), ST_FILE(32), 0 },
    { StSpiInit, { 428.72473f, 1154.9402f, 55.511356f, 1.0f }, { 0.0f, 0.999735f, 0.0f, 0.023025f }, ST_FILE(22), ST_FILE(10), ST_FILE(33), 0 },
    { StSpiInit, { -2021.4729f, 5873.3315f, -1300.018f, 1.0f }, { -0.004394f, 0.512472f, -0.043401f, 0.857595f }, ST_FILE(23), ST_FILE(11), ST_FILE(34), 5 },
    { StSpiInit, { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f }, 0, 0, 0, -1 }
};

void StSpiDraw(sfObj *obj) { sfCharacterDraw(&((StSpiWork *)obj->work_pt0)->chara); }

// XBOX 0x000ea320 PC 0x004e7270
static void StSpiMain(sfObj *obj)
{
    StSpiWork *sswptr;
    sgVec4 last_pos;
    int n;

    sswptr = (StSpiWork *)obj->work_pt0;
    n = sswptr->n;
    switch (obj->step) {
    case ST_SPI_STEP_BEGIN:
        if (st_set_data[n].anm) sgAnimeProcess(sfCharacterAnime(&sswptr->chara));
        else obj->step++;
        break;
    case ST_SPI_STEP_PLACE:
        sgVectorCopy(last_pos, sswptr->pos0);
        sfCharacterSetTrans(&sswptr->chara, last_pos);
        sswptr->timer = (sgMathRandI() & 0xff) + 32;
        sswptr->v = 100.0f;
        sswptr->dv = 0.0f;
        sswptr->h = -1800.0f;
        obj->step++;
        break;
    case ST_SPI_STEP_WAIT:
        if (--sswptr->timer == 0) obj->step++;
        break;
    case ST_SPI_STEP_MOVE:
        sgVectorCopy(last_pos, sswptr->pos0);
        sswptr->v += sswptr->dv;
        if (sswptr->v < -250.0f) sswptr->v = -250.0f;
        sswptr->h += sswptr->v;
        last_pos[1] = sswptr->h;
        sfCharacterSetTrans(&sswptr->chara, last_pos);
        if (last_pos[1] > 7000.0 || last_pos[1] < -1800.0) {
            sswptr->timer = (sgMathRandI() & 0xff) + 32;
            if (sgMathRandI() & 3) {
                sswptr->v = 100.0f;
                sswptr->dv = 0.0f;
                sswptr->h = -1800.0f;
            } else {
                sswptr->v = 0.0f;
                sswptr->dv = -2.0f;
                sswptr->h = 7000.0f;
            }
            obj->step = ST_SPI_STEP_WAIT;
        }
        break;
    }
}

// XBOX 0x000ea520 PC 0x004e7480
static void StSpiDestruct(sfObj *obj) { sfCharacterDestruct(&((StSpiWork *)obj->work_pt0)->chara); }

/* n: place in st_set_data. The first three choose their looks. BUG (original): & 2 gives only 0 or 2, so the second of the three is never seen */
// XBOX 0x000ea540 PC 0x004e74a0
static void StSpiInit(int n)
{
    StSpiWork *sswptr;
    sfCharacter *chara;
    sfObj *optr;
    sgAnime *anm;
    int n2;

    optr = sfObjAllocate();
    sfObjConstruct(optr, StSpiMain);
    optr->work_pt0 = sfObjWorkAllocateAlign16(optr, sizeof(StSpiWork));
    sswptr = (StSpiWork *)optr->work_pt0;
    sgVectorCopy(sswptr->pos0, st_set_data[n].pos0);
    sswptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, StSpiDraw);
    n2 = n;
    if (n == 0 || n == 1 || n == 2) n2 = sgMathRandI() & 2;
    chara = &sswptr->chara;
    sfCharacterConstruct(chara, sfFileArcGetAddress(st_set_data[n2].emb), sfFileArcGetAddress(st_set_data[n2].emt));
    sfCharacterSetTrans(chara, sswptr->pos0);
    sfCharacterSetRot(chara, st_set_data[n2].rot);
    GameObjEntryCharacter(optr, chara);
    if (st_set_data[n2].anm) {
        anm = sfCharacterAnime(chara);
        sgAnimeSetPlayData(anm, sfFileArcGetAddress(st_set_data[n2].anm));
        sgAnimeSetPlaySpeedRatio(anm, 1.0f);
    }
    sfObjSetDestructor(optr, StSpiDestruct);
}

// XBOX 0x000ea650 PC 0x004e75c0
void ST00ControlSet(sfObj *obj)
{
    int i;
    int room_no;

    room_no = gamew.scene;
    switch (obj->step) {
    case ST00_STEP_SET:
        for (i = 0; st_set_data[i].room_no != -1; i++) {
            if (st_set_data[i].room_no == room_no) st_set_data[i].func(i);
        }
        obj->step++;
        break;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
