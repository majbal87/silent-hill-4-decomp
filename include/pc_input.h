/* src/pc/input.cpp: the PC version's own input: mouse, keyboard and game pad through DirectInput 8 (0x405490 to 0x407c10). There is no prototype for
   it. The game asks for the mouse directly; the buttons of keyboard and pad go through sf_pad2.c (sfPad...) and game_pad.c (GamePad...).
   Every key and every part of a game pad has a number, the "code":
   keyboard: DirectInput's key number (DIK_...);
   game pad: low byte / high byte = 01 or 03 / number of the axis (pushed to its low or high end): 00, 04 the left stick across and down, 14, 08 the
             right one,   1 to 4 / 20h (the direction pad: up, right, down, left),   80h / 30h + number of the button.
   The player chooses one key and one pad code for each of 27 actions; drc.dll reads them from input.ini. */
#ifndef PC_INPUT_H
#define PC_INPUT_H
#include "sh4.h"
#include "sys_apps.h"           /* _sfMenuObjRect */
#include <stdlib.h>
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------- the mouse */
typedef struct {
    int own_pointer;            /* 00  always 1: place and movement count, whether the pointer is shown or not. 0: only movement while a button is held */
    u32 used;                   /* 04  MOUSE_USED_...: what the player moves or presses. Nothing reads it */
    int dx, dy;                 /* 08  moved since the last frame */
    int wheel;                  /* 10  above 0 turned away from the player, below 0 toward him */
    POINT at;                   /* 14  pixels from the top left of the window */
    float fx, fy;               /* 1c  the same, 0 to 1. Nothing reads it */
    int left, right, middle;    /* 24  buttons: 1 held down */
} MouseState;                   /* 0x30 bytes */
#define MOUSE_USED_DX     0x01
#define MOUSE_USED_DY     0x02
#define MOUSE_USED_WHEEL  0x04
#define MOUSE_USED_LEFT   0x08
#define MOUSE_USED_RIGHT  0x10
#define MOUSE_USED_MIDDLE 0x20
extern MouseState mouse;        /* 0x5ff268 */
extern MouseState mouse_before; /* 0x5ff298  one frame earlier */

/* An area of the screen, in the PS2's measures: the whole screen is 512 x 448. With whole numbers it is a menu item's, _sfMenuObjRect. */
typedef struct { float x, y, w, h; } MouseAreaF;

int mouseLeftPressed(void);     /* 0x405490  went down in this frame */
int mouseRightPressed(void);    /* 0x4054b0 */
int mouseMiddlePressed(void);   /* 0x4054d0 */
int mouseLeft(void);            /* 0x4054f0  is down */
int mouseRight(void);           /* 0x405500 */
int mouseLeftHeld(void);        /* 0x405510  is down, and was before */
int mouseWheelUp(void);         /* 0x405530 */
int mouseWheelDown(void);       /* 0x405550 */
int mouseInLeftArrow(void);     /* 0x405570  is the pointer on one of the two arrows that turn the pages of the options screen? */
int mouseInRightArrow(void);    /* 0x405600 */
int mouseInArea(_sfMenuObjRect *part);  /* 0x405690  is it in this area? */
int mouseInAreaF(MouseAreaF *part);     /* 0x405760 */
int mouseMovedX(void);          /* 0x405810 */
int mouseMovedY(void);          /* 0x405830 */
int mouseMoved(void);           /* 0x405850 */
int mouseDX(void);              /* 0x405870 */
int mouseDY(void);              /* 0x405880 */
void mouseShow(void);           /* 0x405890  for this frame: who wants the pointer calls it in each */
void mouseHide(void);           /* 0x4058b0 */
void mouseFree(void);           /* 0x4058d0  for this frame: mouseUpdate does not hold the hidden pointer in its place */
void mouseSetPlace(double x, double y);         /* 0x4058f0  these two in the PS2's measures, as MouseAreaF */
void mouseGetPlace(float *x, float *y);         /* 0x405980 */
void mouseUpdate(void);         /* 0x4059e0  once a frame, from the main loop */

/* A movement of the mouse as a stick's. BUG (original): meant to stay within -1 to 1, but abs is the one for whole numbers, so anything below 2 gets
   through: nearly twice what the stick can give. */
static __inline float pcMouseToStick(int move)
{
    float d = move * (1.0f / 24.0f);
    float len = (float)abs((int)d);
    if (1.0f < len) d = d / len;
    return d;
}

/* ---------------------------------------------------------------- keyboard and game pad */
#define N_ACTIONS   27
#define N_KEY_CODES 144
#define N_PAD_CODES 45

typedef struct { DWORD key, pad; } ActionCodes;                 /* what drc.dll's GetPAM fills in for each action; 0: none */
typedef HRESULT (*GetPAMFunc)(ActionCodes *codes, int n_numbers, const char **names);          /* n_numbers: two for each name */
/* for the options. An action's key is given as its place in key_codes or pad_codes; -1: none */
extern DWORD key_codes[N_KEY_CODES];                            /* 0x5ff4b0 */
extern DWORD pad_codes[N_PAD_CODES];                            /* 0x5ff6f0  button 15 stands in it twice; the list of names in misc_keyconf.c
                                                                   has it once */
int padConfigDefault(int *keys, int n_keys, int *pads, int n_pads);     /* 0x405c00 1: done, 0: n_keys is not N_ACTIONS; n_pads is not
                                                                           looked at. The next two check both */
int padConfigRead(int *keys, int n_keys, int *pads, int n_pads);        /* 0x405f00 */
int padConfigWrite(int *keys, int n_keys, int *pads, int n_pads);       /* 0x406090 writes input.ini; 0 also if that fails */

/* for the game */
void pcPadReadConfig(void);                                     /* 0x406910 uses the player's choice from now on */
void pcPadRumbleStart(int act_no);                              /* 0x406bd0 act_no is not used: one vibration for both motors */
void pcPadRumbleStop(int act_no);                               /* 0x406bf0 */
void pcPadRumblePause(void);                                    /* 0x406c10 */
void pcPadRumbleResume(void);                                   /* 0x406c30 */
int pcPadWhichKey(void);                                        /* 0x4070a0 the first key that is down, as its place in key_codes; -1: none */
int pcPadWhichPad(void);                                        /* 0x407160 the same for the game pad */
int pcInputInit(void);                                          /* 0x407360 */
int pcPadInit(HWND window);                                     /* 0x4073a0 */
int pcPadSetRapid(int group, u16 bits, u8 interval, u8 delay);  /* 0x4073c0 group 0, 1: buttons; 2: the sticks' directions */
void pcPadQuit(void);                                           /* 0x407400 */
DWORD pcPadGet(void);                                           /* 0x407430 for sfPadGet: those that are down */
DWORD pcPadGetTrigger(void);                                    /* 0x407440 for sfPadGetTrigger: buttons that went UP in this frame: the game takes
                                                                   one as pressed when it is let go */
DWORD pcPadGetRelease(void);                                    /* 0x407450 for sfPadGetRelease: those that went down */
DWORD pcPadGetRepeat(void);                                     /* 0x407460 for sfPadGetRepeat: the lists for saving and loading, the item box;
                                                                   see Input::updateRepeat */
DWORD pcPadGetSubRepeat(void);                                  /* 0x407470 the same for the sticks' directions, for sfPadGetPageDir */
void pcPadGetStick(short *lx, short *ly, short *rx, short *ry); /* 0x407480 made from keys and pad: each is 0 or pushed all the way */
void pcPadUpdate(void);                                         /* 0x407c00 once a frame, from sfPadRead: reads all three devices */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
