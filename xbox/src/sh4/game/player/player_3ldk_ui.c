/* sh4/game/player/player_3ldk_ui.c: where the player wants to look while the game is seen through Henry's eyes: the right stick and the camera
   button. How he walks there: PlayerAnotherGetUI in player_another_ui.c. */
#include "player.h"
#include "game_misc.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"
#include <string.h>

_player3ldkUiWork p3ldk_ui_work = { 0 };  /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c) */

/* Asks the sticks. Everything stays 0 when he is dead, and while an event turns the camera to something. The PC version also asks the mouse here
   and does not look while the camera is held; the Xbox has neither. */
// XBOX 0x0012d9d0 PC 0x0052e0b0
_player3ldkUiWork *Player3ldkGetUIWork(void)
{
    unsigned int push = sfPadGet(0);
    float analogLY, analogLX;
    int shakeLevel;
    int silentMove;

    sfPadGetTrigger(0);
    analogLY = -1.0f * GamePadGetAnalogLY(0);
    analogLX = GamePadGetAnalogLX(0);
    shakeLevel = p3ldk_ui_work.shakeLevel;
    memset(&p3ldk_ui_work, 0, sizeof(p3ldk_ui_work));
    p3ldk_ui_work.shakeLevel = shakeLevel;
    if (playerw[0].battle_stat >= PB_STAT_DEAD || gamew.gameover) return &p3ldk_ui_work;
    if (Camera3ldkEventIsActive() && !cam3_afwork.finish) return &p3ldk_ui_work;
    silentMove = 0;
    if (push & SF_PAD_CANCEL) silentMove = 1;         /* he is to sneak; but nobody asks for forward */
    if (!(0.01f >= analogLY && -0.01f <= analogLY)) {
        if (silentMove) p3ldk_ui_work.forward = 0.6f * analogLY;
        else p3ldk_ui_work.forward = 1.4f * analogLY;
    }
    if (!(0.01f >= analogLX && -0.01f <= analogLX)) {
        if (!miscOptionGetPtr()->move_parallel) p3ldk_ui_work.rot[1] = 0.6f * analogLX;
    }
    p3ldk_ui_work.eye[0] = -1.0f * GamePadGetAnalogRY(0);
    p3ldk_ui_work.eye[1] = GamePadGetAnalogRX(0);
    p3ldk_ui_work.eye[2] = 0.0f;
    p3ldk_ui_work.eye[3] = 1.0f;
    /* MATCH: 0.0f first; turned round 41 bytes differ */
    if (0.0f != p3ldk_ui_work.eye[0] || 0.0f != p3ldk_ui_work.eye[1]) p3ldk_ui_work.eye_move = 1;
    if (GamePadChk(0, KEY_3LDK_CAM_RESET)) p3ldk_ui_work.eye_reset = 1;
    return &p3ldk_ui_work;
}

// XBOX 0x0012db60 PC 0x0052e330
_player3ldkUiWork *Player3ldkGetWork(int player_no) { return &p3ldk_ui_work; }

/* The PC has 16 unused bytes here; the Xbox program has no room for them (player_another_ui.c's variables begin right behind p3ldk_ui_work). */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
