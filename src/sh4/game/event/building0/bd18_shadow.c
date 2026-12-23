/* sh4/game/event/building0/bd18_shadow.c: in scene 18 the shadows were to be the darker the nearer the player is to the light
   that throws them. Without effect on the PC, where the density is not used (ShadowDraw in sf_shadow.c). */
#include "ev_building0.h"
#include "sg_light.h"

// PC 0x004db250
static void bd18ShadowControlDestruct(sfObj *obj)
{
    GameShadowDensitySetDisable();
}

/* 0 where the light is gone to 1 where it begins to fade */
// PC 0x004db260
static float GetIntensityLinear(sgLight *light, float *pos)
{
    float a, b;
    float f_start, f_end;
    float r, s;
    sgVec4 v;

    f_start = light->start;
    f_end = light->end;
    a = 1.0f / (f_start - f_end);
    b = -(a * f_end);
    sgVector3Sub(v, sgLightPosition(light), pos);
    r = sgVector3Length(v);
    s = r * a + b;
    if (s < 0.0f) return 0.0f;
    if (s > 1.0f) return 1.0f;
    return s;
}

// PC 0x004db300
void bd18ShadowControl(sfObj *obj)
{
    sgLight *lt;
    sgVec4 pl_pos;
    float intensity;

    switch (obj->step) {
    case 0:
        sfObjSetDestructor(obj, bd18ShadowControlDestruct);
        obj->step++;
    /* fall through */
    case 1:
        break;
    default:
        return;
    }
    sgVectorCopy(pl_pos, player_ext_info[0].pos);
    sfLightSetTargetPos(pl_pos);
    lt = sfLightCurrentShadowLight();
    if (!lt) {
        GameShadowDensitySet(48);
        return;
    }
    if (sgLightGetType(lt) == SG_LIGHT_DIRECTIONAL) {
        GameShadowDensitySet(48);
        return;
    }
    intensity = sgLightIntensityFromPosition(lt, pl_pos);
    intensity = GetIntensityLinear(lt, pl_pos);
    GameShadowDensitySet(intensity * 96.0f);
}
