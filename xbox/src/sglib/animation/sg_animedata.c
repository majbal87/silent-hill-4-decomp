/* sglib/animation/sg_animedata.c: reading animation files (see sg_animedata.h).
   Merged by the linker with an identical function: sgAnmNBoneConnects and sgAnmKeysNKeys (sgAnmDataTotalTime), sgAnmNIKBoneConnects
   (sgAnmDataIsLoop). sgAnmDataTypeId has no address of its own either: it is always put into the caller. */
#include "sg_animedata.h"

u32 sgAnmDataTypeId(sgAnmData *data) { return data->type_id; }
// XBOX 0x00020d90 PC 0x004192f0
int sgAnmDataTotalTime(sgAnmData *data) { return data->total_time; }
// XBOX 0x00020dc0 PC 0x00419300
int sgAnmDataIsLoop(sgAnmData *data) { return data->loop; }

// XBOX 0x00020ee0 PC 0x00419450
sgAnmBoneConnects *sgAnmDataBoneConnects(sgAnmData *data)
{
    int n_anime = sgAnmDataNAnime(data);
    int n;
    void *target_data;

    for (n = 0; n < n_anime; n++) {
        target_data = sgAnmDataNth(data, n);
        if (*(u32 *)target_data == SG_ANM_BONE_CONNECTS) return target_data;
    }
    return 0;
}

// XBOX 0x00020da0 PC 0x00419310
int sgAnmDataNAnime(sgAnmData *data)
{
    u32 *table = data->data;
    int n;
    for (n = 0; *table; n++) table++;
    return n;
}

// XBOX 0x00031a00 PC 0x00419330
sgAnmHeader *sgAnmDataNth(sgAnmData *data, int n)
{
    u32 *table_ptr = data->data;
    return (sgAnmHeader *)((u8 *)data + table_ptr[n]);
}

int sgAnmNBoneConnects(sgAnmBoneConnects *bconnects) { return bconnects->n_connects; }
int sgAnmNIKBoneConnects(sgAnmBoneConnects *bconnects) { return bconnects->n_ik_chains; }

// XBOX 0x00020dd0 PC 0x00419340
sgAnmBoneConnect *sgAnmBoneConnectsNth(sgAnmBoneConnects *bconnects, int n)
{
    int offset = bconnects->connects_offset + n * sizeof(sgAnmBoneConnect);
    return (sgAnmBoneConnect *)((u8 *)bconnects + offset);
}

// XBOX 0x00020df0 PC 0x00419360
sgAnmIKBoneConnect *sgAnmIKBoneConnectsNth(sgAnmBoneConnects *bconnects, int n)
{
    int offset = bconnects->ik_chains_offset + n * sizeof(sgAnmIKBoneConnect);
    return (sgAnmIKBoneConnect *)((u8 *)bconnects + offset);
}

// XBOX 0x00020e10 PC 0x00419380
int sgAnmKeyFramesNAnime(sgAnmKeyFrames *kframes)
{
    u32 *table_ptr = kframes->data;
    int n;
    for (n = 0; *table_ptr; n++) table_ptr++;
    return n;
}

// XBOX 0x00020e30 PC 0x004193a0
sgAnmKeys *sgAnmKeyFramesNth(sgAnmKeyFrames *kframes, int n)
{
    u32 *table_ptr = kframes->data;
    return (sgAnmKeys *)((u8 *)kframes + table_ptr[n]);
}

int sgAnmKeysNKeys(sgAnmKeys *keys) { return keys->nb_keys; }
// XBOX 0x00020e40 PC 0x004193b0
int sgAnmKeysType(sgAnmKeys *keys) { return keys->key_type; }
// XBOX 0x00020e50 PC 0x004193c0
u16 sgAnmKeysTime(sgAnmKeys *keys, int n) { return ((sgAnmTimeTable *)((u8 *)keys + keys->time_table_offset))->t[n]; }
// XBOX 0x00020e70 PC 0x004193e0
void *sgAnmKeysSeries(sgAnmKeys *keys) { return (u8 *)keys + keys->keys_offset; }

/* halves the range n0..n1 until its ends are neighbors */
// XBOX 0x00020e80 PC 0x004193f0
static int FindKey(sgAnmTimeTable *table, int nb_keys, int time)
{
    int n0 = 0;
    int n1 = nb_keys - 1;
    u16 *t = table->t;
    int n;

    if (t[n1] <= time) return n1;
    while (n1 - n0 > 1) {
        n = n0 + ((n1 - n0) >> 1);
        if (t[n] <= time) n0 = n;
        else n1 = n;
    }
    return n0;
}

// XBOX 0x00020ec0 PC 0x00419430
int sgAnmKeysFindKeyNo(sgAnmKeys *data, int time)
{
    int n0;
    int nb_keys = data->nb_keys;
    n0 = FindKey((sgAnmTimeTable *)((u8 *)data + data->time_table_offset), nb_keys, time);
    return n0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
