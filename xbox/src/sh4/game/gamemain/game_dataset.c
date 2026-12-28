/* sh4/game/gamemain/game_dataset.c: the data files that belong to each scene besides its map: the ways that enemies, ghosts and Eileen take, the
   lights and the fog. For each of the three: tables of file numbers (see sys_storage.h), one row for each scene from 0, 0: none; then the functions
   that hand the files over. They are called when a scene is set up (GameCommonSceneSet, GameAnotherWorldSceneSet); those for lights and fog also
   later, to put the scene's own back: the lights after most demos, the fog after most looks through a peephole.
   In the names: rl the flat, sb subway, fr forest, mz water prison, bd building, ie apartments, hs hospital, cm apartments of the past, st spiral
   stairs, ls last stage, gt the tunnel, dmy a stage without any. */
#include "gamemain.h"
#include "sg_light.h"
#include "sys_storage.h"

#define TBL(t) { t, sizeof(t) / sizeof(t[0]) }

/* ---------------------------------------------------------------- paths

   Four sets of points, which sf_pathfind.c knows by the developers' colors: red, the way inside a scene; blue, the way from scene to scene; green,
   where ghosts come out; yellow, where they could appear inside a room. No scene has yellow points. */

typedef struct {
    unsigned int detail_path;                   /* 00 red */
    unsigned int stage_path;                    /* 04 blue; always 0 and not used: Get..BluePath choose the file */
    unsigned int ghost_point;                   /* 08 green */
    unsigned int warp_point;                    /* 0c yellow; always 0 */
} PathSet;
typedef struct { const PathSet *tbl; int num; } StagePathTbl;
typedef struct { const unsigned int *tbl; int num; } StageFileTbl;

static const PathSet dmy_path_tbl[1] = { { 0, 0, 0, 0 } };
static const PathSet sb_path_tbl[26] = {               /* subway */
    { 0, 0, 0, 0 },
    { 0xf000f073, 0, 0xf027f073, 0 },
    { 0xf001f073, 0, 0xf028f073, 0 },
    { 0xf002f073, 0, 0xf029f073, 0 },
    { 0xf003f073, 0, 0xf02af073, 0 },
    { 0xf004f073, 0, 0xf02bf073, 0 },
    { 0, 0, 0, 0 },
    { 0xf005f073, 0, 0xf02cf073, 0 },
    { 0xf006f073, 0, 0xf02df073, 0 },
    { 0xf007f073, 0, 0xf02ef073, 0 },
    { 0xf008f073, 0, 0xf02ff073, 0 },
    { 0xf009f073, 0, 0xf030f073, 0 },
    { 0xf00af073, 0, 0xf031f073, 0 },
    { 0xf00bf073, 0, 0xf032f073, 0 },
    { 0xf00cf073, 0, 0xf033f073, 0 },
    { 0xf00df073, 0, 0xf034f073, 0 },
    { 0xf00ef073, 0, 0xf035f073, 0 },
    { 0xf00ff073, 0, 0xf036f073, 0 },
    { 0xf010f073, 0, 0xf037f073, 0 },
    { 0xf011f073, 0, 0xf038f073, 0 },
    { 0xf012f073, 0, 0xf039f073, 0 },
    { 0xf013f073, 0, 0xf03af073, 0 },
    { 0xf014f073, 0, 0xf03bf073, 0 },
    { 0xf015f073, 0, 0xf03cf073, 0 },
    { 0, 0, 0, 0 },
    { 0xf016f073, 0, 0xf03df073, 0 },
};
static const unsigned int sb_blue_path[5] = { 0xf017f073, 0xf018f073, 0xf019f073, 0xf01af073, 0xf01bf073 };
static const PathSet fr_path_tbl[24] = {               /* forest */
    { 0, 0, 0, 0 },
    { 0xf000f0ad, 0, 0xf018f0ad, 0 },
    { 0xf001f0ad, 0, 0xf019f0ad, 0 },
    { 0xf002f0ad, 0, 0xf01af0ad, 0 },
    { 0xf003f0ad, 0, 0xf01bf0ad, 0 },
    { 0xf004f0ad, 0, 0xf01cf0ad, 0 },
    { 0xf005f0ad, 0, 0xf01df0ad, 0 },
    { 0xf006f0ad, 0, 0xf01ef0ad, 0 },
    { 0xf007f0ad, 0, 0xf01ff0ad, 0 },
    { 0xf008f0ad, 0, 0xf020f0ad, 0 },
    { 0xf009f0ad, 0, 0xf021f0ad, 0 },
    { 0xf00af0ad, 0, 0xf022f0ad, 0 },
    { 0xf00bf0ad, 0, 0xf023f0ad, 0 },
    { 0xf00cf0ad, 0, 0xf024f0ad, 0 },
    { 0xf00df0ad, 0, 0xf025f0ad, 0 },
    { 0xf00ef0ad, 0, 0xf026f0ad, 0 },
    { 0xf00ff0ad, 0, 0xf027f0ad, 0 },
    { 0xf010f0ad, 0, 0xf028f0ad, 0 },
    { 0xf011f0ad, 0, 0xf029f0ad, 0 },
    { 0xf012f0ad, 0, 0xf02af0ad, 0 },
    { 0xf013f0ad, 0, 0xf02bf0ad, 0 },
    { 0, 0, 0, 0 },
    { 0xf014f0ad, 0, 0xf02cf0ad, 0 },
    { 0xf015f0ad, 0, 0xf02df0ad, 0 },
};
static const unsigned int fr_blue_path[2] = { 0xf016f0ad, 0xf017f0ad };
static const PathSet mz_path_tbl[44] = {               /* water prison */
    { 0, 0, 0, 0 },
    { 0xf000f1a1, 0, 0xf02ff1a1, 0 },
    { 0xf001f1a1, 0, 0xf030f1a1, 0 },
    { 0xf002f1a1, 0, 0xf031f1a1, 0 },
    { 0xf003f1a1, 0, 0xf032f1a1, 0 },
    { 0xf004f1a1, 0, 0xf033f1a1, 0 },
    { 0xf005f1a1, 0, 0xf034f1a1, 0 },
    { 0xf006f1a1, 0, 0xf035f1a1, 0 },
    { 0xf007f1a1, 0, 0xf036f1a1, 0 },
    { 0xf008f1a1, 0, 0xf037f1a1, 0 },
    { 0xf009f1a1, 0, 0xf038f1a1, 0 },
    { 0xf00af1a1, 0, 0xf039f1a1, 0 },
    { 0xf00bf1a1, 0, 0xf03af1a1, 0 },
    { 0xf00cf1a1, 0, 0xf03bf1a1, 0 },
    { 0xf00df1a1, 0, 0xf03cf1a1, 0 },
    { 0xf00ef1a1, 0, 0xf03df1a1, 0 },
    { 0xf00ff1a1, 0, 0xf03ef1a1, 0 },
    { 0xf010f1a1, 0, 0xf03ff1a1, 0 },
    { 0xf011f1a1, 0, 0xf040f1a1, 0 },
    { 0xf012f1a1, 0, 0xf041f1a1, 0 },
    { 0xf013f1a1, 0, 0xf042f1a1, 0 },
    { 0xf014f1a1, 0, 0xf043f1a1, 0 },
    { 0xf015f1a1, 0, 0xf044f1a1, 0 },
    { 0xf016f1a1, 0, 0xf045f1a1, 0 },
    { 0xf017f1a1, 0, 0xf046f1a1, 0 },
    { 0xf018f1a1, 0, 0xf047f1a1, 0 },
    { 0xf019f1a1, 0, 0xf048f1a1, 0 },
    { 0xf01af1a1, 0, 0xf049f1a1, 0 },
    { 0xf01bf1a1, 0, 0xf04af1a1, 0 },
    { 0xf01cf1a1, 0, 0xf04bf1a1, 0 },
    { 0xf01df1a1, 0, 0xf04cf1a1, 0 },
    { 0xf01ef1a1, 0, 0xf04df1a1, 0 },
    { 0xf01ff1a1, 0, 0xf04ef1a1, 0 },
    { 0xf020f1a1, 0, 0xf04ff1a1, 0 },
    { 0xf021f1a1, 0, 0xf050f1a1, 0 },
    { 0xf022f1a1, 0, 0xf051f1a1, 0 },
    { 0xf023f1a1, 0, 0xf052f1a1, 0 },
    { 0xf024f1a1, 0, 0xf053f1a1, 0 },
    { 0xf025f1a1, 0, 0xf054f1a1, 0 },
    { 0xf026f1a1, 0, 0xf055f1a1, 0 },
    { 0xf027f1a1, 0, 0xf056f1a1, 0 },
    { 0xf028f1a1, 0, 0xf057f1a1, 0 },
    { 0xf029f1a1, 0, 0xf058f1a1, 0 },
    { 0xf02af1a1, 0, 0xf059f1a1, 0 },
};
static const PathSet bd_path_tbl[29] = {               /* building */
    { 0, 0, 0, 0 },
    { 0xf000f110, 0, 0xf01ff110, 0 },
    { 0xf001f110, 0, 0xf020f110, 0 },
    { 0xf002f110, 0, 0xf021f110, 0 },
    { 0xf003f110, 0, 0xf022f110, 0 },
    { 0xf004f110, 0, 0xf023f110, 0 },
    { 0xf005f110, 0, 0xf024f110, 0 },
    { 0xf006f110, 0, 0xf025f110, 0 },
    { 0xf007f110, 0, 0xf026f110, 0 },
    { 0xf008f110, 0, 0xf027f110, 0 },
    { 0xf009f110, 0, 0xf028f110, 0 },
    { 0xf00af110, 0, 0xf029f110, 0 },
    { 0xf00bf110, 0, 0xf02af110, 0 },
    { 0xf00cf110, 0, 0xf02bf110, 0 },
    { 0xf00df110, 0, 0xf02cf110, 0 },
    { 0xf00ef110, 0, 0xf02df110, 0 },
    { 0xf00ff110, 0, 0xf02ef110, 0 },
    { 0xf010f110, 0, 0xf02ff110, 0 },
    { 0xf011f110, 0, 0xf030f110, 0 },
    { 0xf012f110, 0, 0xf031f110, 0 },
    { 0xf013f110, 0, 0xf032f110, 0 },
    { 0xf014f110, 0, 0xf033f110, 0 },
    { 0xf015f110, 0, 0xf034f110, 0 },
    { 0xf016f110, 0, 0xf035f110, 0 },
    { 0xf017f110, 0, 0xf036f110, 0 },
    { 0xf018f110, 0, 0xf037f110, 0 },
    { 0xf019f110, 0, 0xf038f110, 0 },
    { 0xf01af110, 0, 0xf039f110, 0 },
    { 0xf01bf110, 0, 0xf03af110, 0 },
};
static const unsigned int bd_blue_path[3] = { 0xf01cf110, 0xf01df110, 0xf01ef110 };
static const PathSet ie_path_tbl[25] = {               /* apartment house */
    { 0, 0, 0, 0 },
    { 0xf000f16e, 0, 0xf01af16e, 0 },
    { 0xf001f16e, 0, 0xf01bf16e, 0 },
    { 0xf002f16e, 0, 0xf01cf16e, 0 },
    { 0xf003f16e, 0, 0xf01df16e, 0 },
    { 0xf004f16e, 0, 0xf01ef16e, 0 },
    { 0xf005f16e, 0, 0xf01ff16e, 0 },
    { 0xf006f16e, 0, 0xf020f16e, 0 },
    { 0xf007f16e, 0, 0xf021f16e, 0 },
    { 0xf008f16e, 0, 0xf022f16e, 0 },
    { 0xf009f16e, 0, 0xf023f16e, 0 },
    { 0xf00af16e, 0, 0xf024f16e, 0 },
    { 0xf00bf16e, 0, 0xf025f16e, 0 },
    { 0xf00cf16e, 0, 0xf026f16e, 0 },
    { 0xf00df16e, 0, 0xf027f16e, 0 },
    { 0xf00ef16e, 0, 0xf028f16e, 0 },
    { 0xf00ff16e, 0, 0xf029f16e, 0 },
    { 0xf010f16e, 0, 0xf02af16e, 0 },
    { 0xf011f16e, 0, 0xf02bf16e, 0 },
    { 0xf012f16e, 0, 0xf02cf16e, 0 },
    { 0xf013f16e, 0, 0xf02df16e, 0 },
    { 0, 0, 0, 0 },
    { 0xf014f16e, 0, 0xf02ef16e, 0 },
    { 0xf015f16e, 0, 0xf02ff16e, 0 },
    { 0xf016f16e, 0, 0xf030f16e, 0 },
};
static const PathSet hs_path_tbl[35] = {               /* hospital */
    { 0, 0, 0, 0 },
    { 0xf000f145, 0, 0xf024f145, 0 },
    { 0xf001f145, 0, 0xf025f145, 0 },
    { 0xf002f145, 0, 0xf026f145, 0 },
    { 0xf003f145, 0, 0xf027f145, 0 },
    { 0xf004f145, 0, 0xf028f145, 0 },
    { 0xf005f145, 0, 0xf029f145, 0 },
    { 0xf006f145, 0, 0xf02af145, 0 },
    { 0xf007f145, 0, 0xf02bf145, 0 },
    { 0xf008f145, 0, 0xf02cf145, 0 },
    { 0xf009f145, 0, 0xf02df145, 0 },
    { 0xf00af145, 0, 0xf02ef145, 0 },
    { 0xf00bf145, 0, 0xf02ff145, 0 },
    { 0xf00cf145, 0, 0xf030f145, 0 },
    { 0xf00df145, 0, 0xf031f145, 0 },
    { 0xf00ef145, 0, 0xf032f145, 0 },
    { 0xf00ff145, 0, 0xf033f145, 0 },
    { 0xf010f145, 0, 0xf034f145, 0 },
    { 0xf011f145, 0, 0xf035f145, 0 },
    { 0xf012f145, 0, 0xf036f145, 0 },
    { 0xf013f145, 0, 0xf037f145, 0 },
    { 0xf014f145, 0, 0xf038f145, 0 },
    { 0xf015f145, 0, 0xf039f145, 0 },
    { 0xf016f145, 0, 0xf03af145, 0 },
    { 0xf017f145, 0, 0xf03bf145, 0 },
    { 0xf018f145, 0, 0xf03cf145, 0 },
    { 0xf019f145, 0, 0xf03df145, 0 },
    { 0xf01af145, 0, 0xf03ef145, 0 },
    { 0xf01bf145, 0, 0xf03ff145, 0 },
    { 0xf01cf145, 0, 0xf040f145, 0 },
    { 0xf01df145, 0, 0xf041f145, 0 },
    { 0xf01ef145, 0, 0xf042f145, 0 },
    { 0xf01ff145, 0, 0xf043f145, 0 },
    { 0xf020f145, 0, 0xf044f145, 0 },
    { 0xf021f145, 0, 0xf045f145, 0 },
};
static const PathSet cm_path_tbl[26] = {               /* past home */
    { 0, 0, 0, 0 },
    { 0xf000f0e6, 0, 0xf019f0e6, 0 },
    { 0xf001f0e6, 0, 0xf01af0e6, 0 },
    { 0xf002f0e6, 0, 0xf01bf0e6, 0 },
    { 0xf003f0e6, 0, 0xf01cf0e6, 0 },
    { 0xf004f0e6, 0, 0xf01df0e6, 0 },
    { 0xf005f0e6, 0, 0xf01ef0e6, 0 },
    { 0xf006f0e6, 0, 0xf01ff0e6, 0 },
    { 0xf007f0e6, 0, 0xf020f0e6, 0 },
    { 0xf008f0e6, 0, 0xf021f0e6, 0 },
    { 0xf009f0e6, 0, 0xf022f0e6, 0 },
    { 0xf00af0e6, 0, 0xf023f0e6, 0 },
    { 0xf00bf0e6, 0, 0xf024f0e6, 0 },
    { 0xf00cf0e6, 0, 0xf025f0e6, 0 },
    { 0xf00df0e6, 0, 0xf026f0e6, 0 },
    { 0xf00ef0e6, 0, 0xf027f0e6, 0 },
    { 0xf00ff0e6, 0, 0xf028f0e6, 0 },
    { 0xf010f0e6, 0, 0xf029f0e6, 0 },
    { 0xf011f0e6, 0, 0xf02af0e6, 0 },
    { 0xf012f0e6, 0, 0xf02bf0e6, 0 },
    { 0xf013f0e6, 0, 0xf02cf0e6, 0 },
    { 0xf014f0e6, 0, 0xf02df0e6, 0 },
    { 0, 0, 0, 0 },
    { 0xf015f0e6, 0, 0xf02ef0e6, 0 },
    { 0xf016f0e6, 0, 0xf02ff0e6, 0 },
    { 0xf017f0e6, 0, 0xf030f0e6, 0 },
};
static const unsigned int cm_blue_path[1] = { 0xf018f0e6 };
static const PathSet st_path_tbl[8] = {               /* spiral stairs */
    { 0, 0, 0, 0 },
    { 0xf000f1db, 0, 0, 0 },
    { 0xf001f1db, 0, 0, 0 },
    { 0xf002f1db, 0, 0, 0 },
    { 0xf003f1db, 0, 0, 0 },
    { 0xf004f1db, 0, 0, 0 },
    { 0xf005f1db, 0, 0, 0 },
    { 0xf006f1db, 0, 0, 0 },
};
static const PathSet ls_path_tbl[3] = {               /* last stage */
    { 0, 0, 0, 0 },
    { 0xf000f194, 0, 0, 0 },
    { 0xf001f194, 0, 0, 0 },
};
static const StagePathTbl stage_path_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_path_tbl),
    TBL(dmy_path_tbl),
    TBL(sb_path_tbl),
    TBL(fr_path_tbl),
    TBL(mz_path_tbl),
    TBL(bd_path_tbl),
    TBL(ie_path_tbl),
    TBL(hs_path_tbl),
    TBL(cm_path_tbl),
    TBL(ls_path_tbl),
    TBL(dmy_path_tbl),
    TBL(st_path_tbl),
    TBL(dmy_path_tbl),
    TBL(dmy_path_tbl),
};

static const PathSet *GameDataGetPathSet(int stage, int scene)
{
    const PathSet *rtv = 0;
    const StagePathTbl *ps;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_path_tbl) / sizeof(stage_path_tbl[0])) {
        ps = &stage_path_tbl[stage];
        if (scene >= 0 && scene < ps->num) rtv = &ps->tbl[scene];
    }
    return rtv;
}

/* The way from scene to scene. In the subway it changes with the story, because other doors are open then (the same flags stand in doorfunc_sb.c):
   the first flag that is set counts. In the forest, the building and the apartments of the past only the pairs of scenes named below
   have one: a door joins the two of each pair (scene_door_*.c). The other stages have none. */
// XBOX 0x000f3ae0 PC 0x004f0d60
static void *GetSbBluePath(int scene)
{
    void *adr = 0;
    int index = -1;
    int i;

    static struct { unsigned int flag; int index; } tbl[5] = {
        { EVENT_SB_TRAIN_MOVED, 4 },            /* scene 14 has become 22 */
        { EVENT_LATTER_HALF, 3 },
        { EVENT_SB13_REACHED, 2 },
        { EVENT_SB15_BUTTON_PRESSED, 1 },
        { 0, 0 }
    };
    for (i = 0; i < sizeof(tbl) / sizeof(tbl[0]); i++) {
        if (tbl[i].flag == 0) {
            index = tbl[i].index;
            break;
        } else if (EVENT_FLAG_CHECK(tbl[i].flag)) {
            index = tbl[i].index;
            break;
        }
    }
    if (index > -1) adr = sfFileArcGetAddress(sb_blue_path[index]);
    return adr;
}

// XBOX 0x000f3b40 PC 0x004f0dc0
static void *GetFrBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 11:
    case 16:
        index = 0;
        break;
    case 22:
    case SCENE_FR23_BURNT_HOUSE:
        index = 1;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(fr_blue_path[index]);
    return adr;
}

// XBOX 0x000f3ba0 PC 0x004f0e20
static void *GetBdBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 1:
    case SCENE_BD18_ARRIVAL:
        index = 0;
        break;
    case 2:
    case SCENE_BD03_SCRATCH:
        index = 1;
        break;
    case 4:
    case 5:
        index = 2;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(bd_blue_path[index]);
    return adr;
}

static void *GetCmBluePath(int scene)
{
    void *adr = 0;
    int index = -1;

    switch (scene) {
    case 3:
    case 12:
        index = 0;
        break;
    }
    if (index >= 0) adr = sfFileArcGetAddress(cm_blue_path[index]);
    return adr;
}

/* Only the stages of "another world" have ways: the flat and the tunnel never call this. */
// XBOX 0x000f3c20 PC 0x004f0ea0
void GameDataSetPathData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    const PathSet *data;
    void *adr;

    sfPathClear();
    if (stage == GAME_STAGE_3LDK) scene = gamew.real_scene;     /* never */
    data = GameDataGetPathSet(stage, scene);
    if (data) {
        if (data->detail_path) {
            adr = sfFileArcGetAddress(data->detail_path);
            if (adr) sfPathRedDataSet(adr);
        }
        switch (stage) {
        case GAME_STAGE_SUBWAY: adr = GetSbBluePath(scene); break;
        case GAME_STAGE_FOREST: adr = GetFrBluePath(scene); break;
        case GAME_STAGE_BUILDING: adr = GetBdBluePath(scene); break;
        case GAME_STAGE_PAST_HOME: adr = GetCmBluePath(scene); break;
        default: adr = 0; break;
        }
        if (adr) sfPathBlueDataSet(adr);
        if (data->ghost_point) {
            adr = sfFileArcGetAddress(data->ghost_point);
            if (adr) sfPathGreenDataSet(adr);
        }
        if (data->warp_point) {
            adr = sfFileArcGetAddress(data->warp_point);
            if (adr) sfPathYellowDataSet(adr);
        }
    }
}

/* ---------------------------------------------------------------- lights */

static const unsigned int dmy_light_tbl[1] = { 0 };
static const unsigned int rl_light_tbl[31] = {
    0, 0xf003f022, 0xf003f023, 0xf003f024, 0xf003f025, 0xf003f026, 0, 0, 0xf003f029, 0xf003f02a,
    0xf003f02b, 0xf003f02c, 0xf003f02d, 0, 0, 0xf003f030, 0xf006f031, 0xf003f032, 0xf003f033, 0,
    0xf003f035, 0xf003f037, 0xf003f038, 0xf003f039, 0xf003f03a, 0xf003f03b, 0xf003f03c, 0xf003f03d, 0xf003f03e, 0xf003f03f,
    0xf004f036,
};
static const unsigned int sb_light_tbl[26] = {
    0, 0xf003f075, 0xf003f076, 0xf003f077, 0xf003f078, 0xf003f079, 0, 0xf003f07b, 0xf003f07c, 0xf003f07d,
    0xf003f07e, 0xf003f07f, 0xf003f080, 0xf003f081, 0xf003f082, 0xf003f083, 0xf003f084, 0xf003f085, 0xf003f086, 0xf003f087,
    0xf003f088, 0xf003f089, 0xf003f08a, 0xf003f08b, 0xf003f08c, 0xf003f08d,
};
static const unsigned int fr_light_tbl[24] = {
    0, 0xf003f0c5, 0xf003f0c6, 0xf003f0c7, 0xf003f0c8, 0xf003f0c9, 0xf003f0ca, 0xf003f0cb, 0xf003f0cc, 0xf003f0cd,
    0xf003f0ce, 0xf003f0cf, 0xf003f0d0, 0xf003f0d1, 0xf003f0d2, 0xf003f0d3, 0xf003f0d4, 0xf003f0d5, 0xf003f0d6, 0xf003f0d7,
    0xf003f0d8, 0xf003f0d9, 0xf003f0da, 0xf003f0db,
};
static const unsigned int mz_light_tbl[44] = {
    0, 0xf003f1a3, 0xf005f1a4, 0xf003f1a5, 0xf005f1a6, 0xf005f1a7, 0xf005f1a8, 0xf005f1a9, 0xf005f1aa, 0xf005f1ab,
    0xf005f1ac, 0xf003f1ad, 0xf005f1ae, 0xf003f1af, 0xf005f1b0, 0xf005f1b1, 0xf005f1b2, 0xf005f1b3, 0xf005f1b4, 0xf005f1b5,
    0xf005f1b6, 0xf003f1b7, 0xf005f1b8, 0xf003f1b9, 0xf005f1ba, 0xf005f1bb, 0xf005f1bc, 0xf005f1bd, 0xf005f1be, 0xf005f1bf,
    0xf005f1c0, 0xf003f1c1, 0xf003f1c2, 0xf003f1c3, 0xf003f1c4, 0xf003f1c5, 0xf005f1c6, 0xf005f1c7, 0xf005f1c8, 0xf003f1c9,
    0xf003f1ca, 0xf003f1cb, 0xf003f1cc, 0xf003f1cd,
};
/* the same for a cell while the light of the tower falls into it (GameWaterIsBright) */
static const unsigned int mz_bright_light_tbl[44] = {
    0, 0xf003f1a3, 0xf004f1a4, 0xf003f1a5, 0xf004f1a6, 0xf004f1a7, 0xf004f1a8, 0xf004f1a9, 0xf004f1aa, 0xf004f1ab,
    0xf004f1ac, 0xf003f1ad, 0xf004f1ae, 0xf003f1af, 0xf004f1b0, 0xf004f1b1, 0xf004f1b2, 0xf004f1b3, 0xf004f1b4, 0xf004f1b5,
    0xf004f1b6, 0xf003f1b7, 0xf004f1b8, 0xf003f1b9, 0xf004f1ba, 0xf004f1bb, 0xf004f1bc, 0xf004f1bd, 0xf004f1be, 0xf004f1bf,
    0xf004f1c0, 0xf003f1c1, 0xf003f1c2, 0xf003f1c3, 0xf003f1c4, 0xf003f1c5, 0xf004f1c6, 0xf004f1c7, 0xf004f1c8, 0xf003f1c9,
    0xf003f1ca, 0xf003f1cb, 0xf003f1cc, 0xf003f1cd,
};
static const unsigned int bd_light_tbl[29] = {
    0, 0xf003f125, 0xf003f126, 0xf003f127, 0xf003f128, 0xf003f129, 0xf003f12a, 0xf003f12b, 0xf003f12c, 0xf003f12d,
    0xf003f12e, 0xf003f12f, 0xf003f130, 0xf003f131, 0xf003f132, 0xf003f133, 0xf003f134, 0xf003f135, 0xf003f136, 0xf003f137,
    0xf003f138, 0xf003f139, 0xf003f13a, 0xf003f13b, 0xf003f13c, 0xf003f13d, 0xf003f13e, 0xf003f13f, 0xf003f140,
};
static const unsigned int ie_light_tbl[25] = {
    0, 0xf003f170, 0xf003f171, 0xf003f172, 0xf003f173, 0xf003f174, 0xf003f175, 0xf003f176, 0xf003f177, 0xf003f178,
    0xf003f179, 0xf003f17a, 0xf003f17b, 0xf003f17c, 0xf003f17d, 0xf003f17e, 0xf003f17f, 0xf003f180, 0xf003f181, 0xf003f182,
    0xf003f183, 0, 0xf003f185, 0xf003f186, 0xf004f187,
};
static const unsigned int hs_light_tbl[35] = {
    0, 0xf003f147, 0xf003f148, 0xf003f149, 0xf003f14a, 0xf003f14b, 0xf003f14c, 0xf003f14d, 0xf003f14e, 0xf003f14f,
    0xf003f150, 0xf003f151, 0xf003f152, 0xf003f153, 0xf003f154, 0xf003f155, 0xf003f156, 0xf003f157, 0xf003f158, 0xf003f159,
    0xf003f15a, 0xf003f15b, 0xf003f15c, 0xf003f15d, 0xf003f15e, 0xf003f15f, 0xf003f160, 0xf003f161, 0xf003f162, 0xf003f163,
    0xf003f164, 0xf003f165, 0xf003f166, 0xf003f167, 0xf003f168,
};
static const unsigned int cm_light_tbl[26] = {
    0, 0xf003f0f0, 0xf003f0f1, 0xf003f0f2, 0xf003f0f3, 0xf003f0f4, 0xf003f0f5, 0xf003f0f6, 0xf003f0f7, 0xf003f0f8,
    0xf003f0f9, 0xf003f0fa, 0xf003f0fb, 0xf003f0fc, 0xf003f0fd, 0xf003f0fe, 0xf003f0ff, 0xf003f100, 0xf003f101, 0xf003f102,
    0xf003f103, 0xf003f104, 0, 0xf003f105, 0xf003f106, 0xf003f107,
};
static const unsigned int st_light_tbl[8] = {
    0, 0xf003f1d3, 0xf003f1d4, 0xf003f1d5, 0xf003f1d6, 0xf003f1d7, 0xf003f1d8, 0xf003f1d9,
};
static const unsigned int ls_light_tbl[3] = { 0, 0xf003f18e, 0xf003f18f };
static const StageFileTbl stage_light_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_light_tbl),
    TBL(rl_light_tbl),
    TBL(sb_light_tbl),
    TBL(fr_light_tbl),
    TBL(mz_light_tbl),
    TBL(bd_light_tbl),
    TBL(ie_light_tbl),
    TBL(hs_light_tbl),
    TBL(cm_light_tbl),
    TBL(ls_light_tbl),
    TBL(dmy_light_tbl),
    TBL(st_light_tbl),
    TBL(dmy_light_tbl),
    TBL(dmy_light_tbl),
};

static unsigned int GameDataGetLightArcId(int stage, int scene)
{
    unsigned int rtv = 0;
    const StageFileTbl *gl;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_light_tbl) / sizeof(stage_light_tbl[0])) {
        if (stage == GAME_STAGE_WATER && GameWaterIsBright(scene)) {
            gl = &stage_light_tbl[stage];
            if (scene >= 0 && scene < gl->num) rtv = mz_bright_light_tbl[scene];
        } else {
            gl = &stage_light_tbl[stage];
            if (scene >= 0 && scene < gl->num) rtv = gl->tbl[scene];
        }
    }
    return rtv;
}

// XBOX 0x000f3d40 PC 0x004f0fc0
static void light_hit_destruct(sfObj *obj) { sfLightRemoveAll(); }

/* an object that does nothing but take the lights away when the scene's objects go */
// XBOX 0x000f3d50 PC 0x004f0fd0
void GameDataLightHitDestructor(void)
{
    sfObj *obj = sfObjAllocate();

    if (obj) {
        sfObjConstruct(obj, sfObjFuncDummy);
        GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        GameObjSetDestructor(obj, light_hit_destruct);
    }
}

typedef struct {                                /* the head of a light file */
    char file_type[4];                          /* 00 "SLGT" */
    int version;                                /* 04 */
    int light_num;                              /* 08 */
    int padding;                                /* 0c */
} LightFile;
typedef struct {
    int kind;                                   /* 00 sgLightType */
    unsigned char r, g, b;                      /* 04 */
    struct {
        unsigned char value : 4;                /* 07 LIGHT_DATA_... */
        unsigned char glow_value : 4;           /* 0: does not glow */
    } light_flag;
    float intensity;                            /* 08 not used */
    float scale;                                /* 0c how far a point light reaches */
    float position[4];                          /* 10 */
    float direction[4];                         /* 20 */
    float cone_angle;                           /* 30 */
    float penumbra_angle;                       /* 34 */
    float shadow_length;                        /* 38 */
    int pad;
} LightData;                                    /* 0x40 bytes */
enum { LIGHT_DATA_LIGHT = 1, LIGHT_DATA_SHADOW = 2 };   /* bits: it lights, it throws shadows */

static __inline int LightDataFlag(const LightData *dat, int flag) { if (dat) return dat->light_flag.value & flag; return 0; }
static __inline int LightDataIsGlow(const LightData *dat) { if (dat) return dat->light_flag.glow_value != 0; return 0; }
static __inline int LightDataGlowValue(const LightData *dat) { if (dat) return dat->light_flag.glow_value; return 0; }

/* Adds the lights of a file. Their places are given in the whole stage, so the scene's own is taken off. One that lights and throws shadows is added
   twice. */
// XBOX 0x000f3d80 PC 0x004f1000
void GameDataSetLightData(void *adr)
{
    LightFile *head;
    unsigned int file_type;
    LightData *dat;
    int i;
    sgLight light;
    sgVec4 col;
    sgVec4 pos;
    int id;

    if (!adr) return;
    head = adr;
    file_type = *(unsigned int *)head->file_type;
    if (file_type != 'TGLS') return;            /* "SLGT" read as a number */

    dat = (LightData *)(head + 1);
    sgLightConstruct(&light);
    for (i = 0; i < head->light_num; i++) {
        col[0] = itof(dat->r) / 255.0f;
        col[1] = itof(dat->g) / 255.0f;
        col[2] = itof(dat->b) / 255.0f;
        col[3] = 0.0f;
        sgLightSetColor(&light, col);
        sgLightSetType(&light, dat->kind);
        sgVectorCopy(pos, sg_vector_zero);

        switch (dat->kind) {
        case SG_LIGHT_DIRECTIONAL:
        case SG_LIGHT_REFRECT_DIRECTIONAL:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetDirection(&light, dat->direction);
            break;
        case SG_LIGHT_POINT:
        case SG_LIGHT_REFRECT_POINT:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetFalloff(&light, dat->scale / 2.0f, dat->scale);
            break;
        case SG_LIGHT_SPOT:
            sgVector3Sub(pos, dat->position, gamew.map_offset);
            sgLightSetPosition(&light, pos);
            sgLightSetDirection(&light, dat->direction);
            sgLightSetSpreadAngle(&light, dat->cone_angle);
            sgLightSetSpreadFalloffAngle(&light, dat->penumbra_angle);
            break;
        }

        if (LightDataFlag(dat, LIGHT_DATA_LIGHT)) {
            id = sfLightAdd(&light);
            if (LightDataIsGlow(dat)) {
                int val = LightDataGlowValue(dat);
                sfLightSetGlowValue(id, val);
            }
        }
        if ((dat->kind == SG_LIGHT_DIRECTIONAL || dat->kind == SG_LIGHT_POINT) && LightDataFlag(dat, LIGHT_DATA_SHADOW)) {
            int id = sfLightAddForShadow(&light);
            if (sgMathAbsF(dat->shadow_length) < 1.0f / 65536.0f) sfLightSetShadowLength(id, 0.0f);
            else sfLightSetShadowLength(id, dat->shadow_length);
        }
        dat++;
    }
}

/* The scene's own lights, and one that shines from the camera. The other directions for that one in three stages have no effect: see
   sfLightCameraZLightSetDirection (sf_light.c). */
// XBOX 0x000f4020 PC 0x004f12d0
void GameDataSetSceneLightData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    unsigned int id;
    sgVec4 cam_dir_light;

    sfLightCameraZLightAdd();
    switch (gamew.stage) {
    case GAME_STAGE_FOREST:
        cam_dir_light[0] = -0.52f;
        cam_dir_light[1] = 0.81f;
        cam_dir_light[2] = 0.28f;
        sfLightCameraZLightSetDirection(cam_dir_light);
        break;
    case GAME_STAGE_HOME:
    case GAME_STAGE_PAST_HOME:
        cam_dir_light[0] = 0.0f;
        cam_dir_light[1] = -0.97f;
        cam_dir_light[2] = 0.28f;
        sfLightCameraZLightSetDirection(cam_dir_light);
        break;
    }
    if (stage == GAME_STAGE_3LDK) scene = gamew.real_scene;
    id = GameDataGetLightArcId(stage, scene);
    if (id) {
        GameDataSetLightData(sfFileArcGetAddress(id));
        sfLightReflectSceneLight();
    }
}

/* ---------------------------------------------------------------- fog */

static const unsigned int dmy_fog_tbl[1] = { 0 };
static const unsigned int rl_fog_tbl[31] = {
    0, 0xf004f022, 0xf004f023, 0xf004f024, 0xf004f025, 0xf004f026, 0xf002f027, 0xf002f028, 0xf004f029, 0xf004f02a,
    0xf004f02b, 0xf004f02c, 0xf004f02d, 0xf002f02e, 0xf002f02f, 0xf004f030, 0xf003f031, 0xf004f032, 0xf004f033, 0xf002f034,
    0xf004f035, 0xf004f037, 0xf004f038, 0xf004f039, 0xf004f03a, 0xf004f03b, 0xf004f03c, 0xf004f03d, 0xf004f03e, 0xf004f03f,
    0xf003f036,
};
static const unsigned int sb_fog_tbl[26] = {
    0, 0xf004f075, 0xf004f076, 0xf004f077, 0xf004f078, 0xf004f079, 0, 0xf004f07b, 0xf004f07c, 0xf004f07d,
    0xf004f07e, 0xf004f07f, 0xf004f080, 0xf004f081, 0xf004f082, 0xf004f083, 0xf004f084, 0xf004f085, 0xf004f086, 0xf004f087,
    0xf004f088, 0xf004f089, 0xf004f08a, 0xf004f08b, 0, 0xf004f08d,
};
static const unsigned int fr_fog_tbl[24] = {
    0, 0xf004f0c5, 0xf004f0c6, 0xf004f0c7, 0xf004f0c8, 0xf004f0c9, 0xf004f0ca, 0xf004f0cb, 0xf004f0cc, 0xf004f0cd,
    0xf004f0ce, 0xf004f0cf, 0xf004f0d0, 0xf004f0d1, 0xf004f0d2, 0xf004f0d3, 0xf004f0d4, 0xf004f0d5, 0xf004f0d6, 0xf004f0d7,
    0xf004f0d8, 0xf004f0d9, 0xf004f0da, 0xf004f0db,
};
static const unsigned int mz_fog_tbl[44] = {
    0, 0xf004f1a3, 0xf006f1a4, 0xf004f1a5, 0xf006f1a6, 0xf006f1a7, 0xf006f1a8, 0xf006f1a9, 0xf006f1aa, 0xf006f1ab,
    0xf006f1ac, 0xf004f1ad, 0xf006f1ae, 0xf004f1af, 0xf006f1b0, 0xf006f1b1, 0xf006f1b2, 0xf006f1b3, 0xf006f1b4, 0xf006f1b5,
    0xf006f1b6, 0xf004f1b7, 0xf006f1b8, 0xf004f1b9, 0xf006f1ba, 0xf006f1bb, 0xf006f1bc, 0xf006f1bd, 0xf006f1be, 0xf006f1bf,
    0xf006f1c0, 0xf004f1c1, 0xf004f1c2, 0xf004f1c3, 0xf004f1c4, 0xf004f1c5, 0xf006f1c6, 0xf006f1c7, 0xf006f1c8, 0xf004f1c9,
    0xf004f1ca, 0xf004f1cb, 0xf004f1cc, 0xf004f1cd,
};
static const unsigned int bd_fog_tbl[29] = {
    0, 0xf004f125, 0xf004f126, 0xf004f127, 0xf004f128, 0xf004f129, 0xf004f12a, 0xf004f12b, 0xf004f12c, 0xf004f12d,
    0xf004f12e, 0xf004f12f, 0xf004f130, 0xf004f131, 0xf004f132, 0xf004f133, 0xf004f134, 0xf004f135, 0xf004f136, 0xf004f137,
    0xf004f138, 0xf004f139, 0xf004f13a, 0xf004f13b, 0xf004f13c, 0xf004f13d, 0xf004f13e, 0xf004f13f, 0xf004f140,
};
static const unsigned int ie_fog_tbl[25] = {
    0, 0xf004f170, 0xf004f171, 0xf004f172, 0xf004f173, 0xf004f174, 0xf004f175, 0xf004f176, 0xf004f177, 0xf004f178,
    0xf004f179, 0xf004f17a, 0xf004f17b, 0xf004f17c, 0xf004f17d, 0xf004f17e, 0xf004f17f, 0xf004f180, 0xf004f181, 0xf004f182,
    0xf004f183, 0, 0xf004f185, 0xf004f186, 0xf005f187,
};
static const unsigned int hs_fog_tbl[35] = {
    0, 0xf004f147, 0xf004f148, 0xf004f149, 0xf004f14a, 0xf004f14b, 0xf004f14c, 0xf004f14d, 0xf004f14e, 0xf004f14f,
    0xf004f150, 0xf004f151, 0xf004f152, 0xf004f153, 0xf004f154, 0xf004f155, 0xf004f156, 0xf004f157, 0xf004f158, 0xf004f159,
    0xf004f15a, 0xf004f15b, 0xf004f15c, 0xf004f15d, 0xf004f15e, 0xf004f15f, 0xf004f160, 0xf004f161, 0xf004f162, 0xf004f163,
    0xf004f164, 0xf004f165, 0xf004f166, 0xf004f167, 0xf004f168,
};
static const unsigned int cm_fog_tbl[26] = {
    0, 0xf004f0f0, 0xf004f0f1, 0xf004f0f2, 0xf004f0f3, 0xf004f0f4, 0xf004f0f5, 0xf004f0f6, 0xf004f0f7, 0xf004f0f8,
    0xf004f0f9, 0xf004f0fa, 0xf004f0fb, 0xf004f0fc, 0xf004f0fd, 0xf004f0fe, 0xf004f0ff, 0xf004f100, 0xf004f101, 0xf004f102,
    0xf004f103, 0xf004f104, 0, 0xf004f105, 0xf004f106, 0xf004f107,
};
static const unsigned int st_fog_tbl[8] = {
    0, 0xf004f1d3, 0xf004f1d4, 0xf004f1d5, 0xf004f1d6, 0xf004f1d7, 0xf004f1d8, 0xf004f1d9,
};
static const unsigned int ls_fog_tbl[3] = { 0, 0xf004f18e, 0xf004f18f };
/* the tunnel has a fog of its own only the first time: then its scene 1 counts as 12 (GameMapsetGetFileID) */
static const unsigned int gt_fog_tbl[13] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0xf003f0a7,
};
static const StageFileTbl stage_fog_tbl[GAME_STAGE_MAX + 1] = {
    TBL(dmy_fog_tbl),
    TBL(rl_fog_tbl),
    TBL(sb_fog_tbl),
    TBL(fr_fog_tbl),
    TBL(mz_fog_tbl),
    TBL(bd_fog_tbl),
    TBL(ie_fog_tbl),
    TBL(hs_fog_tbl),
    TBL(cm_fog_tbl),
    TBL(ls_fog_tbl),
    TBL(gt_fog_tbl),
    TBL(st_fog_tbl),
    TBL(dmy_fog_tbl),
    TBL(dmy_fog_tbl),
};

/* black, faint from 2.5 m on, half as thick as can be at 15 m */
static void GameDataSetDefaultFog(void)
{
    unsigned char col[4];

    col[0] = 0; col[1] = 0; col[2] = 0; col[3] = 0;
    sfSceneSetFogEnable(1);
    sfSceneSetFogColor(col);
    sfSceneSetFogPower(METER(2.5f), 8, METER(15.0f), 0x80);
    sfSysEnvSetClearColor(col);
}

static unsigned int GameDataGetFogArcId(int stage, int scene)
{
    unsigned int rtv = 0;
    const StageFileTbl *gf;

    /* BUG (original): one too many gets through; no stage has that number */
    if (stage >= 0 && stage <= sizeof(stage_fog_tbl) / sizeof(stage_fog_tbl[0])) {
        gf = &stage_fog_tbl[stage];
        if (scene >= 0 && scene < gf->num) rtv = gf->tbl[scene];
    }
    return rtv;
}

typedef struct {                                /* a fog file */
    float near_, far_;                          /* 00 "near" and "far" in the prototype, words this compiler keeps for itself */
    unsigned char col[4];                       /* 08 */
    unsigned char near_pow;                     /* 0c how thick it is at near_, 0 to 255 */
    unsigned char far_pow;                      /* 0d and at far_ */
} FogData;

/* The scene's fog, and the color of what lies behind everything. No file: the default fog; a file with both strengths 0: no fog. */
// XBOX 0x000f4110 PC 0x004f13b0
void GameDataSetFogData(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;
    unsigned int id;
    void *adr;
    FogData *fog;

    GameDataSetDefaultFog();
    if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) scene = gamew.real_scene;
    id = GameDataGetFogArcId(stage, scene);
    if (id) {
        adr = sfFileArcGetAddress(id);
        if (adr) {
            fog = adr;
            if (fog->near_pow || fog->far_pow) {        /* if one is set, the other must not be 0: that would mean no fog */
                if (fog->near_pow <= 0) fog->near_pow = 1;
                if (fog->far_pow <= 0) fog->far_pow = 1;
            }
            if (fog->near_pow && fog->far_pow) {
                sfSceneSetFogEnable(1);
                sfSceneSetFogColor(fog->col);
                sfSceneSetFogPower(fog->near_, fog->near_pow, fog->far_, fog->far_pow);
                sfSysEnvSetClearColor(fog->col);
            } else {
                unsigned char col[4];
                sfSceneSetFogEnable(0);
                col[0] = 0; col[1] = 0; col[2] = 0; col[3] = 0;
                sfSysEnvSetClearColor(col);
            }
        }
    }
}
