# Evidence: notes on how single files were proven

What the sources used to say about matching, memory layout and origin, moved here so that it does not stand between the reader and the code. One heading for each source file. The notes are the
old comments, word for word unless something is added in brackets. In the source a short tag marks the place:

| Tag | Meaning |
|---|---|
| `MATCH:` | the game's bytes need this form, odd as it looks. Do not tidy it |
| `ORDER:` | the names or the sequence of these variables decide where they lie in memory. Renaming or moving one can break the program |
| `STAND-IN` | the bytes are right, but it is not known what the developers wrote here (docs/stand-ins.md) |

A mistake of the developers' is marked `BUG (original):` in the source.

## src/sh4/game/player/battle/player_battle.c
- `#include "camera_3ldk_work.h"`: its cam3_work stands in this file's block, 10a1d90, unused, as in the prototype.
- `get_stepangle()`: called with two arguments though it takes none; they are pushed in the caller's code, so the form has to stay.

## src/sh4/game/enemy/twins/en_twins.c
- `EnemyTwinsControlEscape`: A TIE (docs/open-functions.md): ew and pos each have a place on the stack, and which of the two places each gets (4 bytes of the code) hangs on how many declarations stand in
  front of the function, in the headers too, not on its text (about 49 amounts of 64 give the game's). So it matches or not as the headers change.
- `EnemyTwinsDataExtract`, the local `hp`: not in the prototype's listing.
- `square`: small functions of the developers' headers; names ours, as in en_jinmen.c.
- Places of the tables: attack_wait 0x617cc4, fs_wlk 0x5bb700, fs_run 0x5bb710, twins_jump_table 0x617cd8.
- en_twins.h: the animations' numbers are one byte on the PS2; `attack_kind` is an int in the prototype.

## src/sh4/sys/storage/save_main.c
- Built with /O2 /GS. Functions without a PC address are used only inside this file, or not at all, and are not in the program on their own.
- `tmp_save_filename`: the game has a U behind the end of the text (5c6745), where the linker leaves zeros: so it was part of the text, why is not known.
- `ana_x` and `ana_xo` have the same key: the one declared later stands first, as in the game (tools/order.py). `save_ending` is declared before `temp_game_mode`: same key, and the later one stands first.
- `unused_13d1a1c_ck` and its three neighbors: four bytes each at 13d1a1c, 13d1a58, 13d1a70 and 13d1aa8 that nothing uses. What stood there is not known: placeholders of ours; the letters only make the
  compiler put them there (tools/order.py). `unused_save_main` is ours: nobody calls it. A static that is mentioned nowhere gets no place.
- `lack_num`, `mc_res` (McSaveMain): names ours, plain ones that stand where the game has them (13d1a64, 13d1a80; tools/order.py).
- `key_held` is written with `= 0`, and so are the five after it (side_left, side_right, side_any, no_data, load_ret): the game has them behind all others, in this order. The names are ours, and side_left to
  side_any are declared where they are first used.
- `mc_err`, `check_found`, `short_count` (McCheckStart): names ours, plain ones that stand where the game has them (13d1a14, 13d1a20, 13d1abc; tools/order.py).
- `unused` in McCheckStart: only the stack check shows that there was a text buffer.
- Ours too: `check_needed`; the macro PULSE; IsDeleteKey; pcVertexSet; the locals in FreeCheck and CheckMemoryCardExist, `alpha` and `prim` in McDrawYN, `v` in McDraw3LRT, `exist`, `x` and `save` in
  print_load_stat_s, `rep` in FileSelectSub, `left` and `right` in McSaveLevelChangeMode, `c` in get_disp_col; and the explanation of the steps 0x12c to 0x12e.
- `unused_13d1ae8`: 8 bytes that nothing in the program uses, between this file's variables and those of sf_filepath.c, with sf_file_systemload.c between the two. Whose they are and what stood there is not
  known; the name is a placeholder of ours.
- [The names MES_... were checked on Dec 22, 2026 against the texts in the game's own file data/message_common_eu.bin, file 7 (English).]

## src/sh4/game/player/battle/player_battle_hit.c
- `PlayerBattleHitHoldSet`: `pos_kind >= HOLD_AT_NECK + 1` has to stay. With `> HOLD_AT_NECK` two bytes differ (jg for jge). `pos_kind < HOLD_AT_HEART` in place of `<= 0` makes the function 4 bytes longer.

## src/sh4/game/player/battle/player_battle_curse.c
- The names of the three functions at the top (`power_by_dist`, `damage_by_dist`, `damage_by_dist_red`) are ours: in the prototype they are only seen inlined.
- `PL_FTOI`: `ftoi` of sh4.h in a macro that puts the number into a variable first: with the call alone 6 bytes of `PlayerCurseSetNoiseFilter` differ. Name ours.
- `PlayerCurseSetMessageEvent`: `900.0f * 900.0f` cannot be written `METER(4.5f) * METER(4.5f)`: the constant becomes 4945c101.

## src/sh4/game/player/battle/player_battle_holy.c
- `set_candle_maphit`: name ours; forced: without that the compiler makes a call where the game has none.
- `PlayerBattleHolyItemCandleSet3LDK()`: called with an argument though it takes none; the form has to stay.
- `scene` in `PlayerBattleHolyItemCandleConstruct`: ours.

## src/sh4/game/player/battle/player_battle_damage.c
- `anime_over_time`: name ours.

## src/sh4/game/player/battle/player_battle_general.c
- `unused_10a3340`: 10a3340: 16 bytes that nothing in the program uses, between this file's variables and those of player_battle_hit.c (1 to 16 bytes: those begin on a line of 16), with player_battle_gun.c between
  the two. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/player/battle/player_weapon.c
- `PlayerWeaponAttack`, the block around `line` after `max_vert`: a block of its own: only so the compiler knows that max_vert cannot point into line.
- [The texts of break_msg (pack 1, number 62) and bottle_msg (148) were read on Dec 22, 2026 from the game's own data/message_item_msg_b.bin; those of the curse and the candles from message_room0_b.bin and
  message_item_msg_b.bin.]

## src/sh4/game/player/battle/player_battle_target.c
- `PlayerBattleSearchEnemyNear`, the local `p`: not used, but the function's frame shows it.

## include/eileen.h
- "Structure and field names are the developers' (from the prototype's debug data) unless marked "ours"; offsets are the PC's. Structures the prototype leaves unnamed carry a name of ours."
- `EileenWork`, `EileenSaveData`: "unnamed in the prototype; the name is ours"; "360 bytes, as on the PS2". `step_counter`: "not in the prototype".
- `EilBattleSceneLeftEnemyCheck`: "the prototype lists no parameter: it is not used". `EilPathSearchInit`, `EilSd`, `EilAnimeSetToeControlOff`: "the parameter is not used, nor listed in the prototype".
- `EilDataInit`: "not in the PC's program". [False: eil_data.c has it at 0x401000, empty, and EileenInit calls it.]
- Addresses: `eileen_special_texture` 0xfce5a8 (PC), `effectFreeTextures` 0x4432f0, `EilMakeCursedTexture` 443310, `effectMakeTextures` 443a50 ("name ours; not in the PS2 prototype").

## src/sh4/game/eileen/eileen.c
- `NEXT_ACTION`: name ours: the prototype's line numbers show that both stood on one line.
- `eileen_obj`: fce6b4
- `eil_towards`: name ours: the prototype has it only inlined.
- `unused_fce6a4_j`, `unused_fce6ac` (ORDER): placeholders of ours, see below. The letter only makes the compiler put the first one there.
- `unused_eileen`: ours: nobody calls it. A static that is mentioned nowhere gets no place.
- EilFollow_LAST, `accel_speed`, `max_speed`, `stop_timer` (ORDER): fce6a0, fce6a8, fce6b0. Each of the first two is followed by 4 bytes that no code uses: unused_fce6a4_j and unused_fce6ac above.
- `sgVector3NormalizeLen` (MATCH): the program's one copy of this inline function of player.h is the one made for this file; this line lets match.py prove it.
- `unused_fce6b8` (ORDER): fce6b8: 8 bytes that nothing in the program uses, between this file's variables and those of eileen_event.c. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/eileen/eil_move.c
- `height_is_valid` (ORDER): ours; it stood here: the place of its constant shows it.

## src/sh4/game/eileen/eil_anime.c
- `left_footwork` fce020, `right_footwork` fce070
- `EilFootWork`: unnamed in the prototype, the name is ours.
- `foot_towards`: name ours: the prototype has it only inlined; `foot_handle_result`: name ours.

## src/sh4/game/eileen/eil_battle.c
- `NO_PC_FLOATS`: the game has one copy of sh4.h's three numbers too few for eil_anime.c and this file: one of the two is without.
- `EilFinishTarget`: unnamed in the prototype, the name is ours. `EilBattleTarget`: an enemy she could fight; unnamed in the prototype, the name is ours. `ft_work`: fce0c0.
- `finish_target_is`: is this enemy in ft_work? Name ours: the prototype has it only inlined.
- `finish_targets_update` (ORDER): the enemies in ft_work: their time runs out, or they get up again. Name ours: the prototype has it only inlined. The place of EilBattleHitProcess behind all the others shows
  that this stood below it.

## src/sh4/game/eileen/eil_weapon.c
- Structures: unnamed in the prototype, as all these; the names are ours.
- `GetSize`: the program's one copy of this and of GetRect serves room_outside_car.c too.
- `lit` in EilGunFire: PC: not used.
- Addresses: gunfire_offset 613e90, bust_top 613f80, fire_uvs 613f90, current_weapon fce5b0, arms_hit fce5c0, eil_thigh_cld fce600, arms_cld fce650

## src/sh4/game/eileen/eil_sub.c
- `EilCursePoint`: unnamed in the prototype, the name is ours. `EilCurseWork`: unnamed in the prototype; the name is ours; 0x260 bytes, as in the prototype.
- `curse_piece`: name ours; it may have been a macro.
- The spots' u0, v0: the same u0, v0 as above: the prototype has no other pair.
- Addresses: ce_work fce348, eileen_special_texture fce5a8 (not in the PS2 prototype, name ours).

## src/sh4/game/eileen/eileen_event.c
- The structures below are unnamed in the prototype; the names are ours.
- `EIL_CLAMP` (MATCH): sgMathClampF for whole numbers; name ours. An inline function as in eileen.c gives one byte of InsaneWakeUp differently.
- `SubwayEscalatorMoveTimerReset`: the linker made this and CMStandTimerReset one; the copy it kept is the other's.
- `EileenEventSBStandEnd`: the linker made this and EileenEventMZHoleStandEnd one.
- `cm01_stand_position`: 614e70 not in the PS2 prototype, nobody uses it; name ours. `bd12_pos`, `bd12_dir` (614f10, 614f20): not in the PS2 prototype, nobody uses them; names ours.
- Not in the PS2 prototype: the exception for water scenes 25, 28 and 29 in EileenEventInit, and the question `pcSoundIsMz35Over` in EileenEventTalk.
- (ORDER) cm01_book_position and insane_types must stay directly behind forest_words: ForestReadEventCreate reads one page too many (docs/faults.md).
- Addresses: 6140c0 eil_moving_messages, 6141a0 eil_abnormal_messages, 614260 eil_talkquit_sounds, 614280 eil_hospital_messages, 6144e0 eil_stage_words, 614510 eil_forest_words_messages,
  614830 eil_forest_words_cursed_messages, 614b10 forest_words, 614e10 cm01_book_position, 614e20 insane_types, 614e80 mz_hole_stand_points, 614f00 turn_target, fce6c0 stage_talk_current_stage,
  fce6c4 message_data, fce6d0 eil_event_work, fce7d8 tp, fce7dc stage_talk_long_timer, fce7e0 stand_obj

## src/sh4/game/event/building0/ev_building0_etc.c
- Not on the PC under their own names, because the linker made them one with equal functions: ev_building0_bd17_fan_draw and _end, ev_building0_bd24_mhari_end and _furi_end (one with _sabi_end), _furi_draw (one with _mhari_draw), cursor_init, ev_building0_password_draw.
- the second polygon's marks first, straight from wk: the game reaches these two through wk and all else through pol [ev_building0_bd12_elv_posinit, MATCH]
- cursor_init: one with a function of the water world

## src/sh4/game/event/ev_3ldk_save.c
- the names of named after ev_cmn_itembox.c: the prototype lists only the driver [the functions ev_save_point_trgchk, _init, _exec, _draw, _end]
- ev_save_point_draw: one with many others: 0x44bdd0

## src/sh4/game/event/ev_cmn_demo.c
- The linker merged ev_demo_trgchk and ev_demo_draw with the many functions that return 1 (0x44bdd0).

## src/sh4/game/event/ev_cmn_func.c
- The linker merged some with equal functions elsewhere: ev_cmn_objhit_checkfunc_item (ev_cmn_trgchk_mcd), ev_cmn_bg_char_draw and ev_cmn_bg_obj_exec (0x44bdd0, one for all that return 1), ev_cmn_bg_char_GetInst (0x45bf60), ev_cmn_bg_obj_draw (0x4e5d30), ev_cmn_bg_obj_end (0x4e5d50).
- by the elevator: asks first. The names of these two are ours: the prototype lists only the driver [ev_goto_spiral_elevator_with_eileen_init, _exec]
- Room302EntranceOpen: The same code as ev_3ldk0_rl00_goto_passageway_trgchk (event/3ldk0): the game has that one's copy

## src/sh4/game/event/event_camera.c
- EventCameraDestruct and EventCameraDraw are empty; the linker merged them with all other empty functions (0x401000).

## src/sh4/game/event/event_hit.c
- Not on the PC under their own names: EventHitGameobjFlagCheck, EventHitGameobjFlagOffCheck, eventhit_get_work, eventhit_delete_work (inside others), EventHitSceneInit.

## src/sh4/game/event/event_inst.c
- Many of these functions are only `return p->field`; the linker merged them with identical functions of other files: EventInstEventNumber (0x4fe160), EventInstInitFunc (0x550d60), EventInstDrawAfFunc (0x4fe300), EventInstSetTriggerCheckFunc (0x4194b0), EventInstSetInitFunc (0x4194c0), EventInstSetEventNumber (0x4194d0); EventInstSetVal is the same code as EventInstSetValAddr. Not on the PC: EventInstSetStartFadeOut, EventInstSetEndFadeIn, EventFadeSetFadeOutTime, EventFadeSetFadeInTime (only inside EventInstSetFadeflag).
- EventInstSetVal: The same code as EventInstSetValAddr: the game has one of the two at 0x4cf840

## src/sh4/game/event/event_main.c
- EventPreObjRender and EventPostObjRender are empty; the linker merged them with all other empty functions (0x401000).
- unused_...: 4 bytes each at 0xfd1980 and 0xfd1988 that nothing uses; placeholders of ours (docs/stand-ins.md). unused_event_main: nobody calls it. A static that is mentioned nowhere gets no place

## src/sh4/game/event/event_obj.c
- EventObjConstruct: A TIE (docs/open-functions.md): 4 bytes at its start depend on how many declarations stand in front of the function, in the headers too, not on its text (about three amounts in four give the game's). So it matches or not as the headers change.

## src/sh4/game/misc/misc_itembox.c
- `ratio_square`: get_ratio calls some small function that the compiler puts inline; which one is not known, a square is the plainest that leaves get_ratio's own bytes as they are. Only because get_ratio has a call inside does the compiler keep it a call in miscItemBoxDrawBox_BoxToMenu (inside a loop, with arguments the loop does not change) and put it inline everywhere else, as the game has it.
- `RingAdd`: mng is not used; the prototype passes it (its listing leaves it out).
- `RingBufAlloc`, the first `if`: written out as the prototype's lines 663 to 670 have it: it decides the registers of MakeItemRing.
- `ItemRingCountAddNth`, `int i = 0`: with a value from the start: only then does the game's order of the two calls below come out.
- `unused_108eb50`: nothing in the program uses these bytes; what stood here, between BgDraw's flag and box_sum, is not known (the name is a placeholder of ours).
- `mouse_ok`: PC; ours. Written here, with = 0: the game has it between the statics of PossessionToBox and of ItemmenuHandle (tools/order.py).
- `HandlingInfoDisp`: The line that explained the buttons. The PC program does not have it, but the room of its picture (108dea8, 120 bytes, where the name HandlingInfoDisp/poly puts them), so it was in the source. Only its statics are written here, not what it did. The two tables stand in the game with these numbers (5bfe4c); names and types are the prototype's.

## src/sh4/game/misc/misc_itemicon.c
- `get_ratio`: The linker merged it with the first of the game's equal functions, which stands among the events (0x4e25c0).
- `miscItemIconTexSet_SaintMedallion`, `int u0 = 0, v0 = 0, ...`: u0 and v0 must get a value before w and h do: only then are w and h overwritten by the sums.
- `OneSaintMedallion0`: every local starts with a value: the registers of the first color below show at least five of the six.

## src/sh4/sys/geometry/collision/sf_maphit_sp.c
- The developers gave some plain pointers an alignment of 16 bytes too (`__declspec(align(16)) sgPolygon *poly`): it shows in the places of the local variables.
- `r = sgVector3Dot(v, v)` in sfMaphitSphereSlipOffFromLastPosition: STAND-IN (docs/stand-ins.md). The bytes need one more sgVector3Dot whose result nobody uses (directly, or inside sgPlaneDistance), somewhere behind the `if (r > d)` block above: without it `v[1] * d` in that block has its factors the other way round. A product written out, two such lines, or the same line further up do not give it. The prototype has two stretches without code there: lines 690 to 693 in front of check_ball, and 13 lines (699 to 711) here. What stood in them is not known

## src/sh4/sys/geometry/sf_light.c
- Without an address of their own on the PC (always inlined): LightWorkInit, get_work, sfLightDestructLightHit, sfLightUpdateBgLight (it did nothing), sfLightSortByType, sfLightSortPointLight, sfLightSort, get_nth_light.
- Two tests of the sorts stand as an `if` round what follows, the other three as `continue`: sfLightGetShadowLightId, which holds both sorts inline, shows the first two; the other three are the prototype's way (docs/solved-functions.md).
- `unused` in sfLightAddForShadow: the game's stack frame shows a vector that is written and never read

## src/sh4/sys/geometry/sf_shadow.c
- On the PS2 that count was a picture of its own, and most of this file moved it about in the video memory (CopyZBuffer, ClearShadowBuffer, CopyZBufferReverse, SetShadowBufferDrawEnv, ClearMinusA, MoveRTOA, SetNormalDrawEnv, ShadowDraw, ShadowDrawDARefer): none of these is in the PC program. The PC counts in Direct3D's stencil buffer: ShadowFree, ShadowMakeVertices and ShadowDraw below are new.
- `ScClip`: the name is after ScClipConstruct

## src/sh4/sys/geometry/sf_sqtanime.c
- The linker made one function of several that are the same: sfSqtLightGetViewWorldMatrix is sfSqtCameraGetViewWorldMatrix (0x560110), sfSqtAnimeEntryCamera and sfSqtAnimeEntryLight are sfSqtAnimeEntryCharacter (0x560a90). NoneMapper, NoneInterp and the Coord mappers are copies from elsewhere in the program (0x401010, 0x401000, 0x519220); the check sees them through the two tables.

## src/sh4/sys/raster/sf_2d.c
- On the PC this file is bigger than the prototype's. It begins with functions that the PS2 version does not have (0x5637a0 to 0x564210): the PC programmers put their Direct3D drawing helpers at the top of this file (pc2dSetTex stands inline in two functions of it). Names: the developers' (from the prototype's debug data) for everything the prototype has. Every name beginning with pc, and what is marked "ours", is our own: the PC-only code has no names left.
- The eight stencil variables are named after Direct3D's states (D3DRS_STENCILFUNC: stencil_func): probably the developers' own names, as they alone give the game's order in memory. vertex_info and vertex_array are ours, chosen to fit.
- Places of the variables: xbox_pixel_shader 0x699ef0, prim_w 0x699fe0, prim_tcc 0x699fe4, vertex_info 0x12f6dc0, stencil_zfail 0x12f6dd8, stencil_func 0x12f6ddc, vertex_array 0x12f6de0, stencil_pass 0x137f960, stencil_enable 0x137f964, stencil_ref 0x137f968, stencil_fail 0x137f96c, stencil_writemask 0x137f970, stencil_mask 0x137f974, pcPrimNoZWrite 0x137f978, prim_clamp_on 0x137f979, prim_unused 0x137f97c (4 bytes that nothing in the program reads or writes), quad_raw_xy 0x137f980, prim_clamp 0x13d6780.
- `prim_clamp`: Not static, unlike the rest: the linker put it far away, among the variables shared by the whole program.
- `p_data` is the developers' name: the prototype has this local in every MakePkt function. It matters: tested through `base` and used through `p_data`, the texture pointer is read from memory twice, as in the game.
- The four MakePkt functions are `static`: that is why the game hands them their argument in a register (ebx for the line, esi for the others). The local names are the developers' except: w, h, v (the PC's vertices), prim, alpha, test, fu, fv.
- sf2dQuadMakePkt: The brackets matter, those of fv: without them `push` (the color) and the division by w below change places.
- sf2dQSetMakePkt: The prototype's second counter `num` is not needed on the PC. `j`: ours

## src/sh4/sys/raster/sf_frame.c
- The nine functions marked 0x401000 are empty on the PC: sfShadowInit and its neighbors still call them, and every call leads to the one empty function the linker left. They stand at the prototype's places with its parameters; that this file had them is the prototype's word. Nothing on the PC calls sfFrameWidth, sfFrameHeight, sfFrameVRamAddr, sfFrameMakeDmaRefSetDrawFrame, sfFrameClearDrawFrame and sfFrameSetDispFrame, nor the five static functions the prototype begins with: not written.
- sfFrameSetFlag: not in the PS2 prototype. It may also be the last function of the file before this one: nothing shows which.
## src/sh4/game/enemy/buzz/en_buzz.c
- `set_hit_center`: nothing may move the second object. Empty, so on the PC the linker made it one with all other empty functions (0x401000).
- `EnemyBuzzDataExtract` (MATCH), `(pe->hp)`: the brackets change the code: fld and fstp instead of mov.
- `check_floor`: only on the PC: the prototype has nothing like it.
- Places of the tables: buzz_hit_size 0x61554c, suck_pos 0x615560, buzz_jump_table 0x615570, buzz_sound 0x5ba810, limit_pos 0x5ba830.

## src/sh4/game/enemy/hil/en_hil.c
- `EnemyHilDataExtract`, the local `hp`: not in the prototype's listing. `common_control`, the local `d` in the branch for a wall: not in the prototype's listing.
- `HIL_SIZE`: name ours.
- Places of the tables: crush_tex_size 0x5bab30, hil_skeleton_num 0x5bab3c, hil_skeleton_limit 0x5bab40, the areas from 0x5bab50, hil_sound 0x5bad30, hil_skeleton_dist 0x616160, hil_skeleton_tall 0x616170.

## src/sh4/game/enemy/cell/en_cell.c
- Places: the areas from 0x5ba8a0, cell_skeleton_dist 0x5baa60, cell_skeleton_dist2 0x5baa70, cell_skeleton_limit 0x5baa80, speed_accel 0xfd0f10, speed_master 0xfd0f14, speed_now 0xfd0f18.

## src/sh4/game/enemy/mush/en_mush.c
- `bone_control_pos` (ORDER) (0x616b70: 0, -30, 0, 0) stands here in the game's data; nothing uses it.
- `EnemyMushDraw`: on the PC this empty function is one with all the others, at 0x401000.
- Places of the tables: mush_skeleton 0x5bb45c, mush_sound 0x5bb478, mush_jump_table 0x616b80.

## src/sh4/game/enemy/hyena/en_hyena.c
- smell_base_cnt: 0xfd0f50. walk_attack_group_invalid_timer: 0xfd0f54. init_rot: 0xfd0f70. `dist` in EnemyHyenaControlHolding: 0x61618c.
- Three variables of the prototype's file that no function uses, there or here; the PC still has their room (0xfd0f60, 0xfd0f40, 0xfd0f80).
- unused_chest_statics: not the developers' (docs/stand-ins.md): nobody calls it. A static that the source never mentions gets no place in the block; how the developers' source mentioned the three (code for
  testing, most likely) is not known.
- HYENA_TURN_ON, HYENA_DAMAGE_ON: the machine code shows that choices stood here whose answers were known when the game was built: probably switches for testing. Names ours. Tested: HYENA_TURN_ON is needed;
  without the `if` EnemyHyenaControl comes out differently. Of HYENA_DAMAGE only the brackets are: `(point)` gives the game's bytes, `point` without brackets does not. So the bytes show no switch for the damage.
- EnemyHyenaControlUpperLowerHalf: the brackets count: without them the compiler makes one sign of the two, and those above decide where root_rot's zeros are stored.
- [Read from the game's enemy_hyena.bin on Dec 22, 2026: the skeleton, the lengths of the animations and which of them loop. DIEL and DIER have the same first and last keys.]

## src/sh4/game/player/player_normal.c
- `c_anim`: 10a1d40. The prototype's, unused there too; the game has these 4 bytes and no other variable of this file.

## src/sh4/game/player/player.c
- `c_anim`: 10a1760. The prototype's, unused there too; the game has room for it exactly where its name puts it.
- `unused_player`: nobody calls it. A static that is mentioned nowhere gets no place in memory.

## src/sh4/game/player/player_3ldk.c
- Player3ldkNormalObjDraw is one with all other empty functions. Only inside other functions: make_sphere, Player3ldkGetAdvanceOnlyFlag.
- `pc_focus_on`, `pc_event_on`: these two are the PC's own; names ours, chosen so that their keys give the game's order (tools/order.py).

## src/sh4/game/player/player_3ldk_ui.c
- `#include "camera_3ldk_work.h"`: its cam3_work stands in this file's block, 10a1810, unused, as in the prototype.
- `unused_10a18f0`: 10a18f0: 16 bytes that nothing in the program uses, between this file's variables and those of player_another_ui.c (1 to 16 bytes: those begin on a line of 16), with two more files between
  the two. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/player/player_another_ui.c
- On the PC only inside other functions: rot_normalize (sgMathAngleRegulateF does its work).
- `PlayerUISet`, `if (over_flag)`: the two stores stand in both branches, as in the prototype (lines 653, 654, 660, 661): the game stores over_dir first.
- `PlayerUISet`, where he turns to: the prototype has all from here to the `access` line inside `if (!over_flag_last)`, which is always 0 there.

## src/sh4/game/player/player_sound.c
- `se_call_curse`: it is only inside other functions; forced, or the compiler makes calls.
- `set_damage_area`: forced like se_call_curse.

## src/sh4/game/player/effect/player_candle_effect.c
- `PlayerCandleEffectObjDestruct`: nothing to do; empty functions are one in the game, at 0x401000.

## src/sh4/game/misc/misc_option.c
- Places: resolution_at_start 654af0, option_mng 1091a20, m_dst 1091510, m_src 1091000, screen_adjust_kind 109221c, resolution_changed 1092220, system_ready 1092224, now_item 1092228, safe_graphics 1092248,
  save_file_found 6550bc, mode_width 6550c0 (name from d3d_device.c, which sets it).
- `m_dst`, `m_src`: m_src and m_dst have the same key: the one declared later stands first, as in the game.
- `mouse_on_item` and the variables after it: from here on with = 0, in the game's order: they stand behind the others (tools/order.py).
- `get_expl_mes_id_resolution` and the next three: in the place of the prototype's get_expl_mes_id_ext_000 to _003, which belonged to test options.
- `get_expl_mes_id_gamma`: the prototype's function returns one of these [its table `id`]. The PC's does not read them any more, but its place in the program shows that it still calls a function that stands
  further down.
- `val_dummy_ext_003`: the last of the prototype's four test options. Nothing calls the two functions, so they are not in the PC program and cannot be compared; they are written after the prototype. They must still
  have been in the PC's source: the game's block has the 4 unused bytes of val_dummy_ext_003 where its name puts it, between opt_item of opt_Change and selected_id of opt_Select (0x1090ff0). The other three
  val_dummy_ext have no room where their names would put them: those options gave way to the PC's.
- From `save_file_found` on: PC only, in the place of the prototype's change_dummy_ext_000 to _003.
- `unused_1092250`: 1092250: 16 bytes that nothing in the program uses, between this file's variables and those of misc_result.c, with one more file between the two (misc_option_lost.c). Whose they are and what
  stood there is not known; the name is a placeholder of ours.

## src/sh4/game/misc/misc_opt_screen.c
- scr_info: 1090e30.
- `OptBrightnessHandle`: at 0x52234f, where OptBrightnessToSystem was called, the program now jumps to spare bytes at 0x581f31, which make the number 5 and then call it: the brightness still gets 4, the contrast 5.

## src/sh4/game/enemy/en_common.c
- `EnemyObjCharaScale` (MATCH): the brackets around the result matter in the callers (EnemyCheckCharaClipPos, EnemyObjCommonHandle), here and in EnemyObjSoundPastTime and EnemyObjLeaveTime: with them the number is
  copied as a float (fld, fstp).
- `EnemyObjSoundTimeProgress`: no address of its own on the PC: only EnemyObjCommonHandle uses it, inline. The local and the two steps are the prototype's (lines 994, 995).
- `EnemyObjCommitSuicide`: the same code as EnemyEffectObjSuicide (en_effect_obj.c): the game has that one's copy.
- `pc_scratchpad` (ORDER): 0x13d8320. Among the globals the linker places one by one it stands where one of the files between game_tex_fog_scene_init.c and en_manage.c defines it; that it is this one is likely, not
  proven. On the PS2 at 0x70000000; the enemies use it from 0x400 on there.
- `en_scratchpad_used`: 0xfcefac. At scratchpad + 0x400 on the PS2.
- `EnemyObjCommonHandle` (MATCH), leave time: two lines in the prototype too (2461, 2462); as one sum the call comes first.
- `EnemyObjDrawCommonHandle`: as the prototype has it: it only goes on to EnemySystemPrepare, so on the PC the two are the same code and the linker kept one (0x45c670). The prototype's listing leaves out unused
  parameters.
- `EnemyCheckCharaClipPos`, rot (MATCH): the pointer itself is aligned, as in sf_maphit_sp.c: it stands at esp+10h with 12 unused bytes above it.

## src/sh4/game/enemy/en_battle.c
- `en_battle_work`: 0xfce8b0.
- The next three are small functions of sf_collision.h as this file needs them: these forms are proven here, `part ? x : 0` does not match. [They are sfCldPart... of sf_collision.h now.]
- The declarations at the end: the program's one copy of sgVectorNormalize, sgMathMinF and sgMathIsZeroF is the one made for this file; the lines let match.py prove it. [All three are in sg_math.h.]

## src/sh4/game/enemy/en_manage.c
- `enemy_manage`: 0xfcf000. `enemy_manage_dead_id`: 0x13d8220.
- The prototype ends with EnemyManageAddMovableEnemySeKind (the sounds of the enemies that could come into a scene); the PC has no copy.

## include/enemy.h
- `EnemyClHitResultGetPos`: 421270: merged with sgLightGetDirection. `EnemyGetDrumCenterPos`: 0x401010; in en_stage.c on the PS2.

## src/sh4/game/enemy/en_collision.c
- Places: stungun_light_color 0x5b8108; from a header of the developers', it seems. en_cl_work 0xfce940. weight_rate 0x614f94.
- sgLineA, sgPlaneA, sgSphereA: as local variables these are aligned to 16 bytes (check_hit_line, check_hit_line2, collide_nearest_chara and others prove it): in the developers' header their vectors are probably
  sgVec4.
- check_polygon_material, check_polygon_slope: the two inline functions and their names are ours. They stand up here because the game's first number of this file is theirs.
- calc_repel: assembly on the PS2.
- EnemyEDClCheckLastCollidePlayer: as the prototype has it: it only goes on to the function above, so the two are the same code and the linker kept one.
- EnemyClCheckTargetSpace, `poly`: aligned as in sf_maphit_sp.c: it stands at esp+20h with 12 unused bytes above it.
- EnemyClCheckTargetSpace, `cres->u.poly`: the field itself, as in EnemyClCheckHitToWall: through EnemyClHitResultPolygon cres and normal get each other's register.

## src/sh4/game/enemy/en_collision2.c
- Places: tmp_capsule_number 0xfcefa0, tmp_spr_work 0xfcefa4, tmp_hit_count 0xfcefa8.
- polygon_next: sgPolygonNext of sg_intersect.h, but through a pointer to the tag: this form is proven here.
- hittest_capsule: assembly on the PS2.

## src/sh4/game/enemy/multi/en_multi.c
- Places of the tables: multi_scale 0x5bb490, bite_pos 0x5bb4a0, multi_sticky_bone 0x616bb0, multi_feet 0x616eb0, multi_stain_parameter 0x616f00, multi_float_parameter 0x616f1c, multi_through_parameter 0x616f40,
  multi_in_wall_parameter 0x616f5c, multi_appear_parameter 0x616f78, multi_jump_table 0x616fb0.
- `EnemyMultiDraw`: the linker merged the same functions of other enemies with it (0x4ad280).
- `EnemyEDMultiWanderResetTarget`: the linker made this and the same functions of other enemies one: the copy at 0x4b4b40.
- `EnemyMultiControlPush`: the empty question about DMH1 and DMH2: whatever stood here was taken out, in the prototype already.

## src/sh4/game/enemy/ghost/en_ghost_common.c
- `appear_point_is_nearest`: 0xfd0f24.
- `set_block_hit`: the developers took out the call of EnemyBlockHitMake. [Our reading; not shown.]

## src/sh4/game/enemy/ghost/en_ghost_common_control.c
- EnemyGhostCommonAnotherDestruct 0x485d70, EnemyGhostCommonAnotherDataPreserve 0x485250, EnemyGhostCommonAnotherExecuteWaiting 0x486150 (stood in en_ghost.h).
- No scene has warp points. [Read by script on Dec 22, 2026: the fourth number (warp_point) of all 221 rows of the PathSet tables in game_dataset.c is 0. The ghost points in the game's ..._path.bin files are of
  attr 2 (552) or 3, thin wall (53).]

## src/sh4/game/eileen/eileen_save.c
- `global_target_status` (ORDER): fce860; declared first as in the prototype: same key as first_global_target, and the one declared later stands first. `eil_save_data`: fce7f0. `first_global_target`: fce850.

## src/sh4/game/enemy/jinmen/en_jinmen.c
- `EnemyJinmenDataExtract`, the local `hp`: not in the prototype's listing.
- Places of the variables: traffic_master 0xfd0fa4, wait_type 0xfd0fac, wait_timer 0xfd0fa0, traffic_fluctuation 0xfd0fb0, traffic_rate 0xfd0fa8.
- en_jinmen.h: `view_type` is one byte on the PS2. `EnemyJinmenDataExtract`: only used in en_jinmen.c, but not static: the code shows it. [The first half is false: en_kind.c has it in its table.]

## src/sh4/game/enemy/mm/en_mm.c
- Places of the tables: mmz_sound 0x5bb3e0, mz32_appear_pos 0x5bb3f0; block_hit_sb05, block_hit_fr03 and block_hit_list 0x616af0, 0x616b20, 0x616b50.
- `dummy_set_func`: on the PC this empty function is one with all the others, at 0x401000.
- `EnemyMmDataExtract`: the linker made it one with EnemySampleDataExtract, which has the same bytes.

## src/sh4/game/enemy/killer/en_killer.c
- `default: ;` in EnemyKillerControlAttack: two labels, not one: it shows in the machine code.
- EnemyKillerControlAttack, the branch `else if (ew->attack_kind)`: never reached. The two animations have 85 and 189 frames, the pipe stops hurting at 50 and 102, and "ends soon" is at most 22 frames before the
  end.

## src/sh4/game/enemy/killer/en_killer_sub.c
- `back` in EnemyKillerSetDamageMotion: name ours: the listing has lost it.
- Bones: in enemy_killer.bin the IK goals 0x33 and 0x34 end in the bones 7 and 4; 0x34 and the right hand's goal 0x36 have x above 0, the other two below. [So KIL_BONE_FOOT_R is 4 and KIL_BONE_FOOT_L 7; until
  Dec 22, 2026 the two names were exchanged.]

## src/sh4/game/enemy/killer/en_killer_last.c
- `boss_body` lies at 0xfd0fd0.

## include/en_killer.h
- The animations' numbers are one byte on the PS2. `attack_kind` (EnemyKillerWork, EnemyKillerLastWork): an int in the prototype.

## src/sh4/game/enemy/en_anime.c
- The declarations of sgMathMaxF and sgMathEqualF near the top: the two copies the linker kept of these functions of a header.

## src/sh4/game/enemy/en_playerinfo.c
- The statics of these four functions stand inside the blocks that use them: their order in memory shows it (tools/order.py). [EnemyGetPlayerPos, Rot, EyePos, EyeDir.]

## src/sh4/game/enemy/en_particle.c
- `EnemyParticleFlameDraw`, pos: the prototype's `pos`: its listing prints the pointer as `float pos[4]`.
- `EnemyParticleFlameDraw`, unused (STAND-IN): the game's stack is aligned to 16 bytes without room for a vector, so the function has a local aligned to 16 that needs no place: a vector that is written and never
  read (its first number or all of it, here or anywhere else in the function), or `__declspec(align(16))` on the float f or d. The prototype has no such local. Which it was is not known.

## src/sh4/game/enemy/en_effect.c
- This file writes out what SCR_X and SCR_Y (sys_env.h) say: the brackets around their argument give three of its functions other code.
- `draw_divide_texture`, a: of its own: f would stand elsewhere in the stack frame.
- The three net functions: the two directions are turned round with sgVector3Neg(v, v), a function with a destination and a source as the prototype has it (`SUB.xyz vf6, vf0, vf4`, w copied): written as
  `v[0] = -v[0]` and so on, two numbers of the sums in the loops are added in the other order.

## src/sh4/game/enemy/pickgirl/en_pickgirl.c
- Places of the tables: bite_pos 0x617010, pickgirl_sticky_bone 0x617020, pickgirl_feet 0x617320, pickgirl_stain_parameter 0x617370, pickgirl_float_parameter 0x61738c, pickgirl_through_parameter 0x6173b0,
  pickgirl_in_wall_parameter 0x6173cc, pickgirl_appear_parameter 0x6173e8, rw_wlks 0x5bb4d4, pickgirl_jump_table 0x617420, hair_bone_name 0x5bb4e4.
- `EnemyEDPickgirlWanderResetTarget`: the linker made this, the next one and EnemyEDPrevSubStep of en_eventdrive.c one function.
- `EnemyPickgirlControlConfront`, the empty question: the game asks this and does nothing: whatever stood here was taken out, in the prototype already. [That something was taken out is a guess.]

## src/sh4/game/enemy/pickgirl/en_pickgirl_hair.c
- pickgirl_hair_target_pos 0xfd0fe0, pickgirl_hair_move_mode 0xfd1020.

## src/sh4/game/enemy/flames/en_flames.c
- Places of the tables: bite_pos 0x5baac0, flames_skeleton 0x615af0, flames_feet 0x615c88, flames_stain_parameter 0x615cd8, flames_float_parameter 0x615cf4, rw_both 0x5baad0, flames_sound 0x5baadc,
  flames_in_wall_parameter 0x615d18, flames_from_wall_parameter 0x615d34, oji_from_wall_parameter 0x615d68, flames_jump_table 0x615da0, damage_sound 0x615de8, light_color 0x615e10.

## src/sh4/game/enemy/kabe/en_kabe.c
- `EnemyKabeDataExtract`, the local `hp`: not in the prototype's listing.
- [Read from the game's enemy_kabe.bin on Dec 22, 2026: the skeleton (bone 0x10 is the right hand, 0x14 the left) and the lengths of the animations. LOOK and EVENT are the same file.]

## src/sh4/game/enemy/kabe/en_kabe_boss.c
- `set_true_boss`, the local `num`: not in the prototype's listing.
- Places: kb_damage_anime 0xfd0fb4, kb_reverse_flag 0xfd0fb8, kb_move_timer 0xfd0fbc, kb_move_timer3 0xfd0fc0, kb_true_boss 0xfd0fc4, kb_move_timer2 0xfd0fc8, kb_all_number 0xfd0fcc.
- `EnemyKabeBossControl`: 480.0f cannot be written METER(2.4f): the constant becomes 43f00001 (c3f00001 with the sign).

## src/sh4/game/enemy/wheel/en_wheel.c
- `EnemyWheelDataExtract`, the local `hp`, and `EnemyWheelControlInit`, the local `wheel_name`: not in the prototype's listing.
- Places of the tables: right_point 0x5bb730, left_point 0x5bb740, wheel_name1 0x5bb750, wheel_name2 0x5bb760, wheel_sound 0x5bb770, hitparts_localpos 0x5bb790, wheel_size 0x617d30, wheel_jump_table 0x617d40.
- Squared distances cannot be written with METER(): the constants become 49742401, 43c80001, 45c80001.
- en_wheel.h: EnemyWheelAnime is one byte on the PS2.
- [Read from the game's enemy_wheel.bin on Dec 22, 2026: the model of type 0 has 5 bones (chair and wheels), that of type 1 has 14.]

## src/sh4/game/enemy/wheel/rail_data.c
- The names of the tables that en_rail.c uses are the developers'; all others and this file's name are ours. In the original these were four files of their own, probably not C: each begins at a multiple of 16, and the
  table stands before its rails, where Microsoft's compiler would put the rails first. One structure for both gives that order.
- Places: en_raildata_bd 0x617d60, en_raildata_hs 0x617e70, en_raildata_test 0x617f50.

## src/sh4/game/enemy/scratch/en_scratch.c
- Places of the tables: move_pattern_table 0x617770, anime_speed 0x5bb510, scratch_float_parameter 0x6177b0, weapon_hit_pos 0x5bb530, seize_pos 0x5bb540, bd03_first_pos 0x5bb550, rw_wlk 0x5bb560, fm_wlk 0x5bb578,
  fs_wlk 0x5bb5c8, rw_wlkr 0x5bb5e0, fs_wlkr 0x5bb5f4, rw_wlkl 0x5bb60c, fs_wlkl 0x5bb620, rw_wlks 0x5bb638, fs_wlks 0x5bb64c, hp_rate 0x5bb664, scratch_jump_table 0x6177d8, sound_scr 0x617824, sound_det
  0x617834.
- `EnemyScratchDraw`: the same bytes as EnemyNurseDraw and the drawing functions of other enemies: the linker kept one of them.
- The walking tables: the headers' types EnemyRwMotion, EnemyFmMotion and EnemyFootStepsData, with the number of entries each has here.

## src/sh4/game/enemy/fat/en_fat.c
- `EnemyFatDraw`: the same code as the other ghosts': the linker kept one for all, among EnemyScratch's functions.
- `FAT_FLOOR_IS_NEAR`: written out in the prototype.

## src/sh4/game/enemy/stages/
- en_stage_building.c: the places for EnemyStageBuildingDoNotEnterArea, from 0x61785c; bd02_lost_item_pos 0x5bb690, bd18_lost_item_pos 0x5bb6b0. CheckInMovableRange is the same bytes as other functions of the program;
  the linker kept one copy of them (0x44bdd0). GetWallThickness: the same bytes in the forest, the water prison, the apartment house and the hospital: the linker kept this one (0x4c15d0).
- en_stage_forest.c, _home.c, _hospital.c: CheckInMovableRange is the same bytes as other functions (kept: 0x44bdd0), and so is GetWallThickness (kept: 0x4c15d0, the building's). fr19_start_pos 0x617900;
  do_not_enter_hs04 0x617928. ...GetAbyssHeightInScene (home, hospital, subway): the same bytes, one copy.
- en_stage_water.c: CheckInMovableRange and CanSprout are the same bytes as other functions (kept: 0x44bdd0, gives 1), and so is GetWallThickness (kept: 0x4c15d0, the building's). water_floor_number 0x617a68.
- en_stage_subway.c: CheckInMovableRange, MayShowShadow (kept: 0x44bdd0, gives 1) and CheckGhostTrap (kept: 0x401010, gives 0) are the same bytes as other functions of the program. subway_floor_number 0x6179ac, _l
  0x6179c8, do_not_enter_sb07 0x6179e4.
- en_stage_3ldk.c, en_stage_last.c: both functions are the same bytes as others of the program, so the linker kept only one copy of each: 0x44bdd0 (gives 1) and 0x401010 (gives 0).
- en_stage_pasthome.c: the first two functions are the same bytes as those of en_stage_home.c; the linker kept that copy (0x4c1910). do_not_enter_cm12 0x617988.

## src/sh4/game/enemy/effect/ and texture/
- en_effect_bloodpool.c: MinusColAry 6155f8, BlendColAry 615604.
- en_effect_demo_ghost.c: bone_data 615620 (aligned: EnemyEffectDemoGhostConstruct shows it); demo_ghost_stain_parameter 615920.
- en_texture.c: en_tex_data 617b78, enemy_tex_work fd1068. EnemyTexTEX0: the linker merged it with the other functions that return 0, at 0x401010.
- en_texture.h: EnemyTexPcTexture 4c5540, EnemyTexPcClutTexture 4c5550, EnemyTexMadePcTexture 4c51a0, earthworm_tex_constructed fd1040.
- en_tex_earthworm.c, head: the PC version draws the same three layers with Direct3D vertex and index buffers: its Construct, Destruct and draw_tex are new code, make_static_packet is empty (its work stands inside
  Construct, which still calls it), post_draw stands inside Load, and send_to_spr is gone (see EnemyTexEarthwormMove). The local names in the PC's own code and the names of its variables are ours.
- en_tex_earthworm.c, places: flesh_vertices 617aa0, flesh_indices 617aa4, bv_vertices 617aa8, bv_indices 617aac, skin_vertices 617ab0, skin_indices 617ab4, bv_ib fd1024, skin_vb fd1028, bv_vb fd102c, flesh_ib
  fd1030, earthworm_tex_work fd1034, flesh_vbuffer fd1038, skin_ib fd103c. The compiler lays variables without a value out by their names: these names were chosen so that it gives the game's order (as `flesh_vb`
  that one would stand second).
- en_tex_earthworm.c, EarthwormTexDrawData.bv_alpha: [17][20] in the prototype's debug data, but its code reads it this way too. EnemyTexEarthwormMove: the first copy is written in place where the PS2 calls
  send_to_spr(pp, tmp_buff, size): with that call here one product has its factors in another order. What the PC had cannot be told from the bytes (docs/stand-ins.md). make_static_packet: nothing of its work is left
  on the PC, but the call was: Construct's place behind draw_tex shows it. draw_tex: the PS2 used s and t as they are; the PC divides them by 256.

## src/pc/d3d_device.c
- `cpu_is_fast`, `rate_known`, `half_rate` (ORDER): Three globals of this file without a value; nothing but d3dStart writes them. The names are ours, chosen plain and so that they give the game's order (tools/order.py).
- There is no prototype for this file.
- `unused_6e8dbc`: 8 bytes that nothing in the program uses, between this file's variables and those of screen_tex.c. Whose they are and what stood there is not known; the name is a placeholder of ours.
- d3dReset: At 0x402e6c the call of sfShadowInit was replaced after the program was built by a jump to 15 new bytes (0x5816e1) that call sfShadowInit and then sfCameraInit.

## src/pc/d3d_pshader.c
- No prototype for this file. That it is a file apart from d3d_vshader.c is shown by the program's data: the three numbers of sh4.h stand in front of the pixel shaders and again in front of the vertex shaders.
- `unused_6e8e58`: 28 bytes that nothing in the program uses, between this file's variables and those of d3d_vshader.c. They are exactly seven numbers, as many as there are pixel shaders, so perhaps a second set of handles; nothing shows it. The name is a placeholder of ours.

## src/pc/d3d_state_names.c
- (folder and file name ours): the last file of the game: tables for a report of Direct3D's states, by number and by name, left over from testing. Nothing reads them, no function of the file is in the program, and the prototype has nothing like the Direct3D tables. The names of those are ours. The first tables are the PS2's, and may be other files' (nothing separates files here: none has the three numbers of sh4.h):
  - a unit matrix: whose is not known (sglib's sg_matrix_unit has its own place in the game);
  - eight times -1. LIKELY ktWaitSyncV_sid and ktWaitSyncV_hid of Konami's library "kt": the prototype's copy of that library has exactly these two arrays of four -1 each, in this order, right behind the pad part's zero_press (its symbols at 0x33d1b0 and 0x33d1c0), and the game's files just before this one are that library's (kt_libpad.c, kt_clamp.c, kt_scene.c). Not proven: values and size fit, no code is left that uses them;
  - the control registers of the PS2's ten DMA channels. The game's own copy, sglib's chcr_addrs, stands with sg_dmaqueue.c; the prototype has the table a second time as `dch`, in Sony's libdma. So LIKELY that one, from the PC's stand-in for Sony's library.
- Behind the last table the game has 0x9875 and 0x9873 (0x6a2fa4). They were written here as `unknown[2]`. That was wrong: they are the C runtime's `_fltused` and `_ldused`, the first 8 of the 20 bytes of data of fpinit.obj, the first member of libcmt.lib in the program (read from the original library: toolchain/downloads, docs/libraries.md; the same member's code is the first library code, 0x575de0, and its 8 bytes without a value the first library memory, 0x13d5128). So the game's own data ends at 0x6a2fa4.
- `unused_13d4b38`: 1,513 to 1,520 bytes that nothing in the program uses, between kt_libpad.c's variables and the C runtime's. Whose they are is not known: one of the last five files. PERHAPS this one: 1,520 bytes are five numbers for each of the 76 states above. The name is a placeholder of ours.

## src/pc/d3d_vshader.c
- No prototype for this file.
- `unused_6e8e78`: 16 bytes that nothing in the program uses, between this file's variables and those of wait_screen.c. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/pc/frame_time.c
- There is no prototype for this file.
- `unused_ecb1d8`: nothing uses these eight bytes between ticks_per_second and frame_limit; what stood here is not known (a third number of the same kind, most likely). The name is a placeholder of ours.
- `unused_ecb1e8`: 24 bytes that nothing in the program uses, between this file's variables and those of main.c. LIKELY three more numbers of this kind, and ecb1d8 above a fourth: frameSetLimit reads ticks_per_second, but nothing in the program sets it, so the file had functions that measured the time and were left out by the linker, and they needed at least the last time and the present one. The names are placeholders of ours.

## src/pc/gs_state.c
- There is no prototype for this file; all names are ours, except the names of the registers' fields, which are Sony's (GS User's Manual).
- The ten `saved_...` (ORDER): Written with = 0 to keep them in the game's order; the developers' names, which gave it by themselves, are lost (docs/stand-ins.md).

## src/pc/input.cpp
- There is no prototype for this file. That all of it was one C++ file is shown by the program: as one file the variables, the texts and the numbers come out in the game's order (the class's tables stand between the mouse's variables and the options' tables, though its code comes last).
- `Input::open`, `Input::quit`: open and quit have no code of their own in the game: the compiler put them into pcInputInit and pcPadQuit, their only callers. That they were functions, and stood here, is likely: the linker met DirectInput8Create before init's tables of data, and `delete` before get's `new`.
- `Input::updateMouse`, `Input::updateJoystick`: The mouse's and the joystick's part of update(). STAND-IN (docs/stand-ins.md): as functions they are ours (names too), and both must be forced, plain `inline` leaves them calls. What is certain: in the game the three calls at the end of update() are calls. If one of the joystick part's two loops (the direction pad's, the buttons') stands in update() itself, the compiler takes what comes after it to run more often and puts updateSubRepeat inline there (tools/compiler/il.py: weighed 64 to 68 against the limit 74, with or without `goto`; with one loop left 80, with none 93). So in the developers' source the loops stood in a function that was put inline. Which, is not known: either loop alone as a forced inline function, with `goto pad` and `goto end` in update() for the early ways out, gives the same bytes. One function per device with `return` is how Microsoft's DirectInput samples are written.
- What comes from Microsoft's samples. Compared with the DirectInput samples of the DirectX 8.1 SDK (`samples/Multimedia/DirectInput`): setRange is the part of joystick.cpp that sets each axis to -1000 to 1000, statement for statement; the effect in Input::init and Input::updateRumble are ffconst.cpp's InitDirectInput and SetDeviceForcesXY, the same fields in nearly the same order and the same root of the sum of two squares; the lines that get a lost mouse back in Input::updateMouse (`while (hr == DIERR_INPUTLOST)`, then DIERR_OTHERAPPHASPRIO and DIERR_NOTACQUIRED) are mouse.cpp's.
- `return hr != DI_OK` in Input::update (MATCH): always 1; but written so that hr is used once more: the matching code shows it.

## src/pc/kt_clamp.c
- the small helpers of Konami's own library "kt", between its pad part and its scene part. Of the functions only ktClampFloat is left (0x575b00); its name is the developers', from the prototype's symbol table. That they [the tables] are this file's follows from the order: they lie between the variables of kt_libpad.c and kt_scene.c, as the function lies between theirs. There is no prototype source for the file, and the prototype's program does not have the tables.

## src/pc/kt_libpad.c
- What is left is what the table in Pad_Read leads to, for the linker never leaves a table out: opening a controller, reading it and closing it. The functions of Sony's pad library that it calls are empty here and give 0; the linker made them one with the many others that do (0x401010).
- The names are the developers' unless a comment says otherwise. The prototype has this library twice: as ktPad... in a library without debug data, whose symbol table names the functions and whose assertions name the file, and as ktpoiPad..., a copy inside sh4/sys/apps/sf_pad2.c with full debug data, which names the structure's fields and the variables too. Which of the two this is cannot be told: only the names of the public functions differ.
- Many of the small functions have no code of their own on the PC, the compiler put them into their callers. The functions stand in the order of the prototype's symbol table: with it the compiler gives the PC's order.
- PadActInfo: the names inside are ours.
- `environment`: LIKELY, no code of the program shows it: the library's own few numbers, 16 bytes right before actdata (13d4b14). Both copies in the prototype have them, and nearly every public function uses them. A variable without a value stands before those with one, so this is its place.
- actdata (in pad_zeroActuate) and zero_press (ORDER) are written with `= { 0 }`: the prototype's library has them among its variables with values, and so the PC's compiler puts them in the order written, actdata before zero_press; without a value their names would put zero_press first.
- Pad_Read, ktPadRead: These two are not in the program: the linker left them out, as nobody calls ktPadRead, but not the table and the three functions in it. Written after the prototype's instructions, without its lock around ktPadRead's loop (a semaphore of the PS2's kernel). In the prototype the table has three entries and Pad_Read counts them; the PC's has a fourth, -1, so its Pad_Read must have looked for that.

## src/pc/libvu0.c
- There is no prototype source for this file; the names are Sony's, from the prototype's symbol table, and the functions stand in the same order as in Sony's library there.
- Why inline assembly: this compiler makes SSE instructions from C only through intrinsics, and those would keep values in registers and choose the registers in order. The game's code loads each pointer from the stack just before use, with registers picked by hand.
- `sceVu0InversMatrix`: it looks like the plain C example of Intel's note AP-928, "Inverse of 4x4 Matrix"; from memory, not compared.
- sceVu0FTOI4Vector, sceVu0ITOF4Vector, sceVu0DropShadowMatrix: not in the PC program: nothing calls them, and the linker removes what nothing calls. What is left of them is three numbers, 16.0, 1/16 and -1.0 (0x5b72a0), in the order of Sony's three functions: a likely guess, not more (docs/stand-ins.md). Their text: FTOI4 and ITOF4 in the way of sceVu0FTOI0Vector, which the game has (Sony's are written for the vector unit); sceVu0DropShadowMatrix from the prototype's own instructions, where it is plain C.
- What Sony's versions do was read from the prototype's vector unit instructions: sceVu0InterVector (0x1040b8) and sceVu0InterVectorXYZ (0x104fe0) give a * t + b * (1 - t), as the plain C versions here; sceVu0TransMatrix (0x1042e0) adds the movement to m[3], as the SSE version here.

## src/pc/main.c
- DataPathType, SoftResetDisable and SoftResetEnable are the prototype's, and WinMain calls what its ColdInit, WarmInit and MainLoop call, one after the other. Other names are ours, but for `skip_draw`, which an earlier note calls the developers'.
- DataPathType: The developers' name: seven functions of the prototype call DataPathType where the PC's call this.
- `unused_ecb214`: nothing uses these four bytes; what stood here is not known. The prototype counts here how long no button is pressed (idle_count, in SoftResetCheck), but a static of that function would stand behind movie_path.
- `cpu_has_sse`: name ours. It stands in this block, so it is this file's.
- `pcSavedPlaceWaits`: name ours. Only game_3ldk.c and game_anotherworld.c use it, but it stands in this block.
- SoftResetCheck of the prototype (0x220680): counts frames while sfPadGet(0) gives 0 and the sticks are still, and says yes after 120 * sfSysEnvFPS() of them, or when (sfPadGet(0) & 0xf00) == 0xf00.
- The messages' lines were read from the program's resources ML_ErrMsg 104 to 109. Line 7 is "(NO USE)" in all languages but Japanese, where it says that 3D functions are missing.
- Places of the variables: boot_status ecb200, soft_reset_enable ecb210, unused_ecb214 ecb214, frame_skipped ecb218, movie_path ecb220, pcFrameSkip ecb324, use_counter ecb328, next_time ecb330, language ecb338, error_text ecb340, cpu_class ed4f40, filter_keys_flags ed4f44, toggle_keys_flags ed4f48, sticky_keys_flags ed4f4c, cpu_has_sse ed4f50, cpu_has_3dnow ed4f54, video_memory ed4f58, video_memory_free ed4f5c, keys ed4f60, keys_pressed ed5360, minimized ed5760, pcSavedPlaceWaits ed5764, only_one ed5768, skip_draw ed576c, quit_fade ed5770, now 13dc390, per_second 13dc398, screen_size_wanted 610dd4, screen_size 610dd8, frame_ticks 610ddc, unused_610de0 610de0.

## src/pc/options.c
- The option menu's table (0x654cc0) holds the addresses of the fifteen functions. There is no prototype for this file.
- The fifteen are misc_option.h's, a header of the developers': the linker kept this file's copies, the first in link order. So this file, or the file whose start this is, saw that header (known from the complete link, tools/link/konami.py).
- `#include "misc_option.h"` only behind the first two functions: in the program the two functions stand before the header's.

## src/pc/preload.c
- There is no prototype for this file.
- `NO_PC_FLOATS`: the game has sg_anime.c's variables right behind main.c's and the C++ files'.

## src/pc/ps2_sys.c
- Folder and file name ours.
- What is known. The game's program begins with two functions that no other file of ours accounts for, in front of libvu0.c's first one: a lone `ret` at 0x401000 and `xor eax,eax; ret` at 0x401010, both padded by the compiler. So a file stood first in the link that had at least one empty function and one that gives 0. The linker made every function of either kind in the whole program one with these two (docs/final-link.md, "What the linker does"), so the bytes cannot show which names the file held. Of every call below it is proven that matching code of ours calls 0x401000 or 0x401010 there. That it is this name, and not another with the same code, the bytes cannot show: it is what the prototype calls at that place.
- What is a guess. That this first file is the home of exactly these names: they are the ones the prototype has no source file for (they come from Sony's and CRI's libraries there), and a file of empty stand-ins for them is the plainest thing a PC port needs. The developers may have had several such files, or more in this one. The file has no copy of sh4.h's three numbers: the game's first copy is libvu0.c's (0x5d5080). Parameter lists are Sony's and CRI's as far as our callers show them; the order of the functions is ours, chosen so that an empty one comes first, as in the game.
- Used only by functions the linker removed, so no address shows what they give (0 is our choice): the sceSif... functions.
- Parked here, not known to be this file's: empty functions the game calls whose own file cannot be told. Each call is proven as above; the linker needs each name defined once, and this is the one file of the game that is known to have held functions of the two kinds.
- ktMtapBusy gives 0 in the prototype too, where it stands beside ktMtapInit, in a file of kt that we lack. ktpoiPadSetActuater and ktpoiPadQuit: in the prototype they stand in sf_pad2.c with the rest of that pad code; the PC's sf_pad2.c has none of it left and calls these two as functions of another file.
- pcEmpty, deviceEmpty, sysError, pcSoundSetOutput, waitScreenNeeded: All five names are ours, and so are the parameter lists (what the callers hand over).
- xbSaveMakeRoom: The game has it at 0x4d27b0, as one jump to the function at 0x44bdd0 that says 1: so it only went on to a function without parameters, of another file, that says 1. Which one is not known: xbSaveHasDrive (pc/save_data.cpp) is our choice. Name ours.

## src/pc/resource_cache.cpp
- The file's code stands from 0x415f20 to 0x41783e. There is no prototype for this file.
- The headers whose code is in it: <map>, <xtree>, <xstring> and <stdexcept> (toolchain/msvc7.0/Include). FLAGS /GX: the map's functions have exception frames in the game.
- How this file is proven. tools/match.py finds a function by a plain name, so it checks the twelve functions with a `// PC` line. The functions the compiler makes from templates (ResourceList's and the library's) and the compiler's own helpers have no plain name; they are proven by `python3 -I tools/prove_templates.py src/pc/resource_cache.cpp --range 415f20 41783e`, which follows every call and address from the twelve and from the file's start-up list and compares each piece at the place the game really uses: 0x415f20 to 0x41783e are identical byte for byte, with the tables for exceptions, the objects' construction at start-up and destruction at exit. The `// PCT` lines say where ResourceList's functions are; that tool checks them.
- `_Xlen`, `_Xran`: Microsoft's string class reports a length that is too long or a position past the end through these two functions of its library. The game has no trace of that library part (neither the functions nor their texts "string too long" and "invalid string position"), and its string functions are exactly what the compiler makes when the two are empty and known to it: no test, no call. So Konami's source, or a header of theirs, defined them empty; here is as good a place as any. (The strings are only the texts inside the map's two exceptions.)
- releaseAll: `while`, not `for`: so that the map's clearing function stays a call. `it++`, not `++it`: for the order of the map's functions.
- The six lists: In this order they are made at start-up (0x5b6160 to 0x5b6215) and, the kept ones first, destroyed at exit (0x5b6230 to 0x5b628a). The names are ours, chosen so that the compiler puts the lists into the game's order in memory.
- Places: fileTexMap ed5774, lastingVbMap ed5784, fileIbMap ed5794, fileVbMap ed57a4, lastingTexMap ed57b4, lastingIbMap ed57c4.

## src/pc/screen_tex.c
- There is no prototype for this file.
- The `unused_` variables are placeholders of ours: nothing uses those 20 bytes. Perhaps all of 6e8dc4 to 6e8df0 was one structure.
- Places of the variables: screen_copy_tex 13dc3a0, screen_scale_x 5d5264, screen_scale_y 5d5268, screen_unused2 5d526c, screen_unused3 5d5270, target_tex 6e8dc4, scr_h 6e8dd0, scr_w 6e8de0, init_unused 6e8de4, init_again 6e8de8, work_tex_512 6e8df0, work_tex_4096 6e8df4, work_tex_256 6e8df8, work_tex_128 6e8dfc, work_save_512 6e8e00, work_save_4096 6e8e04, work_save_256 6e8e08, work_save_128 6e8e0c. work_tex_4096 is not static: raster.c draws it.

## src/pc/sound/sound.cpp
- Folder and file name ours; the functions' names are partly those the game's side, src/sh4/sys/sound, chose.
- Places of the variables: sound_on 6018d8, paused_before 6e8fd0, sound_engine 6e8fd8.

## src/pc/sound/sound_engine.cpp
- Place of `no_time`: ecb188.
- `SoundEngine::setOutput`, the local `unused`: the stack frame shows that there was a vector here that nothing uses.
- `PLACE_BEHIND_CAMERA`: the order of the first two lines is proven by the code.
- `SoundEngine::startTrack`, `t->timed = 0`: so the keeping in time is never used; written through a pointer, else the compiler drops the rest.

## src/pc/sound/sound_pack.cpp
- `FILL_BLOCK`: A macro, because the compiler treated the code as if it stood written out in each of the four functions.
- Places of the variables: seq_pack_names 6017d0, reverb_by_stage 601818, unused_time 6e8fc8.

## src/pc/sound/sound_stream.cpp
- `SoundStreams::decodeFrame`: Konami wrote this one in assembly: no compiler pushes 16-bit registers in the middle of a loop.

## src/pc/wait_screen.c
- Folder, file and function names ours. There is no prototype for this file. The question waitScreenNeeded is 0x401010. Place of `allowed`: 6e8e88.
- `unused_6e8e8c`: 6e8e8c: 12 bytes that nothing in the program uses, between this file's variables and those of input.cpp (4 to 12 bytes: input.cpp's begin on a line of 8). Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sglib/camera/sg_screen.c
- `sgScreenWindowAspect`: somebody changed it in the finished program, by hand: its place now holds code that this compiler does not write and that jumps to 0x005a9350, between two other functions, to return 0.78125, or 0.5825 for a wide display (the byte at 0x01091af0). Of the original only the last instruction is left, a `ret` at 0x0041d616: exactly where the code below ends.

## src/sglib/intersect/sg_polygon.c
- `v0`, `v1`, `v2` in sgPolygonGetPlane: without them two products come out reversed
- `vf4`, `vf5`, `vf6`: nothing on the PC uses these three. The game's block has room for three more vectors, two between vf10 and vf11 and one between vf13 and vf20: where the names vf6, vf4 and vf5 put them (tools/order.py). In the prototype every function of this file works with vf4, vf5 and vf6: they are the registers of the PS2's inline vector functions
- `unused_ed7508`: ed7508: 16 bytes that nothing in the program uses, between this file's variables and those of sg_polypool.c. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sglib/math/sg_math_custom.c
- `radian_from_turn24_xmm`, `turn24_from_radian_xmm`: ed7988. Both names are ours, both variables not in the PS2 prototype; the names are chosen so that their keys give the game's order: this one before mt_state, the other behind it (tools/order.py)

## src/sglib/math/sg_vu0_micro.c
- `sgVu0QuatAdjustToNormal`: The names of the local variables are ours. The PS2 version is a program for vector unit 0; the PC code still counts signs as that unit's flags did. The statements stand in the order of that program's instructions, and its three jumps are gotos: the program is in the prototype (the packet sgVu0SendMicroCode sends, instructions 307 to 366; tools/ps2_vu.py prints it). a, b, c, d, e, t are the unit's vf4, vf2, vf5, vf10, vf6, vf7; acc its accumulator; f the value whose sign it kept.
- its first `f = c[0] + 1.0f`: 316: the unit added to set its sign flag; read four instructions later
- its second `f = c[0] + 1.0f`: 328: the same addition again, before the root
- other instruction numbers in it: 307 `e[1] = c[1] - 1.0f`, 324 `goto vertical`, 345 the label `turn`, and at the label `vertical`: 343: the normal is (0, 1, 0)

## src/sglib/renderer/EMrender/sg_emrender_ot.c
- `sgEMRenderSotInit`: sgEMRenderSotInit is not in the PC program (nobody calls it, so the linker left it out) and cannot be compared; it is written after the prototype. The PC program has room between sot_work and sot_env_work for the buffers only this function uses (and 4 bytes more), so it was in the PC's source. As it never runs, sgEMRenderSotEnv always gives 0, and the list is reset and linked without ever having been set up. [In the program only sgEMRenderSot (0x422e20) names the address of sot_work, 0xf1884c: looked for on Dec 22, 2026.]
- `sgEMRenderOtPacketBufferFix`: A TIE (docs/open-functions.md): the game loads `size` first and single_buffer_top second, the other way round than in its twin sfOtPacketBufferFix. Which comes first hangs on how many declarations stand in front of the function, not on its text (about 48 amounts of 64 give the game's order here). So it matches or not as the headers change.
- `pkbuff`: 0xed8848

## src/sglib/renderer/EMrender/sg_emrender_sub.c
- the file: The file must have held more: the prototype's debug data names an array of 6 bytes here (side_order below) and an enum NEGATIVE, ZERO, POSITIVE that nothing uses, and the PC program has room for three more vectors among the registers below (0xf28ac0: vf11, vf16, vf18).
- the registers: The names of the registers and instructions are Sony's, as in the prototype's code; the PC's are lost.
- `side_order`: 0x611348 not used by anything; name ours. Perhaps the order in which the six sides were tested
- `ACC`: the accumulator: sums are built up here. Name ours, the register's own: its key puts it before vf10, where the game has it (f28a90)
- `vf11`, `vf16`, `vf18`: Three more registers that nothing on the PC uses: the game's block has 48 unused bytes between vf24 and vf25 (0xf28ac0). Of the unit's registers the names vf29, vf11, vf16 and vf18 put a variable there; which three they were is a guess (sg_polygon.c works with vf11 and vf16), and so is that they were registers at all.
- `unused_registers`: Not the developers' (docs/stand-ins.md): nobody calls it. A static that the source never mentions gets no place in the block; how the developers' source mentioned the three is not known.

## src/sglib/renderer/EMrender/sg_emrender_texture.c
- EnemyNowStage, EnemyNowScene: the enemies' names for gamew.stage and gamew.scene; the renderer may have called others that the linker made one with them
- `dummy_tex`: 0xf28b34 PC, name ours (its key puts it before tex_data_addr in model3_texture.c, as in the game): handed to the TEX0 functions in place of the real texture
- `pcEMTextureNow`: 0xf28b44

## src/sglib/renderer/EMrender/sg_emrender_vu0.c
- the packet heads: Not in the PC program: the setting up of the two packet heads (InitVUEnv, InitGSEnv). InitGSEnv must still have been in the PC's source: its table is there (0x611380), as large and with the same contents as the one of sg_emrender_vu1.c.
- the types: the developers' union, less the members nothing here uses. The names of the types here are ours, except sgEMDrawPart and TrianglePacket.
- `sg_emrender_vu0_load` (0xf28d60), `sg_emrender_vu0_light_load` (0xf28d80): Their size is ours: 32 bytes is the distance to what follows.
- the DMA and VIF macros: Sony's names, the macros are ours.
- `vu_current_block_matrix` 0xf28b50, `vu0_current_backclip` 0xf28b54, `block_lighting_status`: 0xf28b58
- `ExecShaderRender`: Called with a parameter it does not have, as in the prototype.
- [Added Dec 22, 2026, from a scan of original/gog-v7/data for the head 0xfc030001: 380 room models; a third group with blocks is in em_test.bin and in 40 files of rooms (bd, hs, mz, rl, sb), 62 blocks. The first seven numbers of each such block's part are 0, so sgEMDrawPart.nloop would be read as 0.]

## src/sglib/renderer/EMrender/sg_emrender_vu1.c
- pcFileRoomPartGetBuffers: pcFileRoomPartGetBuffers comes from pc_room_part.h (the linker kept this file's copy).
- `UpdateLightVU`: The prototype asks in the same order, but has no second way: it changes nothing then.
- `mt`, `fog` and the other statics: names of the statics in this file's functions are ours; chosen so that their keys give the game's order (tools/order.py)
- `light_mat`: 64 bytes at 0xf28ea0 that no code uses. That they were a matrix of this function, its name, and the line that only mentions it are guesses of ours (docs/stand-ins.md).
- `vu_current_block_matrix` 0xf28e20, `vu1_gs_env` 0xf28e28, `block_lighting_status`: 0xf28ee0
- `unused_f28f50`: f28f50: 32 bytes that nothing in the program uses, between this file's variables and those of sg_svrender.c. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sglib/renderer/SVrender/sg_svrender.c
- bodies: The prototype's GetProjectionScreenMatrix and sgSVRenderUpdateLights have no body of their own on the PC: they sit inside their callers. sgSVRenderStateSetScreen goes through a pointer to sv_work, two other setters do not: their stack frames show it.
- `GetProjectionScreenMatrix`: It has no body of its own on the PC (it sits inside sgSVRenderUpdateMatrices), so the parameter list is the prototype's.

## src/sglib/renderer/SVrender/sg_svrender_vd_vu1.c
- the functions: SendMeshVU1 has the prototype's name for the function with the same task; its code and DrawVolume are the PC's own (no prototype, local names ours). Of the prototype's other functions, sgSVRenderInitVUEnv and sgSVRenderLoadVU1MicroProgram are empty on the PC (0x401000: the linker made all empty functions one; that they stood in this file is the prototype's word) and UpdateVUEnv and UpdateGSEnv are not in the program.
- `SVVolume`: One structure, 16-byte aligned: the game's code treats the counters as part of an aligned thing (sgSVRenderDrawVolumeVU1 has a frame pointer only for that).
- `xitop`: Four bytes (0xf3d990) that nothing uses. The prototype's file has one static of that size, xitop (the vector unit's counter register of that name); that it is the one here is a guess (docs/stand-ins.md).
- `unused_xitop`: Not the developers' (docs/stand-ins.md): nobody calls it. A static that the source never mentions gets no place in the block; the prototype's functions that are not in the PC program (UpdateVUEnv, UpdateGSEnv) may have mentioned it.
- `shadow_volume` 0xf2a880, `sv_buffer_page` 0xf3d994, `sv_vb` 0xf3d998, `sv_front_ib` 0xf3d9a0, `sv_back_ib` 0xf3d9a8, `sv_side_ib`: 0xf3d9b0
- [Added Dec 22, 2026, from a scan of original/gog-v7/data for the head 0x0fc07000: 132 shadow models, at most 896 triangles and 1678 points (both sets) in one, at most 86 points in a mesh; one mesh of two triangles (eil.bin at 0xd9400).]

## src/sglib/renderer/TErender/light.c
- bodies: The prototype's LightPointer, LightPos, LightDir, UpdateIntensity, UpdateFParam, UpdateSParam, LightSetFalloff and LightSetSpread sit inside their callers on the PC; LightReflectionColor is not in the program (nothing uses it). Whether the Update... functions are static cannot be seen: they take no arguments or keep them on the stack.
- `ktVu0ApplyMatrixXYZ1`, `ktVu0ApplyMatrixXYZ0`: the two functions of the kt header that this file keeps the program's copy of: see sg_renderer.h

## src/sglib/renderer/TErender/model3.c
- against the prototype: Against the prototype: Model3DrawPre and Model3DrawPost now set Direct3D up and tidy it; MakeParams hands the view-to-screen matrix and the fog to the vertex shaders; Model3Draw no longer calls Model3ExecFunc or a draw hook, and SortEnvPrim, Model3Wait and Model3ExecFunc are not in the program. Model3NSkeletons is at 0x4cf770, one with an identical function elsewhere.

## src/sglib/renderer/TErender/model3_env.c
- the small functions: The other small functions of the prototype are inside Model3EnvReset and the like, or nothing calls them.
- [Added Dec 22, 2026: test_kinds is at 0x6115f8; what Model3EnvSetTEST would read as entry -1, at 0x6115e8, is this file's ftoi_ofs, 0.49. As a kind that is a number Model3EnvApplyTEST does not know, so it would set nothing.]

## src/sglib/renderer/TErender/model3_texture.c
- bodies: sgModel3TextureData and sgModel3GlobalTextureData are inside their callers.
- `dummy_tex`: 0xf4e844 PC, name ours (its key puts it before tex_data_addr in model3_texture.c, as in the game): handed to the TEX0 functions in place of the real texture
- `tex_data_addr` 0xf4e854, `global_tex_data_addr`: 0xf4e858

## src/sglib/renderer/TErender/model3_vu1.c
- the PC's own functions: DrawPart, SetPartTexture and DrawSortedParts are the PC's own: there is no prototype for them (the prototype's DrawPart builds a packet and has nothing in common with this one), so their local names are ours, but for those the PC developers took over from the prototype's MakeVu1PartTransferPacket (matrices, skeletons, pairs, n_cluster_data, cluster_data_top, cluster_nodes, envelope_matrices).
- `eileen_special` 0xf63720, `n_crop_vertices` 0xf63724: these two are written here, behind InitData: the game has them behind its `initialized` (tools/order.py)
- `EileenSpMakePacket`: On the PS2 it builds the packet for Eileen's special texture from the parameters (452 bytes of code).
- `PartVertex`: The shaders' vertex declaration (0x5d5698) gives the five groups
- the two calls that get a mesh's buffers: each call ends by writing the buffer's address to where it has just read it from, which the game's code does too
- `DrawParts`: The prototype's loop drew each part at once.
- places: all_data_page 0xf4e860, sorted_parts 0xf4e868, all_data_db 0xf51a70, parallel_lcm 0xf52930, parallel_nlm 0xf52970, crop_vertices 0xf529b0, all_data 0xf629b0, part_matrices 0xf629c0, parallel_nlm_t 0xf63640, n_sorted_parts 0xf63680, drawing_vu0_parts 0xf63700, eileen_special_part 0xf63704, n_point_lights 0xf63708, reflection_dir 0xf6370c, reflection_brightness 0xf63718, texture_now: 0x611720

## src/sglib/sort/OT/sg_sot.c
- sgSotSetGiftagWithEnv has no address of its own: nothing outside calls it, and sgSotSetGiftag contains it.
- 6a7d90 in place of the PS2's 16 KB of fast memory

## src/sglib/utility/dma/sg_dma.c
- Of the prototype's other functions the PC program calls six, and each call leads to the one empty function at 0x401000: they are written here empty, at the prototype's places and with its parameters. That they stood in this file on the PC too is the prototype's word, not proven: the linker made all empty functions one. Nothing calls sgDmaQuit, sgDmaStartQueueMode, sgDmaEndQueueMode and sgDmaSendN, so nothing shows what the PC had of them: not written.
- the fields' names are the developers', the structure's is not known
- Only functions that are not in the program can have used them (tadr_addrs, madr_addrs, qwc_addrs)

## src/sglib/utility/dma/sg_dmaqueue.c
- Of the prototype's 13 functions the PC program has only the one that prepares it (dump_error_channel, AddTask, RemoveTask, ExecTask, sgDmaQueueHandler, sgDmaQueueQuit, sgDmaQueueChannelStart, sgDmaQueueChannelStop, sgDmaQueueEntryTask, sgDmaQueueSync, sgDmaQueueSend and sgDmaQueueSendN are gone).
- _DmaTask: the structure's and the fields' names are the developers'
- the channels' control registers; only functions that are not in the program can have used them

## src/sglib/utility/packet/sg_packet.c
- Not on the PC: sgPacketVif1DirectOpen, sgPacketGifTagOpen, sgPacketGifTagSetPrim.
- the variables' names are the developers'
- reglist_giftag: not used by anything, in the prototype too: EOP and REGLIST
- A stack of four packets under construction. The prototype's debug data has the structure (unnamed; the name is ours) and the two variables, and the PC has their 72 bytes. The two functions are ours, the plainest use the structure allows; nobody calls them and they cannot be compared.

## src/sh4/game/effect/erode_crack_3ldk.c
- On the PS2 this code belongs to the flat's own program part, which the prototype we have does not contain.
- `sfWork4`: Sony's qword, cut down to what is used
- `PolyRTgt, CoreRTgt, GrowT` in GroupErodeCrack3LDK_EffectInstanceRenewal: after those of the function above
- `L2PDir` in calc_light_vector_for_emboss: at first also the light's place: the prototype has LPos for that
- `unused` in draw_one_crack_line: the check of the stack at the end shows that there was a buffer
- `EmbossOfsVec` in ErodeCrack3LDK_DrawData: the PC version has it, but uses the core's own

## src/sh4/game/effect/filter/game_light_fog.c
- The prototype also makes a picture from the depth buffer, so that things in front of a light hide its glow; the PC version leaves that out, but the order of its functions and two constants (METER(4.0f), METER(7.0f)) show that the code for it still stood here.
- The tables ChildData and FarFogData: Nothing uses the two tables, in the prototype either
- `if (0) make_framebuf_alpha_constant_back_of_a_pos(...)` in Lff_Draw: how the PC version switched it off is not known (docs/stand-ins.md). Certain: Lff_Draw mentions the function (it stands behind Lff_AddAllSceneLight in the game: one round later than without the mention), and LtViewPos is not handed over (its stores would stay)
- `LtViewPos` in Lff_Draw: the prototype looks here whether something hides the light; not used
- `FillAllFrameBufferWithSameSizeSplite`: The prototype packs the last parameters differently

## src/sh4/game/effect/hit_blood_splash.c
- `init_HBSplash`: DirVec[0] is added to all three parts of the speed; surely a slip, but the prototype has it too
- `1960.0f` (gravity) in move_blood_splash cannot be written METER(9.8f): the constant becomes 44f50001.

## src/sh4/game/effect/last_pool_surface.c
- `PoolVtNo2TexT_Data`: numbers of the rings' texture places, but not those in use; nobody uses the table, in the prototype either

## src/sh4/game/effect/particle/candlestick_fire.c
- `TestPos0`, `TestPos1`: not in the PS2 prototype, nobody uses them. They may also belong to a file of their own before this one (see cut_particle.c). Places: 612320 and 612330

## src/sh4/game/effect/particle/drop_liquid.c
- Make_RippleLiquidOnFloor_Packet, the `default:` with an empty statement: a statement stood here that left no code, probably an error message

## src/sh4/game/effect/particle/fall_water.c
- Make_FallWater_Packet, `SideViewVec[0] = (...)`: these brackets change the compiler's order

## src/sh4/game/effect/particle/game_tex_fog.c
- draw_one_ptcl, `AroundVtCol`: not used, but it brings the /GS check. The prototype's has more members
- draw_one_ptcl, `Axz`: written so: the game's number is 1 / (1.3f * 200), last bit and all; with METER(1.3f) it is off by one
- TexFog_Calc, `AlphaRate` with x twice: the game takes x here again, where y must have been meant; the prototype too

## src/sh4/game/effect/particle/spark_smoke.c
- Generate_OnePtcl, `SparkSizeRate = (...)`: without the outer brackets the compiler orders this differently
- Make_Spark_Packet, `static int No`: No's place in memory shows that it stood in a block of its own

## src/sh4/game/effect/particle/splay.c
- calc_poly_longate_param_by_move, `NextWldPos`: NextPos in the prototype, but the names of locals order the stack, and that name does not fit

## src/sh4/game/effect/stungun.c
- calc_stungun_func: nothing to do; empty functions are one in the game, at 0x401000

## src/sh4/game/event/3ldk0/ev_3ldk0_demo.c
- `ev_3ldk0_goto_passageway(int arg)`: arg: nobody reads it, so the prototype's listing leaves it out; its name and type are ours. That it is there, the game shows twice: ev_3ldk0_etc.c pushes a 0 for it, and only with a constant argument is the function cheap enough for the compiler to put it inline in ev_3ldk0_rl00_200_end below, as the game has it (tools/compiler/il.py: cost 71 against the limit 74; without a parameter 76).
- Of the ending with the saucer the PS2 prototype has only the name of its event, ev_3ldk0_UFO; its functions' names are ours. Not on the PC under their own names: rl01_014_destruct (only returns 1, as many others); MemoryStackAlloc, MemoryStackSaveFree (inline). [ev_3ldk0_UFO: its address 0x61a328 stands nowhere in the program's file, so no table or code leads to it.]

## src/sh4/game/event/3ldk0/ev_3ldk0_demowake.c
- `ev_wakedemo_common_end`, the seven static vectors and the angle: written inside this block: with its number (2) in their names the seven stand in the game's order (tools/order.py). The game has room for eight more vectors between vz and prot (fd1c60) that no code uses.

## src/sh4/game/event/3ldk0/ev_3ldk0_etc.c
- Not on the PC under their own names (one with others): ev_3ldk0_rl00_189_exec, ev_3ldk0_phone_draw.
- 2207: The prototype has only its "_off" function; the other names are ours. [The addresses of the two drivers, 0x61aa18 and 0x61aa44, stand nowhere in the program's file, so no table or code leads to them.]
- `ev_3ldk0_2202_exec`, `unknown`: STAND-IN (docs/stand-ins.md): a vector stood here that was set and never read: the game aligns the stack to 16 bytes, and the prototype's lines have three lines of declarations here (its neighbors _draw and _end have one) and a line without code before `return 0`. Its name and values are not known.

## src/sh4/game/event/3ldk0/ev_3ldk0_okimono.c
- Not on the PC under their own names: PlateDestruct, WalterBodyDestruct, GofuShimiDestruct and KabeShimiDestruct (one with others that hand an object's work to sfCharacterDestruct) and the empty ones: HandPrintDestruct, TextPrintDestruct, PlateExec, WalterBodyExec, WalterBodyDraw, GofuShimiDraw, KabeShimiExec, DoorTextDestruct, DoorTextExec. The prototype has them.
- `gofu_monsho_alpha`, `cross_obj`: fd1f18: the prototype's, unused there too. That the game's 8 bytes are these is likely, not proven. `unused_okimono`: nobody calls it. A static that is mentioned nowhere gets no place.

## src/sh4/game/event/3ldk0/ev_3ldk0_peepdoor.c
- [Who is in demos 45 to 150 (rl) and 34 to 39 (bd) was read on Dec 22, 2026 from the heads of the demos in the game's own demo/rl.sh4 and demo/bd.sh4 (places: rl_index and bd_index in sys_sound_index.h; layout: sfSqtHeader and sfSqtCharacterHead in sf_geometry.h). Characters of 300 and up: 56 501, 307; 58 307, 304; 59 507, 310; 61 506, 307, 310; 64 310, 516; 75 509, 307; 101 501, 307; 107 310; 131 535, 310; 132 to 134 310; 135 and 136 304; 137 315; 138 307; 139 322; bd: 34 613, 300; 35 505, 300, 304; 36 603, 602, 303, 505, 300, 304; 37 612, 303, 300, 313; 39 303, 317, 407. The file names (sf_filetable.c: ein, ric, jan, kl1, hen ...) and the subtitles say who they are.]

## src/sh4/game/event/3ldk0/ev_3ldk0_peeproom.c
- [The texts of pack 4 named in this folder's comments (276 "It looks like Eileen is okay.", 277 "I can't see her...", 209 "BETTER CHECK ON YOUR NEIGHBOR SOON!", 268 the ceiling fan, 372 to 394 the radio) were read on Dec 22, 2026 from data/message_room0_e.bin. The first word of its table is the number of texts, so text n is entry n + 1.]

## src/sh4/game/event/3ldk0/ev_3ldk0_radio.c
- Not on the PC under its own name: RadioLiquidCrystalDestruct (one with others that hand an object's work to sfCharacterDestruct).

## src/sh4/game/event/3ldk0/ev_3ldk0_text.c
- Not on the PC under their own names (one with others): RL00FridgeIsOpen.

## src/sh4/game/event/3ldk0/msg_ev_3ldk0.c
- What the prototype does not have, and is named by us: the programs with the numbers 088, 093, 108, 1331, 1333, 1335, 1336, 142, 147, 167, 2219, 2310, 2320, 3069 to 3073, 3088, 3089 (after their events), Msg_1304_02, Msg_1324_02 to 04, Msg_1338_09 (after the numbers of their texts), Msg3ldk0_166_first and Msg3ldk0_plate_... (nobody uses these four).

## src/sh4/game/event/building0/ev_building0_demo.c
- [What the demos show was read on Dec 22, 2026 from their characters (demo/bd.sh4) and their subtitles (pack 8, data/message_building0_e.bin, texts 0 to 36).]

## src/sh4/game/event/forest0/ev_forest0_demo.c
- Not on the PC under their own names: ev_forest0_fr01_090_end (one with ev_building0_bd18_111_end), ev_forest0_fr06_jasper_init (one with ev_forest0_fr09_jasper_init).
- jasper_choco_flag: 0xfd22d0. The prototype's; nothing uses it, there or here. Not the developers' (docs/stand-ins.md): nobody calls it [unused_jasper_choco_flag]. A static that the source never mentions gets no place in the block; how the developers' source mentioned the flag is not known.

## src/sh4/game/event/forest0/ev_forest0_etc.c
- Not on the PC under their own names (one of many functions that return 1): ev_forest0_fr22_medal_exec, ev_forest0_fr17_095b_exec, jas_finish; (one with an equal function of another level): ev_forest0_fr20_098_draw and _fr07_thing_fall_draw (4e4760), ev_forest0_fr22_medal_end and _fr07_thing_fall_end (4e4780), ev_forest0_fr_child_draw, _wheelchair_draw, _dool_draw (4e56f0), ev_forest0_fr_child_end, _wheelchair_end, _dool_end (4e5710).

## src/sh4/game/event/forest0/ev_forest0_text.c
- Not on the PC under its own name: ev_forest0_fr22_185_init (one with equal functions, 4fd820).

## src/sh4/game/event/home0/ev_home0_demo.c
- Not on the PC under its own name, because the linker made it one with an equal function: ie24_reset_transparency (507240).
- the bell. The prototype has only its line, all empty

## src/sh4/game/event/home0/ev_home0_etc.c
- Not on the PC under their own names, because the linker made them one with equal functions: ev_home0_ie24_141_end, _redpaper_exec, ev_home0_ie24_144b_init, ev_ie01_rocker_end, ev_ie24_footmark_exec and _end (all return 1), ev_ie01_rocker_draw (4e4760), ev_ie05_refrigerator_cld_pos (4ea8a0), reset_transparency (507240), ev_home0_killer_draw (empty), ev_cam_ie17_man_trgchk (one with ev_cam_ie01_man_trgchk).
- ev_ie05_refrigerator_cld_init: sgPolyPool *pool; here and below not in the prototype
- ev_ie05_refrigerator_cld_pos: one with pipe_hit_pos_set of the water world

## src/sh4/game/event/hospital0/ev_hospital0_demo.c
- Not on the PC under their own names, because the linker made them one with equal functions: ev_hospital0_hs01_155_exec (4e4e40), ev_hospital0_hs06_045_end (4e10e0).
- hs01_set_continue (ev_hospital0.h) is written in gamemain/game_hospital.c only: among the program's globals without a value the game has it where that file's stand (13d8080), and the linker goes by the first file that has it (tools/order.py)
- ev_hospital0_hs04_2290_end: the prototype has no function of its own there

## src/sh4/game/event/hospital0/ev_hospital0_etc.c
- Not on the PC under their own names, because the linker made them one with equal functions: ev_hospital0_eil_medal_draw and _end (4e56f0, 4e5710), _eil_wig_draw, _hs09_photo_draw, _hs13_ceiling_fall_draw, _hs14_cage_fall_draw, _hs32_door_draw (all at hs28_corpse_draw), _hs09_photo_end, _hs32_door_end (both at hs28_corpse_end), _hs14_cage_door_access_init (4e0ba0).
- `CEIL_CAM_VIEW_ANGLE`: the prototype has it in a variable, ceilCamViewAngle. `CAGE_CAM_VIEW_ANGLE`: cageCamViewAngle in the prototype.
- `if (obj->step == CEILING_STEP_QUAKE) {` in ev_hospital0_hs13_ceiling_fall_exec: the function's 7th `{`, as bQuake's place in memory shows (tools/order.py): so one `if` above has braces too.
- `static float rot = 0.0f` in ev_hospital0_hs14_cage_fall_maphit_exec: with a value: the game has it behind all of this file's variables without one (fd331c).
- What the things are (the eye, the hair, the trays with limbs or cloths, the corpse under a cloth, the spikes, the photo) was seen by drawing the models and textures of the game's own files hs01, hs09, hs13, hs14, hs20, hs21 and hs28.bin. The spikes' tips: the model reaches 169.5 below its middle, which stops at -519.5, so -350, 1.75 m above the floor. [added, not an old comment]

## src/sh4/game/event/pasthome0/ev_pasthome0_demo.c
- Not on the PC under their own names, because the linker made them one with equal functions: cm24_reset_transparency (507240), ev_home0_cm24_2282_trg (returns 1).

## src/sh4/game/event/pasthome0/ev_pasthome0_etc.c
- Not on the PC under their own names, because the linker made them one with equal functions: ev_pasthome_cm_father_draw, _cm03_chain_exec, _cm09_bdoor_exec, _cm24_bdoor_exec, _cm01_skbook_exec (return 1), ev_pasthome_cm_father_reset_transparency (507240), the draw and end functions of chain, bdoor and skbook (4e5d30, 4e5d50), those of th, wm and ob (4e56f0, 4e5710), ev_pasthome_cm11_wm_exec (one with _cm24_th_exec, 4e61c0: the list of the scene's objects points there).
- What bdoor, skbook, cls, hiseki, ch00, th, wm, ob and the figures are was seen by drawing the models and textures of the game's own files cm01, cm02, cm03, cm09, cm11, cm12, cm16 and cm24.bin (the doors' textures carry the numbers 105 and 302). Which side of the line each set is on follows from the objects' places in scene_obj_data_pasthome.c and the models' sizes. [added, not an old comment]

## src/sh4/game/event/spiral0/ev_spiral0_etc.c
- Not on the PC under its own name (one with ev_goto_spiral_with_eileen_init, 4cde20): ev_spiral0_door_init.
- ev_spiral0_elevator_init: the prototype has only the driver. The local `next` of EvGotoSpiral: not in the prototype.

## src/sh4/game/event/subway0/ev_sb_escalator.c
- Not on the PC under their own names: dummy_trgchk, dummy_construct (both one of many functions that return 1), sb_escalator_se_exec, sb_escalator_se_draw (empty).
- Sb13MoveConstruct: Something was taken out here: the places are still in the program.

## src/sh4/game/event/subway0/ev_subway0_etc.c
- Not on the PC under their own names: Sb03ManequinExec, Sb03ManequinDraw, Sb03CoinExec, sb15_button_exec (empty), Sb03CoinDestruct, sb15_button_end, dummy, ev_subway0_sb14_2224_exec, ev_subway0_sb14_after_2224_end (return 1), ev_subway0_173_exec (one with ev_subway0_084_exec), ev_subway0_177_end (one with ev_subway0_084_end).
- CynthiaFollowing: cynthia.c in the prototype; here only because the line below needs it.

## src/sh4/game/event/water0/ev_water0_demo.c
- Not on the PC under their own names (merged with equal functions): ev_water0_mz01_032_trgchk (with ev_water0_andrew_trg).
- jump_land_complete_flag: fd4b44; only ever set to 0 on the PC
- ev_water0_mz_jump_init, the locals inst and scene: these two are not in the prototype
- mz33_set_continue (gamemain.h) is written in gamemain/game_water.c: see there
- ev_water0_mz33_186_end, the local pos: STAND-IN (docs/stand-ins.md): never used. The game's code only shows a vector that was given values (the stack is aligned to 16 bytes, nothing is stored): the numbers are ours. St03GotoMz43SetPlayerPos, called below, has such a `pos` (75, 0, -350, 1) and uses it; most likely this line stayed behind when that function was made for this place and for ev_spiral0_etc.c.

## src/sh4/game/event/water0/ev_water0_etc.c
- Not on the PC under their own names (merged with equal functions): bg_init (4dc600), button_img_init (4dc660) and asterisk_init (4dc6c0), one with those of the building world's lock; ev_water0_mz03_exec, ev_water0_password_draw, ev_water0_password_dark_draw (return 1).
- ev_valve_end, the local scene: not in the prototype
- The building world has the same lock with other numbers, and the developers had this code in both files

## src/sh4/game/event/water0/ev_water0_okimono.c
- Not on the PC under their own names (merged with equal functions): the draw functions of the pipe, the ladder (4e4760) and the axle, those that only return 1 (44bdd0), ev_mz_ladder_end (4e4780), ev_mz_ladder_shadow_end (4eb570), mz01_door_exec and mz01_door_draw (empty).
- pipe_hit_construct and pipe_hit_pos_set, the local pool: here and below not in the prototype
- MzCharaWork: the prototype has three alike
- ev_mz33_end: the linker made this and ev_mz_ladder_shadow_end one

## src/sh4/game/gamemain/access_data/doorfunc/doorfunc_mz.c
- Gone from the PC program: mz36_to_mz40.
- `door` in DoorCheckAtMz (MATCH): the local is proven: without it another register is used
- ev_water0_password_dark, _ok, _ng: The names of the messages are ours, after the prototype's names of the events

## src/sh4/game/gamemain/access_data/doorfunc/doorfunc_rl.c
- DoorCheckAtRL00Door02 and DoorCheckAtRL00Door03: the linker made the two one.

## src/sh4/game/gamemain/access_data/doorfunc/ladder.c
- mz_ladder_construct and mz_ladder_destruct: the linker made the two one
- LadderUpExec, LadderDownExec: Not in the prototype, where the message came first and LadderUpDestruct and LadderDownDestruct did this at the event's end.

## src/sh4/game/gamemain/camera/game_camera_3ldk.c
- Not on the PC as functions of their own: cam3AFSetPreTarget, cam3Move, cam3SetLookAt, cam3AFRegistFocusItem, cam3AFEjectFocusItem, cam3ldkAFInitItemList.
- `pcCamera3ldkRotTaken` (ORDER): Written here, with = 0: the game has it behind `tf` of the function above (1083548)
- cam3AFLookAtItem: the prototype's lines 731 and 737: the same question twice. The game reads focusItem a second time here: that needs a pointer to it, or a small function that takes one (docs/stand-ins.md)
- cam3AFCheck: The tests stand one after the other as in the prototype's lines (854, 858, 862; 877, 882). DOUBT, gameW: nobody reads it and it leaves no instruction, but only a local that is set from a global aligned to 16 bytes makes the compiler keep ebp free here, and only then does it hold the 0 of the first tests in eax as the game does. The prototype has one line without code (835) in front of `ui` and lists no local for it; that it was this pointer is a guess (`player = gamew.player`, a pointer to cam3_work or to player_ext_info give the same bytes). The name is the one Camera3ldkMain has for the same pointer; this file's functions set such pointers on their first line (afWork, camWork in the prototype). See docs/stand-ins.md.
- cam3AFCheck, first test (MATCH): "== 0", not "!": only so the first "no" stands here and not at the end. The prototype also makes a number of it first: a macro or a small function stood here
- Camera3ldkAFCheckItemInSight, `tv[2] = 65000.0f` (MATCH): the prototype's line 1016. Nobody reads it, so it leaves no code, but without it the three products of dot come in another order

## src/sh4/game/gamemain/camera/game_camera_3ldk_evnt.c
- Not on the PC as functions of their own: cam3EvActiveSetFlag, cam3EvActiveClearFlag, cam3EvIsComplete, cam3EvActiveSetComplete, cam3EvActiveSet, cam3EvClearActive, cam3EvGetActive, cam3EvGetActivePos, cam3EvStepClear, cam3EvStepUp, cam3EvStepSet, cam3EvMakeSphere, cam3EvPlayerForceRotStart.
- camera_3ldk_work.h (ORDER): its cam3_work stands in this file's block, 1083550, unused, as in the prototype

## src/sh4/game/gamemain/camera/game_camera_another.c
- Not on the PC as functions of their own: CameraAnotherControlPos_Set, set_now_CamUseDataNo, set_camera_another_engine_param.
- `CamSceneRefDestData` (ORDER): not static: it stands with the program's globals (13d6ee0)
- `pData` in get_use_CamSceneData: not in the prototype's list
- SetAnalogPadForwordVector, `Timer = ...` (MATCH): In degrees: only so 1 / (the difference) has the game's last bits (0x3f3758b3)
- SetAnalogPadForwordVector, `CorrectRate = (...)` (MATCH): the brackets matter: without them two pairs of instructions below change places

## src/sh4/game/gamemain/camera/game_camera_another_chase.c
- Not on the PC as functions of their own: Chase_SetPlayer2CamY, calc_chk_line_hit_len.

## src/sh4/game/gamemain/camera/game_camera_another_cmprx_circum.c
- Not on the PC as a function of its own: CmprxCircum_makeWatchTgtPos.

## src/sh4/game/gamemain/camera/game_camera_another_engine.c
- ANGLE_DIFF (STAND-IN): The macro is ours, but AdjustMoveVector_EscapeFromObstacles needs both sides in brackets (docs/stand-ins.md).
- `RollMat` in CameraEngine_SetBypassCameraRoll: not in the prototype's list. The names Prev... in the Set functions are ours.
- AdjustMoveVector_EscapeFromObstacles: Nothing reads XZHitDist; the prototype hands it over for nothing too.

## src/sh4/game/gamemain/camera/game_camera_another_lim_angle.c
- Not on the PC as a function of its own: LimAngle_makeCamTgtPos.
- `lacW` (ORDER): not static: it stands with the program's globals (13d6ec0)
- LimAngle_makeCamTgtPos (MATCH): pPlayerIF: nothing reads it, so the prototype's listing leaves it out; but the prototype's call hands it over as a fourth argument (line 207: `move a3, s2`), and with it one product in the caller has its factors in the game's order.

## src/sh4/game/gamemain/camera/game_camera_base.c
- The game has 36 unused bytes behind cambw (1084a40). The prototype has one more variable here that nobody uses, 16 bytes, and its name puts it there. What the other 20 were, and whether they are this file's or of the next three files, is not known (placeholder of ours). `cambd_color`: _camBaseDebugColor; not static in the prototype. `unused_camera_base`: nobody calls it. A static that is mentioned nowhere gets no place

## src/sh4/game/gamemain/demo/demo_event_fr.c
- 1084a80: 120 bytes that nothing in the program uses, between this file's variables and those of demo_event_ie.c, with demo_event_hs.c between the two. It is the size of a sf2dQuad, a picture (demo_event_ie.c has one right behind); more is not known. The name is a placeholder of ours.

## src/sh4/game/gamemain/demo/demo_event_ie.c
- 1084b78: 4 bytes that nothing in the program uses, between this file's variables and those of demo_event_rl.c, with demo_event_mz.c between the two. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/gamemain/demo/demo_event_mz.c
- DemoEventInitMZ015: Up, although y points down: ktVu0QuatVectorRotTrans adds the offset v[3] times, and v[3] is -1 once the map's offset has been taken away, if the file has 0 there. We did not look at the file, but only so demo 10 comes to the same height in the cells of all three floors.
- DemoEventInitMZ033: Built without optimization, like sgTEModelWorkAllocate: the developers must have switched the optimiser off around it. (Corrected: the file in the `if (0)`, 0xf000f19b, is mz39_water_floor.bin, the picture that effect/water_mz39.c uses, not the file of the object whose place pos and rot give.)

## src/sh4/game/gamemain/demo/demo_event_rl.c
- `peep_z = 0.0f`: with a value: only then it stands behind peep_y, as in the game.
- `telephone`: not used, but it has its place (1084b98) in the program. DemoEventInitRL060: Empty in the program. That code which was switched off uses telephone here is our guess: it must be used somewhere to get its place.

## src/sh4/game/gamemain/game.c
- All functions are the game's. The PS2 prototype's lists are the same, function for function. Gone from the PC program, or only inside other functions: konami_command_init, konami_command_check, GameWorkInitLoop.
- GamePlay: in today's program the `sete al` of `pcFrameSkip = !pcFrameSkip` is three `nop`s (0x4efa25): pcFrameSkip gets 0 there too, and no frame is skipped any more (docs/hand-edits.md). The `while (1)` stands as the prototype's lines 739 to 745 have it. pcNoEffects: fd5c78.
- GameSetModePlay: `gamew.game_view_angle = gamew.game_view_angle;` so in the prototype too: probably game_view_angle_back was meant.

## src/sh4/game/gamemain/game_anotherworld.c
- fd6b28: 88 bytes that nothing in the program uses, between this file's variables and those of game_common.c (73 to 88 bytes: game_common.c's begin on a line of 16), with three more files between the two. Whose they are and what stood there is not known; the name is a placeholder of ours.
- st_offset ends at 0x62ccbf, directly before scene_offset_tbl (0x62ccc0) in work/sh4.exe. Row 7, read for scene 7 of the spiral, is therefore { 0, 0x62be00, 0x62be80, 0x62c030 }: as floats 0 and three numbers of about 9e-39.

## src/sh4/game/gamemain/game_building.c
- GamebuildingSceneMain, `pos`: three values, as in GamebuildingSceneInit; here both forms give the game's bytes. GamebuildingSceneInit: The fourth value of `pos` is left out, not written as 0.0f: the registers show it (docs/solved-functions.md).

## src/sh4/game/gamemain/game_dataset.c
- LightDataFlag, LightDataIsGlow, LightDataGlowValue: on the PS2 each use tests the pointer again.

## src/sh4/game/gamemain/game_demo.c
- The PC program has lost the PS2's function for a debugging tool (IsUSBViewersGamemainDemo) and, being asked nowhere, some small ones.
- 12 bytes at 0x1076c90 and up to 16 at 0x1076cd0 that nothing uses: placeholders of ours, and so is the function that mentions the first (docs/stand-ins.md).
- `DemoWorkID`: the prototype's GetDemoID, which only this file uses; name ours, because the PC program has a second one for the renderer and the filters.
- `if (0 == demo) return -1;` in GetDemoID: written this way round: `demo == 0` leaves no code

## src/sh4/game/gamemain/game_get_item.c
- `GameGetItemDiasableDataFlagPtr` (the same address as GameGetItemDiasableDataPtr, 0x004f3b90): the linker made the two one

## src/sh4/game/gamemain/game_gi_func.c
- `calc_inner_cos`: One statement, as in the prototype (all of its code is on line 151). The dot product is written out: the prototype has it in plain float instructions here, while the two lengths are the vector unit's, and written out (in the brackets the division needs) the first length is stored before v1 is pushed for the second, as in the game. sgVector3Dot(v0, v1) in its place gives that only with brackets round it or round the first length.

## src/sh4/game/gamemain/game_item.c
- GameItemWeaponUnequip is empty, as in the prototype. Gone from the PC program: GameItemBoxGet.
- 107a090: 264 bytes that nothing in the program uses, between this file's variables and those of game_misc.c, with two more files between the two. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/gamemain/game_pad.c
- `unused_107be44`: nothing uses these four bytes between vib_buf and force_value; what stood here is not known. The name is a placeholder of ours.
- `GamePadChkRep`: The third asked for repeated buttons on the PS2, and kept its name.

## src/sh4/game/gamemain/game_pause.c
- The prototype only had the word "PAUSE" where the PC has a menu: that part is the PC's own, and its names are ours.
- `#include "camera_3ldk_work.h"`: this file's copy of cam3_work: 0x80 unused bytes in front of pause_work, at 0x107bed0.
- pause_can_enter, pause_enter, pause_exit, pause_clear: names of these four ours; the prototype's line numbers show that each stood in the source once.
- Places: pcTitleRequest 107bf60, pause_menu_cursor 107bf68, pause_map_mode 107bf6c, pause_map_direct 107bf70, pause_se_flag 107bf74, pause_se_flag2 62ffe0.

## src/sh4/game/gamemain/game_peep.c
- GamePeepInit is empty, as in the prototype; the linker made all empty functions one (0x401000).
- LENS_ANGLE, LENS_RISE: the angle of a sector's side, and that of a ring on the half ball. Macros: the machine code works them out again for each use.
- `lensPoint`: proven by the order of the first call's parameters.
- `unused_107c078`: 4 bytes that nothing in the program uses, between this file's variables and game_result.c's. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/gamemain/game_subway.c
- `GameSubwaySceneInit`: On one way out it hands CynthiaFollowingInit's result on, though nobody reads it (docs/stand-ins.md); on the others it gives nothing. The prototype has it `void`.

## src/sh4/game/gamemain/game_water.c
- `mz33_set_continue`: 13d7b20; the event ev_water0_mz33_186 sets it. Written here, not in ev_water0_demo.c: among the program's globals without a value the game has it between game_camera_3ldk.c's and game_scenelink.c's, and a later file's come first.
- `unused_107c138`: 24 bytes that nothing in the program uses, between this file's variables and those of playing_info.c. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/game/message/message_handle.c
- SELECT_BY_MOUSE: The code is there four times, so it was a macro or written out: as an inline function it does not come out right.

## src/sh4/game/message/message_load.c
- `font_file_kr`: the only ones loaded, as in the prototype

## src/sh4/game/misc/misc_frame.c
- MakeSoftFocusPlane, `ofs_x, ofs_y`: one pair for the whole function, as in the prototype
- MakeSoftFocusPlane, `u0`: with `- 4.0f` written out the game's `bold + y` below comes out as `y + bold`
- `unused_no`: ours: 4 bytes of the game that nothing reads; its place in the file is not known better
- CursorActUpdate: (The top line's length is taken from the box's height, as on the PS2.)
- miscCursorIsActDone: in the prototype this one stands behind miscCursorUpdate
- pcCursorDispOff: name ours, PC only: WinMain calls it when the player goes back to the title. The game hands over an argument that miscCursorDispOff does not read. So miscCursorDispOff is declared with empty brackets, as the prototype's listing has it; a call with an argument to such a function stays a call, which is what the game shows. Whether it once had a parameter is not known.

## src/sh4/game/misc/misc_gameover.c
- draw_game_over_str: the letters, drawn once; not in the PS2 prototype. Name ours, chosen so that its `img` stands behind draw_game_over's as in the game (tools/order.py)

## src/sh4/game/misc/misc_iexplanation.c
- miscItemExplDisp_Box: the item box draws with this; the PC's linker keeps one copy of the two [the other is miscItemExplDisp_Menu]

## src/sh4/game/misc/misc_itemmenu.c
- `frames`, `framesAfter`, `slideHalf`, `slideOver`, `hideWait`, `hideOver`, `hideBefore`, `hideAfter`: Small functions, not macros: the order of evaluation shows it.
- `menuTimer`: the menu's timer where it stands beside frames(): the game reads it after frames() (docs/stand-ins.md).
- `item_flag_tbl`: 108f3d0. The prototype's, of this size; nobody uses it, there or here.
- `get_ratio`: Only miscItemmenuUpdate_Hide calls it, the others have it inline. The linker merged it with the first of the game's equal functions, which stands among the events (0x4e25c0).
- `IsPlayerAlive`: through a local pointer, as in misc_gauge.c: player_ext_info is aligned to 16 bytes, and only so do miscItemmenuHandle and miscItemmenuUpdate_Hide leave ebp alone as the game's do.
- `miscItemmenuUpdate_BoxDel`: `durability` is 108f4d0. The brackets in `ftoi((128.0f - 128.0f * ratio))` and those round y's sum below are in the bytes (docs/how-to-do-a-file.md, "Two instructions swapped").
- `miscItemmenuReload`, `num = 0;`: its own statement, after the others: with `int num = 0;` above the sum below goes into another register.

## src/sh4/game/misc/misc_keyconf.c
- `kcnf_DrawArrow`: Not in the PC program, as nothing calls it: written after the prototype, because the game still has the 120 bytes of its img (0x108f6d8).
- `unused_108f974`: Behind `flag` of kcnf_DrawLine and that of kcnf_DrawArrow the game's block has 12 more bytes that nothing uses, in front of the statics of kcnf_Select (0x108f974). What stood there is not known: something written with `= 0` in the prototype's functions between the two that the PC does not have (draw_fps_move, draw_fps_cam, kcnf_SelectType, kcnf_SelectReverse, kcnf_SelectMove), most likely. The name is a placeholder of ours.
- Places in memory: def_conf 108f7a8, sys_conf 108f880, now_page 108f958, now_line 108f95c, is_waiting 108f960, wait_blink 108f964, is_asking 108f968, unused_96c 108f96c, the four statics of kcnf_Select 108f980.

## src/sh4/game/misc/misc_logo.c
- Places in memory: fade_work 108f990, logo2 108f9a0 (the PC has a second one), logo 108fa18.

## src/sh4/game/misc/misc_map.c
- `memo_step_flag`: 1090780. The prototype's; nobody uses it, there or here
- `goto_memo_flag` in miscMapExec: 1090798
- `mz_peep`: mz_peep_1f, _2f, _3f in the prototype
- miscMapExec, `capture = work->is_zoom_in = 1`: one line in the prototype (4080); the game stores is_zoom_in first
- miscMapExec, `if (!goto_memo_flag)`: as the game and the prototype (line 4089) have it: without the way to the memos the map fades slowly
- miscMapExec, `if (goto_memo_flag) rtv = 2; else rtv = 3;`: `? :` here lays the inner switch above out differently
- `miscMapDestruct`: doubtful: the prototype's is empty
- What the pictures show (new, looked at in the game's data, not from the old source): the pictures are DXT3. map_sb.bin and map_mz.bin: the parts are white lines with an alpha, so COL_NOW makes them black and COL_BEFORE gray. system_load.bin, first 512 x 512 picture: its color is the paper behind the map, its alpha shows only the marks at y 480: bar, upright bar, arrow with two heads lying and upright, zigzag twice, arrow across a bar twice, ring, double ring. That this is file 0xf006f1df is concluded from the picture's content, not from the file table.

## src/sh4/game/misc/misc_mapdata.c
- The floors' names were read in the pictures at the places of the ..._floor_uv tables: subway B4, B3, B2, B1 (floor 0 to 3); water prison B2, B1, 1F, 2F, 3F, RF; building world B23 (floor 0) to B1 (floor 22), and B0 in the unused last row; apartments and past home 1F to 3F; hospital B1, 1F, 2F. The corner 504 to 512 is empty (alpha 0) in the pictures of the subway's lowest floor and the forest.

## src/sh4/game/misc/misc_memo.c
- `next_step`: 1090bd4. The prototype's; nothing uses it. `mes_draw_flag`: 1090bd8.
- `unused_1090bdc`: nothing uses these four bytes between mes_draw_flag and goto_map_flag of memo_Exec; what stood here is not known (something written with `= 0` above memo_Exec). The name is a placeholder of ours

## src/sh4/game/misc/misc_movie.c
- `ap_obj`: 13d6800: the film that runs. The prototype's; the PC still reads id, but nothing sets it: always 0. `player`: the PS2 film player's handle, settings and frame; seven fields in the prototype.
- `movie_fade_flag` and the three after it: 1090be4. The four statics of the prototype's file: is the picture fading, is a film running, the settings of the PS2's film player, and in MoviePlay the memory it plays in. No code of the PC uses them, but the game has 28 bytes here, exactly theirs: likely, not proven.
- `ht_sprm`: _adxps2_sprm_host; adx_main.c has the type too

## src/sh4/game/misc/misc_result.c
- `misc_result`: 10922e8.
- `unused_1092318_e`, `unused_1092398_k` (STAND-IN, ORDER): 120 bytes each, at 1092318 and 1092398: the size of a sf2dQuad, and on this file's page everything is made of them, so LIKELY two more pictures. No code uses them; whose they were is not known (an `img` in result_star_print would stand at the first place, but that is one name of many). The names are placeholders of ours; the letter at the end only makes the compiler put them there (tools/order.py). `unused_result`: nobody calls it. A static that is mentioned nowhere gets no place.
- `bg_flag`: the prototype has it as `draw_flag` inside miscResult; on the PC result_star_draw reads it too.
- `time_to_str`, `num_to_str` (MATCH): These two stood in functions of their own: only then do the texts lie in this order in the program.

## src/sh4/game/misc/misc_title.c
- The prototype was a trial version for a show: what it had for that (one stage to choose, a notice, a second picture) is gone.
- `param`: 1093a40.
- `str_color` (ORDER): 1092898; the PC draws the line about the rights itself, in this color. Named after the prototype's `str_alpha`: its key puts it between particle_obj and fade_work, where the game has it (tools/order.py).
- `draw_logo2_end`: not in the PS2 prototype.
- `draw_rights`, `sgDmaDrawPathWait()` at its end (STAND-IN): an empty function; which one, cannot be told.
- `TitleDrawMain`, `sel[selected]` with selected -1: sel lies at 655138 in the program; the 16 bytes before it are this file's three numbers of sh4.h (0.49, 1.0, 1.4427) and a 0. So sel[-1].nextstep is the bits of 1.0 and sel[-1].is_continue is 0: neither branch is taken. Read from work/sh4.exe.
- `miscTitleNotice` (STAND-IN): The prototype's last function shows the notice before the title. The PC program does not have it, only, most likely, the room of its two statics (8 bytes at 1093ae8). What it did there is not written here.

## src/sh4/game/objs/game_obj.c
- In the PC program only as parts of other functions, or gone: GameObjExecuteDestructor. The linker made the GameObjGetWork... functions one, but for ...EHit, and GameObjDontMove one with all other empty functions.
- `SceneObjAllocate`: the compiler does not inline it into GameObjConstruct unless forced
- `GameObjDontMoveRender`, the local `ow`: not used, here and in the next function; so in the prototype too

## src/sh4/game/objs/game_objhit.c
- Gone from the PC program, or only inside other functions: oh_hitcheck_door, ObjHitSetCheckFanrot, ObjHitSetCheckFrontrot.
- `#include "camera_3ldk_work.h"`: the developers' header with the flat's camera work: this file's copy of cam3_work (0x80 bytes that nobody uses) stands in the game between check_fan_rad and player_dist, at 0x10a0950
- `oh_hitcheck_playerdistcheck`: `1440000.0f` cannot be written `METER(6.0f) * METER(6.0f)`: the constant becomes 49afc801.

## src/sh4/game/objs/game_objset.c
- All functions are the game's. Gone from the PC program, or only inside other functions: clear_sdata, GameObjSetMakeIDSceneInit, GameObjSetMakeID, GameObjSetTableID_GetScene, GameObjSetTableID_GetIndex, GameObjGetEnemySeKind.
- `save_point_data`: Not in the prototype
- `GameObjSetCreate1`: static, as in the prototype: the registers show it

## src/sh4/game/room/phenom_control.c
- `PhenomUpdate`: Changed by hand in the finished program: at 0x547e54 `or eax, ecx` (0b c1) became `mov eax, ecx` (89 c8), so that only the lower half of the random number counts. Needed: with this sgMathRandI, % 15 can never give 2, 5, 8, 11 or 14, so the superintendent at the front door (5), the dolls (8), the shoes (11) and the sink (14) never came. All other bytes of the function (0x00547d80) are those of this source.

## src/sh4/game/room/phenom_shadow.c
- `// FLAGS /Z7`: (debug information, as Konami's build surely had it everywhere: the program names its .pdb file. Only here it changes the code: the beginning of PhenomShadowMain, which was built without optimization.)
- The model of the character (data/phe_rl02.bin, file 3) has one part with four corners, a square of 20 x 20 units; its shadow model is file 4. [Read from the data file on Dec 22, 2026.]

## src/sh4/game/room/room_outside.c
- `MoveView`, the locals: PC only. pad_x and pad_y are not used here; compare player_3ldk_ui.c

## src/sh4/game/room/room_outside_demomob.c
- `ambul_obj`: 4 bytes (0x10a5848) that nothing uses. The name is a guess of ours, as the ambulance has an object beside its model (MobEventAmbulObjCreate), and the function that mentions it is ours too (docs/stand-ins.md).
- The names MOB_EVENT_...: from the file names in sf_filetable.c (0x50 twdm_ki00.bin, 0x51 twdm_cyn00.bin, 0x52 twdm_detective00.bin, 0x53 twdm_police00.bin, 0x54 car_ambul01.bin) and the English texts 406 to 410 of data/message_room0_e.bin.

## src/sh4/sys/apps/font_dic.c
- In the PC program this file and sf_message.c come after sf_step.c, not in their alphabetical places: the developers must have moved both to a folder of their own between sys/apps and sys/env.
- [old_message_colors, font_tex_packet, font_clut_packet] Left over from an earlier way to print, probably on the PS2; nothing in the program uses them. Names ours, after two tables of the same form in the prototype's en_tex_made.c (frame_set_dma_data, tex_trans_dma_data). That they are this file's follows only from their place, between sf_pad2.c's and sf_message.c's variables.

## src/sh4/sys/apps/sf_allocatelist.c
- sfAllocateListTop has no address of its own: the linker made it one with other functions that return a first field.

## src/sh4/sys/apps/sf_gauge.c
- [bit_reverse] Nothing in the program uses it. It stands behind the variables of sf_gauge.c or of a neighbor that has no others.

## src/sh4/sys/apps/sf_list.c
- NO_PC_FLOATS: of sf_list.c, sf_memory.c and sf_memorystack.c only one has the numbers; which, cannot be seen.

## src/sh4/sys/apps/sf_memory.c
- Gone from the PC program: sfMemoryTmpAlloc.
- tmp_mem: on a 64-byte line, as in the prototype. mem_head: 32 bytes in front of list_mem (0x10a5fc0) that nothing uses; the name, and the function that mentions it, are ours (docs/stand-ins.md).

## src/sh4/sys/apps/sf_menu.c
- sfMenuMoveNone: The linker made it one with the other empty functions (0x401000).

## src/sh4/sys/apps/sf_message.c
- [font_vertices] 268,800 bytes that no code uses (0x12a1da8), nor does the prototype have them. Our guess: points for drawing all letters at once, never finished: FONT_MAX letters of 12 Direct3D points of 28 bytes. Type, name and the function that mentions it are ours (docs/stand-ins.md).
- [font_desc, bar_quad, font_lock, skip_quad] names of these four ours
- [sfMessageBrightness] PC. Nothing calls it, so it is not in the program: only its three numbers are left there (0x5c6028), the usual weights of red, green and blue in a color's brightness. Name and text are ours.
- [sfMessageGetData] static, as in the prototype: the registers show it.
- [sfMessageWork.space_x, space_y] whole numbers on the PS2

## src/sh4/sys/apps/sf_morphing.c
- In MakePacket_tex and MakePacket_capture_tex the start position goes through src_base_x and src_base_y: the order of the instructions shows it.

## src/sh4/sys/apps/sf_obj.c
- sfObjFuncDummy is empty, as in the prototype: the linker made all empty functions one (0x401000). Not used on the PC: sfObjFree.
- [sfObjFuncDummy] empty in the prototype too, where it takes no parameter: the one in our declarations is ours, for the places that hand it to sfObjConstruct
- [sf_obj_work] the alignment is proven: only it gives sfObjExec and sfObjSearchFunc their stack frame
- NO_PC_FLOATS: sf_pad2.c's variables follow directly behind sf_morphing.c's

## src/sh4/sys/apps/sf_ot.c
- sfOtSendAll is empty on the PC (0x401000). Not found on the PC: sfOtSotEnvPacketBufferGet, sfOtSotEnvWork and the texture loading functions. [On the PS2 sfOtSendAll has 72 bytes of code.]
- [sfOtTexDataLoadExec, callback_allocate] The prototype's other functions, not on the PC. They were declared as filler for sfOtPacketBufferFix (see there) and prove nothing.
- [sfOtPacketBufferFix] A TIE (docs/open-functions.md): the game loads single_buffer_top first and `size` second. Which of the two the compiler loads first does not hang on this function's text but on how many declarations stand in front of it, in the headers too (every 64 more bring the same result back; about 15 amounts of 64 give the game's order here). So it matches or not as the headers change, and proves nothing either way.

## src/sh4/sys/apps/sf_step.c
- NO_PC_FLOATS: between sf_pad2.c and sf_message.c two of three files have the numbers; that it is this one that lacks them is a guess
- [reserved_step] an array of 15 numbers in the prototype, which does not use it. Nothing on the PC writes it.
- 1236d88: 120 bytes that nothing in the program uses, between this file's variable and those of font_dic.c. It is the size of a picture (sf2dQuad), and also of two lists of steps like the prototype's reserved_step, so not even the kind is known. The name is a placeholder of ours.

## src/sh4/sys/env/raster.c
- [vb_work] the prototype's, unnamed there. Nothing on the PC uses it; it stands in front of the block (0x12e38c0)
- The PS2's count of the pictures its video output has shown. Not in the PC program, as nobody calls these five: they cannot be compared and are written after the prototype, because the game still has the room of their variables, odd and vb_work.
- [tex_vtx] PC only. The name is ours and the same in three functions: so the three stand as in the game, two before scr_work, one behind (tools/order.py)
- [pause_status] 0x12e3e2c
- [sfSysEnvClearDrawBufferAlpha] On the PS2 it clears the alpha of the frame buffer (1,540 bytes of code).

## src/sh4/sys/sound/adx_file.c
- Built with /O2 /GS (functions with a text buffer check the stack).
- `adx_thread_read` (ORDER, MATCH): with this name it stands before demo_use as in the game (tools/order.py). `volatile` on stat is as good as proven: the thread's waiting loop reads it from memory every round, and without it the compiler reads it once (docs/stand-ins.md)
- `adx_demo_io` (ORDER): the prototype's name, which gives its place in the game; there it is 8 bytes

## src/sh4/sys/sound/adx_file_partition.c
- Built with /O2 /GS.
- SoundLoadPartition_BGM_SE: Not in the PC program, as nobody calls it: written after the prototype, because the game still has its two statics (13cbda0). adxSetPartition is the prototype's too, in adx_main.c.

## src/sh4/sys/sound/adx_main.c
- On the PC the ADX calls are empty macros or functions (the linker merged them into one that does nothing and one that returns 0); what plays the streams is Konami's own DirectSound code at 0x0040xxxx, reached through the small functions at the end.
- CRI's functions have the names the prototype calls at the same places, with the same arguments (ADXM_SetupThrd, ADXM_SetCbErr, ADXPS2_SetOutputDebugLevel, ADXM_ExecVint, ADXT_SetReloadSct, ADXPS2_GetNumDataSjtmp); their empty bodies are in pc/ps2_sys.c.
- Not on the PC: adxDeleteCallback, adxQuit, adxSetPartition, adxTriggerChangePartition, adxPartitionLoadCompleted, adxGetNumRoomSjtmp.
- `unused_13cce20`, `unused_13cd664` (ORDER, STAND-IN): 16 bytes at 0x13cce20 and 100 at 0x13cd668 that nothing uses. They have the sizes of SetupHostFileSystem's two statics, so LIKELY there was a third function of that kind, for another device. Which one is not known: SetupHDDFileSystem with ParameterStructureHDD and dir_path would stand in these two places (tools/order.py), but so would a dozen other names. Placeholders of ours, and so is the function that mentions them (docs/stand-ins.md).
- adxCreateCallback: Not in the PC program by itself (nothing but adxInitWarm calls it there, and that has it inline); the prototype's MoviePlay calls it too.
- adxInitWarm: The prototype also calls ADXT_Init() behind the first line; the PC has no call there.
- adxSoundInitWarm: On the PS2 it makes the two ADX players of ap_work. Empty on the PC, where pc/sound plays the streams: WinMain still calls it.

## src/sh4/sys/sound/sd/sd.c
- Not in the PC program, as nobody calls them: everything from sdCallRpc on, the PS2's sending of the queue to the sound processor. These cannot be compared and are written after the prototype, because the game still has room for all their variables.
- the next three are the prototype's, with names of ours; SifRpcData, SifClientData are the PS2 library's sceSifRpcData, sceSifClientData [SD_OPERATE_RESULT and the two after it]
- sdInit: On the PC it only answers 0, and the linker made it one with the other functions that do (0x401010); sfSdInit still calls it with the path and the settings. That this is its file is likely, not proven. The prototype's sdInit calls sdInitFig, sdInitRpc, sdSendDataPath, sdTrgInit, sdSetWaveBlock, sdHeapInit and sdLoadInit and sends the first commands.

## src/sh4/sys/sound/sd/sd_heap.c
- No function of this file is in the PC program: nobody calls them, so the linker left them out. They cannot be compared and are written after the prototype. That the PC's source had the file is shown by its three variables: the game has 416 bytes between those of sd.c and those of sd_load.c, exactly their size in the prototype.
- names of these three ours; the fields are the prototype's [SD_HEAP, SD_HEAP_SYSTEM, SD_HEAP_HEAD]
- sdHeapInit: the prototype also waits for the next picture each time

## src/sh4/sys/sound/sd/sd_load.c
- Not in the PC program (nobody calls them, so the linker left them out): sdLoadInit, sdLoadExec and the four helpers below it. They cannot be compared and are written after the prototype. They must still have been in the PC's source: the game's block of variables has 24 unused bytes between vsdLoadSystem and vsdLoadData and 32 behind vsdLoadData, exactly where the names of vsdLoadBinData, vsdLoadBinHead and vsdLoadDma put them, and only sdLoadExec and sdLoadInitFig use those.
- names of these four ours; the fields are the prototype's [SD_LOAD_DMA, SD_LOAD_BIN_HEAD, SD_LOAD_BIN_DATA, SD_SIF_DMA_DATA]

## src/sh4/sys/sound/sd/sd_trg.c
- sdTrgInitCtl stands where the game's order of functions wants it; in the prototype it is near the end.
- sdTrgPlay, the error text (MATCH): a U behind the end of the text (5c66c6), as in save_main.c; why is not known
- sdTrgSetData to the end: not in the PC program: only sdLoadExec (sd_load.c) calls these, which the linker left out too; nobody calls sdTrgGetDataStatus. They cannot be compared and are written after the prototype, because the game still has the 192 bytes of their variables. The two numbers are short in the prototype; as int they fill the room. The prototype has three more functions that use them (sdTrgInit, sdTrgInitFig, sdTrgVSync), not written here.
- Places: vsdTrgData 13d18b0, vsdTrgTriggerStatus 13d1964, vsdTrgVabStatus 13d1968.

## src/sh4/sys/sound/sd_track.c
- `seqAdxMan`, `trWork` (ORDER): 13cd790 and 13cd860. These two are written here: the game has them in this file's block, behind spuSeMan, as their names' keys say (tools/order.py)
- `trackMan` (ORDER): 13d66e0, among the program's globals; written here as in the prototype: see sound.c
- What the lists of areas contain was counted in original/gog-v7/demo/*.sdb (17 files, 616 entries): 333 of kind 0, 260 of kind 2, all with track 3, 23 of kind 3, all with track 2, none of kind 1. playPage 11 stands only in bd.sdb and bd_lh.sdb, for noise 20079 in scene 10. spFlags 8 stands once, in ie.sdb, on an area without a percent.

## src/sh4/sys/sound/sf_sound.c
- Built with /O2 /GS.
- `SD_REV_TABLE`: int[4] on the PS2
- `radioMan` (ORDER): 13d6680; sound.c uses it. It is written here as in the prototype: see sound.c
- sdSysSeqTrgLoadStart, `name` (MATCH): unused, but the game checks the stack for it
- sdSetStreamMaster: not in the program by itself: only used inside sfSetBgmMaster
- SeCallPosDistance (MATCH): The four numbers are aligned to 16 bytes like the vectors, as some plain pointers are in sf_maphit_sp.c: only so the frame is the game's 0x70 bytes, with downPerMeter at esp+0 and dist_cam at esp+20h. It shows for those two; the other two live in registers.

## src/sh4/sys/sound/sf_sound_data.c
- All functions are the game's.
- sfSoundDataEntrySceneEnemy: static, as in the prototype: the registers show it
- `unused_13cdc2c` (ORDER, STAND-IN): 13cdc2c: 20 bytes that nothing in the program uses, between this file's variables and those of sound.c (5 to 20 bytes: those begin on a line of 16), with sf_sound_sh3.c between the two. Whose they are and what stood there is not known; the name is a placeholder of ours.

## src/sh4/sys/sound/sound.c
- trWork is written in sd_track.c: the game has it in that file's block (13cd860)
- SOUND_SYSTEM_INFORMATION: the prototype's. ssi: 0x13cdd44
- The game's block: realPath of ToolDataUpdate (0x13cdc40), 260 bytes on, ssi; root_path of sdGetRootPath (0x13cdd50, 256 bytes); sdb_buf (0x13cde50). ssi and root_path stand where the prototype's names put them. The 260 bytes are realPath with its 128 bytes of the prototype, the 128 of cam3_work, and 4 that nothing uses: unused_13cdd40_c, a placeholder of ours (the letter only makes the compiler put it there, tools/order.py); what it was is not known. That cam3_work stands here is certain: this file has the cameras' two tables (0x69da9c), the header with the tables brings cam3_work, and every other file of the game that has the tables and variables without a value has it too. So realPath is not Windows' MAX_PATH of 260.
- unused_sound: nobody calls it. A static that is mentioned nowhere gets no place
- radioMan is written in sf_sound.c and trackMan in sd_track.c, as in the prototype: among the program's globals without a value the game has them behind ssd, and the linker puts a later file's globals first (tools/order.py)
- sfSdPause, sfIsSoundOn(): the prototype asks here too, and does nothing with the answer
- Not in the PC program: nobody calls these two (sfSdInit has its sfIsDVDUse inline). root_path still has its 256 bytes in the game's block of variables, between ssi and sdb_buf, so sdGetRootPath was in the PC's source; it is written after the prototype. [The two are sdGetRootPath and sfIsDVDUse.]

## src/sh4/sys/storage/sf_fileread.c
- sfFileFree: nothing to do. On the PC at 0x519220: the linker made it one with get_virtual_ie_scene (misc_map.c), which has the line that is checked
- 13d29f8: 8,476 bytes that nothing in the program uses, between this file's variables and those of kt_libpad.c, with four more files between the two (kt_intersect.c, sf_filetable.c, sf_overlay.c, kt_vu0.c). Whose they are and what stood there is not known: the prototype has nothing of that size in these files or in the rest of the library kt. The name is a placeholder of ours.

## src/sh4/sys/storage/sf_overlay.c
- None of the three has an address of its own: the linker made each one with the other functions that give 1 (0x44bdd0) or 0 (0x401010). The prototype's static functions (ov_init, OverlayLoadEndFunc, OverlayLoad) and its table of addresses are not on the PC. The file has no copy of sh4.h's three numbers: the game has none behind sf_filetable.c's. Whether the PC had these functions in a file of this name is the prototype's word; nothing in the game can show it.
- No address lines: a file with nothing but merged functions has no place of its own in the code, and the link tools would take the lines for one; tools/match.py checks the three all the same, through game_overlay.c's code that calls them. [sfOverlayLoadStart 0x44bdd0, sfOverlayLoadWait 0x44bdd0, sfOverlayGetGroupAddress 0x401010.]

## include/: places that stood in the headers
Taken out of the comments when the headers were made readable (Dec 22, 2026).
- System and menus: sf_file_table 0x0069f698, sf_als_table 0x0069dc50, safe_graphics 0x1092248, particle_fog_order 0xfce010, frame_clear_color 0x13c5cbc.
- Drawing: pc_scratchpad 0x13d8320, pc_scratchpad2 0x6a7d90, pcPrimNoZWrite 0x137f978, em_render_work 0xed83d0, pc_em_block_to_skip 0xed8840, pcEMTextureNow 0xf28b44, sg_packet_cur 0x13dc328, kt_scene_global_work
  0x13d6200, model3_junk 0xf4e680, model_common_work 0xf8d094, model3_env 0x13dc340, specular_texture 0xf8daa0, te_alpha_is_set 0xf8d610.
- libvu0.h: the pointers' names, with pfn_ in front, are the developers': the linker places these nineteen in an order that follows from their names alone (tools/order.py), and with pfn_ the names give the game's
  order, all nineteen (one chance in 19!). How they led the game's calls to the pointers is not known; here a macro does. They stand at 0x13dc3b0 to 0x13dc3f8, 4 bytes each, in the order of the header.
- sg_terender.h: the linker puts a global of this size (Model3Env) on a line of 32, and vu1_alpha, the first one that is used, stands 16 bytes behind such a line (0x13dc350).
- sg_math.h, the program's one copy of these inline functions: sgVectorNormalize 0x44f2a0, sgVector3NormalizeLen 0x445960, sgVector3Mul 0x420920; en_anime.c 0x44dbb0, 0x44dbd0, en_battle.c 0x44f340, 0x44f360,
  en_collision.c 0x451090, 0x4510e0. sgVector4Sub is called at 0x401ec0 (sceVu0SubVector_c, the same code).
