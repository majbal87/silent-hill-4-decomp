/* pc/wait_screen.c: a box with a text over the frozen frame, which waits for a button. It comes when a gamepad that was used has been pulled
   out, or when there is none at all (waitScreenNeeded in input.cpp).
   XBOX: on the PC the box never comes, has no text, and waitScreenNeeded always answers 0. */
#include "sys_env.h"
#include "sys_apps.h"
#include "game_message.h"
#include "pc_misc.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "pc_input.h"
#include "pc_sound.h"
#include "ps2_sys.h"

#define MES_PAD_MISSING 0xc0                     /* of MES_PACK_COMMON. Not read: by its place, the request to plug the gamepad in again */

static int allowed;

/* The title forbids the box in every frame (step.c), and a demo (cut scene) forbids it until it is over, except the half demos. Loading, the
   options and the game, which follow the title, allow it again (step.c), and so do the end of a demo and the level select.
   XBOX: here a film (movie.cpp), the lower bar while it is shown (game_gui.c) and the soft reset forbid it too, and the end of a film, some
   scenes of room 302 (ev_3ldk0_demo.c, ev_3ldk0_peepdoor.c, ev_3ldk0_peeproom.c) and room_outside.c allow it. */
// XBOX 0x00015120 PC 0x004052d0
void waitScreenAllow(void)
{
    pcPadForgetMissing();
    allowed = 1;
}

// XBOX 0x00015130 PC 0x004052e0
void waitScreenForbid(void) { allowed = 0; }

// XBOX 0x00015140 PC 0x004052f0
static void waitScreenDraw(void)
{
    PauseTextureDraw(2);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x10101010, 0x10101010);         /* the whole screen darker */
    pcPrimRect(100.0f, 140.0f, 540.0f, 340.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x80303080, 0x80303080);     /* the box's edge, red */
    pcPrimRect(104.0f, 143.0f, 536.0f, 337.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x80141414, 0x80141414);     /* the box, dark gray */
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE_PASS, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
}

/* Called at the end of every frame (SwapFrameBuffer). If the box is needed, the game stands still in here until START or A is
   pressed; then the missing gamepad is forgotten. `what`, the socket, is not used. */
// XBOX 0x00015220 PC 0x004053d0
void pcMessageUpdate(void)
{
    int what;
    int go_on;

    if (allowed && waitScreenNeeded(&what)) {
        MakePauseTexture(2);                    /* not 1: that one belongs to the pause (raster.c) */
        pcSoundPause();
        do {
            go_on = 1;
            sfPadRead();
            if ((sfPadGetTrigger(0) & SF_PAD_START) || (sfPadGetTrigger(0) & SF_PAD_DECIDE)) go_on = 0;     /* START or A */
            waitScreenDraw();
            sfMessageBufferClear();
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            sfMessageSetAlpha(0x80);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            MessagePutAlign(MES_PACK_COMMON, MES_PAD_MISSING, 256, 220, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_MIDDLE);
            sfMessageSetFontTexture();
            sfMessageDraw();
            sfMessageBufferClear();
            IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
        } while (go_on);
        pcPadForgetMissing();
        pcSoundResume();
    }
}

/* The PC has 12 unused bytes here; the Xbox program has no room for them. */
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
