# Silent Hill 4: The Room, decompilation of the PC and Xbox versions

<p align="center"><img src="docs/banner.png" width="900" alt="Silent Hill 4: The Room, the chained door of room 302"></p>

This is a decompilation of Silent Hill 4: The Room (Konami, 2004). The programs of two versions are written back as C and C++, and compiled with the compilers of that time they give the original files again, byte for byte.

| | Made from | Source | What comes out |
|---|---|---|---|
| **PC** | the GOG release, version "1.0 GOG v7": `SILENT HILL 4.exe` | `src/`, `include/` | the program in all its 2,793,472 bytes. 87.2% come from this source, 11.7% from Microsoft's own library files, 0.9% are copied from your own copy of the game, 0.2% are written by the linker |
| **Xbox** | the American disc: `default.xbe` | `xbox/` | the program in all its 3,334,144 bytes. 67.8% come from this source; nearly all the rest is Microsoft's library code and pictures, copied from your own copy of the game |

**Microsoft's library code** inside both programs (the C runtime, Direct3D's helpers, sound, films) is decompiled too (all of it for the Xbox, nearly all for the PC: the numbers are [below](#build-it-with-the-library-source)), and kept apart: it lies in a second repository, and a build can take it from there in place of Microsoft's files or your copy's bytes: ["Build it with the library source"](#build-it-with-the-library-source).
What is proven and what is not, with all numbers: [docs/proof.md](docs/proof.md) for the PC version, [xbox/README.md](xbox/README.md#the-proof) for the Xbox version.

It is not a playable game: none of the game's files are in here, no sound, no film, and no picture but the one at the top of this page, which is Konami's ([COPYRIGHT.md](COPYRIGHT.md)).
Every person brings their own copy of the game.

This is a fan's work for study and preservation. It has nothing to do with Konami and is not supported by them.

## Build it
What you need:
- **Your own copy of the game,** of the version that you want to build; one is enough.
  - PC: from GOG, version "1.0 GOG v7 (87116)": the folder that holds `SILENT HILL 4.exe`. If you have only GOG's installer, on a Mac: `brew install innoextract`, then `innoextract --gog <the installer>`.
  - Xbox: the American disc, as a disc image, or its file `default.xbe`.
- **A Mac with Apple's chip**, with Python 3.9 or later, Apple's command line tools (`xcode-select --install`) and Rosetta (`softwareupdate --install-rosetta`). If `xcode-select -p` and `arch -x86_64 /usr/bin/true` answer without an error, both are there already.
  - Or **Windows 10**, with Python 3.12 or later and git: the commands for it stand together in [On Windows](#on-windows), below.
  - **Linux:** the two programs were built there; the step with the library source does not work there yet. What to change: [docs/setting-up.md](docs/setting-up.md).
- **Microsoft's old compilers and libraries.** They lie in a second repository, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed); the set-up command below (`tools/setup.py --fetch`) fetches from there what your version needs (PC: 403 files, 82 MB; Xbox: 2 files, 45 MB).
- **wibo** (not on Windows), a free program that runs those compilers without Windows; the `curl` line below fetches it from its own home, and the set-up checks it and gives it the right to run.

For both versions, on a Mac (Windows: [On Windows](#on-windows); Linux: [docs/setting-up.md](docs/setting-up.md)):
```
git clone https://github.com/majbal87/silent-hill-4-decomp
cd silent-hill-4-decomp
mkdir -p toolchain/wibo
curl -fL -o toolchain/wibo/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-macos
```
The set-up command (`tools/setup.py --fetch`, just below) downloads from the second repository by itself. If the tool cannot download it though git can reach GitHub, or you want a copy of your own, clone the second repository beside this one first (a clone is the whole of it, about 260 MB on the disk):
```
git clone https://github.com/majbal87/silent-hill-4-needed ../silent-hill-4-needed
```
and write `--fetch ../silent-hill-4-needed` wherever a command on this page says `--fetch`.

Then, for the **PC version**:
```
python3 -I tools/setup.py --fetch --check --game "<the folder with SILENT HILL 4.exe>"
```
or for the **Xbox version**:
```
python3 -I tools/setup.py --fetch --check --xbox "<the disc image, or default.xbe>"
```
This command sets the project up, builds everything and compares it with your game; the first time that takes some minutes, and for most of them nothing moves on the screen: that is normal. It copies the game's program into the project (`work/sh4.exe`, `original/xbox-us/default.xbe`), and for the PC version the five small programs that lie beside it (`work/package/`); git ignores them there. It says so if yours is another version of the game. If you have both games, run both commands one after the other in the same folder. **It worked if it ends with exit status 0 and its last line begins**

- PC: `IT WORKED: work/link/final.exe is the game's file in all 2,793,472 bytes`. One step in between, `konami.py`, says `exit 1`: that is a measurement, not a failure.
- Xbox: `IT WORKED: work/xbox/link/default.xbe is the Xbox game's file in all 3,334,144 bytes`.

Only the exit status and that last line decide. On the way the checks print counts for people who work on the code (`... with place not known`, `ties`, `keeps the same copy in 107, another in 110`, and for `konami.py` low percentages such as `34.8% equal`): none of them is a fault. A fault has a line that begins with its word in capitals: `DIFFERENT`, `MISSING`, `LOST`, `FAILED`, `BUT`. `tools/hand-edits.tsv is taken on trust: 28 places` is no fault either: in 28 places the finished PC program was changed by hand after it was built, mostly the list of screen sizes, and new code was written into 4 stretches of spare bytes, so no source gives those bytes and they come from that table ([docs/hand-edits.md](docs/hand-edits.md)).
Lines that begin `not here` name things for reading the code, for the small programs or for the build with the library source; the checks do not need them.

The program then lies in the place that this line names. It is the same file as the game's program, and it runs: the PC version was tried on a Mac in CrossOver, the Xbox version on a Mac in an emulator. The full output of the checks lies in `work/check/`.

Setting up without the second repository, other systems, and what the reading tools need: [docs/setting-up.md](docs/setting-up.md).

## Build it with the library source
This is a second step and optional: nothing above needs it. Do "Build it" first. On Windows one command more comes before the build ([On Windows](#on-windows)); on Linux this step does not work yet ([docs/setting-up.md](docs/setting-up.md)). Then fetch the source of Microsoft's library code, which goes to `libs/`, and what a build with it needs besides (its list has 3,600 files; those that "Build it" fetched are not fetched again, which leaves about 3,200, 65 MB):
```
python3 -I tools/setup.py --fetch --library-source
```
From a clone of the second repository: `python3 -I tools/setup.py --fetch ../silent-hill-4-needed --library-source`. Then build the program from the game's source and the libraries' source together, for the version that you have set up (if you set up both, the library source is fetched once and serves both):
```
python3 -I tools/link/complete.py          # PC: makes work/pc-libs/complete/final.exe
python3 -I tools/xbox/link/complete.py     # Xbox: makes work/xbox/link/complete.xbe
```
It worked if the command ends with exit status 0. Each prints a line that begins `EQUAL in every byte.`, and its last line begins `So 2,747,918 of the 2,793,472 bytes come from source` (PC) or `YES: 2,855,158 of the 3,334,144 bytes come from source` (Xbox).

Words in their output: *your copy of the game* is the program that the set-up copied; *the judge* is the tool that compares every library function with the game's bytes (`libs/tools/judge.py`, `judge_pc.py`); *the last accepted run* is the count written down in `tools/link/accepted.tsv` and `tools/xbox/link/accepted.tsv`, so that a later run cannot quietly take fewer bytes from source; *the kit's source* is the C runtime's source that Microsoft published with its compiler; *SDK source*, which the line below the table calls *the DirectX kit's source*, is the source of the DirectShow base classes and of three sample files that Microsoft published with its DirectX 8.1 kit, and its bytes count as source; *by rule*, in the Xbox tool's table, are bytes that the tool works out by itself, such as the fields of the file's header and the table of kernel functions. Lines that begin `NOTE` are remarks, and so is `EQUAL BUT`, the judge's word for bytes that are right with something to say about them. `INLINE`, `LEFT OUT` and `FROM GAME` say what kind a library piece is that is not in the program: `INLINE` is a copy of an inline function that nothing calls, so the linker drops it; `LEFT OUT` is a piece of a public library's source that the linker left out; `FROM GAME` is a copy of a function that also stands in the game's part of the program, of which the linker keeps one. A fault has a line that begins `BUT` or `DIFFERENT`, and the exit status is then 1. The PC tool also links a second program by names alone, which is not equal to the game's and is not meant to be: the proof is the first. The Xbox tool's lines `left to itself ...` measure the same thing, how the linker lays the pieces when nothing tells it where; their low counts are no fault. In the PC tool's table the column `the game` is the game's source and `the file` is your copy of the game.

In the runs of Dec 27, 2026 both files came out equal in every byte:
- **Xbox:** 85.63% of the file came from source. Of the rest, four fifths are pictures, which are never source, and nearly all else is filling between the pieces. All 1,820 library functions match.
- **PC:** 98.37% came from source. 1,067 of 1,142 library functions match. 167 of these are not decompiled: they are Microsoft's own published source of the C runtime, compiled. The other 75 are all in eight files of D3DX that Microsoft built with Intel's compilers, whose bytes the compiler here cannot give. They are written too, but tested by what they do and not proven by their bytes (`libs/pc-by-behaviour/README.md`); in this build their bytes come from Microsoft's library file.

The functions are counted by `python3 -I libs/tools/judge.py -q` (Xbox) and `python3 -I libs/tools/judge_pc.py -q` (PC), in the line `total`. Their lines `WARNING`, `NOTE` and `EQUAL BUT`, and `1 in the list but not written`, are remarks for work on the libraries. The same line `total` also counts pieces of data: the 287 of the PC that do not match (4,416 bytes) are all in the row `D3DX8`, the library of those eight files. The 1799 places and 1918 times that the Xbox `complete.py` prints are another count.

What this source is, where its text comes from, and how it is checked: `libs/README.md` and `libs/pc/README.md`, which come with it.

## On Windows
Windows 10 with Python 3.12 or later and git; no wibo, no Rosetta, none of Apple's tools. The commands are those above with three differences: the two lines for wibo are left out, `python3` is called `python` (also where a tool's own message says `python3`), and one command more, the one with `--llvm`, comes before the build with the library source. In the Command Prompt:
```
git clone https://github.com/majbal87/silent-hill-4-decomp
cd silent-hill-4-decomp
```
Then, for the PC version:
```
python -I tools/setup.py --fetch --check --game "<the folder with SILENT HILL 4.exe>"
```
or for the Xbox version:
```
python -I tools/setup.py --fetch --check --xbox "<the disc image, or default.xbe>"
```
Each ends as "Build it" says. Then, if you want it, the build with the library source; of the last two lines the first is for the PC version and the second for the Xbox version:
```
python -I tools/setup.py --fetch --library-source
python -I tools/windows.py --llvm
python -I tools/link/complete.py
python -I tools/xbox/link/complete.py
```
The line with `--llvm` is the one that only Windows needs, once: it loads `llvm-objdump.exe`, a free program that reads instructions (50 MB). The two builds end as "Build it with the library source" says. More, and what was tried: [docs/setting-up.md](docs/setting-up.md).

## Where things are
**To read, change or port the code, begin with [START-HERE.md](START-HERE.md):** one page that says what is where, and what to read for what you want to do.
- `src/`, in the developers' own folders: `sglib` (drawing and maths), `sh4` (the game), `pc` (what only the PC has; names and borders of these files are ours).
  `include/`: the headers. `names/`: names of addresses that no source line carries, with the reason for each.
- `xbox/`: the Xbox version, with the same folders and files; `xbox/README.md` is its page, `tools/xbox/` its tools.
- `port/`: three trials on newer systems, no finished port: [port/README.md](port/README.md).
- `package/`: Konami's five small programs beside the PC game (settings of the keys, test of the computer and others), written back as C++ and proven in the same way: [package/README.md](package/README.md).
- `docs/file-map.md`: which stretch of the PC program came from which file. `docs/tools.md`: every tool in one line.
- To work on a function: `docs/how-to-do-a-file.md`. On a level's events: `docs/how-to-do-events.md`. On the link: `docs/final-link.md`,
  `docs/how-to-make-a-file-ready.md`.
- The mistakes of the original game that were found on the way: `docs/faults.md`. Each row says how it is known; nearly all were read twice in the code. How comments and names are written here: `docs/style.md`.
- Not in git: `original/` (never change anything in it), `toolchain/`, `libs/` (from the second repository), and `work/` and `build/`, which the tools make.
- `tools/compiler/` makes altered copies of the compiler that print why it decides as it does; they are for reading only and never prove a match.

## The three checks
These are the PC version's; the Xbox version has two: [xbox/README.md](xbox/README.md#set-it-up). The build command above has already run them. Run them one by one after you have changed something, in this order; the link tools work on a copy of the sources of their own.

| Command | What it does | What to look at |
|---|---|---|
| `python3 -I tools/match.py` | builds `src/` with Konami's compiler and compares every function; a few minutes | the last lines: how many match, and which do not |
| `python3 -I tools/link/final.py` | makes the whole program and compares it, tables too; some minutes the first time | "EQUAL" with no line BUT behind it, the share that is **built**, and `names: nobody defines 0, defined twice 0` |
| `python3 -I tools/link/konami.py` | links everything the way Konami did and says how far the result agrees by itself | how much agrees. **It ends with exit status 1 today, which is expected:** its figure is a measure and not the proof. Without the original libraries a stand-in takes their place, and the linker's choice between identical functions means nothing |

All three in one command: `python3 -I tools/setup.py --check` (if you have set up both versions, it checks both).

**Change a source, then run both `match.py` and `final.py`**: neither sees everything. What each sees, and what exit status 0 means: [docs/proof.md](docs/proof.md#what-each-check-sees).

**To change something in the game** these checks do not help: they put the game's bytes back. `python3 -I tools/link/own.py` builds a program with your change in it; it needs the
original libraries, which `--fetch` brings: [docs/changing-the-game.md](docs/changing-the-game.md).
In that program nothing stands at a fixed address any more, so its pieces may move; the few places that still lean on an order or an address
are listed there under ["What can break"](docs/changing-the-game.md#what-can-break). The Xbox version has such a tool too, `tools/xbox/link/free.py`: [xbox/README.md](xbox/README.md#can-it-be-changed).

## Rights
The code in `src/`, `include/`, `xbox/`, `names/` and `package/konami/` was worked out from Konami's programs and from the debug data of Konami's PS2 prototype, and follows them closely. There is no permission from
Konami, and nobody here can give you rights to it; parts go back to Sony, CRI, Microsoft and Colin Plumb. What is Majbal87's own (tools, pages, comments, own names) is under the GNU General Public License,
version 3. A program built from this holds Konami's and Microsoft's work: do not pass it on. What lies in the second repository is Microsoft's, GOG's and that of the makers of three public libraries, or, in `libs/`, was worked out from Microsoft's library code; nobody here can give you rights to it either.
Who holds what, file by file, and what is asked of a fork: [COPYRIGHT.md](COPYRIGHT.md).
