/* sglib/animation/sg_animework.c: the store that bones and inverse kinematics handles are taken from (see sg_animework.h).
   The caller gives the memory. Bones are handed out in blocks that lie side by side: `last` of each bone counts down to 1 at the block's end,
   and 0 means the place is free. Handles are handed out one at a time from a list of free ones. */
#include <string.h>
#include "sg_animework.h"
#include "sg_utility.h"
#include "sys_apps.h"

/* The variables' and fields' names are the developers'. BoneManager and HandleManager are ours: the structures have no name in the prototype. */
static sgBone tmp_bone_work[64];     /* only cleared, never used */
static struct BoneManager {
    sgBone *free;                    /* 00  set but never read */
    int left;                        /* 04  free bones */
    int tmp_work_allocated;          /* 08 */
    int n_works;                     /* 0c */
    sgBone *work_top;                /* 10 */
} bone_man;
static struct HandleManager {
    sgIKHandle *free_top;            /* 00  the free handles, linked by `next` */
    int n_works;                     /* 04 */
    int left;                        /* 08  set but not kept up to date */
    sgIKHandle *work_top;            /* 0c */
} handle_man;

// XBOX 0x000215c0 PC 0x00419b40
void sgAnimeWorkBoneInit(void)
{
    memset(&bone_man, 0, sizeof bone_man);
    memset(tmp_bone_work, 0, sizeof tmp_bone_work);
    sgAnimeWorkBoneSetBuffer(0, 0);
}

// XBOX 0x000212b0 PC 0x00419830
int sgAnimeWorkBoneNeedSize(int n_bones) { return n_bones * sizeof(sgBone); }

// XBOX 0x000212c0 PC 0x00419840
void sgAnimeWorkBoneSetBuffer(void *addr, int size)
{
    int n_bones;
    sgBone *bone;

    sgQzero(addr, size);
    addr = (void *)(((u32)addr + 15) & ~15);
    if ((u32)addr & 15) size -= (16 - (u32)addr) & 15;       /* never true: the address was just rounded */
    n_bones = size / sizeof(sgBone);
    sfPrintfEXT("sgAnimeWork : %d bones\n", n_bones);
    bone = addr;
    bone_man.work_top = bone;
    bone_man.free = bone;
    bone_man.left = n_bones;
    bone_man.n_works = n_bones;
    if (bone) bone->last = 0;
}

// XBOX 0x00021330 PC 0x004198b0
void sgAnimeWorkBoneFreeAll(void)
{
    sgBone *bone;
    int n_bones;
    int i;

    bone = bone_man.work_top;
    n_bones = bone_man.n_works;
    bone_man.free = bone;
    bone_man.left = n_bones;
    for (i = 0; i < n_bones; i++, bone++) {
        if (bone->last) {
            sgBoneDestruct(bone);
            bone->last = 0;
        }
    }
}

// XBOX 0x00021380 PC 0x00419900
sgBone *sgAnimeWorkBoneAllocate(int alloc_num)
{
    int i;
    sgBone *bone;
    sgBone *bone_free;

    if (!alloc_num) return 0;
    if (alloc_num > bone_man.left) {
        sfPrintfEXT("bone allocate error.:%d\n", alloc_num);
        return 0;
    }
    bone_free = bone_man.work_top;
    while (bone_free < bone_man.work_top + bone_man.n_works) {
        if (bone_free->last) {
            bone_free += bone_free->last;
            continue;
        }
        bone = bone_free;
        for (i = 0; i < alloc_num; i++, bone++) {
            if (bone >= bone_man.work_top + bone_man.n_works) {
                sfPrintfEXT("bone allocate error.:%d\n", alloc_num);
                return 0;
            }
            if (bone->last) {
                bone_free = bone + bone->last;
                goto next;
            }
        }
        bone = bone_free;
        for (i = alloc_num; i > 0; i--, bone++) {
            sgBoneConstruct(bone);
            bone->last = i;
        }
        bone_man.left -= alloc_num;
        return bone_free;
next:   ;
    }
    sfPrintfEXT("bone allocate error.:%d\n", alloc_num);
    return 0;
}

// XBOX 0x00021440 PC 0x004199c0
void sgAnimeWorkBoneFree(sgBone *bone_)
{
    int i;
    sgBone *bone;

    if (!bone_) return;
    bone = bone_;
    for (i = bone->last; i > 0; i--, bone++) {
        if (bone->last != i) {
            sfPrintfEXT("bone free error.(%d:%d)\n", bone->last, i);
            return;
        }
        sgBoneDestruct(bone);
        bone->last = 0;
        bone_man.left++;
    }
}

// XBOX 0x00021600 PC 0x00419b80
void sgAnimeWorkIKHandleInit(void)
{
    memset(&handle_man, 0, sizeof handle_man);
    sgAnimeWorkIKHandleSetBuffer(0, 0);
}

// XBOX 0x000214a0 PC 0x00419a20
int sgAnimeWorkIKHandleNeedSize(int n_handles) { return n_handles * sizeof(sgIKHandle); }

// XBOX 0x000214b0 PC 0x00419a30
void sgAnimeWorkIKHandleSetBuffer(void *addr, int size)
{
    int n_handles;
    int i;
    sgIKHandle *handle;

    sgQzero(addr, size);
    addr = (void *)(((u32)addr + 15) & ~15);
    if ((u32)addr & 15) size -= (16 - (u32)addr) & 15;   /* never true */
    n_handles = size / sizeof(sgIKHandle);
    sfPrintfEXT("sgAnimeWork : %d ik handles\n", n_handles);
    handle = addr;
    handle_man.work_top = handle;
    handle_man.free_top = handle;
    handle_man.n_works = n_handles;
    handle_man.left = n_handles;
    if (handle) {
        for (i = 0; i < n_handles - 1; i++, handle++) handle->next = handle + 1;
        handle->next = 0;
    }
}

// XBOX 0x00021530 PC 0x00419ab0
void sgAnimeWorkIKHandleFreeAll(void)
{
    int n_handles;
    int i;
    sgIKHandle *handle;

    handle = handle_man.work_top;
    n_handles = handle_man.n_works;
    sgQzero(handle, n_handles * sizeof(sgIKHandle));
    handle_man.free_top = handle;
    handle_man.left = n_handles;
    if (handle) {
        for (i = 0; i < n_handles - 1; i++, handle++) handle->next = handle + 1;
        handle->next = 0;
    }
}

// XBOX 0x00021580 PC 0x00419b00
sgIKHandle *sgAnimeWorkIKHandleAllocate(void)
{
    sgIKHandle *handle = handle_man.free_top;
    if (!handle) return 0;
    handle_man.free_top = handle->next;
    return handle;
}

// XBOX 0x000215a0 PC 0x00419b20
void sgAnimeWorkIKHandleFree(sgIKHandle *handle)
{
    handle->next = handle_man.free_top;
    handle_man.free_top = handle;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
