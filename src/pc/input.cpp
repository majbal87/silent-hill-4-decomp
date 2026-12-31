/* pc/input.cpp: keyboard, mouse and game pad, through DirectInput 8. In this order:
   - what the mouse does, for the menus and for aiming (mouse...);
   - the keys that the player has chosen, for the screen where he changes them (padConfig...);
   - the class Input, which reads the three devices, and the functions through which the game asks it (pcPad...).

   Input::update runs once a frame, from sfPadRead (sf_pad2.c). It turns the keyboard and the game pad into two words of bits: `now`, 21 buttons in
   the order of bit_names (SF_PAD_... in sys_apps.h are some of them), and `sub`, the eight directions of the two sticks. So the sticks are only 0
   or pushed all the way, even on an analog pad. The mouse is not part of these words; the game asks for it separately.

   Which key belongs to which action: every key and every part of a pad has a number, the "code" (pc_input.h). now_key and now_pad hold one code for
   each bit. The player's choice lies in input.ini, which drc.dll reads for us.

   Two things surprise. In most places the game takes a button of the pad or keyboard as pressed when it is let go (Input::update), but one of the
   mouse when it goes down. And a held button does not repeat as it was meant to (Input::updateRepeat). */
#define DIRECTINPUT_VERSION 0x0800
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <sys/stat.h>
#include <dinput.h>
#include <d3d8.h>
extern "C" {
#include "pc_input.h"
#include "pc_d3d.h"
}

/* The codes of a game pad's parts (pc_input.h). The codes of the keys are DirectInput's own names, DIK_... */
#define PAD_DIR_BYTE   0x20                         /* the high byte of the direction pad's codes */
#define PAD_DIR(n)     (PAD_DIR_BYTE << 8 | (n))    /* the direction pad */
#define DIR_UP    1
#define DIR_RIGHT 2
#define DIR_DOWN  3
#define DIR_LEFT  4
#define END_LOW   1                                 /* an axis pushed to its low end: left or up */
#define END_HIGH  3                                 /* to its high end: right or down */
#define PAD_LOW(axis)  ((axis) << 8 | END_LOW)
#define PAD_HIGH(axis) ((axis) << 8 | END_HIGH)
#define AXIS_LX 0x00                                /* the left stick */
#define AXIS_LY 0x04
#define AXIS_RY 0x08                                /* the right stick */
#define AXIS_RX 0x14
#define PAD_FIRST_BUTTON 0x30                       /* the high byte of button 0's code */
#define PAD_BUTTON_BYTE  0x80                       /* the low byte of every button's */
#define PAD_BUTTON(n)  (((n) + PAD_FIRST_BUTTON) << 8 | PAD_BUTTON_BYTE)
/* The code of an axis is its offset in DIJOYSTATE2. But 08 and 14 are the offsets of lZ and lRz, while the values are read from lRy and lRx. Perhaps
   the program was changed by hand there (docs/hand-edits.md, "only suspected"). */

#define AXIS_RANGE  1000                            /* an axis gives -1000 to 1000 (setRange) ... */
#define AXIS_PUSHED 300                             /* ... and counts as pushed beyond 300 */

/* What DirectInput gives: in the byte of a key or button this bit is set while it is down; the direction pad is an angle in hundredths of a degree,
   0 is up, and goes on to the right. Any other value than these eight counts as not pressed. */
#define IS_DOWN        0x80
#define POV_UP         0
#define POV_UP_RIGHT   4500
#define POV_RIGHT      9000
#define POV_DOWN_RIGHT 13500
#define POV_DOWN       18000
#define POV_DOWN_LEFT  22500
#define POV_LEFT       27000
#define POV_UP_LEFT    31500

MouseState mouse = { 1 };              /* 5ff268 */
MouseState mouse_before = { 1 };       /* 5ff298 */
int mouse_last_x = 320, mouse_last_y = 240;     /* 5ff2c8  the pointer's place in the window when the mouse was last read */
static int hold_x = 320, hold_y = 240;          /* 5ff2d0  where the hidden pointer is held */
static int hidden = 1;              /* 5ff2d8  0: somebody has asked for the pointer since the last mouseUpdate */
static int shown = 0;                  /* 6e8e98  the pointer is to be seen in this frame */
static int idle_time = 0;              /* 6e8e9c  frames since the mouse was last touched */
static int hold = 0;                   /* 6e8ea0  the hidden pointer is put back to hold_x, hold_y in every frame */

#define N_BUTTONS 21
#define N_NAMED_BUTTONS 19              /* the last two have no name in input.ini, so the player cannot change them */
#define N_SUB_BUTTONS 8                 /* turn right, left, forward, backward, camera right, left, up, down: the sticks */

/* What each bit listens to: first the 21 of `now`, then the 8 of `sub`, in the order of bit_names. At first the usual keys; readConfig puts the
   player's in. F5 and F9 are the two buttons without a name; nothing in the game asks for them (game_pad.c). */
static DWORD now_key[30] = {            /* 5ff2e0 */
    DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT, DIK_ESCAPE, DIK_RCONTROL, DIK_SPACE, DIK_M, DIK_CAPITAL, DIK_ESCAPE, DIK_ESCAPE, DIK_T, DIK_Q, DIK_TAB,
    DIK_E, DIK_B, DIK_LSHIFT, DIK_RETURN, DIK_U, DIK_F5, DIK_F9,
    DIK_D, DIK_A, DIK_W, DIK_S, DIK_L, DIK_J, DIK_I, DIK_K
};
static DWORD now_pad[30] = {            /* 5ff358 */
    PAD_DIR(DIR_UP), PAD_DIR(DIR_DOWN), PAD_DIR(DIR_LEFT), PAD_DIR(DIR_RIGHT), PAD_BUTTON(1), PAD_BUTTON(3), PAD_BUTTON(2), PAD_BUTTON(0),
    PAD_BUTTON(10), PAD_BUTTON(8), PAD_BUTTON(8), PAD_BUTTON(9), PAD_BUTTON(6), PAD_BUTTON(4), PAD_BUTTON(7), PAD_BUTTON(5), PAD_BUTTON(1),
    PAD_BUTTON(2), PAD_BUTTON(11), 0, 0,
    PAD_HIGH(AXIS_LX), PAD_LOW(AXIS_LX), PAD_LOW(AXIS_LY), PAD_HIGH(AXIS_LY), PAD_HIGH(AXIS_RX), PAD_LOW(AXIS_RX), PAD_LOW(AXIS_RY),
    PAD_HIGH(AXIS_RY)
};

static const char *bit_names[N_ACTIONS] = {      /* 5ff3d0  the names in input.ini, in the order of the bits */
    "Up", "Down", "Left", "Right", "Cancel", "Item", "Action", "Map", "Evade", "SkipDemo", "Pause", "Iteminfo", "MoveLeft", "RearCamera", "MoveRight",
    "Pose", "Run", "Enter", "ScrapBook",
    "TurnRight", "TurnLeft", "MoveForward", "MoveBackward", "CameraRight", "CameraLeft", "CameraUp", "CameraDown"
};

static const char *action_names[N_ACTIONS] = {      /* 5ff440  the same names in the order of the options screen */
    "MoveForward", "MoveBackward", "MoveLeft", "MoveRight", "TurnLeft", "TurnRight", "Up", "Down", "Left", "Right", "Enter", "Action", "Cancel",
    "SkipDemo", "Pause", "Pose", "Evade", "RearCamera", "Run", "ScrapBook", "Map", "Item", "Iteminfo", "CameraLeft", "CameraRight", "CameraUp",
    "CameraDown"
};

/* The codes that can be chosen. The padConfig functions and the options screen name a key by its place in these two lists. */
DWORD key_codes[N_KEY_CODES] = {                    /* 5ff4b0  all keys DirectInput knows */
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
    0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30,
    0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
    0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52, 0x53, 0x56, 0x57, 0x58, 0x64, 0x65, 0x66, 0x70, 0x73, 0x79, 0x7b, 0x7d, 0x7e, 0x8d,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x99, 0x9c, 0x9d, 0xa0, 0xa1, 0xa2, 0xa4, 0xae, 0xb0, 0xb2, 0xb3, 0xb5, 0xb7, 0xb8, 0xc5, 0xc7,
    0xc8, 0xc9, 0xcb, 0xcd, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0xe3, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xeb, 0xec, 0xed
};
DWORD pad_codes[N_PAD_CODES] = {                    /* 5ff6f0  direction pad, both ends of four axes, buttons 0 to 31 (15 stands twice) */
    0x2001, 0x2002, 0x2003, 0x2004, 0x0401, 0x0403, 0x0001, 0x0003, 0x0801, 0x0803, 0x1401, 0x1403,
    0x3080, 0x3180, 0x3280, 0x3380, 0x3480, 0x3580, 0x3680, 0x3780, 0x3880, 0x3980, 0x3a80, 0x3b80, 0x3c80, 0x3d80, 0x3e80, 0x3f80, 0x3f80, 0x4080,
    0x4180, 0x4280, 0x4380, 0x4480, 0x4580, 0x4680, 0x4780, 0x4880, 0x4980, 0x4a80, 0x4b80, 0x4c80, 0x4d80, 0x4e80, 0x4f80
};

/* ---------------------------------------------------------------- the mouse */

// PC 0x00405490
int mouseLeftPressed(void) { int is = 0; if (mouse.left == 1 && mouse_before.left == 0) is = 1; return is; }
// PC 0x004054b0
int mouseRightPressed(void) { int is = 0; if (mouse.right == 1 && mouse_before.right == 0) is = 1; return is; }
// PC 0x004054d0
int mouseMiddlePressed(void) { int is = 0; if (mouse.middle == 1 && mouse_before.middle == 0) is = 1; return is; }
// PC 0x004054f0
int mouseLeft(void) { return mouse.left; }
// PC 0x00405500
int mouseRight(void) { return mouse.right; }
// PC 0x00405510
int mouseLeftHeld(void) { int is = 0; if (mouse.left == 1 && mouse_before.left == 1) is = 1; return is; }
// PC 0x00405530
int mouseWheelUp(void) { int is = 0; if (mouse.wheel > 0) is = 1; return is; }
// PC 0x00405550
int mouseWheelDown(void) { int is = 0; if (mouse.wheel < 0) is = 1; return is; }

static __inline int inside(RECT *area)
{
    POINT at = mouse.at;
    int is = 0;
    if (at.x > area->left && at.x < area->right && at.y > area->top && at.y < area->bottom) is = 1;
    return is;
}

/* Is the pointer on one of the two arrows at the top of the options screen, which lead to the page before and the next one? Only opt_Select
   (misc_option.c) asks. */
// PC 0x00405570
int mouseInLeftArrow(void)
{
    RECT rect, area;

    GetClientRect(main_window, &rect);
    area.left = (int)(rect.right * 0.065625f);
    area.top = (int)(rect.bottom * 0.0875f);
    area.right = (int)(rect.right * 0.159375f);
    area.bottom = (int)(rect.bottom * 0.15f);
    return inside(&area);
}

// PC 0x00405600
int mouseInRightArrow(void)
{
    RECT rect, area;

    GetClientRect(main_window, &rect);
    area.left = (int)(rect.right * 0.8390625f);
    area.top = (int)(rect.bottom * 0.0875f);
    area.right = (int)(rect.right * 0.9328125f);
    area.bottom = (int)(rect.bottom * 0.15f);
    return inside(&area);
}

/* Is the pointer inside this menu item? The item's measures are the PS2's: the whole screen is 512 x 448. */
// PC 0x00405690
int mouseInArea(_sfMenuObjRect *part)
{
    RECT rect, area;

    GetClientRect(main_window, &rect);
    area.left = (int)(part->x * rect.right * (1.0f / 512.0f));
    area.top = (int)(part->y * rect.bottom * (1.0f / 448.0f));
    area.right = (int)((part->x + part->w) * rect.right * (1.0f / 512.0f));
    area.bottom = (int)((part->y + part->h) * rect.bottom * (1.0f / 448.0f));
    return inside(&area);
}

/* the same for an area with fractions */
// PC 0x00405760
int mouseInAreaF(MouseAreaF *part)
{
    RECT rect, area;

    GetClientRect(main_window, &rect);
    area.left = (int)(part->x * rect.right * (1.0f / 512.0f));
    area.top = (int)(part->y * rect.bottom * (1.0f / 448.0f));
    area.right = (int)((part->x + part->w) * rect.right * (1.0f / 512.0f));
    area.bottom = (int)((part->y + part->h) * rect.bottom * (1.0f / 448.0f));
    return inside(&area);
}

// PC 0x00405810
int mouseMovedX(void) { int is = 0; if (mouse.dx != 0) is = 1; return is; }
// PC 0x00405830
int mouseMovedY(void) { int is = 0; if (mouse.dy != 0) is = 1; return is; }
// PC 0x00405850
int mouseMoved(void) { return mouse.dx || mouse.dy; }
// PC 0x00405870
int mouseDX(void) { return mouse.dx; }
// PC 0x00405880
int mouseDY(void) { return mouse.dy; }

/* A menu calls mouseShow in every frame in which it wants the pointer; mouseUpdate forgets it again. */
// PC 0x00405890
void mouseShow(void) { if (hidden) hidden = 0; }
// PC 0x004058b0
void mouseHide(void) { if (!hidden) hidden = 1; }

/* The hidden pointer may move in this frame: ev_panel.c draws a cursor of its own at its place. */
// PC 0x004058d0
void mouseFree(void) { if (hold) hold = 0; }

/* Puts the pointer at x, y (in the PS2's 512 x 448). */
// PC 0x004058f0
void mouseSetPlace(double x, double y)
{
    POINT window = { 0, 0 };
    RECT rect;
    int px, py;

    GetClientRect(main_window, &rect);
    x = rect.right * x * (1.0 / 512.0);
    y = rect.bottom * y * (1.0 / 448.0);
    ClientToScreen(main_window, &window);
    px = (int)x;
    py = (int)y;
    mouse.at.x = px;
    mouse.at.y = py;
    SetCursorPos(px + window.x, py + window.y);
}

/* Gives the pointer's place (in the PS2's 512 x 448). */
// PC 0x00405980
void mouseGetPlace(float *x, float *y)
{
    RECT rect;
    float px = (float)mouse.at.x;
    float py = (float)mouse.at.y;

    GetClientRect(main_window, &rect);
    *x = px * 512.0f / rect.right;
    *y = py * 448.0f / rect.bottom;
}

#define MOUSE_TOUCHED() (mouse.dx || mouse.dy || mouse.left || mouse.right || mouse.wheel > 0 || mouseWheelDown())
#define IDLE_MAX 180                    /* 6 seconds */

/* The main loop calls it once a frame, after the devices were read and before the game's work. Shows the pointer if a menu has asked for it since the
   last call (mouseShow) and the mouse was touched in the last 6 seconds. Otherwise hides it and holds it where it was. */
// PC 0x004059e0
void mouseUpdate(void)
{
    shown = !hidden;
    if (shown && !MOUSE_TOUCHED()) idle_time++;
    else if (shown && MOUSE_TOUCHED()) idle_time = 0;
    else idle_time = IDLE_MAX + 1;      /* so a menu that has just come up shows no pointer until the mouse is touched */
    if (idle_time > IDLE_MAX) {
        hidden = 1;
        shown = 0;
    }
    if (hold) hold = !shown;
    if (!hold) {
        hold_x = mouse_last_x;
        hold_y = mouse_last_y;
    } else {
        d3d_device->SetCursorPosition(hold_x, hold_y, D3DCURSOR_IMMEDIATE_UPDATE);
    }
    d3d_device->ShowCursor(shown);
    hidden = 1;
    hold = 1;
}

/* ---------------------------------------------------------------- the player's choice of keys, for the options
   keys and pads get, for each action in the order of action_names, a place in key_codes or pad_codes; -1: none. */

/* Gives the folder of the program, with a backslash at the end. */
// PC 0x00405b00
static void programFolder(char *path)
{
    char program[MAX_PATH] = "";
    char folder[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";

    GetModuleFileNameA(NULL, program, MAX_PATH);
    _splitpath(program, drive, folder, NULL, NULL);
    strcpy(program, drive);
    strcat(program, folder);
    strcpy(path, program);
}

/* The usual keys. Returns 0 if n_keys is wrong, but then the keys have been written already; n_pads is not looked at. */
// PC 0x00405c00
int padConfigDefault(int *keys, int n_keys, int *pads, int n_pads)
{
    int i;
    DWORD k;

    {
        DWORD codes[N_ACTIONS] = {
            DIK_W, DIK_S, DIK_Q, DIK_E, DIK_A, DIK_D, DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT, DIK_RETURN, DIK_SPACE, DIK_ESCAPE, DIK_ESCAPE,
            DIK_ESCAPE, DIK_B, DIK_CAPITAL, DIK_TAB, DIK_LSHIFT, DIK_U, DIK_M, DIK_RCONTROL, DIK_T, DIK_J, DIK_L, DIK_I, DIK_K
        };
        for (i = 0; i < N_ACTIONS; i++)
            for (k = 0; k < N_KEY_CODES; k++)
                if (codes[i] == key_codes[k]) keys[i] = k;
    }
    if (n_keys != N_ACTIONS) return 0;
    {
        DWORD codes[N_ACTIONS] = {
            PAD_LOW(AXIS_LY), PAD_HIGH(AXIS_LY), PAD_BUTTON(6), PAD_BUTTON(7), PAD_LOW(AXIS_LX), PAD_HIGH(AXIS_LX), PAD_DIR(DIR_UP),
            PAD_DIR(DIR_DOWN), PAD_DIR(DIR_LEFT), PAD_DIR(DIR_RIGHT), PAD_BUTTON(2), PAD_BUTTON(2), PAD_BUTTON(1), PAD_BUTTON(8), PAD_BUTTON(8),
            PAD_BUTTON(5), PAD_BUTTON(10), PAD_BUTTON(4), PAD_BUTTON(1), PAD_BUTTON(11), PAD_BUTTON(0), PAD_BUTTON(3), PAD_BUTTON(9),
            PAD_LOW(AXIS_RX), PAD_HIGH(AXIS_RX), PAD_LOW(AXIS_RY), PAD_HIGH(AXIS_RY)
        };
        for (i = 0; i < N_ACTIONS; i++)
            for (k = 0; k < N_PAD_CODES; k++)
                if (codes[i] == pad_codes[k]) pads[i] = k;
    }
    return 1;
}

/* The player's keys, from input.ini by way of drc.dll. What cannot be read stays as usual. Returns 0 only if one of the numbers is wrong. */
// PC 0x00405f00
int padConfigRead(int *keys, int n_keys, int *pads, int n_pads)
{
    char path[MAX_PATH] = "";
    HMODULE dll;

    if (!padConfigDefault(keys, n_keys, pads, n_pads)) return 0;
    if (n_pads != N_ACTIONS) return 0;
    programFolder(path);
    strcat(path, "drc.dll");
    dll = LoadLibraryA(path);
    if (dll) {
        ActionCodes codes[N_ACTIONS] = { 0 };
        GetPAMFunc get = (GetPAMFunc)GetProcAddress(dll, "GetPAM");
        if (get && SUCCEEDED(get(codes, N_ACTIONS * 2, action_names))) {
            int i;
            DWORD k;
            for (i = 0; i < N_ACTIONS; i++) {
                if (codes[i].key) {
                    for (k = 0; k < N_KEY_CODES; k++) {
                        if (codes[i].key == key_codes[k]) {
                            keys[i] = k;
                            break;
                        }
                    }
                } else {
                    keys[i] = -1;
                }
                if (codes[i].pad) {
                    for (k = 0; k < N_PAD_CODES; k++) {
                        if (codes[i].pad == pad_codes[k]) {
                            pads[i] = k;
                            break;
                        }
                    }
                } else {
                    pads[i] = -1;
                }
            }
        }
        FreeLibrary(dll);
    }
    return 1;
}

/* Writes input.ini, two lines for each action: KB_name=code and Pad_name=code, 0 for none. Returns 1 if that worked. A file that cannot be opened may
   be write-protected: then the protection is taken away and it is tried once more. */
// PC 0x00406090
int padConfigWrite(int *keys, int n_keys, int *pads, int n_pads)
{
    char path[MAX_PATH] = "";
    DWORD written = 0;
    int ok = 1;
    HANDLE file;
    int i;

    if (n_keys != N_ACTIONS || n_pads != N_ACTIONS) return 0;
    programFolder(path);
    strcat(path, "input.ini");
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        _chmod(path, _S_IWRITE);
        file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (file == INVALID_HANDLE_VALUE) return 0;
    }
    for (i = 0; i < N_ACTIONS; i++) {
        char line[512] = "";
        sprintf(line, "KB_%s=0x%02X\r\nPad_%s=0x%04X\r\n", action_names[i], keys[i] == -1 ? 0 : key_codes[keys[i]],
            action_names[i], pads[i] == -1 ? 0 : pad_codes[pads[i]]);
        if (!WriteFile(file, line, strlen(line), &written, NULL)) {
            ok = 0;
            break;
        }
    }
    CloseHandle(file);
    return ok;
}

/* ---------------------------------------------------------------- the three devices */

struct Rapid {                          /* buttons that repeat while they are held, see updateRepeat */
    u16 bits;                           /* 0 */
    u8 interval;                        /* 2 frames between two repeats */
    u8 delay;                           /* 3 frames before the first one, as it was meant; 0: as interval */
    u8 count;                           /* 4 frames left */
};                                      /* 0x6 bytes */

class Input {
public:
    IDirectInput8 *direct_input;        /* 000 */
    IDirectInputDevice8 *keyboard;      /* 004 */
    IDirectInputDevice8 *mouse_device;  /* 008 */
    IDirectInputDevice8 *joystick;      /* 00c */
    DWORD now;                          /* 010 the buttons that are down, in the order of bit_names */
    DWORD before;                       /* 014 one frame earlier */
    DWORD trigger;                      /* 018 went up in this frame: what the game takes as "just pressed" */
    DWORD repeat;                       /* 01c the repeats of held buttons */
    Rapid rapid[3];                     /* 020 two groups of buttons, one of `sub` */
    DWORD release;                      /* 034 went down in this frame, in spite of the name */
    DWORD sub;                          /* 038 the directions of the two sticks as buttons */
    short stick[4];                     /* 03c left x, y, right x, y: made from `sub`, so only 0 or the full way */
    DWORD sub_before;                   /* 044 these three: for `sub` what before, trigger and repeat are for `now` */
    DWORD sub_trigger;                  /* 048 */
    DWORD sub_repeat;                   /* 04c */
    char keys[256];                     /* 050 the keyboard one frame earlier */
    DIJOYSTATE2 joy;                    /* 150 only rgbButtons is used: the buttons one frame earlier */
    int direction_pad[4];               /* 260 up, right, down, left: was pressed one frame earlier */
    int unused_270[8];                  /* 270 only cleared */
    IDirectInputEffect *effect;         /* 290 the rumble; NULL: the pad has none */
    int rumble[3];                      /* 294 [1], [2]: a motor should run. Only [1] is ever set */
    int rumble_off;                     /* 2a0 1: the effect stands still */

    Input();
    static Input *get();                /* 0x406920 the only Input; made at the first call */
    void clear();                       /* 0x4062b0 */
    static void readConfig();           /* 0x406340 */
    void updateRumble();                /* 0x406650 */
    void free();                        /* 0x406720 */
    void updateStick();                 /* 0x4067c0 */
    int updateRepeat();                 /* 0x406830 */
    int updateSubRepeat();              /* 0x4068b0 */
    int open();                         /* put into pcInputInit by the compiler */
    static void quit();                 /* put into pcPadQuit */
    int init(HWND window);              /* 0x406980 */
    void padButton(u16 code, int up);   /* 0x406c50 */
    void padAxis(int value, int *last, u8 axis);        /* 0x406f50 */
    void key(int down, DWORD code);     /* 0x406ff0 */
    void updateMouse();                 /* put into update() */
    void updateJoystick();              /* put into update() */
    int update();                       /* 0x4074c0 */

    void press(DWORD i) { if (i != -1) now |= 1 << i; }
    void unpress(DWORD i) { if (i != -1) now &= ~(1 << i); }
    void pressSub(DWORD i) { if (i != -1) sub |= 1 << i; }
    void unpressSub(DWORD i) { if (i != -1) sub &= ~(1 << i); }
    void clearJoystick()
    {
        memset(direction_pad, 0, sizeof direction_pad);
        memset(unused_270, 0, sizeof unused_270);
        memset(&joy, 0, sizeof joy);
    }
    __forceinline void clearButtons()
    {
        now = 0;
        before = 0;
        trigger = 0;
        repeat = 0;
        sub = 0;
        release = 0;
        sub_before = 0;
        sub_trigger = 0;
        sub_repeat = 0;
        memset(keys, 0, sizeof keys);
        clearJoystick();
    }
};                                      /* 0x2a4 bytes */

static Input *input = 0;                   /* 6e8ea4 */
static int unused_ea8[32] = { 0 };             /* 6e8ea8 only cleared */
static int unused_f28[29] = { 0 };             /* 6e8f28 only cleared */
/* 6e8f9c  each axis as last read, 0 near its middle; axis_z is AXIS_RY, axis_rz AXIS_RX */
static int axis_x = 0, axis_y = 0, axis_z = 0, axis_rz = 0;

/* Everything as at the start, but for the devices and rapid.
   BUG (original): it also forgets the rumble effect without giving it back. In free() that means that the effect is never stopped and released. In
   update(), where it is called when the keyboard cannot be read, the pad does not vibrate again until the game is restarted. */
// PC 0x004062b0
void Input::clear()
{
    int i;

    now = 0;
    before = 0;
    trigger = 0;
    repeat = 0;
    sub = 0;
    for (i = 0; i < 4; i++) stick[i] = 0;
    release = 0;
    sub_before = 0;
    sub_trigger = 0;
    sub_repeat = 0;
    memset(keys, 0, sizeof keys);
    clearJoystick();
    effect = NULL;
    memset(rumble, 0, sizeof rumble);
    rumble_off = 1;
}

/* Puts the player's keys into now_key and now_pad. If drc.dll is missing or reports a failure, they stay as they are. */
// PC 0x00406340
void Input::readConfig()
{
    char path[MAX_PATH] = "";
    char folder[MAX_PATH] = "";
    char drive[_MAX_DRIVE] = "";
    HMODULE dll;

    GetModuleFileNameA(NULL, path, MAX_PATH);
    _splitpath(path, drive, folder, NULL, NULL);
    strcpy(path, drive);
    strcat(path, folder);
    strcat(path, "drc.dll");
    dll = LoadLibraryA(path);
    if (dll) {
        ActionCodes codes[N_ACTIONS] = { 0 };
        GetPAMFunc get = (GetPAMFunc)GetProcAddress(dll, "GetPAM");
        if (get && SUCCEEDED(get(codes, N_ACTIONS * 2, bit_names))) {
            int i;
            for (i = 0; i < N_NAMED_BUTTONS; i++) {
                now_key[i] = codes[i].key;
                now_pad[i] = codes[i].pad;
            }
            for (i = 0; i < N_SUB_BUTTONS; i++) {
                now_key[N_BUTTONS + i] = codes[N_NAMED_BUTTONS + i].key;
                now_pad[N_BUTTONS + i] = codes[N_NAMED_BUTTONS + i].pad;
            }
        }
        FreeLibrary(dll);
    }
}

/* for EnumDevices: the first game pad that is found is the one that is used */
// PC 0x004065b0
static BOOL CALLBACK takeFirst(const DIDEVICEINSTANCEA *device, void *guid)
{
    *(GUID *)guid = device->guidInstance;
    return DIENUM_STOP;
}

/* for EnumObjects: every axis of the pad is to give -1000 to 1000 */
// PC 0x004065e0
static BOOL CALLBACK setRange(const DIDEVICEOBJECTINSTANCEA *object, void *device)
{
    if (object->dwType & DIDFT_AXIS) {
        DIPROPRANGE range;
        range.diph.dwSize = sizeof(DIPROPRANGE);
        range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
        range.diph.dwHow = DIPH_BYID;
        range.diph.dwObj = object->dwType;
        range.lMin = -AXIS_RANGE;
        range.lMax = AXIS_RANGE;
        if (FAILED(((IDirectInputDevice8A *)device)->SetProperty(DIPROP_RANGE, &range.diph))) return DIENUM_STOP;
    }
    return DIENUM_CONTINUE;
}

/* Starts or stops the vibration if `rumble` has changed. It knows one strength only. */
// PC 0x00406650
void Input::updateRumble()
{
    LONG direction[2] = { 0, 0 };
    DICONSTANTFORCE force;
    DIEFFECT eff;

    if (!effect) return;
    direction[0] = 10000;
    direction[1] = 10000;
    force.lMagnitude = (LONG)sqrt(10000.0 * 10000.0 + 10000.0 * 10000.0);
    if (rumble[1] || rumble[2]) {
        if (!rumble_off) return;
        rumble_off = 0;
    } else {
        if (rumble_off) return;
        rumble_off = 1;
        force.lMagnitude = 0;
    }
    memset(&eff, 0, sizeof eff);
    eff.dwSize = sizeof(DIEFFECT);
    eff.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    eff.cAxes = 1;
    eff.rglDirection = direction;
    eff.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
    eff.lpvTypeSpecificParams = &force;
    effect->SetParameters(&eff, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS | DIEP_START);
}

// PC 0x00406720
void Input::free()
{
    clear();
    if (effect) {
        effect->Stop();
        effect->Release();
    }
    if (joystick) {
        joystick->Unacquire();
        joystick->Release();
        joystick = NULL;
    }
    if (mouse_device) mouse_device->Unacquire();
    if (mouse_device) {
        mouse_device->Release();
        mouse_device = NULL;
    }
    if (keyboard) keyboard->Unacquire();
    if (keyboard) {
        keyboard->Release();
        keyboard = NULL;
    }
    if (direct_input) {
        direct_input->Release();
        direct_input = NULL;
    }
}

/* Makes the two sticks from the eight directions in `sub`. If two opposite ones are held they cancel out: the -1 that is left becomes 0. */
// PC 0x004067c0
void Input::updateStick()
{
    int i;

    memset(stick, 0, sizeof stick);
    short *s = stick;
    for (i = 0; i < 8; i += 2, s++) {
        if (sub & (1 << i)) *s += 0x7fff;
        if (sub & (1 << (i + 1))) *s -= 0x8000;
    }
    for (i = 0; i < 4; i++)
        if (stick[i] < 10 && stick[i] > -10) stick[i] = 0;
}

/* A held button counts again and again: in its first frame, and then in every (interval + 1)th. Always returns 0. sfPadGetRepeat gives the result to
   the lists for saving and loading and to the item box; the other menus count for themselves (GamePadGetRepForMenu).
   BUG (original): it was meant to wait longer, `delay` frames, before the first repeat. That part asks `trigger`, which here means "let go" and not
   "went down", so it only comes when one button of the group is let go while another is held. The player notices that a held direction runs through
   the list from the start, a line in every fifth frame. Also, count goes on from where it was when the button was let go: a quick second tap comes
   late or is lost. */
// PC 0x00406830
int Input::updateRepeat()
{
    int i;

    repeat = 0;
    if (!now) return 0;
    Rapid *r = rapid;
    for (i = 0; i < 2; i++, r++) {
        DWORD bits = r->bits;
        int delay = r->delay;
        int interval = r->interval;
        int count = r->count;
        if (now & bits) {
            if (trigger & bits) {
                repeat |= trigger & bits;
                count = delay;
                if (!count) count = interval;
            } else if (count) {
                count--;
            } else {
                repeat |= now & bits;
                count = interval;
            }
            r->count = count;
        }
    }
    return 0;
}

/* the same for `sub` and the third group: forward and backward turn the pages of the map (sfPadGetPageDir) */
// PC 0x004068b0
int Input::updateSubRepeat()
{
    sub_repeat = 0;
    if (sub) {
        Rapid *r = &rapid[2];
        DWORD bits = r->bits;
        int delay = r->delay;
        int interval = r->interval;
        int count = r->count;
        if (sub & bits) {
            if (sub_trigger & bits) {
                sub_repeat |= sub_trigger & bits;
                count = delay;
                if (!count) count = interval;
            } else if (count) {
                count--;
            } else {
                sub_repeat |= sub & bits;
                count = interval;
            }
            r->count = count;
        }
    }
    return 0;
}

// PC 0x00406910
extern "C" void pcPadReadConfig(void) { Input::readConfig(); }

Input::Input()
{
    direct_input = NULL;
    keyboard = NULL;
    joystick = NULL;
    mouse_device = NULL;
    clear();
}

/* STAND-IN: that open and quit were functions and stood here is likely, not proven (docs/evidence.md). */
int Input::open()
{
    if (FAILED(DirectInput8Create(GetModuleHandleA(NULL), DIRECTINPUT_VERSION, IID_IDirectInput8A, (void **)&direct_input, NULL))) {
        free();
        return 0;
    }
    return 1;
}

void Input::quit()
{
    if (input) delete input;
    input = NULL;
}

// PC 0x00406920
Input *Input::get()
{
    if (!input) {
        Input *made = new Input;
        input = made;
    }
    return input;
}

/* Opens keyboard, mouse and game pad. Returns 0 if keyboard or mouse cannot be had, but the only caller (sfPadInit) does not ask. Without a pad, or
   if it cannot vibrate, the game does without. */
// PC 0x00406980
int Input::init(HWND window)
{
    HRESULT hr;
    DIDEVCAPS caps;
    DIPROPDWORD size;

    if (FAILED(direct_input->CreateDevice(GUID_SysKeyboard, &keyboard, NULL))) {
        free();
        return 0;
    }
    caps.dwSize = sizeof(DIDEVCAPS);
    if (FAILED(keyboard->GetCapabilities(&caps))) return 0;
    if (!(caps.dwFlags & DIDC_ATTACHED)) return 0;
    if (FAILED(keyboard->SetDataFormat(&c_dfDIKeyboard))) return 0;
    if (FAILED(keyboard->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY))) return 0;
    size.diph.dwSize = sizeof(DIPROPDWORD);
    size.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    size.diph.dwObj = 0;
    size.diph.dwHow = DIPH_DEVICE;
    size.dwData = 512;                  /* a buffer for key events; nothing reads it, update() asks for the state of all keys */
    if (FAILED(keyboard->SetProperty(DIPROP_BUFFERSIZE, &size.diph))) return 0;
    keyboard->Acquire();

    if (FAILED(direct_input->CreateDevice(GUID_SysMouse, &mouse_device, NULL))) return 0;
    if (FAILED(mouse_device->SetDataFormat(&c_dfDIMouse2))) return 0;
    if (FAILED(mouse_device->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE))) return 0;
    mouse_device->Acquire();

    GUID guid = { 0 };
    hr = direct_input->EnumDevices(DI8DEVCLASS_GAMECTRL, takeFirst, &guid, DIEDFL_ATTACHEDONLY);
    if (SUCCEEDED(hr)) {
        hr = direct_input->CreateDevice(guid, &joystick, NULL);
        if (SUCCEEDED(hr)) {
            hr = joystick->SetDataFormat(&c_dfDIJoystick2);
            if (SUCCEEDED(hr)) {
                hr = joystick->SetCooperativeLevel(window, DISCL_FOREGROUND | DISCL_EXCLUSIVE);
                if (SUCCEEDED(hr)) hr = joystick->EnumObjects(setRange, joystick, DIDFT_ALL);
            }
        }
    }

    /* the vibration: one constant force without end, at first with strength 0 */
    DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
    LONG direction[2] = { 0, 0 };
    DICONSTANTFORCE force = { 0 };
    DIEFFECT eff = { 0 };
    eff.dwSize = sizeof(DIEFFECT);
    eff.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    eff.dwDuration = INFINITE;
    eff.dwGain = DI_FFNOMINALMAX;
    eff.dwTriggerButton = DIEB_NOTRIGGER;
    eff.cAxes = 1;
    eff.rgdwAxes = axes;
    eff.rglDirection = direction;
    eff.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
    eff.lpvTypeSpecificParams = &force;
    eff.dwStartDelay = 0;
    if (SUCCEEDED(hr)) joystick->CreateEffect(GUID_ConstantForce, &eff, &effect, NULL);
    readConfig();
    return 1;
}

/* act_no, the motor, is not used, here and in Stop: the PC version has one vibration for both. */
// PC 0x00406bd0
extern "C" void pcPadRumbleStart(int act_no)
{
    Input *in = Input::get();
    in->rumble[1] = 1;
    in->updateRumble();
}

// PC 0x00406bf0
extern "C" void pcPadRumbleStop(int act_no)
{
    Input *in = Input::get();
    in->rumble[1] = 0;
    in->updateRumble();
}

// PC 0x00406c10
extern "C" void pcPadRumblePause(void)
{
    Input *in = Input::get();
    if (in->effect) in->effect->Stop();
}

// PC 0x00406c30
extern "C" void pcPadRumbleResume(void)
{
    Input *in = Input::get();
    if (in->effect) in->effect->Start(1, 0);
}

/* A part of the pad was pressed, or let go (up 1): changes the bits of all actions that listen to it. */
// PC 0x00406c50
void Input::padButton(u16 code, int up)
{
    int i;

    for (i = 0; i < N_BUTTONS; i++) {
        if (now_pad[i] && (u16)now_pad[i] == code) {
            if (up) unpress(i);
            else press(i);
        }
    }
    for (i = 0; i < N_SUB_BUTTONS; i++) {
        if (now_pad[N_BUTTONS + i] && (u16)now_pad[N_BUTTONS + i] == code) {
            if (up) unpressSub(i);
            else pressSub(i);
        }
    }
}

/* An axis as two buttons: more than 300 of 1000 to one side counts as pressed. *last is its value in the last frame, 0 near the middle.
   BUG (original): if it goes from one side to the other between two frames, the first side is not let go. Then both count as pressed, and that
   direction of the stick is 0 until it has been near the middle again. */
// PC 0x00406f50
void Input::padAxis(int value, int *last, u8 axis)
{
    u16 end = 0;
    int v = value;

    if (value > -AXIS_PUSHED && value < AXIS_PUSHED) v = 0;
    else if (value < -AXIS_PUSHED) end = END_LOW;
    else if (value > AXIS_PUSHED) end = END_HIGH;
    if (*last == v) return;
    if (end) {
        padButton(MAKEWORD(end, axis), 0);
        *last = v;
    } else if (*last) {
        *last = 0;
        padButton(MAKEWORD(END_LOW, axis), 1);
        padButton(MAKEWORD(END_HIGH, axis), 1);
    }
}

/* Returns the next button from `from` on that listens to this key, or -1. */
static __inline int findKey(DWORD code, int from)
{
    int i;
    for (i = from; i < N_BUTTONS; i++)
        if (now_key[i] == code) return i;
    return -1;
}

static __inline int findSubKey(DWORD code, int from)
{
    int i;
    for (i = from; i < N_SUB_BUTTONS; i++)
        if (now_key[N_BUTTONS + i] == code) return i;
    return -1;
}

/* A key is down, or was let go (down 0): changes the bits of all actions that listen to it. */
// PC 0x00406ff0
void Input::key(int down, DWORD code)
{
    int i, n;
    int from = 0;
    int from_sub = 0;

    for (n = 0; n < N_BUTTONS; n++) {
        i = findKey(code, from);
        if (i == -1) break;
        if (down == 1) now |= 1 << i;
        else now &= ~(1 << i);
        from = i + 1;
    }
    for (n = 0; n < N_SUB_BUTTONS; n++) {
        i = findSubKey(code, from_sub);
        if (i == -1) break;
        if (down == 1) sub |= 1 << i;
        else sub &= ~(1 << i);
        from_sub = i + 1;
    }
}

/* For the screen where the player chooses his keys, and for the Delete key in the save screen. Returns the first key that is down, as its place in
   key_codes, or -1. */
// PC 0x004070a0
extern "C" int pcPadWhichKey(void)
{
    char keys[256] = "";
    Input *in = Input::get();

    if (in && in->keyboard && SUCCEEDED(in->keyboard->Acquire()) && SUCCEEDED(in->keyboard->GetDeviceState(sizeof keys, keys))) {
        int i;
        DWORD k;
        for (i = 0; i < 256; i++)
            if (keys[i] & IS_DOWN)
                for (k = 0; k < N_KEY_CODES; k++)
                    if (i == key_codes[k]) return k;
    }
    return -1;
}

/* Leaves the function with the code's place in pad_codes. (The outer loop does the same 27 times; once would do.) */
#define RETURN_PAD_CODE(code) \
    for (n = 0; n < N_ACTIONS; n++) \
        for (k = 0; k < N_PAD_CODES; k++) \
            if (code == pad_codes[k]) return k;

/* The same for the pad and pad_codes. It looks at the direction pad first (not at its diagonals), then at the axis that is pushed farthest, then at
   the buttons. */
// PC 0x00407160
extern "C" int pcPadWhichPad(void)
{
    DIJOYSTATE2 state = { 0 };
    Input *in = Input::get();

    if (in && in->joystick && SUCCEEDED(in->joystick->Acquire()) && SUCCEEDED(in->joystick->GetDeviceState(sizeof state, &state))) {
        int i, n, at;
        DWORD k;
        u16 code;
        for (at = 0; at < 1; at++) {            /* the first direction pad only */
            int angle = LOWORD(state.rgdwPOV[at]);
            switch (angle) {
            case POV_UP:
            case POV_RIGHT:
            case POV_DOWN:
            case POV_LEFT:
                code = MAKEWORD(angle / 9000 + DIR_UP, PAD_DIR_BYTE);        /* a quarter turn: the next DIR_... */
                RETURN_PAD_CODE(code)
                break;
            }
        }
        int offset[4] = { AXIS_LX, AXIS_LY, AXIS_RY, AXIS_RX };
        int axis[4] = { state.lX, state.lY, state.lRy, state.lRx };
        int most = 0;
        int end = 0;
        for (i = 0; i < 4; i++) {
            if (abs(axis[i]) > most) {
                most = abs(axis[i]);
                at = i;
            }
        }
        if (axis[at] > -AXIS_PUSHED && axis[at] < AXIS_PUSHED) axis[at] = 0;
        if (axis[at] < -AXIS_PUSHED) end = END_LOW;
        else if (axis[at] > AXIS_PUSHED) end = END_HIGH;
        if (end) {
            code = MAKEWORD(end, offset[at]);
            RETURN_PAD_CODE(code)
        }
        for (i = 0; i < 128; i++) {
            if (state.rgbButtons[i] & IS_DOWN) {
                code = MAKEWORD(PAD_BUTTON_BYTE, i + PAD_FIRST_BUTTON);
                RETURN_PAD_CODE(code)
            }
        }
    }
    return -1;
}

/* ---------------------------------------------------------------- for the game: see pc_input.h */

// PC 0x00407360
extern "C" int pcInputInit(void)
{
    return Input::get()->open();
}

// PC 0x004073a0
extern "C" int pcPadInit(HWND window)
{
    Input *in = Input::get();
    return in->init(window);
}

// PC 0x004073c0
extern "C" int pcPadSetRapid(int group, u16 bits, u8 interval, u8 delay)
{
    Input *in = Input::get();

    in->rapid[group].bits = bits;
    in->rapid[group].interval = interval;
    in->rapid[group].delay = delay;
    in->rapid[group].count = 0;
    return 0;
}

// PC 0x00407400
extern "C" void pcPadQuit(void)
{
    Input::get()->free();
    Input::quit();
}

// PC 0x00407430
extern "C" DWORD pcPadGet(void) { return Input::get()->now; }
// PC 0x00407440
extern "C" DWORD pcPadGetTrigger(void) { return Input::get()->trigger; }
// PC 0x00407450
extern "C" DWORD pcPadGetRelease(void) { return Input::get()->release; }
// PC 0x00407460
extern "C" DWORD pcPadGetRepeat(void) { return Input::get()->repeat; }
// PC 0x00407470
extern "C" DWORD pcPadGetSubRepeat(void) { return Input::get()->sub_repeat; }

// PC 0x00407480
extern "C" void pcPadGetStick(short *lx, short *ly, short *rx, short *ry)
{
    Input *in = Input::get();
    *lx = in->stick[0];
    *ly = in->stick[1];
    *rx = in->stick[2];
    *ry = in->stick[3];
}

#define OLD_BUTTON(i) joy.rgbButtons[i]

/* The mouse's part of update(). STAND-IN: that this and updateJoystick were two functions is ours; at least a part of the second one was a function
   that the compiler put into update() (docs/stand-ins.md).
   mouse.own_pointer is always 1, so the second half is never reached: there the mouse moves something only while a button is held. */
__forceinline void Input::updateMouse()
{
    HRESULT hr;

    if (mouse_device) {
        DIMOUSESTATE2 state;
        int own_pointer = mouse.own_pointer;
        mouse_before = mouse;
        memset(&mouse, 0, sizeof mouse);
        mouse.own_pointer = own_pointer;
        hr = mouse_device->GetDeviceState(sizeof state, &state);
        if (FAILED(hr)) {
            hr = mouse_device->Acquire();
            while (hr == DIERR_INPUTLOST) hr = mouse_device->Acquire();
            if (hr == DIERR_OTHERAPPHASPRIO || hr == DIERR_NOTACQUIRED) return;
            /* BUG (original): goes on with `state`, which has no value here. It hardly happens: update() has just acquired the mouse */
        }

        if (mouse.own_pointer) {
            POINT corner;

            if (state.rgbButtons[0] & IS_DOWN) {
                mouse.used |= MOUSE_USED_LEFT;
                mouse.left = 1;
            }
            if (state.rgbButtons[1] & IS_DOWN) {
                mouse.used |= MOUSE_USED_RIGHT;
                mouse.right = 1;
            }
            if (state.rgbButtons[2] & IS_DOWN) {
                mouse.used |= MOUSE_USED_MIDDLE;
                mouse.middle = 1;
            }
            if (state.lZ) {
                mouse.used |= MOUSE_USED_WHEEL;
                mouse.wheel = state.lZ;
            }

            /* the pointer's place comes from Windows, the movement from DirectInput */
            GetCursorPos(&mouse.at);
            corner.x = 0;
            corner.y = 0;
            ClientToScreen(main_window, &corner);
            mouse.at.x -= corner.x;
            mouse.at.y -= corner.y;
            d3d_device->SetCursorPosition(mouse.at.x, mouse.at.y, D3DCURSOR_IMMEDIATE_UPDATE);
            mouse_last_x = mouse.at.x;
            mouse_last_y = mouse.at.y;
            mouse.fx = (float)mouse.at.x / (DWORD)d3d_width;
            mouse.fy = (float)mouse.at.y / (DWORD)d3d_height;
            if (state.lX) {
                mouse.used |= MOUSE_USED_DX;
                mouse.dx = state.lX;
            }
            if (state.lY) {
                mouse.used |= MOUSE_USED_DY;
                mouse.dy = state.lY;
            }
        } else {                        /* never reached */
            POINT at;

            if (state.rgbButtons[0] & IS_DOWN) {
                mouse.used |= MOUSE_USED_LEFT;
                if (state.lX) {
                    mouse.used |= MOUSE_USED_DX;
                    mouse.dx = state.lX;
                }
                if (state.lY) {
                    mouse.used |= MOUSE_USED_DY;
                    mouse.dy = state.lY;
                }
            }
            GetCursorPos(&at);
            if (state.rgbButtons[1] & IS_DOWN) {
                mouse.used |= MOUSE_USED_RIGHT;
                if (state.lX) {
                    mouse.used |= MOUSE_USED_DX;
                    mouse.dx = state.lX;
                }
                if (state.lY) {
                    mouse.used |= MOUSE_USED_DY;
                    mouse.dy = state.lY;
                }
            }
            if (state.lZ) {
                mouse.used |= MOUSE_USED_WHEEL;
                mouse.wheel = state.lZ;
            }
        }
    }
}

/* The pad's part of update(). */
__forceinline void Input::updateJoystick()
{
    DWORD i;

    if (joystick) {
        DIJOYSTATE2 state = { 0 };
        if (FAILED(joystick->Poll())) {                     /* it was lost: get it back, and the vibration too */
            memset(unused_ea8, 0, sizeof unused_ea8);
            memset(unused_f28, 0, sizeof unused_f28);
            clearJoystick();
            if (FAILED(joystick->Acquire())) return;
            if (effect) effect->Start(1, 0);
        }
        if (FAILED(joystick->GetDeviceState(sizeof state, &state))) return;

        /* the direction pad: lets go what was pressed, then presses what is pressed now */
        for (i = 0; i < 4; i++) {
            if (direction_pad[i]) {
                direction_pad[i] = 0;
                padButton((i + DIR_UP) | PAD_DIR_BYTE << 8, 1);
            }
        }
        {
            int angle = LOWORD(state.rgdwPOV[0]);
            u16 code;
            switch (angle) {
            case POV_UP:
            case POV_RIGHT:
            case POV_DOWN:
            case POV_LEFT:
                code = MAKEWORD(angle / 9000 + DIR_UP, PAD_DIR_BYTE);        /* a quarter turn: the next DIR_... */
                padButton(code, 0);
                direction_pad[LOBYTE(code) - DIR_UP] = 1;
                break;
            case POV_UP_RIGHT:
                padButton(PAD_DIR(DIR_UP), 0);
                padButton(PAD_DIR(DIR_RIGHT), 0);
                direction_pad[DIR_UP - 1] = 1;
                direction_pad[DIR_RIGHT - 1] = 1;
                break;
            case POV_DOWN_RIGHT:
                padButton(PAD_DIR(DIR_RIGHT), 0);
                padButton(PAD_DIR(DIR_DOWN), 0);
                direction_pad[DIR_RIGHT - 1] = 1;
                direction_pad[DIR_DOWN - 1] = 1;
                break;
            case POV_DOWN_LEFT:
                padButton(PAD_DIR(DIR_DOWN), 0);
                padButton(PAD_DIR(DIR_LEFT), 0);
                direction_pad[DIR_LEFT - 1] = 1;
                direction_pad[DIR_DOWN - 1] = 1;
                break;
            case POV_UP_LEFT:
                padButton(PAD_DIR(DIR_LEFT), 0);
                padButton(PAD_DIR(DIR_UP), 0);
                direction_pad[DIR_LEFT - 1] = 1;
                direction_pad[DIR_UP - 1] = 1;
                break;
            }
        }

        padAxis(state.lX, &axis_x, AXIS_LX);
        padAxis(state.lY, &axis_y, AXIS_LY);
        padAxis(state.lRy, &axis_z, AXIS_RY);
        padAxis(state.lRx, &axis_rz, AXIS_RX);

        for (i = 0; i < 128; i++) {
            u16 code = MAKEWORD(PAD_BUTTON_BYTE, i + PAD_FIRST_BUTTON);
            if (state.rgbButtons[i] & IS_DOWN) {
                padButton(code, 0);
                OLD_BUTTON(i) = 1;
            } else if (OLD_BUTTON(i)) {
                OLD_BUTTON(i) = 0;
                padButton(code, 1);
            }
        }
    }
}

/* Reads all three devices and works out what has changed since the last frame. The result is not used. */
// PC 0x004074c0
int Input::update()
{
    char keys_now[256] = "";
    DWORD i;
    HRESULT hr;

    if (!keyboard) return 0;

    /* the keyboard was lost, because another program was in front: get it back and forget what was held */
    if (FAILED(keyboard->Poll())) {
        if (FAILED(keyboard->Acquire())) {
            clearButtons();
            return 0;
        }
        clearButtons();
    }
    if (mouse_device) mouse_device->Acquire();
    hr = keyboard->GetDeviceState(sizeof keys_now, keys_now);
    if (hr != DI_OK) {
        clear();
        keyboard->Acquire();
        return hr != DI_OK;             /* MATCH: always 1 */
    }

    sub_before = sub;
    before = now;
    for (i = 0; i < 256; i++) {
        if (keys_now[i] & IS_DOWN) {
            key(1, i);
            keys[i] = (char)IS_DOWN;
        } else if (keys[i] & IS_DOWN) {
            keys[i] = 0;
            key(0, i);
        }
    }

    updateMouse();
    updateJoystick();

    trigger = ~now & before;            /* let go: the game takes this as pressed (sfPadGetTrigger) */
    release = (before ^ now) & ~before; /* went down; sfPadGetRelease gives this, in spite of its name */
    sub_trigger = ~sub & sub_before;
    updateStick();
    updateRepeat();
    updateSubRepeat();
    return 1;
}

// PC 0x00407c00
extern "C" void pcPadUpdate(void) { Input::get()->update(); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
