/* sh4/game/gamemain/demo/demo_event.c: finds what else happens in a demo and does it. */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2e09d0, without the three numbers of sh4.h in front of them */
#include "game_demo.h"

DemoEventTable *demo_event[] = {
    &demo_event_sb001, &demo_event_sb002, &demo_event_sb004, &demo_event_sb006, &demo_event_sb007, &demo_event_fr009, &demo_event_mz010,
    &demo_event_mz011, &demo_event_fr012, &demo_event_mz013, &demo_event_mz014, &demo_event_mz015, &demo_event_mz016, &demo_event_fr017,
    &demo_event_fr018, &demo_event_ie019, &demo_event_ie021, &demo_event_cm022, &demo_event_cm023, &demo_event_cm024, &demo_event_cm025,
    &demo_event_cm026, &demo_event_mz030, &demo_event_mz033, &demo_event_bd034, &demo_event_bd036, &demo_event_bd037, &demo_event_hs038,
    &demo_event_bd039, &demo_event_hs040, &demo_event_rl045, &demo_event_rl046, &demo_event_rl047, &demo_event_rl048, &demo_event_rl049,
    &demo_event_rl050, &demo_event_rl054, &demo_event_rl055, &demo_event_rl056, &demo_event_rl057, &demo_event_rl058, &demo_event_rl059,
    &demo_event_rl061, &demo_event_rl062, &demo_event_rl063, &demo_event_rl064, &demo_event_cm065, &demo_event_rl066, &demo_event_mz067,
    &demo_event_ls069, &demo_event_ls070, &demo_event_ep071, &demo_event_rl074, &demo_event_rl075, &demo_event_rl079, &demo_event_rl087,
    &demo_event_mz088, &demo_event_rl101, &demo_event_rl102, &demo_event_rl103, &demo_event_rl104, &demo_event_rl105, &demo_event_rl106,
    &demo_event_rl107, &demo_event_rl108, &demo_event_rl109, &demo_event_rl110, &demo_event_rl111, &demo_event_rl112, &demo_event_rl113,
    &demo_event_rl114, &demo_event_rl115, &demo_event_rl116, &demo_event_rl117, &demo_event_rl118, &demo_event_rl119, &demo_event_rl120,
    &demo_event_rl121, &demo_event_rl122, &demo_event_rl123, &demo_event_rl124, &demo_event_rl125, &demo_event_rl126, &demo_event_rl127,
    &demo_event_rl128, &demo_event_rl129, &demo_event_rl130, &demo_event_rl131, &demo_event_rl132, &demo_event_rl133, &demo_event_rl134,
    &demo_event_rl135, &demo_event_rl136, &demo_event_rl137, &demo_event_rl138, &demo_event_rl139, &demo_event_rl140, &demo_event_rl141,
    &demo_event_rl142, &demo_event_rl143, &demo_event_rl144, &demo_event_rl145, &demo_event_rl146, &demo_event_rl147, &demo_event_rl148,
    &demo_event_rl149, &demo_event_rl150, &demo_event_rl060, 0
};

// XBOX 0x001085a0 PC 0x00506fd0
void DemoEventInit(int demo_id)
{
    int i;
    sfObj *obj;

    obj = DemoGetEventOBj();
    for (i = 0; demo_event[i]; i++) {
        if (demo_event[i]->demo_id == demo_id) {
            if (demo_event[i]->init) demo_event[i]->init(obj);
            return;
        }
    }
}

// XBOX 0x001085e0 PC 0x00507010
void DemoEventExec(int demo_id)
{
    int i;
    float current_time;
    float old_time;
    sfObj *obj;

    obj = DemoGetEventOBj();
    current_time = DemoGetCurrentTime();
    old_time = DemoGetOldTime();
    if (old_time == current_time) return;
    for (i = 0; demo_event[i]; i++) {
        if (demo_event[i]->demo_id == demo_id) {
            if (demo_event[i]->exec) demo_event[i]->exec(obj);
            return;
        }
    }
}

// XBOX 0x00108640 PC 0x00507070
void DemoEventEnd(int demo_id)
{
    int i;
    sfObj *obj;

    obj = DemoGetEventOBj();
    for (i = 0; demo_event[i]; i++) {
        if (demo_event[i]->demo_id == demo_id) {
            if (demo_event[i]->end) demo_event[i]->end(obj);
            return;
        }
    }
}

// XBOX 0x00108680 PC 0x005070b0
void DemoEventDraw(int demo_id)
{
    int i;
    sfObj *obj;

    obj = DemoGetEventOBj();
    for (i = 0; demo_event[i]; i++) {
        if (demo_event[i]->demo_id == demo_id) {
            if (demo_event[i]->draw) demo_event[i]->draw(obj);
            return;
        }
    }
}

/* A demo at double speed (DemoSetPlayHighSpeed) passes over every second frame. So this does not ask for the very frame: something is due if it
   lies after the last frame's time and not after the present one. */
// XBOX 0x001086c0 PC 0x005070f0
int DemoEventJustTime(int time)
{
    float current_time;
    float old_time;

    if (!DemoPlayFlag()) return 0;
    current_time = DemoGetCurrentTime();
    old_time = DemoGetOldTime();
    if (old_time < (float)time && (float)time <= current_time) return 1;
    return 0;
}

// XBOX 0x00108710 PC 0x00507140
int DemoEventDuringTime(int start_time, int end_time)
{
    float current_time;
    float old_time;

    if (!DemoPlayFlag()) return 0;
    current_time = DemoGetCurrentTime();
    old_time = DemoGetOldTime();
    if ((float)end_time > old_time && (float)start_time <= current_time) return 1;
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
