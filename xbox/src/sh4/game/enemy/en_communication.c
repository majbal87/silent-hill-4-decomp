/* sh4/game/enemy/en_communication.c: messages between enemies: "I have found him", "I am hurt". A message has a place, a reach and a life;
   others of its kind look for the nearest one that reaches them. */
#include "enemy.h"

static EnemyCommunicationWork en_com_work;              /* 0xbe58cc */

// XBOX 0x00062b40 PC 0x0045e210
void EnemyCommunicationWorkInit(void)
{
    sfAllocateListConstruct(&en_com_work.work_list, sizeof(EnemyCommunication));
    en_com_work.id = 0;
}

// XBOX 0x00062b60 PC 0x0045e230
void EnemyCommunicationWorkAllDestruct(void) { sfAllocateListAllDestruct(&en_com_work.work_list); }

/* once per frame. A message that is sent with time 0 is heard only in the next frame; one with a time at once, and for that long */
// XBOX 0x00062b70 PC 0x0045e240
void EnemyCommunicationTimePasses(void)
{
    EnemyCommunication *pec, *npec;
    float dt;

    dt = EnemySecondPerFrame();
    pec = sfAllocateListTop(&en_com_work.work_list);
    while (pec) {
        npec = sfAllocateListNext(&en_com_work.work_list, pec);
        if (pec->time == 0.0f) {
            pec->time = 0.01f;
        } else {
            pec->time -= dt;
            if (pec->time <= 0.0f) sfAllocateListFree(&en_com_work.work_list, pec);
        }
        pec = npec;
    }
}

/* gives the message's id; 0: no memory */
// XBOX 0x00062bf0 PC 0x0045e2c0
int EnemyCommunicationSet(sfObj *obj, EnemyKind kind, EnemyCommunicationCommand com, float *pos, float dist, float time)
{
    EnemyCommunication *pec = sfAllocateListAllocate(&en_com_work.work_list);

    if (!pec) return 0;
    pec->obj = obj;
    pec->kind = kind;
    pec->com = com;
    sgVectorCopy(pec->pos, pos);
    pec->dist = dist;
    pec->time = time;
    pec->id = ++en_com_work.id;
    return en_com_work.id;
}

static EnemyCommunication *search_id(int id)
{
    EnemyCommunication *pec = sfAllocateListTop(&en_com_work.work_list);

    while (pec) {
        if (pec->id == id) return pec;
        pec = sfAllocateListNext(&en_com_work.work_list, pec);
    }
    return 0;
}

/* takes back all messages from obj */
// XBOX 0x00062c60 PC 0x0045e330
void EnemyCommunicationAnnulSameObj(sfObj *obj)
{
    EnemyCommunication *pec, *np;

    pec = sfAllocateListTop(&en_com_work.work_list);
    while (pec) {
        np = sfAllocateListNext(&en_com_work.work_list, pec);
        if (pec->obj == obj) sfAllocateListFree(&en_com_work.work_list, pec);
        pec = np;
    }
}

/* the id of the nearest message from that kind that reaches pos; 0: none */
// XBOX 0x00062cb0 PC 0x0045e380
int EnemyCommunicationTribe(EnemyKind kind, float *pos)
{
    int id = 0;
    EnemyCommunication *pec;
    sgVec4 vec;
    float d, dm;

    dm = 1.7014118e38f;
    pec = sfAllocateListTop(&en_com_work.work_list);
    while (pec) {
        if ((pec->kind == kind || kind == ENEMY_KIND_ALL) && pec->time != 0.0f) {
            sgVector3Sub(vec, pec->pos, pos);
            d = sgVector3Length(vec);
            if (d <= dm && d <= pec->dist) {
                dm = d;
                id = pec->id;
            }
        }
        pec = sfAllocateListNext(&en_com_work.work_list, pec);
    }
    return id;
}

/* the same among those that say com */
// XBOX 0x00062d60 PC 0x0045e460
int EnemyCommunicationSearch(EnemyKind kind, EnemyCommunicationCommand com, float *pos)
{
    int id = 0;
    EnemyCommunication *pec;
    sgVec4 vec;
    float d, dm;

    dm = 1.7014118e38f;
    pec = sfAllocateListTop(&en_com_work.work_list);
    while (pec) {
        if (pec->com == com && (pec->kind == kind || kind == ENEMY_KIND_ALL) && pec->time != 0.0f) {
            sgVector3Sub(vec, pec->pos, pos);
            d = sgVector3Length(vec);
            if (d <= dm && d <= pec->dist) {
                dm = d;
                id = pec->id;
            }
        }
        pec = sfAllocateListNext(&en_com_work.work_list, pec);
    }
    return id;
}

// XBOX 0x00062e20 PC 0x0045e550
EnemyCommunicationCommand EnemyCommunicationGetCommand(int id)
{
    EnemyCommunication *pec = search_id(id);
    if (!pec) return ENEMY_COM_VOID;
    return pec->com;
}

// XBOX 0x00062e60 PC 0x0045e590
void EnemyCommunicationGetPos(int id, float *pos)
{
    EnemyCommunication *pec = search_id(id);
    if (pec) sgVectorCopy(pos, pec->pos);
}

// XBOX 0x00062ea0 PC 0x0045e5e0
sfObj *EnemyCommunicationGetObj(int id)
{
    EnemyCommunication *pec = search_id(id);
    if (!pec) return 0;
    return pec->obj;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
