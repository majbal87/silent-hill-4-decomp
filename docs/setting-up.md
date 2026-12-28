# Setting up

What the checks need and this repository does not hold, piece by piece. The quick way is in [README.md](../README.md#build-it), "Build it"; this page is for whoever wants to do it without the second repository, on another
system, or wants the reading tools as well. All of it was done and tested on a Mac with Apple's chip; the builds of README.md also on Windows 10, and on Linux in part.

**Windows:** the commands of README.md run on Windows itself, without wibo and without a Linux inside it, because the compilers are Windows programs. `tools/windows.py` gives the tools the few other things that they know from a Mac; its first lines say which.
1. Install Python 3.12 or later (python.org) and git. Leave out the lines of README.md that fetch wibo; write `python` where a page or a tool's message says `python3`.
2. Use the same commands, for example `python -I tools/setup.py --fetch --check --game "C:\...\the game's folder"`. They stand together in [README.md, "On Windows"](../README.md#on-windows).
3. Before the build with the library source, once: `python -I tools/windows.py --llvm`. It loads `llvm-objdump.exe`, a part of LLVM that reads instructions (50 MB, from the Rust project's server).
4. A tool that README.md does not name is started through that file: `python -I tools/windows.py tools/order.py ...`.

Tried on Dec 28, 2026 on one computer, Windows 10 with Python 3.13, the project on drive C: the four builds of README.md ended as that page says, and the four files were equal to the games' in every byte. Not tried: Windows 11, a folder on another drive or with a space in its name, `own.py`, the small programs of `package/`, and the tools for reading.
While a program is linked, a folder `\tmp` stands on the drive; it goes away at the end.

**Linux:** tried once, in Ubuntu inside Windows, with `wibo-x86_64` of the same release of wibo. The PC command of README.md ended as that page says. The Xbox program came out equal to the game's in every byte too (`tools/xbox/link/final.py` passed), but the check of its functions over the whole tree (`tools/xbox/match.py`) ran longer than the ten minutes it was given, twice, and its end was not seen; with the files named one by one, every function matched. The build with the library source and the tools that show instructions do not work there yet: they call Apple's `xcrun llvm-objdump`. You need rsync, and the commands are those of README.md with two changes: in the `curl` line write `wibo-x86_64` in the place of `wibo-macos`, and before the first of them run `python3 -I tools/setup.py --other-wibo` once (it allows that wibo; it ends with exit status 1 then, because the rest is not there yet). In Ubuntu inside Windows the project must not lie on the Windows drive (`/mnt/c`): everything is many times slower there.

**The short way:** `python3 -I tools/setup.py --fetch` loads the compilers and the original libraries from the second repository, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed): [START-HERE.md](../START-HERE.md#what-you-need-from-the-second-repository). The game's
program and wibo you bring as the table says.

**What the command takes** (`python3 -I tools/setup.py --help` has all of it):

| Option | What it does |
|---|---|
| `--game "<folder>"` | the PC version: the folder that holds `SILENT HILL 4.exe` |
| `--xbox "<disc image, folder or file>"` | the Xbox version: the image of the American disc, its `default.xbe`, or the folder that holds that file. Out of an image only this one file is taken |
| `--fetch` | first loads what the version needs from the second repository |
| `--fetch <folder or address>` | the same, from another place: a clone of the second repository on this computer (`../silent-hill-4-needed`), or a web address written as in `tools/needed.txt` |
| `--fetch --library-source` | loads the source of Microsoft's library code too: README.md, "Build it with the library source" |
| `--check` | then builds and compares |

`--game` and `--xbox` may stand in one command. With neither, the command takes what is set up already, and the PC version if nothing is.

**If your network does not let the tool load from GitHub,** or you want another copy of the second repository (a fork, or a private one): clone it with git, beside this project, and name the folder. No file has to be changed:
```
git clone https://github.com/majbal87/silent-hill-4-needed ../silent-hill-4-needed
python3 -I tools/setup.py --fetch ../silent-hill-4-needed --check --game "<the folder with SILENT HILL 4.exe>"
```
The checksums of its three lists stand in `tools/needed.txt`, wherever the files come from. So the two repositories must be of the same day: if the tool says that a list "is not the one tools/needed.txt names", bring both up to date.

The rest of this page is the way by hand.

| What | Where it goes | Where it comes from | SHA-256 |
|---|---|---|---|
| The game's program, 2,793,472 bytes, from the GOG version "1.0 GOG v7 (87116)" | anywhere; the set-up copies it | your own GOG installer, unpacked with `innoextract --gog` (`brew install innoextract`) | `1f846769ebc68f953bbe29936f9475b6f9facdef19abdeb404cf71c358f26833` |
| Microsoft C 13.00.9466 with its linker 7.0 and headers (Visual Studio .NET 2002), 11,686,116 bytes | `toolchain/downloads/msvc7.0.tar.gz` | github.com/roblabla/MSVC-7.0-Portable, release "release" | `9b995af7ff4b31f7d8cc91194f54e21a0a07ff6be360a94e9aa3686649b3f072` |
| For the Xbox version: its program `default.xbe`, 3,334,144 bytes, of the American disc | anywhere; the set-up copies it to `original/xbox-us/` | your own disc | `7ef579539b6995f03feb5121e35acd7026db83f728021f58cfa33e3589803a3d` |
| For the Xbox version: Microsoft C 13.10.3077 with its linker 7.10 and headers (Visual Studio .NET 2003), 33,368,894 bytes | `toolchain/downloads/msvc7.1.tar.gz` | github.com/OmniBlade/decomp.me, release "msvcwin9x". The file is called `msvc7.0.tar.gz` there, but it holds 7.1 | `49eba7f9f72644f6f872a4176baeac544e8b5dfb2be1f47bb4d439b1136ffeac` |
| wibo 1.3.0, which runs these compilers without Windows | `toolchain/wibo/wibo` | github.com/decompals/wibo, release 1.3.0, file `wibo-macos` | `2fc6f818520bc722cddac353c4b5d4c6fa6d5650417299fed2def3831e05ed89` |

Also Python 3.9 or later and Apple's command line tools (`xcode-select --install`); on Apple's chip wibo needs Rosetta (`softwareupdate --install-rosetta`).

Commands, in the project's folder:
```
mkdir -p toolchain/downloads toolchain/wibo
curl -fL -o toolchain/downloads/msvc7.0.tar.gz https://github.com/roblabla/MSVC-7.0-Portable/releases/download/release/msvc7.0.tar.gz
curl -fL -o toolchain/wibo/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-macos
python3 -I tools/setup.py --check --game "<the folder with SILENT HILL 4.exe>"
```
For the Xbox version the first three lines are the same (its sources read some headers of the first compiler), and then:
```
curl -fL -o toolchain/downloads/msvc7.1.tar.gz https://github.com/OmniBlade/decomp.me/releases/download/msvcwin9x/msvc7.0.tar.gz
python3 -I tools/setup.py --check --xbox "<the disc image, or default.xbe>"
```
It worked if the last line begins `IT WORKED`. Without `--check` the same command only sets up.
`setup.py` checks the game's program, the archives, the compilers' programs and wibo before anything is unpacked or started, copies the PC program to `work/sh4.exe`,
and says in plain words what is missing; a wibo for another system needs `--other-wibo`. It can be run again at any time.
Other versions of the program do not fit: GOG v5, for one, is another file (SHA-256 cf7081a6...).

**The library source** (`libs/`) has no other home than the second repository. What a build with it needs besides, by hand: for both versions the folder `libs/` from there; for the PC version also the folders `Vc7/crt/src`, `Vc7/include` and
`Vc7/PlatformSDK/Include` of Visual Studio .NET 2002, whole, beside the libraries of the next part; for the Xbox version the sources of the JPEG library 6a, libpng 1.0.5 and zlib 1.1.4 as their makers gave them out, unpacked, in `toolchain/reference/open-libs/`.

**The original libraries: not needed for the three checks.** For the game itself they are needed for one thing only: a program with your own change in it (`tools/link/own.py`). The small programs in `package/` need them too. With them the link uses Microsoft's own files for all library code, constants and import
tables, and takes nothing from the game but the resources (error texts, mouse pointer, icon, version, manifest); `final.py` also takes two pictures, a title, a few fields of the header and the debug record, and what was changed after Konami: [docs/proof.md](proof.md). They are not in this repository; they lie in the second one. They are Microsoft's, and nobody here can give you rights to them. (One header of ours, `include/pc_dshow_base.h`, repeats declarations of theirs.) `--fetch` (above) brings the parts that are used; by hand you put them where the table says. Where they come from
and what they prove: `docs/libraries.md`.

| What | Where it goes |
|---|---|
| The DirectX 8.1 SDK, `DX81SDK_FULL.exe`, 173,778,784 bytes, SHA-256 `73f6791e0ae7f8a1d74f71d8ebe517a79c0cbf03fd344424696fd7a3816d2d02` | `toolchain/downloads/dx81sdk/` |
| Visual Studio .NET 2002's folders `Vc7/lib`, `Vc7/include`, `Vc7/atlmfc/include`, `Vc7/PlatformSDK`, or an archive (.tar.gz) of its disc | `toolchain/downloads/msvc700/` |

`python3 -I tools/setup.py` unpacks what is packed and checks every file. Nothing of them is ever run, and `python3 -I tools/link/libs.py` says what is missing or
another version than Konami's.

**The PS2 prototype, for reading and for working on functions; the checks do not need it.** It is where the developers' names, types and line numbers come from: the
main program of the E3 trial version (build of April 16, 2004), and its debug data as text. The program is Konami's and not part of this project. Both are in github.com/Sparagas/Silent-Hill, folder
`Debug - dwarf2cpp/Silent Hill 4 - E3 Trial Version (E3 2004)`: put `SLUS_208.73` (12,747,716 bytes, SHA-256
`53a471109cb09b448b7b885fcdfdff3bc9105ed943ce193cb4608cba48b6ee07`) into `original/ps2-e3-prototype/`, and the folder `SLUS_208_73` beside it there as
`original/ps2-e3-prototype/dwarf2cpp` (546 files). Then run `python3 -I tools/setup.py` again: it makes the lists the reading tools want. The PS2's instructions
need LLVM (`brew install llvm`); Ghidra's text of the game's functions needs Ghidra (`brew install ghidra`) and once `python3 -I tools/setup.py --ghidra`.
