/* sglib/renderer/TErender/model3_texture.c: which textures the model is drawn with. For every texture position of the model, the picture
   and the color table are looked up in the texture files the game has handed over: the model's own, and a global one.
   The result stands in model_common_work->text_pos_params, from where SetPartTexture (model3_vu1.c) takes it. */
#include "sg_terender.h"

/* Sony's macro for the CLAMP register (SCE_GS_SET_CLAMP): how a texture repeats. Mode 3 repeats a part of it: min is a mask, max an offset. */
#define GS_SET_CLAMP(wms, wmt, minu, maxu, minv, maxv) \
    ((u64)(wms) | ((u64)(wmt) << 2) | ((u64)(minu) << 4) | ((u64)(maxu) << 14) | ((u64)(minv) << 24) | ((u64)(maxv) << 34))

/* a texture position as the model's file has it: which entry of the model's list of pictures, and the number of the color table. Both numbers of
   pictures and of color tables count from 1 there. */
typedef struct TextPos { int block_index; int texture_no; } TextPos;      /* texture_no: the color table, whatever its name says */

static sgTexture dummy_tex;                     /* not in the prototype: always empty; the TEX0 functions get it in place of the real texture. ORDER: the name */
static void *tex_data_addr;
static void *global_tex_data_addr;

// XBOX 0x0002eae0 PC 0x00428170
void sgModel3SetTextureDataAddr(void *addr) { tex_data_addr = addr; }
// XBOX 0x0002eaf0 PC 0x00428180
void sgModel3SetGlobalTextureDataAddr(void *addr) { global_tex_data_addr = addr; }
sgTexArc *sgModel3TextureData(void) { return tex_data_addr; }
sgTexArc *sgModel3GlobalTextureData(void) { return global_tex_data_addr; }

/* Fills in one texture position, unless the game has a function of its own for the model (texture_load_func).
   texture_no: bit 8 chooses the global texture file. clut_no: below 0 for a picture without a color table.
   crop: for an animated texture, the part of the picture to show (u0, v0, width, height as shares of the whole). */
// XBOX 0x0002eb00 PC 0x00428190
void sgModelDefaultTextureLoad(sgTEModelTexReg *param_, int texture_no, int clut_no, float *crop)
{
    Model3TextPosParam *param = (Model3TextPosParam *)param_;
    sgTexArc *tdata_addr = sgModel3TextureData();
    sgTexture *tex;
    sgTexData *tex_head;

    param->clut = 0;
    param->texture = 0;
    if (texture_no & 0x100) {
        tdata_addr = sgModel3GlobalTextureData();
        texture_no &= 0xff;
    }
    if (tdata_addr == 0) return;

    tex_head = sgTexArcGetTexture(tdata_addr, texture_no);
    param->texture = pcTexArcTexture(tdata_addr, texture_no);
    tex = sgTexManageTexture(sgTexManageTexDataConfirm(tex_head));
    if (clut_no >= 0) {
        sgTexArcGetClut(tdata_addr, clut_no);
        param->clut = pcTexArcClutTexture(tdata_addr, clut_no);
        param->tex0 = sgTextureTEX02(&dummy_tex, TCC_ALPHA, TFX_MODULATE, 0, 0, 1);
    } else {
        param->tex0 = sgTextureTEX0(&dummy_tex, TCC_ALPHA, TFX_MODULATE);
    }

    param->clamp = 0;
    param->has_crop = 0;
    if (crop && crop[2] != 0.0f) {
        param->clamp = GS_SET_CLAMP(3, 3, (int)(crop[2] * tex->w) - 1, (int)(crop[0] * tex->w),
                                    (int)(crop[3] * tex->h) - 1, (int)(crop[1] * tex->h));
        param->has_crop = 1;
        param->crop[0] = crop[0];
        param->crop[1] = crop[1];
        param->crop[2] = crop[2];
        param->crop[3] = crop[3];
    }
}

/* all texture positions of the model. An animated one also gets its crop, which the character's animation changes. */
// XBOX 0x0002ec70 PC 0x00428300
void sgModel3UpdateTextures(Model *model, ModelWork *work)
{
    int n_texture_blocks = model->n_texture_blocks;
    int *texture_blocks = (int *)((char *)model + model->texture_blocks_offset);
    int n_text_poses = model->n_text_poses;
    TextPos *text_poses = (TextPos *)((char *)model + model->text_poses_offset);
    int texture_ids[20];                      /* the PC has room for 32 */
    int *tanm_ids;
    int specular;
    int i;
    Model3TextPosParam *params;

    if (model->revision < 3 || model->flag & 0x40000000) specular = 1;
    else specular = 0;

    tanm_ids = 0;
    for (i = 0; i < n_texture_blocks; i++) texture_ids[i] = texture_blocks[i];
    if (sgModel3HasAnimateTexture(model)) tanm_ids = (int *)((char *)model + model->tanmparams);
    if (sgModel3TextureData()) {
        params = model_common_work->text_pos_params;
        for (i = 0; i < n_text_poses; i++, params++) {
            float *crop = 0;
            int tex_id = texture_ids[text_poses[i].block_index] - 1;
            int clut_id = text_poses[i].texture_no - 1;

            if (tanm_ids && tanm_ids[i]) crop = work->crops[tanm_ids[i] & 0xfff];
            params->has_crop = 0;
            if (work->texture_load_func == 0) sgModelDefaultTextureLoad((sgTEModelTexReg *)params, tex_id, clut_id, crop);
            else work->texture_load_func((sgTEModelTexReg *)params, tex_id, clut_id, crop);
        }
        if (specular) model_common_work->specular_mapping_tex0 = SpecularMappingTEX0();
    }
}

// XBOX 0x0002eda0 PC 0x00428430
void Model3UpdateTextures(Model *model, ModelWork *work) { sgModel3UpdateTextures(model, work); }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
