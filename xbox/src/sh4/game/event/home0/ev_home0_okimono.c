/* sh4/game/event/home0/ev_home0_okimono.c: the telephone of scene 14, flat 202 ("okimono": thing that stands there). While it rings it
   flickers: every fourth frame it is not drawn. The ringing itself is in game_home.c. */
#include "ev_home0.h"
#include "sf_geometry.h"

// XBOX 0x000e5870 PC 0x004e2830
void ie14_tel_init(sfObj *obj)
{
    sfCharacter *chara;
    GameObjFigureData *fig;
    sgVec4 pos;

    chara = (sfCharacter *)sfObjWorkAllocateAlign16(obj, sizeof(sfCharacter));
    obj->work_pt0 = (sfWork *)chara;
    if (chara) {
        fig = GameObjGetWorkFigure(obj);
        sfCharacterConstruct(chara, sfFileArcGetAddress(ARC(FILE_IE14, 6)), sfFileArcGetAddress(ARC(FILE_IE14, 5)));
        if (fig) {
            pos[0] = fig->x;
            pos[1] = fig->y;
            pos[2] = fig->z;
            pos[3] = 0.0f;
            sfCharacterSetTrans(chara, pos);
        }
    }
    obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(sfWork));      /* counts the frames */
    if (obj->work_pt1) obj->work_pt1->si = 0;
}

// XBOX 0x000e5920 PC 0x004e28e0
void ie14_tel_exec(sfObj *obj)
{
    sfWork *wk = obj->work_pt1;
    if (wk) wk->si++;
}

// XBOX 0x000e5940 PC 0x004e2900
void ie14_tel_draw(sfObj *obj)
{
    sfCharacter *chara;
    if (EVENT_FLAG_CHECK(EVENT_FLAT202_RINGS) && !EVENT_FLAG_CHECK(EVENT_FLAT202_ANSWERED) && obj->work_pt1 && obj->work_pt1->si % 4 == 0) return;
    chara = (sfCharacter *)obj->work_pt0;
    if (chara) sfCharacterDraw(chara);
}

// XBOX 0x000f05c0 PC 0x004e2940
void ie14_tel_end(sfObj *obj)
{
    sfCharacter *chara;
    chara = (sfCharacter *)obj->work_pt0;
    if (chara) sfCharacterDestruct(chara);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
