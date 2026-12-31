/* drc.dll: reads the player's keys from input.ini. Its only function of its own is GetPAM; the game calls it (padConfigRead and readConfig in
   src/pc/input.cpp) and so does SH4Config.exe (inputLoad in its Input.cpp).

   input.ini has two lines for each of the 27 actions, "KB_<action>=<code>" for the key and "PAD_<action>=<code>" for the part of a game pad. GetPAM reads
   the whole file, takes it apart line by line and looks the names up in two tables.

   The five other exports belong to a COM library. This one contains no COM object; they are what the project wizard of Visual Studio .NET 2003 makes. */
#include "stdafx.h"
#include "resource.h"
#include <atlcoll.h>
#include <atlfile.h>

#define EXPORT extern "C" __declspec(dllexport)
#define N_ACTIONS 27
#define N_CODES (N_ACTIONS * 2)
#define N_KEYS 144

/* the names in input.ini, two for each action: at an even place the key's, behind it the pad's */
static LPCTSTR ini_names[N_CODES] = {
    "KB_MoveForward", "PAD_MoveForward", "KB_MoveBackward", "PAD_MoveBackward", "KB_MoveLeft", "PAD_MoveLeft", "KB_MoveRight", "PAD_MoveRight",
    "KB_TurnRight", "PAD_TurnRight", "KB_TurnLeft", "PAD_TurnLeft", "KB_Up", "PAD_Up", "KB_Down", "PAD_Down", "KB_Left", "PAD_Left",
    "KB_Right", "PAD_Right", "KB_Enter", "PAD_Enter", "KB_Action", "PAD_Action", "KB_Cancel", "PAD_Cancel", "KB_SkipDemo", "PAD_SkipDemo",
    "KB_Pause", "PAD_Pause", "KB_Pose", "PAD_Pose", "KB_Evade", "PAD_Evade", "KB_RearCamera", "PAD_RearCamera", "KB_Run", "PAD_Run",
    "KB_ScrapBook", "PAD_ScrapBook", "KB_Map", "PAD_Map", "KB_Item", "PAD_Item", "KB_Iteminfo", "PAD_Iteminfo", "KB_CameraLeft", "PAD_CameraLeft",
    "KB_CameraRight", "PAD_CameraRight", "KB_CameraUp", "PAD_CameraUp", "KB_CameraDown", "PAD_CameraDown"
};

/* Keys can also be given by name: the names and DirectInput's numbers for them. "-" and "/" stand here twice; the later one counts, the key of the number
   pad. */
static LPCTSTR key_names[N_KEYS] = {
    "Escape", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "Back", "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "Return",
    "LControl", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "Grave", "LShift", "\\", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "RShift", "*",
    "LMenu", "Space", "Capital", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "NumLock", "Scroll", "NumPad7", "NumPad8", "NumPad9", "-",
    "NumPad4", "NumPad5", "NumPad6", "+", "NumPad1", "NumPad2", "NumPad3", "NumPad0", "Decimal", "OEM_102", "F11", "F12", "F13", "F14", "F15", "Kana",
    "ABNT_C1", "Convert", "NoConvert", "YEN", "ABNT_C2", "NumPadEquals", "PrevTrack", "AT", "Colon", "UnderLine", "Kanji", "Stop", "AX", "UnLabeled",
    "NextTrack", "NumPadEnter", "RControl", "Mute", "Calculator", "PlayPause", "MediaStop", "VolumeDown", "VolumeUp", "WebHome", "NumPadComma", "/", "SysRq",
    "RMenu", "Pause", "Home", "Up", "PgUp", "Left", "Right", "End", "Down", "PgDn", "Insert", "Delete", "LWin", "RWin", "Apps", "Power", "Sleep", "Wake",
    "WebSearch", "WebFavorites", "WebRefresh", "WebStop", "WebForward", "WebBack", "MyComputer", "Mail", "MediaSelect"
};
static DWORD key_codes[N_KEYS] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a,
    0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34,
    0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
    0x4f, 0x50, 0x51, 0x52, 0x53, 0x56, 0x57, 0x58, 0x64, 0x65, 0x66, 0x70, 0x73, 0x79, 0x7b, 0x7d, 0x7e, 0x8d, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x99, 0x9c, 0x9d, 0xa0, 0xa1, 0xa2, 0xa4, 0xae, 0xb0, 0xb2, 0xb3, 0xb5, 0xb7, 0xb8, 0xc5, 0xc7, 0xc8, 0xc9, 0xcb, 0xcd, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xdb,
    0xdc, 0xdd, 0xde, 0xdf, 0xe3, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed
};

/* ---------------------------------------------------------------- the frame of the library */

/* Konami very likely had one statement here, [module(dll, uuid = "{4C11B0E7-3D50-489C-9998-B318F1C25781}", name = "drc")], as the project wizard writes it. The
   compiler then lets a helper, atlprov.dll, add what stands from here to the next line of dashes. That is why the file also gives out DllMain, which nobody asks
   for: the five #pragma lines are that helper's. It does not run here, so its text is written out. The number is that of the library's description (type
   library), which every COM library has; the file holds no such description. */
#pragma comment(linker, "/EXPORT:DllMain=_DllMain@12,PRIVATE")
#pragma comment(linker, "/EXPORT:DllRegisterServer=_DllRegisterServer@0,PRIVATE")
#pragma comment(linker, "/EXPORT:DllUnregisterServer=_DllUnregisterServer@0,PRIVATE")
#pragma comment(linker, "/EXPORT:DllGetClassObject=_DllGetClassObject@12,PRIVATE")
#pragma comment(linker, "/EXPORT:DllCanUnloadNow=_DllCanUnloadNow@0,PRIVATE")

struct __declspec(uuid("4C11B0E7-3D50-489C-9998-B318F1C25781")) drc;

class CdrcModule : public CAtlDllModuleT<CdrcModule> {
public:
    DECLARE_LIBID(__uuidof(drc))
};
CdrcModule _AtlModule;

// PC 0x10001670
STDAPI DllCanUnloadNow()
{
    return _AtlModule.DllCanUnloadNow();
}

// PC 0x10001690
extern "C" BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    return _AtlModule.DllMain(reason, reserved);
}

// PC 0x10002cb0
STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, LPVOID *object)
{
    return _AtlModule.DllGetClassObject(clsid, iid, object);
}

// PC 0x10003140
STDAPI DllRegisterServer()
{
    return _AtlModule.DllRegisterServer();
}

// PC 0x10003170
STDAPI DllUnregisterServer()
{
    return _AtlModule.DllUnregisterServer();
}

/* ---------------------------------------------------------------- input.ini */

#define VALUE_OTHER 0
#define VALUE_DIGITS 1
#define VALUE_HEX 2                     /* "0x" or "0X", then letters or digits */
#define VALUE_LETTERS 3

/* What a value looks like (VALUE_...). An empty one counts as digits.
   strnicmp, and stricmp below, by their old names, without the line in front: that brings oldnames.lib into the link, and the file shows it. */
// PC 0x100025b0
int valueKind(CString &value)
{
    bool ok;
    int i;

    if (value.GetLength() > 2 && strnicmp(value, "0x", 2) == 0) {
        ok = true;
        for (i = 2; i < value.GetLength(); i++) {
            if (!IsCharAlphaNumeric(value[i])) {
                ok = false;
                break;
            }
        }
        if (ok) return VALUE_HEX;
    }
    ok = true;
    for (i = 0; i < value.GetLength(); i++) {
        if (!isdigit(value[i])) {
            ok = false;
            break;
        }
    }
    if (ok) return VALUE_DIGITS;
    ok = true;
    for (i = 0; i < value.GetLength(); i++) {
        if (!IsCharAlpha(value[i])) {
            ok = false;
            break;
        }
    }
    if (ok) return VALUE_LETTERS;
    return VALUE_OTHER;
}

/* STAND-IN: nothing calls this function, and the linker removes it. Of functions with the same bytes the linker keeps one, and which one depends on how many it
   gets. With this one more it keeps the original's copies. So Konami's project very likely had something here that the linker removed; what, nobody can know. */
int spare(CString &value)
{
    return value.GetLength() + 1;
}

/* Takes a line "name = value;" apart. The spaces around both and the semicolon may be missing. Returns false if there is no "=". */
// PC 0x100031a0
bool splitLine(CString line, CString &name, CString &value)
{
    int at = line.Find('=');

    if (at == -1) return false;
    name = line.Left(at).Trim();
    value = line.Mid(at + 1).Trim();
    if (!value.IsEmpty() && value.Right(1) == ";") value.ReleaseBuffer(value.GetLength() - 1);
    return true;
}

/* input.ini lies beside the program. */
// PC 0x10003490
CString iniPath()
{
    char path[MAX_PATH] = "";
    char folder[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";

    GetModuleFileName(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "input.ini");
    return CString(path);
}

/* Cuts a text into its lines. */
// PC 0x100035b0
void splitText(CString text, CAtlArray<CString> &lines)
{
    int at = 0;
    CString line;

    line = text.Tokenize("\r\n", at);
    while (at != -1) {
        lines.Add(line);
        line = text.Tokenize("\r\n", at);
    }
}

/* Fills codes[0] to [n - 1] from input.ini: for the first of the caller's `names` its key and its pad code, then for the second, and so on. n must be 54,
   and the 27 names must be the words of ini_names without KB_ and PAD_: what the caller leaves out would go to codes[0]. Returns E_INVALIDARG if n is
   another number, an error of Windows if the file cannot be read, else 0. An action the file does not name keeps what stands in codes. A value is a
   hexadecimal number with "0x" or the name of a key; what is neither gives 0.

   BUG (original): the names of keys are put into the table in small letters, but the value from the file is looked up as it stands there. So "space" is
   found and "Space" is not, although the table in this file writes it so. The game and SH4Config.exe write only numbers, so no player notices.

   A decimal number is taken for the name of a key: "1" is the key 1. */
// PC 0x10003950
EXPORT HRESULT GetPAM(DWORD *codes, int n, LPCTSTR *names)
{
    CAtlFile file;
    CString text;
    CAtlMap<CString, int> places;               /* "kb_moveforward" ... -> the place in codes, plus 1 */
    CAtlMap<CString, int> keys;                 /* "escape" ... -> its number */
    int order[N_CODES] = { 0 };
    int i;

    if (n != N_CODES) return E_INVALIDARG;
    for (i = 0; i < N_ACTIONS; i++) {
        int place = -1;
        for (int j = 0; j < N_ACTIONS; j++) {           /* the caller's names are the same words without KB_ and PAD_ */
            if (stricmp(ini_names[i * 2] + 3, names[j]) == 0) {
                place = j * 2;
                break;
            }
        }
        if (place != -1) {
            order[i * 2] = place;
            order[i * 2 + 1] = place + 1;
        }
    }
    for (i = 0; i < N_CODES; i++) places.SetAt(CString(ini_names[i]).MakeLower(), order[i] + 1);
    for (i = 0; i < N_KEYS; i++) keys.SetAt(CString(key_names[i]).MakeLower(), key_codes[i]);

    HRESULT hr = file.Create(iniPath(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING);
    if (FAILED(hr)) return hr;

    ULONGLONG size;
    hr = file.GetSize(size);
    if (SUCCEEDED(hr)) hr = file.Read(text.GetBufferSetLength((int)size), (DWORD)size);
    file.Close();
    if (FAILED(hr)) return hr;
    text.ReleaseBuffer();

    CAtlArray<CString> lines;
    splitText(text, lines);
    while (lines.GetCount()) {
        CString name, value;
        DWORD code = 0;
        splitLine(lines[0], name, value);
        lines.RemoveAt(0);
        name.MakeLower();
        if (!name.IsEmpty()) name.Left(3).CompareNoCase("KB_");         /* the result is not used */
        if (places.Lookup(name)) {
            int place = places[name] - 1;
            if (place >= 0 && place < N_CODES) {
                switch (valueKind(value)) {
                case VALUE_HEX:
                    sscanf(value, "%x", &code);
                    break;
                case VALUE_OTHER:
                case VALUE_DIGITS:
                case VALUE_LETTERS:
                    if (keys.Lookup(value)) code = keys[value];
                    break;
                }
                codes[place] = code;
            }
        }
    }
    return S_OK;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
