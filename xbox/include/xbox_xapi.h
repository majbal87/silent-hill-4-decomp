/* What the game's own Xbox code calls in Microsoft's library (XAPILIB, the part of the Xbox program behind 0x172250). The declarations are ours.
   Where each thing comes from:
   - parameters: what the calling instructions push. Every function here cleans its own parameters off the stack (__stdcall).
   - names of functions: the public ones that the signature search gave these addresses (likely, not proven). Where it gave
     none, the public function that fits the call, marked "by its call". tools/xbox/libnames.txt has the names that the game's source uses; the whole
     result, work/xbox/libnames.tsv, is not there after a build: docs/xbox/library-names.md says what makes it.
   - types and constants that Windows has too (HANDLE, OPEN_EXISTING, ...): Windows' public names; the values are those the game passes.
   - all other structures, fields and constants: named by us. No public source for Microsoft's names of them was found; a structure has the size and
     the fields that the game's instructions show, and the rest is filler.
   Beside the PC's <windows.h> (include that first) this header brings only what Windows does not have. A file that calls the functions both have,
   like CreateFileA, must do without <windows.h>, or have it as xbox_dsound.h does (with _KERNEL32_ defined): left alone that one says they
   live in a DLL, and the call instruction differs. */
#ifndef XBOX_XAPI_H
#define XBOX_XAPI_H
#ifdef __cplusplus
extern "C" {
#endif

#ifndef _WINDOWS_                       /* the guard of <windows.h> */
typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned long DWORD;
typedef unsigned short WCHAR;
typedef void *HANDLE;
typedef __int64 LONGLONG;
typedef unsigned __int64 ULONGLONG;
typedef union { struct { DWORD LowPart; long HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef union { struct { DWORD LowPart; DWORD HighPart; } u; ULONGLONG QuadPart; } ULARGE_INTEGER;

#ifndef NULL
#define NULL 0
#endif
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define ERROR_SUCCESS 0
#define FAILED(result) ((long)(result) < 0)

/* ---------------------------------------------------------------- time */
BOOL __stdcall QueryPerformanceCounter(LARGE_INTEGER *count);           /* 0x1722b0 */
BOOL __stdcall QueryPerformanceFrequency(LARGE_INTEGER *per_second);    /* 0x1722c1 */

/* ---------------------------------------------------------------- files */
#define GENERIC_READ  0x80000000
#define GENERIC_WRITE 0x40000000
#define OPEN_EXISTING 3                 /* fails if the file is not there */
#define OPEN_ALWAYS   4                 /* makes the file if it is not there */
#define FILE_ATTRIBUTE_NORMAL 0x80

HANDLE __stdcall CreateFileA(const char *name, DWORD access, DWORD share, void *security, DWORD how, DWORD attributes, HANDLE pattern); /* 0x1729db by its call */
BOOL __stdcall ReadFile(HANDLE file, void *data, DWORD n_bytes, DWORD *n_read, void *overlapped);               /* 0x172b66 */
BOOL __stdcall WriteFile(HANDLE file, const void *data, DWORD n_bytes, DWORD *n_written, void *overlapped);     /* 0x172c53 */
DWORD __stdcall GetFileSize(HANDLE file, DWORD *high);                  /* 0x172fd4 */
BOOL __stdcall DeleteFileA(const char *name);                           /* 0x17300f by its call */
BOOL __stdcall CloseHandle(HANDLE handle);                              /* 0x1722d5 */
BOOL __stdcall GetDiskFreeSpaceExA(const char *root, ULARGE_INTEGER *free_for_caller, ULARGE_INTEGER *total, ULARGE_INTEGER *free);    /* 0x17245d by its call */
#endif

/* ---------------------------------------------------------------- from here on: only the Xbox has it */
DWORD __stdcall XGetDiskClusterSizeA(const char *root);                 /* 0x1728a1 by its call: bytes in a cluster */
DWORD __stdcall XGetDiskSectorSizeA(const char *root);                  /* 0x172940 by its call: bytes in a sector (sf_fileread.c) */

/* ---- physical memory: whole pages at an address the hardware can be given. The game takes its big memory stack from it (sf_memorystack.c), the
   sound data (sound_pack.cpp) and the film packets (movie_graph.cpp). Parameters: four numbers pushed, taken off by the function. */
#define XPHYS_ANY_ADDRESS 0xffffffff    /* ours: no address asked for */
#define XPHYS_PAGE_ALIGN 0x1000         /* ours */
#ifndef PAGE_READWRITE
#define PAGE_READWRITE 4                /* Windows' name for this protection */
#endif
void *__stdcall XPhysicalAlloc(DWORD size, DWORD address, DWORD alignment, DWORD protect);     /* 0x173c87 */
void __stdcall XPhysicalFree(void *address);                            /* 0x173cf7 */

/* ---- The console's sound setting as the library hands it on: bit 0 mono, bit 1 surround. It is not the bare setting: the library first asks
   which cable is plugged in (XGetAVPack, 0x1754c6) and gives 1, mono, whatever is set when that says 3, and clears the upper bits when it says 6. */
DWORD __stdcall XGetAudioFlags(void);                                   /* 0x173db3 */
#define AUDIO_FLAG_MONO     1           /* the bits as the code asks them; the names are ours */
#define AUDIO_FLAG_SURROUND 2

/* ---- saved games: a folder with a name the Xbox's own menu shows */
typedef struct {                        /* what a search finds. 0x344 bytes: the room findSavedGames (save_file.cpp) has for it */
    BYTE more[0x244];                   /* 000 not read by the game */
    WCHAR name[128];                    /* 244 of the saved game */
} SavedGameFound;

/* Opens (OPEN_EXISTING) or makes the folder of the saved game `name` on the drive `root` ("U:\") and writes its path into `path`.
   Returns ERROR_SUCCESS or an error number. flags: the game passes 0 to open and 1 to make; what the 1 means is not shown by the program. */
DWORD __stdcall XCreateSaveGame(const char *root, const WCHAR *name, DWORD how, DWORD flags, char *path, unsigned int path_size);       /* 0x1734eb */
HANDLE __stdcall XFindFirstSaveGame(const char *root, SavedGameFound *found);   /* 0x17374e INVALID_HANDLE_VALUE: none */
BOOL __stdcall XFindNextSaveGame(HANDLE search, SavedGameFound *found);         /* 0x173858 */
BOOL __stdcall XFindClose(HANDLE search);                                       /* 0x17389f */

/* ---- the signature of a saved file: 20 bytes made from the data */
#define SIGNATURE_SIZE 20
HANDLE __stdcall XCalculateSignatureBegin(DWORD flags);                         /* 0x173be0 INVALID_HANDLE_VALUE: failed */
DWORD __stdcall XCalculateSignatureUpdate(HANDLE sign, const BYTE *data, DWORD n_bytes);        /* 0x173bf4 */
DWORD __stdcall XCalculateSignatureEnd(HANDLE sign, BYTE *signature);           /* 0x173c42 */

/* ---- leaving the game for the Xbox's own menu */
#define LAUNCH_FREE_BLOCKS 2            /* what leaveToFreeBlocks (save_file.cpp) asks for: the page where the player can make room */
typedef struct {                        /* 0xc00 bytes; the game writes these four numbers */
    DWORD page;                         /* 000 LAUNCH_... */
    DWORD unknown;                      /* 004 the game writes 0 */
    DWORD drive;                        /* 008 its letter */
    DWORD blocks;                       /* 00c how many the game needs */
    BYTE more[0xbf0];
} LaunchData;
DWORD __stdcall XLaunchNewImageA(const char *program, void *launch_data);       /* 0x1722f3 program NULL: the Xbox's own menu */

/* ---- the language the console is set to. The numbers and what they stand for are read from xboxLanguageGet (save_file.cpp), which turns them into the
   game's own LANGUAGE_... */
#define CONSOLE_ENGLISH  1
#define CONSOLE_JAPANESE 2
#define CONSOLE_KOREAN   7
DWORD __stdcall XGetLanguage(void);                                             /* 0x172251 */

#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
