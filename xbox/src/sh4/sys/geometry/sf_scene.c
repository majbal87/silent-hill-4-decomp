/* sh4/sys/geometry/sf_scene.c: the fog of a scene (see sf_geometry.h). The renderers have their own fog; this file keeps them equal. */
#include "sf_geometry.h"
#include "sg_terender.h"
#include "sys_env.h"


static struct {                                              /* unnamed in the prototype */
    u8 fog_color[4];                                         /* 00 */
    float fog_near;                                          /* 04 */
    float fog_far;                                           /* 08 */
    u8 fog_near_pow;                                         /* 0c */
    u8 fog_far_pow;                                          /* 0d */
    int fog_enable;                                          /* 10 */
    float fog_a;                                             /* 14 at distance z, fog_a + fog_b / z is left of a thing, 0 to 1 */
    float fog_b;                                             /* 18 */
} scene_work;

// XBOX 0x0015aff0 PC 0x0055e5c0
void sfSceneInit(void)
{
    sgQzero(&scene_work, sizeof(scene_work));
    scene_work.fog_far = 1.0f;
    sfSceneSetFogEnable(0);
    sfFrameSetFlag(0);
}

// XBOX 0x0015af90 PC 0x0055e560
void sfSceneSetFogEnable(int use_fog)
{
    if (!use_fog) {
        sgEMRenderStateSetFogEnable(0);
        sfSceneSetFogPower(0.0f, 0, 1.0f, 0);
    } else {
        sgEMRenderStateSetFogEnable(1);
        sfSceneSetFogPower(scene_work.fog_near, scene_work.fog_near_pow, scene_work.fog_far, scene_work.fog_far_pow);
    }
    scene_work.fog_enable = use_fog;
}

// XBOX 0x0015ad40 PC 0x0055e330
int sfSceneFogIsEnable(void) { return scene_work.fog_enable; }

// XBOX 0x0015ad50 PC 0x0055e340
void sfSceneSetFogColor(u8 *fog_color)
{
    sgEMRenderStateSetFogColor(fog_color);
    ktSetFogColor(fog_color[0], fog_color[1], fog_color[2]);
    scene_work.fog_color[0] = fog_color[0];
    scene_work.fog_color[1] = fog_color[1];
    scene_work.fog_color[2] = fog_color[2];
}

// XBOX 0x0015adb0 PC 0x0055e3a0
void sfSceneGetFogColor(u8 *fog_color)
{
    fog_color[0] = scene_work.fog_color[0];
    fog_color[1] = scene_work.fog_color[1];
    fog_color[2] = scene_work.fog_color[2];
}

// XBOX 0x0015add0 PC 0x0055e3c0
void sfSceneSetFogPower(float near_, u8 near_pow, float far_, u8 far_pow)
{
    float min, max;                                          /* what is left at near_ and at far_ */
    float a, b;

    scene_work.fog_near = near_;
    scene_work.fog_far = far_;
    scene_work.fog_near_pow = near_pow;
    scene_work.fog_far_pow = far_pow;
    sgEMRenderStateSetFogParam(near_, near_pow, far_, far_pow);
    min = (255.0f - near_pow) / 255.0f;
    max = (255.0f - far_pow) / 255.0f;
    ktSetFogNearFar(near_, far_);
    a = max - near_ * (max - min) / (near_ - far_);
    b = far_ * near_ * (max - min) / (near_ - far_);
    kt_scene_global_work.current.fog_a = a;
    kt_scene_global_work.current.fog_b = b;
    scene_work.fog_a = a;
    scene_work.fog_b = b;
}

// XBOX 0x0015aec0 PC 0x0055e4a0
void sfSceneSetFogParams(sfFogParams *fog_params)
{
    sfSceneSetFogPower(fog_params->near_, fog_params->near_pow, fog_params->far_, fog_params->far_pow);
}

// XBOX 0x0015aee0 PC 0x0055e4c0
void sfSceneGetFogParams(sfFogParams *fog_params)
{
    fog_params->near_ = scene_work.fog_near;
    fog_params->near_pow = scene_work.fog_near_pow;
    fog_params->far_ = scene_work.fog_far;
    fog_params->far_pow = scene_work.fog_far_pow;
}

// XBOX 0x0015af10 PC 0x0055e4f0
int sfSceneFogValue(float *pos)
{
    sgVec4 v;
    float z;
    float ff;
    int fi;

    if (!sfSceneFogIsEnable()) return 255;
    sgMatrixRotTransVector3(v, sfCameraWorldViewMatrix(), pos);
    z = v[2];
    ff = scene_work.fog_a + scene_work.fog_b / z;
    fi = ftoi(ff * 255.0f);
    if (fi < 0) return 0;
    if (fi > 255) return 255;
    return fi;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
