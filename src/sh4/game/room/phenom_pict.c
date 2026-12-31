/* sh4/game/room/phenom_pict.c: the haunted picture of the bedroom: it grows clearer and paler on the wall again and again, with a sound each time it
   begins to grow clearer. While the phenomenon is strong the picture is never quite gone. */
#include "game_room.h"
#include "pc_d3d.h"
#include "sg_terender.h"
#include "sys_storage_files.h"
#include <d3d8.h>

#define SE_PICT 0xc360
/* the steps after PHENOM_STEP_BEGIN. PICT_STEP_START is in PhenomPictMain, as the beginning; the other two are in PhenomPictDraw */
#define PICT_STEP_START         1
#define PICT_STEP_CLEARER       2
#define PICT_STEP_PALER         3

// PC 0x00549910
static void PhenomPictDraw(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    sfCharacter *chara = &ppptr->chara;
    int level = pptr->level;
    int alpha;

    if (pptr->stat == PHENOM_STAT_ON) {
        /* how solid it is, up to 128: by its strength, and up to 64 more in turn. The timer moves in one frame of four, at random */
        alpha = level * 128 / 10000 - 32;
        if (obj->step == PICT_STEP_CLEARER) {
            if ((sgMathRandI() & 3) < 1) ppptr->timer++;
            alpha += ppptr->timer;
            if (ppptr->timer >= 64) obj->step++;
        } else if (obj->step == PICT_STEP_PALER) {
            if ((sgMathRandI() & 3) < 1) ppptr->timer--;
            alpha += ppptr->timer;
            if (ppptr->timer <= 0) {
                PhenomCallNormalSound(SE_PICT, ppptr->pos0);
                obj->step--;
            }
        }
        if (alpha > 128) alpha = 128;
        else if (alpha < 0) alpha = 0;

        pcSetFadeColor(alpha, PIXEL_SHADER_FADE_TEXTURE);
        sgTERenderStateSetGS_ALPHA((unsigned __int64)alpha << 32 | ALPHA_MIX_FIX);
        sgTERenderStateSetGS_TEST(TEST_NEAR);
        sfCharacterDraw(chara);
        sgTERenderStateResetGS_ALPHA();
        sgTERenderStateResetGS_TEST();
        shaderSetPixel(PIXEL_SHADER_NONE);
    }
    if (IsPhenomDebugMode()) PhenomDebugDrawFunc(obj);
}

// PC 0x00549a70
static void PhenomPictMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:
            if (ppptr->timer++ >= 4) obj->step++;
            break;
        case PICT_STEP_START:
            PhenomCallNormalSound(SE_PICT, ppptr->pos0);
            ppptr->timer = 0;
            obj->step++;
            break;
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        break;
    }
}

// PC 0x00549af0
void PhenomPictInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomPictMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, PhenomNullPos);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomPictDraw);
    PhenomMdlTexSet(optr, &ppptr->chara, PHENOM_FILE2(2), PHENOM_FILE2(0), ppptr->pos0);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
