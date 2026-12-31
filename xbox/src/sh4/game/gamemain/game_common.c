/* sh4/game/gamemain/game_common.c: what every stage and scene has in common: the map and its drawing, the player's place, the doors, the
   camera's ball. game_3ldk.c and game_anotherworld.c call the GameCommon... functions at their steps: when a stage begins and ends; when a scene
   begins (Init: before its files are read, Set: after that), in each of its frames (Main), and when it ends. Each stage adds functions of its own,
   from the tables above GameCommonStageInit. */
#define PC_FLOATS_LATER                 /* XBOX: the camera tables stand in front of the three numbers of sh4.h here (0x2bde3c, the numbers
                                           0x2bde50), not behind them as in the PC program */
#include "gamemain.h"
#include "game_camera.h"
#include "camera_funcs.h"
PC_FLOATS_HERE
#include "game_event.h"
#include "game_filter.h"
#include "game_misc_map.h"

static sfCldObject camera_cld;    /* a ball with a radius of 20 cm around the camera; Eileen is not drawn while she touches it */
static struct {
    sgEMModel em_map;                           /* 00 */
    sgEMModel addtional;                        /* 14 a second one, only in some scenes (GameCommonSetAdditionalBG); its data 0: none */
    int display_on;                             /* 28 1: they are drawn */
} game_bg;                                      /* the scene's map */
static sfObj *cam_obj;                          /* runs CameraMain */
static int scene_fade_in_start;                 /* 1: the scene has begun to get bright */
/* game_memory, the PC's 2 megabytes for the pictures of memos and of the options, is not in the Xbox program: gamew.snap_texture_load_buffer
   serves instead (GameCommonSceneSet). */

/* The player comes in at the door start_door. If the scene has no such door: at its first one; if it has none at all: at 0. With start_door 0 the
   place is left alone: then it has been set by something else. */
// XBOX 0x000f33e0 PC 0x004f0620
static void ScenePlayerSet(void)
{
    int scene = gamew.scene;
    int door_no = gamew.start_door;
    int *door;
    sgVec4 pos;
    float yr;

    if (door_no > 0) {
        door = GameSceneLinkGetDoor(scene, door_no);
        if (!door) {
            door = GameSceneLinkGetDoorByIndex(scene, 0);
            gamew.start_door = GameSceneLinkDoorNo(door);
            if (!door) {
                PlayerSetNextStartPos(sg_vector_unit_w, 0.0f);
                return;
            }
        }
        GameSceneLinkDoorStartPosition(door, pos);
        yr = GameSceneLinkDoorStartRotationAngleY(door);

        if (door_no == 6 && scene == 2 && gamew.stage == GAME_STAGE_BUILDING) pos[0] = -390.0f;     /* one door's place put right */
        PlayerSetNextStartPos(pos, yr);
    }
}

/* may he go on to another scene, and may he open a door? */
static __inline int GamePlayerSceneMovePermission(void)
{
    PlayerExtStatus stat = player_ext_info[0].status;
    return stat != PLAYER_STAT_DEAD;
}

static __inline int GamePlayerClosedDoorAccessPermission(void)
{
    PlayerExtStatus stat = player_ext_info[0].status;

    if (stat == PLAYER_STAT_READY) return 0;
    if (stat == PLAYER_STAT_LOCK) return 0;
    if (stat == PLAYER_STAT_ATTACK) return 0;
    if (stat == PLAYER_STAT_SWORD) return 0;
    return stat != PLAYER_STAT_DAMAGE;
}

/* Looks whether the player goes through a door: he stands at one and presses the button, or he crosses the line of a way without a door. If it is
   open, it becomes gamew.passing_door, and GamePlayEventConflictSolveAndExecute (game_misc.c) changes the scene. If it is locked, a message comes. */
// XBOX 0x000f3490 PC 0x004f06d0
static void GameAccessCheck(void)
{
    int i;
    int scene;
    int n_doors;
    int door_type;
    int door_no;
    int door_open_ok;
    int *door;

    if (PlayerUIMotion()) return;
    if (gamew.door_move_disable) return;
    if (!GamePlayerSceneMovePermission()) return;

    door_open_ok = GamePlayerClosedDoorAccessPermission();
    scene = gamew.scene;
    n_doors = GameSceneLinkNDoors(scene);
    for (i = 0; i < n_doors; i++) {
        door = GameSceneLinkGetDoorByIndex(scene, i);
        if (!GameSceneLinkDoorPlayerCheck(door)) continue;
        door_no = GameSceneLinkDoorNo(door);
        door_type = GameSceneLinkDoorType(door);
        if (door_type == DOOR_TYPE_DOOR && !door_open_ok) continue;
        gamew.player_touch_door_no = door_no;
        if (door_type == DOOR_TYPE_DOOR && !GamePadChkTrg(0, KEY_ACTION)) continue;
        if (LockDoorCheckThroughAndWakeUpEvent(door_no) > 0) {
            gamew.passing_door = door;
            break;
        }
    }
}

static __inline void GameBgInit(void)
{
    sgQzero(&game_bg, sizeof(game_bg));
    sgEMModelConstruct(&game_bg.em_map);
    sgEMModelConstruct(&game_bg.addtional);
}

static __inline void GameBgSetDrawData(void *model, sgTexArc *texture, sgTexArc *gtex)
{
    sgEMModelConstruct(&game_bg.em_map);
    sgEMModelSetModelData(&game_bg.em_map, model);
    sgEMModelSetTexture(&game_bg.em_map, texture);
    sgEMModelSetGlobalTexture(&game_bg.em_map, gtex);
    sgEMModelConstruct(&game_bg.addtional);
}

static __inline void GameBgSetAdditionalDrawData(void *model, sgTexArc *texture, sgTexArc *gtex)
{
    sgEMModel *em_map = &game_bg.addtional;
    sgEMModelConstruct(em_map);
    sgEMModelSetModelData(em_map, model);
    sgEMModelSetTexture(em_map, texture);
    sgEMModelSetGlobalTexture(em_map, gtex);
}

// XBOX 0x000f3590 PC 0x004f07e0
static void GameBgSetFromGAME_MAPDATA(GAME_MAPDATA *sb)
{
    void *model;
    sgTexArc *local_texture = 0;
    sgTexArc *global_texture = 0;

    model = sfFileArcGetAddress(sb->model);
    if (sb->emtex) local_texture = sfFileArcGetAddress(sb->emtex);
    if (sb->global) global_texture = sfFileArcGetAddress(sb->global);
    GameBgSetDrawData(model, local_texture, global_texture);
}

// XBOX 0x000f3610 PC 0x004f0860
void GameCommonMapDrawOn(void) { game_bg.display_on = 1; }
// XBOX 0x000f3620 PC 0x004f0870
void GameCommonMapDrawOff(void) { game_bg.display_on = 0; }
// XBOX 0x000f3630 PC 0x004f0880
int GameCommonMapDrawStatus(void) { return game_bg.display_on; }

/* another model for the scene's map, with the same textures */
// XBOX 0x000f3640 PC 0x004f0890
void GameCommonSetModelData(void *model_data) { if (model_data) sgEMModelSetModelData(&game_bg.em_map, model_data); }

// XBOX 0x000f3660 PC 0x004f08b0
void GameCommonSetAdditionalBG(sgEMModel *add_model)
{
    GameBgSetAdditionalDrawData(sgEMModelModelData(add_model), sgEMModelTexture(add_model), sgEMModelGlobalTexture(add_model));
}

/* The scene's map: what is drawn, and the surfaces that one bumps into (collision). Without those: a space of 200 m, with nothing in it. */
// XBOX 0x000f36c0 PC 0x004f0910
static void GameCommonMapSet(void)
{
    GAME_MAPDATA *sb = GameMapsetGetTable();
    sgAABB aabb;
    static sgAABB dummy_aabb = { { -20000.0f, -20000.0f, -20000.0f, 0.0f }, { 20000.0f, 20000.0f, 20000.0f, 0.0f } };

    if (!sb) return;
    GameBgSetFromGAME_MAPDATA(sb);
    GameMultimapSet();
    if (sb->collision) {
        sfMaphitSetTarget(sfFileArcGetAddress(sb->collision));
        sfMaphitGetTargetAABB(&aabb);
        sfCldBuild(aabb.bmin, aabb.bmax, 3);
    } else {
        sfMaphitSetTarget(0);
        sfCldBuild(dummy_aabb.bmin, dummy_aabb.bmax, 3);
    }
}

// XBOX 0x000f3730 PC 0x004f0990
void GameCommonMapDraw(void)
{
    if (game_bg.display_on) {
        sgEMRenderDrawVU1PartWait();
        sgEMRenderDrawVU1Part(&game_bg.em_map);
        if (sgEMModelModelData(&game_bg.addtional)) {
            sgEMRenderDrawVU1Part(sgEMModelModelData(&game_bg.addtional) ? &game_bg.addtional : 0);
        }
    }
}

/* the parts of the map that one can see through, drawn after everything else */
// XBOX 0x000f3780 PC 0x004f09e0
void GameCommonMapDrawSortPart(void)
{
    if (game_bg.display_on) {
        sgEMRenderDrawVU0Part(&game_bg.em_map);
        if (sgEMModelModelData(&game_bg.addtional)) {
            sgEMRenderDrawVU0Part(sgEMModelModelData(&game_bg.addtional) ? &game_bg.addtional : 0);
        }
    }
}

/* ---------------------------------------------------------------- each stage's own functions, by GAME_STAGE_...; 0: none */

static void (*stage_init_func_tbl[GAME_STAGE_MAX])(void) = {
    0, 0, GameSubwayInit, 0, GameWaterInit, GamebuildingStageInit, GameHomeInit, GameHospitalStageInit, 0, 0, 0, 0, 0
};
static void (*scene_set_func_tbl[GAME_STAGE_MAX])(void) = {
    0, 0, GameSubwaySceneInit, GameForestSceneInit, GameWaterSceneInit, GamebuildingSceneInit, GameHomeSceneInit, GameHospitalStageSceneInit,
    GamePasthomeSceneInit, GameLaststageSceneInit, GameTunnelSceneInit, GameSpiralSceneInit, 0
};
static void (*scene_main_func_tbl[GAME_STAGE_MAX])(void) = {
    0, 0, GameSubwaySceneExec, GameForestSceneExec, GameWaterMain, GamebuildingSceneMain, GameHomeMain, 0,
    GamePasthomeExec, 0, GameTunnelExec, GameSpiralMain, 0
};
static void (*scene_end_func_tbl[GAME_STAGE_MAX])(void) = {
    0, 0, GameSubwaySceneEnd, 0, 0, 0, 0, 0, GamePasthomeEnd, 0, GameTunnelSceneEnd, 0, 0
};
static void (*stage_end_func_tbl[GAME_STAGE_MAX])(void) = { 0, 0, 0, 0, 0, 0, GameHomeEnd, 0, 0, 0, 0, 0, 0 };

// XBOX 0x000f37d0 PC 0x004f0a30
void GameCommonStageInit(void)
{
    int stage = gamew.stage;
    if (stage_init_func_tbl[stage]) stage_init_func_tbl[stage]();
}

/* A scene begins, before its files are read: next_scene becomes scene, and all lists are empty again. */
// XBOX 0x000f37f0 PC 0x004f0a50
void GameCommonSceneInit(void)
{
    GameWorkInitScene();
    sfCldPartBufferReset();
    sgAnimeWorkBoneFreeAll();
    sgAnimeWorkIKHandleFreeAll();
    gamew.scene = gamew.next_scene;
    gamew.next_scene = 0;
    sfMaphitMovesRemoveAll();
    EventSceneInit();
    AfObjEntryInit();
    GameBgInit();
    sfLightRemoveAll();
    GameFilterLightFogInitScene();
    miscMapRecordPlayerPosForceInit();
}

/* The scene's files are there: its map, player, objects, camera, lights and fog are set up. */
// XBOX 0x000f3860 PC 0x004f0ac0
void GameCommonSceneSet(void)
{
    sfCldPart *cld_part;
    int stage = gamew.stage;

    pcEMTextureNow[0] = 0;
    pcEMTextureNow[1] = 0;
    GameCommonMapSet();
    GameGetSceneOffset(gamew.map_offset, stage, gamew.scene);
    ScenePlayerSet();
    GameObjSetScene(gamew.scene);
    GameGetItemEnforceSetSceneInit();

    CameraAnotherSceneInit();
    cam_obj = sfObjAllocate();
    sfObjConstruct(cam_obj, CameraMain);
    sfObjSetThread(cam_obj, GAME_THREAD_4);
    sfCldObjectConstruct(&camera_cld);
    sfCldObjectSetNParts(&camera_cld, 1);
    cld_part = sfCldObjectPart(&camera_cld, 0);
    if (cld_part) {
        sfCldPartSetType(cld_part, SF_CLD_TYPE_SPHERE);
        sfCldPartSphere(cld_part)->radius = METER(0.2f);
        sfCldPartSetKind(cld_part, CLD_KIND_CAMERA);
        sfCldEntryObject(&camera_cld);
    }

    GameCommonMapDrawOn();
    GameDataSetSceneLightData();
    GameDataLightHitDestructor();
    GameDataSetFogData();
    PlayerUIMotionStart();
    PlayerStopInvincible();
    EventSetEnable();
    GameGuiDispOn();
    if (gamew.pause_disable_contine) GamePauseDisable();
    else GamePauseEnable();
    gamew.pause_disable_contine = 0;
    scene_fade_in_start = 0;

    /* the sound of the door that closes behind him */
    if ((gamew.open_door_sn != -1 && gamew.open_door_dn != -1) || gamew.close_door_se_reserve) {
        if (!gamew.close_door_se_disable) DoorSeCallClose(gamew.open_door_sn, gamew.open_door_dn);
        gamew.close_door_se_disable = 0;
        gamew.close_door_se_reserve = 0;
    }
    gamew.open_door_sn = -1;
    gamew.open_door_dn = -1;

    if (scene_set_func_tbl[stage]) scene_set_func_tbl[stage]();
    gamew.snap_texture_load_buffer = sfMemoryStackAlloc(0x40800);       /* for the pictures of memos and of the options; the PC has game_memory */
}

/* a frame of the scene */
// XBOX 0x000f39e0 PC 0x004f0c50
void GameCommonSceneMain(void)
{
    sfCldPart *cld_part;
    int stage = gamew.stage;
    sgSphere *camera_ball;

    if (scene_fade_in_start == 0) {
        sfFilterAutoFadeSetTarget(0, 16);
        scene_fade_in_start++;
    }
    GameUpdateContinueData();
    if (scene_main_func_tbl[stage]) scene_main_func_tbl[stage]();

    /* the ball goes with the camera */
    cld_part = sfCldObjectPart(&camera_cld, 0);
    if (cld_part) {
        sfCldPartSetType(cld_part, SF_CLD_TYPE_SPHERE);
        camera_ball = sfCldPartSphere(cld_part);
        sgVectorCopy(camera_ball->center, gamew.current_camera_mtx[3]);
        sfCldObjectUpdate(&camera_cld);
    }

    GameAccessCheck();
    gamew.game_in_action = 1;
    PlayerUIItemORShoot();
}

// XBOX 0x000f3a60 PC 0x004f0cf0
void GameCommonSceneEnd(void)
{
    int stage = gamew.stage;

    if (scene_end_func_tbl[stage]) scene_end_func_tbl[stage]();
    GameObjDestructAll();
    GameCommonMapDrawOff();
    GameFileFreeScene();
    sfCldObjectDestruct(&camera_cld);
    sfObjDestruct(cam_obj);
    sfCldDestroy();
    GameGuiDispOff();
    sfPadActuatorStopAll();
    if (gamew.snap_texture_load_buffer) sfMemoryStackFree(gamew.snap_texture_load_buffer);
}

// XBOX 0x000f3ac0 PC 0x004f0d40
void GameCommonStageEnd(void)
{
    int stage = gamew.stage;
    if (stage_end_func_tbl[stage]) stage_end_func_tbl[stage]();
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
