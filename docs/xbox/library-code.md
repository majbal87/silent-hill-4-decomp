# The library code in the Xbox program: its functions and its settings

Konami's linker put ready-made code of Microsoft into the Xbox program, behind the game's own. This page says how the list of its functions was made (`libs/xbox/functions.tsv`), how sure that list is, and how the settings were found with which our compiler gives the libraries' bytes.

Both were measured on `original/xbox-us/default.xbe` alone, without the library source. What the source shows is said in its place. **No file of Microsoft's Xbox kit was used for this:** no header, no library, no symbol list.

`libs/` is the library source. It lies in the second repository and comes with `python3 -I tools/setup.py --fetch --library-source` (`libs/README.md`).

## In short
1. **The libraries have 323,908 bytes of code in 1,829 functions,** by the list. The judge counts 1,820 today, because the source showed where the list divides the code wrongly.
2. **The compiler is the game's, 7.1. The settings are not:** the game is built with `/O2 /arch:SSE`, the libraries with `/O1 /Oi`, Direct3D for the most part with `/O2`, and nearly nothing with `/arch:SSE`.

## The list of functions
`python3 -I tools/xbox/library_scan.py` makes it again, in a few seconds, and says whether it is the same as the one in `libs/`. It needs the program and three lists of other tools, and names the tool if one is missing: `calls.py`, `libnames.py` (which fetches two open projects from the web), `link/final.py`.

**How a beginning was found.** The instructions were followed from the program's start, from every call of the game and from the functions that two open lists of names know ([library-names.md](library-names.md)). Each call, jump and address found on the way leads to the next function. What was left between the functions was read straight on.

**The reading of instructions** is done by a small decoder of this project, `tools/xbox/x86len.py`. The scan reads 109,366 instructions as library code. llvm-objdump, which reads each section straight through, meets 109,331 of them too, and gives every one the same length. (`python3 -I tools/xbox/x86len.py` compares the two over whole sections, with the data between the functions; there they differ too, but at no place that the scan reads.)

| Library | Where it begins | Bytes in the file | Functions | Code | Filler | Data between the code |
|---|---|---|---|---|---|---|
| XAPILIB, in `.text` | 0x172251 | 24,622 | 145 | 24,526 | 1 | 95 |
| LIBCMT, in `.text` | 0x17827f | 28,291 | 263 | 27,918 | 152 | 213 |
| D3D8, section D3D | 0x17f160 | 65,416 | 268 | 57,235 | 1,888 | 6,295 |
| D3DX8, section D3DX | 0x1929c0 | 115,576 | 417 | 104,522 | 0 | 11,054 |
| XGRAPHC, section XGRPH | 0x1aed40 | 7,808 | 30 | 7,782 | 26 | 0 |
| DSOUND | 0x1b0bc0 | 121,636 | 436 | 43,713 | 0 | 77,923 |
| XMV | 0x1ce960 | 162,356 | 73 | 33,259 | 0 | 129,097 |
| XPP, a part of XAPILIB | 0x1f63c0 | 25,268 | 197 | 24,953 | 3 | 312 |
| **All** | | **550,973** | **1,829** | **323,908** | 2,070 | 224,989 |

- "Code" has the jump tables of switches in it, 1,126 bytes. Most of the 95 and 213 bytes of "data" in `.text` are code too, which the scan did not reach. In LIBCMT four small functions of the game (90 bytes, at 0x17f100) are left out, and a mark of 8 bytes is in the first number only. Two bytes of D3D8 (0x187014) are counted twice, as an instruction and as a table.
- **The border between XAPILIB and LIBCMT, 0x17827f,** is a judgement. Up to there stand the jumps to the kernel; from there on Ghidra recognises functions of the C runtime.
- **29 beginnings are not counted.** They are pieces of arithmetic routines in LIBCMT that jump into each other. Their addresses stand in the tool, picked by hand.

**How sure it is**
- Ghidra finds 1,681 functions in this part of the program, and 1,673 of them are in the list. Of the other eight, four are the game's and four are parts of a function.
- The source is the better test. By `borders.tsv` of the libraries 13 functions of the list are parts of others (ten in XMV, three in LIBCMT) and 4 were missing (two in XAPILIB, two in D3DX8). For others it corrects the length; most of these are in Direct3D, where the list ends a few bytes too early.
- The list stays as it is, mistakes too, so that the counts of different days can be compared. Each line of `borders.tsv` gives its reason.

## The settings
**What the code itself shows.** Built for size (`/O1`), the compiler writes `push 8; pop eax`, `and [x],0`, `or [x],-1`, `leave`, and `pop ecx` after a call. Built for speed (`/O2`), it writes `mov [x],0` and `add esp,4` after a call, and begins functions on a line of 16 bytes. Counted over all functions:

| Library | Begin on a 16-byte line | Signs of `/O1` | Signs of `/O2` |
|---|---|---|---|
| XAPILIB | 8 of 145 | 170 | 1 |
| LIBCMT | 31 of 263 | 341 | 13 |
| D3D8 | 228 of 268 | 34 | 104 |
| D3DX8 | 23 of 417 | 641 | 7 |
| XGRAPHC | 4 of 30 | 36 | 5 |
| DSOUND | 24 of 436 | 306 | 10 |
| XMV | 8 of 73 | 127 | 0 |
| XPP | 11 of 197 | 151 | 1 |

So all but D3D8 looked built for size. The 40 functions of D3D8 that begin on no such line stand together, from 0x184f7c on: the part that talks to the graphics chip. **The source confirmed it:** these 40 are in `mpcore.cpp`, `mphal.cpp`, `mpmode.cpp` and `mpscan.cpp`, four files with a line of their own that asks for size. Without that line none of the 40 matches.

**The trial.** 31 small functions from all eight parts were written as C or C++ and built with 16 sets of settings: 13 of compiler 7.1 (`/O1`, `/O2`, `/Ox`, `/Od`, and `/O1` or `/O2` with `/Oy-`, `/G6`, `/arch:SSE`, `/Ot`, `/Os`, `/Oi`) and three of 7.0 (`/O1`, `/O2`, `/Ox`). Equal meant the same length and the same bytes; where a call or an address leads was not compared.

| Function | Library | Bytes | Equal with |
|---|---|---|---|
| `wcslen`, `wcscmp`, `atexit`, `_controlfp` | LIBCMT | 22, 50, 18, 22 | `/O1` |
| `rand` | LIBCMT | 34 | all but `/Od` |
| `WaitForSingleObject`, `GetOverlappedResult`, `LocalFree` | XAPILIB | 18, 101, 30 | `/O1`; the second not with `/arch:SSE` |
| `GetDisplayFieldStatus`, line width, `LoadVertexShader`, `FindPitch` | D3D8 | 60, 101, 84, 60 | `/O2`, not `/O1`; line width not with `/arch:SSE` |
| `CreateTexture2` | D3D8 | 176 | none, 87% at best |
| matrix transpose, colour `==` | D3DX8 | 109, 72 | `/O1`, not with `/arch:SSE` |
| `png_set_gamma` | D3DX8 | 54 | `/O1 /Oi`, not plain `/O1` |
| memset with a check | D3DX8 | 49 | all but `/Od` and those with `/Oy-` |
| `SetVertexBufferHeader`, one of the swizzle helpers | XGRAPHC | 24, 41 | `/O1` |
| `PlayEx`, `SetMixBinVolumes`, `SetVelocity`, `GetCenterVolume` | DSOUND | 89, 29, 82, 162 | `/O1`; the last two not with `/arch:SSE` |
| `GetAudioDescriptor`, a clock function, get a bit, a clip test | XMV | 71, 81, 47, 152 | `/O1`; the first and the third also with `/O2` |
| add a value to 8x8 points, in MMX | XMV | 62 | every setting: it is an `__asm` block |
| `GetMaxDeviceTypeCount`, `XInputSetState` | XPP | 55, 51 | `/O1` |
| `XGetDeviceChanges` | XPP | 109 | none, 92% at best |

- **29 of the 31 were equal: 25 with `/O1 /Oi`, the other four, all of D3D8, with `/O2`.** These 29 are among the sources in `libs/tools/sample/`.
- **7.1 and not 7.0:** colour `==` and `XInputSetState` are equal only with 7.1 (`png_set_gamma` too, but 7.0 was not tried with `/Oi`). None is equal only with 7.0.
- `/Ox` gave the same as `/O2`, `/O2 /Os` the same as `/O1 /Oi`, and `/G6` changed nothing here. `/Oy-` loses most of the functions, so the compiler itself chose where a frame pointer stands.
- **What the trial did not show:** the functions were chosen because they are small and easy to read, 0.6% of the code. Some are commonly known (`wcslen`, `rand`, `atexit`), and their wording follows the known forms, not only the instructions.

**What the source has shown since:** all 1,820 functions match. The settings of each library stand in its `flags.txt` under `libs/xbox/`: `/O1 /Oi`, in Direct3D `/O2`, and in XAPILIB, D3D8, DSOUND and XPP also `/Gz`, by which a function without a word about it is `__stdcall`. Besides the four files above, one file of D3D8 has settings of its own (`convert.cpp`, the only one with `/arch:SSE`), and `qsort.c` of LIBCMT is built for speed.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
