/* An older way to go from scene to scene, before the doors of scene_doors.h: tables of the places where a scene can be left, and of the places
   where the player then stands. Nothing in the program reads them any more. The prototype's player.c lists the table start_tbl; the rest it does
   not have, and all other names here are ours. What the fields mean follows from the numbers: most of the pairs of scenes have a door in the
   later tables (scene_door_*.c) too, and next_pos stays inside the next scene's list of places in 92 of 93 entries (not from subway scene 20 to
   14, whose list has three). The doors that the game uses: scene_doors.h. */
#ifndef SCENE_ACCESS_H
#define SCENE_ACCESS_H

enum {
    ACCESS_END,                                 /* ends a list */
    ACCESS_DOOR,                                /* from and to are the two ends of a door in a wall */
    ACCESS_PASSAGE,                             /* two corners of an area on the floor */
    ACCESS_3,                                   /* only between the scenes 10, 11 and 12 of the subway world; now ordinary doors */
    ACCESS_4                                    /* leads nowhere (scene 0), or to scenes whose own lists are empty */
};
typedef struct {
    int type;                                   /* 00 ACCESS_... */
    int pad;                                    /* 04 always 0 */
    int next_scene;                             /* 08 */
    int next_pos;                               /* 0c the place in that scene's list of SceneStartPos */
    float from[4];                              /* 10 the fourth number is 0, here and below */
    float to[4];                                /* 20 all 0 in 32 entries, which give only one point */
} SceneAccess;                                  /* 0x30 bytes */
typedef struct { float x, y, z, rot; } SceneStartPos;           /* rot: where the player looks to. The fields are the prototype's */

/* for each scene of a stage from 1: its list (access_data/scene_access_*.c and scene_start_*.c) */
extern SceneAccess *scene_access_rl[], *scene_access_sb[], *scene_access_ie[], *scene_access_hs[];
extern SceneStartPos *scene_start_rl[], *scene_start_sb[], *scene_start_ie[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
