/* sh4/common/step.c: the program's steps, one of which runs in every frame: the start, Konami's logo, the film before the title, the title,
   the load screen, the options, the game. Each has steps of its own one level deeper (sf_step.c); its last one hands over to the next. */
#include "sys_storage_mc.h"     /* Mc... */
#include "game_misc.h"          /* miscOption... */
#include "sys_sound.h"          /* sfSoundDataLoadSet */
#include "pc_misc.h"            /* waitScreen..., placeMarkSet */
#include "pc_d3d.h"             /* main_window */
#include "game_event.h"
#include "pc_settings.h"
#include <windows.h>


#define OPTION_TEX2 0xf000f1e9

static void StepInit(void), StepKonamiLogo(void), StepMovieDemo(void), StepTitle(void), StepMemLoad(void), StepOption(void), StepGame(void);
void StepQuit(void);

static void (*step_func[8])(void) = {       /* 611964 */
    StepInit, StepKonamiLogo, StepMovieDemo, StepTitle, StepMemLoad, StepOption, StepGame, StepQuit,
};
#include "stage_picture.h"
static int step_restore;                    /* f9d8fc PC only: 1: go back to the steps kept in sf_step.c. Nothing sets it */
static void *stack_memery_addr = 0;             /* f9d900 what the step has allocated begins here */
unsigned int step_counter;                  /* 13dc324 frames */

static void StepMemoeryMark(void) { stack_memery_addr = sfMemoryStackAlloc(0); }

// PC 0x0042ccb0
void StepMemoeryFree(void)
{
    sfMemoryStackFree(stack_memery_addr);
    stack_memery_addr = 0;
}

// PC 0x0042ccd0
static void StepInit(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        step_counter = 0;
        stack_memery_addr = 0;
        sfStepUp();
        break;
    case 1:
        sfStepPop();
        if (!gamew.logo_displayed) {
            sfStepSet(STEP_KONAMI_LOGO);
            gamew.logo_displayed = 1;
        } else {
            sfStepSet(STEP_TITLE);
            miscTitlePreStepSet(STEP_INIT);
        }
        return;
    }
    sfStepPop();
}

// PC 0x0042cd40
void StepKonamiLogo(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case 1:
        KonamiLogoDrawMain();
        break;
    case 2:
        sfStepUp();
        break;
    case 3:
        StepMemoeryFree();
        sfStepPop();
        if (sfNMcGetOptionFlag()) {
            sfStepSet(STEP_TITLE);
            miscTitlePreStepSet(STEP_KONAMI_LOGO);
        } else {
            sfStepSet(STEP_MOVIE_DEMO);
        }
        return;
    }
    sfStepPop();
}

// PC 0x0042cde0
void StepMovieDemo(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case 1:
        MovieDemoDrawMain();
        break;
    case 2:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_MOVIE_DEMO);
        return;
    }
    sfStepPop();
}

// PC 0x0042ce40
void StepTitle(void)
{
    static int from_title_step;             /* f9d8f8 */
    int y;

    waitScreenForbid();
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        StepMemoeryMark();
        SoftResetDisable();
        sfSoundDataLoadSet(0);
        y = miscOptionGetPtr()->screen_pos[1];
        sfSysEnvSetScreenAdjust(miscOptionGetPtr()->screen_pos[0], y);
        placeMarkSet(1);
        sfStepUp();
    /* fall through */
    case 1:
        if (!sfSoundDataLoadSetEndCheck()) break;
        sfStepUp();
    /* fall through */
    case 2:
        from_title_step = TitleDrawMain();
        if (from_title_step) sfStepUp();
        break;
    case 3:
        StepMemoeryFree();
        sfSysEnvSetBlurRatio(0.0f);
        sfStepPop();
        sfStepSet(from_title_step);
        return;
    }
    sfStepPop();
}

// PC 0x0042cf10
void StepMemLoad(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case 1:
        StepMemoeryMark();
        SoftResetDisable();
        sfStepUp();
    /* fall through */
    case 2:
        McLoadMain();
        break;
    case 3:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_GAME);
        return;
    case 4:
        if (step_restore) {
            step_restore = 0;
            sfStepRestore();
            sfFilterAutoFadeSetCurrent(0);
        } else {
            StepMemoeryFree();
            sfStepPop();
            sfStepSet(STEP_TITLE);
            miscTitlePreStepSet(STEP_MEM_LOAD);
        }
        return;
    }
    sfStepPop();
}

// PC 0x0042cff0
void StepOption(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case 1:
        StepMemoeryMark();
        miscOptionStepInit();
        sfStepUp();
    /* fall through */
    case 2:
        sfFileLoad(OPTION_TEX);
        sfFileLoad(OPTION_TEX2);
        sfStepUp();
        break;
    case 3:
        if (sfFileWait(1) == 1) sfStepUp();
        break;
    case 4:
        if (miscOptionMain(0)) sfStepUp();
        GamePadVibeDrive();
        break;
    case 5:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_OPTION);
        return;
    }
    sfStepPop();
}

// PC 0x0042d0e0
void StepGame(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case 0:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case 1:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case 2:
        GameMain();
        break;
    case 3:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_GAME);
        return;
    }
    sfStepPop();
}

/* PC only: "Exit" was chosen in the title: closes the window */
// PC 0x0042d180
void StepQuit(void) { PostMessage(main_window, WM_CLOSE, 1, 1); }

/* one frame */
// PC 0x0042d1a0
void MainStep(void)
{
    step_func[sfStepGet()]();
    step_counter++;
    sfObjExec(0);
    if (pcUndergroundKeyEvent && EventCheckEnable()) EvGetUndergroundKey();
}
