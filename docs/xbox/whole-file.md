# The whole Xbox program file, rebuilt

How `tools/xbox/link/final.py` puts the file together, and what an equal file proves. Read `xbox/README.md` first. The tool prints today's numbers.

## The result
**`python3 -I tools/xbox/link/final.py` writes `work/xbox/link/default.xbe`, and it equals your file `original/xbox-us/default.xbe` in all 3,334,144 bytes** (SHA-1 `b1de953b8a85c99a60442ab9c3e0a5e60c8823f9`). It takes about a minute when nothing is built yet. It is linked by the stock linker of Visual C++ 7.1 (`toolchain/msvc7.1`, LINK 7.10.3077, `/SUBSYSTEM:XBOX`, through wibo). Nothing of Microsoft's kit is used.

**Where the bytes come from:**

| Part | Bytes | From our objects | The rest |
|---|---|---|---|
| the game's code (`.text` up to 0x172251, and 64 bytes among the library code behind it) | 1,446,545 | **1,390,459 (96.1 %)**, 7,656 functions | filler between functions, made by the linker. Nothing of the game's code is from your file |
| Microsoft's library code in `.text` | 52,939 | | 52,913 from your file, the rest filler |
| `.rdata`: numbers, texts, constant tables | 79,900 | **71,654 (89.7 %)**, 2,014 pieces | 1,814 filler; 6,432 from your file: the kernel table and Microsoft's constants, for the most part |
| `.data`: variables with values | 1,184,212 | **799,296 (67.5 %)**, 553 pieces. 157,664 of them are machine code for shaders, see below | **374,036 pictures (game data, never source)**: seven of the disc error screen, 365,844, and twice the one beside a saved game, 8,192; 10,452 Microsoft's; 428 filler |
| Microsoft's sections D3D, D3DX, XGRPH, DSOUND, XMV, XPP, DOLBY, .XTLID | 528,352 | | from your file |
| the title picture | 10,240 | | from your file |
| the headers | 2,554 | | 800 by rule, 1,754 from your file |
| room behind the headers and between the sections | 29,402 | | all zeros, by rule |

In all 2,261,409 bytes are ours: 67.8 % of the file. Behind the file, in memory, lie 13,141,864 bytes of variables without a value; 13,100,887 of them are blocks of ours, placed by the linker.

**Two things to know about these numbers:**
- **The shaders are ours only in form.** The game's 189 vertex shaders are machine code for the graphics chip: 9,850 instructions of 16 bytes, 157,600 bytes, a fifth of our `.data`. (Four more instructions, 64 bytes, stand in `place_mark.c`; nothing uses them.) A script wrote them out of the program as readable lines (`xbox/src/pc/shaders/xvs.h`), and those lines give the same bytes again. The developers' own text for them is lost. So this is a disassembly, not regained source. Without it and those four 2,103,745 bytes are ours, 63.1 % of the file.
- **Two bytes of the game's data are missing in the source.** At 0x20b258 (in front of `def_option`, `misc_option.c`) and at 0x20bf13 (among the numbers of `save_main.c`) the program has the byte 0x55. Nothing in the program points at either. A small constant in a header that both files include would give exactly this; which header is not known. They come from your file, in the 6,432 bytes of `.rdata`. So do three more numbers that stand in the game's row and that only Microsoft's code reads (0x1fcae4, 0x1fce14, 0x20b224): a function that the linker dropped may have named them first.

## What it proves, and what not
**It proves** that the pieces which the judge accepted fit together:
- each stands at the game's address, given the game's order;
- each link between them is resolved by its name and comes out as in the game. 7,072 bytes of links lead to 167 names that none of our pieces defines (all are Microsoft's: 162 functions and 5 variables, four of its Direct3D, `D3D__...`, and the gamepads' record, `XDEVICE_TYPE_GAMEPAD_TABLE`); their addresses are read from your file, so these links prove nothing by themselves;
- our own writer makes the Xbox file, with its section table and hashes. `python3 -I tools/xbox/link/xbewrite.py` tries the writer alone: it cuts the twelve sections out of your file, gets each as it is in memory, and writes the file anew, equal in every byte. So every layout rule and all twelve SHA-1 values of the section table come out by rule;
- the stock linker puts every piece at the game's address: given the pieces in the game's order, it lays all ten linked sections at the game's addresses and sizes (`.text`, D3D, D3DX, XGRPH, DSOUND, XMV, XPP, `.rdata`, `.data`, DOLBY). The tool stops if one address or size is off.

**It does not prove the source.** What is not ours is taken from your file, and so is what is wrong. A wrong function, a wrong number or a wrong table is replaced by your file's bytes, and the file is still equal.
- So the word `EQUAL` alone says nothing about a changed source. The tool names every piece of ours that ought to be in the file and is not, in a line that begins with `BUT`, and ends with an error. Today there is none.
- The proof of the source is the judge, `tools/xbox/match.py`.
- `python3 -I tools/xbox/prove_judge.py` plants errors in a copy of the tree and looks whether the tools name each one.

**A changed program cannot be made with it.** `tools/xbox/link/free.py` does that (`xbox/README.md`, "Can it be changed?").

**Every piece is nailed to its address.** The tool cuts the compiled files into pieces and gives the linker each one for its place in the game. So the equal file does not show that a file could grow, or that the pieces would still fit if one of them moved. `free.py` shows that: there all of the game stands elsewhere, and it plays ([first-run.md](first-run.md), "The moved program").

## How the file is put together
1. **Build.** `xbox/src` with compiler 13.10.3077 and `/O2 /arch:SSE`, into `build/xbox/link` (kept between runs).
2. **Pieces of code.** A function is taken when the judge accepted it (`tools/xbox/matched.txt`) and this build's bytes are the game's at its `// XBOX` address, links left open. Identical functions that share a place are given once; the others lend their names. If a function needs declarations in front of its file (a tie, [open-functions.md](open-functions.md)), the file is built with them, as the judge does it. Today none does.
3. **Pieces of data.** A section of an object (a file's block of variables, a table, a text, a number) is taken when the names in it that our pieces point at agree on one place and its bytes are the game's there. This repeats, because a placed table points at more data.
4. **Carried stretches.** All the rest, cut from your file as nameless bytes at their addresses. Names that stand in them are defined there.
5. **Link.** One object for each run of a file's functions, in address order; one object each for Microsoft's sections, `.rdata`, `.data`, the memory without values, and DOLBY. Options: `/SUBSYSTEM:XBOX /FIXED:NO /NODEFAULTLIB /OPT:NOREF /OPT:NOICF /ENTRY:xbox_entry`.
6. **Move.** The linker links at 0x400000. Its relocation table says where addresses stand; each is moved by one constant to the Xbox's place.
7. **Write and compare.** `xbewrite.py` writes the file; `$$XTIMAGE` and `.XTLID`, which the kit puts in after the link, are carried whole. A piece that differs is named and carried in the next link.

## A name's place: three kinds, counted apart
- **own:** one of our pieces defines the name. Nothing is taken.
- **place:** the name stands in carried bytes, and the source says where (a function's `// XBOX` line).
- **read:** the name stands in carried bytes, and its address was read from your program at a place where one of our pieces points to it. Such a link proves nothing by itself. Today 167 names, all Microsoft's: 162 functions and 5 variables.
- **A data piece's own place is also read this way.** Its bytes and its links are ours; where it stands is told by what points at it.

## The header: by rule and carried
- **By rule (800 bytes):** addresses and sizes, the section table with its hashes, the page counters, the section names, where the library table, file name, path and logo stand, the kernel table's address in its scrambled form, the sizes of headers and image.
- **Carried (1,754 bytes):** the 256 signature bytes, the certificate (0x1ec bytes), the logo, both times, the flags, stack and heap sizes, the four numbers left from the linker's lost file (its place, size, checksum, time), the eight library names with versions, the debug path, each section's flags, and three addresses of 4 bytes: the entry point, the thread-local storage table and the debug record.
- **The entry point does not come from the link.** It is read from your file, given to the linker as `xbox_entry`, and written scrambled.
- **The page counter rule is a guess from this one file:** each section shares a counter with the next, the last has one for both.

## Two things about the linker
- **Section order comes out by the sections' kind.** Microsoft's six sections must be marked code that can be written (flags 0xE0000020) and DOLBY as data that can be run (0x60000040); then the order is the game's. With all marked plain code, DOLBY lands before `.rdata`.
- **The block of variables without values begins on a line of the largest alignment in it.** With the border laid at the end of the file's bytes, the linker moved the block 4 bytes on. The file does not say where the game's border is (zeros at the end of the values are not in the file), so the tool lays it on the first 8-byte line behind the file's bytes.

## Untried, and limits
- **Run only in an emulator.** The file is equal to the original, signature included, and that one ran in an emulator on a Mac ([first-run.md](first-run.md)). Nobody tried a console.
- **`final.py` gives the linker the pieces in the game's order.** So it does not test the order of the files, which of several identical functions survives, or the linker's own removal of unused functions.
- **`python3 -I tools/xbox/link/whole.py` gives it the whole objects** (the PC project's `konami.py` does that for the PC), all 629, with nothing from your file and in the order of the game's addresses: 188 names stay open, all Microsoft's (20 of them only because the compiler also writes the setter of Direct3D's states into 16 files as a function of its own, which nothing calls); in 478 of 513 files the functions come out in the program's order, in 35 they do not (`tools/xbox/order.tsv` lists them); 7,283 of 7,500 neighbouring functions (97.1 %) stand at the program's distance. It looks at names and functions, not at the data. The order of the files is still given, not found.
- **The data in such a link** was compared once, by a script that is not kept: the game's `.data` came out in its full length, and all 756,236 bytes that could be compared were equal.
- **The kernel table's order** was not tried: the table is in carried bytes.
- **The linker's first section stands 0x80 bytes lower than in Konami's lost file** (ours has fewer sections in its header). A piece that asks for an alignment above 32 bytes would land wrong by that. None of today's pieces does; the tool prints a note if one appears.
- **The tool takes the judge's word for which functions are right:** only functions in `tools/xbox/matched.txt` are tried.

## To repeat
```
python3 -I tools/xbox/link/xbewrite.py          # the writer alone
python3 -I tools/xbox/link/final.py             # the whole link; prints where the bytes come from
python3 -I tools/xbox/link/final.py --code      # functions only, all data carried
python3 -I tools/xbox/link/whole.py             # after final.py: the whole objects, as the linker lays them
python3 -I tools/xbox/link/final.py --only gamemain/game.c --spoil GameWorkInitWarm    # the tool's own test
SH4_XBOX_TREE=work/xbox/<copy> python3 -I tools/xbox/link/final.py                     # a copy of the tree
```
Lists: `work/xbox/link/pieces.tsv` (every piece of ours with its links by kind), `work/xbox/link/not-taken.tsv`, the linker's map in `work/xbox/link/link<n>/out.map`.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../../COPYRIGHT.md#required-attribution).
