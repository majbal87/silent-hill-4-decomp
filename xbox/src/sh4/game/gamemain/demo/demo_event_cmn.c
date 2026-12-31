/* sh4/game/gamemain/demo/demo_event_cmn.c: what several demos share: how a stage's first and last demo begin and end, and objects that
   the demo's film does not know: they only stand there, or the demo's own functions move them. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of demo_event_bd.c and of demo_event_ep.c: the files there that have them fill the sets
                                           the program has */
#include "game_demo.h"
#include "ps2_sys.h"

static int demo_finish_noise_time;              /* frames */

// XBOX 0x0010a4c0 PC 0x00507350
void DemoEventInitStageStart() { GameFilterNoiseInit(); }
// XBOX 0x0010a4c0 PC 0x00507350
void DemoEventEndStageStart() { GameFilterNoiseInit(); }

// XBOX 0x001088c0 PC 0x00507360
void DemoEventDrawStageStart(void)
{
    int demo_flame;                             /* the developers' spelling of "frame" */

    demo_flame = (int)DemoGetCurrentTime();
    if (DemoEventDuringTime(0, 200)) {
        sceGsSyncPath(0, 0);
        sfFilterBlurBL(5, (int)(100.0f * (200 - demo_flame) / 200.0f));
        sceGsSyncPath(0, 0);
        sfFilterBlur((int)(128.0f * (200 - demo_flame) / 200.0f));
        sceGsSyncPath(0, 0);
    }
}

// XBOX 0x00108940 PC 0x005073e0
void DemoEventStageFinishSetTime(int time) { demo_finish_noise_time = time; }
// XBOX 0x0010a4c0 PC 0x00507350
void DemoEventEndStageFinish() { GameFilterNoiseInit(); }

// XBOX 0x00108950 PC 0x005073f0
void DemoEventDrawStageFinish(void)
{
    int demo_length;
    int demo_flame;
    int noise_pow;

    demo_length = (int)DemoGetDemoLength();
    demo_flame = (int)DemoGetCurrentTime();
    if (demo_flame + demo_finish_noise_time >= demo_length) {
        noise_pow = (int)(128.0f * ((float)(demo_flame + demo_finish_noise_time - demo_length) / demo_finish_noise_time));
        if (!noise_pow) noise_pow = 1;
        GameFilterNoiseSetTarget((int)(0.625f * noise_pow) + 48, noise_pow, noise_pow, 0, 0);
    }
}

/* The linker kept one copy for this and a function of demo_event_ie.c with the same instructions. */
// XBOX 0x00108f90 PC 0x00507a20
static void DemoEventDestructOkimono(sfObj *obj)
{
    sfCharacter *chara;
    chara = DemoEventGetOkimonoChara(obj);
    sfCharacterDestruct(chara);
}

// XBOX 0x001089e0 PC 0x00507480
sfObj *DemoEventSetOkimono(unsigned int mdl, unsigned int tex, unsigned int sdw, float *pos, float *rot)
{
    sfObj *model_obj;
    sfCharacter *chara;

    model_obj = sfObjAllocate();
    sfObjConstruct(model_obj, sfObjFuncDummy);
    model_obj->work->pt = sfObjWorkAllocateAlign16(model_obj, sizeof(sfCharacter));
    chara = model_obj->work->pt;
    if (mdl && tex) sfCharacterConstruct(chara, sfFileArcGetAddress(mdl), sfFileArcGetAddress(tex));
    else sfCharacterConstruct(chara, 0, 0);
    if (sdw) sfCharacterSetShadowModel(chara, sfFileArcGetAddress(sdw));
    GameObjConstruct(model_obj, GAME_OBJ_TYPE_NONE);
    sfObjSetThread(model_obj, GAME_THREAD_DEMO);
    GameObjEntryCharacter(model_obj, chara);
    sfCharacterSetTrans(chara, pos);
    sfCharacterSetRot(chara, rot);
    GameObjSetDestructor(model_obj, DemoEventDestructOkimono);
    return model_obj;
}

// XBOX 0x001089d0 PC 0x00507470
sfCharacter *DemoEventGetOkimonoChara(sfObj *obj) { return obj->work->pt; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
