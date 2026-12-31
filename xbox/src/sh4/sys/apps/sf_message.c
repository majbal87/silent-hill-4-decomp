/* sh4/sys/apps/sf_message.c: prints the game's texts. What a text consists of stands in sf_message.h: a row of codes, characters and commands, and
   behind MES_END a word that tells how the page ends.

   sfMessagePrintAlign goes through a text twice: first it measures the lines, then it puts glyphs, pictures and boxes into lists. Nothing is drawn
   yet. Once a frame (gamemain/game.c; some menus do it once more) come sfMessageSetFontTexture, sfMessageDraw, which draws the lists, and
   sfMessageBufferClear, which empties them and brings back the usual settings (font, color, alpha).

   A glyph is unpacked from the font file when it is first needed, and kept in one texture with 19 x 15 cells (sfMessageLoad). When all are taken,
   the glyph that was printed longest ago gives up its cell. The pictures in a text, mostly buttons, come from two textures of their own.

   Callers give positions for the PS2's 512 x 448. Here the texts are laid out in pixels of 640 x 480: the lists of glyphs and pictures, x_bk,
   y_bk and w_bk are in these, while sizes and answers are given back for 512 x 448. */
#include "sf_message.h"
#include "sg_math.h"
#include "game_message.h"
#include "game_misc.h"
#include "xbox_d3d.h"     /* the Xbox's Direct3D 8; it must stand in front of pc_d3d.h */
#include "pc_d3d.h"
#include "ps2_sys.h"
#include "sys_storage.h"
#include <stdlib.h>
#include <string.h>

#define TEX_SIZE     512                        /* the texture with the glyphs */
#define GLYPH_W      26                         /* one cell in it */
#define GLYPH_H      34
#define GLYPH_ROW    19                         /* cells side by side */
#define GLYPH_MAX    285                        /* all cells; the first is never used, see sfMessageWork.lru_list */
#define SCALE_X      1.25f                      /* from 512 x 448 to 640 x 480 */
#define SCALE_Y      (480.0f / 448.0f)
#define FONT_CODES   0x2c80                     /* codes of one font file */
#define FONT_MAX     640                        /* the lengths of the lists. XBOX: 640 glyphs of 0x18 bytes (sfMessageSetOne, 0x1545c1), the PC
                                                   has 800 of 0x14: extra_buff stands at message_work + 0x23c40, 0x280 bytes lower than on the PC */
#define EXTRA_MAX    64
#define EXTC_MAX     64
#define EXTC_STAND_IN 90                         /* pictures from this number on stand for others, see sfMessageSetExtraCharaNumber */
#define LINE_MAX     20
#define SELECT_MAX   5
#define FONT_PALETTE_SIZE 3                     /* XBOX: what D3DDevice_CreatePalette2 gets, one of the library's numbers for a size. Which size it
                                                   stands for the game does not show: it writes 8 colors. The name is ours */

/* a font file */
typedef struct {
    unsigned short bank[8];                     /* 000 the first codes whose glyph lies in the next 256 KB; 0 ends the list */
    unsigned char width[MES_LATIN];             /* 010 of the Latin letters */
    unsigned char offset[MES_LATIN];            /* 0f0 blank pixels on their left (bits 0 to 3) and right (4 to 7), signed */
    unsigned short adr[1];                      /* 1d0 where each glyph begins, in words of 4 bytes; 0: none */
} sfMessageFontData;

/* the lists: a glyph ... */
typedef struct {
    short x, y, w, h;                           /* 00 */
    short u, v;                                 /* 08 */
    short tw, th;                               /* 0c XBOX: its size in the font texture; the PC has no such fields */
    unsigned int rgba_u, rgba_l;                /* 10 color at the top and at the bottom */
} sfMessageData1;                               /* 0x18 bytes (PC 0x14) */
/* ... a line or a box ... */
typedef struct {
    short x, y, w, h;                           /* 00 */
    short u, v;                                 /* 08 */
    unsigned short tw, th;                      /* 0c size in the font texture. th 0: drawn without it, tw is EXTRA_... */
    unsigned int rgba_u, rgba_l;                /* 10 */
} sfMessageDataEx;                              /* 0x18 bytes */
enum { EXTRA_BLANK, EXTRA_HLINE };              /* nothing sets the second, not even sfMessageSetHLine */
/* ... and a picture */
typedef struct {
    short x, y, w, h;                           /* 00 */
    short extc_code;                            /* 08 */
    unsigned int rgba_u, rgba_l;                /* 0c */
} sfMessageDataExtc;                            /* 0x14 bytes */
/* what a picture looks like */
typedef struct {
    unsigned short u, v, w, h;                  /* 00 */
    unsigned char vw, vh;                       /* 08 size on the screen with the normal font */
    char y_mergin;                              /* 0a so much lower than the middle of the line */
    unsigned char page;                         /* 0b which of the two textures */
    unsigned char color_change;                 /* 0c takes the text's color; 0: only its alpha */
    unsigned char shadow;                       /* 0d 1: has a black shadow */
    unsigned int color;                         /* 10 */
} sfMessageExternalCharacterData;               /* 0x14 bytes */
typedef struct {
    sfList list;                                /* 0 */
    unsigned short code;                        /* 4 */
} sfMessageLRUList;                             /* 0x6 bytes */

typedef struct {
    unsigned char tex_data[TEX_SIZE * TEX_SIZE / 2];                    /* 00000 the cells, 4 bits a pixel */
    unsigned int clut_data[16];                 /* 20000 0 to 6: from clear to white. 8 to 14: the same, darker. XBOX: each half is a palette of the font texture */
    sfMessageData1 font_buff[FONT_MAX];         /* 20040 */
    sfMessageDataEx extra_buff[EXTRA_MAX];      /* 23c40 */
    sfMessageDataExtc extc_buff[EXTC_MAX];      /* 24240 */
    sfListMan listman;                          /* 24740 */
    sfMessageLRUList lru_list[GLYPH_MAX];       /* 24750 the glyph in each cell. Number 0 is the list's head, so cell 0 stays empty */
    unsigned char list_hash[FONT_CODES * SF_MES_FONT_TYPE_MAX / 2];     /* 24dfe for each code the lowest 4 bits of its cell, see sfMessageLoad */
    unsigned int font_data_id[4];               /* 2a700 the files of the fonts, by sfMessageFontType */
    sfMessageFontData *font_data[4];            /* 2a710 */
    unsigned int extc_data_id;                  /* 2a720 the file of the pictures */
    sgTexData *extc_tex[2];                     /* 2a724 */
    unsigned int extc_clut[2];                  /* 2a72c */
    unsigned int skip_data_id;                  /* 2a734 the file of the arrow that tells of another page ("skip character") */
    sgTexData *skip_tex;                        /* 2a738 */
    unsigned int skip_clut;                     /* 2a73c */
    unsigned short *mes_v[10];                  /* 2a740 the texts that MES_VAR0 to MES_VAR9 put in. Nothing sets them: all are message_undefined */
    unsigned int extc_use;                      /* 2a768 bit n: a picture of page n is in the list; nothing reads it */
    int buff_count;                             /* 2a76c */
    int extra_count;                            /* 2a770 */
    int extc_count;                             /* 2a774 */
    sfMessageFontType type;                     /* 2a778 */
    int base_x, base_y;                         /* 2a77c added to all positions when drawing; always 0 */
    unsigned short scissor_x0, scissor_x1, scissor_y0, scissor_y1;      /* 2a784 nothing reads them */
    unsigned int color_upper, color_lower;      /* 2a78c the color of what is printed next, alpha in the highest byte */
    unsigned int alpha;                         /* 2a794 */
    float space_x, space_y;                     /* 2a798 between two glyphs, between two lines */
    int message_width, message_height;          /* 2a7a0 */
    sfMessageRect bar_rect;                     /* 2a7a8 the bar behind the chosen answer; w 0: none */
    unsigned int bar_color;                     /* 2a7b0 */
    unsigned int bar_alpha;                     /* 2a7b4 */
    sfMessageRect *bar_blur_rect;               /* 2a7b8 */
    int bar_blur_rect_num;                      /* 2a7bc */
    sfMessageType lasttype;                     /* 2a7c0 */
    int status;                                 /* 2a7c4 the word behind the last text: how it ends (sf_message.h) */
    unsigned short *next;                       /* 2a7c8 the page behind the last text, 0: none */
    int x_bk[LINE_MAX];                         /* 2a7cc the lines of the last text, in 640 x 480: where each begins, */
    int y_bk[LINE_MAX];                         /* 2a81c */
    int w_bk[LINE_MAX];                         /* 2a86c and how wide it is */
    int lines_bk;                               /* 2a8bc how many there are */
    sfMessageRect select_rect[SELECT_MAX];      /* 2a8c0 the answers in the last text, for 512 x 448 */
    int select_max;                             /* 2a8e8 */
    int select_default;                         /* 2a8ec */
    unsigned char index_data[TEX_SIZE * TEX_SIZE];                      /* 2a8f0 tex_data with a byte for each pixel */
    unsigned char tex_change;                   /* 6a8f0 tex_data has changed */
    IDirect3DTexture8 *tex;                     /* 6a8f4 the font texture: a byte for each pixel */
    IDirect3DPalette8 *palette[2];              /* 6a8f8 XBOX: its two palettes, made from clut_data 0 to 7 and 8 to 15. The PC has two pointers
                                                         here that nothing sets; the name is ours */
    unsigned short skip_chara_x, skip_chara_y;  /* 6a900 */
    unsigned int skip_chara_color_u, skip_chara_color_l;                /* 6a904 */
    int skip_chara_enable;                      /* 6a90c */
    int extra_chara_enable;                     /* 6a910 always 1 */
    char extra_chara_map[10];                   /* 6a914 sfMessageSetExtraCharaNumber */
    char double_mode;                           /* 6a91e */
} sfMessageWork;                                /* XBOX: 0x6a920 bytes (sfMessageWorkInit). The offsets are the Xbox's: behind font_buff 0x280
                                                   lower than the PC's */

static short font_size[2][2] = { { 24, 32 }, { 20, 26 } };              /* a glyph's width in a line and its height, by font type */
static short font_data_size[2][2] = { { 25, 32 }, { 20, 26 } };         /* its size in the font file */
/* XBOX: the size of a Korean glyph in the font file (0x324b64); the PC has no such table. sfMessageLoadExec reads it for the third and fourth
   font. The name is ours. */
static short hangul_data_size[2][2] = { { 20, 30 }, { 16, 24 } };

/* "undefined" in Japanese, in red */
static unsigned short message_undefined[6] = { MES_COMMAND + SF_MES_COLOR_RED, 0xd89, 0xadf, 0x534, MES_END, MES_LAST };

/* by sfMessageColor: at the top and at the bottom of a glyph. Red is the lowest byte, 0x80 is full */
static const unsigned int message_colors[][2] = {
    { 0x808080, 0x808080 }, { 0x804b4b, 0x804b4b }, { 0x303080, 0x303080 }, { 0x478047, 0x478047 } /* XBOX: the PC has 0x608060 */, { 0x308080, 0x308080 },
    { 0x808030, 0x808030 }, { 0x803080, 0x803080 }, { 0x000000, 0x000000 }, { 0x202020, 0x202020 }, { 0x909090, 0x101010 },
    { 0x2d416e, 0x2d416e }
};

/* The pictures, by the number behind MES_EXTC. In the game's file (fontdata_ex.bin) 0 to 11 are the buttons of the gamepad: X, A, Y, B, left and
   right stick pressed down, START, BACK, the white one, L, R, the black one (MessageChangeButtonIcon); 12 and 13 its sticks,
   14, 18 and 19 its direction buttons: 18 up and down, beside Y in misc_opt_screen.c, 19 left and right, beside X. 16 and 17 are the
   scrawl behind the 1 on the toy coin, perhaps a dollar sign. */
static const sfMessageExternalCharacterData external_character_data[20] = {
    { 0, 0, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 32, 0, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 64, 0, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 96, 0, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 0, 32, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 32, 32, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 64, 32, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 96, 32, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 0, 64, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 32, 64, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 64, 64, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 96, 64, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 0, 96, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 32, 96, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 64, 96, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x0 },
    { 0, 0, 20, 30, 25, 32, 0, 1, 1, 1, 0x80505050 },
    { 0, 0, 20, 30, 20, 25, 4, 1, 1, 1, 0x80505050 },
    { 96, 96, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 },
    { 128, 0, 32, 32, 35, 32, 0, 0, 0, 0, 0x80808080 }
};
static sfMessageWork message_work;

/* XBOX: the font texture's pixels row by row, a byte each (sfMessageLockTexture, 0xeb4c40). The name is ours. */
static unsigned char font_pixels[TEX_SIZE * TEX_SIZE];

/* STAND-IN: bytes that nothing uses. Our guess: the corners of all glyphs, to draw them in one go (docs/evidence.md, docs/stand-ins.md). XBOX:
   the room between font_pixels and font_desc is 0x34800 bytes (0xef4c40 to 0xf29440), which is FONT_MAX x 12 of these. */
typedef struct { float x, y, z, rhw; unsigned int color; float u, v; } sfMessageVertex;
static sfMessageVertex page_vertices[FONT_MAX][12];      /* ORDER: the name (the PC's font_vertices would stand in front of font_pixels) */

static void unused_page_vertices(void) { page_vertices[0][0].color = 0; }
static D3DSURFACE_DESC font_desc;               /* ORDER: these four */
static sf2dQuad bar_quad = { 0 };
static D3DLOCKED_RECT font_lock = { 0 };
static sf2dQuad skip_quad = { 0 };

/* ---------------------------------------------------------------- the font texture (Direct3D) */

/* The brightness of a color. Nothing calls it, so it is not in the program: only its three numbers are, the usual weights of red, green and blue
   (0x20b7f0, 0x20b7f4, 0x20b7f8). They stand between this file's tables and its other numbers, so code of this file mentioned them first. The only
   code that reads them today is Microsoft's D3DX (six places, 0x198b52 to 0x198c19), which has the same weights: the linker keeps one copy of a
   number, at the place of the first file that names it. Name and text of the function are a guess. */
float sfMessageBrightness(float r, float g, float b) { return 0.2125f * r + 0.7154f * g + 0.0721f * b; }

/* From 4 bits a pixel to 8. A byte of 0xff, as sfMessageWorkInit writes it into all cells, becomes two clear pixels. Returns 0. */
// XBOX 0x00153d00 PC 0x00556770
int sfMessageExpandTexture(unsigned char *src, unsigned char *dst, int w, int h)
{
    int size = w * h;
    unsigned char *buf = malloc(size);
    int i;

    for (i = 0; i < size / 2; i++) {
        if (src[i] == 0xff) {
            buf[i * 2] = 0;
            buf[i * 2 + 1] = 0;
        } else {
            buf[i * 2] = src[i] & 0xf;
            buf[i * 2 + 1] = src[i] >> 4;
        }
    }
    memcpy(dst, buf, size);
    free(buf);
    return 0;
}

/* XBOX: gives the font texture's pixels as rows, in font_pixels, and the length of a row. The texture itself keeps them in another order
   (XGUnswizzleRect). A function of the Xbox's own; the name is ours. */
// XBOX 0x00156ef0
void sfMessageLockTexture(IDirect3DTexture8 *tex, unsigned char **pixels, int *pitch)
{
    D3DTexture_GetLevelDesc(tex, 0, &font_desc);
    D3DTexture_LockRect(tex, 0, &font_lock, 0, 0);
    XGUnswizzleRect(font_lock.pBits, font_desc.Width, font_desc.Height, 0, font_pixels, font_lock.Pitch, 0, 1);
    *pixels = font_pixels;
    *pitch = font_lock.Pitch;
}

/* Brings all cells into the Direct3D texture. src has 4 bits a pixel if format is GS_PSMT4, the only one that is passed; with another the
   cells are taken as they were expanded the last time. XBOX: the texture has a byte for each pixel and a palette, so the PC's loop that looks
   up each color is absent, and format is a parameter the PC's function does not have. */
// XBOX 0x00156f60 PC 0x005567f0
void sfMessageUploadTexture(IDirect3DTexture8 *tex, unsigned char *src, int format, int w, int h)
{
    int i;
    unsigned char *dst;
    int pitch;

    if (format == GS_PSMT4) sfMessageExpandTexture(src, message_work.index_data, w, h);
    sfMessageLockTexture(tex, &dst, &pitch);
    for (i = 0; i < w * h; i++) dst[i] = message_work.index_data[i];
    XGSwizzleRect(font_pixels, font_lock.Pitch, 0, font_lock.pBits, font_desc.Width, font_desc.Height, 0, 1);
}

/* XBOX: writes eight colors of the PS2's kind (red lowest) into a palette, as Direct3D's (blue lowest). The last two parameters are not
   used. A function of the Xbox's own; the names are ours. */
// XBOX 0x00156ff0
void sfMessageSetPalette(IDirect3DPalette8 *palette, unsigned int *clut, int unused1, int unused2)
{
    D3DCOLOR col[8];
    D3DCOLOR *dst;
    int i;

    for (i = 0; i < 8; i++) {
        unsigned int c = clut[i];
        col[i] = D3DCOLOR_ARGB(c >> 24, c, c >> 8, c >> 16);
    }
    dst = D3DPalette_Lock2(palette, 0);
    for (i = 0; i < 8; i++) dst[i] = col[i];
}

/* XBOX: gives the font texture and its two palettes back. SoftReset calls it (main.c). A function of the Xbox's own; the name is ours. */
// XBOX 0x00157160
void sfMessageFontRelease(void)
{
    if (message_work.tex) D3DResource_Release(message_work.tex);
    message_work.tex = 0;
    if (message_work.palette[0]) D3DResource_Release(message_work.palette[0]);
    message_work.palette[0] = 0;
    if (message_work.palette[1]) D3DResource_Release(message_work.palette[1]);
    message_work.palette[1] = 0;
}

/* Makes the font texture and its two palettes, and the quads of the bar and of the arrow: smooth colors (8), blending (0x40) by the color's
   alpha (0x44). */
// XBOX 0x001571b0 PC 0x00556880
void sfMessagePcInit(void)
{
    pcPrimInit();
    IDirect3DDevice8_CreateTexture(d3d_device, TEX_SIZE, TEX_SIZE, 1, 0, D3DFMT_P8, D3DPOOL_MANAGED, &message_work.tex);
    message_work.palette[0] = D3DDevice_CreatePalette2(FONT_PALETTE_SIZE);
    message_work.palette[1] = D3DDevice_CreatePalette2(FONT_PALETTE_SIZE);
    sfMessageSetPalette(message_work.palette[0], &message_work.clut_data[0], 0, 1);
    sfMessageSetPalette(message_work.palette[1], &message_work.clut_data[8], 0, 1);
    message_work.tex_change = 0;
    sf2dConstruct(&skip_quad, SF_2D_QUAD);
    sf2dConstruct(&bar_quad, SF_2D_QUAD);
    sf2dSetPrim(&skip_quad, SF_2D_QUADSET, PRIM_GOURAUD);
    sf2dSetPrim(&bar_quad, SF_2D_QUADSET, PRIM_GOURAUD);
    sf2dSetPrim(&skip_quad, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetPrim(&bar_quad, SF_2D_QUAD, PRIM_BLEND);
    sf2dSetAlpha(&skip_quad, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetAlpha(&bar_quad, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetZ(&skip_quad, SF_2D_QUAD, 0);
    sf2dSetZ(&bar_quad, SF_2D_QUAD, 0);
}

/* ---------------------------------------------------------------- settings */

static void sfMessageSetDataAddress(void);
static void sfMessageSetScissor(int x0, int x1, int y0, int y1);
static void sfMessageSetSelectColor(unsigned int color);

/* Once, at the start of the program. */
// XBOX 0x00157400 PC 0x00559ee0
void sfMessageWorkInit(void)
{
    int i;
    unsigned int *p_clut;

    sgQzero(&message_work, sizeof(message_work));
    memset(message_work.tex_data, 0xff, sizeof(message_work.tex_data));

    p_clut = message_work.clut_data;
    p_clut[0] = 0;
    p_clut[8] = 0;
    p_clut[1] = 0x5fffffff;
    p_clut[9] = 0x5f606060;
    p_clut[2] = 0x7fffffff;
    p_clut[10] = 0x7f606060;
    p_clut[3] = 0x9fffffff;
    p_clut[11] = 0x9f606060;
    p_clut[4] = 0xbfffffff;
    p_clut[12] = 0xbf606060;
    p_clut[5] = 0xdfffffff;
    p_clut[13] = 0xdf606060;
    p_clut[6] = 0xffffffff;
    p_clut[14] = 0xff606060;
    SyncDCache(&message_work, &message_work.clut_data[7]);

    sfListInit(&message_work.listman, message_work.lru_list, sizeof(sfMessageLRUList), GLYPH_MAX);
    for (i = 0; i < 10; i++) message_work.mes_v[i] = message_undefined;
    sfMessageBufferClear();
    sfMessageSetSelectColor(0xc02010);
    sfMessageSetSelectColorAlpha(0x20);
    sfMessagePcInit();
}

/* Asks where the font files and textures lie now: files can be moved in memory (sf_memorystack.c), so this is done in every frame. If a font is
   not loaded, the game waits for it. */
// XBOX 0x00153df0 PC 0x00556960
static void sfMessageSetDataAddress(void)
{
    int i;
    void *adr;

    for (i = 0; i < 4; i++) {
        if (message_work.font_data_id[i]) {
            if (sfFileArcCheck(message_work.font_data_id[i])) sfFileWait(0);
            message_work.font_data[i] = sfFileArcGetAddress(message_work.font_data_id[i]);
        }
    }
    adr = sfFileArcGetAddress(message_work.extc_data_id);
    if (adr) {
        for (i = 0; i < 2; i++) {
            message_work.extc_tex[i] = sgTexArcGetTexture(adr, i);
            message_work.extc_clut[i] = (u32)sgTexArcGetClut(adr, i);
        }
    }
    adr = sfFileArcGetAddress(message_work.skip_data_id);
    if (adr) {
        message_work.skip_tex = sgTexArcGetTexture(adr, 0);
        message_work.skip_clut = (u32)sgTexArcGetClut(adr, 0);
    }
}

// XBOX 0x00153ea0 PC 0x00556a10
void sfMessageSetFontDataID(unsigned int id, sfMessageFontType type)
{
    message_work.font_data_id[type] = id;
}

// XBOX 0x00153eb0 PC 0x00556a20
void sfMessageSetExternalCharacterTextureID(unsigned int id)
{
    message_work.extc_data_id = id;
}

// XBOX 0x00153ec0 PC 0x00556a30
void sfMessageSetSkipCharacterTextureID(unsigned int id)
{
    message_work.skip_data_id = id;
}

/* Empties the lists and brings back the usual settings. */
// XBOX 0x001573b0 PC 0x00559e90
void sfMessageBufferClear(void)
{
    message_work.buff_count = 0;
    message_work.extra_count = 0;
    message_work.extc_count = 0;
    message_work.extc_use = 0;
    message_work.bar_rect.w = 0;
    message_work.extra_chara_enable = 1;
    sfMessageDefaultSetting();
    message_work.base_x = 0;
    message_work.base_y = 0;
    sfMessageSetDataAddress();
}

// XBOX 0x001572c0 PC 0x00559df0
void sfMessageDefaultSetting(void)
{
    sfMessageSetFontType(SF_MES_FONT_TYPE_NORMAL);
    sfMessageSetSpace(2.5f, 0.0f);
    sfMessageSetColor(SF_MES_COLOR_DEFAULT);
    sfMessageSetAlpha(0x80);
    sfMessageSetScissor(0, sfSysEnvDrawBufferWidth(), 0, sfSysEnvDrawBufferHeight());
}

// XBOX 0x00153ed0 PC 0x00556a40
void sfMessageSetFontType(sfMessageFontType type)
{
    message_work.type = type;
}

static void sfMessageSetScissor(int x0, int x1, int y0, int y1)
{
    message_work.scissor_x0 = x0;
    message_work.scissor_x1 = x1 - 1;
    message_work.scissor_y0 = y0;
    message_work.scissor_y1 = y1 - 1;
}

/* XBOX: a function of its own here, called by the save screens (0x16c950, 0x16e620, 0x16ebe0); on the PC it stands only inside its users. */
// XBOX 0x00153ee0
void sfMessageSetSpace(float x, float y)
{
    message_work.space_x = x;
    message_work.space_y = y;
}

// XBOX 0x00153f00 PC 0x00556a50
void sfMessageSetColor(sfMessageColor color)
{
    unsigned int alpha = message_work.alpha << 24;
    if (color >= 0 && color < sizeof(message_colors) / sizeof(message_colors[0])) {
        message_work.color_upper = message_colors[color][0] | alpha;
        message_work.color_lower = message_colors[color][1] | alpha;
    }
}

/* The same with a color of the caller's, not from the table. */
// XBOX 0x00153f40 PC 0x00556a90
void sfMessageSetColorDirect(unsigned int color)
{
    message_work.color_upper = message_work.color_lower = (color & 0xffffff) | (message_work.alpha << 24);
}

/* and with two: for the top and for the bottom of the glyphs */
// XBOX 0x00153f60 PC 0x00556ab0
void sfMessageSetColorDirect2(unsigned int color_upper, unsigned int color_lower)
{
    unsigned int alpha = message_work.alpha << 24;
    message_work.color_upper = (color_upper & 0xffffff) | alpha;
    message_work.color_lower = (color_lower & 0xffffff) | alpha;
}

// XBOX 0x00153f90 PC 0x00556ae0
void sfMessageSetAlpha(unsigned int alpha)
{
    message_work.alpha = alpha;
    message_work.color_upper = (message_work.color_upper & 0xffffff) | (alpha << 24);
    message_work.color_lower = (message_work.color_lower & 0xffffff) | (alpha << 24);
}

static void sfMessageSetSelectColor(unsigned int color)
{
    message_work.bar_color = color & 0xffffff;
}

// XBOX 0x00153fd0 PC 0x00556b20
void sfMessageSetSelectColorAlpha(unsigned int alpha)
{
    message_work.bar_alpha = alpha;
}

/* Double mode: every glyph is drawn once more, half as strong and half a pixel lower. For the subtitles of the films (misc_movie_message.c). */
// XBOX 0x00153fe0 PC 0x00556b30
void sfMessageEnableDoubleMode(void)
{
    message_work.double_mode = 1;
}

// XBOX 0x00153ff0 PC 0x00556b40
void sfMessageDisableDoubleMode(void)
{
    message_work.double_mode = 0;
}

/* The pictures 90 to 99 stand for others: picture 90 + set_num is to show src_num. */
// XBOX 0x00154000 PC 0x00556b50
void sfMessageSetExtraCharaNumber(int set_num, int src_num)
{
    message_work.extra_chara_map[set_num] = src_num;
}

/* ---------------------------------------------------------------- from the font file into a cell */

/* Returns the next 3 bits of a glyph. d holds the bits already read, bp tells how many of its 32 are used up. On the PS2 d has 64 bits; dh carries
   the three bits that would lie above the 32 here. MATCH: static: otherwise 35 of its 94 bytes differ. */
// XBOX 0x00154010 PC 0x00556b60
static unsigned char sfMessageGetData(unsigned int **p_pos, int *p_bp, unsigned int *p_d)
{
    unsigned int *pos = *p_pos;
    int bp = *p_bp;
    unsigned int d = *p_d;
    unsigned int dh = 0;
    unsigned char c;

    if (bp > 29) {
        dh = (*pos >> (bp - 29)) & 0xe0000000;
        d |= *pos++ << (32 - bp);
        bp -= 32;
    }
    c = d & 7;
    *p_pos = pos;
    *p_bp = bp + 3;
    *p_d = (d >> 3) | dh;
    return c;
}

/* Unpacks a glyph into cell n. A pixel has 3 bits, 0 (clear) to 6. A 7 begins a row of clear pixels: how many more there are follows, in one group of
   3 bits if they are few, else in up to eight. Returns 0 if the font has no such glyph; then the cell is empty. */
// XBOX 0x00154070 PC 0x00556bc0
static int sfMessageLoadExec(unsigned short code, int n)
{
    unsigned short adr;
    unsigned char *b;
    int y;
    int fw, fh;
    unsigned int *pos;
    int font = code / FONT_CODES;
    sfMessageFontData *fontdata = message_work.font_data[font];
    unsigned short *adr_p;
    unsigned int bank = 0;
    int bp;
    int x;
    int L;
    unsigned int d;
    unsigned char c, bd;

    /* where it lies in the file */
    code %= FONT_CODES;
    adr_p = fontdata->bank;
    while ((adr = *adr_p++) != 0) if (adr <= code) bank++;
    adr = fontdata->adr[code];
    pos = (unsigned int *)fontdata + (bank << 16) + adr;
    b = message_work.tex_data + (n / GLYPH_ROW * (TEX_SIZE * GLYPH_H) + n % GLYPH_ROW * GLYPH_W) / 2;

    if (font == SF_MES_FONT_TYPE_HANGUL || font == SF_MES_FONT_TYPE_HANGUL_S) {
        /* XBOX: the Korean fonts have their own size. For their first MES_LATIN codes fw is not set: the program reads its place in the frame
           as it is (the jump at 0x154148 passes the store at 0x154152). */
        if (code >= MES_LATIN) fw = hangul_data_size[message_work.type][0];
        fh = hangul_data_size[message_work.type][1];
    } else {
        fw = code < MES_LATIN ? fontdata->width[code] : font_data_size[message_work.type][0];
        fh = font_size[message_work.type][1];
    }
    for (y = 0; y < GLYPH_H; y++) memset(b + y * TEX_SIZE / 2, 0, GLYPH_W / 2);
    if (adr == 0 || fw == 0) return 0;

    bp = 32;
    d = 0;
    L = 0;
    bd = 0;
    for (y = 0; y < fh; y++) {
        for (x = 0; x < fw; x++) {
            if (L) {
                c = 0;
                L--;
            } else {
                c = sfMessageGetData(&pos, &bp, &d);
                if (c == 7) {
                    c = 0;
                    L = sfMessageGetData(&pos, &bp, &d);
                    if (L == 0) {
                        L = sfMessageGetData(&pos, &bp, &d) + 7;
                        if (L == 7) {
                            L = sfMessageGetData(&pos, &bp, &d) + 14;
                            if (L == 14) {
                                L = sfMessageGetData(&pos, &bp, &d) + 21;
                                L += sfMessageGetData(&pos, &bp, &d) << 3;
                                if (L == 21) {
                                    L = sfMessageGetData(&pos, &bp, &d) + 84;
                                    L += sfMessageGetData(&pos, &bp, &d) << 3;
                                    L += sfMessageGetData(&pos, &bp, &d) << 6;
                                }
                            }
                        }
                    }
                }
            }
            if (x & 1) *b++ = (c << 4) | bd;
            else bd = c;
        }
        if (fw & 1) *b = bd;
        b += TEX_SIZE / 2 - fw / 2;
    }
    return 1;
}

/* Returns the cell of a glyph, and loads it if it is not there. Codes from 0x4000 up are Korean: they are renumbered so that they fall into the
   third and fourth font (SF_MES_FONT_TYPE_HANGUL, ..._S). XBOX: it also gives back in *font which font the glyph comes from. */
// XBOX 0x00154430 PC 0x00556f40
static int sfMessageLoad(unsigned short code, int *font)
{
    short n;
    sfListMan *lm = &message_work.listman;
    unsigned char *phash;

    if (code >= 0x4000) code = ((code - 0x4000) ^ 0x573) + 0x59e0;
    code += message_work.type * FONT_CODES;
    *font = code / FONT_CODES;

    /* list_hash knows the lowest 4 bits of the cell in which the glyph was last. So look at every 16th cell */
    phash = &message_work.list_hash[code >> 1];
    n = (*phash >> ((code & 1) << 2)) & 0xf;
    while (n < GLYPH_MAX) {
        if (message_work.lru_list[n].code == code) {
            if (sfListTellFree(lm, n)) break;
            sfListLinkToTop(lm, n);
            return n;
        }
        n += 16;
    }

    /* not there: a free cell, or that of the glyph not printed for the longest time */
    n = sfListLinkFreeTop(lm);
    if (n == 0) {
        n = sfListGetLast(lm);
        sfListLinkToTop(lm, n);
    }
    message_work.lru_list[n].code = code;
    if (code & 1) *phash = (*phash & 0xf) | ((n & 0xf) << 4);
    else *phash = (*phash & 0xf0) | (n & 0xf);
    sfMessageLoadExec(code, n);
    message_work.tex_change = 1;
    return n;
}

static int sfMessageLatinFontWidth(unsigned short code)
{
    sfMessageFontData *font = message_work.font_data[message_work.type];
    return font->width[code];
}

static int sfMessageLatinFontOffset(unsigned short code)
{
    sfMessageFontData *font = message_work.font_data[message_work.type];
    unsigned char c = font->offset[code] & 0xf;
    return c < 8 ? c : c - 16;
}

static int sfMessageLatinFontOffset2(unsigned short code)
{
    sfMessageFontData *font = message_work.font_data[message_work.type];
    unsigned char c = font->offset[code] >> 4;
    return c < 8 ? c : c - 16;
}

/* ---------------------------------------------------------------- into the lists */

/* Multiplies two colors, alpha too; 128 is 1. */
// XBOX 0x00154560 PC 0x00557050
static unsigned int color_mix(unsigned int color1, unsigned int color2)
{
    unsigned int mixed_color = 0;
    unsigned int tc;
    int i;

    for (i = 0; i < 4; i++) {
        tc = (color1 & 0xff) * (color2 & 0xff);
        tc = (tc >> 7) + ((tc & 0x7f) != 0);
        if (tc >= 0x100) tc = 0xff;
        mixed_color |= tc << (i * 8);
        color1 >>= 8;
        color2 >>= 8;
    }
    return mixed_color;
}

/* Puts a glyph into the list. code is its number in the font: for a Latin letter MES_LATIN minus the code in the text. Latin letters get more alpha
   than the others, 0xb0 for 0x80. XBOX: tw and th are the glyph's size in the font texture: the Korean fonts' own, else the size on the screen. */
// XBOX 0x001545c0 PC 0x005570b0
void sfMessageSetOne(unsigned short code, int x, int y)
{
    int num;
    sfMessageData1 *pf;
    unsigned int col_u, col_l;
    unsigned int a;
    int font;

    if (message_work.buff_count < FONT_MAX) {
        num = sfMessageLoad(code, &font);
        pf = &message_work.font_buff[message_work.buff_count++];
        pf->x = x;
        pf->y = y;
        pf->w = font_size[message_work.type][0];
        pf->h = font_size[message_work.type][1];
        pf->u = num % GLYPH_ROW * GLYPH_W;
        pf->v = num / GLYPH_ROW * GLYPH_H;
        col_u = message_work.color_upper;
        col_l = message_work.color_lower;
        if (code <= MES_LATIN) {
            a = (col_u >> 24) * 0xb0 >> 7;
            if (a > 0xff) a = 0xff;
            col_u = (col_u & 0xffffff) | (a << 24);
            a = (col_l >> 24) * 0xb0 >> 7;
            if (a > 0xff) a = 0xff;
            col_l = (col_l & 0xffffff) | (a << 24);
        }
        if (font == SF_MES_FONT_TYPE_HANGUL || font == SF_MES_FONT_TYPE_HANGUL_S) {
            pf->tw = hangul_data_size[message_work.type][0];
            pf->th = hangul_data_size[message_work.type][1];
        } else {
            pf->tw = pf->w;
            pf->th = pf->h;
        }
        pf->rgba_u = col_u;
        pf->rgba_l = col_l;
    }
}

/* Puts a picture into the list. (The PC prints the name of a key in place of number 2; the Xbox has no such case.) */
// XBOX 0x00154710 PC 0x005571a0
void sfMessageSetExternalCharacter(int extc_code, int x, int y)
{
    sfMessageDataExtc *pf;
    const sfMessageExternalCharacterData *pecd;
    int oh, h;

    if (message_work.extc_count < EXTC_MAX) {
        if (extc_code >= EXTC_STAND_IN) extc_code = message_work.extra_chara_map[extc_code - EXTC_STAND_IN];
        pecd = &external_character_data[extc_code];
        pf = &message_work.extc_buff[message_work.extc_count++];
        oh = font_size[message_work.type][1];
        h = pecd->vh * oh / font_size[0][1];
        pf->x = x;
        pf->y = y + (oh - h) / 2 + pecd->y_mergin;
        pf->w = pecd->vw * font_size[message_work.type][0] / font_size[0][0];
        pf->h = h;
        pf->extc_code = extc_code;
        pf->rgba_u = color_mix(message_work.color_upper, pecd->color);
        pf->rgba_l = color_mix(message_work.color_lower, pecd->color);
        if (!pecd->color_change) {
            pf->rgba_u = (pf->rgba_u & 0xff000000) | (pecd->color & 0xffffff);
            pf->rgba_l = (pf->rgba_l & 0xff000000) | (pecd->color & 0xffffff);
        }
        message_work.extc_use |= 1 << pecd->page;
    }
}

/* Puts a filled box into the list, in the color of the text. Its position is for 512 x 448, unlike those of glyphs and pictures. */
// XBOX 0x00154830 PC 0x00557300
void sfMessageSetBlankBox(int x, int y, int w, int h)
{
    sfMessageDataEx *pf = &message_work.extra_buff[message_work.extra_count++];

    pf->x = x;
    pf->y = y;
    pf->w = w;
    pf->h = h;
    pf->u = pf->v = 0;
    pf->tw = EXTRA_BLANK;
    pf->th = 0;
    pf->rgba_u = message_work.color_upper;
    pf->rgba_l = message_work.color_lower;
}

/* Puts a line into the list, 2 pixels high.
   BUG (original): it cannot be seen. It is drawn with the font texture's upper left corner, and that is cell 0, which is clear. The player
   misses nothing: no text of the game has a line. */
// XBOX 0x00154890 PC 0x00557360
void sfMessageSetHLine(int x, int y, int w)
{
    sfMessageDataEx *pf;

    if (message_work.extra_count < EXTRA_MAX) {
        pf = &message_work.extra_buff[message_work.extra_count++];
        pf->x = x;
        pf->y = y - 1;
        pf->w = w;
        pf->h = 2;
        pf->u = pf->v = 0;
        pf->tw = 0;
        pf->th = 1;
        pf->rgba_u = message_work.color_upper;
        pf->rgba_l = message_work.color_lower;
    }
}

static void sfMessageSetSkipCharacterPos(int x, int y)
{
    message_work.skip_chara_x = x;
    message_work.skip_chara_y = y;
    message_work.skip_chara_color_u = color_mix(0x80505050, message_work.color_upper);
    message_work.skip_chara_color_l = color_mix(0x80505050, message_work.color_lower);
}

/* Shows the arrow that tells of another page, or not. message_handle.c lets it blink so. */
// XBOX 0x00154900 PC 0x005573d0
void sfMessageSetSkipCharacterEnable(int enable)
{
    message_work.skip_chara_enable = enable;
}

/* ---------------------------------------------------------------- printing */

/* The next code of a packed text (MES_BYTES in sf_message.h). */
#define BYTES_CODE 0xe0                     /* a whole 16-bit code follows, the low byte first */
#define GET_BYTES(d, p) \
    { unsigned short c_ = *p++; \
      if (c_ == BYTES_CODE) { c_ = *p++; c_ |= *p++ << 8; } \
      else if (c_ > BYTES_CODE) c_ = (c_ << 8) | *p++; \
      d = c_; }
/* 16-bit codes always begin at an even address */
#define EVEN(p) ((unsigned short *)(((int)(p) + 1) & ~1))

/* XBOX: sfMessageKeyNameWidth (PC 0x5573e0, the width of the key name that stands for picture 2) is not in the Xbox program: sfMessagePrintAlign,
   its only caller, matches without the two calls, and sfMessagePrintAlign (0x154910) stands directly behind sfMessageSetSkipCharacterEnable
   (0x154900). */

// XBOX 0x00157340 PC 0x00559e70
void sfMessagePrint(unsigned short *mes, int pos_x, int pos_y)
{
    sfMessagePrintAlign(mes, pos_x, pos_y, SF_MES_ALIGN_LEFT, SF_MES_ALIGN_TOP);
}

/* Prints a text. align1 and align2 tell which point of the text (pos_x, pos_y) is; commands in the text can change that. What the text was like can
   be asked for afterwards: sfMessageGetLastType to sfMessageGetSelectRect. With mes 0 nothing is printed, and there is no next page.

   A text can put in another one (MES_VAR0 to MES_VAR9): pos_stack then keeps the place in the outer text, so this goes only one level deep. pos_c is
   the place in a text of packed codes, 0 while the codes have 16 bits.

   BUG (original): some sums mix the two sizes of the screen. The width of a box is wrong, and the height of an answer made with MES_NEW_ANSWER;
   no text of the game has either. With MES_MIDDLE_A the text stands 16 pixels too high. And the width of the pictures 90 to 99 is
   read from behind the end of external_character_data, which has only 20. */
// XBOX 0x00154910 PC 0x00557660
void sfMessagePrintAlign(unsigned short *mes, int pos_x, int pos_y, sfMessageAlignRow align1, sfMessageAlignColumn align2)
{
    unsigned short *pos;
    unsigned short *pos_stack;
    unsigned short d, dh;
    unsigned char *pos_c;
    unsigned char *pos_stack_c;
    float x, y;
    float sw, sh, sx;
    float w;
    int h;
    float wm;
    int ln;
    float bbx;                          /* where a box begins; -1: none is open */
    int sln;                            /* the first line of the answer being printed; -1: none */
    int sn;                             /* answers so far */
    unsigned int color_bk_u, color_bk_l;
    sfMessageType type;
    int i;
    int dx, dy;                         /* how far the change to 640 x 480 moves (pos_x, pos_y) */

    if (!mes) {
        message_work.lasttype = SF_MES_TYPE_NORMAL;
        message_work.next = 0;
        message_work.message_width = 0;
        message_work.message_height = 0;
        return;
    }

    dx = -pos_x - (int)(pos_x * -SCALE_X);
    dy = -pos_y - (int)(pos_y * -SCALE_Y);
    pos_x = pos_x * SCALE_X;
    pos_y = pos_y * SCALE_Y;

    /* First time through: the width of each line (w_bk), the widest (wm) and the height of all (h) */
    type = SF_MES_TYPE_NORMAL;
    sx = message_work.space_x;
    sw = font_size[message_work.type][0] + message_work.space_x;
    sh = font_size[message_work.type][1] + message_work.space_y;
    message_work.select_default = 0;
    pos = mes;
    pos_stack = 0;
    pos_c = 0;
    pos_stack_c = 0;
    ln = 0;
    d = *pos++;
    h = 0;
    w = wm = 0;
    while (d != MES_END) {
        if (d < MES_CHARA_MAX) {
            if (d >= MES_LATIN) {
                w += sw;
            } else if (d == 0) {
                w += sfMessageLatinFontWidth(0) + sx;
            } else {
                w += sfMessageLatinFontOffset(MES_LATIN - d) + sfMessageLatinFontWidth(MES_LATIN - d) + sfMessageLatinFontOffset2(MES_LATIN - d) + sx;
            }
        } else if ((dh = d & 0xff00) == MES_COMMAND) {
            switch (d) {
            case MES_SPACE:
                w += sw;
                break;
            case MES_HALF_SPACE:
                w += font_size[message_work.type][0] / 2 + sx;
                break;
            case MES_NEW_ANSWER:
                type = SF_MES_TYPE_SELECT;
            /* fall through */
            case MES_NEW_LINE:
                w -= sx;
                message_work.w_bk[ln++] = w;
                if (w > wm) wm = w;
                w = 0;
                h += sh;
                break;
            case MES_SELECT_END:
                type = SF_MES_TYPE_SELECT;
                break;
            case MES_YESNO_NO:
            case MES_YESNO:
                type = SF_MES_TYPE_YESNO;
                message_work.w_bk[ln++] = w;
                if (w > wm) wm = w;
                w = 0;
                h += sh * 2;                /* and an empty line, in which message_handle.c prints "yes" and "no" */
                message_work.w_bk[ln++] = 0;
                break;
            case MES_MAXLEFT:
                align1 = SF_MES_ALIGN_MAXLEFT;
                break;
            case MES_CENTER:
                align1 = SF_MES_ALIGN_CENTER;
                break;
            case MES_MAXRIGHT:
                align1 = SF_MES_ALIGN_MAXRIGHT;
                break;
            case MES_MIDDLE:
                align2 = SF_MES_ALIGN_MIDDLE;
                break;
            case MES_MIDDLE_A:
                align2 = SF_MES_ALIGN_MIDDLE_A;
                break;
            default:
                if (d >= MES_VAR0 && d <= MES_VAR9) {
                    pos_stack = pos;
                    pos_stack_c = pos_c;
                    pos = message_work.mes_v[d - MES_VAR0];
                    pos_c = 0;
                }
                break;
            }
        } else {
            switch (dh) {
            case MES_LINE:
                w += (d & 0xff) + sx;
                break;
            case MES_FORWARD:
                w += d & 0xff;
                break;
            case MES_BACK:
                w -= d & 0xff;
                break;
            case MES_EXTC:
                w += external_character_data[d & 0xff].vw * font_size[message_work.type][0] / font_size[0][0] + sx;
                break;
            default:
                if (d == MES_BYTES) pos_c = (unsigned char *)pos;
                break;
            }
        }

        /* the next code; at the end of a text that was put in, back to the outer one */
        if (pos_c) {
            GET_BYTES(d, pos_c)
        } else {
            d = *pos++;
        }
        if (d == MES_END && pos_stack) {
            pos = pos_stack;
            pos_c = pos_stack_c;
            pos_stack = 0;
            if (pos_stack_c) {
                GET_BYTES(d, pos_c)
            } else {
                d = *pos++;
            }
        }
    }
    if (w != 0) {                           /* the last line, which no command has ended */
        w -= sx;
        message_work.w_bk[ln++] = w;
        if (w > wm) wm = w;
        h += sh;
    }
    message_work.lines_bk = ln;

    /* where the first line stands */
    y = pos_y;
    h -= message_work.space_y;
    message_work.message_width = wm / SCALE_X;
    message_work.message_height = h / SCALE_Y;
    switch (align2) {
    case SF_MES_ALIGN_MIDDLE:
        y -= h / 2;
        break;
    case SF_MES_ALIGN_BOTTOM:
        y -= h;
        break;
    case SF_MES_ALIGN_MIDDLE_A:
        y = sfSysEnvDrawBufferHeight() / 2 - h / 2;
        break;
    }

    /* Second time through, line by line: everything goes into the lists */
    bbx = -1.0f;
    ln = 0;
    sln = -1;
    sn = 0;
    pos = mes;
    pos_c = 0;
    d = *pos++;
    while (d != MES_END) {
        /* where the line begins */
        x = pos_x;
        switch (align1) {
        case SF_MES_ALIGN_CENTER:
            x -= message_work.w_bk[ln] / 2;
            break;
        case SF_MES_ALIGN_RIGHT:
            x -= message_work.w_bk[ln];
            break;
        case SF_MES_ALIGN_MAXLEFT:
            x -= wm / 2;
            break;
        case SF_MES_ALIGN_MAXRIGHT:
            x += wm / 2 - message_work.w_bk[ln];
            break;
        }
        message_work.x_bk[ln] = x;
        message_work.y_bk[ln] = y;

        /* the line */
        while (d != MES_END && d != MES_NEW_LINE && d != MES_NEW_ANSWER && d != MES_YESNO && d != MES_YESNO_NO) {
            if (d < MES_CHARA_MAX) {
                if (d == 0) {
                    x += sfMessageLatinFontWidth(0) + sx;
                } else {
                    if (d < MES_LATIN) x += sfMessageLatinFontOffset(MES_LATIN - d);
                    if (bbx == -1.0f) {
                        if (d < MES_LATIN) sfMessageSetOne(MES_LATIN - d, x, y);
                        else sfMessageSetOne(d, x, y);
                    }
                    if (d >= MES_LATIN) {
                        x += sw;
                    } else {
                        x += sfMessageLatinFontWidth(MES_LATIN - d) + sfMessageLatinFontOffset2(MES_LATIN - d) + sx;
                    }
                }
            } else if ((dh = d & 0xff00) == MES_COMMAND) {
                switch (d) {
                case MES_SPACE:
                    x += sw;
                    break;
                case MES_HALF_SPACE:
                    x += font_size[message_work.type][0] / 2 + sx;
                    break;
                case MES_BLANK_BOX:
                    if (bbx == -1.0f) {
                        bbx = x;
                    } else {
                        sfMessageSetBlankBox(bbx / SCALE_X, y / SCALE_Y, x / SCALE_X - sx - bbx, sh / SCALE_Y);
                        bbx = -1.0f;
                    }
                    break;
                case MES_DEFAULT:
                    message_work.select_default = sn;
                    break;
                case MES_SELECT:
                    message_work.select_rect[sn].x = x / SCALE_X;
                    message_work.select_rect[sn].y = y / SCALE_Y;
                    break;
                case MES_SELECT_END:
                    message_work.select_rect[sn].w = x / SCALE_X - sx - message_work.select_rect[sn].x;
                    message_work.select_rect[sn].h = y / SCALE_Y - message_work.select_rect[sn].y + font_size[message_work.type][1];
                    sn++;
                    break;
                default:
                    if (d < MES_COLOR_END) {
                        sfMessageSetColor(d - MES_COMMAND);
                    } else if (d >= MES_VAR0 && d <= MES_VAR9) {
                        color_bk_u = message_work.color_upper;
                        color_bk_l = message_work.color_lower;
                        pos_stack = pos;
                        pos_stack_c = pos_c;
                        pos = message_work.mes_v[d - MES_VAR0];
                        pos_c = 0;
                    }
                    break;
                }
            } else {
                switch (dh) {
                case MES_LINE:
                    sfMessageSetHLine(x - dx, y - dy + sh / 2, d & 0xff);
                    x += (d & 0xff) + sx;
                    break;
                case MES_FORWARD:
                    x += d & 0xff;
                    break;
                case MES_BACK:
                    x -= d & 0xff;
                    break;
                case MES_EXTC:
                    sfMessageSetExternalCharacter(d & 0xff, x, y);
                    x += external_character_data[d & 0xff].vw * font_size[message_work.type][0] / font_size[0][0] + sx;
                    break;
                default:
                    if (d == MES_BYTES) pos_c = (unsigned char *)pos;
                    break;
                }
            }

            /* the next code; after a text that was put in, the outer one goes on in its own color */
            if (pos_c) {
                GET_BYTES(d, pos_c)
            } else {
                d = *pos++;
            }
            if (d == MES_END && pos_stack) {
                pos = pos_stack;
                pos_c = pos_stack_c;
                pos_stack = 0;
                message_work.color_upper = color_bk_u;
                message_work.color_lower = color_bk_l;
                if (pos_stack_c) {
                    GET_BYTES(d, pos_c)
                } else {
                    d = *pos++;
                }
            }
        }

        /* on to the next line. A new answer ends the one before it: its rectangle covers the lines from sln to this one */
        if (d == MES_NEW_LINE || d == MES_NEW_ANSWER) {
            if (d == MES_NEW_ANSWER) {
                if (sln >= 0) {
                    message_work.select_rect[sn].x = message_work.x_bk[sln] - dx;
                    message_work.select_rect[sn].y = message_work.y_bk[sln] - dy;
                    w = 0;
                    for (i = sln; i <= ln; i++) if (message_work.w_bk[i] > w) w = message_work.w_bk[i];
                    message_work.select_rect[sn].w = w / SCALE_X;
                    message_work.select_rect[sn].h = y / SCALE_Y - message_work.y_bk[sln] + font_size[message_work.type][1];
                    sn++;
                }
                sln = ln + 1;
            }
            y += sh;
            if (pos_c) {
                GET_BYTES(d, pos_c)
            } else {
                d = *pos++;
            }
            ln++;
        } else if (d == MES_YESNO || d == MES_YESNO_NO) {
            if (d == MES_YESNO_NO) message_work.select_default = 1;
            y += sh;
            if (pos_c) {
                GET_BYTES(d, pos_c)
            } else {
                d = *pos++;
            }
            ln++;
            message_work.x_bk[ln] = 0;      /* the empty line for "yes" and "no" */
            message_work.y_bk[ln] = y;
            y += sh;
            ln++;
        }
    }

    /* the word behind the text: how the page ends, and whether there is another one */
    if (pos_c) pos = EVEN(pos_c);
    d = *pos++;
    message_work.status = d;
    if (sln >= 0) {                         /* the last answer */
        message_work.select_rect[sn].x = message_work.x_bk[sln] - dx;
        message_work.select_rect[sn].y = message_work.y_bk[sln] - dy;
        w = 0;
        for (i = sln; i <= ln; i++) if (message_work.w_bk[i] > w) w = message_work.w_bk[i];
        message_work.select_rect[sn].w = w / SCALE_X;
        message_work.select_rect[sn].h = y / SCALE_Y - message_work.y_bk[sln] + font_size[message_work.type][1];
        sn++;
    }
    message_work.select_max = sn;
    if (type == SF_MES_TYPE_NORMAL) {
        switch (MES_TYPE(d)) {
        case SF_MES_TYPE_KEY:
            type = SF_MES_TYPE_KEY;
            break;
        case SF_MES_TYPE_TIME:
            type = SF_MES_TYPE_TIME;
            break;
        case SF_MES_TYPE_BOTH:
            type = SF_MES_TYPE_BOTH;
            break;
        }
    }
    message_work.lasttype = type;
    if ((d & MES_LAST) || d == 0) message_work.next = 0;
    else message_work.next = pos;
}

/* ---------------------------------------------------------------- what the last text was like */

/* Gives where the lines begin and how wide they are, in 640 x 480. Returns how many there are.
   BUG (original): message_handle.c takes these y for positions of 512 x 448, so "yes" and "no" stand lower than the line that was kept empty for
   them, by a fourteenth of their y. */
// XBOX 0x00155860 PC 0x00558720
int sfMessageGetLastLines(int **p_x, int **p_y, int **p_w)
{
    *p_x = message_work.x_bk;
    *p_y = message_work.y_bk;
    *p_w = message_work.w_bk;
    return message_work.lines_bk;
}

/* Puts the arrow behind the last line. */
// XBOX 0x00155890 PC 0x00558750
void sfMessageSetSkipCharacterPosAtLastLine(void)
{
    int p = message_work.lines_bk - 1;
    if (p >= 0) sfMessageSetSkipCharacterPos(message_work.x_bk[p] + message_work.w_bk[p] + 2.5f, message_work.y_bk[p]);
}

/* Returns what the text waits for, or that it has answers. */
// XBOX 0x00155900 PC 0x005587c0
sfMessageType sfMessageGetLastType(void)
{
    return message_work.lasttype;
}

/* Returns the next page, or 0. */
// XBOX 0x00155910 PC 0x005587d0
unsigned short *sfMessageGetNextAddress(void)
{
    return message_work.next;
}

/* Returns how long the page is to stay, in 60ths of a second. */
// XBOX 0x00155920 PC 0x005587e0
int sfMessageGetWait(void)
{
    return message_work.status & MES_WAIT_MASK;
}

// XBOX 0x00155930 PC 0x005587f0
int sfMessageGetMaxWidth(void)
{
    return message_work.message_width;
}

// XBOX 0x00155940 PC 0x00558800
int sfMessageGetHeight(void)
{
    return message_work.message_height;
}

// XBOX 0x00155950 PC 0x00558810
int sfMessageGetLineHeight(void)
{
    return font_size[message_work.type][1];
}

// XBOX 0x00155960 PC 0x00558820
int sfMessageGetSelectMax(void)
{
    return message_work.select_max;
}

/* Returns the answer that is chosen at first. */
// XBOX 0x00155970 PC 0x00558830
int sfMessageGetDefaultSelect(void)
{
    return message_work.select_default;
}

// XBOX 0x00155980 PC 0x00558840
void sfMessageGetSelectRect(sfMessageRect *rect, int num)
{
    *rect = message_work.select_rect[num];
}

/* If new glyphs have come into the cells, they go into the Direct3D texture. To be called before sfMessageDraw. */
// XBOX 0x00157360 PC 0x00558860
void sfMessageSetFontTexture(void)
{
    if (message_work.buff_count || message_work.extra_count) {
        if (message_work.tex_change == 1) {
            sfMessageUploadTexture(message_work.tex, message_work.tex_data, GS_PSMT4, TEX_SIZE, TEX_SIZE);
            message_work.tex_change = 0;
        }
    }
}

// XBOX 0x001559a0 PC 0x005588a0
unsigned short *sfMessageAddressInPack(sfMessagePack *mespack, int num)
{
    return (unsigned short *)mespack + mespack->offset[num];
}

/* ---------------------------------------------------------------- texts for the backlog (message_backlog.c)
   The backlog keeps copies of the texts that were shown, without the commands about place and answers, and with the texts that were put in. */

/* Returns how many bytes the copy of a text takes. */
// XBOX 0x001559c0 PC 0x005588c0
int sfMessageDataTextLength(unsigned short *mes)
{
    unsigned short *pos;
    unsigned short *pos_stack;
    unsigned short *v_start;
    unsigned short d;
    unsigned char *pos_c;
    unsigned char *pos_stack_c;
    int len;

    pos = mes;
    pos_stack = 0;
    pos_c = pos_stack_c = 0;
    d = *pos++;
    len = 0;
    while (d != MES_END) {
        if ((d & 0xff00) == MES_COMMAND) {
            switch (d) {
            case MES_MIDDLE_A:
            case MES_MIDDLE:
            case MES_SELECT_END:
            case MES_SELECT:
            case MES_MAXRIGHT:
            case MES_YESNO_NO:
            case MES_YESNO:
            case MES_DEFAULT:
            case MES_CENTER:
            case MES_MAXLEFT:
                len -= 2;
                break;
            case MES_BYTES_END:
                pos = EVEN(pos_c);
                pos_c = 0;
                break;
            default:
                if (d >= MES_VAR0 && d <= MES_VAR9) {
                    if (pos_c) {
                        len += 2;
                        if ((int)pos_c & 1) len += 2;
                    }
                    pos_stack = pos;
                    pos_stack_c = pos_c;
                    pos = message_work.mes_v[d - MES_VAR0];
                    v_start = pos;
                    pos_c = 0;
                }
                break;
            }
        } else if (d == MES_BYTES) {
            pos_c = (unsigned char *)pos;
        } else if (d == MES_BYTES_ODD) {
            pos_c = (unsigned char *)pos + 1;
        }
        if (pos_c) {
            GET_BYTES(d, pos_c)
        } else {
            d = *pos++;
        }
        if (d == MES_END && pos_stack) {
            len += (char *)pos - (char *)v_start;
            pos = pos_stack;
            pos_c = pos_stack_c;
            pos_stack = 0;
            if (pos_stack_c) {
                GET_BYTES(d, pos_c)
            } else {
                d = *pos++;
            }
        }
    }
    if (pos_c) pos = EVEN(pos_c);
    return len + ((char *)pos - (char *)mes) + 2;
}

/* As GET_BYTES, but the code is also copied to dst: returns the next code of a packed text and moves both places on. XBOX: a function of its
   own (the PC has this written out in sfMessageDataCopyTextOnly, its only user); the name is ours. */
// XBOX 0x00153d80
static unsigned short sfMessageCopyBytes(unsigned char **dst, unsigned char **p)
{
    unsigned short c = *(*p)++;

    if (c == BYTES_CODE) {
        c = *(*p)++;
        c |= *(*p)++ << 8;
        *(*dst)++ = BYTES_CODE;
        *(*dst)++ = (unsigned char)c;
        *(*dst)++ = c >> 8;
    } else {
        if (c > BYTES_CODE) {
            c = (c << 8) | *(*p)++;
            *(*dst)++ = c >> 8;
        }
        *(*dst)++ = (unsigned char)c;
    }
    return c;
}
#define DST_C (*(unsigned char **)&dst)     /* dst counted in bytes */

/* Copies a text.
   BUG (original): behind a text that was put in (MES_VAR0 to MES_VAR9) the copy is spoiled: the inner MES_END is copied too, and the codes that lead
   back to a packed text have their two bytes exchanged. No effect: no text that is shown has such a code.
   And MES_NEW_ANSWER becomes a new line only in a packed text. In one of 16-bit codes the two bytes are exchanged, which gives MES_FORWARD + 255.
   No effect either: no text has that code. */
// XBOX 0x00155b80 PC 0x00558a80
void sfMessageDataCopyTextOnly(unsigned short *dst, unsigned short *src)
{
    unsigned short *pos;
    unsigned short *pos_stack;
    unsigned short d;
    unsigned char *pos_c;
    unsigned char *pos_stack_c;

    pos = src;
    pos_stack = 0;
    pos_c = pos_stack_c = 0;
    d = *pos++;
    *dst++ = d;
    while (d != MES_END) {
        if ((d & 0xff00) == MES_COMMAND) {
            switch (d) {
            case MES_NEW_ANSWER:                                        /* becomes a new line, but see above */
                DST_C[-2] = MES_NEW_LINE >> 8;
                DST_C[-1] = (unsigned char)MES_NEW_LINE;
                break;
            case MES_MIDDLE_A:
            case MES_MIDDLE:
            case MES_SELECT_END:
            case MES_SELECT:
            case MES_MAXRIGHT:
            case MES_YESNO_NO:
            case MES_YESNO:
            case MES_DEFAULT:
            case MES_CENTER:
            case MES_MAXLEFT:
                dst--;
                break;
            default:
                if (d >= MES_VAR0 && d <= MES_VAR9) {
                    dst--;
                    if (pos_c) {
                        DST_C[0] = MES_BYTES_END >> 8;
                        DST_C[1] = (unsigned char)MES_BYTES_END;
                        dst++;
                    }
                    pos_stack = pos;
                    pos_stack_c = pos_c;
                    pos = message_work.mes_v[d - MES_VAR0];
                    pos_c = 0;
                }
                break;
            }
        } else if (d == MES_BYTES) {
            pos_c = (unsigned char *)pos;
        } else if (d == MES_BYTES_ODD) {
            pos_c = (unsigned char *)pos + 1;
            *DST_C++ = 0;
        }
        if (pos_c) {
            d = sfMessageCopyBytes(&DST_C, &pos_c);
        } else {
            d = *pos++;
            *dst++ = d;
        }
        if (d == MES_END && pos_stack) {
            pos = pos_stack;
            pos_c = pos_stack_c;
            if (pos_stack_c) {
                if ((int)pos_stack_c & 1) {
                    DST_C[0] = 0xff;
                    DST_C[1] = 0;
                    DST_C[2] = 0x80;
                    DST_C[3] = 1;
                    DST_C[4] = 0;
                    DST_C += 5;
                } else {
                    DST_C[0] = 0xff;
                    DST_C[1] = 0;
                    DST_C[2] = 0x80;
                    DST_C[3] = 0;
                    DST_C += 4;
                }
            } else {
                *dst++ = MES_COMMAND + SF_MES_COLOR_DEFAULT;
            }
            pos_stack = 0;
            if (pos_stack_c) {
                d = sfMessageCopyBytes(&DST_C, &pos_c);
            } else {
                d = *pos++;
                *dst++ = d;
            }
        }
    }
    if ((int)dst & 1) *DST_C++ = 0;
    *dst = 0;
}

/* Returns the number of lines. */
// XBOX 0x00155d50 PC 0x00558c80
int sfMessageDataLineNumber(unsigned short *mes)
{
    unsigned short *pos;
    unsigned short d;
    unsigned char *pos_c;
    int lines;

    pos = mes;
    pos_c = 0;
    d = *pos++;
    lines = 1;
    while (d != MES_END) {
        if ((d & 0xff00) == MES_COMMAND) {
            switch (d) {
            case MES_NEW_ANSWER:
            case MES_NEW_LINE:
                lines++;
                break;
            case MES_BYTES_END:
                pos = EVEN(pos_c);
                pos_c = 0;
                break;
            }
        } else if (d == MES_BYTES) {
            pos_c = (unsigned char *)pos;
        } else if (d == MES_BYTES_ODD) {
            pos_c = (unsigned char *)pos + 1;
        }
        if (pos_c) {
            GET_BYTES(d, pos_c)
        } else {
            d = *pos++;
        }
    }
    return lines;
}

/* ---------------------------------------------------------------- drawing */

/* Sets the bar behind the chosen answer. rect: where it is now, and behind that rect_num older places, the newest first, for the trail. */
// XBOX 0x00155e00 PC 0x00558d30
void sfMessagePutSelectBarWithBlur(sfMessageRect *rect, int rect_num)
{
    message_work.bar_rect = *rect;
    message_work.bar_blur_rect = rect;
    message_work.bar_blur_rect_num = rect_num;
}

/* for the letters; here they do the same as PRIM_RECT_TEX_GOURAUD and TEST_NONE */
#define MES_PRIM_FONT (PRIM_UV | PRIM_STRIP_TEX)
#define MES_TEST_FONT 0x23000

// XBOX 0x00155e30 PC 0x00558d60
static void sfMessageDrawSelectBar(void)
{
    unsigned int color;

    sf2dQuadSetXYWH(&bar_quad, message_work.bar_rect.x + message_work.base_x, message_work.bar_rect.y + message_work.base_y,
                    message_work.bar_rect.w, message_work.bar_rect.h);
    color = (message_work.bar_alpha << 24) | message_work.bar_color;
    sf2dQuadSetColor(&bar_quad, color, color, color, color);
    sf2dDraw(&bar_quad, SF_2D_QUAD);
}

/* The trail of the moving bar: from each place to the next older one a strip on the sides where it has moved, weaker with every step. */
// XBOX 0x00155ec0 PC 0x00558e00
static void sfMessageDrawSelectBarBlur(void)
{
    int i, m;
    float x0, y0, x1, y1;                       /* the newer place */
    float x2, y2, x3, y3;                       /* the older one */
    unsigned int color0, color1;
    sfMessageRect *rect;
    char draw;

    m = message_work.bar_blur_rect_num;
    if (!m) return;
    rect = message_work.bar_blur_rect;
    x2 = rect->x + message_work.base_x;
    y2 = rect->y + message_work.base_y;
    x3 = x2 + rect->w;
    y3 = y2 + rect->h;
    color1 = (message_work.bar_alpha << 24) | message_work.bar_color;
    draw = 0;
    pcPrimClear();
    for (i = 0; i < m; i++) {
        color0 = color1;
        color1 = ((m - i - 1) * message_work.bar_alpha / m << 24) | message_work.bar_color;
        x0 = x2;
        y0 = y2;
        x1 = x3;
        y1 = y3;
        rect++;
        x2 = rect->x + message_work.base_x;
        y2 = rect->y + message_work.base_y;
        x3 = x2 + rect->w;
        y3 = y2 + rect->h;
        if (x2 < x0) {
            pcPrimPoint(x0, y0, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x0, y1, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x2, y2, 0.0f, 1.0f, 1.0f, color1);
            pcPrimPoint(x2, y3, 0.0f, 1.0f, 1.0f, color1);
            draw = 1;
        }
        if (y2 < y0) {
            pcPrimPoint(x0, y0, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x1, y0, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x2, y2, 0.0f, 1.0f, 1.0f, color1);
            pcPrimPoint(x3, y2, 0.0f, 1.0f, 1.0f, color1);
            draw = 1;
        }
        if (x3 > x1) {
            pcPrimPoint(x1, y0, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x1, y1, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x3, y2, 0.0f, 1.0f, 1.0f, color1);
            pcPrimPoint(x3, y3, 0.0f, 1.0f, 1.0f, color1);
            draw = 1;
        }
        if (y3 > y1) {
            pcPrimPoint(x0, y1, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x1, y1, 0.0f, 1.0f, 1.0f, color0);
            pcPrimPoint(x2, y3, 0.0f, 1.0f, 1.0f, color1);
            pcPrimPoint(x3, y3, 0.0f, 1.0f, 1.0f, color1);
            draw = 1;
        }
    }
    if (draw) pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, 0, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_PS2);
}

/* Draws lines and filled boxes: first those with the font texture (th above 0), then those without. */
// XBOX 0x00156260 PC 0x005591b0
static void sfMessageDrawExtra(void)
{
    sfMessageDataEx *blank[EXTRA_MAX];
    sfMessageDataEx *hline[EXTRA_MAX];
    int blank_count, hline_count;
    int base_x, base_y;
    int x, y, w, h, u, v, tw, th;
    sfMessageDataEx *pf;
    int c;

    if (!message_work.extra_count) return;
    c = message_work.extra_count;
    hline_count = 0;
    blank_count = 0;
    base_x = message_work.base_x;
    base_y = message_work.base_y;
    pcPrimClear();
    for (pf = message_work.extra_buff; c; c--, pf++) {
        if (pf->th == 0) {
            switch (pf->tw) {
            case EXTRA_BLANK:
                blank[blank_count++] = pf;
                break;
            case EXTRA_HLINE:
                hline[hline_count++] = pf;
                break;
            }
        } else {
            x = pf->x + base_x;
            y = pf->y + base_y;
            w = pf->w;
            h = pf->h;
            u = pf->u;
            v = pf->v;
            tw = pf->tw;
            th = pf->th;
            pcPrimRect(x, y, x + w, y + h, u, v, u + tw, v + th, pf->rgba_u, pf->rgba_l);
        }
    }
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, (sgTexData *)message_work.tex, TEX_SIZE, TEX_SIZE, message_work.palette[0], 0.0f, 1, PC_SPACE_640);
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, (sgTexData *)message_work.tex, TEX_SIZE, TEX_SIZE, message_work.palette[1], 0.0f, 1, PC_SPACE_640);
    pcPrimClear();
    if (blank_count) {
        sfMessageDataEx *pf;
        sfMessageDataEx **ppf;
        int x, y, w, h;
        for (c = blank_count, ppf = blank; c; c--) {
            pf = *ppf++;
            x = pf->x + base_x;
            y = pf->y + base_y;
            w = pf->w;
            h = pf->h;
            pcPrimRect(x, y, x + w, y + h, 1.0f, 1.0f, 1.0f, 1.0f, pf->rgba_u, pf->rgba_l);
        }
    }
    if (hline_count) {
        sfMessageDataEx *pf;
        sfMessageDataEx **ppf;
        int x, y, w, h;
        for (c = hline_count, ppf = hline; c; c--) {
            pf = *ppf++;
            x = pf->x + base_x;
            y = pf->y + base_y;
            w = pf->w;
            h = pf->h;
            pcPrimRect(x, y, x + w, y + h, 1.0f, 1.0f, 1.0f, 1.0f, pf->rgba_u, pf->rgba_l);
        }
    }
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 0, 0, 1.0f, 1.0f, 0, 0.0f, 1, PC_SPACE_PS2);
}

/* Draws the pictures: first those of the first texture, then those of the second. */
// XBOX 0x00156560 PC 0x005594c0
static void sfMessageDrawExternalCharacter(void)
{
    int x, y, w, h, u, v;
    int base_x, base_y;
    sfMessageDataExtc *pf;
    const sfMessageExternalCharacterData *pecd;
    unsigned int rgba_u, rgba_l;
    int c;

    if (!message_work.extc_count) return;
    c = message_work.extc_count;
    base_x = message_work.base_x;
    base_y = message_work.base_y;
    pcPrimClear();
    for (pf = message_work.extc_buff; c; c--, pf++) {
        pecd = &external_character_data[pf->extc_code];
        x = pf->x + base_x;
        y = pf->y + base_y;
        w = pf->w;
        h = pf->h;
        u = pecd->u;
        v = pecd->v;
        rgba_u = pf->rgba_u;
        rgba_l = pf->rgba_l;
        if (pecd->page == 0) {
            pcTexSet(message_work.extc_tex[0], 0);
            pcTexSetClut(message_work.extc_clut[0], 0, 0);
            if (pecd->shadow) {
                pcPrimRect(x + 1, y + 1, x + w + 1, y + h + 1, u, v, u + pecd->w, v + pecd->h, pf->rgba_u & 0xff000000, pf->rgba_l & 0xff000000);
            }
            pcPrimRect(x, y, x + w, y + h, u, v, u + pecd->w, v + pecd->h, rgba_u, rgba_l);
        }
    }
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 1, message_work.extc_tex[0], -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);
    pcPrimClear();
    for (c = message_work.extc_count, pf = message_work.extc_buff; c; c--, pf++) {
        pecd = &external_character_data[pf->extc_code];
        x = pf->x + base_x;
        y = pf->y + base_y;
        w = pf->w;
        h = pf->h;
        u = pecd->u;
        v = pecd->v;
        rgba_u = pf->rgba_u;
        rgba_l = pf->rgba_l;
        if (pecd->page == 1) {
            pcTexSet(message_work.extc_tex[1], 0);
            pcTexSetClut(message_work.extc_clut[1], 0, 0);
            if (pecd->shadow) {
                pcPrimRect(x + 1, y + 1, x + w + 1, y + h + 1, u, v, u + pecd->w, v + pecd->h, pf->rgba_u & 0xff000000, pf->rgba_l & 0xff000000);
            }
            pcPrimRect(x, y, x + w, y + h, u, v, u + pecd->w, v + pecd->h, rgba_u, rgba_l);
        }
    }
    pcPrimDraw(ALPHA_MIX, PRIM_RECT_TEX_GOURAUD, TEST_NONE, 1, message_work.extc_tex[1], -1.0f, -1.0f, 0, 0.0f, 1, PC_SPACE_640);
}

/* Draws the arrow that tells of another page. XBOX: it is 32 x 34 pixels; the PC's is 26 x 32. */
// XBOX 0x00156990 PC 0x00559910
static void sfMessageDrawSkipCharacter(void)
{
    if (!message_work.skip_chara_enable) return;
    sf2dSetTexData(&skip_quad, SF_2D_QUAD, message_work.skip_tex, 1, 0);
    sf2dSetClutData(&skip_quad, SF_2D_QUAD, message_work.skip_clut, 0);
    sf2dQuadSetXYWH(&skip_quad, message_work.skip_chara_x + message_work.base_x, message_work.skip_chara_y + message_work.base_y, 32.0f, 34.0f);
    sf2dQuadSetColor(&skip_quad, message_work.skip_chara_color_u, message_work.skip_chara_color_u, message_work.skip_chara_color_u, message_work.skip_chara_color_u);
    sf2dQuadSetUV(&skip_quad, 0, 0, 32, 34);
    sf2dSetAlpha(&skip_quad, SF_2D_QUAD, ALPHA_MIX_80);
    sf2dSetPrim(&skip_quad, SF_2D_QUAD, PRIM_BLEND);
    sf2dQuadRawXY(1);
    sf2dDraw(&skip_quad, SF_2D_QUAD);
    sf2dQuadRawXY(0);
}

/* Draws the glyphs. Each has a black shadow one pixel of the 512 x 448 picture lower and to the right (the PC: two of the screen's). XBOX: the
   list is drawn twice, with the first and then the second of its two palettes. */
// XBOX 0x00156a80 PC 0x00559a10
static void sfMessageDrawFont(void)
{
    float x, y, w, h, u, v, sx, sy, y2;
    int base_x, base_y;
    int datan;                                  /* 30 in double mode, else 20 */
    sfMessageData1 *pf;
    int c;
    unsigned int a, col_u, col_l;
    pcVertex p[4];

    if (!message_work.buff_count) return;
    base_x = message_work.base_x;
    base_y = message_work.base_y;
    datan = message_work.double_mode ? 30 : 20;
    pcPrimClear();
    for (c = 0, pf = message_work.font_buff; c < message_work.buff_count; pf++, c++) {
        x = pf->x + base_x;
        y = pf->y + base_y;
        w = pf->w;
        h = pf->h;
        u = pf->u;
        v = pf->v;
        sx = x + 1.0f * SCALE_X;
        sy = y + 1.0f * SCALE_Y;
        pcPrimRect(sx, sy, sx + w, sy + h, u, v, u + pf->tw, v + pf->th, pf->rgba_u & 0xff000000, pf->rgba_l & 0xff000000);
        if (datan > 20) {
            a = pf->rgba_u >> 24 & 0xff;
            col_u = (pf->rgba_u & 0xffffff) | (a >> 1 << 24);
            a = pf->rgba_l >> 24 & 0xff;
            col_l = (pf->rgba_l & 0xffffff) | (a >> 1 << 24);
            y2 = y + 0.5f * SCALE_Y;
            p[0].x = x;
            p[0].y = y2;
            p[0].z = 0.0f;
            p[0].u = u;
            p[0].v = v;
            p[0].col = col_u;
            p[1].x = x + w;
            p[1].y = y2;
            p[1].z = 0.0f;
            p[1].u = u + pf->tw;
            p[1].v = v;
            p[1].col = col_u;
            p[2].x = x;
            p[2].y = y2 + h;
            p[2].z = 0.0f;
            p[2].u = u;
            p[2].v = v + pf->th;
            p[2].col = col_l;
            p[3].x = x + w;
            p[3].y = y2 + h + 0.5 * 480.0 / 448.0;
            p[3].z = 0.0f;
            p[3].u = u + pf->tw;
            p[3].v = v + pf->th;
            p[3].col = col_l;
            pcPrimTriangle(&p[0], &p[1], &p[2]);
            pcPrimTriangle(&p[1], &p[3], &p[2]);
            pcPrimRect(x, y, x + w, y + h, u, v, u + pf->tw, v + pf->th, pf->rgba_u, pf->rgba_l);
        } else {
            pcPrimRect(x, y, x + w, y + h, u, v, u + pf->tw, v + pf->th, pf->rgba_u, pf->rgba_l);
        }
    }
    pcPrimDraw(ALPHA_MIX, MES_PRIM_FONT, MES_TEST_FONT, 0, (sgTexData *)message_work.tex, TEX_SIZE, TEX_SIZE, message_work.palette[0], 0.0f, 0, PC_SPACE_640);
    pcPrimDraw(ALPHA_MIX, MES_PRIM_FONT, MES_TEST_FONT, 0, (sgTexData *)message_work.tex, TEX_SIZE, TEX_SIZE, message_work.palette[1], 0.0f, 0, PC_SPACE_640);
}

/* Draws all lists. Boxes and the bar lie under the glyphs, pictures and the arrow above them. */
// XBOX 0x00156ea0 PC 0x00559da0
void sfMessageDraw(void)
{
    if (message_work.buff_count + message_work.extra_count + message_work.extc_count == 0) return;
    sfMessageDrawExtra();
    if (message_work.bar_rect.w && message_work.extra_chara_enable) {
        sfMessageDrawSelectBarBlur();
        sfMessageDrawSelectBar();
    }
    sfMessageDrawFont();
    sfMessageDrawExternalCharacter();
    if (message_work.extra_chara_enable) sfMessageDrawSkipCharacter();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
