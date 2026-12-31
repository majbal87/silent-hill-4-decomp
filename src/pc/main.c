/* pc/main.c: the start, the main loop and the end of the PC version.

   WinMain does it all: it reads the Windows registry (where the films are, the language, whether the last run broke off), starts Direct3D, the sound
   and every part of the game, then runs one frame after the other, 30 a second, until the window is closed, and puts back what it changed in Windows.
   Above it stand the functions it needs. Of the PS2's main.c only DataPathType, SoftResetDisable and SoftResetEnable are left as functions; its
   ColdInit, WarmInit and MainLoop are now parts of WinMain.

   Somebody changed three functions after Konami had built the program: checkSpec, screenSizeApply and WinMain (docs/hand-edits.md). They stand here
   as Konami wrote them, but for the sizes in screenSizeApply, which are inferred; above each is said what is different in the GOG build. */
#include <windows.h>
#include <mmsystem.h>
#include <imm.h>
#include <d3d8.h>
#include <stdlib.h>
#include <string.h>
#include "gamemain.h"
#include "pc_checkspec.h"
#include "pc_settings.h"
#include "game_misc_item.h"
#include "pc_d3d.h"
#include "pc_input.h"
#include "pc_misc.h"
#include "pc_sound.h"
#include "sg_dma.h"
#include "sg_terender.h"
#include "sys_sound.h"

#define REGISTRY_KEY "SOFTWARE\\Konami\\SILENT HILL 4\\1.00.000"
#define TITLE "SILENT HILL 4"
#define WINDOW_CLASS "SILENT HILL 4:The Room"
#define RESOURCE_ICON 5                         /* the window's icon, among the program's resources */

/* cpuId's `number`: what the processor is asked for */
#define CPUID_FEATURES     1                    /* bit 25 of d: it has SSE */
#define CPUID_EXT_HIGHEST  0x80000000           /* the first number of a second range; a: the highest of them that it knows */
#define CPUID_EXT_FEATURES 0x80000001           /* bit 31 of d: it has 3DNow */

/* The lines of a language's messages (error_text) that are shown. The others never are: 0 a fatal error, 2 and 3 a file cannot be read, 5 and 6 the
   disc drive, 7 "(NO USE)", 8 and 9 DirectX has to be updated or installed again. */
#define ERRTEXT_NO_DIRECTX    1                 /* "Failed to initialize DirectX." */
#define ERRTEXT_NOT_INSTALLED 4                 /* "The game is not properly installed." */
#define ERRTEXT_OLD_DIRECTX   10                /* "DirectX 8.1 not found.  Please install DirectX 8.1 or higher prior to running the game." */
#define ERRTEXT_VIDEO_CARD    11                /* "This game requires a video card with a minimum of 32MB VRAM and programmable ..." */
#define ERRTEXT_CRASHED       12                /* "A crash occurred the last time the game was played.  Using safe graphics options." */

/* how many bones and IK handles all animations together can have */
#define ANIME_BONES      0x580
#define ANIME_IK_HANDLES 0xa0

/* ---------------------------------------------------------------- the file's variables
   ORDER: do not rename or move them. */

/* How the PS2's program was started, by the letters behind its name (BootStatusInit and AnalizeBootOption of the prototype's main.c). The PC's
   settingsInit sets the four in the same order, and only data_path_type is read. */
static struct {
    int t10000_mode;                            /* on Sony's development machine */
    int usb_boot;
    int windows_path;
    int data_path_type;                         /* where the data are read from, see DataPathType */
} boot_status = { 0 };
static int soft_reset_enable = 0;               /* never read */
static int unused_ecb214 = 0;                   /* nothing uses these four bytes (docs/evidence.md) */
static int frame_skipped = 0;                   /* 1: this turn of the main loop ran two frames of the game and drew only the second */
char movie_path[260] = { 0 };
int pcFrameSkip = 0;                            /* 1: this frame of a demo is not drawn. GamePlay (game.c) sets it, to 0 only in the GOG
                                                   build */
static int use_counter = 0;                     /* the time comes from QueryPerformanceCounter, not from timeGetTime */
static __int64 next_time = 0;                   /* when the next frame is due */
int language = 0;                               /* LANG_... */
char error_text[N_LANGUAGES][N_ERROR_LINES][512] = { 0 };
unsigned int cpu_class = 0;                     /* 0 to 4, from slow to fast; the options, the sound and Direct3D's start ask for it. Set by
                                                   checkSpec, so always 0 in the GOG build */
static DWORD filter_keys_flags = 0;             /* the player's own settings, brought back at the end (accessKeysRestore) */
static DWORD toggle_keys_flags = 0;
static DWORD sticky_keys_flags = 0;
int cpu_has_sse = 0;
DWORD cpu_has_3dnow = 0;                        /* never read */
DWORD video_memory = 0;                         /* bytes; it limits the picture sizes (d3dListModes). Set by checkSpec, so always 0 today */
DWORD video_memory_free = 0;                    /* never read */
static int keys[256] = { 0 };                   /* by Windows' key numbers: 1 held down */
static int keys_pressed[256] = { 0 };           /* 1: went down in this frame */
static int minimized = 0;
int pcSavedPlaceWaits = 0;                      /* 1 would put the player at a saved place when the scene begins (game_3ldk.c, game_anotherworld.c),
                                                   but nothing sets it */
static HANDLE only_one = 0;                     /* so that the game cannot run twice */
static int skip_draw = 0;                       /* 1 would leave out MainStep and GameExecPostdrawOt; nothing sets it */
static int quit_fade = 0;                       /* how black the picture is on the way back to the title, 0 to 0x80 */
__int64 now;
LARGE_INTEGER per_second;                       /* how far QueryPerformanceCounter counts in a second */
int screen_size_wanted = 1;                     /* the size chosen in the options, 0 to 5, see screenSizeApply */
int screen_size = 1;                            /* the size in use. But the program starts with 1024x768 (settingsInit), which is size 1 only in the
                                                   GOG build */

/* ---------------------------------------------------------------- the registry */

// PC 0x00413d20
void settingsReadMoviePath(void)
{
    HKEY key;
    DWORD type = REG_SZ;
    DWORD size = 260;

    RegOpenKeyA(HKEY_LOCAL_MACHINE, REGISTRY_KEY, &key);
    if (key) {
        RegQueryValueExA(key, "Movie Install", NULL, &type, (BYTE *)movie_path, &size);
        RegCloseKey(key);
        if (size > 1 && movie_path[size - 2] != '\\') strcat(movie_path, "\\");
    }
}

/* The mark "SafeMode" is written at the start and deleted at the end. If it is there at the start, the last run broke off. Returns SAFE_MODE_... */
// PC 0x00413db0
int settingsReadSafeMode(void)
{
    HKEY key;
    DWORD type = REG_DWORD;
    DWORD size = 4;
    DWORD value = 0;
    LONG result;

    RegOpenKeyA(HKEY_LOCAL_MACHINE, REGISTRY_KEY, &key);
    if (!key) return SAFE_MODE_NO_MARK;
    result = RegQueryValueExA(key, "SafeMode", NULL, &type, (BYTE *)&value, &size);
    RegCloseKey(key);
    return result == ERROR_SUCCESS ? SAFE_MODE_MARK : SAFE_MODE_NO_MARK;
}

/* Returns 1 if it was written, else 0. */
// PC 0x00413e30
int settingsWriteSafeMode(void)
{
    HKEY key;
    DWORD value = 1;
    LONG result;

    RegOpenKeyA(HKEY_LOCAL_MACHINE, REGISTRY_KEY, &key);
    if (!key) return 0;
    result = RegSetValueExA(key, "SafeMode", 0, REG_DWORD, (BYTE *)&value, 4);
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

// PC 0x00413e90
void settingsDeleteSafeMode(void)
{
    HKEY key;

    RegOpenKeyA(HKEY_LOCAL_MACHINE, REGISTRY_KEY, &key);
    if (key) {
        RegDeleteValueA(key, "SafeMode");
        RegCloseKey(key);
    }
}

/* Returns the language chosen when the game was installed, LANG_...: English if it is none of the six, LANG_NOT_INSTALLED
   if the game has no entry in the registry. */
// PC 0x00413ed0
int settingsReadLanguage(void)
{
    HKEY key;
    DWORD type = REG_SZ;
    char value[128] = "";
    DWORD size = sizeof value;
    char *names[N_LANGUAGES] = { "English", "Japanese", "French", "German", "Italian", "Spanish" };         /* in the order of LANG_... */
    DWORD i;

    RegOpenKeyA(HKEY_LOCAL_MACHINE, REGISTRY_KEY, &key);
    if (!key) return LANG_NOT_INSTALLED;
    RegQueryValueExA(key, "Install Language", NULL, &type, (BYTE *)value, &size);
    RegCloseKey(key);
    for (i = 0; i < N_LANGUAGES; i++) {
        if (strcmp(names[i], value) == 0) return i;
    }
    return LANG_ENGLISH_;
}

/* ---------------------------------------------------------------- the messages for a failed start */

/* They lie in the program as resources of the type "ML_ErrMsg", one for each language. */
// PC 0x00414010
void *errorTextFind(int language)
{
    void *text = NULL;
    int ids[N_LANGUAGES] = { 105, 109, 106, 107, 108, 104 };        /* in the order of LANG_... */
    HRSRC resource = FindResourceA(GetModuleHandleA(NULL), (LPCSTR)ids[language], "ML_ErrMsg");

    if (resource) {
        HGLOBAL data = LoadResource(GetModuleHandleA(NULL), resource);
        if (data) text = LockResource(data);
    }
    return text;
}

/* Cuts the text into its lines, which end with 0d 0a. They get no 0 at the end; it is there because the table was all 0 before. */
// PC 0x00414090
void errorTextSplit(char *text, int language)
{
    int line, i;
    int pos = 0;

    for (line = 0; line < N_ERROR_LINES; line++) {
        for (i = 0; i < 512; i++) {
            if (text[pos] == '\r') {
                pos += 2;
                break;
            }
            error_text[language][line][i] = text[pos];
            pos++;
        }
    }
}

// PC 0x004140e0
void errorTextInit(void)
{
    void *text;

    text = errorTextFind(LANG_ENGLISH_);
    errorTextSplit(text, LANG_ENGLISH_);
    text = errorTextFind(LANG_JAPANESE_);
    errorTextSplit(text, LANG_JAPANESE_);
    text = errorTextFind(LANG_FRENCH_);
    errorTextSplit(text, LANG_FRENCH_);
    text = errorTextFind(LANG_GERMAN_);
    errorTextSplit(text, LANG_GERMAN_);
    text = errorTextFind(LANG_ITALIAN_);
    errorTextSplit(text, LANG_ITALIAN_);
    text = errorTextFind(LANG_SPANISH_);
    errorTextSplit(text, LANG_SPANISH_);
}

/* ---------------------------------------------------------------- settings of the program and of Windows */

// PC 0x00414150
void settingsInit(void)
{
    boot_status.t10000_mode = 1;
    boot_status.usb_boot = 0;
    boot_status.windows_path = 1;
    boot_status.data_path_type = DATA_PATH_HARD_DISK;
    d3d_fullscreen = 1;
    d3d_width = 1024;
    d3d_height = 768;
}

/* Always DATA_PATH_HARD_DISK: the data are not read from a DVD. */
// PC 0x00414190
int DataPathType(void) { return boot_status.data_path_type; }

/* The PS2 prototype goes back to its start when no button is pressed for two minutes, or when four are held together (0xf00: in Sony's numbers SELECT,
   START and both sticks pressed down). The PC version still says when that is allowed, but never asks. */
// PC 0x004141a0
void SoftResetDisable(void) { soft_reset_enable = 0; }
// PC 0x004141b0
void SoftResetEnable(void) { soft_reset_enable = 1; }

/* Windows' help for keyboard use (filter, toggle and sticky keys) opens a question when a key is held long or pressed five times.
   The game switches those hot keys off while it runs. */
// PC 0x004141c0
void accessKeysOff(void)
{
    FILTERKEYS filter = { sizeof(FILTERKEYS) };
    TOGGLEKEYS toggle = { sizeof(TOGGLEKEYS) };
    STICKYKEYS sticky = { sizeof(STICKYKEYS) };

    SystemParametersInfoA(SPI_GETFILTERKEYS, filter.cbSize, &filter, 0);
    SystemParametersInfoA(SPI_GETTOGGLEKEYS, toggle.cbSize, &toggle, 0);
    SystemParametersInfoA(SPI_GETSTICKYKEYS, sticky.cbSize, &sticky, 0);
    filter_keys_flags = filter.dwFlags;
    toggle_keys_flags = toggle.dwFlags;
    sticky_keys_flags = sticky.dwFlags;
    filter.dwFlags &= ~FKF_HOTKEYACTIVE;
    toggle.dwFlags &= ~TKF_HOTKEYACTIVE;
    sticky.dwFlags &= ~SKF_HOTKEYACTIVE;
    SystemParametersInfoA(SPI_SETFILTERKEYS, filter.cbSize, &filter, 0);
    SystemParametersInfoA(SPI_SETTOGGLEKEYS, toggle.cbSize, &toggle, 0);
    SystemParametersInfoA(SPI_SETSTICKYKEYS, sticky.cbSize, &sticky, 0);
}

// PC 0x004142a0
void accessKeysRestore(void)
{
    FILTERKEYS filter = { sizeof(FILTERKEYS) };
    TOGGLEKEYS toggle = { sizeof(TOGGLEKEYS) };
    STICKYKEYS sticky = { sizeof(STICKYKEYS) };

    SystemParametersInfoA(SPI_GETFILTERKEYS, filter.cbSize, &filter, 0);
    SystemParametersInfoA(SPI_GETTOGGLEKEYS, toggle.cbSize, &toggle, 0);
    SystemParametersInfoA(SPI_GETSTICKYKEYS, sticky.cbSize, &sticky, 0);
    filter.dwFlags = filter_keys_flags;
    toggle.dwFlags = toggle_keys_flags;
    sticky.dwFlags = sticky_keys_flags;
    SystemParametersInfoA(SPI_SETFILTERKEYS, filter.cbSize, &filter, 0);
    SystemParametersInfoA(SPI_SETTOGGLEKEYS, toggle.cbSize, &toggle, 0);
    SystemParametersInfoA(SPI_SETSTICKYKEYS, sticky.cbSize, &sticky, 0);
}

/* ---------------------------------------------------------------- a look at the computer */

/* Asks the processor what it is. Returns 0 if it does not know the instruction. Inline assembly: C has no way to say cpuid. */
// PC 0x00414370
int cpuId(DWORD number, DWORD *a, DWORD *b, DWORD *c, DWORD *d)
{
    int known = 1;
    volatile DWORD ra, rb, rc, rd;      /* MATCH: volatile (docs/stand-ins.md) */

    __asm pushad
    __try {
        __asm {
            xor     edx, edx
            mov     eax, number
            cpuid
            mov     ra, eax
            mov     rb, ebx
            mov     rc, ecx
            mov     rd, edx
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        known = 0;
    }
    *a = ra;
    *b = rb;
    *c = rc;
    *d = rd;
    __asm popad
    return known;
}

// PC 0x00414410
DWORD cpuHas3DNow(void)
{
    DWORD unused, value;

    if (cpuId(CPUID_EXT_HIGHEST, &value, &unused, &unused, &unused) && value > CPUID_EXT_HIGHEST) {
        if (cpuId(CPUID_EXT_FEATURES, &unused, &unused, &unused, &value)) return value >> 31;
    }
    return 0;
}

// PC 0x00414480
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

/* At the end of the program: gives back the big memory, the reading thread's handle, and the 2 MB for the pictures of memos and options. */
// PC 0x004144b0
void gameFreeMemory(void)
{
    sfMemoryStackQuit();
    adxFileThreadClose();
    if (game_memory) {
        VirtualFree(game_memory, 0, MEM_RELEASE);
        game_memory = NULL;
    }
}

/* Is the computer good enough? Konami's CheckSpec.dll, which lies beside the program, is asked for the processor, DirectX, the video card and the
   sound. Returns 0 after a message if it is not; 1 if it is, or if the dll is missing.
   Changed after the program was built (0x41464b): the jump of `if (!dll)` is always taken, so nothing is looked at, and cpu_class and video_memory
   stay 0. So the effects have no reverb (they ask for a cpu_class above 1), except by a slip in SoundEngine::setOutput, and the options of a new
   save file begin with the shadows switched off. */
// PC-EDITED 0x004144e0
int checkSpec(HWND window)
{
    CheckCpu cpu = { sizeof cpu };
    CheckDirectX directx = { sizeof directx };
    CheckMemory memory = { sizeof memory };
    CheckVideo video = { sizeof video };
    CheckSound sound = { sizeof sound };
    char path[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";
    char folder[MAX_PATH] = "";
    HMODULE dll;
    CheckFunc check;

    GetModuleFileNameA(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "CheckSpec.dll");
    dll = LoadLibraryA(path);
#ifdef GOG_EDITS
    return 1;                           /* the PC is not looked at: cpu_class and video_memory stay 0 */
#endif
    if (!dll) return 1;

    check = (CheckFunc)GetProcAddress(dll, "CheckCPU");
    if (check) {
        check(&cpu);
        if (cpu.mhz < 990) cpu_class = 0;
        else if (cpu.mhz < 1390) cpu_class = 1;
        else if (cpu.mhz < 1690) cpu_class = 2;
        else if (cpu.mhz < 2390) cpu_class = 3;
        else cpu_class = 4;
    }

    check = (CheckFunc)GetProcAddress(dll, "CheckMemory");
    if (check) check(&memory);                  /* the answer is not used */

    check = (CheckFunc)GetProcAddress(dll, "CheckDirectX");
    if (check) {
        check(&directx);
        if (directx.failed) {                   /* the list has two better messages for this, 8 and 9 */
            MessageBoxA(window, error_text[language][ERRTEXT_NOT_INSTALLED], TITLE, MB_OK);
            return 0;
        }
        /* BUG (original): the two numbers are taken whole instead of by halves, as Konami's own sh4check.exe takes them
           (LOWORD(version) * 10 + HIWORD(revision), package/konami/sh4check). Whole, DirectX 7 already gives 0x00040007 * 10,
           so no installed DirectX is ever too old; the message comes only when both are 0, when dsetup.dll gave no answer. */
        if (directx.version * 10 + directx.revision < 81) {
            MessageBoxA(window, error_text[language][ERRTEXT_OLD_DIRECTX], TITLE, MB_OK);
            return 0;
        }
    }

    check = (CheckFunc)GetProcAddress(dll, "CheckVideoAccelerator");
    if (check) {
        check(&video);
        if (LOBYTE(video.vertex_shader) < 1 || HIBYTE(video.vertex_shader) < 1 || LOBYTE(video.pixel_shader) < 1
            || !video.has_stencil || !video.has_dxt1 || !video.has_dxt3 || !video.has_dxt5 || video.memory < 28 * 1024 * 1024) {
            MessageBoxA(window, error_text[language][ERRTEXT_VIDEO_CARD], TITLE, MB_OK);
            return 0;
        }
        video_memory = video.memory;
        video_memory_free = video.memory_free;
    }

    check = (CheckFunc)GetProcAddress(dll, "CheckSoundDevice");
    if (check) {
        check(&sound);
        if (!sound.found) soundOff();
    }
    FreeLibrary(dll);
    return 1;
}

/* ---------------------------------------------------------------- parts of the main loop */

/* Notes which keys are down. Nothing asks for them: the game's input goes through DirectInput (input.cpp). */
// PC 0x00414890
void keyMessage(MSG msg)
{
    switch (msg.message) {
    case WM_KEYDOWN:
        if (!keys[msg.wParam]) keys_pressed[msg.wParam] = 1;
        keys[msg.wParam] = 1;
        break;
    case WM_KEYUP:
        keys[msg.wParam] = 0;
        break;
    }
}

/* Gives the picture the size chosen in the options. Returns 0 if Direct3D refused it.

   BUG (original): after a refusal screen_size_wanted keeps the refused size. So the main loop asks for it again and again and never gets to the next
   frame.

   The six sizes were changed after the program was built; now they are 640x480, 1024x768, 1366x768, 1920x1080, 2560x1440 and 3840x2160. Konami's
   are not in the program any more. Those here are the ones the options menu names in the game's text file (data/message_common_eu.org.bin), and
   optionNScreenSizes asks for the same widths. */
// PC-EDITED 0x004148e0
int screenSizeApply(void)
{
    int last = optionNScreenSizes() - 1;
    DWORD old_width = d3d_width;
    DWORD old_height = d3d_height;

    if (screen_size_wanted != screen_size) {
        if (screen_size_wanted > last) screen_size_wanted = 1;
        switch (screen_size_wanted) {
#ifdef GOG_EDITS                        /* the sizes 2 to 5 are wide: sgScreenWindowAspect and sfCameraInit ask for them */
        case 0: d3d_width = 640; d3d_height = 480; break;
        case 1: d3d_width = 1024; d3d_height = 768; break;
        case 2: d3d_width = 1366; d3d_height = 768; break;
        case 3: d3d_width = 1920; d3d_height = 1080; break;
        case 4: d3d_width = 2560; d3d_height = 1440; break;
        case 5: d3d_width = 3840; d3d_height = 2160; break;
#else
        case 0: d3d_width = 400; d3d_height = 300; break;
        case 1: d3d_width = 640; d3d_height = 480; break;
        case 2: d3d_width = 800; d3d_height = 600; break;
        case 3: d3d_width = 1024; d3d_height = 768; break;
        case 4: d3d_width = 1280; d3d_height = 960; break;
        case 5: d3d_width = 1600; d3d_height = 1200; break;
#endif
        }
        d3d_fullscreen = 1;
        if (FAILED(d3dReset(1))) {
            d3d_width = old_width;
            d3d_height = old_height;
            return 0;
        }
        screen_size = screen_size_wanted;
    }
    return 1;
}

/* Ends the running game and gives back its memory: when the player leaves it for the title (WinMain), and before a saved game starts (save_main.c).

   BUG (original): the buffers for the animations are made again each time, but the ones before lie below everything that is freed here and stay. So
   each call loses about 167 KB of the 64 MB until the program ends. */
// PC 0x00414a00
void gameRestartMemory(void)
{
    void *addr;
    int size;

    StepMemoeryFree();
    GameQuit();
    sfObjInit();
    size = sgAnimeWorkBoneNeedSize(ANIME_BONES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkBoneSetBuffer(addr, size);
    size = sgAnimeWorkIKHandleNeedSize(ANIME_IK_HANDLES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkIKHandleSetBuffer(addr, size);
}

static __inline int cpuHasSSE(void)
{
    DWORD a, b, c, d;

    if (!cpuId(CPUID_FEATURES, &a, &b, &c, &d)) return 0;
    return d >> 25 & 1;
}

DWORD frame_ticks = 33;                         /* how long a frame lasts: 33 milliseconds, or a 30th of a second in the counter's steps */
int unused_610de0 = 1;                          /* never read */

/* The whole program. Changed after it was built (0x414bbe): the jump of `if (safe_mode == SAFE_MODE_MARK)` is always taken. So the message about a
   crash and the safe graphics never come; the mark is just written again. */
// PC-EDITED 0x00414a50
int WINAPI WinMain(HINSTANCE instance, HINSTANCE unused, LPSTR command_line, int show)
{
    WNDCLASSEXA wc = { sizeof wc, CS_CLASSDC, windowProc, 0, 0, GetModuleHandleA(NULL), LoadIconA(instance, MAKEINTRESOURCEA(RESOURCE_ICON)),
        NULL, NULL, NULL, WINDOW_CLASS, NULL };
    BOOL screen_saver;
    MSG msg;
    void *addr;
    int size;
    int safe_mode;
    int rtc[2];

    /* ---- the processor, the registry, the computer */
    cpu_has_3dnow = cpuHas3DNow();
    cpu_has_sse = cpuHasSSE();
    sceVu0InitPointers();
    __try {
        settingsReadMoviePath();
        errorTextInit();
        language = settingsReadLanguage();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }

    only_one = CreateMutexA(NULL, TRUE, "Silent Hill 4 Application");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    if (language == LANG_NOT_INSTALLED) {
        MessageBoxA(main_window, error_text[LANG_ENGLISH_][ERRTEXT_NOT_INSTALLED], TITLE, MB_OK);
        CloseHandle(only_one);
        return -1;
    }

    safe_mode = settingsReadSafeMode();
    if (safe_mode == SAFE_MODE_NO_MARK) {
        if (settingsWriteSafeMode() == -1) return -1;           /* never true: it returns 0 or 1 */
#ifndef GOG_EDITS                       /* without this branch nobody is asked about safe graphics after a crash */
    } else if (safe_mode == SAFE_MODE_MARK) {
        safe_graphics = 1;
        MessageBoxA(main_window, error_text[language][ERRTEXT_CRASHED], TITLE, MB_OK);
#endif
    } else {                                    /* never reached as Konami built it: settingsReadSafeMode returns one of the two */
        settingsWriteSafeMode();
    }

    if (!checkSpec(GetDesktopWindow())) {
        CloseHandle(only_one);
        return 0;
    }

    /* ---- the window and Direct3D. BUG (original): if Direct3D does not start, the screen saver is not switched on again */
    SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
    SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0, &screen_saver, 0);
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 0, NULL, 0);
    settingsInit();
    RegisterClassExA(&wc);
    main_window = CreateWindowExA(0, WINDOW_CLASS, WINDOW_CLASS, WS_POPUP, 0, 0, d3d_width, d3d_height, GetDesktopWindow(), NULL, wc.hInstance, NULL);
    if (FAILED(d3dStart())) {
        cacheEnd();
        MessageBoxA(main_window, error_text[language][ERRTEXT_NO_DIRECTX], TITLE, MB_OK);
        DestroyWindow(main_window);
        UnregisterClassA(WINDOW_CLASS, wc.hInstance);
        return -1;
    }
    accessKeysOff();

    /* ---- the prototype's ColdInit */
    if (DataPathType() == DATA_PATH_DISC) sfTurnOnDVD(1);
    else sfTurnOnDVD(0);
    sfTurnOnSound(1);
    sfSdInit();
    adxInit();
    adxSoundInit();
    sfSoundSystemColdInit();
    sceCdReadClock(rtc);                        /* writes nothing on the PC. No harm: sgMathSrand has no effect there either */
    sgMathSrand((rtc[0] >> 8) + rtc[1]);
    InitScreenSetting();
    GameSystemColdInit();

    /* ---- the prototype's WarmInit */
    pcInputInit();
    pcSoundOpen();
    SoftResetDisable();
    sfFileInit();
    sfMemoryInit();
    sfFileLoadSetPath(sfFilePathData());
    sgDmaInit();
    sgDmaBufferInit();
    addr = sfMemoryStackAlloc(0x20000);
    sgDmaBufferSet(SG_DMA_GIF, addr, 0x20000);
    addr = sfMemoryStackAlloc(0x40000);
    sgDmaBufferSet(SG_DMA_VIF1, addr, 0x40000);
    addr = sfMemoryStackAlloc(0x10000);
    sgDmaBufferSet(SG_DMA_VIF0, addr, 0x10000);
    sgDmaSetChannel(SG_DMA_VIF0, 1, 1, 0);
    sgDmaSetChannel(SG_DMA_VIF1, 1, 1, 0);
    sgDmaSetChannel(SG_DMA_GIF, 1, 1, 0);
    sgTexManageInit();
    sgStaticTextureInit();
    sgStaticClutInit();
    sgTERenderInit();
    sgEMRenderInit();
    sgSVRenderInit();
    sgAnimeInit();
    sgAnimeStateSetFramePerSec(30.0f);
    size = sgAnimeWorkBoneNeedSize(ANIME_BONES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkBoneSetBuffer(addr, size);
    size = sgAnimeWorkIKHandleNeedSize(ANIME_IK_HANDLES);
    addr = sfMemoryStackAlloc(size);
    sgAnimeWorkIKHandleSetBuffer(addr, size);
    SetFrameBuffer();
    adxInitWarm();
    adxSoundInitWarm();
    adxFileSystemColdInit();
    sfSoundSystemHotInit();
    adxFileSystemHotInit();
    sfFileSystemLoadWarmInit();
    sfStepInit();
    pcSoundStart();
    sfPadInit();
    GamePadForceValueClear();
    sfOtInit();
    sfObjInit();
    sfFilterInit();
    sfMaphitInit();
    sfSceneInit();
    sfCameraInit();
    sfShadowInit();
    sfLightInit();
    sfCharacterInit();
    GameSystemWarmInit();

    /* ---- the window appears, and the clock for the frames starts */
    ShowWindow(main_window, SW_SHOWDEFAULT);
    UpdateWindow(main_window);
    deviceEmpty(d3d_device);
    if (QueryPerformanceFrequency(&per_second)) {
        use_counter = 1;
        frame_ticks = per_second.QuadPart / 30;
        QueryPerformanceCounter((LARGE_INTEGER *)&next_time);
    } else {
        next_time = timeGetTime();
    }
    ImmAssociateContextEx(main_window, NULL, IACE_IGNORENOCONTEXT);             /* no input method (for Japanese and the like) */
    pcItemBoxEnd();

    /* ---- the prototype's MainLoop. Each turn does one of three things: it hands on a message of Windows, waits, or runs a frame */
    memset(&msg, 0, sizeof msg);
    while (msg.message != WM_QUIT) {
        WINDOWPLACEMENT place = { 0 };

        GetWindowPlacement(main_window, &place);
        if (place.showCmd == SW_MINIMIZE || place.showCmd == SW_SHOWMINIMIZED) minimized = 1;
        else minimized = 0;

        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            keyMessage(msg);
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
            continue;
        }

        if (use_counter) QueryPerformanceCounter((LARGE_INTEGER *)&now);
        else now = timeGetTime();
        if (now <= next_time) continue;

        /* another program is in front: the window goes away, and the game stands still until it is back */
        if (d3d_fullscreen && GetForegroundWindow() != main_window) {
            if (!minimized) ShowWindow(main_window, SW_MINIMIZE);
            else Sleep(2);
            continue;
        }
        if (minimized) {
            Sleep(2);
            continue;
        }
        if (FAILED(d3dReset(0))) continue;      /* Windows has taken the Direct3D device away, and it cannot be brought back yet */
        if (!screenSizeApply()) continue;

        /* One frame. If it is a skipped one, a second follows at once, and only that is drawn. */
        for (;;) {
            if (pcFrameSkipEnable) {
                if (!pcFrameSkip) {
                    IDirect3DDevice8_BeginScene(d3d_device);
                    PauseTextureToDrawFrame();
                }
            } else {
                IDirect3DDevice8_BeginScene(d3d_device);
                PauseTextureToDrawFrame();
            }

            sfPadRead();
            mouseUpdate();
            sfOtReset();
            if (!skip_draw) MainStep();
            soundSystemMain();
            sfOtSendAll();
            if (!skip_draw) GameExecPostdrawOt();
            adxExecute();
            sfSdVSync();

            /* The player leaves the game (asked for in game_pause.c): the picture gets black, in about a second, then back to the title. */
            if (pcTitleRequest) {
                if (pcTitleRequest == PC_TITLE_ASKED) {
                    quit_fade = 0;
                    pcTitleRequest = PC_TITLE_FADE;
                } else if (pcTitleRequest == PC_TITLE_FADE) {
                    if (quit_fade < 0x80) quit_fade += 4;
                    else pcTitleRequest = PC_TITLE_NOW;
                } else if (pcTitleRequest == PC_TITLE_NOW) {
                    pcTitleRequest = PC_TITLE_NONE;
                    gameRestartMemory();
                    sfStepInit();
                    sfStepSetLevel(0, STEP_TITLE);
                    pcItemmenuDispOffNoCursor();
                    pcGaugeDispOff();
                    pcCursorDispOff();
                    GamePauseExit();
                    sfFilterAutoFadeSetTarget(0, 0);
                    sfFrameSetClearColor(0, 0, 0, 0, 0);
                    adxFileSystemHotQuit();
                    sdAllStopSpu();
                    sfSoundSystemHotInit();
                    adxFileSystemHotInit();
                    gamew.game_mode = GAME_MODE_PLAY;
                }
                sfFilterFadeBlack(quit_fade);
            }

            memset(keys_pressed, 0, sizeof keys_pressed);
            if (!pcFrameSkipEnable || !pcFrameSkip) break;
            frameSetLimit(2);                   /* without effect: nothing reads that limit (frame_time.c) */
            frame_skipped = 1;
        }
        SwapFrameBuffer();

        /* When the next frame is due. If the game is more than a frame late, it does not try to catch up. */
        if (frame_skipped) {
            frame_skipped = 0;
            next_time += frame_ticks * 2;
            if (next_time < now) next_time = now + frame_ticks * 2;
        } else {
            next_time += frame_ticks;
            if (next_time < now) next_time = now + frame_ticks;
        }
        unused_610de0 = 1;
    }

    /* ---- the end */
    screenFreeSavedWork();
    pcEmpty();
    cacheEnd();
    sfPadQuit();
    gameFreeMemory();
    SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, screen_saver, NULL, 0);
    UnregisterClassA(WINDOW_CLASS, wc.hInstance);
    accessKeysRestore();
    settingsDeleteSafeMode();
    CloseHandle(only_one);
    return 0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
