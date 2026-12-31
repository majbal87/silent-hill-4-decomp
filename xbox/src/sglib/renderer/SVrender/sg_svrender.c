/* sglib/renderer/SVrender/sg_svrender.c: the shadow renderer's settings and matrices. A character's shadow is made from a "shadow volume": a coarse
   model of him, stretched away from the light. The game sets the camera and the light (sf_camera.c, sf_light.c) and calls sgSVRenderDraw for each
   character; the volume itself is made and drawn in sg_svrender_vd_vu1.c. How the counted volumes become dark pixels: sf_shadow.c. */
#include "sg_renderer.h"

#define SV_CLIP_RATIO 1.9f                      /* see sgSVRenderUpdateMatrices */
#define SV_AUTO_PUSHIN 3.0f                     /* 1.5 cm */

sgLight default_light = { 0 };                  /* Xbox: `= 0`, see sg_matrix_zero (sg_matrix.c). Slanting down toward -z; the game sets its own before it draws */
sgSVRenderWork sv_work;

// XBOX 0x0002bae0 PC 0x00424ec0
void sgSVRenderInit(void)
{
    sgVec4 v;
    sgVec4 dir;

    sgQzero(&sv_work, sizeof(sv_work));
    sgSVRenderStateSetZFail(0);
    sgSVRenderStateSetVolumeLength(METER(10.0f));
    sgSVRenderStateSetVolumePushIn(0.0f);
    sgSVRenderInitVUEnv();
    sgLightConstruct(&default_light);
    sgLightSetType(&default_light, SG_LIGHT_DIRECTIONAL);
    dir[0] = 0.0f; dir[1] = 1.0f; dir[2] = -2.0f; dir[3] = 0.0f;
    sgVectorCopy(v, dir);
    sgVector3Normalize(v, v);
    sgLightSetDirection(&default_light, v);
    sgSVRenderStateSetLight(&default_light);
}

/* Only written, never read: a volume is always counted where it lies behind what is drawn (DrawVolume). */
// XBOX 0x0002b630 PC 0x004249c0
void sgSVRenderStateSetZFail(int use_zfail) { sv_work.use_zfail = use_zfail; }

/* How far the volume's points are pushed away from the light (SendMeshVU1). XBOX: the same for both kinds of light; on the PC twice as far for a light with
   a direction. */
// XBOX 0x0002b640 PC 0x004249d0
void sgSVRenderStateSetVolumeLength(float length) { sv_work.volume_length = length; }

/* Moves the whole volume by this much away from the light, probably so that a character does not lie in his own shadow. */
// XBOX 0x0002b650 PC 0x004249e0
void sgSVRenderStateSetVolumePushIn(float length) { sv_work.pushin_length = length; }

/* 1: the length just set does not count; the volume is moved by SV_AUTO_PUSHIN, away from the light and from the camera at once. The game turns
   it on (game.c) and never off again. */
// XBOX 0x0002b660 PC 0x004249f0
void sgSVRenderStateSetAutoVolumePushIn(int val) { sv_work.auto_pushin = val; }
// XBOX 0x0002b670 PC 0x00424a00
void sgSVRenderStateSetCamera(sgCamera *camera) { sv_work.current_camera = camera; }

/* XBOX: the screen counts here (sgSVRenderUpdateMatrices); the PC does not look at it. */
// XBOX 0x0002b680 PC 0x00424a10
void sgSVRenderStateSetScreen(sgScreen *screen) { sgSVRenderWork *work = &sv_work; work->current_screen = screen; }
// XBOX 0x0002b690 PC 0x00424a20
void sgSVRenderStateSetLight(sgLight *light) { sv_work.lights[0] = light; }

/* The matrix from the projection to pixels and the PS2's depth numbers, made from the screen's size, center and depth range as on the PS2. The PC
   only turns y round here; the Xbox has the PS2's calculation, the picture made larger by SV_CLIP_RATIO. */
static __inline void GetProjectionScreenMatrix(sgScreen *scr, float psm[4][4])
{
    sgMatrixCopy(psm, sg_matrix_unit);
    psm[0][0] = scr->screen_width / 2 * SV_CLIP_RATIO;
    psm[3][0] = scr->screen_cx;
    psm[1][1] = scr->screen_height / 2 * SV_CLIP_RATIO;
    psm[3][1] = scr->screen_cy;
    psm[2][2] = -(float)(scr->screen_zmax - scr->screen_zmin) / 2.0f;
    psm[3][2] = (scr->screen_zmax + scr->screen_zmin) / 2.0f;
}

/* Works out the matrix from the world to the screen, and where the model's bones are, moved away from the light if that is wanted. Returns 0 if the
   model has no matrices.
   The projection makes the picture smaller by SV_CLIP_RATIO, and GetProjectionScreenMatrix makes it larger by the same again. On the PS2 that moved
   the limits at which triangles are cut off; what it does on the Xbox was not looked at (on the PC nothing). */
// XBOX 0x0002b6a0 PC 0x00424a30
int sgSVRenderUpdateMatrices(sgSVModel *model)
{
    sgSVRenderWork *work = &sv_work;
    sgSVModelDataTop *data_top = model->model;
    sgMat4 wvm;
    sgMat4 vpm;
    sgMat4 *init_mp;
    sgVec4 dv;
    sgVec4 v2;
    int i;

    /* the bones: one matrix each, or one for the whole model, which is combined with those in its file */
    init_mp = data_top->matrices_offset == 0 ? 0 : (sgMat4 *)((char *)data_top + data_top->matrices_offset);
    if (sgSVModelMatrices(model)) {
        work->matrices = sgSVModelMatrices(model);
    } else if (sgSVModelRootMatrix(model) && init_mp) {
        sgMat4 *lw_mp = sgSVModelRootMatrix(model);
        work->matrices = work->pushed_matirices;
        for (i = 0; i < data_top->n_bones; i++) {
            sgMatrixMul(work->pushed_matirices[i], *lw_mp, init_mp[i]);
        }
    } else {
        return 0;
    }

    sgCameraGetWorldViewMatrix(work->current_camera, wvm);
    sgCameraGetViewProjectionMatrix_XYClipRatio(work->current_camera, vpm, SV_CLIP_RATIO);
    sgMatrixMul(work->wpm, vpm, wvm);
    GetProjectionScreenMatrix(work->current_screen, work->psm);
    sgMatrixMul(work->wsm, work->psm, work->wpm);

    /* the bones moved away from the light, by l */
    if (work->pushin_length != 0.0f || work->auto_pushin) {
        sgVec4 v;
        sgLight *light = work->current_light;
        sgLightType ltype = sgLightGetType(light);
        float l = work->pushin_length;

        if (work->auto_pushin) {
            l = SV_AUTO_PUSHIN;
            sgCameraGetDirZ(work->current_camera, dv);          /* the direction in which the camera looks */
            sgVector3Normalize(dv, dv);
        }
        if (ltype == SG_LIGHT_DIRECTIONAL) {
            if (work->auto_pushin) {
                sgVectorCopy(v, sgLightDirection(light));
                sgVector3Add(v2, v, dv);
                sgVector3Normalize(v2, v2);
                sgVector3Scale(v, v2, l);
            } else {
                sgVectorScale(v, sgLightDirection(light), l);
            }
            v[3] = 0.0f;
            for (i = 0; i < data_top->n_bones && i < SG_SV_MAX_BONES; i++) {
                sgMatrixCopy(work->pushed_matirices[i], work->matrices[i]);
                sgVectorAdd(work->pushed_matirices[i][3], work->pushed_matirices[i][3], v);
            }
        } else {
            sgVec4 pos;
            sgVectorCopy(pos, sgLightPosition(light));
            for (i = 0; i < data_top->n_bones && i < SG_SV_MAX_BONES; i++) {
                /* BUG (original): the bone's place is in work->matrices; pushed_matirices gets it only below. What is read here is left from the
                   last model that was drawn, so the direction can be wrong. The way is only 1.5 cm: hardly to be seen. */
                sgVectorSub(v, work->pushed_matirices[i][3], pos);
                sgVector3Normalize(v, v);
                if (work->auto_pushin) {
                    sgVector3Add(v2, v, dv);
                    sgVector3Normalize(v, v2);
                }
                sgVector3Scale(v, v, l);
                v[3] = 0.0f;
                sgMatrixCopy(work->pushed_matirices[i], work->matrices[i]);
                sgVectorAdd(work->pushed_matirices[i][3], work->pushed_matirices[i][3], v);
            }
        }
        work->matrices = work->pushed_matirices;
    }
    return 1;
}

/* only the first of the four places is used */
void sgSVRenderUpdateLights(void) { sv_work.current_light = sv_work.lights[0]; }

/* Draws nothing if the model is not a shadow model, or if there is no light. */
// XBOX 0x0002baa0 PC 0x00424e80
void sgSVRenderDraw(sgSVModel *model)
{
    sgSVModelDataTop *data_top = model->model;
    sgSVRenderWork *work = &sv_work;

    if (data_top->type_id != SG_SV_MODEL_TYPE_ID) return;
    sgSVRenderUpdateLights();
    if (!work->current_light) return;
    if (!sgSVRenderUpdateMatrices(model)) return;
    sgSVRenderDrawVolumeVU1(data_top);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
