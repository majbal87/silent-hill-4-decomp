/* sh4/game/player/player_3ldk_ui.c: where the player wants to look while the game is seen through Henry's eyes: the right stick, the mouse and the
   camera button. How he walks there: PlayerAnotherGetUI in player_another_ui.c. */
#include "player.h"
#include "game_misc.h"
#include "pc_input.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"
#include <string.h>
#include <stdlib.h>

_player3ldkUiWork p3ldk_ui_work;

/* Asks the sticks and the mouse. Everything stays 0 when he is dead, and while an event turns the camera to something.

   The finished program was changed here by hand (docs/hand-edits.md). Where the line marked HAND EDIT stands, it
   now jumps to 0x5b6290, which first multiplies by 1 or -1, as an option says. This is Konami's version. */
// PC-EDITED 0x0052e0b0
_player3ldkUiWork *Player3ldkGetUIWork(void)
{
    unsigned int push = sfPadGet(0);
    float analogLY, analogLX;
    int shakeLevel;
    int silentMove;
    float pad_y, pad_x;                         /* the PC's */
    float len;

    sfPadGetTrigger(0);
    analogLY = -1.0f * GamePadGetAnalogLY(0);
    analogLX = GamePadGetAnalogLX(0);
    shakeLevel = p3ldk_ui_work.shakeLevel;
    memset(&p3ldk_ui_work, 0, sizeof(p3ldk_ui_work));
    p3ldk_ui_work.shakeLevel = shakeLevel;
    if (playerw[0].battle_stat >= PB_STAT_DEAD || gamew.gameover) return &p3ldk_ui_work;
    if (Camera3ldkEventIsActive() && !cam3_afwork.finish) return &p3ldk_ui_work;
    silentMove = 0;
    if (mouseRight() || (push & SF_PAD_CANCEL)) silentMove = 1;         /* he is to sneak; but nobody asks for forward */
    if (!(0.01f >= analogLY && -0.01f <= analogLY)) {
        if (silentMove) p3ldk_ui_work.forward = 0.6f * analogLY;
        else p3ldk_ui_work.forward = 1.4f * analogLY;
    }
    if (!(0.01f >= analogLX && -0.01f <= analogLX)) {
        if (!miscOptionGetPtr()->move_parallel) p3ldk_ui_work.rot[1] = 0.6f * analogLX;
    }
    p3ldk_ui_work.eye[0] = -1.0f * GamePadGetAnalogRY(0);
    p3ldk_ui_work.eye[1] = GamePadGetAnalogRX(0);
    pad_y = p3ldk_ui_work.eye[0];
    pad_x = p3ldk_ui_work.eye[1];

    /* The mouse goes before the stick. BUG (original): it was meant to stay within the stick's -1 to 1, but abs is the one for whole numbers, so
       anything below 2 gets through. With the mouse the view can turn up to twice as fast to the side as with the stick, and up and down four
       times. */
    if (mouseMovedY()) {
#ifdef GOG_EDITS                        /* "reverse" in the options turns the mouse round as well, not the stick alone */
        p3ldk_ui_work.eye[0] = mouseDY() * (miscOptionGetPtr()->cam_reverse ? -1.0f : 1.0f) * (-1.0f / 24.0f);
#else
        p3ldk_ui_work.eye[0] = mouseDY() * (-1.0f / 24.0f);     /* HAND EDIT */
#endif
        len = abs(p3ldk_ui_work.eye[0]);
        if (1.0f < len) p3ldk_ui_work.eye[0] /= len;
    }
    if (mouseMovedX()) {
        p3ldk_ui_work.eye[1] = mouseDX() * (1.0f / 24.0f);
        len = abs(p3ldk_ui_work.eye[1]);
        if (1.0f < len) p3ldk_ui_work.eye[1] /= len;
    }

    if (pcPlayer3ldkIsFocus() || pcPlayer3ldkIsEvent()) {       /* the camera is held: no mouse either */
        p3ldk_ui_work.eye[0] = pad_y;
        p3ldk_ui_work.eye[1] = pad_x;
    }
    p3ldk_ui_work.eye[2] = 0.0f;
    p3ldk_ui_work.eye[3] = 1.0f;
    if (0.0f != p3ldk_ui_work.eye[0] || 0.0f != p3ldk_ui_work.eye[1]) p3ldk_ui_work.eye_move = 1;
    if (GamePadChk(0, KEY_SEARCHVIEW)) p3ldk_ui_work.eye_reset = 1;
    return &p3ldk_ui_work;
}

// PC 0x0052e330
_player3ldkUiWork *Player3ldkGetWork(int player_no) { return &p3ldk_ui_work; }

/* 16 unused bytes in memory; not known what they were (docs/evidence.md) */
static int unused_10a18f0[4] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
