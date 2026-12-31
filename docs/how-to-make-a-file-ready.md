# How to make a file ready for the final link

Read [README.md](../README.md), [docs/standard.md](standard.md) and [docs/how-to-do-a-file.md](how-to-do-a-file.md) first. [docs/final-link.md](final-link.md) explains how the game was linked and why this matters.

Each function of a file may match by itself while the file as a whole is not what Konami's linker got: functions in another order, variables in
another order, a variable too many or too few. match.py cannot see that. A file is **ready** when all its pieces (functions, constants, each block of
variables) are the game's and stand in the game's order. Then LINK.EXE puts them at the game's addresses by itself.

## The tool
```
SH4_LINK=<your name> python3 -I tools/link/ready.py src/sh4/game/room        # files or folders
```
It works in a folder of your own, work/link-<your name>, on a copy of the sources taken at that moment. The first run compiles everything (some
minutes; `cp -Rc work/link work/link-<your name>` before it saves most of that), later runs only what changed. It prints the first reason why each of
your files is not ready. work/link-<your name>/report.txt says everything that is known: search it for the file's name. After every change also
run tools/match.py on the file: no function that matched may be lost, and `0 variables wrong` must stay.

## The reasons, and what to do
- **`.text ... expected`: functions in another order.** The order comes from the order in the source and from who calls whom ("in rounds", see
  [docs/how-to-do-a-file.md](how-to-do-a-file.md)). The prototype's line numbers give the developers' order. A function missing between two others leaves a gap: see whether it is
  unwritten, a kept copy of a header's inline function (it stands at the start of the first file that uses it), or a table.
  The usual cause: a call to a small function further down in the same file is missing in ours (taking a function's address counts as a call too).
  Strings used inside one function come out in reverse order; in the game's order they came from separate small functions.
- **`.bss ... another order`: variables without a value.** Those without `= ...` come first, in an order that depends only on their NAMES; those with
  `= 0` follow in the order written. So a wrong order means: a name is not the developers', or a variable was written with `= 0` (or the reverse). The
  prototype's names are the first thing to check (original/ps2-e3-prototype/dwarf2cpp). `SH4_LINK=<your name> python3 -I tools/order.py --file
  <file>` shows the file's variables in the game's order, what breaks the rule and the likeliest repair; the rule and what each kind of break
  means: [docs/how-to-do-a-file.md](how-to-do-a-file.md), "Order of a file's variables in memory". The same reason is given when the game's block has ROOM that ours lacks
  (a variable only unused code mentions, or one of a function the linker removed): order.py lists it with the prototype's names that fit.
- **`.data ... another order / other bytes`:** variables with a value stand in the order written. Every C file starts with the three numbers of sh4.h.
  "Other bytes" is mostly a variable too many, too few, or one that belongs to the neighboring file. Unused tables of the developers are part of
  the game: they are written too, with the prototype's name. The prototype's addresses (work/ps2/elf-symbols.txt) gave the order of tables wherever
  they were compared. A table out of place by a few bytes: an aligned vector in front of it (200 camera tables).
- **`stands at ..., out of the files' order`:** a block of this file stands where another file's should (a variable in the wrong file, or the file in
  the wrong place). The tool names the culprit once: the file that disagrees with the most others. The files behind it are judged without it.
- **"Uninitialised globals":** in a C file a variable without a value and without `static` goes to the far end of the program. If the game has it inside
  the file's block, it was `static`, or had `= 0`. The reverse, **`stands at ..., among the globals the linker places one by one`**: a block far away
  (0x13d6200 to 0x13de000) is a global we wrote as `static` (lacW, movie_id, TfsiW).
- **A shared constant "elsewhere"** stands with the first file that uses it: an earlier file lacks a use of it, or uses it wrongly.
- **`the game's block of this file goes on for N bytes behind ours (from-to)`:** every C file's variables begin with the three numbers of sh4.h, so the
  next file's three numbers end this file's block. The game has more variables here than our file: write them (unused tables are part of the game),
  or, when the line names another file of ours "that has variables there", move those into this file.
- **`its variables stand inside the block that begins at ...`:** a file of ours without code whose table lies inside another file's block: in the game
  it was part of that file (included), not an object of its own. Its own three numbers are 12 bytes too many.
- **`has no place: the game has N files between A and B, we have M`:** the file has only the three numbers, so nothing in the code points at them, and
  its place follows from counting the game's files between two known ones. Here the count does not fit: a file of the game is missing between A and B,
  or one of ours is too many. work/link-<your name>/report.txt, "THE 12 BYTES", lists the run: the game's places and sizes, our files, the prototype's
  source files of that place. When the run fits, every file in it gets its place by itself.
- **`has other bytes than the game (the function does not match yet)`:** an open function; tools/match.py is the tool for it. The file is ready when
  it matches.
- **`at ..., where the order of the files puts it, the game's addresses point elsewhere than ours`:** a block that nothing points at was placed by the
  files' order, but a table of addresses in it does not agree with the game there: not this file's place, or other variables before it.
- **`its entries stand in another order than the game's`** (C++): the file's static objects are constructed in another order than in the game.
- **`does not compile`, `not in the link`:** the tools did not get an object for the file; it is not ready, whatever else is printed.

## More rules
- A function counts as calling another even if the call is dead code or the callee is empty: restoring the developers' order and their small empty
  functions fixed about ten files. A small inline function's constants stand where the function stands.
- **Tables from headers:** camInitFuncs and camera_main_funcs stand 37 times in the game (include/camera_funcs.h, only where the game has them), cam3_work
  in every file that included its header (include/camera_3ldk_work.h).
- Not every C file has the three numbers of sh4.h: files of tables only, and some others. They say `NO_PC_FLOATS`.
- **Variables that nothing points at are not checked by match.py** ("place not known"): three real mistakes were found only here (the position in
  ev_home0_killer_init, the end of pasthome0's subtitle lists, drip_table's length). When a file fits as a whole, they are proven too.
- An unused static with a value is always written out, even from an inline function nobody calls. A variable of zeros never goes to `.data`.
- With global optimization off in the settings and on by pragma, functions come out in source order (kt_scene.c).
- Pictures inside the program are game data: they stay out of git; the link takes them from your copy of the program.
- An unused static with `= 0` keeps its room without any mention; one without a value needs a mention that leaves no code: `(void)x;`, `if (0) x = 1;`, a
  use in an uncalled static function. `sizeof` and a dead `0 ? x : 0` do not count.
- A block is aligned as its strictest member: cam3_work, sgVec4 and an aligned sgLine make it 16.
- **Before inventing a variable for a gap, look for references into it:** five "unknown" gaps were globals declared `extern` everywhere and defined nowhere.
- **A room** (bytes among the game's variables that no object of ours gives; `tools/link/rooms.py` lists them with all references into them). In this order:
  1. `python3 -I tools/ps2_vars.py <the file, its neighbors, the files between>`: every variable of the prototype with size and key, also the DEAD ones that
     nothing used there. Statics of functions the linker removed count (SoundLoadPartition_BGM_SE). Several together may fill the room exactly.
     The same code may stand under another path there: main.c's `boot_status` is in the prototype's sh4/main.c, kt_libpad.c's names in its sf_pad2.c.
  2. Is our first or last variable too short? A structure whose first fields only the PS2 used (`ce_work`, `model3_env`), a table one number short
     (`backwalk_angle_tbl`). Compare its size with the prototype's.
  3. The room is up to 15 bytes and the next block begins on a 16-byte line: an aligned variable. The bytes can refute it: a function that
     touches an aligned variable aligns its frame, so make it aligned and run match.py.
  4. Whose is it? A variable of 64 bytes or more puts its file's whole block on a line of 8: a file whose block stands on a line of 4 has none.
  5. Nothing found: a placeholder `unused_<address>` with `= 0` behind the last variable of the file in front, and a comment that says that only the
     room is known. Never a name that looks like knowledge. `= 0` stands at the end whatever the name; without a value the name must fit (order.py).
- A block that nothing points at gets its place by the room it fills (model.py, `fit_bss`): so a file of placeholders is ready too. Ready does not mean known.

- **A file with nothing but merged functions gets no `// PC` lines** (sf_printf.c, sf_overlay.c): the link tools take a file's place in the code
  from those lines, and a merged address (0x401000) is another file's place. tools/match.py still checks such a function, through the code that
  calls it. A file that has other functions too can carry the merged address above a merged one.
- **A name nobody defines is settled by the prototype's calls at the same place** (`python3 -I tools/ps2_calls.py <function>` lists them in code
  order): 0x569900 was not adxSoundInit but adxInitWarm, and seven of CRI's functions had guessed names. Then the function is written in the
  prototype's file, at the prototype's place, empty if the game's address says so.
- **A function that only goes on to a same-file neighbor** (`j EnemySystemPrepare` in the prototype) becomes the neighbor's code and is merged
  with it: write it as the call, with the neighbor's address above it.
- **Headers of Microsoft's that we stand in for can leave data**: the game's movie_graph.cpp has ATL's eight registry keywords, because it
  included atlbase.h. A constant of a header is written out when an inline function of the header mentions it, called or not.
- **What Microsoft's libraries tell of a file** (only where you have them: [docs/libraries.md](libraries.md)): `konami.txt`, part 4, lists where our objects name an import
  or a library function earlier or later than Konami's did, removed functions included. Every line there is a fact about a source: input.cpp's
  wrong mouse table was found so ([docs/final-link.md](final-link.md#what-the-libraries-tell), "What the libraries tell").
- **A constant that stands with an earlier file than ours** and whose function nobody has: a line in tools/link/removed.tsv, after the prototype was asked
  (tools/ps2_const.py). The tools stop when a source makes the line needless.

## Rules
- A name changed for the order: the prototype's name if there is one; otherwise a plain, fitting name of ours ([docs/our-names.tsv](our-names.tsv)) that gives the order. Never a
  meaningless name. When no sensible name is found, leave it and write it down.
- Change names everywhere they are used (src, include, names/*.tsv).

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
