/* pc/movie.cpp: plays one of the films. There is no prototype for this file.
   C++, because movieGraphOpen of movie_graph.cpp can only be what the game has as a C++ function (see there), and this file calls it. */
#include <windows.h>
#include <string.h>
#include <d3d8.h>
#include "pc_sound.h"
extern "C" {
#include "ps2_sys.h"
}
extern "C" {
#include "sys_apps.h"
#include "game_message.h"
#include "game_misc.h"
#include "pc_d3d.h"
#include "sys_storage.h"
}
#include "pc_movie.h"

#define N_MOVIES 14
static struct { char file[256]; float seconds; } movies[N_MOVIES] = {   /* 60ff78 */
    { "m_00.pac", 142.5f }, { "m_01.pac", 60.0f }, { "m_02.pac", 208.1f }, { "m_03.pac", 236.0f }, { "m_04.pac", 151.8f }, { "m_05.pac", 195.5f },
    { "m_06.pac", 193.1f }, { "m_07.pac", 10.0f }, { "m_08.pac", 11.4f }, { "m_09.pac", 21.2f }, { "m_10.pac", 40.6f }, { "m_11.pac", 43.6f },
    { "m_12.pac", 55.6f }, { "m_13.pac", 27.8f }
};
static u64 draw_alpha = ALPHA_MIX;         /* 610db0  the PS2's registers, as for all drawing */
static u64 draw_test = TEST_NONE;       /* 610db8 */
static u64 draw_prim = PRIM_UV | PRIM_TEXTURE | PRIM_GOURAUD | PRIM_SPRITE;  /* 610dc0 */

static IDirect3DTexture8 *pictures[2] = { 0 };  /* ecb190 */
static int ending = 0;                      /* ecb198  1: skipped, or nearly over: picture and sound fade away */
static int unused_ecb19c = 0;               /* nothing uses these four bytes between ending and fade; what stood here is not known. The name is a placeholder of ours */
static float fade = 0;                      /* ecb1a0  0 black to 1 */
static int old_brightness = 0;              /* ecb1a4 */
static int movie_no = 0;                    /* ecb1a8 */
static MovieGraph *movie = 0;               /* ecb1ac */
static float fade_step = 0;                 /* ecb1b0 */
static int playing = 0;                     /* ecb1b4 */

// PC 0x004129f0
void movieSetVolume(int volume) { movieGraphSetVolume(movie, volume * 10); }

// PC 0x00412a10
static void freePictures(void)
{
    SAFE_RELEASE(pictures[0]);
    SAFE_RELEASE(pictures[1]);
}

// PC 0x00412a50
void movieStart(int no)
{
    char path[256];
    BYTE *memory[2];
    D3DLOCKED_RECT locked;

    if (no < 0 || no > N_MOVIES - 1) return;
    movie_no = no;
    strcpy(path, sfFilePathMovie());
    strcat(path, movies[no].file);
    movie = movieGraphNew();
    if (FAILED(movieGraphOpen(movie, path))) {
        movieGraphDelete(movie);
        return;
    }
    pictures[1] = NULL;
    pictures[0] = NULL;
    if (FAILED(d3d_device->CreateTexture(640, 480, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &pictures[0]))) {
        movieGraphDelete(movie);
        return;
    }
    if (FAILED(d3d_device->CreateTexture(640, 480, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &pictures[1]))) {
        movieGraphDelete(movie);
        freePictures();
        return;
    }
    /* The textures' memory is locked and let go at once, but the filter keeps writing there while the film runs. */
    if (FAILED(pictures[0]->LockRect(0, &locked, NULL, 0))) {
        movieGraphDelete(movie);
        freePictures();
        return;
    }
    memory[0] = (BYTE *)locked.pBits;
    if (FAILED(pictures[0]->UnlockRect(0))) {
        movieGraphDelete(movie);
        freePictures();
        return;
    }
    if (FAILED(pictures[1]->LockRect(0, &locked, NULL, 0))) {
        movieGraphDelete(movie);
        freePictures();
        return;
    }
    memory[1] = (BYTE *)locked.pBits;
    if (FAILED(pictures[1]->UnlockRect(0))) {
        movieGraphDelete(movie);
        freePictures();
        return;
    }
    movieGraphSetPictures(movie, memory);
    soundStopForDevice();
    movieGraphSetVolume(movie, SILENCE);
    old_brightness = gammaGet();
    gammaSet(0xa0a0a);                      /* 1.0 for each color, which changes nothing */
    ending = 0;
    fade = 0.0f;
    fade_step = 30.0f / sfSysEnvFPS() * (1.0f / 36.0f);
    playing = 1;
    pcPadRumbleStop(1);
    if (FAILED(movieGraphRun(movie))) {     /* BUG (original): the gamma is not set back here, only movieStop does that */
        if (playing) movieGraphDelete(movie);
        playing = 0;
        freePictures();
    }
}

// PC 0x00412ca0
static void movieFrame(void)
{
    int wait = -19;
    int no;
    double time;

    do {
        Sleep(2);
        no = movieGraphGetPicture(movie, wait);
        wait++;
    } while (no == -1);
    time = movieGraphGetTime(movie);
    sfPadRead();
    if (movies[movie_no].seconds < time + 1.2f) ending = 1;
    else if ((mouseLeftPressed() || mouseRightPressed() || GamePadChkTrg(0, KEY_DEMOSKIP)) && IsMovieAbleToSkip() && fade > 0.9f) ending = 1;
    if (ending == 1) {
        fade -= fade_step;
        if (fade < 0.0f) fade = 0.0f;
        MovieSetVol(1, fade);
    } else {
        fade += fade_step;
        if (fade > 1.0f) fade = 1.0f;
        MovieSetVol(ending, fade);
    }
    pictures[no]->AddDirtyRect(NULL);
    pcPrimClear();
    pcPrimRect(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 640.0f, 480.0f, 0x80808080, 0x80808080);
    pcPrimDraw(draw_alpha, draw_prim, draw_test, 0, (sgTexData *)pictures[no], 640.0f, 480.0f, NULL, 0.0f, 1, PC_SPACE_640);
    pcEmpty();
    pcEmpty();
    if (fade < 0.96f) sfFilterFadeBlack((int)((1.0f - fade) * 128.0f));
    MovieMessage(movie_no, (int)(time * 30.0));
    d3d_device->Present(NULL, NULL, NULL, NULL);
    d3d_device->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.0f, 0);
}

static __forceinline void movieStop(void)
{
    if (playing) {
        movieGraphStop(movie);
        movieGraphDelete(movie);
    }
    playing = 0;
    freePictures();
    MessageClear();
    gammaSet(old_brightness);
}

/* Plays a film to its end; the main loop of the program stands still meanwhile.
   BUG (original): this loop never asks whether the Direct3D device was lost. Who switches to another program and comes back sees no picture until the
   film is over or is ended by a click. */
// PC 0x00412ef0
int moviePlay(int no)
{
    MSG msg;

    movieStart(no);
    memset(&msg, 0, sizeof msg);
    while (playing) {
        if (msg.message == WM_QUIT) {
            movieStop();
            PostQuitMessage(0);
            return 0;
        }
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        } else if (playing && !movieGraphIsOver(movie) && !(ending == 1 && fade < 0.01f)) {
            movieFrame();
        } else {
            movieStop();
        }
    }
    return 0;
}
/* ecb1b8: 24 bytes that nothing in the program uses, between this file's variables and those of frame_time.c, with movie_graph.cpp between the
   two. Whose they are and what stood there is not known; the name is a placeholder of ours. */
int unused_ecb1b8[6] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
