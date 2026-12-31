/* sglib/animation/sg_anime.c: a skeleton and the animation that moves it. Henry and Eileen play theirs through sf_animecontrol.c (sf_geometry.h),
   the enemies through en_anime.c, things in room 302 directly (sgAnimeProcess). Goes with sg_bone.h, sg_animedata.h (the
   files), sg_animemixer.h (two at once) and sg_ikhandle.h (feet and hands that reach a goal). The fields' names are the developers' (prototype).

   Time is counted in 1/256 of a frame (SG_ANIME_FRAME). An animation file can move bones and also plain numbers and vectors (`reals`, `vectors`).
   One main file plays, and up to three more on top of it, each for the bones it has keys for. */
#ifndef SG_ANIME_H
#define SG_ANIME_H
#include "sg_animework.h"
#include "sg_animedata.h"

#define SG_ANIME_DATA_MAX 4              /* the main file and three more */
#define SG_ANIME_FRAME 256               /* one frame, of 30 a second */
#define SG_ANIME_CONSTRUCTED 0x765e      /* sgAnime.construct_check */
#define SG_ANIME_DESTRUCTED 0x573d
#define SG_ANIME_CONNECTED 1             /* sgAnime.play_status: the bones have been connected as the file says */

typedef struct sgAnime {
    void *play_data[SG_ANIME_DATA_MAX];  /* 00  sgAnmData; 0 is the main one */
    sgBone *transforms;                  /* 10  the skeleton's bones, side by side */
    int n_transforms;                    /* 14 */
    sgIKHandle *ik_handles;              /* 18  a list, linked by `next` */
    sgBone *object_space;                /* 1c  what the skeleton hangs on */
    void (*post_func)(struct sgAnime *anm, int no); /* 20  called after each file has been applied */
    float *reals;                        /* 24 */
    int n_reals;                         /* 28 */
    float (*vectors)[4];                 /* 2c */
    int n_vectors;                       /* 30 */
    int current_time;                    /* 34  in 1/256 frames */
    int time_add;                        /* 38  how much time passes in one step */
    u8 play_status[SG_ANIME_DATA_MAX];   /* 3c  SG_ANIME_CONNECTED */
    u16 flag;                            /* 40 */
    u16 construct_check;                 /* 42 */
} sgAnime;                               /* 0x44 bytes */
typedef char sgAnime_size_check[sizeof(sgAnime) == 0x44 ? 1 : -1];

void sgAnimeInit(void);
void sgAnimeStateSetFramePerSec(float frame_per_sec);
int sgAnimeConstruct(sgAnime *anime, int n_bones);                         /* 1 if all bones were given */
void sgAnimeDestruct(sgAnime *anm);
void sgAnimeSetPostFunc(sgAnime *anm, void (*post_func)(sgAnime *anm, int no));
void sgAnimeCopy(sgAnime *anime, sgAnime *src_anime);                      /* what is played, and where it is */
void sgAnimeCopyAll(sgAnime *anime, sgAnime *src_anime);                   /* the pose too */
void sgAnimeBuildBonesRelation(sgAnime *anm, void *build_data);
void sgAnimeSetPlayData(sgAnime *anime, void *play_data);
void *sgAnimePlayData(sgAnime *anime);
void sgAnimeSetSubPlayData(sgAnime *anime, void *play_data, int priority); /* priority 1 to 3 */
void *sgAnimeSubPlayData(sgAnime *anime, int priority);
void sgAnimeSetCurrentFrame(sgAnime *anime, int frame_no);
int sgAnimeCurrentFrame(sgAnime *anm);
float sgAnimeCurrentFloatFrame(sgAnime *anm);
int sgAnimeCurrentTime(sgAnime *anm);
void sgAnimeSetCurrentTime(sgAnime *anm, int set_time);
int sgAnimeEndFrame(sgAnime *anm);
int sgAnimeIsPlayEnd(sgAnime *anm);
void sgAnimeSetPlaySpeedRatio(sgAnime *anm, float ratio);                  /* 1: as recorded; below 0: backwards */
float sgAnimePlaySpeedRatio(sgAnime *anm);
void sgAnimeSetRoot(sgAnime *anm, sgBone *root_space);
sgBone *sgAnimeRoot(sgAnime *anm);
int sgAnimeNBones(sgAnime *anm);
sgBone *sgAnimeBone(sgAnime *anm, int n);
void sgAnimeSetBoneParentNo(sgAnime *anm, int bone_no, int parent_no);
void sgAnimeAddIKHandle(sgAnime *anm, sgIKHandle *handle);
void sgAnimeRemoveIKHandle(sgAnime *anm, sgIKHandle *handle);
int sgAnimeNIKHandle(sgAnime *anm);
sgIKHandle *sgAnimeIKHandle(sgAnime *anm, int no);
sgIKHandle *sgAnimeBoneIKHandle(sgAnime *anm, int bone_no);
void sgAnimeBonesUpdateAll(sgAnime *anm);
void sgAnimeOutputToMatrices(sgAnime *anm, float matrices[][4][4]);
void sgAnimeProcess(sgAnime *anm);                                         /* one step: UpdateAnimation, then ProceedTime */
void sgAnimeProceedDeltaTime(sgAnime *anm, int delta_time);
int sgAnimeDeltaTime(sgAnime *anm);
void sgAnimeProceedTime(sgAnime *anm);
void sgAnimeUpdateAnimation(sgAnime *anm);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
