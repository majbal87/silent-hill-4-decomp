/* pc/wait_screen.c: a box over the frozen picture that waits for a button. It never comes: waitScreenNeeded, the
   question that would bring it up, always answers 0 in this version. Guess: the console version's "connect the controller again". */
#include "sys_env.h"
#include "sys_apps.h"
#include "game_message.h"
#include "pc_misc.h"
#include "pc_d3d.h"
#include "pc_sound.h"
#include "ps2_sys.h"
#include <d3d8.h>

static int allowed;

/* The title forbids the box in every frame, and a demo (cut scene) forbids it until it is over, except the half demos. Loading, the options and the
   game, which follow the title, allow it again (step.c), and so do the end of a demo and the level select. */
// PC 0x004052d0
void waitScreenAllow(void)
{
    pcEmpty();
    allowed = 1;
}

// PC 0x004052e0
void waitScreenForbid(void) { allowed = 0; }

// PC 0x004052f0
static void waitScreenDraw(void)
{
    PauseTextureDraw(2);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x10101010, 0x10101010);         /* the whole screen darker */
    pcPrimRect(100.0f, 140.0f, 540.0f, 340.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x80303080, 0x80303080);     /* the box's edge, red */
    pcPrimRect(104.0f, 143.0f, 536.0f, 337.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0x80141414, 0x80141414);     /* the box, dark gray */
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE_PASS, 0, NULL, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
}

/* Called at the end of every frame (SwapFrameBuffer). If the box is needed (never, see above), the game stands still in here until START or the decide
   button is pressed. No text is put into the box: the messages are cleared before they are drawn. */
// PC 0x004053d0
void pcMessageUpdate(void)
{
    int what;
    int go_on;

    if (allowed && waitScreenNeeded(&what)) {
        MakePauseTexture(2);
        pcSoundPause();
        do {
            go_on = 1;
            sfPadRead();
            if ((sfPadGetTrigger(0) & SF_PAD_START) || (sfPadGetTrigger(0) & SF_PAD_DECIDE)) go_on = 0;
            waitScreenDraw();
            sfMessageBufferClear();
            sfMessageSetFontType(SF_MES_FONT_TYPE_SMALL);
            sfMessageSetAlpha(0x80);
            sfMessageSetColor(SF_MES_COLOR_WHITE);
            sfMessageSetFontTexture();
            sfMessageDraw();
            sfMessageBufferClear();
            IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
        } while (go_on);
        pcEmpty();
        pcSoundResume();
    }
}

/* STAND-IN: 12 bytes that nothing uses, only to keep their place in memory */
static int unused_6e8e8c[3] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
