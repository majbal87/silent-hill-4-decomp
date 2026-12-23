# Setting up

What the checks need and this repository does not hold, piece by piece. The quick way is in [README.md](../README.md#build-it), "Build it"; this page is for whoever wants to do it without the second repository, on another
system, or wants the reading tools as well. All of it was done and tested on a Mac with Apple's chip; nothing else has been tried.

**Linux:** not tried. Take `wibo-x86_64` from the same release of wibo (not checked by us), put it at `toolchain/wibo/wibo` and run `setup.py` once with `--other-wibo`; you also need rsync. The tools that show instructions call Apple's
`xcrun llvm-objdump` and do not work there. **Windows:** the tools do not run there directly: they start the compiler through wibo, which has no Windows version, and use /tmp and rsync. A Linux inside Windows (WSL) is the likely way; not tried.

**The short way:** `python3 -I tools/setup.py --fetch` loads the compilers and the original libraries from the second repository, [silent-hill-4-needed](https://github.com/majbal87/silent-hill-4-needed): [START-HERE.md](../START-HERE.md#what-you-need-from-the-second-repository). The game's
program and wibo you bring as the table says. The rest of this page is the way by hand.

| What | Where it goes | Where it comes from | SHA-256 |
|---|---|---|---|
| The game's program, 2,793,472 bytes, from the GOG version "1.0 GOG v7 (87116)" | anywhere; the set-up copies it | your own GOG installer, unpacked with `innoextract --gog` (`brew install innoextract`) | `1f846769ebc68f953bbe29936f9475b6f9facdef19abdeb404cf71c358f26833` |
| Microsoft C 13.00.9466 with its linker 7.0 and headers (Visual Studio .NET 2002), 11,686,116 bytes | `toolchain/downloads/msvc7.0.tar.gz` | github.com/roblabla/MSVC-7.0-Portable, release "release" | `9b995af7ff4b31f7d8cc91194f54e21a0a07ff6be360a94e9aa3686649b3f072` |
| wibo 1.3.0, which runs that compiler without Windows | `toolchain/wibo/wibo` | github.com/decompals/wibo, release 1.3.0, file `wibo-macos` | `2fc6f818520bc722cddac353c4b5d4c6fa6d5650417299fed2def3831e05ed89` |

Also Python 3.9 or later and Apple's command line tools (`xcode-select --install`); on Apple's chip wibo needs Rosetta (`softwareupdate --install-rosetta`).

Commands, in the project's folder:
```
mkdir -p toolchain/downloads toolchain/wibo
curl -fL -o toolchain/downloads/msvc7.0.tar.gz https://github.com/roblabla/MSVC-7.0-Portable/releases/download/release/msvc7.0.tar.gz
curl -fL -o toolchain/wibo/wibo https://github.com/decompals/wibo/releases/download/1.3.0/wibo-macos
python3 -I tools/setup.py --check --game "<the folder with SILENT HILL 4.exe>"
```
It worked if the last line begins `IT WORKED`. Without `--check` the same command only sets up.
`setup.py` checks the game's program, the archive, the compiler's programs and wibo before anything is unpacked or started, copies the program to `work/sh4.exe`,
and says in plain words what is missing; a wibo for another system needs `--other-wibo`. It can be run again at any time.
Other versions of the program do not fit: GOG v5, for one, is another file (SHA-256 cf7081a6...).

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
