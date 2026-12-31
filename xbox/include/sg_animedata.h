/* sglib/animation/sg_animedata.c: reading animation files. sg_anime.c plays them; the keys themselves are in sg_interp.h.
   Offsets in the file count from the start of the structure they stand in. The fields' names are the developers' (prototype); of the structures only
   sgAnmKeyFrames, sgAnmKeys and sgAnmTimeTable have a name there. */
#ifndef SG_ANIMEDATA_H
#define SG_ANIMEDATA_H
#include "sg_math.h"

/* what every part of a file begins with */
typedef struct sgAnmHeader { u32 type_id; } sgAnmHeader;

/* the whole file: a list of parts */
typedef struct sgAnmData {
    u32 type_id;                         /* 00  SG_ANM_DATA */
    short total_time;                    /* 04  in frames */
    short loop;                          /* 06  1: begins again at the end */
    int reserved_a;                      /* 08 */
    int reserved_b;                      /* 0c */
    u32 data[1];                         /* 10  offsets of the parts, as many as there are, then 0 */
} sgAnmData;

/* one part: how the bones hang together */
typedef struct sgAnmBoneConnects {
    u32 type_id;                         /* 00  SG_ANM_BONE_CONNECTS */
    short n_connects;                    /* 04 */
    short n_ik_chains;                   /* 06 */
    int connects_offset;                 /* 08 */
    int ik_chains_offset;                /* 0c */
    int pad;                             /* 10 */
} sgAnmBoneConnects;
typedef struct sgAnmBoneConnect { u8 bone_no; signed char parent_no; } sgAnmBoneConnect;
typedef struct sgAnmIKBoneConnect {
    u8 handle_no;                        /* 00  the bone at the goal */
    signed char ikhandle_type;           /* 01  sgIKHandleSolverType */
    signed char start_no;                /* 02 */
    signed char effector_no;             /* 03  the chain's end */
} sgAnmIKBoneConnect;

/* the other parts: movement, one series of keys for each value that changes: a bone's rotation, its place, its scale, a number, a vector */
typedef struct sgAnmKeyFrames {
    u32 type_id;                         /* 00  SG_ANM_KEY_FRAMES */
    short n_data;                        /* 04 */
    short relative;                      /* 06 */
    u32 data[1];                         /* 08  offsets of the sgAnmKeys, then 0 */
} sgAnmKeyFrames;
typedef struct sgAnmKeys {
    short key_type;                      /* 00  what the keys move, how they are written and how joined: sg_anm_keys_type in sg_anime.c */
    short reserved;                      /* 02 */
    short nb_keys;                       /* 04 */
    short user_reserved;                 /* 06 */
    u32 time_table_offset;               /* 08  sgAnmTimeTable: the time of each key in frames, rising */
    u32 keys_offset;                     /* 0c */
} sgAnmKeys;
typedef struct sgAnmTimeTable { u16 t[1]; } sgAnmTimeTable;

/* type_id */
#define SG_ANM_DATA          0xff010001
#define SG_ANM_KEY_FRAMES    0xff010002
#define SG_ANM_BONE_CONNECTS 0xff010003

u32 sgAnmDataTypeId(sgAnmData *data);
int sgAnmDataTotalTime(sgAnmData *data);
int sgAnmDataIsLoop(sgAnmData *data);
sgAnmBoneConnects *sgAnmDataBoneConnects(sgAnmData *data);             /* 0 if the file has none */
int sgAnmDataNAnime(sgAnmData *data);
sgAnmHeader *sgAnmDataNth(sgAnmData *data, int n);
int sgAnmNBoneConnects(sgAnmBoneConnects *bconnects);
int sgAnmNIKBoneConnects(sgAnmBoneConnects *bconnects);
sgAnmBoneConnect *sgAnmBoneConnectsNth(sgAnmBoneConnects *bconnects, int n);
sgAnmIKBoneConnect *sgAnmIKBoneConnectsNth(sgAnmBoneConnects *bconnects, int n);
int sgAnmKeyFramesNAnime(sgAnmKeyFrames *kframes);
sgAnmKeys *sgAnmKeyFramesNth(sgAnmKeyFrames *kframes, int n);
int sgAnmKeysNKeys(sgAnmKeys *keys);
int sgAnmKeysType(sgAnmKeys *keys);
u16 sgAnmKeysTime(sgAnmKeys *keys, int n);
void *sgAnmKeysSeries(sgAnmKeys *keys);
int sgAnmKeysFindKeyNo(sgAnmKeys *data, int time);                     /* the last key at or before `time` (in frames); 0 if all are later */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
