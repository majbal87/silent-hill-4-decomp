# Where it stands

**In short**
| | Functions of the game's own code | The whole file | How much of the file comes from the game's source |
|---|---|---|---|
| **PC** (`src/`) | all 7,937 match, four of them only with a number of declarations that nobody knows any more | equal in all 2,793,472 bytes | 87.2% (81.2% without the 217 compiled shaders, 167,996 bytes, which stand in the source as readable machine code) |
| **Xbox** (`xbox/`) | all 7,853 match | equal in all 3,334,144 bytes | 67.8% (63.1% without the graphics chip's programs, which a script wrote out of the file) |

**Microsoft's library code** in both programs, decompiled and kept in the second repository (`libs/`; [README.md](../README.md#build-it-with-the-library-source) says how to get it): in the Xbox program all 1,820 functions match, in the PC program 1,067 of 1,142 are proven by their bytes, and the other 75 are written and tested by behaviour.
- 167 of the 1,067 are not decompiled: they are Microsoft's own published source of the C runtime, compiled from the files in which it was published.
- The 75 are all in eight files of D3DX that Microsoft built with Intel's compilers: its fast mathematics for processors with SSE (four files) and SSE2 (four). Microsoft's compiler gives other bytes for such code. So they are written as C that does the same (`libs/pc-by-behaviour/`), 56 whole functions, which the judge counts as 75 entries;
  each was called with the same inputs as Microsoft's, 200,000 of them (the two that only fill a table: once). 54 of the 56 gave the same in every bit. The two versions of `D3DXQuaternionRotationMatrix` (`sse_` and `sse2_`) differ in the bits of a NaN, in 29 and in 26 of the 200,000 inputs, and in nothing else. They are in the PC program and are chosen while it runs: the first time D3DX's mathematics is
  used it asks for the processor, and takes them on one that has SSE2 or SSE and no 3DNow! (`libs/pc/D3DX8/math/cpudetect.cpp`). Plain versions of most of them match by their bytes (`libs/pc/D3DX8/math/d3dxmath.cpp`), because D3DX has those too, for all other processors.
- With this source in place of Microsoft's files, both programs come out equal as well (the PC's with the bytes of the 75 from Microsoft's library file): 98.37% of the PC file and 85.63% of the Xbox file come from source (`tools/link/complete.py`, `tools/xbox/link/complete.py`).

The rest of this page is about the PC version. The Xbox version's own page: [xbox/README.md](../xbox/README.md).

## The three measures of the PC version
What each command does and how to run it: [README.md](../README.md#the-three-checks), "The three checks".
1. **Functions** (`tools/match.py`): all 7,937 functions in the sources that have an address in the program have its bytes, with every call and address right. Among them four **ties**, functions whose bytes depend on how many declarations the headers in front of them hold, not on their own text. The
   ties count as open even when they come out right ([docs/open-functions.md](open-functions.md)). Today's numbers, in functions and bytes: [docs/progress.md](progress.md).
   The 7,937 stand at fewer places in the program, because its linker kept one copy of functions with the same code. In six of them some bytes were changed by hand after
   Konami and are compared with bytes we put back by inference: d3dListModes, screenSizeApply, GamePlay, optionNScreenSizes, sfCameraInit, and sgScreenWindowAspect,
   where that is 22 of 23 bytes, so it cannot be proven at all ([docs/hand-edits.md](hand-edits.md)).
2. **The careful link** (`tools/link/final.py`) makes `SILENT HILL 4.exe`, equal in all 2,793,472 bytes. All 634 files are ready and linked: 87.2% of the bytes come from
   our sources, 11.7% from Microsoft's own library files ([docs/libraries.md](libraries.md)), 0.2% the linker makes. 0.9% (24,312 bytes) is taken from the original: resources
   (15,691), two pictures and the title between them (8,236), the changes by hand with their new code (237), and what no link can give (148: the unpacking tool's
   header fields, the time, the identifier and the .pdb's path of Konami's link). Without the library files their share is taken as well (13.5%).
   Equal alone proves little, because what does not fit is taken from the original: the shares, and that no file is LOST, are what counts.
   **The contents of the tables are proven here:** match.py compares only those whose place it can find ("place not known" counts the others).
3. **The real link** (`tools/link/konami.py`) links everything the way Konami did, with the same libraries, and lets the linker decide. These come out by themselves at the game's
   address: all variables (668 blocks with values, 351 without, 60 globals); and in the game's order: all members of the libraries and all 144 imports. In the code and
   constants one thing alone differs: **which copy of identical functions the linker keeps.** It keeps the same as Konami's in 107 of 217 places, and each of the others
   moves what stands behind it, so byte by byte only 35% of the file is equal. The choice depends on the list of ALL functions Konami's linker read, the removed ones
   included, and some of those nobody has ([docs/final-link.md](final-link.md#what-still-differs-in-the-complete-link-and-why), "What still differs in the complete link").

**What no check can see:** names and comments, and the 66 functions in `src/` that are not in the program because nothing there uses them. Also which of several functions with the same bytes is called at a place: the
linker kept one of them, so the program shows only that one of them is called; which one rests on the prototype or on our choice. Names rest on the prototype or are ours ([docs/our-names.tsv](our-names.tsv)); all comments are ours.

## What is left
- Four ties: sfOtPacketBufferFix, sgEMRenderOtPacketBufferFix, EnemyTwinsControlEscape, EventObjConstruct. The compiler's rule is known, and with it that what they depend on (how
  many names Konami's headers held, by the remainder of 64) is not in the program: [docs/open-functions.md](open-functions.md). No other function is open.
- Forms that match although nobody can say the developers wrote them so: [docs/stand-ins.md](stand-ins.md). Variables of which only the space they fill is known: the
  `unused_<address>` placeholders.
- In the shared headers every name stands once, in the header of its file ([docs/how-to-do-a-file.md](how-to-do-a-file.md#structures-and-headers), "Structures and headers"). Small open
  questions: [docs/to-settle.md](to-settle.md).
- Some numbers that stand for a thing have no name yet (in both versions the same but for a few): 7 event flags in the code and the scenes' lists (the tables of the event flags not counted); 21 of about 2,500 `case` labels in 8 of the
  about 570 `switch` statements over a step; 3 sounds in calls. Of the 7,459 `case` labels of the PC source 803 are plain numbers; 313 of these are the numbers of streams in `sd_merge.c`, which the PC never reaches, and
  78 are scenes in `misc_mapdata.c`. A data file has a name, `FILE_x` (`include/sys_storage_files.h`); the parts inside a file are numbers: `ARC(FILE_x, n)` stands about 3,600 times in each
  source, and what part n holds is said only where a macro or a comment says it.
- Functions that the linker removed and nobody has. What they left is listed: numbers and texts in `tools/link/removed.tsv`, names they asked the libraries for in
  `REMOVED` of `tools/link/libs.py`. Whoever finds one of them (another version of the game, another prototype) can take its line out.
- `goto` stands 80 times in `src/` and 81 times in `xbox/src/`, and 127 and 133 times in the library source (`libs/pc`, `libs/xbox`; the statements `goto name;`, comments left out). The 80 of `src/` were each held against the prototype: 74 are the developers' own, 3 are the vector unit's jumps, 3 are needed by the bytes ([docs/stand-ins.md](stand-ins.md), the row "`goto`: 80 in 17 files"). `xbox/src/` has as many in each of the same 17 files, and one more in `save_main.c`, marked `MATCH:`. For those of the libraries nobody has checked whether the bytes need each one.
- The PC source and the Xbox source are two copies of nearly the same code (`src/`, 217,325 lines; `xbox/src/`, 213,950 lines). One source for both is not begun.

## Where to read on
- [docs/standard.md](standard.md): what "done" means. [docs/how-to-do-a-file.md](how-to-do-a-file.md): the habits of the compiler, by subject. [docs/solved-functions.md](solved-functions.md): how
  the hard functions were solved.
- [docs/final-link.md](final-link.md), [docs/how-to-make-a-file-ready.md](how-to-make-a-file-ready.md): the link. [docs/how-to-do-events.md](how-to-do-events.md): the levels' events. [docs/tools.md](tools.md): all tools.
- [docs/hand-edits.md](hand-edits.md): what somebody changed in the program after Konami. [docs/file-map.md](file-map.md): which file stands where.
- `tools/compiler/`: altered copies of the compiler that print why it orders instructions, assigns registers and inlines functions as it does (they never prove a match).

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
