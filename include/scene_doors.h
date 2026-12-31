/* The doors of a stage: the tables of sh4/game/gamemain/access_data/scene_door, read by game_scenelink.c; all other files ask GameSceneLink... in
   gamemain.h. Which doors are locked: LockDoor there. The names of the types are ours, the fields the developers'. */
#ifndef SCENE_DOORS_H
#define SCENE_DOORS_H
typedef struct {
    float bmin[3];                              /* 00 the door's box; its floor line runs from the corner bmin to bmax */
    unsigned char door_no;                      /* 0c from 1 */
    unsigned char scene_no;                     /* 0d the scene this side of the door is in */
    short door_type;                            /* 0e DOOR_TYPE_... */
    float bmax[3];                              /* 10 */
    unsigned char door_material;                /* 1c DOOR_MAT_... */
    unsigned char pad1[3];
    float start_position[3];                    /* 20 where the player stands after coming through */
    float start_direction[3];                   /* 2c */
} SceneDoor;                                    /* 0x38 bytes */
typedef struct {
    unsigned char n_doors;                      /* 00 */
    unsigned char pad[3];
    SceneDoor doors[1];                         /* 04 as many as n_doors */
} SceneDoors;
typedef int (*DoorFunc)(int scene_no, int next_scene_no);       /* asked before the player goes through; -1: no */
typedef struct {                                /* offsets on the PS2, pointers on the PC */
    unsigned int n_scenes;                      /* 00 */
    int n_doorlinks;                            /* 04 */
    char (*doorlinks)[2];                       /* 08 for each door number from 1: the two scenes it joins */
    DoorFunc *call_functions;                   /* 0c the same; 0: no function. A lock (LockDoor) can still keep the door shut */
    SceneDoors *scenes[1];                      /* 10 for each scene from 1; 0: no doors */
} StageDoors;
#define SCENE_DOORS(n) struct { unsigned char n_doors; SceneDoor doors[n]; }      /* a SceneDoors with n doors */
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
