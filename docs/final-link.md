# The final link: building `SILENT HILL 4.exe` back from our objects

For somebody who wants to understand or change the link. Read [README.md](../README.md) and [docs/standard.md](standard.md) first: point 4 of the
standard is the test this page is about. To repair single files: [docs/how-to-make-a-file-ready.md](how-to-make-a-file-ready.md).

**"EQUAL" alone proves little.** A file of ours that does not fit is replaced by the original's bytes, so the program comes out equal even with a mistake
in our source (tried: one number changed in phenom_control.c, still equal). What counts is how many bytes are **built**, and that no file is lost:
`final.py` fails whenever a file of `src/` is not linked, and names it. It also fails when tools/link/ready.txt, the list of the files that were ready, is not there or lacks a file; only `final.py --accept` writes that list.

Words used here:
- **piece**: one section of an object file: one function, one constant or string, or one file's whole block of variables. The linker
  places whole pieces, never single variables. One address per piece is the whole layout of the program.
- **blob**: a stretch of the original program's bytes, handed to the linker as a nameless object, for everything we have no source for.
- **taken / built**: a byte copied from the original, or a byte that comes out of one of our objects.
- **ready**: a file whose pieces are all the game's, in the game's order, so that the linker puts them at the game's addresses by itself.

## In short

- **One command makes the program and compares it**: `python3 -I tools/link/final.py`. The original linker (LINK.EXE 7.0, through wibo) links
  all our files and the original libraries' members with `/DEBUG` in the game's order, the header is rebuilt the way the unpacking tool left
  it, the changes by hand are put in last. Result (634 files, all ready; 296 members of the libraries): `final.exe` **equals the
  game's file in all 2,793,472 bytes** (same SHA-256). 87.2% come from our sources, 11.7% from Microsoft's files, 0.2% the linker makes, and 0.9%
  (24,312 bytes) are taken from the original: two pictures and the title of a saved game between them, the resources (six error texts, mouse pointer, icon, version, manifest), the changes by hand, and what no
  link can give (some fields of the header and of the debug record). The count is strict, see "Counting".
- **Without the original libraries it works as well** ([docs/libraries.md](libraries.md) says what they are): then their bytes are taken from the original, 13.5% in all.
- Known, by that real link: given our objects in the game's file order, the linker puts every piece at the game's exact address: code,
  constants, variables, the C++ side groups, the libraries, and the import tables. The linker is not the problem.
- What keeps a file from being ready is listed per file by `tools/link/ready.py`, with the reason. At present there is none.
- Known: the program file we have is not the linker's output as it left Konami. A tool rewrote the header and the file layout, and
  someone changed 28 places by hand. Both are steps after the link, and all 512 header bytes come out right.
- **The complete link**: `python3 -I tools/link/konami.py` gives LINK.EXE every object as the compiler made it, and the original libraries
  in Konami's order, with `/DEBUG /OPT:REF /OPT:ICF`, and lets it decide everything. It says in one screen how far that agrees and lists every
  difference. **These come out by themselves:** every variable at the game's address (668 blocks with values, 351 without, 60 globals), the members of the
  libraries and all 144 imports in the game's order, every shared constant with the file that has it in the game. **One thing does not:** which of
  several identical functions the linker keeps (the same as Konami's in 107 of 217 places). Each other choice moves the code behind it, so byte by byte
  only 35% of the file is equal. See "What still differs in the complete link".
- Known, from LINK.EXE's own code and tests: **which of several identical functions survives the merging** follows from a list of ALL pieces the
  linker read, those of removed functions included, sorted by an unstable sort (see "What the linker does"). The rule gives exactly what the linker kept in 754
  of the 757 objects of the complete link. So Konami's choice comes out only with exactly Konami's list, and of the removed functions some are lost.

## The program file as we have it

`work/sh4.exe`, 2,793,472 bytes. Sections (address, real size of the bytes in the file):

| Section | Address | Bytes | What |
|---|---|---|---|
| header | file 0 to 0x200 | 512 | rewritten by a tool, see below |
| `.text` | 0x401000 | 0x1b5294 | code: the game 0x401000 to 0x575de0, libraries behind, side groups from 0x5b5a10; the last ends at 0x5b6290 |
| `.rdata` | 0x5b7000 | 0x1d302 | import address table, debug directory, constants, strings, debug record, exception tables, import names |
| `.data` | 0x5d5000 | 0xd2d76 in the file, 0xe09000 in memory | start-up lists, variables with values; from 0x6a7d80 variables without (not in the file) |
| `.data1` | 0x13de000 | 0x8d4 | float constants of the D3DX library (the Intel compiler names its constant section so) |
| `.rsrc` | 0x13df000 | 0x3d4b | six error texts, one for each language (`ML_ERRMSG`), mouse pointer, icon, version, manifest |

No relocation section (the program is fixed at 0x400000).

**The header is not the linker's**, and `tools/link/whole.py` (`rebuild`) makes it from the linker's, by these rules (each seen in the
game's header; with them all 512 bytes come out, 428 from the linker's header or by rule, 84 taken):
- The DOS part is the tool's own 64 bytes ("Win32 only!") in place of Microsoft's 192 with the 'Rich' record; the PE header follows at 0x40. Taken.
- File alignment 512 instead of 4096: header 0x200 bytes, each section at the next 512-byte line, zero bytes between.
- In the section table "size in memory" is rounded up to 4096, and "size in the file" goes up to the last byte that is not zero and 4 more: all
  four sections obey (the linker has the two the other way round). `.rsrc` alone keeps the linker's kind of numbers.
- Of the 16 directories only imports and resources are kept; the debug directory's entry is emptied though the record is still in `.rdata`.
- Five fields hold numbers no link of this program gives: the time of the link (0x41071f62, July 28, 2004), SizeOfCode 0x280000,
  SizeOfInitializedData 0x1f9200, BaseOfData 0x281000 (left over from the packed file, likely), and a checksum that is not this file's. Taken.

Who did it is not known (a copy-protection remover is likely; the first retail release was protected). In Konami's file every file offset
equalled the address (the debug record says its data is at file offset 0x1d2a8c, its address).

**The changes by hand**: `tools/hand-edits.tsv` (28 places, 122 bytes, the name of one import among them, and 4 stretches of new code in spare
bytes; [docs/hand-edits.md](hand-edits.md)). `coff.Exe()` gives every tool the program as
Konami built it, with those bytes taken back, exactly as `tools/match.py` does; the tools put the changes in as the last step and count
them as taken. One of those stretches begins right behind the last code (0x5b6290). The header counts its first 4 bytes to the section, but
only because of the unpacking tool's "4 more"; in Konami's file nothing stood there.

## How Konami linked it

| Setting | How it is known |
|---|---|
| LINK.EXE 7.0 | header (linker 7.0); `RSDS` debug record (new in 7.0) |
| `/DEBUG`, with a .pdb written twice | the debug record in `.rdata`; its "age" is 2, and linking again into the same .pdb gives exactly that (experiment) |
| `/OPT:REF` (unused functions removed) | 2,356 functions in our objects have no address in the game, because nothing there calls them; 1,680 of them are inline copies (`image.py` counts them, `work/link/report.txt`) |
| `/OPT:ICF` (identical functions merged) | 217 addresses stand for several identical pieces each; 0x401000, a lone `ret`, for 141 |
| objects given one by one, not as libraries | the files stand in alphabetical order of their paths; members of a library come in an order that follows from which names are still missing when the library is searched (experiment) |
| the libraries: kernel32, libcmt, user32, gdi32, advapi32, ole32, (oleaut32), d3dx8, d3d8, winmm, dinput8, dxguid, dsound, strmiids, strmbase, imm32, uuid | the complete link: with this order the libraries' code, constants and variables, the import directory, the table of names and the address table all come out in the game's order. What fixes each place, and what stays open: `ORDER` in `tools/link/libs.py` |
| behind our last file three of Microsoft's sample files: d3dfont.cpp, d3dutil.cpp, dxutil.cpp | see "What the libraries tell" |
| objects compiled `/O2 /GS` | proven by the function matching; `/O2` includes one-section-per-function, without which nothing could be removed or merged |

Not known: the exact command line (other options that leave no trace), and whether a few files had other compiler settings (the `// FLAGS`
lines; `work/link/objs.tsv` lists them).

## The order of the object files

Known from the code addresses of our files (`work/link/order.tsv`, made by `tools/link/image.py`):

0. one more file before all others, `src/pc/ps2_sys.c` (name ours). Known: the game begins with a lone `ret` (0x401000) and a
   `xor eax,eax; ret` (0x401010) in front of libvu0.c's first function, padded by the compiler; with the file linked first the complete
   link puts both there, and libvu0.c's functions behind them at the game's addresses. What the file held is a guess. Ours has the empty
   stand-ins for the functions of Sony's and CRI's libraries that the game still calls (the names the prototype has no source file for),
   and, parked, the empty functions whose own file is not known. See "The names" below.
1. the PC-only files, 0x401000 to 0x417df0 (our `src/pc`: libvu0, place_mark, d3d_device, screen_tex, gs_state, mem_copy,
   d3d_pshader, d3d_vshader, wait_screen, input, save_file, timer, save_data, sound..., movie, movie_graph, frame_time, options,
   main, md5, d3d_wrap, resource_cache, preload). Their names and borders are ours; the order is the game's.
2. `sglib/...`, 0x417df0 to 0x42ccb0, alphabetical by path: a folder's files first, then its folders. `sort/OT/sg_sot.c` and
   `sg_sotenv.c` stand last, behind `utility`: their folder had another name or place.
3. `sh4/...`, to 0x573810, alphabetical by path.
4. more PC files (our `kt_*.c`), 0x573a20 to 0x575de0.
5. three sample files of the DirectX SDK, of which nothing is left ("What the libraries tell").
6. the libraries, 0x575de0 to the end.

The same order holds in every part of the program: each file's constants in `.rdata`, its variables in `.data`, its variables
without values behind 0x6a7d80. Where one of our files breaks that order, the file is wrong, not the rule (the real link confirms
the rule). A file without code has no code address: the tools place it by the address of its variables, and among neighbors whose
variables have no known place by its path (likely, not proven: it rests on our file names being the developers').

**The 12 bytes.** The game's `.data` holds 0.49, 1.0, 1.4427 (ftoi_ofs, float_one, float_log2e of `sh4.h`) 555 times, from 0x5d5080 to
0x6a2bd4: once per object file that included the header, in link order. So each of these places is the start of one file's block, and
the game was linked from about 555 such objects plus those without the header (C++ files, a few table files). The tools use this:
- A file with only these 12 bytes has nothing in the code pointing at them. Its place follows by counting: if between two files whose
  place is known the game has exactly as many of these places as we have files, each file takes its own (`model.fit_order`).
- Where the count does not fit, nothing is placed and the run is a finding: a file of the game that we lack, or one of ours too many.
  `report.txt`, section "THE 12 BYTES", lists every run with the game's places and sizes, our files, code nobody has there, and the
  PS2 prototype's source files of that place.
- The next place ends a file's block. If the game's block goes on behind ours, the file lacks variables and is not ready.
- A file without code whose variables lie inside another file's block was part of that file in the game (a table it included).

## What the linker does

Each line says how it is known: **E** experiment with LINK.EXE 7.0 (small scripts in `tools/link/experiments/`, each says what
it asks and what came out), **G** seen in the game, **R** confirmed by the real link of our objects.

- Code: files in command-line order; inside a file the functions in the object's order (the compiler's order, see
  [docs/how-to-do-a-file.md](how-to-do-a-file.md)), each on a 16-byte line. The compiler pads each function to 16 bytes with `90`; where it does not
  (a function built without optimization, sgTEModelWorkAllocate), the linker pads with `CC`. E, G, R.
- A function nothing refers to is left out (`/OPT:REF`), and so is everything only it used. E, G, R. A block of variables is never
  left out, used or not: one unused 4-byte static in a file's data shifts all data behind it. E. And the compiler writes a static
  with a value from a header into the data of every file that includes it, even when its only user is an inline function that
  nobody calls. E. That is how the game's files all begin with the same 12 bytes.
- Things that many files have under one name (inline functions from headers, number constants `__real@...`, strings `??_C@...`)
  are kept once: the copy of the **first file in link order that has it**, at that file's place, even when the function that used
  it there was removed, and even when only library code uses it afterwards. E, G, R.
- A function that the game's linker made one with an identical one is not in the file that is compared. `final.py` therefore checks each by itself: its bytes, and where its calls and addresses lead.
- Identical pieces with different names are merged (`/OPT:ICF`): functions, and constant data too. **Which copy survives** is known
  (read in LINK.EXE at 0x448320, 0x448510, 0x485560 and 0x4491d0, and in MSVCR70.DLL's qsort; E: `experiments/icf_rule.py`, where an
  emulation names the survivor in 150 of 150 merged groups, and in 280 of 280 over all series tried):
  1. Every COMDAT piece of code or constants goes on a list of its group (`.text`, `.rdata`, ...) when it is READ: objects in
     command-line order, pieces in the object's order, library members when they are pulled in. Of a name many files have, only the
     first copy. Pieces that `/OPT:REF` removes afterwards stay on the list. Code named `_$E...` (start-up of C++ objects) is left out.
  2. The list is sorted with the C runtime's `qsort` by (number of links in the piece, size). The checksum the compiler writes plays
     no part. `qsort` is not stable: where equal pieces end up depends on the whole list.
  3. Among pieces with equal key the first one in the SORTED list that is alive survives; every later identical one is merged into
     it. Two passes (the default of `/OPT:ICF`), so that functions whose targets were merged can follow.
  So one piece more or fewer anywhere in the group can change the survivor of every merged group. G: the float 0.0 used all over the game is the
  copy at 0x5ce064 inside the C runtime's data. R (complete link with the original libraries): object by object the emulation gives exactly the
  functions LINK kept in 754 of 757 objects; the three others were not looked into. The same inputs give the same result every time.
- A function of a header that is written `extern __inline` is put into EVERY object that sees it, used or not (E: compiler test); plain
  `__inline` only where it is used. The linker keeps the first object's copy. So such a function stands with the first file in link
  order that includes its header: the fifteen option getters at 0x413c30 are misc_option.h's, kept in `src/pc/options.c`. R.
- Variables with values (`.data`): one block per file, in the order written in the source; blocks in file order, each aligned as
  its strictest variable needs. E, R.
- Variables without values of one file (`.bss`: statics, and anything written `= 0`): one block per file. Inside it the compiler,
  not the linker, decides: those without `=` come first in an order that depends on their **names**, those with `= 0` follow in
  the order written. All these blocks stand behind all `.data`, starting on a 32-byte line (0x6a7d76 becomes 0x6a7d80). E, G, R.
- Globals without a value and without `static` in a C file ("common"): the linker places each by itself, behind everything else,
  in the **reverse** of the order it first met them: the last file's first, and inside a file the reverse of the object's symbol
  list (which follows the names, `tools/order.py`). Each is aligned to its size rounded up to a power of two, at most 32. Only an object that
  gives the variable room counts as meeting it, not an `extern` line. E, R. G: `kt_scene.c`, the last game file, has the first one (0x13d6200)
  and `libvu0.c`, the first file, the last ones (to 0x13dc3fc); all 60 stand right in the complete link. C++ files have none. Behind ours stand the libraries' (0x13dc3fc to 0x13dd800): as if the linker had met them before ours. In the complete
  link that happens by itself, it is not known why; `final.py` and the stand-in get there by a first object that names them.
- Side groups (section names with `$`): all pieces named `.text$x` (C++ exception clean-up code) of all files stand together behind
  all plain code, then `.text$yc` and `.text$yd` (start-up and exit code of C++ static objects): 0x5b5a10 to 0x5b6290. E, G, R.
- `.rdata` is laid out as: `.idata$5` (the import address table, 0x5b7000), the plain part, `.rdata$debug` (the debug record,
  0x5d2a8c), `.rdata$r` (type information of C++ classes), `.xdata$x` (exception tables, 0x5d2b68; merged in without being asked),
  `.idata$2 $3 $4 $6` (import directory and names, 0x5d3524 to the end). The plain part begins with the debug directory (0x5b7280)
  and starts on a line as strict as its strictest piece: that explains the 24 zero bytes behind the address table (a 32-byte line;
  which piece asks for it is not known). E, G, R.
- `.data` begins with `.CRT` (the lists of start-up functions; `.CRT$XCU`, our C++ files' entries, at 0x5d5008), because the C runtime's
  objects ask for `/MERGE:.CRT=.data`; without that it is a section of its own. E. The plain part then starts on its strictest piece's
  line: 0x5d5080, so some piece asks for 64 or 128 bytes (likely; the lists may also be longer than we see).
- Which members of a library come into the program, and in which order. R (`libs.take` in `tools/link/libs.py` emulates it; the complete link has
  all 507 members in that order): the linker keeps one list of missing names, in the order in which the objects first name them (each object's
  symbol table from the start, which follows the functions as the compiler wrote them out), the program's entry last. It goes through the
  libraries in their order; for each it goes through the list from the start; a name the library defines brings the member in, and the
  member's own missing names join the end of the list at once. After the last library it begins again with the first, until nothing comes in.
- Imports. R (all 144 of the game come out, names, numbers and places): the directory lists the DLLs in the order of their libraries on the
  command line. The names stand in the order in which the linker took the imports, each DLL's own name behind its first batch; an import that only
  the libraries' members name comes in on the second time through, so the table has two rounds. **The address table** is the list of all imports ever
  taken, each DLL's end mark among them, sorted by the DLL's name (capitals first) with the C runtime's `qsort`, which is not stable. Imports
  that only removed functions named are thrown out afterwards, but they take part in the sorting: so the order inside a DLL's part shows how
  many of those there were, and where.
- `/DEBUG` with `/OPT:REF` leaves the layout of code and data alone and adds only the directory and the record. E, R. The record holds
  the .pdb's full path; ours is longer than Konami's `c:\usr\work\SH4_WIN32\exe\sh4_eu_retail.pdb`, see "The tools".
- A name given as a fixed number (absolute symbol) works for data addresses but comes out wrong by 0x400000 for calls. E. That is
  why the tools give outside functions as blobs at their real place, never as numbers.

## The libraries

Kept apart by point 5 of the standard. Which files they are, the proof of each version, and how a person brings them: [docs/libraries.md](libraries.md). Every byte of
library code, constants, variables and tables in the program is explained by them.

Where the game's own part ends: our last file's code ends at 0x575de0 (`LIBCODE0` in `model.py`), its variables with values at 0x6a2fa4 (`LIBDATA0`), those
without at 0x13d5128 (`LIBBSS0`): there begin code, 20 bytes and 8 bytes of fpinit.obj, the first member of libcmt.lib in the program. The libraries' C++
clean-up code begins at 0x5b5ab2, their constants at 0x5c9a08, their exception tables at 0x5d2d50.

### What the libraries tell

The linker takes a member of a library, and makes an import, in the order in which the objects first NAME them, and it does so before it removes the
functions nobody calls. So the order of the libraries' members in the code and of the names in the import table is a list of first uses that includes
Konami's removed functions. With our objects alone it was another list than the game's; `konami.txt`, part 4, shows every difference with the object of ours
that names the thing first. What the differences were, and what they mean:

- **c_dfDIMouse2, not c_dfDIMouse** (sure): the table of the mouse at 0x5adf00 is the one with eleven entries. input.cpp named the other one; no other check
  can see that.
- **Three sample files of the DirectX SDK stood behind our last file** (sure that they, or something with the same names in the same order, did): asinf
  (d3dutil.cpp), then strncpy (dxutil.cpp) are the last names our side asks the C runtime for, MulDiv (d3dfont.cpp) the last of KERNEL32, the number 2^32
  (dxutil.cpp) stands between our last constants and the C runtime's, and the fifteen or so functions of GDI32 they name turn the order of the address
  table right. The linker removed all their functions. Konami's version named one function of GDI32 fewer than the 8.1 SDK's.
- **movie_graph.cpp included Microsoft's real atlbase.h** (sure): GetACP, GetLocaleInfoA, GetVersionExA stand where atlbase.h's functions name them.
- **Input::open and Input::quit** (likely): DirectInput8Create is named before Input::init's tables, `delete` before `new`. With the two bodies as functions of
  the class, put inline into their only callers, the code is the same and the order the game's.
- **Not known, only what they asked for** (`REMOVED` in `tools/link/libs.py`): somewhere from d3d_device.c's last functions to input.cpp's programFolder a function, or
  several, with QueryPerformanceCounter, QueryPerformanceFrequency, sprintf, something like _isnan or _finite, and two more of KERNEL32 (likely
  OutputDebugStringA and InterlockedExchange): a measurement of time that writes its result as text. From sound.cpp to main.c a 64-bit
  multiplication; from the end of movie_graph.cpp to the start of main.c SetThreadPriority and GetCurrentThread: perhaps frame_time.c, which
  reads a number of ticks per second that nobody sets, perhaps a check of the processor's speed.

With these the 237 members with code, all 143 names and all 144 entries of the address table come out in the game's order. The evidence for them is that so few
lines do it, and that other lists left the address table at 12 to 142 of its 144 entries.

## The tools (`tools/link/`)

Everything works on a frozen copy of the sources (`work/link/frozen`, or `work/link-NAME/frozen` when `SH4_LINK=NAME` is set: one folder
per name), compiled with 2 jobs at low priority. Nothing writes into `src/`, `include/` or `names/`. A tool that cannot give its result
ends with an error and says "nothing is known"; a file the link never saw is never counted as ready.

```
python3 -I tools/link/final.py              # THE ONE COMMAND: copy, compile, link, rebuild, compare        -> work/link/final.exe
SH4_LINK=me python3 -I tools/link/ready.py src/sh4/game/room    # are these files ready, and why not          (docs/how-to-make-a-file-ready.md)
python3 -I tools/link/build.py              # copy src, include, names; compile what changed                -> work/link/objs.tsv
python3 -I tools/link/image.py              # every piece at the game's address, and all the findings       -> work/link/report.txt, image.exe
python3 -I tools/link/reallink.py --all     # a real link of every ready file (or of one folder: src/sglib/) -> work/link/real/all/
python3 -I tools/link/konami.py             # THE COMPLETE LINK: nothing given, nothing taken out; how far it agrees -> work/link/konami.txt
python3 -I tools/link/libs.py               # the original libraries: which are here and right                                 -> work/libs/
```
`final.py` and `konami.py` use the original libraries where all of them are here; `--no-libs` shows what they give without.

- `coff.py` reads object files and the program (as Konami built it, see above); `mkobj.py` writes object files (blobs).
- `model.py` is the shared knowledge: every piece of every object, the address the game has it at, and how that is known: a `// PC`
  line, links of ours in matching bytes that point at it, its bytes right behind the neighbor's, the count of the 12 bytes, or a line of
  `known.tsv` (pieces that only library code points at, or nothing; checked against the game's bytes at every start). Read its
  first comment. With the libraries their members are files too (`Unit.lib`), placed in the same way. `PICTURES` lists artwork inside the program (two Xbox `XPR0` pictures, 2 x 4,096 bytes at 0x5ff7a8 and 0x6007d0): game
  data, never source, never in git; the tools count it as taken under its own heading. Tables and compiled shaders are source.
- `removed.tsv`: numbers, two strings and an inline function that the linker kept from functions it removed and that nobody has. `model.py` puts them into
  the objects of the files they stand with.
- `libs.py`: the original libraries: where they are, the checks, strmbase.lib and the SDK's three sample files built from Microsoft's source, the order on the
  command line with the reason for each place, and `take()`, which works out what the linker takes from them. `lib_match.py`: the quick test of a version.
- `image.py` is **not a link**. It puts each piece at the address the game has it at and compares, then checks what a linker would need
  and writes `report.txt`: functions inside each file, each file's blocks, the 12 bytes and their findings, shared constants against the
  first file that has them, the globals the linker places one by one, and "WHAT THE BYTES OF .data ARE THAT NO OBJECT OF OURS GIVES":
  libraries, pictures, and the list of data still to write with address, size and the file it lies in.
- `reallink.py` is a link. Our objects go to LINK.EXE as the compiler made them, in the game's order, with blobs for everything else,
  also inside the side groups. Its first comment lists the four things changed in our objects first, and the reasons a file is left
  out. A file whose block stands out of the files' order is named once, as the culprit; the files behind it are judged without it.
- `whole.py` adds what the whole file needs (`reallink.py --all --whole`, used by `final.py`): `/DEBUG`; the import tables, which the linker makes from
  Microsoft's import libraries (two small objects make it meet the names in the order of the complete link), or, without them, the original's bytes
  under their real names; the resources; and `rebuild`, the header rules above. Two things it has to work around: (1) the linker's PDB writer wants
  one function of Windows' RPCRT4.dll that wibo lacks, so a stand-in is built from `rpcrt4.c` that hands out the game's own identifier; (2) the debug
  record holds the .pdb's full path, so the .pdb is written to a folder in /tmp whose name makes the path as long as Konami's (43 letters).
- `final.py`: see its first comment. Exit status 0 only when the file is made and equal, every file of `src/` is linked and all names are defined once; 1 when one of these is not so (it says which); 2 when not made.
- `konami.py` is the link as Konami did it: every object as the compiler made it, but for 22 small pieces (132 bytes) put into 8 of them (`removed.tsv`), the original libraries in Konami's order, `/DEBUG /OPT:REF /OPT:ICF`, names by names, the
  linker decides everything. Put in, counted and listed: what `removed.tsv` and `REMOVED` say of removed functions, the pictures and the resources, and, if there
  are any, the game's bytes for open functions. Where the libraries are not here, one stand-in object with their bytes takes their place. It reads the result from
  the linker's .pdb (every piece of every object with its place) and .map, adds no name to our objects, and compares only afterwards. Exit status 0 only
  when the file is the game's; 2 when no link was made. `konami.txt` has every finding in ten numbered lists, `konami.tsv` every piece.

**Counting.** Two counts, with different rules:
- `final.py` (strict, the one that matters in the end): a byte is built when it came out of the real link from one of our objects at the
  game's address; the same from a member of the libraries, or from Microsoft's source compiled here, counts as Microsoft's. The 4 bytes of a link
  count only when the linker itself put its target somewhere; where the tool had to give the address (a variable of a file that is not ready), they are
  taken. For a merged function the tool says which copy the game kept, and the linker where it stands: that counts. "linker": header fields, debug directory and filler that the linker or the rebuilding rules made without the original.
- `image.py` (every piece that has an address, ready or not): a link counts as built when its target's address is known from a `// PC`
  line or from at least two links of ours. It shows how much is written; it cannot show that the linker would put it there.

## Where it stands (634 files, all ready; 296 members of the libraries)

| Part of the file | Bytes | built | Microsoft's | linker | taken |
|---|---|---|---|---|---|
| header | 512 | 0 | 0 | 428 | 84 |
| code, the game | 1,527,264 | 1,527,072 | 0 | 75 | 117 |
| code, libraries and side groups | 263,344 | 445 | 262,208 | 620 | 71 |
| `.rdata` | 119,554 | 73,950 | 42,529 | 3,006 | 69 |
| `.data` | 863,606 | 834,572 | 19,782 | 1,016 | 8,236 |
| `.data1` | 2,260 | 0 | 2,260 | 0 | 0 |
| resources, filler | 16,932 | 0 | 0 | 1,197 | 15,735 |
| whole file | 2,793,472 | 2,436,039 (87.2%) | 326,779 (11.7%) | 6,342 | 24,312 (0.9%) |

`final.exe` equals the game's file in every byte; nothing that is built or Microsoft's is different. All that is taken: 15,691 bytes of resources (the
six error texts `ML_ERRMSG` 4,879, the mouse pointer 3,114, icon, version, manifest and the tables that list them), 8,192 of the two pictures and 44 between them (twice the string L"GAME DATA", a saved game's
title), 197 changed by hand and 40 behind the code section (26 of the 30 bytes of new code there, the other four being zeros, and 14 of filler behind it), 84 of the header (the unpacking tool's), and 64 of the debug directory and record (time, identifier, path of Konami's link).
`work/link/real/whole` holds what the linker got and gave. The numbers move with the sources: run the tools.

## The complete link: what it gives (with the original libraries)

| What | Result |
|---|---|
| names | all defined, none twice. (Without the libraries four functions of the DirectShow base classes are missing, which the game's linker merged into our empty ones) |
| kept or dropped (`/OPT:REF`) | the same pieces as the game. A few exception tables that the tool lists on both sides are identical ones it cannot tell apart |
| members of the libraries | 507 taken, 196 of them imports; the 237 with code in the game's order |
| import tables | all 144 imports; names, numbers and entries in the game's order |
| one name in many files | each with the file that has it in the game (19 numbers, two strings and an inline function by way of `removed.tsv`: "The constants of removed code") |
| variables with values | all 668 blocks at the game's address, and `.data1` |
| variables without values | all 351 blocks at the game's address ("The rooms") |
| globals the linker places one by one | all 60 of ours, and the libraries', at the game's address |
| code | 9,061 pieces both have; all but 3 right apart from the shift, 2 at the game's address |
| constants | 2,436; all right apart from the shift, 98 at the game's address |
| merged pieces (`/OPT:ICF`) | 217 places; the same copy kept in 107 |
| bytes, compared one by one | 35% of the file equal: nearly all of it variables |

How the last of the variables' blocks were settled: six blocks began on a 16-byte line in the game and asked for less in ours. In five a table of vectors was not
declared aligned; in front of player_battle_ax.c's `backwalk_angle_tbl` was one number too short. (The bytes can refute an alignment: a function that touches an
aligned variable aligns its frame.) libvu0.c's nineteen function pointers have their real names (`pfn_sceVu0MulMatrix` and so on, found by trying prefixes and
endings against the order; one chance in 19! that a wrong name fits). `pc_scratchpad` is defined in en_common.c (likely; one of the files between
game_tex_fog_scene_init.c and en_manage.c has it).

### What still differs in the complete link, and why

One thing, and all other differences follow from it: **which of several identical pieces the linker keeps.** The first two are the
lone `ret` at 0x401000 and the `xor eax,eax; ret` at 0x401010: the game keeps ps2_sys.c's, our link other files' copies, so everything behind stands 32 bytes
early, and so on at each of the 110 places. Compared place by place 3% of the game's code is therefore equal (50,199 of 1,527,264 bytes), and nearly all of that by chance: 107 bytes stand where they belong. The
shift apart 99.8% of the bytes of our files are right.

- The rule is known and gives LINK.EXE's own choice (see "What the linker does"). It works on the list of every piece the linker READ. Ours has all our
  functions, the libraries' members in the right order, the SDK's sample files, and Microsoft's real headers in movie_graph.cpp.
- What it lacks are Konami's functions that the linker removed and nobody has. That there are some is certain: `removed.tsv` lists what they left in
  eight files, `REMOVED` in `libs.py` the names they asked for. How many there are, how long they are and how many links each has is not known, and one more or
  fewer anywhere changes about half of all choices. 107 of 217 is about what chance gives.
- So the complete link can be finished only by finding those functions, not by a better tool. That is why `final.py` switches merging off and is told which copy
  the game keeps.

### The names

What each kind of name nobody defined turned out to be, and where it is now. Proven means: matching code of ours calls the address at the
place where the prototype calls that name, and `tools/match.py` finds our function's bytes at that address.

- **Empty on the PC, in the prototype's own file** (38 functions in 23 files; the calls proven, the file the prototype's word): `sgDma...` (6, sg_dma.c),
  `sfFrameSet...` (9, sf_frame.c), `sgMallocInit`, `sfObjFuncDummy`, `sfOtSendAll`, `sfSoundDataLoadSceneData`, `sfSysEnvClearDrawBufferAlpha`,
  `sgEMRender...Wait/InitVU0Part`, `sgSVRenderInitVUEnv/LoadVU1MicroProgram`, `EileenSpMakePacket`, `EnemySystemPutAway` and the other functions that
  are empty or give 0 in the prototype too. Each stands at the prototype's place in its file, with `// PC 0x00401000` or `0x00401010`.
- **Merged into an identical function of another file** (16): `sgEMModelSet.../...` (6, sg_emmodel.c), `sgSVModelSetModelData`, `EventInstSetEventNumber`,
  `EventInstSetVal`, `sfAllocateListTop`, `sfMenuGetTop`, `SupportParticle_OrgData`, `Room302EntranceOpen`, `EnemyObjCommitSuicide`; and two that only
  go on to a neighbor and so became the same code: `EnemyObjDrawCommonHandle` (EnemySystemPrepare), `EnemyEDClCheckLastCollidePlayer`. Written as
  the prototype's instructions have them, with the merged address above each.
- **Files that hold nothing but merged functions**: sf_printf.c (`sfPrintfEXT`) and sf_overlay.c (three functions). Both without the three numbers of sh4.h (the count of the
  12 bytes leaves no room) and WITHOUT `// PC` lines: a file with nothing but merged functions has no place of its own in the code, and
  `model.link_order` would take the merged address for one (sf_printf.c would then stand before libvu0.c). Its path places it.
- **A wrong name where it was used** (the prototype's calls at the same places settle it): adx_main.c's 0x569900 is `adxInitWarm`, and WinMain's two
  empty calls are `adxSoundInit` and `adxSoundInitWarm`; CRI's functions are `ADXM_SetupThrd`, `ADXM_SetCbErr`, `ADXPS2_SetOutputDebugLevel`,
  `ADXM_ExecVint`, `ADXPS2_GetNumDataSjtmp`, `ADXM_Lock`, `ADXM_Unlock`; main.c's `sfFrameSetDispFrame` was `adxFileThreadClose`; doorfunc_mz.c's
  three messages are `MsgWater0_281_01` to `_03`.
- **Sony's and CRI's libraries**: `src/pc/ps2_sys.c`, the file at the start (see "The order of the object files", 0). 29 functions whose calls are
  proven, and six `sceSif...` that only removed code calls (what they give is our choice).
- **Parked in ps2_sys.c, own file not known** (a guess each, marked there): Konami's `ktMtapBusy`, `ktpoiPadSetActuater`, `ktpoiPadQuit`; the PC's
  own `pcEmpty`, `deviceEmpty`, `sysError`, `pcSoundSetOutput`, `waitScreenNeeded` (names ours); `xbSaveMakeRoom`. `ktGetSceneContext` is in
  kt_scene.c, the other five `xbSave...` in save_data.cpp.
- **ATL's keywords**: the game's movie_graph.cpp included ATL's atlbase.h, and with it eight constants of ATL's registry script reader: eight
  pointers at 0x5b7534 and the strings "Delete", "NoRemove", "ForceRemove", "Val", "B", "D", "M", "S" behind them, 84 bytes that shifted every
  constant behind them. They are in include/pc_dshow_base.h (certain: all 84 bytes and their place come out of the link).

Two things the tools cannot be told: `tools/link/known.tsv` names a piece by its name, so a nameless block can only be
placed while its file has no second one (movie_graph.cpp's line says so); and a file whose only `// PC` lines are merged addresses gets a
place in the code it does not have.

### The constants of removed code

A constant stands with the first file in link order whose object has it, even when the linker removes the function that used it. So a
constant that the game has earlier than our link shows code in that file that we lack. `python3 -I tools/ps2_const.py <upper half> <path>`
lists the prototype's functions that load a given number.

- **Settled, likely:** 16.0, 1/16, -1.0 (0x5b72a0), right behind libvu0.c's 1.0. Sony's library has exactly three functions that need them,
  in this order: sceVu0FTOI4Vector, sceVu0ITOF4Vector, sceVu0DropShadowMatrix. They are written in libvu0.c (the third from the prototype's
  instructions) and the object now has the game's four numbers in the game's order. No other proof: gs_state.c could have held them too.
- **Not in the prototype, so no source can be written for them.** They stand in `tools/link/removed.tsv`, and the tools put them into the objects:
  - -0.99999, 0.99999, 1e-5, then 2.0, pi and 0.5 (0x5b79c4 to 0x5b79e0) are sg_interp.c's: they stand around that file's own 1/4096 and
    1/32768, and the game also has a copy of the header's sgVectorScale (0x41b560) among that file's inline functions. So the
    PC's sg_interp.c had functions for quaternions (the three limits are those of sgQuatFromVertices) that the prototype's file, all 20
    of whose functions we have, does not.
  - 65536, 4095, 6, 32768, 80, 1/128, -1000, 160 (0x5b7ae8 to 0x5b7b07) belong to one of the files between sg_emrender_ot.c and
    model3_vu1.c. Of the prototype's functions there only model3.c's MakeParams loads one of them (4095), and the PC's MakeParams is new.
    32768 is in no object of ours at all.
  - -300 (0x5b7d04): step.c, the lost file before it, or electric_chair.c's first. 460 (0x5b7ea8): game_light_fog.c's last, or
    candlestick_fire.c, cut_particle.c. 40 (0x5b7f90): smoke_rising.c's last or spark_smoke.c's first (the prototype has 40.0 in
    SmokeRising_FromRichard_bd15, but only as a value it stores, which leaves no constant). 330 (0x5b7fe0): water_ripple.c's last or
    eil_anime.c's first. 320 (0x5b8bf4): one of nine enemy files. None of the prototype's functions of these files loads the number.
  - An empty string and "(null)" (0x5c91fe, 0x5c9200): something in one of the last five files that writes text as printf does.

### resource_cache.cpp: the piece kept and the piece dropped

`konami.py` reports a few pieces of this file as kept or dropped, but they are neither. The reports come from merging, and from how `konami.py` reads its own result: it matches the linker's list of pieces with the
object's sections by size and checksum, in order, and identical pieces have the same checksum.
- "Kept: `??_Glength_error`" (32 bytes): the game has this function, at 0x416910, between the two constructors of logic_error. Only the
  class's table of functions points at it, under its weak name `??_E`, so no link of ours showed the address. It is in `known.tsv`.
- "Dropped: an exception table" (36 bytes at 0x5d2c58): the file has eight such tables with the same bytes, two for the constructors of
  logic_error and six for functions that throw. The game keeps the first of the two and one of the first three of the six; our link keeps
  the second of the two and one of the last three (read from the linked program: the handler at 0x5b5a80's place points at it). The
  same number of pieces, other survivors.
- "Kept: `~_Tree<Texture8>`" (48 bytes), which comes and goes from run to run: `_Tidy`, `~_Tree`, `~map` and `~ResourceList` of one kind are
  the same code; the game keeps the last of the four, our link an earlier one.
So what is left in this file is which copy survives, and a tool that cannot tell identical pieces apart.

### The rooms

Every place among the game's variables without a value that no object of ours filled, and what fills it. `tools/link/rooms.py` lists such places with
all references into them (none is left; one that comes back is a mistake). A room says only how many bytes there were and between which files.

**Known.** The prototype has the variable in this very file, and its size, its type and the place its name gives it (`tools/order.py`) all fit:
- `cam3_work` of camera_3ldk_work.h, 128 bytes, in game_camera_3ldk_evnt.c, player_3ldk_ui.c, player_battle.c. The files that include that header are the ones that have it in the prototype.
- sd_heap.c: its three variables are the 416 bytes. SoundLoadPartition_BGM_SE's two tables in adx_file_partition.c (1,776).
- eil_sub.c: `ce_work` began 512 bytes too late: `fr_buffer` and `tex`, which only the PS2 used, are still in front. eileen_special_texture is a global behind it.
- `c_anim` in player.c and player_normal.c.
- Inside blocks: `poly` of HandlingInfoDisp (misc_itembox.c), `memo_step_flag` (misc_map.c), `item_flag_tbl` (misc_itemmenu.c).
- `actdata` and `zero_press` of kt_libpad.c, with the table `actuater_kind_table`: both copies of that library in the prototype have them.
- `boot_status` of main.c, the 16 bytes at ecb200 (they were four numbers of ours, `setting_200` and so on): the prototype's BootStatusInit sets the same
  four fields in the same order, and DataPathType reads the fourth, in both programs.
- 6a2fa4, 8 bytes with values behind d3d_state_names.c's tables: the C runtime's `_fltused` and `_ldused`, read in the original libcmt.lib.
- Not rooms, only our order: resource_cache.cpp's six lists, misc_map.c, misc_itemmenu.c, save_main.c.

**Likely.** Name, file and place are the prototype's, but something had to be assumed:
- `func_table` of model_func.c: 256 bytes, its size exactly. So the file that stood there is model_func.c, not model_ot.c.
- `gofu_monsho_alpha` and `cross_obj` in ev_3ldk0_okimono.c, miscTitleNotice's two statics at the end of misc_title.c: 8 bytes each time, exactly. But the
  next block begins on a 16-byte line both times, so an aligned variable there would explain the room too, and the bytes do not refute it.
- `texture` of specularmapping.c: 1,024 bytes on a 16-byte line; 4,096 on the PS2, so the element is a guess.
- misc_movie.c's four statics are together the 28 bytes. sd_trg.c's three variables fill the 192 bytes if its two numbers are `int` (`short` in the prototype).
- `cambd_color` of game_camera_base.c: 16 of the 36 bytes there.
- `pc_scratchpad2`: the place is proven; that all 0x40000 bytes belong to it is not, and that place_mark_lost.c has it is a guess.

- `environment` of kt_libpad.c, 16 bytes (13d4b14): the pad library's address, number, semaphore and flag. Both copies in the prototype have it and
  nearly every public function uses it; without a value it stands first in the file's block, which is this place. No code of the program shows it.
- The **kind** is likely, the name is not known: ecb1d8 (8) and ecb1e8 (24) in frame_time.c, more 64-bit times (`ticks_per_second` is read and never set, `frame_limit`
  is set and never read, so functions of this file that measured and waited were left out); 13cce20 (16) and 13cd668 (100) in adx_main.c, the two statics of a
  third function beside SetupHostFileSystem and SetupDVDFileSystem, for another device (both sizes are exactly the first one's); 1092318 and 1092398
  (120 each) in misc_result.c and 1084a80 (120) behind demo_event_fr.c, pictures (`sf2dQuad`), by the size and by what these files do.

**Only the room is known** (46 places; a placeholder `unused_<address>` stands there). What could be found out about each: how many bytes, between which files, and what it was
not. The second number is the least that fits: the next file's block begins on a line of 4, 8 or 16 bytes, so the end of a room may be filler.

| Address | Bytes | Between | Remark |
|---|---|---|---|
| 6a7d80 | 5 to 8 | the start and place_mark.c | the first memory of all; ps2_sys.c, libvu0.c or place_mark.c |
| 6e8dbc | 5 to 8 | d3d_device.c, screen_tex.c | |
| 6e8dcc, 6e8dd4, 6e8dec | 4, 12, 4 | inside screen_tex.c | perhaps one structure with their neighbors |
| 6e8e58 | 25 to 28 | d3d_pshader.c, d3d_vshader.c | seven numbers, as many as there are pixel shaders; may be chance |
| 6e8e78 | 13 to 16 | d3d_vshader.c, wait_screen.c | |
| 6e8e8c | 5 to 12 | wait_screen.c, input.cpp | |
| ecb19c | 4 | inside movie.cpp | |
| ecb1b8 | 17 to 24 | movie.cpp, movie_graph.cpp, frame_time.c | if it is frame_time.c's: three more times |
| ecb214 | 4 | inside main.c | not `idle_count` of the prototype's SoftResetCheck: a static of that function would stand behind movie_path, which the file's first function uses |
| ed7508 | 9 to 16 | sg_polygon.c, sg_polypool.c | |
| f28f50 | 17 to 32 | sg_emrender_vu1.c, sg_svmodel.c, sg_svrender.c | |
| fce6a4, fce6ac | 4 each | inside eileen.c, among the statics of EilFollow_LAST | |
| fce6b8 | 1 to 8 | eileen.c, eileen_event.c | |
| fd1980, fd1988 | 4 each | inside event_main.c | |
| fd5c80 | 3,585 to 3,600 | game_3ldk_lost.c, game_access.c, game_another_lost.c, game_anotherworld.c | not game_3ldk.c's, whose block stands on a line of 4 |
| fd6b28 | 73 to 88 | game_anotherworld.c, game_building.c and its two lost neighbors, game_common.c | |
| 1076c90, 1076cd0 | 12, 1 to 16 | inside game_demo.c | |
| 107a090 | 261 to 264 | game_item.c, game_laststage.c, game_mapset.c, game_misc.c | |
| 107be44 | 4 | inside game_pad.c | |
| 107c078 | 1 to 4 | game_peep.c, game_result.c | |
| 107c138 | 17 to 24 | game_water.c, playing_info.c | |
| 1084a50 | 17 to 20 | game_camera_base.c, three files, demo_event_bd.c | behind `cambd_color` |
| 1084b78 | 1 to 4 | demo_event_ie.c, demo_event_mz.c, demo_event_rl.c | |
| 108d010 | 1,713 to 1,720 | message_load_lost.c, misc_frame.c | not message_load.c's (line of 4). Ten times a MessageHandleWork; may be chance |
| 108eb50 | 8 | inside misc_itembox.c | |
| 108f974 | 9 to 12 | inside misc_keyconf.c | five functions of the prototype that the PC lacks stood there |
| 1090bdc | 4 | inside misc_memo.c | |
| 1092250 | 9 to 16 | misc_option.c, misc_option_lost.c, misc_result.c | |
| 10a18f0 | 1 to 16 | player_3ldk_ui.c, two files, player_another_ui.c | |
| 10a3340 | 1 to 16 | player_battle_general.c, player_battle_gun.c, player_battle_hit.c | |
| 1236d88 | 113 to 120 | sf_step.c, font_dic.c | the size of a picture, and of two lists of 15 steps |
| 137fa28 | 1 to 8 | sf_filter_grayclut.c, three filters, sf_filter_noise.c | |
| 13cdc2c | 5 to 20 | sf_sound_data.c, sf_sound_sh3.c, sound.c | |
| 13cdd40 | 4 | inside sound.c | certain that it is a variable of its own: see the file |
| 13d1a1c, 13d1a58, 13d1a70, 13d1aa8 | 4 each | inside save_main.c | |
| 13d1ae8 | 1 to 8 | save_main.c, sf_file_systemload.c, sf_filepath.c | |
| 13d29f8 | 8,473 to 8,476 | sf_fileread.c, kt_intersect.c, sf_filetable.c, sf_overlay.c, kt_vu0.c, kt_libpad.c | in the prototype the library kt has nothing larger than 24 bytes without a value. Silent Hill 2's kt has two buffers of 4,096 and their 20 bytes in one file (sh_kt_vif0pkbuf.c); that would leave 264 bytes, and nothing on the PC shows it |
| 13d4b38 | 1,513 to 1,520 | kt_libpad.c, kt_clamp.c, kt_scene.c, kt_scene_lost.c, d3d_state_names.c | a placeholder in d3d_state_names.c: without it the libraries' memory stands too early in the complete link. Not the C runtime's (its first memory is 13d5128). Five times the 76 render states of d3d_state_names.c; may be chance |

**Why these cannot be found out**, each point looked at for every room:
1. *The program.* Every four bytes of code, constants and data were read as an address: none leads into a room but the ends of loops over the array before it
   (6e8dcc, 107c138) and a few chance numbers. Where the prototype has the variable before a room, it is no larger there. What used the memory was left out
   by the linker, with its constants and strings.
2. *The prototype.* Its debug data names every variable of these files, also those its own linker threw away. Each is in our sources, or its size or its name's
   place (`tools/order.py`) speaks against the room; only sf_overlay.c's `overlay_work` (16 bytes) could be a part of 13d29f8. So the rooms are variables the
   PC version added, or of files the prototype does not have.
3. *The rule of names* only tests a name. With one free place several names of a hundred fit by chance; it proves something only where many variables stand in a row.
4. *Other games and builds* (public pages). Of Silent Hill 4 only the E3 prototype is known with names; nothing for the PC or the Xbox. The
   decompilation of Silent Hill 2 and 3 (github.com/dreamingmoths/memory-of-alessa, names from Silent Hill 2's own prototypes) has the library kt and a sound
   driver with other files; its variables of kt are `vif0_pkbuf`, `vif1_pkbuf`, their buffers and `kt_unit_matrix`. sglib and the sf_ files are not in it.
5. *Libraries.* The C runtime, D3DX and the DirectShow base classes have their memory from 13d5128 on, as far as the original files' members could be placed.

**Is it true that the game never uses them?** Tested by trying to refute it: by the game's own instructions, not by our source.
Result: no way into any of the 53 was found. `tools/link/room_reach.py` says it again for each room in one line, and fails if it stops being true; its first lines
say how it works, `--test` shows that it finds planted mistakes (a room named by an instruction, one in a table, an index one too high, a memset too long, a length too
long that is handed to a function, a function changed after it was read: all six reported). What was looked at, all 7,860 pieces of the game's code with no byte left out:

| Way in | How it was tested | Result |
|---|---|---|
| a room named directly | every value in the program that is an address in a room; also negated | the ends of two loops (6e8dcc, 107c138), else chance |
| **an index or a pointer that runs over from a neighbor** | The numbers followed through the machine code: 29,000 accesses with an address that the code makes, loops, pointers that walk, and what a called function does with an address it gets. A room's neighbors are the three nearest variables on each side and all within 256 bytes | 3 rooms need nothing but the code (6a7d80, 10a18f0, 13d4b38). For 50 at least one neighbor has an index that comes from memory or a file: 64 variables, read one by one in the source and, where the limit is data, in the game's files; each with its reason in `tools/link/room_reach.tsv` |
| sizes: memset, memcpy, `rep stos/movs`, copies of structures, ReadFile, what Direct3D and Windows fill in | the same run; the lengths are followed too, Direct3D's from d3d8.h | none reaches into a room; 4,400 of 16 bytes or more at once end inside their variable. No structure beside a room is declared too small |
| buffers that hand out memory, addresses made with `and`, tables addressed from before their beginning | every variable whose address is kept in memory and that ends less than 1,000 bytes before a room, and the packet buffers, read in the source | none reaches a room. The table before its beginning is mes_v in sf_message.c; the letter code is checked first |
| the start and the end | the start-up code, everything that names an edge of the memory, the save file | The runtime only walks its lists 5d5000 to 5d5040; Windows clears the memory. The save file copies whole variables, its checksum goes over a copy |
| code added later by hand, and the libraries | the five new pieces of code read like the rest; every address in the libraries' code | they name miscOption's bytes 1091ae6 and 1091af0, no room |
| GOG's d3d8.dll, dinput8.dll, dshow.dll, and CheckSpec.dll, drc.dll, checkdx.dll | every number in their instructions that is not one of their own addresses, as an address and counted from the program's start | none lies in a room, and no instruction reads or writes at a fixed address of the game; what falls among the game's addresses are other numbers (colors, flags) |

**Nearly used.** Six places where a room would be hit if the game's data or a limit were other than they are. They explain nothing about what stood there, but this is
where a change of the game (more sounds, other models) would write into a room:
- 13d29f8: `sfFileGetTblDataFromID` has a second table of files, file_tbl, for file numbers with bit 27 set, and room for 64. A number from 85 to 791 there would read the
  room. No file number in the program has the bit, and nothing fills the table: what filled it was left out by the linker. That something for it stood in the room is a guess.
- 137fa28: the points of the 2D drawing (`vertex_array`, 200 bytes in front) have no limit at all. The 10,008th point of the second list would hit the room; at most 4,800 come.
- ecb19c, ecb1b8, ecb1d8, ecb1e8, ecb214: a 61st sound effect at once would lie over all five. The sound engine checks the limit of 60 each time.
- fd5c80: a sixth open pipe in the water prison; the code checks a limit of 4. fce6a4: a model of Eileen's weapon with 13 hit shapes; the seven have one or none.
- 1236d88: jobs nested 16 deep (`sfStepPush`); every way out of all 30 functions gives its level back, and the deepest is 5.

**What stays open.** (1) 672 pairs of function and variable in the whole program have an index without a limit in the code; those that are no neighbors of a room were not read.
Such an index would have to jump over everything between. (2) Pointers that stand in memory (objects, the big heap) are not followed: a wrong or outdated one can hit
anything. (3) The 64 reasons were read, not computed. (4) What Windows and the DLLs do with an address goes by their documentation. So: no use is intended by any code of the game,
and none is reached by a mistake near a room; a stray write from far away can only be seen while the game runs.

**The test with the running game** is prepared, not done: it needs Windows. `python3 -I tools/run-test/build.py` makes `build/run-test/rooms_watch.exe`; how to use it stands in the first
lines of `tools/run-test/rooms_watch.c`, written for non-programmers. It starts the game, puts a mark into every room before the first instruction and says when one
changes; in its second test the processor stops at the instruction that reads or writes one. Its own steps were tried with a stand-in for the game (`--test`). It proves use, never disuse:
only what was played was tested.

## What is left

Nothing that a tool could do. All 634 files are ready. The complete link differs only in which copy of identical functions is kept ("What still
differs in the complete link"), and that depends on functions nobody has. Settled on the way: mouse, pad_config and pad were one C++ file (`input.cpp`); the pixel and
the vertex shaders two.

What can never come out of our link and is put in from the original: the time of the link (header and 0x5b7284), the identifier and the
path in the `RSDS` record (0x5d2a90, 0x5d2aa4), the five header fields named above, the DOS part, the changes by hand, the pictures.

## Only likely, or not known

- Merging: the rule is known (above). Not looked into: 3 of 757 objects where the tool sees another sequence of functions than the rule gives.
  Names and paths play no part; the number of links, the size and the place in the list do.
- Which version of the SDK's three sample files Konami had: one function of GDI32 fewer than the 8.1 SDK's (`FEWER` in `libs.py`).
- A place given by counting the 12 bytes, or by a file's path, is an inference: sound if our file names and their order are the game's.
  Two wrongs in one run can cancel out (a file too many and one too few). The real link cannot tell: every file's 12 bytes look the same.
- Which piece asks for the 32-byte line at the start of `.rdata`: one of the libraries', and none that is in the program (an empty or a removed one). The
  64-byte line in `.data` is asked for by D3DX's math.obj (0x6a6ac0).
- Whose the 1,520 bytes of memory at 0x13d4b38 are, and what stood in the other rooms: "The rooms" above says what was examined.
- Which file the two pictures at 0x5ff7a8 and the two strings L"GAME DATA" between them belong to: they stand between input.cpp's
  variables and sound_pack.cpp's, so it is save_file.cpp, timer.c or save_data.cpp.
- What the unpacking tool was, and where its three odd header numbers come from.
- Whether the PC files at the end (`kt_*`) and the first group were folders of the same project or separate; only their place is known.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
