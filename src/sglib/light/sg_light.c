/* sglib/light/sg_light.c: lights (see sg_light.h).
   Merged by the linker with identical functions of other files: sgLightSetType (0x004fe2f0), sgLightGetType (0x004fe300),
   sgLightSetColor (sgQuatCopy, 0x00421a10). sgLightColor has no address of its own that is known. */
#include <string.h>
#include "sg_light.h"

// PC 0x00421420
void sgLightConstruct(sgLight *light)
{
    memset(light, 0, sizeof *light);
    sgLightSetType(light, SG_LIGHT_NONE);
    light->flag |= SG_LIGHT_SPECULAR;
}

// PC 0x004211b0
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

void sgLightSetType(sgLight *light, sgLightType light_type) { light->type = light_type; }
sgLightType sgLightGetType(sgLight *light) { return light->type; }
void sgLightSetColor(sgLight *light, float *color) { sgVectorCopy(light->color, color); }
// PC 0x00421230
void sgLightGetColor(sgLight *light, float *color) { sgVectorCopy(color, light->color); }
float *sgLightColor(sgLight *light) { return light->color; }
// PC 0x00421250
void sgLightSetDirection(sgLight *light, float *direction) { sgVectorCopy(light->direction, direction); }
// PC 0x00421270
void sgLightGetDirection(sgLight *light, float *direction) { sgVectorCopy(direction, light->direction); }
// PC 0x00421290
float *sgLightDirection(sgLight *light) { return light->direction; }
// PC 0x004212a0
void sgLightSetPosition(sgLight *light, float *position) { sgVectorCopy(light->position, position); }
// PC 0x004212c0
void sgLightGetPosition(sgLight *light, float *position) { sgVectorCopy(position, light->position); }
// PC 0x004212e0
float *sgLightPosition(sgLight *light) { return light->position; }
// PC 0x004212f0
void sgLightSetFalloff(sgLight *light, float start, float end) { light->start = start; light->end = end; }
// PC 0x00421310
void sgLightSetSpreadAngle(sgLight *light, float cone_angle) { light->spot_cone_angle = cone_angle; }
// PC 0x00421320
void sgLightSetSpreadFalloffAngle(sgLight *light, float falloff_angle) { light->falloff_angle = falloff_angle; }
// PC 0x00421330
void sgLightSetSpecularOn(sgLight *light) { light->flag |= SG_LIGHT_SPECULAR; }
// PC 0x00421340
void sgLightSetSpecularOff(sgLight *light) { light->flag &= ~SG_LIGHT_SPECULAR; }
// PC 0x00421350
int sgLightSpecularStatus(sgLight *light) { return light->flag & SG_LIGHT_SPECULAR; }

/* How strong the light is at pos: a point light falls off with 1 / distance, 1 at `start` and 0 at `end`; a directional light is the same
   everywhere. For all other kinds it returns 0. */
// PC 0x00421360
float sgLightIntensityFromPosition(sgLight *light, float *pos)
{
    float a;
    float b;
    float f_start;
    float f_end;
    float r;
    float s;
    sgVec4 v;

    switch (sgLightGetType(light)) {
    case SG_LIGHT_POINT:
        f_start = light->start;
        f_end = light->end;
        a = f_start / (f_start - f_end);
        b = -a * f_end;
        sgVector3Sub(v, sgLightPosition(light), pos);
        r = sgVector3Length(v);
        s = b / r + a;
        if (s < 0.0f) return 0.0f;
        if (s > 1.0f) return 1.0f;
        break;
    case SG_LIGHT_DIRECTIONAL:
        s = 1.0f;
        break;
    default:
        s = 0.0f;
        break;
    }
    return s;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
