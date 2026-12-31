/* sh4/sys/geometry/sf_chara.c: a character: a skeleton with its model and its shadow (see sf_geometry.h).
   sfCharacterSetModel and sfCharacterSetTexture have no address on the PC: only sfCharacterConstruct uses them, and there they are inlined. */
#include <string.h>
#include "sf_geometry.h"
#include "sg_terender.h"
#include "gamemain.h"
#include "game_misc.h"

/* the lights of a character that is "lit up": two from opposite sides and a glossy one */
static sgVec4 litup_dirction0 = { 0.3f, 1.0f, 0.6f, 0.0f };                  /* the developers' spelling */
static sgVec4 litup_color0 = { 1.0f, 1.0f, 1.0f, 0.0f };
static sgVec4 litup_dirction1 = { -0.3f, -1.0f, -0.6f, 0.0f };
static sgVec4 litup_color1 = { 0.5f, 0.5f, 0.5f, 0.0f };
static sgVec4 litup_dirction_s = { 0.3f, 1.0f, 0.25f, 0.0f };
static sgVec4 litup_color_s = { 0.4f, 0.4f, 0.4f, 0.0f };
static void *tex_addr_cache;                                                 /* the texture of the character drawn last */
static sgLight litup_light_s;
static sgLight litup_light0;
static sgLight litup_light1;

/* where the thing stands on which the bone hangs in the end */
// PC 0x0055c090
static void GetRootTrans(sgBone *bone, float *v)
{
    sgBone *parent;
    if (!bone) sgVectorCopy(v, sg_vector_unit_w);
    while (parent = sgBoneParent(bone)) bone = parent;
    sgBoneGetAbsTrans(bone, v);
}

// PC 0x0055c0e0
void sfCharacterInit(void)
{
    sgVec4 v;
    sgLight *l;

    l = &litup_light0;
    sgLightConstruct(l);
    sgLightSetType(l, SG_LIGHT_DIRECTIONAL);
    sgVectorNormalize(v, litup_dirction0);
    sgLightSetDirection(l, v);
    sgLightSetColor(l, litup_color0);
    sgLightSetSpecularOff(l);

    l = &litup_light1;
    sgLightConstruct(l);
    sgLightSetType(l, SG_LIGHT_DIRECTIONAL);
    sgVectorNormalize(v, litup_dirction1);
    sgLightSetDirection(l, v);
    sgLightSetColor(l, litup_color1);
    sgLightSetSpecularOff(l);

    l = &litup_light_s;
    sgLightConstruct(l);
    sgLightSetType(l, SG_LIGHT_REFRECT_DIRECTIONAL);
    sgVectorNormalize(v, litup_dirction_s);
    sgLightSetDirection(l, v);
    sgLightSetColor(l, litup_color_s);
}

// PC 0x0055ca00
void sfCharacterConstruct(sfCharacter *chara, void *model, void *texture)
{
    if (chara) {
        memset(chara, 0, sizeof(*chara));
        sgAnimeConstruct(&chara->anime_work, 0);
        chara->anime = &chara->anime_work;
        sgBoneConstruct(&chara->root);
        sfCharacterSetModel(chara, model);
        sfCharacterSetTexture(chara, texture);
    }
}

// PC 0x0055c1d0
void sfCharacterAnimeConstruct(sfCharacter *chara, sgAnime *anime)
{
    sgTEModel *model_work = &chara->model_work;
    char *skel_struct;
    int n_bones;
    int i;
    sgBone *bone;
    __declspec(align(16)) sgQuatTrans qt;
    int parent_no;

    if (!anime) return;
    if (!model_work) {
        sgAnimeConstruct(anime, 0);
        return;
    }
    sgAnimeConstruct(anime, sgTEModelNBones(model_work));
    anime->reals = model_work->weights;
    anime->n_reals = sgTEModelNClusters(model_work);
    anime->vectors = model_work->tex_crops;
    anime->n_vectors = sgTEModelNAnimateTextures(model_work);
    sgAnimeSetRoot(anime, &chara->root);
    skel_struct = (char *)sgTEModelDataSkeletonStructure(model_work);
    n_bones = sgTEModelNBones(model_work);
    for (i = 0; i < n_bones; i++) {
        bone = sgAnimeBone(anime, i);
        sgQuatTransFromMatrix(&qt, *sgTEModelDataInitialMatrix(model_work, i));
        sgBoneSetLocalRot(bone, qt.q);
        sgBoneSetLocalTrans(bone, qt.t);
    }
    for (i = 0; i < n_bones; i++) {
        parent_no = skel_struct[i];
        bone = sgAnimeBone(anime, i);
        sgAnimeSetBoneParentNo(anime, i, parent_no);
    }
}

// PC 0x0055c2d0
void sfCharacterDestruct(sfCharacter *chara)
{
    if (chara) {
        sgTEModelDestruct(&chara->model_work);
        sgAnimeDestruct(&chara->anime_work);
        sgBoneDestruct(&chara->root);
    }
}

void sfCharacterSetModel(sfCharacter *chara, void *model)
{
    sgTEModelDestruct(&chara->model_work);
    sgTEModelConstruct(&chara->model_work, model, 0);
    sgAnimeDestruct(&chara->anime_work);
    sfCharacterAnimeConstruct(chara, &chara->anime_work);
    sgAnimeSetRoot(&chara->anime_work, &chara->root);
    chara->anime = &chara->anime_work;
}

void sfCharacterSetTexture(sfCharacter *chara, void *texture) { sgTEModelSetTexture(&chara->model_work, texture); }

// PC 0x0055c300
void sfCharacterGetRot(sfCharacter *chara, float *q) { sgBoneGetLocalRot(&chara->root, q); }
// PC 0x0055c310
void sfCharacterGetAbsRot(sfCharacter *chara, float *q) { sgBoneGetAbsRot(&chara->root, q); }
// PC 0x0055c320
float *sfCharacterRot(sfCharacter *chara) { return sgBoneLocalRot(&chara->root); }
// PC 0x0055c330
void sfCharacterSetRot(sfCharacter *chara, float *q) { sgBoneSetLocalRot(&chara->root, q); }
// PC 0x0055c340
void sfCharacterGetTrans(sfCharacter *chara, float *t) { sgBoneGetLocalTrans(&chara->root, t); }
// PC 0x0055c350
float *sfCharacterTrans(sfCharacter *chara) { return sgBoneLocalTrans(&chara->root); }
// PC 0x0055c360
void sfCharacterSetTrans(sfCharacter *chara, float *t) { sgBoneSetLocalTrans(&chara->root, t); }

// PC 0x0055c370
sgBone *sfCharacterBone(sfCharacter *chara, u32 bone_index)
{
    sgAnime *anime = chara->anime;
    if (bone_index >= (u32)sgTEModelNBones(&chara->model_work)) return 0;
    return sgAnimeBone(anime, bone_index);
}

// PC 0x0055c3b0
sgAnime *sfCharacterAnime(sfCharacter *chara) { return chara->anime; }
// PC 0x0055c3c0
void sfCharacterSetAnime(sfCharacter *chara, sgAnime *anime) { chara->anime = anime; }

// PC 0x0055c3d0
void sfCharacterSetLightingOff(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_LIGHTING_OFF;
    else chara->flag &= ~SF_CHARA_LIGHTING_OFF;
}

// PC 0x0055c3f0
int sfCharacterIsLightingOff(sfCharacter *chara) { return chara->flag & SF_CHARA_LIGHTING_OFF; }

// PC 0x0055c400
void sfCharacterSetLightingAllOff(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_LIGHTING_OFF | SF_CHARA_LIGHT_OFF_DIM;
    else chara->flag &= ~(SF_CHARA_LIGHTING_OFF | SF_CHARA_LIGHT_OFF_DIM);
}

// PC 0x0055c420
void sfCharacterSetDrawOff(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_DRAW_OFF;
    else chara->flag &= ~SF_CHARA_DRAW_OFF;
}

// PC 0x0055c440
void sfCharacterSetShadowOff(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_SHADOW_OFF;
    else chara->flag &= ~SF_CHARA_SHADOW_OFF;
}

// PC 0x0055c460
void sfCharacterSetLightUpOn(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_LIGHT_UP;
    else chara->flag &= ~SF_CHARA_LIGHT_UP;
}

// PC 0x0055c480
void sfCharacterSetPointLightOff(sfCharacter *chara, int val)
{
    if (val) chara->flag |= SF_CHARA_POINT_LIGHT_OFF;
    else chara->flag &= ~SF_CHARA_POINT_LIGHT_OFF;
}

/* The parts get the model's shapes in order, bone by bone.
   BUG (original): for every bone the count of parts begins again at 0, so the shapes of a second bone write over those of the first. No effect: only a
   test model that the game does not use has shapes on two bones. */
// PC 0x0055c4a0
void sfCharacterCldObjectCreate(sfCharacter *chara, sfCldObject *cld_obj)
{
    int n;
    int n_hitparts = 0;
    int n_bones;
    sgTEModel *model_work = &chara->model_work;

    if (!model_work) return;
    n_bones = sgTEModelNBones(model_work);
    for (n = 0; n < n_bones; n++) {
        sgTEModelHit *hit = sgTEModelGetHit(model_work, n);
        if (hit) n_hitparts += sgTEModelHitNParts(hit);
    }
    sfCldObjectSetNParts(cld_obj, n_hitparts);
    for (n = 0; n < n_bones; n++) {
        sgTEModelHit *hit = sgTEModelGetHit(model_work, n);
        if (hit) {
            int n_parts = sgTEModelHitNParts(hit);
            int idx;
            for (idx = 0; idx < n_parts; idx++) {
                sfCldPart *part = sfCldObjectPart(cld_obj, idx);
                if (part) {
                    int type = sgTEModelHitPartType(hit, idx);
                    if (type) {
                        part->hit_kind = sgTEModelHitPartID(hit, idx);
                        switch (type) {
                        case SF_CLD_TYPE_OFFSET_AABB:
                            type = SF_CLD_TYPE_OFFSET_AABB;
                            sgTEModelHitPartGetAABBWithOffset(hit, idx, &part->local_hit.offset_aabb.aabb, part->local_hit.offset_aabb.offset);
                            break;
                        case SF_CLD_TYPE_OBB:
                            type = SF_CLD_TYPE_OBB;
                            sgTEModelHitPartGetOBB(hit, idx, &part->local_hit.obb);
                            break;
                        case SF_CLD_TYPE_SPHERE:
                            type = SF_CLD_TYPE_SPHERE;
                            sgTEModelHitPartGetSpehere(hit, idx, &part->local_hit.sphere);
                            break;
                        default:
                            type = SF_CLD_TYPE_NONE;
                            break;
                        }
                        part->hit_type = type;
                        part->parent = sgAnimeBone(sfCharacterAnime(chara), n);
                    }
                }
            }
        }
    }
    sfCldObjectUpdate(cld_obj);
    sfCldObjectUpdateBoundingVolume(cld_obj);
}

// PC 0x0055c650
void sfCharacterDraw(sfCharacter *chara)
{
    int litup_id0, litup_id1, litup_id_s;
    sgVec4 ambi;
    sgVec4 p;

    if (!chara) return;
    if ((int)chara & 0xf) return;
    if (chara->flag & SF_CHARA_DRAW_OFF) return;
    if (!chara->model_work.model) return;
    if (!chara->model_work.matrices) return;

    GetRootTrans(&chara->root, p);
    sfLightSetTargetPos(p);
    if (chara->flag & SF_CHARA_LIGHTING_OFF) sfLightRemoveCharaLights();
    else if (chara->flag & SF_CHARA_POINT_LIGHT_OFF) sfLightRemoveAllPointLights();
    else sfLightReflectPointLight();
    if (chara->flag & SF_CHARA_LIGHT_OFF_DIM) {
        sfLightCameraZLightOff();
        *(ktVec *)ambi = kt_scene_global_work.current.ambi;
        ktSetAtmosphereAmbient(ambi[0] * 0.65f, ambi[1] * 0.65f, ambi[2] * 0.65f);
    }
    if (chara->flag & SF_CHARA_LIGHT_UP) {
        sfLightRemoveCharaLights();
        sfLightCameraZLightOff();
        litup_id0 = sgTERenderLightAdd(&litup_light0);
        litup_id1 = sgTERenderLightAdd(&litup_light1);
        litup_id_s = sgTERenderLightAdd(&litup_light_s);
    }

    if (chara->anime) sgAnimeOutputToMatrices(chara->anime, *chara->model_work.matrices);
    if (tex_addr_cache != chara->model_work.texture) sgTexManageTextureReset();
    tex_addr_cache = chara->model_work.texture;
    sgTERenderDraw(&chara->model_work);
    sgTERenderStateResetNormalNormalize();

    if (chara->flag & (SF_CHARA_LIGHTING_OFF | SF_CHARA_LIGHT_UP)) {
        sfLightCameraZLightOn();
        sfLightParallelLightsBack();
    }
    if (chara->flag & SF_CHARA_LIGHT_OFF_DIM) ktSetAtmosphereAmbient(ambi[0], ambi[1], ambi[2]);
    if (chara->flag & SF_CHARA_LIGHT_UP) {
        sgTERenderLightRemove(litup_id0);
        sgTERenderLightRemove(litup_id1);
        sgTERenderLightRemove(litup_id_s);
        sgTERenderLightUpdateByScene();
    }
}

// PC 0x0055c830
void sfCharacterSetShadowModel(sfCharacter *chara, void *sv_model)
{
    sgSVModelConstruct(&chara->sv_model);
    sgSVModelSetModelData(&chara->sv_model, sv_model);
    sgSVModelSetMatrices(&chara->sv_model, chara->model_work.matrices);
}

/* The PC's version draws shadows only in some rooms, unless the option menu says otherwise */
// PC 0x0055c860
void sfCharacterShadowDraw(sfCharacter *chara)
{
    sgMat4 matrix_buffer;
    sgVec4 p;
    int draw = 0;

    if (!chara) return;
    if ((int)chara & 0xf) return;
    if (!chara->sv_model.model) return;
    if (chara->flag & (SF_CHARA_LIGHTING_OFF | SF_CHARA_SHADOW_OFF)) return;

    if (!miscOptionGetPtr()->realtime_shadow) {        /* the option "realtime shadows" is off: only in some places */
        if (gamew.stage == GAME_STAGE_HOSPITAL) {
            if (gamew.scene != SCENE_HS31_WHEELCHAIR && gamew.scene != SCENE_HS01_ARRIVAL) return;
        } else {
            if (gamew.stage == GAME_STAGE_3LDK) {
                if (gamew.scene != SCENE_RL01_BEDROOM) return;
                if (!DemoPlayFlag()) draw = 1;
            }
            /* the cells: all scenes of the three floors but the corridors around them and the rooms in the middle */
            if (gamew.stage == GAME_STAGE_WATER
                && (gamew.scene == 2 || gamew.scene == 4 || gamew.scene == 5 || gamew.scene == 6 || gamew.scene == 7 || gamew.scene == 8
                    || gamew.scene == 9 || gamew.scene == 10 || gamew.scene == 12 || gamew.scene == 14 || gamew.scene == 15
                    || gamew.scene == 16 || gamew.scene == 17 || gamew.scene == 18 || gamew.scene == 19 || gamew.scene == 20
                    || gamew.scene == 22 || gamew.scene == 24 || gamew.scene == 25 || gamew.scene == 26 || gamew.scene == 27
                    || gamew.scene == 28 || gamew.scene == 29 || gamew.scene == 30)) draw = 1;
            if (!draw) return;
        }
    }

    if (!chara->model_work.model && chara->anime) sgAnimeOutputToMatrices(chara->anime, *chara->model_work.matrices);
    if (!chara->model_work.matrices) {
        sgBoneGetAbsMatrix(&chara->root, matrix_buffer);
        sgSVModelSetRootMatrix(&chara->sv_model, &matrix_buffer);
    }
    GetRootTrans(&chara->root, p);
    sfLightSetTargetPos(p);
    sfLightReflectShadow();
    sgSVRenderDraw(&chara->sv_model);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
