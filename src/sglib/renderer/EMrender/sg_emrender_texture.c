/* sglib/renderer/EMrender/sg_emrender_texture.c: gives a block's picture and color table to Direct3D.
   It still returns the PS2's register value for them (TEX0), but made from an empty texture: only the parts that say how texture and color
   combine count. gsSetTexFunc reads them (sg_emrender_vu1.c). */
#include "gamemain.h"           /* GAME_STAGE_FOREST */
#include "sg_emrender.h"
#include "pc_d3d.h"
#include "enemy.h"

static sgTexture dummy_tex;                     /* not in the PS2 prototype: always empty; the TEX0 functions get it in place of the real texture.
                                                   ORDER: the name */
void *pcEMTextureNow[2] = { 0 };                /* not in the PS2 prototype: picture and color table kept for blocks without any, see below */

/* Not in the PS2 prototype: in three scenes of the forest a block without a picture gets that of the last block with picture 5 and color table 5.
   In all other scenes it is drawn without one. */
#define IS_FOREST_SCENE (EnemyNowStage() == GAME_STAGE_FOREST && (EnemyNowScene() == 19 || EnemyNowScene() == 5 || EnemyNowScene() == 7))

/* Sets the block's picture. Returns TEX0, or 0 if there is no picture. */
// PC 0x004232b0
unsigned __int64 sgEMRenderTextureSetup(sgEMDrawBlock *block)
{
    sgTexArc *texarc;
    sgTexData *texdata;
    unsigned __int64 tex0 = 0;
    sgClutData *clutdata;
    int clut_idx;
    int palette_idx;

    /* the numbers of pictures and color tables count from 1; 0: none. A color table or palette that the file does not have
       becomes the first one */
    if (block->texture_id > 0) {
        texarc = em_render_work.texture_addr[block->texture_bank];
        if (texarc == 0) return 0;
        texdata = sgTexArcGetTexture(texarc, block->texture_id - 1);
        if (texdata) {
            pcTexSet(texdata, 0);
            if (block->clut_id > 0) {
                clut_idx = (block->clut_id - 1) & 0xff;
                palette_idx = block->palette_idx;
                if (clut_idx >= sgTexArcNClut(texarc)) clut_idx = 0;
                clutdata = sgTexArcGetClut(texarc, clut_idx);
                if (palette_idx >= sgClutDataNPalettes(clutdata)) palette_idx = 0;
                pcTexSetClut((u32)clutdata, 0, palette_idx);
                tex0 = sgTextureTEX02(&dummy_tex, TCC_ALPHA, TFX_MODULATE, 0, 0, 1);
                if (IS_FOREST_SCENE) {
                    if (block->texture_id == 5 && block->clut_id == 5) {
                        pcEMTextureNow[0] = texdata;
                        pcEMTextureNow[1] = clutdata;
                    }
                }
            } else {
                tex0 = sgTextureTEX0(&dummy_tex, TCC_ALPHA, TFX_MODULATE);
            }
        }
    } else {
        if (IS_FOREST_SCENE) {
            if (pcEMTextureNow[0] && pcEMTextureNow[1]) {
                pcTexSet(pcEMTextureNow[0], 0);
                pcTexSetClut((u32)pcEMTextureNow[1], 0, 0);
            }
        } else {
            IDirect3DDevice8_SetTexture(d3d_device, 0, NULL);
        }
    }
    return tex0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
