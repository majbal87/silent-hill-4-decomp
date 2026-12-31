/* pc/kt_scene.c: the scene of Konami's own library "kt": fog, ambient light, clipping distances, screen size and
   the world-to-view matrix in one structure. On the PC other files read only the fog (fog_col, fog_a, fog_b) and the ambient light: those
   that draw models, and en_packet.c. The rest is set and never asked for. There is no prototype source for this file; the
   names are the developers', from the prototype's symbol table, where the functions stand in the same order, and the structure is
   in the prototype's debug data (include/sg_terender.h). ktGetSceneContext gives 0, as in the prototype; the linker made it one
   with the many other functions that do (0x401010). */
// FLAGS /Ob0 /Og-
/* These settings because the small setters stay calls here and the functions stand in the order of the source. One source file for each
   function would give the same (docs/stand-ins.md). */
#include "sg_terender.h"
#include <string.h>

#pragma optimize("g", on)

ktSceneGlobalWork kt_scene_global_work;

// PC 0x00575b30
void ktClearLight(void)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->light = 0;
    scene->light_n = 0;
}

/* gives 0 in the prototype too; ktInitScene hands that on to ktInitSceneContext, which does not use it */
// PC 0x00401010
ktScene *ktGetSceneContext(void) { return 0; }

// PC 0x00575b40
void ktInitScene(void)
{
    memset(&kt_scene_global_work, 0, sizeof(kt_scene_global_work));
    ktInitSceneContext(ktGetSceneContext());
}

// PC 0x00575b60
void ktInitSceneContext(ktScene *scene)
{
    kt_scene_global_work.current.is_change = 1;
    ktSetFogPower(255);
    ktSetFogColor(0.0f, 0.0f, 0.0f);
    ktSetFogNearFar(100000, 200000);
    ktSetProjection(512);
    ktSetCrtSize(640, 448);
    ktSetFoceClipSize(640, 448);
    ktSetNearClip(128);
    ktSetFarClip(200000);
    ktClearLight();
    ktSetZBuffMinMax(1, 0xffff);
    ktSetAtmosphereAmbient(0.3f, 0.3f, 0.3f);
}

/* kept as blue, green, red */
// PC 0x00575bf0
void ktSetFogColor(float r, float g, float b)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->fog_col.x = b;
    scene->fog_col.y = g;
    scene->fog_col.z = r;
}

/* fog_a and fog_b: what is left of a point's own color at a depth is fog_a + fog_b / depth (the vertex shaders vs_skin... work it out so):
   all of it at fog_near, 1 - fog_pow / 255 at fog_far. In the game these two values do not last: sfSceneSetFogPower (sf_scene.c) puts its own in
   their place right after the call, because there the fog has a strength at fog_near too. */
// PC 0x00575c10
void ktSetFogNearFar(int fog_near, int fog_far)
{
    ktScene *scene = &kt_scene_global_work.current;
    float pow = scene->fog_pow;
    float d;
    float inv;

    scene->fog_near = fog_near;
    scene->fog_far = fog_far;
    d = (float)(fog_far - fog_near);
    if (d == 0.0f) inv = 1.0f;
    else inv = 1.0f / d;
    scene->fog_a = ((1.0f - (float)(fog_near + fog_far) * inv) * pow * 0.5f + (255.0f - pow)) * (1.0f / 255.0f);
    scene->fog_b = (float)fog_near * (float)fog_far * inv * pow * (1.0f / 255.0f);
}

// PC 0x00575cb0
void ktSetFogPower(int power)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->fog_pow = power;
    ktSetFogNearFar(scene->fog_near, scene->fog_far);
}

// PC 0x00575cd0
void ktSetProjection(int projection)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->projection = projection;
}

// PC 0x00575cf0
void ktSetCrtSize(int width, int height)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->width = width;
    scene->height = height;
}

// PC 0x00575d10
void ktSetNearClip(int near_clip)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->near_clip = near_clip;
}

// PC 0x00575d30
void ktSetFarClip(int far_clip)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->far_clip = far_clip;
}

// PC 0x00575d50
void ktSetZBuffMinMax(int z_min, int z_max)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->z_min = z_min;
    scene->z_max = z_max;
}

// PC 0x00575d70
void ktSetAtmosphereAmbient(float r, float g, float b)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->ambi.x = r;
    scene->ambi.y = g;
    scene->ambi.z = b;
    scene->ambi.w = 1.0f;
}

// PC 0x00575da0
void ktSetFoceClipSize(int width, int height)
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    scene->clip_width = width;
    scene->clip_height = height;
}

// PC 0x00575dc0
void ktSetWorldViewMatrix(float wvm[4][4])
{
    ktScene *scene = &kt_scene_global_work.current;

    scene->is_change = 1;
    memcpy(scene->wv, wvm, sizeof(scene->wv));
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
