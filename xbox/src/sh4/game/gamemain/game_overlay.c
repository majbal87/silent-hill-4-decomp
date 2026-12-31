/* sh4/game/gamemain/game_overlay.c: on the PS2 the code of each stage up to the last was a file of its own, read when the stage began
   ("overlay"). This program holds all of it: the functions that loaded it only return 1 (sf_overlay.c). */
#include "gamemain.h"
#include "sys_storage.h"

static char *name_stage[14] = {
    0, "o_3ldk.bin", "o_subway.bin", "o_forest.bin", "o_water.bin", "o_build.bin", "o_home.bin", "o_hospit.bin", "o_past.bin", "o_last.bin"
};
static int load_start;

// XBOX 0x000fa7b0 PC 0x004f7c80
int GameOverlaySetStage(int stage)
{
    if (!name_stage[stage]) {
        load_start = 0;
        return 1;
    }
    load_start = sfOverlayLoadStart(name_stage[stage], sfOverlayGetGroupAddress(1));
    return load_start;
}

// XBOX 0x000fa7f0 PC 0x004f7cc0
int GameOverlayWait(void)
{
    if (load_start) return sfOverlayLoadWait();
    return 1;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
