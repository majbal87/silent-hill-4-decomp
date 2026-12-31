/* sh4/game/gamemain/game_demo.c: plays the demos, the game's cutscenes: its own characters, camera and lights, moved by a file that is read from
   the disc while it plays.

   An event sets the demo with DemoSet and calls DemoMain in every frame until that returns 1 (event/ev_cmn_demo.c). DemoMain goes through the
   DEMO_STEP_...: open the file and its sound, read the first pieces, make what the file moves, play, wait for the end of the sound. While it
   plays, PlayDemo hands the frames that have been read to the animation (sf_sqtanime.c); then the lights and the camera follow, what else happens
   in this demo (demo/demo_event*.c), and its subtitles (demo/demo_message.c).

   A "half demo" plays while the game goes on: it moves only characters that its event has made (DemoCharacterAddHalfDemo), and leaves camera,
   lights, fog and darkness alone. A demo can also be endless (its last frame stays until the player leaves), or be followed by another one without
   a gap, with the same characters (DemoSetLoop): so are the views through the peepholes made.

   All state is in demowork. Most functions here only set or read one field of it, for the files that make the demos. */
#include "game_camera.h"
#include "enemy.h"
#include "game_message.h"
#include "sf_geometry.h"
#include "sys_storage.h"
#include "sys_sound.h"
#include "game_misc.h"
#include "eileen.h"
#include "game_demo.h"
#include "pc_misc.h"
#include "sg_dma.h"
#include "sys_storage_mc.h"

static void DemoDestruct(void);

typedef struct {                                /* the models of a demo's character */
    short chara_id;                             /* 0 its number in the demos' files, 300 or more */
    unsigned int model_id;                      /* 4 file numbers */
    unsigned int tex_id;                        /* 8 */
    unsigned int svm_id;                        /* c the shadow */
} DemoCharaFile;

typedef struct {          /* behind the first word of an object made for a demo */
    sfCharacter chara;                          /* 00 */
    int chara_id;                               /* f0 */
} DemoChara;                                    /* 0x100 bytes */

/* The fields without a word are what their names say. "Not used": nothing sets or reads it. */
typedef struct {
    sfSqtAnime sqt_anime;                       /* 000 */
    sfSqtHeader *sqt_anime_data;                /* 0e4 */
    sfSqtCamera camera;   /* 0f0 */
    sfSqtLight light[6];                        /* 180 */
    sfObj *obj[16];                             /* 780 the characters */
    sfObj *event_obj;                           /* 7c0 */
    int n_light;                                /* 7c4 */
    int n_chara;                                /* 7c8 */
    sfSqtFrame *current_data;                   /* 7cc not used */
    int frame_data_size;                        /* 7d0 not used */
    int demostep;                               /* 7d4 DEMO_STEP_... */
    int demo_id;                                /* 7d8 */
    float nearz;                                /* 7dc */
    sfFogParams fog_params;                     /* 7e0 */
    unsigned char fog_color[4];                 /* 7ec */
    float default_nearz;                        /* 7f0 the game's own values, for the end */
    sfFogParams default_fog_params;             /* 7f4 */
    unsigned char default_fog_color[4];         /* 800 */
    int default_fog_enable;                     /* 804 */
    float default_angle;                        /* 808 */
    DemoCamera framecamera;       /* 80c the camera of this frame */
    int half_demo;                              /* 860 1: a half demo */
    float current_time;                         /* 864 in frames of 30 a second, from the demo's beginning */
    float old_time;                             /* 868 the same in the frame before */
    short shadow_density;                       /* 86c how dark the shadows are to be. No effect (ShadowDraw in sf_shadow.c) */
    sgQuatTrans offset;   /* 870 turns and moves the whole demo ... */
    short offset_flag;                          /* 890 ... if this is 1 */
    sgVec4 another_offset;                      /* 894 these two are read, but nothing sets them */
    short another_offset_flag;                  /* 8a4 */
    short light_use_playable_flag;              /* 8a6 1: the lights and the fog of the game stay */
    short dont_draw_belt_flag;                  /* 8a8 1: no black bars at the top and the bottom */
    short demo_finish_flag;                     /* 8aa 1: an endless demo has reached its last frame */
    short demo_endless_flag;                    /* 8ac */
    short demo_seamless_flag;                   /* 8ae 1: no darkness at the end */
    short demo_wont_fadeout_flag;               /* 8b0 not used */
    short frame_offset;                         /* 8b2 not used */
    short fade_step;                            /* 8b4 DEMO_FADE_... */
    short skip_check;                           /* 8b6 1: the demo is to end now: the player skips it, or DemoEndSignal */
    float demo_fade_time;                       /* 8b8 how long the darkness takes when it is skipped, in seconds */
    short demo_skip_timer;                      /* 8bc the frames since then, from 1 on */
    short demo_message_alpha;                   /* 8be of a half demo: how clear its subtitles are, 0 to 128 */
    float demo_sound_volume;                    /* 8c0 of a half demo, 0 to 1 */
    short demo_set_page;                        /* 8c4 1: the music has the volumes of a demo (sdGetBgmPage) */
    short demo_play_highspeed;                  /* 8c6 1: twice as fast */
    short demo_without_lighteffect;             /* 8c8 1: the lights do not glow */
    short demo_lighteffect_pow;                 /* 8ca how strongly they do; 0: as usual */
    short demo_jack_camera_flag;                /* 8cc 1: the demo's own camera does not count */
    short demo_destruct_flag;                   /* 8ce 1: DemoDestruct is done */
    short demo_cancel_flag;                     /* 8d0 1: it was skipped */
    float demo_eileen_oppai;                    /* 8d4 not used */
    int disc_current_offset;                    /* 8d8 sectors read */
    int disc_current_buffer_num;                /* 8dc the read_buffer that is being played */
    int demo_play_flag;                         /* 8e0 bit 0: plays now, bit 1: from the next frame on */
    short demo_loop_next_demo_id;               /* 8e4 the demo that follows without a gap; 0: none */
    short demo_loop_after_first;                /* 8e6 1: this one has followed in that way, its characters and lights are there */
    short demo_loop_gap_flag;                   /* 8e8 1: from the end of the demo before until this one is opened */
    short demo_without_bgm;                     /* 8ea 1: the demo has no sound file */
    int stop_frame;                             /* 8ec not used */
    int jump_frame;                             /* 8f0 not used */
    int load_error_count;                       /* 8f4 not used */
    short without_debugfont_flag;               /* 8f8 cleared at the end, never set or read */
} DemoWork;                                     /* 0x900 bytes */

enum { DEMO_STEP_OPEN, DEMO_STEP_READ, DEMO_STEP_START, DEMO_STEP_PLAY, DEMO_STEP_WAIT_SOUND };

/* fade_step. The darkness itself is the event's part: it asks DemoIsAbleToFadeIn and DemoIsAbleToFadeOut, which say yes for one frame */
#define DEMO_FADE_DARK 0                        /* the demo does not play yet */
#define DEMO_FADE_IN   1                        /* the first frame in which DemoPlayFlag returns 1 */
#define DEMO_FADE_PLAY 2
#define DEMO_FADE_SKIP 3                        /* it is skipped, and the darkness has begun */

/* what the file of a demo moves: DemoCharaKind */
#define DEMO_KIND_CAMERA    0
#define DEMO_KIND_LIGHT     1
#define DEMO_KIND_CHARACTER 2

/* what PlayDemo returns */
#define PLAY_DEMO_GOES_ON 0
#define PLAY_DEMO_OVER    1
#define PLAY_DEMO_NEXT    2                     /* another one follows it (DemoSetLoop) and has been set */

#define DEMO_READ_SECTORS 160                   /* a piece of the file */
#define DEMO_READ_SIZE (DEMO_READ_SECTORS * 2048)
#define SHADOW_DENSITY_DEFAULT 48

/* Characters that need something special; the rest of the names is that of their files. What "s", "h" and "zk" mean is not known */
#define DEMO_CHARA_CYNTHIA_H    301
#define DEMO_CHARA_EILEEN_S     302
#define DEMO_CHARA_EILEEN       305             /* Eileen with the marks of the curse on her skin (EilDrawPre) */
#define DEMO_CHARA_EILEEN_S_ZK  311
#define DEMO_CHARA_CYNTHIA_H_ZK 314
#define DEMO_CHARA_HENRY_GAME   317             /* Henry's model from the game itself, not that of the demos */

/* The files of every character that a demo can have. The name of the archive of its model often tells who it is: hen Henry, cyn and cyb Cynthia,
   ei and eo Eileen, chi the child, ric Richard, and Andrew, gei Jasper, jan the superintendent, kl Walter.
   The Xbox's table of files has one file more than the PC's (message_pasthome0_e.bin, number 569), so the number behind a name is one higher
   here than on the PC from place 0x239 on (sys_storage_files.h). */
static DemoCharaFile demo_chara_list[91] = {
    { 300, ARC(FILE_HENHK, 0), ARC(FILE_HENHK, 1), ARC(FILE_HENHK, 2) },
    { 301, ARC(FILE_CYNHK, 0), ARC(FILE_CYNHK, 1), ARC(FILE_CYNHK, 2) },
    { 302, ARC(FILE_EISK, 0), ARC(FILE_EISK, 1), ARC(FILE_EISK, 2) },
    { 303, ARC(FILE_CHIK, 0), ARC(FILE_CHIK, 1), ARC(FILE_CHIK, 2) },
    { 304, ARC(FILE_RICHK, 0), ARC(FILE_RICHK, 1), ARC(FILE_RICHK, 2) },
    { 305, ARC(FILE_EIHK, 0), ARC(FILE_EIHK, 1), ARC(FILE_EIHK, 2) },
    { 306, ARC(FILE_AND, 0), ARC(FILE_AND, 2), ARC(FILE_AND, 1) },
    { 307, ARC(FILE_EINK, 0), ARC(FILE_EINK, 1), ARC(FILE_EINK, 2) },
    { 308, ARC(FILE_GEIK, 0), ARC(FILE_GEIK, 1), ARC(FILE_GEIK, 2) },
    { 309, ARC(FILE_GEI_ZK, 0), ARC(FILE_GEI_ZK, 1), ARC(FILE_GEI_ZK, 2) },
    { 310, ARC(FILE_JANK, 0), ARC(FILE_JANK, 1), ARC(FILE_JANK, 2) },
    { 311, ARC(FILE_EIS_ZK, 0), ARC(FILE_EIS_ZK, 1), ARC(FILE_EIS_ZK, 2) },
    { 312, ARC(FILE_ENEMY_MODEL_CYO, 2), ARC(FILE_ENEMY_MODEL_CYO, 0), ARC(FILE_ENEMY_MODEL_CYO, 4) },
    { 313, ARC(FILE_RICH_ZK, 0), ARC(FILE_RICH_ZK, 1), ARC(FILE_RICH_ZK, 2) },
    { 314, ARC(FILE_CYNH_ZK, 0), ARC(FILE_CYNH_ZK, 1), ARC(FILE_CYNH_ZK, 2) },
    { 315, ARC(FILE_KL1HK, 0), ARC(FILE_KL1HK, 1), ARC(FILE_KL1HK, 2) },
    { 316, ARC(FILE_CYNL, 1), ARC(FILE_CYNL, 0), 0 },
    { 317, ARC(FILE_HENRY01, 170), ARC(FILE_HENRY01, 171), ARC(FILE_HENRY01, 172) },
    { 318, ARC(FILE_KL1LK, 0), ARC(FILE_KL1LK, 1), ARC(FILE_KL1LK, 2) },
    { 319, ARC(FILE_AND_Z, 0), ARC(FILE_AND_Z, 1), 0 },
    { 320, ARC(FILE_DEA, 0), ARC(FILE_DEA, 1), 0 },
    { 321, ARC(FILE_JOS, 0), ARC(FILE_JOS, 1), 0 },
    { 322, ARC(FILE_KMNK, 0), ARC(FILE_KMNK, 1), ARC(FILE_KMNK, 2) },
    { 323, ARC(FILE_EIL, 1), ARC(FILE_EIL, 0), ARC(FILE_EIL, 2) },
    { 324, ARC(FILE_KL3L, 0), ARC(FILE_KL3L, 1), 0 },
    { 325, ARC(FILE_ENEMY_KILLER_LAST, 6), ARC(FILE_ENEMY_KILLER_LAST, 1), 0 },
    { 326, ARC(FILE_ENEMY_MODEL_CYO, 3), ARC(FILE_ENEMY_MODEL_CYO, 1), 0 },
    { 400, ARC(FILE_ENEMY_HYENA, 1), ARC(FILE_ENEMY_HYENA, 0), ARC(FILE_ENEMY_HYENA, 2) },
    { 401, ARC(FILE_ENEMY_HYENA, 1), ARC(FILE_ENEMY_HYENA, 0), ARC(FILE_ENEMY_HYENA, 2) },
    { 402, ARC(FILE_ENEMY_HYENA, 1), ARC(FILE_ENEMY_HYENA, 0), ARC(FILE_ENEMY_HYENA, 2) },
    { 403, ARC(FILE_MLTK, 0), ARC(FILE_MLTK, 1), ARC(FILE_MLTK, 2) },
    { 404, ARC(FILE_PRIK, 0), ARC(FILE_PRIK, 1), ARC(FILE_PRIK, 2) },
    { 405, ARC(FILE_WHPK, 0), ARC(FILE_WHPK, 1), ARC(FILE_WHPK, 2) },
    { 406, ARC(FILE_ST_SPI00, 0), ARC(FILE_ST_SPI00, 1), 0 },
    { 407, ARC(FILE_KL2HK, 0), ARC(FILE_KL2HK, 1), ARC(FILE_KL2HK, 2) },
    { 500, ARC(FILE_DI49, 0), ARC(FILE_DI49, 1), 0 },
    { 501, ARC(FILE_DI56, 0), ARC(FILE_DI56, 1), 0 },
    { 502, ARC(FILE_DI26, 0), ARC(FILE_DI26, 1), 0 },
    { 503, ARC(FILE_DI22, 0), ARC(FILE_DI22, 1), 0 },
    { 504, ARC(FILE_DI41, 0), ARC(FILE_DI41, 1), 0 },
    { 505, ARC(FILE_DI35, 0), ARC(FILE_DI35, 1), 0 },
    { 506, ARC(FILE_DI61, 0), ARC(FILE_DI61, 1), 0 },
    { 507, ARC(FILE_DI59, 0), ARC(FILE_DI59, 1), 0 },
    { 508, ARC(FILE_DI73, 0), ARC(FILE_DI73, 1), 0 },
    { 509, ARC(FILE_DI50, 0), ARC(FILE_DI50, 1), 0 },
    { 510, ARC(FILE_DI17, 0), ARC(FILE_DI17, 1), 0 },
    { 511, ARC(FILE_DI14, 0), ARC(FILE_DI14, 1), 0 },
    { 512, ARC(FILE_DI351, 0), ARC(FILE_DI351, 1), 0 },
    { 513, ARC(FILE_DI20, 0), ARC(FILE_DI20, 1), 0 },
    { 514, ARC(FILE_DI66, 0), ARC(FILE_DI66, 1), 0 },
    { 515, ARC(FILE_DI66, 0), ARC(FILE_DI66, 1), 0 },
    { 531, ARC(FILE_DI38, 0), ARC(FILE_DI38, 1), ARC(FILE_DI38, 2) },
    { 516, ARC(FILE_JIN, 0), ARC(FILE_JIN, 1), ARC(FILE_JIN, 2) },
    { 517, ARC(FILE_JIN, 0), ARC(FILE_JIN, 1), ARC(FILE_JIN, 2) },
    { 518, ARC(FILE_JIN, 0), ARC(FILE_JIN, 1), ARC(FILE_JIN, 2) },
    { 519, ARC(FILE_DI500K, 0), ARC(FILE_DI500K, 1), ARC(FILE_DI500K, 2) },
    { 520, ARC(FILE_DI901, 0), ARC(FILE_DI901, 1), 0 },
    { 521, ARC(FILE_DI902, 0), ARC(FILE_DI902, 1), 0 },
    { 522, ARC(FILE_DI903, 0), ARC(FILE_DI903, 1), 0 },
    { 523, ARC(FILE_DI904, 0), ARC(FILE_DI904, 1), 0 },
    { 524, ARC(FILE_DI905, 0), ARC(FILE_DI905, 1), 0 },
    { 525, ARC(FILE_DI19, 0), ARC(FILE_DI19, 1), 0 },
    { 526, ARC(FILE_DI025A, 0), ARC(FILE_DI025A, 1), 0 },
    { 527, ARC(FILE_DI025B, 0), ARC(FILE_DI025B, 1), 0 },
    { 528, ARC(FILE_DI025C, 0), ARC(FILE_DI025C, 1), 0 },
    { 529, ARC(FILE_DI025D, 0), ARC(FILE_DI025D, 1), 0 },
    { 530, ARC(FILE_DI025E, 0), ARC(FILE_DI025E, 1), 0 },
    { 531, ARC(FILE_DI38, 0), ARC(FILE_DI38, 1), ARC(FILE_DI38, 2) },   /* di38, the second time: never found */
    { 533, ARC(FILE_DI501, 0), ARC(FILE_DI501, 1), 0 },
    { 534, ARC(FILE_DI506, 0), ARC(FILE_DI506, 1), 0 },
    { 535, ARC(FILE_DI907, 0), ARC(FILE_DI907, 1), 0 },
    { 600, ARC(FILE_SB02, 10), ARC(FILE_SB02, 8), 0 },
    { 601, ARC(FILE_SB02, 9), ARC(FILE_SB02, 8), 0 },
    { 603, ARC(FILE_BD12_ELEA, 0), ARC(FILE_BD12_ELEA, 1), 0 },
    { 604, ARC(FILE_BD12_ELEB, 0), ARC(FILE_BD12_ELEB, 1), 0 },
    { 602, ARC(FILE_BD12_ELEC, 0), ARC(FILE_BD12_ELEC, 1), 0 },
    { 605, ARC(FILE_SB01, 5), ARC(FILE_SB01, 7), 0 },
    { 606, ARC(FILE_CM24_DOOR, 0), ARC(FILE_CM24_DOOR, 1), 0 },
    { 607, ARC(FILE_FR21_DOOR, 0), ARC(FILE_FR21_DOOR, 1), 0 },
    { 608, ARC(FILE_MZ33_ELEVATER, 0), ARC(FILE_MZ33_ELEVATER, 1), 0 },
    { 609, ARC(FILE_MZ33, 10), ARC(FILE_MZ33, 9), 0 },
    { 610, ARC(FILE_MZ33, 6), ARC(FILE_MZ33, 5), 0 },
    { 611, ARC(FILE_CM09_DOOR, 0), ARC(FILE_CM09_DOOR, 1), 0 },
    { 612, ARC(FILE_BD15_CHIR, 0), ARC(FILE_BD15_CHIR, 1), 0 },
    { 613, ARC(FILE_FLR, 0), ARC(FILE_FLR, 1), 0 },
    { 614, ARC(FILE_CM21_DOOR, 0), ARC(FILE_CM21_DOOR, 1), 0 },
    { 615, ARC(FILE_ITA, 0), ARC(FILE_ITA, 1), 0 },
    { 616, ARC(FILE_ENEMY_BUZZ, 3), ARC(FILE_ENEMY_BUZZ, 4), ARC(FILE_ENEMY_BUZZ, 5) },
    { 617, ARC(FILE_ENEMY_BUZZ, 3), ARC(FILE_ENEMY_BUZZ, 4), ARC(FILE_ENEMY_BUZZ, 5) },
    { 618, ARC(FILE_MZ01_DOOR, 0), ARC(FILE_MZ01_DOOR, 1), 0 },
    { -1 },
};
/* The same characters in the other dresses, if the player has chosen them. */
static DemoCharaFile demo_eileen_ero[4] = {
    { 305, ARC(FILE_EOHK, 0), ARC(FILE_EOHK, 1), ARC(FILE_EOHK, 2) },
    { 302, ARC(FILE_EOSK, 0), ARC(FILE_EOSK, 1), ARC(FILE_EOSK, 2) },
    { 311, ARC(FILE_EOS_ZK, 0), ARC(FILE_EOS_ZK, 1), ARC(FILE_EOS_ZK, 2) },
    { -1 },
};
static DemoCharaFile demo_cynthia_ero[4] = {
    { 301, ARC(FILE_CYBHK, 0), ARC(FILE_CYBHK, 1), ARC(FILE_CYBHK, 2) },
    { 314, ARC(FILE_CYBH_ZK, 0), ARC(FILE_CYBH_ZK, 1), ARC(FILE_CYBH_ZK, 2) },
    { 316, ARC(FILE_CYBL, 1), ARC(FILE_CYBL, 0), ARC(FILE_CYBL, 2) },
    { -1 },
};

static sfSqtAnimeDataControl data_ctrl;         /* cuts what has been read into frames */

/* STAND-IN: the two unused_... are memory that nothing uses, and the function only mentions the first (docs/stand-ins.md). The numbers in their names
   are the PC's places; the second lies at 0xc8cc00 here. */
static int unused_1076c90[3];

static void unused_demo_statics(void) { unused_1076c90[0] = 0; }
static int unused_1076cd0 = 0;
static DemoWork demowork = { 0 };
static int read_buffer[2][DEMO_READ_SIZE / 4];  /* one is being played, the other one filled */

static void SetDemoID(int demo_id);
static void DemoEscapeFogParam(void);
static void DemoSaveFog(int demo_id);
static void DemoSetFog(void);
static void DemoReturnFogParam(void);
static void DemoEscapeClip(void);
static void DemoSaveClip(int demo_id);
static void DemoSetClip(void);
static void DemoReturnClip(void);
static void DemoEscapeAngle(void);
static void DemoReturnAngle(void);
static int DemoLightUsePlayableLight(void);
static int DemoWorkID(void);
static int DemoGetEndless(void);
static int DemoGetDuringEndless(void);
static int DemoGetSeamless(void);
static void DemoSetMessageAlphaFromPos(float near_, float far_, float *target_pos);
static void DemoSetSoundVolumeFromPos(float near_, float far_, float *target_pos);
static void DemoFadeMain(void);
static void DemoMessageFadeMain(void);
static void DemoSoundFadeMain(void);
static int DemoSkipMain(void);
static int DemoGetLightEffectPow(void);
static int DemoGetDontUseLightEffect(void);
static short DemoGetLoop(void);
static void DemoSetLoopGap(int flag);
static int DemoGetJackCamera(void);
static void DemoEventObjConstruct(void);
static void DemoEventObjDestruct(void);
static void DemoStopSound(void);
static void DemoSetWithoutBGM(int flag);
static DemoCharaFile DemoGetCharacterFileInfo(int chara_id);
static int DemoLightIsShadowLight(sfSqtLight *light);
static void DemoInit(void);
static int LoadDemoData(DemoWork *demo, int *buffer);
static int WaitDemoData(void);
static void DemoCharacterAdd(DemoWork *demo);
static int PrePlay(DemoWork *demo, sfSqtAnimeDataControl *data_ctrl_);
static void PostPlay(sfSqtAnimeDataControl *data_ctrl_, sfSqtAnime *sqt_anime);
static int PlayDemo(void);
static void DemoCameraUpdate(void);
static void DemoCameraExec(sfSqtCamera *sqt_camera);
static void DemoLightUpdate(void);
static void DemoCharacterDelete(sfObj *obj);
static void DemoSetTime(void);

static DemoWork *GetDemoWork(void) { return &demowork; }

static void SetDemoID(int demo_id)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_id = demo_id;
}

/* For this file. In the prototype it is called GetDemoID; the name is ours, for the next function has that one. */
static int DemoWorkID(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_id;
}

/* For the renderer and the filters, which do some things differently in single demos. It never returns -1. */
// XBOX 0x000f4250 PC 0x004f14f0
int GetDemoID(void)
{
    DemoWork *demo = GetDemoWork();
    if (0 == demo) return -1;                   /* MATCH: 0 first; `demo == 0` and `!demo` leave no code for the test */
    return demo->demo_id;
}

/* DemoMain sets it to 1 in every frame in which it plays; the game calls it with 0 at the beginning of every frame. Then "from the next frame on"
   becomes "now", and lasts for that frame. */
// XBOX 0x000f4270 PC 0x004f1510
void DemoPlayFlagSet(int demo_play_flag)
{
    DemoWork *demo = GetDemoWork();

    if (demo_play_flag) {
        demo->demo_play_flag |= 2;
    } else {
        demo->demo_play_flag >>= 1;
        demo->demo_play_flag |= 2;
        demo->demo_play_flag ^= 2;
    }
}

// XBOX 0x000f42a0 PC 0x004f1540
int DemoPlayFlag(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_play_flag & 1;
}

/* ---- fog, clipping and angle: "Escape" keeps the game's values, "Save" takes the demo's, "Set" uses them, "Return" gives the game's back ---- */

static void DemoEscapeFogParam(void)
{
    DemoWork *demo = GetDemoWork();
    sfSceneGetFogParams(&demo->default_fog_params);
    sfSceneGetFogColor(demo->default_fog_color);
    demo->default_fog_enable = sfSceneFogIsEnable();
}

/* The Xbox program has no copy of its own: DemoSet, its only user, holds its instructions (the PC has it at 0x4f1550). */
static void DemoSaveFog(int demo_id)
{
    DemoWork *demo = GetDemoWork();
    DemoParam demo_param;

    demo_param = GetDemoParam(demo_id);
    demo->fog_color[0] = demo_param.color_r;
    demo->fog_color[1] = demo_param.color_g;
    demo->fog_color[2] = demo_param.color_b;
    demo->fog_params.near_ = demo_param.near_;
    demo->fog_params.far_ = demo_param.far_;
    demo->fog_params.near_pow = demo_param.near_value;
    demo->fog_params.far_pow = demo_param.far_value;
}

static void DemoSetFog(void)
{
    DemoWork *demo = GetDemoWork();
    sfSceneSetFogColor(demo->fog_color);
    sfSceneSetFogParams(&demo->fog_params);
    sfSceneSetFogEnable(1);
    sfSysEnvSetClearColor(demo->fog_color);
}

// XBOX 0x000f42b0 PC 0x004f15c0
static void DemoReturnFogParam(void)
{
    DemoWork *demo = GetDemoWork();
    sfSceneSetFogParams(&demo->default_fog_params);
    sfSceneSetFogColor(demo->default_fog_color);
    sfSceneSetFogEnable(demo->default_fog_enable);
    sfSysEnvSetClearColor(demo->default_fog_color);
}

static void DemoEscapeClip(void)
{
    DemoWork *demo = GetDemoWork();
    demo->default_nearz = sfCameraNearZ();
}

static void DemoSaveClip(int demo_id)
{
    DemoWork *demo = GetDemoWork();
    DemoParam demo_param;
    demo_param = GetDemoParam(demo_id);
    demo->nearz = demo_param.clip;
}

static void DemoSetClip(void)
{
    DemoWork *demo = GetDemoWork();
    sfCameraSetNearZ(demo->nearz);
}

static void DemoReturnClip(void)
{
    DemoWork *demo = GetDemoWork();
    sfCameraSetNearZ(demo->default_nearz);
}

static void DemoEscapeAngle(void)
{
    DemoWork *demo = GetDemoWork();
    demo->default_angle = sfCameraViewAngle();
}

static void DemoReturnAngle(void)
{
    DemoWork *demo = GetDemoWork();
    sfCameraSetViewAngle(demo->default_angle);
}

/* ---- settings ---- */

// XBOX 0x000f42e0 PC 0x004f15f0
void DemoSetHalfDemo(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->half_demo = flag;
}

// XBOX 0x000f42f0 PC 0x004f1600
int DemoHalfDemo(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->half_demo;
}

// XBOX 0x000f4300 PC 0x004f1610
void DemoSetOffsetFlag(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->offset_flag = flag;
}

// XBOX 0x000f4310 PC 0x004f1620
int DemoGetOffsetFlag(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->offset_flag;
}

/* Turns and moves the whole demo, if DemoSetOffsetFlag is set (sf_sqtanime.c). */
// XBOX 0x000f4320 PC 0x004f1630
void DemoSetOffset(sgQuatTrans offset)
{
    DemoWork *demo = GetDemoWork();
    demo->offset = offset;
}

// XBOX 0x000f4340 PC 0x004f1650
sgQuatTrans DemoGetOffset(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->offset;
}

// XBOX 0x000f4360 PC 0x004f1670
int DemoGetAnotherOffsetFlag(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->another_offset_flag;
}

// XBOX 0x000f4370 PC 0x004f1680
void DemoGetAnotherOffset(float *offset)
{
    DemoWork *demo = GetDemoWork();
    memcpy(offset, demo->another_offset, sizeof(sgVec4));
}

// XBOX 0x000f43a0 PC 0x004f16b0
void DemoSetLightUsePlayableLight(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->light_use_playable_flag = flag;
}

static int DemoLightUsePlayableLight(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->light_use_playable_flag;
}

// XBOX 0x000f43b0 PC 0x004f16c0
void DemoSetDontDrawBelt(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->dont_draw_belt_flag = flag;
}

// XBOX 0x000f43c0 PC 0x004f16d0
int DemoGetDontDrawBelt(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->dont_draw_belt_flag;
}

// XBOX 0x000f43d0 PC 0x004f16e0
void DemoSetEndless(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_endless_flag = flag;
}

static int DemoGetEndless(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_endless_flag;
}

static int DemoGetDuringEndless(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_finish_flag;
}

// XBOX 0x000f43e0 PC 0x004f16f0
void DemoSetSeamless(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_seamless_flag = flag;
}

static int DemoGetSeamless(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_seamless_flag;
}

/* How clear a half demo's subtitles are, by how far away Henry is. */
// XBOX 0x000f43f0 PC 0x004f1700
static void DemoSetMessageAlphaFromPos(float near_, float far_, float *target_pos)
{
    sgVec4 pos;
    sgVec4 base_pos;
    float length;
    DemoWork *demo = GetDemoWork();
    float late;
    float temp;

    PlayerGetPos(base_pos, PlayerGetCurrentType());
    sgVector3Sub(pos, target_pos, base_pos);
    pos[1] *= 2.5f;                             /* another floor counts as farther away */
    length = sgVectorLength(pos);
    if (length < near_) {
        demo->demo_message_alpha = 0x80;
    } else if (length > far_) {
        demo->demo_message_alpha = 0;
    } else {
        late = (far_ - near_) / 128.0f;
        temp = 128.0f - (length - near_) / late;
        demo->demo_message_alpha = temp;
    }
}

// XBOX 0x000f44b0 PC 0x004f17c0
void DemoSetMessageAlpha(int alpha)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_message_alpha = alpha;
}

// XBOX 0x000f44c0 PC 0x004f17d0
int DemoGetMessageAlpha(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_message_alpha;
}

/* This is about the messages themselves, not about demo_message_alpha. */
// XBOX 0x000f44d0 PC 0x004f17e0
void DemoSetMessageAlphaDefault(void) { MessageSetDemoAlpha(0x80); }

/* How loud a half demo is, by how far away the camera is. */
// XBOX 0x000f44e0 PC 0x004f17f0
static void DemoSetSoundVolumeFromPos(float near_, float far_, float *target_pos)
{
    sgVec4 pos;
    sgVec4 base_pos;
    float length;
    DemoWork *demo = GetDemoWork();
    float late;
    float temp;

    memcpy(base_pos, gamew.current_camera_mtx[3], sizeof(base_pos));
    sgVector3Sub(pos, target_pos, base_pos);
    pos[1] *= 2.5f;                             /* another floor counts as farther away */
    length = sgVectorLength(pos);
    if (length < near_) {
        demo->demo_sound_volume = 1.0f;
    } else if (length > far_) {
        demo->demo_sound_volume = 0.0f;
    } else {
        late = far_ - near_;
        temp = 1.0f - (length - near_) / late;
        demo->demo_sound_volume = temp;
    }
}

// XBOX 0x000f45b0 PC 0x004f18c0
void DemoSetSoundVolume(float vol)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_sound_volume = vol;
}

// XBOX 0x000f45c0 PC 0x004f18d0
float DemoGetSoundVolume(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_sound_volume;
}

// XBOX 0x000f45d0 PC 0x004f18e0
void DemoSetMessageAlphaAndVolume(float near_, float far_, float *target_pos)
{
    DemoSetMessageAlphaFromPos(near_, far_, target_pos);
    DemoSetSoundVolumeFromPos(near_, far_, target_pos);
}

/* ---- the beginning and the end ---- */

/* Called in every frame, so DEMO_FADE_IN lasts for one. */
static void DemoFadeMain(void)
{
    DemoWork *demo = GetDemoWork();

    if (DemoPlayFlag()) {
        switch (demo->fade_step) {
        case DEMO_FADE_DARK:
        case DEMO_FADE_IN:
            demo->fade_step++;
            break;
        }
    }
}

/* The subtitles disappear while the demo is skipped. */
// XBOX 0x000f4600 PC 0x004f1910
static void DemoMessageFadeMain(void)
{
    DemoWork *demo = GetDemoWork();
    int alpha;

    if (demo->demo_skip_timer) {
        alpha = 128 - (int)(demo->demo_skip_timer / (demo->demo_fade_time * sfSysEnvFPS()) * 128.0f);
        if (alpha <= 128) MessageSetDemoAlpha(alpha);
    }
}

/* The sound begins to fade 15 frames, half a second, before the end. */
// XBOX 0x000f5720 PC 0x004f29a0
static void DemoSoundFadeMain(void)
{
    /* MATCH: no local for the length. The prototype and the PC have `int time` for it; with that local, in five wordings, the last
       conversion goes through another register here (2 bytes). This wording and a local `float time` give the Xbox's bytes; which the
       developers had is not known. DemoIsAbleToFadeOut below has the same expression. */
    if (!DemoHalfDemo() && !DemoGetEndless() && !DemoWithoutBGM()) {
        if (DemoEventJustTime((int)DemoGetDemoLength() - 15.0f)) StreamStop(SD_FADE_0_5_SEC2);
    }
}

/* Returns 1 for one frame, when the demo begins to play. */
// XBOX 0x000f4660 PC 0x004f1970
int DemoIsAbleToFadeIn(void)
{
    DemoWork *demo = GetDemoWork();
    return DemoPlayFlag() && demo->fade_step == DEMO_FADE_IN;
}

/* time: how long the darkness will take, in seconds. Returns 1 in the one frame in which it must begin: so long before the end, or when the demo is
   skipped. Not at the end of a demo that stays, or that something follows. */
// XBOX 0x000f5780 PC 0x004f2a10
int DemoIsAbleToFadeOut(float time)
{
    DemoWork *demo = GetDemoWork();

    if (DemoPlayFlag()) {
        time = (int)DemoGetDemoLength() - time * 30.0f;
        if (DemoEventJustTime(time)) {
            if (DemoGetEndless() || DemoGetSeamless() || DemoGetLoop()) return 0;
            return 1;
        }
        if (demo->fade_step == DEMO_FADE_PLAY && demo->demo_skip_timer) {
            demo->fade_step = DEMO_FADE_SKIP;
            return 1;
        }
    }
    return 0;
}

// XBOX 0x000f4680 PC 0x004f1990
void DemoSetFadeOutTime(float time)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_fade_time = time;
}

/* Does the player skip the demo? Then the sound fades out, and with it the subtitles. Returns 1 when demo_fade_time is over: now it is dark. */
// XBOX 0x000f5820 PC 0x004f2ab0
static int DemoSkipMain(void)
{
    DemoWork *demo = GetDemoWork();

    demo->skip_check |= GamePadChkTrg(0, KEY_DEMOSKIP);
    if (DemoGetDuringEndless()) demo->skip_check |= GamePadChkTrg(0, KEY_CANCEL);
    if (demo->skip_check && !demo->demo_skip_timer) {
        demo->demo_skip_timer = 1;
        if (DemoGetLoop()) DemoSetEndless(1);                   /* so that the next demo does not begin meanwhile */
        if (!DemoHalfDemo() && !DemoWithoutBGM()) StreamStop(SD_FADE_0_5_SEC2);
    } else if (demo->demo_skip_timer) {
        demo->demo_skip_timer++;
    }
    if (demo->demo_skip_timer >= demo->demo_fade_time * sfSysEnvFPS()) return 1;
    return 0;
}

// XBOX 0x000f4690 PC 0x004f19a0
void DemoEndSignal(void)
{
    DemoWork *demo = GetDemoWork();
    demo->skip_check = 1;
}

/* Returns 1 if the music is to have the volumes of a demo. */
// XBOX 0x000f46a0 PC 0x004f19b0
int DemoGetPageFlag(void)
{
    DemoWork *demo = GetDemoWork();
    if (!DemoPlayFlag()) return 0;
    if (DemoHalfDemo()) return 0;
    return demo->demo_set_page;
}

// XBOX 0x000f46c0 PC 0x004f19d0
void DemoSetPlayHighSpeed(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_play_highspeed = flag;
}

// XBOX 0x000f46d0 PC 0x004f19e0
int DemoGetPlayHighSpeed(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_play_highspeed;
}

// XBOX 0x000f46e0 PC 0x004f19f0
void DemoSetLightEffectPow(short flag)
{
    DemoWork *demo = GetDemoWork();
    if (flag) demo->demo_lighteffect_pow = flag;
    else demo->demo_without_lighteffect = 1;
}

static int DemoGetLightEffectPow(void)
{
    DemoWork *demo = GetDemoWork();
    if (demo->demo_lighteffect_pow) return demo->demo_lighteffect_pow;
    return 4;
}

static int DemoGetDontUseLightEffect(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_without_lighteffect;
}

/* demo_id: the demo that follows without a gap, with the same characters and lights; it may be the same demo. 0: none. */
// XBOX 0x000f4700 PC 0x004f1a10
void DemoSetLoop(short demo_id)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_loop_next_demo_id = demo_id;
}

static short DemoGetLoop(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_loop_next_demo_id;
}

static void DemoSetLoopGap(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_loop_gap_flag = flag;
}

// XBOX 0x000f4710 PC 0x004f1a20
int DemoGetLoopGap(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_loop_gap_flag;
}

/* With flag 1 the camera of DemoSetJackCameraParam counts, not the demo's own. The peepholes use it. */
// XBOX 0x000f4720 PC 0x004f1a30
void DemoSetJackCamera(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_jack_camera_flag = flag;
}

static int DemoGetJackCamera(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_jack_camera_flag;
}

// XBOX 0x000f4730 PC 0x004f1a40
void DemoSetJackCameraParam(float matrix[4][4], float angle)
{
    DemoWork *demo = GetDemoWork();
    memcpy(demo->framecamera.view_world, matrix, sizeof(sgMat4));
    demo->framecamera.view_angle = angle;
}

#define DEMO_OBJ_CHARA(obj) (*(DemoChara **)(obj)->work)

/* This and the next one return 0 if the demo has no such character. Not for a half demo: its characters are counted in n_chara, but obj is empty,
   and that would end the program. */
// XBOX 0x000f4760 PC 0x004f1a60
sfCharacter *DemoGetsfCharacter(int chara_id)
{
    DemoWork *demo = GetDemoWork();
    int i;
    DemoChara *democharacter;

    for (i = 0; i < demo->n_chara; i++) {
        democharacter = DEMO_OBJ_CHARA(demo->obj[i]);
        if (democharacter->chara_id == chara_id) return &democharacter->chara;
    }
    return 0;
}

// XBOX 0x000f47a0 PC 0x004f1aa0
sfObj *DemoGetsfObj(int chara_id)
{
    DemoWork *demo = GetDemoWork();
    int i;

    for (i = 0; i < demo->n_chara; i++) {
        if (DEMO_OBJ_CHARA(demo->obj[i])->chara_id == chara_id) return demo->obj[i];
    }
    return 0;
}

static void DemoEventObjConstruct(void)
{
    DemoWork *demo = GetDemoWork();
    demo->event_obj = sfObjAllocate();
    sfObjConstruct(demo->event_obj, sfObjFuncDummy);
    sfObjSetThread(demo->event_obj, GAME_THREAD_DEMO);
}

static void DemoEventObjDestruct(void)
{
    DemoWork *demo = GetDemoWork();
    if (demo->event_obj) {
        sfObjDestruct(demo->event_obj);
        demo->event_obj = 0;
    }
}

// XBOX 0x000f47f0 PC 0x004f1af0
sfObj *DemoGetEventOBj(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->event_obj;
}

// XBOX 0x000f4800 PC 0x004f1b00
int WasDemoCanceled(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_cancel_flag;
}

static void DemoStopSound(void) { StreamStop(SD_FADE_AT_ONCE); }

static void DemoSetWithoutBGM(int flag)
{
    DemoWork *demo = GetDemoWork();
    demo->demo_without_bgm = flag;
}

// XBOX 0x000f4810 PC 0x004f1b10
int DemoWithoutBGM(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->demo_without_bgm;
}

// XBOX 0x000f4820 PC 0x004f1b20
static DemoCharaFile DemoGetCharacterFileInfo(int chara_id)
{
    DemoCharaFile file_info = { 0, 0, 0, 0 };
    int i;

    for (i = 0; demo_chara_list[i].chara_id != -1; i++) {
        if (demo_chara_list[i].chara_id == chara_id) {
            memcpy(&file_info, &demo_chara_list[i], sizeof(file_info));
            break;
        }
    }
    if (McGetCynthiaDress()) {
        for (i = 0; demo_cynthia_ero[i].chara_id != -1; i++) {
            if (demo_cynthia_ero[i].chara_id == chara_id) {
                memcpy(&file_info, &demo_cynthia_ero[i], sizeof(file_info));
                break;
            }
        }
    }
    if (McGetEileenDress()) {
        for (i = 0; demo_eileen_ero[i].chara_id != -1; i++) {
            if (demo_eileen_ero[i].chara_id == chara_id) {
                memcpy(&file_info, &demo_eileen_ero[i], sizeof(file_info));
                break;
            }
        }
    }
    return file_info;
}

// XBOX 0x000f4940 PC 0x004f1c40
int DemoGetShadowPow(void)
{
    DemoWork *demo = GetDemoWork();
    if (DemoPlayFlag()) return demo->shadow_density;
    return SHADOW_DENSITY_DEFAULT;
}

/* Does this light of the file throw shadows, too? */
// XBOX 0x000f4960 PC 0x004f1c60
static int DemoLightIsShadowLight(sfSqtLight *light)
{
    if (light->id == 224 || light->id == 225 || light->id == 226 || light->id == 227 || light->id == 229 || light->id == 234 || light->id == 235
        || light->id == 236 || light->id == 237 || light->id == 239 || light->id == 244 || light->id == 245 || light->id == 246 || light->id == 247
        || light->id == 248) return 1;
    return 0;
}

// XBOX 0x000f49e0 PC 0x004f1ce0
void DemoReset(void)
{
    sgQzero(&demowork, sizeof(demowork));
    sgQzero(&data_ctrl, sizeof(data_ctrl));
}

/* The demo that DemoMain is to play. Whatever else is set for it must come after this. */
// XBOX 0x000f4a00 PC 0x004f1d00
void DemoSet(int demo_id)
{
    int i;

    sgQzero(&demowork, sizeof(demowork));
    sgQzero(&data_ctrl, sizeof(data_ctrl));

    for (i = 0; i < 6; i++) demowork.light[i].light_id = -1;
    sgMatrixCopy(demowork.framecamera.view_world, sg_matrix_unit);
    demowork.framecamera.view_angle = PI / 4.0f;

    SetDemoID(demo_id);
    sfSqtAnimeInit();
    sfSqtAnimeConstuct(&demowork.sqt_anime);

    DemoEscapeFogParam();
    DemoSaveFog(demo_id);
    DemoEscapeClip();
    DemoSaveClip(demo_id);
    DemoEscapeAngle();
}

// XBOX 0x000f4b50 PC 0x004f1df0
static void DemoInit(void)
{
    int demo_id = DemoWorkID();
    DemoWork *demo = GetDemoWork();

    GameGuiInitBelt();
    GameGuiBeltDispOn();
    DemoEventObjConstruct();
    DemoEventInit(demo_id);
    DemoSetMessageAlphaDefault();
    demo->shadow_density = SHADOW_DENSITY_DEFAULT;
    demo->demo_fade_time = 1.0f;
    StreamSetVolume(1.0f);
    DemoSetLoopGap(0);

    if (!DemoHalfDemo()) {
        if (!DemoLightUsePlayableLight()) {
            sfLightRemoveAll();
            DemoSetFog();
        }
        DemoSetClip();
    }
    sfPadActuatorStopAll();
}

/* Orders the next piece of the file. Always returns 0; the callers still look for an error. */
// XBOX 0x000f4c20 PC 0x004f1ec0
static int LoadDemoData(DemoWork *demo, int *buffer)
{
    adxDemoFileRead(DEMO_READ_SECTORS, buffer);
    demo->disc_current_offset += DEMO_READ_SECTORS;
    return 0;
}

static int WaitDemoData(void) { return adxDemoFileSyncCheck() != 0; }

/* Returns what a number in the file means: DEMO_KIND_... */
static __inline int DemoCharaKind(unsigned int chara_id)
{
    if (chara_id < 200) return DEMO_KIND_CAMERA;
    if (chara_id < 300) return DEMO_KIND_LIGHT;
    return DEMO_KIND_CHARACTER;
}

/* Makes all that the demo's file moves, and tells the animation where it is. */
// XBOX 0x000f4c40 PC 0x004f1ee0
static void DemoCharacterAdd(DemoWork *demo)
{
    int i;
    int j;
    int kind;
    unsigned int chara_id;
    DemoChara *demo_chara;
    sfCharacter *chara;
    DemoCharaFile file_info;

    for (i = 0; i < demo->sqt_anime_data->n_characters; i++) {
        chara_id = ((sfSqtCharacterHead *)((char *)data_ctrl.header_buffer + demo->sqt_anime_data->offset_to_characters))[i].character_id;
        kind = DemoCharaKind(chara_id);
        switch (kind) {
        case DEMO_KIND_CAMERA:
            sfSqtCameraConstruct(&demo->camera);
            sfSqtAnimeEntryCamera(&demo->sqt_anime, &demo->camera, chara_id);
            break;
        case DEMO_KIND_LIGHT:
            if (DemoLightUsePlayableLight()) break;
            sfSqtLightConstruct(&demo->light[demo->n_light]);
            demo->light[demo->n_light].id = chara_id;
            sfSqtAnimeEntryLight(&demo->sqt_anime, &demo->light[demo->n_light], chara_id);
            demo->n_light++;
            if (DemoLightIsShadowLight(&demo->light[demo->n_light - 1])) {      /* a second light in its place, for the shadows */
                sfSqtLightConstruct(&demo->light[demo->n_light]);
                demo->light[demo->n_light].id = chara_id;
                sfSqtAnimeEntryLight(&demo->sqt_anime, &demo->light[demo->n_light], chara_id);
                demo->light[demo->n_light].is_shadow_light = 1;
                if (!DemoGetDontUseLightEffect()) demo->light[demo->n_light - 1].is_glow_light = 1;
                demo->n_light++;
            }
            break;
        case DEMO_KIND_CHARACTER:
            /* of a half demo, or if the demo before has left them, they are there already */
            if (DemoHalfDemo() || demo->demo_loop_after_first) break;
            file_info = DemoGetCharacterFileInfo(chara_id);
            demo->obj[demo->n_chara] = sfObjAllocate();
            sfObjConstruct(demo->obj[demo->n_chara], sfObjFuncDummy);
            demo->obj[demo->n_chara]->work->pt = sfObjWorkAllocateAlign16(demo->obj[demo->n_chara], sizeof(DemoChara));
            demo_chara = DEMO_OBJ_CHARA(demo->obj[demo->n_chara]);
            chara = &demo_chara->chara;
            demo_chara->chara_id = chara_id;
            sfCharacterConstruct(chara, sfFileArcGetAddress(file_info.model_id), sfFileArcGetAddress(file_info.tex_id));

            /* No shadows in demo 36, and none for Jasper when he burns (jasper_fire.c): the number is that of his shadow model. Why is not known */
            if (file_info.svm_id && demo->demo_id != 36 && file_info.svm_id != ARC(FILE_GEI_ZK, 2)) {
                sfCharacterSetShadowModel(chara, sfFileArcGetAddress(file_info.svm_id));
            }

            GameObjConstruct(demo->obj[demo->n_chara], GAME_OBJ_TYPE_NONE);
            sfObjSetThread(demo->obj[demo->n_chara], GAME_THREAD_DEMO);
            GameObjEntryCharacter(demo->obj[demo->n_chara], chara);
            sfSqtAnimeEntryCharacter(&demo->sqt_anime, chara, chara_id);

            if (chara_id == DEMO_CHARA_HENRY_GAME) {            /* his hands: only the empty ones, 1 and 6, stay (player_equip.c) */
                for (j = 2; j < 6; j++) sgTEModelSetPartHide(&chara->model_work, j);
                sgTEModelSetPartHide(&chara->model_work, 7);
            } else if (chara_id == DEMO_CHARA_EILEEN) {
                GameObjSetPreRenderFunc(demo->obj[demo->n_chara], EilDrawPre);
                GameObjSetPostRenderFunc(demo->obj[demo->n_chara], EilDrawPost);
            }
            /* BUG (original): Cynthia's bust, too, asks for Eileen's dress; McGetCynthiaDress was meant. So it moves if Eileen wears
               the other dress, whatever Cynthia wears, and else never. */
            if (McGetEileenDress()) {
                if (chara_id == DEMO_CHARA_EILEEN) EileenBustMoveSet(chara, EILEEN_BUST_EOH);
                if (chara_id == DEMO_CHARA_EILEEN_S || chara_id == DEMO_CHARA_EILEEN_S_ZK) EileenBustMoveSet(chara, EILEEN_BUST_EOS);
                if (chara_id == DEMO_CHARA_CYNTHIA_H || chara_id == DEMO_CHARA_CYNTHIA_H_ZK) EileenBustMoveSet(chara, EILEEN_BUST_CYBH);
            }
            demo->n_chara++;
            break;
        }
    }
}

/* A half demo moves this character, which belongs to the event. It only counts here; it is not entered in obj. */
// XBOX 0x000f4fd0 PC 0x004f2270
void DemoCharacterAddHalfDemo(sfCharacter *chara, int chara_id)
{
    DemoWork *demo = GetDemoWork();
    sfSqtAnimeEntryCharacter(&demo->sqt_anime, chara, chara_id);
    demo->n_chara++;
}

/* Every frame: when the frames of one buffer are used up, orders the next piece of the file into it and goes on with the other buffer, which is
   full by then. While that one is still being read the demo goes on with the frames it has. Returns 1 only after a read error, and so never. */
// XBOX 0x000f5000 PC 0x004f22a0
static int PrePlay(DemoWork *demo, sfSqtAnimeDataControl *data_ctrl_)
{
    sfSqtHeader *head;
    static int load_time = 0;                   /* never read */

    if (!DemoWithoutBGM()) StreamPlay();
    if (sfSqtAnimeDataControlNeedNext(data_ctrl_)) {
        if (WaitDemoData()) {
            head = demo->sqt_anime.play_header;                 /* is there more in the file? */
            if (demo->disc_current_offset * 2048 < (head->end_frame - head->start_frame) * head->frame_data_size + head->offset_to_frames) {
                if (LoadDemoData(demo, read_buffer[demo->disc_current_buffer_num])) return 1;
            }
            demo->disc_current_buffer_num ^= 1;
            sfSqtAnimeDataControlSetData(data_ctrl_, read_buffer[demo->disc_current_buffer_num], DEMO_READ_SIZE);
            load_time = 0;
        }
    }
    return 0;
}

/* Gives back the frames that are over; the next ones move up in data_ctrl. */
// XBOX 0x000f50d0 PC 0x004f2370
static void PostPlay(sfSqtAnimeDataControl *data_ctrl_, sfSqtAnime *sqt_anime)
{
    sfSqtFrame *data_current;
    float frame_f;
    int current_frame;

    frame_f = sfSqtAnimeCurrentBaseFrame(sqt_anime);
    current_frame = ftoi(frame_f);
    data_current = sfSqtAnimeDataControlGetFrame(data_ctrl_, 0);
    while (data_current->frame_no < current_frame) {
        sfSqtAnimeDataControlDiscardCurrent(data_ctrl_);
        data_current = sfSqtAnimeDataControlGetFrame(data_ctrl_, 0);
    }
}

/* Plays one frame. Returns PLAY_DEMO_... */
// XBOX 0x000f58f0 PC 0x004f2bb0
static int PlayDemo(void)
{
    DemoWork *demo = GetDemoWork();
    int i;
    sfObj *obj[16];
    DemoCamera demo_camera;
    short next_demo_id;
    short n_chara;
    DemoChara *demo_chara;
    sfSqtFrame *frame;

    if (!PrePlay(demo, &data_ctrl)) {
        /* this was the last frame */
        if (sfSqtAnimeCurrentBaseFrame(&demo->sqt_anime) + 1.0f >= data_ctrl.header_buffer->end_frame) {
            if (DemoGetEndless()) {
                demo->demo_finish_flag = 1;
                return PLAY_DEMO_GOES_ON;
            } else if (DemoGetLoop()) {         /* the characters and the camera are kept while demowork is cleared */
                n_chara = demo->n_chara;
                for (i = 0; i < n_chara; i++) obj[i] = demo->obj[i];
                memcpy(&demo_camera, &demo->framecamera, sizeof(DemoCamera));
                next_demo_id = demo->demo_loop_next_demo_id;
                DemoDestruct();
                DemoSet(next_demo_id);
                DemoSetLoop(next_demo_id);
                demo->demo_loop_after_first = 1;

                DemoSetLightUsePlayableLight(1);
                DemoSetLoopGap(1);
                for (i = 0; i < n_chara; i++) {
                    demo_chara = DEMO_OBJ_CHARA(obj[i]);
                    DemoCharacterAddHalfDemo(&demo_chara->chara, demo_chara->chara_id);
                    demo->obj[i] = obj[i];
                }
                memcpy(&demo->framecamera, &demo_camera, sizeof(DemoCamera));
                return PLAY_DEMO_NEXT;
            } else {
                DemoDestruct();
                return PLAY_DEMO_OVER;
            }
        }

        /* the frames that have come from the disc, as many as the animation takes */
        if (sfSqtAnimeCurrentBaseFrame(&demo->sqt_anime) + 2.0f < data_ctrl.header_buffer->end_frame) {
            i = 0;
            while (1) {
                frame = sfSqtAnimeDataControlGetFrame(&data_ctrl, i);
                if (!frame) break;
                if (!sfSqtAnimeSetNextFrameData(&demo->sqt_anime, frame)) break;
                i++;
            }
        }

        sfSqtAnimeProcess(&demo->sqt_anime);
        PostPlay(&data_ctrl, &demo->sqt_anime);
    }
    return PLAY_DEMO_GOES_ON;
}

#define IS_NEAR(a, b) (sgMathAbsF((a) - (b)) < 2.0f)

/* Gives the demo's camera to the game. In five demos the PC and the Xbox version keep it from going too far to one side, or move it; the reason
   seems to be that it would look through a wall or the floor. */
// XBOX 0x000f5ad0 PC 0x004f2d90
static void DemoCameraUpdate(void)
{
    DemoCamera demo_camera;

    if (!DemoPlayFlag() || DemoGetJackCamera()) return;
    DemoCameraCurrentFrame(&demo_camera);
    sgMatrixCopy(gamew.next_camera_mtx, demo_camera.view_world);
    if (DemoPlayFlag()) demo_camera.view_angle = DemoCameraViewAngle() * (PI / 180.0f);
    if (demo_camera.view_angle > 0.0f) sfCameraSetViewAngle(demo_camera.view_angle);
    sgMatrixCopy(gamew.current_camera_mtx, gamew.next_camera_mtx);

    if (DemoWorkID() == 42) {                   /* event 44: Eileen is found */
        if (gamew.current_camera_mtx[3][2] > 285.0f) gamew.current_camera_mtx[3][2] = 285.0f;
        if (IS_NEAR(gamew.current_camera_mtx[3][0], -59.5f) && IS_NEAR(gamew.current_camera_mtx[3][1], -148.8f)
            && IS_NEAR(gamew.current_camera_mtx[3][2], 218.5f)) gamew.current_camera_mtx[3][0] = -40.0f;
        if (IS_NEAR(gamew.current_camera_mtx[3][0], -243.5f) && IS_NEAR(gamew.current_camera_mtx[3][1], -222.8f)) {
            gamew.current_camera_mtx[3][2] = 270.0f;
        }
    } else if (DemoWorkID() == 18) {            /* event 47: Henry talks to the child at the lake */
        if (gamew.current_camera_mtx[3][1] > -1.0f) gamew.current_camera_mtx[3][1] = -1.0f;
    } else if (DemoWorkID() == 28) {            /* event 57: the past home's first demo, in its form for EIL_CM_DEMO_SERIOUS */
        if (gamew.current_camera_mtx[3][2] > 1480.0f) gamew.current_camera_mtx[3][2] = 1480.0f;
    } else if (DemoWorkID() == DEMO_DOOR_TEXT) {
        if (gamew.current_camera_mtx[3][2] > 780.0f && gamew.current_camera_mtx[3][0] > 610.0f) gamew.current_camera_mtx[3][0] = 610.0f;
    } else if (DemoWorkID() == 40) {            /* event 155: the arrival in the hospital */
        if (gamew.current_camera_mtx[3][1] < -610.0f) gamew.current_camera_mtx[3][1] = -610.0f;
    }

    sfCameraSetViewWorldMatrix(gamew.current_camera_mtx);
    sfCameraUpdate();
}

/* Takes the camera of this frame from the animation. The focus always comes from there, the rest not if the event has set a camera of its own. */
// XBOX 0x000f5d30 PC 0x004f3000
static void DemoCameraExec(sfSqtCamera *sqt_camera)
{
    DemoWork *demo = GetDemoWork();
    sgMat4 vwm;
    float view_angle;
    float focus_depth;
    float focus_range;
    float focus_intensity;
    short focus_type;
    short focus_level;

    sfSqtCameraGetViewWorldMatrix(sqt_camera, vwm);
    sfSqtCameraGetParams(sqt_camera, SQT_CAMERA_VIEW_ANGLE, &view_angle);
    sfSqtCameraGetParams(sqt_camera, SQT_CAMERA_FOCUS_DEPTH, &focus_depth);
    sfSqtCameraGetParams(sqt_camera, SQT_CAMERA_FOCUS_RANGE, &focus_range);
    sfSqtCameraGetParams(sqt_camera, SQT_CAMERA_FOCUS_INTENSITY, &focus_intensity);
    sfSqtCameraGetParams_s(sqt_camera, SQT_CAMERA_S_FOCUS_TYPE, &focus_type);
    sfSqtCameraGetParams_s(sqt_camera, SQT_CAMERA_S_FOCUS_LEVEL, &focus_level);

    if (!DemoGetJackCamera()) {
        memcpy(demo->framecamera.view_world, vwm, sizeof(vwm));
        demo->framecamera.view_angle = view_angle;
    }
    demo->framecamera.focus_depth = focus_depth;
    demo->framecamera.focus_range = focus_range;
    demo->framecamera.focus_intensity = focus_intensity;
    demo->framecamera.focus_type = focus_type;
    demo->framecamera.focus_level = focus_level;
    DemoCameraUpdate();
}

// XBOX 0x000f5130 PC 0x004f23d0
float DemoCameraViewAngle(void)
{
    DemoWork *demo = GetDemoWork();
    float angle = 0.0f;
    sfSqtCameraGetParams(&demo->camera, SQT_CAMERA_VIEW_ANGLE, &angle);
    angle *= 180.0f / PI;
    return angle;
}

// XBOX 0x000f5170 PC 0x004f2400
void DemoCameraCurrentFrame(DemoCamera *camera_parameters)
{
    DemoWork *demo = GetDemoWork();
    memcpy(camera_parameters, &demo->framecamera, sizeof(DemoCamera));
}

/* Takes the lights of this frame from the animation. In the first frame they are made; what follows another demo leaves them as they are. */
// XBOX 0x000f5190 PC 0x004f2420
static void DemoLightUpdate(void)
{
    DemoWork *demo = GetDemoWork();
    sfSqtLight *sqt_light;
    sgMat4 vwm;
    sgQuatTrans qt;
    sgVec4 color;
    int kind;
    int shadow;
    float end;
    float param[6];
    int i;
    int j;
    sgLight *sglight_p;

    if (DemoGetLoop() && demo->demo_loop_after_first) return;
    for (i = 0; i < demo->n_light; i++) {
        sgVec4 v = { 0.0f, 0.0f, 1.0f, 0.0f };
        sglight_p = &demo->light[i].sg_light;
        sqt_light = &demo->light[i];

        if (sgLightGetType(sglight_p) == SG_LIGHT_NONE) {
            sgLightConstruct(sglight_p);
            sfSqtLightGetKind(sqt_light, &kind);
            if (sqt_light->id == 250) {         /* these two make things shine and do not light them */
                kind = SG_LIGHT_REFRECT_POINT;
                sgLightSetSpecularOn(sglight_p);
            } else if (sqt_light->id == 251) {
                kind = SG_LIGHT_REFRECT_DIRECTIONAL;
                sgLightSetSpecularOn(sglight_p);
            } else {
                sgLightSetSpecularOff(sglight_p);
            }
            sgLightSetType(sglight_p, kind);
        } else {
            kind = sgLightGetType(sglight_p);
        }

        sfSqtLightGetViewWorldMatrix(sqt_light, vwm);
        sgQuatTransFromMatrix(&qt, vwm);
        sgLightSetPosition(sglight_p, qt.t);
        sgQuatMulVector(v, qt.q, v);
        sgLightSetDirection(sglight_p, v);
        sfSqtLightGetColor(sqt_light, color);
        if (DemoLightIsShadowLight(sqt_light)) {        /* its fourth number is the darkness of the shadows */
            shadow = color[3] * 128.0f;
            color[3] = 1.0f;
        }
        sgLightSetColor(sglight_p, color);
        for (j = 0; j < 6; j++) sfSqtLightGetParams(sqt_light, j, &param[j]);
        end = param[SQT_LIGHT_REACH] * METER(40.0f);
        sgLightSetFalloff(sglight_p, end * 0.5f, end);
        if (kind == SG_LIGHT_SPOT) {
            sgLightSetSpreadAngle(sglight_p, param[SQT_LIGHT_SPREAD]);
            sgLightSetSpreadFalloffAngle(sglight_p, param[SQT_LIGHT_SPREAD_FALLOFF]);
        }

        if (sqt_light->light_id == -1) {
            if (sqt_light->is_shadow_light) {
                if (!shadow) shadow = SHADOW_DENSITY_DEFAULT;
                demo->shadow_density = shadow;
                sqt_light->light_id = sfLightAddForShadow(sglight_p);
            } else {
                sqt_light->light_id = sfLightAdd(sglight_p);
                if (sqt_light->is_glow_light) sfLightSetGlowValue(sqt_light->light_id, DemoGetLightEffectPow());
            }
            sfLightDistanceCheckDisable(sqt_light->light_id);
        } else {
            sfLightUpdate(sqt_light->light_id, sglight_p);
        }
    }
    sfLightReflectSceneLight();
}

// XBOX 0x000f5440 PC 0x004f26d0
sfSqtLight *DemoGetLight(int index)
{
    DemoWork *demo = GetDemoWork();
    return &demo->light[index];
}

// XBOX 0x000f5450 PC 0x004f26e0
int DemoGetNLight(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->n_light;
}

static void DemoCharacterDelete(sfObj *obj)
{
    DemoChara *demo_chara = DEMO_OBJ_CHARA(obj);
    sfCharacterDestruct(&demo_chara->chara);
    GameObjDestruct(obj);
}

/* The end of the demo, by itself or skipped. If another one follows without a gap, the characters and lights stay. Does nothing the second time. */
// XBOX 0x000f5460 PC 0x004f26f0
static void DemoDestruct(void)
{
    DemoWork *demo = GetDemoWork();
    int i;
    int demo_id = DemoWorkID();

    if (!demo->demo_destruct_flag) {
        DemoEventEnd(demo_id);
        DemoEventObjDestruct();
        if (!DemoHalfDemo() && !DemoGetLoop()) {
            for (i = 0; i < demo->n_chara; i++) DemoCharacterDelete(demo->obj[i]);
            demo->n_chara = 0;
        }
        if (!DemoHalfDemo() && !DemoGetLoop()) {
            sfLightRemoveAll();
            GameDataSetSceneLightData();
            demo->n_light = 0;
        }

        demo->framecamera.focus_type = GRADATE_NONE;
        sfFilterFocusSetType(GRADATE_NONE);
        adxDemoFileClose();

        demo->demo_set_page = 0;
        GameGuiBeltDispOff();
        demo->demo_play_flag = 0;
        demo->without_debugfont_flag = 0;
        DemoSetMessageAlphaDefault();
        MessageClear();
        if (!DemoWithoutBGM()) DemoStopSound();
        demo->demo_destruct_flag = 1;
        waitScreenAllow();
        sfFrameSetFlag(0);
    }
}

/* For an event that breaks off a half demo. */
// XBOX 0x000f5580 PC 0x004f2800
void DemoDestroy(void) { DemoDestruct(); }

// XBOX 0x000f5590 PC 0x004f2810
static void DemoSetTime(void)
{
    DemoWork *demo = GetDemoWork();
    demo->old_time = demo->current_time;
    demo->current_time = sfSqtAnimeCurrentBaseFrame(&demo->sqt_anime) - data_ctrl.header_buffer->start_frame;
}

// XBOX 0x000f55d0 PC 0x004f2850
float DemoGetCurrentTime(void)
{
    DemoWork *demo = GetDemoWork();
    float current_frame;
    if (!DemoPlayFlag()) return 0.0f;
    current_frame = sfSqtAnimeCurrentBaseFrame(&demo->sqt_anime) - data_ctrl.header_buffer->start_frame;
    return current_frame;
}

// XBOX 0x000f5610 PC 0x004f2890
float DemoGetOldTime(void)
{
    DemoWork *demo = GetDemoWork();
    return demo->old_time;
}

// XBOX 0x000f5620 PC 0x004f28a0
float DemoGetDemoLength(void) { return (float)data_ctrl.header_buffer->end_frame - (float)data_ctrl.header_buffer->start_frame; }

/* Plays one frame of the demo set with DemoSet. Returns 1 when it is over. */
// XBOX 0x000f5e10 PC 0x004f30d0
int DemoMain(void)
{
    int demo_id;
    char path_name[100];
    char file_name[32];
    DemoWork *demo = GetDemoWork();
    int num;
    int playdemo;

    demo_id = DemoWorkID();
    if (demo_id == 0) return 1;

    /* dark until it begins */
    if (demo->demostep < DEMO_STEP_PLAY && !DemoHalfDemo() && !demo->demo_loop_after_first) sfFilterAutoFadeSetCurrent(FADE_MAX);
    gamew.game_in_action = 1;                   /* the play time goes on */

    switch (demo->demostep) {
    case DEMO_STEP_OPEN:
        strcpy(path_name, sfFilePathDemo());
        DemoGetFileName(demo_id, file_name);
        strcat(path_name, file_name);
        strcat(path_name, ".sh4");

        demo->demo_set_page = 1;
        adxDemoFileOpen(DemoGetFileNumber(demo_id), path_name);
        num = DemoGetADXNumber(demo_id);
        if (num) StreamReady(num, SD_TRACK_AUTO);
        else DemoSetWithoutBGM(1);

        DemoInit();
        if (LoadDemoData(demo, read_buffer[0])) break;
        demo->demostep++;
        break;
    case DEMO_STEP_READ:
        if (!DemoHalfDemo()) waitScreenForbid();
        if (!adxDemoFileAllReadEnd()) break;
        if (!StreamReadyOK() && !DemoWithoutBGM()) break;
        if (LoadDemoData(demo, read_buffer[1])) break;
        sfSqtAnimeDataControlConstruct(&data_ctrl);
        sfSqtAnimeDataControlSetData(&data_ctrl, read_buffer[0], DEMO_READ_SIZE);
        demo->demostep++;
        break;
    case DEMO_STEP_START:
        demo->sqt_anime_data = data_ctrl.header_buffer;
        DemoCharacterAdd(demo);
        sfSqtAnimeSetData(&demo->sqt_anime, sfSqtAnimeDataControlGetHeader(&data_ctrl));
        if (!DemoWithoutBGM()) StreamPlay();
        demo->demostep++;
        break;
    case DEMO_STEP_PLAY:
        DemoPlayFlagSet(1);

        /* over: the game's own fog, near clipping and view angle come back */
        if (!DemoGetDuringEndless()) {
            playdemo = PlayDemo();
            if (playdemo == PLAY_DEMO_OVER) {
                if (DemoHalfDemo()) return 1;
                if (!DemoLightUsePlayableLight()) DemoReturnFogParam();
                DemoReturnClip();
                DemoReturnAngle();
                demo->demostep++;
                return 0;
            } else if (playdemo == PLAY_DEMO_NEXT) {
                return 0;
            }
        }

        DemoSetTime();
        if (!DemoHalfDemo()) {
            DemoLightUpdate();
            DemoCameraExec(&demo->camera);
        }
        DemoEventExec(demo_id);
        DemoMessage(demo_id);

        DemoFadeMain();
        if (DemoHalfDemo() && !DemoWithoutBGM()) StreamSetVolume(DemoGetSoundVolume());
        DemoSoundFadeMain();
        DemoMessageFadeMain();

        if (!DemoHalfDemo()) {
            if (DemoSkipMain()) {
                DemoSetLoop(0);
                DemoDestruct();
                if (!DemoLightUsePlayableLight()) DemoReturnFogParam();
                DemoReturnClip();
                DemoReturnAngle();
                demo->demo_cancel_flag = 1;
                demo->demostep++;
                return 0;
            }
        }
        break;
    case DEMO_STEP_WAIT_SOUND:
        if (StreamIsPerfectPlayEnd(DemoGetADXNumber(demo_id))) return 1;
        break;
    }
    return 0;
}

/* Sets the filter that blurs what the camera is not focused on. */
// XBOX 0x000f5640 PC 0x004f28c0
void DemoDraw(void)
{
    DemoCamera demo_camera;

    DemoCameraCurrentFrame(&demo_camera);
    if (DemoPlayFlag()) {
        sgDmaDrawPathWait();
        sfFrameSetFlag(1);
        if (demo_camera.focus_type >= GRADATE_NEAR && demo_camera.focus_type <= GRADATE_BOTH && demo_camera.focus_level >= 1
            && demo_camera.focus_level <= 2) {
            sfFilterFocusSetType(demo_camera.focus_type);
            sfFilterFocusSetLevel(demo_camera.focus_level);
            sfFilterFocusSetFocusRange(demo_camera.focus_range);
            sfFilterFocusSetDepth(demo_camera.focus_depth);

            if (demo_camera.focus_intensity == 0.0f) demo_camera.focus_intensity = 1.0f;
            sfFilterFocusSetIntensity(demo_camera.focus_intensity);
        } else {
            sfFilterFocusSetType(GRADATE_NONE);
        }
    }
}

/* What the demo's event draws over the finished picture. */
// XBOX 0x000f5700 PC 0x004f2980
void DemoDrawAfter(void)
{
    int demo_id;

    demo_id = DemoWorkID();
    if (DemoPlayFlag() || DemoGetLoop()) DemoEventDraw(demo_id);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
