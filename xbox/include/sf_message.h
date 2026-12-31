/* sh4/sys/apps/sf_message.c: prints the game's texts: letters, buttons, lines, the bar behind a chosen answer. This is the lowest layer: which text is
   shown, how long, and what the player answers is the work of game_message.h.
   sfMessageSet... say how, sfMessagePrint puts a text into a list, sfMessageGet... tell about the last one, and sfMessageDraw draws the list.
   Positions are given for a screen of 512 x 448 pixels.
   Names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them. */
#ifndef SF_MESSAGE_H
#define SF_MESSAGE_H
#include "sg_texture.h"       /* sgTexArcGetTexture, sgTexArcGetClut */
#include "sys_apps.h"       /* sfListMan, the pcPrim... functions */

/* ---------------------------------------------------------------- what a text is made of
   A text is a row of 16-bit codes up to 0xffff; one more word follows it: how the message ends. Codes below 0x7fff are characters (below
   0xe0: Latin letters), the others are the commands below. After MES_BYTES the codes are packed: a Latin letter
   takes one byte, 0xe1 and more is the high byte of a code of two bytes, and 0xe0 announces a 16-bit code. */
#define MES_LATIN       0xe0            /* Latin letters are below this; their glyphs lie in the font in reverse order */
#define MES_CHARA_MAX   0x7fff
#define MES_BYTES       0x8000          /* packed codes follow */
#define MES_BYTES_ODD   0x8001          /* the same, after one byte of filling. Nothing makes it: sfMessageDataCopyTextOnly, which means to,
                                           writes the two bytes in the wrong order */
#define MES_EXTC        0xf000          /* + n: a picture in the text, mostly a button (external_character_data) */

#define MES_BACK        0xfc00          /* + n: n pixels to the left */
#define MES_FORWARD     0xfd00          /* + n: n pixels to the right */
#define MES_LINE        0xfe00          /* + n: a line of n pixels. No text has one, and it could not be seen (sfMessageSetHLine) */
#define MES_COMMAND     0xff00          /* + n: color n (sfMessageColor), or one of the following */
#define MES_COLOR_END   0xff64
#define MES_VAR0        0xffe0          /* .. 0xffe9: put in another text. Nothing sets these texts, so "undefined" would stand there, in Japanese */
#define MES_VAR9        0xffe9
#define MES_HALF_SPACE  0xffef
#define MES_MIDDLE_A    0xfff0          /* where the text stands, as in sfMessageAlignColumn and sfMessageAlignRow */
#define MES_MIDDLE      0xfff1
#define MES_BYTES_END   0xfff2          /* back to 16-bit codes */
#define MES_SELECT_END  0xfff3          /* lower right corner of an answer */
#define MES_SELECT      0xfff4          /* upper left corner of an answer */
#define MES_MAXRIGHT    0xfff5
#define MES_YESNO_NO    0xfff6          /* a question with yes and no under it; "no" is chosen at first */
#define MES_YESNO       0xfff7
#define MES_BLANK_BOX   0xfff8          /* begin and end of a filled box */
#define MES_DEFAULT     0xfff9          /* the answer that follows is chosen at first */
#define MES_NEW_ANSWER  0xfffa          /* new line, which begins an answer */
#define MES_CENTER      0xfffb
#define MES_MAXLEFT     0xfffc
#define MES_NEW_LINE    0xfffd
#define MES_SPACE       0xfffe
#define MES_END         0xffff

/* the word after a text: bits 0 to 11 how long it stays, bits 12 to 14 its type, bit 15: nothing follows */
#define MES_WAIT_MASK   0xfff
#define MES_TYPE(status) (((status) >> 12) & 7)
#define MES_LAST        0x8000

/* ---------------------------------------------------------------- how a text is printed */

typedef enum {
    SF_MES_FONT_TYPE_NORMAL, SF_MES_FONT_TYPE_SMALL, SF_MES_FONT_TYPE_HANGUL, SF_MES_FONT_TYPE_HANGUL_S, SF_MES_FONT_TYPE_MAX
} sfMessageFontType;
typedef enum {
    SF_MES_COLOR_WHITE, SF_MES_COLOR_BLUE, SF_MES_COLOR_RED, SF_MES_COLOR_GREEN, SF_MES_COLOR_YELLOW, SF_MES_COLOR_CYAN,
    SF_MES_COLOR_MAGENTA, SF_MES_COLOR_BLACK, SF_MES_COLOR_GRAY, SF_MES_COLOR_GRADATION, SF_MES_COLOR_SALMON, SF_MES_COLOR_DEFAULT = 0
} sfMessageColor;
typedef enum { SF_MES_TYPE_NORMAL, SF_MES_TYPE_KEY, SF_MES_TYPE_TIME, SF_MES_TYPE_BOTH, SF_MES_TYPE_SELECT, SF_MES_TYPE_YESNO } sfMessageType;
typedef enum { SF_MES_ALIGN_LEFT, SF_MES_ALIGN_CENTER, SF_MES_ALIGN_RIGHT, SF_MES_ALIGN_MAXLEFT, SF_MES_ALIGN_MAXRIGHT } sfMessageAlignRow;
typedef enum { SF_MES_ALIGN_TOP, SF_MES_ALIGN_MIDDLE, SF_MES_ALIGN_BOTTOM, SF_MES_ALIGN_MIDDLE_A } sfMessageAlignColumn;
typedef struct { short x, y, w, h; } sfMessageRect;
typedef struct { unsigned short maxnum; unsigned short offset[1]; } sfMessagePack;      /* offset: from the pack's start, in words */

/* ---------------------------------------------------------------- the functions */

void sfMessageWorkInit(void);
void sfMessageFontRelease(void);                                /* XBOX only: before a reset: gives the font texture and its palettes back. The name is ours */
void sfMessageSetFontDataID(unsigned int id, sfMessageFontType type);
void sfMessageSetExternalCharacterTextureID(unsigned int id);
void sfMessageSetSkipCharacterTextureID(unsigned int id);
void sfMessageBufferClear(void);
void sfMessageDefaultSetting(void);
void sfMessageSetFontType(sfMessageFontType type);
void sfMessageSetColor(sfMessageColor color);
void sfMessageSetColorDirect(unsigned int color);
void sfMessageSetColorDirect2(unsigned int color_upper, unsigned int color_lower);
void sfMessageSetAlpha(unsigned int alpha);
void sfMessageSetSelectColorAlpha(unsigned int alpha);
void sfMessageEnableDoubleMode(void);
void sfMessageDisableDoubleMode(void);
void sfMessageSetExtraCharaNumber(int set_num, int src_num);
void sfMessageSetSkipCharacterEnable(int enable);
void sfMessageSetSpace(float x, float y);                       /* the space between two letters and between two lines. XBOX: save_main.c uses it too */
void sfMessagePrint(unsigned short *mes, int pos_x, int pos_y);
void sfMessagePrintAlign(unsigned short *mes, int pos_x, int pos_y, sfMessageAlignRow align1, sfMessageAlignColumn align2);

/* returns how many lines the last text had; where each begins and how wide it is, in pixels of 640 x 480 */
int sfMessageGetLastLines(int **p_x, int **p_y, int **p_w);
void sfMessageSetSkipCharacterPosAtLastLine(void);
sfMessageType sfMessageGetLastType(void);
unsigned short *sfMessageGetNextAddress(void);                  /* the text's next page; 0: that was the last */
int sfMessageGetWait(void);                                     /* how long the page is to stay, in 1/60 seconds */
int sfMessageGetMaxWidth(void);
int sfMessageGetHeight(void);
int sfMessageGetLineHeight(void);
int sfMessageGetSelectMax(void);
int sfMessageGetDefaultSelect(void);
void sfMessageGetSelectRect(sfMessageRect *rect, int num);

void sfMessageSetFontTexture(void);
unsigned short *sfMessageAddressInPack(sfMessagePack *mespack, int num);    /* text num of a file of texts */

/* for message_backlog.c, which keeps copies of the texts shown last */
int sfMessageDataTextLength(unsigned short *mes);
void sfMessageDataCopyTextOnly(unsigned short *dst, unsigned short *src);   /* without the commands for place and answers */
int sfMessageDataLineNumber(unsigned short *mes);

void sfMessagePutSelectBarWithBlur(sfMessageRect *rect, int rect_num);
void sfMessageDraw(void);

/* ---------------------------------------------------------------- font_dic.c: makes a text of this kind of an ordinary string (Shift JIS). The next three calls leave it valid */

unsigned short *dicSetStr(void *str);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
