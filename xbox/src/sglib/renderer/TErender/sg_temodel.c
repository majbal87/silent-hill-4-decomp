/* sglib/renderer/TErender/sg_temodel.c: the handle of one skinned model, and its hit shapes.
   The prototype's sgTEModelSetTexture, sgTEModelSetGlobalTexture and sgTEModelSetTextureLoadFunction (one store each) have no address of
   their own: the linker made them one with identical functions. Known for the last: 0xd2c40, with EventInstSetFileList.
   The Xbox, like the PC, allocates with the C library's _aligned_malloc(size, 64) (0x178d73) where the PS2 called sfMemorySmallAlloc. */
#include "sg_renderer.h"
#include "sg_terender.h"
#include <string.h>
#include <malloc.h>

static int sgTEModelWorkAllocate(sgTEModel *model);

// XBOX 0x00030ad0 PC 0x00429c30
int sgTEModelConstruct(sgTEModel *model, void *te_model_data, sgTexArc *te_texture_data)
{
    Model *model_data;
    int n_tanms;
    sgMat4 *initial;

    if (model == 0) return -1;
    memset(model, 0, sizeof(*model));
    model_data = te_model_data;
    model->model = model_data;
    sgTEModelSetTexture(model, te_texture_data);
    if (model_data == 0) return 0;
    if (!sgTEModelWorkAllocate(model)) return -1;
    if (model_data->initial_matrices_offset) {
        int i;
        initial = (sgMat4 *)((char *)model_data + model_data->initial_matrices_offset);
        for (i = 0; i < model_data->n_skeletons; i++) sgMatrixCopy(model->matrices[i], *initial++);
    }
    {
        int i;
        for (i = 0; i < model_data->n_clusters; i++) model->weights[i] = 0.0f;
    }
    n_tanms = sgModel3NAnimateTextures(model_data);
    if (n_tanms) {
        int i;
        for (i = 0; i < n_tanms; i++) {
            model->tex_crops[i][0] = 0.0f;
            model->tex_crops[i][1] = 0.0f;
            model->tex_crops[i][2] = 0.0f;
            model->tex_crops[i][3] = 0.0f;
        }
    }
    return 0;
}

/* Memory for the model's matrices, cluster weights and texture crops. Returns 0 if there is none for the matrices. Unlike the PC's, the Xbox's is
   compiled like every other function, asks for 0 bytes when the model has no clusters (it calls _aligned_malloc all the same; the PC then asks
   for 64 bytes), and leaves tex_crops as it is when there are no animated textures (sgTEModelConstruct has cleared it). */
// XBOX 0x00030790 PC 0x00429850
static int sgTEModelWorkAllocate(sgTEModel *model)
{
    Model *model_data = model->model;
    int size;
    int n_tanms;

    if (model_data == 0) return 1;
    size = model_data->n_skeletons * sizeof(sgMat4);
    size = (size + 15) & ~15;
    model->matrices = _aligned_malloc(size, 64);
    size = model_data->n_clusters * sizeof(float);
    size = (size + 15) & ~15;
    model->weights = _aligned_malloc(size, 64);
    n_tanms = sgModel3NAnimateTextures(model_data);
    if (n_tanms) {
        size = n_tanms * sizeof(float[4]);
        model->tex_crops = _aligned_malloc(size, 64);
    }
    if (model->matrices == 0) return 0;
    return 1;
}

// XBOX 0x00030800 PC 0x00429940
void sgTEModelDestruct(sgTEModel *model)
{
    if (model->matrices) _aligned_free(model->matrices);
    model->matrices = 0;
    if (model->weights) _aligned_free(model->weights);
    model->weights = 0;
    if (model->tex_crops) _aligned_free(model->tex_crops);
    model->tex_crops = 0;
    model->model = 0;
    model->texture = 0;
}

/* These three have no address of their own (see the top of the file); sgTEModelConstruct has the first one inline. */
void sgTEModelSetTexture(sgTEModel *model, sgTexArc *te_texture_data) { model->texture = te_texture_data; }
void sgTEModelSetGlobalTexture(sgTEModel *model, sgTexArc *te_texture_data) { model->texture_global = te_texture_data; }

void sgTEModelSetTextureLoadFunction(sgTEModel *model, void (*texture_load_func)(sgTEModelTexReg *, int, int, float *))
{
    model->texture_load_func = texture_load_func;
}

// XBOX 0x00030850 PC 0x00429990
void sgTEModelSetPartHide(sgTEModel *model, u32 equip_id)
{
    if (model->weights) model->equip_flag |= 1 << equip_id;
}

// XBOX 0x00030870 PC 0x004299b0
void sgTEModelSetPartUnHide(sgTEModel *model, u32 equip_id)
{
    if (model->weights) model->equip_flag &= ~(1 << equip_id);
}

// XBOX 0x000308a0 PC 0x004299e0
u8 *sgTEModelDataSkeletonStructure(sgTEModel *model)
{
    if (model == 0) return 0;
    if (model->model == 0) return 0;
    return Model3SkeletonStructure(model->model);
}

// XBOX 0x00030ca0 PC 0x00429d10
sgMat4 *sgTEModelDataInitialMatrix(sgTEModel *model, int transform_no)
{
    static sgMat4 matrix_dummy;
    Model *model_data;
    sgMat4 *initial;

    if (model == 0) {
        sgMatrixCopy(matrix_dummy, sg_matrix_unit);
        return &matrix_dummy;
    }
    model_data = model->model;
    if (model_data == 0) {
        sgMatrixCopy(matrix_dummy, sg_matrix_unit);
        return &matrix_dummy;
    }
    if (transform_no >= sgTEModelNBones(model)) {
        sgMatrixCopy(matrix_dummy, sg_matrix_unit);
        return &matrix_dummy;
    }
    if (model_data->initial_matrices_offset) {
        initial = (sgMat4 *)((char *)model_data + model_data->initial_matrices_offset);
        return &initial[transform_no];
    }
    return 0;
}

// XBOX 0x000308c0 PC 0x00429a00
int sgTEModelNBones(sgTEModel *model)
{
    if (model->model == 0) return 0;
    return Model3NSkeletons(model->model);
}

// XBOX 0x000308e0 PC 0x00429a20
int sgTEModelNClusters(sgTEModel *model)
{
    Model *model_data = model->model;
    if (model_data == 0) return 0;
    return model_data->n_clusters;
}

// XBOX 0x000308f0 PC 0x00429a30
int sgTEModelNAnimateTextures(sgTEModel *model)
{
    if (model->model == 0) return 0;
    return sgModel3NAnimateTextures(model->model);
}

/* the model file keeps a box as rows with the half sizes in the fourth column; the game wants a matrix and a size */
// XBOX 0x00030910 PC 0x00429a50
static void Model3OBBToOBB(Model3HitObb *mobb, sgOBB *obb)
{
    sgMatrixCopy(obb->mat, sg_matrix_unit);
    sgVector3Copy(obb->mat[0], &mobb->m00);
    sgVector3Copy(obb->mat[1], &mobb->m01);
    sgVector3Copy(obb->mat[2], &mobb->m02);
    sgVector3Copy(obb->mat[3], &mobb->m03);
    obb->half_w[0] = mobb->sx;
    obb->half_w[1] = mobb->sy;
    obb->half_w[2] = mobb->sz;
    obb->half_w[3] = 1.0f;
}

// XBOX 0x00030970 PC 0x00429ad0
sgTEModelHit *sgTEModelGetHit(sgTEModel *model, int bone_idx)
{
    Model *model_data = model->model;
    void *entry;
    if (model_data == 0) return 0;
    entry = Model3SkeletonHitEntry(model_data, bone_idx);
    return entry;
}

// XBOX 0x00030990 PC 0x00429af0
int sgTEModelHitNParts(sgTEModelHit *hit)
{
    if (hit == 0) return 0;
    return Model3HitEntryNData(hit);
}

// XBOX 0x000309b0 PC 0x00429b10
int sgTEModelHitPartType(sgTEModelHit *hit, int hit_part_no)
{
    int kind = 0;
    if (hit) kind = Model3HitEntryNthKind(hit, hit_part_no);
    return kind;
}

// XBOX 0x000309d0 PC 0x00429b30
int sgTEModelHitPartID(sgTEModelHit *hit, int hit_part_no)
{
    int id = 0;
    if (hit) id = Model3HitEntryNthId(hit, hit_part_no);
    return id;
}

// XBOX 0x000309f0 PC 0x00429b50
void sgTEModelHitPartGetOBB(sgTEModelHit *hit, int hit_part_no, sgOBB *obb)
{
    Model3HitObb *mobb;
    if (hit == 0) return;
    mobb = Model3HitEntryNthBody(hit, hit_part_no);
    if (mobb == 0) return;
    Model3OBBToOBB(mobb, obb);
}

// XBOX 0x00030a20 PC 0x00429b80
void sgTEModelHitPartGetSpehere(sgTEModelHit *hit, int hit_part_no, sgSphere *sphere)
{
    Model3HitSphere *mball;

    if (hit == 0) return;
    mball = Model3HitEntryNthBody(hit, hit_part_no);
    if (mball == 0) return;
    sgVector3Copy(sphere->center, &mball->cx);
    sphere->center[3] = 1.0f;
    sphere->radius = mball->radius;
}

// XBOX 0x00030a70 PC 0x00429bc0
void sgTEModelHitPartGetAABBWithOffset(sgTEModelHit *hit, int hit_part_no, sgAABB *aabb, float *offset)
{
    Model3HitAabb1 *maabb;

    if (hit == 0) return;
    maabb = Model3HitEntryNthBody(hit, hit_part_no);
    sgVector3Copy(aabb->bmin, &maabb->min_x);
    aabb->bmin[3] = 1.0f;
    sgVector3Copy(aabb->bmax, &maabb->max_x);
    aabb->bmax[3] = 1.0f;
    sgVector3Copy(offset, &maabb->cx);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
