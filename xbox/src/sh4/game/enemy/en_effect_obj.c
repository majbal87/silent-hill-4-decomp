/* sh4/game/enemy/en_effect_obj.c: effects that stand somewhere as objects of their own: pools of blood, flames, torches. An effect object is an
   enemy without EnemyObjCommonWork; its EnemyEffectObjData is at work_pt1. */
#define NO_PC_FLOATS                    /* XBOX: of the files en_effect_obj.c, en_event.c, en_eventdrive.c, en_external.c, en_ikhandle.c the Xbox
                                           program has the three numbers of sh4.h for 3 only. Which ones cannot be told from the program;
                                           that en_event.c, en_eventdrive.c and en_external.c have them is a guess */
#include "enemy.h"
#include "sg_utility.h"

#define EFFECT_DATA(obj) ((EnemyEffectObjData *)(obj)->work_pt1)

typedef struct {
    EnemyEffectObjData *objtop;             /* 0 */
    EnemyEffectObjData *objlast;            /* 4 */
    int number;                             /* 8 */
} EnemyEffectObjWork;
static EnemyEffectObjWork en_effect_obj_work;       /* 0xbe58ec */

// XBOX 0x000665e0 PC 0x00462390
void EnemyEffectObjWorkInit(void) { sgQzero(&en_effect_obj_work, sizeof(en_effect_obj_work)); }

/* empty in the prototype too */
// XBOX 0x00172250 PC 0x00401000
void EnemyEffectObjWorkAllDestruct(void) {}

/* a new effect; 0: there is no such kind, or no room. The effects stand behind the enemies in the table of kinds */
// XBOX 0x000665f0 PC 0x004623a0
sfObj *EnemyEffectObjSet(EnemyEffectKind kind, float *pos, float rot, int type)
{
    EnemyKindTable *pt;

    if (kind <= ENEMY_EFFECT_NONE || kind >= ENEMY_EFFECT_MAX) return 0;
    pt = EnemyKindTableGetAddress(ENEMY_KIND_SAMPLE + kind);
    return EnemyMakeNewObj(0, 0, pos, rot, type, pt->func, pt->cnst, pt->dest, pt->rend);
}

/* the effect's own construction calls this. attr: one bit for each EnemyEffectAttribute */
// XBOX 0x00066640 PC 0x004623f0
void EnemyEffectObjEntry(sfObj *obj, EnemyEffectKind kind, int attr)
{
    EnemyEffectObjData *efd;

    efd = EnemySubObjWork2AllocateAlign16(obj, sizeof(EnemyEffectObjData));
    efd->obj = obj;
    efd->kind = kind;
    efd->attr = attr;
    efd->next = 0;
    if (en_effect_obj_work.objlast) en_effect_obj_work.objlast->next = efd;
    else en_effect_obj_work.objtop = efd;
    en_effect_obj_work.objlast = efd;
    en_effect_obj_work.number++;
}

// XBOX 0x000666a0 PC 0x00462450
void EnemyEffectObjRemove(sfObj *obj)
{
    EnemyEffectObjData *efd, *pefd;

    efd = en_effect_obj_work.objtop;
    pefd = 0;
    while (efd) {
        if (efd->obj == obj) {
            if (pefd) pefd->next = efd->next;
            else en_effect_obj_work.objtop = efd->next;
            if (!efd->next) en_effect_obj_work.objlast = pefd;
            en_effect_obj_work.number--;
            break;
        }
        pefd = efd;
        efd = efd->next;
    }
}

/* what EnemyEffectObjSet or the scene's data said */
// XBOX 0x000666f0 PC 0x004624a0
void EnemyEffectObjGetFirstPos(sfObj *obj, float *pos)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    pos[0] = pse->x;
    pos[1] = pse->y;
    pos[2] = pse->z;
    pos[3] = 0.0f;
}

// XBOX 0x00066720 PC 0x004624d0
float EnemyEffectObjGetFirstRot(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    return pse->rot;
}

// XBOX 0x00066740 PC 0x004624f0
int EnemyEffectObjGetFirstType(sfObj *obj)
{
    GameObjEnemyData *pse = GameObjGetWorkEnemy(obj);
    return pse->ini;
}

/* it is removed when its turn comes next */
// XBOX 0x00066760 PC 0x00462510
void EnemyEffectObjSuicide(sfObj *obj) { obj->func = GameObjDestruct; }

/* the game itself is to treat it as an effect from now on, no longer as an enemy */
// XBOX 0x00066770 PC 0x00462520
void EnemyEffectObjSetEffectType(sfObj *obj) { if (obj) SCENE_WORK(obj)->type = GAME_OBJ_TYPE_EFFECT; }

// XBOX 0x00066790 PC 0x00462540
void EnemyEffectObjSetPos(sfObj *obj, float *pos)
{
    EnemyEffectObjData *efd = EFFECT_DATA(obj);
    sgVectorCopy(efd->pos, pos);
}

// XBOX 0x000667b0 PC 0x00462570
float *EnemyEffectObjPos(sfObj *obj)
{
    if (!GameObjGetExistence(obj)) return sg_vector_zero;
    return EFFECT_DATA(obj)->pos;
}

// XBOX 0x000667d0 PC 0x004625a0
EnemyEffectKind EnemyEffectObjKind(sfObj *obj)
{
    if (!GameObjGetExistence(obj)) return ENEMY_EFFECT_NONE;
    return EFFECT_DATA(obj)->kind;
}

// XBOX 0x000667f0 PC 0x004625c0
int EnemyObjIsEffect(sfObj *obj)
{
    EnemyEffectObjData *efd;

    efd = en_effect_obj_work.objtop;
    while (efd) {
        if (efd->obj == obj) return 1;
        efd = efd->next;
    }
    return 0;
}

/* the one after obj; 0: the first */
sfObj *EnemyEffectObjSearch(sfObj *obj)
{
    EnemyEffectObjData *efd;

    if (!obj) efd = en_effect_obj_work.objtop;
    else efd = EFFECT_DATA(obj)->next;
    if (!efd) return 0;
    return efd->obj;
}

// XBOX 0x00066820 PC 0x004625f0
sfObj *EnemyEffectObjSearchAttribute(EnemyEffectAttribute attr, sfObj *obj)
{
    u32 a;

    a = 1 << attr;
    do {
        obj = EnemyEffectObjSearch(obj);
        if (!obj) return 0;
    } while (!(EFFECT_DATA(obj)->attr & a));
    return obj;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
