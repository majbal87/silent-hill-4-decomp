/* CheckSpec.dll: looks at the computer. Seven functions, each for one part of it; CheckSpec.h says how they are called and what they fill in. They only
   say what is there. Whether that is enough the caller decides.

   DirectX 8 is asked through checkdx.dll, which is loaded for the moment: so this library can be loaded where DirectX 8 is missing.

   Two calls of FreeLibrary were taken out after the library was built (CheckCtrl, CheckSoundDevice). Here they stand as Konami wrote them. */
#include "stdafx.h"
#include <stdlib.h>
#include <atlstr.h>
#include <mmsystem.h>
#include <ddraw.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <dsound.h>
#define CHECKSPEC_EXPORTS
#include "CheckSpec.h"
#pragma comment(lib, "dxguid.lib")

/* what checkdx.dll can make: numbers for createByCheckdx and places in `loaded` */
#define MAKE_D3D 1
#define MAKE_INPUT 2
#define MAKE_SOUND_ID 3

static HMODULE loaded[4];               /* checkdx.dll, once for each thing it has made; 0 is not used */

// PC 0x10001020
BOOL APIENTRY DllMain(HANDLE module, DWORD reason, LPVOID reserved)
{
    return TRUE;
}

/* DirectInput has found a device of the kind that was asked for. One is enough. */
// PC 0x10001030
static BOOL CALLBACK deviceFound(LPCDIDEVICEINSTANCE device, LPVOID found)
{
    *(int *)found = TRUE;
    return DIENUM_STOP;
}

/* Loads checkdx.dll from the program's folder and has it make something (MAKE_...). Returns that, or NULL: no checkdx.dll, or DirectX 8 is missing or
   refused. The library stays loaded as long as the thing is used; then freeCheckdx. */
// PC 0x10001040
void *createByCheckdx(int kind)
{
    void *made = NULL;
    char path[MAX_PATH] = "";
    char drive[4] = "";
    char folder[MAX_PATH] = "";
    HMODULE dll;

    GetModuleFileName(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "checkdx.dll");
    dll = LoadLibrary(path);
    if (!dll) return NULL;

    if (kind == MAKE_D3D) {
        void *(*create)() = (void *(*)())GetProcAddress(dll, "CreateD3D");
        if (create) made = create();
    } else if (kind == MAKE_INPUT) {
        void *(*create)() = (void *(*)())GetProcAddress(dll, "CreateDI");
        if (create) made = create();
    } else if (kind == MAKE_SOUND_ID) {
        void *(*create)() = (void *(*)())GetProcAddress(dll, "GetDSDeviceID");
        if (create) made = create();
    }
    if (!made) {
        FreeLibrary(dll);
        dll = NULL;
    }
    loaded[kind] = dll;
    return made;
}

/* expanded wherever it is called; the library has no function of its own for it */
void freeCheckdx(int kind)
{
    FreeLibrary(loaded[kind]);
    loaded[kind] = NULL;
}

/* ---------------------------------------------------------------- the processor */

/* Counts the processor's cycles while Windows' clock makes 1000 steps. Returns millions of cycles in a second, 0 without such a clock. The result is
   raised by 0.2 per cent; the code does not say why. */
// PC 0x100011c0
DWORD measureMhz()
{
    LARGE_INTEGER start = { 0 }, now = { 0 }, frequency = { 0 };
    DWORD first = 0, last = 0;

    if (!QueryPerformanceFrequency(&frequency)) return 0;
    QueryPerformanceCounter(&start);
    now = start;
    __asm {
        rdtsc
        mov first, eax
    }
    while (now.LowPart - start.LowPart < 1000) {
        QueryPerformanceCounter(&now);
        __asm {
            rdtsc
            mov last, eax
        }
    }
    double cycles = last - first;
    double steps = (now.LowPart - start.LowPart) * 1000000;
    return (DWORD)(cycles * 1.002f / (steps / (double)frequency.LowPart));
}

/* Measures a hundred times, because another program can take time away in between.

   BUG (original): the largest is meant, but max() is a macro and names measureMhz() twice. The first measurement is compared, a second one is kept, and
   that can be smaller than what stood in `best` before. */
// PC 0x100012b0
DWORD bestMhz()
{
    DWORD best = 0;

    for (int i = 0; i < 100; i++) best = max(best, measureMhz());
    return best;
}

/* The instruction cpuid: `function` says what is asked, the answer is what the four registers hold behind it. Returns 0 if the processor does not know
   the instruction; then *a to *d get what happened to stand on the stack. */
// PC 0x100012e0
int askCpuid(DWORD function, DWORD *a, DWORD *b, DWORD *c, DWORD *d)
{
    int ok = 1;
    volatile DWORD ra, rb, rc, rd;

    __asm pushad
    __try {
        __asm {
            xor edx, edx
            mov eax, function
            cpuid
            mov ra, eax
            mov rb, ebx
            mov rc, ecx
            mov rd, edx
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    *a = ra;
    *b = rb;
    *c = rc;
    *d = rd;
    __asm popad
    return ok;
}

// PC 0x10001380
CHECKSPEC_API void CheckCPU(CheckCpuResult *cpu)
{
    if (!cpu || cpu->size != sizeof *cpu) return;

    /* 12 letters in the registers b, d, c */
    DWORD maker[4] = { 0 };
    if (askCpuid(0, &maker[3], &maker[0], &maker[2], &maker[1])) {
        ((DWORD *)cpu->maker)[0] = maker[0];
        ((DWORD *)cpu->maker)[1] = maker[1];
        ((DWORD *)cpu->maker)[2] = maker[2];
    }

    /* the name comes in three parts of 16 letters; text[4] ends each */
    DWORD text[5] = { 0 };
    if (askCpuid(0x80000002, &text[0], &text[1], &text[2], &text[3])) strcat(cpu->name, (char *)text);
    memset(text, 0, sizeof text);
    if (askCpuid(0x80000003, &text[0], &text[1], &text[2], &text[3])) strcat(cpu->name, (char *)text);
    memset(text, 0, sizeof text);
    if (askCpuid(0x80000004, &text[0], &text[1], &text[2], &text[3])) strcat(cpu->name, (char *)text);

    /* cpuid tells about the processor; that Windows lets it run SSE only a try shows */
    __try {
        __asm orps xmm0, xmm0
        cpu->sse_works = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }

    DWORD unused, features = 0;
    if (askCpuid(1, &unused, &unused, &unused, &features)) {
        cpu->sse = features & 0x02000000;
        cpu->mmx = features & 0x00800000;
    }
    cpu->mhz = bestMhz();
}

/* ---------------------------------------------------------------- memory, controls, sound */

// PC 0x100015b0
CHECKSPEC_API void CheckMemory(CheckMemoryResult *memory)
{
    MEMORYSTATUS status = { 0 };

    if (!memory || memory->size != sizeof *memory) return;
    GlobalMemoryStatus(&status);
    memory->total = status.dwTotalPhys;
    memory->free = status.dwAvailPhys;
}

// PC-EDITED 0x10001600
CHECKSPEC_API void CheckCtrl(CheckCtrlResult *control)
{
    int found;

    if (!control || control->size != sizeof *control) return;
    IDirectInput8 *input = (IDirectInput8 *)createByCheckdx(MAKE_INPUT);
    if (input) {
        found = 0;
        input->EnumDevices(DI8DEVCLASS_KEYBOARD, deviceFound, &found, DIEDFL_ATTACHEDONLY);
        control->keyboard = found;
        found = 0;
        input->EnumDevices(DI8DEVCLASS_GAMECTRL, deviceFound, &found, DIEDFL_ATTACHEDONLY);
        control->pad = found;
        input->Release();
        freeCheckdx(MAKE_INPUT);
    }
}

// PC-EDITED 0x10001690
CHECKSPEC_API void CheckSoundDevice(CheckSoundResult *sound)
{
    if (!sound || sound->size != sizeof *sound) return;
    GUID *id = (GUID *)createByCheckdx(MAKE_SOUND_ID);
    if (id) sound->found = GUID_NULL != *id;
    freeCheckdx(MAKE_SOUND_ID);
}

/* ---------------------------------------------------------------- DirectX and Windows */

/* A key of HKEY_LOCAL_MACHINE to read from. It is not closed at the end: there is no destructor, and the two functions that use it do not call close().
   ORDER: open, read, close, query. The order of the imports' names and of the functions in the library shows it. */
class RegistryKey {
    HKEY key;
    DWORD length;                       /* of the last value read, in bytes */
public:
    RegistryKey() { key = NULL; length = 0; }
    void open(LPCTSTR path);
    void read(LPCTSTR name, void *to, DWORD size);
    void close();
    LONG query(LPCTSTR name, DWORD type, BYTE *to, DWORD size);
};

// PC 0x100016f0
void RegistryKey::open(LPCTSTR path)
{
    close();
    RegOpenKey(HKEY_LOCAL_MACHINE, path, &key);
}

/* Reads a text of at most `size` bytes. Whether it worked is not said. */
// PC 0x10001720
void RegistryKey::read(LPCTSTR name, void *to, DWORD size)
{
    query(name, REG_SZ, (BYTE *)to, size);
}

/* these two are expanded where they are called; the library has no function of their own */
void RegistryKey::close()
{
    if (key) {
        RegCloseKey(key);
        key = NULL;
    }
}

LONG RegistryKey::query(LPCTSTR name, DWORD type, BYTE *to, DWORD size)
{
    length = size;
    return RegQueryValueEx(key, name, NULL, &type, to, &length);
}

// PC 0x10001760
CHECKSPEC_API void CheckDirectX(CheckDirectXResult *directx)
{
    RegistryKey key;
    char unused[0x20];                  /* MATCH: the function guards its stack as if it had such an array; nothing uses one */

    if (!directx || directx->size != sizeof *directx) return;
    key.open("SOFTWARE\\Microsoft\\DirectX");
    key.read("Version", directx->text, sizeof directx->text);

    HMODULE dll = LoadLibrary("dsetup.dll");
    if (dll) {
        int (WINAPI *getVersion)(DWORD *, DWORD *) = (int (WINAPI *)(DWORD *, DWORD *))GetProcAddress(dll, "DirectXSetupGetVersion");
        if (getVersion) {
            DWORD version = 0, revision = 0;
            if (getVersion(&version, &revision)) {
                directx->version = version;
                directx->revision = revision;
            }
        }
        FreeLibrary(dll);
    } else {
        directx->no_dsetup = 1;
    }
}

// PC 0x10001860
CHECKSPEC_API void CheckOS(CheckOSResult *os)
{
    RegistryKey key;

    if (!os || os->size != sizeof *os) return;
    OSVERSIONINFO info = { sizeof info };
    if (!GetVersionEx(&info)) {         /* asks again with the same size: the first try was probably meant for the longer OSVERSIONINFOEX */
        info.dwOSVersionInfoSize = sizeof info;
        GetVersionEx(&info);
    }
    os->version = info.dwMajorVersion * 10 + info.dwMinorVersion;
    switch (info.dwPlatformId) {
    case VER_PLATFORM_WIN32_WINDOWS:
        os->nt = 0;
        key.open("SOFTWARE\\Microsoft\\Windows\\CurrentVersion");
        key.read("ProductName", os->name, sizeof os->name);
        break;
    case VER_PLATFORM_WIN32_NT:
        os->nt = 1;
        key.open("SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion");
        key.read("ProductName", os->name, sizeof os->name);
        break;
    default:
        strcpy(os->name, "Unknown Windows");
        break;
    }
}

/* ---------------------------------------------------------------- the video card */

/* Fills everything in but `text`. What is missing is also collected as words, which nobody ever sees: `missing` is thrown away at the end. */
// PC 0x10001b80
CHECKSPEC_API void CheckVideoAccelerator(CheckVideoResult *video)
{
    CString missing;

    if (!video || video->size != sizeof *video) return;
    IDirect3D8 *d3d = (IDirect3D8 *)createByCheckdx(MAKE_D3D);
    if (!d3d) return;

    D3DADAPTER_IDENTIFIER8 card;
    d3d->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &card);
    strcpy(video->name, card.Description);
    video->whql = card.WHQLLevel;

    D3DCAPS8 caps;
    d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    WORD vertex = LOWORD(caps.VertexShaderVersion);
    WORD pixel = LOWORD(caps.PixelShaderVersion);
    video->vertex_shader = vertex;
    video->pixel_shader = pixel;
    BYTE pixel_major = HIBYTE(pixel);
    video->caps = caps;
    if (HIBYTE(vertex) < 1 || LOBYTE(vertex) < 1) missing += "VertexShader 1.1 not support";
    if (pixel_major < 1) missing += "PixelShader 1.1 not support";
    if (!(caps.TextureCaps & D3DPTEXTURECAPS_NONPOW2CONDITIONAL)) missing += "Non Pow2 texture not support";

    /* all of it with a picture of 32 bits. The words about DXT say "Stencil buffer", copied from the line above; textures are meant */
    HRESULT hr;
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, D3DFMT_D24S8);
    if (FAILED(hr)) missing += "Stencil buffer not support";
    video->has_stencil = SUCCEEDED(hr);
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT1);
    if (FAILED(hr)) missing += "Stencil buffer not DXT1";
    video->has_dxt1 = SUCCEEDED(hr);
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT2);
    if (FAILED(hr)) missing += "Stencil buffer not DXT2";
    video->has_dxt2 = SUCCEEDED(hr);
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT3);
    if (FAILED(hr)) missing += "Stencil buffer not DXT3";
    video->has_dxt3 = SUCCEEDED(hr);
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT4);
    if (FAILED(hr)) missing += "Stencil buffer not DXT4";
    video->has_dxt4 = SUCCEEDED(hr);
    hr = d3d->CheckDeviceFormat(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_DXT5);
    if (FAILED(hr)) missing += "Stencil buffer not DXT5";
    video->has_dxt5 = SUCCEEDED(hr);
    d3d->Release();

    /* Direct3D 8 does not say how much memory the card has. DirectDraw does.

       If Initialize fails, `draw` is not released. */
    IDirectDraw7 *draw = NULL;
    CoInitialize(NULL);
    if (SUCCEEDED(CoCreateInstance(CLSID_DirectDraw, NULL, CLSCTX_ALL, IID_IDirectDraw7, (void **)&draw))) {
        if (SUCCEEDED(draw->Initialize(NULL))) {
            DDCAPS hardware = { sizeof hardware };
            DDCAPS software = { sizeof software };
            draw->GetCaps(&hardware, &software);
            video->memory = hardware.dwVidMemTotal;
            video->memory_free = hardware.dwVidMemFree;
            draw->Release();
        }
    }
    CoUninitialize();
    freeCheckdx(MAKE_D3D);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
