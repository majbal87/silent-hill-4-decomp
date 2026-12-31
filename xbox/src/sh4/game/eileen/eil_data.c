/* sh4/game/eileen/eil_data.c: which files Eileen's models, textures, shadows and animations are in.

   ARC(archive, part) is a file number (sys_storage_files.h). Her archives: eil.bin (she in her own dress), eol.bin (the other dress),
   eil_arms.bin (her weapons, and in part 0 the pictures of the curse), eil_anm.bin (the animations). 0 in a table: there is no such file.

   Model, texture and shadow go by the same number, model_type (EIL_MODEL_...): Eileen in two dresses, and her weapons. */
#include "eileen.h"
#include "sys_storage.h"

int eil_anime_tbl[79] = {                       /* by EIL_ANIME_...; five to a line */
    0, ARC(FILE_EIL_ANM, 0), ARC(FILE_EIL_ANM, 1), ARC(FILE_EIL_ANM, 2), ARC(FILE_EIL_ANM, 7),
    ARC(FILE_EIL_ANM, 8), ARC(FILE_EIL_ANM, 3), ARC(FILE_EIL_ANM, 4), ARC(FILE_EIL_ANM, 5), ARC(FILE_EIL_ANM, 9),
    ARC(FILE_EIL_ANM, 10), ARC(FILE_EIL_ANM, 12), ARC(FILE_EIL_ANM, 11), ARC(FILE_EIL_ANM, 13), 0,
    ARC(FILE_EIL_ANM, 6), 0, 0, 0, ARC(FILE_EIL_ANM, 14),
    ARC(FILE_EIL_ANM, 15), ARC(FILE_EIL_ANM, 16), ARC(FILE_EIL_ANM, 17), ARC(FILE_EIL_ANM, 18), ARC(FILE_EIL_ANM, 19),
    ARC(FILE_EIL_ANM, 20), ARC(FILE_EIL_ANM, 21), ARC(FILE_EIL_ANM, 22), ARC(FILE_EIL_ANM, 23), ARC(FILE_EIL_ANM, 24),
    ARC(FILE_EIL_ANM, 25), ARC(FILE_EIL_ANM, 26), ARC(FILE_EIL_ANM, 27), ARC(FILE_EIL_ANM, 54), ARC(FILE_EIL_ANM, 55),
    ARC(FILE_EIL_ANM, 56), ARC(FILE_EIL_ANM, 57), ARC(FILE_EIL_ANM, 58), ARC(FILE_EIL_ANM, 59), ARC(FILE_EIL_ANM, 60),
    ARC(FILE_EIL_ANM, 61), ARC(FILE_EIL_ANM, 62), ARC(FILE_EIL_ANM, 63), ARC(FILE_EIL_ANM, 28), ARC(FILE_EIL_ANM, 29),
    ARC(FILE_EIL_ANM, 30), ARC(FILE_EIL_ANM, 31), ARC(FILE_EIL_ANM, 32), ARC(FILE_EIL_ANM, 33), ARC(FILE_EIL_ANM, 34),
    ARC(FILE_EIL_ANM, 35), ARC(FILE_EIL_ANM, 36), ARC(FILE_EIL_ANM, 37), 0, 0,
    0, ARC(FILE_EIL_ANM, 38), ARC(FILE_EIL_ANM, 39), ARC(FILE_EIL_ANM, 40), ARC(FILE_EIL_ANM, 41),
    ARC(FILE_EIL_ANM, 42), ARC(FILE_EIL_ANM, 43), ARC(FILE_EIL_ANM, 44), ARC(FILE_EIL_ANM, 45), ARC(FILE_EIL_ANM, 46),
    ARC(FILE_EIL_ANM, 47), ARC(FILE_EIL_ANM, 48), ARC(FILE_EIL_ANM, 49), ARC(FILE_EIL_ANM, 50), ARC(FILE_EIL_ANM, 51),
    ARC(FILE_EIL_ANM, 52), ARC(FILE_EIL_ANM, 53), 0, 0, 0,
    0, ARC(FILE_EIL_ANM, 64), ARC(FILE_EIL_ANM, 65), ARC(FILE_EIL_ANM, 66)
};
int eil_misc_data_tbl[2] = { 0, ARC(FILE_EIL_ARMS, 0) };    /* EIL_MISC_CURSE: the pictures for EilMakeCursedTexture (eil_sub.c) */

/* by EIL_MODEL_...: her own dress, the other dress, handbag, club, rod, chain, gun */
int eil_model_data_tbl[7] = {
    ARC(FILE_EIL, 1), ARC(FILE_EOL, 1), ARC(FILE_EIL_ARMS, 6), ARC(FILE_EIL_ARMS, 9),
    ARC(FILE_EIL_ARMS, 10), ARC(FILE_EIL_ARMS, 8), ARC(FILE_EIL_ARMS, 7)
};
int eil_texture_data_tbl[7] = {
    ARC(FILE_EIL, 0), ARC(FILE_EOL, 0), ARC(FILE_EIL_ARMS, 1), ARC(FILE_EIL_ARMS, 4),
    ARC(FILE_EIL_ARMS, 5), ARC(FILE_EIL_ARMS, 3), ARC(FILE_EIL_ARMS, 2)
};
/* BUG (original): the gun's entry is its texture again, not its shadow model, which nobody uses: part 12. sgSVRenderDraw does not draw what is
   not a shadow model, so the gun in her hand throws no shadow. */
int eil_shadow_data_tbl[7] = {
    ARC(FILE_EIL, 2), ARC(FILE_EOL, 2), ARC(FILE_EIL_ARMS, 11), ARC(FILE_EIL_ARMS, 14),
    ARC(FILE_EIL_ARMS, 13), ARC(FILE_EIL_ARMS, 15), ARC(FILE_EIL_ARMS, 2)
};

/* does nothing, in the prototype too */
// XBOX 0x00172250 PC 0x00401000
void EilDataInit(void) {}

// XBOX 0x000472b0 PC 0x0043fdc0
void *EilDataModel(int model_type)
{
    return sfFileArcGetAddress(eil_model_data_tbl[model_type]);
}

// XBOX 0x000472d0 PC 0x0043fde0
void *EilDataTexture(int model_type)
{
    return sfFileArcGetAddress(eil_texture_data_tbl[model_type]);
}

// XBOX 0x000472f0 PC 0x0043fe00
void *EilDataShadowModel(int model_type)
{
    int mno = eil_shadow_data_tbl[model_type];

    if (mno == 0) return 0;
    return sfFileArcGetAddress(mno);
}

// XBOX 0x00047310 PC 0x0043fe20
void *EilDataAnime(int anime_no)
{
    int no = eil_anime_tbl[anime_no];

    if (no == 0) return 0;
    return sfFileArcGetAddress(no);
}

// XBOX 0x00047330 PC 0x0043fe40
void *EilDataMisc(int data_no)
{
    return sfFileArcGetAddress(eil_misc_data_tbl[data_no]);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
