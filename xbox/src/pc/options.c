/* pc/options.c: where the player is and where he came from: three very small functions that other files ask.

   XBOX: in the Xbox program the file stands between sg_emmodel.c and sg_emrender.c (0x29310 to 0x29345), and has one function more than the
   PC's: gameInAnotherWorld. The fifteen miscOptionGet... that the PC source has in this file are not here: they are functions of the header
   misc_option.h, and the Xbox program has its copies of eleven of them in front of main.c (see there; the other four are not in the program).
   So on the PC, too, they most likely are main.c's copies, and this file ends with gamePrevScene. */
#include "gamemain.h"
#include "pc_misc.h"

/* Returns 1 in the other world's stages, 0 in the flat and in the tunnel. Xbox only (name ours): GameStageStart, PlayerUIItemORShoot and
   PlayerBattleMain call it (0xfce6a, 0x12fb59, 0x137bb0); the others have it inline (gamemain.h). The line below makes the compiler write it out here. */
// XBOX 0x00029310
extern int gameInAnotherWorld(void);

/* The stage and the scene the player came from. Only the sound engine asks (SoundEngine::setChannelVolume), for one scene of the water prison. */
// XBOX 0x00029330 PC 0x00413c10
int gamePrevStage(void) { return gamew.prev_stage; }
// XBOX 0x00029340 PC 0x00413c20
int gamePrevScene(void) { return gamew.prev_scene; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
