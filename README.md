# Silent Hill 4: The Room, decompilation of the PC version

<p align="center"><img src="docs/banner.png" width="900" alt="Silent Hill 4: The Room, decompilation of the PC version"></p>

This is a decompilation of Silent Hill 4: The Room (PC, Konami, 2004), made from the GOG release, version "1.0 GOG v7". The game's program, `SILENT HILL 4.exe`, is written back as C and C++.
Compiled with the compiler Konami used, Microsoft's of 2002, and put together by our own link tool around Microsoft's linker, these sources give that program again in every byte; 0.9% of the file is copied
from your own copy of the game (13.5% if you build without Microsoft's libraries). What is proven and what is not, with all numbers: [docs/proof.md](docs/proof.md).

It is not a playable game: none of the game's files are in here, no sound, no film, and no picture but the one at the top of this page, which is Konami's ([COPYRIGHT.md](COPYRIGHT.md)).
Every person brings their own copy of the game.

This is a fan's work for study and preservation. It has nothing to do with Konami and is not supported by them.

## Build it
What you need:
- **Your own copy of the game from GOG**, version "1.0 GOG v7 (87116)": the folder that holds `SILENT HILL 4.exe` (the last command below says so if yours is another version). If you have only GOG's installer: `brew install innoextract`, then `innoextract --gog <the installer>`.
- **A Mac with Apple's chip**, with Python 3.9 or later, Apple's command line tools (`xcode-select --install`) and Rosetta (`softwareupdate --install-rosetta`). Other systems: [docs/setting-up.md](docs/setting-up.md).
- **Microsoft's old compilers and libraries.** They lie in a second repository, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed); the last command below fetches them from there (403 files, 82 MB).
- **wibo**, a free program that runs that compiler without Windows; the fourth line below fetches it from its own home.

```
git clone https://github.com/majbal87/silent-hill-4-decomp
cd silent-hill-4-decomp
mkdir -p toolchain/wibo
curl -fL -o toolchain/wibo/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-macos
python3 -I tools/setup.py --fetch --check --game "<the folder with SILENT HILL 4.exe>"
```
The last command sets the project up, builds everything and compares it with your game. **It worked if it ends with exit status 0 and its last line begins
`IT WORKED: work/link/final.exe is the game's file in all 2,793,472 bytes`.** One step in between, `konami.py`, says `exit 1`: that is a measurement, not a failure. The full output lies in `work/check/`.

The program then lies in `work/link/final.exe`. It is the same file as the game's program, and it runs where the game runs: in the game's folder, on Windows.

Setting up without the second repository, other systems, and what the reading tools need: [docs/setting-up.md](docs/setting-up.md).

## Where things are
**To read, change or port the code, begin with [START-HERE.md](START-HERE.md):** one page that says what is where, and what to read for what you want to do.
- `src/`, in the developers' own folders: `sglib` (drawing and maths), `sh4` (the game), `pc` (what only the PC has; names and borders of these files are ours).
  `include/`: the headers. `names/`: names of addresses that no source line carries, with the reason for each.
- `package/`: Konami's five small programs beside the game (settings of the keys, test of the computer and others), written back as C++ and proven in the same way: [package/README.md](package/README.md).
- `docs/file-map.md`: which stretch of the program came from which file. `docs/tools.md`: every tool in one line.
- To work on a function: `docs/how-to-do-a-file.md`. On a level's events: `docs/how-to-do-events.md`. On the link: `docs/final-link.md`,
  `docs/how-to-make-a-file-ready.md`.
- The mistakes of the original game that were found on the way: `docs/faults.md`. Each row says how it is known; nearly all were read twice in the code. How comments and names are written here: `docs/style.md`.
- Not in git: `original/` (never change anything in it), `toolchain/`, and `work/` and `build/`, which the tools make.
- `tools/compiler/` makes altered copies of the compiler that print why it decides as it does; they are for reading only and never prove a match.

## The three checks
The build command above has already run these three. Run them one by one after you have changed something, in this order; the link tools work on a copy of the sources of their own.

| Command | What it does | What to look at |
|---|---|---|
| `python3 -I tools/match.py` | builds `src/` with Konami's compiler and compares every function; a few minutes | the last lines: how many match, and which do not |
| `python3 -I tools/link/final.py` | makes the whole program and compares it, tables too; some minutes the first time | "EQUAL" with no line BUT behind it, the share that is **built**, and `names: nobody defines 0, defined twice 0` |
| `python3 -I tools/link/konami.py` | links everything the way Konami did and says how far the result agrees by itself | how much agrees. **It ends with exit status 1 today, which is expected:** its figure is a measure and not the proof. Without the original libraries a stand-in takes their place, and the linker's choice between identical functions means nothing |

All three in one command: `python3 -I tools/setup.py --check`.

**Change a source, then run both `match.py` and `final.py`**: neither sees everything. What each sees, and what exit status 0 means: [docs/proof.md](docs/proof.md#what-each-check-sees).

**To change something in the game** these checks do not help: they put the game's bytes back. `python3 -I tools/link/own.py` builds a program with your change in it; it needs the
original libraries, which `--fetch` brings: [docs/changing-the-game.md](docs/changing-the-game.md).

## Rights
The code in `src/`, `include/`, `names/` and `package/konami/` was worked out from Konami's programs and from the debug data of Konami's PS2 prototype, and follows them closely. There is no permission from
Konami, and nobody here can give you rights to it; parts go back to Sony, CRI, Microsoft and Colin Plumb. What is Majbal87's own (tools, pages, comments, own names) is under the GNU General Public License,
version 3. A program built from this holds Konami's and Microsoft's work: do not pass it on. The files in the second repository are Microsoft's and GOG's; nobody here can give you rights to them either.
Who holds what, file by file, and what is asked of a fork: [COPYRIGHT.md](COPYRIGHT.md).
