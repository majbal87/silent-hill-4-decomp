/* sh4/sys/geometry: what the game uses of the 3D world, in this order: characters, their animations, lights, the camera, fog, shadows, and the "sqt"
   animations of the demos. It is built on sglib (sg_*.h), whose renderers draw. What hits what (sfCldObject, the map) is in sf_collision.h.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them. */
#ifndef SF_GEOMETRY_H
#define SF_GEOMETRY_H
#include "sg_emrender.h"
#include "sg_math.h"
#include "sg_bone.h"
#include "sg_anime.h"
#include "sg_animemixer.h"
#include "sg_renderer.h"
#include "sf_collision.h"

/* ---------------------------------------------------------------- sf_chara.c: a character: a skeleton, its model, its shadow.
   Must stand at an address that is a multiple of 16, or it is not drawn. */
typedef struct sfCharacter {
    sgBone root;                                /* 00 where it stands: its skeleton hangs on this */
    sgAnime anime_work;                         /* 70 its own skeleton and animation */
    sgTEModel model_work;                       /* b4 */
    sgSVModel sv_model;                         /* d4 the shadow volume */
    sgAnime *anime;                             /* e0 the one in use; at first &anime_work */
    u16 flag;                                   /* e4 SF_CHARA_... */
} sfCharacter;                                  /* 0xf0 bytes */
typedef char sfCharacter_size_check[sizeof(sfCharacter) == 0xf0 ? 1 : -1];

/* sfCharacter.flag; named after the functions that set them */
#define SF_CHARA_LIGHTING_OFF    0x01           /* none of the scene's lights but the camera's and the ambient one, and no shadow */
#define SF_CHARA_SHADOW_OFF      0x02
#define SF_CHARA_DRAW_OFF        0x04
#define SF_CHARA_LIGHT_UP        0x08           /* three lights of its own instead of the scene's: for items that lie in a scene (event_hit.c) */
#define SF_CHARA_POINT_LIGHT_OFF 0x10           /* no point lights */
#define SF_CHARA_LIGHT_OFF_DIM   0x20           /* the camera's light off, and the ambient light at 65% */

void sfCharacterInit(void);
void sfCharacterConstruct(sfCharacter *chara, void *model, void *texture);
void sfCharacterAnimeConstruct(sfCharacter *chara, sgAnime *anime);          /* makes a skeleton that fits the character's model */
void sfCharacterDestruct(sfCharacter *chara);
void sfCharacterSetModel(sfCharacter *chara, void *model);
void sfCharacterSetTexture(sfCharacter *chara, void *texture);
void sfCharacterGetRot(sfCharacter *chara, float *q);
void sfCharacterGetAbsRot(sfCharacter *chara, float *q);
float *sfCharacterRot(sfCharacter *chara);
void sfCharacterSetRot(sfCharacter *chara, float *q);
void sfCharacterGetTrans(sfCharacter *chara, float *t);
float *sfCharacterTrans(sfCharacter *chara);
void sfCharacterSetTrans(sfCharacter *chara, float *t);
sgBone *sfCharacterBone(sfCharacter *chara, u32 bone_index);                 /* 0: there is no such bone */
sgAnime *sfCharacterAnime(sfCharacter *chara);
void sfCharacterSetAnime(sfCharacter *chara, sgAnime *anime);
/* val: 1 yes, 0 no */
void sfCharacterSetLightingOff(sfCharacter *chara, int val);
int sfCharacterIsLightingOff(sfCharacter *chara);
void sfCharacterSetLightingAllOff(sfCharacter *chara, int val);
void sfCharacterSetDrawOff(sfCharacter *chara, int val);
void sfCharacterSetShadowOff(sfCharacter *chara, int val);
void sfCharacterSetLightUpOn(sfCharacter *chara, int val);
void sfCharacterSetPointLightOff(sfCharacter *chara, int val);
void sfCharacterCldObjectCreate(sfCharacter *chara, sfCldObject *cld_obj);   /* gives cld_obj the shapes that the model file holds */
void sfCharacterDraw(sfCharacter *chara);
void sfCharacterSetShadowModel(sfCharacter *chara, void *sv_model);          /* 0: no shadow */
void sfCharacterShadowDraw(sfCharacter *chara);

/* ---------------------------------------------------------------- sf_animecontrol.c: plays a character's animations and blends from one to
   the next. For Henry, Eileen and figures of events; the enemies have en_anime.c.
   Each animation has a slot (0 to 19, SF_ANIME_SLOT_NONE: none). A slot can also mix two other slots, and these can mix again: a tree, whose top is
   current_last. A slot that the tree no longer uses is freed at the next update. */
#define SF_ANIME_SLOT_MAX 20
#define SF_ANIME_SLOT_NONE (-1)

/* AnimeProc.status */
#define ANIME_PROC_TIME_DONE    0x01            /* the first step has been skipped: from now on time passes */
#define ANIME_PROC_TIME_VISITED 0x02            /* these two are set during one update, so that a slot used twice in the tree is done once */
#define ANIME_PROC_POSE_VISITED 0x04
#define ANIME_PROC_MIXER        0x20            /* the mixer is in use */
#define ANIME_PROC_OVER_STAY    0x40            /* when the mixer is through: go on without it, in this slot */
#define ANIME_PROC_OVER_TARGET  0x80            /* when the mixer is through: the target's slot takes this one's place */

/* AnimeProc.type: which function made it */
typedef enum {
    ANIME_PROC_NORMAL, ANIME_PROC_DELAY, ANIME_PROC_MIX, ANIME_PROC_LINK_MIX, ANIME_PROC_SLOT_MIX, ANIME_PROC_SUB_LOWER_BODY,
    ANIME_PROC_SET_DELAY = 7, ANIME_PROC_LAST_POSE
} AnimeProcType;

typedef struct AnimeProc {                      /* what a slot holds; stands at the beginning of an sfObj's own memory */
    sgAnime *current_anime;                     /* 00 */
    sgAnime anime;                              /* 04 */
    sgAnimeMixer mixer;                         /* 48 */
    int stopped;                                /* 64 */
    int status;                                 /* 68 ANIME_PROC_... */
    int type;                                   /* 6c AnimeProcType */
    sgAnime *output;                            /* 70 where the pose is in the end: &anime */
    void (*time_update)(struct AnimeProc *proc);    /* 74 */
    void (*status_update)(struct AnimeProc *proc);  /* 78 works out the pose */
    int using_slot0;                            /* 7c the slots it mixes: from this one */
    int using_slot1;                            /* 80 to this one */
} AnimeProc;                                    /* 0x84 bytes */
typedef char AnimeProc_size_check[sizeof(AnimeProc) == 0x84 ? 1 : -1];

typedef struct sfAnimeControl {
    AnimeProc proc;                             /* 000 */
    sfCharacter *target;                        /* 084 */
    void *default_anime;                        /* 088 */
    int current_last;                           /* 08c the slot whose pose the character gets */
    int prev_last;                              /* 090 and the one before it */
    struct sfObj *slots[SF_ANIME_SLOT_MAX];     /* 094 */
    struct { int bone_no; float ratio; } mixer_setting[30];     /* 0e4 bones of the upper body; the list ends with -1. Nobody reads it */
    int max_step;                               /* 1d4 a slot this deep in the tree, or deeper, is frozen; the top is 0. 99 at first */
} sfAnimeControl;                               /* 0x1d8 bytes */
typedef char sfAnimeControl_size_check[sizeof(sfAnimeControl) == 0x1d8 ? 1 : -1];

sfAnimeControl *sfAnimeControlAllocate(sfCharacter *chara, void *default_anime_data);      /* 0: no room */
void sfAnimeControlDestruct(sfAnimeControl *anm_ctrl);
void sfAnimeControlSetMaxStep(sfAnimeControl *anm_ctrl, int max_step);
/* these start an animation and give its slot, or SF_ANIME_SLOT_NONE if there is no room */
int sfAnimeControlNormal(sfAnimeControl *anm_ctrl, void *play_data);
int sfAnimeControlLastPose(sfAnimeControl *anm_ctrl);                                      /* the pose of this moment, standing still */
int sfAnimeControlDelay(sfAnimeControl *anm_ctrl, void *play_data, float delay_sec);       /* blends to it from the current one in this time */
int sfAnimeControlMix(sfAnimeControl *anm_ctrl, void *base, void *target);                 /* both together; the ratio is set in the mixer */
int sfAnimeControlLinkMix(sfAnimeControl *anm_ctrl, void *base, void *target);             /* the same, in step with each other */
int sfAnimeControlSlotMix(sfAnimeControl *anm_ctrl, int base, int target);                 /* of two slots */
int sfAnimeControlPL_SubLowerBody(sfAnimeControl *anm_ctrl, void *base, void *lower);      /* for the player: legs from another file */
void sfAnimeControlSetDelay(sfAnimeControl *anm_ctrl, float delay_sec);                    /* blends to the last start from the one before it */
void sfAnimeControlUpdate(sfAnimeControl *anm_ctrl);                                       /* one step, once a frame; the character gets the pose */
sgAnime *sfAnimeControlGetAnime(sfAnimeControl *anm_ctrl, int slot);                       /* 0: the slot is empty */
sgAnimeMixer *sfAnimeControlGetMixer(sfAnimeControl *anm_ctrl, int slot);                  /* 0: nothing is mixed there */

/* ---------------------------------------------------------------- sf_light.c: the lights of a scene
   Two sets of 32: lights that shine on characters (and, when activated, on the rooms), and lights that only throw shadows. A light is known by
   its id: its number in the set, with SF_LIGHT_ID_SHADOW added in the second set. SF_LIGHT_ID_NONE: no light was given. */
#define SF_LIGHT_ID_SHADOW 0x80000000
#define SF_LIGHT_ID_NONE 0xffffffff
#define SF_LIGHT_MAX 32

typedef struct sfLightWork {
    sgLight l;                                  /* 00 */
    float distance;                             /* 50 to the character that is drawn (sfLightSetTargetPos) */
    float shadow_length;                        /* 54 how long its shadows are, twice that for a directional light; 0: 10 m */
    sfCldObject cld;                            /* 60 a ball (CLD_KIND_SHADOW_LIGHT), radius 50 cm, around a point light of the shadow
                                                   set; it does not move with the light */
    int te_id;                                  /* b0 its number in the character renderer; -1: not in use there */
    u32 id;                                     /* b4 */
    u8 is_active;                               /* b8 this place is taken */
    u8 is_update;                               /* b9 set by sfLightUpdate, never reset: the character renderer gets it again in every frame */
    u8 check_distance;                          /* ba 1: a point light counts only up to 1.5 times its end */
    u8 is_system;                               /* bb the camera's light: sfLightRemoveCharaLights leaves it */
    u8 is_bg_light;                             /* bc it shines on the rooms */
    u8 is_glow;                                 /* bd not 0: the light can be seen itself; how strongly */
    u8 is_use_cld;                              /* be cld is in the collision tree */
} sfLightWork;                                  /* 0xc0 bytes */
typedef char sfLightWork_size_check[sizeof(sfLightWork) == 0xc0 ? 1 : -1];

void sfLightCameraZLightAdd(void);              /* the camera's light: a weak one that goes with the camera and shines on characters only */
void sfLightCameraZLightSetColor(int r, int g, int b);                       /* 256: full */
void sfLightCameraZLightSetDirection(float *dir);                            /* no effect: BUG (original), see there */
void sfLightCameraZLightOff(void);
void sfLightCameraZLightOn(void);

void sfLightInit(void);
u32 sfLightAdd(sgLight *l);                     /* these two copy l and return the id. This one: it throws no shadow; the next: only for shadows */
u32 sfLightAddForShadow(sgLight *l);
void sfLightActivateForBg(u32 work_id);         /* it shines on the rooms too */
void sfLightInactivateForBg(u32 work_id);
void sfLightSetShadowLength(u32 work_id, float len);
void sfLightRemove(u32 work_id);
void sfLightRemoveAll(void);
void sfLightSetTargetPos(float *pos);           /* the place the point lights are measured from */
void sfLightUpdate(u32 work_id, sgLight *l);    /* the light becomes a copy of l */
void sfLightDistanceCheckDisable(u32 work_id);  /* a point light then counts at any distance */

int sfLightReflectShadow(void);                 /* gives the shadow renderer its light; 1: there is one */
sgLight *sfLightCurrentShadowLight(void);       /* 0: none */
void sfLightSetCurrentShadowLength(float len);
void sfLightRemoveCharaLights(void);            /* this and the next four put lights into the character renderer or take them
                                                   out; the lights themselves stay */
void sfLightRemoveAllPointLights(void);
void sfLightParallelLightsBack(void);
int sfLightReflectPointLight(void);             /* always 0 */
void sfLightReflectSceneLight(void);            /* once a frame */
u8 sfLightGetShadowDensity(void);               /* the average red of the shadow lights, 0 to 255 */
int sfLightGetLightNum(void);                   /* n counts the lights that are there; it is not an id */
sgLight *sfLightGetNthLight(int n);             /* 0: there are not so many; the same for sfLightGetNthGlowOrigin */
void sfLightSetGlowValue(int index, int val);   /* index: the light's id. For game_light_fog.c, which draws a glow around it */
int sfLightGetGlowOriginNum(void);
sgLight *sfLightGetNthGlowOrigin(int n);
int sfLightGetNthGlowValue(int n);

/* ---------------------------------------------------------------- sf_camera.c: the camera that all three renderers use.
   What is set here counts for them from the next sfCameraUpdate on. In play game.c sets it in every frame, from
   gamew.current_camera_mtx. */
void sfCameraInit(void);
void sfCameraUpdate(void);
void sfCameraSetViewAngle(float view_angle);                /* radians */
float sfCameraViewAngle(void);
void sfCameraSetViewWorldMatrix(float view_world[4][4]);    /* the camera's place: z is where it looks */
void sfCameraGetViewWorldMatrix(float view_world[4][4]);
void sfCameraGetWorldViewMatrix(float world_view[4][4]);
sgMatrixPtr sfCameraWorldViewMatrix(void);
void sfCameraGetViewScreenMatrix(float view_screen[4][4]);
void sfCameraGetWorldScreenMatrix(float world_screen[4][4]);
void sfCameraGetPos(float *pos);
float *sfCameraPos(void);
void sfCameraGetDirZ(float *v);                             /* where it looks */
float *sfCameraDirZ(void);
void sfCameraGetDirY(float *v);
void sfCameraSetNearZ(float z);
float sfCameraNearZ(void);
void sfCameraSetFarZ(float z);
float sfCameraFarZ(void);
int sfCameraScreenZMin(void);
int sfCameraScreenZMax(void);

/* ---------------------------------------------------------------- sf_scene.c: the fog */
typedef struct sfFogParams {                    /* near and far with a _, because windows.h does not allow the bare words */
    float near_;                                /* 0 distance where the fog begins */
    float far_;                                 /* 4 and where it is thickest */
    u8 near_pow;                                /* 8 how thick it is there: 0 no fog, 255 nothing else to be seen */
    u8 far_pow;                                 /* 9 */
} sfFogParams;                                  /* 0xc bytes */

void sfSceneInit(void);
void sfSceneSetFogEnable(int use_fog);
int sfSceneFogIsEnable(void);
void sfSceneSetFogColor(u8 *fog_color);         /* red, green, blue */
void sfSceneGetFogColor(u8 *fog_color);
void sfSceneSetFogPower(float near_, u8 near_pow, float far_, u8 far_pow);
void sfSceneSetFogParams(sfFogParams *fog_params);
void sfSceneGetFogParams(sfFogParams *fog_params);
int sfSceneFogValue(float *pos);                /* what is left of a thing at pos: 255 all (also without fog), 0 nothing */

/* ---------------------------------------------------------------- sf_shadow.c: puts the shadows into the picture. Between sfShadowSetDrawEnv and
   sfShadowReflectResult the characters' shadow volumes are drawn (sfCharacterShadowDraw) */
void sfShadowInit(void);
void sfShadowSetDensity(int density);           /* no effect on the PC */
void sfShadowSetDrawEnv(int zfail);
void sfShadowReflectResult(void);
void sfShadowReflectResultDistAlphaRefer(float ratio);                       /* for demos: it also clears the stencil buffer. ratio has no effect on the PC */

/* ---------------------------------------------------------------- sf_sqtanime.c: plays the animations of the demos ("sqt": scale, quaternion,
   translation, as in sgQuatTrans). One file moves many things at once: characters, the camera, lights; the file calls each a character and
   knows it by a number. It comes in frames that are read from the disc while it plays; three can wait at a time.
   The structures' names are ours, the fields' are the developers'. */
#define SF_SQT_ID_HEADER 0xde30
#define SF_SQT_ID_FRAME 0xde31
#define SF_SQT_CHARACTER_MAX 16
#define SF_SQT_FRAME_MAX 3

typedef struct {                                /* the head of the file */
    u16 id;                                     /* 00 SF_SQT_ID_HEADER */
    short version;                              /* 02 below 1: other numbers for the kinds of keys above 12 */
    short start_frame;                          /* 04 */
    short end_frame;                            /* 06 */
    int n_characters;                           /* 08 */
    int offset_to_characters;                   /* 0c from here; sfSqtCharacterHead */
    int frame_data_size;                        /* 10 of one frame */
    int offset_to_frames;                       /* 14 so also the size of all that comes before them */
    float trans_offset[4];                      /* 18 added to every position */
} sfSqtHeader;
typedef struct {                                /* one frame: the values of all keys at one moment */
    u16 data_id;                                /* 00 SF_SQT_ID_FRAME */
    short frame_no;                             /* 02 */
    int pad[3];                                 /* 04 */
} sfSqtFrame;                                   /* 0x10 bytes, then the values */
typedef struct {
    short character_id;                         /* 0 */
    short offset_in_frame;                      /* 2 where its values begin in every frame */
    short n_keys;                               /* 4 */
    short offset_to_key_info;                   /* 6 from here; sfSqtKeyInfo */
} sfSqtCharacterHead;
typedef struct {
    short key_type;                             /* 0 what it moves and how: a number in keys_table or, from 128 on, extend_keys_table */
    short mapping_no;                           /* 2 which bone, for example */
    short offset_in_character;                  /* 4 from the beginning of the character's values */
    short pad;
} sfSqtKeyInfo;

typedef struct {
    void *target;                               /* 0 an sfCharacter, an sfSqtCamera or an sfSqtLight; 0: this place is free */
    short character_id;                         /* 4 */
    sfSqtCharacterHead *character_header;       /* 8 0: not in the file */
} sfSqtCharacter;
typedef struct sfSqtAnime {
    sfSqtCharacter characters[SF_SQT_CHARACTER_MAX];                /* 00 */
    struct { sfSqtFrame *data_addr; int is_valid; } play_data[SF_SQT_FRAME_MAX];   /* c0 the frames that wait, in a ring */
    sfSqtHeader *play_header;                   /* d8 */
    int current_data;                           /* dc the frame before the present moment */
    float current_time;                         /* e0 in frames of 30 a second */
} sfSqtAnime;                                   /* 0xe4 bytes */
typedef char sfSqtAnime_size_check[sizeof(sfSqtAnime) == 0xe4 ? 1 : -1];

/* sfSqtCamera.params, params_s; the focus: sf_filter.h */
#define SQT_CAMERA_VIEW_ANGLE      0
#define SQT_CAMERA_FOCUS_DEPTH     1            /* its distance */
#define SQT_CAMERA_FOCUS_RANGE     2
#define SQT_CAMERA_FOCUS_INTENSITY 3
#define SQT_CAMERA_S_FOCUS_TYPE    0            /* GRADATE_... */
#define SQT_CAMERA_S_FOCUS_LEVEL   1
typedef struct sfSqtCamera {
    sgBone bone;                                /* 00 where it stands */
    float params[4];                            /* 70 SQT_CAMERA_... */
    short params_s[2];                          /* 80 SQT_CAMERA_S_... */
} sfSqtCamera;                                  /* 0x90 bytes, rounded up */
/* sfSqtLight.params; the other three are not used */
#define SQT_LIGHT_REACH          0              /* 1 is 40 m */
#define SQT_LIGHT_SPREAD         3              /* these two: the angles of a spot light */
#define SQT_LIGHT_SPREAD_FALLOFF 4
typedef struct sfSqtLight {
    sgBone bone;                                /* 00 */
    sgLight sg_light;                           /* 70 */
    float color[4];                             /* c0 */
    int kind;                                   /* d0 sgLightType */
    float params[6];                            /* d4 SQT_LIGHT_... */
    int id;                                     /* ec */
    int light_id;                               /* f0 from sfLightAdd, or sfLightAddForShadow for a shadow light; -1: not added yet */
    int is_shadow_light;                        /* f4 */
    int is_glow_light;                          /* f8 */
} sfSqtLight;                                   /* 0x100 bytes, rounded up */

void sfSqtAnimeInit(void);
void sfSqtCameraConstruct(sfSqtCamera *sqt_camera);
void sfSqtCameraGetViewWorldMatrix(sfSqtCamera *sqt_camera, float vwm[4][4]);
void sfSqtCameraGetParams(sfSqtCamera *sqt_camera, int index, float *param);
void sfSqtCameraGetParams_s(sfSqtCamera *sqt_camera, int index, short *param);
void sfSqtLightConstruct(sfSqtLight *sqt_light);
void sfSqtLightGetViewWorldMatrix(sfSqtLight *sqt_light, float vwm[4][4]);
void sfSqtLightGetColor(sfSqtLight *sqt_light, float *color);
void sfSqtLightGetKind(sfSqtLight *sqt_light, int *kind);
void sfSqtLightGetParams(sfSqtLight *sqt_light, int index, float *param);
void sfSqtAnimeConstuct(sfSqtAnime *sqt_anime);                              /* the developers' spelling */
/* these four enter a thing that the file is to move; they give its place, or -1 if all are taken */
int sfSqtAnimeEntryCharacter(sfSqtAnime *sqt_anime, sfCharacter *chara, int character_id);
int sfSqtAnimeEntryCamera(sfSqtAnime *sqt_anime, sfSqtCamera *camera, int character_id);
int sfSqtAnimeEntryLight(sfSqtAnime *sqt_anime, sfSqtLight *light, int character_id);
int sfSqtAnimeEntryTarget(sfSqtAnime *sqt_anime, void *target, int character_id);
void sfSqtAnimeSetData(sfSqtAnime *sqt_anime, sfSqtHeader *data_head);
int sfSqtAnimeSetNextFrameData(sfSqtAnime *sqt_anime, sfSqtFrame *data_addr);     /* 1: taken; 0: three wait already */
void sfSqtAnimeSetCharacterHead(sfSqtAnime *sqt_anime, int cno);
float sfSqtAnimeCurrentBaseFrame(sfSqtAnime *sqt_anime);
void sfSqtAnimeProcess(sfSqtAnime *sqt_anime);                               /* moves everything, then lets the time go on by one step. Once a frame */

/* ---------------------------------------------------------------- sf_sqtanime_dt.c: gives sf_sqtanime.c the head and the frames of a file that
   comes from the disc in pieces. The first piece must hold the whole head, and no frame may be spread over more than two */
typedef struct sfSqtAnimeDataControl {
    sfSqtHeader *header_buffer;                 /* 00 */
    sfSqtFrame *frames_buffer[SF_SQT_FRAME_MAX];    /* 04 a ring */
    int header_ready;                           /* 10 */
    int frame_ready[SF_SQT_FRAME_MAX];          /* 14 */
    int read_buffer;                            /* 20 the frame that is being filled */
    void *current_ptr;                          /* 24 what is not used yet of the piece given last */
    int left_data;                              /* 28 and how many bytes that is */
    int left_to_read;                           /* 2c bytes that the frame being filled still needs */
    int current_buffer;                         /* 30 the oldest frame */
} sfSqtAnimeDataControl;                        /* 0x34 bytes */
typedef char sfSqtAnimeDataControl_size_check[sizeof(sfSqtAnimeDataControl) == 0x34 ? 1 : -1];

void sfSqtAnimeDataControlConstruct(sfSqtAnimeDataControl *data_ctrl);
int sfSqtAnimeDataControlSetData(sfSqtAnimeDataControl *data_ctrl, void *data_addr, int data_size);    /* the next piece; 0: the last one is still needed */
int sfSqtAnimeDataControlNeedNext(sfSqtAnimeDataControl *data_ctrl);
sfSqtHeader *sfSqtAnimeDataControlGetHeader(sfSqtAnimeDataControl *data_ctrl);         /* these two: 0 if it is not there yet */
sfSqtFrame *sfSqtAnimeDataControlGetFrame(sfSqtAnimeDataControl *data_ctrl, int offset);    /* offset 0: the oldest */
void sfSqtAnimeDataControlDiscardCurrent(sfSqtAnimeDataControl *data_ctrl);            /* the oldest frame is not needed any more */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
