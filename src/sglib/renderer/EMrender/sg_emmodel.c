/* sglib/renderer/EMrender/sg_emmodel.c: a model of the room renderer as the game holds it (sgEMModel): a room, or a single thing in it. The six
   functions behind sgEMModelConstruct each set or give one field; they have no address of their own on the PC: the linker made each one with
   identical functions of other files, and the address above each is where the game's callers find it. */
#include "sg_emrender.h"
#include "sg_utility.h"

// PC 0x00422410
void sgEMModelConstruct(sgEMModel *em_model) { sgQzero(em_model, sizeof(*em_model)); }
// PC 0x004cf800
void sgEMModelSetModelData(sgEMModel *em_model, void *model_data) { em_model->model_data = model_data; }
// PC 0x004cf770
void *sgEMModelModelData(sgEMModel *em_model) { return em_model->model_data; }
// PC 0x004194d0
void sgEMModelSetTexture(sgEMModel *em_model, void *texture_data) { em_model->texture_normal = texture_data; }
// PC 0x004fe160
void *sgEMModelTexture(sgEMModel *em_model) { return em_model->texture_normal; }
// PC 0x004194b0
void sgEMModelSetGlobalTexture(sgEMModel *em_model, void *texture_data) { em_model->texture_global = texture_data; }
// PC 0x00453ca0
void *sgEMModelGlobalTexture(sgEMModel *em_model) { return em_model->texture_global; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
