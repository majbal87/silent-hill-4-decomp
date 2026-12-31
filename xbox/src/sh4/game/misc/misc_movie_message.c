/* sh4/game/misc/misc_movie_message.c: the subtitles of the films. */
#include "game_misc.h"
#include "sf_message.h"
#include "game_message.h"

#define MOVIE_NONE 0x7f                         /* the end of the table */

typedef struct {
    unsigned int movie_id : 8;
    unsigned int stage : 6;                     /* the pack of texts, see MessageAddress */
    unsigned int message_id : 10;
    unsigned int start_frame : 16;              /* 30 a second */
    unsigned int end_frame : 16;
} MovieMessageData;

/* only the four endings have subtitles */
MovieMessageData movie_message[54] = {
    { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0xd, 920, 970 }, { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x8, 1740, 1800 },
    { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x0, 1880, 1975 }, { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x1, 1980, 2025 },
    { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x2, 2030, 2070 }, { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x8, 4555, 4600 },
    { MOVIE_ENDING_ESCAPE, MES_PACK_LAST, 0x9, 5845, 5940 },
    { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0xd, 980, 1025 }, { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0xb, 1770, 1830 },
    { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0x0, 1900, 1973 }, { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0x1, 1985, 2015 },
    { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0x2, 2030, 2075 }, { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0xb, 4620, 4680 },
    { MOVIE_ENDING_MOTHER, MES_PACK_LAST, 0xc, 5850, 6010 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0xd, 900, 980 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x0, 1670, 1770 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x1, 1780, 1830 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x2, 1835, 1875 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x12, 3335, 3386 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x13, 3387, 3420 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x14, 3421, 3478 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x15, 3500, 3595 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x16, 3600, 3768 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x17, 3777, 3846 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x18, 3855, 3975 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x19, 3980, 4125 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x1a, 4127, 4200 }, { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x1b, 4210, 4400 },
    { MOVIE_ENDING_EILEEN, MES_PACK_LAST, 0x1c, 4410, 4480 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0xd, 819, 904 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x1d, 3180, 3225 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x1e, 3245, 3288 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x1f, 3305, 3355 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x20, 3360, 3580 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x21, 3651, 3697 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x22, 3720, 3778 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x23, 3778, 3820 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x24, 3830, 4000 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x25, 4001, 4024 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x26, 4025, 4115 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x27, 4116, 4320 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x28, 4340, 4512 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x29, 4530, 4620 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2a, 4650, 4800 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2b, 4820, 4854 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2c, 4855, 4930 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2d, 4940, 5070 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2e, 5080, 5250 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x2f, 5260, 5335 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x30, 5336, 5490 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x32, 5510, 5560 },
    { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x33, 5570, 5610 }, { MOVIE_ENDING_SACRAMENTS, MES_PACK_LAST, 0x34, 5612, 5725 },
    { MOVIE_NONE, 0, 0x0, 0, 0 },
};

/* The film's loop (src/pc/movie.cpp) says which film and which frame of it. */
// XBOX 0x001228c0 PC 0x005211c0
void MovieMessage(int movie_id, unsigned int now_frame)
{
    static unsigned int old_frame;
    int i;

    if (!miscOptionGetPtr()->subtitles) return;
    sfMessageEnableDoubleMode();
    sfMessageBufferClear();
    for (i = 0; movie_message[i].movie_id != MOVIE_NONE; i++) {
        if (movie_message[i].movie_id != movie_id) continue;
        if (now_frame >= movie_message[i].start_frame && old_frame < movie_message[i].start_frame) {
            MessageDemoSubtitlesPut(movie_message[i].stage, movie_message[i].message_id);
            break;
        }
        if (now_frame >= movie_message[i].end_frame && old_frame < movie_message[i].end_frame) MessageClear();
    }
    old_frame = now_frame;
    MessageHandle();
    sfMessageSetFontTexture();
    sfMessageDraw();
    sfMessageDisableDoubleMode();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
