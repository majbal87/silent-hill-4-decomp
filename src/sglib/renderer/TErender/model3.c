/* sglib/renderer/TErender/model3.c: drawing one skinned model (a character, a weapon, a thing), from the top. sgTERenderDraw calls Model3DrawPre,
   Model3Draw and Model3DrawPost for each.

   Model3Draw goes step by step: what is the same for the whole model (camera, matrices, fog), the bones' matrices, then whether it is on the screen
   at all; then the textures, the lights, and the points that the clusters move; and last the two lists of parts (model3_vu1.c). How the parts are
   blended and tested is what the game has set before (model3_env.c). */
#include "sg_terender.h"
#include "pc_d3d.h"
#include <d3dx8math.h>

/* The scene's fog color as one number, as Direct3D wants it: red, green, blue from the top. ktSetFogColor keeps blue in x and red in z. */
// PC 0x00426d80
static unsigned int UIntFogcol(void)
{
    sgVec4 f;
    int i[4];

    *(ktVec *)f = kt_scene_global_work.current.fog_col;
    sceVu0FTOI0Vector(i, f);
    return i[0] + (i[1] << 8) + (i[2] << 16);
}

/* "skeletons" are bones, here and in all names of this renderer */
int Model3NSkeletons(Model *model) { return model->n_skeletons; }

/* The bones' parents, one byte per bone. In the file each number is doubled; the first call halves them, once (bit 0 of flag). */
// PC 0x00426de0
u8 *Model3SkeletonStructure(Model *model)
{
    u8 *structure = (u8 *)model + model->skeleton_structure_offset;
    int i;
    u8 d;

    if (!(model->flag & 1)) {
        for (i = 0; (u32)i < model->n_skeletons; i++) {
            d = structure[i];
            if (d < 0xfe) d >>= 1;
            structure[i] = d;
        }
        model->flag |= 1;
    }
    return structure;
}

/* The states of Direct3D that every model starts from: no blending, all four texture stages off. The depth and alpha tests set here do not last:
   DrawParts sets those that the game has chosen (Model3EnvApplyTEST). The fog is turned on by MakeParams. */
// PC 0x00426e20
void Model3DrawPre(void)
{
    shaderSetVertex(-1);
    SET_RS(D3DRS_ZENABLE, D3DZB_TRUE);
    SET_RS(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    SET_RS(D3DRS_ZWRITEENABLE, TRUE);
    SET_RS(D3DRS_FOGENABLE, FALSE);
    SET_RS(D3DRS_FOGCOLOR, 0xffffffff);
    SET_RS(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
    SET_RS(D3DRS_RANGEFOGENABLE, FALSE);
    SET_RS(D3DRS_ALPHABLENDENABLE, FALSE);
    SET_RS(D3DRS_ALPHATESTENABLE, FALSE);
    SET_RS(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
    SET_RS(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
#define STAGE_OFF(n) \
    SET_TSS(n, D3DTSS_COLOROP, D3DTOP_DISABLE); \
    SET_TSS(n, D3DTSS_COLORARG1, D3DTA_TEXTURE); \
    SET_TSS(n, D3DTSS_COLORARG2, D3DTA_CURRENT); \
    SET_TSS(n, D3DTSS_ALPHAOP, D3DTOP_DISABLE); \
    SET_TSS(n, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); \
    SET_TSS(n, D3DTSS_ALPHAARG2, D3DTA_CURRENT)
    STAGE_OFF(0);
    STAGE_OFF(1);
    STAGE_OFF(2);
    STAGE_OFF(3);
#define STAGE_SAMPLING(n) \
    SET_TSS(n, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP); \
    SET_TSS(n, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP); \
    SET_TSS(n, D3DTSS_MAGFILTER, D3DTEXF_LINEAR); \
    SET_TSS(n, D3DTSS_MINFILTER, D3DTEXF_LINEAR)
    STAGE_SAMPLING(0);
    STAGE_SAMPLING(1);
    STAGE_SAMPLING(2);
    STAGE_SAMPLING(3);
}

/* Takes the shaders away again. The two pixel shaders of pcSetFadeColor stay: whoever called that also ends it. */
// PC 0x00427220
void Model3DrawPost(void)
{
    shaderSetVertex(-1);
    if (pixel_shader_now != PIXEL_SHADER_FADE && pixel_shader_now != PIXEL_SHADER_FADE_TEXTURE) shaderSetPixel(PIXEL_SHADER_NONE);
}

/* shader constants 10 to 13: from the camera's view to the screen; 4: the fog. They hold for all parts of the model. */
// PC 0x00427250
static void MakeParams(void)
{
    D3DXMATRIX vsm;
    float fog[4];

    D3DXMatrixTranspose(&vsm, (D3DXMATRIX *)model3_junk.vsm);
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 10, &vsm, 4);
    fog[0] = kt_scene_global_work.current.fog_a;
    fog[1] = kt_scene_global_work.current.fog_b;
    fog[2] = 0.0f;
    fog[3] = 0.0f;
    IDirect3DDevice8_SetVertexShaderConstant(d3d_device, 4, fog, 1);
    SET_RS(D3DRS_FOGENABLE, TRUE);
    SET_RS(D3DRS_FOGCOLOR, model3_junk.fogcol);
}

/* mwm: moves the whole model (the game gives the unit matrix); wsm: from the world to the screen, not used further on the PC. func_data is not used.
   The camera's position is always 0, 0, 0 (sg_terender.c). At the end the test for depth and alpha is back to the usual one: the game's choice
   counts for one model only. But a model that is not on the screen leaves it as it is. */
// PC 0x004272e0
void Model3Draw(void *model_, void *work_, float mwm[4][4], float wsm[4][4], void *func_data)
{
    Model *model = model_;
    ModelWork *work = work_;

    if (model->id != SG_TE_MODEL_ID) return;

    sgVectorCopy(model3_junk.camera, sgTERenderCameraPosition());
    sgMatrixCopy(model3_junk.wvm, *sgTERenderWorldViewMatrix());
    sgMatrixCopy(model3_junk.vsm, *sgTERenderViewScreenMatrix());
    sceVu0CopyMatrix(model3_junk.wsm, wsm);
    sceVu0InversMatrix(model3_junk.vwm, model3_junk.wvm);
    model3_junk.fogcol = UIntFogcol();
    ModelCommonWorkFlip();
    MakeParams();
    Model3UpdateMatrices(model, work, mwm);
    if (Model3BoxClip(model)) {                 /* not on the screen */
        ModelCommonWorkFlip();
        return;
    }

    Model3UpdateTextures(model, work);
    Model3UpdateEnvelopeMatrices(model, work);
    Model3UpdateLightEnv(model, work);
    Model3UpdateGlobalAmbient();
    Model3UpdateClusters(model, work);
    sgTexManageSync();

    Model3Vu1ResetTexture();
    Model3DrawVu1Parts(model, work);
    Model3Vu1ResetTexture();
    Model3DrawVu0Parts(model, work);
    Model3Vu1ResetTexture();

    Model3EnvResetTEST();
    Model3EnvApplyTEST(model3_env.test);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
