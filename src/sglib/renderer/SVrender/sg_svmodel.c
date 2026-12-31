/* sglib/renderer/SVrender/sg_svmodel.c: the handle of one shadow-volume model.
   sgSVModelSetModelData has no address of its own on the PC: the linker made it one with sgAnimeMixerSetOutput (0x4194d0). */
#include "sg_renderer.h"

// PC 0x00424930
void sgSVModelConstruct(sgSVModel *sv_model)
{
    sv_model->local_matrices = 0;
    sv_model->model = 0;
    sv_model->flag = 0;
}

// PC 0x004194d0
void sgSVModelSetModelData(sgSVModel *sv_model, void *model_data) { sv_model->model = model_data; }

// PC 0x00424940
void sgSVModelSetMatrices(sgSVModel *sv_model, sgMat4 *mats)
{
    sv_model->local_matrices = mats;
    sv_model->flag = 0;
}

// PC 0x00424960
void sgSVModelSetRootMatrix(sgSVModel *sv_model, sgMat4 *mat)
{
    sv_model->local_matrices = mat;
    sv_model->flag = 1;
}

// PC 0x00424980
sgMat4 *sgSVModelMatrices(sgSVModel *sv_model)
{
    if (!sv_model) return 0;
    return sv_model->flag != 0 ? 0 : sv_model->local_matrices;
}

// PC 0x004249a0
sgMat4 *sgSVModelRootMatrix(sgSVModel *sv_model)
{
    if (!sv_model) return 0;
    return sv_model->flag == 0 ? 0 : sv_model->local_matrices;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
