/* sh4/game/event/water0: the events of the water prison: a round tower of three floors, each with a round corridor outside, eight cells and a room in
   the middle; the second and the third floor can be turned (the head of ev_water0_etc.c, and game_water.c). Where the events stand:
   objs/scene_obj_data_water.c. How an event works: game_event.h. mz01 is scene 1.
   Structure and field names are the developers' (from the prototype's debug data) unless docs/our-names.tsv lists them; offsets are the Xbox's
   (tools/xbox/offsets.py checks them). */
#ifndef EV_WATER0_H
#define EV_WATER0_H
#include "game_event.h"

#define MZ_GLOBAL_TEX FILE_MZGB                 /* the texture the prison's models share */
#define MZ01_FILE(n) (FILE_MZ01 + ((n) << 16))          /* file n of mz01.bin: scene 1, the corridor in front of Andrew's cell */
#define ANDREW_FILE(n) (FILE_AND + ((n) << 16))         /* file n of and.bin: Andrew */

/* ---------------------------------------------------------------- ev_water0_demo.c */

extern _EventDriver ev_water0_mz01_031, ev_water0_mz01_032, ev_water0_mz_jump, ev_water0_valve_demo_r, ev_water0_valve_demo_l,
                    ev_water0_valve_demo_at_3f_r, ev_water0_valve_demo_at_3f_l, ev_water0_escape_andrew, ev_water0_mz35_033,
                    ev_water0_mz33_224_demo, ev_water0_mz33_224, ev_water0_mz39_105, ev_water0_mz33_186, ev_water0_mz40_2706;
/* Andrew behind the bars of a cell: a half demo that goes on and on while Henry is in scene 1, or looks through the peephole */
int ev_water0_andrew_trg(void);                 /* 1: he is still there */
void ev_water0_andrew_init(void);
void ev_water0_andrew_exec(void);
void ev_water0_andrew_draw(void);
void ev_water0_andrew_end(void);

/* ---------------------------------------------------------------- ev_water0_etc.c */

extern _EventDriver ev_water0_hole, ev_water0_valve, ev_water0_mz03_arrived, ev_water0_peep, ev_water0_ghost_appear, ev_water0_password;

/* ---------------------------------------------------------------- ev_water0_feel.c: a dark cell, and someone who is not there and walks about round
   the middle of the tower; the angle and the volume of a sound */

extern _EventDriver ev_water0_deserted_feel;
float MzEvGetSoundAngle(float *sound_pos);      /* radians, as the camera hears it; 0: in front */
float MzEvGetSoundVolume(float *sound_pos, float max_distance);        /* 1 near, 0 at max_distance */

/* ---------------------------------------------------------------- ev_water0_okimono.c: things that stand in the scenes ("okimono"). The
   scenes' tables hold these functions: init, exec, draw, end */

int ev_mz_pipe_exec();
int ev_mz_pipe_draw(sfObj *obj);
int ev_mz_pipe_end(sfObj *obj);
int ev_mz01_pipe_init(sfObj *obj);              /* the water pipes in the round corridors of the three floors (scenes 1, 11, 21) */
int ev_mz11_pipe_init(sfObj *obj);
int ev_mz21_pipe_init(sfObj *obj);
int ev_mz32_water_turbine_init(sfObj *obj);     /* the water wheel */
int ev_mz32_water_turbine_exec(sfObj *obj);
int ev_mz32_water_turbine_draw(sfObj *obj);
int ev_mz32_water_turbine_end(sfObj *obj);
int ev_mz41_axis_init(sfObj *obj);              /* the axle of the generator, in scenes 41 and 42 */
int ev_mz42_axis_init(sfObj *obj);
int ev_mz_axis_exec(sfObj *obj);
int ev_mz_axis_draw(sfObj *obj);
int ev_mz_axis_end(sfObj *obj);
int ev_mz33_valve_init(sfObj *obj);             /* the gate that lets the water in */
int ev_mz33_cover_init(sfObj *obj);
int ev_mz33_cover_exec(sfObj *obj);
int ev_mz33_valve_exec(sfObj *obj);
int ev_mz33_draw();
int ev_mz33_end(sfObj *obj);
int ev_mz03_ladder_init(sfObj *obj);            /* the ladders of the middle rooms, and their shadows */
int ev_mz13_ladder_init(sfObj *obj);
int ev_mz_ladder_exec();
int ev_mz_ladder_draw(sfObj *obj);
int ev_mz_ladder_end(sfObj *obj);
int ev_mz03_ladder_shadow_init(sfObj *obj);
int ev_mz13_ladder_shadow_init(sfObj *obj);
int ev_mz_ladder_shadow_exec(sfObj *obj);
int ev_mz_ladder_shadow_draw();
int ev_mz_ladder_shadow_end(sfObj *obj);
void mz01_door_init(sfObj *obj);                /* the door of Andrew's cell */
void mz01_door_exec();
void mz01_door_draw();
void mz01_door_end(sfObj *obj);

/* ---------------------------------------------------------------- ev_water0_item.c */

extern _EventDriver ev_water0_mz03_262, ev_water0_mz03_263, ev_water0_mz03_264, ev_water0_mz13_277, ev_water0_mz13_278, ev_water0_mz13_279,
                    ev_water0_mz23_280, ev_water0_mz24_272, ev_water0_mz39_2302, ev_water0_mz16_2303, ev_water0_mz13_brownjack,
                    ev_water0_mz38_plate, ev_water_mz32_key, ev_water0_mz32_upper_key_get, ev_water_mz34_upper_key, ev_water0_mz01_804,
                    ev_water0_mz32_803, ev_water0_mz32_805, ev_water0_mz32_805_after, ev_3ldk0_rl02_get_stungun;

/* ---------------------------------------------------------------- ev_water0_text.c */

extern _EventDriver ev_water0_mz05_266, ev_water0_mz08_267, ev_water0_mz12_268, ev_water0_mz16_269, ev_water0_mz17_270, ev_water0_mz22_271,
                    ev_water0_mz24_273, ev_water0_mz26_274, ev_water0_mz27_275, ev_water0_mz30_276, ev_water0_mz38_password,
                    ev_water0_locked, ev_water0_mz41_dynamo, ev_water0_mz42_dynamo, ev_water0_mz41_transformer, ev_water0_mz42_transformer,
                    ev_water0_mz16_bottle, ev_water0_mz22_shirt, ev_water0_mz38_door, ev_water0_mz41_door, ev_water0_valve_not_move;

/* ---------------------------------------------------------------- msg_ev_water0.c */

extern unsigned int MsgWater0_100[], MsgWater0_101[], MsgWater0_224[], MsgWater0_262[], MsgWater0_263[], MsgWater0_264[],
                    MsgWater0_hole[], MsgWater0_266[], MsgWater0_267[], MsgWater0_268[], MsgWater0_269[], MsgWater0_270[],
                    MsgWater0_271[], MsgWater0_272[], MsgWater0_273[], MsgWater0_274[], MsgWater0_275[], MsgWater0_276[],
                    MsgWater0_277[], MsgWater0_278[], MsgWater0_279[], MsgWater0_280[], MsgWater0_281_01[], MsgWater0_281_02[],
                    MsgWater0_281_03[], MsgWater0_282_01[], MsgWater0_282_02[], MsgWater0_282_03[], MsgWater0_282_04[],
                    MsgWater0_Locked[], MsgWater0_283[], MsgWater0_284[], MsgWater0_285[], MsgWater0_286[], MsgWater0_2301[],
                    MsgWater0_2302[], MsgWater0_2303[], MsgWater0_plate[], MsgWater0_804[], MsgWater0_803[], MsgWater0_805[],
                    MsgWater0_805_after[], MsgWater0_use_mz_generator_rooms_key[], MsgWater0_use_mz_upper_key[],
                    MsgWater0_get_mz_upper_key[];
#endif
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
