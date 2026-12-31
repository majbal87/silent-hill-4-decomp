/* sh4/game/misc/misc_gameover.c: the "game over" screen after Henry's death, a picture with the words in the middle. The words tremble: in every
   frame a random number of faint copies is drawn above and below them. game.c calls miscGameOver every frame until it returns 1. */
#include "game_misc.h"
#include "sys_storage.h"
#include "sys_sound.h"
#include "game_filter.h"

#define GAMEOVER_TEX FILE_SNAP_GAMEOVER
#define LOGO_W 248                              /* the words' part of the texture; it lies below the picture */
#define LOGO_H 40
#define SHAKE 20                                /* at most this many copies above the words, and one less below */
#define SE_GAMEOVER 0x274b
#define MAX_ALPHA 32.0f                         /* the copies stay fainter than this; the words themselves have 128 */

/* the steps of miscGameOver */
#define GAMEOVER_STEP_INIT      0
#define GAMEOVER_STEP_LOAD_WAIT 1
#define GAMEOVER_STEP_SHOW      2
#define GAMEOVER_STEP_FADE_OUT  3
#define GAMEOVER_STEP_END       4

/* Draws the words once, in the color col. The prototype has no such function; the name is ours. ORDER: do not rename it (docs/evidence.md) */
// XBOX 0x0010ecd0 PC 0x0050d7b0
static void draw_game_over_str(int x, int y, int w, int h, unsigned int col)
{
    static sf2dQuad img;
    static char flag = 0;
    sgTexData *tex;
    unsigned int cbp;

    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 0, 456, LOGO_W, 456 + LOGO_H);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_BLEND);
        sf2dSetAlpha(&img, SF_2D_QUAD, ALPHA_MIX_80);
        flag++;
    }

    tex = sf2dGetTex(GAMEOVER_TEX, 0);
    cbp = sf2dGetCBP(GAMEOVER_TEX, 0);
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dQuadSetColor(&img, col, col, col, col);
    sf2dQuadSetXYWH(&img, (float)x, (float)y, (float)w, (float)h);
    sf2dDraw(&img, SF_2D_QUAD);
}

// XBOX 0x0010ede0 PC 0x0050d8b0
static void draw_game_over(void)
{
    static sf2dQuad img;
    static char flag = 0;
    sgTexData *tex;
    unsigned int cbp;
    int i, num;
    int x, y;

    /* the picture */
    if (!flag) {
        sf2dConstruct(&img, SF_2D_QUAD);
        sf2dQuadSetXYWH(&img, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
        sf2dQuadSetColor(&img, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
        sf2dSetPrim(&img, SF_2D_QUAD, PRIM_TEXTURE);
        sf2dQuadSetUV(&img, 0, 0, 512, 448);
        flag++;
    }
    tex = sf2dGetTex(GAMEOVER_TEX, 0);
    cbp = sf2dGetCBP(GAMEOVER_TEX, 0);
    sf2dSetTexData(&img, SF_2D_QUAD, tex, 1, 0);
    sf2dSetClutData(&img, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&img, SF_2D_QUAD);

    /* the words: copies above them, stronger toward the words, copies below, stronger away from them, and the words themselves */
    x = sfSysEnvDrawBufferWidth() / 2 - LOGO_W / 2;
    y = sfSysEnvDrawBufferHeight() / 2 - LOGO_H / 2;
    num = sgMathRandI() % SHAKE + 1;
    for (i = 0; i < num; i++) draw_game_over_str(x, y - num - 4 + i, LOGO_W, LOGO_H, (u8)ftoi(i * (MAX_ALPHA / num)) << 24 | 0x404040);
    num = sgMathRandI() % SHAKE;
    for (i = 0; i < num; i++) draw_game_over_str(x, y + i, LOGO_W, LOGO_H, (u8)ftoi(i * (MAX_ALPHA / num)) << 24 | 0x404040);
    draw_game_over_str(x, y, LOGO_W, LOGO_H, 0x80808080);
}

/* One frame of the screen. Returns 1 when it is over: after 5 seconds, or at the action key (the Xbox has no mouse click here). */
// XBOX 0x0010f030 PC 0x0050db10
int miscGameOver(void)
{
    static unsigned char draw_flag = 0;
    static unsigned int wait_timer = 0;
    static unsigned char is_game_clear = 0;         /* never set */
    unsigned int wait_limit;
    int rtv = 0;

    sfStepPush();                               /* a step inside GameOver's (game.c) */
    switch (sfStepGet()) {
    case GAMEOVER_STEP_INIT:
        wait_timer = 0;
        sfFileLoad(GAMEOVER_TEX);
        sfStepUp();
        draw_flag = 0;
    /* fall through */
    case GAMEOVER_STEP_LOAD_WAIT:
        if (sfFileWait(1) == 1) {               /* the picture is loaded */
            sfSdCallEx(SE_GAMEOVER, SD_TRACK_AUTO, 1.0f, 0.0f, SD_VOL_FIXED, SD_STOP_NEVER);
            draw_flag = 1;
            sfStepUp();
        }
        break;
    case GAMEOVER_STEP_SHOW:                    /* it fades in and stays */
        sfFilterAutoFadeSetTarget(0, 0x10);
        if (is_game_clear) wait_limit = sfSysEnvFPS() * 10.0f;
        else wait_limit = sfSysEnvFPS() * 5.0f;
        if (++wait_timer >= wait_limit || GamePadChkTrg(0, KEY_ACTION)) {
            wait_timer = 0;
            sfFilterAutoFadeSetTarget(0x80, 0x10);
            sfStepUp();
        }
        break;
    case GAMEOVER_STEP_FADE_OUT:                /* it fades out */
        if (sfFilterAutoFadeCheckEnd()) sfStepUp();
        break;
    case GAMEOVER_STEP_END:
        rtv = 1;
        break;
    }
    sfStepPop();

    if (draw_flag) draw_game_over();
    GameFilterNoiseDrawAsIs();
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
