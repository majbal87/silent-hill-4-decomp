# How the Xbox program was compiled and linked

What is known about the compiler, its settings and the linker of `default.xbe`, and how. "Tried here" means: run with the compilers in `toolchain/`, under `toolchain/wibo/wibo`. What a web page says is the report of that page. For this page nothing of Microsoft's Xbox kit was downloaded or read.

## In short
- **Compiler:** Microsoft C 13.10.3077 (Visual C++ 7.1, `toolchain/msvc7.1`) with `/O2 /arch:SSE`. All 7,853 functions of the game match with it.
- **Libraries:** those of kit version 1.0.5849, by the program's own header (`python3 -I tools/xbox/header.py`): XAPILIB, D3D8, D3DX8, XGRAPHC, DSOUND, XBOXKRNL, LIBCMT, XMV.
- **Linker:** the PC's LINK 7.10.3077 accepts `/SUBSYSTEM:XBOX` by itself and lays the program out as the game has it (`tools/xbox/link/final.py`). The version of the kit's own linker is not known.
- **No sign of whole-program optimisation** (`/GL`, `/LTCG`): [program-facts.md](program-facts.md), part 6.

## The compiler
- **Found by trial.** With the PC source without its 16-byte alignment, before one line was changed, 4,494 functions came out byte-equal with 7.1 and `/O2 /arch:SSE`. `/O1`, `/Os`, `/Ob0`, `/Ob1`, `/Oa`, `/Op`, `/Gr`, `/G7` and the PC's compiler 7.0 all give fewer.
- **The files here:** `cl.exe`, `c1.dll`, `c1xx.dll`, `c2.dll` carry file version 13.10.3077.0, `link.exe` 7.10.3077.0.
- **The kit had the same one, by the reports of others:**
  - Two projects that build with kit 5849 say that `cl` in its folder `bin\vc71` is 13.10.3077: Halo 2 (github.com/kirklandsig/halo2-decompiled) and PCSXBox (github.com/liujiny/pcsxbox-ogxbox).
  - decompdecomp (github.com/decompteam/decompdecomp) says that this copy "is byte for byte" the PC's Visual C++ 7.1, and gives the SHA-256 of the kit's `c2.dll`: `bcd28f39b1798b07989c30a1df471cf87fc20e3802d130901a08f83800e6b81e`. `toolchain/msvc7.1/Bin/c2.dll` has the same one (`shasum -a 256`).
- **Other games with these libraries** match with the PC's compiler too. Scarface: The World Is Yours (github.com/scarface-decomp/scarface_decomp, `docs/METHODOLOGY.md`) uses the free Visual C++ Toolkit 2003, 13.10.3052 or 13.10.3077, with `/arch:SSE` for the game's own code and without it for the engine's libraries. Halo 2 has most of its game code with `/arch:SSE` as well, but with whole-program optimisation, which this game does not have.

## The settings
Four open-source Xbox projects keep project files of Visual Studio .NET 2003 with the same five configurations (Debug, Profile, Profile_FastCap, Release, Release_LTCG), which are most likely the kit's own templates: Super Mario War, AziAudio, SDLx and Plex. Where their settings look untouched they agree: full optimisation (`/Ox`), `/Oy`, `/G6`, `/GF`, `/Gy`, `/arch:SSE`, the static runtime; and for the linker `/OPT:REF` and `/OPT:ICF`. That these are the template's settings is a conclusion, not a statement of Microsoft's.

Tried here on four files of `xbox/src` with 200 functions (`game_item.c`, `game_misc.c`, `player_sound.c`, `sg_anime.c`), code bytes before linking, against `/O2 /arch:SSE`:

| Settings | Functions with the same bytes |
|---|---|
| `/Ox /Oy /GF /Gy /arch:SSE` (the template) | 200 of 200 |
| the same with `/G6` | 200 of 200 |
| the same with `/G6 /GS` | 200 of 200 |
| `/O2 /G7 /arch:SSE` | 122 of 200 |
| `/O2` without `/arch:SSE` | 163 of 200 |

So `/O2 /arch:SSE` fits a build from the kit's Release template. The program lists the libraries `D3D8` and `XGRAPHC`, not the variants for link-time code (`D3D8LTCG`): it linked the plain ones, as that template does. The name `sh4_xbox_retail.exe` is the team's own; the templates have no configuration of that name. That `/GS` changes nothing here shows only that none of these 200 functions needs the guard of the stack.

**The six files of `sys/geometry/collision`** have the optimizer switched off by `#pragma optimize("", off)` behind their includes.

## How the linker lays out a program
Tried here with LINK 7.10.3077 on small test files:

| Question | What the trial shows |
|---|---|
| Order of object files | that of the command line |
| Order inside an object file | the compiler's: a function that calls one further down in its file is written after it; the others stand in the source's order. With `/Od` the order is the source's |
| Library code | after all object files, also when the library is named first on the command line |
| Unused functions | with `/OPT:REF` and `/O2` objects they are left out; without `/Gy` they stay |
| Filler between functions | CC. The 7.1 compiler gives each function a section of its exact size, on a line of 16 bytes, and the linker fills the gaps. The 7.0 compiler pads with 90 inside the object file, and that stays |
| Folding of identical functions | `/OPT:ICF` gives them one address. Without `/Gy` nothing is folded |
| Which copy survives | no simple rule was found: it was the first, the second or the third in link order, and with other test files another one. The neighbours close up. So do not read the order of files from a folded function |
| Code with a section name of its own | `#pragma code_seg("D3D")` in a library gives a section `D3D` after `.text` and before `.rdata`. Code of the same library without a name goes to the end of `.text` |

This is the shape of our program: `.text` with the game's code and behind it the C runtime and XAPI, then `D3D`, `D3DX`, `XGRPH`, `DSOUND`, `XMV`, `XPP`, then `.rdata` and `.data`. How the libraries' own sections are made: [complete-file.md](complete-file.md).

## SSE, x87 and aligned frames
- `/arch:SSE` can differ per library inside one program. If functions of one group show `fnstsw` compares and `_ftol` calls where our build has `fcomi`, `cmov` or `xmm`, that file was built without it. The judge takes a line `// FLAGS` per file.
- Doubles stay on the x87 even with it, so x87 and SSE in one function are normal.
- An aligned frame (`and esp, -8` or `-16`) comes from a local that needs it, not from a setting: [alignment.md](alignment.md).
- A `static` function whose address is never taken gets its arguments in registers already with `/O2`. That alone is no sign of whole-program optimisation.

## Not known
1. The version of the kit's `link.exe`.
2. Whether the game was built with `/GS`. It was not looked for.
3. A rule for which folded copy survives.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
