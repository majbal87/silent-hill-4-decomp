/* Runs the functions that somebody changed in the finished program after Konami, one by one, inside a program file that is loaded but not started, and
   prints what they do. edits.py builds this for each program (P.h: where its functions and variables are) and compares what comes out.
   What a function calls and what is not asked here is replaced by the small functions below. No picture, no sound, no window. */
#include <windows.h>
#include "P.h"
int _fltused = 0x9875;
typedef unsigned char u8;
typedef void (*Fn)(void);
#define AT(type, a) (*(type *)(a))

/* ---- printing without a C library */
static char line[4096]; static int len;
static void flush(void) { DWORD n; line[len++] = '\n'; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), line, len, &n, 0); len = 0; }
static void text(char *s) { while (*s) line[len++] = *s++; }
static void hex(unsigned int v) { int i; for (i = 28; i >= 0; i -= 4) line[len++] = "0123456789abcdef"[v >> i & 15]; }
static void num(int v) { char b[12]; int i = 0; if (v < 0) { line[len++] = '-'; v = -v; } do b[i++] = '0' + v % 10; while (v /= 10); while (i) line[len++] = b[--i]; }
static void val(char *n, int v) { text(" "); text(n); text(" "); num(v); }
static unsigned int sum(void *p, int n) { u8 *b = p; unsigned int h = 2166136261u; while (n--) h = (h ^ *b++) * 16777619; return h; }
static void zero(void *p, int n) { u8 *b = p; while (n--) *b++ = 0; }

/* ---- a function of the program becomes a jump to one of ours */
static void put(int a, void *f) { DWORD old; VirtualProtect((void *)a, 5, PAGE_EXECUTE_READWRITE, &old); AT(u8, a) = 0xe9; AT(int, a + 1) = (int)f - a - 5; }
static int give0(void) { return 0; }
static int give1(void) { return 1; }
static float givef(void) { return 0.0f; }
static volatile int calls[16], n_calls;          /* what was called, in order */
static void note(int n) { if (n_calls < 16) calls[n_calls++] = n; }
static void notes(void) { int i; text(" calls"); for (i = 0; i < n_calls; i++) { text(" "); num(calls[i]); } n_calls = 0; }

/* ---- places 21 and 27: the camera, for each size of the picture; as numbers its aspect and its zoom stand in camera_work */
static void camera(void)
{
    int r;
    ((Fn)F_sceVu0InitPointers)();
    for (r = 0; r < 6; r++) {
        ((char *(*)(void))F_miscOptionGetPtr)()[0x20] = r;
        zero((void *)V_camera_work, Z_camera_work); ((Fn)F_sfCameraInit)();
        text("camera, size"); num(r); text(" sum "); hex(sum((void *)V_camera_work, O_camera_work_current)); flush();          /* up to the pointer to itself */
    }
}
/* ---- place 24, and the menu that asks */
static void sizes(void)
{
    static int w[] = { 640, 800, 1024, 1280, 1600, 1920, 3840 }; int i;
    text("number of sizes:");
    for (i = 0; i < 7; i++) { AT(int, V_mode_width) = w[i]; text(" "); num(((int (*)(void))F_optionNScreenSizes)()); }
    flush();
}
/* ---- places 8 to 19 */
static void apply(void)
{
    int i, r; put(F_d3dReset, give0); AT(int, V_mode_width) = 1600;
    for (i = 0; i < 7; i++) {
        AT(int, V_screen_size) = -1; AT(int, V_screen_size_wanted) = i; r = ((int (*)(void))F_screenSizeApply)();
        text("size "); num(i); val("gives", r); val("width", AT(int, V_d3d_width)); val("height", AT(int, V_d3d_height)); val("size", AT(int, V_screen_size)); flush();
    }
}
/* ---- places 1 to 3: a card with many modes. The function takes d3d in edi */
static int mode[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 960 }, { 1280, 1024 }, { 1600, 1200 }, { 1920, 1080 }, { 2048, 1536 }, { 2560, 1920 }, { 3200, 2400 }, { 3840, 2160 }, { 3840, 2880 }, { 3904, 2928 }, { 4096, 3072 } };
static UINT __stdcall mode_count(void *t, UINT a) { return 14; }
static HRESULT __stdcall mode_enum(void *t, UINT a, UINT n, int *m) { m[0] = mode[n][0]; m[1] = mode[n][1]; m[2] = 60 + n; m[3] = 22; return 0; }
static void *d3d_table[32], *d3d_object = d3d_table;
static int list_modes(void *d3d, int f) { int r; __asm { push edi } __asm { mov edi, d3d } __asm { mov eax, f } __asm { call eax } __asm { pop edi } __asm { mov r, eax } return r; }
static void modes(void)
{
    d3d_table[6] = mode_count; d3d_table[7] = mode_enum; AT(int, V_n_modes) = 0;
    text("modes:"); val("widest", list_modes(&d3d_object, F_d3dListModes)); val("taken", AT(int, V_n_modes)); val("rate", AT(int, V_highest_rate)); flush();          /* video_memory is 0, see check() */
}
/* ---- places 5 and 6: the volume that DirectSound would get */
static volatile int got;
static HRESULT __stdcall set_volume(void *t, LONG v) { got = v; return 0; }
static HRESULT __stdcall set_pan(void *t, LONG v) { return 0; }
static void *buffer_table[32], *buffer = buffer_table;
static u8 pack[0x2100], streams[0x2d8200];
static void call_this(int f, void *self, int n, int a, int b, int c)
{
    if (n == 3) { __asm { push c } __asm { push b } }
    __asm { push a }
    __asm { mov ecx, self }
    __asm { mov eax, f }
    __asm { call eax }
}
static void volume(void)
{
    int o, v; buffer_table[15] = set_volume; buffer_table[16] = set_pan; AT(void *, pack + 0x10fc) = &buffer; AT(void *, streams + 0x2d80d0) = &buffer;
    for (o = 0; o < 3; o++) {
        AT(int, pack + 0x1ffc) = o; AT(int, streams) = o; text("effects, output "); num(o);
        for (v = 0; v >= -10000; v -= 625) { got = 1; call_this(F_SoundPack_setVolume, pack, 3, 0, v, 63); text(" "); num(got); } flush();
        text("music, output "); num(o);
        for (v = 0; v >= -10000; v -= 625) { got = 1; AT(int, streams + 0x12c010) = v; call_this(F_SoundStreams_applyVolume, streams, 1, 0, 0, 0); text(" "); num(got); } flush();
    }
}
/* ---- place 26: which of the fifteen hauntings begins, 60,000 times; rand() as in Microsoft's rand.c */
static volatile unsigned int seed;
static int my_rand(void) { return ((seed = seed * 214013 + 2531011) >> 16) & 0x7fff; }
static void hauntings(void)
{
    int i, k, c[15]; unsigned int h = 1; zero(c, sizeof c); put(F_rand, my_rand); put(F_GameItemBoxNumberSum, give1); put(F_PhenomSofaStart, give0); put(F_PhenomAddTimer, give0);
    AT(int, V_gamew + 0x170) = 100000; seed = 4;
    for (i = 0; i < 320; i++) AT(u8, V_event_flag + i) = i & 1 ? 0xff : 0x7e;          /* most things have happened */
    for (i = 0; i < 60000; i++) {
        zero((void *)V_pw, Z_pw); AT(int, V_pw_frame) = 1; ((Fn)F_PhenomUpdate)();
        for (k = 0; k < 15; k++) if (AT(int, V_pw + 0x40 * k + O_pw_stat) == 1) { c[k]++; h = h * 31 + k; }
    }
    text("hauntings:"); for (k = 0; k < 15; k++) { text(" "); num(c[k]); } text(" order "); hex(h); flush();
}
/* ---- place 25: the mouse goes up and down, with "reverse" off and on */
static volatile int dy;
static int my_dy(void) { return dy; }
static void mouse(void)
{
    static int zeros[] = { F_mouseMovedX, F_mouseRight, F_sfPadGet, F_sfPadGetTrigger, F_GamePadChk, F_Camera3ldkEventIsActive, F_pcPlayer3ldkIsFocus, F_pcPlayer3ldkIsEvent };
    static int floats[] = { F_GamePadGetAnalogLY, F_GamePadGetAnalogLX, F_GamePadGetAnalogRY, F_GamePadGetAnalogRX }; int i, r;
    for (i = 0; i < 8; i++) put(zeros[i], give0);
    for (i = 0; i < 4; i++) put(floats[i], givef);
    put(F_mouseMovedY, give1); put(F_mouseDY, my_dy); zero((void *)V_gamew, 0x200);
    for (r = 0; r < 2; r++) {
        ((char *(*)(void))F_miscOptionGetPtr)()[0x16] = r; text("mouse, reverse "); num(r);
        for (dy = -60; dy <= 60; dy += 15) { text(" "); hex(sum(((void *(*)(void))F_Player3ldkGetUIWork)(), Z_p3ldk_ui_work)); } flush();
    }
}
/* ---- place 22: which frames of a demo are left out */
static void frames(void)
{
    static int end = 0; int i, k, s; put(F_GamePauseSet, give0); put(F_GamePauseMain, give0); put(F_GamePadForceValueUpdate, give0); put(F_Player3ldkRecoverLife, give0); put(F_sfStepSet, give0); put(F_GameCommonMapDrawStatus, give1);
    for (i = 0; i < 3; i++) AT(void *, V_game_flow + 4 * i) = &end;
    AT(int, V_pcFrameSkipEnable) = 1; AT(int, V_gamew + 0x1c0) = 1; text("frames of a demo left out, stage by stage:");
    for (s = 1; s < 12; s++) { AT(int, V_gamew + 0x30) = s; text(" "); for (k = 0; k < 4; k++) { ((Fn)F_GamePlay)(); num(AT(int, V_pcFrameSkip)); } } flush();
}
/* ---- place 23: what "Default" on the brightness screen gives; by the pad's button, and by the line of the menu */
static volatile int rep, enter;
static int my_rep(int n) { return rep; }
static int my_trigger(int n, int key) { return enter && key == 0x11; }
static void brightness(int v) { text(" brightness "); num(v); }
static void contrast(int v) { text(" contrast "); num(v); }
static void defaults(void)
{
    put(F_GamePadGetRepForMenu, my_rep); put(F_GamePadChkTrg, my_trigger); put(F_pcOptScreenIsBrightness, give1); put(F_mouseInAreaF, give0); put(F_mouseLeftPressed, give0); put(F_mouseRightPressed, give0);
    put(F_mouseMoved, give0); put(F_OptBrightnessToSystem, brightness); put(F_OptContrastToSystem, contrast); put(F_sfSeSysCallEx, give0);
    text("default by the button:"); rep = 0x80; ((Fn)F_OptBrightnessHandle)(); text(" kept "); hex(sum((void *)V_scr_info, Z_scr_info)); flush();
    text("default by the line:"); rep = 0; enter = 1; AT(int, V_scr_info + O_scr_info_sel) = 2; ((Fn)F_OptBrightnessHandle)(); text(" kept "); hex(sum((void *)V_scr_info, Z_scr_info)); flush();
}
/* ---- place 7: CheckSpec.dll (a false one of ours, that reports a very fast processor) is loaded and not asked */
static void my_split(char *path, char *drive, char *folder, char *n, char *e) { char *p = path, *q = folder; drive[0] = 0; while (*p) { *q++ = *p; if (*p++ == '\\') folder = q; } *folder = 0; }      /* the C library's wants the start-up's work */
static void check(void)
{
    int r; put(F__splitpath, my_split); r = ((int (*)(void *))F_checkSpec)(0); text("check of the PC:"); val("says", r); val("cpu_class", AT(int, V_cpu_class)); val("video_memory", AT(int, V_video_memory)); flush();
}
/* ---- place 4: what happens after the device was reset, in order. 1 the shadow's texture, 2 the camera, 3 the targets */
static void reset_shadow(void) { note(1); }
static void reset_camera(void) { note(2); }
static void reset_targets(int w, int h) { note(3); }
static HRESULT __stdcall dev_d3d(void *t, void **p) { *p = &d3d_object; return 0; }
static HRESULT __stdcall dev_mode(void *t, UINT a, int *m) { m[0] = 1; return 0; }
static HRESULT __stdcall dev_reset(void *t, void *p) { note(9); return 0; }
static ULONG __stdcall dev_release(void *t) { return 1; }
static void *dev_table[100], *dev_object = dev_table;
static void device(void)
{
    static int zeros[] = { F_soundStopForDevice, F_effectFreeTextures, F_cacheReleaseAll, F_gammaSet, F_gammaGet, F_effectMakeTextures, F_d3dInitStates }; int i;
    for (i = 0; i < 7; i++) put(zeros[i], give0);
    put(F_sfShadowInit, reset_shadow); put(F_sfCameraInit, reset_camera); put(F_screenCreateTargets, reset_targets);
    d3d_table[2] = dev_release; d3d_table[8] = dev_mode; dev_table[2] = dev_release; dev_table[6] = dev_d3d; dev_table[14] = dev_reset; AT(void *, V_d3d_device) = &dev_object;
    n_calls = 0; ((int (*)(int))F_d3dReset)(1); text("device reset:"); notes(); flush(); AT(int, V_d3d_device) = 0;
}
/* ---- place 20: the last run broke off ("SafeMode" is still there). 4 the message, 5 the mark is written, 6 the check of the PC, where the start ends here */
static int safe_message(void) { note(4); return 1; }
static int __stdcall my_message(void *w, char *t, char *c, UINT k) { note(4); return 1; }
static int my_mark(void) { note(5); return 1; }
static int my_check(void *w) { note(6); return 0; }
static void *__stdcall my_icon(void *i, char *n) { return 0; }
static void *__stdcall my_window(void) { return 0; }
static void start(void)
{
    DWORD old; VirtualProtect((void *)I_first, I_last - I_first + 4, PAGE_READWRITE, &old);
    AT(void *, I_MessageBoxA) = my_message; AT(void *, I_LoadIconA) = my_icon; AT(void *, I_GetDesktopWindow) = my_window;
    put(F_settingsReadMoviePath, give0); put(F_errorTextInit, give0); put(F_settingsReadLanguage, give0); put(F_settingsReadSafeMode, give1); put(F_settingsWriteSafeMode, my_mark); put(F_checkSpec, my_check);
    n_calls = 0; ((int (__stdcall *)(void *, void *, char *, int))F_WinMain)((void *)0x400000, 0, "", 1); text("start after a crash:"); notes(); val("safe_graphics", AT(int, V_safe_graphics)); flush();
}

BOOL __stdcall entry(void *self, DWORD why, void *x)
{
    if (why != DLL_PROCESS_ATTACH) return 1;
    camera(); sizes(); modes(); volume(); hauntings(); mouse(); frames(); defaults(); check(); device(); apply(); start();
    text("end"); flush(); return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
