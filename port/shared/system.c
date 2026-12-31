/* What the game asks of Windows, or of the Xbox's system, answered by the Mac: files, memory, the clock. Files are only read: opening one to write in it fails, so the game's folder stays as it is. */
#include <windows.h>
#include <malloc.h>
#include <stdio.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <mach/mach_time.h>
#include "trial.h"

int files_opened, files_missing;

/* ---------------------------------------------------------------- memory, all of it in the window (shared/port64.h) */
static char *piece(size_t size)
{
    static size_t next = 0x140000000ul;         /* a wish: where something lies already, the system gives the next free place. From 0x180000000 on the space is the system's own */
    char *p = mmap((void *)next, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);

    if (p == MAP_FAILED || (size_t)p + size > 0x180000000ul) { fprintf(stderr, "STOPPED: the system gives no more memory between 4 GB and 6 GB, and the trial needs all of its memory there (port/shared/port64.h)\n"); exit(1); }
    next = (size_t)p + size; return p;
}
void *window_memory(size_t size)
{
    static char *at, *end; char *p;

    size = (size + 63) & ~(size_t)63;
    if (size > (size_t)(end - at)) { size_t n = size > 0x1000000 ? size : 0x1000000; at = piece(n); end = at + n; }
    p = at; at += size; return p;
}
LPVOID VirtualAlloc(LPVOID place, size_t size, DWORD kind, DWORD protection) { return piece((size + 0xffff) & ~(size_t)0xffff); }
BOOL VirtualFree(LPVOID place, size_t size, DWORD kind) { return 1; }
/* the game asks for small pieces again and again: those of the same size are used again */
typedef struct Free { struct Free *next; } Free;
static Free *given_back[4096];
void *_aligned_malloc(size_t size, size_t align)
{
    size_t n = size ? (size + 63) / 64 : 1; size_t *p;          /* the Xbox version asks for 0 bytes too (sg_temodel.c), and frees them */

    if (n < 4096 && given_back[n]) { p = (size_t *)given_back[n]; given_back[n] = given_back[n]->next; return p; }
    p = (size_t *)((char *)window_memory(n * 64 + 64) + 64); p[-1] = n; return p;
}
void _aligned_free(void *p) { size_t n; if (!p) return; n = ((size_t *)p)[-1]; if (n < 4096) { ((Free *)p)->next = given_back[n]; given_back[n] = p; } }

/* ---------------------------------------------------------------- files; a handle is the file's number plus one */
#define NUMBER(file) ((int)(intptr_t)(file) - 1)
HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, void *security, DWORD how, DWORD flags, HANDLE like)
{
    char path[512]; int i, fd;

    if (access & GENERIC_WRITE) return INVALID_HANDLE_VALUE;
    if (name[0] && name[1] == ':' && name[2] == '\\') name += 3;          /* the Xbox's disc is its drive D; here all begins in the game's folder */
    for (i = 0; name[i] && i < 511; i++) path[i] = name[i] == '\\' ? '/' : name[i];
    path[i] = 0; fd = open(path, O_RDONLY);
    if (fd < 0) { files_missing++; fprintf(stderr, "file not there: %s\n", path); return INVALID_HANDLE_VALUE; }
    files_opened++; return (HANDLE)(intptr_t)(fd + 1);
}
BOOL ReadFile(HANDLE file, LPVOID to, DWORD size, DWORD *done, void *place)          /* it is finished when it returns, which Windows allows too */
{
    OVERLAPPED *o = place; ssize_t n = o ? pread(NUMBER(file), to, size, o->Offset) : read(NUMBER(file), to, size);

    if (n < 0) return 0;
    if (o) o->InternalHigh = n;
    if (done) *done = (DWORD)n;
    return 1;
}
BOOL WriteFile(HANDLE file, const void *from, DWORD size, DWORD *done, void *place) { return 0; }
BOOL DeleteFileA(LPCSTR name) { return 0; }
BOOL GetDiskFreeSpaceExA(LPCSTR root, ULARGE_INTEGER *free_for_caller, ULARGE_INTEGER *total, ULARGE_INTEGER *free) { return 0; }
BOOL GetOverlappedResult(HANDLE file, OVERLAPPED *place, DWORD *done, BOOL wait) { *done = (DWORD)place->InternalHigh; return 1; }
BOOL CloseHandle(HANDLE file) { if (NUMBER(file) >= 0) close(NUMBER(file)); return 1; }
DWORD SetFilePointer(HANDLE file, LONG distance, LONG *high, DWORD from) { return (DWORD)lseek(NUMBER(file), distance, from); }
DWORD GetFileSize(HANDLE file, DWORD *high) { struct stat s; return fstat(NUMBER(file), &s) ? 0xffffffffu : (DWORD)s.st_size; }
DWORD GetLastError(void) { return 0; }
DWORD GetVersion(void) { return 5; }            /* a Windows after 98: then the game reads without a thread of its own */
HANDLE CreateThread(void *security, size_t stack, DWORD (*start)(LPVOID), LPVOID argument, DWORD flags, DWORD *id) { return 0; }
BOOL SetThreadPriority(HANDLE thread, int priority) { return 1; }
UINT GetDriveTypeA(LPCSTR root) { return 0; }
BOOL GetVolumeInformationA(LPCSTR root, char *name, DWORD name_size, DWORD *serial, DWORD *longest_name, DWORD *flags, char *system, DWORD system_size) { return 0; }
BOOL PostMessageA(HWND window, UINT message, WPARAM w, LPARAM l) { return 1; }

/* ---------------------------------------------------------------- the clock */
void Sleep(DWORD milliseconds) { usleep(milliseconds * 1000); }
BOOL QueryPerformanceFrequency(LARGE_INTEGER *per_second) { mach_timebase_info_data_t t; mach_timebase_info(&t); per_second->QuadPart = 1000000000ll * t.denom / t.numer; return 1; }
BOOL QueryPerformanceCounter(LARGE_INTEGER *now) { now->QuadPart = (LONGLONG)mach_absolute_time(); return 1; }
DWORD timeGetTime(void) { return (DWORD)(clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1000000); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
