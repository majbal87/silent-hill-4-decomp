/* sh4/game/effect/filter/game_filter_control.c: whoever wants a filter over the picture asks here, again in every frame; they are drawn at the
   end of the frame, in the order they were asked for. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program, between the
                                           variables of water_mz39.c and of game_filter_noise.c: the files there that have them fill the sets
                                           the program has */
#include "game_filter.h"
#include "gamemain.h"
#include "ps2_sys.h"

#define FILTER_DATA_MAX 4
typedef struct {
    GameFilterType type;                        /* 0 */
    int depth;                                  /* 4 */
} GameFilterData;

static int filter_data_num;
static GameFilterData filter_data[FILTER_DATA_MAX];

// XBOX 0x0003a300 PC 0x00432d50
void GameFilterControlClear(void)
{
    filter_data_num = 0;
}

/* 0: there are four already, or the game does not run */
// XBOX 0x0003a310 PC 0x00432d60
int GameFilterControlSet(GameFilterType type, int depth)
{
    if (filter_data_num >= FILTER_DATA_MAX) return 0;
    if (!gamew.game_in_action && gamew.game_mode != GAME_MODE_DEMO) return 0;
    filter_data[filter_data_num].type = type;
    filter_data[filter_data_num].depth = depth;
    filter_data_num++;
    return 1;
}

/* XBOX: before each filter stands the PS2's wait for the graphics chip (sceGsSyncPath), which does nothing here; the PC source has dropped it. */
// XBOX 0x0003a360 PC 0x00432db0
void GameFilterControlDraw(void)
{
    int i;

    for (i = 0; i < filter_data_num; i++) {
        switch (filter_data[i].type) {
        case GAME_FILTER_TYPE_WHITEOUT:
            sceGsSyncPath(0, 0);
            sfFilterFadeWhite(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_REDOUT:
            sceGsSyncPath(0, 0);
            sfFilterFadeRed(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_BLOODEDGE:
            sceGsSyncPath(0, 0);
            sfFilterBloodEdgeBL(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_BLUEEDGE:
            sceGsSyncPath(0, 0);
            sfFilterColorEdgeBL(0, 0, 128, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_CONTRAST:
            sceGsSyncPath(0, 0);
            sfFilterContrast(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_ILLUSTRATE:
            sceGsSyncPath(0, 0);
            sfFilterIllustrate(96, 96, 96, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SHADE:
            sceGsSyncPath(0, 0);
            sfFilterBlur(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SHADE_BL:
            sceGsSyncPath(0, 0);
            sfFilterBlurBL(4, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_GRAYSCALE:
            sceGsSyncPath(0, 0);
            sfFilterGrayscale(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SEPIA:
            sceGsSyncPath(0, 0);
            sfFilterSepia(filter_data[i].depth);
            break;
        }
    }
    GameFilterControlClear();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
