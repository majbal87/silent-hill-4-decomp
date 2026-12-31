# The whole Xbox program from source, the libraries included

Read [whole-file.md](whole-file.md) first: it says how the game's part is linked. This page is about the next step, `tools/xbox/link/complete.py`, which needs the library source in `libs/` (`README.md`, "Build it with the library source"). The numbers are those of a run with all 1,820 library functions matching (`python3 -I libs/tools/judge.py -q`). **Run it for today's.**

## In short
- **`python3 -I tools/xbox/link/complete.py` builds `work/xbox/link/complete.xbe`, and it equals your file `original/xbox-us/default.xbe` in all 3,334,144 bytes.** It compiles the game (`xbox/`) and the libraries (`libs/xbox/`) and has Microsoft's own linker join them.
- **From source come 2,855,158 bytes, 85.63 % of the file:** 2,261,431 from the game's source, 593,727 from the libraries'. That is 96.8 % of the file without its pictures (the pictures are game data and never source).
- **Of these, 259,288 bytes are source only in form:** numbers that a script wrote out of the program and that are not written again as source. 157,664 are the game's shaders, 101,624 are tables and chip programs of the sound library (below).
- **From your file come 386,142 bytes:** 384,254 of pictures and 1,888 of everything else. Each stretch stands in `work/xbox/link/complete-from-file.tsv`.
- **The linker does it, and it never gets a byte of your file.** The links between our pieces are found by name, not by address. How that is done is below.
- **It needs your file all the same,** for those bytes and to compare.
- **The sources also link as whole files, by their names alone:** nothing is undefined, nothing defined twice, and the linker needs no `/FORCE` (below, "Whole files").

## Run it
```
python3 -I tools/xbox/link/complete.py              # everything: about 20 seconds when nothing else runs, up to three minutes on a busy machine
python3 -I tools/xbox/link/complete.py --no-names   # without the second link, that of the whole objects
python3 -I tools/xbox/link/complete.py --tree work/xbox/<copy of libs/xbox>          # a copy of the libraries; the results go to work/xbox/link/complete-<name>/
SH4_XBOX_TREE=work/xbox/<copy> python3 -I tools/xbox/link/complete.py               # a copy of the game's source
python3 -I tools/xbox/link/prove_complete.py        # plants errors and looks whether each one is found; about ten minutes when nothing else runs, up to half an hour on a busy machine
```
**The rule.** The holes are filled from your file before the comparison, so the file comes out equal whatever is missing: with all 57 sources of D3DX8 taken away it is still equal. That alone says nothing. So the exit status is 0 only if all of this is so:
1. the file equals yours in every byte;
2. no piece of ours is wrong or gone: its bytes, its links, its place, the section that its source names; and all that `libs/xbox/matched.txt` has is there;
3. the judge of the libraries has nothing against the tree (no `BUILD FAILED`, `FAULT`, `LOST` or `WRONG`);
4. every name is defined, and once: the linker makes a program of the whole objects by itself, without `/FORCE`. With `--no-names` this is left out, and the last line says so;
5. in no part of the program do fewer bytes come from the game's source, or from the libraries', than in the last accepted run. Memory without a value counts too. The numbers stand in `tools/xbox/link/accepted.tsv`.

**1:** one of them is not so; each thing has its line `BUT`. **2:** nothing was made. The last line says `YES` or `NO` and how many bytes come from source. A library function that does not match yet stands in a line `OPEN` and is no fault, as long as the last accepted run did not have it either.

**`--accept`** writes `accepted.tsv`, only from `xbox/` and `libs/xbox` themselves and only if all the rest is right. Where a number has fallen on purpose it needs `--fewer` too. Run it together with the judge's `--accept`.

It takes the state of `xbox/` and `libs/` as it finds it, at each run. It runs code of two other tools, so it must be tried after a change of either: the first two parts of `final.py`, and `libs/tools/judge.py` (`--judge <a changed copy>` tries one before it goes in).

| Written into `work/xbox/link/` | |
|---|---|
| `complete.xbe` | the program |
| `complete-from-file.tsv` | every stretch from your file: where, how long, what it is |
| `complete-names.tsv` | names that nothing defines, names defined more than once, constants that the program has twice |
| `complete-order.tsv` | where whole files come out in another order than in the program |
| `complete-pieces.tsv` | every piece of ours, with its file, its links and how its place is known |

Two lists belong to the tool: `tools/xbox/link/accepted.tsv` (above, the rule) and `tools/xbox/link/xtlid.tsv` (below, "The section .XTLID").

## Where the bytes come from
```
Where the bytes come from      bytes   game's source  library source         by rule  filling, zeros  pictures, file      rest, file
headers                        2,556                                             808               2                           1,746
.text, the game's          1,446,481       1,390,395                                          56,086                                
.text, Microsoft's            53,003              64          52,796                             143                                
D3D                           65,416                          63,569                           1,847                                
D3DX                         115,576                         115,228                             348                                
XGRPH                          7,808                           7,808                                                                
DSOUND                       121,636                         121,609                              23                               4
XMV                          162,356                         162,343                              13                                
XPP                           25,268                          25,258                               6                               4
.rdata                        79,900          71,654           5,694             396           2,045                             111
.data                      1,184,212         799,318          10,386                             471         374,014              23
DOLBY                         29,036                          29,036                                                                
$$XTIMAGE                     10,240                                                                          10,240                
.XTLID                         1,256                                           1,256                                                
room between the sections     29,400                                                          29,400                                
in all                     3,334,144       2,261,431         593,727           2,460          90,384         384,254           1,888
                                              67.83%          17.81%           0.07%           2.71%          11.52%           0.06%
```
- **Game's source, library source:** the piece stands in a compiled object of ours, the linker placed it, and behind the link it is equal, its links included.
- **By rule:** in the headers what `xbewrite.py` works out, and also the start address and the address of the thread table, which come out of the link; the table of kernel functions; `.XTLID`.
- **Filling, zeros:** what the linker writes between two pieces, and the room between the sections. It is compared too.
- **The game's part is 2,261,431 bytes here and 2,261,409 in whole-file.md.** The 22 more are the first letters of the nine pictures ("BM" and the like), which the source gives. `final.py` counts them with the pictures.
- Of the game's bytes 157,664 are machine code for the graphics chip that a script wrote out (whole-file.md, "The shaders are ours only in form").
- **Of the libraries' bytes 101,624 (17 %) are the same kind of thing:** numbers that scripts wrote out of the program. `libs/xbox/DSOUND/hrtffilters.cpp` has 71,104 of them, the filters that make a sound come from a direction (measured values; their order and the list beside them follow rules and are written by those). `epdspimage.cpp` has 29,036, the program of the sound chip's second processor, which is the whole section DOLBY; `gpdspimage.cpp` has 1,484, that of the first. The two programs have each instruction beside its number as a comment, but they are data here, not code that is built.
- Much of the libraries' part rests on texts of others: the published C runtime, public libraries, an outside decompilation (`libs/README.md`, "Where the text comes from").

## What comes from your file, and why
| What | Bytes | Why |
|---|---|---|
| nine pictures inside `.data` and the title picture | 384,254 | game data, never source (`tools/xbox/pictures.tsv`) |
| the headers: signature, certificate, logo, times, sizes of stack and heap, names and versions of the libraries, the file's name and path, flags of the sections | 1,746 | no source and no link gives them (whole-file.md, "The header") |
| the debug directory (0x1fc810) and the record of the `.pdb` (0x20fe54) | 99 | written by Konami's linker about a file that is lost |
| two bytes 0x55 in `.rdata`, one with its filling | 7 | whole-file.md, "Two bytes of the game's data are missing" |
| zeros in six places between pieces | 36 | room that no alignment of ours explains. Most likely our variables there ask for a smaller line than the original's, or a variable of zeros is missing |

**Memory without a value** (behind `.data`, not in the file, so in no count above): 13,141,864 bytes, of which 38,755 are declared by no source of ours. 37,660 of them are one piece at 0xf8f8a8, between the game's last block and the libraries' first. `libs/tools/addresses.tsv`, the list of all places that hold an address, has none that leads into it. What it is, is not known. The link gets a hole of that length for it. In the libraries' own sections the tool counts 44 bytes more of such memory that no source declares (D3D 28, DSOUND 8, XMV 8); whether that is room between variables or a variable that is missing, nothing shows.

## How the libraries get into the file
**By the stock linker** (LINK 7.10.3077, `/SUBSYSTEM:XBOX`), in one link with the game. Not placed at addresses by us.
1. **The game's pieces** come from `final.py`: complete.py runs its first two parts as they stand.
2. **The libraries' pieces** come from the objects that `judge.py` compiles. A piece is a section of an object, the unit in which the linker itself works: one function, or one file's block of variables, or one text. A function is taken when the judge says `MATCH`. Its bytes are compared once more, without the judge.
3. **The order** of the pieces is given: it is that of the program's addresses, by `places.tsv` and the `// XBOX` lines. The addresses are not given. The linker lays one piece behind the other, on the lines that the compiler asks for; that everything comes to stand where the program has it shows that nothing is missing and nothing too long.
4. **The names are given as the compiler wrote them.** Every piece defines its own, and the linker finds each by name. A name that nothing defines is a line `BUT`, also if a list knows it. If two pieces define one public name at two places, the tool says so; today there is none (last part of this page).
5. **Where we have nothing, the linker gets a hole:** the right number of bytes, all 0xE5. Behind the link every piece of ours and all filling is compared. Only then are the holes filled from your file. So a wrong piece cannot hide behind the original's bytes. `prove_complete.py` looks for stretches of 16 bytes and more of your file, but for the headers, in everything that went into the link and came out of it, and finds none.
6. **The table of kernel functions** (396 bytes) is made by the linker, from an import library that Microsoft's LIB makes out of the numbers and names in `libs/xbox/kernel.tsv`. The order of its entries is given, by an object that names them in the program's order.
7. **The section .XTLID** (1,256 bytes) is written by the kit behind the link: a number and the address of each library function on a list of the kit's. The numbers stand in `xtlid.tsv`, read from the program as those of the kernel; the addresses are our link's, found by name.

### How the original was linked
- **Microsoft's six sections are joined from groups** (`/MERGE`): code, then tables, then memory without a value. With everything in one section the linker fills the room between two tables with CC; the program has 00 there, nearly 400 bytes in all. With groups it comes out right. The sources name their groups themselves (next part). DSOUND's four names are those of the outside decompilation on which part of the library source rests (`libs/README.md`, "Where the text comes from"); `D3D_RD`, `XMV_RW` and the like are ours, made after them.
- **XPP has some tables in front of its code** because the linker puts the group `.XPP` before `XPP`, whichever it meets first. It seems to go by the names.
- **The lists of what to call at the start and the end** (`.CRT$...`, 96 bytes in front of `.data`) come out by the linker's own sorting.
- **At 0x1fc810 stands the debug directory** of Konami's linker, 28 bytes: the time 0x40e173c4, the kind 2, 71 bytes, and where the record of the `.pdb` lies (0x20fe54).

## Whole files, not cut and not ordered by us
As a second link the tool gives the linker all objects whole, as the compiler wrote them, only the files in the order of their first functions (inline functions that several files have do not count). This is the test of "point at the source and build". Nothing of it goes into the file, and nothing in it is mended by the tool: the sources say everything themselves.

**The names.** 935 files, no name that nothing defines, none defined more than once. `complete-names.tsv` is empty but for its head. The linker makes the program without `/FORCE` and without a word. (The tool tries it so first; only if the linker refuses, it links by force, to get the whole list.) Three things in the sources serve this:
- **The game and the library must call a variable the same.** For four of Direct3D's the game's headers say what the library says: `D3D__RenderState`, `D3D__DirtyFlags`, `D3D__TextureState`, `D3D__IndexData`. What speaks for that form: the program's list `.XTLID` has `D3D__pDevice` (and by the open table of its numbers `D3D__Device` and `D3D__NullHardware`), while `D3D_g_...` is how the signature sets write all of them, that one too. The four themselves are **not** on the list, so it proves none of the names. `D3D__IndexData` is ours.
- **D3DX8's `operator new`** (`tex/cd3dximage.h`) is `static`, each file its own, as in DSOUND. A second public one beside the C runtime's the linker refuses. How Microsoft kept them apart is not known; the PC's d3dx8.lib simply uses the runtime's.
- **`__tls_array`** is the number 4, `libs/xbox/XAPILIB/atlssup.asm`. The PC's runtime has a file of this name for it, with 2c.

**The sections.** Each library has a header `segments.h` that says into which section its code, tables and variables go and tells the linker to join them. The files get it through a header that they read anyway; the few without such a header ask for it themselves. What it says was read off the program:

| Library | code | constant tables, texts | variables with a value | variables without one |
|---|---|---|---|---|
| D3D8 | D3D | D3D | .data | D3D |
| D3DX8 | D3DX | D3DX | .data | .bss |
| XGRAPHC | XGRPH | | | |
| DSOUND | DSOUND | DSOUND | DSOUND | DSOUND |
| XMV | XMV | XMV | XMV | XMV |
| XPP | XPP | | XPP, in front of the code | .bss |

XAPILIB and LIBCMT need no such header: they lie in the common sections, where the compiler puts everything by itself. Their jumps to the kernel (`imports.asm`, `rtlunwind.asm`) lie in `.text` too.

- **The compiler itself fits this picture.** With `#pragma const_seg("...")` it puts texts into the named section too, but its own number constants (`__real@...`) and the tables of virtual functions into `.rdata`. Just so they lie in the program.
- **One trap:** only a variable written without a value obeys `bss_seg`. One written `= 0` goes where the variables with a value go, and without a `data_seg` into the common `.bss`. So `g_TicksPerMillisecond` (XMV), which the program has behind the tables as memory without a value, must have **no** `= 0`. `D3D8/globals.cpp` needs the `= 0`, because it keeps the variables in the order of the source; it says `data_seg("D3D_URW")` for them, and as that is the name of the group for `bss_seg` too, they stay memory without a value.
- **The tool looks at each library piece** whether its source names the section where the program has it. In the link of pieces it would stand right all the same, so nothing else would tell. One line `NOTE` is left: the empty text `""` of `zlib/zutil.cpp` stands in `.rdata` (0x20e9c6) and not in D3DX. So in the original another file, linked earlier, had the same text, and none of ours has it.

**The lengths.** So linked, the sections have nearly the program's length (hexadecimal; the program's in brackets): D3D 13848 (13858), **D3DX 1c380 (1c380), XGRPH 1e80 (1e80)**, DSOUND 1dd98 (1dd8c), XMV 27a40 (27a44), XPP 62ad (62b4), **DOLBY 7180 (7180)**, .text 16e16a (16e15c), .rdata 137ac (1381c), .data with its memory da05a4 (da993c).

**The places.** With nothing given but the order of the files, the linker itself lays

| Section | functions at the program's place in the section | neighbours at the program's distance |
|---|---|---|
| .text | 8 of 7,923 | 7,683 of 7,922 (97.0 %) |
| D3D | 258 of 267 | 264 of 266 (99.2 %) |
| D3DX | 72 of 405 | 365 of 404 (90.3 %) |
| XGRPH | 30 of 30 | 29 of 29 (100.0 %) |
| DSOUND | 84 of 401 | 267 of 400 (66.8 %) |
| XMV | 51 of 63 | 57 of 62 (91.9 %) |
| XPP | 0 of 193 | 165 of 192 (85.9 %) |

- **D3D comes out right but for one function, XGRPH altogether.** In D3D it is `GetPitch`: inline in the header (`pixelcont.h`), so the compiler writes it in front of the functions of the first file that has it, `d3dbase.cpp`; the program has it between two others of that file, and nine functions stand 112 bytes too far. (Only functions were looked at, not the tables behind them.)
- **In the others the files are divided otherwise than Microsoft's were,** or have their functions in another order. `complete-order.tsv` lists each place where two neighbours part. Whoever moves functions between files so that the list gets shorter comes nearer to the original's files. Moving a function can change its bytes, because the compiler uses what it knows of the file, so run the judge after each.
- **The linker drops no library function that the program has,** and keeps none that it does not have. (Functions that share a place with an equal one were not looked at.)

## What stops a build with one plain command, without this tool
Names and sections do not. What does:
1. **The order of the files,** which nothing in the sources gives, and **the order of functions** in the files of the list above and in the game's 35 (`tools/xbox/order.tsv`).
2. **The kernel table's order.** It is not that of the first use by address. Presumably it is the order in which the original's linker met the names, and that hangs on Microsoft's library files.
3. **The variables of a thread.** The program has 8 bytes in front of the first one and 0x90 in all (`_tls_used`). Our sources declare only the two variables themselves, so a plain link gives them the distances 0 and 4 instead of 8 and 0xc, and the functions that use them come out with other numbers. (Seen by comparing `GetLastError` and `SetLastError` in the link of whole files with the program.) Neither the linker nor the judge complains; the tool takes the distances from `places.tsv`. What stands in the first 8 bytes and in the last 0x80 is not known.
4. **The pictures.**
5. **What the kit does behind the link:** `.XTLID`, the title picture, the certificate and the signature. `complete.py` and `xbewrite.py` do that.

## What it proves, and what not
**It proves:** these sources, compiled by this compiler and joined by this linker in this order, give the original file, but for the stretches in the list. The library's sources link: with each other and with the game.

**It does not prove**
- **that a source says what the developers wrote.** Other text can give the same bytes.
- **the order.** It is taken from the program.
- **the places of texts and numbers that the compiler makes.** Their place is read from the link that leads there; their bytes are compared.
- **the names.** That a function is really called so, the bytes do not say. The lists are the judge's (`libs/README.md`, "Not checked").
- **anything about links into holes.** Today no link leads into one; if a function should not match, a list says where it stands.
- **6 variables of 24 bytes**, all of them zeros, of which the judge says `EQUAL BUT`: zeros would be right in any empty place.
- **That a changed program can be made.** The holes have fixed lengths and the tool stops if a section comes out with another size. For changes of the game: `tools/xbox/link/free.py`, which leaves the libraries as they are in your file.
- It was not run in the emulator. The file is the original, byte for byte, and that one ran ([first-run.md](first-run.md)).

**The tool itself was tried with planted errors** (`prove_complete.py`): the untouched tree gives 0. Sixteen errors in a copy of the libraries are each named, and beside them only the pieces that lead to a place which one of the errors moved: a wrong number, letter, fraction or instruction, a wrong address in a table, two addresses exchanged, two functions exchanged, a function or a file taken out, a wrong call, a variable that is too small, a table sent into the wrong section, a file that does not compile. So are five in a copy of the game, one each in the kernel's numbers, in `matched.txt` and in `xtlid.tsv`, and a wrong `default.xbe`. A byte or a link changed *after* the tool has found the piece right is seen behind the link. Of errors that leave the file equal it finds, each by its line `BUT` and exit status 1: a fault in the judge's lists, a wrong copy of an inline function, a call inside an assembly file that leads to the wrong function, a name that nothing defines, a name defined twice; and, by the count alone, a library without its sources, a table without its last number and a variable that is too small, where every list had been changed so that the judge had nothing to say. A second count, by a script that knows only the list of pieces, gave the judge's own numbers: 1,829 of 1,829 functions, 323,908 bytes (the judge's line `listed`).

## How a constant can be right for the judge and wrong for the linker
The judge compares what a link leads to. The linker goes by names. Where the two disagree, the tool says `names that two pieces in the program define at two places`. The example is **64.0 in `LazySetPointParams`** (`libs/xbox/D3D8/lazystate.cpp`). The program reads it at 0x18e280, among D3D8's own tables. Written as `64.0f` it would be a constant that the compiler makes, `__real@42800000`; the game has the same one at 0x1fcf10, and the linker keeps one of two. So in the original it had a name of its own. Here it has one of ours (`g_MaxPointSize`), and so has 8192.0 behind it (`g_FogScaleWithoutRange`). **A number constant that the program has inside a library's own section, and not in `.rdata`, must have had a name:** the compiler puts its own into `.rdata`.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
