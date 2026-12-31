/* The player's keys (Input.h): reading them from input.ini with drc.dll, showing them, asking keyboard and game pad for a new one, writing them back.

   The main window calls inputKey or inputPad ten times a second for the field that has the focus (CMainFrame::OnTimer). Whatever is pressed then becomes the
   action's key; the same once more takes it away. */
#include "stdafx.h"
#include <atlfile.h>
#include <io.h>
#include <sys/stat.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "Input.h"
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

/* The codes of a game pad, the same as in the game (src/pc/input.cpp) and in input.ini. */
#define PAD_DIR(n)     (0x2000 | (n))               /* the direction pad: 1 up, 2 right, 3 down, 4 left */
#define PAD_LOW(axis)  ((axis) << 8 | 1)            /* an axis pushed to its low end: left or up */
#define PAD_HIGH(axis) ((axis) << 8 | 3)            /* to its high end: right or down */
#define PAD_BUTTON(n)  (((n) + 0x30) << 8 | 0x80)
#define IS_BUTTON 0x3000                            /* both bits are set in every PAD_BUTTON */
#define IS_DIR    0x2000
#define AXIS_LX 0x00                                /* the left stick */
#define AXIS_LY 0x04
#define AXIS_RY 0x08                                /* the right stick */
#define AXIS_RX 0x14

#define AXIS_RANGE  1000                            /* an axis gives -1000 to 1000 (setRange) ... */
#define AXIS_PUSHED 300                             /* ... and counts as pushed beyond 300 */
#define N_KEYS 144

/* the codes in the order of `names` below, key and pad for each */
#define DEFAULT_CODES \
    DIK_W, PAD_LOW(AXIS_LY), DIK_S, PAD_HIGH(AXIS_LY), DIK_Q, PAD_BUTTON(6), DIK_E, PAD_BUTTON(7), DIK_A, PAD_LOW(AXIS_LX), DIK_D, PAD_HIGH(AXIS_LX), \
    DIK_UP, PAD_DIR(1), DIK_DOWN, PAD_DIR(3), DIK_LEFT, PAD_DIR(4), DIK_RIGHT, PAD_DIR(2), \
    DIK_RETURN, PAD_BUTTON(2), DIK_SPACE, PAD_BUTTON(2), DIK_ESCAPE, PAD_BUTTON(1), DIK_ESCAPE, PAD_BUTTON(8), DIK_ESCAPE, PAD_BUTTON(8), \
    DIK_B, PAD_BUTTON(5), DIK_CAPITAL, PAD_BUTTON(10), DIK_TAB, PAD_BUTTON(4), DIK_LSHIFT, PAD_BUTTON(1), \
    DIK_U, PAD_BUTTON(11), DIK_M, PAD_BUTTON(0), DIK_RCONTROL, PAD_BUTTON(3), DIK_T, PAD_BUTTON(9), \
    DIK_J, PAD_LOW(AXIS_RX), DIK_L, PAD_HIGH(AXIS_RX), DIK_I, PAD_LOW(AXIS_RY), DIK_K, PAD_HIGH(AXIS_RY)
static DWORD codes[N_CODES] = { DEFAULT_CODES };            /* the player's; inputStart clears them, inputLoad fills them */
static DWORD default_codes[N_CODES] = { DEFAULT_CODES };

/* all 144 keys DirectInput has a number for: the name in the window, and the number */
static const char *key_names[N_KEYS] = {
    "Escape", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "Minus", "Equals", "Back", "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P",
    "LBracket", "RBracket", "Return", "LControl", "A", "S", "D", "F", "G", "H", "J", "K", "L", "Semicolon", "Apostrophe", "Grave", "LShift", "BackSlash",
    "Z", "X", "C", "V", "B", "N", "M", "Comma", "Period", "Slash", "RShift", "Multiply", "LMenu", "Space", "CapsLock",
    "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "NumLock", "Scroll", "NumPad7", "NumPad8", "NumPad9", "Subtract", "NumPad4", "NumPad5",
    "NumPad6", "Add", "NumPad1", "NumPad2", "NumPad3", "NumPad0", "Decimal", "OEM_102", "F11", "F12", "F13", "F14", "F15", "Kana", "ABNT_C1", "Convert",
    "NoConvert", "YEN", "ABNT_C2", "NumPadEquals", "PrevTrack", "AT", "Colon", "UnderLine", "Kanji", "Stop", "AX", "UnLabeled", "NextTrack", "Enter",
    "RControl", "Mute", "Calculator", "PlayPause", "MediaStop", "VolumeDown", "VolumeUp", "WebHome", "NumPadComma", "Divide", "SysRq", "RMenu", "Pause",
    "Home", "Up", "Prior", "Left", "Right", "End", "Down", "Next", "Insert", "Delete", "LWin", "RWin", "Apps", "Power", "Sleep", "Wake", "WebSearch",
    "WebFavorites", "WebRefresh", "WebStop", "WebForward", "WebBack", "MyComputer", "Mail", "MediaSelect"
};
static DWORD key_codes[N_KEYS] = {
    DIK_ESCAPE, DIK_1, DIK_2, DIK_3, DIK_4, DIK_5, DIK_6, DIK_7, DIK_8, DIK_9, DIK_0, DIK_MINUS, DIK_EQUALS, DIK_BACK, DIK_TAB, DIK_Q, DIK_W, DIK_E, DIK_R,
    DIK_T, DIK_Y, DIK_U, DIK_I, DIK_O, DIK_P, DIK_LBRACKET, DIK_RBRACKET, DIK_RETURN, DIK_LCONTROL, DIK_A, DIK_S, DIK_D, DIK_F, DIK_G, DIK_H, DIK_J,
    DIK_K, DIK_L, DIK_SEMICOLON, DIK_APOSTROPHE, DIK_GRAVE, DIK_LSHIFT, DIK_BACKSLASH, DIK_Z, DIK_X, DIK_C, DIK_V, DIK_B, DIK_N, DIK_M, DIK_COMMA,
    DIK_PERIOD, DIK_SLASH, DIK_RSHIFT, DIK_MULTIPLY, DIK_LMENU, DIK_SPACE, DIK_CAPITAL, DIK_F1, DIK_F2, DIK_F3, DIK_F4, DIK_F5, DIK_F6, DIK_F7, DIK_F8,
    DIK_F9, DIK_F10, DIK_NUMLOCK, DIK_SCROLL, DIK_NUMPAD7, DIK_NUMPAD8, DIK_NUMPAD9, DIK_SUBTRACT, DIK_NUMPAD4, DIK_NUMPAD5, DIK_NUMPAD6, DIK_ADD,
    DIK_NUMPAD1, DIK_NUMPAD2, DIK_NUMPAD3, DIK_NUMPAD0, DIK_DECIMAL, DIK_OEM_102, DIK_F11, DIK_F12, DIK_F13, DIK_F14, DIK_F15, DIK_KANA, DIK_ABNT_C1,
    DIK_CONVERT, DIK_NOCONVERT, DIK_YEN, DIK_ABNT_C2, DIK_NUMPADEQUALS, DIK_PREVTRACK, DIK_AT, DIK_COLON, DIK_UNDERLINE, DIK_KANJI, DIK_STOP, DIK_AX,
    DIK_UNLABELED, DIK_NEXTTRACK, DIK_NUMPADENTER, DIK_RCONTROL, DIK_MUTE, DIK_CALCULATOR, DIK_PLAYPAUSE, DIK_MEDIASTOP, DIK_VOLUMEDOWN, DIK_VOLUMEUP,
    DIK_WEBHOME, DIK_NUMPADCOMMA, DIK_DIVIDE, DIK_SYSRQ, DIK_RMENU, DIK_PAUSE, DIK_HOME, DIK_UP, DIK_PRIOR, DIK_LEFT, DIK_RIGHT, DIK_END, DIK_DOWN,
    DIK_NEXT, DIK_INSERT, DIK_DELETE, DIK_LWIN, DIK_RWIN, DIK_APPS, DIK_POWER, DIK_SLEEP, DIK_WAKE, DIK_WEBSEARCH, DIK_WEBFAVORITES, DIK_WEBREFRESH,
    DIK_WEBSTOP, DIK_WEBFORWARD, DIK_WEBBACK, DIK_MYCOMPUTER, DIK_MAIL, DIK_MEDIASELECT
};

/* the actions' names in input.ini, behind "KB_" and "Pad_" */
static const char *names[N_ACTIONS] = {
    "MoveForward", "MoveBackward", "MoveLeft", "MoveRight", "TurnLeft", "TurnRight", "Up", "Down", "Left", "Right", "Enter", "Action", "Cancel",
    "SkipDemo", "Pause", "Pose", "Evade", "RearCamera", "Run", "ScrapBook", "Map", "Item", "Iteminfo", "CameraLeft", "CameraRight", "CameraUp",
    "CameraDown"
};

static CComPtr<IDirectInput8> input;
static CComPtr<IDirectInputDevice8> keyboard;
static CComPtr<IDirectInputDevice8> pad;                    /* the first game pad; NULL without one */

/* ---------------------------------------------------------------- DirectInput */

/* The first game pad is taken. */
// PC 0x00401410
static BOOL CALLBACK padFound(LPCDIDEVICEINSTANCE device, LPVOID id)
{
    *(GUID *)id = device->guidInstance;
    return DIENUM_STOP;
}

/* Every axis of the pad shall give -1000 to 1000. */
// PC 0x00401440
static BOOL CALLBACK setRange(LPCDIDEVICEOBJECTINSTANCE part, LPVOID device)
{
    if (part->dwType & DIDFT_AXIS) {
        DIPROPRANGE range;
        range.diph.dwSize = sizeof range;
        range.diph.dwHeaderSize = sizeof range.diph;
        range.diph.dwHow = DIPH_BYID;
        range.diph.dwObj = part->dwType;
        range.lMin = -AXIS_RANGE;
        range.lMax = AXIS_RANGE;
        if (FAILED(((IDirectInputDevice8 *)device)->SetProperty(DIPROP_RANGE, &range.diph))) return DIENUM_STOP;
    }
    return DIENUM_CONTINUE;
}

/* Opens keyboard and game pad. Whatever fails is left out silently. */
// PC 0x004016c0
void inputStart(HWND window)
{
    HRESULT hr;
    DIPROPDWORD room = { 0 };

    hr = DirectInput8Create(AfxGetInstanceHandle(), DIRECTINPUT_VERSION, IID_IDirectInput8, (void **)&input, NULL);
    if (SUCCEEDED(hr)) hr = input->CreateDevice(GUID_SysKeyboard, &keyboard, NULL);
    if (SUCCEEDED(hr)) hr = keyboard->SetDataFormat(&c_dfDIKeyboard);
    if (SUCCEEDED(hr)) hr = keyboard->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
    room.diph.dwSize = sizeof room;
    room.diph.dwHeaderSize = sizeof room.diph;
    room.diph.dwObj = 0;
    room.diph.dwHow = DIPH_DEVICE;
    room.dwData = 16;                       /* room for 16 presses and releases */
    if (SUCCEEDED(hr)) hr = keyboard->SetProperty(DIPROP_BUFFERSIZE, &room.diph);

    GUID id = { 0 };
    hr = input->EnumDevices(DI8DEVCLASS_GAMECTRL, padFound, &id, DIEDFL_ATTACHEDONLY);
    if (SUCCEEDED(hr)) hr = input->CreateDevice(id, &pad, NULL);
    if (SUCCEEDED(hr)) hr = pad->SetDataFormat(&c_dfDIJoystick2);
    if (SUCCEEDED(hr)) hr = pad->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_EXCLUSIVE);
    if (SUCCEEDED(hr)) hr = pad->EnumObjects(setRange, pad, DIDFT_ALL);
    memset(codes, 0, sizeof codes);
}

// PC 0x00401820
void inputEnd()
{
    pad.Release();
    keyboard.Release();
    input.Release();
}

/* Throws away what was typed while no field wanted a key. */
// PC 0x00401870
void inputForgetKeys()
{
    DIDEVICEOBJECTDATA events[16] = { 0 };
    DWORD n = 16;

    if (!keyboard) return;
    keyboard->Poll();
    keyboard->Acquire();
    do {
        if (FAILED(keyboard->GetDeviceData(sizeof events[0], events, &n, 0))) break;
    } while (n);
}

/* ---------------------------------------------------------------- a new key for an action */

/* Keys that cannot be chosen: F1 to F10, F11, F12, the decimal point of the number pad, Delete. */
// PC 0x004014b0
bool isForbidden(DWORD key)
{
    switch (key) {
    case DIK_F1:
    case DIK_F2:
    case DIK_F3:
    case DIK_F4:
    case DIK_F5:
    case DIK_F6:
    case DIK_F7:
    case DIK_F8:
    case DIK_F9:
    case DIK_F10:
    case DIK_F11:
    case DIK_F12:
    case DIK_DECIMAL:
    case DIK_DELETE:
        return true;
    default:
        return false;
    }
}

/* If a key went down, it becomes the one of codes[place], and its name is written into the field. If it was already the one, it is taken away. */
// PC 0x00401cf0
void inputKey(int place, HWND field)
{
    DIDEVICEOBJECTDATA events[16] = { 0 };
    DWORD n = 16;

    for (int i = 0; i < 2; i++) {
        if (SUCCEEDED(keyboard->GetDeviceData(sizeof events[0], events, &n, 0))) {
            CString text;
            int count = n;
            for (int k = 0; k < count; k++) {
                if ((events[k].dwData & 0x80) && !isForbidden(events[k].dwOfs)) {
                    if (codes[place] == events[k].dwOfs) {
                        codes[place] = 0;
                        text = "-";
                    } else {
                        codes[place] = events[k].dwOfs;
                        for (DWORD j = 0; j < N_KEYS; j++) {
                            if (key_codes[j] == events[k].dwOfs) {
                                text = key_names[j];
                                break;
                            }
                        }
                    }
                    SetWindowText(field, text);
                    break;
                }
            }
            return;
        }
        keyboard->Acquire();
    }
}

/* The same for the game pad: its direction pad, two sticks, 128 buttons. Something counts only when it changes, so that a held button is not put in and
   taken away in turns. */
// PC 0x00401ea0
void inputPad(int place, HWND field)
{
    static LONG axes_before[4];
    static DIJOYSTATE2 before;
    DIJOYSTATE2 now = { 0 };
    CString text;
    DWORD i;

    if (!pad) return;
    pad->Poll();
    pad->Acquire();
    HRESULT hr = pad->GetDeviceState(sizeof now, &now);
    if (FAILED(hr)) return;

    /* the direction pad: hundredths of a degree, clockwise from up. A pad can have four of them; only the first counts */
    for (i = 0; i < 1; i++) {
        if (before.rgdwPOV[i] != now.rgdwPOV[i]) {
            DWORD angle = LOWORD(now.rgdwPOV[i]);
            switch (angle) {
            case 0:
            case 9000:
            case 18000:
            case 27000: {
                DWORD code = PAD_DIR((BYTE)(angle / 9000 + 1));
                if (codes[place] == code) {
                    codes[place] = 0;
                    text = "-";
                } else {
                    codes[place] = code;
                    switch (code) {
                    case PAD_DIR(1): text = "Pov U"; break;
                    case PAD_DIR(2): text = "Pov R"; break;
                    case PAD_DIR(3): text = "Pov D"; break;
                    case PAD_DIR(4): text = "Pov L"; break;
                    }
                }
                SetWindowText(field, text);
            }
            }
        }
    }

    /* The sticks: only the axis that is pushed farthest counts. The third and fourth are read from lRy and lRx, but get the numbers (and names) that belong
       to lZ and lRz. The game does the same (src/pc/input.cpp); whether Konami wrote both so or somebody changed both later cannot be seen. */
    DWORD which = 1;
    DWORD numbers[4] = { AXIS_LX, AXIS_LY, AXIS_RY, AXIS_RX };
    LONG axes[4] = { now.lX, now.lY, now.lRy, now.lRx };
    LONG most = 0;
    for (i = 0; i < 4; i++) {
        if (abs(axes[i]) > most) {
            most = abs(axes[i]);
            which = i;
        }
    }
    if (axes[which] > -AXIS_PUSHED && axes[which] < AXIS_PUSHED) axes[which] = 0;
    if ((axes_before[which] != 0) != (axes[which] != 0)) {
        DWORD end = 0;
        if (axes[which] < -AXIS_PUSHED) end = 1;
        else if (axes[which] > AXIS_PUSHED) end = 3;
        if (end) {
            WORD code = MAKEWORD(end, numbers[which]);
            if (codes[place] == code) {
                codes[place] = 0;
                text = "-";
            } else {
                codes[place] = code;
                switch (code) {
                case PAD_LOW(AXIS_LX): text = "Ana X-"; break;
                case PAD_HIGH(AXIS_LX): text = "Ana X+"; break;
                case PAD_LOW(AXIS_LY): text = "Ana Y-"; break;
                case PAD_HIGH(AXIS_LY): text = "Ana Y+"; break;
                case PAD_LOW(AXIS_RY): text = "Ana RZ-"; break;
                case PAD_HIGH(AXIS_RY): text = "Ana RZ+"; break;
                case PAD_LOW(AXIS_RX): text = "Ana Z-"; break;
                case PAD_HIGH(AXIS_RX): text = "Ana Z+"; break;
                }
            }
            SetWindowText(field, text);
        }
    }
    for (i = 0; i < 4; i++) {
        if (i == which) axes_before[which] = axes[which];
        else axes_before[i] = 0;
    }

    for (i = 0; i < 128; i++) {
        if (before.rgbButtons[i] != now.rgbButtons[i] && (now.rgbButtons[i] & 0x80)) {
            WORD code = MAKEWORD(now.rgbButtons[i], i + 0x30);
            if (code == codes[place]) {
                codes[place] = 0;
                text = "-";
            } else {
                codes[place] = code;
                text.Format("Button %d", HIBYTE(codes[place]) - 0x30);
            }
            SetWindowText(field, text);
        }
    }
    before = now;
}

/* ---------------------------------------------------------------- the fields and the file */

/* input.ini lies beside the program. */
// PC 0x004026b0
static CString iniPath()
{
    char path[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";
    char folder[MAX_PATH] = "";

    GetModuleFileName(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "input.ini");
    return CString(path);
}

/* Reads the player's keys with drc.dll and shows them on the three pages. If it reports a failure, the usual keys are taken. If drc.dll is missing, every
   field shows "-", because inputStart has cleared the codes; the button "Default" then brings the usual ones. */
// PC 0x004027d0
void inputLoad(HWND *page1, HWND *page2, HWND *page3)
{
    char path[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";
    char folder[MAX_PATH] = "";

    GetModuleFileName(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "drc.dll");
    HMODULE dll = LoadLibrary(path);
    if (dll) {
        DWORD read[N_CODES] = { 0 };
        HRESULT (*get)(DWORD *codes, int n, const char **names) = (HRESULT (*)(DWORD *, int, const char **))GetProcAddress(dll, "GetPAM");
        if (get) {
            if (SUCCEEDED(get(read, N_CODES, names))) memcpy(codes, read, sizeof codes);
            else memcpy(codes, default_codes, sizeof codes);
        }
        FreeLibrary(dll);
    }
    inputShow(0, page1);
    inputShow(1, page2);
    inputShow(2, page3);
}

/* Writes input.ini anew: two lines for each action. If Windows refuses, the file may be marked as read-only: the mark is taken off and it is tried once
   more. That writing failed later is not reported. */
// PC 0x00402970
HRESULT inputSave()
{
    CAtlFile file;
    CString text;
    HRESULT hr;

    hr = file.Create(iniPath(), GENERIC_WRITE, 0, CREATE_ALWAYS);
    if (GetLastError() == ERROR_ACCESS_DENIED) {
        _chmod(iniPath(), _S_IWRITE);
        hr = file.Create(iniPath(), GENERIC_WRITE, 0, CREATE_ALWAYS);
        if (FAILED(hr)) return hr;
    }
    for (int i = 0; i < N_ACTIONS; i++) {
        text.Format("KB_%s=0x%02X\r\nPad_%s=0x%04X\r\n", names[i], codes[i * 2], names[i], codes[i * 2 + 1]);
        DWORD written;
        int length = text.GetLength();
        file.Write(text.GetBuffer(), length, &written);
    }
    file.Close();
    return hr;
}

/* The button "Default": the usual keys, shown on one page. The codes of all pages change at once. */
// PC 0x00402bc0
void inputDefault(int page, HWND *fields)
{
    memcpy(codes, default_codes, sizeof codes);
    inputShow(page, fields);
}

/* Writes the names of the keys into the fields of a page (0, 1, 2). "-": none. "Error": a code of the pad that means nothing. */
// PC 0x00402310
void inputShow(int page, HWND *fields)
{
    int first = 0, last = 0, start = 0;         /* the page's part of the codes, and the code of its first field (the same as `first`) */
    CString text;

    if (page == 0) {
        first = 0;
        last = PAGE1_FIELDS;
        start = 0;
    } else if (page == 1) {
        first = PAGE1_FIELDS;
        last = PAGE1_FIELDS + PAGE2_FIELDS;
        start = PAGE1_FIELDS;
    } else if (page == 2) {
        first = PAGE1_FIELDS + PAGE2_FIELDS;
        last = PAGE1_FIELDS + PAGE2_FIELDS + PAGE3_FIELDS;
        start = PAGE1_FIELDS + PAGE2_FIELDS;
    }
    for (int i = 0; i < N_CODES; i++) {
        if (i % 2) {
            if (codes[i]) {
                if ((codes[i] & IS_BUTTON) == IS_BUTTON) {
                    text.Format("Button %d", HIBYTE(codes[i]) - 0x30);
                } else if (codes[i] & IS_DIR) {
                    switch (codes[i]) {
                    case PAD_DIR(1): text = "Pov U"; break;
                    case PAD_DIR(2): text = "Pov R"; break;
                    case PAD_DIR(3): text = "Pov D"; break;
                    case PAD_DIR(4): text = "Pov L"; break;
                    }
                } else {
                    switch (codes[i]) {
                    case PAD_LOW(AXIS_LX): text = "Ana X-"; break;
                    case PAD_HIGH(AXIS_LX): text = "Ana X+"; break;
                    case PAD_LOW(AXIS_LY): text = "Ana Y-"; break;
                    case PAD_HIGH(AXIS_LY): text = "Ana Y+"; break;
                    case PAD_LOW(AXIS_RY): text = "Ana RZ-"; break;
                    case PAD_HIGH(AXIS_RY): text = "Ana RZ+"; break;
                    case PAD_LOW(AXIS_RX): text = "Ana Z-"; break;
                    case PAD_HIGH(AXIS_RX): text = "Ana Z+"; break;
                    default: text = "Error"; break;
                    }
                }
            } else {
                text = "-";
            }
        } else {
            if (codes[i]) {
                for (DWORD j = 0; j < N_KEYS; j++) {
                    if (key_codes[j] == codes[i]) {
                        text = key_names[j];
                        break;
                    }
                }
            } else {
                text = "-";
            }
        }
        if (i >= first && i < last) SetWindowText(fields[i - start], text);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
