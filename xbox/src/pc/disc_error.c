/* pc/disc_error.c (file and names ours; Xbox only): the screen "There's a problem with the disc you're using. It may be dirty or damaged."

   discErrorScreen is called from four functions of the sound (0x1b060, 0x1b1a0, 0x1b220, 0x1b390), four of the films (0x1f380, 0x1f420,
   0x1f5b0, 0x1f6f0) and TaskStart (adx_file.c), which begins what adxFileRead has ordered: when a file cannot be opened or read. The sound
   calls it too if a file's head is wrong or there is no memory or no voice for it, the film player if a film's sizes are wrong or it gets no
   decoder or no voice. It never returns: the console has to be switched off.
   The callers still write the PC source's name for it, sysError (an empty function on the PC); ps2_sys.h makes that this function.
   The pictures are picture files of the kind .bmp that lie in the program's own data, so that no disc is needed to show them. They are not in
   this source: the whole-file link takes them from the owner's program file. Five are 512 x 64 with 256 colors, two 500 x 100 with 65536.
   They are in English (0), French (1), German (2), Italian (3), Spanish (4), Korean (5) and Japanese (6). Only 0 and 5 are used: an Xbox set
   to Japanese shows the English one.

   Where the file stands is known from the program: its three numbers of sh4.h at 0x20ff50, the pictures right behind them, the table, and
   the function behind libvu0.c's last and before placeMarkSet. */
#include "sh4.h"
#include "xbox_d3d.h"
#include "pc_d3d.h"
#include "pc_sound.h"
#include "ps2_sys.h"
#include "sf_2d.h"

/* STAND-IN: the pictures' places and sizes are the program's; of their contents only the first two letters of every .bmp file are given (see
   above). tools/xbox/pictures.tsv lists the seven as pictures: game data that is never source, as in the PC proof. The judge does not compare
   their bytes and says how many it left out; the whole-file link carries them from the owner's program inside this file's block and counts
   them apart. Everything else of the block (the three numbers, the table) is compared. */
u8 disc_error_bmp_0[0x80b8] = { 'B', 'M' };    /* 20ff60  English */
u8 disc_error_bmp_1[0x8198] = { 'B', 'M' };    /* 218018 French */
u8 disc_error_bmp_2[0x81b0] = { 'B', 'M' };    /* 2201b0 German */
u8 disc_error_bmp_3[0x819c] = { 'B', 'M' };    /* 228360 Italian */
u8 disc_error_bmp_4[0x81c8] = { 'B', 'M' };    /* 230500 Spanish */
u8 disc_error_bmp_5[0x186d8] = { 'B', 'M' };   /* 2386c8  Korean */
u8 disc_error_bmp_6[0x186d8] = { 'B', 'M' };   /* 250da0 Japanese */

#define PICTURE_ENGLISH 0                        /* places in disc_error_pictures; the others are never asked for */
#define PICTURE_KOREAN  5
static struct { u8 *data; u32 size; } disc_error_pictures[7] = {
    { disc_error_bmp_0, sizeof disc_error_bmp_0 },
    { disc_error_bmp_1, sizeof disc_error_bmp_1 },
    { disc_error_bmp_2, sizeof disc_error_bmp_2 },
    { disc_error_bmp_3, sizeof disc_error_bmp_3 },
    { disc_error_bmp_4, sizeof disc_error_bmp_4 },
    { disc_error_bmp_5, sizeof disc_error_bmp_5 },
    { disc_error_bmp_6, sizeof disc_error_bmp_6 },
};

/* Stops the sound, shows the picture on a black screen and stays there for ever. The picture is the Korean one if the Xbox is set to Korean,
   else the English one, also for Japanese. */
// XBOX 0x00012260 PC 0x00401000
void discErrorScreen(void)
{
    IDirect3DTexture8 *tex;
    int no;

    switch (XGetLanguage()) {
    case CONSOLE_ENGLISH: no = PICTURE_ENGLISH; break;
    case CONSOLE_JAPANESE: no = PICTURE_ENGLISH; break;
    case CONSOLE_KOREAN: no = PICTURE_KOREAN; break;
    default: no = PICTURE_ENGLISH; break;
    }
    pcSoundPause();
    D3DXCreateTextureFromFileInMemoryEx(d3d_device, disc_error_pictures[no].data, disc_error_pictures[no].size, D3DX_DEFAULT, D3DX_DEFAULT, 1, 0,
        D3DFMT_R5G6B5, D3DPOOL_MANAGED, D3DX_DEFAULT, D3DX_DEFAULT, 0, NULL, NULL, &tex);
    IDirect3DDevice8_Clear(d3d_device, 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0xff000000, 1.0f, 0);
    IDirect3DDevice8_SetTexture(d3d_device, 0, tex);
    pcPrimClear();
    pcPrimRect(70.0f, 150.0f, 570.0f, 250.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff, 0xffffffff);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX | PRIM_GOURAUD, TEST_NONE_PASS, 1, tex, 1.0f, 1.0f, NULL, 0.0f, 1, PC_SPACE_640);
    IDirect3DDevice8_Present(d3d_device, NULL, NULL, NULL, NULL);
    for (;;) ;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
