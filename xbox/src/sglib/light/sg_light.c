/* sglib/light/sg_light.c: lights (see sg_light.h).
   Three of the small functions have no place of their own in the Xbox program: the linker made each one with identical functions of other files.
   Their places are those of the kept copies, found by their bytes and by who calls them (UpdateLightStatus of sg_emrender.c calls all three):
   sgLightGetType at 0xd2bb0, sgLightColor at 0x11aa70, sgLightDirection at 0x24090. */
#include <string.h>
#include "sg_light.h"

// XBOX 0x000276a0 PC 0x00421420
void sgLightConstruct(sgLight *light)
{
    memset(light, 0, sizeof *light);
    sgLightSetType(light, SG_LIGHT_NONE);
    light->flag |= SG_LIGHT_SPECULAR;
}

// XBOX 0x00027460 PC 0x004211b0
void sgLightCopy(sgLight *light, sgLight *src)
{
    sgVectorCopy(light->color, src->color);
    sgVectorCopy(light->direction, src->direction);
    sgVectorCopy(light->position, src->position);
    light->type = src->type;
    light->start = src->start;
    light->end = src->end;
    light->spot_cone_angle = src->spot_cone_angle;
    light->falloff_angle = src->falloff_angle;
    light->flag = src->flag;
}

// XBOX 0x000274c0
void sgLightSetType(sgLight *light, sgLightType light_type) { light->type = light_type; }
// XBOX 0x000d2bb0
sgLightType sgLightGetType(sgLight *light) { return light->type; }
// XBOX 0x000274d0
void sgLightSetColor(sgLight *light, float *color) { sgVectorCopy(light->color, color); }
// XBOX 0x000274e0 PC 0x00421230
void sgLightGetColor(sgLight *light, float *color) { sgVectorCopy(color, light->color); }
// XBOX 0x0011aa70
float *sgLightColor(sgLight *light) { return light->color; }
// XBOX 0x00027500 PC 0x00421250
void sgLightSetDirection(sgLight *light, float *direction) { sgVectorCopy(light->direction, direction); }
// XBOX 0x00027510 PC 0x00421270
void sgLightGetDirection(sgLight *light, float *direction) { sgVectorCopy(direction, light->direction); }
// XBOX 0x00024090 PC 0x00421290
float *sgLightDirection(sgLight *light) { return light->direction; }
// XBOX 0x00027530 PC 0x004212a0
void sgLightSetPosition(sgLight *light, float *position) { sgVectorCopy(light->position, position); }
// XBOX 0x00027540 PC 0x004212c0
void sgLightGetPosition(sgLight *light, float *position) { sgVectorCopy(position, light->position); }
// XBOX 0x00027560 PC 0x004212e0
float *sgLightPosition(sgLight *light) { return light->position; }
// XBOX 0x00027570 PC 0x004212f0
void sgLightSetFalloff(sgLight *light, float start, float end) { light->start = start; light->end = end; }
// XBOX 0x00027590 PC 0x00421310
void sgLightSetSpreadAngle(sgLight *light, float cone_angle) { light->spot_cone_angle = cone_angle; }
// XBOX 0x000275a0 PC 0x00421320
void sgLightSetSpreadFalloffAngle(sgLight *light, float falloff_angle) { light->falloff_angle = falloff_angle; }
// XBOX 0x000275b0 PC 0x00421330
void sgLightSetSpecularOn(sgLight *light) { light->flag |= SG_LIGHT_SPECULAR; }
// XBOX 0x000275c0 PC 0x00421340
void sgLightSetSpecularOff(sgLight *light) { light->flag &= ~SG_LIGHT_SPECULAR; }
// XBOX 0x000275d0 PC 0x00421350
int sgLightSpecularStatus(sgLight *light) { return light->flag & SG_LIGHT_SPECULAR; }

/* How strong the light is at pos: a point light falls off with 1 / distance, 1 at `start` and 0 at `end`; a directional light is the same
   everywhere. For all other kinds it returns 0. */
// XBOX 0x000275e0 PC 0x00421360
float sgLightIntensityFromPosition(sgLight *light, float *pos)
{
    float a;
    float b;
    float f_start;
    float f_end;
    float r;
    sgVec4 v;

    switch (sgLightGetType(light)) {
    case SG_LIGHT_POINT:
        f_start = light->start;
        f_end = light->end;
        a = f_start / (f_start - f_end);
        b = -a * f_end;
        sgVector3Sub(v, sgLightPosition(light), pos);
        r = sgVector3Length(v);
        return sgMathClampF(b / r + a, 0.0f, 1.0f);
    case SG_LIGHT_DIRECTIONAL:
        return 1.0f;
    }
    return 0.0f;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
