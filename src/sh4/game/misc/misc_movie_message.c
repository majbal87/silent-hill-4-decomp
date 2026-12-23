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

/* only the four endings have subtitles: films MOVIE_ENDING_ESCAPE, 2, to MOVIE_ENDING_SACRAMENTS, 5 */
MovieMessageData movie_message[54] = {
    { 2, 12, 0xd, 920, 970 }, { 2, 12, 0x8, 1740, 1800 }, { 2, 12, 0x0, 1880, 1975 }, { 2, 12, 0x1, 1980, 2025 }, { 2, 12, 0x2, 2030, 2070 },
    { 2, 12, 0x8, 4555, 4600 }, { 2, 12, 0x9, 5905, 6000 }, { 3, 12, 0xd, 980, 1025 }, { 3, 12, 0xb, 1770, 1830 }, { 3, 12, 0x0, 1900, 1973 },
    { 3, 12, 0x1, 1985, 2015 }, { 3, 12, 0x2, 2030, 2075 }, { 3, 12, 0xb, 4620, 4680 }, { 3, 12, 0xc, 5970, 6070 }, { 4, 12, 0xd, 900, 980 },
    { 4, 12, 0x0, 1670, 1770 }, { 4, 12, 0x1, 1780, 1830 }, { 4, 12, 0x2, 1835, 1875 }, { 4, 12, 0x12, 3335, 3386 }, { 4, 12, 0x13, 3387, 3420 },
    { 4, 12, 0x14, 3421, 3478 }, { 4, 12, 0x15, 3500, 3595 }, { 4, 12, 0x16, 3600, 3768 }, { 4, 12, 0x17, 3777, 3846 }, { 4, 12, 0x18, 3855, 3975 },
    { 4, 12, 0x19, 3980, 4125 }, { 4, 12, 0x1a, 4127, 4200 }, { 4, 12, 0x1b, 4210, 4400 }, { 4, 12, 0x1c, 4410, 4480 }, { 5, 12, 0xd, 819, 904 },
    { 5, 12, 0x1d, 3180, 3225 }, { 5, 12, 0x1e, 3245, 3288 }, { 5, 12, 0x1f, 3305, 3355 }, { 5, 12, 0x20, 3360, 3580 }, { 5, 12, 0x21, 3651, 3697 },
    { 5, 12, 0x22, 3720, 3778 }, { 5, 12, 0x23, 3778, 3820 }, { 5, 12, 0x24, 3830, 4000 }, { 5, 12, 0x25, 4001, 4024 }, { 5, 12, 0x26, 4025, 4115 },
    { 5, 12, 0x27, 4116, 4320 }, { 5, 12, 0x28, 4340, 4512 }, { 5, 12, 0x29, 4530, 4620 }, { 5, 12, 0x2a, 4650, 4800 }, { 5, 12, 0x2b, 4820, 4854 },
    { 5, 12, 0x2c, 4855, 4930 }, { 5, 12, 0x2d, 4940, 5070 }, { 5, 12, 0x2e, 5080, 5250 }, { 5, 12, 0x2f, 5260, 5335 }, { 5, 12, 0x30, 5336, 5490 },
    { 5, 12, 0x32, 5510, 5560 }, { 5, 12, 0x33, 5570, 5610 }, { 5, 12, 0x34, 5612, 5725 }, { 127, 0, 0x0, 0, 0 },
};

/* On the PC the film's loop (src/pc/movie.cpp) says which film and which frame of it. */
// PC 0x005211c0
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
