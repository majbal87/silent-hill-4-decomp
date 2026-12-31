/* pc/input.cpp: the Xbox's gamepads (0x14710 to 0x15120), as sf_pad2.c (sfPad...) and wait_screen.c ask for them.
   XBOX: the PC's header of this name describes another file: mouse, keyboard, the player's choice of keys and one gamepad through DirectInput. None of
   that is in the Xbox program (see input.cpp), so its declarations are gone from here: mouse..., padConfig..., pcMouseToStick, key_codes, pad_codes,
   pcPadReadConfig, pcPadRumbleStart, ...Stop, ...Pause and ...Resume, pcPadWhichKey, pcPadWhichPad, pcInputInit, pcPadQuit, pcPadGetRelease,
   pcPadGetSubRepeat. What is left takes a socket (0 to 3) and, for the buttons, a place to write them to.
   waitScreenNeeded, also of input.cpp, is declared in ps2_sys.h, where the PC has it. */
#ifndef PC_INPUT_H
#define PC_INPUT_H
#include "sh4.h"
#include "sys_apps.h"
#ifdef __cplusplus
extern "C" {
#endif

void pcPadInit(void);                                                       /* 0x14ec0 opens the gamepads that are plugged in at the start */
void pcPadGet(int port, u32 *buttons);                                      /* 0x14f10 the buttons that are down */
void pcPadGetTrigger(int port, u32 *buttons);                               /* 0x14f30 those that went down in this frame */
void pcPadGetRepeat(int port, u32 *buttons);                                /* 0x14f50 those, and the held ones whose time has come again */
int pcPadRumble(int unused, float left, float right, int unused2);          /* 0x14f70 a strength from 0 to 1 for each motor of the gamepad used last;
                                                                               -1 or less: leave that motor as it is. The socket and the number of
                                                                               frames that sf_pad2.c hands over are not read. The name is ours */
void pcPadGetStick(int port, short *lx, short *ly, short *rx, short *ry);   /* 0x14fa0 */
void pcPadForgetMissing(void);                                              /* 0x15000 the wait screen is over. The name is ours */
void pcPadSetRapid(int group, u16 bits, u8 interval, u8 delay);             /* 0x15010 group 0, 1, 2: which buttons repeat while they are held */
int pcPadUpdate(void);                                                      /* 0x15110 once a frame, from sfPadRead */
#ifdef __cplusplus
}
#endif
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
