/* sh4/sys/storage/mc_sys.c: reading and writing saved games. On the PS2 this file runs the memory cards, step by step, in 47 functions;
   on the Xbox, as on the PC, only the jobs are left, and a step makes a call or two of the Xbox's own code for its saved game
   (pc/save_file.cpp; xbox_save.h says how the saved game lies on the disk). */
#define NO_PC_FLOATS                    /* see sh4.h: of sd.c, sd_heap.c, sd_load.c, sd_trg.c and mc_sys.c the Xbox program has the three
                                           numbers for 2 only. Which ones cannot be told from the program; that this one lacks them is a guess */
#include "sys_storage_mc.h"

typedef struct {                                /* 0x28 bytes: a memory card */
    int type;                                   /* 00 */
    int free;                                   /* 04 */
    int format;                                 /* 08 */
    int btype;                                  /* 0c */
    int bfree;                                  /* 10 */
    int bformat;                                /* 14 */
    int exist;                                  /* 18 there is a save file */
    int broken;                                 /* 1c */
    int decided;                                /* 20 */
    int old_result;                             /* 24 */
} McStat;
typedef struct {
    int step;                                   /* 00 */
    int step_s;                                 /* 04 */
    int fd;                                     /* 08 */
    int result;                                 /* 0c */
    int error;                                  /* 10 */
    int retry;                                  /* 14 */
    int f_retry;                                /* 18 */
    int idol_step;                              /* 1c */
    int idol_timer;                             /* 20 */
    McStat stat[2];                             /* 24 */
} McWork;

/* McWork.step; each job counts its own steps */
#define MC_CHECK_STEP_OPEN       0      /* sfMcCheckCommon */
#define MC_CHECK_STEP_READ       1
#define MC_CHECK_STEP_CURSOR     2      /* puts the list's cursor where it was when a game was last saved or deleted */
#define MC_LOAD_STEP_OPEN        0      /* sfMcLoad */
#define MC_LOAD_STEP_READ        1
#define MC_CREATE_STEP_OPEN      0      /* sfMcSaveCreate */
#define MC_CREATE_STEP_SYSTEM    1      /* writes the system data, with the new game in its list */
#define MC_CREATE_STEP_GAME      2      /* writes the saved game */
#define MC_CREATE_STEP_PICTURE   3      /* writes the picture that the Xbox's own menu shows */
#define MC_OVERWRITE_STEP_OPEN   0      /* sfMcSaveOverwrite */
#define MC_OVERWRITE_STEP_NEXT   1      /* does nothing */
#define MC_OVERWRITE_STEP_SYSTEM 2
#define MC_OVERWRITE_STEP_DELETE 3      /* deletes the old saved game; not on the PC */
#define MC_OVERWRITE_STEP_GAME   4
#define MC_DEL_STEP_NEXT         0      /* sfMcDel; does nothing */
#define MC_DEL_STEP_SYSTEM       1      /* takes the game out of the list and writes the system data */
#define MC_DEL_STEP_GAME         2      /* deletes the saved game */

static int option_flag;
static McWork mc_work;

// XBOX 0x0016b100 PC 0x0056f100
void sfNMcSetDecide(int port, int d) { mc_work.stat[port].decided = d; }
// XBOX 0x0016b120 PC 0x0056f120
void sfNMcSetFileExist(int port) { mc_work.stat[0].exist = 1; }
// XBOX 0x0016b130 PC 0x0056f130
int sfNMcGetOptionFlag(void) { return option_flag; }
// XBOX 0x0016b140 PC 0x0056f140
void sfNMcSetOptionFlag(int val) { option_flag = val; }

/* Writes the system data: codes them, deletes their file and writes it again. Only the Xbox has this function; the name is ours. */
// XBOX 0x0016b150
static void WriteCommonSaveData(void)
{
    EncodeCommonSaveData(0);
    saveDelete(SAVE_KIND_SYSTEM, -1);
    saveWrite(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData));
}

/* The linker made these three one with the other empty functions (0x172250). */
void sfNMcDebugClusterCheck(void) {}
void sfNMcDebugErrorCheck(void) {}
void sfMcInit(void) {}

// XBOX 0x0016b180 PC 0x0056f150
int sfMcCheckCommon(int port, int fn)
{
    int rtv;
    CommonSaveData *ptr;

    if (fn == MC_JOB_START) mc_work.step = MC_CHECK_STEP_OPEN;
    rtv = MC_JOB_BUSY;
    switch (mc_work.step) {
    case MC_CHECK_STEP_OPEN:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) {
            mc_work.step++;
        } else {
            rtv = MC_JOB_NOT_OPEN;
            ptr = GetCommonSaveDataAddress(0);
            McSetCursor(port, ptr->file_cursor, ptr->file_start);
        }
        break;
    case MC_CHECK_STEP_READ:
        ptr = GetCommonSaveDataAddress(0);
        if (saveRead(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData)) == 1) {
            DecodeCommonSaveData(0);
            mc_work.step++;
        } else {
            rtv = MC_JOB_FAILED;
            ptr = GetCommonSaveDataAddress(0);
            McSetCursor(port, ptr->file_cursor, ptr->file_start);
        }
        break;
    case MC_CHECK_STEP_CURSOR:
        ptr = GetCommonSaveDataAddress(0);
        McSetCursor(port, ptr->file_cursor, ptr->file_start);
        rtv = MC_JOB_DONE;
        break;
    }
    return rtv;
}

// XBOX 0x0016b250 PC 0x0056f220
int sfMcLoad(int port, int fn, int file_no)
{
    int rtv;

    if (fn == MC_JOB_START) mc_work.step = MC_LOAD_STEP_OPEN;
    rtv = MC_JOB_BUSY;
    switch (mc_work.step) {
    case MC_LOAD_STEP_OPEN:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) mc_work.step++;
        else rtv = MC_JOB_NOT_OPEN;
        break;
    case MC_LOAD_STEP_READ:
        if (saveRead(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1) {
            DecodeSaveData();
            rtv = MC_JOB_DONE;
        } else {
            rtv = MC_JOB_FAILED;
        }
        break;
    }
    return rtv;
}

// XBOX 0x0016b2d0 PC 0x0056f2a0
int sfMcSaveCreate(int port, int fn, int file_no)
{
    int rtv;

    if (fn == MC_JOB_START) mc_work.step = MC_CREATE_STEP_OPEN;
    rtv = MC_JOB_BUSY;
    switch (mc_work.step) {
    case MC_CREATE_STEP_OPEN:
        if (xbSaveCreate(SAVE_DRIVE) == 1) mc_work.step++;
        else rtv = MC_JOB_NOT_OPEN;
        break;
    case MC_CREATE_STEP_SYSTEM:
        MakeSaveData();
        Make2ndCommonSaveData(0, file_no);
        WriteCommonSaveData();
        mc_work.step++;
        break;
    case MC_CREATE_STEP_GAME:
        EncodeSaveData();
        if (saveWrite(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1) mc_work.step++;
        else rtv = MC_JOB_FAILED;
        break;
    case MC_CREATE_STEP_PICTURE:
        rtv = xbSaveWriteImage() == 1 ? MC_JOB_DONE : MC_JOB_NO_PICTURE;
        break;
    }
    return rtv;
}

/* Unlike the PC version, the Xbox deletes the saved game's file before it writes it again (MC_OVERWRITE_STEP_DELETE). */
// XBOX 0x0016b390 PC 0x0056f370
int sfMcSaveOverwrite(int port, int fn, int file_no)
{
    int rtv;

    if (fn == MC_JOB_START) mc_work.step = MC_OVERWRITE_STEP_OPEN;
    rtv = MC_JOB_BUSY;
    switch (mc_work.step) {
    case MC_OVERWRITE_STEP_OPEN:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) mc_work.step++;
        else rtv = MC_JOB_NOT_OPEN;
        break;
    case MC_OVERWRITE_STEP_NEXT:
        mc_work.step = MC_OVERWRITE_STEP_SYSTEM;
        break;
    case MC_OVERWRITE_STEP_SYSTEM:
        MakeSaveData();
        Make2ndCommonSaveData(0, file_no);
        WriteCommonSaveData();
        mc_work.step++;
        break;
    case MC_OVERWRITE_STEP_DELETE:
        if (saveDelete(SAVE_KIND_GAME, file_no) != 1) {
            rtv = MC_JOB_FAILED;
            break;
        }
        mc_work.step++;
        /* fall through */
    case MC_OVERWRITE_STEP_GAME:
        EncodeSaveData();
        rtv = saveWrite(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1 ? MC_JOB_DONE : MC_JOB_FAILED;
        break;
    }
    return rtv;
}

// XBOX 0x0016b470 PC 0x0056f440
int sfMcDel(int port, int fn, int file_no)
{
    int rtv;

    if (fn == MC_JOB_START) mc_work.step = MC_DEL_STEP_NEXT;
    rtv = MC_JOB_BUSY;
    switch (mc_work.step) {
    case MC_DEL_STEP_NEXT:
        mc_work.step = MC_DEL_STEP_SYSTEM;
        break;
    case MC_DEL_STEP_SYSTEM:
        Make2ndCommonSaveData(port, file_no);
        Del2ndCommonSaveData(port, file_no);
        WriteCommonSaveData();
        mc_work.step++;
        break;
    case MC_DEL_STEP_GAME:
        rtv = saveDelete(SAVE_KIND_GAME, file_no) == 1 ? MC_JOB_DONE : MC_JOB_FAILED;
        break;
    }
    return rtv;
}

/* Sends the player to the Xbox's own menu to make room for `blocks` blocks. Returns 0 if that could not be started; if it could, the game ends
   here. In the PC source it is a stand-in in pc/ps2_sys.c that returns 1. That it belongs to this file is seen in save_main.c, the next one:
   its functions call this place, and in one file with them the compiler would have put its one call there instead. */
// XBOX 0x0016b510 PC 0x004d27b0
int xbSaveMakeRoom(int blocks) { return xbSaveLeaveToFreeBlocks(blocks); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
