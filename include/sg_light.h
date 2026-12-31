/* sglib/light/sg_light.c: a light, as the game describes it. It shines only when it is handed on: by sf_light.c (sf_geometry.h) or straight to a renderer
   (sgTERenderLightAdd, sgEMRenderStateAddLight). The fields' names are the developers' (prototype), the structure's name is ours. */
#ifndef SG_LIGHT_H
#define SG_LIGHT_H
#include "sg_math.h"

/* REFRECT (the developers' spelling): makes only the highlight on a surface */
typedef enum sgLightType {
    SG_LIGHT_NONE, SG_LIGHT_AMBIENT, SG_LIGHT_DIRECTIONAL, SG_LIGHT_POINT, SG_LIGHT_SPOT, SG_LIGHT_REFRECT_DIRECTIONAL, SG_LIGHT_REFRECT_POINT
} sgLightType;

typedef struct sgLight {
    sgVec4 color;                /* 00  red, green, blue; 1: full */
    sgVec4 direction;            /* 10 */
    sgVec4 position;             /* 20 */
    sgLightType type;            /* 30 */
    float start;                 /* 34  distance where the light begins to fade */
    float end;                   /* 38  distance where it is gone */
    float spot_cone_angle;       /* 3c  for SG_LIGHT_SPOT, like the next */
    float falloff_angle;         /* 40 */
    int flag;                    /* 44 */
} sgLight;                       /* 0x50 bytes */
typedef char sgLight_size_check[sizeof(sgLight) == 0x50 ? 1 : -1];
#define SG_LIGHT_SPECULAR 1      /* sgLight.flag: it makes a highlight too */

void sgLightConstruct(sgLight *light);
void sgLightCopy(sgLight *light, sgLight *src);
void sgLightSetType(sgLight *light, sgLightType light_type);
sgLightType sgLightGetType(sgLight *light);
void sgLightSetColor(sgLight *light, float *color);
void sgLightGetColor(sgLight *light, float *color);
float *sgLightColor(sgLight *light);
void sgLightSetDirection(sgLight *light, float *direction);
void sgLightGetDirection(sgLight *light, float *direction);
float *sgLightDirection(sgLight *light);
void sgLightSetPosition(sgLight *light, float *position);
void sgLightGetPosition(sgLight *light, float *position);
float *sgLightPosition(sgLight *light);
void sgLightSetFalloff(sgLight *light, float start, float end);
void sgLightSetSpreadAngle(sgLight *light, float cone_angle);
void sgLightSetSpreadFalloffAngle(sgLight *light, float falloff_angle);
void sgLightSetSpecularOn(sgLight *light);
void sgLightSetSpecularOff(sgLight *light);
int sgLightSpecularStatus(sgLight *light);
float sgLightIntensityFromPosition(sgLight *light, float *pos);        /* how much of it arrives at pos: 0 to 1 */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
