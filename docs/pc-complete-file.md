# The whole PC program from source, the libraries included

Read [final-link.md](final-link.md) first ("In short" and "The tools"): it says how the game's files are linked with Microsoft's libraries. This page is about the next step, `tools/link/complete.py`: the same link with library files of our own, and with `--without` a build that does not open Microsoft's library files at all. It needs the library source in `libs/` (`README.md`, "Build it with the library source"). What that source is and how it is judged: [pc-library-part.md](pc-library-part.md) and `libs/pc/README.md`. The numbers are what the tool printed. **Run it for today's.**

## In short
- **`python3 -I tools/link/complete.py` links the PC program with library files of our own, and the result equals your program in all 2,793,472 bytes.** Of the 281 members that the linker takes, 273 are ours as a whole; 8 are Microsoft's and stay so, those made by Intel's compilers.
- **From source come 2,747,918 bytes, 98.37% of the file.** The game's source gives 2,436,039; the libraries' 184,939 from `libs/pc`, 61,125 from `libs/xbox`, 33,132 from the C runtime's own source in the compiler's kit, 28,492 from the DirectX kit's source, 4,191 from the list of imports.
- **From Microsoft's ready-made members come 14,900 bytes, 0.53%**, and 24,312 bytes, 0.87% from your file: pictures, resources, the changes that somebody made to the finished program ([hand-edits.md](hand-edits.md)), fields of the header.
- **The linker finds everything by itself too:** given our library files on its command line, LINK.EXE finds every name in them, takes the 507 members and functions of DLLs in the order of the original program, and makes the import tables from a list of ours.
- **`complete.py --without` does the same without Microsoft's library files.** It opens none of them, and the result is again the original program in every byte, with the same table. What it takes in their place are lists of ours in `libs/pc`; what no source gives is a hole, filled from your program after the comparison (below, "Without Microsoft's library files").
- **The run with the files stays the stricter one:** there the judge holds the sources and the lists against the files themselves. Whoever changes `libs/pc` runs that one.

## Run it
```
python3 -I tools/link/complete.py              # everything: about one minute when nothing else runs, two to three on a busy machine
python3 -I tools/link/complete.py --without    # without Microsoft's library files. Its folder: work/pc-libs/complete-without
python3 -I tools/link/complete.py --no-names   # without the second link, that by names
python3 -I tools/link/complete.py --tree work/<copy of libs/pc>       # a copy of the library sources
python3 -I tools/link/complete.py --microsoft  # Microsoft's files alone: what the tool does without our sources
python3 -I tools/link/complete.py --accept     # writes tools/link/accepted.tsv (below)
python3 -I tools/link/complete.py --write-frames   # writes libs/pc/frames.tsv anew from Microsoft's files, then goes on
python3 -I tools/link/prove_complete.py        # plants errors and looks whether each one is found; half an hour to two hours. With names of its parts behind it only these
```
**Exit status 0** only if all of this is so: the file equals yours in every byte; `final.py` has nothing against it; every file in `libs/pc` compiles and its lists are true; all that `libs/pc/matched.txt` has still matches; no member of ours had to be replaced by the original's bytes; the linker goes through our library files in the same order as through Microsoft's; the import tables are the original's; the link by names found every name; every member that was equal as a whole still is; the members in our lists are those that the linker takes; and in no part of the program do fewer bytes come from the game's source, or from the libraries', than in the last accepted run. That run's numbers stand in `tools/link/accepted.tsv`; without the list the tool ends with 1 and says so. **1:** one of these is not so, and a line `BUT` says which. **2:** no file was made. That a part still comes from Microsoft's files, or is a hole, is no fault; the table says how much. With `--without` it also ends with 1 if a library file of Microsoft's was opened, if a hole was no longer empty behind the link, or if a link in a hole leads elsewhere than in the original program.

**Why the count belongs to the rule.** Where a source is missing, Microsoft's member stands in its place, so the file comes out equal whatever is missing. "EQUAL" alone says little; read it with the number of bytes from source.

**`--accept`** writes `accepted.tsv`, only from `libs/pc` itself, with Microsoft's files and with the names, and only if nothing else is wrong. Where a number has fallen on purpose it needs `--fewer` too. `--accepted <file>` reads and writes another list, for trials.

It takes `src/`, `libs/pc` and `libs/xbox` as they are at each run. It writes only into its own folder, `work/pc-libs/complete` (`--work <folder>` for another). The PC proof (`final.py`, `konami.py`, `libs.py`) is run as it stands and not changed, so whoever changes one of these tries this tool too.

| Written into the folder | |
|---|---|
| `final.exe` | the program |
| `complete-members.tsv` | every member the linker takes: whose it is, its source, its bytes, and why it is not ours as a whole |
| `complete-not-ours.tsv` | the pieces that still come from Microsoft's files, with address and reason: the list of what is to be written |
| `complete-from-file.tsv` | the stretches from your file |
| `complete-removed-names.tsv` | the names given back (below) |
| `complete-counts.tsv` | the table as numbers. `--without` compares its own with those of the last run with the files |
| `complete-opened.tsv` | with `--without`: every file that was opened, and by whom |
| `lib/`, `judge/` | the library files we made, our objects |
| `final.txt`, `names.txt`, `konami.txt` | all that `final.py` and `konami.py` said |

## Where the bytes come from
```
                                          bytes   the game    libs/pc  libs/xbox  the kit's source  SDK source  import list  Microsoft  the linker   the file  different
header                                      512          0          0          0                 0           0            0          0         428         84          0
code of the game                      1,527,264  1,527,072          0          0                 0           0            0          0          75        117          0
code of the libraries                   263,344        445    145,867     52,688            26,627      26,468           30     10,528         620         71          0
constants, import tables                119,554     73,950     24,425      8,321             3,598       2,024        4,161          0       3,006         69          0
variables with values                   863,606    834,572     14,647        116             2,907           0            0      2,112       1,016      8,236          0
constants of the library (.data1)         2,260          0          0          0                 0           0            0      2,260           0          0          0
resources                                15,691          0          0          0                 0           0            0          0           0     15,691          0
between the parts, and the end            1,241          0          0          0                 0           0            0          0       1,197         44          0
in all                                2,793,472  2,436,039    184,939     61,125            33,132      28,492        4,191     14,900       6,342     24,312          0
```
- **libs/pc, libs/xbox, the kit's source:** the piece stands in an object that was compiled from there in this run, the judge calls it `MATCH`, the linker placed it, and behind the link its bytes are the original's, links included. "The kit's source" is the C runtime's own source in the compiler's folder (`Vc7/crt/src`), compiled from where it lies.
- **SDK source:** the DirectShow base classes, `strmbase.lib`, compiled from the DirectX kit as before.
- **Import list:** the import tables and the five jumps to imported functions. The linker makes them from library files that the tool writes out of our list `libs/pc/imports.tsv`.
- **Microsoft:** ready-made bytes out of Microsoft's library files.
- **The linker, the file:** counted as `final.py` counts them. The tool stops being content (`BUT`) if its sums are not `final.py`'s.
- The judge's percentages are others: they are shares of the libraries' part alone, and they include variables without a value, which are not in the file.

## How it works
1. **The judge runs first** (`libs/tools/judge_pc.py`, in the same process, with its objects in this tool's folder). What it calls right is taken from the very object it looked at.
2. **Each library file is written anew** (`tools/link/ourlibs.py`), with the members the program needs and nothing else, in Microsoft's order. A member is one of four things:

| | When | What the linker gets |
|---|---|---|
| ours | all that the program has of it is right, and in the right order | our object, as the compiler made it |
| mixed | some pieces are right | Microsoft's object, in which our pieces stand in place of its own. The bytes and what each link leads to are ours; the order, the names and the other pieces are Microsoft's |
| names | nothing of it is in the program, and we have no source | an object with nothing but its names |
| Microsoft's | something of it is in the program, and nothing of that is right yet | Microsoft's object |

3. **`final.py` runs with these files** in the place of Microsoft's: 634 files of the game and the members of the libraries go to LINK.EXE as objects, the result is compared byte for byte. A member that does not fit would be replaced there by the original's bytes; the tool names each such case.
4. **`konami.py` runs with the same files.** There LINK.EXE gets the library files themselves on its command line and must find every name by itself. That program is not equal to the original, and it is not with Microsoft's files either: which of several identical functions the linker keeps depends on removed code that nobody has ([final-link.md](final-link.md), "What still differs in the complete link"). What must be right is that no name is missing, that members and imports come in the original's order, and that no other piece is kept or dropped.

**Names of removed code.** The linker takes a member when somebody asks for one of its names, and only later removes what nobody calls. So functions that are not in the program had a say in it: they asked other members and DLLs for names, and that fixes the order of the members, of the import names and of the address table. A source of ours that lacks those functions would not ask for these names. Therefore the tool gives them back, read from Microsoft's member: `asks` (what the missing functions ask for) as bare names, `gives` (what other removed code asks of them) as pieces of one byte, which the linker throws away as it threw away the real ones. If one of them came into the program, the comparison would show it. This is the same thing as `REMOVED` in `tools/link/libs.py`. Today our sources have all functions that matter for this, and no name has to be given back; the way stays for a source that is taken out or not finished.

**What the judge cannot see and this tool can:**
- an identifier or function that is "left out" of the program but still asked for by name, as fourteen in `strmiids` are.
- pieces that are all right but stand in another order than in Microsoft's member (a line `NOTE`): such a member stays "mixed" until its source has them in order. Today: none.

## Without Microsoft's library files
`python3 -I tools/link/complete.py --without` (`tools/link/without.py` says how, step by step).

**What it needs:** `src/`, `libs/pc`, `libs/xbox`, the tools; the compiler and `wibo`; out of the Visual Studio .NET 2002 kit the runtime's source (`Vc7/crt/src`) and the headers; out of the DirectX 8.1 kit the source of the DirectShow base classes and of three sample files, and the headers; and your program, for the pictures, the resources, the header's fields and the holes. The folders `lib/` of both kits may be missing.

**What a link must know of a library besides the bytes.** Five things that a build reads from Microsoft's files come from here:

| What | From |
|---|---|
| what is right: the judge compares our objects with Microsoft's | your program, piece by piece: `pieces.tsv` says where each stands |
| which names each member defines and asks for, in which order; which member follows; on which line a piece stands; where each link leads | `libs/pc/frames.tsv` |
| names that only removed code asks for | `frames.tsv` too: `asks`, `besides` |
| functions of DLLs | `libs/pc/imports.tsv` |
| `strmiids.lib`, which goes into `strmbase.lib` | our own source of it |

**`frames.tsv`** has a *frame* of each of the 281 members: all that a linker sees of it but its bytes. Its first lines explain the form. It was written once, by `--write-frames`, from the library files. Each run with the files holds every line against them: the judge says `FAULT` for a line that is not true, and `complete.py` also names a name that is missing. The list does not depend on our sources, so a change in `libs/pc` does not touch it. It changes only if the game asks for another library function.

**How it works.** From a frame and your program the tool makes an object with the member's names, links and order, and with the bytes that stand in the program. These stand in the place of Microsoft's files for all tools, so nothing else had to change. The judge compares our objects with them, that is, with the program. What no source of ours gives is a **hole**:
1. Before the link the original's bytes are taken out of each hole, and 0xE5 is put in. Its links stay; the linker fills them in by the names of `frames.tsv`.
2. Right behind the link every piece from source is compared with your program and counted. The holes must still be 0xE5, and their links must be right.
3. Only then are the holes filled, and nothing else. `final.py` compares the whole file once more.

So up to the end of the comparison no byte of the original's stands in the libraries' part of the linker's file, unless a member falls out of the link because something in it is wrong; then a line `BUT` says so. (The pictures and resources are given to the linker as before, and so are the bytes of the holes in the second link, that by names, of which nothing goes into the file: with 0xE5 everywhere the linker would take holes of one length for one function.)

**The numbers**: the same table as with the files, number for number; the column `Microsoft` is called `holes` there: 14,900 bytes in 60 holes, all of them in the eight members made by Intel's compilers.

**Which files it opened.** The tool notes every file that it opens and every file that is named to the compiler, the assembler and the linker (`complete-opened.tsv`), says how many of each kind, and names a library file of Microsoft's if there is one, by its place or by its checksum. Of the headers that the compiler takes in by itself it knows only the folders. `prove_complete.py` therefore asks the system: it runs the build in a sandbox in which no program can read a file `.lib` of `toolchain/`.

**What this run does not see:** whether what the linker left out of a member is right in our source (the program does not have it, only the library file does), and whether a member is equal as a whole. The words `equal` and `not equal` of `from-kit.tsv` are therefore passed over. That is the work of the judge, with the files. In the link by names the linker keeps in some places another of several identical functions than in the run with the files (`konami.txt` of both runs): that choice depends on all pieces the linker ever sees, and the frames do not have those that it removes.

## The list of imports
`libs/pc/imports.tsv` has 196 functions in 11 DLLs. A line: the library file, the DLL, the function's name in it, its number, the name that objects ask for. 144 of them are in the program: there the name, the number and the place in the address table are compared. The other 52 are only asked for by code that the linker removes (50 have `-` for a number; the two of OLEAUT32.dll go by number alone, and nothing proves these two numbers). They must be there all the same, for the linker orders the address table by all functions ever asked for.

The list was made once by a script: which functions are taken, and under which names objects ask for them, from Microsoft's import libraries; the numbers from the program. Whoever adds a call of another Windows function to the game adds a line; without it the tool stops and names the function.

## Is it proven?
`tools/link/prove_complete.py`: 78 checks, all as they must be, exit status 0.
- **Untouched tree:** status 0, and by a reader of its own: the file is the original, the table adds up, each member is whose the tool says (one called ours is the very file that the compiler made; one called Microsoft's is byte for byte Microsoft's), none of the import records is Microsoft's. With `--microsoft` the same program comes out and nothing counts as ours.
- **Planted in the library sources:** wrong numbers in a table, an identifier and a function, a wrong letter, exchanged tables, a missing file, a file that does not compile, a missing and a wrong line in the list of the kit's sources: each named, nothing else named.
- **Planted in the list of imports, in our objects after the judge had seen them, in the game's source, in the game's program, in a library file of Microsoft's:** each seen. One harmless change (two lines exchanged) is let pass.
- **Without the library files:** the folder of the kits replaced by one that has their sources and headers and no `lib/`, and a sandbox of the system around it in which nothing can read a file `.lib` of `toolchain/` (the run with the files makes nothing in it). The build ends with 0 and gives the original file; the table and each member are those of the run with the files, the same names are given back, and the link by names takes as many members.
- **Planted there:** the same errors in the library sources, each named and nothing else; a source taken out, whose member becomes a hole while the file stays equal; bytes changed in our objects, in the linker's file and in a hole; four errors in `frames.tsv`, each found both with the files and without them; and a tool that takes a library file of Microsoft's all the same, which the run names.
- **What the file does not show, because it is equal all the same:** every source of a library gone, a member with a variable too much, a member in our lists that the linker never took, an accepted list that is empty, and `--accept` with a number that has fallen: each seen.

**Not proven, not checked**
- The orders to the linker that objects carry (`.drectve`) do not count in this link: it gives all options itself and takes no default library. The judge compares them with Microsoft's all the same, for every member that has a source (`libs/pc/README.md`).
- "Ours" says that the object was compiled from our file and is right. It does not say who wrote the text: much of `libs/pc` and `libs/xbox` rests on public libraries and on Microsoft's published runtime (`libs/README.md`, "Where the text comes from").
- In a mixed member the frame is Microsoft's: that our pieces would come out in the right order from our own object is not shown there.
- Only the GOG version of the program was compared.

## What stays Microsoft's
The pieces in `complete-not-ours.tsv` are all in the eight members made by Intel's compilers: 14,900 bytes of the file, and 32 bytes of memory without a value. No compiler here gives their bytes, so they stay Microsoft's in this program ([pc-library-part.md](pc-library-part.md)); with `--without` they are the holes.

---

Silent Hill 4 PC and Xbox decompilation by Majbal87. [Attribution for Majbal87's contributions under GPLv3 section 7(b)](../COPYRIGHT.md#required-attribution).
