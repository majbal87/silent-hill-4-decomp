# Start here

One page for whoever opens this project for the first time and wants to do something with it. `README.md`, "Build it", says how to build it, `docs/proof.md` what is proven.
It holds two versions of the game. This page speaks of the PC version, in `src/` and `include/`; nearly all of it serves for the Xbox version too, which lies in `xbox/` with the same folders and files (739 files have the same path there). What is
different there: `xbox/README.md`.

## What this is
- The programs of Silent Hill 4: The Room (Konami, 2004) for the PC and for the Xbox, written back as C and C++. Compiled with the compilers Konami used, these sources give the games' bytes.
  **PC:** the whole file comes out equal with our own link tool, which tells Konami's linker which of several identical functions the game kept, and takes 0.9% of the file from your copy of the game: `docs/proof.md`.
  **Xbox:** the whole file comes out equal too; besides the game it holds Microsoft's library code and pictures, from your copy: `xbox/README.md`, "The proof".
- Microsoft's library code in both programs is decompiled as well. It is not in this repository but in the second one (below), as `libs/`. Only a build with the library source needs it: `README.md`, "Build it with the library source".
- It is the program only: how everything behaves. What the program itself holds as tables is here as source: what stands where in each scene, doors, damage, the cameras' areas, the parts and marks of the maps, sounds by number, 217 shaders. Models, pictures, sounds, films and texts are data files of the game. They are not here; you bring your own copy. Comments quote
  single lines of the game's English texts, to say which one is meant; what Eileen says on her way is there nearly whole (not the diary she reads in the forest).
- PC: 634 source files, about 217,000 lines (Xbox: 629 files, about 214,000); 32 of the PC's hold nothing but `#include` lines: a few numbers from a header are all the program has of them. Folders, file names and most names of functions are
  the developers' own. Not theirs: the comments, the names in `docs/our-names.tsv`, and the names of nearly all files in `src/pc/`, of the `..._lost` files and of some files of tables (`scene_obj_data_...`,
  `scene_door_...` and others; the same list has them). The list leaves out parameters and other local variables; `python3 -I tools/our_names.py` checks the rest (it needs the PS2 prototype: `docs/setting-up.md`).

## What you need from the second repository
**To build or check anything: `README.md`, "Build it".** For reading alone you need none of it. What the last line, `python3 -I tools/setup.py --fetch ...`, does:
- **It brings** what the tools need, and what the game needs to start, and is not ours, so it lies in a repository of its own, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed) (the tool reads its address from
  `tools/needed.txt`). It loads only what you ask for. With `--game`, for the PC version: Microsoft's compiler of 2002, the parts of Microsoft's libraries and headers that are used, a part of the compiler of 2003 for `package/`, and the files GOG
  laid beside the game; 403 files, 82 MB. With `--xbox`, for the Xbox version: the compilers of 2003 and 2002, whole; 2 files, 45 MB. All of it goes into `toolchain/`. (Many files come from GitHub in one archive of the whole second repository, about 76 MB; only what you asked for is kept.) Each file is used only if size
  and SHA-256 are right. Then the same command sets the project up and says what is still missing.
- **With `--library-source`** it also brings the source of Microsoft's library code, into `libs/`, and what a build with it needs besides (the C runtime's published source, headers of Windows, three public libraries): 3,196 files, 65 MB. Nothing else needs these.
- **From another copy of the second repository:** clone it with git and give its folder: `python3 -I tools/setup.py --fetch <that folder> ...`. The rest of the command stays as it is.
- **It does not bring** the game and its data, which are in neither repository: you need your own copy, GOG's version "1.0 GOG v7 (87116)" or the American Xbox disc. Nor wibo, which runs the compilers: the two lines before it in "Build it" bring that (Windows needs none).
- GOG's files go to `toolchain/gog/`. No tool reads them. They belong beside the game's program, or beside one that you built, when you start it; in a copy of the game from GOG they are there already.
- It serves `package/` too, where Konami's five small programs beside the game are written back. The same command copies them from your game to `work/package/`; then `python3 -I package/tools/check.py` builds and compares them.
- **If the second repository is gone:** the command says so. Take the compilers from the places in `docs/setting-up.md`, the libraries from the places in `docs/libraries.md`, GOG's files from your own copy of the game, and run the
  command without `--fetch`. What `package/` needs beyond that: `docs/libraries.md`, "For the small programs". For the game itself only a program with your own change in it needs the libraries; the three checks run without them.

## What do you want to do?

| You want to | Read | Then |
|---|---|---|
| **understand something** | `docs/reading-the-game.md`: from the start of the program to one room, and a table "Where is ...?" | open the file it names; its first comment says what it is for |
| **find a mistake of the original game** | `docs/faults.md`: more than 300, with what a player notices and how sure it is | search the source for `BUG (original)` |
| **change something and build it** | `docs/changing-the-game.md`; for the Xbox version `xbox/README.md`, "Can it be changed?" | `python3 -I tools/link/own.py`, for the Xbox version `python3 -I tools/xbox/link/free.py`: they say by name what differs from the original |
| **stay with the proven version** | `docs/style.md`, "The bytes" | after every change `python3 -I tools/match.py <file>`; before you share it the whole `match.py` and `python3 -I tools/link/final.py` |
| **work on the Xbox version** | `xbox/README.md` | `python3 -I tools/xbox/match.py <file>`, then the whole `tools/xbox/match.py` and `tools/xbox/link/final.py` |
| **read or change Microsoft's library code** | `libs/README.md` (Xbox), `libs/pc/README.md` (PC), after `--library-source` | `python3 -I libs/tools/judge.py`, `python3 -I libs/tools/judge_pc.py` |
| **load the game's rooms, models, textures, animations, sound** | [docs/file-formats.md](docs/file-formats.md): the kinds of data files, how each is laid out, and what is not known | the source file it names for the kind |
| **move the game to another system** | [docs/porting.md](docs/porting.md); in short "Moving it", below | [port/README.md](port/README.md): three trials to begin with; `python3 -I tools/porting_places.py` lists the places |

## How the game is put together
- `src/sh4/` is the game, `src/sglib/` its drawing and maths library, `src/pc/` what only the PC has: window, Direct3D, DirectSound, input, films, save file.
- **30 steps a second.** `WinMain` (`src/pc/main.c`) calls `MainStep` (`src/sh4/common/step.c`); in the game that leads to `GamePlay` (`src/sh4/game/gamemain/game.c`), whose lists `game_play_flow`,
  `game_demo_flow` and `game_pause_flow` name everything that runs in one frame, in order.
- **A stage is a world, a scene is one place in it.** What stands in a scene is a list in `src/sh4/game/objs/scene_obj_data_<stage>.c`.
- One unit of length is 5 mm (`METER()`), y points down, angles are radians (`RAD()`). 3LDK is room 302, Henry's flat.

## The characters
Whoever decides something by itself has a folder. Whoever only follows a script has none. The folders carry the developers' working names; `docs/who-is-who.md` lists each with the name players know.

| Who | Where |
|---|---|
| Henry | `src/sh4/game/player/`, his fighting in `player/battle/` |
| Eileen | `src/sh4/game/eileen/` |
| Walter; the ghosts of Cynthia, Jasper, Andrew and Richard | `src/sh4/game/enemy/`: `killer`; `pickgirl`, `flames`, `fat`, `scratch` |
| the ordinary ghosts; the hospital's patients | `multi`; `scratch` too |
| Twin Victims, Gumheads, dogs, Wall Men, wheelchairs, Buzzes, leeches, worms | `twins`, `jinmen`, `hyena`, `kabe`, `wheel`, `buzz`, `hil`, `mm` |
| people in scenes of the story | no folder: `src/sh4/game/gamemain/demo/` plays finished animations; `src/sh4/game/event/<stage>/` begins the scenes |

An enemy's line in a scene's list, for example `ENEMY(TWINS)`, is what connects everything: the kind gives the model (`en_modeldata.c`) and the code (`enemy/twins/`). What all enemies share stands beside
the folders in `en_*.c`: how much health each has in `enemy_parameter.c`, how it is hurt in `en_battle.c`, finding a way in `en_search.c`, seeing and hearing in `en_sense.c`. What a new kind needs is listed at the top of `include/enemy.h`.
How somebody looks is never code: `sfCharacterConstruct(character, model, texture)` puts a model file and a texture file together.

## Moving it
There is no finished port here. **Three trials on the way to one are in `port/`, with the scripts that build them: [port/README.md](port/README.md).** One compiles the PC version with a compiler of today, two make 64-bit programs for a Mac. **[docs/porting.md](docs/porting.md) is the page for the work itself:** every kind of place with counts, what must keep its size, what need not be ported, an order of work. `python3 -I tools/porting_places.py` lists the places; its part `doors` stays empty until `match.py` has run once. In short:
- **Direct3D 8 is the largest part, and it is not in one place.** 61 different calls (55 methods, one of which, Release, stands for four kinds of object, `Direct3DCreate8` and two functions of D3DX) stand at 226 places in `src/pc/` and at 524 in 21 files of `src/sglib/` and `src/sh4/`. The states too are set
  everywhere, only a third in `src/pc/gs_state.c`. Much is drawn without a pixel shader, by the old texture stages. The shaders are compiled tables in `src/pc/shaders/`, with their meaning in the comments.
- **Behind few doors:** sound in `src/pc/sound/` (`include/pc_sound.h`), input in `src/pc/input.cpp`, films in `src/pc/movie*.cpp`, saving in `src/pc/save_file.cpp`, the window and the clock in `src/pc/main.c`. Reading files is in
  `src/sh4/sys/sound/adx_file.c`.
- **It is a 32-bit program.** With 64-bit pointers a third of all structures get another size. That matters for a few only: five that lie in the game's files with a place for a pointer (`include/pc_preload.h`), and a few in the saved
  game (`docs/porting.md` lists them). The larger work are addresses kept as numbers, about 970 of them in tables of events and texts, and the lists of the scenes.
- **It is written for Microsoft C of 2002:** `__declspec(align(16))`, `__forceinline`, Structured Exception Handling twice in `src/pc/main.c`, inline assembly in 7 source files **and in `include/sh4.h` and `include/sg_math.h`** (`ftoi`,
  square root, sine and others), which nearly every file includes. The lists of the scenes (`include/scene_obj_data.h`) are marked so that clang keeps them; another compiler may leave them out without a word.
- **Time is counted in frames.** 30 a second is not a limit that can simply be lifted.
- To see whether a new version still behaves the same, single functions can be run today: `tools/tests/`. These four programs also run as 64-bit programs on a Mac, once the assembly in the two headers is replaced.

## What to leave alone unless you know why
- The line `// PC 0x...` above a function: the tools find the function by it. Nothing may stand between the two.
- `// TIE:`, `// PC-EDITED`, `// FLAGS`, `MATCH:`, `ORDER:` and `STAND-IN`: `include/sh4.h` and `docs/style.md` say what they mean. A line that looks odd there is odd for a reason.
- Names and order of static and global variables, and new declarations in headers: they can move things in memory. `#define`, comments and empty lines are free.

## What nobody knows
- What the four functions called ties hang on (`docs/open-functions.md`), and what stood in 53 places of memory that nothing uses, most of them a few bytes, the largest 8,476 (`docs/final-link.md`, "The rooms").
- Comments say what the code shows. No tool can prove them. If you find a wrong one, the code is right.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](COPYRIGHT.md#required-attribution).
