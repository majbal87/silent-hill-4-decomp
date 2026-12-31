/* sh4/sys/apps/sf_astar.c: A* search. The caller gives the state (64 bytes) and five functions; the way found comes back in found_path. */
#define NO_PC_FLOATS                    /* XBOX: of the files sf_allocatelist.c, sf_astar.c, sf_gauge.c the Xbox program has the three numbers of
                                           sh4.h for 1 only. Which ones cannot be told from the program; that sf_gauge.c has them is a guess */
#include "sys_apps.h"
#include <float.h>
#include <string.h>

typedef enum { OPEN_LIST, CLOSED_LIST } sfAsListType;

// XBOX 0x0014f3b0 PC 0x00551980
void sfAstarSearchInit(sfAstarWork *work)
{
    work->data = 0;
    work->data_size = 0;
    sfAsNodeClear(&work->start_state);
    sfAsNodeClear(&work->goal_state);
    work->found_path = 0;
    work->GetEstimatedCost = 0;
    work->GetCost = 0;
    work->GetNext = 0;
    work->Compare = 0;
    work->IsGoal = 0;
    work->list_mng.open_top = 0;
    work->list_mng.open_num = 0;
    work->list_mng.closed_top = 0;
    work->list_mng.closed_num = 0;
    work->list_mng.push_cnt = 0;
}

// XBOX 0x0014eb10 PC 0x00551160
void sfAstarSearchDataSet(sfAstarWork *work, void *data, int data_size)
{
    if (!work) return;
    work->data = data;
    work->data_size = data_size;
}

// XBOX 0x0014eb30 PC 0x00551180
void sfAsFuncSet_GetEstimatedCost(sfAstarWork *work, sfAsCostFunc f) { if (work && f) work->GetEstimatedCost = f; }
// XBOX 0x0014eb50 PC 0x005511a0
void sfAsFuncSet_GetCost(sfAstarWork *work, sfAsCostFunc f) { if (work && f) work->GetCost = f; }
// XBOX 0x0014eb70 PC 0x005511c0
void sfAsFuncSet_GetNext(sfAstarWork *work, sfAsStateFunc f) { if (work && f) work->GetNext = f; }
// XBOX 0x0014eb90 PC 0x005511e0
void sfAsFuncSet_Compare(sfAstarWork *work, sfAsStateFunc f) { if (work && f) work->Compare = f; }
// XBOX 0x0014ebb0 PC 0x00551200
void sfAsFuncSet_IsGoal(sfAstarWork *work, sfAsStateFunc f) { if (work && f) work->IsGoal = f; }

/* the open list is kept in the order of TotalCost, the lowest first */
// XBOX 0x0014ebd0 PC 0x00551220
static void PushOpenList(sfAstarWork *work, _sfAsNode *new_node)
{
    _sfAsNode *p = work->list_mng.open_top;
    unsigned int i;
    unsigned int num = work->list_mng.open_num;
    int found;
    _sfAsNode *old;

    if (num == 0) {
        work->list_mng.open_top = new_node;
        new_node->next = 0;
    } else {
        found = 0;
        old = p;
        for (i = 0; i < num; i++) {
            if (new_node->TotalCost < p->TotalCost) {
                if (i == 0) {
                    new_node->next = work->list_mng.open_top;
                    work->list_mng.open_top = new_node;
                } else {
                    new_node->next = p;
                    old->next = new_node;
                }
                found = 1;
                break;
            }
            old = p;
            p = p->next;
        }
        if (!found) {
            new_node->next = 0;
            old->next = new_node;
        }
    }
    new_node->id = work->list_mng.push_cnt;
    work->list_mng.push_cnt++;
    work->list_mng.open_num++;
}

// XBOX 0x0014ec70 PC 0x005512d0
static void PushClosedList(sfAstarWork *work, _sfAsNode *new_node)
{
    _sfAsNode *p = work->list_mng.closed_top;
    unsigned int i;
    unsigned int num = work->list_mng.closed_num;
    int found;
    _sfAsNode *old;

    if (num == 0) {
        work->list_mng.closed_top = new_node;
        new_node->next = 0;
    } else {
        found = 0;
        old = p;
        for (i = 0; i < num; i++) {
            if (new_node->TotalCost < p->TotalCost) {
                if (i == 0) {
                    new_node->next = work->list_mng.closed_top;
                    work->list_mng.closed_top = new_node;
                } else {
                    new_node->next = p;
                    old->next = new_node;
                }
                found = 1;
                break;
            }
            old = p;
            p = p->next;
        }
        if (!found) {
            new_node->next = 0;
            old->next = new_node;
        }
    }
    work->list_mng.closed_num++;
}

/* takes the node with that id out of the list; does not free it */
// XBOX 0x0014ed20 PC 0x00551380
static void RemoveNode(sfAstarWork *work, _sfAsNode *node, sfAsListType type)
{
    _sfAsNode **top = &work->list_mng.open_top;
    _sfAsNode *p, *old;
    unsigned int num = work->list_mng.open_num;
    unsigned int i;

    if (type == CLOSED_LIST) {
        top = &work->list_mng.closed_top;
        num = work->list_mng.closed_num;
        work->list_mng.closed_num = num - 1;
    } else {
        work->list_mng.open_num = num - 1;
    }
    p = *top;
    old = p;
    for (i = 0; i < num; i++) {
        if (p->id == node->id) {
            if (i == 0) {
                *top = (*top)->next;
                p->next = 0;
            } else {
                old->next = p->next;
                p->next = 0;
            }
            break;
        }
        old = p;
        p = p->next;
    }
}

// XBOX 0x0014edc0 PC 0x00551420
static _sfAsNode *GetLowestCostNode(sfAstarWork *work)
{
    _sfAsNode *rtv = 0;
    _sfAsNode *p = work->list_mng.open_top;
    float lowest = FLT_MAX;
    unsigned int i;

    for (i = 0; i < work->list_mng.open_num; i++) {
        if (p->TotalCost < lowest) {
            lowest = p->TotalCost;
            rtv = p;
        }
        p = p->next;
    }
    if (rtv) RemoveNode(work, rtv, OPEN_LIST);
    return rtv;
}

// XBOX 0x0014ee70 PC 0x00551480
static void ClearOpenClosedList(sfAstarWork *work)
{
    unsigned int i;
    _sfAsNode *p, *tmp;

    p = work->list_mng.open_top;
    for (i = 0; i < work->list_mng.open_num; i++) {
        tmp = p;
        p = p->next;
        sfMemorySmallFree(tmp);
    }
    work->list_mng.open_top = 0;
    p = work->list_mng.closed_top;
    for (i = 0; i < work->list_mng.closed_num; i++) {
        tmp = p;
        p = p->next;
        sfMemorySmallFree(tmp);
    }
    work->list_mng.closed_top = 0;
}

/* a cheaper way to a node of the open list: the new node takes the old one's place */
static __inline void AdjustNode(sfAstarWork *work, _sfAsNode *old_node, _sfAsNode *new_node)
{
    _sfAsNode *p = work->list_mng.open_top;
    unsigned int num = work->list_mng.open_num;
    unsigned int i;

    for (i = 0; i < num; i++) {
        if (p->id == old_node->id) {
            RemoveNode(work, p, OPEN_LIST);
            sfMemorySmallFree(p);
            PushOpenList(work, new_node);
            break;
        }
        p = p->next;
    }
}

// XBOX 0x0014eef0 PC 0x00551500
static _sfAsNode *SearchSameNode(sfAstarWork *work, _sfAsNode *list_top, unsigned __int64 num, _sfAsNode *target)
{
    unsigned int i;
    _sfAsNode *p = list_top;
    _sfAsNode *rtv = 0;

    for (i = 0; i < num; i++) {
        if (work->Compare(p, target, work->data, work->data_size)) {
            rtv = p;
            break;
        }
        p = p->next;
    }
    return rtv;
}

static __inline int IsEmpty(sfAstarWork *work) { return work->list_mng.open_top == 0; }

// XBOX 0x0014ef50 PC 0x00551560
void sfAsNodeClear(_sfAsNode *node)
{
    if (!node) return;
    memset(node, 0, sizeof(*node));
    node->id = -1;
}

/* copies the way that begins with src into one block of memory */
// XBOX 0x0014ef70 PC 0x00551580
static void CopyFoundPath(sfAstarWork *work, _sfAsNode *src)
{
    _sfAsNode *pre;
    unsigned int cnt = 0;
    _sfAsNode *tmp, *p;

    for (p = src; p; p = p->Parent) cnt++;
    work->found_path = sfMemorySmallAlloc(cnt * sizeof(_sfAsNode));
    if (!work->found_path) return;
    tmp = work->found_path;
    sfAsNodeClear(tmp);
    tmp->Parent = 0;
    memcpy(tmp->data, src->data, sizeof(tmp->data));
    tmp->CostFromStart = src->CostFromStart;
    tmp->id = src->id;
    pre = tmp;
    src = src->Parent;
    tmp++;
    while (src) {
        sfAsNodeClear(tmp);
        pre->Parent = tmp;
        memcpy(tmp->data, src->data, sizeof(tmp->data));
        tmp->CostFromStart = src->CostFromStart;
        tmp->id = src->id;
        pre = tmp;
        src = src->Parent;
        tmp++;
    }
}

// XBOX 0x0014f060 PC 0x00551670
void sfAstarSearchClear(sfAstarWork *work)
{
    if (work && work->found_path) {
        sfMemorySmallFree(work->found_path);
        work->found_path = 0;
    }
}

/* 1: found_path holds the way. The search runs from the goal back to the start, so the Parents of what it finds lead forward. */
// XBOX 0x0014f090 PC 0x005516a0
int sfAstarSearch(sfAstarWork *work)
{
    _sfAsNode *start, *goal, *node;
    int rtv = 0;
    _sfAsNode tmp;
    _sfAsNode *new_node;
    float NewCost;
    _sfAsNode *node_on_open, *node_on_closed;

    start = &work->start_state;
    goal = &work->goal_state;
    node = sfMemorySmallAlloc(sizeof(_sfAsNode));
    if (node) {
        sfAsNodeClear(node);
        memcpy(node->data, goal->data, sizeof(node->data));
        node->CostFromStart = 0.0f;
        node->CostToGoal = work->GetEstimatedCost(node, start, work->data, work->data_size);
        node->TotalCost = node->CostFromStart + node->CostToGoal;
        PushOpenList(work, node);
        while (!IsEmpty(work)) {
            sfAsNodeClear(&tmp);
            node = GetLowestCostNode(work);
            if (work->IsGoal(node, start, work->data, work->data_size)) {
                CopyFoundPath(work, node);
                sfMemorySmallFree(node);
                rtv = 1;
                break;
            }
            while (work->GetNext(&tmp, node, work->data, work->data_size)) {
                new_node = sfMemorySmallAlloc(sizeof(_sfAsNode));
                if (!new_node) goto end;
                sfAsNodeClear(new_node);
                memcpy(new_node->data, tmp.data, sizeof(new_node->data));
                NewCost = node->CostFromStart + work->GetCost(new_node, node, work->data, work->data_size);
                new_node->CostFromStart = NewCost;
                node_on_open = SearchSameNode(work, work->list_mng.open_top, work->list_mng.open_num, new_node);
                node_on_closed = SearchSameNode(work, work->list_mng.closed_top, work->list_mng.closed_num, new_node);
                if ((node_on_open && node_on_open->CostFromStart <= NewCost) ||
                    (node_on_closed && node_on_closed->CostFromStart <= NewCost)) {
                    sfMemorySmallFree(new_node);
                    continue;
                }
                new_node->Parent = node;
                new_node->CostToGoal = work->GetEstimatedCost(new_node, start, work->data, work->data_size);
                new_node->TotalCost = new_node->CostFromStart + new_node->CostToGoal;
                if (node_on_closed) {
                    RemoveNode(work, node_on_closed, CLOSED_LIST);
                    sfMemorySmallFree(node_on_closed);
                }
                if (node_on_open) AdjustNode(work, node_on_open, new_node);
                else PushOpenList(work, new_node);
            }
            PushClosedList(work, node);
        }
    }
end:
    ClearOpenClosedList(work);
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
