/* sh4/game/misc/misc_logo.c: what one sees first when the program starts: the logo of Konami, that of Konami Computer Entertainment Tokyo, and the
   warning that parts of the game are violent. Each fades in within a second, stays for two and fades out within one.

   step.c calls KonamiLogoDrawMain in every frame, and only once in a run of the program: later one goes straight to the title (gamew.logo_displayed).
*/
#include "game_misc.h"
#include "sf_message.h"
#include "sys_storage.h"
#include "game_message.h"

#define LOGO_TEX FILE_SNAP_OPENING              /* the file with these pictures. XBOX: they are numbers 0, 1, 2 (the PC: 0, 2, 3) */
#define PICT_KONAMI  0
#define PICT_TYO     1
#define PICT_WARNING 2                          /* only the background */
/* the step of KonamiLogoDrawMain behind the three of its table logo_func: all pictures have been shown */
#define LOGO_END 3
/* the steps of misc_LogoTexLoad */
#define LOAD_STEP_START 0
#define LOAD_STEP_WAIT  1
/* the steps of misc_LogoDraw; for each picture again from DRAW_STEP_NEXT on */
#define DRAW_STEP_INIT     0
#define DRAW_STEP_NEXT     1                    /* the next picture begins */
#define DRAW_STEP_FADE_IN  2
#define DRAW_STEP_STAY     3
#define DRAW_STEP_FADE_OUT 4
#define LOGO_NUM 3
#define DEPTH_MAX 128
/* The time of so many frames at 30 a second. It is given numbers made with sfSysEnvFPS(), which is right only at 30 frames a second; the Xbox
   program sets no other rate (sys_fps, d3d_device.c). */
#define TIME(frames) ((frames) * (sfSysEnvFPS() / 30.0f))
/* the change of the darkness in a frame that takes it from black to clear, or back, in a second. The time is cut to a whole number of
   frames before it divides */
#define FADE_SPEED (itof(DEPTH_MAX) / itof((int)TIME(sfSysEnvFPS())))
#define MES_WARNING 0x8c                        /* "Some parts of this game may be considered violent or cruel." XBOX: 0x8c (the PC: 0xc5) */

/* depth: how dark it is, DEPTH_MAX is black; speed: its change in a frame; cnt: the frames in which the picture stands still */
typedef struct { float depth, speed; int cnt; } FadeWork;
static FadeWork fade_work;
static sf2dQuad logo2;                          /* for the second picture */
static sf2dQuad logo;                           /* for the other two */

// XBOX 0x00119fc0 PC 0x00518900
int misc_LogoTexLoad(void)
{
    int rtv = 0;

    sfStepPush();
    switch (sfStepGet()) {
    case LOAD_STEP_START:
        if (sfFileLoad(LOGO_TEX) == 0) sfStepUp();
        break;
    case LOAD_STEP_WAIT:
        if (sfFileWait(1) == 1) rtv = 1;
        break;
    }
    sfStepPop();
    return rtv;
}

// XBOX 0x0011a010 PC 0x00518950
static int misc_LogoConstruct(void)
{
    sf2dConstruct(&logo, SF_2D_QUAD);
    sf2dQuadUseSprite(&logo);
    sf2dQuadSetXYWH(&logo, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetColor(&logo, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(&logo, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dSetPrim(&logo, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&logo, 0, 0, 512, 448);

    sf2dConstruct(&logo2, SF_2D_QUAD);
    sf2dQuadUseSprite(&logo2);
    sf2dQuadSetXYWH(&logo2, 0.0f, 0.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight());
    sf2dQuadSetColor(&logo2, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dSetPrim(&logo2, SF_2D_QUAD, PRIM_GOURAUD);
    sf2dSetPrim(&logo2, SF_2D_QUAD, PRIM_TEXTURE);
    sf2dQuadSetUV(&logo2, 0, 0, 512, 448);
    return 1;
}

/* The picture itself in the middle of 640 x 480 pixels, and a piece of its corner stretched over the space to the left and to the right of it */
// XBOX 0x0011a160 PC 0x00518aa0
static void draw_konami(void)
{
    sgTexData *logo_tex = sf2dGetTex(LOGO_TEX, PICT_KONAMI);
    unsigned int cbp = sf2dGetCBP(LOGO_TEX, PICT_KONAMI);

    sf2dQuadSetColor(&logo, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dQuadSetXYWH(&logo, 64.0f, -16.0f, 512.0f, 512.0f);
    sf2dQuadSetUV(&logo, 0, 0, 512, 512);
    sf2dSetTexData(&logo, SF_2D_QUAD, logo_tex, 1, 0);
    sf2dSetClutData(&logo, SF_2D_QUAD, cbp, 0);
    sf2dQuadRawXY(1);
    sf2dDraw(&logo, SF_2D_QUAD);

    sf2dQuadSetXYWH(&logo, 0.0f, 0.0f, 64.0f, 480.0f);
    sf2dQuadSetUV(&logo, 0, 0, 64, 64);
    sf2dDraw(&logo, SF_2D_QUAD);
    sf2dQuadSetXYWH(&logo, 576.0f, 0.0f, 64.0f, 480.0f);
    sf2dQuadSetUV(&logo, 0, 0, 64, 64);
    sf2dDraw(&logo, SF_2D_QUAD);
    sf2dQuadRawXY(0);
}

/* "tyo": Tokyo. The same as draw_konami with the second picture. */
// XBOX 0x0011a290 PC 0x00518be0
static void draw_tyo(void)
{
    sgTexData *logo_tex = sf2dGetTex(LOGO_TEX, PICT_TYO);
    unsigned int cbp = sf2dGetCBP(LOGO_TEX, PICT_TYO);

    sf2dQuadSetColor(&logo2, 0x80808080, 0x80808080, 0x80808080, 0x80808080);
    sf2dQuadSetXYWH(&logo2, 64.0f, -16.0f, 512.0f, 512.0f);
    sf2dQuadSetUV(&logo2, 0, 0, 512, 512);
    sf2dSetTexData(&logo2, SF_2D_QUAD, logo_tex, 1, 0);
    sf2dSetClutData(&logo2, SF_2D_QUAD, cbp, 0);
    sf2dQuadRawXY(1);
    sf2dDraw(&logo2, SF_2D_QUAD);

    sf2dQuadSetXYWH(&logo2, 0.0f, 0.0f, 64.0f, 480.0f);
    sf2dQuadSetUV(&logo2, 0, 0, 64, 64);
    sf2dDraw(&logo2, SF_2D_QUAD);
    sf2dQuadSetXYWH(&logo2, 576.0f, 0.0f, 64.0f, 480.0f);
    sf2dQuadSetUV(&logo2, 0, 0, 64, 64);
    sf2dDraw(&logo2, SF_2D_QUAD);
    sf2dQuadRawXY(0);
}

/* The text, over a dark picture. XBOX: the picture leaves 18 pixels free above and below (the PC version fills the screen). */
// XBOX 0x0011a3c0 PC 0x00518d20
static void draw_warning(void)
{
    sgTexData *logo_tex = sf2dGetTex(LOGO_TEX, PICT_WARNING);
    unsigned int cbp = sf2dGetCBP(LOGO_TEX, PICT_WARNING);

    sf2dQuadSetUV(&logo, 0, 0, 512, 448);
    sf2dQuadSetColor(&logo, 0x80404040, 0x80404040, 0x80404040, 0x80404040);
    sf2dQuadSetXYWH(&logo, 0.0f, 18.0f, (float)sfSysEnvDrawBufferWidth(), (float)sfSysEnvDrawBufferHeight() - 36.0f);
    sf2dSetTexData(&logo, SF_2D_QUAD, logo_tex, 1, 0);
    sf2dSetClutData(&logo, SF_2D_QUAD, cbp, 0);
    sf2dDraw(&logo, SF_2D_QUAD);

    sfMessageSetAlpha(0x80 - ftoi(fade_work.depth));
    MessagePutAlign(MES_PACK_COMMON, MES_WARNING, 256, 224, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_MIDDLE);
    sfMessageSetAlpha(0x80);
}

/* fade_in and fade_out return 1 when they have got there. */
static __inline void fade_start(FadeWork *fade, float depth, float speed)
{
    fade->depth = depth;
    fade->cnt = 0;
    fade->speed = speed;
}

static __inline void fade_set_speed(FadeWork *fade, float speed) { fade->speed = speed; }

static __inline int fade_in(FadeWork *fade)
{
    int rtv = 0;

    fade->depth -= fade->speed;
    if (fade->depth <= 0.0f) {
        fade->depth = 0.0f;
        fade->cnt = 0;
        rtv = 1;
    }
    return rtv;
}

static __inline int fade_out(FadeWork *fade)
{
    int rtv = 0;

    fade->depth += fade->speed;
    if (fade->depth >= DEPTH_MAX) {
        fade->depth = DEPTH_MAX;
        fade->cnt = 0;
        rtv = 1;
    }
    return rtv;
}

#define IS_SKIP ((GamePadChkTrg(0, KEY_ACTION) || (sfPadGetTrigger(0) & SF_PAD_START)) && skip_flag)

/* Shows the three pictures one after the other. Returns 1 when all have been shown. Only the warning can be cut short: a press while it fades makes
   the fading three times as fast from then on, a press while it stands still ends that. */
// XBOX 0x0011a4d0 PC 0x00518e30
static int misc_LogoDraw(void)
{
    static void (*draw_func[LOGO_NUM])(void) = { draw_konami, draw_tyo, draw_warning };
    static unsigned int draw_index = 0;
    static int skip_flag = 0;
    int rtv = 0;

    if (draw_index == LOGO_NUM - 1) skip_flag = 1;                              /* the warning. IS_SKIP asks for skip_flag */
    sfStepPush();
    switch (sfStepGet()) {
    case DRAW_STEP_INIT:
        draw_index = 0;
        sfStepUp();
    /* fall through */
    case DRAW_STEP_NEXT:                        /* the next picture begins, black */
        fade_start(&fade_work, DEPTH_MAX, FADE_SPEED);
        sfStepUp();
    /* fall through */
    case DRAW_STEP_FADE_IN:                     /* it fades in: a second */
        if (IS_SKIP) fade_set_speed(&fade_work, FADE_SPEED * 3.0f);
        if (fade_in(&fade_work)) sfStepUp();
        break;
    case DRAW_STEP_STAY:                        /* it stands still: two seconds */
        if (IS_SKIP) fade_work.cnt = TIME(sfSysEnvFPS() * 2);
        fade_work.cnt++;
        if (fade_work.cnt >= TIME(sfSysEnvFPS() * 2)) {
            fade_work.cnt = 0;
            sfStepUp();
        }
        break;
    case DRAW_STEP_FADE_OUT:                    /* it fades out */
        if (IS_SKIP) fade_set_speed(&fade_work, FADE_SPEED * 3.0f);
        if (fade_out(&fade_work)) {
            if (draw_index >= LOGO_NUM - 1) {
                rtv = 1;
            } else {
                draw_index++;
                sfStepSet(DRAW_STEP_NEXT);
            }
        }
        break;
    }
    sfStepPop();

    draw_func[draw_index]();
    sfFilterAutoFadeSetCurrent(ftoi(fade_work.depth));
    return rtv;
}

/* Loads the pictures, prepares them and shows them, one function after the other; then the caller's step goes on. */
// XBOX 0x0011a850 PC 0x00519160
void KonamiLogoDrawMain(void)
{
    static int (*logo_func[3])(void) = { misc_LogoTexLoad, misc_LogoConstruct, misc_LogoDraw };
    int flag = 0;

    sfStepPush();
    if (logo_func[sfStepGet()]()) sfStepUp();
    if (sfStepGet() == LOGO_END) flag = 1;
    sfStepPop();
    if (flag) sfStepUp();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
