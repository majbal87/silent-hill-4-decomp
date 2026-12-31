# The rest of the package: Konami's small programs

Beside the game's program, Konami made five small files in 2004. Here they are written back as C++, compiled with the compilers of that time, and compared with the
files in the game's folder. Nothing here is ever started. The game's files are in neither repository: you bring your own copy ([README.md](../README.md), "Build it"). Microsoft's compilers and libraries are not in this
repository; they lie in the second one. They are Microsoft's, and nobody here can give you rights to them.

| File | What it does |
|---|---|
| `checkdx.dll` | makes the first object of Direct3D and DirectInput; loaded only for a moment, so that the others also start where DirectX 8 is missing |
| `CheckSpec.dll` | looks at the computer: processor, memory, DirectX, Windows, video card, sound, controls. The game and `sh4check.exe` ask it |
| `sh4check.exe` | shows the player whether his computer is good enough |
| `SH4Config.exe` | the window in which the player sets his keys; writes `input.ini` |
| `drc.dll` | reads `input.ini` for the game and for `SH4Config.exe` |

**The 12 program files in GOG's folder** (its subfolders not counted), whose they are, and whether each is source here:

| File | Bytes | Whose | Source here |
|---|---:|---|---|
| `SILENT HILL 4.exe` | 2,793,472 | Konami | yes: `src/` and `include/` of this repository |
| `checkdx.dll` | 40,960 | Konami | yes, in this folder |
| `CheckSpec.dll` | 53,248 | Konami | yes, in this folder |
| `sh4check.exe` | 241,664 | Konami | yes, in this folder |
| `SH4Config.exe` | 282,624 | Konami | yes, in this folder |
| `drc.dll` | 94,208 | Konami | yes, in this folder |
| `d3d8.dll` | 1,441,792 | GOG | no |
| `dinput8.dll` | 608,256 | GOG | no |
| `dshow.dll` | 11,308,032 | GOG, most of it FFmpeg | no |
| `dxcfg.exe` | 942,416 | GOG | no |
| `D3DCompiler_47.dll` | 3,466,856 | Microsoft | no |
| `DSETUP.dll` | 35,328 | Microsoft (DirectX 8.1) | no |

"Yes" means Konami's own code. In each of Konami's files there is also code of Microsoft's libraries, which is linked in and not written back.

## What is in this folder
- `konami/<program>/`: the sources and, for the window programs, the resource script. The first comment of each file says what it is for.
- `tools/check.py`: builds a program and compares it. `tools/origin.py`: whose code is in it. `tools/programs.py`: compiler, options and libraries of each.
  `tools/resources.py`: icons and pictures, and the layout of the resources. `tools/ole32.c`: a function the compiler wants from Windows.

## Checking
    python3 -I package/tools/check.py              all of them
    python3 -I package/tools/check.py CheckSpec    one
    python3 -I package/tools/check.py CheckSpec -d CheckCPU      one function beside the original's
    python3 -I package/tools/origin.py             the table below

It compiles the sources, compares each function that has a line `// PC 0x...` above it, links everything with Microsoft's own linker and libraries (of 2002, for
`drc.dll` of 2003), and compares the whole file. `EQUAL` means every byte. Needed: files of Microsoft, wibo, and the
five programs from your copy of the game. `python3 -I tools/setup.py --fetch --game "<the folder with SILENT HILL 4.exe>"` brings the first and finds the last
([START-HERE.md](../START-HERE.md#what-you-need-from-the-second-repository)); wibo comes as [README.md](../README.md) says. What each file of Microsoft is for stands in the second repository's list. Everything is made in `work/konami`.

**What no link can make again** is taken from the original and listed each time:
- the time of Konami's link (4 bytes, in two or three places) and the identifier of the `.pdb` (16 bytes);
- in `SH4Config.exe` the drive letter in the `.pdb`'s path (1 byte): wibo keeps `c:` for itself;
- changes somebody made after Konami (below);
- icons and pictures: they are Konami's drawings and come from your copy.

## Whose code is it?
Bytes of code. For a file that is equal this is proven: the linker's map says where each piece came from.

| File | Code | Konami's own | Microsoft's headers | C runtime | MFC | ATL | Rest |
|---|---|---|---|---|---|---|---|
| `checkdx.dll` | 18,852 | 4 functions, **230** | | 108, 18,388 | | | 234 |
| `CheckSpec.dll` | 30,440 | 15 functions, **3,122** | 9, 506 | 174, 26,085 | | 15, 387 | 340 |
| `sh4check.exe` | 153,140 | 24 functions, **7,096** | 57, 3,569 | 294, 46,433 | 1,195, 94,781 | 8, 386 | 875 |
| `SH4Config.exe` | 177,316 | 76 functions, **8,163** | 36, 1,900 | 289, 46,209 | 1,341, 112,899 | 8, 386 | 7,759 |
| `drc.dll` | 53,715 | 17 functions, **3,191** | 97, 8,506 | 263, 40,084 | | 29, 1,002 | 932 |

- **Konami's own** counts what the compiler makes for Konami's classes too (tables of messages, clean-up); the functions written in the sources are 4, 15, 14, 46 and 10.
- **Rest**: filler between functions, the jumps to Windows, and in `SH4Config.exe` 6,732 bytes of DirectInput's tables (`dinput8.lib`).
- The C runtime, MFC and ATL are those of Visual Studio .NET 2002 (7.0.9466), the runtime the same file as in the game; `drc.dll` has those of 2003 (7.10.3077).
- Konami's own names are lost, except these: the exported functions, the folders in the `.pdb`'s paths, and in `SH4Config.exe` the classes `CMainFrame`, `CDlgOP`,
  `CPageButton1`, `CPageButton2` and `CPageButton3`, because MFC writes them into the program. All other names are ours.

## How they were built
| File | Compiler | Options that matter |
|---|---|---|
| `checkdx.dll`, `CheckSpec.dll` | Visual Studio .NET 2002 | `/O2 /GS /EHsc /MT` |
| `sh4check.exe`, `SH4Config.exe` | the same | also `/Zc:wchar_t` (without it other small functions come out of the libraries) and a precompiled header |
| `drc.dll` | Visual Studio .NET 2003 | `/O2 /GS /EHsc /MT` and a precompiled header |

`drc.dll` was very likely a project with attributes: one statement, `[module(dll, ...)]`, in place of the frame of a COM library. The compiler then lets a helper of
Microsoft's (`atlprov.dll`) add that frame. Two things say so: the file gives out `DllMain`, which only that helper asks for, and the functions stand in the order that this kind of project
gives. The helper needs parts of Windows that are not here, so its text is written out in `drc.cpp`, and a small file of ours, `atlplus.h`, stands in for Microsoft's of that name.

## Changed after Konami
- **`CheckSpec.dll`**: in `CheckCtrl` and `CheckSoundDevice` the call of `FreeLibrary` was overwritten with `nop` (14 bytes). The file's table of addresses still lists the
  two calls, so it happened after the link. `checkdx.dll` now stays loaded after these two questions.
- **`sh4check.exe` and `SH4Config.exe`**: the manifest names settings of Windows 10. Somebody put it in with Windows' `UpdateResource`, which wrote all resources anew;
  check.py does the same (`tools/resources.py`).
- Suspected only: in `SH4Config.exe` the third and fourth axis of a game pad are read from `lRy` and `lRx`, but carry the numbers of `lZ` and `lRz`. The game's
  `src/pc/input.cpp` has the same oddity.

## Faults of the original
Each stands at its place in the source as `BUG (original)`.
- `CheckSpec.dll`: the processor's speed is not the highest of a hundred measurements, as meant (`bestMhz`).
- The game compares DirectX's version wrongly: `CheckSpec.dll` gives two packed numbers, `sh4check.exe` takes the right halves of them, `checkSpec` in `src/pc/main.c`
  takes them whole. So it never refuses an old DirectX ([docs/faults.md](../docs/faults.md)). Today's program no longer asks.
- `SH4Config.exe`: the second page looks for 20 fields and has 18 (`PageButton2.cpp`).
- `SH4Config.exe`: the messages of its three buttons are entered in MFC's table with the wrong kind of function (`MainFrm.cpp`).
- `drc.dll`: a key can be given by name in `input.ini`, but only in small letters (`GetPAM`).

## What is open
All five are complete: the linked file is the original, byte for byte, with nothing given but what is listed above.

In `drc.cpp` one function is a **stand-in**: `spare`, which nothing calls and the linker removes. Without it 1,507 bytes differ, because of the functions that
have the same bytes the linker then keeps another copy. Konami's project very likely had something more that the linker removed; what it was cannot be known, and one small function is enough.

Not known, and nothing here can show it:
- Konami's names for functions, variables and files, but for those above.
- Whether Konami or somebody later mixed up the third and fourth axis (above).

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
