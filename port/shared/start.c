/* What both 64-bit trials do beside the game: read the command line, begin in a wanted scene, push the stick, say where the game stands and where it stopped.
     <program> <the game's folder> <frames>                              begins as the game does: the logo, then the title
     <program> <the game's folder> <frames> <stage> <scene> <0 or 1>     begins a new game in this scene (0: the first half of the game, 1: the second), and from frame 400 on somebody pushes the stick
   Exit status: 0 all frames ran; 1 not. It is compiled with the headers of the version that it runs. */
#include "gamemain.h"
#include "player.h"
#include "event_flag.h"
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <dlfcn.h>
#include <sys/ucontext.h>
#include "trial.h"

int trial_frame, trial_frames;
static int wanted, stage, scene, latter;

/* ---------------------------------------------------------------- where it stopped */
static void crash(int sig, siginfo_t *info, void *context)
{
    ucontext_t *c = context; Dl_info at = { 0 }, from = { 0 }; static char text[400]; int n;

    dladdr((void *)c->uc_mcontext->__ss.__pc, &at); dladdr((void *)c->uc_mcontext->__ss.__lr, &from);
    n = snprintf(text, sizeof(text), "STOPPED in frame %d: signal %d at address %p, in %s, called from %s\n", trial_frame, sig, info->si_addr, at.dli_sname ? at.dli_sname : "?", from.dli_sname ? from.dli_sname : "?");
    fflush(stdout); write(1, text, n); _exit(1);
}

/* ---------------------------------------------------------------- the C library's random numbers: Microsoft's, 15 bits (docs/porting.md, "The compiler"). The Mac's have 31 */
static unsigned int random_state = 1;
int rand(void) { random_state = random_state * 214013 + 2531011; return random_state >> 16 & 0x7fff; }
void srand(unsigned int seed) { random_state = seed; }

/* ---------------------------------------------------------------- functions that only answer 0 */
static const char *asked[200]; static int n_asked;
long nothing_done(const char *name)
{
    int i;

    for (i = 0; i < n_asked; i++) if (asked[i] == name) return 0;
    if (n_asked < 200) asked[n_asked++] = name;
    return 0;
}

/* ---------------------------------------------------------------- the start */
void trial_begin(int argc, char **argv)
{
    static char other_stack[1 << 16]; stack_t s = { other_stack, sizeof(other_stack), 0 }; struct sigaction a = { 0 }; int signals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP }, i;

    if (argc != 3 && argc != 6) { fprintf(stderr, "%s <the game's folder> <frames> [<stage> <scene> <0 or 1: second half>]\n", argv[0]); exit(1); }
    if (chdir(argv[1]) || access("data", R_OK)) { fprintf(stderr, "there is no folder data in %s: this must be the game's folder\n", argv[1]); exit(1); }
    trial_frames = atoi(argv[2]); if (argc == 6) { wanted = 1; stage = atoi(argv[3]); scene = atoi(argv[4]); latter = atoi(argv[5]); }
    setvbuf(stdout, 0, _IOLBF, 0); sigaltstack(&s, 0); a.sa_sigaction = crash; a.sa_flags = SA_SIGINFO | SA_ONSTACK; for (i = 0; i < 6; i++) sigaction(signals[i], &a, 0);
}

/* A new game begins with the prologue in room 302. Once it has chosen that, the wanted scene takes its place, and Henry gets two weapons. */
void trial_before_frame(void)
{
    static int done;

    if (!wanted) return;
    if (trial_frame == 12) sfStepSet(STEP_GAME);
    if (done || gamew.next_stage != GAME_STAGE_3LDK || gamew.next_scene != 2) return;
    done = 1; EVENT_FLAG_ON(EVENT_AFTER_PROLOGUE); if (latter) EVENT_FLAG_ON(EVENT_LATTER_HALF);
    GameItemGet(ITEM_IRON_PIPE); GameItemGet(ITEM_HANDGUN); GameItemGet(ITEM_SMALL_BULLET); playerw[0].wp_last = ITEM_IRON_PIPE; playerw[0].life = 100.0f; GameSetNextStage(stage, scene);
}
void trial_after_frame(void)
{
    static char old[200]; char now[200]; float p[4] = { 0 };

    if (gamew.scene && trial_frame % 100 == 0) { PlayerGetPos(p, 0); printf("[%d] Henry stands at %.1f %.1f %.1f, health %.0f\n", trial_frame, p[0], p[1], p[2], playerw[0].life); }
    sprintf(now, "step %d, stage %d, scene %d, next %d/%d", sfStepGet(), gamew.stage, gamew.scene, gamew.next_stage, gamew.next_scene);
    if (strcmp(now, old)) { strcpy(old, now); printf("[%d] %s\n", trial_frame, now); }
}
void trial_stick(short *x, short *y)
{
    int k = trial_frame % 240;

    *x = *y = 0;
    if (!wanted || trial_frame < 400) return;
    if (k < 90) *y = 32767;
    else if (k < 130) *x = 32767;
    else if (k < 200) { *y = 32767; *x = -32767; }
}
void trial_end(void)
{
    int i;

    printf("%d frames ran\nfiles: %d opened, %d not there\n", trial_frames, files_opened, files_missing); picture_report();
    printf("%d functions were asked for that do nothing here:", n_asked); for (i = 0; i < n_asked; i++) printf(" %s", asked[i]);
    printf("\n"); exit(0);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
