/* sh4/game/gamemain/game_water.c: the water prison ("MZ"): which cell is where after the floors have been turned, where light and water come through,
   and the water's sights and sounds.

   Each of the three floors has eight cells in a circle, numbered here by their places, 0 to 7. The doors of the cells lead to the round corridor
   outside (scenes 1, 11 and 21). In the middle is a room with ladders and peepholes, which plays no part here. The upper two floors can be turned;
   then other cells and pipes stand at the same places (GameGetMzStageRotInfo says by how many places a floor is turned). Light and water come from the
   top and get down from floor to floor where the holes in the cells' floors, or the pipes, stand above each other. The cellar, B1, has only four
   places: for the light they lie under places 0, 2, 5 and 7 of the first floor, for the water under 1, 3, 5 and 7. How Henry turns the floors, jumps
   and peeps: event/water0/ev_water0_etc.c.

   The questions (GameWaterIs..., GameWaterGet...) can be asked at any time; the map, the doors, the enemies and the events do. GameWaterSceneInit and
   GameWaterMain are called by game_common.c. */
#include "gamemain.h"
#include "sys_sound.h"
#include "game_effect.h"
#include "game_misc_map.h"

#define GATE_WATER_STEP_WAIT 0                  /* the step in GameWaterMain: the gate of scene 33 has not been seen open in this visit */

typedef struct {                                /* a cell */
    unsigned char scene_no;                     /* 0 */
    unsigned char is_hole;                      /* 1 there is a hole in its floor */
    unsigned char door_no;                      /* 2 the door to the corridor that belongs to its first place */
    unsigned char is_locked;                    /* 3 */
} MzRoom;
typedef struct { unsigned char is_exist, is_broken; } MzPipe;   /* a broken pipe has is_exist 0 too */
typedef struct {
    int floor;                                  /* 00 MZ_FLOOR_... */
    MzRoom room[8];                             /* 04 */
    MzPipe pipe[8];                             /* 24 */
} MzFloor;                                      /* 0x34 bytes */

/* the doors in the round corridors, from place 0 on */
static const unsigned char door_3f[8] = { 37, 38, 39, 40, 33, 34, 35, 36 };
static const unsigned char door_2f[8] = { 29, 30, 31, 32, 25, 26, 27, 28 };
static const unsigned char door_1f[8] = { 19, 20, 21, 22, 15, 16, 17, 18 };
static const float pipe_pos[8][4] = {     /* where the pipes stand in the corridors */
    { 0.0f, -160.0f, -1480.0f, 1.0f },
    { 1046.518f, -160.0f, -1046.518f, 1.0f },
    { 1480.0f, -160.0f, 0.0f, 1.0f },
    { 1046.518f, -160.0f, 1046.518f, 1.0f },
    { 0.0f, -160.0f, 1480.0f, 1.0f },
    { -1046.518f, -160.0f, 1046.518f, 1.0f },
    { -1480.0f, -160.0f, 0.0f, 1.0f },
    { -1046.518f, -160.0f, -1046.518f, 1.0f },
};
static const float water_fall_pos[4][4] = {       /* where the water falls in scene 32, by place in the cellar */
    { 1050.0f, -1900.0f, 550.0f, 1.0f },
    { 1050.0f, -1900.0f, 2650.0f, 1.0f },
    { -1050.0f, -1900.0f, 2650.0f, 1.0f },
    { -1050.0f, -1900.0f, 550.0f, 1.0f },
};
static const struct { MzFloor b1, f1, f2, f3; } WaterStage = {  /* the floors as they are at first. Cells: scene, hole, door, locked */
    { MZ_FLOOR_B1,
        { { 39, 0, 0, 0 }, { 37, 0, 0, 0 }, { 36, 0, 0, 0 }, { 38, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        { { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 } } },
    { MZ_FLOOR_1F,
        { { 7, 0, 19, 0 }, { 8, 0, 20, 0 }, { 9, 1, 21, 1 }, { 10, 0, 22, 0 }, { 2, 0, 15, 0 }, { 4, 1, 16, 1 }, { 5, 0, 17, 0 }, { 6, 1, 18, 1 } },
        { { 0, 0 }, { 1, 0 }, { 0, 0 }, { 0, 1 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 } } },
    { MZ_FLOOR_2F,
        { { 17, 0, 29, 0 }, { 18, 1, 30, 1 }, { 19, 1, 31, 1 }, { 20, 1, 32, 1 }, { 12, 0, 25, 0 }, { 14, 1, 26, 1 }, { 15, 1, 27, 1 }, { 16, 0, 28, 0 } },
        { { 0, 0 }, { 0, 1 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 } } },
    { MZ_FLOOR_3F,
        { { 27, 0, 37, 0 }, { 28, 1, 38, 0 }, { 29, 1, 39, 0 }, { 30, 0, 40, 0 }, { 22, 0, 33, 0 }, { 24, 0, 34, 0 }, { 25, 1, 35, 0 }, { 26, 0, 36, 0 } },
        { { 0, 0 }, { 0, 1 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 1, 0 } } },
};

static struct { int pipe_no, slot; } pipe_se[4];                /* the sounds of falling water that play; -1: none */
static int peeping = 0;
int mz33_set_continue;                          /* set by the event ev_water0_mz33_186: entering scene 43 saves the place for a "continue".
                                                   ORDER: it has to be defined in this file (docs/evidence.md) */

static const MzFloor *GetMzFloor(int floor)
{
    const MzFloor *rtv = 0;

    switch (floor) {
    case MZ_FLOOR_B1: rtv = &WaterStage.b1; break;
    case MZ_FLOOR_1F: rtv = &WaterStage.f1; break;
    case MZ_FLOOR_2F: rtv = &WaterStage.f2; break;
    case MZ_FLOOR_3F: rtv = &WaterStage.f3; break;
    }
    return rtv;
}

/* Turns a floor by dir places. Only the upper two can be turned. */
static void SetMzRot(int floor, int dir)
{
    int *rot_n = 0;
    MzStageRotInfo *info = GameGetMzStageRotInfo();

    switch (floor) {
    case MZ_FLOOR_2F: rot_n = &info->f2_rot_n; break;
    case MZ_FLOOR_3F: rot_n = &info->f3_rot_n; break;
    }
    if (rot_n) {
        *rot_n += dir;
        *rot_n = (*rot_n + 8) % 8;
    }
}

static int GetMzRot(int floor)
{
    int rtv = 0;
    MzStageRotInfo *info = GameGetMzStageRotInfo();

    switch (floor) {
    case MZ_FLOOR_B1: rtv = info->b1_rot_n; break;
    case MZ_FLOOR_1F: rtv = info->f1_rot_n; break;
    case MZ_FLOOR_2F: rtv = info->f2_rot_n; break;
    case MZ_FLOOR_3F: rtv = info->f3_rot_n; break;
    }
    return rtv;
}

/* Returns the cell that is at a place now; GetMzPipe does the same for the pipe. */
// XBOX 0x000fd110 PC 0x004fa950
static const MzRoom *GetMzRoom(int floor, int pos_no)
{
    const MzFloor *f = GetMzFloor(floor);
    int rot_n = GetMzRot(floor);
    if (pos_no >= 0 && pos_no < 8 && f) return &f->room[(rot_n + pos_no) % 8];
    return 0;
}

// XBOX 0x000fd1c0 PC 0x004faa00
static const MzPipe *GetMzPipe(int floor, int pos_no)
{
    const MzFloor *f = GetMzFloor(floor);
    int rot_n = GetMzRot(floor);
    if (pos_no >= 0 && pos_no < 8 && f) return &f->pipe[(rot_n + pos_no) % 8];
    return 0;
}

// XBOX 0x000fd270 PC 0x004faab0
int GameWaterPrisonSceneToFloor(int scene) { return miscMapDataGetFloorNo_mz(scene, sg_vector_zero); }

// XBOX 0x000fd290 PC 0x004faad0
int GameWaterPosToDoor(int floor, int pos_no)
{
    int rtv = -1;

    if (pos_no >= 0 && pos_no < 8) {
        const unsigned char *d[3] = { door_1f, door_2f, door_3f };
        if (floor >= MZ_FLOOR_1F && floor <= MZ_FLOOR_3F) rtv = d[floor - MZ_FLOOR_1F][pos_no];
    }
    return rtv;
}

/* Returns the place of a door in a corridor; -1: it is another door. */
// XBOX 0x000fd2e0 PC 0x004fab20
int GameWaterDoorToPos(int door_index)
{
    int rtv = -1;
    const unsigned char *d[3] = { door_1f, door_2f, door_3f };
    int i;
    int j;

    for (i = 0; i < sizeof(d) / sizeof(d[0]); i++) {
        for (j = 0; j < 8; j++) {
            if (*d[i]++ == door_index) {
                rtv = j;
                break;
            }
        }
    }
    return rtv;
}

// XBOX 0x000fd340 PC 0x004fab80
int GameWaterPosToScene(int floor, int pos_no)
{
    int scene_no = 0;
    const MzRoom *room = GetMzRoom(floor, pos_no);
    if (room) scene_no = room->scene_no;
    return scene_no;
}

// XBOX 0x000fd370 PC 0x004fabb0
int GameWaterSceneToPos(int floor, int scene_no)
{
    int pos_no = -1;
    const MzFloor *f = GetMzFloor(floor);
    int rot_n = GetMzRot(floor);
    int i;

    if (f) {
        for (i = 0; i < 8; i++) {
            if (f->room[(rot_n + i) % 8].scene_no == scene_no) {
                pos_no = i;
                break;
            }
        }
    }
    return pos_no;
}

/* Returns the door that belonged to the cell before anything was turned. */
// XBOX 0x000fd420 PC 0x004fac60
int GameWaterSceneToDoor(int scene)
{
    int door_no = 0;
    int floor = GameWaterPrisonSceneToFloor(scene);
    int i;
    const MzRoom *r;

    for (i = 0; i < 8; i++) {
        r = GetMzRoom(floor, i);
        if (r->scene_no == scene) {
            door_no = r->door_no;
            break;
        }
    }
    return door_no;
}

/* Returns 1 if the water turns the wheel, which makes the light: it has to come down at place 0 or at place 2 of the cellar, but not at both. */
// XBOX 0x000fde60 PC 0x004fb6b0
int GameWaterIsWaterTurbineOk(void)
{
    int is_pos0_ok = GameWaterIsWaterFlow(MZ_FLOOR_B1, 0);
    int is_pos2_ok = GameWaterIsWaterFlow(MZ_FLOOR_B1, 2);
    return is_pos0_ok ^ is_pos2_ok;
}

/* Is there light at a place, provided that the wheel turns? The third floor always has it, a lower one through the holes of all cells above. A place
   of the cellar is taken to be as bright as the cell above it. Whether that one has a hole is not asked, but it makes no difference: the only one
   without, cell 7, is dark in every position of the floors in which the wheel turns. */
// XBOX 0x000f1bd0 PC 0x0044bdd0
static int IsBright3F(int pos_no) { return 1; }

// XBOX 0x000fd470 PC 0x004facb0
static int IsBright2F(int pos_no)
{
    const MzRoom *room_f3 = GetMzRoom(MZ_FLOOR_3F, pos_no);
    return room_f3 ? room_f3->is_hole && IsBright3F(pos_no) : 0;
}

// XBOX 0x000fd4b0 PC 0x004facf0
static int IsBright1F(int pos_no)
{
    const MzRoom *room_f2 = GetMzRoom(MZ_FLOOR_2F, pos_no);
    return room_f2 ? room_f2->is_hole && IsBright2F(pos_no) : 0;
}

// XBOX 0x000fd500 PC 0x004fad40
static int IsBrightB1(int pos_no)
{
    int rtv = 0;

    switch (pos_no) {
    case 0: rtv = IsBright1F(0); break;
    case 1: rtv = IsBright1F(2); break;
    case 2: rtv = IsBright1F(5); break;
    case 3: rtv = IsBright1F(7); break;
    }
    return rtv;
}

// XBOX 0x00073670 PC 0x00401010
static int IsBrightDummy(int pos_no) { return 0; }

/* Returns 1 if the wheel turns and light comes into this cell or cellar room. */
// XBOX 0x000fdea0 PC 0x004fb6f0
int GameWaterIsBright(int scene_no)
{
    int rtv = 0;
    int floor;
    int pos_no;

    static int (*is_bright[6])(int) = { IsBrightDummy, IsBrightB1, IsBright1F, IsBright2F, IsBright3F, IsBrightDummy };
    if (GameWaterIsWaterTurbineOk()) {
        floor = GameWaterPrisonSceneToFloor(scene_no);
        pos_no = GameWaterSceneToPos(floor, scene_no);
        if (pos_no != -1) rtv = is_bright[floor](pos_no);
    }
    return rtv;
}

// XBOX 0x000fd6b0 PC 0x004faef0
int GameWaterIsHole(int scene)
{
    int rtv = 0;
    int floor = GameWaterPrisonSceneToFloor(scene);
    int pos_no = GameWaterSceneToPos(floor, scene);
    const MzRoom *r;

    if (pos_no != -1) {
        r = GetMzRoom(floor, pos_no);
        if (r) rtv = r->is_hole;
    }
    return rtv;
}

// XBOX 0x000fd700 PC 0x004faf40
int GameWaterIsRotScene(int scene)
{
    int rtv = 0;
    int floor = GameWaterPrisonSceneToFloor(scene);
    int pos_no;

    if (floor == MZ_FLOOR_2F || floor == MZ_FLOOR_3F) {
        pos_no = GameWaterSceneToPos(floor, scene);
        if (pos_no != -1) rtv = 1;
    }
    return rtv;
}

/* Returns the cell that was at a place at first; -1: none. */
// XBOX 0x000fd740 PC 0x004faf80
int GameWaterGetDefaultRotScene(int floor, int pos_no)
{
    int rtv = -1;
    const MzFloor *f = GetMzFloor(floor);
    /* BUG (original): 8 is one too many, but the only caller never asks for it */
    if (pos_no >= 0 && pos_no <= 8 && f) rtv = f->room[pos_no].scene_no;
    return rtv;
}

// XBOX 0x000fd7a0 PC 0x004fafe0
int GameWaterIsExistPipe(int floor, int pos_no)
{
    const MzPipe *p = GetMzPipe(floor, pos_no);
    return p ? p->is_exist : 0;
}

int GameWaterIsBrokenPipe(int floor, int pos_no)
{
    const MzPipe *p = GetMzPipe(floor, pos_no);
    return p ? p->is_broken : 0;
}

/* Does water come down through a place? Only at the odd places, and only through whole pipes on this floor and on every floor above. For the cellar:
   does it arrive there? Its four places lie under places 1, 3, 5 and 7 of the first floor. */
// XBOX 0x000fd7c0 PC 0x004fb000
static int IsWaterFlow3F(int pos_no)
{
    int rtv = 0;

    if (!GameWaterIsExistPipe(MZ_FLOOR_3F, pos_no)) return 0;
    if (GameWaterIsBrokenPipe(MZ_FLOOR_3F, pos_no)) return 0;
    switch (pos_no) {
    case 1:
    case 3:
    case 5:
    case 7:
        rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000fd860 PC 0x004fb0a0
static int IsWaterFlow2F(int pos_no)
{
    int rtv = 0;

    if (!GameWaterIsExistPipe(MZ_FLOOR_2F, pos_no)) return 0;
    if (GameWaterIsBrokenPipe(MZ_FLOOR_2F, pos_no)) return 0;
    switch (pos_no) {
    case 1:
    case 3:
    case 5:
    case 7:
        if (IsWaterFlow3F(pos_no)) rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000fd910 PC 0x004fb150
static int IsWaterFlow1F(int pos_no)
{
    int rtv = 0;

    if (!GameWaterIsExistPipe(MZ_FLOOR_1F, pos_no)) return 0;
    if (GameWaterIsBrokenPipe(MZ_FLOOR_1F, pos_no)) return 0;
    switch (pos_no) {
    case 1:
    case 3:
    case 5:
    case 7:
        if (IsWaterFlow2F(pos_no)) rtv = 1;
        break;
    }
    return rtv;
}

// XBOX 0x000fd9c0 PC 0x004fb200
static int IsWaterFlowB1(int pos_no)
{
    int rtv = 0;
    int f1_pos_no = 0;

    switch (pos_no) {
    case 0: f1_pos_no = 1; break;
    case 1: f1_pos_no = 3; break;
    case 2: f1_pos_no = 5; break;
    case 3: f1_pos_no = 7; break;
    }
    if (IsWaterFlow1F(f1_pos_no)) rtv = 1;
    return rtv;
}

// XBOX 0x00073670 PC 0x00401010
static int IsWaterFlowDummy(int pos_no) { return 0; }

#define WATER_IS_ON EVENT_FLAG_CHECK(EVENT_MZ_WATER_ON)

// XBOX 0x000fda20 PC 0x004fb260
int GameWaterIsWaterFlow(int floor, int pos_no)
{
    int rtv = 0;
    static int (*is_water_flow[6])(int) = { IsWaterFlowDummy, IsWaterFlowB1, IsWaterFlow1F, IsWaterFlow2F, IsWaterFlow3F, IsWaterFlowDummy };
    if (WATER_IS_ON && floor >= 0 && floor <= 5 && pos_no != -1) rtv = is_water_flow[floor](pos_no);
    return rtv;
}

/* Returns 1 if water runs out into the corridor at this place: it comes from above, but the pipe here is broken, or there is none because the floor is
   turned by an odd number of places. */
// XBOX 0x000fdf10 PC 0x004fb760
int GameWaterIsWaterLeakage(int floor, int pos_no)
{
    int rtv = 0;
    int upstairs_water = 0;

    if (WATER_IS_ON) {
        switch (floor) {
        case MZ_FLOOR_1F:
            upstairs_water = IsWaterFlow2F(pos_no);
            break;
        case MZ_FLOOR_2F:
            upstairs_water = IsWaterFlow3F(pos_no);
            break;
        case MZ_FLOOR_3F:
            switch (pos_no) {
            case 1:
            case 3:
            case 5:
            case 7:
                upstairs_water = 1;
                break;
            }
            break;
        }
        if (upstairs_water && (GameWaterGetFloorRot(floor) & 1 || GameWaterIsBrokenPipe(floor, pos_no))) rtv = 1;
    }
    return rtv;
}

// XBOX 0x000fda50 PC 0x004fb290
void GameWaterGetPipePos(float *dst, int pipe_no)
{
    if (pipe_no >= 0 && pipe_no < 8) sgVectorCopy(dst, pipe_pos[pipe_no]);
}

// XBOX 0x000fda70 PC 0x004fb2d0
int GameWaterGetFloorRot(int floor) { return GetMzRot(floor); }

// XBOX 0x000fdac0 PC 0x004fb320
void GameWaterInit(void) { mz33_set_continue = 0; }

// XBOX 0x000fdad0 PC 0x004fb330
void GameWaterRotateFloor(int floor, int dir) { SetMzRot(floor, dir); }

/* Returns the cell that is behind a door of the corridor Henry is in now. */
// XBOX 0x000fdb10 PC 0x004fb370
int GameWaterGetNextSceneToRoom(int door_index)
{
    int pos_no;
    int floor;
    int scene = gamew.scene;

    pos_no = GameWaterDoorToPos(door_index);
    floor = GameWaterPrisonSceneToFloor(scene);
    return GameWaterPosToScene(floor, pos_no);
}

// XBOX 0x000fdb50 PC 0x004fb3b0
int GameWaterIsLocked(int scene)
{
    int floor = GameWaterPrisonSceneToFloor(scene);
    int pos_no = GameWaterSceneToPos(floor, scene);
    const MzRoom *r = GetMzRoom(floor, pos_no);
    return r ? r->is_locked : 0;
}

/* Returns the scene into which Henry falls through the hole of a cell; 0: it has no hole. */
// XBOX 0x000fdb90 PC 0x004fb3f0
int GameWaterGetNextSceneUnderHole(int scene)
{
    int next_scene = 0;
    int floor = -1;
    int under_floor = -1;
    int pos_no;

    switch (scene) {
    case SCENE_MZ25_CELL_HOLE:
    case SCENE_MZ28_CELL_HOLE:
    case SCENE_MZ29_CELL_HOLE:
        floor = MZ_FLOOR_3F;
        under_floor = MZ_FLOOR_2F;
        break;
    case SCENE_MZ14_CELL_HOLE:
    case SCENE_MZ15_CELL_HOLE:
    case SCENE_MZ18_CELL_HOLE:
    case SCENE_MZ19_CELL_HOLE:
    case SCENE_MZ20_CELL_HOLE:
        floor = MZ_FLOOR_2F;
        under_floor = MZ_FLOOR_1F;
        break;
    case SCENE_MZ04_CELL_HOLE: next_scene = SCENE_MZ36_CELLAR; break;           /* the first floor does not turn */
    case SCENE_MZ06_CELL_HOLE: next_scene = SCENE_MZ38_CELLAR_LOCK; break;
    case SCENE_MZ09_CELL_HOLE: next_scene = SCENE_MZ37_CELLAR; break;
    }
    if (!next_scene) {
        pos_no = GameWaterSceneToPos(floor, scene);
        if (pos_no != -1) next_scene = GameWaterPosToScene(under_floor, pos_no);
    }
    return next_scene;
}

/* Returns 1 for a corridor with water on its floor. */
// XBOX 0x000fdfb0 PC 0x004fb800
int GameWaterIsFloorWet(int scene)
{
    int rtv = 0;
    int i;
    int floor;

    if (WATER_IS_ON) {
        switch (scene) {
        case SCENE_MZ01_CORRIDOR_1F:
        case SCENE_MZ11_CORRIDOR_2F:
        case SCENE_MZ21_CORRIDOR_3F:
            floor = GameWaterPrisonSceneToFloor(scene);
            for (i = 0; i < 8; i++) rtv |= GameWaterIsWaterLeakage(floor, i);
            break;
        }
    }
    return rtv;
}

/* The water that runs out of the pipes into a corridor, with its sound. */
// XBOX 0x000fe000 PC 0x004fb850
static void GameWaterEffectFallWater(int floor)
{
    int i;
    int cnt = 0;
    int eff_num;
    sgVec4 pos;

    for (i = 0; i < sizeof(pipe_se) / sizeof(pipe_se[0]); i++) {
        pipe_se[i].pipe_no = -1;
        pipe_se[i].slot = -1;
    }
    for (i = 0; i < 8; i++) {
        if (GameWaterIsWaterLeakage(floor, i)) {
            GameWaterGetPipePos(pos, i);
            pos[1] -= 180.0f;
            for (eff_num = 0; eff_num < 3; eff_num++) FallWaterParticle_PipeOpen(pos, 30.000002f, 0.0f);
            if (cnt < 4) {
                pipe_se[cnt].pipe_no = i;
                pipe_se[cnt].slot = sfSePosCallEx(SE_FALL_WATER, 1.0f, pos, 0, 0, 4000.0f, 1);
            }
            cnt++;
        }
    }
}

/* in every frame: the sounds stay at their places while the listener moves */
// XBOX 0x000fe100 PC 0x004fb950
static void GameWaterFallWaterSeUpdate(int floor)
{
    int i;
    int cnt = 0;
    sgVec4 pos;

    for (i = 0; i < 8; i++) {
        if (GameWaterIsWaterLeakage(floor, i)) {
            GameWaterGetPipePos(pos, i);
            pos[1] -= 180.0f;
            if (cnt < 4 && pipe_se[cnt].pipe_no == i) {
                sfSePosChangeEx(SE_FALL_WATER, 1.0f, pos, 0, 0, 4000.0f, pipe_se[cnt].slot);
            }
            cnt++;
        }
    }
}

/* the water that falls down to the cellar, scene 32 */
// XBOX 0x000fdc40 PC 0x004fb4a0
static void GameWaterEffectFallWaterFromCeiling(void)
{
    int i;
    int cnt = 0;
    int eff_num;
    sgVec4 pos;

    for (i = 0; i < sizeof(pipe_se) / sizeof(pipe_se[0]); i++) {
        pipe_se[i].pipe_no = -1;
        pipe_se[i].slot = -1;
    }
    for (i = 0; i < sizeof(water_fall_pos) / sizeof(water_fall_pos[0]); i++) {
        if (GameWaterIsWaterFlow(MZ_FLOOR_B1, i)) {
            sgVectorCopy(pos, water_fall_pos[i]);
            pos[1] -= 20.0f;
            for (eff_num = 0; eff_num < 4; eff_num++) FallWaterParticle_PipeOpen(pos, 30.000002f, 1000.0f);
            pos[1] = -440.0f;
            if (cnt < 4) {
                pipe_se[cnt].pipe_no = i;
                pipe_se[cnt].slot = sfSePosCallEx(SE_FALL_WATER, 1.0f, pos, 0, 0, 4000.0f, 1);
            }
            cnt++;
        }
    }
}

// XBOX 0x000fdd60 PC 0x004fb5a0
static void GameWaterEffectFallWaterFromCeilingSeUpdate(void)
{
    int i;
    int cnt = 0;
    sgVec4 pos;

    for (i = 0; i < sizeof(water_fall_pos) / sizeof(water_fall_pos[0]); i++) {
        if (GameWaterIsWaterFlow(MZ_FLOOR_B1, i)) {
            sgVectorCopy(pos, water_fall_pos[i]);
            pos[1] = -440.0f;
            if (cnt < 4 && pipe_se[cnt].pipe_no == i) {
                sfSePosChangeEx(SE_FALL_WATER, 1.0f, pos, 0, 0, 4000.0f, pipe_se[cnt].slot);
            }
            cnt++;
        }
    }
}

/* Drops from the ceiling. Once the water runs there are twice as many, and with is_ripple_ok they make rings on the floor. */
// XBOX 0x000fddf0 PC 0x004fb640
static void GameWaterEffectDropLiquid(int is_ripple_ok)
{
    int num = 1;
    int ripple = 0;
    int eff_num;

    if (WATER_IS_ON) {
        num = 2;
        if (is_ripple_ok) ripple = 1;
    }
    for (eff_num = 0; eff_num < num; eff_num++) DropLiquid_MzDropWater(ripple);
}

/* While Henry looks through a peephole the ladder's shadow is put out of sight (ev_water0_okimono.c). */
// XBOX 0x000fde30 PC 0x004fb680
void GameWaterPeepingFlagOn(void) { peeping = 1; }

// XBOX 0x000fde40 PC 0x004fb690
void GameWaterPeepingFlagOff(void) { peeping = 0; }

// XBOX 0x000fde50 PC 0x004fb6a0
int GameWaterIsPeeping(void) { return peeping; }

/* A scene begins: the brighter map if there is light, and the scene's water. */
// XBOX 0x000fe1a0 PC 0x004fba00
void GameWaterSceneInit(void)
{
    int floor;
    void *data;
    int scene = gamew.scene;
    static const unsigned int mz_bright_scene[44] = {           /* the scenes' maps when there is light: file numbers */
        0, FILE_MZ01, FILE_MZ02, FILE_MZ03, FILE_MZ04, FILE_MZ05, FILE_MZ06, FILE_MZ07, FILE_MZ08, FILE_MZ09, FILE_MZ10,
        FILE_MZ11, FILE_MZ12, FILE_MZ13, FILE_MZ14, FILE_MZ15, FILE_MZ16, FILE_MZ17, FILE_MZ18, FILE_MZ19, FILE_MZ20, FILE_MZ21,
        FILE_MZ22, FILE_MZ23, FILE_MZ24, FILE_MZ25, FILE_MZ26, FILE_MZ27, FILE_MZ28, FILE_MZ29, FILE_MZ30, FILE_MZ31, FILE_MZ32,
        FILE_MZ33, FILE_MZ34, FILE_MZ35, FILE_MZ36, FILE_MZ37, FILE_MZ38, FILE_MZ39, FILE_MZ40, FILE_MZ41, FILE_MZ42, FILE_MZ43,
    };

    if (GameWaterIsBright(scene)) {
        data = sfFileArcGetAddress(mz_bright_scene[scene]);
        if (data) GameCommonSetModelData(data);
    }
    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
    case SCENE_MZ11_CORRIDOR_2F:
    case SCENE_MZ21_CORRIDOR_3F:
        floor = GameWaterPrisonSceneToFloor(scene);
        GameWaterEffectFallWater(floor);
        GameWaterEffectDropLiquid(1);
        break;
    case SCENE_MZ31_TOWER: WaterRipple_Btm_mz31(0); break;
    case SCENE_MZ32_WATER_WHEEL: GameWaterEffectFallWaterFromCeiling(); break;
    case SCENE_MZ33_TOWER_TOP: WaterRipple_Top_mz33(0); break;
    case SCENE_MZ35_CELLAR_MIDDLE:
    case SCENE_MZ37_CELLAR: GameWaterEffectDropLiquid(1); break;
    case SCENE_MZ36_CELLAR:
    case SCENE_MZ38_CELLAR_LOCK: GameWaterEffectDropLiquid(0); break;
    case SCENE_MZ39_CELLAR_LAST:
        GameWaterEffectDropLiquid(0);
        WaterFloor_SceneInit_mz39(0);
        break;
    }

    gamew.fog_effect_off = 0;
    if (scene == SCENE_MZ32_WATER_WHEEL) gamew.fog_effect_off = 1;
    if (StageInfoIsLatterHalf() && (scene == SCENE_MZ01_CORRIDOR_1F || scene == SCENE_MZ11_CORRIDOR_2F || scene == SCENE_MZ21_CORRIDOR_3F)) {
        gamew.fog_effect_off = 1;
    }
    GameWaterPeepingFlagOff();
    if (gamew.scene == SCENE_MZ43_SECOND_START && mz33_set_continue) {
        GameSetContinue();
        mz33_set_continue = 0;
    }
}

/* scene 33: the gate is open, and the water shoots out of it */
static int fallwater_effect_check(void) { return gamew.scene == SCENE_MZ33_TOWER_TOP && EVENT_FLAG_CHECK(EVENT_MZ_GATE_OPEN); }

static void fallwater_effect_set(void)
{
    FallWaterParticle_SuimonOpen4();
    FallWaterParticle_SuimonOpen4();
    FallWaterParticle_SuimonOpen4();
    sfSeCallEx(SE_SLUICE, 1.0f, 0.0f, 0, 1);
}

/* a frame of the scene */
// XBOX 0x000fe320 PC 0x004fbb80
void GameWaterMain(void)
{
    int floor;
    int scene = gamew.scene;

    sfStepPush();
    switch (sfStepGet()) {
    case GATE_WATER_STEP_WAIT:                  /* once in each visit to scene 33, as soon as the gate is open */
        if (fallwater_effect_check()) {
            fallwater_effect_set();
            sfStepUp();
        }
        break;
    }
    sfStepPop();

    switch (scene) {
    case SCENE_MZ01_CORRIDOR_1F:
    case SCENE_MZ11_CORRIDOR_2F:
    case SCENE_MZ21_CORRIDOR_3F:
        floor = GameWaterPrisonSceneToFloor(scene);
        GameWaterFallWaterSeUpdate(floor);
        break;
    case SCENE_MZ32_WATER_WHEEL: GameWaterEffectFallWaterFromCeilingSeUpdate(); break;
    }
}

/* ORDER: 20 bytes that nothing uses (0xc91d64; on the PC 24 at the place in the name). Whose they are and what stood there is not known
   (docs/evidence.md). */
static int unused_107c138[5] = { 0 };
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
