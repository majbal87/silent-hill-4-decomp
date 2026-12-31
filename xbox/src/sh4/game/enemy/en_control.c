/* sh4/game/enemy/en_control.c: the list of all enemies in the scene, the dead ones too, linked through EnemyObjCommonWork.nextobj */
#define NO_PC_FLOATS                    /* XBOX: of the files en_communication.c, en_control.c the Xbox program has the three numbers of sh4.h for
                                           1 only. Which ones cannot be told from the program; that en_communication.c has them is a guess */
#include "enemy.h"

static EnemyControlWork en_control;

// XBOX 0x00062ee0 PC 0x0045e620
void EnemyControlReset(void) { sgQzero(&en_control, sizeof(en_control)); }

// XBOX 0x00062ef0 PC 0x0045e630
void EnemyControlEntry(sfObj *obj)
{
    sfObj *obj2 = en_control.objlast;

    if (obj2) {
        EnemyObjSetNext(obj2, obj);
        en_control.objlast = obj;
    } else {
        en_control.objtop = obj;
        en_control.objlast = obj;
    }
    en_control.num++;
}

// XBOX 0x00062f30 PC 0x0045e670
void EnemyControlLeave(sfObj *obj)
{
    sfObj *obj2, *pre;

    obj2 = en_control.objtop;
    pre = 0;
    while (obj2) {
        if (obj == obj2) {
            if (pre) EnemyObjSetNext(pre, EnemyObjNext(obj));
            else en_control.objtop = EnemyObjNext(obj);
            if (en_control.objlast == obj) en_control.objlast = pre;
            EnemyObjSetNext(obj, 0);
            en_control.num--;
            return;
        }
        pre = obj2;
        obj2 = EnemyObjNext(obj2);
    }
}

// XBOX 0x00062fa0 PC 0x0045e6e0
void EnemyControlAllDestruct(void)
{
    sfObj *obj, *nobj;

    obj = en_control.objtop;
    while (obj) {
        nobj = EnemyObjNext(obj);
        GameObjDestruct(obj);
        obj = nobj;
    }
    EnemyControlReset();
}

// XBOX 0x00062fe0 PC 0x0045e720
int EnemyControlNumber(void) { return en_control.num; }

// XBOX 0x00062ff0 PC 0x0045e730
int EnemyObjInControl(sfObj *obj)
{
    sfObj *tobj = en_control.objtop;

    while (tobj) {
        if (obj == tobj) return 1;
        tobj = EnemyObjNext(tobj);
    }
    return 0;
}

/* the enemy after obj; 0: the first */
// XBOX 0x00063020 PC 0x0045e760
sfObj *EnemyControlSearchObj(sfObj *obj)
{
    if (!obj) return en_control.objtop;
    return EnemyObjNext(obj);
}

/* the same among those of one kind (or ENEMY_KIND_ALL) */
// XBOX 0x00063040 PC 0x0045e780
sfObj *EnemyControlSearchObjKind(EnemyKind kind, sfObj *obj)
{
    if (kind == ENEMY_KIND_ALL) return EnemyControlSearchObj(obj);
    if (!obj) obj = en_control.objtop;
    else obj = EnemyObjNext(obj);
    while (obj) {
        if (EnemyObjKind(obj) == kind) return obj;
        obj = EnemyObjNext(obj);
    }
    return 0;
}

// XBOX 0x000630b0 PC 0x0045e7f0
sfObj *EnemyControlSearchObjID(u32 id)
{
    sfObj *obj = en_control.objtop;

    while (obj) {
        if (EnemyObjID(obj) == id) return obj;
        obj = EnemyObjNext(obj);
    }
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
