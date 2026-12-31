/* What the Xbox version asks of the console beside picture and sound: gamepads, films, saved games, memory, settings; and the start. All that the game calls of Microsoft's libraries is answered in this file,
   in nothing.c, sound.cpp, picture.cpp and shared/system.c. How to start the program: port/shared/start.c. */
#include "xbox_d3d.h"
#include "xbox_dsound.h"
#include "xbox_xmv.h"
#include "trial.h"

/* ---------------------------------------------------------------- the start: the game's own main (xbox/src/pc/main.c), which never returns. The program ends in D3DDevice_Swap (picture.cpp) */
extern "C" void sh4_main(void);
#undef main
int main(int argc, char **argv) { trial_begin(argc, argv); sh4_main(); }

extern "C" {
/* ---------------------------------------------------------------- one gamepad in the first socket. Only its left stick is ever moved */
char XDEVICE_TYPE_GAMEPAD_TABLE[4];
DWORD XGetDevices(void *type) { return 1; }
BOOL XGetDeviceChanges(void *type, DWORD *inserted, DWORD *removed) { *inserted = *removed = 0; return 0; }
HANDLE XInputOpen(void *type, DWORD port, DWORD slot, void *polling) { return port ? 0 : XDEVICE_TYPE_GAMEPAD_TABLE; }
DWORD XInputGetState(HANDLE device, XbPadState *state) { short x, y; memset(state, 0, sizeof(*state)); trial_stick(&x, &y); state->pad.stick_lx = x; state->pad.stick_ly = y; return 0; }

/* ---------------------------------------------------------------- films: 60 empty frames, without sound */
static int film_frame;
HRESULT XMVDecoder_CreateDecoderForPackets(DWORD flags, void *first_packet, DWORD context, XmvGetPacket get, XmvReleasePacket release, XMVDecoder **decoder) { film_frame = 0; *decoder = (XMVDecoder *)&film_frame; return S_OK; }
void XMVDecoder_GetVideoDescriptor(XMVDecoder *decoder, XmvVideoDesc *desc) { memset(desc, 0, sizeof(*desc)); desc->width = 640; desc->height = 480; }
HRESULT XMVDecoder_GetNextFrame(XMVDecoder *decoder, IDirect3DSurface8 *surface, DWORD *result, void *unused) { *result = ++film_frame < 60 ? XMV_FRAME_NEW : XMV_FRAME_END; return S_OK; }

/* ---------------------------------------------------------------- saved games: there are none, and none can be made */
HANDLE XFindFirstSaveGame(const char *root, SavedGameFound *found) { return INVALID_HANDLE_VALUE; }
DWORD XCreateSaveGame(const char *root, const WCHAR *name, DWORD how, DWORD flags, char *path, unsigned int path_size) { return 5; }          /* any number but ERROR_SUCCESS */
HANDLE XCalculateSignatureBegin(DWORD flags) { return INVALID_HANDLE_VALUE; }
DWORD XGetDiskClusterSizeA(const char *root) { return 0x4000; }

/* ---------------------------------------------------------------- memory, disc, settings */
void *XPhysicalAlloc(DWORD size, DWORD address, DWORD alignment, DWORD protect) { return window_memory(size); }
void XPhysicalFree(void *address) {}
DWORD XGetDiskSectorSizeA(const char *root) { return 0x800; }
DWORD XGetLanguage(void) { return CONSOLE_ENGLISH; }
DWORD XGetAudioFlags(void) { return 0; }
}

/* texts of 16-bit letters: the Mac's own functions take 32 bits */
size_t standin_wcslen(const WCHAR *s) { size_t n = 0; while (s[n]) n++; return n; }
WCHAR *standin_wcscpy(WCHAR *to, const WCHAR *from) { WCHAR *t = to; while ((*t++ = *from++)) {} return to; }
int standin_wcscmp(const WCHAR *a, const WCHAR *b) { while (*a && *a == *b) a++, b++; return *a - *b; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
