/* sh4/game/misc/misc_option.h: what is chosen now, one small function for each option. What the values mean: MiscOption in game_misc.h. The
   functions are for the tables of the option menu (misc_option.c), which hold their addresses; others read miscOptionGetPtr() themselves.
   `extern __inline`: the compiler writes each function into every file that sees the header, and the linker keeps the copy of the first one.
   That is pc/main.c, where eleven of them have their place lines (0x33c40 to 0x33ce0). miscOptionGetSound is not in the Xbox program: only a
   function that nothing calls asks for it (misc_option.c). The PC has three more that are not here: RealtimeShadow, an option the Xbox lacks,
   and CamReverse and MoveParallel, options that the Xbox keeps on its button screen (misc_keyconf.c). The prototype's debug data names this
   header. */
#ifndef MISC_OPTION_H
#define MISC_OPTION_H
#include "game_misc.h"

extern __inline int miscOptionGetHeadMotion(void) { return miscOptionGetPtr()->head_motion; }
extern __inline int miscOptionGetHideGauge(void) { return miscOptionGetPtr()->hide_gauge; }
extern __inline int miscOptionGetHideIcon(void) { return miscOptionGetPtr()->hide_icon; }
extern __inline int miscOptionGetVibration(void) { return miscOptionGetPtr()->vibration; }
extern __inline int miscOptionGetSound(void) { return miscOptionGetPtr()->sound; }
extern __inline int miscOptionGetBgmVol(void) { return miscOptionGetPtr()->bgm_vol; }
extern __inline int miscOptionGetSeVol(void) { return miscOptionGetPtr()->se_vol; }
extern __inline int miscOptionGetLanguage(void) { return miscOptionGetPtr()->language; }
extern __inline int miscOptionGetSubtitle(void) { return miscOptionGetPtr()->subtitles; }
extern __inline int miscOptionGetBloodColor(void) { return miscOptionGetPtr()->blood_col; }
extern __inline int miscOptionGetNoiseEffect(void) { return miscOptionGetPtr()->noise_eff; }
extern __inline int miscOptionGetIsWalk(void) { return miscOptionGetPtr()->is_walk; }
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
