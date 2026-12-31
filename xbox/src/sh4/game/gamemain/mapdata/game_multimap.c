/* sh4/game/gamemain/mapdata/game_multimap.c: maps drawn in addition to the scene's own map. In Henry's flat they show things that change. */
#define NO_PC_FLOATS                    /* XBOX: no set of the three numbers of sh4.h is left for this file in the Xbox program: multimap_all.c's
                                           table begins straight behind demo_param.c's variables (0x2e2918) */
#include "gamemain.h"
#include "sys_storage.h"

#define MULTIMAP_MAX 8
static sgEMModel emmap[MULTIMAP_MAX];
static MULTIMAP_TABLE tbl_scene[MULTIMAP_MAX];  /* the rows of the present scene */
static int tbl_num;

// XBOX 0x0010aeb0 PC 0x00509a10
static void set_scene_table(int stage, int scene)
{
    int i;
    int n = 0;
    int lf;
    MULTIMAP_TABLE *tbl;

    for (i = 0; game_multimap_tbl[i].mode != MULTIMAP_END; i++) {
        tbl = &game_multimap_tbl[i];
        if (tbl->stage != stage || tbl->scene != scene) continue;
        lf = 0;
        switch (tbl->flagmode) {
        default:
            if (EVENT_FLAG_CHECK(tbl->flag)) lf = 1;
            break;
        case MULTIMAP_FLAG_NOT_SET:
            if (!EVENT_FLAG_CHECK(tbl->flag)) lf = 1;
            break;
        }
        if (lf == 1 || tbl->mode != MULTIMAP_IF_FLAG) {
            memcpy(&tbl_scene[n], tbl, sizeof(MULTIMAP_TABLE));
            n++;
            if (n > MULTIMAP_MAX) break;        /* BUG (original): one too late, a ninth row would not fit. No scene has more than six */
        }
    }
    tbl_num = n;
}

// XBOX 0x0010af80 PC 0x00509ad0
void GameMultimapLoad(void)
{
    int i;
    set_scene_table(gamew.stage, GameStageIsAnotherWorld(gamew.stage) == 1 ? gamew.scene : gamew.real_scene);
    if (!tbl_num) return;
    for (i = 0; i < tbl_num; i++) sfFileLoad(tbl_scene[i].idtable.file);
}

// XBOX 0x0010afe0 PC 0x00509b30
void GameMultimapSet(void)
{
    int i;
    GAME_MAPDATA *idt;

    if (!tbl_num) return;
    for (i = 0; i < tbl_num; i++) {
        idt = &tbl_scene[i].idtable;
        sgEMModelConstruct(&emmap[i]);
        sgEMModelSetModelData(&emmap[i], sfFileArcGetAddress(idt->model));
        if (idt->emtex) sgEMModelSetTexture(&emmap[i], sfFileArcGetAddress(idt->emtex));
        else sgEMModelSetTexture(&emmap[i], 0);
        if (idt->global) sgEMModelSetGlobalTexture(&emmap[i], sfFileArcGetAddress(idt->global));
        else sgEMModelSetGlobalTexture(&emmap[i], 0);
    }
}

// XBOX 0x0010b080 PC 0x00509bd0
void GameMultimapDraw(void)
{
    int i;
    int lf;

    if (!GameCommonMapDrawStatus()) return;
    if (!tbl_num) return;
    for (i = 0; i < tbl_num; i++) {
        lf = 0;
        switch (tbl_scene[i].flagmode) {
        default:
            if (EVENT_FLAG_CHECK(tbl_scene[i].flag)) lf = 1;
            break;
        case MULTIMAP_FLAG_NOT_SET:
            if (!EVENT_FLAG_CHECK(tbl_scene[i].flag)) lf = 1;
            break;
        }
        if (lf) sgEMRenderDraw(&emmap[i]);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
