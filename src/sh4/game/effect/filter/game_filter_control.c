/* sh4/game/effect/filter/game_filter_control.c: whoever wants a filter over the picture asks here, again in every frame; they are drawn at the
   end of the frame, in the order they were asked for. */
#include "game_filter.h"
#include "gamemain.h"

#define FILTER_DATA_MAX 4
typedef struct {
    GameFilterType type;                        /* 0 */
    int depth;                                  /* 4 */
} GameFilterData;

static int filter_data_num;
static __declspec(align(16)) GameFilterData filter_data[FILTER_DATA_MAX];

// PC 0x00432d50
void GameFilterControlClear(void)
{
    filter_data_num = 0;
}

/* 0: there are four already, or the game does not run */
// PC 0x00432d60
int GameFilterControlSet(GameFilterType type, int depth)
{
    if (filter_data_num >= FILTER_DATA_MAX) return 0;
    if (!gamew.game_in_action && gamew.game_mode != GAME_MODE_DEMO) return 0;
    filter_data[filter_data_num].type = type;
    filter_data[filter_data_num].depth = depth;
    filter_data_num++;
    return 1;
}

// PC 0x00432db0
void GameFilterControlDraw(void)
{
    int i;

    for (i = 0; i < filter_data_num; i++) {
        switch (filter_data[i].type) {
        case GAME_FILTER_TYPE_WHITEOUT:
            sfFilterFadeWhite(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_REDOUT:
            sfFilterFadeRed(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_BLOODEDGE:
            sfFilterBloodEdgeBL(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_BLUEEDGE:
            sfFilterColorEdgeBL(0, 0, 128, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_CONTRAST:
            sfFilterContrast(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_ILLUSTRATE:
            sfFilterIllustrate(96, 96, 96, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SHADE:
            sfFilterBlur(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SHADE_BL:
            sfFilterBlurBL(4, filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_GRAYSCALE:
            sfFilterGrayscale(filter_data[i].depth);
            break;
        case GAME_FILTER_TYPE_SEPIA:
            sfFilterSepia(filter_data[i].depth);
            break;
        }
    }
    GameFilterControlClear();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
