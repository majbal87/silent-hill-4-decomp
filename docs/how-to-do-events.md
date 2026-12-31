# How to do a level's event files

For work on `src/sh4/game/event/<level>/`. Read [docs/how-to-do-a-file.md](how-to-do-a-file.md) first; this page adds what is special about events.
`src/sh4/game/event/` (the files directly in it) is finished and is what the levels stand on; `include/game_event.h` explains it.

## What a level's event is
One line of `_EventDriver` (0x2c bytes): `{ evnum, trgchk, init, exec, draw, end, file, { val0, val1, val2, val3 } }`.
- `evnum`: the event's number in the flag tables (flags/event_flag_check.c): whether it may begin, what is set when it is over. 0: no
  flags, it may always begin. The digits in the developers' name are usually this number (ev_forest0_fr15_2263: 2263, in scene fr15).
- `trgchk(0)` is called often, from many places: it must only answer. `init` runs once. `exec` runs every frame; 1: over. `draw` draws. `end` runs once.
  All but trgchk get the event's object: `obj->step`, `obj->step_s` are free for the event, `obj->work_pt0` leads to its own memory.
- `file`: numbers of files to load first, ended by `EVENT_FILE_END`. `blank_loadfiles` loads nothing, but makes the event count as a big one.
- `val`: arguments for the functions, different for each: a message program for `..._mcd_val0`, item and flag for `..._unlock_val1_val2`, the
  demo for `ev_demo_...`, the film for `ev_movie_...`. Write addresses as `(int)MsgXxx`.
An event starts because its line stands in the scene's object table (`GameObjEventData.dmy[12]`), or by `EventDriverWakeUpEvent...(&line, 1)`.

## The usual files of a level
`msg_ev_<level>.c` message programs, only data: `MSG_TEXT`, `MSG_GET_ITEM`, else `MCD_...` words, as `unsigned int MsgXxx[]`. `..._text.c` things to
look at, `..._item.c` items, `..._demo.c` demos, `..._etc.c` the rest, `..._okimono.c` things standing about. Common code: `ev_cmn_func.c`
(messages, locked doors, `ev_cmn_bg_char_...` for a character and `ev_cmn_bg_obj_...` for a thing in the scene) and `ev_cmn_demo.c`.
Put what several files of the level need into `include/ev_<level>.h`; it includes `game_event.h`, which must come before all other headers.

## Working without the prototype's code
The prototype has no code for these functions: `tools/ps2_asm.py` and `ps2_lines.py` stop with an error. What there is:
1. `tools/show.py <file.c>` and `<function>`: real names, order, sizes, parameter and local types, line numbers. Line numbers still show the
   order of the statements; locals inside show the structures.
2. **The tables, the best evidence for names.** `python3 -I tools/drivers.py forest 4de170 4e10f0` prints every event line of the
   prototype with the names of its functions, messages and file lists, then every line on the PC that uses code of that range (take the range
   from [docs/file-map.md](file-map.md)). Same order in both, file by file. Match them by evnum, by which fields are filled, and by the message; the PC has
   lines the prototype has not, and lacks others. Levels: 3ldk subway forest water build home hospit last past, and main for the rest.
3. The order of the functions (written out in rounds, callees first) and `tools/callers.py`.
Names in `work/names2.tsv` are weakest here: take none that the tables contradict. Settle every name in `names/<your file>.tsv`, also the lines
and messages (their addresses): then match.py compares their contents too. What the prototype does not have gets a name of ours ([docs/our-names.tsv](our-names.tsv)).

## Merged functions
Events have many equal little functions, and the linker kept one of each. So a table may point into another level, or far away:
- 0x44bdd0: returns 1: `ev_demo_trgchk`, `ev_demo_draw`, `ev_cmn_bg_char_draw`, `ev_cmn_bg_obj_exec` and most empty draws. 0x401000: empty.
- 0x4cd690 `ev_cmn_trgchk_mcd` and `ev_cmn_objhit_checkfunc_item`; 0x4e5d30, 0x4e5d50 `ev_cmn_bg_obj_draw`, `ev_cmn_bg_obj_end`.
Write such a function in its own file without a `// PC` line, say in the file's head comment where its copy is, and add its name with that address
to your tsv. After a build, `python3 -I tools/same_code.py <file.c> <function>` finds where in the game equal code stands.

## Habits seen in the event files
- `val = EventInstVal(evinst, 0)` through a `sfWork` local, as in the prototype's list of locals. `switch (obj->step)` with one case per step; a
  step that goes straight on has no `break`. `int rtv` set to 0 after the first call differs from `int rtv = 0` at the top.
- `EVENT_FLAG_CHECK/ON/OFF(number)` give the exact bytes, for constants and variables. `if (EVENT_FLAG_CHECK(n)) return 0; return 1;` differs from
  `return !...`. For a table, `T *p = &table[i];` inside the loop differs from `table[i].x` each time.
- A test with `0x4fffffff` is `EV_NO_POINTER(p)`. Fades: `0x80 / sfSysEnvFPS()` is in whole numbers, `(int)(128.0f / (float)sfSysEnvFPS() * ...)` not.
- A local vector `= { x, 0.0f, z, 0.0f }` with one element set afterwards stores that one last. A vector in the inner block can move the loads
  before the stores (EventHitDraw), and decides who gets the parameter's place on the stack (ev_panel_exec).
- `static` functions used only through a line need a prototype above it, or the line below them. The order of functions counts, not of the data.

## Tools for a level's data (run from the project folder)
- `tools/events/gen.py` writes a level's message programs and event lines as C from the game's data; `dump.py` shows them in readable form;
  `objtab.py` says which object tables name a function; `proto.py <level>/<file.c>` squeezes a prototype file to one line per function;
  `dis.py <from> <to>` prints any range of instructions with names, constants and event flags, also functions the lists miss.
- With these about 180 of 205 functions of two levels matched on the first build.
- **The prototype's relocation list covers the levels' functions too.** With the debug line numbers it says which function or variable each source line
  refers to: nearly a skeleton of the code the prototype lacks. `tools/events/ps2_links.py <level>` writes it (work/ps2/rel-<level>.txt),
  `tools/events/ps2_file.py <file.c> <level>` prints each function's size, locals and lines from it. Most functions of 3ldk0 matched on the first
  build that way.
- The levels share addresses on the PS2, so a call from the main program into a level can be named after the wrong level.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
