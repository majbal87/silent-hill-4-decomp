/* sh4/game/enemy/en_eventdrive.c: "when that is so, do this". Every frame an enemy registers conditions and what to do when they are met, mostly
   a change of its step. At the start of the next frame, before the enemies run again (EnemyExecute), EnemyEventDriven asks all tests in order,
   carries out what belongs to those that say yes, and forgets everything. So a condition that is to go on counting is registered again each frame.
   Of the changes of step made here only the first in a frame counts for each enemy (ENEMY_FLAG_STEP_CHANGE): what is registered first wins.
   EnemyObjSetStep itself does not look at that flag.
   Test and action functions for general use have ED in their names; the data they get must live until that next frame. */
#include "enemy.h"

static EnemyEventDriveWork en_event_drive_work;         /* 0xfcefe0 */

// PC 0x004626b0
void EnemyEventDriveWorkInit(void)
{
    sfAllocateList2Construct(&en_event_drive_work.work_list, sizeof(EnemyEventDriveData));
    sfAllocateList2Construct(&en_event_drive_work.work_list_cs, sizeof(EnemyEventDriveChangeStepData));
}

/* test_func 0: always. Its answer is handed to exec_func */
// PC 0x004626d0
void EnemyEventSet(int (*test_func)(void *), void *test_data, void (*exec_func)(void *, int), void *exec_data)
{
    EnemyEventDriveData *ped = sfAllocateList2Allocate(&en_event_drive_work.work_list);

    if (!ped) return;
    ped->test_func = test_func;
    ped->test_data = test_data;
    ped->exec_func = exec_func;
    ped->exec_data = exec_data;
}

// PC 0x00462700
static void EnemyEDChangeStep(void *exec_data, int result)
{
    EnemyEventDriveChangeStepData *csd = exec_data;

    if (!EnemyObjCheckAndSetStepChangeFlag(csd->obj)) EnemyObjSetStep(csd->obj, csd->step);
}

// PC 0x00462730
void EnemyEDNextSubStep(void *obj, int result) { if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjNextSubStep(obj); }
// PC 0x004b4b40 (an identical function of en_pickgirl.c: the linker kept only that copy)
void EnemyEDPrevSubStep(void *obj, int result) { if (!EnemyObjCheckAndSetStepChangeFlag(obj)) EnemyObjPrevSubStep(obj); }

// PC 0x00462750
void EnemyEventSetChangeStep(int (*test_func)(void *), void *test_data, void *obj, int step)
{
    EnemyEventDriveChangeStepData *csd = sfAllocateList2Allocate(&en_event_drive_work.work_list_cs);

    if (!csd) return;
    csd->obj = obj;
    csd->step = step;
    EnemyEventSet(test_func, test_data, EnemyEDChangeStep, csd);
}

// PC 0x004627a0
void EnemyEventSetNextSubStep(int (*test_func)(void *), void *test_data, void *obj)
{
    EnemyEventSet(test_func, test_data, EnemyEDNextSubStep, obj);
}

// PC 0x004627d0
void EnemyEventSetPrevSubStep(int (*test_func)(void *), void *test_data, void *obj)
{
    EnemyEventSet(test_func, test_data, EnemyEDPrevSubStep, obj);
}

/* Takes back what was registered in this frame with this test and this data. What is registered next takes its place in the order. */
// PC 0x00462800
void EnemyEventAnnul(int (*test_func)(void *), void *test_data)
{
    EnemyEventDriveData *ped, *pnext;

    ped = sfAllocateList2Top(&en_event_drive_work.work_list);
    while (ped) {
        pnext = sfAllocateList2Next(&en_event_drive_work.work_list, ped);
        if (ped->test_func == test_func && ped->test_data == test_data) sfAllocateList2Free(&en_event_drive_work.work_list, ped);
        ped = pnext;
    }
}

// PC 0x00462860
void EnemyEventDriveWorkAllDestruct(void)
{
    sfAllocateList2AllDestruct(&en_event_drive_work.work_list);
    sfAllocateList2AllDestruct(&en_event_drive_work.work_list_cs);
}

// PC 0x00462880
void EnemyEventDriven(void)
{
    EnemyEventDriveData *ped, *pnext;
    int r;

    ped = sfAllocateList2Top(&en_event_drive_work.work_list);
    while (ped) {
        if (ped->test_func) r = ped->test_func(ped->test_data);
        else r = 1;
        if (r) ped->exec_func(ped->exec_data, r);
        pnext = sfAllocateList2Next(&en_event_drive_work.work_list, ped);
        sfAllocateList2Free(&en_event_drive_work.work_list, ped);
        ped = pnext;
    }
    sfAllocateList2AllDestruct(&en_event_drive_work.work_list_cs);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
