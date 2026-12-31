# What covers the Xbox program, and what is really used

Two questions: is every byte of the game's code accounted for, and is every function of the source reached by something in the program? "To repeat" says how to get today's numbers.

## Is every byte accounted for?
**No byte of the game's code is unknown.** It runs from 0x11000 to 0x172251, 1,446,481 bytes, and four small functions of the game stand behind it, among Microsoft's library code. `python3 -I tools/xbox/unwritten.py` prints this (without the four):

| | Bytes | |
|---|---|---|
| ours | 1,390,395 | 7,652 functions of our objects, equal to the program's |
| open | 0 | no function that has a place and does not match |
| filler | 56,086 | CC between functions |
| unwritten | 0 | |

- **The four behind Microsoft's code:** 64 bytes between 0x17f100 and 0x17f15a, the start and end code of the two global objects `sound_engine` and `player`. The compiler writes them by itself, so no line can stand above them in the source; `tools/xbox/generated.tsv` lists them, and they are compared.
- **One function more has no text in the source:** 0x162f0, the compiler's own loop that runs a constructor for each member of an array. `sound_pack.cpp` makes it. The game never calls it; Microsoft's libraries do. It stands in `generated.tsv` too.
- **`.data`:** of the game's variables with values, only the pictures are not ours: 374,036 bytes, 31.6 % of `.data`. They are seven of the disc error screen (365,844) and twice the one that stands beside a saved game (8,192). They are game data and never source. The other 10,452 bytes that are taken from your file are Microsoft's.
- **`.rdata`:** 6,432 bytes are taken from your file: the kernel table (1,064), Microsoft's constants, and two bytes of the game that the source lacks (0x55 at 0x20b258 and at 0x20bf13; [whole-file.md](whole-file.md)).
- **Memory without values:** 13,100,887 of 13,141,864 bytes are blocks of ours. Most of the rest lies behind the game's last block. Nothing in the program points at 61 of our variables there (79,940 bytes); 26 of them are fixed by their neighbours on both sides, 35 (11,124 bytes) on one side only.
- **Names whose address is read from the program:** 167, all of them Microsoft's: 162 functions and 5 variables.
- **No `// XBOX none` is left.**

## In our source, but not in the program
**58 functions, 3 inline functions of headers, and 18 helpers.** Many follow the PS2 prototype and are called by nothing on the Xbox, so the compiler or the linker left them out of the game. Four are named by a compared function, but nothing comes of the call, so the compiler drops it with the function (`PlayerSpearFinishNum`, `LockDoorCheckPath`, `ev_pasthome_bg_obj_exec`, `ev_pasthome_bg_char_draw`). The others are small functions that only the PC uses, stand-ins, and Sony's empty library functions. The 18 helpers are one line each and are never called: they only mention a variable, so that it gets its place in memory. No byte proves any of the 79. `tools/xbox/not-in-program.tsv` lists each with its reason, and the judge reports any other: a function that is compared nowhere, and one that the compiler drops although a compared function names it (`tools/xbox/dropped.py` asks the compiler).

## Shared places
**72 places are shared.** The linker made identical functions one, so 269 of our names stand at 72 places. The bytes do not show which of the names a call or a table meant. 67 names stand on the one empty function (0x172250), 41 on the one that returns 0 (0x73670), 7 on the one that returns 1 (0xf1bd0).

## Is every function reached?
`python3 -I tools/xbox/reached.py` walks from the start-up code through every call, jump and table. `reached.py <name>` shows who refers to a function. Of 7,656 places of functions 7,625 are reached, 1,922 of them only through an address (scene lists, event tables, tables of steps), never by a call.

**31 are not reached: only something unread refers to them.** All hang on nine tables. No place of the program's file holds the address of any of the nine (`tools/xbox/refs.py`), and in the PC source nothing names them either. Why they are there: a table is part of its file's block of variables, which the linker keeps whole, and the table keeps its functions.

| Table | Functions that only it leads to |
|---|---|
| `func` of `Pad_Read` (`kt_libpad.c`, 0x32d470) | 15: `step_open`, `step_read`, `step_close` and all they call (`pad_work_init2`, `get_PadInfoAct`, `get_PadInfoMode`, `pad_disc`, `analog_adjust_center`, `pad_ActAlign`, `pad_actu`, `detect_id`, `pad_SetMode`, `pad_PressMode`, `pad_read`, `pad_stab_sub`). `ktPadRead`, which would read the table, is not in the program |
| `ev_3ldk0_UFO` (0x2ab838) | 5: its `trgchk`, `init`, `exec`, `end`, and `EventEpilogueSetE` |
| `ev_goto_spiral_elevator_with_eileen` (0x2a9a78) | 2: its `init` and `exec` |
| `ev_home0_bell` (0x2b51dc) | 2: its `trgchk` and `init` |
| `ev_3ldk0_2207_knock` (0x2abf54) | 2: its `trgchk` and `exec` |
| `eitalk_check` (0x2a9c28) | 2: `eitalk_check_sb_322_323`, `eitalk_check_cm_1136_1180` |
| `ev_3ldk0_2207` (0x2abf28) | 1: its `trgchk` |
| `ev_spiral0_elevator` (0x2b9888) | 1: its `init` |
| `ev_3ldk0_rl00_HaveLiberationKey` (0x2adae0) | 1: its `trgchk` |

**Five names that nothing of ours uses, at places that are used.** The linker made identical functions one, so a place can be in use under another name.
- `main`: Microsoft's start-up code calls it (0x173f24).
- `ev_get_uniform_trgchk`: the event's table holds its twin `ev_pasthome0_get_uniform_trgchk`, which has the same bytes. As on the PC.
- `GameGetItemDiasableDataPtr`: the callers take `GameGetItemDiasableDataFlagPtr`, which has the same bytes.
- `sceVu0MulVector`, `sceVu0ScaleVector`: the callers take `sgVectorMul` and `sgVectorScale`. Whether the Xbox program had the two at all cannot be seen.

## To repeat
```
python3 -I tools/xbox/match.py              # the judge
python3 -I tools/xbox/link/final.py         # the link; writes the lists the next two read
python3 -I tools/xbox/unwritten.py -v       # every byte of the game's code
python3 -I tools/xbox/reached.py            # what is not reached; with a name: who refers to it
```
When variables change: `final.py`, `make_blocks.py`, the judge, `final.py` once more. `make_blocks.py` also places variables without a value at which nothing points, by the room between their neighbours.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
