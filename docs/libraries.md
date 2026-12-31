# The original libraries: which versions, how they are proven, how they are linked in

About 327,000 bytes of the program are not Konami's: Microsoft's C runtime, D3DX, the DirectShow base classes, and the tables of imported functions. For the
checks they need not be source: a person who brings Microsoft's own files has them linked in as Konami did; whoever does not has these bytes taken from the
game's program. (They are decompiled all the same, for a build of its own: README.md, "Build it with the library source".) **None of these files are in this repository.** They lie in the second one; they are Microsoft's, and nobody here can
give you rights to them. One header of ours, `include/pc_dshow_base.h`, repeats declarations of theirs.

## The versions
All 261,168 bytes of library code (0x575de0 to 0x5b5a10) are explained by these files, nothing is left over, and no member of them that is in the game differs:
`python3 -I tools/link/lib_match.py <the libraries> 575de0 5b5a10`. The constants, variables and tables are proven by `tools/link/final.py`: linked in at
the game's addresses, every byte of every member is the game's.

| Library | Its code in the game | Version | Proof |
|---|---|---|---|
| libcmt.lib, C runtime | 0x575de0 to 0x581f31, 0x5b54fc to 0x5b5a10 | Visual Studio .NET 2002 as first released, 7.0.9466 (2,835,338 bytes) | 157 members, none differs |
| d3dx8.lib, with libpng 1.0.5, zlib 1.1.3 and the JPEG library | 0x581f40 to 0x5ad4b1 | DirectX 8.1 SDK (2,150,226 bytes) | 94 members, none differs. The one that Visual Studio .NET 2002 brings in a folder `prerelease` (2,741,490 bytes) leaves 11,538 bytes unexplained. Not compared: the one of the 9.0 SDKs (2,151,212 bytes) |
| dinput8.lib, tables for mouse, keyboard and joystick | 0x5ad4c0 to 0x5aefb0 | DirectX 8.1 SDK | 3 members, equal |
| jump stubs of imported functions, 6 bytes each | 0x5ad4b2, 0x5ad4b8, 0x5aefb0, 0x5b54f0, 0x5b54f6 | made by the linker from d3d8, dinput8, dsound, imm32, kernel32 | equal |
| strmbase.lib, DirectShow base classes | 0x5aefc0 to 0x5b54f0 | source of the DirectX 8.1 SDK, compiled with the original compiler | 24 members, none differs, and all functions stand in the game's order |
| kernel32, user32, gdi32, advapi32, ole32, winmm, imm32 | the import tables | Visual Studio .NET 2002's Platform SDK | all 144 imports with the game's numbers (hints), in the game's order |
| d3d8, dsound, dxguid, strmiids; uuid | import tables, identifiers | DirectX 8.1 SDK; Visual Studio .NET 2002 | the same |

- **strmbase.lib** is built the way its project file says (`baseclasses.dsp`, "Win32 Release"): `/MT /Gi /GX /O2`, the headers precompiled. Two details matter:
  `/Ob1` belongs to it (Visual Studio .NET writes it when it converts a project of Visual C++ 6), and without the precompiled headers four files have
  their functions in another order than the game. For precompiled headers the compiler wants a function of ADVAPI32.dll that wibo lacks: `tools/link/advapi32.c`.
- **Three more files of the SDK stood in Konami's link:** d3dfont.cpp, d3dutil.cpp and dxutil.cpp, its framework for sample programs. The linker removed all of
  them; what they asked for shows ([docs/final-link.md](final-link.md#what-the-libraries-tell), "What the libraries tell"). Their version differs a little from the 8.1 SDK's.
- `src/pc/movie_graph.cpp` stands on Microsoft's streams.h and atlbase.h. Where these are here it is compiled with them instead of our `include/pc_dshow_base.h`:
  of the 45 functions with the same name none differs, which confirms the declarations in that header (seven helpers of CComPtr have another name there, and `AtlComPtrAssign` is called in another way).
  With the libraries here `final.py` does not use this header. `final.py --no-libs` does, and checks those of its small functions that the program has.

## Where they come from, where they go
`python3 -I tools/setup.py --fetch` brings the parts that are used from the second repository ([START-HERE.md](../START-HERE.md#what-you-need-from-the-second-repository)). Without it:

Under `toolchain/downloads` (not in this repository). `python3 -I tools/setup.py` unpacks and checks them; `python3 -I tools/link/libs.py` lists each file and what is wrong
or missing. It knows them by size and SHA-256. Nothing of them is ever run.
- `dx81sdk/DX81SDK_FULL.exe`: the DirectX 8.1 SDK, once a free download. 173,778,784 bytes, SHA-256
  `73f6791e0ae7f8a1d74f71d8ebe517a79c0cbf03fd344424696fd7a3816d2d02`: Microsoft's own old
  address, saved by the Wayback Machine on Jan 8, 2004:
  `https://web.archive.org/web/20040108202259id_/http://download.microsoft.com/download/whistler/dx/8.1/W982KMeXP/EN-US/DX81SDK_FULL.exe`. The download is slow (it can take 45 minutes). Any unzip opens it.
- `msvc700/`: the libraries and headers of Visual Studio .NET 2002 as first released (7.0.9466), commercial Microsoft software that is no longer sold. Use your own
  disc; libs.py knows the right files by size and SHA-256. (Ours were not taken from a disc: the second repository's README says where its copies come from.)

**For the small programs** (`package/`; START-HERE.md and `package/README.md` say what they are) more is needed. `--fetch` brings all of it. By hand:
- `msvc700/` as above, with the whole folder `Vc7`: MFC and ATL are in it.
- Visual Studio .NET 2003 (7.10.3077), commercial software too and no longer sold, for `drc.dll` only. Compiler, headers and ATL go to `toolchain/msvc7.1/`, folders `Bin`, `Include` and `MFC` (on the disc `Vc7/bin`,
  `Vc7/include`, `Vc7/atlmfc`). `Vc7/lib` and `Vc7/PlatformSDK/Lib` go to `toolchain/downloads/msvc710/Vc7/`.

| Library | Version | Proof |
|---|---|---|
| libcmt.lib, atls.lib, nafxcw.lib (MFC) and the imports of Windows in `checkdx.dll`, `CheckSpec.dll`, `sh4check.exe`, `SH4Config.exe` | Visual Studio .NET 2002, 7.0.9466; libcmt.lib the same file as for the game | linked with them the four files are Konami's, byte for byte |
| libcmt.lib (2,937,240 bytes), atls.lib and the imports of Windows in `drc.dll` | Visual Studio .NET 2003, 7.10.3077 | the same for `drc.dll` |

## What they change
| | without | with |
|---|---|---|
| `tools/link/final.py`: from our sources / from Microsoft / taken from the game | 86.4% / 0 / 13.5% | 87.2% / 11.7% / 0.9% |
| what is taken | libraries, import tables, pictures, resources, changes by hand, the header's odd fields | pictures, resources, changes by hand, the header's odd fields |
| `tools/link/konami.py` | a stand-in takes the libraries' place; which copy of merged functions the linker keeps means nothing | the linker works with the same libraries as Konami's |

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
