/* sglib/animation/sg_animework.c: the store that all skeletons take their bones and inverse kinematics handles from. sgAnimeConstruct asks for the
   bones. The game gives the memory (src/pc/main.c) and takes everything back at once when a scene begins (GameCommonSceneInit). */
#ifndef SG_ANIMEWORK_H
#define SG_ANIMEWORK_H
#include "sg_ikhandle.h"

void sgAnimeWorkBoneInit(void);
int sgAnimeWorkBoneNeedSize(int n_bones);                     /* bytes of memory for that many bones */
void sgAnimeWorkBoneSetBuffer(void *addr, int size);          /* size in bytes */
void sgAnimeWorkBoneFreeAll(void);
sgBone *sgAnimeWorkBoneAllocate(int alloc_num);               /* alloc_num bones side by side; 0 if there is no room */
void sgAnimeWorkBoneFree(sgBone *bone_);                      /* the whole block that begins with this bone */
void sgAnimeWorkIKHandleInit(void);
int sgAnimeWorkIKHandleNeedSize(int n_handles);
void sgAnimeWorkIKHandleSetBuffer(void *addr, int size);
void sgAnimeWorkIKHandleFreeAll(void);
sgIKHandle *sgAnimeWorkIKHandleAllocate(void);                /* 0 if none is free */
void sgAnimeWorkIKHandleFree(sgIKHandle *handle);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
