/* sh4/sys/sound/sd/sd_trg.c: sound effects ("triggers"). This file only keeps the slots; the PC's sound engine does the work (src/pc/sound).

   no      the effect's number. If its thousands are odd (51300), it is a loop and goes on until it is stopped.
   ctl_id  the slot a sounding effect got, 1 to 47. With slot 0 a function means all effects of that number. The engine frees the slot when the
           effect is over (sdTrgInitCtl).
   id      the bank ("vab"); for the sdTrgPlay... functions 15 means the bank the effect belongs to. Where a slot or a number is given, it is not
           used. */
#include "sys_sound_sd.h"

#define TRG_SLOTS 48                            /* the first is never used */

/* commands to the PS2's sound processor; the names stand in the error texts. | the bank */
#define MSD_VAB_SET_HD 0x5a050000
#define MSD_VAB_SET_BD 0x5b050000
#define MSD_VAB_RESET  0x5c050000
#define MSD_TRG_SET    0x6a050000
#define MSD_TRG_RESET  0x6c050000

static SD_TRG_CTL vsdTrgCtl[TRG_SLOTS];

static int sdTrgSearchCtlId(void);

/* frees a slot */
// PC 0x0056ed10
void sdTrgInitCtl(int id)
{
    vsdTrgCtl[id].status = 0;
    vsdTrgCtl[id].reserve = 0;
    vsdTrgCtl[id].no = -1;
}

/* Starts an effect; vol and pan 0..127, PAN_MIDDLE is the middle. Returns its slot, 0 if it could not be played, -1 if no slot is free. bend and
   overwrite are not used by the PC's engine. */
// PC 0x0056eea0
int sdTrgPlay(int id, int no, int vol, int pan, int bend, int overwrite)
{
    int tmp;
    int loop = no / 1000 % 2;
    int ctl_id = sdTrgSearchCtlId();

    if (ctl_id < 0) {
        sfPrintfEXT("!!! sdTrgPlay:sdTrgSearchCtlId Error !!!\n\0U");           /* MATCH: the U behind the end */
        return -1;
    }
    tmp = pcTrgPlay(no, id, ctl_id, vol, pan, bend, loop, overwrite);
    if (tmp == PLAY_NEW) {
        vsdTrgCtl[ctl_id].no = no;
        vsdTrgCtl[ctl_id].reserve = 1;
        return ctl_id;
    }
    return tmp == PLAY_FAILED ? 0 : tmp;
}

/* the same for an effect at a place, if there is no 3D sound: with reverb if cpu_class is above 1, which it never is in the GOG build */
// PC 0x0056ef60
int sdTrgPlayPan(int id, int no, int vol, int pan, int bend, int overwrite)
{
    int tmp;
    int loop = no / 1000 % 2;
    int ctl_id = sdTrgSearchCtlId();

    if (ctl_id < 0) return -1;
    tmp = pcTrgPlayPan(no, id, ctl_id, vol, pan, bend, loop, overwrite);
    if (tmp == PLAY_NEW) {
        vsdTrgCtl[ctl_id].no = no;
        vsdTrgCtl[ctl_id].reserve = 1;
        return ctl_id;
    }
    return tmp == PLAY_FAILED ? 0 : tmp;
}

/* the same with 3D sound; pos in the game's units */
// PC 0x0056f010
int sdTrgPlayPos(int id, int no, int vol, float *pos, int bend, int overwrite)
{
    int tmp;
    PcVec3 p;
    int loop = no / 1000 % 2;
    int ctl_id = sdTrgSearchCtlId();

    if (ctl_id < 0) return -1;
    p.x = pos[0]; p.y = pos[1]; p.z = pos[2];
    tmp = pcTrgPlayPos(no, id, ctl_id, vol, p, bend, loop, overwrite);
    if (tmp == PLAY_NEW) {
        vsdTrgCtl[ctl_id].no = no;
        vsdTrgCtl[ctl_id].reserve = 1;
        return ctl_id;
    }
    return tmp == PLAY_FAILED ? 0 : tmp;
}

// PC 0x0056ed30
int sdTrgStop(int id, int no, int ctl_id)
{
    if (ctl_id == 0 || vsdTrgCtl[ctl_id].no == no) pcTrgStop(id, no, ctl_id);
    return 0;
}

/* all effects of a bank; bank 1 is the stage's sequence */
// PC 0x0056ed60
int sdTrgStopVab(int id)
{
    pcTrgStopVab(id);
    return 0;
}

/* only those that are loops */
// PC 0x0056ed70
int sdTrgStopLoop(int id)
{
    pcTrgStopLoop(id);
    return 0;
}

// PC 0x0056ed80
int sdTrgStopLoopAll(void)
{
    pcTrgStopLoopAll();
    return 0;
}

// PC 0x0056ed90
int sdTrgStopAll(void)
{
    pcTrgStopAll();
    return 0;
}

// PC 0x0056eda0
int sdTrgSetVol(int id, int no, int ctl_id, int vol, int pan)
{
    if (ctl_id == 0 || vsdTrgCtl[ctl_id].no == no) pcTrgSetVol(id, no, ctl_id, vol, pan);
    return 0;
}

// PC 0x0056ede0
int sdTrgSetVolPos(int id, int no, int ctl_id, int vol, float *pos)
{
    PcVec3 p;

    p.x = pos[0]; p.y = pos[1]; p.z = pos[2];
    if (ctl_id == 0 || vsdTrgCtl[ctl_id].no == no) pcTrgSetVolPos(id, no, ctl_id, vol, p);
    return 0;
}

// PC 0x0056ee50
int sdTrgSetVolVab(int id, int vol)
{
    pcTrgSetVolVab(id, vol);
    return 0;
}

/* The volume of one channel of a sequence. pan is not used. */
// PC 0x0056ee70
int sdTrgSetMidiVol(int id, int no, int ctl_id, int chan, int vol, int pan)
{
    pcTrgSetMidiVol(id, no, ctl_id, chan, vol);
    return 0;
}

static int sdTrgSearchCtlId(void)
{
    int i;

    for (i = 0; i != TRG_SLOTS - 1; i++)
        if (vsdTrgCtl[i + 1].status == 0 && vsdTrgCtl[i + 1].reserve == 0) return i + 1;
    return -1;
}

/* ---------------------------------------------------------------- the PS2's banks. Not in the PC program: only sdLoadExec (sd_load.c) calls
   the first two and the last, and that is not in it either; nobody calls sdTrgGetDataStatus (docs/evidence.md) */

/* where a bank's three parts lie. ORDER, STAND-IN: the two numbers as int */
typedef struct { char *hd_addr; char *bd_addr; char *td_addr; } SD_TRG_DATA;
static SD_TRG_DATA vsdTrgData[15];
static int vsdTrgTriggerStatus;                 /* a bit for each bank: its effects are known. Nothing sets these two here */
static int vsdTrgVabStatus;                     /* the same: its sounds are loaded */

/* type: the part, LOAD_PART_... */

int sdTrgSetData(int type, int id, char *addr, u32 size)
{
    switch (type) {
    case LOAD_PART_HD:
        if (sdEntryOperate(MSD_VAB_SET_HD | id, (int)addr, 0, 0)) {
            sfPrintfEXT("!!! sdTrgSetData:sdEntryOperate Error(MSD_VAB_SET_HD) !!!\n");
            return -1;
        }
        vsdTrgData[id].hd_addr = addr;
        break;
    case LOAD_PART_BD:
        if (sdEntryOperate(MSD_VAB_SET_BD | id, (int)addr, size, 0)) {
            sfPrintfEXT("!!! sdTrgSetData:sdEntryOperate Error(MSD_VAB_SET_BD) !!!\n");
            return -1;
        }
        vsdTrgData[id].bd_addr = addr;
        break;
    case LOAD_PART_TD:
        if (sdEntryOperate(MSD_TRG_SET | id, (int)addr, 0, 0)) {
            sfPrintfEXT("!!! sdTrgSetData:sdEntryOperate Error(MSD_TRG_SET) !!!\n");
            return -1;
        }
        vsdTrgData[id].td_addr = addr;
        break;
    case 3:                                     /* sdLoadExec knows no fourth part */
        break;
    }
    return 0;
}

int sdTrgResetData(int id)
{
    if (sdEntryOperate(MSD_VAB_RESET | id, 0, 0, 0)) {
        sfPrintfEXT("!!! sdTrgResetData:sdEntryOperate Error(MSD_VAB_RESET) !!!\n");
        return -1;
    }
    if (sdEntryOperate(MSD_TRG_RESET | id, 0, 0, 0)) {
        sfPrintfEXT("!!! sdTrgResetData:sdEntryOperate Error(MSD_TRG_RESET) !!!\n");
        return -1;
    }
    sdHeapFree(vsdTrgData[id].td_addr);
    vsdTrgData[id].td_addr = 0;
    sdHeapFree(vsdTrgData[id].hd_addr);
    vsdTrgData[id].hd_addr = 0;
    return 0;
}

int sdTrgGetDataStatus(int id) { return (vsdTrgVabStatus & (1 << id)) && (vsdTrgTriggerStatus & (1 << id)); }
int sdTrgGetVabStatus(int id) { return (vsdTrgVabStatus & (1 << id)) != 0; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
