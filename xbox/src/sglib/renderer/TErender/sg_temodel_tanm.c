/* sglib/renderer/TErender/sg_temodel_tanm.c: does a model have animated textures, and how many. */
#include "sg_renderer.h"

// XBOX 0x00030d10 PC 0x00429d80
int sgModel3HasAnimateTexture(Model *model) { return model->tanmparams != 0; }

/* the table at tanmparams has one entry per texture position; an entry that is not 0 is animated */
// XBOX 0x00030d20 PC 0x00429d90
int sgModel3NAnimateTextures(Model *model)
{
    int i;
    int n_textures;
    int n_tanms = 0;
    int *tanm_id;

    if (model->tanmparams == 0) return 0;
    n_textures = model->n_text_poses;
    tanm_id = (int *)((char *)model + model->tanmparams);
    for (i = 0; i < n_textures; i++, tanm_id++) {
        if (*tanm_id) n_tanms++;
    }
    return n_tanms;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
