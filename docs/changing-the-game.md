# Changing the game

For a programmer who has just found this project and wants to change something: a number, a rule, a function. [README.md](../README.md) says what the project is.
**The program runs: tried on a Mac in CrossOver.**

This page is about the PC version. For the Xbox version the tool is `tools/xbox/link/free.py`, and its page is [xbox/README.md](../xbox/README.md#can-it-be-changed). The two examples below serve there too: the files and functions are the same, and `free.py` reports the same names for them.

`tools/link/final.py` and `konami.py` are not for this. They prove the sources against the game and put the game's bytes in wherever a function differs, so
your change would vanish. `tools/link/own.py` builds a program out of the sources as they are and puts nothing back.

## What you need
Everything of [README.md](../README.md#build-it), "Build it": your own copy of the game (GOG, "1.0 GOG v7 (87116)"), the compiler, wibo, **and the original libraries: here they are not
optional.** `python3 -I tools/link/libs.py` says what is missing. Without them no program with your change in it can be made; you can still change a function and
see its code (`tools/asmdiff.py`).

## How
1. Work in a branch or a copy. The proven sources stay as they are, so that they can go on proving something. Build once
   before your change (step 3): that run leaves the list of all variables, by which later runs name the ones you changed. Each run also keeps the report of the run before as `work/own/sh4-own.before.txt`.
2. Change a file in `src/` or `include/`. Example, the film grain: `def_tbl` in `src/sh4/game/effect/filter/game_filter_noise.c`, a line for each stage; the first
   number is the strength of the stage's own grain. `def_tbl_latter` below it is the same for the second half of the game: change both. (Henry's death, the curse, a few story scenes and events ask for grain of their own through
   GameFilterNoiseSetTarget, an ordinary hit does not; title and loading take it through GameFilterNoiseDrawForce, the tunnel in GameFilterNoiseDraw itself: with 0 in the tables there is still grain there. To
   take all grain out, let `sfFilterNoiseSet` in `src/sh4/sys/raster/sf_filter_noise.c` only call `sfFilterNoiseSetState()` and return.
   The grain takes its numbers from the game's one `rand()`, the white noise 2,400 in each frame. So whatever leaves its drawing out, also a 0 in the tables, changes what comes after by chance; a lower
   strength in `sfFilterNoiseSet` does not: [docs/porting.md](porting.md).) A new file in `src/` is found by itself. A new function goes into any file; it needs no `// PC` line. Leave each `// PC` line directly above its function: put new things above the line.
   In the .c files the compiler knows only the old C: in each block all variables are declared before the first statement, and there is no `for (int i ...`. Otherwise it says C2143, missing ';' before 'type'. The 11 .cpp files allow both.
3. `python3 -I tools/link/own.py` makes `work/own/sh4-own.exe`. With `--tree <folder>` it takes `src` and
   `include` of another copy.
4. Read what it says. WHAT DIFFERS lists every function and table that is not Konami's, by name; everything else is the same but for addresses. For the example:
   `def_tbl` and `def_tbl_latter` with `... other contents`, and nothing more besides the 15 functions under GOG_EDITS, which stand there in every run; a change of yours inside `#ifdef GOG_EDITS` is not told apart from them.
   Without the build of step 1 the variables are worked out from the game's program alone, which has no names: the report then says "Not certain which", and a neighbour can stand there in place of the changed variable.
   In the lists of scenes a row is called by its kind and line; one taken out shows as bytes the game has more behind the row before it.
   What nothing uses is not in the program, and so not in the report. "CHECK FAILED" says what is wrong and where. `work/own/sh4-own.txt` has all lists in full.
5. Copy the game's folder, put `sh4-own.exe` into the copy beside `SILENT HILL 4.exe`, and start it there. Beside it, `sh4-own.pdb` gives a debugger the names of the
   functions that are not static; after a crash, `sh4-own.tsv` says which function an address belongs to. (The .pdb and .map hold your folder names. The program holds Konami's and Microsoft's work: do not pass it on.)
   If it answers "The game is not properly installed.", the game was never installed on this computer: its entry in the registry is missing. Make the key
   `HKEY_LOCAL_MACHINE\Software\Wow6432Node\Konami\SILENT HILL 4\1.00.000` with three texts: `Install Language` = `English`, and `Movie Install` and `Install Path` = the game's folder (tried in Wine;
   on a 32-bit Windows the key is without `Wow6432Node\`, not tried). The program itself reads only the first two. Without `Movie Install` it looks for the films on a disc.

**A second example, with functions: the Twin Victims run faster, on Hard only.** All of it is in `src/sh4/game/enemy/twins/en_twins.c`:
- Near the top: `#define RUN_RATE (EnemyActionLevelNow() == 3 ? 1.3f : 1.0f)`.
- In `EnemyTwinsControlDash`, `EnemyTwinsControlInterval` and `EnemyTwinsControlEscape`, in the line that moves them, `dt * ew->move_speed * METER(5.0f)` becomes
  `dt * ew->move_speed * METER(5.0f) * RUN_RATE`. The other `METER(5.0f)` in these functions are distances: leave them.
- In `EnemyTwinsAnimeSet`, in the last `switch`, the case of `EN_TWN_ANM_RUN` also gets `if (anime == EN_TWN_ANM_RUN) s = RUN_RATE;`, so that the hands do not slide over the floor.

The report then lists these four under FUNCTIONS CHANGED BY YOU, and nothing else of yours. The trap here: `src/sh4/game/enemy/enemy_parameter.c` has speed columns for the
twins too, but en_twins.c never reads them. Before you change a number, search for who reads it.

**The later changes.** The game's program was changed after Konami (28 places: missing hauntings, demos at 30 frames a second, wide screens, volumes ...). In the
C they stand under `#ifdef GOG_EDITS`, which only own.py sets, so they are in your program. `--without-edits` leaves them out: the game of 2004 with its faults, as far as it can be known. For 19 of the
28 places the old bytes are inferred, and the manifest is the later one. The list: [docs/hand-edits.md](hand-edits.md#as-c), "As C".

**What comes from your copy of the game:** the resources only (error texts, mouse pointer, icon, version, manifest). Their addresses are calculated again. The two pictures in the
game's data are left out: nothing points to them. GOG's three files should work with the new program (read in their code, not tried): `d3d8.dll` and `dinput8.dll` find
what they want of it by names in its import tables, not by address, and `dshow.dll` is only called.

## What has been checked, and what has not
- Checked at every build: all links lead where they should, header, sections, imports, resources, entry point, start-up lists; every function against the game's. wibo loads the
  file and reads its imports. `own.py --test` plants twenty changes and faults, and each is reported.
- With unchanged sources and `--without-edits` it says NOTHING DIFFERS, as far as it can be known.
- `python3 -I tools/run-test/edits.py` calls the later changes one by one in the GOG build and in ours: they do the same.
- The program runs: tried on a Mac in CrossOver.

## What can break
| What the sources lean on | What the build does |
|---|---|
| Three places read beyond a table into what stands behind or before it (`LEANS` in own.py): `labelTable`, `forest_words`, `test_kinds`. Put nothing between; better, give the table what it lacks | CHECK FAILED if other bytes stand there |
| Nothing stands at a fixed address any more. The sources have no address as a number, but the comments are full of them: `0x1091af0` is where the **game** has something | CHECK FAILED if you use one |
| Three functions are recognized by their address (`GameObjDestruct`, `seq_draw_title_mes_comp`, `seq_draw_title_handling`), and the linker makes functions with the same code one | CHECK FAILED if one of them is merged |
| GOG's dshow.dll knows nine functions of ole32.dll | CHECK FAILED if you use another |
| A function that nobody declared, or a variable without a value, in a file you changed | shown under THE COMPILER SAYS |
| **Not checked.** Limits that no line of the code checks; only the game's data stay within them: 10,000 points in each list of the 2D drawing, six hit shapes in a weapon's model, 64 rows of `file_tbl`, `sfStepPush` 16 deep ([docs/final-link.md](final-link.md), "Nearly used"). More than that writes over the next variable | nothing |
| **Not checked.** The stack is the linker's usual 1 MB. Each function of src/pc/save_data.cpp already has the whole save file on it (694 KB). A second `SaveFileData` as a local variable, there or in save_file.cpp, overflows it: make it static or allocate it | nothing |
| **Not checked.** Values that are never set. Seen in eil_battle.c, en_search.c, en_ghost_common_control.c, en_buzz.c, en_twins.c, en_effect_bloodpool.c, player_battle_target.c and save_main.c; the compiler suspects 110 lines in all (`/W4`, C4701). They read what the function before left on the stack, so they can behave otherwise although only that other function was changed | nothing |
| **Not checked.** Saved games are structures written as they are. Other sizes or another order inside `SaveData` make old saves unreadable; 38 size checks in the sources stop the compiler for the most important ones | the compiler stops, or nothing |
| Four functions ([docs/open-functions.md](open-functions.md)) have a few instructions in another order when headers hold more or fewer names. It means nothing | shown as "ties" |
| Notes in the sources about the order or the names of variables: they matter only for the proof, except for the three places above | nothing |

**The proof and your change.** `tools/match.py` compares with the game and names a changed function as DIFFERENT; that is what it is for.

The altered copies of the compiler that `tools/compiler/` makes on your computer are Microsoft's work too: do not pass them on.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
