/* sh4/sys/apps/sf_step.c: which step a nested job is at. The program is a tree of jobs that run one step in every frame: the program itself
   (common/step.c), in it the title or the game, in that a stage, and so on. Each level of the tree has its own number here. A job runs its parts
   between sfStepPush and sfStepPop, and inside asks with sfStepGet how far its own part has come. To change a level's step sets all deeper levels
   back to 0, so that the next part begins at its beginning.

   The map, the memos and the options count in the same way, but with functions and numbers of their own (miscStep..., misc_map_memo.c). */
#define NO_PC_FLOATS                    /* see sh4.h, and docs/evidence.md */
#include "sys_apps.h"
#include <string.h>

typedef struct {
    int level;                              /* 00 the level that runs now */
    int step[SF_STEP_LEVEL_MAX];            /* 04 the step of each */
} sfStepWork;

static sfStepWork sf_step_work;
sfStepWork reserved_step;                   /* only sfStepRestore reads it, and nothing writes it: it is always 0 */

// PC 0x00555bf0
void sfStepInit(void) { memset(&sf_step_work, 0, sizeof(sf_step_work)); }
/* Sets a level's step from outside, and leaves the deeper ones as they are. */
// PC 0x00555c10
void sfStepSetLevel(int level, int value) { sf_step_work.step[level] = value; }
// PC 0x00555c20
void sfStepPush(void) { sf_step_work.level++; }
// PC 0x00555c30
void sfStepPop(void) { sf_step_work.level--; }
// PC 0x00555c40
int sfStepGet(void) { return sf_step_work.step[sf_step_work.level]; }

// PC 0x00555c50
void sfStepSet(int value)
{
    int i;

    sf_step_work.step[sf_step_work.level] = value;
    for (i = sf_step_work.level + 1; i < SF_STEP_LEVEL_MAX; i++) sf_step_work.step[i] = 0;
}

// PC 0x00555c80
void sfStepUp(void)
{
    int i;

    sf_step_work.step[sf_step_work.level]++;
    for (i = sf_step_work.level + 1; i < SF_STEP_LEVEL_MAX; i++) sf_step_work.step[i] = 0;
}

/* Meant to bring back steps that were kept in reserved_step. As nothing is ever kept, it does the same as sfStepInit. */
// PC 0x00555cb0
void sfStepRestore(void) { sf_step_work = reserved_step; }

/* ORDER: 120 bytes that nothing uses; origin unknown (docs/evidence.md). */
static char unused_1236d88[120] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
