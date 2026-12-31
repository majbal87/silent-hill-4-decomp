/* pc/movie.cpp: plays one of the films. There is no prototype for this file.

   XBOX: the films are .xmv files in d:\movie, and moviePlay is one loop from the first frame to the last, around the film player of
   movie_graph.cpp: the game stands still meanwhile. The PC's file has five functions and its own variables for the fade. Three of them
   are not in the Xbox program, freePictures, movieStart and movieFrame (PC 0x412a10, 0x412a50, 0x412ca0): between the sound's function at
   0x1e8d0 and the film player's first at 0x1f330 the program has movieSetVolume and moviePlay and nothing else. The Xbox's table has no
   lengths in seconds but the number of frames of each film.
   C++, because the film player is a C++ object. */
#include "xbox_dsound.h"
#include "xbox_d3d.h"
#include "xbox_xmv.h"
#include <string.h>
extern "C" {
#include "sys_apps.h"
#include "sys_env.h"
#include "sys_storage.h"
#include "sf_2d.h"
#include "sf_filter.h"
#include "game_message.h"
#include "game_misc.h"
#include "pc_misc.h"
#include "pc_d3d.h"
}
#define SOUND_FUNCTIONS_ONLY            /* pcSoundFreeSeq and pcSoundReloadSeq, not the engine's classes */
#include "pc_sound.h"
#include "pc_movie.h"

#define N_MOVIES 14
#define FADE_FRAMES 36                  /* how long the fade in and the fade out take, at 30 frames a second */

static struct { char file[256]; DWORD frames; } movies[N_MOVIES] = {     /* 2a1cf8 */
    { "m_00.xmv", 4261 }, { "m_01.xmv", 1801 }, { "m_02.xmv", 6210 }, { "m_03.xmv", 7064 }, { "m_04.xmv", 4548 }, { "m_05.xmv", 5859 },
    { "m_06.xmv", 5790 }, { "m_07.xmv", 301 }, { "m_08.xmv", 342 }, { "m_09.xmv", 636 }, { "m_10.xmv", 1217 }, { "m_11.xmv", 1307 },
    { "m_12.xmv", 1666 }, { "m_13.xmv", 833 }
};

static XmvPlayer player;                /* b13458 */

/* volume: in tenths of a decibel, 0 and below */
// XBOX 0x0001f010 PC 0x004129f0
void movieSetVolume(int volume) { player.setVolume(volume * 10); }

/* Plays film `no` to its end; the main loop of the program stands still meanwhile. The film fades in over 36 frames; when 36 frames are
   left, or when the player presses START or A after the fade in (if IsMovieAbleToSkip allows it), it fades out, picture and sound, and
   ends. The stage's music is unloaded for the time and the wait screen is forbidden; after every film but the first it is allowed again.
   XBOX: on the PC the function always returns 0; here it returns nothing. */
// XBOX 0x0001f030 PC 0x00412ef0
void moviePlay(int no)
{
    char path[256];
    int ending;
    float fade, fade_step;
    IDirect3DTexture8 *picture;
    float w, h;

    if (no < 0 || no > N_MOVIES - 1) return;    /* MATCH: "> N_MOVIES - 1"; with ">= N_MOVIES" 2 bytes differ */
    ending = 0;
    fade = 0.0f;
    fade_step = 30.0f / sfSysEnvFPS() * (1.0f / FADE_FRAMES);
    pcSoundFreeSeq();
    waitScreenForbid();
    strcpy(path, sfFilePathMovie());
    strcat(path, movies[no].file);
    player.open(path, D3DFMT_LIN_A8R8G8B8, d3d_device, TRUE);
    player.setVolume(-10000);               /* silent, until the fade in */
    placeMarkSave();
    placeMarkSet(PLACE_MARK_NONE);
    if (!tv_60hz) d3dSetRefresh(1);
    while (player.playing && !(ending == 1 && fade < 0.01f)) {
        picture = player.frame(d3d_device);
        sfPadRead();
        if (movies[no].frames < (DWORD)player.frame_no + FADE_FRAMES) ending = 1;
        else if (((sfPadGetTrigger(0) & SF_PAD_START) || (sfPadGetTrigger(0) & SF_PAD_DECIDE)) && IsMovieAbleToSkip() && fade > 0.9f) ending = 1;
        if (picture) {
            if (ending == 1) {
                fade -= fade_step;
                if (fade < 0.0f) fade = 0.0f;
            } else {
                fade += fade_step;
                if (fade > 1.0f) fade = 1.0f;
            }
            MovieSetVol(ending, fade);
            w = (float)player.video.width;
            h = (float)player.video.height;
            pcPrimClear();
            pcPrimRect(0.0f, 0.0f, w, h, 0.0f, 0.0f, w, h, 0x80808080, 0x80808080);
            pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, picture, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
            sfFilterFadeBlack((int)((1.0f - fade) * 128.0f));
            MovieMessage(no, player.frame_no);
            IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
            IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 0.0f, 0);
        }
    }
    MessageClear();
    player.close();
    placeMarkRestore();
    if (no != MOVIE_OPENING) waitScreenAllow();
    if (!tv_60hz) d3dSetRefresh(0);
    pcSoundReloadSeq();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
