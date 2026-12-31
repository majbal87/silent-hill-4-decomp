/* sh4/sys/geometry/sf_sqtanime.c: plays the animations of the demos, the game's cutscenes (see sf_geometry.h).

   game_demo.c enters the things that the demo's file moves (sfSqtAnimeEntry...) and gives the head of the file (sfSqtAnimeSetData). Then, in every
   frame, it hands over the frames that have come from the disc (sfSqtAnimeSetNextFrameData) and calls sfSqtAnimeProcess. That finds the two frames
   around the present moment and calculates every value between them. For each value ("key") the file gives a kind. One of the two tables below says
   for each kind where the value belongs (the mapper) and how it is calculated and set (the interpolation). */
#include <string.h>
#include "sf_geometry.h"
#include "sg_interp.h"
#include "sg_utility.h"
#include "gamemain.h"

static void sfSqtAnimeSetCharactersHead(sfSqtAnime *sqt_anime);

typedef void (*sfSqtInterpFunc)(void *out, void *key0_, void *key1_, float u);
typedef void *(*sfSqtMapper)(void *target_, u32 mapping_no);
typedef struct {
    int type;                                                /* its number, in the second table from 128 on; nobody reads it */
    sfSqtInterpFunc func;                                    /* puts the value between two keys into what the mapper gave */
    sfSqtMapper mapper;                                      /* finds what the key moves; it returns 0 if there is no such thing */
} sfSqtKeyType;

static void *NoneMapper(void *target_, u32 mapping_no);
static void *BoneMapper(void *chara_, u32 mapping_no);
static void *ClusterMapper(void *chara_, u32 mapping_no);
static void *TexAnimeMapper(void *chara_, u32 mapping_no);
static void *CameraCoordMapper(void *target_, u32 mapping_no);
static void *CameraFloatMapper(void *target_, u32 mapping_no);
static void *CameraShortMapper(void *target_, u32 mapping_no);
static void *LightCoordMapper(void *target_, u32 mapping_no);
static void *LightColorMapper(void *target_, u32 mapping_no);
static void *LightKindMapper(void *target_, u32 mapping_no);
static void *LightFloatMapper(void *target_, u32 mapping_no);
static void NoneInterp(void *out, void *key0_, void *key1_, float u);
static void BoneAbsPositionLinearInterp(void *sk, void *key0_, void *key1_, float u);
static void BoneAbsRotLinearInterp(void *sk, void *key0_, void *key1_, float u);
static void BoneAbsRotS15LinearInterp(void *sk, void *key0_, void *key1_, float u);
static void BoneScaleLinearInterp(void *sk, void *key0_, void *key1_, float u);
static void IntLinearInterp(void *out, void *key0_, void *key1_, float u);
static void ShortLinearInterp(void *out, void *key0_, void *key1_, float u);
static void FloatLinearInterp(void *out, void *key0_, void *key1_, float u);
static void FloatVectorStepInterp(void *out, void *key0_, void *key1_, float u);

/* The kinds of keys that move characters. Those with mapper 0 must not be in a file: MapInterpolateData calls the mapper without asking. */
static sfSqtKeyType keys_table[16] = {
    { 0, NoneInterp, NoneMapper },
    { 1, BoneAbsRotLinearInterp, BoneMapper },
    { 2, NoneInterp, 0 },
    { 3, NoneInterp, 0 },
    { 4, BoneAbsPositionLinearInterp, BoneMapper },
    { 5, NoneInterp, 0 },
    { 6, NoneInterp, 0 },
    { 7, NoneInterp, 0 },
    { 8, FloatLinearInterp, ClusterMapper },
    { 9, NoneInterp, 0 },
    { 10, BoneScaleLinearInterp, BoneMapper },
    { 11, NoneInterp, 0 },
    { 12, FloatVectorStepInterp, TexAnimeMapper },
    { 13, BoneAbsRotS15LinearInterp, BoneMapper },
    { 14, NoneInterp, 0 },
    { 15, NoneInterp, 0 },
};
/* The kinds for cameras and lights. In old files (version below 1) they came right after 12. */
#define EXTEND_KEYS 128
#define OLD_EXTEND_KEYS 13
static sfSqtKeyType extend_keys_table[9] = {
    { 128, BoneAbsRotLinearInterp, CameraCoordMapper },
    { 129, BoneAbsPositionLinearInterp, CameraCoordMapper },
    { 130, FloatLinearInterp, CameraFloatMapper },
    { 131, BoneAbsRotLinearInterp, LightCoordMapper },
    { 132, BoneAbsPositionLinearInterp, LightCoordMapper },
    { 133, FloatVectorStepInterp, LightColorMapper },
    { 134, IntLinearInterp, LightKindMapper },
    { 135, FloatLinearInterp, LightFloatMapper },
    { 136, ShortLinearInterp, CameraShortMapper },
};

static struct {
    float speed_per_process;                                 /* 00 how many frames pass in one step */
    sgVec4 trans_offset;                                     /* 04 the file's */
    int play_version;                                        /* 14 */
} sqt_anime_work;

// XBOX 0x0015b830 PC 0x005600b0
void sfSqtAnimeInit(void)
{
    sgQzero(&sqt_anime_work, sizeof(sqt_anime_work));
    sqt_anime_work.speed_per_process = 30.0f / sfSysEnvFPS();
}

// XBOX 0x0015b860 PC 0x005600e0
void sfSqtCameraConstruct(sfSqtCamera *sqt_camera)
{
    sgBoneConstruct(&sqt_camera->bone);
    sqt_camera->params[0] = RAD(45.0f);                      /* the view angle */
    sqt_camera->params[1] = 1.0f;                            /* the focus, for the blur (sf_filter_focus.c): its distance ... */
    sqt_camera->params[2] = 1.0f;                            /* ... and its range */
}

// XBOX 0x0015b890 PC 0x00560110
void sfSqtCameraGetViewWorldMatrix(sfSqtCamera *sqt_camera, float vwm[4][4]) { sgBoneGetAbsMatrix(&sqt_camera->bone, vwm); }
// XBOX 0x0015b8a0 PC 0x00560120
void sfSqtCameraGetParams(sfSqtCamera *sqt_camera, int index, float *param) { *param = sqt_camera->params[index]; }
// XBOX 0x0015b8c0 PC 0x00560140
void sfSqtCameraGetParams_s(sfSqtCamera *sqt_camera, int index, short *param) { *param = sqt_camera->params_s[index]; }

// XBOX 0x0015b8e0 PC 0x00560160
void sfSqtLightConstruct(sfSqtLight *sqt_light)
{
    sgBoneConstruct(&sqt_light->bone);
    memset(sqt_light->color, 0, sizeof(sqt_light->color));
    sqt_light->kind = SG_LIGHT_AMBIENT;
    sqt_light->params[0] = 0.0f;
}

void sfSqtLightGetViewWorldMatrix(sfSqtLight *sqt_light, float vwm[4][4]) { sgBoneGetAbsMatrix(&sqt_light->bone, vwm); }
// XBOX 0x0015b920 PC 0x005601a0
void sfSqtLightGetColor(sfSqtLight *sqt_light, float *color) { sgVectorCopyInline(color, sqt_light->color); }
// XBOX 0x0015b950 PC 0x005601d0
void sfSqtLightGetKind(sfSqtLight *sqt_light, int *kind) { *kind = sqt_light->kind; }
// XBOX 0x0015b970 PC 0x005601f0
void sfSqtLightGetParams(sfSqtLight *sqt_light, int index, float *param) { *param = sqt_light->params[index]; }

// XBOX 0x0015b990 PC 0x00560210
void sfSqtAnimeConstuct(sfSqtAnime *sqt_anime) { sgQzero(sqt_anime, sizeof(*sqt_anime)); }
// XBOX 0x0015c170 PC 0x00560a90
int sfSqtAnimeEntryCharacter(sfSqtAnime *sqt_anime, sfCharacter *chara, int character_id) { return sfSqtAnimeEntryTarget(sqt_anime, chara, character_id); }
int sfSqtAnimeEntryCamera(sfSqtAnime *sqt_anime, sfSqtCamera *camera, int character_id) { return sfSqtAnimeEntryTarget(sqt_anime, camera, character_id); }
int sfSqtAnimeEntryLight(sfSqtAnime *sqt_anime, sfSqtLight *light, int character_id) { return sfSqtAnimeEntryTarget(sqt_anime, light, character_id); }

// XBOX 0x0015be50 PC 0x00560760
int sfSqtAnimeEntryTarget(sfSqtAnime *sqt_anime, void *target, int character_id)
{
    int i;
    sfSqtCharacter *sqt_chara;

    for (i = 0, sqt_chara = sqt_anime->characters; i < SF_SQT_CHARACTER_MAX; i++, sqt_chara++) {
        if (!sqt_chara->target) {
            sqt_chara->target = target;
            sqt_chara->character_id = character_id;
            break;
        }
    }
    if (i == SF_SQT_CHARACTER_MAX) return -1;
    sfSqtAnimeSetCharacterHead(sqt_anime, i);
    return i;
}

/* Begins a new file. The things that were entered stay, and are looked up in it. */
// XBOX 0x0015bee0 PC 0x005607f0
void sfSqtAnimeSetData(sfSqtAnime *sqt_anime, sfSqtHeader *data_head)
{
    int i;

    if (!data_head) return;
    if (data_head->id != SF_SQT_ID_HEADER) return;

    sqt_anime->play_header = data_head;
    sqt_anime->current_time = data_head->start_frame;
    sqt_anime->current_data = 0;
    for (i = 0; i < SF_SQT_FRAME_MAX; i++) sqt_anime->play_data[i].is_valid = 0;
    sfSqtAnimeSetCharactersHead(sqt_anime);
    sqt_anime_work.play_version = data_head->version;
}

// XBOX 0x0015b9b0 PC 0x00560230
int sfSqtAnimeSetNextFrameData(sfSqtAnime *sqt_anime, sfSqtFrame *data_addr)
{
    int i;
    int next_data;

    if (!data_addr) return 0;
    if (data_addr->data_id != SF_SQT_ID_FRAME) return 0;
    for (i = 0; i < SF_SQT_FRAME_MAX; i++) {
        next_data = (sqt_anime->current_data + i) % SF_SQT_FRAME_MAX;
        if (!sqt_anime->play_data[next_data].is_valid) {
            sqt_anime->play_data[next_data].data_addr = data_addr;
            sqt_anime->play_data[next_data].is_valid = 1;
            return 1;
        }
    }
    return 0;
}

/* Looks up in the file what it says about one of the things that were entered. */
void sfSqtAnimeSetCharacterHead(sfSqtAnime *sqt_anime, int cno)
{
    sfSqtHeader *data_head;
    sfSqtCharacter *sqt_chara;
    sfSqtCharacterHead *character_data;
    int i;

    data_head = sqt_anime->play_header;
    sqt_chara = &sqt_anime->characters[cno];
    if (!sqt_chara->target) return;
    sqt_chara->character_header = 0;
    if (!data_head) return;
    character_data = (sfSqtCharacterHead *)((char *)data_head + data_head->offset_to_characters);
    for (i = 0; i < data_head->n_characters; i++, character_data++) {
        if (character_data->character_id == sqt_chara->character_id) {
            sqt_chara->character_header = character_data;
            break;
        }
    }
}

// XBOX 0x0015ba10 PC 0x00560290
static void sfSqtAnimeSetCharactersHead(sfSqtAnime *sqt_anime)
{
    int cno;

    for (cno = 0; cno < SF_SQT_CHARACTER_MAX; cno++) sfSqtAnimeSetCharacterHead(sqt_anime, cno);
}

// XBOX 0x0015ba80 PC 0x00560300
float sfSqtAnimeCurrentBaseFrame(sfSqtAnime *sqt_anime) { return sqt_anime->current_time; }

static void MapInterpolateData(sfSqtCharacter *character, sfSqtFrame *head_0, sfSqtFrame *head_1, float interp_u);

// XBOX 0x0015bf40 PC 0x00560860
void sfSqtAnimeProcess(sfSqtAnime *sqt_anime)
{
    sfSqtHeader *data_head;
    sfSqtFrame *head_0;
    sfSqtFrame *head_1;
    int frame_i;
    int i;
    int n0;
    int n1;
    float interp_u;

    data_head = sqt_anime->play_header;
    frame_i = ftoi(sqt_anime->current_time);
    if (frame_i < data_head->start_frame) frame_i = data_head->start_frame;
    if (frame_i >= data_head->end_frame) frame_i = data_head->end_frame;

    /* the earliest of the waiting frames */
    head_0 = 0;
    for (i = 0; i < SF_SQT_FRAME_MAX; i++) {
        if (sqt_anime->play_data[i].is_valid) {
            if (!head_0) {
                head_0 = sqt_anime->play_data[i].data_addr;
                sqt_anime->current_data = i;
            } else {
                sfSqtFrame *head = sqt_anime->play_data[i].data_addr;
                if (head->frame_no < head_0->frame_no) {
                    head_0 = head;
                    sqt_anime->current_data = i;
                }
            }
        }
    }

    /* goes on until the present moment is between head_0 and head_1; the frames behind it are free again */
    n0 = sqt_anime->current_data;
    head_0 = sqt_anime->play_data[n0].data_addr;
    head_1 = head_0;
    for (i = 1; i < SF_SQT_FRAME_MAX; i++) {
        n1 = (sqt_anime->current_data + i) % SF_SQT_FRAME_MAX;
        if (!sqt_anime->play_data[n1].is_valid) break;
        head_1 = sqt_anime->play_data[n1].data_addr;
        if (head_1->frame_no > frame_i) break;
        head_0 = head_1;
        sqt_anime->play_data[n0].is_valid = 0;
        n0 = n1;
    }
    sqt_anime->current_data = n0;

    if (head_1->frame_no > head_0->frame_no) {
        float distance = head_1->frame_no - head_0->frame_no;
        interp_u = (sqt_anime->current_time - head_0->frame_no) / distance;
    } else {
        interp_u = 0.0f;
    }

    sqt_anime_work.trans_offset[0] = sqt_anime->play_header->trans_offset[0];
    sqt_anime_work.trans_offset[1] = sqt_anime->play_header->trans_offset[1];
    sqt_anime_work.trans_offset[2] = sqt_anime->play_header->trans_offset[2];
    sqt_anime_work.trans_offset[3] = sqt_anime->play_header->trans_offset[3];
    for (i = 0; i < SF_SQT_CHARACTER_MAX; i++) {
        if (sqt_anime->characters[i].target && sqt_anime->characters[i].character_header) {
            MapInterpolateData(&sqt_anime->characters[i], head_0, head_1, interp_u);
        }
    }

    if (DemoGetPlayHighSpeed()) sqt_anime->current_time += 2.0f * sqt_anime_work.speed_per_process;
    else sqt_anime->current_time += sqt_anime_work.speed_per_process;
}

/* moves one character: interp_u is where the present moment lies between the two frames */
// XBOX 0x0015ba90 PC 0x00560310
static void MapInterpolateData(sfSqtCharacter *character, sfSqtFrame *head_0, sfSqtFrame *head_1, float interp_u)
{
    int kno;
    sfSqtCharacterHead *character_head;
    char *character_head0;
    char *character_head1;
    sfSqtKeyType *type_map;
    sfSqtKeyInfo *key_info;
    void *target;
    int key_type;
    void *key0;
    void *key1;

    character_head = character->character_header;
    character_head0 = (char *)head_0 + character_head->offset_in_frame;
    character_head1 = (char *)head_1 + character_head->offset_in_frame;
    key_info = (sfSqtKeyInfo *)((char *)character_head + character_head->offset_to_key_info);
    for (kno = 0; kno < character_head->n_keys; kno++, key_info++) {
        key_type = key_info->key_type;
        key0 = character_head0 + key_info->offset_in_character;
        key1 = character_head1 + key_info->offset_in_character;
        if (sqt_anime_work.play_version < 1 && key_type >= OLD_EXTEND_KEYS) key_type += EXTEND_KEYS - OLD_EXTEND_KEYS;
        if (key_type >= EXTEND_KEYS) {
            type_map = extend_keys_table;
            key_type -= EXTEND_KEYS;
        } else {
            type_map = keys_table;
        }
        type_map += key_type;
        target = type_map->mapper(character->target, key_info->mapping_no);
        if (target) type_map->func(target, key0, key1, interp_u);
    }
}

static void *NoneMapper(void *target_, u32 mapping_no) { return 0; }

// XBOX 0x0015bb60 PC 0x005603e0
static void *BoneMapper(void *chara_, u32 mapping_no)
{
    sgAnime *anm = sfCharacterAnime(chara_);
    if (!anm) return 0;
    if (mapping_no >= (u32)anm->n_transforms) return 0;
    if (anm->transforms) return &anm->transforms[mapping_no];
    return 0;
}

// XBOX 0x0015bb90 PC 0x00560410
static void *ClusterMapper(void *chara_, u32 mapping_no)
{
    sgAnime *anm = sfCharacterAnime(chara_);
    if (!anm) return 0;
    if (mapping_no >= (u32)anm->n_reals) return 0;
    if (anm->reals) return &anm->reals[mapping_no];
    return 0;
}

// XBOX 0x0015bbc0 PC 0x00560440
static void *TexAnimeMapper(void *chara_, u32 mapping_no)
{
    sgAnime *anm = sfCharacterAnime(chara_);
    if (!anm) return 0;
    if (mapping_no >= (u32)anm->n_vectors) return 0;
    if (anm->vectors) return &anm->vectors[mapping_no];
    return 0;
}

static void *CameraCoordMapper(void *target_, u32 mapping_no) { return &((sfSqtCamera *)target_)->bone; }
// XBOX 0x0015bbf0 PC 0x00560470
static void *CameraFloatMapper(void *target_, u32 mapping_no) { return &((sfSqtCamera *)target_)->params[mapping_no]; }
// XBOX 0x0015bc00 PC 0x00560480
static void *CameraShortMapper(void *target_, u32 mapping_no) { return &((sfSqtCamera *)target_)->params_s[mapping_no]; }
static void *LightCoordMapper(void *target_, u32 mapping_no) { return &((sfSqtLight *)target_)->bone; }
// XBOX 0x0015bc10 PC 0x00560490
static void *LightColorMapper(void *target_, u32 mapping_no) { return ((sfSqtLight *)target_)->color; }
// XBOX 0x0015bc20 PC 0x005604a0
static void *LightKindMapper(void *target_, u32 mapping_no) { return &((sfSqtLight *)target_)->kind; }
// XBOX 0x0015bc30 PC 0x005604b0
static void *LightFloatMapper(void *target_, u32 mapping_no) { return &((sfSqtLight *)target_)->params[mapping_no]; }

static void NoneInterp(void *out, void *key0_, void *key1_, float u) {}

/* A position gets the file's own offset added and the scene's map_offset taken off (or another offset instead, but nothing in the game sets
   that). If the demo has set DemoSetOffsetFlag, everything is then turned and moved by DemoGetOffset; the two functions for rotations below do
   the same turn. */
// XBOX 0x0015bc40 PC 0x005604c0
static void BoneAbsPositionLinearInterp(void *sk, void *key0_, void *key1_, float u)
{
    sgVec4 val;
    sgVectorLinearKey *key0 = key0_;
    sgVectorLinearKey *key1 = key1_;

    sgInterpVectorLinear(val, key0, key1, u);
    sgVector3Add(val, val, sqt_anime_work.trans_offset);
    if (DemoGetAnotherOffsetFlag()) {
        sgVec4 offset;
        DemoGetAnotherOffset(offset);
        sgVectorSub(val, val, offset);
    } else {
        sgVectorSub(val, val, gamew.map_offset);
    }
    if (DemoGetOffsetFlag()) {
        sgQuatTrans qt;
        qt = DemoGetOffset();
        sgQuatTransMulVector(val, &qt, val);
    }
    sgBoneSetAbsTrans(sk, val);
}

// XBOX 0x0015bd00 PC 0x005605e0
static void BoneAbsRotLinearInterp(void *sk, void *key0_, void *key1_, float u)
{
    sgVec4 val;

    sgInterpQuatLinear(val, key0_, key1_, u);
    if (DemoGetOffsetFlag()) {
        sgQuatTrans qt;
        qt = DemoGetOffset();
        sgQuatMul(val, qt.q, val);
    }
    sgBoneSetAbsRot(sk, val);
}

// XBOX 0x0015bd70 PC 0x00560660
static void BoneAbsRotS15LinearInterp(void *sk, void *key0_, void *key1_, float u)
{
    sgVec4 val;

    sgInterpQuatS15Linear(val, key0_, key1_, u);
    if (DemoGetOffsetFlag()) {
        sgQuatTrans qt;
        qt = DemoGetOffset();
        sgQuatMul(val, qt.q, val);
    }
    sgBoneSetAbsRot(sk, val);
}

// XBOX 0x0015bde0 PC 0x005606e0
static void BoneScaleLinearInterp(void *sk, void *key0_, void *key1_, float u)
{
    sgVec4 val;

    sgInterpVectorLinear(val, key0_, key1_, u);
    sgBoneSetLocalScale(sk, val);
}

/* These two do not interpolate, in spite of their names: they take the value of the earlier key. So does FloatVectorStepInterp. */
// XBOX 0x0015be10 PC 0x00560720
static void IntLinearInterp(void *out, void *key0_, void *key1_, float u) { *(int *)out = *(int *)key0_; }
// XBOX 0x0015be20 PC 0x00560730
static void ShortLinearInterp(void *out, void *key0_, void *key1_, float u) { *(short *)out = *(short *)key0_; }
// XBOX 0x0015be30 PC 0x00560740
static void FloatLinearInterp(void *out, void *key0_, void *key1_, float u) { sgInterpFloatLinear(out, key0_, key1_, u); }
// XBOX 0x0015be40 PC 0x00560750
static void FloatVectorStepInterp(void *out, void *key0_, void *key1_, float u) { sgInterpVectorStep(out, key0_, key1_, u); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
