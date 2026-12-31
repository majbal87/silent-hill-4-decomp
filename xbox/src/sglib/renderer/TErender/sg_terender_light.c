/* sglib/renderer/TErender/sg_terender_light.c: the game's lights (sgLight), turned into the lights of the model drawing code (light.c).
   One light of the game can take two of those: the light itself and its highlight ("reflection"). A light_hold remembers which.
   LightHoldSetType and LightHoldType are inside their callers. */
#define LIGHT_ACCESSORS_ARE_FUNCTIONS   /* see sg_renderer.h */
#include "sg_terender.h"
#include <string.h>

typedef struct LightHold {
    int render_id[2];                         /* 00  the numbers of the lights in light.c; -1: none */
    int vacancy;                              /* 08  1: in use */
    int type;                                 /* 0c  sgLightType */
} LightHold;
static LightHold light_hold[8];

/* The game's code hands these values over the way the result of a function is handed over, not the way a field is: so sglib's light
   header must have had such small functions. */
static __inline float sgLightFalloffStart(sgLight *light) { return light->start; }
static __inline float sgLightFalloffEnd(sgLight *light) { return light->end; }
static __inline float sgLightSpreadAngle(sgLight *light) { return light->spot_cone_angle; }
#define RAD_TO_DEG(r) ((r) * 180.0f / 3.14159265f)

/* how many lights of light.c the hold has; a macro of ours for an expression the code repeats */
#define LIGHT_HOLD_N_IDS(h) ((h).render_id[1] >= 0 ? 2 : ((h).render_id[0] >= 0 ? 1 : 0))

// XBOX 0x00031100 PC 0x0042a170
static int LightHoldGet(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (light_hold[i].vacancy != 1) {
            light_hold[i].vacancy = 1;
            light_hold[i].render_id[0] = -1;
            light_hold[i].render_id[1] = -1;
            return i;
        }
    }
    return -1;
}

/* Gives a hold back. Only the Xbox has this and the next as functions that are called (sgTERenderLightAdd does); the names are ours. */
// XBOX 0x00031140
static void LightHoldRelease(int no)
{
    light_hold[no].vacancy = 0;
    light_hold[no].render_id[0] = -1;
    light_hold[no].render_id[1] = -1;
    light_hold[no].type = SG_LIGHT_NONE;
}

/* notes a light of light.c in the hold: the first, or if there is one already the second */
// XBOX 0x00031170
static void LightHoldAddTEID(int no, int id)
{
    if (light_hold[no].render_id[0] >= 0) light_hold[no].render_id[1] = id;
    else light_hold[no].render_id[0] = id;
}

static void LightHoldSetType(int no, int type) { light_hold[no].type = type; }
static int LightHoldType(int no) { return light_hold[no].type; }

/* a number of light.c that no hold uses */
// XBOX 0x00031190 PC 0x0042a1b0
static int LightHoldAcquireTEID(void)
{
    int i;
    int chk[8];
    int j;

    for (i = 0; i < 8; i++) chk[i] = -1;
    for (i = 0; i < 8; i++) {
        for (j = 0; j < LIGHT_HOLD_N_IDS(light_hold[i]); j++) chk[light_hold[i].render_id[j]] = 1;
    }
    for (i = 0; i < 8; i++) {
        if (chk[i] < 0) return i;
    }
    return -1;
}

// XBOX 0x00031230 PC 0x0042a240
void sgTERenderLightInit(void)
{
    int i;

    LightInit();
    memset(light_hold, 0, sizeof(light_hold));
    for (i = 0; i < 8; i++) {
        LightHoldRelease(i);
    }
}

/* Returns the light's number for sgTERenderLightRemove, or -1 when there is no room.
   BUG (original): a light with a highlight takes two places. If only one is free, -1 is returned, but the light itself stays in the place it got: it goes
   on shining, though it counts as not there, until another light takes the place. docs/faults.md says in which scenes that happens. */
// XBOX 0x00031300 PC 0x0042a280
int sgTERenderLightAdd(sgLight *light)
{
    int no;
    int te_id;
    sgVec4 color;
    sgVec4 dir;
    sgVec4 pos;

    no = LightHoldGet();
    if (no < 0) return -1;
    sgLightGetColor(light, color);
    switch (sgLightGetType(light)) {
    case SG_LIGHT_AMBIENT:
        ktSetAtmosphereAmbient(color[0], color[1], color[2]);
        break;
    case SG_LIGHT_DIRECTIONAL:
        te_id = LightHoldAcquireTEID();
        if (te_id < 0) {
            LightHoldRelease(no);
            return -1;
        }
        LightHoldAddTEID(no, te_id);
        sgLightGetDirection(light, dir);
        LightSetParallel(te_id, dir, color);
        LightHoldSetType(no, SG_LIGHT_DIRECTIONAL);
        if (sgLightSpecularStatus(light)) {
            te_id = LightHoldAcquireTEID();
            if (te_id < 0) {
                LightHoldRelease(no);
                return -1;
            }
            LightHoldAddTEID(no, te_id);
            LightSetReflection(te_id, dir, color);
        }
        break;
    case SG_LIGHT_REFRECT_DIRECTIONAL:
        te_id = LightHoldAcquireTEID();
        if (te_id < 0) {
            LightHoldRelease(no);
            return -1;
        }
        LightHoldAddTEID(no, te_id);
        sgLightGetDirection(light, dir);
        LightSetReflection(te_id, dir, color);
        LightHoldSetType(no, SG_LIGHT_REFRECT_DIRECTIONAL);
        break;
    case SG_LIGHT_POINT:
        te_id = LightHoldAcquireTEID();
        if (te_id < 0) {
            LightHoldRelease(no);
            return -1;
        }
        LightHoldAddTEID(no, te_id);
        sgLightGetPosition(light, pos);
        LightSetPoint(te_id, pos, color, sgLightFalloffStart(light), sgLightFalloffEnd(light));
        LightHoldSetType(no, SG_LIGHT_POINT);
        if (sgLightSpecularStatus(light)) {
            te_id = LightHoldAcquireTEID();
            if (te_id < 0) {
                LightHoldRelease(no);
                return -1;
            }
            LightHoldAddTEID(no, te_id);
            LightSetReflection(te_id, sg_vector_unit_y, color);
        }
        break;
    case SG_LIGHT_REFRECT_POINT:
        te_id = LightHoldAcquireTEID();
        if (te_id < 0) {
            LightHoldRelease(no);
            return -1;
        }
        LightHoldAddTEID(no, te_id);
        sgLightGetPosition(light, pos);
        LightSetReflection(te_id, sg_vector_unit_y, color);
        LightSetPos(te_id, pos);
        LightHoldSetType(no, SG_LIGHT_REFRECT_POINT);
        break;
    case SG_LIGHT_SPOT:
        te_id = LightHoldAcquireTEID();
        if (te_id < 0) {
            LightHoldRelease(no);
            return -1;
        }
        /* BUG (original): the number is not written into the hold, so it counts as free. The light's own highlight, or the next light, takes the same
           number and overwrites this one; without either, sgTERenderLightRemove leaves it burning. No effect: sf_light.c hands in no spot light. */
        sgLightGetPosition(light, pos);
        sgLightGetDirection(light, dir);
        LightSetSpot(te_id, pos, dir, color, sgLightFalloffStart(light), sgLightFalloffEnd(light),
                     1.0f - RAD_TO_DEG(sgLightSpreadAngle(light)) / 180.0f,
                     1.0f - RAD_TO_DEG(sgLightSpreadAngle(light)) / 180.0f);
        LightHoldSetType(no, SG_LIGHT_SPOT);
        if (sgLightSpecularStatus(light)) {
            te_id = LightHoldAcquireTEID();
            if (te_id < 0) {
                LightHoldRelease(no);
                return -1;
            }
            LightHoldAddTEID(no, te_id);
            LightSetReflection(te_id, dir, color);
        }
        break;
    }
    LightUpdateInfoByScene();
    return no;
}

// XBOX 0x000315f0 PC 0x0042a620
void sgTERenderLightUpdateByScene(void) { LightUpdateInfoByScene(); }

/* Before a model is drawn: the highlights of point lights are aimed from the light at the model's first bone, and fade with distance.
   BUG (original): it does not work for SG_LIGHT_REFRECT_POINT, a highlight without a light. There l_base is the highlight itself, and its f_end is 0
   (LightSetReflection). So r becomes 1 and the color 0: it never shines. No effect: no light file and no demo of the game has such a light. */
// XBOX 0x00031600 PC 0x0042a630
void sgTERenderLightUpdateByPos(sgTEModel *model)
{
    int lno;
    sgVec4 pos;
    sgVec4 l_pos;
    sgVec4 v;
    int type;
    float r;
    float d;
    float rt;
    Light *l;
    Light *l_base;
    int teid;
    int base_id;

    sgVectorCopy(pos, model->matrices[0][3]);
    for (lno = 0; lno < 8; lno++) {
        type = LightHoldType(lno);
        l = 0;
        if (type == SG_LIGHT_POINT || type == SG_LIGHT_SPOT) {
            teid = light_hold[lno].render_id[1];
            if (teid < 0) continue;
            l = LightPointer(teid);
            base_id = light_hold[lno].render_id[0];         /* MATCH: through a variable; without it the registers of the calls below shift by one */
            l_base = LightPointer(base_id);
        }
        if (type == SG_LIGHT_REFRECT_POINT) {
            teid = light_hold[lno].render_id[0];
            if (teid < 0) continue;
            l = LightPointer(teid);
            l_base = LightPointer(teid);
        }
        if (l == 0) continue;
        sgVectorCopy(l_pos, LightPos(l_base));
        sgVector3Sub(v, pos, l_pos);
        d = sgVector3Length(v);
        sgVector3Normalize(v, v);
        v[3] = 0.0f;
        sgVectorCopy(LightDir(l), v);
        r = sgMathClampF(d / l_base->f_end, 0.0f, 1.0f);
        rt = 1.0f - r;
        rt = rt * rt;
        sgVectorScale(l->color, l_base->color, rt);
    }
    LightUpdateInfoByScene();
}

// XBOX 0x00031760 PC 0x0042a800
void sgTERenderLightRemove(int lignt_id)
{
    int i;

    for (i = 0; i < LIGHT_HOLD_N_IDS(light_hold[lignt_id]); i++) {
        if (light_hold[lignt_id].render_id[i] >= 0) LightDelete(light_hold[lignt_id].render_id[i]);
    }
    LightHoldRelease(lignt_id);
    LightUpdateInfoByScene();
}

// XBOX 0x000317e0 PC 0x0042a880
void sgTERenderLightRemoveAll(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (light_hold[i].vacancy == 1) sgTERenderLightRemove(i);
    }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
