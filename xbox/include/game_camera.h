/* sh4/game/gamemain/camera: the cameras of the game. Henry's flat and the tunnel have a first-person camera (game_camera_3ldk.c); everywhere else the
   camera follows the player as the stage's data says (game_camera_another*.c; the data: another_cam_data/). Fixed cameras of single places are
   events (event_camera.c, CAM_... in scene_obj_data.h), and in a demo the demo's own camera is used.
   Goes with it: camera_funcs.h, the table of the two cameras; camera_3ldk_work.h, the state of the first.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H
#include "player.h"              /* also gamemain.h */
#include "sg_camera.h"           /* sgMatrixPtr */

/* ---------------------------------------------------------------- filter_camera_move.c: how a camera moves and turns smoothly */

void FilterCameraMove_MakeMatrixRotZAxis2Vec(float Mat[4][4], float *TgtDirVec);
void FilterCameraMove_MakeCamSpeedByControleCircle(float *ControlSpd, float *ChkPos, float *ChkPosSpd, float MaxSpdVal, float *CntpetleCenterPos,
    float *CntfugalCenterPos, float StillCenterBackDist, float *PlayerMovedSpd, float CircleRadius, float ControlAngY, int FightingPoseFlag);
void FilterCameraMove_ViewSmooth(float *ViewVec, float *ViewOmegaVec, float *WatchTgtPos, float *CamPos, float MaxOmega, float RotAcclVal,
    float DragCoffForYaw);
void FilterCameraMove_CameraSmooth(float *CamSpd, float *CamPos, float *CamTgtPos, float MaxCamSpdConst, float StdAcclVal, float MaxAcclVal,
    float DragCoffForYaw);
void FilterCameraMove_SearchView(float *NewWatchPos, float *OrgWatchPos, float *CamPos, float SideAddAng, float UpAddAng);
void FilterCameraMove_MakeViewRotBaseMatrix(float ViewRotBaseMat[4][4], float ViewOrgAngX, float ViewOrgAngY);
int FilterCameraMove_LimitViewAngleXY(float *ViewVec, float MinAngX, float MaxAngX, float MinAngY, float MaxAngY, float AngRateX, float AngRateY,
    float ViewRotBaseMat[4][4]);
float FilterCameraMove_CalcAreaNearestPos(float *AreaNearestPos, float *ChkPos, float *LPos0XYZ, float *LPos1XYZ, float LRadius,
    unsigned int CylinderMode);

/* ---------------------------------------------------------------- game_camera.c: which camera a stage has */

void CameraInit(void);
int CameraInitScene(void);                      /* returns 1 and does nothing else */
void CameraMain(sfObj *obj);
float *CameraGetPos(void);

/* ---------------------------------------------------------------- game_camera_base.c: what the camera in the flat is built on. Of cambw only fov,
   focalLength, lookAtHeight and run are used, by game_camera_3ldk.c; gameW, playerW and up are only set, the other fields not even that */

typedef enum { CAMERA_3LDK_NORMAL = 3, CAMERA_3LDK_RAIL } _cameraTypes;
typedef struct {
    _cameraTypes type;                          /* 00 */
    _GAME_WORK *gameW;                          /* 04 */
    _PLAYER_WORK *playerW;                     /* 08 */
    void *camW;                                 /* 0c */
    void *uiW;                                  /* 10 */
    int numHitPolygons;                         /* 14 */
    sgVec4 pos;                                 /* 18 */
    sgVec4 prvPos;                              /* 28 */
    sgVec4 lookAt;                              /* 38 */
    sgVec4 prvLookAt;                           /* 48 */
    sgVec4 up;                                  /* 58 */
    sgVec4 trgPos;                              /* 68 */
    sgVec4 trgLookat;                           /* 78 */
    sgVec4 rot;                                 /* 88 */
    float ratio;                                /* 98 */
    float lookAtRatio;                          /* 9c */
    float focalLength;                          /* a0 */
    float lookAtHeight;                         /* a4 */
    float fov;                                  /* a8 */
    int run;                                    /* ac 1: Camera3ldkMain works; set at its start, and never 0 again */
} _cameraBaseWork;                              /* 0xb0 bytes */
extern _cameraBaseWork cambw;
extern const sgVec4 CAM_BASE_UP;        /* XBOX: a constant (0x204e40); see game_camera_base.c */
_cameraBaseWork *camBaseInit(void);
void camBaseMakeLookAt(float *dst, float *rot, float len);

/* ---------------------------------------------------------------- game_camera_3ldk.c: the camera in Henry's flat: his eyes */

typedef enum { CAM3_STEP_NORMAL, CAM3_STEP_AUTOFOCUS, CAM3_STEP_RESET, CAM3_STEP_STOP } _cam3Step;     /* the last two are not used */
typedef struct {
    _cam3Step step;                             /* 00 */
    sgMat4 mtx;                                 /* 04 the camera's place and direction */
    sgVec4 rot;                                 /* 44 the direction as angles, of the last frame */
    sgVec4 lookat;                              /* 54 set, never read */
    int run;                                    /* 64 not used */
    int forceRotate;                            /* 68 set, never read: nobody calls cam3IsForceRotate */
} _cam3Work;                                    /* 0x6c bytes */
/* cam3_work itself: camera_3ldk_work.h */
extern int pcCamera3ldkRotTaken;                /* 1: the camera has made the turn from prev_rot to rot, so prev_rot may be set again */

/* "AF", autofocus: the camera turns to things that can be looked at */
typedef struct {                                /* something the player can look at */
    int id;                                     /* 00 set, never read */
    sfObj *obj;                                 /* 04 */
    float dot;                                  /* 08 cosine to the middle of the view: -1 is the middle */
    float v_dot;                                /* 0c not used */
    int disable;                                /* 10 1: it has had its turn; new in every frame, so without effect */
    int valid;                                  /* 14 1: this place of the list is taken */
} _cam3AFItem;
typedef struct {                                /* the things of this frame (event/afobj_entry.c gives them) */
    _cam3AFItem items[128];                     /* 000 */
    _cam3AFItem *focusItem;                     /* c00 the thing nearest to the middle of the view; 0 between two frames */
    _cam3AFItem *prvFocusItem;                  /* c04 always 0, see cam3AFSetFocusItem */
    sfObj *preObj;                              /* c08 set, never read */
    int itemNum;                                /* c0c */
    int lockedObjID;                            /* c10 only ever set to -1, never read */
    int lock;                                   /* c14 1: the camera turns to focusItem */
    int finish;                                 /* c18 1 for the frame in which it has got there: the thing's event begins */
    int cancel;                                 /* c1c 1: ends the focus in the next frame */
} _cam3ldkAF;
extern _cam3ldkAF cam3_afwork;

void Camera3ldkInit(void);
void Camera3ldkMain(sfObj *obj);
void Camera3ldkForcePos(float *pos);
float Camera3ldkGetHeight(void);
float *Camera3ldkGetRot(void);
void Camera3ldkLookAt(float *tgt);
void Camera3ldkAFSearch(sfObj *obj);
int Camera3ldkAFEjectItem(sfObj *obj);
void Camera3ldkAFCancel(void);
int Camera3ldkAFCheckItemDistance(_ObjHitData *hitdt);
int Camera3ldkAFCheckItemInSight(_ObjHitData *hitdt);

/* ---------------------------------------------------------------- game_camera_3ldk_evnt.c: events that turn the camera in the flat */

int Camera3ldkEventMain(void);
int Camera3ldkEventIsActive(void);              /* 1: the autofocus does the last part of a turn to an event's target; the first part
                                                   does not count */
void Camera3ldkEventInit(void);
void Camera3ldkEventSceneEnd(void);

/* ---------------------------------------------------------------- game_camera_another.c: the camera of all other stages ("another" than the flat's)

   A scene is divided into camera areas (CamDriveArea): while the player is in one, the camera moves as that area says. */

typedef struct {                                /* all within Radius of a line */
    float Pos0XYZ[3];                           /* 00 */
    float Pos1XYZ[3];                           /* 0c */
    float Radius;                               /* 18 */
    float CylinderMode;                         /* 1c not 0: flat ends */
} CamLineArea;
typedef struct {
    float WatchPlayerY;                         /* 0 */
    float ViewOrgAngXY[2];                      /* 4 */
} CamMakeView;
typedef struct {
    float LimOfsAngWidthXY[2];                  /* 0 */
    float LimAngMvRateXY[2];                    /* 8 */
} CamLimitView;

/* the ways a camera can move, and what each is told */
enum { CAM_MV_UNKNOWN, CAM_MV_CHASE, CAM_MV_LIMIT_ANGLE, CAM_MV_CIRCUM, CAM_MV_CMPRX_CIRCUM, CAM_MV_MAX };
typedef struct { int UseViewLimitFlag; } CamMvUnknownArg;
typedef struct {                                /* follows the player */
    CamLineArea CamMoveArea;                    /* 00 */
    CamMakeView MakeView;                       /* 20 */
    float ControlCamCircleRadius;               /* 2c */
    float ControlCamCircleFwdOffset;            /* 30 */
    float Player2CamY;                          /* 34 */
} CamMvChaseArg;
typedef struct {                                /* looks from one side */
    CamLineArea CamMoveArea;                    /* 00 */
    float Watch2CamVecXYZ[3];                   /* 20 */
    CamMakeView MakeView;                       /* 2c */
    CamLimitView LimView;                       /* 38 */
    float L2ChgType;                            /* 48 L2_CHG_... (game_camera_another_lim_angle.c): what the player's camera button does */
} CamMvLimitAngleArg;
typedef struct {                                /* moves on a circle */
    float CenterPosXZ[2];                       /* 00 */
    float Radius;                               /* 08 */
    float Cam2PlayerArcDist;                    /* 0c */
    float CamYMode;                             /* 10 */
    float CamY;                                 /* 14 */
    float WatchPlayerY;                         /* 18 */
    float ViewOrgAngX;                          /* 1c */
    float WatchOfs2CenterDist;                  /* 20 */
} CamMvCircumArg;
typedef struct {                                /* moves on a circle while the player walks round another */
    sgVec4 RailCenterPos;                       /* 00 */
    sgVec4 MkCharaAngPos;                       /* 10 */
    float OrgCharaAng;                          /* 20 */
    float OrgRailAng;                           /* 24 */
    float DiffChara2RailAngRate;                /* 28 */
    float RailRadius;                           /* 2c */
    float ZoomUpDist;                           /* 30 */
    float WatchPlayerY;                         /* 34 */
} CamMvCmprxCircumArg;
typedef union {
    float Data[20];
    CamMvUnknownArg Unknown;
    CamMvChaseArg Chase;
    CamMvLimitAngleArg LimAngle;
    CamMvCircumArg Circum;
    CamMvCmprxCircumArg CmprxCircum;
} CamMoveArgUnion;                              /* 0x50 bytes */

typedef struct {
    char Name[16];                              /* 00 */
    unsigned short DataNo;                      /* 10 */
    union {
        float InputDriveArea[8];
        CamLineArea DriveArea;
    } u;                                        /* 14 where the player must be; nameless in the prototype */
    int CamMvType;                              /* 34 CAM_MV_... */
    float CamViewAng;                           /* 38 */
    float ColideCamRadius;                      /* 3c */
    CamMoveArgUnion CamMvArg;                   /* 40 */
    unsigned char AreaPriority;                 /* 90 */
    unsigned short AreaBit;                     /* 92 */
    unsigned short ConvineCamMvAreaBit;         /* 94 areas the camera may also move in */
    unsigned short JumpCamMvAreaBit;            /* 96 areas to which the camera jumps */
    unsigned short InhibitChgAreaBit;           /* 98 */
    int (*UseThisCheckFunc)(void);              /* 9c */
    float DistFromControlPos;                   /* a0 */
    float NearestLinePosXYZ[3];                 /* a4 */
} CamDriveArea;                                 /* 0xb0 bytes */

typedef struct {                                /* an area taken from elsewhere: turned and moved */
    CamDriveArea *pSrcArea;                     /* 00 */
    float SrcRotCenterXYZ[3];                   /* 04 */
    float AfterRotAddXYZ[3];                    /* 10 */
    float RotAngY;                              /* 1c */
    short NegX_Flag;                            /* 20 */
    short NegZ_Flag;                            /* 22 */
} CamAreaRefInfo;                               /* 0x24 bytes */

typedef enum { CSD_NULL, CSD_DIRECT, CSD_REFFER } CamSceneDataType;
typedef struct {
    int StageNo;                                /* 00 */
    int SceneNo;                                /* 04 */
    union {
        void *DataAry;
        CamDriveArea *DriveAreaAry;             /* CSD_DIRECT */
        CamAreaRefInfo *AreaRefInfoAry;         /* CSD_REFFER */
    } u;                                        /* 08 nameless in the prototype */
    int DriveAreaNum;                           /* 0c */
    CamSceneDataType Type;                      /* 10 */
} CamSceneData;                                 /* 0x14 bytes */

typedef struct {
    void (*SceneInitFunc)(void);                /* 0 */
    void (*ChgTypeInitFunc)(CamDriveArea *, int);       /* 4 */
    void (*main_func)(CamDriveArea *);          /* 8 */
} CamMvFuncInfo;

typedef struct {
    int DebugCamMode;                           /* 000 */
    int FirstCamJumpTimes;                      /* 004 */
    int SceneNo;                                /* 008 */
    CamSceneData *pCamScene;                    /* 00c */
    sgVec4 SceneOrgWPos;                        /* 010 */
    int CamUseDataNo;                           /* 020 */
    sgMat4 KeepCamMat;                          /* 024 */
    sgVec4 KeepPadFwdVec;                       /* 064 */
    float KeepFwdVecDownTimer;                  /* 074 */
    float KeepAnalogPadLX;                      /* 078 */
    float KeepAnalogPadLY;                      /* 07c */
    sgVec4 ControlPos;                          /* 080 */
    sgVec4 PrevPlayerPos;                       /* 090 */
    CamDriveArea *pUseArea;                     /* 0a0 */
    CamMvFuncInfo CamMvFuncInfoAry[CAM_MV_MAX]; /* 0a4 */
    int UseCamMvAreaNum;                        /* 0e0 */
    CamDriveArea *pUseCamMvAreaAry[16];         /* 0e4 */
    float PlayerMoveRate;                       /* 124 */
    float EileenLookSubTimer;                   /* 128 */
} CameraAnotherWork;                            /* 0x12c bytes */

void CameraAnotherStageInit(void);
int CameraAnotherSceneInit(void);
void CameraAnotherMain(sfObj *obj);
float CameraAnotherByPlayerMoveRate_AdjViewAngRate(CamDriveArea *pUseArea);
int CameraAnotherAdjustCameraInLineArea(float *AdjCamMvVec, float *CamPos);

/* ---------------------------------------------------------------- the five ways to move. ChangeTypeInit: this way begins; Chg1FrameMode 1:
   the camera jumps to its new place, 0: it moves there. Main: every frame */

void GameCameraUnknown_SceneInit(void);         /* game_camera_another_unknown.c */
void GameCameraUnknown_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode);
void GameCameraUnknown_Main(CamDriveArea *pArea);
void GameCameraChase_SceneInit(void);           /* game_camera_another_chase.c */
void GameCameraChase_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode);
void GameCameraChase_Main(CamDriveArea *pArea);
void ChaseAdjustCamTgtMoveFunc(float *MvVec, float *CamPos, float MaxMvLen);
void GameCameraLimAngle_SceneInit(void);        /* game_camera_another_lim_angle.c */
void GameCameraLimAngle_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode);
void GameCameraLimAngle_Main(CamDriveArea *pArea);
void GameCameraCircum_SceneInit(void);          /* game_camera_another_circum.c */
void GameCameraCircum_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode);
void GameCameraCircum_Main(CamDriveArea *pArea);
void GameCameraCmprxCircum_SceneInit(void);     /* game_camera_another_cmprx_circum.c */
void GameCameraCmprxCircum_ChangeTypeInit(CamDriveArea *pArea, int Chg1FrameMode);
void GameCameraCmprxCircum_Main(CamDriveArea *pArea);
int MzRoomBrightChkFunc(void);                  /* game_camera_event_check_func.c */

/* ---------------------------------------------------------------- game_camera_another_engine.c: moves the camera as the others ask, round
   walls and other obstacles */

void CameraEngine_StageInit(void);
int IntersectLineAndPlane(float *pDist, sgLine *pLine, sgPlane *pPlane);
unsigned int CameraEngine_BypassCameraUseFlag(void);
void CameraEngine_SetBypassCamera(float *CamPos, float *WatchPos, float ViewAng);
void CameraEngine_SetBypassCameraByAngle(float *CamPos, float AngX, float AngY, float ViewAng);
void CameraEngine_SetBypassCameraRoll(float RollAng);
void CameraEngine_SetCameraHitRadius(float CameraHitRadius);
float CameraEngine_GetCameraHitRadius(void);
float CameraEngine_SetCameraCeilingKeepDist(float CeilingKeepDist);             /* these give what was set before */
float CameraEngine_SetCameraFloorKeepDist(float FloorKeepDist);
void *CameraEngine_SetAdjustCamTgtMoveFunc(void (*AdjCamTgtMvVecFunc)(float *, float *, float));
void CameraEngine_SetCameraMaxSpeed(float CamMaxSpd);
float CameraEngine_GetCameraMaxSpeed(void);
void CameraEngine_SetCameraAccel(float CamAccelVal);
void CameraEngine_GetCameraSpeed(float *Vec);
void CameraEngine_SetCameraPosition(float *Pos, unsigned int ContinueMvMode);
void CameraEngine_GetCameraTargetPosition(float *RealTgtPos);
void CameraEngine_GetCameraPosition(float *Pos);
float CameraEngine_SetControlAngY(float ControlAngY);
void CameraEngine_SetViewRotBaseMatrix(float ViewOrgAngX, float ViewOrgAngY);
#define CAM_NO_ANGLE_LIMIT 50.265484f           /* 16 pi: for the next function */
void CameraEngine_SetViewLimitAngleWidth(float LimAngWidthX, float LimAngWidthY);
void CameraEngine_SetViewLimitAngMoveRate(float ViewLimAngMvRateX, float ViewLimAngMvRateY);
void CameraEngine_SetWatchPosition(float *Pos, unsigned int ContinueMvMode);
void CameraEngine_GetViewVector(float *Vec);
void CameraEngine_GetCameraOmegaVector(float *OmegaVec);
void CameraEngine_SetRollAngle(float Ang, unsigned int TargetMode);
void CameraEngine_SetViewAngle(float Ang);
float CameraEngine_GetViewAngle(void);
sgMatrixPtr CameraEngine_CalcCameraMatrix(int HitCheckWarpedCircleFlag);

/* ---------------------------------------------------------------- another_cam_data.c */

int another_cam_dummy_func(int No);
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
