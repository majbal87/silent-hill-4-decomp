/* sh4/sys/sound/adx_file.c: three things that the PS2 version did with CRI's ADX library.

   - Stream...: a voice or the sound of a demo (cut scene) that has to begin at the right moment. StreamReady gets it ready, StreamPlay lets it begin.
     There is one at a time; it takes one of the two music tracks (seqAdxMan.track, sf_sound.c).
   - adxDemoFile...: the "film" of a demo, that is, how its camera, lights and characters move, read piece by piece while it plays (game_demo.c).
   - adxFile...: files are read here in the background. adxFileReadWithCallback puts an order into a list of 32 (read_work), and
     adxFileReadExecute, called once a frame by the main loop, sees whether the reading under way is over and begins the next one.
     adxFileReadWaitAll asks or waits until nothing is left. One file is read at a time.

   The PC reads with Windows' own functions: overlapped (ReadFile returns at once, the data come later) on Windows NT and its successors, with
   a thread of its own on Windows 95 and 98, which cannot do that with files. */
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include "sys_sound.h"
#include "sys_sound_index.h"
#include "pc_settings.h"
#include "ps2_sys.h"

#define READ_TASKS 32
#define SECTOR_SIZE 2048
#define TO_SECTORS(size) (((size) + 2047) / 2048 * 2048)        /* rounded up to whole sectors */

/* how the reading under way stands: adx_thread_read.stat, and the local `stat` of adxFileReadExecute */
#define READ_NONE    0
#define READ_ORDERED 1                          /* only with the thread: its work begins */
#define READ_DONE    2
#define READ_FAILED  3

typedef struct {                                /* an order, 0x214 bytes */
    int use;                                    /* 000 */
    void *addr;                                 /* 004 where the data go; there must be room for whole sectors */
    int size;                                   /* 008 0: the whole file (not with the thread) */
    int offset;                                 /* 00c where in the file, in bytes; the PS2 prototype has it in sectors (sect) */
    char name[512];                             /* 010 */
    void (*func)(void *, int);                  /* 210 called with addr and size when the data are there, or 0 */
} ReadTask;

typedef struct {
    int reading;                                /* 0000 1: there are orders in the list */
    ReadTask task[READ_TASKS];                  /* 0004 */
    HANDLE file;                                /* 4284 the file that is being read; 0: none */
    OVERLAPPED overlapped;                      /* 4288 */
    int current_task;                           /* 429c */
} ReadWork;
static ReadWork read_work;

/* files stay open; places in open_file */
#define OPEN_BGM   0                            /* bgm.sh4 */
#define OPEN_SE    1                            /* se.sh4 */
#define OPEN_OTHER 2                            /* the last other one */
typedef struct { char name[220]; HANDLE file; } FileHandle;
static FileHandle open_file[3];

/* What the thread is to read. ORDER, and MATCH for `volatile`: the thread waits for stat to change. */
static struct {
    char name[128];
    int offset;
    int size;
    void *addr;
    volatile int stat;                          /* READ_... */
} adx_thread_read;
static u8 use_thread = 0;                       /* 1: Windows 95 or 98 */
static DWORD thread_id = 0;
HANDLE read_thread;
static int last_task = 0;                       /* set, but never read */

/* the film of the demo. ORDER */
static int demo_use;                            /* 1: a file is open */
static struct {
    char name[128];                             /* the packed file */
    int id;                                     /* the film's number in there */
    int start;                                  /* where it begins, in bytes */
    u32 size;
    int pos;                                    /* where the next piece begins; 0: nothing has been read yet */
    int reading;                                /* 1: a piece is on its way */
} adx_demo_io;

SD_STREAM_MANAGER streamMan;
static char unknown_13c5cc8[6744];              /* only cleared; what it was for is not known */

static void ReadTaskInit(void);
static int TaskStart(int task_idx);
static void TaskQuit(int task_idx);

/* Opens a file; *file is 0 if that fails. Without Windows' own buffering place, size and address of a reading must be whole sectors. */
// PC 0x00568450
void FileOpen(const char *name, HANDLE *file)
{
    HANDLE h;

    if (!use_thread)
        h = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | FILE_FLAG_NO_BUFFERING, 0);
    else
        h = CreateFileA(name, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0);
    *file = h;
    if (h == INVALID_HANDLE_VALUE) *file = 0;
}

/* Gives the open file of that name and opens it if necessary; the third place of open_file changes hands. 0 in *file: it cannot be opened. */
// PC 0x005684a0
void FileGet(const char *name, HANDLE *file)
{
    char bgm[128];
    char se[128];
    int i;

    strcpy(bgm, sfFilePathDemo());
    strcat(bgm, "bgm.sh4");
    strcpy(se, sfFilePathDemo());
    strcat(se, "se.sh4");
    if (!strcmp(name, bgm)) i = OPEN_BGM;
    else if (!strcmp(name, se)) i = OPEN_SE;
    else if (!strcmp(name, open_file[OPEN_OTHER].name)) i = OPEN_OTHER;
    else {
        if (open_file[OPEN_OTHER].file) CloseHandle(open_file[OPEN_OTHER].file);
        open_file[OPEN_OTHER].file = 0;
        FileOpen(name, &open_file[OPEN_OTHER].file);
        *file = open_file[OPEN_OTHER].file;
        strcpy(open_file[OPEN_OTHER].name, name);
        return;
    }
    if (!open_file[i].file) FileOpen(name, &open_file[i].file);
    *file = open_file[i].file;
}

/* Windows 95 and 98: waits for an order in adx_thread_read and reads. It waits in a loop without a pause, but with less priority than the game.
   After a failure it ends, and nothing starts it again (see adxFileReadExecute). */
// PC 0x00568690
static DWORD WINAPI ReadThread(LPVOID arg)
{
    HANDLE file;
    DWORD done;

    for (;;) {
        while (adx_thread_read.stat != READ_ORDERED) ;
        FileGet(adx_thread_read.name, &file);
        if (!file) break;
        read_work.file = file;
        SetFilePointer(file, adx_thread_read.offset, 0, FILE_BEGIN);
        if (!ReadFile(file, adx_thread_read.addr, adx_thread_read.size, &done, 0)) break;
        adx_thread_read.stat = READ_DONE;
        Sleep(10);
    }
    adx_thread_read.stat = READ_FAILED;
    return 0;
}

/* At the end of the program (pc/main.c). Only the handle is closed: the thread itself goes on until Windows ends it with the program. */
// PC 0x00568730
void adxFileThreadClose(void)
{
    if (use_thread && read_thread) {
        CloseHandle(read_thread);
        read_thread = 0;
    }
}

/* ---------------------------------------------------------------- a stream that waits for its moment */

/* type is not used. */
static __inline void StreamReadySetTrackInfo(int type, int track, int adx_no)
{
    seqAdxMan.track[track].adx_no = adx_no;
    trackMan[6 + track].volume = 1.0f;
    seqAdxMan.track[track].stat = SD_STAT_START;
    seqAdxMan.track[track].vol_stat = SD_VOL_FIXED;
    seqAdxMan.track[track].adx_next_no = -1;
    seqAdxMan.track[track].fade_out_type = SD_FADE_0_5_SEC;
    seqAdxMan.track[track].stop_type = SD_STOP_NEVER;
}

/* Gets a stream ready: the reading begins, but the track is paused until StreamPlay. track: 0, 1 or SD_TRACK_AUTO. adx_no as in sf_sound.c; the
   sound of a demo is a number below 10000, its place in the stage's file. Its volume follows the option for the music. */
// PC 0x00568760
void StreamReady(int adx_no, int track)
{
    int tr, vol, pt, playAdxNo;

    tr = track;
    if (track == SD_TRACK_AUTO) tr = sdTrackAutoSelect(adx_no);
    vol = ftoi(sdGetStreamMaster() * 127.0f);
    vol = SD_LIMIT(vol, 0, 127);
    adxSetOutVol(tr, dbTable[vol]);
    adxSetPan(tr, 0, SD_PAN_AS_RECORDED);
    adxSetPan(tr, 1, SD_PAN_AS_RECORDED);

    streamMan.fActive = 1;
    streamMan.fPause = 1;
    streamMan.track = tr;
    streamMan.fQueueing = 0;
    adxPause(tr, 1);

    if (adx_no < SD_NO_BGM) {
        pt = SD_PART_STAGE;
        playAdxNo = adx_no;
    } else if (DataPathType()) {
        sfSeGetAdxInfo(&pt, &playAdxNo, adx_no);
    } else {                                    /* never reached: DataPathType always returns 1 on the PC */
        sdMergeGetAdxNoFromBgmNo(&pt, &playAdxNo, adx_no);
    }
    adxPlay(tr, pt, playAdxNo);
    StreamReadySetTrackInfo(0, tr, adx_no);
}

/* Would begin a stream that had to wait, it seems for the loading after which this is called (sound.c, sf_sound.c). Never does anything: fQueueing is
   set to 0 in several places, to 1 in none. */
// PC 0x00568890
void StreamQueueingReady(void)
{
    int afs_id, vol;

    if (streamMan.fQueueing) {
        afs_id = seqAdxMan.track[streamMan.track].adx_no;
        vol = ftoi(sdGetStreamMaster() * 127.0f);
        vol = SD_LIMIT(vol, 0, 127);
        adxSetOutVol(streamMan.track, dbTable[vol]);
        adxSetPan(streamMan.track, 0, SD_PAN_AS_RECORDED);
        adxSetPan(streamMan.track, 1, SD_PAN_AS_RECORDED);
        adxPause(streamMan.track, 1);
        adxPlay(streamMan.track, SD_PART_STAGE, afs_id);
        streamMan.fQueueing = 0;
        printf("SD:StreamQueueingReady()\n");
    }
}

/* Lets the stream begin, or go on after StreamPause. Does nothing if it plays already. */
// PC 0x00568950
void StreamPlay(void)
{
    if (streamMan.fActive && streamMan.fPause) {
        adxPause(streamMan.track, 0);
        streamMan.fPause = 0;
        seqAdxMan.track[streamMan.track].stat = SD_STAT_PLAY;
    }
}

/* not while it is being faded out */
// PC 0x005689a0
void StreamPause(void)
{
    int i;

    if (streamMan.fActive && !streamMan.fPause) {
        for (i = 0; i < 2; i++)
            if (streamMan.track == i && seqAdxMan.track[i].stat == SD_STAT_FADE_OUT) return;
        adxPause(streamMan.track, 1);
        streamMan.fPause = 1;
        seqAdxMan.track[streamMan.track].stat = SD_STAT_PAUSE;
    }
}

/* Fades it out. fadeType: SD_FADE_.... In sound.c adxVolumeControl does the fading and ends the stream. */
// PC 0x00568a00
void StreamStop(int fadeType)
{
    if (streamMan.fActive) {
        seqAdxMan.track[streamMan.track].stat = SD_STAT_FADE_OUT;
        seqAdxMan.track[streamMan.track].adx_next_no = -1;
        seqAdxMan.track[streamMan.track].fade_out_type = fadeType;
    }
}

/* Returns 1 if this stream does not play any more. One that is being faded out counts as ended here, but not for StreamIsPerfectPlayEnd. */
// PC 0x00568a40
int StreamIsPlayEnd(int afs_id)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (seqAdxMan.track[i].adx_no == afs_id) {
            if (seqAdxMan.track[i].stat == SD_STAT_STOP || seqAdxMan.track[i].stat == SD_STAT_FADE_OUT) return 1;
            return 0;
        }
    }
    return 1;
}

// PC 0x00568a80
int StreamIsPerfectPlayEnd(int afs_id)
{
    int i;

    for (i = 0; i < 2; i++)
        if (seqAdxMan.track[i].adx_no == afs_id) return seqAdxMan.track[i].stat == SD_STAT_STOP;
    return 1;
}

/* always 0, see StreamQueueingReady */
// PC 0x00568ac0
int StreamIsQueueing(void) { return streamMan.fQueueing; }
/* Returns 1 from StreamReady to StreamPlay, and while it is paused. On the PC that is at once: it does not say whether anything has been read. */
// PC 0x00568ad0
int StreamReadyOK(void) { return streamMan.fPause; }
/* the track of the stream, or -1 */
// PC 0x00568ae0
int StreamGetTrack(void) { if (streamMan.fActive) return streamMan.track; return -1; }

// PC 0x00568b00
void StreamSetVolume(float volume)
{
    int Ivol;

    if (streamMan.fActive) {
        Ivol = ftoi(sdGetStreamMaster() * volume * 127.0f);
        Ivol = SD_LIMIT(Ivol, 0, 127);
        adxSetOutVol(streamMan.track, dbTable[Ivol]);
        trackMan[6 + streamMan.track].volume = volume;
    }
}

/* ---------------------------------------------------------------- the film of a demo */

/* The film is number id in the packed file `name`. Nothing is read yet. */
// PC 0x00568b80
int adxDemoFileOpen(int id, char *name)
{
    strcpy(adx_demo_io.name, name);
    adx_demo_io.id = id;
    adx_demo_io.start = 0;
    adx_demo_io.size = 0;
    adx_demo_io.pos = 0;
    demo_use = 1;
    return 0;
}

// PC 0x00568bd0
static void DemoReadEnd(void *addr, int size) { adx_demo_io.reading = 0; }

/* Orders the next piece of so many sectors. BUG (original), without effect: if nothing is left of the film, nothing is ordered, but `reading` stays 1
   until adxDemoFileClose. That happens in each demo that fits into one piece: game_demo.c always orders a second one, but does not need it then. */
// PC 0x00569460
int adxDemoFileRead(int sector, void *buf)
{
    if (!demo_use) return -1;
    adx_demo_io.reading = 1;
    adxFileReadWithCallback(adx_demo_io.id, adx_demo_io.name, buf, sector * SECTOR_SIZE, DemoReadEnd, 1,
                            &adx_demo_io.start, &adx_demo_io.size, &adx_demo_io.pos);
    return 1;
}

/* Returns 1 if the last piece has come, or if no file is open. */
// PC 0x00568be0
int adxDemoFileSyncCheck(void)
{
    int result = 0;

    if (!demo_use || !adx_demo_io.reading) result = 1;
    return result;
}

/* Returns 1 if nothing at all is left to read: not only the film counts, but every file, the stream's first piece too. */
// PC 0x00568c00
int adxDemoFileAllReadEnd(void)
{
    int result = 0;

    if (!demo_use) return 1;
    if (sfFileWait(1)) result = 1;
    return result;
}

// PC 0x00568c30
void adxDemoFileClose(void)
{
    if (demo_use) {
        adx_demo_io.reading = 0;
        demo_use = 0;
        adx_demo_io.pos = 0;
        adx_demo_io.id = 0;
        adx_demo_io.start = 0;
        adx_demo_io.size = 0;
        adx_demo_io.name[0] = 0;
    }
}

/* ---------------------------------------------------------------- reading files */

/* once, at the start of the program */
// PC 0x00568c60
void adxFileSystemColdInit(void)
{
    adx_demo_io.reading = 0;
    demo_use = 0;
    adx_demo_io.pos = 0;
    adx_demo_io.id = 0;
    adx_demo_io.start = 0;
    adx_demo_io.size = 0;
    adx_demo_io.name[0] = 0;
    memset(unknown_13c5cc8, 0, sizeof(unknown_13c5cc8));

    if (GetVersion() < 0x80000000) {            /* Windows NT and its successors */
        use_thread = 0;
    } else {
        use_thread = 1;
        memset(&adx_thread_read, 0, sizeof(adx_thread_read));
        adx_thread_read.stat = READ_NONE;
        read_thread = CreateThread(0, 0, ReadThread, 0, 0, &thread_id);
        SetThreadPriority(read_thread, THREAD_PRIORITY_BELOW_NORMAL);
    }
}

/* at the start, and each time the game goes back to the title from the PC's menu (pcTitleRequest, pc/main.c) */
// PC 0x005694c0
void adxFileSystemHotInit(void)
{
    streamMan.fActive = 0;
    streamMan.fPause = 0;
    streamMan.track = 0;
    streamMan.fQueueing = 0;
    ReadTaskInit();
}

// PC 0x005694e0
void adxFileSystemHotQuit(void)
{
    adxDemoFileClose();
    adxFileReadQuitAll();
}

// PC 0x00568d00
static void ReadTaskInit(void)
{
    int i;
    char name[100];

    for (i = 0; i < READ_TASKS; i++) read_work.task[i].use = 0;
    read_work.file = 0;
    memset(open_file, 0, sizeof(open_file));
    strcpy(name, sfFilePathDemo());
    strcat(name, "bgm.sh4");
    strcpy(open_file[OPEN_BGM].name, name);
    strcpy(name, sfFilePathDemo());
    strcat(name, "se.sh4");
    strcpy(open_file[OPEN_SE].name, name);
}

static __inline int TaskSearchFree(void)
{
    int i;

    for (i = 0; i < READ_TASKS; i++)
        if (!read_work.task[i].use) return i;
    return -1;
}

/* Returns a free place in the list, emptied, or 0. The caller sets `use` when the order is complete. */
// PC 0x00568df0
static ReadTask *TaskGet(void)
{
    ReadTask *task;
    int num = TaskSearchFree();

    if (num == -1) return 0;
    last_task = num;
    task = &read_work.task[num];
    task->use = 0;
    task->offset = 0;
    task->size = 0;
    task->addr = 0;
    task->func = 0;
    task->name[0] = 0;
    return task;
}

/* takes an order off the list, done or not; the file stays open */
// PC 0x00568e50
static void TaskQuit(int task_idx)
{
    ReadWork *work = &read_work;
    ReadTask *task = &work->task[task_idx];

    if (!use_thread) {
        task->use = 0;
        if (!work->file) return;
        memset(&work->overlapped, 0, sizeof(OVERLAPPED));
        work->file = 0;
        work->current_task = -1;
    } else {
        task->use = 0;
        work->file = 0;
        work->current_task = -1;
    }
}

/* Begins to read. If the file cannot be opened or read, the order is dropped and 0 returned: whoever waits for the data is not told, his
   function is not called. With the thread it always returns 1; a failure shows only later. */
// PC 0x00568ea0
static int TaskStart(int task_idx)
{
    ReadTask *tasks = read_work.task;
    ReadTask *task = &tasks[task_idx];
    DWORD done;
    int size;

    if (!use_thread) {
        read_work.file = 0;
        FileGet(tasks[task_idx].name, &read_work.file);
        if (!read_work.file) {
            sysError();
            TaskQuit(task_idx);
            return 0;
        }
        if (!task->size) task->size = GetFileSize(read_work.file, 0);
        read_work.current_task = task_idx;
        if (task->offset) {
            read_work.overlapped.Offset = task->offset;
            read_work.overlapped.OffsetHigh = 0;
        } else {
            read_work.overlapped.Offset = 0;
            read_work.overlapped.OffsetHigh = 0;
        }
        read_work.overlapped.hEvent = 0;
        size = TO_SECTORS(task->size);
        if (!ReadFile(read_work.file, task->addr, size, &done, &read_work.overlapped)
            && GetLastError() != ERROR_IO_PENDING) {
            sysError();
            TaskQuit(task_idx);
            return 0;
        }
        return 1;
    } else {
        read_work.current_task = task_idx;
        strcpy(adx_thread_read.name, task->name);
        adx_thread_read.size = task->size;
        adx_thread_read.offset = task->offset;
        adx_thread_read.addr = task->addr;
        adx_thread_read.stat = READ_ORDERED;
        return 1;
    }
}

/* Looks up file number id of the packed file `name` in the tables of sys_sound_index.h. Gives its first byte and its size in whole sectors;
   returns 0 if there is no table for `name`. */
// PC 0x00568fc0
static int PackedFileGetInfo(int id, char *name, int *start, u32 *size)
{
    char path[100];
    int i;

    if (id > 265) return 0;
    for (i = 0; i < 12; i++) {
        strcpy(path, sfFilePathDemo());
        strcat(path, packed_file[i].name);
        if (!strcmp(name, path)) {
            FileIndex *index = packed_file[i].index;
            *start = index[id].start;
            *size = (index[id].size + 2047u) / 2048 * 2048;         /* MATCH: unsigned here */
            return 1;
        }
    }
    return 0;
}

/* Orders a reading. Returns 0 if the list is full or there is nothing left to read. func, if not 0, is called when the data are there.

   partial 0: the file `name` from its start; id, start, total and pos are not used.
   partial 1: the next piece of file number id in the packed file `name`. start, total and pos belong to the caller, who keeps them from piece to
   piece: where the file begins, its size, and where the next piece begins. *pos 0 means the first piece, for which start and total are looked up. */
// PC 0x005690e0
int adxFileReadWithCallback(int id, char *name, void *addr, u32 size, void (*func)(void *, int), int partial, int *start, u32 *total, int *pos)
{
    char path[512];                             /* MATCH: not used */
    ReadTask *task = TaskGet();

    if (!task) return 0;
    task->addr = addr;
    task->size = size;
    task->func = func;
    task->offset = 0;
    if (name) strcpy(task->name, name);

    if (partial) {
        if (*pos == 0) {
            if (PackedFileGetInfo(id, task->name, start, total)) {
                task->offset = *start;
                if (*total < size) task->size = TO_SECTORS(*total);
                *pos = task->offset + task->size;
            } else {
                task->use = 0;
                return 0;
            }
        } else {
            u32 done = *pos - *start;
            u32 rest = *total - done;
            if (done >= *total) {
                task->use = 0;
                return 0;
            }
            task->offset = *pos;
            if (rest < size) task->size = TO_SECTORS(rest);
            *pos += task->size;
        }
    }

    task->use = 1;
    read_work.reading = 1;
    return 1;
}

/* the same; sf_fileread.c calls it by this name */
// PC 0x00569220
int adxFileRead(int id, char *name, void *addr, u32 size, void (*func)(void *, int), int partial, int *start, u32 *total, int *pos)
{
    return adxFileReadWithCallback(id, name, addr, size, func, partial, start, total, pos);
}

/* mode 1: returns 1 if nothing is left to read. mode 0: waits for that, and the game stands still. */
// PC 0x00569520
int adxFileReadWaitAll(int mode)
{
    int end = 0;

    if (mode) return read_work.reading == 0;
    while (!end) {
        if (!read_work.reading) {
            end = 1;
        } else {
            adxFileReadExecute();
            if (use_thread) Sleep(10);
        }
    }
    return end;
}

static __inline void TaskCallbackExec(int task_idx)
{
    ReadTask *task = &read_work.task[task_idx];

    if (task->func) task->func(task->addr, task->size);
}

/* Once a frame: ends the reading that is over and begins the next. Of several orders the one with the lowest place in the list comes first,
   not the oldest.

   BUG (original): after a failure it means to begin the same order again, but TaskQuit has just set current_task to -1. So TaskStart takes what
   lies in front of the list for an order, and the real one is lost: the game goes on as if the file had been read. With the thread it is
   worse: it has ended by then, so the next order is never carried out and the reading never ends. */
// PC 0x00569230
void adxFileReadExecute(void)
{
    int i;

    if (!use_thread) {
        DWORD done;

        if (read_work.file) {
            int stat = READ_NONE;

            if (GetOverlappedResult(read_work.file, &read_work.overlapped, &done, FALSE)) stat = READ_DONE;
            else if (GetLastError() != ERROR_IO_INCOMPLETE) stat = READ_FAILED;
            if (stat == READ_DONE) {
                TaskCallbackExec(read_work.current_task);
                TaskQuit(read_work.current_task);
            }
            if (stat == READ_FAILED) {
                TaskQuit(read_work.current_task);
                TaskStart(read_work.current_task);
            }
        }
        if (read_work.file) return;             /* still being read */

        for (i = 0; i < READ_TASKS; i++) {
            if (read_work.task[i].use) {
                TaskStart(i);
                break;
            }
        }
        if (i == READ_TASKS) read_work.reading = 0;
    } else {
        int stat = adx_thread_read.stat;

        if (stat == READ_DONE) {
            TaskCallbackExec(read_work.current_task);
            TaskQuit(read_work.current_task);
            adx_thread_read.stat = READ_NONE;
        } else if (stat == READ_FAILED) {
            sysError();
            TaskQuit(read_work.current_task);
            TaskStart(read_work.current_task);
            adx_thread_read.stat = READ_NONE;
        } else if (stat != READ_NONE) {
            return;
        }

        for (i = 0; i < READ_TASKS; i++) {
            if (read_work.task[i].use) {
                TaskStart(i);
                break;
            }
        }
        if (i == READ_TASKS) read_work.reading = 0;
    }
}

/* Waits for the reading under way (not with the thread), forgets all orders and closes all files. */
// PC 0x00569380
void adxFileReadQuitAll(void)
{
    int i;
    DWORD done;

    if (!use_thread) {
        GetOverlappedResult(read_work.file, &read_work.overlapped, &done, TRUE);
        CloseHandle(read_work.file);
        for (i = 0; i < 3; i++)
            if (read_work.file == open_file[i].file) open_file[i].file = 0;
        memset(&read_work.overlapped, 0, sizeof(OVERLAPPED));
        read_work.file = 0;
    } else {
        if (adx_thread_read.stat == READ_NONE) CloseHandle(read_work.file);
        read_work.file = 0;
    }

    for (i = 0; i < 3; i++) {
        if (open_file[i].file) CloseHandle(open_file[i].file);
        open_file[i].file = 0;
    }
    memset(open_file, 0, sizeof(open_file));
    ReadTaskInit();
}

/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
