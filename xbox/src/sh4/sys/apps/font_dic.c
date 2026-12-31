/* sh4/sys/apps/font_dic.c: turns an ordinary C string into the codes that sf_message.c prints. The game's own texts lie in its message files as
   finished codes; this is for what the program puts together itself: numbers, times, "Button Settings", "X:" and "Y:" (misc_option.c,
   misc_opt_screen.c, misc_result.c, save_main.c).

   dicSetStr is the way in: it gives back the finished text, ready for sfMessagePrint. A string is Shift JIS and may hold commands that begin with a
   backslash, for colors, places, pictures and so on (dicSetStrBuffer has the list). dicTransCode finds the code of a single Japanese character;
   the codes follow the order of the characters in Shift JIS, without the gaps. After the command \h the string is Latin instead (Windows' code
   page 1252), one byte to a letter, printed in the narrow letters that the game's texts have too. */
#include "sys_apps.h"
#include "sf_message.h"

/* ORDER: three tables that nothing uses, left over from an earlier way to print. That they belong to this file is a guess (docs/evidence.md). */
/* message_colors in sf_message.c begins with the same nine, but for the second and (only on the Xbox) the fourth */
static unsigned int old_message_colors[9] = {
    0x808080, 0x806060, 0x303080, 0x608060, 0x308080, 0x808030, 0x803080, 0x000000, 0x202020
};
/* Two packets for the PS2's graphics chip that send it a texture of 256 x 256 pixels and its color table of 8 x 1: a tag, the registers 0x50 to 0x53
   with the size, then the tag for the data. */
static unsigned int font_tex_packet[32] = {
    0x10000006, 0x00000000, 0x00000000, 0x00000000,
    0x00000004, 0x10000000, 0x0000000e, 0x00000000,
    0x00000000, 0x14040000, 0x00000050, 0x00000000,
    0x00000000, 0x00000000, 0x00000051, 0x00000000,
    0x00000100, 0x00000100, 0x00000052, 0x00000000,
    0x00000000, 0x00000000, 0x00000053, 0x00000000,
    0x00000800, 0x08000000, 0x00000000, 0x00000000,
    0x30000800, 0x00000000, 0x00000000, 0x00000800,
};
static unsigned int font_clut_packet[36] = {
    0x10000006, 0x00000000, 0x00000000, 0x00000000,
    0x00000004, 0x10000000, 0x0000000e, 0x00000000,
    0x00000000, 0x00010000, 0x00000050, 0x00000000,
    0x00000000, 0x00000000, 0x00000051, 0x00000000,
    0x00000008, 0x00000001, 0x00000052, 0x00000000,
    0x00000000, 0x00000000, 0x00000053, 0x00000000,
    0x00008002, 0x08000000, 0x00000000, 0x00000000,
    0x30000002, 0x00000000, 0x00000000, 0x00000002,
    0x70000000, 0x00000000, 0x00000000, 0x00000000,
};

/* The codes of the punctuation in ASCII, less 0xe0: the wide Japanese form of each. dicCodeAsc uses them. */
static const unsigned short num1[15] = { 0x08, 0x27, 0x52, 0x4e, 0x51, 0x53, 0x25, 0x28, 0x29, 0x54, 0x3a, 0x02, 0x3b, 0x03, 0x1d };   /* ! to / */
static const unsigned short num2[7] = { 0x05, 0x06, 0x41, 0x3f, 0x42, 0x07, 0x55 };       /* : to @ */
static const unsigned short num3[6] = { 0x2c, 0x4d, 0x2d, 0x0e, 0x10, 0x24 };             /* [ to ` */
static const unsigned short num4[4] = { 0x2e, 0x21, 0x2f, 0x1f };                         /* { to ~ */

static unsigned short buf_switch;           /* the next of the four to be filled */
static unsigned short str_buf[4][128];      /* the texts dicSetStr has made last. Nothing checks their length */

#define CODE_NONE 0x7fff                    /* there is no such character: nothing is printed */

/* ---------------------------------------------------------------- the codes of single characters
   dicCode81 to dicCode87 take the second byte of a Shift JIS character; the name tells the first. The numbers they add close the gaps that
   Shift JIS leaves between its characters. */

/* ASCII, as the wide characters that Japanese texts have for it: 'A' gets the same code as the wide A of dicCode82. */
// XBOX 0x00153360 PC 0x00555cd0
static unsigned short dicCodeAsc(unsigned char c)
{
    if (c == ' ') return 0;
    if (c < '0') return num1[c - '!'] + 0xe0;
    if (c < ':') return c + 0x142;
    if (c < 'A') return num2[c - ':'] + 0xe0;
    if (c < '[') return c + 0x13b;
    if (c < 'a') return num3[c - '['] + 0xe0;
    if (c < '{') return c + 0x135;
    return num4[c - '{'] + 0xe0;
}

// XBOX 0x001533e0 PC 0x00555d50
static unsigned short dicCode81(unsigned char c)
{
    if (c < 0x40 || c == 0x7f || (c >= 0xad && c <= 0xb7) || (c >= 0xc0 && c <= 0xc7) || (c >= 0xcf && c <= 0xd9) ||
        (c >= 0xe9 && c <= 0xef) || (c >= 0xf8 && c <= 0xfb) || c >= 0xfd) return CODE_NONE;
    if (c == 0x40) return MES_SPACE;        /* the wide space */
    if (c <= 0x7e) return c + 0x9f;
    if (c <= 0xac) return c + 0x9e;
    if (c <= 0xbf) return c + 0x93;
    if (c <= 0xce) return c + 0x8b;
    if (c <= 0xe8) return c + 0x80;
    if (c <= 0xf7) return c + 0x79;
    return 0x171;
}

// XBOX 0x00153480 PC 0x00555df0
static unsigned short dicCode82(unsigned char c)
{
    if (c < 0x4f || (c >= 0x59 && c <= 0x5f) || (c >= 0x7a && c <= 0x80) || (c >= 0x9b && c <= 0x9e) || c >= 0xf2) return CODE_NONE;
    if (c <= 0x58) return c + 0x123;
    if (c <= 0x79) return c + 0x11c;
    if (c <= 0x9a) return c + 0x115;
    return c + 0x111;
}

// XBOX 0x001534e0 PC 0x00555e50
static unsigned short dicCode83(unsigned char c)
{
    if (c < 0x40 || c == 0x7f || (c >= 0x97 && c <= 0x9e) || (c >= 0xb7 && c <= 0xbe) || c >= 0xd7) return CODE_NONE;
    if (c <= 0x7e) return c + 0x1c3;
    if (c <= 0x96) return c + 0x1c2;
    if (c <= 0xb6) return c + 0x1ba;
    return c + 0x1b2;
}

// XBOX 0x00153530 PC 0x00555ea0
static unsigned short dicCode84(unsigned char c)
{
    if (c < 0x40 || (c >= 0x61 && c <= 0x6f) || c == 0x7f || (c >= 0x92 && c <= 0x9e) || c >= 0xbf) return CODE_NONE;
    if (c <= 0x60) return c + 0x249;
    if (c <= 0x7e) return c + 0x23a;
    if (c <= 0x91) return c + 0x239;
    return c + 0x22c;
}

// XBOX 0x00153580 PC 0x00555ef0
static unsigned short dicCode87(unsigned char c)
{
    if (c < 0x40 || c == 0x5e || (c >= 0x76 && c <= 0x7d) || c == 0x7f || c >= 0x9d) return CODE_NONE;
    if (c <= 0x5d) return c + 0x2ab;
    if (c <= 0x75) return c + 0x2aa;
    if (c == 0x7e) return 0x320;
    return c + 0x2a1;
}

/* The Chinese characters: blocks of 188 to each first byte. Shift JIS never uses 0x7f as the second byte. */
#define KANJI(first, place) { if (cl > 0x7f) cl--; return cl + (ch - (first)) * 188 + (place); }

/* Returns the code of an ASCII character or of a Shift JIS character (first byte in the high half), or CODE_NONE. */
// XBOX 0x001535d0 PC 0x00555f40
unsigned short dicTransCode(unsigned short code)
{
    unsigned char ch = code >> 8;
    unsigned char cl = code;

    switch (ch) {
    case 0x00: return dicCodeAsc(cl);        /* an ASCII character */
    case 0x81: return dicCode81(cl);         /* punctuation and signs */
    case 0x82: return dicCode82(cl);         /* wide digits and Latin letters, hiragana */
    case 0x83: return dicCode83(cl);         /* katakana, Greek letters */
    case 0x84: return dicCode84(cl);         /* Cyrillic letters, lines for tables */
    case 0x87: return dicCode87(cl);         /* NEC's special characters: circled numbers and others */
    }
    if (cl < 0x40 || cl == 0x7f || cl > 0xfc) return CODE_NONE;
    if (code >= 0x889f && code <= 0x9872) KANJI(0x88, 0x2a0)
    if (code >= 0x989f && code <= 0x9ffc) KANJI(0x98, 0xe35)
    if (code >= 0xe040 && code <= 0xeaa4) KANJI(0xe0, 0x1415)

    /* rare characters, added to Shift JIS by NEC and by IBM: all of the first block are in the second too, and get the same codes */
    if (code >= 0xed40 && code <= 0xeeec) KANJI(0xed, 0x1bed)
    if (code >= 0xfa40 && code <= 0xfc4b) KANJI(0xfa, 0x1bd1)
    return CODE_NONE;
}

/* ---------------------------------------------------------------- whole strings */

/* the word after a page's MES_END (sf_message.h): what the page waits for, and in the low 12 bits how long, in 60ths of a second */
#define WAIT_KEY  0x1000                    /* until a button is pressed */
#define WAIT_TIME 0x2000                    /* + the time */
#define WAIT_BOTH 0x3000                    /* + the time: whichever comes first */

/* Reads a number. c is then the first character behind it, so the commands that end in a number go on without reading another one.
   XBOX: a function of its own, which the map had taken for sfStepRestore of sf_step.c; the PC has its steps in each of the nine places
   that read a number (GET_NUMBER; the Xbox program has seven calls of the function). The name is ours. */
#define IS_DIGIT(c) ((c) >= '0' && (c) <= '9')
// XBOX 0x00153320
static int dicGetNumber(unsigned char **ucp, unsigned char *c)
{
    int n;

    for (n = 0; (*c = *(*ucp)++) != 0 && IS_DIGIT(*c); ) n = n * 10 + *c - '0';
    return n;
}
#define GET_NUMBER(n) n = dicGetNumber(&ucp, &c)

/* Writes the codes of str into buffer: every page ends with MES_END and one word more (WAIT_...), the last one with MES_LAST in it. The commands:

       \h \!      Latin letters from here on             \z          Japanese again
       \n         new line                               \+n \-n     n pixels to the right, to the left
       \0 .. \99  color (sfMessageColor)                 \_n         a line of n pixels
       \@n        picture n (external_character_data)    \b          a filled box begins, ends
       \l \c \r   place of the text: MES_MAXLEFT, MES_CENTER, MES_MAXRIGHT
       \a \A      MES_MIDDLE, MES_MIDDLE_A               \v0 .. \v9  puts in another text (MES_VAR0)
       \[ \]      an answer begins, ends                 \s          new line and new answer
       \d         the answer that follows is chosen at first
       \q \Q      a question with yes and no; with \Q "no" is chosen at first
       \p         ends the page, \e the whole text. Behind either: k waits for a button, w<n> for a time, a<n> for both
       \\         a backslash; in Japanese a yen sign, as in Shift JIS          \#...#  a remark
       \|         nothing: it can part a number from a digit that follows

   Capitals do the same, except for \A and \Q; there is no \N. If the letter is none of these, it is printed and the backslash is left out.

   BUG (original), without effect here: the text was also to end at the escape character, it seems, which the developers wrote '\e'. The Xbox
   program compares the character with 0x5c65, a constant of the two characters backslash and e, which one byte never equals; so that branch is
   never taken. (In the PC program the constant is a plain e, and there every small e ends the text.) */
// XBOX 0x00153780 PC 0x005560f0
void dicSetStrBuffer(void *buffer, void *str)
{
    int code;
    int latin;
    int wf;
    unsigned char *ucp = str;
    unsigned short *spos;
    unsigned char c;
    int n;

    spos = buffer;
    if (!spos) return;
    if (!ucp) {
        *spos++ = MES_END;
        *spos++ = MES_LAST;
        return;
    }

    latin = 0;
    wf = 0;
    code = 0;
    c = *ucp++;
    while (c) {
        if (c == '\t' || c == '\r') {         /* left out */
        } else if (c == '\n') {
            *spos++ = MES_NEW_LINE;
        } else if (c == ' ') {
            if (!latin) *spos++ = MES_SPACE;
            else *spos++ = 0;
        } else if (c == '\\e') {            /* never true: see BUG above */
            c = *ucp++;
            if (c == 'k' || c == 'K') {
                wf = WAIT_KEY;
            } else if (c == 'w' || c == 'W') {
                GET_NUMBER(n);
                wf = WAIT_TIME + n;
            } else if (c == 'a' || c == 'A') {
                GET_NUMBER(n);
                wf = WAIT_BOTH + n;
            } else {
                wf = 0;
            }
            break;
        } else if (c <= ' ' || c == 0x7f) { /* left out */
        } else if (code) {                  /* the second byte of a Japanese character ... */
            code = (code << 8) + c;
            *spos++ = dicTransCode(code);
            code = 0;
        } else if (c >= 0x80) {
            if (!latin) code = c;           /* ... and the first */
            else *spos++ = 0x100 - c;       /* the Latin letters have their codes in reverse order */
        } else if (c != '\\') {
            if (!latin) *spos++ = dicCodeAsc(c);
            else if (c) *spos++ = 0x100 - c;
            else *spos++ = 0;
        } else {                            /* a command. `continue`: c is already the next character */
            c = *ucp++;
            if (c == 'n') {
                *spos++ = MES_NEW_LINE;
            } else if (c == '+') {
                GET_NUMBER(n);
                *spos++ = n - 0x300;        /* MES_FORWARD + n */
                continue;
            } else if (c == '-') {
                GET_NUMBER(n);
                *spos++ = n - 0x400;        /* MES_BACK + n */
                continue;
            } else if (c == 'l' || c == 'L') {
                *spos++ = MES_MAXLEFT;
            } else if (c == 'c' || c == 'C') {
                *spos++ = MES_CENTER;
            } else if (c == 'r' || c == 'R') {
                *spos++ = MES_MAXRIGHT;
            } else if (c == 'a') {
                *spos++ = MES_MIDDLE;
            } else if (c == 'A') {
                *spos++ = MES_MIDDLE_A;
            } else if (c == 'h' || c == 'H') {
                latin = 1;
            } else if (c == 'z' || c == 'Z') {
                latin = 0;
            } else if (IS_DIGIT(c)) {
                code = c - '0';
                c = *ucp++;
                if (IS_DIGIT(c)) {
                    code = code * 10 + c - '0';
                    *spos++ = code - 0x100;                 /* MES_COMMAND + n */
                    code = 0;
                } else {
                    *spos++ = code - 0x100;
                    code = 0;
                    continue;
                }
            } else if (c == 's' || c == 'S') {
                *spos++ = MES_NEW_ANSWER;
            } else if (c == '[') {
                *spos++ = MES_SELECT;
            } else if (c == ']') {
                *spos++ = MES_SELECT_END;
            } else if (c == 'd' || c == 'D') {
                *spos++ = MES_DEFAULT;
            } else if (c == 'b' || c == 'B') {
                *spos++ = MES_BLANK_BOX;
            } else if (c == 'v' || c == 'V') {
                c = *ucp++;
                if (IS_DIGIT(c)) {
                    *spos++ = MES_VAR0 + c - '0';
                } else {
                    *spos++ = MES_VAR0;
                    continue;
                }
            } else if (c == '@') {
                c = *ucp++;
                code = c - '0';
                c = *ucp++;
                if (IS_DIGIT(c)) {
                    code = code * 10 + c - '0';
                    *spos++ = code - 0x1000;                /* MES_EXTC + n */
                    code = 0;
                } else {
                    *spos++ = code - 0x1000;
                    code = 0;
                    continue;
                }
            } else if (c == '_') {
                GET_NUMBER(n);
                *spos++ = n - 0x200;        /* MES_LINE + n */
                continue;
            } else if (c == 'q') {
                *spos++ = MES_YESNO;
            } else if (c == 'Q') {
                *spos++ = MES_YESNO_NO;
            } else if (c == 'p' || c == 'P') {          /* without k, w or a the word is 0, and sf_message.c shows no further page */
                *spos++ = MES_END;
                c = *ucp++;
                if (c == 'k' || c == 'K') {
                    wf = WAIT_KEY;
                    c = *ucp++;
                } else if (c == 'w' || c == 'W') {
                    GET_NUMBER(n);
                    wf = WAIT_TIME + n;
                } else if (c == 'a' || c == 'A') {
                    GET_NUMBER(n);
                    wf = WAIT_BOTH + n;
                } else {
                    wf = 0;
                }
                *spos++ = wf;
                wf = 0;
                continue;
            } else if (c == 'e' || c == 'E') {
                c = *ucp++;
                if (c == 'k' || c == 'K') {
                    wf = WAIT_KEY;
                } else if (c == 'w' || c == 'W') {
                    GET_NUMBER(n);
                    wf = WAIT_TIME + n;
                } else if (c == 'a' || c == 'A') {
                    GET_NUMBER(n);
                    wf = WAIT_BOTH + n;
                } else {
                    wf = 0;
                }
                break;
            } else if (c == '!') {
                latin = 1;
            } else if (c == '\\') {
                if (!latin) *spos++ = 0x12d;
                else *spos++ = 0x100 - '\\';
            } else if (c == '#') {
                c = *ucp++;
                while (c != '#') c = *ucp++;
            } else if (c != '|') {
                continue;
            }
        }
        c = *ucp++;
    }
    wf |= MES_LAST;
    *spos++ = MES_END;
    *spos++ = wf;
}

/* Returns str as a text to print. It stays valid until the fourth call from now, which uses the same buffer again. */
// XBOX 0x00153cc0 PC 0x00556730
unsigned short *dicSetStr(void *str)
{
    unsigned short *spos = str_buf[buf_switch++];
    buf_switch %= 4;
    dicSetStrBuffer(spos, str);
    return spos;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
