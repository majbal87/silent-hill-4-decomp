/* sh4/sys/geometry/sf_light.c: the lights of a scene (see sf_geometry.h).

   The game enters a light with sfLightAdd or sfLightAddForShadow and knows it by its id from then on. This file decides which of them really
   shine, because the renderers take only a few:
   - Characters (sgTERender..., 8 places; a light with a highlight takes two). sfLightReflectSceneLight puts in the ambient and the directional
     lights once a frame. For each character that is drawn, sfCharacterDraw gives its place (sfLightSetTargetPos), and sfLightReflectPointLight puts
     in the point lights near it, the nearest first. Spot lights are never put in. sfLightWork.te_id says whether a light is in.
   - Shadows (sgSVRender...). Only one light throws shadows: sfLightGetShadowLightId chooses it for each character.
   - Rooms (sgEMRender..., 8 lights at once). Of the lights of this file only those for which the game calls sfLightActivateForBg.
   For the choice the ids stand in three rankings (rank, point_rank, shadow_rank), sorted by kind of light or by distance.

   One more light belongs to the camera and goes with it (sfLightCameraZLight...). */
#include <string.h>
#include "sf_geometry.h"
#include "sg_terender.h"

/* The order in which the kinds of light are preferred, one number for each sgLightType: the lowest comes first. point_light_priority is never
   used: nobody calls sfLightSortByType with PRI_KIND_POINT. */
#define PRIORITY_LAST 0x7fffffff
#define N_LIGHT_TYPES 7
static int chara_light_priority[N_LIGHT_TYPES] = { PRIORITY_LAST, 1, 2, 4, 6, 3, 5 };
static int shadow_light_priority[N_LIGHT_TYPES] = { PRIORITY_LAST, PRIORITY_LAST, 2, 1, PRIORITY_LAST, PRIORITY_LAST, PRIORITY_LAST };
static int point_light_priority[N_LIGHT_TYPES] = { PRIORITY_LAST, PRIORITY_LAST, PRIORITY_LAST, 1, PRIORITY_LAST, PRIORITY_LAST, PRIORITY_LAST };
enum { PRI_KIND_CHARA, PRI_KIND_SHADOW, PRI_KIND_POINT };    /* which ranking and which of these tables */

/* the camera's light: its direction as seen from the camera, and its color */
static sgVec4 cam_light_dir = { -0.01f, 0.4f, 0.92f, 0.0f };
static sgVec4 cam_light_col = { 0.3515625f, 0.3515625f, 0.3515625f, 0.0f };

typedef struct sfLightMng {
    int num;                                                 /* 0000 lights of both sets; counted, but never read */
    sfLightWork wk[SF_LIGHT_MAX];      /* 0010 */
    sfLightWork shadow_wk[SF_LIGHT_MAX];                     /* 1410 */
    sfLightWork dummy;                                       /* 2810 not used */
    sgLight camera_z;                  /* 28b0 the camera's light; wk holds a copy of it ... */
    u32 camera_light_id;                                     /* 28f8 ... under this id */
    sgVec4 target;                                           /* 28fc the distance of point lights is measured from here */
    u32 rank[SF_LIGHT_MAX];                                  /* 290c ids, sorted by chara_light_priority */
    u32 point_rank[SF_LIGHT_MAX];                            /* 298c the same ids, the nearest point light first */
    u32 shadow_rank[SF_LIGHT_MAX];                           /* 2a0c the shadow lights' ids, sorted by shadow_light_priority, then by distance */
    u8 shadow_light_density;                                 /* 2a8c not used */
} sfLightMng;                                                /* 0x2a90 bytes */
static sfLightMng light_mng;

static __inline int LightIdIsShadow(u32 id) { return id & SF_LIGHT_ID_SHADOW; }

/* Returns 0 if the id is none. A place that no light has taken is returned too: ask LightWorkIsActive. */
static __inline sfLightWork *LightWorkFromId(u32 id)
{
    sfLightWork *top;

    if (id & SF_LIGHT_ID_SHADOW) {
        top = light_mng.shadow_wk;
        id &= ~SF_LIGHT_ID_SHADOW;
    } else {
        top = light_mng.wk;
    }
    if (id < SF_LIGHT_MAX) return top + id;
    return 0;
}

/* MATCH: this form; with the PC's `wk ? wk->is_active : 0` 15 of the file's functions differ */
static __inline int LightWorkIsActive(sfLightWork *wk) { return wk && wk->is_active; }

static __inline int LightPriority(sgLightType type, int pri_kind)
{
    int *priority[3] = { chara_light_priority, shadow_light_priority, point_light_priority };

    if (type >= 0 && type < sizeof(chara_light_priority) / sizeof(chara_light_priority[0])) return priority[pri_kind][type];
    return PRIORITY_LAST;
}

static __inline void LightWorkInit(sfLightWork *wk)
{
    if (wk) {
        sgLightConstruct(&wk->l);
        wk->distance = 10000000.0f;
        wk->is_active = 0;
        wk->id = SF_LIGHT_ID_NONE;
        wk->te_id = -1;
        wk->is_update = 0;
        wk->check_distance = 1;
        wk->is_system = 0;
        wk->is_glow = 0;
    }
}

/* Takes the first free place of a set. Returns 0 if all are taken. On the Xbox this is a function of its own and the two that call it stand in
   their callers; on the PC it is the other way round. */
// XBOX 0x001596f0
static sfLightWork *get_work(sfLightWork *top)
{
    sfLightWork *wk = top;
    int i;

    if (!wk) return 0;
    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (!LightWorkIsActive(wk)) {
            if (wk) wk->is_active = 1;
            wk->te_id = -1;
            return wk;
        }
        wk++;
    }
    return 0;
}

/* PC 0x0055ca80 and 0x0055cac0. The Xbox program has neither as a function: sfLightAdd, sfLightAddForShadow and sfLightCameraZLightAdd load
   the set's address and call get_work at 0x1596f0 themselves. */
static __inline sfLightWork *sfLightGetLightWork(void) { return get_work(light_mng.wk); }
static __inline sfLightWork *sfLightGetLightWorkForShadow(void) { return get_work(light_mng.shadow_wk); }

/* Puts a ball with a radius of 50 cm around a point light into the collision tree. A ghost that touches it throws no shadow
   (EnemySetShadowOffBySphereHit in en_collision.c). The ball stays where the light was when it was added: sfLightUpdate does not move it. */
// XBOX 0x00159730 PC 0x0055cb00
static void sfLightConstructLightHit(sfLightWork *wk)
{
    sfCldObject *cld_obj = &wk->cld;
    sfCldPart *cld_part;
    sgSphere *sphere;

    sfCldObjectConstruct(cld_obj);
    sfCldObjectSetNParts(cld_obj, 1);
    cld_part = sfCldObjectPart(cld_obj, 0);
    if (cld_part) {
        sfCldPartSetType(cld_part, SF_CLD_TYPE_SPHERE);
        sphere = sfCldPartSphere(cld_part);
        sgVectorCopy(sphere->center, sgLightPosition(&wk->l));
        sphere->radius = METER(0.5f);
        sfCldPartSetKind(cld_part, CLD_KIND_SHADOW_LIGHT);
        sfCldEntryObject(cld_obj);
        wk->is_use_cld = 1;
    }
}

static __inline void sfLightDestructLightHit(sfLightWork *wk)
{
    sfCldObject *cld_obj = &wk->cld;

    if (cld_obj) {
        sfCldRemoveObject(cld_obj);
        sfCldObjectDestruct(cld_obj);
    }
    wk->is_use_cld = 0;
}

/* ---------------------------------------------------------------- the camera's light */

/* GameDataSetSceneLightData adds it when the lights of a scene are set up. */
// XBOX 0x0015a970 PC 0x0055df30
void sfLightCameraZLightAdd(void)
{
    sgMat4 vwm;
    sgVec4 light_dir;
    sfLightWork *wk;

    sfCameraGetViewWorldMatrix(vwm);
    sgMatrixMulVector(light_dir, vwm, cam_light_dir);

    sgLightConstruct(&light_mng.camera_z);
    sgLightSetType(&light_mng.camera_z, SG_LIGHT_DIRECTIONAL);
    sgLightSetColor(&light_mng.camera_z, cam_light_col);
    sgLightSetDirection(&light_mng.camera_z, light_dir);

    light_mng.camera_light_id = sfLightAdd(&light_mng.camera_z);
    wk = LightWorkFromId(light_mng.camera_light_id);
    wk->is_system = 1;
}

/* Turns the light with the camera. It is taken out of the character renderer, and sfLightReflectSceneLight, the only caller, puts it in again
   with the new direction. */
// XBOX 0x0015aa50 PC 0x0055e010
static void CameraZLightUpdate(void)
{
    sfLightWork *wk;
    sgMat4 vwm;
    sgVec4 light_dir;

    if (light_mng.camera_light_id == SF_LIGHT_ID_NONE) return;

    sfCameraGetViewWorldMatrix(vwm);
    sgVector3Normalize(light_dir, cam_light_dir);
    sgMatrixMulVector(light_dir, vwm, light_dir);
    sgVector3Normalize(light_dir, light_dir);
    sgLightSetDirection(&light_mng.camera_z, light_dir);
    sfLightUpdate(light_mng.camera_light_id, &light_mng.camera_z);

    wk = LightWorkFromId(light_mng.camera_light_id);
    if (wk && wk->te_id != -1) {
        sgTERenderLightRemove(wk->te_id);
        wk->te_id = -1;
    }
}

/* The color counts from the next sfLightReflectSceneLight on. */
// XBOX 0x001597a0 PC 0x0055cb80
void sfLightCameraZLightSetColor(int r, int g, int b)
{
    sgVec4 col = { 0.3515625f, 0.3515625f, 0.3515625f, 0.0f };        /* Xbox: begins as cam_light_col (the PC version begins with zeros); all three are replaced */

    col[0] = itof(r) / 256.0f;
    col[1] = itof(g) / 256.0f;
    col[2] = itof(b) / 256.0f;
    sgLightSetColor(&light_mng.camera_z, col);
}

/* BUG (original): without effect. Before the direction gets to a renderer, CameraZLightUpdate writes cam_light_dir over it.
   GameDataSetSceneLightData sets other directions for GAME_STAGE_FOREST, _HOME and _PAST_HOME, and they are never seen. */
// XBOX 0x00159840 PC 0x0055cbd0
void sfLightCameraZLightSetDirection(float *dir)
{
    sgVec4 l_dir = { -0.52f, 0.81f, 0.28f, 0.0f };           /* Xbox: begins with a direction of its own (the PC version begins with zeros); x, y, z are replaced */

    sgVector3Copy(l_dir, dir);
    sgLightSetDirection(&light_mng.camera_z, l_dir);
}

/* These two take it out of the character renderer and put it in again, for a character that is drawn with other light. */
// XBOX 0x001598a0 PC 0x0055cc10
void sfLightCameraZLightOff(void)
{
    sfLightWork *wk = LightWorkFromId(light_mng.camera_light_id);
    if (wk && wk->te_id != -1) {
        sgTERenderLightRemove(wk->te_id);
        wk->te_id = -1;
    }
}

// XBOX 0x001598f0 PC 0x0055cc60
void sfLightCameraZLightOn(void)
{
    sfLightWork *wk = LightWorkFromId(light_mng.camera_light_id);
    if (wk && wk->te_id == -1) wk->te_id = sgTERenderLightAdd(&wk->l);
}

/* ---------------------------------------------------------------- adding, changing and removing */

/* Forgets all lights, the camera's too, without telling the renderers: sfLightRemoveAll does both. */
// XBOX 0x00159940 PC 0x0055ccb0
void sfLightInit(void)
{
    int i;
    sfLightWork *wk = light_mng.wk;
    sfLightWork *swk = light_mng.shadow_wk;

    memset(&light_mng, 0, sizeof(light_mng));
    for (i = 0; i < SF_LIGHT_MAX; i++) {
        LightWorkInit(wk);
        wk->id = i;
        wk++;
        LightWorkInit(swk);
        swk->id = i | SF_LIGHT_ID_SHADOW;
        swk++;
    }

    for (i = 0; (u32)i < SF_LIGHT_MAX; i++) {
        light_mng.rank[i] = i;
        light_mng.shadow_rank[i] = i | SF_LIGHT_ID_SHADOW;
        light_mng.point_rank[i] = i;
    }
    light_mng.camera_light_id = SF_LIGHT_ID_NONE;
}

// XBOX 0x00159a40 PC 0x0055cda0
u32 sfLightAdd(sgLight *l)
{
    u32 work_id = SF_LIGHT_ID_NONE;
    sfLightWork *wk;

    if (l) {
        wk = sfLightGetLightWork();
        if (wk) {
            light_mng.num++;
            sgLightCopy(&wk->l, l);
            work_id = wk->id;
        }
    }
    return work_id;
}

// XBOX 0x00159a90 PC 0x0055cdf0
u32 sfLightAddForShadow(sgLight *l)
{
    u32 work_id = SF_LIGHT_ID_NONE;
    sfLightWork *wk;


    if (l) {
        wk = sfLightGetLightWorkForShadow();
        if (wk) {
            light_mng.num++;
            sgLightCopy(&wk->l, l);
            work_id = wk->id;
            if (sgLightGetType(l) == SG_LIGHT_POINT) sfLightConstructLightHit(wk);
        }
    }
    return work_id;
}

/* The room renderer keeps a pointer to the light, not a copy. */
// XBOX 0x00159af0 PC 0x0055ce50
void sfLightActivateForBg(u32 work_id)
{
    sfLightWork *wk = LightWorkFromId(work_id);
    if (wk) {
        wk->is_bg_light = 1;
        sgEMRenderStateAddLight(&wk->l);
    }
}

// XBOX 0x00159b30 PC 0x0055ce90
void sfLightInactivateForBg(u32 work_id)
{
    sfLightWork *wk = LightWorkFromId(work_id);
    if (wk && wk->is_bg_light) {
        wk->is_bg_light = 0;
        sgEMRenderStateRemoveLight(&wk->l);
    }
}

// XBOX 0x00159b80 PC 0x0055cee0
void sfLightSetShadowLength(u32 work_id, float len)
{
    sfLightWork *wk = LightWorkFromId(work_id);
    if (wk) wk->shadow_length = len;
}

/* A light that shines on rooms must be taken out with sfLightInactivateForBg first. The place keeps its settings (shadow_length, check_distance,
   is_update, is_glow ...), and the next light that gets it takes them over; only sfLightInit resets them all. */
// XBOX 0x00159bc0 PC 0x0055cf20
void sfLightRemove(u32 work_id)
{
    sfLightWork *wk;

    if (work_id == SF_LIGHT_ID_NONE) return;
    wk = LightWorkFromId(work_id);
    if (wk) {
        sgLightGetType(&wk->l);                              /* the answer is not used */
        if (wk->is_use_cld) sfLightDestructLightHit(wk);
        if (wk->te_id != -1) {
            sgTERenderLightRemove(wk->te_id);
            wk->te_id = -1;
        }
        if (wk) wk->is_active = 0;
        light_mng.num--;
    }
}

// XBOX 0x00159c60 PC 0x0055cfc0
void sfLightRemoveAll(void)
{
    int i;
    sfLightWork *swk = light_mng.shadow_wk;

    sgTERenderLightRemoveAll();
    sgEMRenderStateRemoveLightAll();
    for (i = 0; (u32)i < SF_LIGHT_MAX; i++) {
        if (swk->is_use_cld) sfLightDestructLightHit(swk);
        swk++;
    }
    sfLightInit();
}

// XBOX 0x00159cb0 PC 0x0055d010
void sfLightSetTargetPos(float *pos) { sgVectorCopy(light_mng.target, pos); }

/* is_update stays set until sfLightInit: from now on sfLightReflectSceneLight takes the light out each time it runs, so that its new values are read. */
// XBOX 0x00159cd0 PC 0x0055d040
void sfLightUpdate(u32 work_id, sgLight *l)
{
    sfLightWork *wk;

    if (l && work_id != SF_LIGHT_ID_NONE) {
        wk = LightWorkFromId(work_id);
        if (wk) {
            sgLightCopy(&wk->l, l);
            wk->is_update = 1;
        }
    }
}

/* The light then counts at any distance. For the lights of demos. */
// XBOX 0x00159d20 PC 0x0055d090
void sfLightDistanceCheckDisable(u32 work_id)
{
    sfLightWork *wk = LightWorkFromId(work_id);
    if (wk) wk->check_distance = 0;
}

/* ---------------------------------------------------------------- choosing the lights */

/* Sorts the ids of a ranking, the preferred kinds first. Places without a light stay where they are. */
static void sfLightSortByType(sfLightMng *mng, int pri_kind)
{
    int i, j;
    u32 *rank;
    sfLightWork *wk0;
    int tmp;

    switch (pri_kind) {
    case PRI_KIND_CHARA: rank = mng->rank; break;
    case PRI_KIND_SHADOW: rank = mng->shadow_rank; break;
    case PRI_KIND_POINT: rank = mng->point_rank; break;      /* never asked for */
    }

    for (i = 0; i < SF_LIGHT_MAX - 1; i++) {
        wk0 = LightWorkFromId(rank[i]);
        if (!LightWorkIsActive(wk0)) continue;
        for (j = i + 1; j < SF_LIGHT_MAX; j++) {
            sfLightWork *wk1 = LightWorkFromId(rank[j]);
            if (LightWorkIsActive(wk1)) {
                if (LightPriority(sgLightGetType(&wk0->l), pri_kind) > LightPriority(sgLightGetType(&wk1->l), pri_kind)) {
                    tmp = rank[j];
                    rank[j] = rank[i];
                    rank[i] = tmp;
                    wk0 = LightWorkFromId(rank[i]);
                }
            }
        }
    }
}

/* Measures the distance of the point lights to the target and sorts them, the nearest first. Only the stretch of the ranking from the first point
   light to the last is sorted. In point_rank other lights can stand between them; those keep the distance they had, normally the very large
   one from LightWorkInit. */
static void sfLightSortPointLight(sfLightMng *mng, int pri_kind)
{
    int i, j;
    int s = 0;                                               /* where the first point light stands in the ranking ... */
    int e = 0;                                               /* ... and the last */
    int flag = 0;
    u32 *rank;
    sfLightWork *wk;
    sgLightType type;
    sgVec4 lpos;
    sfLightWork *wk0, *wk1;
    int tmp;

    switch (pri_kind) {
    case PRI_KIND_CHARA: rank = mng->rank; break;            /* never asked for */
    case PRI_KIND_SHADOW: rank = mng->shadow_rank; break;
    case PRI_KIND_POINT: rank = mng->point_rank; break;
    }

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        wk = LightWorkFromId(rank[i]);
        type = sgLightGetType(&wk->l);
        if (!LightWorkIsActive(wk)) continue;
        if (type == SG_LIGHT_POINT || type == SG_LIGHT_REFRECT_POINT) {
            if (!flag) {
                s = i;
                flag++;
            }
            e = i;
            sgLightGetPosition(&wk->l, lpos);
            sgVector3Sub(lpos, lpos, mng->target);
            wk->distance = sgVector3Length(lpos);
        }
    }

    for (i = s; i < e; i++) {
        wk0 = LightWorkFromId(rank[i]);
        if (LightWorkIsActive(wk0)) {
            for (j = i + 1; j <= e; j++) {
                wk1 = LightWorkFromId(rank[j]);
                if (!LightWorkIsActive(wk1)) continue;
                if (wk0->distance > wk1->distance) {
                    tmp = rank[j];
                    rank[j] = rank[i];
                    rank[i] = tmp;
                    wk0 = LightWorkFromId(rank[i]);
                }
            }
        }
    }
}

static void sfLightSort(sfLightMng *mng, int pri_kind)
{
    sfLightSortByType(mng, pri_kind);
    sfLightSortPointLight(mng, pri_kind);
}

/* Does a point light count at the target? It does up to 1.5 times the distance where its light ends. */
static __inline int LightIsNear(sfLightWork *wk)
{
    if (!wk->check_distance) return 1;
    return wk->distance < 1.5f * wk->l.end;
}

/* Returns the id of the light that throws the target's shadow: the nearest of the point lights that count there (LightIsNear), or else a
   directional one. Returns 0 if there is none; LightIdIsShadow tells that from an id. */
// XBOX 0x00159d50 PC 0x0055d0d0
static u32 sfLightGetShadowLightId(void)
{
    u32 rtv = 0;
    int i;
    u32 id;
    sfLightWork *wk;
    sgLightType type;

    sfLightSort(&light_mng, PRI_KIND_SHADOW);

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        id = light_mng.shadow_rank[i];
        wk = LightWorkFromId(id);
        if (!LightWorkIsActive(wk)) continue;
        type = sgLightGetType(&wk->l);
        if (type == SG_LIGHT_DIRECTIONAL || (type == SG_LIGHT_POINT && LightIsNear(wk))) {
            rtv = id;
            break;
        }
    }
    return rtv;
}

/* Gives the shadow renderer the light for the character that is drawn next, and how long its shadow is. Returns 1 if there is a light. */
// XBOX 0x0015a0e0 PC 0x0055d500
int sfLightReflectShadow(void)
{
    int rtv = 0;
    u32 id = sfLightGetShadowLightId();
    sfLightWork *wk;
    float length;

    if (LightIdIsShadow(id)) {
        wk = LightWorkFromId(id);
        if (wk) {
            length = wk->shadow_length;
            sgSVRenderStateSetLight(&wk->l);
            if (sgMathAbsF(length) < 1.0f / 65536.0f) length = METER(10.0f);      /* 0: none was set */
            sgSVRenderStateSetVolumeLength(length);
            rtv = 1;
        }
    } else {
        sgSVRenderStateSetLight(0);
    }
    return rtv;
}

// XBOX 0x0015a170 PC 0x0055d590
sgLight *sfLightCurrentShadowLight(void)
{
    u32 id = sfLightGetShadowLightId();

    if (!LightIdIsShadow(id)) return 0;
    return &LightWorkFromId(id)->l;
}

// XBOX 0x0015a1a0 PC 0x0055d5c0
void sfLightSetCurrentShadowLength(float len)
{
    u32 id = sfLightGetShadowLightId();

    if (LightIdIsShadow(id)) sfLightSetShadowLength(id, len);
}

/* ---------------------------------------------------------------- into the character renderer and out again */

/* Takes all lights out but the ambient ones and the camera's. For a character that the scene's lights do not shine on.
   Afterwards sfLightParallelLightsBack puts the directional ones in again. */
// XBOX 0x0015a1d0 PC 0x0055d5f0
void sfLightRemoveCharaLights(void)
{
    int i;
    sfLightWork *wk = light_mng.wk;
    sgLightType type;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        type = sgLightGetType(&wk->l);
        if (LightWorkIsActive(wk) && !wk->is_system && type != SG_LIGHT_AMBIENT && wk->te_id != -1) {
            sgTERenderLightRemove(wk->te_id);
            wk->te_id = -1;
        }
        wk++;
    }
}

// XBOX 0x0015a230 PC 0x0055d660
void sfLightRemoveAllPointLights(void)
{
    int i;
    sgLightType type;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        sfLightWork *wk = LightWorkFromId(i);
        if (wk) {
            type = sgLightGetType(&wk->l);
            if ((type == SG_LIGHT_POINT || type == SG_LIGHT_REFRECT_POINT) && wk->te_id != -1) {
                sgTERenderLightRemove(wk->te_id);
                wk->te_id = -1;
            }
        }
    }
}

/* Puts the directional lights in again after sfLightRemoveCharaLights. The point lights come back with the next character that wants them
   (sfLightReflectPointLight). */
// XBOX 0x0015a2a0 PC 0x0055d6d0
void sfLightParallelLightsBack(void)
{
    int i;
    u32 *rank = light_mng.rank;
    sgLightType type;

    sfLightSortByType(&light_mng, PRI_KIND_CHARA);
    for (i = 0; (u32)i < SF_LIGHT_MAX; i++) {
        sfLightWork *wk = LightWorkFromId(*rank);
        if (LightWorkIsActive(wk)) {
            type = sgLightGetType(&wk->l);
            if (type == SG_LIGHT_DIRECTIONAL || type == SG_LIGHT_REFRECT_DIRECTIONAL) {
                if (wk->te_id == -1) wk->te_id = sgTERenderLightAdd(&wk->l);
            }
        }
        rank++;
    }
}

/* Puts in the point lights that reach the target, the nearest first, for the character that is drawn next. If the renderer is full, those farther
   away are left out: sgTERenderLightAdd then gives -1. */
// XBOX 0x0015a470 PC 0x0055d8b0
int sfLightReflectPointLight(void)
{
    int i;
    u32 *rank = light_mng.point_rank;
    sgLightType type;

    sfLightSortPointLight(&light_mng, PRI_KIND_POINT);
    sfLightRemoveAllPointLights();

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        sfLightWork *wk = LightWorkFromId(*rank);
        if (LightWorkIsActive(wk)) {
            type = sgLightGetType(&wk->l);
            if (type == SG_LIGHT_POINT || type == SG_LIGHT_REFRECT_POINT) {
                if (wk->check_distance) {
                    if (wk->distance <= 1.5f * wk->l.end) wk->te_id = sgTERenderLightAdd(&wk->l);
                } else {
                    wk->te_id = sgTERenderLightAdd(&wk->l);
                }
            }
        }
        rank++;
    }
    return 0;
}

/* Once a frame, and when the lights have been set up: puts in the ambient and the directional lights. Those that have changed are taken out
   first, so that the renderer gets their new values. */
// XBOX 0x0015ab10 PC 0x0055e0e0
void sfLightReflectSceneLight(void)
{
    int i;
    u32 *rank = light_mng.rank;
    sgLightType type;

    CameraZLightUpdate();

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        sfLightWork *wk = LightWorkFromId(i);
        if (LightWorkIsActive(wk) && wk && wk->is_update && wk->te_id != -1) {
            sgTERenderLightRemove(wk->te_id);
            wk->te_id = -1;
        }
    }

    sfLightSortByType(&light_mng, PRI_KIND_CHARA);
    for (i = 0; (u32)i < SF_LIGHT_MAX; i++) {
        sfLightWork *wk = LightWorkFromId(*rank);
        if (LightWorkIsActive(wk)) {
            type = sgLightGetType(&wk->l);
            if (type == SG_LIGHT_AMBIENT || type == SG_LIGHT_DIRECTIONAL || type == SG_LIGHT_REFRECT_DIRECTIONAL) {
                if (wk->te_id == -1) wk->te_id = sgTERenderLightAdd(&wk->l);
            }
        }
        rank++;
    }
}

/* Returns the average red of the shadow lights, 0 to 255. game.c hands it to sfShadowSetDensity, which has no effect. Without a shadow
   light it divides 0 by 0. */
// XBOX 0x0015a6d0 PC 0x0055dba0
u8 sfLightGetShadowDensity(void)
{
    u8 rtv;
    sfLightWork *wk = light_mng.shadow_wk;
    int i;
    int cnt = 0;
    float average = 0.0f;
    sgVec4 col;

    for (i = 0; (u32)i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk)) {
            sgLightGetColor(&wk->l, col);
            average += col[0];
            cnt++;
        }
        wk++;
    }
    average = average / cnt * 255.0f;
    rtv = ftoi(average);
    return rtv;
}

/* ---------------------------------------------------------------- asking for lights
   n counts the lights of the first set that are there, the camera's among them; it is not an id. The glow functions count only the lights with
   a glow value: GameFilterLightFogDraw (game_light_fog.c) draws a glow around the point lights among them. */

// XBOX 0x0015a760 PC 0x0055dc30
static int light_count(sfLightWork *top)
{
    int i;
    int cnt = 0;
    sfLightWork *wk = top;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk)) cnt++;
        wk++;
    }
    return cnt;
}

// XBOX 0x0015a7c0 PC 0x0055dcf0
int sfLightGetLightNum(void) { return light_count(light_mng.wk); }

static __inline sgLight *get_nth_light(sfLightWork *top, int n)
{
    sgLight *rtv = 0;
    int i;
    int cnt = 0;
    sfLightWork *wk = top;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk)) {
            if (cnt == n) {
                rtv = &wk->l;
                break;
            }
            cnt++;
        }
        wk++;
    }
    return rtv;
}

// XBOX 0x0015a7d0 PC 0x0055dd00
sgLight *sfLightGetNthLight(int n) { return get_nth_light(light_mng.wk, n); }

// XBOX 0x0015a810 PC 0x0055dd40
void sfLightSetGlowValue(int index, int val)
{
    sfLightWork *wk = LightWorkFromId(index);

    if (wk) wk->is_glow = val;
}

// XBOX 0x0015a850 PC 0x0055dd80
int sfLightGetGlowOriginNum(void)
{
    int i;
    int cnt = 0;
    sfLightWork *wk = light_mng.wk;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk) && wk->is_glow) cnt++;
        wk++;
    }
    return cnt;
}

// XBOX 0x0015a8e0 PC 0x0055de90
sgLight *sfLightGetNthGlowOrigin(int n)
{
    sgLight *rtv = 0;
    int i;
    int cnt = 0;
    sfLightWork *wk = light_mng.wk;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk) && wk->is_glow) {
            if (cnt == n) {
                rtv = &wk->l;
                break;
            }
            cnt++;
        }
        wk++;
    }
    return rtv;
}

// XBOX 0x0015a920 PC 0x0055dee0
int sfLightGetNthGlowValue(int n)
{
    int rtv = 0;
    int i;
    int cnt = 0;
    sfLightWork *wk = light_mng.wk;

    for (i = 0; i < SF_LIGHT_MAX; i++) {
        if (LightWorkIsActive(wk) && wk->is_glow) {
            if (cnt == n) {
                rtv = wk->is_glow;
                break;
            }
            cnt++;
        }
        wk++;
    }
    return rtv;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
