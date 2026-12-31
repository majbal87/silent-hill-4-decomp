/* sglib/renderer/TErender/model3_hits.c: the hit shapes stored in a model file, one list per bone. */
#include "sg_renderer.h"

/* The prototype has this list too, and like here nothing in this file uses it. All its functions are empty here (0x172250). */
static void HitEmpty(float *a, float *b, void *c) {}
static void (*func_list[6])(float *, float *, void *) = { 0, HitEmpty, HitEmpty, HitEmpty, HitEmpty, HitEmpty };

// XBOX 0x0002e620 PC 0x00427d50
void *Model3SkeletonHitEntry(void *model_, int skeleton_no)
{
    Model *model = model_;
    u32 *hits;

    if (model->hits_offset == 0) return 0;
    if ((u32)skeleton_no >= model->n_skeletons) return 0;
    hits = (u32 *)((char *)model + model->hits_offset);
    if (hits[skeleton_no] == 0) return 0;
    return (char *)model + hits[skeleton_no];
}

// XBOX 0x0002e650 PC 0x00427d80
int Model3HitEntryNData(void *entry_)
{
    Model3HitEntry *entry = entry_;
    return entry ? entry->n_data : 0;
}

// XBOX 0x0002e660 PC 0x00427d90
int Model3HitEntryNthKind(void *entry_, int n)
{
    Model3HitEntry *entry = entry_;
    return (u32)n < entry->n_data ? entry->data[n].kind : 0;
}

// XBOX 0x0002e680 PC 0x00427db0
int Model3HitEntryNthId(void *entry_, int n)
{
    Model3HitEntry *entry = entry_;
    return (u32)n < entry->n_data ? entry->data[n].id : 0;
}

// XBOX 0x0002e6a0 PC 0x00427dd0
void *Model3HitEntryNthBody(void *entry_, int n)
{
    Model3HitEntry *entry = entry_;
    return (u32)n < entry->n_data ? (char *)entry + entry->data[n].offset : 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
