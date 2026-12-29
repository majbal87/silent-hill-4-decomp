# The Xbox version

One page for whoever works on this folder, or opens it for the first time.

## What this is
- `xbox/src` and `xbox/include`: the program of Silent Hill 4: The Room for the Xbox (the American disc, built June 29, 2004), written back as C and C++.
- It began as a copy of the PC source (`src`, `include`), whose functions are all written; what of it is proven, and what is not, stands in `docs/proof.md`. The two programs are siblings: same team, same files in the same order, most functions the same.
- The PC source is not touched by this work. Its proof must stay whole: `python3 -I tools/setup.py --check --game "<the folder with SILENT HILL 4.exe>"`.
- No picture, sound, film or text file of the game is here. You bring your own disc. Where the program itself holds a picture, the source has only its first letters (`tools/xbox/pictures.tsv`).

**How far it is** (Dec 27, 2026; the last line of `python3 -I tools/xbox/match.py` says it for today):
- **Every function of the game's own code is written, and all 7,853 give the program's bytes.** They stand at 7,656 places, because the linker made identical functions one.
- **Microsoft's library code, which is in the same program, is decompiled too, but kept apart:** all 1,820 functions match (`python3 -I libs/tools/judge.py`). It lies in the second repository and comes into `libs/` when you ask for it: "With the library source", below.
- **How many of them are worded for the bytes?** 67 of the 7,853 rest on a trick, a form that nobody would write for themselves: 46 hold one, 21 only use a small helper that is one. 160 of the 7,853 carry a note that their form was chosen, or stands in for something, because it gives the bytes: these tricks, ordinary wording that was chosen among several, and odd places that the program itself shows (`tools/xbox/marks.py` counts both). Counted strictly, with the functions whose form only fills a count (`EilMakeCursedTexture`) or rests on our stand-in for Microsoft's header (`DrawPartPhong` and `DrawPartBlinn`; `DrawPartNoLight` is among the 67 already), it is at least 70. `docs/xbox/forms-for-the-bytes.md` sorts all such places, helpers and memory included, and says what others would call a fake match: 52 tricks, 117 of ordinary wording, 33 odd but shown by the program, 18 stand-ins for a text that is not known.
- **No function is open.** That the bytes are equal does not make our text the developers': where several wordings give the same bytes, nothing here shows which one they had. `docs/xbox/open-functions.md` has the functions whose form was hardest to find, and says which of their forms are only our choice.
- **The whole program file can be rebuilt equal to yours.** About two thirds of its bytes come from this source (63% without the graphics chip's programs, which a script wrote out of your file), the rest from your own file. What that proves, and what not: "The proof", below.
- **It runs in an emulator on a Mac.** The original and a program with our versions of the three functions that did not match then (`DrawPartNoLight`, `EilMakeCursedTexture`, `PackedFileGetInfo`) did the same in 26 pairs of runs of one to three and a half minutes: walking, menus, fights, ghosts, a boss, a haunting, a death, an ending, saving and loading, in seven of the game's stages and in room 302 (`docs/xbox/first-run.md`). Nobody tried a real console, and nobody played the game through.
- **It can be changed,** and the changes need not fit into the place of what was there: "Can it be changed?", below.

## Set it up
You need a Mac with Apple's chip, Apple's command line tools (`xcode-select --install`), Rosetta (`softwareupdate --install-rosetta`) and Python 3.9 or later; or Windows 10: there the commands are those of [README.md, "On Windows"](../README.md#on-windows) (step 1 is left out, `python3` is called `python`, and one command more comes before the build with the library source). Linux: [docs/setting-up.md](../docs/setting-up.md). **The PC game is not needed for this folder.** Run everything in the project's folder.

1. **wibo** (not on Windows), a free program that runs Microsoft's compiler without Windows:
   ```
   mkdir -p toolchain/wibo
   curl -fL -o toolchain/wibo/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-macos
   ```
2. **Everything else, and the two checks,** in one command (three to eight minutes the first time, by what else the Mac is doing, without the download):
   ```
   python3 -I tools/setup.py --fetch --check --xbox "<the disc image, or default.xbe>"
   ```
   It works if it ends with exit status 0 and its last line begins `IT WORKED: work/xbox/link/default.xbe is the Xbox game's file in all 3,334,144 bytes`.

What the command does:
- **It loads the two compilers** from the second repository (2 files, 45 MB; `START-HERE.md`, "What you need from the second repository") and unpacks them. The Xbox was compiled with Microsoft C 13.10.3077 (Visual C++ 7.1); of the PC's compiler, 7.0, the sources read a few headers.
- **It takes the program out of your disc.** The disc must be the American one. `--xbox` takes an image of it, the file `default.xbe`, or the folder that holds that file. The right program has 3,334,144 bytes and SHA-1 `b1de953b8a85c99a60442ab9c3e0a5e60c8823f9`; another one is refused. It goes to `original/xbox-us/default.xbe`, which git leaves alone.
- **It runs the two checks.** You can run them by themselves, and the first one also on a single file:
   ```
   python3 -I tools/xbox/match.py xbox/src/sh4/sys/env/raster.c
   python3 -I tools/xbox/match.py
   python3 -I tools/xbox/link/final.py
   ```
   The first says that 22 of 22 functions match, the second 7,853 of 7,853, and the last that the file is equal, with no line `BUT`. All three end with exit status 0.

If the second repository is gone, or you want to load from a copy of it: `docs/setting-up.md`.

**With the library source.** A second step, and optional. It builds the whole program from the game's source and that of Microsoft's libraries. From your file still come the pictures (384,254 bytes) and 1,888 bytes more: fields of the headers, the record of Konami's debug file, two single bytes of the game's data and 36 zeros between pieces (`docs/xbox/complete-file.md`, "What comes from your file, and why"):
```
python3 -I tools/setup.py --fetch --library-source
python3 -I tools/xbox/link/complete.py
```
The first loads `libs/` and what a build with it needs, the second writes `work/xbox/link/complete.xbe`. Both end with exit status 0. A check of its own, which the build does not need: `python3 -I libs/tools/judge.py -q` compares every library function with the program (its line `total` says 1820 of 1820). In the run of Dec 27, 2026 that file was equal in every byte, and 2,855,158 of its 3,334,144 bytes (85.63%) came from source. `libs/README.md` says more.

**The disc's other files** (`data`, `demo`, `movie`) are only needed to compare them with the PC's and to run the game in an emulator. `python3 -I tools/xbox/xdvdfs.py extract "<the disc image>" work/disc` takes all of them out (3.2 GB); then copy these three folders to `original/xbox-us/`.

**What of this was tried** (Dec 27, 2026): the command of step 2 in an empty copy of the project, with the second repository read from a folder on the same Mac and not from the web; and the commands of "With the library source" in such a copy. Out of a disc image: with small images made for the test. Windows 10 was tried once, on Dec 28, 2026 ([docs/setting-up.md](../docs/setting-up.md)); on Linux the program was built once and came out equal, the check of its functions over the whole tree was not seen to its end, and the build with the library source does not work there yet.

**For some tools you need more:** the behaviour tests want a Python environment with Unicorn (`docs/xbox/behaviour-tests.md`, "To run it"); `ghidra.py` and `tools/xbox/show.py` want Ghidra; `pcbytes.py` and the PC's own checks want the PC game's program; `tools/show.py` and `tools/ps2_lines.py` want the PS2 prototype (`docs/setting-up.md`).

## Find something
**The PC's pages serve here too.** The folders and files are the same: 627 of the 629 source files have the same path in both trees (with the headers, 739 files). Look the thing up there, then open the same path under `xbox/src`.
- `START-HERE.md`: how the game is put together, and who is who among the characters.
- `docs/reading-the-game.md`, "Where is ...?": a table from subject to file.
- Every file begins with a sentence that says what it is for. A word in the source: `grep -rn "word" xbox/src xbox/include`.
- **107 of the source files hold no function.** 99 hold only variables and tables (24 of these only through a header). The other eight only say what the PC has there and the Xbox lacks.
- **Only here:** `pc/disc_error.c`, `sh4/sys/raster/sf_frame_lost4.c`. Only in the PC's tree: `misc_title_lost1.c` to `misc_title_lost7.c`.
- **What touches the console** (screen, sound, gamepads, films, saving) is in `xbox/src/pc`. The files there have the PC's names, but most of what is in them is the Xbox's own. Twenty-five files elsewhere call the console directly too; nine of them are the renderer (`sglib/renderer`) (`docs/xbox/native-port.md`, "What a port has to replace").
- **How the two versions differ in play:** `docs/xbox/xbox-against-pc.md`.
- **From an address to its function:** the line above each function holds its place: `grep -rn "XBOX 0x00093760" xbox/src`.

**Read an example:** the dog's bite is `EnemyHyenaControlWalkAttack` in `xbox/src/sh4/game/enemy/hyena/en_hyena.c`, its leap `EnemyHyenaControlRunAttack`. How much both hurt stands in one table for all enemies, `enemy_parameter.c`; its first lines say which of the numbers are never used.

## Change a function and look at it
1. Change the text in `xbox/src`.
2. **Judge the file:** `python3 -I tools/xbox/match.py xbox/src/sh4/game/effect/loading.c`. Each function gets a line, `MATCH` or `DIFFERENT` with the number of bytes. The last line counts. Exit status 0 means that all is right. A line `LOOK` says that the text names one variable where the program has another; that ends with 1 too. With file names the judge does not see the other files' use of a function, so `EXTRA` and `HIDDEN` are only remarks then: the run over the whole tree decides.
3. **See where it differs:** `python3 -I tools/xbox/xcmp.py xbox/src/sh4/game/effect/loading.c NowLoadingMain` puts our instructions beside the program's. A `!` marks a line that differs.
4. Before you hand anything on: the judge over the whole tree, without a file name.

**To see your change in a running game:** `python3 -I tools/xbox/link/free.py` makes a program of the source as it stands, `work/xbox/link/free.xbe`, and says what in it is not the original's ("Can it be changed?", below). An emulator runs it on a Mac without any file of a console: `docs/xbox/first-run.md` has the steps. (`link/final.py` is not for this: where a piece of ours differs it takes your own file's bytes, and says so.)

## Can it be changed?
**Yes.** `python3 -I tools/xbox/link/free.py` compiles the source as it stands and lets Microsoft's linker lay the whole game anew. Functions, tables and texts may grow, and new functions, variables, numbers and files find their place. It writes `work/xbox/link/free.xbe`, which runs in an emulator on a Mac. The first run takes about half a minute, a later one after a change about a quarter of a minute.

- **It needs your `default.xbe`,** not the library source. From your file come Microsoft's library and a list of its functions (`.XTLID`), the pictures, the title picture among them, and the headers' signature, certificate, logo and settings; all else is compiled from `xbox/`. `--tree <folder>` takes a copy of `xbox/` inside the project in its place.
- **Read what it says.** It names every function and variable that is not the original's, and what was taken out or became shorter; all others are the same but for addresses. Only one thing it can miss: room without a value that is gone, if it is less than 16 bytes or if no list names the variable. `CHECK FAILED` and exit status 1 mean that something leads to the wrong place or would break. `free.txt` beside the program has all of it, `free.tsv` every address. `--test` plants 28 changes and faults in a copy and says whether each is reported.
- **What still stands at a fixed address:** only Microsoft's library. Its calls into the game lead to the new places.
- **Three things in the game lean on where something stands.** The tool takes care of them, or says `CHECK FAILED`:
  - The random numbers begin with two addresses of the game's own code that the start of the program leaves on the stack. The tool leaves the original's two there (`tools/xbox/link/free_start.c`), so they begin as in the original. One change moves them all the same, and the tool says nothing of it: `ColdInit` (`main.c`) takes them from a variable of its own that nothing has set, and with one variable more in that function the game began with other random numbers (tried).
  - A character that does not begin on a 16-byte line is not drawn, without a word. Those of all objects lie in `sf_obj_work`. The source asks for the line, in `sys_apps.h` and in `sf_obj.c`, and the tool says `CHECK FAILED` if the variable stands on none. It also puts each file's variables on the line that the original has them on.
  - Three tables are read beyond their borders, and one variable is written beyond its end (`LEANS` and `BEHIND` in `free.py`). Put nothing beside them.
- **What you still cannot do:** call a function of the C library or of the console that the original does not have (the tool names it; write it yourself); change Microsoft's library this way; use much more memory (768 KB more ran, 1 MB more did not). And saved games are structures written as they are: another size or order inside `SaveData` makes old ones unreadable.
- **What was tried,** on Dec 29, 2026: the unchanged source, so linked, beside the original in twelve runs in the emulator, whose drive was set to take no time (with it on, the longer file loads later, and what follows comes a picture later). All 2,464 pictures and all of the game's numbers were the same; in eight runs a part of the sound differs, and in one a word of the saved game. Then programs with a change of each kind, which did what they should. What differs and why: `docs/xbox/first-run.md`, "The moved program". Not tried: a real console, Windows, Linux, the whole game.

**The older tool, `own.py`,** puts single functions into the original's program, each in the place of the old one, and leaves every other byte as it is. There a function may grow by 0 to 15 bytes at most, and a new number, text, variable or changed table has no place. What does not fit it names and leaves out, together with the changed functions that call it or are called by it. Its first lines say the rest; `python3 -I tools/xbox/prove_own.py` tries it with more than sixty changes.

## The proof
Three steps, as for the PC version (`docs/proof.md`).

1. **Every function and table of the game compared with the program's bytes: the judge** (next part). This is the proof of the source. All are equal, but for the pictures inside the program, which the source does not have ("The data", below).
2. **The whole program file rebuilt equal to yours:** `python3 -I tools/xbox/link/final.py`, described in `docs/xbox/whole-file.md`. It links our objects with Microsoft's linker, writes the Xbox file with a tool of ours, and compares all 3,334,144 bytes.
   - **What it proves:** that the pieces the judge accepted fit together: each stands at the game's address, and each link between them leads to the right place.
   - **What it does not prove:** that all of the file is our source. 2,261,409 bytes come from our objects: 67.8% of the file. Of the game's code it is 96.1%, and the rest of that is filler between functions; of the numbers, texts and constant tables (`.rdata`) 89.7%, of the variables with values (`.data`) 67.5%; most of what is missing there are pictures. 157,664 of our bytes are machine code for the graphics chip, written out from the program by a script; without it ours are 63.1% of the file. The rest is taken from your own file: Microsoft's library code and data, the table of the console's functions, ten pictures (seven of the disc error screen, the one beside a saved game twice, the title picture), the certificate, the signature and other fields of the head, and two single bytes of the game (`docs/xbox/whole-file.md`); or it is filler.
   - **"EQUAL" alone says nothing about a changed source,** because what is wrong is replaced too. So the tool names each piece of ours that ought to be in the file and is not, and ends with an error. Look for a line that begins with `BUT`, not for the word.
   - **A second check gives the linker our files whole:** `python3 -I tools/xbox/link/whole.py`, after `final.py`. `final.py` cuts our objects into pieces and puts each at its address, so it cannot see whether a file as a whole fits. `whole.py` hands over all 629 objects uncut, in the order of the game's addresses, and nothing from your file. It shows:
     - 188 names stay open, and all are Microsoft's. No function or variable of the game that our source asks for is missing. This and `tools/xbox/unwritten.py`, which finds no byte of the game's code that is not accounted for, are the best evidence that nothing of the game is missing.
     - In 478 of 513 files the functions come out in the program's order. In 35 they do not; `tools/xbox/order.tsv` lists these.
     - 97.1% of neighboring functions are as far apart as in the program.
   - Not shown by either: the order of the kernel table (it is taken from your file), the order of the files (both tools hand it to the linker), and which of several identical functions stays.
3. **It runs.** The equal file is the game's own file, so it runs as that does. A program with our versions of the three functions that did not match then ran in an emulator beside the original, with the same buttons: 26 pairs of runs, 4,824 pictures, 2,314 seconds of sound, the saved games, the damage to enemies and the game's numbers in 23,548 frames, all the same (`docs/xbox/first-run.md`). That was evidence for our versions of then, as far as the runs went, and no proof. Today the source gives the original's bytes for these three too: `own.py` on the source as it stands makes the original's file again, so there are no two programs left to compare. Single functions of the original and of ours are also run on the same inputs in a processor emulator (`docs/xbox/behaviour-tests.md`).

**Do the tools see errors?** `python3 -I tools/xbox/prove_judge.py` plants errors in a copy of the tree, one for each hole that was once found in the checks among them, and looks whether each one is named (about eight minutes, with the changes for `own.py`).

**What no tool shows:**
- Whether a comment or a name of ours is true.
- Whether a wording is the developers'. Often others give the same bytes (`docs/xbox/forms-for-the-bytes.md`).
- Where several functions share one place, which of them a call or a table meant. 72 places are shared by 269 names; the largest is the empty function, with 67.
- Functions that the program does not have: 58. Nothing uses 54 of them. The other four are named by a compared function, but nothing comes of the call, so the compiler drops both: `PlayerSpearFinishNum`, `LockDoorCheckPath`, `ev_pasthome_bg_obj_exec` and `ev_pasthome_bg_char_draw`. Beside them stand 3 inline functions of headers and 18 one-line helpers. `tools/xbox/not-in-program.tsv` lists all with the reason. Nothing proves their text.
- In what order the developers' text had the functions of 35 files. Each function's bytes are right, but our compiled file has them in another order than the program. `tools/xbox/link/whole.py` names these files and `tools/xbox/order.tsv` lists them.
- Which of two neighboring files a function at their border belongs to. Moved from the end of one file to the beginning of the next, it gives the same program.
- Branches of an inlined function that no caller reaches. The compiler leaves them out, so no byte shows them (for example the test of `idx` in `GameGetItemEnforceSetVal`: its only caller hands over 0).
- The true size of a variable without a value, where only filler follows it (that one was changed the tools do notice), and the place of 61 such variables (79,940 bytes) that nothing in the program points at. 26 of these are fixed by their neighbours on both sides, 35 (11,124 bytes) on one side only.
- Whether a function called Microsoft's is the one its name says, where only one call leads to it. `tools/xbox/libnames.txt` says how each is known.
- Whether our setter of Direct3D's states (`D3DDevice_SetRenderState`, `xbox/include/xbox_d3d.h`) is right for the states that the game never sets: 64 of its 84 commands and 20 of its 30 functions. No byte of the game and no tool shows a wrong one. On Dec 26, 2026 all of them were compared with the library's own tables in the program (0x1fc938 and 0x18df18), and none was wrong.

## The judge
`python3 -I tools/xbox/match.py [file.c ...]` builds the files and compares every function, byte for byte, with the Xbox program. Without file names it takes the whole tree.
- **With file names** it knows every function's place from its line in the other files, so a call of the wrong function shows (but for functions that share a place, see above). The places of other files' variables it has from a list, `tools/xbox/places.tsv`: a line `LOOK` says where the text names one thing and the program has another. The run over the whole tree decides.
- **A copy of the tree** can be judged and linked too, without touching `xbox/`: `SH4_XBOX_TREE=work/xbox/<copy>` in front of the command. `free.py`, `own.py`, `offsets.py` and `unwritten.py` take it as well. `marks.py` does not; the other tools that would read `xbox/` all the same stop and say so.
- **Behaviour tests** for a function that does not match: `toolchain/unicorn-venv/bin/python -I tools/xbox/behave/behave.py <function>` runs the original and ours on the same inputs in a processor emulator and compares results, calls and memory (docs/xbox/behaviour-tests.md says how to set it up). Today no function needs it; a changed one can. SAME is strong evidence, not a proof; only equal bytes are.
- **Offsets in comments** (`int enemy_near;  /* 394 ... */`) are the Xbox's, not the PC's: `python3 -I tools/xbox/offsets.py` asks the compiler for each of them, `--fix` puts them right. The bytes do not show a wrong one, so nothing else finds it.
- **Compiler and settings:** Microsoft C 13.10.3077 (Visual C++ 7.1, `toolchain/msvc7.1`) with `/O2 /arch:SSE`. Found by trial on the first copy of the tree: with these, 4,494 of the PC source's functions came out byte-equal before one line was changed; `/O1`, `/Os`, `/Ob0`, `/Ob1`, `/Oa`, `/Op`, `/Gr`, `/G7` and the PC's compiler 7.0 all give fewer. The game's libraries are of kit version 1.0.5849, as the program's header says. No sign of whole-program optimization (`/GL`, `/LTCG`) was found: fairly sure, not proven (`docs/xbox/program-facts.md`, part 6).
- **The place** stands in the line above each function, and nothing may stand between the two:
  - `// XBOX 0x000f2310 PC 0x004ef4c0`: at this address in the Xbox program; the PC address is kept for the reader.
  - `// XBOX 0x... guess PC 0x...`: the place came from the order of functions alone. It is compared all the same. When it matches, take the word `guess` out.
  - `// XBOX none PC 0x...`: no place known. Not compared, only counted. Find the place, or say in a comment that the Xbox lacks the function.
  - `// XBOX 0x00028440`: a function only the Xbox has.
  Today all 7,848 lines have a place; none says `guess` or `none`. (Five functions more are compared without a line: `tools/xbox/generated.tsv`.)
- **Links** (addresses the linker fills in) are checked by what they point to, as `tools/match.py` does for the PC: a called function must be where its own `// XBOX` line says, a number or text must have the same value, a variable must be at one address everywhere.
- **`tools/xbox/generated.tsv`** lists the functions that the compiler writes by itself, so that no line can stand above them: a loop for constructors, and the start and end code of the two global objects `sound_engine` and `player`.
- **`tools/xbox/matched.txt`** lists what matched before. A function in it that no longer matches is printed as `LOST` and is a failure. Only `--accept` writes the list, from a run over the whole tree in which nothing is wrong but the functions of `open.txt`; else it writes nothing and says so. Use it when a function matches that did not before, or when you took one out or renamed it on purpose. It writes the next two lists in the same step.
- **`tools/xbox/places.tsv`** says where the program has every function and variable that the source names, and keeps a checksum of every header (comments do not count in it). `free.py`, `own.py`, the behaviour tests and the `LOOK` lines read it, so a change in the source, or a run of the judge over a changed tree, never moves a place. `LIST` says that it is older than a tree in which all else is right: for example after a new declaration in a header.
- **`tools/xbox/open.txt`** lists the functions that are known to differ, each with a checksum of what our compiler makes of it. Today it is empty. When it is not, `OPEN` says that one of them has changed: then run its behaviour test, before `--accept` takes the new one.
- **What the bytes alone would not show is reported too:** a table without a known place (nothing compared it), variables that do not lie to each other as in the game, a function that is compared nowhere, also one that a compared function names while the compiler drops it with the call, a `// XBOX` line with no function under it. Each is a failure.

## The names
A call of a function that exists nowhere, or that is declared with other parameters than it has, leaves the same bytes as the right call. So the judge, when it builds the whole tree, also asks `tools/xbox/defined.py` (alone: `python3 -I tools/xbox/defined.py`, 4 seconds, after a build). It prints a `NAMES` line for each name that is defined nowhere, defined twice, declared with different types, called without a declaration, that is a second name for one variable, or that is declared and nothing defines or uses (what another file keeps to itself, `static`, does not count). The line `names: ...` counts them. This changes no function's verdict.
- **`tools/xbox/libnames.txt`** lists the names of Microsoft's library that the sources ask for, and how each is known. After a new call into the library: `python3 -I tools/xbox/match.py`, then `defined.py --write`. A name marked `place` was only chosen by whoever wrote the call: look at it.
- **Whose names they are.** Most are the developers', from the PS2 prototype. Ours are listed: `docs/our-names.tsv` for what the PC tree has too, `tools/xbox/our-names.tsv` for the 564 that only this tree has, each with what it rests on. A name in neither list is the developers' or, in the headers `xbox_*.h`, Microsoft's. `python3 -I tools/xbox/our_names_xbox.py` says what the second list lacks (it needs the prototype, `docs/setting-up.md`). Not listed: parameters and other local variables.
- **One declaration for each function,** in the header of the file that defines it. Not once more in the file that calls it.
- **A name the Xbox program does not have** is taken out of the header. Where a line must stay because of a tie, its comment says "not on the Xbox".
- **Ties:** eight functions depend on the number of names (declarations, enumerators, locals of inline functions) in front of them: `EnemyJinmenControlApproach4`, `EnemyJinmenControlWild`, `EnemyMushControlDead`, `EnemyScratchControlBackAttack`, `EnemyTwinsControlEscape`, `sgEMRenderOtPacketBufferFix`, `sfOtPacketBufferFix` and `EventObjConstruct`. **All eight match by their own text today.** After a change to a shared header one can come loose, although its own text is untouched: `tools/xbox/filler.py <file> <function>` says how many names more would do. A `#define` counts nothing, an enumerator counts one (docs/xbox/open-functions.md, "Ties").

## The data
- **A file's variables with values are one block** in `.data`, in the order written, and the blocks stand in the order of the files. The judge compares each block with the program at its place: a `DATA` line for each variable that differs, and the line `data: ...` with the count.
- **Where a block stands** is known from links (matching code, or a table of ours, points at one of its variables) or, where nothing points at it, from `tools/xbox/blocks.tsv`. `tools/xbox/make_blocks.py` makes that list from the order of the files and says at its top how. After a change to variables: `tools/xbox/link/final.py`, then `make_blocks.py`, then the judge and `final.py` once more. **The list finds a block by its file's path, its section and its first variable.** Rename or move one of them, and the block has lost its place: run `make_blocks.py` again.
- **The three numbers of `sh4.h`** (0.49, 1.0, 1.4427) stand 423 times in the Xbox program, 555 times in the PC's. A file that has none says `#define NO_PC_FLOATS` above its first `#include`, with the reason. A file where another header's tables stand in front of them says `PC_FLOATS_LATER` there and `PC_FLOATS_HERE` at their place (`sh4.h` explains). Where several neighbors have only the numbers, which of them has a set cannot be told; the files say where that is a guess.
- **`NO_PC_FLOATS` and `ftoi()`:** in such a file `ftoi()` is a call, not the inline code. If a function you write there needs the inline `ftoi`, the file has the numbers after all: take the line out, and `make_blocks.py` shows which neighbor then has one set too many.
- **Pictures inside the program** (`tools/xbox/pictures.tsv`: the seven of the disc error screen, and twice the one that stands beside a saved game) are game data and never source. The source has their size and first letters. Those letters are compared. The judge leaves the other bytes out and says how many; the whole-file link carries them inside our block and counts them apart.
- **Variables without a value** stand behind the values: each file's `static` ones and those written `= 0` as one block, in the order of the files. Inside it those without `=` come first, by their names, then those with `= 0` as written (`tools/order.py` has the rule; it holds for this compiler too). Those of a C file that are neither `static` nor written with `=` stand behind all blocks, from 0xf99080 on, the last file's first. So a variable's place says how it was written. All of the game's stand right, as far as it can be seen: nothing in the program points at 61 of them, see "What no tool shows" (`docs/xbox/coverage.md`).
- **Lists the link writes** (`work/xbox/link`): `not-taken.tsv` (a place is known, the bytes differ), `data-open.tsv` (no place, with the reason), `carried-data.tsv` (every stretch of data that still comes from your program file), `read-names.tsv` (names whose place is read from the program because no piece of ours defines them), `blocks-open.txt` (runs of files that do not fill the game's bytes).

## Seeing what differs
| Tool | What it does |
|---|---|
| `tools/xbox/xcmp.py <xbox/src/file.c> [function ...] [-a]` | **our instructions beside the Xbox program's, for a file of this tree.** The place comes from the `// XBOX` line; `-a` prints the equal lines too |
| `tools/xbox/cmp.py <src/file.c> <function> [address]` | the same for a file of the PC's source, built with the PC's headers. **Not for files under `xbox/`:** they do not build with it, or against the wrong headers |
| `tools/xbox/treecmp.py <xbox/src/file.c> <function> [address]` | an older form of `xcmp.py`, for one function. It guesses where the program's function ends, and may show a part of the next one too: begin with `xcmp.py` |
| `tools/xbox/dis.py <address> [bytes]` | the Xbox program's instructions |
| `tools/xbox/ghidra.py` | reads the Xbox program with Ghidra and writes its functions out as text: Ghidra's C text of every function of the game's range (`work/xbox/ghidra/c/<address>.c`) and the list of functions with callers and callees (`work/xbox/ghidra/functions.tsv`). Names come from the map: `Name_guess` stands at a place nothing confirms, `Name_and_3_more` at a place four names share. The first run takes a minute or two, a later one half a minute; after `map.py` gave new places, run it with `--fresh` |
| `tools/xbox/map.py` | where each PC function is in the Xbox program (`work/xbox/map.tsv`), the Xbox functions no PC function claims (`work/xbox/xbox-only.tsv`), and what the Xbox calls where our build does not (`work/xbox/call-differences.tsv`). It reads the PC source, not this folder. It was made to find the places at the start; today the `// XBOX` lines say them |
| `tools/xbox/call_diff.py <log>` | which functions does the program call where ours does not, and the other way round? It counts over all functions that do not match yet, the most frequent first, so one wrong helper that stands in many of them shows at once. First `python3 -I tools/xbox/match.py > <log>`. With no function open both lists are empty |
| `tools/xbox/show.py <function or address>` | one function of the Xbox program: the map's line, Ghidra's C text, the program's instructions |
| `tools/xbox/starts.py` | where functions begin in the Xbox program |
| `tools/xbox/library_scan.py` (with `x86len.py`) | the functions of Microsoft's library code in the program: makes the list `libs/xbox/functions.tsv` again and says whether it is the same (`docs/xbox/library-code.md`) |
| `tools/xbox/unwritten.py` | after `link/final.py`: what covers the game's code, to the byte, and every stretch that nothing of ours covers |
| `tools/xbox/prove_own.py` | does `own.py` keep its promise? More than sixty changes in a copy of the tree; `--lot 100` draws a hundred more by lot |
| `tools/xbox/dropped.py` | which functions does the source name, and the compiler drops them all the same? The judge runs it over the whole tree; the first time that takes a minute and a half, later only what has changed is asked again |
| `tools/xbox/reached.py` | after `link/final.py`: who refers to a function in the Xbox program (`reached.py <name>`); without a name, the functions to which nothing that runs leads |
| `tools/xbox/link/whole.py` | after `link/final.py`: gives the linker all our files whole and says which names stay open, in which files the functions come out in another order than in the program (`tools/xbox/order.tsv`), and how many neighbors are as far apart as there; `-v` names the functions |
| `tools/xbox/link/free.py` | **a program with changes of any size:** the whole game linked anew ("Can it be changed?", above). `--test` tries the tool itself |
| `tools/xbox/link/library_part.py` | makes the list that `free.py` reads, `link/library-part.tsv`: what of the program is Microsoft's, and where that part leads into the game's. It needs the library source; without `--write` it only compares |
| `tools/xbox/xbe.py` | the program's header and sections |

### Trying forms by machine
All build with the judge's compiler and settings in a folder of their own (`build/search`), never in the judge's. `SH4_JOBS=2` in front says how many builds run at once (4 without it).
| Tool | What it does |
|---|---|
| `tools/xbox/mutate.py <file.c> <function>` | **the machine search**: every small rewording of the function, one at a time and then in sets, from the best on; `-1` only the single ones, as a table; `-k brackets` one kind; `-t form.c` from another wording. It takes the place of the PC's `mutate.py`, `brackets.py`, `float_order.py` and `vary.py` |
| `tools/xbox/mutate_all.py --all` or names | the same unattended over every function of the judge's log that differs, or the named ones |
| `tools/xbox/autofix.py <folder or file>` | for many functions at once that do not match, before the machine search: tries a few known rewrites on each (a vector helper called or written in place, `sgVectorClear`, `rand`, the screen's size, an aligned local, `itof`), guided by what the program's function calls. **It writes a rewrite into the source** if the function then matches and no other is lost; `--dry` only reports, `--survey` sorts the open functions by what they seem to need. It builds in `build/xbox/autofix`. It was used at the start of this tree and does not run today (`TOOL FAILED`), because the judge has changed since |
| `tools/xbox/blocks.py <file.c> <function> [locals]` | each local in a `{ }` block of its own, every combination: for functions of which only the stack places differ |
| `tools/xbox/variants.py <template> <file.c> <function>` | every combination of `{{a\|\|\|b}}` in a text of your own |
| `tools/xbox/filler.py <file.c> <function>` | is it a tie: does it hang on the count of names in front of the file? |
| `tools/xbox/places.py <file.c> <function> -s` | differences with stack places left out, and which of our places is which of the game's |
| `tools/xbox/compiler/make.py` | once, together with the PC's `python3 -I tools/compiler/make.py`: makes the reading copies of the compiler that the next ones use |
| `tools/xbox/compiler/named.py <file.c> <function>` | the same as places.py with the names of our variables |
| `tools/xbox/compiler/frame.py <file.c> <function>` | how the compiler laid out the stack frame, with the counts that decide it |
| `tools/xbox/compiler/operands.py <file.c> <function>` | how it sorted the two sides of `+`, `*` and the like |
| `tools/xbox/compiler/registers.py <file.c> <function> [-b]` | **which register it gave to what, and why:** every value with its priority, in the order they are served; `-b` each block with its instructions and what it gave to each priority |
| `tools/xbox/compiler/weights.py <file.c> <function> [-b]` | the same choice from another side: each value with its weight (a number keeps a register only above 0), its key and its mentions; `-b` each block with its source lines |
| `tools/xbox/compiler/stages.py <file.c> <function> [-o]` | **what it makes of the function step by step:** its own instructions in front of each of some 30 steps; shows in which step a load, a copy or an address comes or goes |
| `tools/xbox/compiler/order.py <file.c> <function>` | the order of the instructions: each stretch before, with its priorities, and what every step took |
| `tools/xbox/compiler/joins.py <file.c> <function>` | which equal ends of branches it joined, and the list of jumps at every label |
| `tools/xbox/compiler/exprs.py <file.c> <function>` | the numbers it gave to the expressions of the function, in the order in which it met them; `operands.py` shows the same numbers as `id` |
| `tools/xbox/pcbytes.py <file.c> <function>` | the same text with the PC's compiler 7.0 against the PC's program: a second witness |

They share `trial.py` (building and counting) and `cread.py` (reading C). The last six but pcbytes.py make their reading copies of the compiler by themselves, at the first use, in
`work/xbox/compiler`; `--text form.c` shows another wording of the function. Of the PC's other reading copies (`tools/compiler`) one is not carried over: inlining. The code of 7.1 is so near to 7.0's that a place is found by laying the two DLLs' instructions beside each other.

The PC tools still serve: `python3 -I tools/show.py <function>` shows the PS2 prototype's listing with the developers' names and lines.

### When a function resists
This way gave six of the hardest functions their text; `docs/xbox/open-functions.md` has them, and those for which the compiler had to be read or a header was the cause.
1. **Write it anew by the prototype's lines** (`python3 -I tools/ps2_lines.py <function>`, `tools/show.py` where the code is missing), and only then look at our text. Three of the six needed nothing else: `ret` set and `break` with one `return ret` (PlayableSubtitleMessageForceSetByTime), `default: return 1;` first and one `return 0` behind the `switch` (sfSoundDataLoadSetEndCheck), `if (!obj) return 0;` and the result in `ret` (GameObjGetPos). A place in the lines where nothing stands is room for something that leaves no code, a declaration for example.
2. **Look at the step in which ours goes another way** (`stages.py`, `registers.py`), not at the end. The cause mostly stands in another line than the difference.
3. **Ask the second witness** (`pcbytes.py`). For a function that both programs share, the right text gives the Xbox's bytes with 7.1 and the PC's with 7.0. For five of the six it does. The wording that the PC tree has can be a stand-in: sfAllocateList2Allocate goes through `pwl` there.

## Rules for a change
1. Change only files of the Xbox version (`xbox`, `tools/xbox`, `docs/xbox`). A shared header changes hundreds of functions: after a change to one, only the judge over the whole tree says what it did.
2. Run the judge on your files after each change, and on the whole tree before you hand anything on. No `LOST` line may come from your change.
3. Say only what the judge or the instructions show. A comment says what the code does; where a name is ours and not the developers', the comment says so.
4. A function the Xbox lacks is taken out of the tree with a comment that names it; a function only the Xbox has gets a name of ours, a `// XBOX 0x...` line and a comment that says what it does.
5. Nothing of Microsoft's Xbox kit goes into this project: no headers, libraries or symbol lists of it. What the game calls there is declared anew, from what the instructions show. The source of the library code that is inside the program does not go into `xbox/` either; its place is `libs/`.
6. A commit message says what was changed.

## How the Xbox program differs from the PC's
How the program is built. What differs in play stands in `docs/xbox/xbox-against-pc.md`. Each point was read from the program.
- **Order.** Game code runs from 0x11000 to 0x172250, files in the PC's order; inside a file, functions stand in the order the compiler wrote them. Microsoft's library code follows, and fills the sections D3D, D3DX, XGRPH, DSOUND, XMV, XPP. Among it stand four small functions of the game, 64 bytes from 0x17f100 to 0x17f15a: the start and end code of `sound_engine` and `player`.
- **No 16-byte alignment in most places.** The copy was made with every `__declspec(align(16))` taken out; where the Xbox does align, it is put back (`docs/xbox/alignment.md`).
- **Vector maths is called, not inlined.** The Xbox has a file of real vector functions (`sg_vector.c`, from 0x28420), where the PC's header puts them into the caller.
- **The random number is a Mersenne Twister** (0x277f0), as in the PS2 prototype; the PC's stretched `rand()` and its fault are absent.
- **The PS2 library's vector functions are called directly,** where the PC goes through pointers chosen for the processor.
- **No mouse and keyboard, no Direct3D wrappers of the PC's kind.** The functions of `src/pc` for window, input, films, saving and the resource cache have no place; Xbox functions of their own stand there instead (at the first count 422 beginnings, 86 KB, that no PC function claims; all are written now).
- **Folded functions.** The Xbox linker too made identical functions one: several names can share one address.

## What is known about writing a function for the Xbox
Apply these where the instructions show it, not blindly. Each was measured with the judge.
- **Vector maths.** The Xbox calls `sgVectorCopy`, `sgVector3Sub`, `sgVector3Add`, `sgVector3Scale`, `sgVector3Length` and the others as real functions (`sg_vector.c`). Where it calculates in the caller, use the `...Inline` twin in `xbox/include/sg_math.h`. Where it calls `sgVectorClear` or `sgVector3Copy` and the text writes the numbers out, write the call; and the other way round.
- **The dot product** `sgVector3Dot` is the function at 0x110c0; `sgVector3DotInline` calculates in place. `sgPlaneDistance` and `sgPlaneDistanceInline` likewise.
- **Clamp, maximum, minimum** are the processor's `maxss` and `minss` (`sgMathClampF`, `sgMathMaxF`, `sgMathMinF` in `sg_math.h`, written as assembly because neither plain C nor the compiler's own SSE functions gave the bytes). A maximum or minimum alone has both numbers in registers.
- **Dividing by a root** (`sgMathDivSqrtF`) is the processor's quick reciprocal root, `rsqrtss`, without the PC's test for 0; its copy stands at 0x56dd0.
- **The absolute value** `sgMathAbsF` is a plain inline function: the compiler calls its copy at 0x22360 where the Xbox does. Where the Xbox calculates in place and the compiler would call, `sgMathAbsFInline` is the same function but `static`: that one the compiler puts in.
- **The dot product of four numbers** `sgVectorDot` is a call of the function at `sgQuatDot`'s place (0x27f50). `ftoi4` is a float as sixteenths, by `cvtss2si`.
- **Int to float** where the Xbox stores a number, reads it back and runs `cvtsi2ss`: `itof(i)`, also where the text has no cast.
- **Random numbers** differ per caller: `sgMathRandI()` (0x27900, Mersenne Twister), `sgMathRandF`, or the C library's `rand()` (0x178d86).
- **The screen.** Only `draw_grid`, `sfCameraInit` and `CreateShadowFrameBuffer` call `sfSysEnvPixelAspect()`; elsewhere it is `SCR_PIXEL_ASPECT`. Where the PC source has a literal 512 or 448 the Xbox often calls `sfSysEnvDrawBufferWidth()` or `Height()`.
- **PC-only things are absent:** mouse and keyboard, the PC's Direct3D wrappers (`shaderSetPixel`, `d3dSetTexture` ...), the fields the PC source marks "PC only" in structures (`sgCamera`, `sgScreen`). Some functions call the shared empty function at 0x172250 where the PC has no call.
- **Alignment** is settled in `docs/xbox/alignment.md`: the Xbox aligns `sgBone`, `sfCldPart`, `sfCldObject`, the first scene list and a few locals; `sgVec4`, `sgMat4` and all other locals are not aligned.
- **Where a local lies in the stack frame** (read from C2.DLL 13.10.3077; `tools/xbox/compiler/frame.py` shows it for a function). Each local has a count of its mentions in the instructions. A frame of up to 128 bytes stands in the order of size, then count. A larger one is sorted by count for each byte of size. **A local whose address was handed on counts two more for every sine, cosine or root (inline assembly) that stands in its `{ }` block.** So the frame shows how far the developers' blocks reached: when only stack places differ, find blocks (`blocks.py`), do not turn declarations round; their order has no effect. It settled five functions of this tree at once.
- **Order of the two sides of `+` and `*`:** the rule of 7.0 holds in 7.1 (docs/how-to-do-a-file.md, "Floats"): each side has a key, the larger goes first. For a number read through an address that the compiler keeps, only the last two bits of a running number are left in the key. So one, two or three expressions more, anywhere in front, turn the order. A float in brackets, or an address or value put into a variable, is one. The same number decided a load that stands once or twice (PlayerAnotherWorldNormalObj) and, it seems, an instruction one step early or late (DrawLens).
- **Which of two equal ends of branches stays:** `if (a || b) fail;` against `if (a) fail; else if (b) fail;`, and a last line behind an `if` against the same line at the end of both branches (XmvPlayer::open, SoundStreams::applyVolume, RoomOutSideCarDraw_Siren, ev_forest0_fr09_025_exec).
  A store written in both halves of a test is not the same as one store of `x < 0.0f ? -x : x`: the first is moved to the end as a line of its own, and then the other copy
  of the rest stays (ev_building0_bd12_elv_exec; `joins.py` shows the lists).
- **An instruction a step early or late: count the hidden ones** (`order.py`). 7.1 orders instructions by 7.0's rule (docs/how-to-do-a-file.md, "Two instructions swapped"): each step
  takes one x87 instruction and one other. A float put into a variable of its own is an instruction that takes a step and leaves no bytes. In SoundPack::setPosition the program's
  division stood where exactly one more of them was needed: `float ticks = (float)passed;`.
- **Registers in turn** (`order.py` shows them; read off SoundPack::setVolume). A temporary that lives inside one block gets eax, ecx, edx in turn, and the turn goes on from
  block to block through the whole function; one that is not free is passed over. So the registers at one place tell how many temporaries the text in front has, mod 3, even where
  the instructions are gone because equal ends were joined: there the first branch had to have two more, a call of its own that the program holds only once.
  A comparison with memory (`cmp [x], reg`) gets its scratch register by another turn, which begins anew with eax at the end of every block and goes backwards.
- **A number keeps a register only if its weight is above 0** (`weights.py`): one for each store into memory with an offset, less one for each place where it is loaded. In
  ev_forest0_fr09_024_exec `= 1` written in each of three branches gave the 1 a register for the whole function; written once behind them, as the prototype's line numbers
  show, it has none, although the compiler copies the store into the three branches again.
- **A value read through a pointer to a parameter's bytes** (`u8 *reg = (u8 *)&alpha; fix = reg[4];`) is a value of its own beside the variable it is put into; `(u8)(alpha >> 32)` is not
  (gsSetAlpha: two registers for FIX, or one).
- **The numbers behind the order of two sides, exactly** (`operands.py`; 7.1): a variable counts 32 times its number, a temporary 64 times, cut to 16 bits; a value read at an address
  that the compiler keeps counts 0x4000 times (its number mod 4), plus 8. So a temporary goes in front or behind by turns of 1,024 numbers, and the bytes can show a narrow window: in
  DrawPartBlinn (model3_vu1.c) the running value of `all_data->elight[i]` must have a number from 0x800 to 0x810 (it has 0x80e). The state setters in `xbox_d3d.h` and `xbox_d3d_sg.h` decide that
  count, and with it the bytes of `DrawPartNoLight` and `DrawPartPhong` too; most other ways to write them miss one of the three. Leave them as they are, or build that file after a change.
- **Read the stack places before you try forms.** In GetRect the program reads the parameter where our text had the scaled size: the text was wrong, not its wording.
- **Registers** (read from C2.DLL 13.10.3077: the allocator at 0x107821a7, the counting at 0x10782473, the choice at 0x107833f2). **It is 7.0's, and the rule in docs/how-to-do-a-file.md, "Registers", holds word for word:** priority = the sum over the blocks of mentions x N x W, less N x W for each block the value only lives through; N is the number of different values the block mentions, W is 2 to the power of its loop depth; equal ones: the one numbered later first; the order eax ecx edx esi edi ebx ebp. So two registers exchanged is a question of one or a few points: `registers.py` shows both sums, and which block gave what. Two things more:
  - The first register that is free is not always taken: one that a neighbor would like costs a point, one that the value itself would like (a copy to or from it) saves one, and one that is the only one left to a neighbor costs 100 times its weight. `--raw` prints these points (`@W`, `@w`).
  - **A value that needs a register with a byte half (al, bl, cl, dl)** keeps ebx free: where three of the four are taken in one of its blocks, the other values may not have ebx. So the first of two loop variables can get ebp and the second ebx (PackedFileGetInfo).
- **A test whose two ways compile to the same code vanishes, itself included, but only after the registers are given.** `if (c) { A; return 1; } A; return 1;` leaves exactly the bytes of `A; return 1;`, with other registers: the test cuts its block in two, so N is smaller on both sides. So two registers that no wording turns can mean: the source had a test here, for instance two cases that differ on another machine (compiler 7.0 does not join so much and shows such a test).
- **A search loop ends its found block with the jump of `break`** when a flag is set there and the answer stands behind the loop: `index = ...; found = 1; break;`, then `if (!found) return 0;`. The compiler leads that jump past the test, so flag and test leave no code, but the block was short while the registers were given. The whole answer inside the loop makes one long block and other registers (PackedFileGetInfo, 9 bytes).
- **A pointer to a field, `p = &part->x`, stays in a register or vanishes** (0x10783d3c, and again when `part` gets its register). It vanishes into `[part + n]` when it is set once and every use is a read or write through it. It stays when it is set in more than one place that flow together, be it to the same address each time, or when it is used as a value. So a `lea` that ours lacks says: the pointer came out of an `if` with a value from each branch, as from a small inline function with a `return` in each (pcFileRoomPartGetBuffers).
- **A field read once or twice.** `obj->x` named twice is read once and copied. Named three times, the compiler keeps the field's address and reads the field at each use; the last pass turns the second read into a copy (`mov esi, ecx`) or drops it. So a register that lives longer than it should, or a copy behind the test, can be **one mention more that leaves no code: a local in the inner block that nothing uses** (ev_water0_peep_draw, GameObjGetPos; the prototype has the free line for it).
- **A fixed part of an address in a loop:** `*(p + s - 8)` with p a pointer and s fixed: 7.1 works out `s - 8` in front of the loop and adds p, and s becomes the base register. With the address as an unsigned number, `*(int *)((u32)p + s - 8)`, it leaves the sum whole (sfAllocateList2Allocate).
- **The six files of `sys/geometry/collision` have the optimizer switched off** by `#pragma optimize("", off)` behind their includes: every function keeps `push ebp; mov ebp, esp` and calls even the inline functions of headers. In such a caller the frame has room also for the locals of each inline function it calls: unexplained room in a frame is often that.
- **One name at two addresses** in the judge's lines means a structure has another layout on the Xbox than in our header. The judge blames the later function, whichever is wrong.
- **The compiler** inlines a function of the same file even when it is defined after its user, and writes a function behind those further down in its file that it calls. A helper written for the PC's compiler may need another form: try the expression written out.
- **Microsoft's library.** What the game calls there is declared in `xbox/include/xbox_d3d.h`, `xbox_d3d_sg.h`, `xbox_dsound.h` and `xbox_xapi.h`, only what the game uses. Names follow the public interface where a public source gives them (`tools/xbox/libnames.txt`; `docs/xbox/library-names.md`); a comment says where a name comes from.
- **A file's own settings** stand in a line `// FLAGS ...` with the reason; the judge adds them to its own.

## The other pages
| Page | What it says |
|---|---|
| `docs/xbox/xbox-against-pc.md` | what differs in play between the two versions, and what one version with the best of both could take from each |
| `docs/xbox/open-functions.md` | no function is open; the ones whose form was hardest to find, what speaks for it, and what stays unknown; the ties |
| `docs/xbox/forms-for-the-bytes.md` | which places are worded for the bytes, sorted: tricks, ordinary wording, stand-ins, unused memory, assembly |
| `docs/xbox/first-run.md` | the game in an emulator: what was run, what came out, and every step to do it again |
| `docs/xbox/whole-file.md` | how the whole file is put together, and where each byte comes from |
| `docs/xbox/complete-file.md` | the same with the library source, `tools/xbox/link/complete.py` |
| `libs/README.md` | the library source: what it is, where its text comes from, how it is checked (after `--library-source`) |
| `docs/xbox/coverage.md` | is every byte of the game's code accounted for, and is every function reached |
| `docs/xbox/behaviour-tests.md` | running the original and ours on the same inputs |
| `docs/xbox/program-facts.md` | what stands in the program file: imports, texts, brightness, echo, how it was built |
| `docs/xbox/data-files.md` | the disc's files against the PC's |
| `docs/xbox/alignment.md` | which variables stand on 16-byte lines |
| `docs/xbox/toolchain.md` | the compiler, its settings and the linker: how each is known |
| `docs/xbox/drawing.md` | Direct3D as the game uses it: the chip's commands and values, the last drawing step, soft shadows, the format of the shaders |
| `docs/xbox/sound.md` | the echo's settings, the speakers, the formats of songs, effects and films, Dolby Digital |
| `docs/xbox/library-names.md` | where the names of Microsoft's library functions come from |
| `docs/xbox/library-code.md` | how the list of the library functions was made and how sure it is, and how the settings of the libraries were found |
| `docs/xbox/native-port.md` | what a program for today's computers would have to replace; a trial of one: `port/README.md` |
