/* sh4/common/step.c: the program's steps, one of which runs in every frame: the start, Konami's logo, the film before the title, the title,
   the load screen, the options, the game. Each has steps of its own one level deeper (sf_step.c); its last one hands over to the next.
   Different from the PC: there is no step that ends the program (the PC's StepQuit, PC 0x0042d180, is not in the Xbox program and its place in
   the table is empty); after the logo a check of the saved data runs (McCheckAtBoot); StepMemLoad has no way back to kept steps; and
   StepMemoeryFree is no function of its own (PC 0x0042ccb0): every use of stack_memery_addr in the program is inside this file's steps. */
#include "sys_storage_mc.h"     /* Mc... */
#include "game_misc.h"          /* miscOption... */
#include "sys_sound.h"          /* sfSoundDataLoadSet */
#include "pc_misc.h"            /* waitScreen..., placeMarkSet */
#include "game_event.h"
#include "pc_settings.h"


#define OPTION_TEX2 FILE_SNAP_KCON

/* The steps of each step, one level deeper. The last ones hand over to the next step of the program. STEP_GAME's: gamemain.h */
#define STEP_INIT_START 0
#define STEP_INIT_END   1
#define STEP_KONAMI_LOGO_INIT  0
#define STEP_KONAMI_LOGO_SHOW  1
#define STEP_KONAMI_LOGO_CHECK 2                /* McCheckAtBoot; the PC checks nothing */
#define STEP_KONAMI_LOGO_END   3
#define STEP_MOVIE_DEMO_INIT 0
#define STEP_MOVIE_DEMO_PLAY 1
#define STEP_MOVIE_DEMO_END  2
#define STEP_TITLE_INIT      0
#define STEP_TITLE_LOAD_WAIT 1                  /* until the title's sounds are loaded */
#define STEP_TITLE_SHOW      2
#define STEP_TITLE_END       3
#define STEP_MEM_LOAD_CHECK 0                   /* McCheckStart, once in a run of the program */
#define STEP_MEM_LOAD_INIT  1
#define STEP_MEM_LOAD_SHOW  2
#define STEP_MEM_LOAD_END   3                   /* on to the game. Never reached on the PC: there McLoadMain sets the steps of the game itself */
#define STEP_MEM_LOAD_BACK  4                   /* the player has left the screen: back to the title */
#define STEP_OPTION_CHECK     0                 /* as STEP_MEM_LOAD_CHECK */
#define STEP_OPTION_INIT      1
#define STEP_OPTION_LOAD      2
#define STEP_OPTION_LOAD_WAIT 3
#define STEP_OPTION_SHOW      4
#define STEP_OPTION_END       5

static void StepInit(void), StepKonamiLogo(void), StepMovieDemo(void), StepTitle(void), StepMemLoad(void), StepOption(void), StepGame(void);

static void (*step_func[8])(void) = {       /* the eighth, STEP_QUIT, has no function */
    StepInit, StepKonamiLogo, StepMovieDemo, StepTitle, StepMemLoad, StepOption, StepGame,
};
#include "stage_picture.h"
static void *stack_memery_addr = 0;             /* what the step has allocated begins here */
unsigned int step_counter;                  /* frames */

static void StepMemoeryMark(void) { stack_memery_addr = sfMemoryStackAlloc(0); }

/* Inside each step in the Xbox program, which has no copy of it that stands alone. Not `static` only because gamemain.h still declares it:
   the PC's gameRestartMemory (src/pc/main.c) called it, and nothing outside this file calls it in the Xbox tree. */
void StepMemoeryFree(void)
{
    sfMemoryStackFree(stack_memery_addr);
    stack_memery_addr = 0;
}

// XBOX 0x00034130 PC 0x0042ccd0
static void StepInit(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_INIT_START:
        step_counter = 0;
        stack_memery_addr = 0;
        sfStepUp();
        break;
    case STEP_INIT_END:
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

// XBOX 0x000341a0 PC 0x0042cd40
void StepKonamiLogo(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_KONAMI_LOGO_INIT:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case STEP_KONAMI_LOGO_SHOW:
        KonamiLogoDrawMain();
        break;
    case STEP_KONAMI_LOGO_CHECK:
        McCheckAtBoot();
        break;
    case STEP_KONAMI_LOGO_END:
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

// XBOX 0x00034240 PC 0x0042cde0
void StepMovieDemo(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_MOVIE_DEMO_INIT:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case STEP_MOVIE_DEMO_PLAY:
        MovieDemoDrawMain();
        break;
    case STEP_MOVIE_DEMO_END:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_MOVIE_DEMO);
        return;
    }
    sfStepPop();
}

// XBOX 0x000342a0 PC 0x0042ce40
void StepTitle(void)
{
    static int from_title_step;             /* f9d8f8 */
    int y;

    waitScreenForbid();
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_TITLE_INIT:
        StepMemoeryMark();
        SoftResetDisable();
        sfSoundDataLoadSet(0);
        y = miscOptionGetPtr()->screen_pos[1];
        sfSysEnvSetScreenAdjust(miscOptionGetPtr()->screen_pos[0], y);
        placeMarkSet(PLACE_MARK_TITLE);
        sfStepUp();
    /* fall through */
    case STEP_TITLE_LOAD_WAIT:
        if (!sfSoundDataLoadSetEndCheck()) break;
        sfStepUp();
    /* fall through */
    case STEP_TITLE_SHOW:
        from_title_step = TitleDrawMain();
        if (from_title_step) sfStepUp();
        break;
    case STEP_TITLE_END:
        StepMemoeryFree();
        sfSysEnvSetBlurRatio(0.0f);
        sfStepPop();
        sfStepSet(from_title_step);
        return;
    }
    sfStepPop();
}

// XBOX 0x00034370 PC 0x0042cf10
void StepMemLoad(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_MEM_LOAD_CHECK:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case STEP_MEM_LOAD_INIT:
        StepMemoeryMark();
        SoftResetDisable();
        sfStepUp();
    /* fall through */
    case STEP_MEM_LOAD_SHOW:
        McLoadMain();
        break;
    case STEP_MEM_LOAD_END:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_GAME);
        return;
    case STEP_MEM_LOAD_BACK:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_MEM_LOAD);
        return;
    }
    sfStepPop();
}

// XBOX 0x00034440 PC 0x0042cff0
void StepOption(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_OPTION_CHECK:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case STEP_OPTION_INIT:
        StepMemoeryMark();
        miscOptionStepInit();
        sfStepUp();
    /* fall through */
    case STEP_OPTION_LOAD:
        sfFileLoad(OPTION_TEX);
        sfFileLoad(OPTION_TEX2);
        sfStepUp();
        break;
    case STEP_OPTION_LOAD_WAIT:
        if (sfFileWait(1) == 1) sfStepUp();
        break;
    case STEP_OPTION_SHOW:
        if (miscOptionMain(OPTION_FROM_TITLE)) sfStepUp();
        GamePadVibeDrive();
        break;
    case STEP_OPTION_END:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_OPTION);
        return;
    }
    sfStepPop();
}

// XBOX 0x00034530 PC 0x0042d0e0
void StepGame(void)
{
    sfStepPush();
    switch (sfStepGet()) {
    case STEP_GAME_CHECK:
        waitScreenAllow();
        if (McCheckIsNeeded()) McCheckStart();
        else sfStepUp();
        break;
    case STEP_GAME_INIT:
        StepMemoeryMark();
        sfStepUp();
    /* fall through */
    case STEP_GAME_PLAY:
        GameMain();
        break;
    case STEP_GAME_END:
        StepMemoeryFree();
        sfStepPop();
        sfStepSet(STEP_TITLE);
        miscTitlePreStepSet(STEP_GAME);
        return;
    }
    sfStepPop();
}

/* one frame */
// XBOX 0x000345d0 PC 0x0042d1a0
void MainStep(void)
{
    step_func[sfStepGet()]();
    step_counter++;
    sfObjExec(0);
    if (pcUndergroundKeyEvent && EventCheckEnable()) EvGetUndergroundKey();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
