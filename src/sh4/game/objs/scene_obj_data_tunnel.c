/* sh4/game/objs/scene_obj_data_tunnel.c: the objects of the tunnel between room 302 and the other stages. hole_ctrl.c says
   which scene leads where.
   scene_obj_data.h explains the words. The file's name is ours, after the developers' names of its lists. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_event.h"
#include "ev_tunnel0.h"
#include "scene_obj_data.h"

LIST_FIRST(scene_obj_data_tunnel_start, 1) /* gt01 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) EVENT_HIT_FUNCS POS(0.0f, 250.0f, -15000.0f) HIT(CUBE) CUBE(600.0f, 450.0f, 200.0f) EVENT(ev_tunnel0_gt01_first_exit)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt01_camera_demo)

SCENE(2)    /* gt02 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt02_camera_demo)

SCENE(3)    /* gt03 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt03_camera_demo)

SCENE(4)    /* gt04 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt04_camera_demo)

SCENE(5)    /* gt05 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt05_camera_demo)

SCENE(6)    /* gt06 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt06_camera_demo)

SCENE(7)    /* gt07 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt07_camera_demo)

SCENE(8)    /* gt08 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt08_camera_demo)

SCENE(9)    /* gt09 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt09_camera_demo)

SCENE(10)   /* gt10 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt10_camera_demo)

SCENE(11)   /* gt11 */
    OBJ(PLAYER) FUNCS(Player3ldkNormalObj, Player3ldkNormalObjConstruct, Player3ldkNormalObjDestruct, Player3ldkNormalObjDraw)
        POS(0.0f, 0.0f, 0.0f) ROT(0.0f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_tunnel0_gt11_camera_demo)
LIST_END
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
