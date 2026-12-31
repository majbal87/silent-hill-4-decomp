/* sh4/game/event/subway0/ev_sb12_okimono.c: the wall of scene 12, which moves in the second half of the game.
   Not on the PC under its own name: Sb12WallDestruct. */
#include "ev_subway0.h"

typedef struct { sfCharacter chara; } Sb12WallWork;     /* f0 bytes; unnamed in the prototype */

// PC 0x004ed7c0
void Sb12WallConstruct(sfObj *obj)
{
    Sb12WallWork *wk;
    sgAnime *anm;

    if (!obj) return;
    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(Sb12WallWork));
    wk = (Sb12WallWork *)obj->work_pt0;
    if (!wk) return;
    sfCharacterConstruct(&wk->chara, sfFileArcGetAddress(ARC(FILE_SB12, 5)), sfFileArcGetAddress(ARC(FILE_SB12, 7)));
    anm = sfCharacterAnime(&wk->chara);
    sgAnimeSetPlayData(anm, sfFileArcGetAddress(ARC(FILE_SB12, 6)));
    sgAnimeSetPlaySpeedRatio(anm, 2.0f);
}

// PC 0x004ed830
void Sb12WallExec(sfObj *obj)
{
    sgAnime *anm;
    if (!obj) return;
    anm = sfCharacterAnime(&((Sb12WallWork *)obj->work_pt0)->chara);
    if (StageInfoIsLatterHalf()) sgAnimeProcess(anm);
}

void Sb12WallDestruct(sfObj *obj)
{
    if (!obj) return;
    sfCharacterDestruct(&((Sb12WallWork *)obj->work_pt0)->chara);
}

// PC 0x004ed860
void Sb12WallDraw(sfObj *obj)
{
    if (!obj) return;
    sfCharacterDraw(&((Sb12WallWork *)obj->work_pt0)->chara);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
