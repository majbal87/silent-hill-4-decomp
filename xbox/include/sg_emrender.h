/* sglib/renderer/EMrender: the renderer of the rooms ("EM": the map's models). The game sets the camera, the lights and the fog, then hands over an
   sgEMModel: the room, an extra map or a single thing in it, such as a door or the fridge. The renderer draws the blocks of its model file.
   A room is drawn in two halves, sgEMRenderDrawVU1Part and sgEMRenderDrawVU0Part (what is see-through), and so is the second map that two forest scenes
   add (GameCommonSetAdditionalBG); everything else with sgEMRenderDraw.
   Characters have their own renderer, sg_renderer.h.
   Structures and field names are the developers', from the prototype's debug data, unless docs/our-names.tsv lists them or a comment says
   that the prototype does not have them. */
#ifndef SG_EMRENDER_H
#define SG_EMRENDER_H
#include "sg_math.h"
#include "sg_camera.h"
#include "sg_screen.h"
#include "sg_light.h"
#include "sg_bone.h"
#include "sg_texture.h"
#include "sg_sot.h"

typedef struct sgEMModel {
    void *texture_normal;                     /* 00  texture file of the room */
    void *texture_global;                     /* 04  texture file of the stage */
    void *texture_semitrans;                  /* 08 */
    void *model_data;                         /* 0c  sgEMRenderModelTop */
    sgBone *parent_bone;                      /* 10  moves the whole model; 0: it stands where it was made */
} sgEMModel;                                  /* 0x14 bytes */

typedef enum sgEMLightingMode {
    SG_EM_LIGHTING_OFF, SG_EM_LIGHTING_MUL, SG_EM_LIGHTING_OFFSET_MUL, SG_EM_LIGHTING_ADD
} sgEMLightingMode;

/* ---------------------------------------------------------------- the model file */

#define SG_EM_MODEL_TYPE_ID 0xfc030001
typedef struct sgEMRenderModelTop {
    u32 type_id;                              /* 00 */
    u32 version;                              /* 04 */
    u32 normal_group_offset;                  /* 08  to an sgEMDrawGroup; 0: none */
    u32 overdraw_group_offset;                /* 0c  drawn over the first group */
    u32 transparency_group_offset;            /* 10  see-through; only files of rooms have it */
    u32 matrices_offset;                      /* 14 */
    u32 n_matrices;                           /* 18 */
    u32 additional_data;                      /* 1c  bit 0: it may be lit by lights */
    u32 reserved_08[8];                       /* 20  (reserved_08 to reserved_0f) */
} sgEMRenderModelTop;                         /* 0x40 bytes */
typedef struct sgEMDrawGroup {
    u32 n_blocks;                             /* 0 */
    u32 block_offsets[1];                     /* 4  to the first block, from the start of the group; the others hang on it */
} sgEMDrawGroup;
typedef struct sgEMDrawBlock {
    int next_block_offset;                    /* 00  from this block; 0: the last one */
    int params_offset;                        /* 04  to sgEMDrawBlockParams */
    int parts_offset;                         /* 08  to a pcFileRoomPart (pc_preload.h) */
    short texture_id;                         /* 0c */
    short texture_bank;                       /* 0e  0: the room's texture file, 1: the stage's */
    short clut_id;                            /* 10  color table; this one and texture_id count from 1, 0: none */
    short palette_idx;                        /* 12 */
    int bounding_box_offset;                  /* 14  0: none */
    short matrix_index;                       /* 18 */
    u8 backclip;                              /* 1a  1: surfaces seen from behind are left out */
    u8 pad0;                                  /* 1b */
    int pad1;                                 /* 1c */
} sgEMDrawBlock;                              /* 0x20 bytes */
typedef struct sgEMDrawBlockBBox {
    float bmin[4];                            /* 00 */
    float bmax[4];                            /* 10 */
} sgEMDrawBlockBBox;
/* values for the PS2's drawing registers */
typedef struct sgEMDrawBlockParams {
    u64 dma_tag[2];                           /* 00 */
    u64 part_giftag[2];                       /* 10 */
    u64 tex0;                                 /* 20 */
    u64 clamp;                                /* 28 */
    u32 tex1;                                 /* 30 */
    u32 alpha;                                /* 34 */
    u32 prim;                                 /* 38 */
    u32 nb_parts;                             /* 3c */
} sgEMDrawBlockParams;                        /* 0x40 bytes */

/* ---------------------------------------------------------------- what is being drawn, and how */

typedef struct sgEMPointLight {
    sgVec4 light_pos;                         /* 00 */
    sgVec4 light_color;                       /* 10 */
    sgVec4 params;                            /* 20  brightness = params[0] / distance + params[1] */
    float linear_a;                           /* 30  nobody reads these two: brightness as a line, distance * linear_a + linear_b */
    float linear_b;                           /* 34 */
    float radius;                             /* 38  no light beyond */
    int valid;                                /* 3c */
} sgEMPointLight;                             /* 0x40 bytes */
typedef struct sgEMRenderWork {
    sgCamera *camera;                         /* 000 */
    sgScreen *screen;                         /* 004 */
    u64 gs_test;                              /* 008  the game's own depth and alpha test, */
    u64 gs_alpha;                             /* 010  and its own blending, */
    int gs_test_alter;                        /* 018  if it has chosen one */
    int gs_alpha_alter;                       /* 01c */
    u32 fog_col;                              /* 020  as Direct3D wants it (64 bits on the PS2) */
    float fog_a;                              /* 024 */
    float fog_b;                              /* 028 */
    int fog_enable;                           /* 02c */
    sgBone *parent;                           /* 030 */
    sgEMLightingMode light_mode_set;          /* 034  what the game chose */
    sgEMLightingMode light_mode;              /* 038  what the model allows of it */
    int light_alpha_enable;                   /* 03c  always 0: nobody sets it */
    sgLight *lights[8];                       /* 040 */
    sgVec4 light_color_offset;                /* 060  always 0: nobody sets it */
    sgVec4 light_add_color;                   /* 070 */
    sgMat4 aabb_clip_local_projection;        /* 080 */
    sgMat4 local_world;                       /* 0c0 */
    sgMat4 local_projection;                  /* 100 */
    sgMat4 local_screen;                      /* 140 */
    sgMat4 projection_screen;                 /* 180 */
    sgMat4 normal_light_matrix;               /* 1c0 */
    sgMat4 light_color_matrix;                /* 200 */
    int light_matrix_enable;                  /* 240  there is an ambient light or one with a direction */
    sgEMPointLight point_lights[8];           /* 244 */
    int n_point_lights;                       /* 444 */
    void *texture_addr[2];                    /* 448  by texture_bank */
    sgMat4 *matrices;                         /* 450 */
    int data_version;                         /* 454 */
    int z_buffer_offset;                      /* 458 */
} sgEMRenderWork;                             /* 0x460 bytes */
extern sgEMRenderWork em_render_work;
#define EM_SKIP_NONE 0                        /* pc_em_block_to_skip: a block that sgEMRenderBlockVU1Draw leaves out */
#define EM_SKIP_4TH  1
#define EM_SKIP_17TH 2
extern u8 pc_em_block_to_skip;               /* not in the prototype; see sgEMRenderDrawVU1Part */

/* the point lights that reach the block being drawn */
typedef struct sgEMBlockLights {
    sgEMPointLight *valid_points[4];          /* 00 */
    int n_valid_points;                       /* 10 */
} sgEMBlockLights;

extern void *pcEMTextureNow[2];               /* sg_emrender_texture.c; the game clears it for a new scene */

/* ---------------------------------------------------------------- the functions
   sg_emmodel.c. All but the first give or set one field. */
void sgEMModelConstruct(sgEMModel *em_model);
void sgEMModelSetModelData(sgEMModel *em_model, void *model_data);
void *sgEMModelModelData(sgEMModel *em_model);
void sgEMModelSetTexture(sgEMModel *em_model, void *texture);
void *sgEMModelTexture(sgEMModel *em_model);
void sgEMModelSetGlobalTexture(sgEMModel *em_model, void *texture);
void *sgEMModelGlobalTexture(sgEMModel *em_model);

/* sg_emrender.c: what the game calls. The state counts for every model until it is changed */
void sgEMRenderStateSetCamera(sgCamera *camera_);
void sgEMRenderStateSetScreen(sgScreen *screen_);
void sgEMRenderStateSetFogEnable(int use_fog);
void sgEMRenderStateSetFogParam(float near_, u8 near_pow, float far_, u8 far_pow);
void sgEMRenderStateSetFogColor(u8 *fog_color);
void sgEMRenderStateSetGS_ALPHA(u64 alpha);   /* ALPHA_... and TEST_... of sg_texture.h; Reset: as the model says, and TEST_NEAR_ALPHA */
void sgEMRenderStateResetGS_ALPHA(void);
void sgEMRenderStateSetGS_TEST(u64 test);
void sgEMRenderStateResetGS_TEST(void);
void sgEMRenderStateSetLightingMode(sgEMLightingMode val);
void sgEMRenderStateAddLight(sgLight *light); /* keeps the pointer, not a copy. Up to 8 */
void sgEMRenderStateRemoveLight(sgLight *light);
void sgEMRenderStateRemoveLightAll(void);
void sgEMRenderStateSetZValueOffset(int d);
void sgEMRenderInit(void);
void sgEMRenderDraw(sgEMModel *em_model);
void sgEMRenderDrawVU1PartWait(void);         /* empty here */
void sgEMRenderDrawVU1Part(sgEMModel *em_model);
void sgEMRenderDrawVU0Part(sgEMModel *em_model);

/* for the renderer itself: sg_emrender_misc.c */
void VU0_MemAccessWait(void);                                   /* empty here */
/* sg_emrender_ot.c: without use here, see sg_emrender_vu0.c */
void sgEMRenderOtPacketBufferReset(void);
void *sgEMRenderOtPacketBufferGet(void);
void sgEMRenderOtPacketBufferFix(int size);
sgSot *sgEMRenderSot(void);
sgSotEnv *sgEMRenderSotEnv(void);
/* sg_emrender_sub.c */
int sgEMRenderViewClipAABB(float *bmin, float *bmax);         /* 1: the box is not in the picture */
void sgEMRenderCheckValidPointLight(sgEMBlockLights *stat, sgEMDrawBlockBBox *bbox);
/* sg_emrender_texture.c */
u64 sgEMRenderTextureSetup(sgEMDrawBlock *block);
/* sg_emrender_vu0.c */
void sgEMRenderInitVU0Part(void);
void sgEMRenderPreVU0Draw(void);
void sgEMRenderBlockVU0SortDraw(sgEMDrawBlock *block_);
/* sg_emrender_vu1.c */
void sgEMRenderInitVU1Part(void);
void sgEMRenderPreVU1Draw(void);
void sgEMRenderBlockVU1Draw(sgEMDrawBlock *block_);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
