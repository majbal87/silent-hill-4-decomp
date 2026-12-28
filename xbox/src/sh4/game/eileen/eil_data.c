/* sh4/game/eileen/eil_data.c: which files Eileen's models, textures, shadows and animations are in.

   ARC(archive, part) is a file number (sys_storage.h). Her archives: 0x58 eil.bin (she in her own dress), 0x59 eol.bin (the other dress), 0x5a
   eil_arms.bin (her weapons, and in part 0 the pictures of the curse), 0x5b eil_anm.bin (the animations). 0 in a table: there is no such file.

   Model, texture and shadow go by the same number, model_type (EIL_MODEL_...): Eileen in two dresses, and her weapons. */
#include "eileen.h"
#include "sys_storage.h"

int eil_anime_tbl[79] = {                       /* by EIL_ANIME_...; ten to a line */
    0, ARC(0x5b, 0), ARC(0x5b, 1), ARC(0x5b, 2), ARC(0x5b, 7), ARC(0x5b, 8), ARC(0x5b, 3), ARC(0x5b, 4), ARC(0x5b, 5), ARC(0x5b, 9),
    ARC(0x5b, 10), ARC(0x5b, 12), ARC(0x5b, 11), ARC(0x5b, 13), 0, ARC(0x5b, 6), 0, 0, 0, ARC(0x5b, 14),
    ARC(0x5b, 15), ARC(0x5b, 16), ARC(0x5b, 17), ARC(0x5b, 18), ARC(0x5b, 19), ARC(0x5b, 20), ARC(0x5b, 21), ARC(0x5b, 22), ARC(0x5b, 23), ARC(0x5b, 24),
    ARC(0x5b, 25), ARC(0x5b, 26), ARC(0x5b, 27), ARC(0x5b, 54), ARC(0x5b, 55), ARC(0x5b, 56), ARC(0x5b, 57), ARC(0x5b, 58), ARC(0x5b, 59), ARC(0x5b, 60),
    ARC(0x5b, 61), ARC(0x5b, 62), ARC(0x5b, 63), ARC(0x5b, 28), ARC(0x5b, 29), ARC(0x5b, 30), ARC(0x5b, 31), ARC(0x5b, 32), ARC(0x5b, 33), ARC(0x5b, 34),
    ARC(0x5b, 35), ARC(0x5b, 36), ARC(0x5b, 37), 0, 0, 0, ARC(0x5b, 38), ARC(0x5b, 39), ARC(0x5b, 40), ARC(0x5b, 41),
    ARC(0x5b, 42), ARC(0x5b, 43), ARC(0x5b, 44), ARC(0x5b, 45), ARC(0x5b, 46), ARC(0x5b, 47), ARC(0x5b, 48), ARC(0x5b, 49), ARC(0x5b, 50), ARC(0x5b, 51),
    ARC(0x5b, 52), ARC(0x5b, 53), 0, 0, 0, 0, ARC(0x5b, 64), ARC(0x5b, 65), ARC(0x5b, 66)
};
int eil_misc_data_tbl[2] = { 0, ARC(0x5a, 0) };      /* EIL_MISC_CURSE: the pictures for EilMakeCursedTexture (eil_sub.c) */

/* by EIL_MODEL_...: her own dress, the other dress, handbag, club, rod, chain, gun */
int eil_model_data_tbl[7] = { ARC(0x58, 1), ARC(0x59, 1), ARC(0x5a, 6), ARC(0x5a, 9), ARC(0x5a, 10), ARC(0x5a, 8), ARC(0x5a, 7) };
int eil_texture_data_tbl[7] = { ARC(0x58, 0), ARC(0x59, 0), ARC(0x5a, 1), ARC(0x5a, 4), ARC(0x5a, 5), ARC(0x5a, 3), ARC(0x5a, 2) };
/* BUG (original): the gun's entry is its texture again, not its shadow model, which nobody uses: part 12. sgSVRenderDraw does not draw what is
   not a shadow model, so the gun in her hand throws no shadow. */
int eil_shadow_data_tbl[7] = { ARC(0x58, 2), ARC(0x59, 2), ARC(0x5a, 11), ARC(0x5a, 14), ARC(0x5a, 13), ARC(0x5a, 15), ARC(0x5a, 2) };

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
