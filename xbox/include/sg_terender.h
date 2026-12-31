/* sglib/renderer/TErender: the renderer of characters and things. Three parts: the scene (fog and ambient light), what the files of the renderer share
   among themselves, and at the end what the game calls (sg_terender.c). Its lights stand in the middle (sg_terender_light.c). Models and their hit
   shapes are in sg_renderer.h.
   To draw a character the game calls sfCharacterDraw (sf_geometry.h), which calls sgTERenderDraw.
   Structures and field names are the developers', from the prototype's debug data, unless docs/our-names.tsv lists them or a comment says
   that the prototype does not have them. */
#ifndef SG_TERENDER_H
#define SG_TERENDER_H
#include "sg_renderer.h"
#include "sg_texture.h"

/* ---------------------------------------------------------------- pc/kt_scene.c, of Konami's library "kt": the scene
   Other files read only the fog's color, fog_a and fog_b, the ambient light and the two clipping distances. The rest is set and never asked for,
   or not even set.
   The game sets the fog through sfScene... (sf_geometry.h). */

typedef struct ktVec { float x, y, z, w; } ktVec;             /* not aligned */
typedef struct ktScene {
    ktVec fog_col;                            /* 00  x: blue, y: green, z: red; 0 to 255 */
    int fog_near;                             /* 10 */
    int fog_far;                              /* 14 */
    float fog_a;                              /* 18  what is left of a thing at a depth: fog_a + fog_b / depth */
    float fog_b;                              /* 1c */
    u8 fog_pow;                               /* 20 */
    ktVec ambi;                               /* 24  ambient light: red, green, blue; 1: full */
    int projection;                           /* 34 */
    int width;                                /* 38 */
    int height;                               /* 3c */
    int clip_width;                           /* 40 */
    int clip_height;                          /* 44 */
    int near_clip;                            /* 48 */
    int far_clip;                             /* 4c */
    int z_min;                                /* 50 */
    int z_max;                                /* 54 */
    int light_n;                              /* 58 */
    void *light;                              /* 5c  ktLight */
    float para_mat[4][4];                     /* 060 */
    float para_col[4][4];                     /* 0a0 */
    float vs[4][4];                           /* 0e0 */
    float vs0[4][4];                          /* 120 */
    float wv[4][4];                           /* 160  world to view */
    float r_wv[4][4];                         /* 1a0 */
    float vw[4][4];                           /* 1e0 */
    float ws[4][4];                           /* 220 */
    float ws0[4][4];                          /* 260 */
    float vc[4][4];                           /* 2a0 */
    float cs[4][4];                           /* 2e0 */
    float vd[4][4];                           /* 320 */
    float vg[4][4];                           /* 360 */
    float vd24[2][4];                         /* 3a0 */
    float vg24[2][4];                         /* 3c0 */
    float vs24[2][4];                         /* 3e0 */
    ktVec rev;                                /* 400 */
    char is_link_change;                      /* 410 */
    char is_para_change;                      /* 411 */
    char is_change;                           /* 412 */
    char is_rev;                              /* 413 */
    char unknown_414[4];                      /* 414 ktInitScene clears 0x418 bytes, four more than the prototype's fields need */
} ktScene;                                    /* 0x418 bytes. From para_mat on only wv and is_change are ever written; the other
                                                 fields are the prototype's, laid out without gaps */
typedef struct ktSceneGlobalWork { ktScene current; } ktSceneGlobalWork;
extern ktSceneGlobalWork kt_scene_global_work;

void ktClearLight(void);
ktScene *ktGetSceneContext(void);                             /* gives 0 */
void ktInitScene(void);
void ktInitSceneContext(ktScene *scene);                      /* scene is not used */
void ktSetFogColor(float r, float g, float b);
void ktSetFogNearFar(int fog_near, int fog_far);
void ktSetFogPower(int power);                                /* 0 to 255 */
void ktSetProjection(int projection);
void ktSetCrtSize(int width, int height);
void ktSetNearClip(int near_clip);
void ktSetFarClip(int far_clip);
void ktSetZBuffMinMax(int z_min, int z_max);
void ktSetAtmosphereAmbient(float r, float g, float b);
void ktSetFoceClipSize(int width, int height);                /* (the developers' spelling) */
void ktSetWorldViewMatrix(float wvm[4][4]);

/* ---------------------------------------------------------------- the work of one model while it is drawn */

typedef struct ModelWork {
    u32 id;                                   /* 00  0xfffe0003 */
    sgMat4 *matrices;                         /* 04  one per bone */
    float *cluster_weights;                   /* 08 */
    float (*crops)[4];                        /* 0c  one per animated texture */
    u_long128 equipment_flag;                 /* 10  one bit per equipment_id: the parts with that number are hidden */
    int (*draw_hook)(void *, void *, void *); /* 20 */
    void *draw_hook_data;                     /* 24 */
    void (*texture_load_func)(sgTEModelTexReg *, int, int, float *);          /* 28 */
} ModelWork;                                  /* 0x30 bytes */

/* what is the same for every part of the model being drawn */
typedef struct Model3Junk {
    sgVec4 xyz_min;                           /* 000 */
    sgVec4 xyz_max;                           /* 010 */
    sgVec4 xyz_min_wide;                      /* 020 */
    sgVec4 xyz_max_wide;                      /* 030 */
    sgVec4 rgba_max;                          /* 040 */
    sgVec4 global_ambient;                    /* 050 */
    u_long128 giftag_0;                       /* 060 */
    u_long128 giftag_1;                       /* 070 */
    u_long128 giftag_2;                       /* 080 */
    sgVec4 camera;                            /* 090 always 0, and read by nobody */
    sgMat4 wvm;                               /* 0a0  world to view */
    sgMat4 vsm;                               /* 0e0  view to screen */
    sgMat4 wsm;                               /* 120  world to screen */
    sgMat4 vwm;                               /* 160  view to world */
    void *vi00;                               /* 1a0 */
    void *xtop;                               /* 1a4 */
    float (*cluster_nodes)[4];                /* 1a8  the points that the clusters have moved (model3_cluster.c) */
    u32 fogcol;                               /* 1ac  the fog's color as Direct3D wants it */
    u8 view_clip_and;                         /* 1b0 */
    u8 view_clip_or;                          /* 1b1 */
    u8 gs_clip_and;                           /* 1b2 */
    u8 gs_clip_or;                            /* 1b3 */
} Model3Junk;
extern Model3Junk model3_junk;

/* One texture position of a model, as the function that loads textures fills it in. The first two are values for
   the PS2's registers (sgTEModelTexReg in sg_renderer.h). */
typedef struct Model3TextPosParam {
    u64 tex0;                                 /* 00 */
    u64 clamp;                                /* 08 */
    void *texture;                            /* 10 this and the next not in the prototype: the Direct3D texture */
    void *clut;                               /* 14 the color table as a palette, for D3DDevice_SetPalette; 0: none (on the PC a second texture) */
    float crop[4];                            /* 18 these two not in the prototype: the part of the picture that is used */
    int has_crop;                             /* 28 */
} Model3TextPosParam;                         /* 0x30 bytes */

/* Where the model's matrices and textures are put while it is drawn. There are two; ModelCommonWorkFlip changes to the other one for each model. */
typedef struct ModelCommonWork {
    sgMat4 skeleton_matrices[128];            /* 00000  bone to view */
    sgMat4 envelope_matrices[256];            /* 02000  for the points that hang on two bones */
    /* XBOX: the PC has two arrays more here, the same matrices transposed for its shaders (skeleton_matrices_t[128], envelope_matrices_t[256],
       0x6000 bytes). The Xbox has none: Model3UpdateMatrices (0x2e720) and Model3UpdateLightEnv (0x2e840) read top_skeleton_matrix at 0xe000,
       the box test at 0x2e8d0 reads vcp at 0xe060, and no transposed copy is made. All offsets from here on are 0x6000 lower than the PC's. */
    sgVec4 cluster_nodes[2048];               /* 06000  not used here: see Model3Junk.cluster_nodes */
    sgMat4 top_skeleton_matrix;               /* 0e000 */
    float vsp[2][4];                          /* 0e040 */
    float vcp[2][4];                          /* 0e060 */
    float vcp_gs[2][4];                       /* 0e080 */
    Model3TextPosParam text_pos_params[64];   /* 0e0a0  what to draw each texture position of the model with */
    u64 specular_mapping_tex0;                /* 0eca0 */
    u64 latitude_mapping_tex0;                /* 0eca8 */
} ModelCommonWork;                            /* 0xecb0 bytes */
extern ModelCommonWork *model_common_work;

/* How the models are to be drawn; set by the game through sg_terender.c. Only three fields count, vu1_alpha, vu0_alpha and test; the others
   are set and never read, or always 0 (update_z_first), or not used at all. vu1: the first list of a model's parts, vu0: the second, the see-through ones. */
typedef struct Model3Env {
    u64 vu1_test;                             /* 00  not used */
    u64 vu0_test;                             /* 08  not used */
    u64 vu1_alpha;                            /* 10  ALPHA_... */
    u64 vu0_alpha;                            /* 18 */
    u64 vu1_fba;                              /* 20 from here to normalize_normal: never read */
    u64 vu0_fba;                              /* 28 */
    u64 vu1_tfx;                              /* 30 */
    u64 vu0_tfx;                              /* 38 */
    u8 vu1_backclip_force;                    /* 40 */
    u8 vu1_backclip_value;                    /* 41 */
    u8 vu0_backclip_force;                    /* 42 */
    u8 vu0_backclip_value;                    /* 43 */
    u8 normalize_normal;                      /* 44 */
    u8 update_z_first;                        /* 45 */
    int test;                                 /* 48 not in the prototype: which of the nine TEST_... that are known here: KIND_... in model3_env.c */
} Model3Env;
extern Model3Env model3_env;

/* ---------------------------------------------------------------- the files of the renderer among themselves
   model3.c */
int Model3NSkeletons(Model *model);
u8 *Model3SkeletonStructure(Model *model);
void Model3DrawPre(void);
void Model3DrawPost(void);
void Model3Draw(void *model_, void *work_, float mwm[4][4], float wsm[4][4], void *func_data);
/* model3_cluster.c */
void Model3UpdateClusters(Model *model, ModelWork *work);
/* model3_env.c */
void Model3EnvSetTEST(u64 test);
void Model3EnvResetTEST(void);
void Model3EnvApplyTEST(int test);
void Model3EnvSetALPHA(u64 alpha);
void Model3EnvResetALPHA(void);
void Model3EnvSetFBA(u64 fba);
void Model3EnvResetFBA(void);
void Model3EnvSetNormalizeNormal(u8 normalize_normal);
void Model3EnvReset(void);
/* model3_sub.c */
void Model3Init(void);
void Model3UpdateMatrices(Model *model, ModelWork *work, float mwm[4][4]);
void Model3UpdateEnvelopeMatrices(Model *model, ModelWork *work);         /* work is not used */
void Model3UpdateLightEnv(Model *model, ModelWork *work);                 /* neither is used */
void Model3UpdateGlobalAmbient(void);
int Model3BoxClip(Model *model);
/* model3_texture.c */
void sgModel3SetTextureDataAddr(void *addr);
void sgModel3SetGlobalTextureDataAddr(void *addr);
void sgModelDefaultTextureLoad(sgTEModelTexReg *param, int texture_no, int clut_no, float *crop);
void sgModel3UpdateTextures(Model *model, ModelWork *work);
void Model3UpdateTextures(Model *model, ModelWork *work);
/* sg_terender_light.c: for the game. It has 8 places, and a light with a highlight takes two. Which of a scene's lights
   go in is decided in sf_light.c */
void sgTERenderLightInit(void);
int sgTERenderLightAdd(sgLight *light);         /* returns a number for sgTERenderLightRemove, or -1: no room */
void sgTERenderLightUpdateByScene(void);
void sgTERenderLightUpdateByPos(sgTEModel *model);
void sgTERenderLightRemove(int light_id);
void sgTERenderLightRemoveAll(void);
/* specularmapping.c */
extern struct IDirect3DTexture8 *specular_texture;            /* not in the prototype */
void SpecularMappingInit(void);
u64 SpecularMappingTEX0(void);
/* model3_equip.c */
void Model3WorkSetEquipmentFlagMulti(void *work_, u_long128 mask, u_long128 flag);
int Model3WorkEquipmentFlag(void *work_, int id);
/* model3.c. XBOX only (the names are ours): which parts of a model Model3Draw draws: those of Model3DrawVu0Parts, those of Model3DrawVu1Parts, or both,
   which is its starting value and what it is set back to (game.c) */
#define MODEL3_DRAW_VU0_PARTS 0
#define MODEL3_DRAW_VU1_PARTS 1
#define MODEL3_DRAW_ALL_PARTS 2
extern int model3_draw_parts;
/* model3_vu1.c */
extern int model3_drawing_item;                               /* XBOX only: 1 while an item draws itself (game_obj.c). The name is ours */
void EileenSpMakePacket(void *mparams);                       /* empty here */
void EileenSpTexBit(int texbit);                              /* see sgTERenderStateSetMultiMap */
void Model3Vu1InitialzeData(void);
void Model3DrawVu1Parts(Model *model, ModelWork *work);
void Model3DrawVu0Parts(Model *model, ModelWork *work);       /* in model3_vu0.c on the PS2 */
/* model_common.c */
void ModelCommonWorkInit(void);
void ModelCommonWorkFlip(void);

/* ---------------------------------------------------------------- sg_terender.c: what the game calls
   What is set counts until it is changed. But TEST goes back to TEST_NEAR_ALPHA after each model that is drawn, and ALPHA counts for the next model
   only. One thing of ALPHA stays until it is reset: whether see-through parts are mixed into the picture or taken away from it. */

void sgTERenderInit(void);
void sgTERenderStateSetGlobalTexture(sgTexArc *tex_data);
void sgTERenderStateSetScreen(sgScreen *scr);
void sgTERenderStateSetCamera(sgCamera *cam);
void sgTERenderStateSetGS_ALPHA(u64 alpha);                   /* ALPHA_... of sg_texture.h */
void sgTERenderStateResetGS_ALPHA(void);
void sgTERenderStateSetGS_TEST(u64 test);                     /* TEST_..., one of the nine */
void sgTERenderStateResetGS_TEST(void);
void sgTERenderStateSetGS_FBA(u64 fba);                       /* no effect, like NormalNormalize */
void sgTERenderStateResetGS_FBA();              /* takes nothing; one of its callers gives it a 0 */
void sgTERenderStateSetNormalNormalize(int val);
void sgTERenderStateResetNormalNormalize(void);
void sgTERenderStateSetMultiMap(u32 maptexture_bit);          /* only for Eileen: a second texture, the curse, on these texture positions */
void sgTERenderStateSetMultiMapParams(void *mparams);         /* no effect */
void sgTERenderDraw(sgTEModel *model);
sgMat4 *sgTERenderWorldViewMatrix(void);
sgMat4 *sgTERenderViewScreenMatrix(void);
float *sgTERenderCameraPosition(void);                        /* always 0, 0, 0, 0 */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
