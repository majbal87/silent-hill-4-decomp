/* sh4/game/gamemain/camera/game_camera_base.c: what the camera in Henry's flat is built on. Of cambw only fov, focalLength, lookAtHeight and
   run are used, all by game_camera_3ldk.c; the camera of the other stages does without it. */
#include "game_camera.h"

/* XBOX: a constant here (0x204e40, among the program's constants); the PC program has it among the variables. */
const sgVec4 CAM_BASE_UP = { 0.0f, -1.0f, 0.0f, 0.0f };         /* the game's y axis points down */
_cameraBaseWork cambw;
/* STAND-IN: the program has 36 bytes here that nothing uses. The function is never called; without it cambd_color would get no place. The second lies at
   0xc993e4; the number in its name is the PC's place. */
static struct { unsigned int r, g, b, a; } cambd_color;
static int unused_1084a50[5] = { 0 };
static void unused_camera_base(void) { cambd_color.r = 0; }

// XBOX 0x00108480 PC 0x00506ec0
_cameraBaseWork *camBaseInit(void)
{
    sfCameraInit();
    memset(&cambw, 0, sizeof cambw);
    cambw.gameW = &gamew;
    cambw.playerW = gamew.player;
    sgVectorCopy(cambw.up, CAM_BASE_UP);
    return &cambw;
}

/* the vector of length len in the direction rot (x: above 0 is down, y: sideways) */
// XBOX 0x001084d0 PC 0x00506f20
void camBaseMakeLookAt(float *dst, float *rot, float len)
{
    float xzLen;
    xzLen = len * sgMathCosF(rot[0]);
    dst[0] = xzLen * sgMathSinF(rot[1]);
    dst[1] = len * sgMathSinF(rot[0]);
    dst[2] = xzLen * sgMathCosF(rot[1]);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
