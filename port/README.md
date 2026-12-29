# Trials toward a version for today's computers

**These are three trials and no finished port.** Each shows how far the game's own code comes in a new place, and what is still missing there. They are here so that whoever makes a port does not start from nothing. The exact build, which gives the game's file again in every byte, is another thing ([README.md](../README.md)): it needs nothing from this folder, and no trial changes a file of it. They read `src/`, `include/` and `xbox/`, and write into `work/port/` only.

| | [modern-compiler](modern-compiler) | [pc-on-mac](pc-on-mac) | [xbox-on-mac](xbox-on-mac) |
|---|---|---|---|
| **What it is** | the PC version, compiled with clang of today, for 32-bit Windows | the PC version as a 64-bit program for Apple's chip | the Xbox version as a 64-bit program for Apple's chip |
| **Changes in the source** | none | 1,562 places in 130 files, made by a script in a copy | 1,510 places in 110 files, the same way |
| **Files compiled** | 634 of 634 | 622 of 634; the other 12 are Windows' side in `src/pc` | 629 of 629 |
| **Picture** | the game's own, through Direct3D 8 | none | single frames, written as files; makeshift |
| **Sound, films** | the game's own | none | none |
| **Keys, gamepad** | the game's own | none: the program pushes the left stick itself, always the same way | the same |
| **Saved games** | the game's own | none | none |
| **How far it came** | built and linked; **not started yet** (below) | a new game was begun in each of the 353 scenes of the game's lists: 348 ran 1,500 frames, and Henry walked in 252 | the same numbers |

All of this is from Dec 29, 2026, on one Mac with Apple's chip and Apple clang 21. No other computer was tried.

## Build them
In the project's folder, on a Mac with Apple's command line tools (`xcode-select --install`).

**modern-compiler** needs the set-up of the PC version first ([README.md, "Build it"](../README.md#build-it)): the headers, the linker and the libraries of 2002 come from there, nothing more has to be loaded. It takes less than half a minute:
```
python3 -I port/modern-compiler/build.py
```
**pc-on-mac** needs no set-up, only your folder of the GOG version, the one with `SILENT HILL 4.exe`. Ten seconds for the build, about as long for all scenes:
```
python3 -I port/pc-on-mac/build.py --run "<the game's folder>"
python3 -I port/pc-on-mac/build.py --run "<the game's folder>" --all
```
**xbox-on-mac** needs the files of the American disc in a folder. The first line takes them out of a disc image (3.2 GB):
```
python3 -I tools/xbox/xdvdfs.py extract "<the disc image>" work/disc
python3 -I port/xbox-on-mac/build.py --run work/disc
python3 -I port/xbox-on-mac/build.py --run work/disc --all
```
It worked if the exit status is 0. Only `--all` ends with 1, because five scenes stop today. Without `--run` a program is only built. The first lines of each `build.py` say the rest.

## What is known, and what is not
**modern-compiler.** The program is `work/port/modern-compiler/sh4-modern.exe`. To start it on Windows, do as with a program of your own ([docs/changing-the-game.md](../docs/changing-the-game.md#how), step 5): put it into a copy of the game's folder, beside `SILENT HILL 4.exe`. If it says "The game is not properly installed", that step names the three values for the registry. The program holds Konami's and Microsoft's work: do not pass it on.
- **Checked:** all names are found, the two constructors of the game stand in the list that the C runtime runs before the start, and wibo loads the file with its 144 imports. Not checked: the game in this program. On Dec 26, 2026 a program made with clang from the source of that day, but linked with other tools, was played for some minutes: opening film, menus, room 302, the subway, one game saved (a small addition of ours began the saving, not the notebook in the flat) and loaded.
- **On Windows** clang and its linker lld, which come with LLVM or Visual Studio, would be the natural tools, and newer libraries in the place of those of 2002. Not tried. Nor was this script tried on Windows or Linux.
- **What clang wanted** stands in the script: one word in each of two headers of Microsoft's, three files of the DirectShow base classes left out, the newer name of the handler of C++ exceptions, more room on the stack for saving, and two marks that the old linker and the old C runtime expect, one in the compiled files and one in the program. The source needed nothing more: the few lines for clang are in it already.

**pc-on-mac and xbox-on-mac.** The game runs without a window and as fast as it can; the program says where Henry stands and where it stopped. Two runs of one program give the same places in all 353 scenes, so a run before a change can be compared with one after it.
- **The five scenes that stop** are the same in both. Forest 24 (in both halves of the game) and scene 22 of the apartments' past have no files in the game's own lists, so they are no real scenes. Why the other two stop was not found out: in scene 21 of the apartments the map of the walls is missing, and in scene 15 of the building world, second half, the picture of a spark.
- **The picture of the Xbox version** is calculated on the processor from the game's own shaders, models and textures. Fog, shadows, the second texture and the two pixel shaders are left out. `SH4_PICTURES=600 SH4_PICTURES_TO="$PWD/work" work/port/xbox-on-mac/sh4-xbox-on-mac work/disc 700 2 3 0` writes frame 600 of the subway (stage 2, scene 3) as a `.ppm` file.
- **Nobody compared their play with the original's** since the scripts were written anew. An older form of the Xbox trial was compared on Dec 26, 2026 with the original in an emulator, in a walk and a fight of half a minute each: Henry was never a whole step apart, and the dog bit in the same frames. A run without a crash is no proof that all is right.
- **A makeshift:** the game keeps addresses in 32-bit words, also inside its files. Here all memory lies in one window of 4 GB, so that the other half of an address is always the same ([shared/port64.h](shared/port64.h)). That works on a Mac with Apple's chip and nowhere else as it is.

## Which one to begin with
- **For Windows, or Linux with 32 bits: modern-compiler.** All of the game's code is in the program, which nobody has started yet (above); changes of any size go in, and none of the 64-bit work is needed.
- **For a Mac, or any 64-bit system: pc-on-mac.** What a port has to write is listed in two files: [pc-on-mac/include/d3d8.h](pc-on-mac/include/d3d8.h) (the picture: 32 calls; three more, which make textures and buffers, stand in [pc-on-mac/picture.c](pc-on-mac/picture.c)) and [pc-on-mac/doors.c](pc-on-mac/doors.c) (keys, sound, films, saved games). The calls that begin, end and show a frame have to come back into the main loop: [pc-on-mac/start.c](pc-on-mac/start.c) names them. It draws through Direct3D 8, which is public and well known.
- **xbox-on-mac** is the second witness: where the PC version does something odd, look what the Xbox version does. The two are two versions of the game: in 249 of the 353 scenes Henry ends at another place in the one than in the other. Whether the originals differ there too was not looked at. It shows how its shaders and textures are read, too.

The kinds of places that change, with counts, and an order of work: [docs/porting.md](../docs/porting.md). What the Xbox version asks of the console: [docs/xbox/native-port.md](../docs/xbox/native-port.md).

## The files
- `modern-compiler/`: `build.py`; `resources.py` takes icon, mouse pointer and error texts out of your copy of the game.
- `shared/`: what both 64-bit trials use. `port64.py` has the changes that both versions need, each with its reason; if a text of the source is gone or stands there more often than expected, it stops and says where. `trial.py` builds and counts, `start.c` begins a scene and reports, `system.c` answers for files, memory and clock.
- `pc-on-mac/`, `xbox-on-mac/`: `changes.py` has the changes of the one version; the C files answer for Windows or the console. The headers in `include/` are written for these trials from the calls that the game makes; none is Microsoft's.
