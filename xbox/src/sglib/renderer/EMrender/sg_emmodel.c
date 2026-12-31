/* sglib/renderer/EMrender/sg_emmodel.c: a model of the room renderer as the game holds it (sgEMModel): a room, or a single thing in it. The six
   functions behind sgEMModelConstruct each set or give one field; they have no address of their own: the linker made each one with
   identical functions of other files, and the address above each is where the game's callers find it. */
#include "sg_emrender.h"
#include "sg_utility.h"

// XBOX 0x000292f0 PC 0x00422410
void sgEMModelConstruct(sgEMModel *em_model) { sgQzero(em_model, sizeof(*em_model)); }
// XBOX 0x00029300 PC 0x004cf800
void sgEMModelSetModelData(sgEMModel *em_model, void *model_data) { em_model->model_data = model_data; }
// XBOX 0x000d2b80 PC 0x004cf770
void *sgEMModelModelData(sgEMModel *em_model) { return em_model->model_data; }
// XBOX 0x00024080 PC 0x004194d0
void sgEMModelSetTexture(sgEMModel *em_model, void *texture_data) { em_model->texture_normal = texture_data; }
// XBOX 0x0014e700 PC 0x004fe160
void *sgEMModelTexture(sgEMModel *em_model) { return em_model->texture_normal; }
// XBOX 0x00020f40 PC 0x004194b0
void sgEMModelSetGlobalTexture(sgEMModel *em_model, void *texture_data) { em_model->texture_global = texture_data; }
// XBOX 0x00020f50 PC 0x00453ca0
void *sgEMModelGlobalTexture(sgEMModel *em_model) { return em_model->texture_global; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
