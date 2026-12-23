/* sh4/game/room/phenom_phone.c: the haunted telephone of the bedroom: a voice speaks, again and again, with two subtitles in turn. Voice and
   subtitles run side by side and do not wait for each other. */
#include "game_room.h"
#include "ev_3ldk0.h"

#define PHONE_VOICE 0x7634                      /* the voice, a sound that is read from the disc while it plays */

static int phenom_phone_init(sfObj *obj);
static int phenom_phone_exec(sfObj *obj);
/* "I'm always watching you...", and in the second the same with more dots */
static _SubtitleMessageData phenom_phone_message_00[2] = { { 4, 0x18a, 7.0f }, { -2, -1, 0.0f } };
static _SubtitleMessageData phenom_phone_message_01[2] = { { 4, 0x18b, 7.0f }, { -2, -1, 0.0f } };
static _EventDriver phenom_phone_00 = { 0, 0, phenom_phone_init, phenom_phone_exec, 0, 0, 0, { (int)phenom_phone_message_00 } };
static _EventDriver phenom_phone_01 = { 0, 0, phenom_phone_init, phenom_phone_exec, 0, 0, 0, { (int)phenom_phone_message_01 } };
static int super_flag;                          /* 1: a subtitle is on the screen ("super": superimposed) */
static int sd_phone;                            /* 1: the voice runs */
static int disp_super;                          /* never read */
static int disp_super_stop;                     /* always 0: the two questions about it below are never true */
static int stream_step;                         /* the voice: 0 to be read, 1 being read, 2 playing */

/* the event that shows one of the subtitles */
// PC 0x00549560
static int phenom_phone_init(sfObj *obj)
{
    _EventInst *evinst = EventObjEventinst(obj);
    super_flag = 1;
    EventInstSetGuiDispOnAtEndDisable(evinst, 1);
    return 1;
}

// PC 0x00549590
static int phenom_phone_exec(sfObj *obj)
{
    int ret;
    _EventInst *evinst = EventObjEventinst(obj);
    sfWork val;

    val = EventInstVal(evinst, 0);
    ret = 0;
    switch (obj->step) {
    case 0:
        PlayableSubtitleHandlerInit();
        PlayableSubtitleMessageDataInit(val.pt);
        obj->step++;
        break;
    case 1:
        super_flag = 1;
        ret = PlayableSubtitleCall();
        if (ret) super_flag = 0;
        break;
    }
    return ret;
}

// PC 0x00549600
static void PhenomPhoneMain(sfObj *obj)
{
    PhenomObj *ppptr = (PhenomObj *)obj->work_pt0;
    PhenomWork *pptr = GetPhenomWork(ppptr->n);
    float angle;

    switch (pptr->stat) {
    case PHENOM_STAT_ON:
        switch (obj->step) {
        case 0:                                 /* a second, then it begins */
            if (ppptr->timer++ >= 30) obj->step++;
            break;
        case 1:
            ppptr->timer = 60;
            obj->step++;
            break;
        case 2:                                 /* waits, then shows the first subtitle */
            ppptr->timer--;
            if (ppptr->timer <= 0 && !super_flag) {
                EventDriverWakeUpEvent(&phenom_phone_00, 0);
                obj->step++;
            }
            break;
        case 3:                                 /* until it is over */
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
        case 4:                                 /* waits, then shows the second */
            disp_super = 0;
            ppptr->timer--;
            if (ppptr->timer <= 0 && !super_flag) {
                EventDriverWakeUpEvent(&phenom_phone_01, 0);
                obj->step++;
            }
            break;
        case 5:                                 /* until it is over; then the first again */
            if (disp_super_stop) {
                disp_super = 0;
                break;
            }
            disp_super = 1;
            if (!super_flag) {
                ppptr->timer = 90;
                obj->step = 2;
            }
            break;
        }

        if (obj->step) {
            switch (stream_step) {
            case 0:
                sd_phone = 0;
                StreamReady(PHONE_VOICE, SD_TRACK_AUTO);
                stream_step++;
                break;
            case 1:
                if (StreamReadyOK()) {
                    sd_phone = 1;
                    StreamPlay();
                    stream_step++;
                }
                break;
            case 2:
                if (StreamIsPlayEnd(PHONE_VOICE)) {             /* once more */
                    stream_step = 0;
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
        obj->step = 0;
        if (sd_phone) {
            sd_phone = 0;
            sfSdStop(PHONE_VOICE, SD_FADE_0_5_SEC);
        }
        break;
    }
}

// PC 0x00549850
static void PhenomPhoneDestruct(sfObj *obj)
{
    if (sd_phone) {
        sd_phone = 0;
        StreamStop(SD_FADE_AT_ONCE);
    }
}

// PC 0x00549880
void PhenomPhoneInit(int n)
{
    PhenomObj *ppptr;
    sfObj *optr;

    disp_super = 0;
    disp_super_stop = 0;
    super_flag = 0;
    sd_phone = 0;
    stream_step = 0;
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
