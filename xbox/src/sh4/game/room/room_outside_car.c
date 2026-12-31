/* sh4/game/room/room_outside_car.c: the cars in the street outside the flat's window, and the street's lamps.
   Two lanes, one in each direction. Each car has a speed it likes; it brakes for the car in front, some brake for the junction too, and an
   impatient one pushes the car in front to go faster. Fewer cars come at night, and an ambulance or a police car may then have its lights on.
   A third row holds the ambulance of the scene in room_outside_demomob.c: it does not drive by itself, its animation moves it. */
#include "game_room.h"
#include "sf_2d.h"
#include "sg_animedata.h"
#include "sg_texture.h"
#include "sg_terender.h"
#include "sg_dma.h"
#include "sys_storage.h"

#define OUT_LIGHT_TEX_FILE ARC(FILE_TX00, 2)    /* the lamps' light */
#define N_CAR_TYPE 14
#define METERS 200.0f                           /* a unit of length is 5 mm */

enum { CAR_AMBULANCE = 12, CAR_POLICE = 13 };   /* places in cars_table */
enum { CAR_WAY_DEMO = 2 };                      /* the row of cars that a scene moves */
enum { CAR_STEP_INIT, CAR_STEP_RUN, CAR_STEP_BRAKE, CAR_STEP_DEMO };
/* the steps of the object that lets the cars come (RoomOutSideCarsControl), and of the one that holds the lamps (OutSideLights) */
#define CONTROL_STEP_INIT       0
#define CONTROL_STEP_RUN        1

typedef struct CarWork {
    sfCharacter character;                      /* 000 */
    sfCharacter light_chara;                    /* 0f0 the light around a siren; the ambulance only */
    sgVec4 pos;                                 /* 1e0 */
    float default_speed;                        /* 1f0 the speed it likes, per frame */
    float current_speed;                        /* 1f4 */
    float accel;                                /* 1f8 */
    float safety_ratio;                         /* 1fc 0 to 1: how much it slows down before the junction */
    short way_no;                               /* 200 */
    short car_no;                               /* 202 place in cars_table */
    short render_light_no;                      /* 204 not used */
    short hurry;                                /* 206 1: pushes the car in front */
    short pushed;                               /* 208 1: has been pushed, for good: it speeds up to max_speed */
    short safety;                               /* 20a 1: slows down before the junction */
    struct CarWork *next;                       /* 20c the car in front */
    sfObj *this_obj;                            /* 210 */
    int siren_amble;                            /* 214 1: an ambulance with its lights on */
    int siren_police;                           /* 218 the same for a police car */
    int event_end;                              /* 21c 1: to be removed */
    int siren_timer[4];                         /* 220 */
    int light_timer;                            /* 230 */
} CarWork;                                      /* 0x240 bytes */

/* These structures are unnamed in the prototype */
typedef struct {
    int model_file[2];                          /* 00 by day, at night */
    int texture_file[2];                        /* 08 */
    float max_speed;                            /* 10 */
    float max_acceleration;                     /* 14 */
    float length;                               /* 18 in meters */
    int appearance;                             /* 1c how often it comes: 256 would be always */
} CarType;                                      /* 0x20 bytes */
typedef struct {
    sgVec4 p0, p1;                              /* 00 from, to */
    sgVec4 sp_dir;                              /* 20 the direction */
    sgVec4 delete_plane;                        /* 30 these three are planes across the lane: here a car disappears, */
    sgVec4 stop_point;                          /* 40 stops at the junction, */
    sgVec4 accel_point;                         /* 50 speeds up again */
    float y_rot;                                /* 60 */
} DriveWay;                                     /* 0x64 bytes */
typedef struct {                                /* a lamp */
    short light_no;                             /* 0 place in light_positions, or LIGHT_END */
    short light_type;                           /* 2 always 0 */
    float light_scale;                          /* 4 */
} OutLight;
#define LIGHT_END               (-1)

static CarType cars_table[14] = {
    { { CAR_FILE(5), CAR_FILE(19) }, { CAR_FILE(1), CAR_FILE(1) }, 160.0f, 2.0f, 7.0f, 128 },
    { { CAR_FILE(6), CAR_FILE(20) }, { CAR_FILE(1), CAR_FILE(1) }, 160.0f, 2.0f, 7.0f, 128 },
    { { CAR_FILE(7), CAR_FILE(21) }, { CAR_FILE(1), CAR_FILE(1) }, 130.0f, 1.5f, 7.0f, 128 },
    { { CAR_FILE(8), CAR_FILE(22) }, { CAR_FILE(1), CAR_FILE(1) }, 130.0f, 1.5f, 7.0f, 128 },
    { { CAR_FILE(9), CAR_FILE(23) }, { CAR_FILE(1), CAR_FILE(1) }, 240.0f, 4.0f, 5.0f, 120 },
    { { CAR_FILE(10), CAR_FILE(24) }, { CAR_FILE(1), CAR_FILE(1) }, 120.0f, 1.2f, 10.0f, 128 },
    { { CAR_FILE(11), CAR_FILE(25) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 7.0f, 128 },
    { { CAR_FILE(12), CAR_FILE(26) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 7.0f, 128 },
    { { CAR_FILE(13), CAR_FILE(27) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 7.0f, 128 },
    { { CAR_FILE(18), CAR_FILE(33) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 7.0f, 250 },
    { { CAR_FILE(15), CAR_FILE(30) }, { CAR_FILE(2), CAR_FILE(2) }, 100.0f, 1.0f, 18.0f, 20 },
    { { CAR_FILE(16), CAR_FILE(31) }, { CAR_FILE(1), CAR_FILE(1) }, 100.0f, 1.0f, 20.0f, 40 },
    { { CAR_FILE(14), CAR_FILE(28) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 10.0f, 8 },
    { { CAR_FILE(17), CAR_FILE(32) }, { CAR_FILE(2), CAR_FILE(2) }, 160.0f, 2.0f, 10.0f, 16 },
};
static DriveWay drive_way[2] = {
    { { 7700.0f, 0.0f, -1600.0f, 0.0f }, { 7700.0f, 0.0f, -22000.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f },
      { 0.0f, 0.0f, -1.0f, -22000.0f }, { 0.0f, 0.0f, -1.0f, -7000.0f }, { 0.0f, 0.0f, -1.0f, -7500.0f }, PI },
    { { 9438.0f, 0.0f, -22000.0f, 0.0f }, { 9438.0f, 0.0f, -1600.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f },
      { 0.0f, 0.0f, 1.0f, 1600.0f }, { 0.0f, 0.0f, 1.0f, 13000.0f }, { 0.0f, 0.0f, 1.0f, 12500.0f }, 0.0f },
};
static struct {
    CarWork *cars[3];                           /* 00 the last car of each lane, and the scene's */
    int n_cars;                                 /* 0c */
    int time;                                   /* 10 1: night */
    int n_max_cars;                             /* 14 */
    int stop_at_junction;                       /* 18 1: they wait for the ambulance */
} control_work;

static void RoomOutSideCar(sfObj *obj);
static void RoomOutSideCarDraw(CarWork *work);
static void RoomOutSideCarDraw_Ambul01Light(CarWork *work);
static void RoomOutSideCarDraw_Siren(CarWork *work);

// XBOX 0x0014aaf0 PC 0x0054cc80
void RoomOutSideCarStopJunction(int val) { control_work.stop_at_junction = val; }
static int JunctionStop(void) { return control_work.stop_at_junction; }

/* -1: none this time */
static int GetCarType(void)
{
    int type = rand() % N_CAR_TYPE;
    int tmp = cars_table[type].appearance;
    if ((rand() & 0xff) < tmp) return type;
    return -1;
}

/* makes optr a new car at pos, or gives it back if chance gives none, there are enough or there is no room */
// XBOX 0x0014bdb0 PC 0x0054df10
static void SetCarObj(sfObj *optr, unsigned int way, float *pos)
{
    CarWork *work;
    CarWork *work_pre;
    int type = GetCarType();
    float r;
    float l;
    sgVec4 v;
    unsigned int light_on;

    if (type < 0) {
        sfObjDestruct(optr);
        return;
    }
    if (control_work.n_cars >= control_work.n_max_cars) {
        sfObjDestruct(optr);
        return;
    }
    work_pre = control_work.cars[way];
    if (work_pre) {
        sgVector3Sub(v, work_pre->pos, pos);
        r = sgVector3Length(v);
        l = (cars_table[work_pre->car_no].length * 1.2f + cars_table[type].length * 1.2f) * 0.5f;
        if (r < l * METERS) {
            sfObjDestruct(optr);
            return;
        }
    }
    sfObjConstruct(optr, RoomOutSideCar);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    optr->work_pt0 = sfObjWorkAllocate(optr, sizeof(CarWork));
    work = (CarWork *)optr->work_pt0;
    work->car_no = type;
    work->way_no = way;
    work->render_light_no = (sgMathRandI() >> 16) % 6;
    sgVectorCopy(work->pos, pos);
    work_pre = control_work.cars[way];
    control_work.cars[way] = work;
    work->next = work_pre;
    control_work.n_cars++;
    if (control_work.time) {
        light_on = sgMathRandI() >> 8 & 1;
        if (work->car_no == CAR_AMBULANCE) work->siren_amble = light_on;
        if (work->car_no == CAR_POLICE) work->siren_police = light_on;
    }
    optr->func(optr);
}

// XBOX 0x0014bf30 PC 0x0054e100
static sfObj *CreateDemoCar(int type)
{
    CarWork *work;
    CarWork *work_pre;
    sfObj *optr = sfObjAllocate();

    if (!optr) return 0;
    sfObjConstruct(optr, RoomOutSideCar);
    sfObjSetThread(optr, GAME_THREAD_DEMO);
    optr->work_pt0 = sfObjWorkAllocate(optr, sizeof(CarWork));
    work = (CarWork *)optr->work_pt0;
    work->car_no = type;
    work->way_no = CAR_WAY_DEMO;
    if (work->car_no == CAR_AMBULANCE) work->siren_amble = 1;
    if (work->car_no == CAR_POLICE) work->siren_police = 1;
    work_pre = control_work.cars[CAR_WAY_DEMO];
    control_work.cars[CAR_WAY_DEMO] = work;
    work->next = work_pre;
    control_work.n_cars++;
    optr->func(optr);
    return optr;
}

// XBOX 0x0014ab00 PC 0x0054cc90
static void DeleteCarObj(sfObj *optr)
{
    CarWork *work = (CarWork *)optr->work_pt0;
    CarWork *back_car = control_work.cars[work->way_no];

    if (back_car == work) {
        control_work.cars[work->way_no] = work->next;
    } else {
        while (back_car) {
            if (back_car->next == work) break;
            back_car = back_car->next;
        }
        back_car->next = work->next;
    }
    sfObjDestruct(optr);
    control_work.n_cars--;
}

// XBOX 0x0014ab70 PC 0x0054cd00
static void RoomOutSideCarDestuct(sfObj *optr)
{
    CarWork *work = (CarWork *)optr->work_pt0;
    sfCharacterDestruct(&work->character);
    if (work->siren_amble) sfCharacterDestruct(&work->light_chara);
}

// XBOX 0x0014aba0 PC 0x0054cd30
static void RoomOutSideCarsControlDestruct(sfObj *obj)
{
    int i;
    CarWork *car;

    for (i = 0; i < 3; i++) {
        car = control_work.cars[i];
        while (car) {
            car->event_end = 1;
            car = car->next;
        }
    }
    sgQzero(&control_work, sizeof(control_work));
}

/* Returns the frames until the next car comes: 8 to 22 by day, 32 to 158 at night.
   XBOX: a function of its own, which the PC has written out at each of its four uses. The name is ours. */
// XBOX 0x0014abf0
static int NextCarTime(void)
{
    if (control_work.time == 0) return rand() % 15 + 8;
    return rand() % 127 + 32;
}

/* the object that lets them come. At the start there are some on both lanes already */
// XBOX 0x0014bfd0 PC 0x0054e1a0
void RoomOutSideCarsControl(sfObj *obj)
{
    int way_no;
    int i;
    sfObj *optr;
    sgTexArc *global_texture;

    switch (obj->step) {
    case CONTROL_STEP_INIT:
        i = control_work.n_max_cars;
        sgQzero(&control_work, sizeof(control_work));
        control_work.n_max_cars = i;
        global_texture = sfFileArcGetAddress(CAR_FILE(0));
        sgTERenderStateSetGlobalTexture(global_texture);
        if (GameGet3LDKTime() == GAME_3LDK_TIME_NIGHT) control_work.time = 1; else control_work.time = 0;
        for (way_no = 0; way_no < 2; way_no++) {
            DriveWay *way = &drive_way[way_no];
            sgVec4 v;
            float l;
            float set_l;
            float r;
            sgVectorSub(v, way->p1, way->p0);
            l = sgVector3Length(v);
            set_l = 0.0f;
            while (set_l < l) {
                r = sgMathRandF() * 4000.0f + 1400.0f;
                set_l += r;
                sgVectorScale(v, way->sp_dir, set_l);
                sgVectorSub(v, way->p1, v);
                optr = sfObjAllocate();
                if (!optr) break;
                SetCarObj(optr, way_no, v);
            }
        }
        sfObjSetDestructor(obj, RoomOutSideCarsControlDestruct);
        obj->work[0].si = NextCarTime();
        obj->work[1].si = NextCarTime();
        obj->step++;
        break;
    case CONTROL_STEP_RUN:
        obj->work[0].si--;
        if (obj->work[0].si < 0) {
            DriveWay *way = &drive_way[0];
            optr = sfObjAllocate();
            if (optr) SetCarObj(optr, 0, way->p0);
            obj->work[0].si = NextCarTime();
        }
        obj->work[1].si--;
        if (obj->work[1].si < 0) {
            DriveWay *way = &drive_way[1];
            optr = sfObjAllocate();
            if (optr) SetCarObj(optr, 1, way->p0);
            obj->work[1].si = NextCarTime();
        }
        break;
    }
}

// XBOX 0x0014ac20 PC 0x0054cd80
void RoomOutSideCarsSetMax(int n) { control_work.n_max_cars = n; }

// XBOX 0x0014c220 PC 0x0054e4c0
void RoomOutSideCarsControlDraw(void)
{
    int i;
    CarWork *car;

    for (i = 0; i < 3; i++) {
        car = control_work.cars[i];
        while (car) {
            RoomOutSideCarDraw(car);
            car = car->next;
        }
    }
}

/* That such functions stood here shows in RoomOutSideCar: only with them it comes out exactly */
static int GetModelFile(CarWork *work) { return cars_table[work->car_no].model_file[control_work.time]; }
static int GetTextureFile(CarWork *work) { return cars_table[work->car_no].texture_file[control_work.time]; }
static float GetMaxSpeed(CarWork *work) { return cars_table[work->car_no].max_speed; }
static float GetMaxAcceleration(CarWork *work) { return cars_table[work->car_no].max_acceleration; }
static float GetLength(CarWork *work) { return cars_table[work->car_no].length; }

// XBOX 0x0014ac30 PC 0x0054cd90
static void RoomOutSideCar(sfObj *obj)
{
    CarWork *work = (CarWork *)obj->work_pt0;
    sfCharacter *chara = &work->character;
    CarWork *front_car;
    float *fp;
    sgVec4 v;
    sgVec4 q;
    float r;
    int i;

    if (work->event_end) {
        sfObjDestruct(obj);
        return;
    }
    switch (obj->step) {
    case CAR_STEP_INIT: {
        void *mdl_data;
        void *tex_data;
        void *gl_tex;
        work->this_obj = obj;
        mdl_data = sfFileArcGetAddress(GetModelFile(work));
        tex_data = sfFileArcGetAddress(GetTextureFile(work));
        gl_tex = sfFileArcGetAddress(CAR_FILE(0));
        sfCharacterConstruct(chara, mdl_data, tex_data);
        sgTEModelSetGlobalTexture(&chara->model_work, gl_tex);
        if (work->siren_amble) {
            void *mdl_data = sfFileArcGetAddress(CAR_FILE(29));
            void *tex_data = sfFileArcGetAddress(CAR_FILE(2));
            sfCharacterConstruct(&work->light_chara, mdl_data, tex_data);
        }
        /* BUG (original): there is no drive_way[CAR_WAY_DEMO], what is read for the scene's ambulance is ambul_lit_scale (sp_dir)
           and siren_offsets[3] (y_rot). Harmless: MobEventAmbulObjCreate sets its rotation again, and its pos is not used */
        sgQuatFromAxisAngle(q, sg_vector_unit_y, drive_way[work->way_no].y_rot);
        sfCharacterSetRot(chara, q);
        sfObjSetDestructor(obj, RoomOutSideCarDestuct);
        /* up to half a meter to the side */
        sgVector3Cross(v, drive_way[work->way_no].sp_dir, sg_vector_unit_y);
        sgVector3Normalize(v, v);
        r = sgMathRandFs() * 100.0f;
        sgVectorScale(v, v, r);
        sgVector3Add(work->pos, work->pos, v);
        r = GetMaxSpeed(work) * 0.7f + GetMaxSpeed(work) * 0.3f * sgMathRandF();
        if (r > GetMaxSpeed(work)) r = GetMaxSpeed(work);
        work->default_speed = r;
        work->current_speed = r * (0.8f + sgMathRandF() * 0.4f);
        work->hurry = rand() & 1;
        work->safety = rand() & 1;
        work->safety_ratio = sgMathRandF();
        for (i = 0; i < 4; i++) work->siren_timer[i] = rand() >> 8 & 7;
        obj->step++;
        if (work->way_no == CAR_WAY_DEMO) {
            obj->step = CAR_STEP_DEMO;
            return;
        }
        break;
    }
    case CAR_STEP_RUN:
        if (work->current_speed > work->default_speed * 1.1f) {
            if (work->accel > 0.0f) work->accel = 0.0f;
            work->accel -= 0.05f;
        } else if (work->current_speed < work->default_speed * 0.9f) {
            if (work->accel < 0.0f) work->accel = 0.0f;
            if (work->current_speed < work->default_speed * 0.5f) work->accel += 1.0f;
            work->accel += 0.2f;
        } else {
            work->accel = 0.0f;
        }
        if (work->pushed) {
            if (work->accel < 0.0f) work->accel = 0.0f;
            work->accel = 0.5f;
        }
        if (work->safety) {
            fp = drive_way[work->way_no].accel_point;
            r = sgVector3Dot(work->pos, fp) + fp[3];
            if (r < 0.0f) {                     /* not yet over the junction */
                sgVector3Scale(v, drive_way[work->way_no].sp_dir, work->default_speed * 30.0f);
                sgVector3Add(v, work->pos, v);
                fp = drive_way[work->way_no].stop_point;
                r = sgVector3Dot(v, fp) + fp[3];
                if (r > 0.0f) {                 /* but in a second */
                    work->accel = 0.0f;
                    obj->step = CAR_STEP_BRAKE;
                }
            }
        }
        break;
    case CAR_STEP_BRAKE:
        if (work->accel > 0.0f) work->accel = 0.0f;
        r = work->safety_ratio * 0.5f;
        if (work->current_speed > work->default_speed * (1.0f - r)) {
            work->accel -= r;
            if (work->accel < -5.0f) work->accel = -5.0f;
        } else {
            work->accel = 0.5f;
        }
        fp = drive_way[work->way_no].accel_point;
        r = sgVector3Dot(work->pos, fp) + fp[3];
        if (r > 0.0f) obj->step = CAR_STEP_RUN;
        break;
    case CAR_STEP_DEMO:
        return;
    }
    if (JunctionStop()) {
        sgVector3Scale(v, drive_way[work->way_no].sp_dir, work->default_speed * 10.0f);
        sgVector3Add(v, work->pos, v);
        fp = drive_way[work->way_no].stop_point;
        r = sgVector3Dot(v, fp) + fp[3];
        r = sgMathAbsF(r);
        if (r < 600.0f) work->accel = -10.0f;
    }
    front_car = work->next;
    if (front_car && front_car->current_speed < work->current_speed) {
        float need_r = (GetLength(front_car) * 1.2f + GetLength(work) * 1.2f) * 0.5f;
        sgVectorSub(v, front_car->pos, work->pos);
        r = sgVector3Length(v);
        if (r < (need_r + 20.0f) * METERS) {
            if (work->accel > -2.0f) work->accel = -2.0f;
        }
        if (r < (need_r + 10.0f) * METERS) {
            if (work->accel > -10.0f) work->accel = -10.0f;
            if (work->hurry) front_car->pushed = 1;
        }
        if (r < need_r * METERS) work->accel = (front_car->current_speed - work->current_speed) * 1.1f;
    }
    if (work->accel > GetMaxAcceleration(work)) work->accel = GetMaxAcceleration(work);
    work->current_speed += work->accel;
    if (work->current_speed > GetMaxSpeed(work)) work->current_speed = GetMaxSpeed(work);
    if (work->current_speed < 0.0f) {
        work->current_speed = 0.0f;
        work->accel = 0.0f;
    }
    sgVector3Scale(v, drive_way[work->way_no].sp_dir, work->current_speed);
    sgVectorAdd(work->pos, work->pos, v);
    fp = drive_way[work->way_no].delete_plane;
    r = sgVector3Dot(work->pos, fp) + fp[3];
    if (r > 0.0f) {
        DeleteCarObj(obj);
        return;
    }
    sfCharacterSetTrans(chara, work->pos);
}

static void RoomOutSideCarDraw(CarWork *work)
{
    sfCharacterDraw(&work->character);
    if (work->siren_amble) RoomOutSideCarDraw_Ambul01Light(work);
    if (work->siren_amble || work->siren_police) RoomOutSideCarDraw_Siren(work);
}

static sgVec4 ambul_rot_inv = { -0.5f, -0.5f, 0.5f, 0.5f };
static sgVec4 ambul_lit_offset = { 0.0f, 0.0f, -1.0f, 0.0f };
static sgVec4 ambul_lit_scale = { 1.08f, 1.08f, 1.08f, 0.0f };
static sgVec4 siren_offsets[4] = {
    { -200.0f, -600.0f, 350.0f, 0.0f }, { -100.0f, -600.0f, 350.0f, 0.0f },
    { 100.0f, -600.0f, 350.0f, 0.0f }, { 200.0f, -600.0f, 350.0f, 0.0f },
};
static sgVec4 police_siren_offsets[4] = {
    { -140.0f, -390.0f, -50.0f, 0.0f }, { -70.0f, -390.0f, -50.0f, 0.0f },
    { 70.0f, -390.0f, -50.0f, 0.0f }, { 140.0f, -390.0f, -50.0f, 0.0f },
};
static int siren_red_uvs[8][4] = {
    { 0, 0, 32, 32 }, { 32, 0, 64, 32 }, { 64, 0, 96, 32 }, { 96, 0, 128, 32 },
    { 128, 0, 96, 32 }, { 96, 0, 64, 32 }, { 64, 0, 32, 32 }, { 32, 0, 0, 32 },
};
static int siren_blue_uvs[8][4] = {
    { 0, 32, 32, 64 }, { 32, 32, 64, 64 }, { 64, 32, 96, 64 }, { 96, 32, 128, 64 },
    { 128, 32, 96, 64 }, { 96, 32, 64, 64 }, { 64, 32, 32, 64 }, { 32, 32, 0, 64 },
};

/* the glow around the ambulance's siren: a model of its own that grows bright and dark. BUG (original): at its brightest i is 256, and gsSetAlpha reads
   only the lowest byte of it, 0: in one frame of 32 there is no glow */
// XBOX 0x0014b410 PC 0x0054d5b0
static void RoomOutSideCarDraw_Ambul01Light(CarWork *work)
{
    sfCharacter *light_chara = &work->light_chara;
    sgBone *bone;
    sgBone *lit_bone;
    int i;

    work->light_timer += 16;
    work->light_timer &= 0x1ff;
    sgDmaDrawPathWait();
    i = work->light_timer;
    if (i > 256) i = 512 - i;
    sgTERenderStateSetGS_ALPHA((unsigned __int64)i << 32 | ALPHA_ADD_FIX);
    bone = sfCharacterBone(&work->character, 0);
    sgBoneReplaceParent(&light_chara->root, bone);
    sfCharacterSetRot(light_chara, ambul_rot_inv);
    sfCharacterSetTrans(light_chara, ambul_lit_offset);
    lit_bone = sfCharacterBone(light_chara, 0);
    sgBoneSetLocalScale(lit_bone, ambul_lit_scale);
    sfCharacterDraw(light_chara);
    sgDmaDrawPathWait();
    sgTERenderStateResetGS_ALPHA();
}

/* how many pixels a unit of length is at v; the same function stands in eil_weapon.c */
// XBOX 0x0014b4a0 PC 0x0054d690
static float GetSize(float *v)
{
    sgVec4 v0;
    sgVec4 v1;
    sgMat4 wvm;
    sgMat4 vsm;
    float r;

    sfCameraGetWorldViewMatrix(wvm);
    sfCameraGetViewScreenMatrix(vsm);
    sgMatrixRotTransVector3(v0, wvm, v);
    sgVectorCopy(v1, v0);
    v1[0] += 1.0f;
    sgMatrixRotTransPers(v0, vsm, v0);
    sgMatrixRotTransPers(v1, vsm, v1);
    r = v1[0] - v0[0];
    return r;
}

/* sets the texture of the sirens' light, and gives it back */
static void *GetTEX0(void)
{
    sgTexArc *tdata_addr = sfFileArcGetAddress(CAR_FILE(4));
    void *tex_head = sgAnmDataNth((void *)tdata_addr, 0);
    sgClutData *clut_head = sgTexArcGetClut(tdata_addr, 0);

    pcTexSet(tex_head, 0);
    pcTexSetClut((u32)clut_head, 0, 0);
    return tex_head;
}

/* Gives the upper left and the lower right corner of a square around c; the same function stands in eil_weapon.c. BUG (original): only the first corner
   is corrected for the shape of the pixels, and in both directions, so the square stands a little to the lower right. Hardly to be seen. */
// XBOX 0x0014b530 PC 0x0054d720
static void GetRect(float *c, float r, sgVec4 *vs)
{
    float dx;
    float dy;

    dx = dy = r * SCR_PIXEL_ASPECT;
    sgVectorCopy(vs[0], c);
    vs[0][0] -= dx;
    vs[0][1] -= dy;
    sgVectorCopy(vs[1], c);
    vs[1][0] += r;
    vs[1][1] += r;
}

/* four lamps on the roof, each a square with the next of eight pictures */
// XBOX 0x0014b5e0 PC 0x0054d780
static void RoomOutSideCarDraw_Siren(CarWork *work)
{
    sfCharacter *chara = &work->character;
    sgVec4 v;
    sgVec4 sc;
    sgVec4 pos;
    int *uv;
    sgBone *bone;
    int i;
    void *tex;
    sgMat4 wsm;
    sgBone base_bone;

    tex = GetTEX0();
    sfCameraGetWorldScreenMatrix(wsm);
    bone = sfCharacterBone(chara, 0);
    sgBoneConstruct(&base_bone);
    if (bone) {
        sgBoneReplaceParent(&base_bone, bone);
        if (work->siren_amble) sgBoneSetLocalRot(&base_bone, ambul_rot_inv);
        bone = &base_bone;
    } else {
        bone = &chara->root;
    }
    sgBoneGetAbsTrans(bone, pos);               /* not used */
    pcPrimClear();
    for (i = 0; i < 4; i++) {
        int timer = work->siren_timer[i] & 7;
        float s;
        sgVec4 scs[4];
        pcVertex vt[4];
        int j;
        if (work->siren_amble) sgBoneRotTransVector3(v, bone, siren_offsets[i]);
        else sgBoneRotTransVector3(v, bone, police_siren_offsets[i]);
        sgMatrixRotTransPers(sc, wsm, v);
        if (sc[0] < 100.0f || sc[0] >= 4000.0f) continue;
        if (sc[1] < 100.0f || sc[1] >= 4000.0f) continue;
        if (sc[2] < 2560.03882f || sc[2] >= 15360233.0f) continue;
        s = GetSize(v);
        GetRect(sc, s * 200.0f, scs);
        if (work->siren_amble) uv = siren_red_uvs[timer];
        else if (i > 1) uv = siren_blue_uvs[timer];
        else uv = siren_red_uvs[timer];
        for (j = 0; j < 2; j++) {
            scs[j][0] = SCR_X(scs[j][0]);
            scs[j][1] = SCR_Y(scs[j][1]);
        }
        for (j = 0; j < 4; j++) {
            if (j % 2) {
                vt[j].z = scs[1][2];            /* XBOX: one depth for all four corners. MATCH: in both branches */
                vt[j].x = scs[1][0];
                vt[j].u = uv[2] * 2.0f;
            } else {
                vt[j].z = scs[1][2];
                vt[j].x = scs[0][0];
                vt[j].u = uv[0] * 2.0f;
            }
            if (j / 2) {
                vt[j].y = scs[1][1];
                vt[j].v = uv[3] * 2.0f;
            } else {
                vt[j].y = scs[0][1];
                vt[j].v = uv[1] * 2.0f;
            }
            vt[j].col = 0x80808080;
        }
        pcPrimQuad(&vt[0], &vt[1], &vt[3], &vt[2]);
        work->siren_timer[i] = (work->siren_timer[i] + 1) & 7;
    }
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX, TEST_NEAR_PASS, 1, tex, -1.0f, -1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
    sgBoneDestruct(&base_bone);
}

static sgVec4 light_positions[30] = {
    { 2673.8281f, -766.0856f, -2325.6658f, 1.0f }, { 10566.371f, -909.38403f, -6331.377f, 1.0f },
    { 5150.28f, -909.38403f, -7802.0933f, 1.0f }, { 5150.28f, -909.38403f, -8047.1675f, 1.0f },
    { 3620.133f, -909.38403f, -7802.0933f, 1.0f }, { 3620.133f, -909.38403f, -8047.1675f, 1.0f },
    { 3595.5698f, -909.38403f, -9933.42f, 1.0f }, { 3595.5698f, -909.38403f, -10178.494f, 1.0f },
    { 5137.7456f, -909.38403f, -9933.42f, 1.0f }, { 5137.7456f, -909.38403f, -10178.494f, 1.0f },
    { 6263.2944f, -495.12933f, -6400.0024f, 1.0f }, { 5241.513f, -766.0856f, -4609.9395f, 1.0f },
    { 6263.2944f, -495.12933f, -7563.5156f, 1.0f }, { 6834.0f, -909.38403f, -4275.1685f, 1.0f },
    { 6590.98f, -909.38403f, -4275.1685f, 1.0f }, { 10600.512f, -909.38403f, -14054.213f, 1.0f },
    { 10357.492f, -909.38403f, -14054.213f, 1.0f }, { 10600.512f, -909.38403f, -16532.018f, 1.0f },
    { 10357.492f, -909.38403f, -16532.018f, 1.0f }, { 6588.2383f, -909.38403f, -11843.699f, 1.0f },
    { 6831.2583f, -909.38403f, -11843.699f, 1.0f }, { 2062.6436f, -766.0856f, 2183.0918f, 1.0f },
    { 5241.513f, -766.0856f, -6854.436f, 1.0f }, { 2941.7925f, -766.0856f, -6872.1284f, 1.0f },
    { 6590.98f, -909.38403f, -6176.813f, 1.0f }, { 6834.0f, -909.38403f, -6176.813f, 1.0f },
    { 10316.505f, -909.38403f, -7935.8228f, 1.0f }, { 10559.524f, -909.38403f, -7935.8228f, 1.0f },
    { 10323.352f, -909.38403f, -6331.377f, 1.0f }, { 0.0f, 0.0f, 0.0f, 0.0f },
};
static int out_light_uvs[1][4] = {
    { 0, 0, 32, 32 },
};

/* the light of one lamp: a square half a meter before it, that flickers now and then */
// XBOX 0x0014b970 PC 0x0054daf0
static void OutLightDraw1(OutLight *o_light)
{
    int light_no = o_light->light_no;
    int light_type = o_light->light_type;
    sgMat4 wsm;
    sgVec4 dz;
    sgVec4 pos;
    sgVec4 v;
    sgVec4 sc;
    sgVec4 scs[4];
    float s;
    int *uv;
    int a;                                      /* the light's strength, then its color */
    pcVertex vt[4];
    int i;

    sfCameraGetWorldScreenMatrix(wsm);
    sgVectorCopy(pos, light_positions[light_no]);
    sfCameraGetPos(v);
    sgVector3Sub(v, v, pos);
    sgVector3Normalize(v, v);
    sgVector3Scale(dz, v, 100.0f);
    sgVector3Add(v, pos, dz);
    sgMatrixRotTransPers(sc, wsm, v);
    if (sc[0] < 100.0f || sc[0] >= 4000.0f) return;
    if (sc[1] < 100.0f || sc[1] >= 4000.0f) return;
    if (sc[2] < 2560.03882f || sc[2] >= 15360233.0f) return;
    s = GetSize(v);
    GetRect(sc, o_light->light_scale * s * 170.0f, scs);
    uv = out_light_uvs[light_type];
    a = 0x80;
    if ((rand() & 0x3ff) < 8) a -= rand() >> 8 & 0x1f;
    for (i = 0; i < 2; i++) {
        scs[i][0] = SCR_X(scs[i][0]);
        scs[i][1] = SCR_Y(scs[i][1]);
    }
    a = a << 24 | 0x404040;
    for (i = 0; i < 4; i++) {
        if (i % 2) {
            vt[i].z = scs[1][2];
            vt[i].x = scs[1][0];
            vt[i].u = (float)uv[2];
        } else {
            vt[i].z = scs[0][2];
            vt[i].x = scs[0][0];
            vt[i].u = (float)uv[0];
        }
        if (i / 2) {
            vt[i].y = scs[1][1];
            vt[i].v = (float)uv[3];
        } else {
            vt[i].y = scs[0][1];
            vt[i].v = (float)uv[1];
        }
        vt[i].col = a;
    }
    pcPrimQuad(&vt[0], &vt[1], &vt[3], &vt[2]);
}

/* the object that holds the lamps */
// XBOX 0x0014bc60 PC 0x0054ddc0
void OutSideLights(sfObj *obj)
{
    OutLight *light;
    int i;

    switch (obj->step) {
    case CONTROL_STEP_INIT:
        light = (OutLight *)obj->work;
        for (i = 0; ; i++, light++) {
            light->light_no = i;
            light->light_type = 0;
            light->light_scale = sgMathRandF() * 0.5f + 1.0f;
            if (light_positions[i][0] == 0.0f) {
                light->light_no = LIGHT_END;
                break;
            }
        }
        obj->step++;
        break;
    case CONTROL_STEP_RUN:
        break;
    }
}

// XBOX 0x0014bd00 PC 0x0054de60
void OutSideLightsDraw(sfObj *obj)
{
    OutLight *light;
    sgTexArc *tdata_addr = sfFileArcGetAddress(OUT_LIGHT_TEX_FILE);
    void *tex_head = sgAnmDataNth((void *)tdata_addr, 0);
    sgClutData *clut_head = sgTexArcGetClut(tdata_addr, 0);

    pcTexSet(tex_head, 0);
    pcTexSetClut((u32)clut_head, 0, 0);
    pcPrimClear();
    for (light = (OutLight *)obj->work; light->light_no >= 0; light++) OutLightDraw1(light);
    pcPrimNoZWrite = 1;
    pcPrimDraw(ALPHA_ADD, PRIM_RECT_TEX, TEST_NEAR_PASS, 1, tex_head, -1.0f, -1.0f, 0, PC_Z_OF_POINTS, 1, PC_SPACE_PS2);
    pcPrimNoZWrite = 0;
}

// XBOX 0x0014c200 PC 0x0054e4a0
sfCharacter *RoomOutSideCarCreateAmbulance(void)
{
    sfObj *optr = CreateDemoCar(CAR_AMBULANCE);
    if (!optr) return 0;
    return (sfCharacter *)optr->work_pt0;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
