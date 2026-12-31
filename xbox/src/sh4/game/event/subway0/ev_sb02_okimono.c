/* sh4/game/event/subway0/ev_sb02_okimono.c: two doors and a fan in scene 2. The doors are those of the toilets (scene 3);
   they are drawn closed and do not move. */
#include "ev_subway0.h"

typedef struct {                                /* a thing with a model of its own */
    sfCharacter character;                      /* 00 */
    void *local_texture;                        /* f0 */
    void *global_texture;                       /* f4 not used */
    void *model_data;                           /* f8 */
    float rot_y;                                /* fc not used */
} OkimonoWork;                                  /* 0x100 bytes */

static int models[2] = { ARC(FILE_SB02, 9), ARC(FILE_SB02, 10) };
static sgVec4 positions[2] = { { -480.18152f, -422.8528f, -1913.738f, 1.0f }, { -480.18152f, -422.8528f, -1534.3245f, 1.0f } };
static sgVec4 rotations[2] = { { 0.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f, 1.0f } };

/* obj->kind: which of the two */
#define TOILET_DOOR_STEP_BEGIN 0                /* sfObj.step: not made yet */

// XBOX 0x000f0400 PC 0x004ed610
void SB02ToiletDoor(sfObj *obj)
{
    OkimonoWork *wk;
    int type;

    if (obj->step == TOILET_DOOR_STEP_BEGIN) {
        obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(OkimonoWork));
        wk = (OkimonoWork *)obj->work_pt0;
        type = (short)obj->kind;
        wk->local_texture = sfFileArcGetAddress(ARC(FILE_SB02, 8));
        wk->model_data = sfFileArcGetAddress(models[type]);
        sfCharacterConstruct(&wk->character, wk->model_data, wk->local_texture);
        sfCharacterSetTrans(&wk->character, positions[type]);
        sfCharacterSetRot(&wk->character, rotations[type]);
        obj->step++;
    }
}

// XBOX 0x000f0490 PC 0x004ed6a0
void SB02ToiletDoorDraw(sfObj *obj)
{
    if (obj->step != TOILET_DOOR_STEP_BEGIN) sfCharacterDraw(&((OkimonoWork *)obj->work_pt0)->character);
}

// XBOX 0x000f04b0 PC 0x004ed6c0
void SB02ToiletDoorDestruct(sfObj *obj)
{
    if (obj->step != TOILET_DOOR_STEP_BEGIN) sfCharacterDestruct(&((OkimonoWork *)obj->work_pt0)->character);
}

// XBOX 0x000f04d0 PC 0x004ed6e0
void SB02FanInit(sfObj *obj)
{
    OkimonoWork *wk;
    GameObjFigureData *fig_wk;
    sgAnime *anm;

    obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(OkimonoWork));
    wk = (OkimonoWork *)obj->work_pt0;
    if (!wk) return;
    fig_wk = GameObjGetWorkFigure(obj);
    sfCharacterConstruct(&wk->character, sfFileArcGetAddress(ARC(FILE_SB02, 6)), sfFileArcGetAddress(ARC(FILE_SB02, 5)));
    anm = sfCharacterAnime(&wk->character);
    if (anm) sgAnimeSetPlayData(anm, sfFileArcGetAddress(ARC(FILE_SB02, 7)));
    if (fig_wk) {
        sgVec4 pos;
        pos[0] = fig_wk->x;
        pos[1] = fig_wk->y;
        pos[2] = fig_wk->z;
        pos[3] = 0.0f;
        sfCharacterSetTrans(&wk->character, pos);
    }
}

// XBOX 0x000f0590 PC 0x004ed790
void SB02FanExec(sfObj *obj)
{
    OkimonoWork *wk = (OkimonoWork *)obj->work_pt0;
    sgAnime *anm;
    if (!wk) return;
    anm = sfCharacterAnime(&wk->character);
    sgAnimeProcess(anm);
}

// XBOX 0x000f05c0
void SB02FanEnd(sfObj *obj)
{
    OkimonoWork *wk = (OkimonoWork *)obj->work_pt0;
    if (!wk) return;
    sfCharacterDestruct(&wk->character);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
