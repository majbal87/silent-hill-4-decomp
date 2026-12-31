/* sh4/game/objs/scene_obj_data_laststage.c: the objects of the last stage.
   scene_obj_data.h explains the words. The file's name is ours, after the developers' names of its lists. */
#define NO_PC_FLOATS                    /* see sh4.h */
#include "game_event.h"
#include "eileen.h"
#include "ev_last0.h"
#include "game_demo.h"
#include "scene_obj_data.h"

LIST_FIRST(scene_obj_data_laststage_start, 1) /* ls01 */
    OBJ(PLAYER) PLAYER_FUNCS POS(0.0f, 0.0f, 0.0f) ROT(1.57f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_last0_ls01_218)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_last0_ls01_ending)
    OBJ(TEXTEVENT) HIT(CYLINDER) HIT_ATTR(RANGE | BUTTON) CYLINDER(600.0f, 100.0f) EVENT(ev_last0_ls01_goto_ls02)  /* XBOX: type 7; EVHIT on the PC */

SCENE(2)    /* ls02 */
    OBJ(PLAYER) PLAYER_FUNCS POS(0.0f, 0.0f, 0.0f) ROT(1.57f)
    OBJ(ENEMY) ENEMY(KILLER) POS(-1000.0f, 0.0f, 1580.0f) ROT(1.5f) INI(TYPE(KIL_TYPE_PIPE2) | ENEMY_STATUS_BOSS) DIF(0x1f)
    OBJ(ENEMY) ENEMY(KILLER) POS(0.0f, 0.0f, 0.0f) ROT(0.0f) INI(TYPE(6) | ENEMY_STATUS_EVENT_2) DIF(0x1f)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_last0_ls02_050)
    OBJ(EVHIT) POS(-10.0f, 20.0f, -2919.0f) HIT(CYLINDER) HIT_ATTR(FRONT) CYLINDER(400.0f, 100.0f) TRIGGER_ITEM(ITEM_NAVEL_STRING)
        EVENT(ev_last0_ls02_2327)
    OBJ(EVHIT) HIT(ALWAYS) EVENT(ev_last0_ls02_219)
    OBJ(FIGURE) FUNCS(ev_last0_ls02_toge_exec, ev_last0_ls02_toge_init, ev_last0_ls02_toge_end, ev_last0_ls02_toge_draw)
        POS(0.0f, 0.0f, 0.0f)
    OBJ(EFFECT) FUNC(EileenLastSet)
LIST_END
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
