/* sh4/sys/apps/sf_obj.c: the object system. Nearly everything that acts in a scene is an object: the characters, items, events,
   effects. An object is one of the 300 places of a table, with a function that is called once in every frame and 1024 bytes of memory of its own
   (sfObj, sys_apps.h).

   To make one: sfObjAllocate finds a free place, sfObjConstruct gives it its function, and sfObjWorkAllocate hands out its memory. Each object
   belongs to a "thread", that is a group of objects that run together (GAME_THREAD_... in game_objs.h). gamemain/game.c runs the groups one after the
   other with sfObjExec and leaves some out during a demo or the pause; common/step.c runs group 0 in every frame. */
#define NO_PC_FLOATS                    /* see sh4.h, and docs/evidence.md */
#include "sys_apps.h"
#include "sg_utility.h"
#include <string.h>

/* sfCharacterDraw (sf_chara.c) draws no character that does not begin on a line of 16 bytes, and the objects' characters lie in here */
__declspec(align(16)) sfObj sf_obj_work[SF_OBJ_MAX] = { 0 };    /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c) */

// XBOX 0x00151600 PC 0x00553820
void sfObjInit(void)
{
    int i;
    for (i = 0; i < SF_OBJ_MAX; i++) sgQzero(&sf_obj_work[i], sizeof(sfObj));
}

/* Runs the objects of a thread, in the order of the table. */
// XBOX 0x00151630 PC 0x00553850
void sfObjExec(int thread_no)
{
    int i;
    sfObj *ptr = sf_obj_work;
    for (i = 0; i < SF_OBJ_MAX; i++, ptr++) {
        if (ptr->func && !(ptr->flag & 1) && ptr->thread_no == thread_no) ptr->func(ptr);
    }
}

/* Returns a free place of the table, cleared, or 0 if there is none. It is not taken yet: until sfObjConstruct has given it a function, the next call
   returns the same place again. */
// XBOX 0x00151850 PC 0x00553a50
sfObj *sfObjAllocate(void)
{
    int i;
    sfObj *ptr = sf_obj_work;

    for (i = 0; i < SF_OBJ_MAX; i++, ptr++) {
        if (ptr->func == 0) {
            sfObjConstruct(ptr, 0);
            return ptr;
        }
    }
    return 0;
}

/* Clears the object and gives it its function. It belongs to thread 0 until sfObjSetThread says otherwise. */
// XBOX 0x00151670 PC 0x005538a0
void sfObjConstruct(sfObj *obj, void *func)
{
    if (!obj) return;
    memset(obj, 0, sizeof(sfObj));
    obj->func = func;
    obj->work = obj->fwork;
}

/* The end of an object: runs its destructor, if it has one, then clears the place, which makes it free. */
// XBOX 0x001516a0 PC 0x00553aa0
void sfObjDestruct(sfObj *obj)
{
    void (*destruct_func)(sfObj *);

    if (!obj) return;
    destruct_func = obj->destructor;
    if (destruct_func) {
        sfObjSetDestructor(obj, 0);         /* so that it runs only once, even if it calls this function itself */
        destruct_func(obj);
    }
    memset(obj, 0, sizeof(sfObj));
}

// XBOX 0x001516d0 PC 0x005538d0
void sfObjSetDestructor(sfObj *obj, void (*func)(sfObj *)) { if (obj) obj->destructor = func; }
// XBOX 0x001516f0 PC 0x005538f0
void sfObjSetThread(sfObj *obj, int thread_no) { if (obj) obj->thread_no = thread_no; }

/* Returns how many bytes of the object's own memory are left, or -1 if none are. */
// XBOX 0x00151710 PC 0x00553910
int sfObjWorkRest(sfObj *obj)
{
    int no;

    if (!obj) return -1;
    no = obj->work - obj->fwork;
    if (no < 0 || no >= 256) return -1;
    return (256 - no) * sizeof(sfWork);
}

/* Gives size bytes of the object's own memory, or 0 if there is not so much left. It cannot be given back. */
// XBOX 0x00151740 PC 0x00553940
sfWork *sfObjWorkAllocate(sfObj *obj, int size)
{
    int isize = (size + 3) / 4;
    sfWork *last_work;

    if (!obj) return 0;
    if (sfObjWorkRest(obj) < size) return 0;
    last_work = obj->work;
    obj->work += isize;
    return last_work;
}

/* The same, at an address that is a multiple of 16, as vectors and matrices need it. */
// XBOX 0x001517a0 PC 0x005539a0
sfWork *sfObjWorkAllocateAlign16(sfObj *obj, int size)
{
    int isize = (size + 3) / 4;
    sfWork *last_work;

    if (!obj) return 0;
    last_work = obj->work;
    obj->work = (sfWork *)(((int)obj->work + 15) & ~15);
    if (sfObjWorkRest(obj) < size) {
        obj->work = last_work;
        return 0;
    }
    last_work = obj->work;
    obj->work += isize;
    return last_work;
}

/* Returns the first object with this function, or 0. */
// XBOX 0x00151820 PC 0x00553a20
sfObj *sfObjSearchFunc(void *func)
{
    int i;
    sfObj *ptr = sf_obj_work;

    for (i = 0; i < SF_OBJ_MAX; i++, ptr++) {
        if (ptr->func == func) return ptr;
    }
    return 0;
}

/* For objects that are to do nothing by themselves: a place without a function counts as free. */
// XBOX 0x00172250 PC 0x00401000
void sfObjFuncDummy(sfObj *obj) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
