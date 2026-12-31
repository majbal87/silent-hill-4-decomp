/* sh4/game/effect/loading.c: what is shown while the game loads: on black, under heavy grain, the round seal of the cult or the pale figure of a man.
   The player can push it about with the left stick and stretch it with the right one, and about four times a second it jumps by itself.

   NowLoadingByObj starts it, NowLoadingKill ends it. It is an object that runs NowLoadingMain; sfObjSearchFunc(NowLoadingMain)
   tells whether it is there. It is drawn by NowLoadingDrawControl, late in every frame (GameExecPostdrawOt), but below
   the fade to black (sf_filter_auto.c), which it uses to appear and to go away. */
#include "game_filter.h"
#include "gamemain.h"
#include "sf_message.h"
#include "game_effect.h"
#include "sys_storage.h"

typedef struct {
    sfObj *obj;                                 /* 00 */
    int kind;                                   /* 04 which picture, 0..5: see NL_UV_data */
    int x, y;                                   /* 08 how far it is from the middle of the screen */
    int rx, ry;                                 /* 10 its size, 100 to 1500; 500: as large as in the texture */
    int timer;                                  /* 18 frames to wait at the beginning */
} NowLoadingWork;

static int NL_UV_data[18] = {                   /* where they are in the texture: x, y, width. Each is 128 high */
    0, 0, 128,                                  /* the seal in red */
    128, 0, 64,                                 /* a man ... */
    192, 0, 64,
    0, 128, 128,                                /* the seal in white */
    128, 128, 64,
    192, 128, 64
};
#define NL_H 128
#define NL_TEX_FILE ARC(FILE_SYSTEM_LOAD, 3)
static NowLoadingWork nl_work;

/* obj->step. The steps 2 and 3 have no name: they only pass, one frame each */
#define NL_STEP_INIT   0
#define NL_STEP_WAIT   1                        /* 30 frames */
#define NL_STEP_CHOOSE 4
#define NL_STEP_FADE   5                        /* until the game's fade to black is over */
#define NL_STEP_SHOWN  6
#define NL_STEP_END    7                        /* until it has faded away */

// XBOX 0x00038f60 PC 0x00431a60
void NowLoadingMain(sfObj *obj)
{
    float lx, ly;
    float rx, ry;
    int cnt;

    switch (obj->step) {
    case NL_STEP_INIT:
        nl_work.timer = 30;                     /* XBOX: a second; the PC waits 10 frames */
        obj->step++;
        break;
    case NL_STEP_WAIT:
        if (--nl_work.timer == 0) obj->step++;
        break;
    default:
        obj->step++;
        break;
    case NL_STEP_CHOOSE:
        nl_work.kind = sgMathRandI() % 6;       /* on the PC never 2 or 5, so two of the four men are never shown there */
        cnt = 10;
        while (cnt--) {                         /* not too near the middle; ten tries */
            nl_work.x = 192.0f * sgMathRandF();
            nl_work.y = 192.0f * sgMathRandF();
            if (nl_work.x + nl_work.y > 96) break;
        }
        if (sgMathRandI() & 1) nl_work.x = -nl_work.x;
        if (sgMathRandI() & 1) nl_work.y = -nl_work.y;
        nl_work.rx = 500;
        nl_work.ry = 500;
        obj->step++;
        break;
    case NL_STEP_FADE:
        if (sfFilterAutoFadeCheckEnd()) {
            sfFilterAutoFadeSetTarget(0, 16);
            obj->step++;
        }
        break;
    case NL_STEP_END:
        if (sfFilterAutoFadeCheckEnd()) {
            GameObjDestruct(obj);
            break;
        }
    /* fall through */
    case NL_STEP_SHOWN:
        lx = sfPadGetAnalogLX(0);
        ly = sfPadGetAnalogLY(0);
        rx = sfPadGetAnalogRX(0);
        ry = sfPadGetAnalogRY(0);

        nl_work.x = nl_work.x + 8.0f * lx * sgMathRandF();
        nl_work.y = nl_work.y + 8.0f * ly * sgMathRandF();
        nl_work.rx = nl_work.rx + 32.0f * rx * sgMathRandF();
        nl_work.ry = nl_work.ry - 32.0f * ry * sgMathRandF();
        if (nl_work.rx > 1500) nl_work.rx = 1500;
        if (nl_work.rx < 100) nl_work.rx = 100;
        if (nl_work.ry > 1500) nl_work.ry = 1500;
        if (nl_work.ry < 100) nl_work.ry = 100;

        /* it jumps, in one frame of eight; one jump in eight can go twice as far */
        if ((sgMathRandI() & 7) == 7) {
            lx = 32.0f * sgMathRandFs();
            ly = 32.0f * sgMathRandFs();
            if ((sgMathRandI() & 7) == 7) {
                lx *= 2.0f;
                ly *= 2.0f;
            }
            nl_work.x = nl_work.x + lx;
            nl_work.y = nl_work.y + ly;
        }
        break;
    }
}

// XBOX 0x00039220 PC 0x00431d40
void NowLoadingDrawFunc(sfObj *obj)
{
    void *tdata_addr;
    sgTexData *tex;
    unsigned int cbp;
    int x0, y0, x1, y1;
    int u, v, w0;
    int w, h;
    int nl_x0_limit, nl_y0_limit, nl_x1_limit, nl_y1_limit;

    switch (obj->step) {
    case 8:                                     /* does not occur: the object goes at the end of NL_STEP_END */
    case NL_STEP_END:
    case NL_STEP_SHOWN:
        /* the screen black */
        pcPrimClear();
        pcPrimRect(-20.0f, -20.0f, (float)(sfSysEnvDrawBufferWidth() + 20), (float)(sfSysEnvDrawBufferHeight() + 20), 1.0f, 1.0f, 1.0f, 1.0f,
                   0x80000000, 0x80000000);
        pcPrimDraw(ALPHA_MIX, PRIM_SPRITE, TEST_ALL_PASS, 0, 0, 1.0f, 1.0f, 0, 1.0f, 1, PC_SPACE_PS2);

        tdata_addr = sfFileArcGetAddress(NL_TEX_FILE);
        tex = sgTexArcGetTexture(tdata_addr, 0);
        cbp = (u32)sgTexArcGetClut(tdata_addr, 0);
        pcTexSet(tex, 0);
        pcTexSetClut(cbp, 0, 0);

        u = NL_UV_data[nl_work.kind * 3];
        v = NL_UV_data[nl_work.kind * 3 + 1];
        w0 = NL_UV_data[nl_work.kind * 3 + 2];
        w = w0 * nl_work.rx / 1000;
        w = w * SCR_PIXEL_ASPECT;
        h = NL_H * nl_work.ry / 1000;

        x0 = sfSysEnvDrawBufferWidth() / 2 - w;
        y0 = sfSysEnvDrawBufferHeight() / 2 - h;
        x1 = sfSysEnvDrawBufferWidth() / 2 + w;
        y1 = sfSysEnvDrawBufferHeight() / 2 + h;

        /* it stays on the screen */
        nl_x0_limit = 0;
        nl_y0_limit = 0;
        nl_x1_limit = sfSysEnvDrawBufferWidth();
        nl_y1_limit = sfSysEnvDrawBufferHeight();
        if (x0 + nl_work.x < nl_x0_limit) nl_work.x = nl_x0_limit - x0;
        if (x1 + nl_work.x > nl_x1_limit) nl_work.x = nl_x1_limit - x1;
        if (y0 + nl_work.y < nl_y0_limit) nl_work.y = nl_y0_limit - y0;
        if (y1 + nl_work.y > nl_y1_limit) nl_work.y = nl_y1_limit - y1;

        pcPrimClear();
        pcPrimRect((float)(x0 + nl_work.x), (float)(y0 + nl_work.y), (float)(x1 + nl_work.x), (float)(y1 + nl_work.y),
                   (float)u, (float)v, (float)(u + w0), (float)(v + NL_H), 0x33333333, 0x33333333);
        pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX, TEST_ALL_NO_Z, 1, tex, -1.0f, -1.0f, 0, 1.0f, 1, PC_SPACE_PS2);
        break;
    case NL_STEP_FADE:
    case NL_STEP_CHOOSE:
        break;
    }
}

// XBOX 0x00039510 PC 0x00432010
void NowLoadingDrawControl(void)
{
    sfObj *optr = sfObjSearchFunc(NowLoadingMain);

    if (optr) {
        NowLoadingDrawFunc(optr);
        GameFilterNoiseDrawForce(128);
    }
}

/* Starts it, if it is not there yet. */
// XBOX 0x00039540 PC 0x00432040
void NowLoadingByObj(void)
{
    sfObj *optr = sfObjSearchFunc(NowLoadingMain);

    if (!optr) {
        nl_work.obj = sfObjAllocate();
        sfObjConstruct(nl_work.obj, NowLoadingMain);
    }
}

/* Ends it. The screen fades to black; if the picture was up already, it stays until that is done. */
// XBOX 0x00039570 PC 0x00432070
void NowLoadingKill(void)
{
    if (sfObjSearchFunc(NowLoadingMain)) {
        if (nl_work.obj->step >= NL_STEP_SHOWN) nl_work.obj->step = NL_STEP_END;
        else GameObjDestruct(nl_work.obj);
        sfFilterAutoFadeSetTarget(128, 8);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
