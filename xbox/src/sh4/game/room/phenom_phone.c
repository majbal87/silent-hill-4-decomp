/* sh4/game/room/phenom_phone.c: the haunted telephone of the bedroom: a voice speaks, again and again, with two subtitles in turn. Voice and
   subtitles run side by side and do not wait for each other. */
#include "game_room.h"
#include "ev_3ldk0.h"

#define PHONE_VOICE 0x7634                      /* the voice, a sound that is read from the disc while it plays */
/* the steps of PhenomPhoneMain: the two subtitles in turn */
#define PHONE_STEP_FIRST_TIME   1               /* sets how long the first wait is */
#define PHONE_STEP_WAIT_1       2
#define PHONE_STEP_SHOW_1       3               /* until it is over */
#define PHONE_STEP_WAIT_2       4
#define PHONE_STEP_SHOW_2       5               /* then the first again */
/* the steps of the event that shows one of them (phenom_phone_exec) */
#define SUBTITLE_STEP_SET       0
#define SUBTITLE_STEP_SHOW      1
/* stream_step: the voice */
#define VOICE_STEP_READ         0
#define VOICE_STEP_READING      1
#define VOICE_STEP_PLAY         2
/* the texts, of MES_PACK_3LDK */
#define MES_WATCHING_YOU        0x18a
#define MES_WATCHING_YOU_2      0x18b           /* the same with more dots */

static int phenom_phone_init(sfObj *obj);
static int phenom_phone_exec(sfObj *obj);
/* "I'm always watching you..." */
static _SubtitleMessageData phenom_phone_message_00[2] = { { MES_PACK_3LDK, MES_WATCHING_YOU, 7.0f }, { -2, -1, 0.0f } };
static _SubtitleMessageData phenom_phone_message_01[2] = { { MES_PACK_3LDK, MES_WATCHING_YOU_2, 7.0f }, { -2, -1, 0.0f } };
static _EventDriver phenom_phone_00 = { 0, 0, phenom_phone_init, phenom_phone_exec, 0, 0, 0, { (int)phenom_phone_message_00 } };
static _EventDriver phenom_phone_01 = { 0, 0, phenom_phone_init, phenom_phone_exec, 0, 0, 0, { (int)phenom_phone_message_01 } };
static int super_flag;                          /* 1: a subtitle is on the screen ("super": superimposed) */
static int sd_phone;                            /* 1: the voice runs */
static int disp_super;                          /* never read */
static int disp_super_stop;                     /* always 0: the two questions about it below are never true */
static int stream_step;                         /* VOICE_STEP_... */

/* the event that shows one of the subtitles */
// XBOX 0x001477d0 PC 0x00549560
static int phenom_phone_init(sfObj *obj)
{
    _EventInst *evinst = EventObjEventinst(obj);
    super_flag = 1;
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    return 1;
}

// XBOX 0x00147800 PC 0x00549590
static int phenom_phone_exec(sfObj *obj)
{
    int ret;
    _EventInst *evinst = EventObjEventinst(obj);
    sfWork val;

    val = EventInstVal(evinst, 0);
    ret = 0;
    switch (obj->step) {
    case SUBTITLE_STEP_SET:
        PlayableSubtitleHandlerInit();
        PlayableSubtitleMessageDataInit(val.pt);
        obj->step++;
        break;
    case SUBTITLE_STEP_SHOW:
        super_flag = 1;
        ret = PlayableSubtitleCall();
        if (ret) super_flag = 0;
        break;
    }
    return ret;
}

// XBOX 0x00147870 PC 0x00549600
static void PhenomPhoneMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    float angle;

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case PHENOM_STEP_BEGIN:                 /* a second, then it begins */
            if (ppptr->timer++ >= 30) obj->step++;
            break;
        case PHONE_STEP_FIRST_TIME:
            ppptr->timer = 60;
            obj->step++;
            break;
        case PHONE_STEP_WAIT_1:                 /* waits, then shows the first subtitle */
            ppptr->timer--;
            if (ppptr->timer <= 0 && !super_flag) {
                EventDriverWakeUpEvent(&phenom_phone_00, 0);
                obj->step++;
            }
            break;
        case PHONE_STEP_SHOW_1:                 /* until it is over */
            if (disp_super_stop) {
                disp_super = 0;
                break;
            }
            disp_super = 1;
            if (!super_flag) {
                ppptr->timer = 90;
                obj->step++;
            }
            break;
        case PHONE_STEP_WAIT_2:                 /* waits, then shows the second */
            disp_super = 0;
            ppptr->timer--;
            if (ppptr->timer <= 0 && !super_flag) {
                EventDriverWakeUpEvent(&phenom_phone_01, 0);
                obj->step++;
            }
            break;
        case PHONE_STEP_SHOW_2:                 /* until it is over; then the first again */
            if (disp_super_stop) {
                disp_super = 0;
                break;
            }
            disp_super = 1;
            if (!super_flag) {
                ppptr->timer = 90;
                obj->step = PHONE_STEP_WAIT_1;
            }
            break;
        }

        if (obj->step != PHENOM_STEP_BEGIN) {
            switch (stream_step) {
            case VOICE_STEP_READ:
                sd_phone = 0;
                StreamReady(PHONE_VOICE, SD_TRACK_AUTO);
                stream_step++;
                break;
            case VOICE_STEP_READING:
                if (StreamReadyOK()) {
                    sd_phone = 1;
                    StreamPlay();
                    stream_step++;
                }
                break;
            case VOICE_STEP_PLAY:
                if (StreamIsPlayEnd(PHONE_VOICE)) {             /* once more */
                    stream_step = VOICE_STEP_READ;
                    break;
                }
                angle = ev_sound_angle_from_camera(pptr->pos0);
                sfSdSetAngle(PHONE_VOICE, angle);
                StreamSetVolume(1.0f);
                break;
            }
        }
        break;
    case PHENOM_STAT_END:
        obj->step = PHENOM_STEP_BEGIN;
        if (sd_phone) {
            sd_phone = 0;
            sfSdStop(PHONE_VOICE, SD_FADE_0_5_SEC);
        }
        break;
    }
}

// XBOX 0x00147ac0 PC 0x00549850
static void PhenomPhoneDestruct(sfObj *obj)
{
    if (sd_phone) {
        sd_phone = 0;
        StreamStop(SD_FADE_AT_ONCE);
    }
}

// XBOX 0x00147af0 PC 0x00549880
void PhenomPhoneInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    disp_super = 0;
    disp_super_stop = 0;
    super_flag = 0;
    sd_phone = 0;
    stream_step = VOICE_STEP_READ;
    optr = sfObjAllocate();
    sfObjConstruct(optr, PhenomPhoneMain);
    ppptr = (PhenomObj *)sfObjWorkAllocateAlign16(optr, sizeof(PhenomObj));
    optr->work_pt0 = (sfWork *)ppptr;
    sgVectorCopy(ppptr->pos0, phenom_data[n].pos0);
    ppptr->n = n;
    GameObjConstruct(optr, GAME_OBJ_TYPE_EFFECT);
    GameObjSetRenderFunc(optr, PhenomDebugDrawFunc);
    sfObjSetDestructor(optr, PhenomPhoneDestruct);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
