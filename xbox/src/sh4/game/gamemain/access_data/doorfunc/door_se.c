/* sh4/game/gamemain/access_data/doorfunc/door_se.c: the sounds of the doors, by what a door is made of */
#define NO_PC_FLOATS                    /* XBOX: this file's variables begin at 0x2c33b0, without the three numbers of sh4.h in front of them */
#include "gamemain.h"
#include "sys_sound.h"

/* number of the sound for opened, closed, broken, unlocked, locked; 0: none */
static int door_se_tbl_wood[DOOR_SE_KIND_MAX] = {
    SE_WOOD_DOOR_OPEN, SE_WOOD_DOOR_CLOSE, SE_WOOD_DOOR_BROKEN, SE_WOOD_DOOR_UNLOCK, SE_WOOD_DOOR_LOCKED
};
static int door_se_tbl_steel[DOOR_SE_KIND_MAX] = {
    SE_STEEL_DOOR_OPEN, SE_STEEL_DOOR_CLOSE, SE_STEEL_DOOR_BROKEN, SE_STEEL_DOOR_UNLOCK, SE_STEEL_DOOR_LOCKED
};
static int door_se_tbl_elevator[DOOR_SE_KIND_MAX] = { SE_ELEVATOR_DOOR_OPEN, SE_ELEVATOR_DOOR_CLOSE, 0, 0, 0 };
static int door_se_tbl_lattice[DOOR_SE_KIND_MAX] = { SE_LATTICE_DOOR_OPEN, SE_LATTICE_DOOR_CLOSE, 0, 0, 0 };
static int door_se_tbl_big[DOOR_SE_KIND_MAX] = { SE_BIG_DOOR_OPEN, SE_BIG_DOOR_CLOSE, 0, 0, 0 };
static int door_se_tbl_train[DOOR_SE_KIND_MAX] = { SE_TRAIN_DOOR_OPEN, SE_TRAIN_DOOR_CLOSE, 0, 0, 0 };
static DOOR_MAT close_door_se_force_call_mat;   /* the material for DoorSeCallCloseReserve */

// XBOX 0x000fec50 PC 0x004fc850
static int DoorSeGetMatKind(DOOR_MAT mat, DOOR_SE_KIND kind)
{
    int se;

    switch (mat) {
    case DOOR_MAT_STEEL: se = door_se_tbl_steel[kind]; break;
    case DOOR_MAT_WOOD: se = door_se_tbl_wood[kind]; break;
    case DOOR_MAT_ELEVATOR: se = door_se_tbl_elevator[kind]; break;
    case DOOR_MAT_KOSHI: se = door_se_tbl_lattice[kind]; break;
    case DOOR_MAT_LARGE: se = door_se_tbl_big[kind]; break;
    case DOOR_MAT_TRAIN: se = door_se_tbl_train[kind]; break;
    default: se = 0; break;
    }
    return se;
}

static int DoorSeGet(int sn, int dn, DOOR_SE_KIND kind)
{
    int *door = GameSceneLinkGetDoor(sn, dn);
    DOOR_MAT mat;
    if (!door) return 0;
    mat = GameSceneLinkDoorMaterial(door);
    return DoorSeGetMatKind(mat, kind);
}

static void DoorSeCall(int sn, int dn, DOOR_SE_KIND kind)
{
    int se = DoorSeGet(sn, dn, kind);
    if (se) sfSeSysCallEx(se);
}

// XBOX 0x000fecb0 PC 0x004fc8b0
void DoorSeCallOpen(int sn, int dn) { DoorSeCall(sn, dn, DOOR_SE_KIND_OPEN); }

// XBOX 0x000fecf0 PC 0x004fc8f0
void DoorSeCallClose(int sn, int dn)
{
    int se;

    if (!gamew.close_door_se_reserve) {
        DoorSeCall(sn, dn, DOOR_SE_KIND_CLOSE);
    } else {
        se = DoorSeGetMatKind(close_door_se_force_call_mat, DOOR_SE_KIND_CLOSE);
        sfSeSysCallEx(se);
    }
}

// XBOX 0x000fed50 PC 0x004fc950
void DoorSeCallBroken(int sn, int dn) { DoorSeCall(sn, dn, DOOR_SE_KIND_BROKEN); }

// XBOX 0x000fed90 PC 0x004fc990
void DoorSeCallKeyUnLock(int sn, int dn) { DoorSeCall(sn, dn, DOOR_SE_KIND_KEY_UNLOCK); }

// XBOX 0x000fedd0 PC 0x004fc9d0
void DoorSeCallKeyLock(int sn, int dn) { DoorSeCall(sn, dn, DOOR_SE_KIND_KEY_LOCK); }

// XBOX 0x000fee10 PC 0x004fca10
void DoorSeCallCloseDisable(void) { gamew.close_door_se_disable = 1; }

/* the next scene begins with the sound of a door of this material closing, whatever door it was */
// XBOX 0x000fee20 PC 0x004fca20
void DoorSeCallCloseReserve(DOOR_MAT mat)
{
    close_door_se_force_call_mat = mat;
    gamew.close_door_se_reserve = 1;
}

// XBOX 0x000fee40 PC 0x004fca40
void DoorSeCallOpenInstantly(DOOR_MAT mat)
{
    int se = DoorSeGetMatKind(mat, DOOR_SE_KIND_OPEN);
    sfSeSysCallEx(se);
    close_door_se_force_call_mat = mat;
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
