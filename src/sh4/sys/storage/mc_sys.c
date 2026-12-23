/* sh4/sys/storage/mc_sys.c: reading and writing saved games. On the PS2 this file runs the memory cards, step by step, in 47 functions;
   on the PC only the jobs are left, and a step makes at most one call of the PC's own save file code (src/pc/save_data.cpp). */
#define NO_PC_FLOATS                    /* see sh4.h: of sd.c, sd_load.c, sd_trg.c and this file only three have the numbers. That it is this one is a guess */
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

static int option_flag;
static McWork mc_work;

// PC 0x0056f100
void sfNMcSetDecide(int port, int d) { mc_work.stat[port].decided = d; }
// PC 0x0056f120
void sfNMcSetFileExist(int port) { mc_work.stat[0].exist = 1; }
// PC 0x0056f130
int sfNMcGetOptionFlag(void) { return option_flag; }
// PC 0x0056f140
void sfNMcSetOptionFlag(int val) { option_flag = val; }

/* The linker made these three one with the other empty functions (0x401000). */
void sfNMcDebugClusterCheck(void) {}
void sfNMcDebugErrorCheck(void) {}
void sfMcInit(void) {}

// PC 0x0056f150
int sfMcCheckCommon(int port, int fn)
{
    int rtv;
    CommonSaveData *ptr;

    if (!fn) mc_work.step = 0;
    rtv = 1;
    switch (mc_work.step) {
    case 0:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) {
            mc_work.step++;
        } else {
            rtv = -1;
            ptr = GetCommonSaveDataAddress(0);
            McSetCursor(port, ptr->file_cursor, ptr->file_start);
        }
        break;
    case 1:
        ptr = GetCommonSaveDataAddress(0);
        if (saveRead(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData)) == 1) {
            DecodeCommonSaveData(0);
            mc_work.step++;
        } else {
            rtv = -2;
            ptr = GetCommonSaveDataAddress(0);
            McSetCursor(port, ptr->file_cursor, ptr->file_start);
        }
        break;
    case 2:
        ptr = GetCommonSaveDataAddress(0);
        McSetCursor(port, ptr->file_cursor, ptr->file_start);
        rtv = 0;
        break;
    }
    return rtv;
}

// PC 0x0056f220
int sfMcLoad(int port, int fn, int file_no)
{
    int rtv;

    if (!fn) mc_work.step = 0;
    rtv = 1;
    switch (mc_work.step) {
    case 0:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) mc_work.step++;
        else rtv = -1;
        break;
    case 1:
        if (saveRead(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1) {
            DecodeSaveData();
            rtv = 0;
        } else {
            rtv = -2;
        }
        break;
    }
    return rtv;
}

// PC 0x0056f2a0
int sfMcSaveCreate(int port, int fn, int file_no)
{
    int rtv;

    if (!fn) mc_work.step = 0;
    rtv = 1;
    switch (mc_work.step) {
    case 0:
        if (xbSaveCheckDrive(SAVE_DRIVE) == 1) mc_work.step++;
        else rtv = -1;
        break;
    case 1:
        MakeSaveData();
        Make2ndCommonSaveData(0, file_no);
        EncodeCommonSaveData(0);
        saveWrite(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData));
        mc_work.step++;
        break;
    case 2:
        EncodeSaveData();
        if (saveWrite(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1) mc_work.step++;
        else rtv = -2;
        break;
    case 3:
        rtv = xbSaveVerify() == 1 ? 0 : -3;
        break;
    }
    return rtv;
}

// PC 0x0056f370
int sfMcSaveOverwrite(int port, int fn, int file_no)
{
    int rtv;

    if (!fn) mc_work.step = 0;
    rtv = 1;
    switch (mc_work.step) {
    case 0:
        if (xbSaveOpen(SAVE_DRIVE, 0) == 1) mc_work.step++;
        else rtv = -1;
        break;
    case 1:
        mc_work.step = 2;
        break;
    case 2:
        MakeSaveData();
        Make2ndCommonSaveData(0, file_no);
        EncodeCommonSaveData(0);
        saveWrite(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData));
        mc_work.step++;
        break;
    case 3:
        EncodeSaveData();
        rtv = saveWrite(SAVE_KIND_GAME, file_no, GetCodedSaveDataAddress(), SAVE_DATA_SIZE) == 1 ? 0 : -2;
        break;
    }
    return rtv;
}

// PC 0x0056f440
int sfMcDel(int port, int fn, int file_no)
{
    int rtv;

    if (!fn) mc_work.step = 0;
    rtv = 1;
    switch (mc_work.step) {
    case 0:
        mc_work.step = 1;
        break;
    case 1:
        Make2ndCommonSaveData(port, file_no);
        Del2ndCommonSaveData(port, file_no);
        EncodeCommonSaveData(0);
        saveWrite(SAVE_KIND_SYSTEM, 0, GetCodedCommonSaveDataAddress(), sizeof(CommonSaveData));
        mc_work.step++;
        break;
    case 2:
        rtv = saveDelete(SAVE_KIND_GAME, file_no) == 1 ? 0 : -2;
        break;
    }
    return rtv;
}
