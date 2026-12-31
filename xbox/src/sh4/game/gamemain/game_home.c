/* sh4/game/gamemain/game_home.c: what is special in the home world, the apartment house: a telephone. Henry dials its number in scene 7, and then it
   rings in scene 14 until he answers it there. It is heard in every scene of the stage, louder in the neighboring ones, and from the right
   direction. game_common.c calls the four Game... functions; GameHomeMain runs in every frame. */
#include "gamemain.h"
#include "sys_sound.h"
#include "sf_geometry.h"

#define TELEPHONE_SCENE         14

static const float sound_src_l[4] = { 360.0f, -180.0f, 100.0f, 0.0f };     /* the telephone's place in its scene */
static struct {
    int slot;                                   /* 0 always 0, which means: find the sound by its number. What sfSeCallEx returns is not kept */
    int scene;                                  /* 4 always 0: the stage begins before its first scene is set. Read by nobody */
    char is_se_call;                            /* 8 1: it rings */
} game_home_work;

/* The telephone's place in the stage. */
static __inline void GetSoundSourceW(float *dst)
{
    sgVec4 ie14_offset;

    GameGetSceneOffset(ie14_offset, GAME_STAGE_HOME, TELEPHONE_SCENE);
    sgVector3Add(dst, (float *)sound_src_l, ie14_offset);
}

/* The telephone's place in the coordinates of another scene. The Xbox program has no copy of its own: telephone_calc_pan, the first function of this
   file's code (0xf7d80), and the others that use it hold its instructions (the PC has it at 0x4f50b0). */
static void GetSoundSourceL(float *dst, int scene)
{
    sgVec4 sound_src_w;
    sgVec4 offset;

    GameGetSceneOffset(offset, GAME_STAGE_HOME, scene);
    GetSoundSourceW(sound_src_w);
    sgVector3Sub(dst, sound_src_w, offset);
}

/* How loud it is, by scene: full in its own, half in 11, 13 and 15. */
static __inline float GetVolumeRatio(int scene)
{
    static const float tbl[25] = {
        0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.5f, 0.2f,
        0.5f, 1.0f, 0.5f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f
    };
    float rtv = 0.0f;

    if (scene >= 1 && scene < sizeof(tbl) / sizeof(tbl[0])) rtv = tbl[scene];
    return rtv;
}

/* Where the telephone is, seen from the camera: an angle, 0 is straight ahead. */
// XBOX 0x000f7d80 PC 0x004f5130
static float telephone_calc_pan(void)
{
    sgVec4 src;
    sgVec4 cam_pos;
    sgVec4 cam_dir;
    sgVec4 dir;
    float r0;
    float r1;

    GetSoundSourceL(src, gamew.scene);
    sfCameraGetPos(cam_pos);
    sfCameraGetDirZ(cam_dir);
    sgVector3Sub(dir, src, cam_pos);
    r0 = sgMathAtan2F(cam_dir[0], cam_dir[2]);
    r1 = sgMathAtan2F(dir[0], dir[2]);
    return sgMathAngleRegulateF(r1 - r0);
}

// XBOX 0x000f7e40 PC 0x004f51c0
static void telephone_se_call(void)
{
    float vol_ratio = GetVolumeRatio(gamew.scene);

    sfSeCallEx(SE_TELEPHONE_HOME, vol_ratio, telephone_calc_pan(), 0, 1);
}

// XBOX 0x000f7e90 PC 0x004f5210
static void telephone_se_pos_change(void)
{
    float vol_ratio = GetVolumeRatio(gamew.scene);

    sfSeChangeEx(SE_TELEPHONE_HOME, vol_ratio, telephone_calc_pan(), 0, game_home_work.slot);
}

// XBOX 0x000f7ee0 PC 0x004f5260
void GameHomeInit(void)
{
    memset(&game_home_work, 0, sizeof(game_home_work));
    game_home_work.scene = gamew.scene;
}

// XBOX 0x000f7f00 PC 0x004f5280
void GameHomeSceneInit(void)
{
    if (game_home_work.is_se_call) telephone_se_call();
}

// XBOX 0x000f7f50 PC 0x004f5290
void GameHomeMain(void)
{
    if (EVENT_FLAG_CHECK(EVENT_FLAT202_RINGS) && !EVENT_FLAG_CHECK(EVENT_FLAT202_ANSWERED)) {
        if (!game_home_work.is_se_call) {
            telephone_se_call();
            game_home_work.is_se_call = 1;
        }
    }

    if (game_home_work.is_se_call) {
        if (EVENT_FLAG_CHECK(EVENT_FLAT202_ANSWERED)) {
            sfSeStop(SE_TELEPHONE_HOME, game_home_work.slot);
            game_home_work.is_se_call = 0;
        } else {
            telephone_se_pos_change();
        }
    }
}

// XBOX 0x000f7fb0 PC 0x004f52f0
void GameHomeEnd(void)
{
    if (game_home_work.is_se_call) {
        sfSeStop(SE_TELEPHONE_HOME, game_home_work.slot);
        game_home_work.is_se_call = 0;
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
