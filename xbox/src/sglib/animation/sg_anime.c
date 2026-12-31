/* sglib/animation/sg_anime.c: a skeleton and the animation that moves it (see sg_anime.h).
   Without an address of their own (always inlined): sgAnimeSubPlayData, sgAnimeAddIKHandle, sgAnimeRemoveIKHandle, sgAnimeNIKHandle,
   sgAnimeIKHandle. sgAnimeNoneMapper is at 0x73670, one for all functions that return 0. */
#include <string.h>
#include "sg_anime.h"
#include "sg_interp.h"
#include "sg_utility.h"
#include "sys_apps.h"

#define TIME_PER_SEC (30 * SG_ANIME_FRAME)       /* animations are recorded at 30 frames per second */
#define TIME_MAX 0x78000000                      /* beyond this, current_time is brought back before it overflows */

static struct {                                  /* the fields' names are the developers' */
    float frame_per_sec;
    float sec_per_frame;
    int time_per_process;                        /* how much time passes in one step at normal speed */
} anime_state;

/* sgAnmKeys as this file reads it: `user_reserved` holds two bytes (the structure's name is ours, the fields' are the developers') */
typedef struct {
    short key_type;                              /* 00 */
    short reserved;                              /* 02 */
    short nb_keys;                               /* 04 */
    char skeleton_no;                            /* 06  which bone (or number, or vector) the keys move */
    u8 relative;                                 /* 07 */
    u32 time_table_offset;                       /* 08 */
    u32 keys_offset;                             /* 0c */
} sgAnmSkeletonKeys;

static void sgAnimeIKHandleSolveAll(sgAnime *anm);
static void sgAnimeBuildSkeleton(sgAnime *anm, sgAnmBoneConnects *connect_head);
static void *sgAnimeNoneMapper(sgAnime *anm, int mapper_no);
static void *sgAnimeBoneMapper(sgAnime *anm, int mapper_no);
static void *sgAnimeClusterMapper(sgAnime *anm, int mapper_no);
static void *sgAnimeTexAnimeMapper(sgAnime *anm, int mapper_no);
static void sgAnimeKeyFrameExecute(sgAnime *anm, sgAnmKeyFrames *key_frames, int time_);
static void sgAnimePositionHermiteInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionBezierInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionCardinalInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionLinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatSquadInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatBoehmInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatLinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeScaleCardinalInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeScaleLinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionS4HermiteInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionS4BezierInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionS4CardinalInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimePositionS4LinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatS15SquadInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatS15BoehmInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeRotQuatS15LinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeScaleS12CardinalInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeScaleS12LinearInterp(void *sk, void *data, int n0, int n1, float u);
static void sgAnimeFloatCardinalInterp(void *out, void *data, int n0, int n1, float u);
static void sgAnimeFloatLinearInterp(void *out, void *data, int n0, int n1, float u);
static void sgAnimeFloatVectorStepInterp(void *out, void *data, int n0, int n1, float u);

/* sgAnmKeys.key_type: what the keys are, and what they move */
static struct {
    int type;
    void (*func)(void *target, void *data, int n0, int n1, float u);     /* calculates the value between keys n0 and n1 and sets it */
    void *(*mapper)(sgAnime *anm, int mapper_no);                        /* finds what is moved */
} sg_anm_keys_type[22] = {
    {  0, 0, sgAnimeNoneMapper },
    {  1, sgAnimeRotQuatLinearInterp, sgAnimeBoneMapper },
    {  2, sgAnimeRotQuatBoehmInterp, sgAnimeBoneMapper },
    {  3, sgAnimeRotQuatSquadInterp, sgAnimeBoneMapper },
    {  4, sgAnimePositionLinearInterp, sgAnimeBoneMapper },
    {  5, sgAnimePositionHermiteInterp, sgAnimeBoneMapper },
    {  6, sgAnimePositionBezierInterp, sgAnimeBoneMapper },
    {  7, sgAnimePositionCardinalInterp, sgAnimeBoneMapper },
    {  8, sgAnimeFloatLinearInterp, sgAnimeClusterMapper },
    {  9, sgAnimeFloatCardinalInterp, sgAnimeClusterMapper },
    { 10, sgAnimeScaleLinearInterp, sgAnimeBoneMapper },
    { 11, sgAnimeScaleCardinalInterp, sgAnimeBoneMapper },
    { 12, sgAnimeFloatVectorStepInterp, sgAnimeTexAnimeMapper },
    { 13, sgAnimeRotQuatS15LinearInterp, sgAnimeBoneMapper },
    { 14, sgAnimeRotQuatS15BoehmInterp, sgAnimeBoneMapper },
    { 15, sgAnimeRotQuatS15SquadInterp, sgAnimeBoneMapper },
    { 16, sgAnimePositionS4LinearInterp, sgAnimeBoneMapper },
    { 17, sgAnimePositionS4HermiteInterp, sgAnimeBoneMapper },
    { 18, sgAnimePositionS4BezierInterp, sgAnimeBoneMapper },
    { 19, sgAnimePositionS4CardinalInterp, sgAnimeBoneMapper },
    { 20, sgAnimeScaleS12LinearInterp, sgAnimeBoneMapper },
    { 21, sgAnimeScaleS12CardinalInterp, sgAnimeBoneMapper }
};

// XBOX 0x00020720 PC 0x00418c90
void sgAnimeInit(void)
{
    memset(&anime_state, 0, sizeof anime_state);
    sgAnimeStateSetFramePerSec(30.0f);
    sgAnimeWorkBoneInit();
    sgAnimeWorkIKHandleInit();
}

// XBOX 0x0001f930 PC 0x00417df0
void sgAnimeStateSetFramePerSec(float frame_per_sec)
{
    anime_state.frame_per_sec = frame_per_sec;
    if (frame_per_sec == 0.0f) {
        anime_state.sec_per_frame = 0.0f;
        anime_state.time_per_process = 0;
    } else {
        anime_state.sec_per_frame = 1.0f / frame_per_sec;
        anime_state.time_per_process = anime_state.sec_per_frame * TIME_PER_SEC;
    }
}

// XBOX 0x0001f990 PC 0x00417e40
int sgAnimeConstruct(sgAnime *anime, int n_bones)
{
    if (!anime) return 0;
    if (anime->construct_check == SG_ANIME_CONSTRUCTED) return 0;
    sgQzero(anime, sizeof *anime);
    anime->transforms = sgAnimeWorkBoneAllocate(n_bones);
    if (anime->transforms) anime->n_transforms = n_bones;
    else anime->n_transforms = 0;
    anime->construct_check = SG_ANIME_CONSTRUCTED;
    if (n_bones == anime->n_transforms) return 1;
    return 0;
}

// XBOX 0x00020a70 PC 0x00418fc0
void sgAnimeDestruct(sgAnime *anm)
{
    sgIKHandle *handle;

    if (!anm) return;
    sgAnimeSetRoot(anm, 0);
    sgAnimeWorkBoneFree(anm->transforms);
    while (sgAnimeNIKHandle(anm)) {
        handle = sgAnimeIKHandle(anm, 0);
        sgAnimeRemoveIKHandle(anm, handle);
        sgAnimeWorkIKHandleFree(handle);
    }
    anm->n_transforms = 0;
    anm->transforms = 0;
    anm->n_reals = 0;
    anm->reals = 0;
    anm->n_vectors = 0;
    anm->vectors = 0;
    anm->construct_check = SG_ANIME_DESTRUCTED;
}

// XBOX 0x0001fa00 PC 0x00417eb0
void sgAnimeSetPostFunc(sgAnime *anm, void (*post_func)(sgAnime *anm, int no)) { if (anm) anm->post_func = post_func; }

// XBOX 0x00020b40 PC 0x00419090
void sgAnimeCopy(sgAnime *anime, sgAnime *src_anime)
{
    int i;

    if (!anime || !src_anime || anime == src_anime) return;
    if (anime->n_transforms != src_anime->n_transforms) {
        sfPrintfEXT("sgAnimeCopy:illigal call\n");
        return;
    }
    sgAnimeSetPlayData(anime, sgAnimePlayData(src_anime));
    for (i = 1; i < SG_ANIME_DATA_MAX; i++) sgAnimeSetSubPlayData(anime, sgAnimeSubPlayData(src_anime, i), i);
    sgAnimeSetCurrentTime(anime, sgAnimeCurrentTime(src_anime));
    sgAnimeSetPlaySpeedRatio(anime, sgAnimePlaySpeedRatio(src_anime));
    anime->post_func = src_anime->post_func;
}

// XBOX 0x00020bc0 PC 0x00419110
void sgAnimeCopyAll(sgAnime *anime, sgAnime *src_anime)
{
    int i;

    if (!anime || !src_anime || anime == src_anime) return;
    if (anime->n_transforms != src_anime->n_transforms) {
        sfPrintfEXT("sgAnimeCopyAll:illigal call\n");
        return;
    }
    if (anime->n_reals != src_anime->n_reals) return;
    if (anime->n_vectors != src_anime->n_vectors) return;
    sgAnimeIKHandleSolveAll(src_anime);
    sgAnimeCopy(anime, src_anime);
    for (i = 0; i < src_anime->n_reals; i++) anime->reals[i] = src_anime->reals[i];
    for (i = 0; i < src_anime->n_vectors; i++) sgVectorCopy(anime->vectors[i], src_anime->vectors[i]);
    for (i = 0; i < sgAnimeNBones(anime); i++) sgBoneCopy(sgAnimeBone(anime, i), sgAnimeBone(src_anime, i));
    for (i = 0; i < sgAnimeNIKHandle(anime); i++) sgIKHandleCopy(sgAnimeIKHandle(anime, i), sgAnimeIKHandle(src_anime, i));
    anime->post_func = src_anime->post_func;
}

/* connects the bones as an animation file says, without playing it */
// XBOX 0x00020770 PC 0x00418cc0
void sgAnimeBuildBonesRelation(sgAnime *anm, void *build_data)
{
    sgAnmBoneConnects *bc;
    sgAnmData *anm_data = build_data;

    if (!anm || !anm_data) return;
    if (sgAnmDataTypeId(anm_data) != SG_ANM_DATA) sfPrintfEXT("illigal data (sgAnimeBuildBonesRelation) \n");
    bc = sgAnmDataBoneConnects(anm_data);
    if (bc) sgAnimeBuildSkeleton(anm, bc);
}

/* starts a new main file from its beginning; the other files stop */
// XBOX 0x000207c0 PC 0x00418d10
void sgAnimeSetPlayData(sgAnime *anime, void *play_data)
{
    int i;

    if (!anime) return;
    if (play_data && sgAnmDataTypeId(play_data) != SG_ANM_DATA) {
        sfPrintfEXT("illigal data (sgAnimeSetPlayData) \n");
        play_data = 0;
    }
    anime->play_data[0] = play_data;
    anime->play_status[0] &= ~SG_ANIME_CONNECTED;
    anime->current_time = 0;
    anime->time_add = anime_state.time_per_process;
    anime->flag &= ~1;
    for (i = 1; i < SG_ANIME_DATA_MAX; i++) sgAnimeSetSubPlayData(anime, 0, i);
}

// XBOX 0x000d1fb0 PC 0x00417ec0
void *sgAnimePlayData(sgAnime *anime) { if (!anime) return 0; return anime->play_data[0]; }

// XBOX 0x0001fa10 PC 0x00417ed0
void sgAnimeSetSubPlayData(sgAnime *anime, void *play_data, int priority)
{
    if (!anime) return;
    if (play_data && sgAnmDataTypeId(play_data) != SG_ANM_DATA) {
        sfPrintfEXT("illigal data (sgAnimeSetPlayData) \n");
        return;
    }
    /* MATCH: "> SG_ANIME_DATA_MAX - 1"; with ">= SG_ANIME_DATA_MAX" 2 bytes differ, here and in sgAnimeSetPlayData, which has this function inside */
    priority = priority < 1 ? 1 : priority > SG_ANIME_DATA_MAX - 1 ? SG_ANIME_DATA_MAX - 1 : priority;
    anime->play_data[priority] = play_data;
    anime->play_status[priority] &= ~SG_ANIME_CONNECTED;
}

void *sgAnimeSubPlayData(sgAnime *anime, int priority) { if (!anime) return 0; return anime->play_data[priority]; }

// XBOX 0x0001fa80 PC 0x00417f40
void sgAnimeSetCurrentFrame(sgAnime *anime, int frame_no) { anime->current_time = frame_no * SG_ANIME_FRAME; }

/* the frame of the file that is shown: held at the ends, or gone round if the file loops */
// XBOX 0x0001fa90 PC 0x00417f50
int sgAnimeCurrentFrame(sgAnime *anm)
{
    sgAnmData *anm_data;
    int time;
    int total_time;

    if (!anm) return 0;
    anm_data = anm->play_data[0];
    if (!anm_data) return 0;
    total_time = sgAnmDataTotalTime(anm_data) * SG_ANIME_FRAME;
    time = anm->current_time;
    if (!sgAnmDataIsLoop(anm_data)) {
        if (time < 0) time = 0;
        if (time > total_time) time = total_time;
    } else {
        time %= total_time;
        if (time < 0) time += total_time;
    }
    return time / SG_ANIME_FRAME;
}

// XBOX 0x0001fb10 PC 0x00417fd0
float sgAnimeCurrentFloatFrame(sgAnime *anm)
{
    sgAnmData *anm_data;
    int time;
    int total_time;

    if (!anm) return 0.0f;
    anm_data = anm->play_data[0];
    if (!anm_data) return 0.0f;
    total_time = sgAnmDataTotalTime(anm_data) * SG_ANIME_FRAME;
    time = anm->current_time;
    if (!sgAnmDataIsLoop(anm_data)) {
        if (time < 0) time = 0;
        if (time > total_time) time = total_time;
    } else {
        time %= total_time;
        if (time < 0) time += total_time;
    }
    return time * (1.0f / SG_ANIME_FRAME);
}

// XBOX 0x0001fba0 PC 0x00418060
int sgAnimeCurrentTime(sgAnime *anm) { if (!anm) return 0; return anm->current_time; }
// XBOX 0x0001fbb0 PC 0x00418070
void sgAnimeSetCurrentTime(sgAnime *anm, int set_time) { if (anm) anm->current_time = set_time; }

// XBOX 0x0001fbc0 PC 0x00418080
int sgAnimeEndFrame(sgAnime *anm)
{
    sgAnmData *data;
    if (!anm) return 0;
    data = anm->play_data[0];
    if (!data) return 0;
    return sgAnmDataTotalTime(data);
}

/* a file that loops never ends */
// XBOX 0x00020850 PC 0x00418da0
int sgAnimeIsPlayEnd(sgAnime *anm)
{
    int time;
    int total_time;
    sgAnmData *data;

    if (!anm) return 1;
    data = anm->play_data[0];
    if (!data) return 1;
    if (sgAnmDataIsLoop(data)) return 0;
    time = sgAnimeCurrentTime(anm);
    total_time = sgAnmDataTotalTime(data) * SG_ANIME_FRAME;
    if (sgAnimeDeltaTime(anm) >= 0) {
        if (time >= total_time) return 1;
    } else {
        if (time <= 0) return 1;
    }
    return 0;
}

// XBOX 0x0001fbe0 PC 0x004180a0
void sgAnimeSetPlaySpeedRatio(sgAnime *anm, float ratio) { if (anm) anm->time_add = anime_state.time_per_process * ratio; }

// XBOX 0x0001fc00 PC 0x004180c0
float sgAnimePlaySpeedRatio(sgAnime *anm)
{
    if (!anm) return 0.0f;
    return (float)anm->time_add / anime_state.time_per_process;
}

/* hangs the bones that hung on the old root on a new one */
// XBOX 0x000208b0 PC 0x00418e00
void sgAnimeSetRoot(sgAnime *anm, sgBone *root_space)
{
    int n;
    int i;
    sgBone *last_root;
    sgBone *bone;

    if (!anm) return;
    last_root = anm->object_space;
    anm->object_space = root_space;
    n = sgAnimeNBones(anm);
    for (i = 0; i < n; i++) {
        bone = sgAnimeBone(anm, i);
        if (sgBoneParent(bone) == last_root) sgBoneReplaceParent(bone, root_space);
    }
}

// XBOX 0x0001fc20 PC 0x004180e0
sgBone *sgAnimeRoot(sgAnime *anm) { if (!anm) return 0; return anm->object_space; }
// XBOX 0x0001fc30 PC 0x004180f0
int sgAnimeNBones(sgAnime *anm) { if (!anm) return 0; return anm->n_transforms; }

// XBOX 0x0001fc40 PC 0x00418100
sgBone *sgAnimeBone(sgAnime *anm, int n)
{
    if (!anm) return 0;
    if (n < 0) return 0;
    if (n >= anm->n_transforms) return 0;
    return anm->transforms + n;
}

/* parent_no below 0: the bone hangs on the root */
// XBOX 0x0001fc70 PC 0x00418130
void sgAnimeSetBoneParentNo(sgAnime *anm, int bone_no, int parent_no)
{
    sgBone *target;
    sgBone *parent;

    if (!anm) return;
    target = sgAnimeBone(anm, bone_no);
    if (!target) return;
    if (bone_no != parent_no && parent_no >= 0) {
        parent = sgAnimeBone(anm, parent_no);
        if (parent) sgBoneSetParent(target, parent);
    } else {
        sgBoneSetParent(target, anm->object_space);
    }
}

void sgAnimeAddIKHandle(sgAnime *anm, sgIKHandle *handle)
{
    if (!anm || !handle) return;
    handle->next = anm->ik_handles;
    anm->ik_handles = handle;
}

void sgAnimeRemoveIKHandle(sgAnime *anm, sgIKHandle *handle)
{
    sgIKHandle *hp;

    if (!anm || !handle) return;
    hp = anm->ik_handles;
    if (hp == handle) {
        anm->ik_handles = handle->next;
        return;
    }
    while (hp) {
        if (handle == hp->next) {
            hp->next = handle->next;
            return;
        }
        hp = hp->next;
    }
}

int sgAnimeNIKHandle(sgAnime *anm)
{
    int n = 0;
    sgIKHandle *hp;
    if (!anm) return 0;
    for (hp = anm->ik_handles; hp; hp = hp->next) n++;
    return n;
}

sgIKHandle *sgAnimeIKHandle(sgAnime *anm, int no)
{
    int n = 0;
    sgIKHandle *hp;

    if (!anm) return 0;
    for (hp = anm->ik_handles; hp; hp = hp->next) {
        if (n == no) return hp;
        n++;
    }
    return 0;
}

/* the handle whose goal is this bone */
// XBOX 0x0001fcd0 PC 0x00418190
sgIKHandle *sgAnimeBoneIKHandle(sgAnime *anm, int bone_no)
{
    sgBone *bone = sgAnimeBone(anm, bone_no);
    int nik = sgAnimeNIKHandle(anm);
    int i;
    sgIKHandle *handle;

    if (!bone) return 0;
    for (i = 0; i < nik; i++) {
        handle = sgAnimeIKHandle(anm, i);
        if (sgIKHandleBone(handle) == bone) return handle;
    }
    return 0;
}

// XBOX 0x0001fd90 PC 0x00418250
static void sgAnimeIKHandleSolveAll(sgAnime *anm)
{
    sgIKHandle *handle;
    if (!anm) return;
    for (handle = anm->ik_handles; handle; handle = handle->next) sgIKHandleSolve(handle);
}

/* connects the bones and makes the inverse kinematics handles as the file says */
// XBOX 0x0001fdc0 PC 0x00418280
static void sgAnimeBuildSkeleton(sgAnime *anm, sgAnmBoneConnects *connect_head)
{
    int n_ik_chain;
    int i;
    int n_connect;

    if (!anm || !connect_head) return;
    n_connect = sgAnmNBoneConnects(connect_head);
    for (i = 0; i < n_connect; i++) {
        sgAnmBoneConnect *cn = sgAnmBoneConnectsNth(connect_head, i);
        sgAnimeSetBoneParentNo(anm, cn->bone_no, cn->parent_no);
    }
    n_ik_chain = sgAnmNIKBoneConnects(connect_head);
    for (i = 0; i < n_ik_chain; i++) {
        sgIKHandle *handle;
        sgAnmIKBoneConnect *cn = sgAnmIKBoneConnectsNth(connect_head, i);
        if (!sgAnimeBone(anm, cn->handle_no)) continue;
        handle = sgAnimeBoneIKHandle(anm, cn->handle_no);
        if (!handle) {
            handle = sgAnimeWorkIKHandleAllocate();
            sgAnimeAddIKHandle(anm, handle);
            sgIKHandleConstruct(handle, sgAnimeBone(anm, cn->handle_no));
        }
        sgIKHandleSetStart(handle, sgAnimeBone(anm, cn->start_no));
        sgIKHandleSetEnd(handle, sgAnimeBone(anm, cn->effector_no));
        sgIKHandleSetSolver(handle, cn->ikhandle_type);
    }
}

/* brings all bones' world places up to date */
// XBOX 0x0001ff30 PC 0x004183f0
void sgAnimeBonesUpdateAll(sgAnime *anm)
{
    int i;
    sgBone *skp;
    int n;

    if (!anm) return;
    n = sgAnimeNBones(anm);
    skp = anm->transforms;
    sgAnimeIKHandleSolveAll(anm);
    for (i = 0; i < n; i++, skp++) sgBoneCalcAbsoluteCoordinate(skp);
}

/* the matrix of every bone, for drawing */
// XBOX 0x0001ff80 PC 0x00418440
void sgAnimeOutputToMatrices(sgAnime *anm, float matrices[][4][4])
{
    int i;
    sgBone *skp;
    int n = sgAnimeNBones(anm);

    if (!anm || !matrices) return;
    skp = anm->transforms;
    sgAnimeBonesUpdateAll(anm);
    for (i = 0; i < n; i++, skp++) sgBoneGetAbsMatrix(skp, matrices[i]);
}

// XBOX 0x00020d40 PC 0x004192a0
void sgAnimeProcess(sgAnime *anm)
{
    sgAnimeUpdateAnimation(anm);
    sgAnimeProceedTime(anm);
}

// XBOX 0x0001ffc0 PC 0x00418480
void sgAnimeProceedDeltaTime(sgAnime *anm, int delta_time)
{
    sgAnmData *anm_data;

    if (!anm) return;
    anm_data = anm->play_data[0];
    if (!anm_data) return;
    anm->current_time += delta_time;
    if (anm->current_time > TIME_MAX || anm->current_time < -TIME_MAX) anm->current_time = sgAnimeCurrentFrame(anm) * SG_ANIME_FRAME;
}

// XBOX 0x00020000 PC 0x004184c0
int sgAnimeDeltaTime(sgAnime *anm) { if (!anm) return 0; return anm->time_add; }
// XBOX 0x00020010 PC 0x004184d0
void sgAnimeProceedTime(sgAnime *anm) { sgAnimeProceedDeltaTime(anm, sgAnimeDeltaTime(anm)); }

/* moves everything to where the files have it at the current time */
// XBOX 0x00020930 PC 0x00418e80
void sgAnimeUpdateAnimation(sgAnime *anm)
{
    int no;

    if (!anm || !anm->play_data[0]) return;
    for (no = 0; no < SG_ANIME_DATA_MAX; no++) {
        sgAnmData *anm_data = anm->play_data[no];
        int n;
        int n_anime;
        int time;
        int total_time;
        if (!anm_data) continue;
        if (sgAnmDataTypeId(anm_data) != SG_ANM_DATA) {
            sfPrintfEXT("illigal data (sgAnimeUpdate) \n");
            continue;
        }
        if (!(anm->play_status[no] & SG_ANIME_CONNECTED)) {
            sgAnmBoneConnects *bc = sgAnmDataBoneConnects(anm_data);
            if (bc) sgAnimeBuildSkeleton(anm, bc);
            anm->play_status[no] |= SG_ANIME_CONNECTED;
        }
        time = sgAnimeCurrentTime(anm);
        total_time = sgAnmDataTotalTime(anm_data) * SG_ANIME_FRAME;
        if (!sgAnmDataIsLoop(anm_data)) {
            if (time < 0) time = 0;
            if (time > total_time) time = total_time;
        } else {
            time %= total_time;
            if (time < 0) time += total_time;
        }
        n_anime = sgAnmDataNAnime(anm_data);
        for (n = 0; n < n_anime; n++) {
            void *target_data = sgAnmDataNth(anm_data, n);
            switch (sgAnmDataTypeId(target_data)) {
            case SG_ANM_KEY_FRAMES:
                sgAnimeKeyFrameExecute(anm, target_data, time);
                break;
            case SG_ANM_BONE_CONNECTS:
                break;
            default:
                sfPrintfEXT("sgAnime:Unknown anime type\n");
                break;
            }
        }
        if (anm->post_func) anm->post_func(anm, no);
    }
}

static void *sgAnimeNoneMapper(sgAnime *anm, int mapper_no) { return 0; }

// XBOX 0x00020050 PC 0x00418510
static void *sgAnimeBoneMapper(sgAnime *anm, int mapper_no)
{
    if (mapper_no < anm->n_transforms && anm->transforms) return anm->transforms + mapper_no;
    return 0;
}

// XBOX 0x00020070 PC 0x00418530
static void *sgAnimeClusterMapper(sgAnime *anm, int mapper_no)
{
    if (anm->reals) return anm->reals + mapper_no;
    return 0;
}

// XBOX 0x00020090 PC 0x00418550
static void *sgAnimeTexAnimeMapper(sgAnime *anm, int mapper_no)
{
    if (anm->vectors) return anm->vectors + mapper_no;
    return 0;
}

// XBOX 0x000200b0 PC 0x00418570
static void sgAnimeKeyFrameExecute(sgAnime *anm, sgAnmKeyFrames *key_frames, int time_)
{
    int time = time_ / SG_ANIME_FRAME;
    int n_anime = sgAnmKeyFramesNAnime(key_frames);
    int i;

    for (i = 0; i < n_anime; i++) {
        sgAnmKeys *keys = sgAnmKeyFramesNth(key_frames, i);
        int n0 = sgAnmKeysFindKeyNo(keys, time);
        int n1;
        int type;
        float u;
        void *series;
        void *target;
        if (n0 == sgAnmKeysNKeys(keys) - 1) {
            n1 = n0;
            u = 0.0f;
        } else {
            int t0;
            n1 = n0 + 1;
            t0 = sgAnmKeysTime(keys, n0) * SG_ANIME_FRAME;
            u = (float)(time_ - t0) / (sgAnmKeysTime(keys, n1) * SG_ANIME_FRAME - t0);
        }
        series = sgAnmKeysSeries(keys);
        type = sgAnmKeysType(keys);
        if (sg_anm_keys_type[type].func) {
            target = sg_anm_keys_type[type].mapper(anm, ((sgAnmSkeletonKeys *)keys)->skeleton_no);
            if (target) sg_anm_keys_type[type].func(target, series, n0, n1, u);
        }
    }
}

/* One function for each kind of key: calculate, then set. `sk` is the bone. */
// XBOX 0x000201e0 PC 0x004186a0
static void sgAnimePositionHermiteInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorHermiteKey *keys = data;
    sgVec4 v;
    sgInterpVectorHermite(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020230 PC 0x004186f0
static void sgAnimePositionBezierInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorBezierKey *keys = data;
    sgVec4 v;
    sgInterpVectorBezier(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020280 PC 0x00418740
static void sgAnimePositionCardinalInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorCardinalKey *keys = data;
    sgVec4 v;
    sgInterpVectorCardinal(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x000202c0 PC 0x00418790
static void sgAnimePositionLinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorLinearKey *keys = data;
    sgVec4 v;
    sgInterpVectorLinear(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020300 PC 0x004187e0
static void sgAnimeRotQuatSquadInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatSquadKey *keys = data;
    sgVec4 q;
    sgInterpQuatSquad(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x00020350 PC 0x00418830
static void sgAnimeRotQuatBoehmInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatBoehmKey *keys = data;
    sgVec4 q;
    sgInterpQuatBoehm(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x00020390 PC 0x00418880
static void sgAnimeRotQuatLinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatLinearKey *keys = data;
    sgVec4 q;
    sgInterpQuatLinear(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x000203d0 PC 0x004188d0
static void sgAnimeScaleCardinalInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorCardinalKey *keys = data;
    sgVec4 v;
    sgInterpVectorCardinal(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalScale(sk, v);
}

// XBOX 0x00020410 PC 0x00418920
static void sgAnimeScaleLinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorLinearKey *keys = data;
    sgVec4 v;
    sgInterpVectorLinear(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalScale(sk, v);
}

// XBOX 0x00020450 PC 0x00418970
static void sgAnimePositionS4HermiteInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS4HermiteKey *keys = data;
    sgVec4 v;
    sgInterpVectorS4Hermite(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020490 PC 0x004189c0
static void sgAnimePositionS4BezierInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS4BezierKey *keys = data;
    sgVec4 v;
    sgInterpVectorS4Bezier(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x000204d0 PC 0x00418a10
static void sgAnimePositionS4CardinalInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS4CardinalKey *keys = data;
    sgVec4 v;
    sgInterpVectorS4Cardinal(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020510 PC 0x00418a60
static void sgAnimePositionS4LinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS4LinearKey *keys = data;
    sgVec4 v;
    sgInterpVectorS4Linear(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalTrans(sk, v);
}

// XBOX 0x00020550 PC 0x00418aa0
static void sgAnimeRotQuatS15SquadInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatS15SquadKey *keys = data;
    sgVec4 q;
    sgInterpQuatS15Squad(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x00020590 PC 0x00418af0
static void sgAnimeRotQuatS15BoehmInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatS15BoehmKey *keys = data;
    sgVec4 q;
    sgInterpQuatS15Boehm(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x000205d0 PC 0x00418b30
static void sgAnimeRotQuatS15LinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgQuatS15LinearKey *keys = data;
    sgVec4 q;
    sgInterpQuatS15Linear(q, &keys[n0], &keys[n1], u);
    sgBoneSetLocalRot(sk, q);
}

// XBOX 0x00020610 PC 0x00418b70
static void sgAnimeScaleS12CardinalInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS12CardinalKey *keys = data;
    sgVec4 v;
    sgInterpVectorS12Cardinal(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalScale(sk, v);
}

// XBOX 0x00020650 PC 0x00418bc0
static void sgAnimeScaleS12LinearInterp(void *sk, void *data, int n0, int n1, float u)
{
    sgVectorS12LinearKey *keys = data;
    sgVec4 v;
    sgInterpVectorS12Linear(v, &keys[n0], &keys[n1], u);
    sgBoneSetLocalScale(sk, v);
}

// XBOX 0x00020690 PC 0x00418c00
static void sgAnimeFloatCardinalInterp(void *out, void *data, int n0, int n1, float u)
{
    sgFloatCardinalKey *keys = data;
    sgInterpFloatCardinal(out, &keys[n0], &keys[n1], u);
}

// XBOX 0x000206c0 PC 0x00418c30
static void sgAnimeFloatLinearInterp(void *out, void *data, int n0, int n1, float u)
{
    sgFloatLinearKey *keys = data;
    sgInterpFloatLinear(out, &keys[n0], &keys[n1], u);
}

// XBOX 0x000206f0 PC 0x00418c60
static void sgAnimeFloatVectorStepInterp(void *out, void *data, int n0, int n1, float u)
{
    sgVectorStepKey *keys = data;
    sgInterpVectorStep(out, &keys[n0], &keys[n1], u);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
