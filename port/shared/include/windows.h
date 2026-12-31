/* Stand-in for Windows' header in the two 64-bit trials: the types, numbers and functions that the game's files use, and nothing else. Written for them from the calls in src/, include/ and xbox/.
   DWORD, LONG and HRESULT are 32 bits wide, as on Windows. shared/system.c answers most of the functions; the few others stand in each trial's own files. */
#ifndef _WINDOWS_          /* xbox/include/xbox_xapi.h asks for this name */
#define _WINDOWS_
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define CALLBACK
#define WINAPI
#define __cdecl
#define __stdcall
#define __fastcall
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260

typedef unsigned char BYTE; typedef unsigned short WORD; typedef unsigned int DWORD; typedef unsigned int UINT; typedef unsigned int ULONG;
typedef int BOOL; typedef int INT; typedef int LONG; typedef int HRESULT; typedef short SHORT; typedef long long LONGLONG; typedef unsigned long long ULONGLONG;
#ifdef __cplusplus
typedef wchar_t WCHAR;                          /* 16 bits, with the compiler's -fshort-wchar */
#else
typedef unsigned short WCHAR;
#endif
typedef void *HANDLE; typedef void *HWND; typedef void *LPVOID; typedef const char *LPCSTR;
typedef intptr_t LRESULT; typedef intptr_t LPARAM; typedef uintptr_t WPARAM;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG x, y; } POINT;
typedef union { struct { DWORD LowPart; LONG HighPart; }; struct { DWORD LowPart; LONG HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef union { struct { DWORD LowPart; DWORD HighPart; }; struct { DWORD LowPart; DWORD HighPart; } u; ULONGLONG QuadPart; } ULARGE_INTEGER;
#define SUCCEEDED(result) ((HRESULT)(result) >= 0)
#define FAILED(result) ((HRESULT)(result) < 0)
#define S_OK 0
#define E_FAIL ((HRESULT)0x80004005)
#define E_PENDING ((HRESULT)0x8000000a)
#define E_UNEXPECTED ((HRESULT)0x8000ffff)
#define E_OUTOFMEMORY ((HRESULT)0x8007000e)
#define E_INVALIDARG ((HRESULT)0x80070057)
#define HRESULT_FROM_WIN32(error) ((error) ? (HRESULT)(((error) & 0xffff) | 0x80070000) : S_OK)

/* files */
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_FLAG_OVERLAPPED 0x40000000
#define FILE_FLAG_NO_BUFFERING 0x20000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define ERROR_SUCCESS 0
#define ERROR_IO_INCOMPLETE 996
#define ERROR_IO_PENDING 997
#define THREAD_PRIORITY_BELOW_NORMAL (-1)
typedef struct { uintptr_t Internal, InternalHigh; DWORD Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED;
/* memory */
#define MEM_COMMIT 0x1000
#define MEM_RELEASE 0x8000
#define PAGE_READWRITE 4
#define ZeroMemory(to, size) memset(to, 0, size)
/* one message, one kind of drive: sh4/common/step.c, sh4/sys/storage/sf_filepath.c */
#define WM_CLOSE 0x10
#define DRIVE_CDROM 5
#ifndef __cplusplus
#define max(a, b) ((a) > (b) ? (a) : (b))
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifdef __cplusplus
extern "C" {
#endif
HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, void *security, DWORD how, DWORD flags, HANDLE like);
BOOL ReadFile(HANDLE file, LPVOID to, DWORD size, DWORD *done, void *place);
BOOL WriteFile(HANDLE file, const void *from, DWORD size, DWORD *done, void *place);
BOOL GetOverlappedResult(HANDLE file, OVERLAPPED *place, DWORD *done, BOOL wait);
BOOL CloseHandle(HANDLE file);
BOOL DeleteFileA(LPCSTR name);
DWORD SetFilePointer(HANDLE file, LONG distance, LONG *high, DWORD from);
DWORD GetFileSize(HANDLE file, DWORD *high);
BOOL GetDiskFreeSpaceExA(LPCSTR root, ULARGE_INTEGER *free_for_caller, ULARGE_INTEGER *total, ULARGE_INTEGER *free);
DWORD GetLastError(void);
DWORD GetVersion(void);
HANDLE CreateThread(void *security, size_t stack, DWORD (*start)(LPVOID), LPVOID argument, DWORD flags, DWORD *id);
BOOL SetThreadPriority(HANDLE thread, int priority);
void Sleep(DWORD milliseconds);
DWORD timeGetTime(void);
LPVOID VirtualAlloc(LPVOID place, size_t size, DWORD kind, DWORD protection);
BOOL VirtualFree(LPVOID place, size_t size, DWORD kind);
BOOL QueryPerformanceCounter(LARGE_INTEGER *now);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *per_second);
UINT GetDriveTypeA(LPCSTR root);
BOOL GetVolumeInformationA(LPCSTR root, char *name, DWORD name_size, DWORD *serial, DWORD *longest_name, DWORD *flags, char *system, DWORD system_size);
BOOL PostMessageA(HWND window, UINT message, WPARAM w, LPARAM l);
#define PostMessage PostMessageA
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
