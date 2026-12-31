/* sh4/game/objs/game_objhit.c: is the player where an object can be used, picked up or started? Each such object has a place (_ObjHitData in
   game_objs.h), made from the scene's list by ObjHitSetData. ObjHitPlayerHitCheckDefault asks whether the player is at it: for the events in
   every frame (EventTriggerCheckCommon), and for the fixed cameras (event_camera.c).

   The place's type says how that is asked (oh_hitcheck_main), its attr what else is needed: that he is turned toward the object, that he stands in
   front of it, that the action button is pressed. */
#include "gamemain.h"
#include "game_camera.h"
#include "camera_3ldk_work.h"   /* ORDER: its cam3_work stands among this file's variables, though nothing here uses it */

static float check_fan_rad;                     /* OBJ_HIT_ATTR_RANGE: how far the player may be turned away from the object, to either side */
static float player_dist;                       /* set to -1, never read */
static float check_front_rad;                   /* OBJ_HIT_ATTR_FRONT: how far he may look aside. Meant as an angle, used as 1 - cosine */
static sfObj *hitcheck_obj;                     /* the object being checked */

#define PLAYER_HEIGHT METER(2.0f)

/* Returns 1 if the heights a0 to a1 and b0 to b1 meet. a0 and b0 are the lower ends, the larger numbers.
   XBOX: it returns a float, which check_cube_range turns into a whole number (cvttss2si at 0x12b493). It has no place of its own (PC 0x0052b8d0):
   the Xbox compiler put it into its two users. */
static float check_height(float a0, float a1, float b0, float b1)
{
    if ((a0 >= b0 && a1 <= b0) || (a0 >= b1 && a1 <= b1) || (b0 >= a0 && b1 <= a0) || (b0 >= a1 && b1 <= a1)) return 1.0f;
    return 0.0f;
}

/* XBOX: no place of its own (PC 0x0052b960): the Xbox compiler put it into oh_hitcheck_cylinder, its one user. */
static int check_cylinder_range(float *p, float *cp, float cr, float ch)
{
    int check;
    float a, b;

    check = check_height(cp[1], cp[1] - ch, p[1], p[1] - PLAYER_HEIGHT);
    if (check) {
        check = 0;
        a = p[0] - cp[0];
        b = p[2] - cp[2];
        if (a * a + b * b < cr * cr) check = 1;
    }
    return check;
}

/* cp is the middle of the cube's floor. It is turned by dir_rad about the y axis; p is inside if it is on the inner side of all four walls. */
// XBOX 0x0012b430 PC 0x0052b9d0
static int check_cube_range(float *p, float *cp, float w, float h, float d, float dir_rad)
{
    int check;
    sgVec4 p0, p1, p2, p3;

    check = check_height(cp[1], cp[1] - h, p[1], p[1] - PLAYER_HEIGHT);
    if (check) {
        sgVectorSet(p0, -(w / 2.0f), 0.0f, -(d / 2.0f), 0.0f);
        sgVectorSet(p1, -(w / 2.0f), 0.0f, d / 2.0f, 0.0f);
        sgVectorSet(p2, w / 2.0f, 0.0f, d / 2.0f, 0.0f);
        sgVectorSet(p3, w / 2.0f, 0.0f, -(d / 2.0f), 0.0f);
        {
            sgMat4 m;
            sgVec4 rot = { 0.0f, dir_rad, 0.0f };   /* XBOX: three numbers; the program fills the fourth with a whole 0 */

            sgMatrixFromEulerZYX(m, rot);
            sgMatrixMulVector(p0, m, p0);
            sgMatrixMulVector(p1, m, p1);
            sgMatrixMulVector(p2, m, p2);
            sgMatrixMulVector(p3, m, p3);
        }
        sgVectorAdd(p0, p0, cp);
        sgVectorAdd(p1, p1, cp);
        sgVectorAdd(p2, p2, cp);
        sgVectorAdd(p3, p3, cp);
        check = 0;
        if ((p0[0] - p1[0]) * (p[2] - p1[2]) - (p0[2] - p1[2]) * (p[0] - p1[0]) >= 0.0f
            && (p1[0] - p2[0]) * (p[2] - p2[2]) - (p1[2] - p2[2]) * (p[0] - p2[0]) >= 0.0f
            && (p2[0] - p3[0]) * (p[2] - p3[2]) - (p2[2] - p3[2]) * (p[0] - p3[0]) >= 0.0f
            && (p3[0] - p0[0]) * (p[2] - p0[2]) - (p3[2] - p0[2]) * (p[0] - p0[0]) >= 0.0f) {
            check = 1;
        }
    }
    return check;
}

/* Returns 1 if the player is turned toward trg, or not more than fan_rad away from it. */
// XBOX 0x0012b6e0 PC 0x0052bc40
static int check_player_range_xz(float *trg, float fan_rad)
{
    sgVec4 ppos;
    sgVec4 sub;
    float rad;
    _PLAYER_WORK *p = PlayerGetCurrentWork();

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVectorSub(sub, trg, ppos);
    sgVector3Normalize(sub, sub);
    sgVu0SendMicroCode();
    rad = sgMathAngleRegulateF(sgMathAtan2F(sub[0], sub[2]) - p->rot[1]);
    if (fan_rad >= rad && -fan_rad <= rad) return 1;
    return 0;
}

/* Returns 1 if the player looks against dir_rad, the direction in which the object faces.

   BUG (original), here and in the next function: front_rad is an angle, but it is compared as 1 - cosine. So the 15 degrees of
   ObjHitPlayerHitCheckDefault let him look 42 degrees aside, and the 7.5 of the callers of ObjHitCheckFrontFocus let him stand 30 degrees aside. */
// XBOX 0x0012b780 PC 0x0052bd00
static int check_player_front_xz(float dir_rad, float front_rad)
{
    _PLAYER_WORK *p = PlayerGetCurrentWork();
    sgVec4 trgdir;
    sgVec4 pdir;
    float dot;

    CalcDirvectorUnitXZ_Radian(trgdir, dir_rad);
    CalcDirvectorUnitXZ_Radian(pdir, p->rot[1]);
    dot = sgVectorDot(trgdir, pdir);     /* XBOX: a call (0x27f50, see sg_math.h); the PC has it in place */
    if (dot <= front_rad - 1.0f) return 1;
    return 0;
}

/* The same for where he stands, whichever way he looks: returns 1 if he is on the side of trgpos that dir_rad points to. */
// XBOX 0x0012b7e0 PC 0x0052bd80
static int check_player_front_xz_focus(float *trgpos, float dir_rad, float front_rad)
{
    _PLAYER_WORK *p = PlayerGetCurrentWork();   /* not used, but the program makes the call */
    sgVec4 trgdir;
    float dot;
    sgVec4 ppos;
    sgVec4 sub;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    CalcDirvectorUnitXZ_Radian(trgdir, dir_rad);
    CalcDirvectorUnitXZ_V2V(sub, trgpos, ppos);
    dot = sgVectorDot(trgdir, sub);
    if (dot <= front_rad - 1.0f) return 1;
    return 0;
}

/* ---------------------------------------------------------------- one function for each type of place. Each returns 1 if the player is there */

// XBOX 0x0012b850 PC 0x0052be10
static int oh_hitcheck_cylinder(_ObjHitData *hitdt)
{
    sgVec4 ppos;
    sgVec4 trg;
    int chk = 0;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVector3Copy(trg, hitdt->pos);
    if (check_cylinder_range(ppos, trg, hitdt->u.cl.r, hitdt->u.cl.h)) {
        chk = 1;
        if (hitdt->attr & OBJ_HIT_ATTR_RANGE) {
            if (!check_player_range_xz(trg, check_fan_rad)) chk = 0;
        }
        if (hitdt->attr & OBJ_HIT_ATTR_FRONT) {
            if (!check_player_front_xz(hitdt->rot, check_front_rad)) chk = 0;
        }
    }
    return chk;
}

// XBOX 0x0012b960 PC 0x0052bec0
static int oh_hitcheck_cube(_ObjHitData *hitdt)
{
    sgVec4 ppos;
    sgVec4 trg;
    int chk = 0;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVector3Copy(trg, hitdt->pos);
    if (check_cube_range(ppos, trg, hitdt->u.cb.w, hitdt->u.cb.h, hitdt->u.cb.d, hitdt->rot)) {
        chk = 1;
        if (hitdt->attr & OBJ_HIT_ATTR_RANGE) {
            if (!check_player_range_xz(trg, check_fan_rad)) chk = 0;
        }
        if (hitdt->attr & OBJ_HIT_ATTR_FRONT) {
            if (!check_player_front_xz(hitdt->rot, check_front_rad)) chk = 0;
        }
    }
    return chk;
}

// XBOX 0x0012ba10 PC 0x0052bf70
static int oh_hitcheck_sphere(_ObjHitData *hitdt)
{
    sgVec4 ppos;
    sgVec4 trg;
    int chk = 0;
    float wx, wy, wz;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVector3Copy(trg, hitdt->pos);
    wx = ppos[0] - trg[0];
    wy = ppos[1] - trg[1];
    wz = ppos[2] - trg[2];
    if (wx * wx + wy * wy + wz * wz <= hitdt->u.sp.r * hitdt->u.sp.r) {
        chk = 1;
        if (hitdt->attr & OBJ_HIT_ATTR_RANGE) {
            if (!check_player_range_xz(trg, check_fan_rad)) chk = 0;
        }
        if (hitdt->attr & OBJ_HIT_ATTR_FRONT) {
            if (!check_player_front_xz(hitdt->rot, check_front_rad)) chk = 0;
        }
    }
    return chk;
}

/* In the flat: the camera has turned to the object, after the player pressed the button (game_camera_3ldk.c). */
// XBOX 0x0012bae0 PC 0x0052c040
static int oh_hitcheck_focus(_ObjHitData *hitdt)
{
    sfObj *obj;

    if (!cam3_afwork.finish) return 0;
    obj = cam3_afwork.focusItem ? cam3_afwork.focusItem->obj : 0;
    if (hitcheck_obj != obj) return 0;
    return 1;
}

/* The door he stands at and looks at now (GameAccessCheck, game_common.c); cleared in every frame. That is why FRONT, which many of these places have,
   is not asked for here. */
static __inline int oh_hitcheck_door(_ObjHitData *hitdt) { return hitdt->u.dr.num == gamew.player_touch_door_no; }

/* In the flat: the place is near the camera and in the middle of the screen. The lists use it where an item is to be used. */
// XBOX 0x0012bda0 PC 0x0052c300
static int oh_hitcheck_near_center(_ObjHitData *hitdt)
{
    if (ObjHitAttr(hitcheck_obj) & OBJ_HIT_ATTR_FRONT) {
        if (!ObjHitCheckFrontFocus(hitcheck_obj, RAD(7.5f))) return 0;
    }
    if (!Camera3ldkAFCheckItemDistance(hitdt)) return 0;
    if (!Camera3ldkAFCheckItemInSight(hitdt)) return 0;
    return 1;
}

/* Returns 1 if the player is within 6 m of the place. A quick test before the exact ones; a cylinder or a cube cannot reach further than that. */
// XBOX 0x0012bb20 PC 0x0052c080
static int oh_hitcheck_playerdistcheck(_ObjHitData *hitdt)
{
    sgVec4 ppos;
    sgVec4 trg;
    int ret = 0;
    sgVec4 sub;

    PlayerGetPos(ppos, PlayerGetCurrentType());
    sgVector3Copy(trg, hitdt->pos);
    sub[0] = ppos[0] - trg[0];
    sub[0] *= sub[0];
    sub[1] = ppos[1] - trg[1];
    sub[1] *= sub[1];
    sub[2] = ppos[2] - trg[2];
    sub[2] *= sub[2];
    if (sub[0] + sub[1] + sub[2] <= 1440000.0f) ret = 1;
    return ret;
}

// XBOX 0x0012bdf0 PC 0x0052c350
static int oh_hitcheck_main(_ObjHitData *hitdt)
{
    int hit;

    switch (hitdt->type) {
    case OBJ_HIT_NEAR_CENTER:
    case OBJ_HIT_FOCUS:
    case OBJ_HIT_CUBE:
    case OBJ_HIT_CYLINDER:
        if (!oh_hitcheck_playerdistcheck(hitdt)) return 0;
        break;
    }
    hit = 0;
    switch (hitdt->type) {
    case OBJ_HIT_CYLINDER: hit = oh_hitcheck_cylinder(hitdt); break;
    case OBJ_HIT_CUBE: hit = oh_hitcheck_cube(hitdt); break;
    case OBJ_HIT_SPHERE: hit = oh_hitcheck_sphere(hitdt); break;
    case OBJ_HIT_FOCUS: hit = oh_hitcheck_focus(hitdt); break;
    case OBJ_HIT_ALWAYS: hit = 1; break;
    case OBJ_HIT_DOOR: hit = oh_hitcheck_door(hitdt); break;
    case OBJ_HIT_NEAR_CENTER: hit = oh_hitcheck_near_center(hitdt); break;
    }
    return hit;
}

/* a pointer that is 0 (the top bits may mark the PS2's uncached memory) */
#define OH_NO_POINTER(p) (((unsigned int)(p) & 0x4fffffff) == 0)

/* Returns 1 if the player is at the place, or with OBJ_HIT_ATTR_NOT if he is not. With OBJ_HIT_ATTR_BUTTON always 0 unless he has just pressed the
   button and can act. It leaves check_fan_rad, check_front_rad and hitcheck_obj as they were last: who calls it directly (the refrigerator) must do
   without them. */
// XBOX 0x0012bea0 PC 0x0052c410
int ObjHitPlayerHitCheckHitdt(_ObjHitData *hitdt)
{
    int hit;

    player_dist = -1.0f;
    if (OH_NO_POINTER(hitdt)) return 0;

    if (hitdt->attr & OBJ_HIT_ATTR_BUTTON) {
        if (!PlayerInfoAccessReady()) return 0;
        if (DemoPlayFlag()) {
            if (!DemoHalfDemo()) return 0;
        }
        if (!sfFilterAutoFadeCheckEnd() || !sfFilterAutoFadeCheckFadeNone()) return 0;
        if (!GamePadChkTrg(0, KEY_EVENT_TRG)) return 0;
    }
    hit = oh_hitcheck_main(hitdt);
    if (hitdt->attr & OBJ_HIT_ATTR_NOT) hit = !hit;
    return hit;
}

static __inline void ObjHitSetCheckFanrot(float rot) { check_fan_rad = rot; }
static __inline void ObjHitSetCheckFrontrot(float rot) { check_front_rad = rot; }

/* The usual check, for the place of obj. */
// XBOX 0x0012bf20 PC 0x0052c490
int ObjHitPlayerHitCheckDefault(sfObj *obj)
{
    _ObjHitData *hitdt = (_ObjHitData *)obj->objhit_work;

    hitcheck_obj = obj;
    ObjHitSetCheckFanrot(RAD(75.0f));
    ObjHitSetCheckFrontrot(RAD(15.0f));
    return ObjHitPlayerHitCheckHitdt(hitdt);
}

/* Asks the object's own function (HIT_CHECK in the lists). Returns 1 if it has none, and 0 if it has no place at all. */
// XBOX 0x0012bba0 PC 0x0052c100
int ObjHitCheckFunc(sfObj *obj)
{
    _ObjHitData *hitdt = (_ObjHitData *)obj->objhit_work;
    int (*check_func)(void *);

    if (OH_NO_POINTER(hitdt)) return 0;
    check_func = hitdt->check_func;
    if (OH_NO_POINTER(check_func)) return 1;
    return check_func(obj);
}

/* Does the player stand in front of the object? range: see check_player_front_xz. */
// XBOX 0x0012bbd0 PC 0x0052c130
int ObjHitCheckFrontFocus(sfObj *obj, float range)
{
    _ObjHitData *hitdt = (_ObjHitData *)obj->objhit_work;
    return check_player_front_xz_focus(hitdt->pos, hitdt->rot, range);
}

/* Makes the object's place from the data it was put there with; which word of dmy is what: set_sdata in game_objset.c. With
   OBJ_HIT_ATTR_ITEM_SIZE the size is the usual one of an item; the item's number (id3) makes no difference (game_gi_para.c). */
// XBOX 0x0012bbf0 PC 0x0052c150
void ObjHitSetData(sfObj *obj)
{
    GameObjEventData *objdata = GameObjGetWorkEHit(obj);
    sgVec4 trans = { objdata->x, objdata->y, objdata->z, 1.0f };
    _ObjHitData *hitdt;

    if (objdata->dmy[OBJ_DMY_HIT_TYPE].si == OBJ_HIT_NONE) {
        obj->objhit_work = 0;
        return;
    }
    obj->objhit_work = sfObjWorkAllocate(obj, sizeof(_ObjHitData));
    hitdt = (_ObjHitData *)obj->objhit_work;
    hitdt->type = objdata->dmy[OBJ_DMY_HIT_TYPE].si;
    hitdt->attr = objdata->dmy[OBJ_DMY_HIT_ATTR].ui;
    hitdt->rot = objdata->dmy[OBJ_DMY_HIT_ROT].f;
    hitdt->check_func = objdata->dmy[OBJ_DMY_HIT_CHECK].pt;
    sgVectorCopy(hitdt->pos, trans);
    switch (hitdt->type) {
    case OBJ_HIT_CYLINDER:
        if (hitdt->attr & OBJ_HIT_ATTR_ITEM_SIZE) {
            hitdt->u.cl.r = GameGetItemParamClR(objdata->id3);
            hitdt->u.cl.h = GameGetItemParamClH(objdata->id3);
        } else {
            hitdt->u.cl.r = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
            hitdt->u.cl.h = objdata->dmy[OBJ_DMY_HIT_SIZE + 1].f;
        }
        break;
    case OBJ_HIT_CUBE:
        if (hitdt->attr & OBJ_HIT_ATTR_ITEM_SIZE) {
            hitdt->u.cb.w = GameGetItemParamCbW(objdata->id3);
            hitdt->u.cb.h = GameGetItemParamCbH(objdata->id3);
            hitdt->u.cb.d = GameGetItemParamCbD(objdata->id3);
        } else {
            hitdt->u.cb.w = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
            hitdt->u.cb.h = objdata->dmy[OBJ_DMY_HIT_SIZE + 1].f;
            hitdt->u.cb.d = objdata->dmy[OBJ_DMY_HIT_SIZE + 2].f;
        }
        break;
    case OBJ_HIT_SPHERE:
        if (hitdt->attr & OBJ_HIT_ATTR_ITEM_SIZE) hitdt->u.sp.r = GameGetItemParamSpR(objdata->id3);
        else hitdt->u.sp.r = objdata->dmy[OBJ_DMY_HIT_SIZE].f;
        break;
    case OBJ_HIT_FOCUS:                         /* the button was pressed when the camera began to turn, not now */
        hitdt->attr &= ~OBJ_HIT_ATTR_BUTTON;
        break;
    case OBJ_HIT_DOOR:
        hitdt->u.dr.num = objdata->dmy[OBJ_DMY_HIT_SIZE].si;
        break;
    }
}

// XBOX 0x0012bd80 PC 0x0052c2e0
int ObjHitType(sfObj *obj) { return ((_ObjHitData *)obj->objhit_work)->type; }
// XBOX 0x0012bd90 PC 0x0052c2f0
unsigned int ObjHitAttr(sfObj *obj) { return ((_ObjHitData *)obj->objhit_work)->attr; }
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
