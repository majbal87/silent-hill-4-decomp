/* pc/options.c: what is chosen in the options now, and where the player came from: very small functions that other files ask.

   The fifteen miscOptionGet... belong to the header misc_option.h; here stand the copies that the program really has. The option menu's table
   (misc_option.c) holds their addresses: for each line with a choice, but the resolution, the function that says what is chosen.
   MATCH: this file has to come before misc_option.c in the program, and the header after the first two functions (docs/evidence.md). */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_misc.h"
#include "gamemain.h"
#include "pc_misc.h"

/* The stage and the scene the player came from. Only the sound engine asks, for one scene of the water prison (SoundEngine::setChannelVolume). */
// PC 0x00413c10
int gamePrevStage(void) { return gamew.prev_stage; }
// PC 0x00413c20
int gamePrevScene(void) { return gamew.prev_scene; }

#include "misc_option.h"             /* MATCH: only here, not at the top */

// PC 0x00413c30
extern __inline int miscOptionGetHeadMotion(void);

// PC 0x00413c40
extern __inline int miscOptionGetHideGauge(void);

// PC 0x00413c50
extern __inline int miscOptionGetHideIcon(void);

// PC 0x00413c60
extern __inline int miscOptionGetVibration(void);

// PC 0x00413c70
extern __inline int miscOptionGetSound(void);

// PC 0x00413c80
extern __inline int miscOptionGetBgmVol(void);

// PC 0x00413c90
extern __inline int miscOptionGetSeVol(void);

// PC 0x00413ca0
extern __inline int miscOptionGetLanguage(void);

// PC 0x00413cb0
extern __inline int miscOptionGetSubtitle(void);

// PC 0x00413cc0
extern __inline int miscOptionGetBloodColor(void);

// PC 0x00413cd0
extern __inline int miscOptionGetNoiseEffect(void);

// PC 0x00413ce0
extern __inline int miscOptionGetIsWalk(void);

// PC 0x00413cf0
extern __inline int miscOptionGetRealtimeShadow(void);

// PC 0x00413d00
extern __inline int miscOptionGetCamReverse(void);

// PC 0x00413d10
extern __inline int miscOptionGetMoveParallel(void);
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
