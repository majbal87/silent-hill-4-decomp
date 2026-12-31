/* sh4/game/event/3ldk0/ev_3ldk0_peeproom.c: what Henry sees through the hole in the wall between his living room and Eileen's room.

   Built like ev_3ldk0_peepdoor.c. The first time is event 13, ev_3ldk0_rl00_013. From then on it is ev_peeproom: get_demo_info chooses what is to be
   seen, and ev_peeproom_event_set gives the event the functions for it: ev_peeproom_exec and its neighbors play a demo in her room,
   ev_peeproom_room_exec and its neighbors show the room without her, and ev_peeproom_room_is_eileen_dead_exec is event 43. The choice goes in this
   order:
   - the scenes of the story, as soon as their flags allow them (demo_event_tbl);
   - the empty room, after event 2280 of the apartment world, or if she was in the hallway less than five minutes ago;
   - what Eileen does by herself (ev_3ldk0_peep.c), which can also be nothing: the empty room.

   While he looks a demo can go over into another (decide_next_demo_at_changable_undress). */
#include "ev_3ldk0.h"
#include "sg_dma.h"
#include "pc_misc.h"            /* waitScreenAllow */

/* what is to be seen: the numbers of the demos (PeeproomDemo.demo_num). Those that ev_3ldk0_peep.c chooses are in its eil_demo_info */
#define PEEPROOM_EMPTY       0
#define PEEPROOM_AFTER_BUILDING 46              /* Eileen, once after the building world */
#define PEEPROOM_FIRST       101                /* event 13: she looks for her broom */
#define PEEPROOM_SUPER       107                /* EIL_DEMO_WITH_SUPER: the superintendent; she is not in this demo */
#define PEEPROOM_2023        125                /* Eileen; these are named after the numbers in the functions' names */
#define PEEPROOM_2024        126
#define PEEPROOM_2205        129
#define PEEPROOM_2205_NEXT   130
#define PEEPROOM_EVENT_43    999                /* no demo: the empty room, and policemen who talk */

/* files: the characters of the demos are DEMO_FILE_... in gamemain.h, and ... */
#define EILEEN_DRESS_FILE FILE_EISK             /* Eileen after Henry has come back from the building world ("DRESSUP") */
/* ... her room at each time of day: file 0 of the archive is the model, 1 the texture, 2 the fog (not used here), 3 the shadow */
#define ROOM_FILE_DAYTIME FILE_RL05A
#define ROOM_FILE_EVENING FILE_RL05B
#define ROOM_FILE_NIGHT   FILE_RL05C

#define SD_EMPTY_ROOM 0x4e83                    /* streams: heard with the empty room (what it is, is not known) ... */
#define SD_EVENT_43   0x4e84                    /* ... and the policemen */
#define PEEP_VIEW_ANGLE RAD(60.0f)
#define DEMO_HOLE_FOUND 55                      /* event 13, in the living room, with Henry */
#define MES_EILEEN_OKAY 276                     /* "It looks like Eileen is okay.", in MES_PACK_3LDK */
#define MES_EILEEN_GONE 277                     /* "I can't see her... I wonder if something happened to Eileen..." */
#define PEEP_NEAR_Z 5.0f                        /* 2.5 cm: things right behind the hole are seen too */

/* event 43: the policemen wonder about the attack on Eileen and about Walter Sullivan */
static _SubtitleMessageData Msg3ldk0_043[] = {
    { MES_PACK_3LDK, 108, 2.5f }, { MES_PACK_3LDK, 109, 2.0f }, { MES_PACK_3LDK, 110, 3.2f }, { MES_PACK_3LDK, 111, 4.0f },
    { MES_PACK_3LDK, 112, 7.0f }, { MES_PACK_3LDK, 113, 5.0f }, { MES_PACK_3LDK, 114, 2.8f }, { MES_PACK_3LDK, 115, 3.5f },
    { MES_PACK_3LDK, 116, 6.5f }, { MES_PACK_3LDK, 117, 3.2f }, { MES_PACK_3LDK, 118, 5.0f }, { MES_PACK_3LDK, 119, 2.5f },
    { MES_PACK_3LDK, 120, 3.5f }, { MES_PACK_3LDK, 121, 7.0f }, { -2, -1 }
};
static float camera_near_z;                     /* the game's own, to put it back afterwards */
static short demo_end_flag;                     /* only set to 0, so what asks for it in ev_peeproom_draw is never done */
static char mes_care_about_eileen = 0;          /* 1: he has looked for three seconds: his thought may be shown */

typedef struct {                                /* As PeepdoorWork in ev_3ldk0_peepdoor.c */
    int demo_num;                               /* 00 PEEPROOM_... or one of ev_3ldk0_peep.c */
    int flag;                                   /* 04 the event flag that is set when it has been seen; 0: none */
    unsigned int *file_tbl;                     /* 08 */
    unsigned int timer;                         /* 0c frames */
    sgEMModel em_model;                         /* 10 the room */
    unsigned char is_cancel_ok;                 /* 24 1: KEY_CANCEL ends a demo. What skips any demo ends it with 0 too (DemoSkipMain) */
} PeeproomWork;                                 /* 0x28 bytes; sfObj.work_pt0. XBOX: without the PC's field addr_check (see PeepdoorWork) */

typedef struct { sfObj *o; } PeeproomShadow;    /* sfObj.work_pt1: an object whose character only throws the room's shadow */

/* Does Henry worry about Eileen? He does from the first demo of the apartment world until event 2280 there. */
static int is_care_about_eileen(void)
{
    if (EVENT_FLAG_CHECK(EVENT_IE_FIRST_DEMO_OVER) && !EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER)) return 1;
    return 0;
}

/* Sets the fog of a demo; for PEEPROOM_EMPTY, the room without a demo, that of the first, which GetDemoParam does not know either: the default. */
// XBOX 0x000db450 PC 0x004d8390
static void ev_peeproom_fog_set(int demo_id)
{
    DemoParam param;
    unsigned char col[4];

    param = GetDemoParam(demo_id);
    if (demo_id == PEEPROOM_EMPTY) param = GetDemoParam(PEEPROOM_FIRST);
    col[0] = param.color_r;
    col[1] = param.color_g;
    col[2] = param.color_b;
    sfSceneSetFogEnable(1);
    sfSceneSetFogColor(col);
    sfSceneSetFogPower((float)param.near_, param.near_value, (float)param.far_, param.far_value);
    sfSysEnvSetClearColor(col);
}

/* The camera stands at the hole, and the player can turn it a little (peeproom_get_camera_vwm). For the room without a demo ... */
static void force_camera_set(void)
{
    sgMat4 vwm;

    peeproom_get_camera_vwm(vwm);
    sfCameraSetViewWorldMatrix(vwm);
    sfCameraSetViewAngle(PEEP_VIEW_ANGLE);
    sfCameraSetNearZ(PEEP_NEAR_Z);
}

/* ... and for a demo, instead of the demo's own camera. */
static void force_demo_camera_set(void)
{
    sgMat4 vwm;

    peeproom_get_camera_vwm(vwm);
    DemoSetJackCamera(1);
    DemoSetJackCameraParam(vwm, PEEP_VIEW_ANGLE);
    sfCameraSetNearZ(PEEP_NEAR_Z);
}

/* ---------------------------------------------------------------- the room without a demo */

#define LOOK_STEP_BEGIN 0                       /* sfObj.step, also of ev_peeproom_exec */
#define LOOK_STEP_LOOK  1
#define LOOK_STEP_DARK  2                       /* not of ev_peeproom_exec */
#define LOOK_STEP_DARK_DEMO 100                 /* the same there */

// XBOX 0x000db510 PC 0x004d8450
static int ev_peeproom_room_exec(sfObj *obj)
{
    int rtv = 0;
    unsigned int mdl_id;
    unsigned int tex_id;
    unsigned int shd_id;
    PeeproomWork *info = 0;
    PeeproomShadow *kobj;
    sfCharacter *chara;

    if (obj->work_pt0) info = (PeeproomWork *)obj->work_pt0;
    if (obj->step != LOOK_STEP_BEGIN) force_camera_set();

    switch (GameGet3LDKTime()) {                /* her room as it is at this time of day */
    case GAME_3LDK_TIME_DAYTIME:
        mdl_id = ROOM_FILE_DAYTIME;
        tex_id = ROOM_FILE_DAYTIME + 0x10000;
        shd_id = ROOM_FILE_DAYTIME + 0x30000;
        break;
    case GAME_3LDK_TIME_EVENING:
        mdl_id = ROOM_FILE_EVENING;
        tex_id = ROOM_FILE_EVENING + 0x10000;
        shd_id = ROOM_FILE_EVENING + 0x30000;
        break;
    case GAME_3LDK_TIME_NIGHT:
        mdl_id = ROOM_FILE_NIGHT;
        tex_id = ROOM_FILE_NIGHT + 0x10000;
        shd_id = ROOM_FILE_NIGHT + 0x30000;
        break;
    }

    switch (obj->step) {
    case LOOK_STEP_BEGIN:                       /* her room instead of Henry's; the picture gets clear in a second */
        GameGuiDispOff();
        sfObjSetThread(obj, GAME_THREAD_ALWAYS);
        GameCommonMapDrawOff();
        sfPadActuatorStopAll();                 /* XBOX: not in the PC program */
        camera_near_z = sfCameraNearZ();
        if (info) {
            sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(mdl_id));
            sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(tex_id));
            sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
        }
        kobj = (PeeproomShadow *)obj->work_pt1;
        if (kobj) {
            chara = (sfCharacter *)kobj->o->work_pt0;
            if (chara) {
                sfCharacterSetShadowModel(chara, sfFileArcGetAddress(shd_id));
                GameObjConstruct(kobj->o, GAME_OBJ_TYPE_NONE);
                GameObjEntryCharacter(kobj->o, chara);
            }
        }

        ev_peeproom_fog_set(PEEPROOM_EMPTY);
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        gamew.now_peeping = 1;
        sfSdCallEx(SD_EMPTY_ROOM, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
        obj->step++;
        break;

    case LOOK_STEP_LOOK:                        /* until the player has seen enough */
        if (info) {
            if (info->timer++ == sfSysEnvFPS() * 3) mes_care_about_eileen = 1;
        }
        if (GamePadChkTrg(0, KEY_DEMOSKIP) || GamePadChkTrg(0, KEY_CANCEL)) {
            mes_care_about_eileen = 0;
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;

    case LOOK_STEP_DARK:                        /* dark again */
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

/* also for event 43 */
// XBOX 0x000db750 PC 0x004d86a0
static int ev_peeproom_room_draw(sfObj *obj)
{
    PeeproomWork *info = (PeeproomWork *)obj->work_pt0;

    if (info) {
        sgDmaDrawPathWait();
        sgEMRenderDraw(&info->em_model);
        sgDmaDrawPathWait();
        if (is_care_about_eileen()) {
            if (mes_care_about_eileen) {
                if (sfFilterAutoFadeCheckFadeNone() == 1) MessageSubtitlesPut(MES_PACK_3LDK, MES_EILEEN_GONE);
            } else {
                MessageClear();
            }
        }
    }
    GamePeep(PEEP_WALL);
    return 1;
}

/* also for event 43 */
// XBOX 0x000db7d0 PC 0x004d8720
static int ev_peeproom_room_end(sfObj *obj)
{
    PeeproomShadow *kobj;

    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfCameraSetNearZ(camera_near_z);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    sfFilterAutoFadeSetCurrent(0x80);
    GameDataSetFogData();
    sfSdStop(SD_EMPTY_ROOM, SD_FADE_0_5_SEC2);

    kobj = (PeeproomShadow *)obj->work_pt1;
    if (kobj) {
        if (kobj->o->work_pt0) sfCharacterDestruct((sfCharacter *)kobj->o->work_pt0);
        GameObjDestruct(kobj->o);
    }
    sfSdPause(SD_PAUSE_END);
    mes_care_about_eileen = 0;
    return 1;
}

#define POLICE_STEP_BEGIN 0
#define POLICE_STEP_TALK  1
#define POLICE_STEP_QUIET 2
#define POLICE_STEP_DARK  3

/* Event 43, after the apartment world (the name asks whether Eileen is dead): while Henry looks into the empty room, policemen are heard, with
   subtitles. Only KEY_DEMOSKIP ends it while they talk; after a minute what ends the other looks does it too. */
// XBOX 0x000db860 PC 0x004d87d0
static int ev_peeproom_room_is_eileen_dead_exec(sfObj *obj)
{
    int rtv = 0;
    unsigned int mdl_id;
    unsigned int tex_id;
    unsigned int shd_id;
    PeeproomWork *info;
    PeeproomShadow *kobj;
    sfCharacter *chara;

    if (obj->step != POLICE_STEP_BEGIN) force_camera_set();

    switch (GameGet3LDKTime()) {                /* her room as it is at this time of day */
    case GAME_3LDK_TIME_DAYTIME:
        mdl_id = ROOM_FILE_DAYTIME;
        tex_id = ROOM_FILE_DAYTIME + 0x10000;
        shd_id = ROOM_FILE_DAYTIME + 0x30000;
        break;
    case GAME_3LDK_TIME_EVENING:
        mdl_id = ROOM_FILE_EVENING;
        tex_id = ROOM_FILE_EVENING + 0x10000;
        shd_id = ROOM_FILE_EVENING + 0x30000;
        break;
    case GAME_3LDK_TIME_NIGHT:
        mdl_id = ROOM_FILE_NIGHT;
        tex_id = ROOM_FILE_NIGHT + 0x10000;
        shd_id = ROOM_FILE_NIGHT + 0x30000;
        break;
    }

    switch (obj->step) {
    case POLICE_STEP_BEGIN:                     /* her room instead of Henry's; the picture gets clear in a second */
        GameGuiDispOff();
        sfObjSetThread(obj, GAME_THREAD_ALWAYS);
        GameCommonMapDrawOff();
        sfPadActuatorStopAll();                 /* XBOX: not in the PC program */
        camera_near_z = sfCameraNearZ();
        info = (PeeproomWork *)obj->work_pt0;
        if (info) {
            sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(mdl_id));
            sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(tex_id));
            sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
            info->timer = 0;
        }
        kobj = (PeeproomShadow *)obj->work_pt1;
        if (kobj) {
            chara = (sfCharacter *)kobj->o->work_pt0;
            if (chara) {
                sfCharacterSetShadowModel(chara, sfFileArcGetAddress(shd_id));
                GameObjConstruct(kobj->o, GAME_OBJ_TYPE_NONE);
                GameObjEntryCharacter(kobj->o, chara);
            }
        }

        ev_peeproom_fog_set(PEEPROOM_EMPTY);
        sfFilterAutoFadeSetTarget(0, 0x80 / sfSysEnvFPS());
        sfSdCallEx(SD_EVENT_43, SD_TRACK_AUTO, 1.0f, 0, SD_VOL_FIXED, SD_STOP_NEVER);
        PlayableSubtitleHandlerInit();
        PlayableSubtitleMessageDataInit(Msg3ldk0_043);
        gamew.now_peeping = 1;
        obj->step++;
        break;

    case POLICE_STEP_TALK:                      /* they talk, for a minute */
        PlayableSubtitleCall();
        if (GamePadChkTrg(0, KEY_DEMOSKIP)) {
            PlayableSubtitleEnd();
            sfSdStop(SD_EVENT_43, SD_FADE_0_5_SEC);
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step = POLICE_STEP_DARK;
        }

        info = (PeeproomWork *)obj->work_pt0;
        if (info && info->timer++ > sfSysEnvFPS() * 60) {
            PlayableSubtitleEnd();
            info->timer = 0;
            obj->step++;
        }
        break;

    case POLICE_STEP_QUIET:                     /* until the player has seen enough */
        if (GamePadChkTrg(0, KEY_DEMOSKIP) || GamePadChkTrg(0, KEY_CANCEL)) {
            sfFilterAutoFadeSetTarget(0x80, 0x80 / sfSysEnvFPS());
            obj->step++;
        }
        break;

    case POLICE_STEP_DARK:                      /* dark again */
        if (sfFilterAutoFadeCheckEnd()) {
            sfSdStop(SD_EVENT_43, SD_FADE_0_5_SEC);
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

static unsigned int ev_peeproom_room_file[] = { ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };

/* ---------------------------------------------------------------- event 13: the first time */

/* DEMO_HOLE_FOUND plays in the living room, with Henry; then he sees Eileen in her room. */

#define FIRST_STEP_BEGIN   0
#define FIRST_STEP_ROOM    1
#define FIRST_STEP_EILEENS 2
#define FIRST_STEP_DARK    3

// XBOX 0x000dbb40 PC 0x004d8ac0
static int ev_3ldk0_rl00_013_init(sfObj *obj)
{
    _EventInst *evinst;
    PeeproomWork *info;
    PeeproomShadow *kobj;

    evinst = EventObjEventinst(obj);
    info = (PeeproomWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PeeproomWork)));
    if (info) sgEMModelConstruct(&info->em_model);

    kobj = (PeeproomShadow *)(obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(PeeproomShadow)));
    if (kobj) {
        kobj->o = sfObjAllocate();
        if (kobj->o) {
            sfObjConstruct(kobj->o, sfObjFuncDummy);
            kobj->o->work_pt0 = sfObjWorkAllocateAlign16(kobj->o, sizeof(sfCharacter));
            if (kobj->o->work_pt0) sfCharacterConstruct((sfCharacter *)kobj->o->work_pt0, 0, 0);
        }
    }

    EventInstSetFadeflag(evinst, 1);
    EventInstSetPlayerStop(evinst, 1);
    DemoSet(DEMO_HOLE_FOUND);
    SetDemoDefViewAngle();
    demo_end_flag = 0;
    miscItemmenuHandleLock();
    ev_radio_end_reserved();
    sfSdPause(SD_PAUSE_NO_VOICES);                               /* the sounds of the flat are turned down */
    return 1;
}

// XBOX 0x000dbc10 PC 0x004d8ba0
static int ev_3ldk0_rl00_013_exec(sfObj *obj)
{
    int rtv;
    PeeproomWork *info;
    PeeproomShadow *kobj;
    sfCharacter *chara;

    EventObjEventinst(obj);
    rtv = 0;
    if (obj->step >= FIRST_STEP_EILEENS) force_demo_camera_set();
    switch (obj->step) {
    case FIRST_STEP_BEGIN:
        GameGuiDispOff();
        DemoModeEnter();
        gamew.now_peeping = 1;
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        obj->step++;
        break;

    case FIRST_STEP_ROOM:                       /* the living room; then it gets dark and her room takes its place */
        if (DemoMain()) {
            DemoSet(PEEPROOM_FIRST);
            GameCommonMapDrawOff();
            sfPadActuatorStopAll();                 /* XBOX: not in the PC program */
            info = (PeeproomWork *)obj->work_pt0;
            if (info) {
                sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(ROOM_FILE_DAYTIME));
                sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(ROOM_FILE_DAYTIME + 0x10000));
                sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
            }
            kobj = (PeeproomShadow *)obj->work_pt1;
            if (kobj) {
                chara = (sfCharacter *)kobj->o->work_pt0;
                if (chara) {
                    sfCharacterSetShadowModel(chara, sfFileArcGetAddress(ROOM_FILE_DAYTIME + 0x30000));
                    GameObjConstruct(kobj->o, GAME_OBJ_TYPE_NONE);
                    sfObjSetThread(kobj->o, GAME_THREAD_DEMO);
                    GameObjEntryCharacter(kobj->o, chara);
                }
            }

            sfFilterAutoFadeSetCurrent(0x80);
            camera_near_z = sfCameraNearZ();
            obj->step++;
        }
        waitScreenAllow();                      /* XBOX: not in the PC program */
        DemoAutoFade();
        break;

    case FIRST_STEP_EILEENS:                    /* her room */
        if (DemoMain()) {
            ev_peeproom_fog_set(PEEPROOM_FIRST);
            obj->step++;
        }
        waitScreenAllow();                      /* XBOX: not in the PC program */
        DemoAutoFade();
        break;

    case FIRST_STEP_DARK:
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    return rtv;
}

// XBOX 0x000dbdd0 PC 0x004d8d70
static int ev_3ldk0_rl00_013_draw(sfObj *obj)
{
    if (obj->step >= FIRST_STEP_EILEENS) sgEMRenderDraw(&((PeeproomWork *)obj->work_pt0)->em_model);
    return 1;
}

// XBOX 0x000dbe00 PC 0x004d8da0
static int ev_3ldk0_rl00_013_end(sfObj *obj)
{
    PeeproomShadow *kobj;

    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfCameraSetNearZ(camera_near_z);
    kobj = (PeeproomShadow *)obj->work_pt1;
    if (kobj) {
        if (kobj->o->work_pt0) sfCharacterDestruct((sfCharacter *)kobj->o->work_pt0);
        GameObjDestruct(kobj->o);
    }
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    GameDataSetFogData();
    sfSdPause(SD_PAUSE_END);
    return 1;
}

/* FILE_DI56: thing 501, which Eileen also has when she sweeps the hallway */
static unsigned int ev_3ldk0_rl00_013_file[] = { DEMO_FILE_HENRY, DEMO_FILE_EILEEN, FILE_DI56, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };
_EventDriver ev_3ldk0_rl00_013 = {
    13, ev_demo_trgchk, ev_3ldk0_rl00_013_init, ev_3ldk0_rl00_013_exec, ev_3ldk0_rl00_013_draw, ev_3ldk0_rl00_013_end, ev_3ldk0_rl00_013_file
};

/* ---------------------------------------------------------------- the later times: what is there to be seen? */

/* The room is always listed for the daytime (see ev_peeproom_event_set). FILE_DI901 to FILE_DI904 are the things 520 to 523,
   which Eileen has in the demos 115 and 117 to 119. */
static unsigned int eileen_file_129[] = { DEMO_FILE_EILEEN, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };
static unsigned int eileen_file_117[] = { EILEEN_DRESS_FILE, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };
static unsigned int room_file[] = { ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };
static unsigned int undressed_eileen_file[] = {
    DEMO_FILE_EILEEN, FILE_DI903, FILE_DI904, FILE_DI902, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END
};
static unsigned int dressed_eileen_file[] = { EILEEN_DRESS_FILE, FILE_DI901, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };
static unsigned int eileen_file_107[] = { DEMO_FILE_SUPER, ROOM_FILE_DAYTIME, PEEP_TEX_WALL, EVENT_FILE_END };

/* The conditions for demo_event_tbl. This one is never true, though event 2205 has its flags in event_flag_table_3ldk_wrap.c. */
static int ev_check_2205(void) { return 0; }

/* once, after Henry has come back from the building world and before he has been in the apartment world */
// XBOX 0x000dbe80 PC 0x004d8e40
static int ev_check_117(void)
{
    if (EVENT_FLAG_CHECK(EVENT_PEEPROOM_AFTER_BUILDING_SEEN)) return 0;
    return EventFlagCheckMayBegin(117) == 1;
}

/* once, after Henry has woken up from the subway (event 18) and before he goes to the forest */
// XBOX 0x000dbea0 PC 0x004d8e60
static int ev_check_2024(void)
{
    if (!EVENT_FLAG_CHECK(EVENT_PEEPROOM_2024_SEEN) && EVENT_FLAG_CHECK(EVENT_WOKE_AFTER_SUBWAY)
        && !EVENT_FLAG_CHECK(EVENT_FOREST_HOLE_ASKED)) return 1;
    return 0;
}

/* Never true: event 115 would set 1550, and there is no such event. It was to be once, before he goes to the apartment world. */
// XBOX 0x000dbec0 PC 0x004d8e80
static int ev_check_2023(void)
{
    if (!EVENT_FLAG_CHECK(EVENT_PEEPROOM_2023_SEEN) && EVENT_FLAG_CHECK(1550) && !EVENT_FLAG_CHECK(EVENT_APARTMENTS_HOLE_ASKED)) return 1;
    return 0;
}

/* Event 43: once, after event 146 (Henry has looked out of the window), as long as the hospital still has its WHEELs. */
// XBOX 0x000dbef0 PC 0x004d8eb0
static int ev_check_043(void)
{
    if (!EVENT_FLAG_CHECK(EVENT_WHEELS_GONE)) return EventFlagCheckMayBegin(43);
    return 0;
}

/* Is Eileen gone for good? After event 43 or the first demo of the hospital. */
// XBOX 0x000dbf10 PC 0x004d8ed0
static int ev_check_only_room(void)
{
    if (EVENT_FLAG_CHECK(EVENT_PEEPROOM_43_SEEN) || EVENT_FLAG_CHECK(EVENT_HS_FIRST_DEMO_OVER)) return 1;
    return 0;
}

typedef struct {
    int demo_num;                               /* 00 these four: as in PeeproomWork */
    int (*chk_func)(void);                      /* 04 is it to be seen now? */
    int flag;                                   /* 08 */
    unsigned int *file_tbl;                     /* 0c */
    void (*func)(void);                         /* 10 called when it has been chosen; 0 everywhere */
    unsigned char is_cancel_ok;                 /* 14 */
} PeeproomDemo;                                 /* 0x18 bytes */
static const PeeproomDemo demo_event_tbl[] = {
    { PEEPROOM_2205, ev_check_2205, EVENT_PEEPROOM_2205_SEEN, eileen_file_129, 0, 1 },
    { PEEPROOM_AFTER_BUILDING, ev_check_117, EVENT_PEEPROOM_AFTER_BUILDING_SEEN, eileen_file_117, 0, 1 },
    { PEEPROOM_2024, ev_check_2024, EVENT_PEEPROOM_2024_SEEN, undressed_eileen_file, 0, 1 },
    { PEEPROOM_2023, ev_check_2023, EVENT_PEEPROOM_2023_SEEN, dressed_eileen_file, 0, 1 },
    { PEEPROOM_EVENT_43, ev_check_043, EVENT_PEEPROOM_43_SEEN, room_file, 0, 0 },
    { PEEPROOM_EMPTY, ev_check_only_room, 0, room_file, 0, 1 }
};

/* Chooses what is to be seen. */
// XBOX 0x000dbf30 PC 0x004d8ef0
static const PeeproomDemo *get_demo_info(void)
{
    static const PeeproomDemo default_demo = { PEEPROOM_EMPTY, 0, 0, ev_peeproom_room_file, 0, 1 };
    static PeeproomDemo demo = { PEEPROOM_EMPTY, 0, 0, room_file, 0, 1 };
    const PeeproomDemo *param;
    int i;
    int eileen_demo_num;
    unsigned __int64 interval;
    int minute;

    /* the scenes of the story: the first that is allowed */
    param = demo_event_tbl;
    for (i = 0; i < sizeof(demo_event_tbl) / sizeof(demo_event_tbl[0]); param++, i++) {
        if (param->chk_func && param->chk_func()) {
            if (param->func) param->func();
            return param;
        }
    }

    /* After event 2280 of the apartment world she is not seen any more; nor within five minutes after she was in the hallway. */
    if (EVENT_FLAG_CHECK(EVENT_DOOR20_SOUND_OVER)) return &default_demo;
    switch (gamew.pre_door_demo_no) {
    case PEEPDOOR_EILEEN_SWEEPS:
    case PEEPDOOR_EILEEN_RICHARD:
    case PEEPDOOR_SUPER_EILEEN:
    case PEEPDOOR_EILEEN:
        interval = PlayTimeSince(gamew.pre_door_timer);
        minute = sfSysEnvFPS() * 300;
        if (interval < minute) return &default_demo;
        break;
    }

    /* what she does by herself, with the files for it */
    eileen_demo_num = ev_peep_next_demo_decide();
    switch (EileenDemoDemoNoToDemoType(eileen_demo_num)) {
    case EIL_DEMO_TYPE_CHANGABLE_UNDRESS:
    case EIL_DEMO_TYPE_SINGLE_UNDRESS:
        demo.demo_num = eileen_demo_num;
        demo.file_tbl = undressed_eileen_file;
        demo.is_cancel_ok = 1;
        if (eileen_demo_num == PEEPROOM_SUPER) demo.file_tbl = eileen_file_107;
        break;
    case EIL_DEMO_TYPE_SINGLE_DRESSUP:
        demo.demo_num = eileen_demo_num;
        demo.file_tbl = dressed_eileen_file;
        demo.is_cancel_ok = 1;
        break;
    default:
        demo = default_demo;
        break;
    }
    return &demo;
}

static int ev_peeproom_exec(sfObj *obj);
static int ev_peeproom_draw(sfObj *obj);
static int ev_peeproom_end(sfObj *obj);

/* Gives the event the files and functions for what was chosen. In the list of files her room at this time of day takes the place of the one in the
   daytime. The flag of event 43 is set here, that of a demo in ev_peeproom_end. */
// XBOX 0x000dc580 PC 0x004d9520
static void ev_peeproom_event_set(sfObj *obj, PeeproomWork *src)
{
    int i;
    _EventInst *dst;
    unsigned int tmp;
    static unsigned int ev_file[16];

    if (obj) {
        dst = EventObjEventinst(obj);
        for (i = 0; i < 16; i++) {
            tmp = src->file_tbl[i];
            if (tmp == ROOM_FILE_DAYTIME) {
                switch (GameGet3LDKTime()) {
                case GAME_3LDK_TIME_DAYTIME: tmp = ROOM_FILE_DAYTIME; break;
                case GAME_3LDK_TIME_EVENING: tmp = ROOM_FILE_EVENING; break;
                case GAME_3LDK_TIME_NIGHT: tmp = ROOM_FILE_NIGHT; break;
                }
            }
            ev_file[i] = tmp;
            if (tmp == EVENT_FILE_END) break;
        }
        EventInstSetFileList(dst, ev_file);

        if (src->demo_num == PEEPROOM_EMPTY) {
            EventInstSetSubtitleDisable(dst, 1);
            EventInstSetExecFunc(dst, ev_peeproom_room_exec);
            EventInstSetDrawFunc(dst, ev_peeproom_room_draw);
            EventInstSetEndFunc(dst, ev_peeproom_room_end);
        } else if (src->demo_num == PEEPROOM_EVENT_43) {
            EventInstSetExecFunc(dst, ev_peeproom_room_is_eileen_dead_exec);
            EventInstSetDrawFunc(dst, ev_peeproom_room_draw);
            EventInstSetEndFunc(dst, ev_peeproom_room_end);
            EVENT_FLAG_ON(src->flag);
        } else {
            EventInstSetExecFunc(dst, ev_peeproom_exec);
            EventInstSetDrawFunc(dst, ev_peeproom_draw);
            EventInstSetEndFunc(dst, ev_peeproom_end);
        }
    }
}

/* Sets the demo and what follows it. Those that ev_3ldk0_peep.c calls "single" begin again and again until the player looks away. For a "changable" one
   that is a loop the next is already chosen here; if that is "nobody", 0, none follows, and the look ends by itself when the demo is over. The
   others ("is_loop" 0) stay on their last frame. */
// XBOX 0x000dc0d0 PC 0x004d9060
static void demo_setting(PeeproomWork *info)
{
    int demo_type;
    int index;

    demo_type = EileenDemoDemoNoToDemoType(info->demo_num);
    DemoSet(info->demo_num);
    switch (demo_type) {
    case EIL_DEMO_TYPE_CHANGABLE_UNDRESS:
        if (ev_peep_is_loop_demo(info->demo_num)) {
            DemoSetLoop(info->demo_num);
            index = EileenDemoGetNextDemoIndex_ChangableUndress();
            info->demo_num = EileenDemoIndexToDemoNo(index);
            DemoSetLoop(info->demo_num);
        }
        break;
    case EIL_DEMO_TYPE_SINGLE_UNDRESS:
    case EIL_DEMO_TYPE_SINGLE_DRESSUP:
        DemoSetLoop(info->demo_num);
        break;
    case EIL_DEMO_TYPE_NONE:
        if (info->demo_num == PEEPROOM_2205) DemoSetLoop(PEEPROOM_2205_NEXT);
        break;
    }
}

/* One demo has just gone over into the next: chooses the one after that. If it is "nobody", the present one goes on. All are chosen as what may follow
   the demo with which the look began, because gamew.pre_demo_index stays the same as long as Henry looks. */
// XBOX 0x000dc160 PC 0x004d90f0
static int decide_next_demo_at_changable_undress(PeeproomWork *info)
{
    int demo_type;
    int index;

    if (ev_peep_is_loop_demo(info->demo_num)) {
        demo_type = EileenDemoDemoNoToDemoType(info->demo_num);
        if (demo_type == EIL_DEMO_TYPE_CHANGABLE_UNDRESS) {
            index = EileenDemoGetNextDemoIndex_ChangableUndress();
            if (index != EIL_DEMO_NOBODY) {
                info->demo_num = EileenDemoIndexToDemoNo(index);
                if (ev_peep_is_loop_demo(info->demo_num)) DemoSetLoop(info->demo_num);
                else DemoSetLoop(info->demo_num);               /* the same */
            }
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- ev_peeproom: every time but the first */

/* from event 13 on */
// XBOX 0x000dc1c0 PC 0x004d9150
static int ev_peeproom_trgchk(sfObj *obj) { return EVENT_FLAG_CHECK(EVENT_PHONE_MAY_RING) != 0; }

// XBOX 0x000dc6b0 PC 0x004d9650
static int ev_peeproom_init(sfObj *obj)
{
    _EventInst *evinst;
    PeeproomWork *info;
    const PeeproomDemo *src;
    PeeproomShadow *kobj;

    evinst = EventObjEventinst(obj);
    info = (PeeproomWork *)(obj->work_pt0 = sfObjWorkAllocateAlign16(obj, sizeof(PeeproomWork)));

    if (info) {
        src = get_demo_info();
        info->demo_num = src->demo_num;
        info->flag = src->flag;
        info->file_tbl = src->file_tbl;
        info->is_cancel_ok = src->is_cancel_ok;
        info->timer = 0;
        ev_peeproom_event_set(obj, info);
        demo_setting(info);

        sgEMModelConstruct(&info->em_model);
        kobj = (PeeproomShadow *)(obj->work_pt1 = sfObjWorkAllocateAlign16(obj, sizeof(PeeproomShadow)));
        if (kobj) {
            kobj->o = sfObjAllocate();
            if (kobj->o) {
                sfObjConstruct(kobj->o, sfObjFuncDummy);
                kobj->o->work_pt0 = sfObjWorkAllocateAlign16(kobj->o, sizeof(sfCharacter));
                if (kobj->o->work_pt0) sfCharacterConstruct((sfCharacter *)kobj->o->work_pt0, 0, 0);
            }
        }
    }

    EventInstSetFadeflag(evinst, 1);
    EventInstSetPlayerStop(evinst, 1);
    SetDemoDefViewAngle();
    demo_end_flag = 0;
    ev_radio_end_reserved();
    sfSdPause(SD_PAUSE_NO_VOICES);
    mes_care_about_eileen = 0;
    return 1;
}

// XBOX 0x000dc1d0 PC 0x004d9160
static int ev_peeproom_exec(sfObj *obj)
{
    int rtv = 0;
    PeeproomWork *info = 0;
    PeeproomShadow *kobj = 0;
    unsigned int mdl_id;
    unsigned int tex_id;
    unsigned int shd_id;
    sfCharacter *chara;

    if (obj->work_pt0) info = (PeeproomWork *)obj->work_pt0;
    if (obj->work_pt1) kobj = (PeeproomShadow *)obj->work_pt1;

    switch (GameGet3LDKTime()) {                /* her room as it is at this time of day */
    case GAME_3LDK_TIME_DAYTIME:
        mdl_id = ROOM_FILE_DAYTIME;
        tex_id = ROOM_FILE_DAYTIME + 0x10000;
        shd_id = ROOM_FILE_DAYTIME + 0x30000;
        break;
    case GAME_3LDK_TIME_EVENING:
        mdl_id = ROOM_FILE_EVENING;
        tex_id = ROOM_FILE_EVENING + 0x10000;
        shd_id = ROOM_FILE_EVENING + 0x30000;
        break;
    case GAME_3LDK_TIME_NIGHT:
        mdl_id = ROOM_FILE_NIGHT;
        tex_id = ROOM_FILE_NIGHT + 0x10000;
        shd_id = ROOM_FILE_NIGHT + 0x30000;
        break;
    }

    if (obj->step != LOOK_STEP_BEGIN) force_demo_camera_set();
    switch (obj->step) {
    case LOOK_STEP_BEGIN:                       /* her room instead of Henry's */
        GameGuiDispOff();
        DemoModeEnter();
        sfObjSetThread(obj, GAME_THREAD_DEMO);
        GameCommonMapDrawOff();
        sfPadActuatorStopAll();                 /* XBOX: not in the PC program */
        camera_near_z = sfCameraNearZ();
        if (info) {
            sgEMModelSetModelData(&info->em_model, sfFileArcGetAddress(mdl_id));
            sgEMModelSetTexture(&info->em_model, sfFileArcGetAddress(tex_id));
            sgEMModelSetGlobalTexture(&info->em_model, sfFileArcGetAddress(FLAT_GTEX));
        }
        if (kobj) {
            chara = (sfCharacter *)kobj->o->work_pt0;
            if (chara) {
                sfCharacterSetShadowModel(chara, sfFileArcGetAddress(shd_id));
                GameObjConstruct(kobj->o, GAME_OBJ_TYPE_NONE);
                sfObjSetThread(kobj->o, GAME_THREAD_DEMO);
                GameObjEntryCharacter(kobj->o, chara);
            }
        }
        gamew.now_peeping = 1;
        obj->step++;
        break;

    case LOOK_STEP_LOOK:                        /* the demo, until it is over or the player has seen enough */
        if (info->timer++ == sfSysEnvFPS() * 3) mes_care_about_eileen = 1;
        if (info->is_cancel_ok) {
            if (GamePadChkTrg(0, KEY_CANCEL)) {
                DemoEndSignal();
                mes_care_about_eileen = 0;
            }
        }

        if (DemoMain()) {
            ev_peeproom_fog_set(info->demo_num);
            obj->step = LOOK_STEP_DARK_DEMO;
            mes_care_about_eileen = 0;
        } else {
            if (DemoGetLoopGap()) decide_next_demo_at_changable_undress(info);
        }
        waitScreenAllow();                      /* XBOX: not in the PC program */
        DemoAutoFade();
        break;

    case LOOK_STEP_DARK_DEMO:                   /* dark again */
        mes_care_about_eileen = 0;
        if (sfFilterAutoFadeCheckEnd()) {
            gamew.now_peeping = 0;
            rtv = 1;
        }
        break;
    }
    sfCameraSetNearZ(PEEP_NEAR_Z);
    return rtv;
}

// XBOX 0x000dc440 PC 0x004d93d0
static int ev_peeproom_draw(sfObj *obj)
{
    PeeproomWork *info = (PeeproomWork *)obj->work_pt0;

    if (info) {
        sgDmaDrawPathWait();
        sgEMRenderDraw(&info->em_model);
        sgDmaDrawPathWait();
        if (is_care_about_eileen()) {
            if (mes_care_about_eileen) {
                if (sfFilterAutoFadeCheckFadeNone() == 1) MessageSubtitlesPut(MES_PACK_3LDK, MES_EILEEN_OKAY);
            } else {
                MessageClear();
            }
        }
    }
    if (demo_end_flag) GamePeep(PEEP_WALL);             /* never: DemoEventDrawRoomPeep draws the edge of the hole for the demos */
    return 1;
}

// XBOX 0x000dc4c0 PC 0x004d9450
static int ev_peeproom_end(sfObj *obj)
{
    PeeproomWork *info;
    PeeproomShadow *kobj;

    sfCameraSetViewAngle(GetDemoDefViewAngle());
    sfCameraSetNearZ(camera_near_z);
    DemoModeExit();
    sfFilterAutoFadeSetCurrent(0x80);
    GameCommonMapDrawOn();
    GameGuiDispOn();
    miscItemmenuHandleUnlock();
    GameDataSetFogData();

    info = (PeeproomWork *)obj->work_pt0;
    if (info) {
        if (info->flag) EVENT_FLAG_ON(info->flag);
    }
    kobj = (PeeproomShadow *)obj->work_pt1;
    if (kobj) {
        if (kobj->o->work_pt0) sfCharacterDestruct((sfCharacter *)kobj->o->work_pt0);
        GameObjDestruct(kobj->o);
    }
    sfSdPause(SD_PAUSE_END);
    mes_care_about_eileen = 0;
    return 1;
}

_EventDriver ev_peeproom = {
    0, ev_peeproom_trgchk, ev_peeproom_init, ev_peeproom_exec, ev_peeproom_draw, ev_peeproom_end, ev_peeproom_room_file
};
/* Nobody uses this constant copy. */
const _EventDriver ev_peeproom_const = {
    0, ev_peeproom_trgchk, ev_peeproom_init, ev_peeproom_exec, ev_peeproom_draw, ev_peeproom_end, ev_peeproom_room_file
};
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
