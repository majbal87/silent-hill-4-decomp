# The PC program's library part: what it is, what is source, what is not

About a tenth of `SILENT HILL 4.exe` is Microsoft's: ready-made library code that Konami's linker put in. This page says how much of it is source today, what stays Microsoft's and why, and what is not checked. The sources lie in `libs/pc/`, which comes from the second repository (`README.md`, "Build it with the library source"). How to work there (the judge, the settings, what lies where): `libs/pc/README.md`. How the whole program is linked from them: [pc-complete-file.md](pc-complete-file.md). The same for the Xbox: `libs/README.md` and [xbox/complete-file.md](xbox/complete-file.md).

The numbers are those of `python3 -I libs/tools/judge_pc.py -v` and of `python3 -I tools/link/complete.py`, with and without `--without`. **Run them for today's.**

## In short
- **1,067 of 1,142 library functions match, 218,286 of 228,814 bytes of code (95.40 %). 167 of the 1,067 (26,627 bytes) are Microsoft's own published source of the C runtime, compiled; 900 come from sources of this project.** With the data it is 283,374 of 298,318 bytes, 95.0 %. "Match" means: the bytes and links of our compiled source are those of Microsoft's library file and of the game's program.
- **What does not match are the eight members made by Intel's compilers**, 75 functions. They are in the PC program and are chosen while it runs, on a processor with SSE2 or SSE (`libs/pc/D3DX8/math/cpudetect.cpp`). They are written as readable C too, in `libs/pc-by-behaviour/`, tested by behaviour and not proven by bytes (below). In the program that equals the original they stay Microsoft's.
- **The program links from these sources and equals the original in every byte,** also without Microsoft's library files on the disk (`tools/link/complete.py`, with and without `--without`). Then the eight members are filled in from your program.
- **Not all of it was written for this project.** 133 members are Microsoft's own published source of the C runtime, compiled from the compiler's folder and not copied. About half of D3DX's members are public libraries (zlib, libpng, libjpeg).

## What the libraries are
A library file is a row of *members*, the object files that Microsoft's compiler made. For this program the linker took 281 of them; of 251 something is in the program, of the other 30 only their names had a say. (The DirectShow base classes, `strmbase.lib`, are not in these numbers: the build has always compiled them from the DirectX kit's source. The import tables are made from a list of ours, `libs/pc/imports.tsv`.)

| Library | Members | Code, bytes | Data, bytes | What it is | Functions that match |
|---|---|---|---|---|---|
| `libcmt.lib` | 187, 165 with something in the program | 50,757 | 24,815 | the C runtime of Visual Studio .NET 2002 | 340 of 340 (50,757 of 50,757 bytes); data 24,815 of 24,815 bytes |
| `d3dx8.lib` | 86, 78 with something in the program | 178,057 | 35,397 | D3DX 8.1: mathematics, pictures; in it zlib 1.1.3, libpng 1.0.5 and the JPEG library 6a (44 members) | 727 of 802 (167,529 of 178,057 bytes); data 30,981 of 35,397 bytes |
| `dinput8.lib` | 3, 3 with something in the program | 0 | 8,444 | three tables for keyboard, mouse and joystick | none in it; data 8,444 of 8,444 bytes |
| `dxguid.lib` | 1, 1 with something in the program | 0 | 304 | identifiers | none in it; data 304 of 304 bytes |
| `strmiids.lib` | 1, 1 with something in the program | 0 | 496 | identifiers | none in it; data 496 of 496 bytes |
| `uuid.lib` | 3, 3 with something in the program | 0 | 48 | identifiers | none in it; data 48 of 48 bytes |

## Where the source comes from
| Source | Members | Bytes in the file |
|---|---|---|
| Microsoft's published source of the C runtime (`Vc7/crt/src`), compiled from where it lies in the compiler's folder; `libs/pc/LIBCMT/from-kit.tsv` lists it | 133 | 33,132 |
| Files of the Xbox library part, used unchanged (`from-xbox.tsv`): the public libraries, two of the picture transforms, nine of the runtime | 42 | 61,125 |
| `libs/pc`: written for this project, or a public library's text with the PC's lines | 98 | 184,939 |
| None that gives the bytes: Intel's | 8 | 14,912 as the linker lays them, 14,900 in the file |

Whoever builds from source needs therefore, besides the repositories: the runtime's source and the headers of Visual Studio .NET 2002, the DirectX 8.1 kit's headers and its source of the DirectShow base classes and of three sample files, and the game's program.

**What "written for this project" means.** The names come from the library files, which have them all. The text was written from the library's code, or adapted from our Xbox version or from a public source; each file says which in its first lines. That a text gives the same bytes does not show that Microsoft's looked like it.

## What stays Microsoft's, and why
**Eight members of D3DX, made by Intel's compilers.** They are D3DX's mathematics for processors with SSE and SSE2: 75 functions, 10,528 bytes of code and 4,416 of data. Each object names its compiler, and there are two:

| Compiler, as the object says | Members | Bytes |
|---|---|---|
| Intel C/C++ Compiler Version 4.5, 00015 | `ssefasttable`, `d3dxmathsse`, `d3dxquatsse`, `d3dxtrigsse` (SSE) | 8,336 |
| Intel C/C++ Compiler Special Edition W2.0, 000316 | `ssefasttable2`, `d3dxmathsse2`, `d3dxquatsse2`, `d3dxtrigsse2` (SSE2) | 6,608 |

- **They are written all the same, tested by behaviour:** `libs/pc-by-behaviour/`, 56 whole functions, which the judge counts as 75 entries. Each was called with the same inputs as Microsoft's function out of `d3dx8.lib` (`python3 -I libs/pc-by-behaviour/tools/run.py`, 200,000 inputs each, but one for the two that only fill a table). 54 are equal in every bit. The two versions of `D3DXQuaternionRotationMatrix` differ in the bits of a NaN, in 29 and in 26 of the inputs, and in nothing else; because of these two the test ends with exit status 1. What this does not show stands in that folder's `README.md`. The judge does not see these files, and its totals do not count them.
- Neither compiler is at hand, and ours gives other bytes for such code. By the names in the objects the originals are C++ files that use Intel's vector classes (`F32vec4`); to write them as assembly would break the rule that assembly stands only where the original was assembly.
- In the file they are 14,900 bytes, 0.53 %. (The judge says 14,944: it counts also 32 bytes of memory without a value, and 12 zeros at the end of the section `.data1` that the file leaves out.)
- For a port nothing is missing: D3DX chooses such a version at the start by the processor, and every public function that these members have (`D3DXMatrixInverse` and so on) stands in `libs/pc/D3DX8/math/d3dxmath.cpp` too, in the version for all other processors: in plain C, but for three that are x87 assembly there, as in Microsoft's library (`c_D3DXQuaternionMultiply`, `c_D3DXVec2TransformCoord`, `c_D3DXVec3TransformCoord`). A port to another kind of processor has to write these three in C. Only their own helpers (`InitFastTable`, `SinCos4`, `sincos`) are not in that file; they stand in `libs/pc-by-behaviour/` alone.

**Microsoft's compiler that is missing.** The rest of D3DX was made by Microsoft's 13.00.9176 (the objects say so), but for `math.obj`, which came out of the assembler of Visual C++ 6; at hand are 13.00.9466 (the game's own) and 13.10.3077 (the Xbox's). Nothing had to be left out for it: ours gives the same bytes nearly everywhere, and where not, a setting or a small detour in the source helps, each with a comment. `libs/pc/README.md` lists what is known, and the places where it is not known whether the compiler is the reason.

## What is not equal although every byte of the program is
None of this is in the program or changes a byte of it; the judge names it all with `-v`.
- **Two functions that the linker left out:** `CD3DXRenderToEnvMap::Setup` (ours 3,887 bytes, the library's 3,892) and `CD3DXAssembler::Token` (1,309 and 1,304). By reading they do the same; neither was run.
- **The order of left-out pieces in four objects:** `cd3dxblt`, `cd3dxbuffer`, `cd3dxsprite`, `d3dxmath` ("equal but for the order").
- **Identifiers that the program does not use:** `dxguid`, `strmiids` and two members of `uuid` have only those that it needs. The library files have hundreds more.
- So 236 of the 251 members are *equal as a whole*: a link could not tell them from Microsoft's.

## What is not checked
- **Whether a source says what Microsoft's said.** Other text can give the same bytes. Where the text serves the compiler and not a reader, a comment at the place says so, and `libs/pc/forms-for-the-bytes.md` lists the places, what was tried, and what is assembly (for the Xbox: `libs/xbox/forms-for-the-bytes.md`).
- **Apart from the eight members above no library function was run by itself.** What the comments say of the functions' work comes from reading. The program as a whole runs, because it is the original, byte for byte.
- **What the linker left out of a member** is compared with the library file, where our source has it; of `dxguid`, `strmiids` and `uuid` the source has only what the program needs.
- The records for the debugger. What else the judge does not see: `libs/pc/README.md`, "Not checked".
- Whether Microsoft's own compiler, 13.00.9176, would show that a detour in our source is not needed.
- Only the GOG version of the program and the library files that `tools/link/libs.py` knows were compared.

## To look further
`python3 -I libs/tools/judge_pc.py -v` names everything that is not equal, `-d <name>` shows it beside Microsoft's. Whoever changes a file of `libs/xbox` that the PC uses too (`from-xbox.tsv`) runs both judges, and then `python3 -I tools/link/complete.py`.
If a missing compiler turns up: 13.00.9176 came with the Windows XP driver kit (build 2600), by what others write (not checked); it takes a line in `judge_pc.py` to try it. With Intel's, the sources in `libs/pc-by-behaviour/` would be a beginning, and one of the two compilers gives only its four.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
