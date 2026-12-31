/* sglib/renderer: what the game needs of the renderers of shadows (SV: shadow volumes) and of characters and things (TE), and the lights of TE. A
   character of the game has a model for each (sfCharacter in sf_geometry.h). Goes with sg_terender.h: the inside of TE, and the functions that set
   how it draws. The rooms have a renderer of their own, EM: sg_emrender.h.
   Structures and field names are the developers', from the prototype's debug data, unless docs/our-names.tsv lists them. */
#ifndef SG_RENDERER_H
#define SG_RENDERER_H
#include "sh4.h"
#include "sg_math.h"
#include "sg_intersect.h"
#include "libvu0.h"
#include "sg_light.h"
#include "sg_texture.h"
#include "sg_camera.h"
#include "sg_screen.h"
#include "sg_utility.h"

typedef struct u_long128 { u64 lo, hi; } u_long128;           /* the PS2's 128-bit number, here two halves */
/* such a word seen as anything */
typedef union Q {
    u_long128 u128;
    u64 u64[2];
    u32 u32[4];
    u8 u8[16];
    float fv[4];
    int iv[4];
} Q;
typedef struct BoxData { Q pos[8]; } BoxData;                 /* the corners of the box around a model, at Model.box_offset */

/* ---------------------------------------------------------------- SVrender: shadow volumes */

typedef struct sgSVModel {
    void *model;                 /* 00  the model file; begins with sgSVModelDataTop */
    void *local_matrices;        /* 04  an array of matrices, or one root matrix: see flag */
    int flag;                    /* 08  0: local_matrices is one matrix per bone, 1: it is a single root matrix */
} sgSVModel;

#define SG_SV_MODEL_TYPE_ID 0x0fc07000
typedef struct sgSVModelDataTop {
    u32 type_id;                 /* 00  SG_SV_MODEL_TYPE_ID */
    int version;                 /* 04 */
    int type;                    /* 08 */
    int n_meshes;                /* 0c */
    u32 mesh_table_offset;       /* 10 */
    int n_bones;                 /* 14 */
    u32 matrices_offset;         /* 18 */
} sgSVModelDataTop;

#define SG_SV_MAX_BONES 95
typedef struct sgSVRenderWork {
    sgMat4 wpm;                                 /* 0000  world to projection */
    sgMat4 psm;                                 /* 0040  projection to screen */
    sgMat4 wsm;                                 /* 0080  world to screen */
    sgMat4 pushed_matirices[SG_SV_MAX_BONES];   /* 00c0  (the developers' spelling) */
    sgMat4 *matrices;                           /* 1880 */
    sgLight *current_light;                     /* 1884  the one that throws the shadow of the next model */
    sgCamera *current_camera;                   /* 1888 */
    sgScreen *current_screen;                   /* 188c */
    sgLight *lights[4];                         /* 1890 */
    int itop_flip;                              /* 18a0 */
    int use_zfail;                              /* 18a4 */
    int auto_pushin;                            /* 18a8 */
    float volume_length;                        /* 18ac  how long the shadow is */
    float pushin_length;                        /* 18b0 */
} sgSVRenderWork;                               /* 0x18b4 bytes */

extern sgSVRenderWork sv_work;

void sgSVModelSetModelData(sgSVModel *sv_model, void *model_data);
void sgSVModelConstruct(sgSVModel *sv_model);
void sgSVModelSetMatrices(sgSVModel *sv_model, sgMat4 *mats);
void sgSVModelSetRootMatrix(sgSVModel *sv_model, sgMat4 *mat);
sgMat4 *sgSVModelMatrices(sgSVModel *sv_model);
sgMat4 *sgSVModelRootMatrix(sgSVModel *sv_model);

/* sg_svrender.c: set the camera and the light, then draw each model */
void sgSVRenderInit(void);
void sgSVRenderStateSetZFail(int use_zfail);
void sgSVRenderStateSetVolumeLength(float length);
void sgSVRenderStateSetVolumePushIn(float length);
void sgSVRenderStateSetAutoVolumePushIn(int val);
void sgSVRenderStateSetCamera(sgCamera *camera);
void sgSVRenderStateSetScreen(sgScreen *screen);
void sgSVRenderStateSetLight(sgLight *light);
int sgSVRenderUpdateMatrices(sgSVModel *model);
void sgSVRenderUpdateLights(void);
void sgSVRenderDraw(sgSVModel *model);
void sgSVRenderInitVUEnv(void);                               /* sg_svrender_vd_vu1.c; this and the next are empty */
void sgSVRenderLoadVU1MicroProgram(void);
void sgSVRenderDrawVolumeVU1(sgSVModelDataTop *model);        /* sg_svrender_vd_vu1.c */

/* ---------------------------------------------------------------- TErender: characters and other models that hang on bones */

#define SG_TE_MODEL_ID 0xffff0003
typedef struct Model {                        /* the head of a model file. All offsets count from here */
    u32 id;                                   /* 00  SG_TE_MODEL_ID */
    u32 revision;                             /* 04 */
    u32 initial_matrices_offset;              /* 08 */
    u32 n_skeletons;                          /* 0c */
    u32 skeleton_structure_offset;            /* 10 */
    u32 n_skeleton_pairs;                     /* 14 */
    u32 skeleton_pairs_offset;                /* 18 */
    u32 default_pcms_offset;                  /* 1c */
    u32 n_vu1_parts;                          /* 20  the parts that are drawn first */
    u32 vu1_parts_offset;                     /* 24 */
    u32 n_vu0_parts;                          /* 28  the see-through parts */
    u32 vu0_parts_offset;                     /* 2c */
    u32 n_texture_blocks;                     /* 30 */
    u32 texture_blocks_offset;                /* 34 */
    u32 n_text_poses;                         /* 38  texture positions: which picture a part gets */
    u32 text_poses_offset;                    /* 3c */
    u32 text_pos_params_offset;               /* 40 */
    u32 n_cluster_nodes;                      /* 44 */
    u32 cluster_nodes_offset;                 /* 48 */
    u32 n_clusters;                           /* 4c  groups of points that move by a weight (sgTEModel.weights) */
    u32 clusters_offset;                      /* 50 */
    u32 n_func_data;                          /* 54 */
    u32 func_data_offset;                     /* 58 */
    u32 hit_offset;                           /* 5c */
    u32 box_offset;                           /* 60 */
    u32 flag;                                 /* 64 */
    u32 relative_matrices_offset;             /* 68 */
    u32 relative_transes_offset;              /* 6c */
    u32 hits_offset;                          /* 70  the bones' hit shapes, see model3_hits.c */
    u32 reserved_1d;                          /* 74 */
    u32 tanmparams;                           /* 78  one entry for each texture position; not 0: it is animated */
    u32 textureextras;                        /* 7c */
} Model;

typedef struct sgTEModelTexReg { u64 tex0, clamp; } sgTEModelTexReg;

typedef struct sgTEModel {                    /* 0x20 bytes */
    void *model;                              /* 00  the model file (Model) */
    void *texture;                            /* 04 */
    void *texture_global;                     /* 08 */
    sgMat4 *matrices;                         /* 0c  one per bone; allocated */
    float *weights;                           /* 10  one per cluster; allocated */
    float (*tex_crops)[4];                    /* 14  one per animated texture; allocated */
    void (*texture_load_func)(sgTEModelTexReg *, int, int, float *);   /* 18 */
    int equip_flag;                           /* 1c  one bit per equipment_id: the parts with that number are hidden (sgTEModelSetPartHide) */
} sgTEModel;

typedef struct Model3HitEntryData { u16 kind, id, offset; } Model3HitEntryData;      /* offset: from the entry to the shape */
typedef struct Model3HitEntry { u16 n_data; Model3HitEntryData data[1]; } Model3HitEntry;   /* as many as n_data */
typedef struct sgTEModelHit { int dummy; } sgTEModelHit;      /* what the users see of a bone's hit shapes */
typedef struct Model3HitSphere { float cx, cy, cz, radius; } Model3HitSphere;
typedef struct Model3HitAabb1 { float min_x, min_y, min_z, d0, max_x, max_y, max_z, d1, cx, cy, cz, d2; } Model3HitAabb1;
typedef struct Model3HitObb {                 /* a matrix stored by rows, the box's half sizes in the last column */
    float m00, m10, m20, sx;                  /* 00 */
    float m01, m11, m21, sy;                  /* 10 */
    float m02, m12, m22, sz;                  /* 20 */
    float m03, m13, m23, d0;                  /* 30 */
} Model3HitObb;

/* ---------------------------------------------------------------- Konami's library "kt": a matrix times a place (XYZ1) or a direction (XYZ0)
   BUG (original): the last row of ktVu0ApplyMatrixXYZ1 adds m[3][2], where the PS2's code has m[3][3]. So the w it gives is wrong.
   Nothing on the Xbox sees it: in Model3BoxClip's matrix m[3][2] and m[3][3] are equal, and the w of a light's place goes to the vertex
   shaders, which never use it (kt_vu0.c). */

/* XBOX: real functions of kt_vu0.c (0x2c8a0, 0x2c990), called by Model3BoxClip and UpdateViewParams; on the PC they are inline functions of
   this header. Their text is in xbox/src/sglib/renderer/TErender/kt_vu0.c. */
void ktVu0ApplyMatrixXYZ1(float *dst, float m[4][4], float *v);
void ktVu0ApplyMatrixXYZ0(float *dst, float m[4][4], float *v);
float ktClampFloat(float f, float min, float max);

/* ---------------------------------------------------------------- light.c: the lights as the TE renderer keeps them
   The game does not use these: it hands an sgLight to sgTERenderLightAdd (sg_terender.h). */

enum { LIGHT_NONE, LIGHT_PARALLEL, LIGHT_POINT, LIGHT_SPOT, LIGHT_REFLECTION };   /* Light.kind */
#define LIGHT_SHADOW1 5                       /* these two throw a shadow, but nothing makes one. What tells them apart is not known */
#define LIGHT_SHADOW2 6
typedef struct Light {
    int kind;                                 /* 00 */
    float intensity;                          /* 04  the color's brightness, never negative */
    float influence;                          /* 08  intensity as it reaches the model */
    float intensity2;                         /* 0c  the brightness with its sign */
    float influence2;                         /* 10  influence with its sign; nobody reads it */
    int fake;                                 /* 14  not used, like the next */
    float shadow_length;                      /* 18 */
    float shadow_density;                     /* 1c  without effect: only for the kinds 5 and 6 */
    sgVec4 pos;                               /* 20 */
    sgVec4 vpos;                              /* 30  pos seen from the camera */
    sgVec4 dir;                               /* 40 */
    sgVec4 vdir;                              /* 50 */
    sgVec4 color;                             /* 60 */
    float f_start, f_end;                     /* 70  falloff: full light up to f_start, none from f_end */
    float s_start, s_end;                     /* 78  spread of a spot light */
    float f_a, f_b;                           /* 80  falloff as a line: a * distance + b */
    float s_a, s_b;                           /* 88  the spread as a line */
    float f_ra, f_rb;                         /* 90  falloff for the shaders: f_ra / distance + f_rb */
} Light;                                      /* 0x98 bytes */
typedef struct LightWork {
    Light lights[16];                         /* 000 */
    int n_valid_parallels;                    /* 980 */
    int n_valid_parallel_matrices;            /* 984  nobody reads it */
    int n_valid_extras;                       /* 988 */
    int n_valid_shadows;                      /* 98c  always 0 */
    sgMat4 nlms[2];                           /* 990  the directions of the parallel lights in the world; nobody reads them */
    sgMat4 vnlms[2];                          /* a10  as the camera sees them */
    sgMat4 lcms[2];                           /* a90  their colors */
    Light *valid_extras[4];                   /* b10  the point and spot lights that reach the model */
    Light *valid_shadows[8];                  /* b20  never filled */
    float reflection_brightness;              /* b40 */
    sgVec4 reflection_color;                  /* b44 */
    sgMat4 nhm;                               /* b54  for the highlight, in the world; nobody reads it */
    sgMat4 vnhm;                              /* b94  the same as the camera sees it */
} LightWork;                                  /* 0xbd4 bytes */
extern LightWork light_work;

/* XBOX: on the Xbox these three are real functions of light.c, called by sgTERenderLightUpdateByPos: LightPointer at 0x2ca60, LightDir at
   0x2ca70, and LightPos at 0x27560, where the linker made it one with sgLightPosition. light.c and sg_terender_light.c say
   LIGHT_ACCESSORS_ARE_FUNCTIONS before this header and get the declarations. Every other file still gets the PC's three inline functions, which it
   does not use: with declarations in their place EnemyJinmenControlWild (en_jinmen.c) no longer comes out byte for byte, a function whose
   instructions depend on how much is declared in front of it. When that tie is settled, the inline functions can go. */
#ifdef LIGHT_ACCESSORS_ARE_FUNCTIONS
Light *LightPointer(int n);
float *LightPos(Light *l);
float *LightDir(Light *l);
#else
static __inline Light *LightPointer(int n) { return &light_work.lights[n]; }
static __inline float *LightPos(Light *l) { return l->pos; }
static __inline float *LightDir(Light *l) { return l->dir; }
#endif
extern sgVec4 unit_fvector_y, unit_fvector_z, unit_fvector_w, zero_fvector, monochrome_vector;
extern sgMat4 zero_fmatrix;

void LightDelete(int n);
void LightSetParallel(int n, float *dir, float *color);
void LightSetPoint(int n, float *pos, float *color, float f_start, float f_end);
void LightSetSpot(int n, float *pos, float *dir, float *color, float f_start, float f_end, float s_start, float s_end);
void LightSetReflection(int n, float *dir, float *color);
void LightSetPos(int n, float *pos);
void LightSetDir(int n, float *dir);
void LightSetColor(int n, float *color);
void LightSetFalloff(int n, float f_start, float f_end);
void LightSetSpread(int n, float s_start, float s_end);
void LightUpdateInfoByScene(void);
void LightUpdateInfoByPos(float *center, float radius);
int LightNValidParallelMatrices(void);
void LightGetNthViewNLM(float nlm[4][4], int n);
void LightGetNthLCM(float lcm[4][4], int n);
float LightReflectionBrightness(void);
void LightGetReflectionColor(float *color);
float *LightReflectionColor(void);
void LightGetNthViewNHM(float nhm[4][4], int n);           /* n is not used */
int LightNValidExtras(void);
Light *LightNthValidExtra(int n);
void LightInit(void);

/* ---------------------------------------------------------------- the game's side of a model
   model3_hits.c: a bone's hit shapes in the file; sgTEModelGetHit and so on are the same for the game */
void *Model3SkeletonHitEntry(void *model_, int skeleton_no);
int Model3HitEntryNData(void *entry_);
int Model3HitEntryNthKind(void *entry_, int n);
int Model3HitEntryNthId(void *entry_, int n);
void *Model3HitEntryNthBody(void *entry_, int n);

/* sg_temodel_tanm.c: animated textures */
int sgModel3HasAnimateTexture(Model *model);
int sgModel3NAnimateTextures(Model *model);

/* sg_temodel.c */
int sgTEModelConstruct(sgTEModel *model, void *te_model_data, sgTexArc *te_texture_data);
void sgTEModelDestruct(sgTEModel *model);
void sgTEModelSetTexture(sgTEModel *model, sgTexArc *te_texture_data);
void sgTEModelSetGlobalTexture(sgTEModel *model, sgTexArc *te_texture_data);
void sgTEModelSetTextureLoadFunction(sgTEModel *model, void (*texture_load_func)(sgTEModelTexReg *, int, int, float *));
void sgTEModelSetPartHide(sgTEModel *model, u32 equip_id);            /* all parts with this equipment_id */
void sgTEModelSetPartUnHide(sgTEModel *model, u32 equip_id);
u8 *sgTEModelDataSkeletonStructure(sgTEModel *model);
sgMat4 *sgTEModelDataInitialMatrix(sgTEModel *model, int transform_no);
int sgTEModelNBones(sgTEModel *model);
int sgTEModelNClusters(sgTEModel *model);
int sgTEModelNAnimateTextures(sgTEModel *model);
sgTEModelHit *sgTEModelGetHit(sgTEModel *model, int bone_idx);
int sgTEModelHitNParts(sgTEModelHit *hit);
int sgTEModelHitPartType(sgTEModelHit *hit, int hit_part_no);
int sgTEModelHitPartID(sgTEModelHit *hit, int hit_part_no);
void sgTEModelHitPartGetOBB(sgTEModelHit *hit, int hit_part_no, sgOBB *obb);
void sgTEModelHitPartGetSpehere(sgTEModelHit *hit, int hit_part_no, sgSphere *sphere);
void sgTEModelHitPartGetAABBWithOffset(sgTEModelHit *hit, int hit_part_no, sgAABB *aabb, float *offset);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
