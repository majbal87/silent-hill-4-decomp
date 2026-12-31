/* sh4/game/gamemain/game_fileread.c: loads the files of a stage and of a scene, and those of the next scenes before the player gets there. */
#include "gamemain.h"
#include "sys_storage.h"
#include "en_texture.h"
#include "game_event.h"
#include "pc_preload.h"
#include "pc_settings.h"
#include "sys_sound.h"

static int **file_tbl[GAME_STAGE_MAX] = {
    0, scene_files_rl, scene_files_sb, scene_files_fr, scene_files_mz, scene_files_bd, scene_files_ie, scene_files_hs, scene_files_cm,
    scene_files_ls, scene_files_gt, scene_files_st, 0
};
static int **file_tbl_l[GAME_STAGE_MAX] = {     /* the second half of the game */
    0, scene_files_rl_l, scene_files_sb_l, scene_files_fr_l, scene_files_mz_l, scene_files_bd_l, scene_files_ie, scene_files_hs, scene_files_cm,
    scene_files_ls, scene_files_gt, scene_files_st, 0
};

static __inline int **StageFileTable(int stage)
{
    if (StageInfoIsLatterHalf()) return file_tbl_l[stage];
    return file_tbl[stage];
}

// PC 0x004f3460
void GameFileLoadStage(int stage)
{
    int **table = StageFileTable(stage);
    int *ptr;

    if (!table) return;
    for (ptr = table[0]; *ptr != FILE_LIST_END; ptr++) sfFileLoad(*ptr);
    MessageDataFileLoad();
    if (stage == gamew.stage) sfSoundDataStageLoad();
}

/* PC only: goes through the same files when they have been read, and makes their Direct3D textures and buffers (src/pc/preload.c) */
// PC 0x004f34c0
void pcGameFilePreloadStage(int stage)
{
    int **table = StageFileTable(stage);
    int *ptr;
    if (!table) return;
    for (ptr = table[0]; *ptr != FILE_LIST_END; ptr++) preloadFile(*ptr);
}

// PC 0x004f3510
void GameFileLoadScene(int stage, int scene)
{
    int **table;
    int *ptr;

    pcFrameSkip = 0;
    table = StageFileTable(stage);
    if (!table) return;
    for (ptr = table[scene]; *ptr != FILE_LIST_END; ptr++) sfFileLoad(*ptr);
    if (stage == gamew.stage && scene == gamew.scene) {
        if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) sfFileLoad(GameMapsetGetFileID());
        GameMultimapLoad();
        EnemyTexConstructAll();
        MessageReload();
    }
}

/* PC only: the same for a scene */
// PC 0x004f35b0
void pcGameFilePreloadScene(int stage, int scene)
{
    int **table = StageFileTable(stage);
    int *ptr;

    if (!table) return;
    for (ptr = table[scene]; *ptr != FILE_LIST_END; ptr++) preloadFile(*ptr);
    if (stage == gamew.stage && scene == gamew.scene) {
        if (stage == GAME_STAGE_3LDK || stage == GAME_STAGE_TUNNEL) preloadFile(GameMapsetGetFileID());
    }
}

/* scenes that must not read ahead */
// PC 0x004f3630
static int ReadAheadNG(void)
{
    int stage = gamew.stage;
    int scene = gamew.scene;

    if (!StageInfoIsLatterHalf()) {
        if (stage == GAME_STAGE_SUBWAY) {
            if (scene == SCENE_SB07_ESCALATOR_TOP) return 1;
        } else if (stage == GAME_STAGE_FOREST) {
            if (scene == SCENE_FR06_JASPERS_STONE) return 1;
        }
    } else {
        if (stage == GAME_STAGE_SUBWAY) {
            if (scene == SCENE_SB23_WALTER) return 1;
        } else if (stage == GAME_STAGE_FOREST) {
            if (scene == SCENE_FR06_JASPERS_STONE) return 1;
        } else if (stage == GAME_STAGE_WATER) {
            if (scene == SCENE_MZ40_FAT) return 1;
        } else if (stage == GAME_STAGE_BUILDING) {
            if (scene == SCENE_BD03_SCRATCH) return 1;
        }
    }
    return 0;
}
typedef struct {                                /* behind sfObj.work; ours */
    int wait;                                   /* 0 frames until the reading begins */
    int pad;
    int scenes[1];                              /* 8 the scenes behind the doors */
} ReadAheadWork;
/* the steps of GameFileReadAhead */
#define READ_AHEAD_STEP_INIT 0
#define READ_AHEAD_STEP_READ 1

/* An object that lives for a few frames at the start of a scene: if the doors lead to just one other scene, not counting the one he came from, its
   files are read now. Locked doors count too: LockDoorCheckThrough always says yes. */
// PC 0x004f36b0
void GameFileReadAhead(sfObj *obj)
{
    int stage;
    int scene;
    int prev_scene;
    int n_doors;
    int n_scenes;
    int i;
    int j;
    int *door;
    int door_no;
    int next_scene;

    switch (obj->step) {
    case READ_AHEAD_STEP_INIT:
        if (!GameObjGetType(obj)) GameObjConstruct(obj, GAME_OBJ_TYPE_EFFECT);
        if (!EventEileenCheckTalkingPossible()) {
            GameObjDestruct(obj);
            return;
        }
        if (ReadAheadNG()) {
            GameObjDestruct(obj);
            return;
        }
        ((ReadAheadWork *)obj->work)->wait = 4;
        obj->step++;
        /* fall through */
    case READ_AHEAD_STEP_READ:
        if (((ReadAheadWork *)obj->work)->wait-- > 0) return;
        prev_scene = gamew.prev_scene;
        stage = gamew.stage;
        scene = gamew.scene;
        n_doors = GameSceneLinkNDoors(scene);
        n_scenes = 0;
        for (i = 0; i < n_doors; i++) {
            door = GameSceneLinkGetDoorByIndex(scene, i);
            door_no = GameSceneLinkDoorNo(door);
            next_scene = GameSceneLinkDoorNextSceneNo(door);
            if (next_scene == prev_scene) continue;
            if (next_scene == scene) continue;
            if (next_scene == 0) continue;
            if (LockDoorCheckThrough(door_no) <= 0) continue;
            for (j = 0; j < n_scenes; j++) {
                if (((ReadAheadWork *)obj->work)->scenes[j] == next_scene) break;
            }
            if (j == n_scenes) {
                ((ReadAheadWork *)obj->work)->scenes[n_scenes] = next_scene;
                n_scenes++;
            }
        }
        if (n_scenes > 1 || n_scenes == 0) {
            GameObjDestruct(obj);
            return;
        }
        for (i = 0; i < n_scenes; i++) GameFileLoadScene(stage, ((ReadAheadWork *)obj->work)->scenes[i]);
        GameObjDestruct(obj);
        break;
    }
}

/* empty; in the prototype too */
void GameFileFreeStage(void) {}
void GameFileFreeScene(void) {}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
